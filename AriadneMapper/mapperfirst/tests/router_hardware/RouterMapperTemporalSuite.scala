package RouterV1

import java.nio.charset.StandardCharsets
import java.nio.file.{Files,Path,Paths}
import chisel3._
import chiseltest._
import chiseltest.simulator.IcarusBackendAnnotation
import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers
import scala.collection.mutable.ArrayBuffer
import scala.util.control.NonFatal
import temporalarrayTest.TemporalArrayTestConfig

/** Original numerical tests share an array, resetting before each program. */
class RouterMapperTemporalContext(val dut: RouterMapperArrayHarness,val topology: Int,val carry: Int) {
  val mapRoot: Path = Paths.get(sys.env.getOrElse("MAPPER_ROUTER_TEMPORAL_MAPS","../temporal_maps"))
  private val results = ArrayBuffer.empty[String]
  val failures = ArrayBuffer.empty[String]
  private val resultDir = mapRoot.resolveSibling("temporal_array_tests")
  Files.createDirectories(resultDir)
  private val resultFile = resultDir.resolve(s"topology${topology}_carry${carry}.tsv")
  private def clean(s: String): String = s.replace('\t',' ').replace('\n',' ').replace('\r',' ')
  def execute(name: String)(body: => Unit): Unit = {
    val started = System.nanoTime()
    println(s"[router-temporal] BEGIN topology=$topology carry=$carry $name")
    var status = "PASS"
    var detail = ""
    try { body } catch { case NonFatal(error) =>
      status = "FAILED"; detail = error.toString; failures += s"$name: $detail"
      error.printStackTrace()
    }
    val seconds = (System.nanoTime()-started)/1e9
    results += s"$status\t$seconds\t${clean(name)}\t${clean(detail)}"
    Files.write(resultFile,("status\tseconds\tcase\terror\n"+results.mkString("\n")+"\n")
      .getBytes(StandardCharsets.UTF_8))
    println(s"[router-temporal] $status topology=$topology carry=$carry seconds=$seconds $name $detail")
  }
  def runArray(body: RouterMapperArrayHarness => Unit): Unit = {
    dut.reset.poke(true.B); dut.clock.step(2)
    dut.reset.poke(false.B); dut.clock.step(2)
    body(dut)
  }
}

trait RouterMapperTemporalCases { this: AnyFlatSpec =>
  val context: RouterMapperTemporalContext
  def itShouldInBothCarryModes(name: String)(body: Int => Unit): Unit =
    context.execute(name) { body(context.carry) }
}

class RouterMapperTemporalImages(context: RouterMapperTemporalContext) {
  import TemporalArrayTestConfig._
  def fromBenchmark(name: String): RouterArrayImage = {
    val folder = context.mapRoot.resolve(s"topology${context.topology}").resolve(name)
    val matrix = RouterTopology.cgraGen(Width,context.topology)
    val assembly = new RouterCodeEmit(Width,DataWidth,TagWidth,InstructionWidth,SubInstructionNum,
      matrix.head.count(_ == 1),routerSlots=16,matrix=Some(matrix),carryNetworkHas=context.carry).assemble(
      folder.resolve(s"$name.ll.dot"),folder.resolve(s"$name.ll.dot.map"),name)
    require(assembly.stats.graftedHops == 0,s"$name assembler grafted a source tree")
    require(assembly.stats.prunedRouters == 0,s"$name assembler pruned a source tree")
    require(assembly.stats.maxRouterEntries <= 16,s"$name router capacity overflow")
    val base = temporalarrayTest.TemporalMode00Image(name,assembly.instruction,assembly.dataNum,
      assembly.redistribution,assembly.regValid,assembly.regsValid,assembly.regInstruction,assembly.compactRedistribution)
    RouterArrayImage(base,assembly.instruction,assembly.routerTables,16,
      assembly.stats.routedConnections,assembly.stats.maxRouterEntries)
  }
  def fromFiles(name: String,dot: Path,mapping: Path): RouterArrayImage = fromBenchmark(name)
  def fromCSourceBenchmark(name: String): RouterArrayImage = fromBenchmark(name)
}

/** 21 original programs x four/eight neighbours, Cursor, selected carry mode. */
class RouterMapperTemporalSuite extends AnyFlatSpec with ChiselScalatestTester with Matchers {
  behavior of "complete mapper-generated 6x6x16 router temporal arrays"
  for (kind <- Seq(2,1); carry <- TemporalArrayTestConfig.CarryModes) {
    it should s"execute all original temporal cases on topology$kind Cursor carry$carry" in {
      test(new RouterMapperArrayHarness(routerLike=kind,carryNetworkHas=carry,
        peInput=InputResolverKind.Cursor,routerInput=InputResolverKind.Cursor))
        .withAnnotations(Seq(IcarusBackendAnnotation)) { dut =>
          val context = new RouterMapperTemporalContext(dut,kind,carry)
          new RouterMapperTemporalEmitMergeMode00BenchmarkTest(context)
          new RouterMapperTemporalEmitMergeMode00RemainingBenchmarkTest(context)
          new RouterMapperTemporalCSourceSmallBenchmarkTest(context)
          new RouterMapperTemporalCSourceLargeBenchmarkTest(context)
          new RouterMapperTemporalCSourceScheduleRobotBenchmarkTest(context)
          new RouterMapperTemporalCSourceGetTanhBenchmarkTest(context)
          new RouterMapperTemporalSuccessMapBenchmarkTest(context)
          context.failures.toVector shouldBe Vector.empty
      }
    }
  }
}
