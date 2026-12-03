package RouterV1

import chisel3._
import chiseltest._
import chiseltest.simulator.IcarusBackendAnnotation
import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers

class RouterMapperAxiHarness(config: RemuRouterSystemConfig) extends Module with RequireSyncReset {
  private val slave = withReset(reset.asAsyncReset) { Module(new RemuAXISysRouter(config)) }
  val io = IO(chiselTypeOf(slave.io))
  io <> slave.io
}

class RouterMapperAxiProtocolTest extends AnyFlatSpec with ChiselScalatestTester with Matchers {
  private type Dut = RouterMapperAxiHarness
  private def write(dut: Dut, register: Int, data: BigInt, expected: Int = 0): Int = {
    dut.io.writeAddr.bits.addr.poke((register*4).U)
    dut.io.writeAddr.valid.poke(true.B)
    dut.io.writeData.bits.data.poke(data.U)
    dut.io.writeData.bits.strb.poke(15.U)
    dut.io.writeData.valid.poke(true.B)
    dut.io.writeAddr.ready.expect(true.B); dut.io.writeData.ready.expect(true.B)
    dut.clock.step()
    dut.io.writeAddr.valid.poke(false.B); dut.io.writeData.valid.poke(false.B)
    var cycles = 0
    while (!dut.io.writeResp.valid.peek().litToBoolean && cycles < 100) {
      dut.clock.step(); cycles += 1
    }
    assert(cycles < 100,"AXI commit did not finish")
    dut.io.writeResp.bits.expect(expected.U)
    dut.io.writeResp.ready.poke(true.B); dut.clock.step(); dut.io.writeResp.ready.poke(false.B)
    cycles
  }
  private def read(dut: Dut, register: Int): BigInt = {
    dut.io.readAddr.bits.addr.poke((register*4).U); dut.io.readAddr.valid.poke(true.B)
    dut.io.readAddr.ready.expect(true.B); dut.clock.step(); dut.io.readAddr.valid.poke(false.B)
    var cycles = 0
    while (!dut.io.readData.valid.peek().litToBoolean && cycles < 50) { dut.clock.step(); cycles += 1 }
    assert(cycles < 50,"AXI read did not finish")
    dut.io.readData.bits.resp.expect(0.U)
    val result = dut.io.readData.bits.data.peek().litValue
    dut.io.readData.ready.poke(true.B); dut.clock.step(); dut.io.readData.ready.poke(false.B)
    result
  }
  behavior of "router AXI configuration ABI"
  for (resolver <- Seq(InputResolverKind.Merge,InputResolverKind.Cursor)) {
    it should s"commit source-tag tables and reject illegal slot/run writes with $resolver resolvers" in {
      val config = RemuRouterExportOptions.parse(Array("--router-width=2","--router-sub-instructions=4",
        "--router-matrix-rows=2","--router-remu-registers=4","--router-load-store-pes=2",
        "--router-bank-count=2","--router-bank-read=1","--router-bank-write=1",
        "--router-memory-depth=16","--router-router-slots=4","--router-multi-cycle-fu=0",
        "--router-carry-network=0",s"--router-pe-input=${resolver.toString.toLowerCase}",
        s"--router-router-input=${resolver.toString.toLowerCase}")).config
      test(new RouterMapperAxiHarness(config)).withAnnotations(Seq(IcarusBackendAnnotation)) { dut =>
        dut.clock.setTimeout(1500)
        dut.io.writeAddr.valid.poke(false.B); dut.io.writeData.valid.poke(false.B); dut.io.writeResp.ready.poke(false.B)
        dut.io.writeAddr.bits.addr.poke(0.U); dut.io.writeAddr.bits.prot.poke(0.U)
        dut.io.writeData.bits.data.poke(0.U); dut.io.writeData.bits.strb.poke(0.U)
        dut.io.readAddr.valid.poke(false.B); dut.io.readData.ready.poke(false.B)
        dut.io.readAddr.bits.addr.poke(0.U); dut.io.readAddr.bits.prot.poke(0.U)
        dut.reset.poke(true.B); dut.clock.step(2); dut.reset.poke(false.B); dut.clock.step()
        read(dut,56) shouldBe BigInt("52545231",16)
        read(dut,45) shouldBe RemuRouterAxiMap.peAbiMagic(resolver)
        val table = RouterConfig.pack(Seq(RouterEntry(1,BigInt(1))),config.outNum,config.tagWidth,4)
        write(dut,48,0); write(dut,49,table.head); write(dut,50,2); write(dut,50,0)
        write(dut,52,0)
        write(dut,53,1) should be >= 4
        write(dut,53,0)
        read(dut,54).testBit(0) shouldBe false
        write(dut,30,0); write(dut,29,1) should be >= 4; write(dut,29,0)
        write(dut,52,4); write(dut,53,1,expected=2)
        read(dut,42).testBit(2) shouldBe true
        write(dut,52,0); write(dut,0,1); write(dut,53,1,expected=2)
      }
    }
  }
}
