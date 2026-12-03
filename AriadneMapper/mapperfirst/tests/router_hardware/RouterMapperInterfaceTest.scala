package RouterV1

import java.nio.charset.StandardCharsets
import java.nio.file.{Files, Paths}
import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers

/** Compile alongside Ariadne/router sources; consume actual mapper output. */
class RouterMapperInterfaceTest extends AnyFlatSpec with Matchers {
  private val checks = Paths.get(sys.env("MAPPER_ROUTER_CHECKS"))
  private def folder(kind: Int) = checks.resolve(s"histogram_topology$kind")
  private def image(kind: Int): RouterAssemblyImage = {
    val topology = RouterTopology.cgraGen(6, kind)
    new RouterCodeEmit(6,32,10,64,16,topology.head.count(_ == 1),
      routerSlots = 16, matrix = Some(topology)).assemble(
      folder(kind).resolve("histogram.ll.dot"), folder(kind).resolve("histogram.ll.dot.map"), "histogram")
  }

  behavior of "mapper/router hardware interface"
  for (kind <- 0 to 2) {
    it should s"match every source-tag table on topology $kind without grafts" in {
      val assembly = image(kind)
      assembly.stats.graftedHops shouldBe 0
      assembly.stats.prunedRouters shouldBe 0
      assembly.stats.routedConnections should be > 0
      assembly.stats.maxRouterEntries should be <= 16
      val text = new String(Files.readAllBytes(folder(kind).resolve("histogram.ll.dot.router.txt")), StandardCharsets.UTF_8)
      val row = "(?m)^router (\\d+) entries (\\d+) sources(.*)$".r
      row.findAllMatchIn(text).foreach { r =>
        val pe = r.group(1).toInt - 36
        val expected = "tag=(\\d+)".r.findAllMatchIn(r.group(3)).map(_.group(1).toInt).toSet
        assembly.routerEntries(pe).map(_.sourceTag).toSet shouldBe expected
        assembly.routerEntries(pe).length shouldBe r.group(2).toInt
      }
      val config = RemuRouterExportOptions.parse(Array(s"--router-router-like=$kind")).config
      val packed = AXIRouterConfigurationImage.fromAssembly(config,assembly)
      val stream = AXIRouterCommandStream.build(config,packed)
      stream.expectedRouterAbiMagic shouldBe BigInt("52545231",16)
      stream.writes.count(write => write.register == 53 && write.value == 1) shouldBe 16
      packed.routerTables.foreach(_.length shouldBe 16)
    }
  }

  it should "reject mixed paths, foreign injection, foreign delivery and disconnected router hops" in {
    val directory = folder(1)
    val original = RouterMappingFile.read(directory.resolve("histogram.ll.dot.map"))
    val index = original.paths.indexWhere(path => path.length >= 5 && path.head < 36 && path(1) >= 36)
    index should be >= 0
    val bad = Seq(
      original.paths(index).updated(1,(original.paths(index)(1)-36+1)%36+36),
      original.paths(index).updated(2,original.paths(index)(2)-36),
      original.paths(index).updated(original.paths(index).length-2,original.paths(index).last),
      original.paths(index).updated(2,original.paths(index)(1)))
    bad.foreach { path =>
      val file = Files.createTempFile("invalid-router-interface-", ".map")
      try {
        Files.write(file,original.withPaths(original.paths.updated(index,path)).getBytes(StandardCharsets.UTF_8))
        intercept[IllegalArgumentException] {
          new RouterCodeEmit(6,32,10,64,16,9).assemble(directory.resolve("histogram.ll.dot"),file)
        }
      } finally Files.deleteIfExists(file)
    }
  }
}
