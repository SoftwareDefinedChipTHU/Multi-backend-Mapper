package RouterV1

import java.nio.file.Paths
import chiseltest._
import chiseltest.simulator.IcarusBackendAnnotation
import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers
import temporalarrayTest.{TemporalArrayTestConfig, TemporalMode00Image}

/** Real mapper -> real assembler -> RemuSysRouter -> histogram memory. */
class RouterMapperHistogramTest extends AnyFlatSpec with ChiselScalatestTester with Matchers {
  import TemporalArrayTestConfig._
  import RouterMapperArrayDriver._
  private val features = Array(0,1,2,3,3,2,1,0,0,2,3,1,1,3,0,2)
  private val weights = Array(0.25f,0.50f,-0.25f,1f,-0.50f,0.75f,0.25f,-0.75f,1f,-0.25f,0.50f,-0.50f,0.75f,-1f,0.50f,0.25f)
  private val initial = Array(1f,2f,3f,4f)
  private val expected = Array(2f,3f,3.5f,4f)
  private val histogramBase = 37
  private val memory = Seq(1->5,2->21,3->histogramBase,4->16) ++
    features.indices.map(i => 5+i -> features(i)) ++
    weights.indices.map(i => 21+i -> java.lang.Float.floatToRawIntBits(weights(i))) ++
    initial.indices.map(i => histogramBase+i -> java.lang.Float.floatToRawIntBits(initial(i)))

  behavior of "mapper-generated router histogram"
  for (kind <- Seq(1,2); resolver <- Seq(InputResolverKind.Cursor)) {
    it should s"run to the expected result on topology$kind with $resolver PE/router resolvers" in {
      val directory = Paths.get(sys.env("MAPPER_ROUTER_CHECKS")).resolve(s"histogram_topology$kind")
      val topology = RouterTopology.cgraGen(Width,kind)
      val outputs = topology.head.count(_ == 1)
      val assembly = new RouterCodeEmit(Width,DataWidth,TagWidth,InstructionWidth,SubInstructionNum,outputs,
        routerSlots=16,matrix=Some(topology))
        .assemble(directory.resolve("histogram.ll.dot"),directory.resolve("histogram.ll.dot.map"),"histogram")
      assembly.stats.graftedHops shouldBe 0
      val base = TemporalMode00Image("histogram",assembly.instruction,assembly.dataNum,assembly.redistribution,
        assembly.regValid,assembly.regsValid,assembly.regInstruction,assembly.compactRedistribution)
      val image = RouterArrayImage(base,assembly.instruction,assembly.routerTables,16,
        assembly.stats.routedConnections,assembly.stats.maxRouterEntries)
      test(new RouterMapperArrayHarness(routerSlots=16,routerLike=kind,peInput=resolver,routerInput=resolver))
        .withAnnotations(Seq(IcarusBackendAnnotation)) { dut =>
          dut.clock.setTimeout(70000)
          initialize(dut); writeMemory(dut,memory); program(dut,image)
          val cycles = runUntilFinished(dut,maxCycles=50000,pollCycles=64)
          expected.indices.foreach { i =>
            readMemory(dut,histogramBase+i) shouldBe java.lang.Float.floatToRawIntBits(expected(i))
          }
          info(s"mapper/router histogram topology=$kind $resolver cycles=$cycles")
        }
    }
  }
}
