package RouterV1

import chisel3._
import chisel3.util.{Decoupled, DecoupledIO, isPow2, log2Ceil}
import chiseltest._

import temporalarrayTest.{TemporalArrayTestConfig, TemporalMode00Image}

/**
  * RemuSysRouter ports at the temporal benchmark sizes.  reviseDistributed is
  * wide enough for the merge source-row packet; the cursor system receives the
  * low 4*(tagWidth+1) bits.
  */
final class RouterMapperArrayHarnessIO(routerSlots: Int, outputs: Int) extends Bundle {
  import TemporalArrayTestConfig._
  private val slotBits = log2Ceil(SubInstructionNum)

  val instruction_in = Flipped(
    Vec(CgraSize, Decoupled(UInt((InstructionWidth + 4 * outputs + Extra + 1).W))))
  val instruction_addr = Input(UInt(slotBits.W))
  val dataNum_in = Flipped(Vec(CgraSize, Decoupled(UInt(4.W))))
  val dataNum_addr = Input(UInt(slotBits.W))
  val reviseDistributed = Flipped(
    Vec(CgraSize, Decoupled(UInt((4 * SubInstructionNum + 4 * TagWidth).W))))
  val reviseAddr = Input(UInt(slotBits.W))
  val cfgMode = Input(Bool())

  val routerRevise = Flipped(
    Vec(CgraSize, Decoupled(UInt(SimpleRouter.configWidth(outputs, TagWidth).W))))
  val routerReviseAddr = Input(UInt(log2Ceil(routerSlots).W))

  val rerun = Output(Vec(CgraSize, UInt(1.W)))
  val resolverConfigError = Output(Vec(CgraSize, UInt(4.W)))
  val resolverUnmatched = Output(Vec(CgraSize, UInt(4.W)))
  val routerConfigError = Output(Vec(CgraSize, Bool()))
  val routerUnmatched = Output(Vec(CgraSize, UInt(outputs.W)))

  val reg_valid = Flipped(Vec(MatrixRows, Decoupled(UInt((4 + TagWidth).W))))
  val reg_addr = Input(UInt(log2Ceil(RegNum / MatrixRows).W))
  val regs_valid = Flipped(Decoupled(UInt(RegNum.W)))
  val reginstruction_in = Flipped(Decoupled(UInt((2 * TagWidth).W)))
  val reginstruction_addr = Input(UInt(log2Ceil(RegNum).W))
  val reg_in = Input(UInt(DataWidth.W))
  val liveRegNum = Input(UInt((log2Ceil(RegNum) + 1).W))
  val simcycles = Input(UInt(32.W))
  val finished = Output(UInt(1.W))
  val start = Input(UInt(1.W))
  val loadOnly = Input(UInt(1.W))

  val rdAddress = Input(UInt(DataWidth.W))
  val wrAddress = Input(UInt(DataWidth.W))
  val data_in = Input(UInt(DataWidth.W))
  val wr_en = Input(UInt(1.W))
  val data_out = Output(UInt(DataWidth.W))
}

/** Synchronous-reset shell around RemuSysRouter for ChiselTest. */
final class RouterMapperArrayHarness(
    val routerSlots: Int = 16,
    routerLike: Int = 1,
    carryNetworkHas: Int = 1,
    val peInput: InputResolverKind = RouterArrayImage.DefaultInput,
    routerInput: InputResolverKind = RouterArrayImage.DefaultInput,
    memoryDepth: Int = TemporalArrayTestConfig.MemoryDepth)
    extends Module
    with RequireSyncReset {
  import TemporalArrayTestConfig._

  val useCursor: Boolean = peInput == InputResolverKind.Cursor
  private val routeMatrix = RouterTopology.cgraGen(Width,routerLike)
  private val outputs = routeMatrix.head.count(_ == 1)
  val io = IO(new RouterMapperArrayHarnessIO(routerSlots,outputs))

  private val system = withReset(reset.asAsyncReset) {
    Module(
      new RemuSysRouter(
        matrix = routeMatrix,
        matrixRows = MatrixRows,
        lsNum = LoadStorePes,
        outNum = outputs,
        extra = Extra,
        regnum = RegNum,
        fulldataWidth = FullDataWidth,
        dataWidth = DataWidth,
        tagWidth = TagWidth,
        instructionWidth = InstructionWidth,
        subInstructionNum = SubInstructionNum,
        bankNum = BankNum,
        bankRead = BankRead,
        bankWrite = BankWrite,
        depth = memoryDepth,
        multiCycleFUHas = 1,
        carryNetworkHas = carryNetworkHas,
        peInput = peInput,
        routerInput = routerInput,
        routerSlots = routerSlots))
  }

  private val systemPorts = system.io.elements
  io.elements.foreach {
    case (name, port) =>
      if (name != "reviseDistributed") {
        port <> systemPorts(name)
      }
  }
  for (pe <- 0 until CgraSize) {
    system.io.reviseDistributed(pe).bits := io.reviseDistributed(pe).bits
    system.io.reviseDistributed(pe).valid := io.reviseDistributed(pe).valid
    io.reviseDistributed(pe).ready := system.io.reviseDistributed(pe).ready
  }
  // Optional RTL-side progress also exposes a clock-step stall in the backend.
  private val traceEvery = sys.env.get("MAPPER_ROUTER_TRACE_EVERY").map(_.toInt).getOrElse(0)
  require(traceEvery >= 0)
  if (traceEvery > 0) {
    val runtimeCycles = RegInit(0.U(32.W))
    when(!io.start.asBool) { runtimeCycles := 0.U }
      .otherwise {
        runtimeCycles := runtimeCycles + 1.U
        when(runtimeCycles % traceEvery.U === 0.U) {
          printf(p"[router-clock] cycles=$runtimeCycles finished=${io.finished} idle=0x${Hexadecimal(io.rerun.asUInt)} peUnmatched=0x${Hexadecimal(io.resolverUnmatched.asUInt)} routerUnmatched=0x${Hexadecimal(io.routerUnmatched.asUInt)}\n")
        }
      }
  }
}

object RouterMapperArrayDriver {
  import TemporalArrayTestConfig._

  private val DataMask = (BigInt(1) << DataWidth) - 1

  private def uint32(value: Int): BigInt =
    BigInt(value.toLong & 0xffffffffL)

  private def cursor(dut: RouterMapperArrayHarness): Boolean =
    dut.peInput == InputResolverKind.Cursor

  def initialize(dut: RouterMapperArrayHarness): Unit = {
    dut.io.start.poke(0.U)
    dut.io.cfgMode.poke(false.B)
    dut.io.loadOnly.poke(1.U)
    dut.io.liveRegNum.poke(RegNum.U)
    dut.io.simcycles.poke(1.U)
    dut.io.reg_in.poke(1.U)

    dut.io.rdAddress.poke(0.U)
    dut.io.wrAddress.poke(0.U)
    dut.io.data_in.poke(0.U)
    dut.io.wr_en.poke(0.U)

    dut.io.instruction_addr.poke(0.U)
    dut.io.dataNum_addr.poke(0.U)
    dut.io.reviseAddr.poke(0.U)
    dut.io.routerReviseAddr.poke(0.U)
    if (dut.io.reg_addr.getWidth > 0) {
      dut.io.reg_addr.poke(0.U)
    }
    dut.io.reginstruction_addr.poke(0.U)
    dut.io.reginstruction_in.bits.poke(0.U)
    dut.io.reginstruction_in.valid.poke(false.B)
    dut.io.regs_valid.bits.poke(0.U)
    dut.io.regs_valid.valid.poke(false.B)

    for (pe <- 0 until CgraSize) {
      dut.io.instruction_in(pe).bits.poke(0.U)
      dut.io.instruction_in(pe).valid.poke(false.B)
      dut.io.dataNum_in(pe).bits.poke(0.U)
      dut.io.dataNum_in(pe).valid.poke(false.B)
      dut.io.reviseDistributed(pe).bits.poke(0.U)
      dut.io.reviseDistributed(pe).valid.poke(false.B)
      dut.io.routerRevise(pe).bits.poke(0.U)
      dut.io.routerRevise(pe).valid.poke(false.B)
    }
    for (row <- 0 until MatrixRows) {
      dut.io.reg_valid(row).bits.poke(0.U)
      dut.io.reg_valid(row).valid.poke(false.B)
    }
    dut.clock.step(2)
  }

  def writeMemory(dut: RouterMapperArrayHarness, address: Int, value: Int): Unit = {
    require(address >= 0)
    dut.io.wrAddress.poke(address.U)
    dut.io.data_in.poke((uint32(value) & DataMask).U)
    dut.io.wr_en.poke(1.U)
    dut.clock.step(2)
    dut.io.wr_en.poke(0.U)
    dut.clock.step(2)
  }

  def writeMemory(dut: RouterMapperArrayHarness, contents: Iterable[(Int, Int)]): Unit =
    contents.foreach {
      case (address, value) => writeMemory(dut, address, value)
    }

  def readMemory(dut: RouterMapperArrayHarness, address: Int): Int = {
    require(address >= 0)
    dut.io.rdAddress.poke(address.U)
    dut.clock.step(4)
    dut.io.data_out.peek().litValue.toLong.toInt
  }

  def program(dut: RouterMapperArrayHarness, image: RouterArrayImage): Unit = {
    println(s"[router-program] BEGIN ${image.base.benchmark}")
    val base = image.base
    require(image.instruction.length == CgraSize)
    require(image.routerSlots == dut.routerSlots,
      s"image needs ${image.routerSlots} router slots, harness has ${dut.routerSlots}")

    for (register <- 0 until RegNum) {
      dut.io.reginstruction_addr.poke(register.U)
      dut.io.reginstruction_in.bits.poke(base.regInstruction(register).U)
      dut.io.reginstruction_in.valid.poke(true.B)
      dut.clock.step()
    }
    dut.io.reginstruction_in.valid.poke(false.B)

    dut.io.regs_valid.bits.poke(base.regsValid.U)
    dut.io.regs_valid.valid.poke(true.B)
    for (row <- 0 until MatrixRows) {
      dut.io.reg_valid(row).bits.poke(base.regValid(row).U)
      dut.io.reg_valid(row).valid.poke(true.B)
    }
    dut.clock.step()
    dut.io.regs_valid.valid.poke(false.B)
    for (row <- 0 until MatrixRows) {
      dut.io.reg_valid(row).valid.poke(false.B)
    }

    if (cursor(dut)) {
      require(
        base.compactRedistribution.length == CgraSize,
        s"${base.benchmark} has no cursor redistribution image; " +
          "build it with TEMPORAL_ARRAY_SYSTEM=cursor")
      dut.io.cfgMode.poke(true.B)
      dut.clock.step()
    }

    for (slot <- 0 until SubInstructionNum) {
      dut.io.instruction_addr.poke(slot.U)
      dut.io.dataNum_addr.poke(slot.U)
      dut.io.reviseAddr.poke(slot.U)
      for (pe <- 0 until CgraSize) {
        dut.io.instruction_in(pe).bits.poke(image.instruction(pe)(slot).U)
        dut.io.instruction_in(pe).valid.poke(true.B)
        dut.io.dataNum_in(pe).bits.poke(base.dataNum(pe)(slot).U)
        dut.io.dataNum_in(pe).valid.poke(true.B)
        val redistribution =
          if (cursor(dut)) base.compactRedistribution(pe)(slot)
          else base.redistribution(pe)(slot)
        dut.io.reviseDistributed(pe).bits.poke(redistribution.U)
        dut.io.reviseDistributed(pe).valid.poke(true.B)
      }
      if (cursor(dut)) {
        for (pe <- 0 until CgraSize) {
          require(
            dut.io.reviseDistributed(pe).ready.peek().litToBoolean,
            s"cursor PE $pe refused redistribution slot $slot")
        }
      }
      dut.clock.step()
    }
    for (pe <- 0 until CgraSize) {
      dut.io.instruction_in(pe).valid.poke(false.B)
      dut.io.dataNum_in(pe).valid.poke(false.B)
      dut.io.reviseDistributed(pe).valid.poke(false.B)
    }

    // Every router slot is written: RemuInputNew rows have no reset.
    for (slot <- 0 until image.routerSlots) {
      dut.io.routerReviseAddr.poke(slot.U)
      for (pe <- 0 until CgraSize) {
        dut.io.routerRevise(pe).bits.poke(image.routerTables(pe)(slot).U)
        dut.io.routerRevise(pe).valid.poke(true.B)
      }
      for (pe <- 0 until CgraSize) {
        require(
          dut.io.routerRevise(pe).ready.peek().litToBoolean,
          s"router $pe refused slot $slot")
      }
      dut.clock.step()
    }
    for (pe <- 0 until CgraSize) {
      dut.io.routerRevise(pe).valid.poke(false.B)
    }

    if (cursor(dut)) {
      dut.clock.step()
      for (pe <- 0 until CgraSize) {
        val error = dut.io.resolverConfigError(pe).peek().litValue
        require(error == 0,
          s"cursor PE $pe reports resolver configuration error 0x${error.toString(16)}")
      }
      dut.io.cfgMode.poke(false.B)
    }
    for (pe <- 0 until CgraSize) {
      require(!dut.io.routerConfigError(pe).peek().litToBoolean,
        s"router $pe reports a configuration error")
    }
    dut.clock.step(2)
    println(s"[router-program] END ${image.base.benchmark}")
  }

  /** Same completion rule as TemporalMode00ArrayDriver.runUntilFinished. */
  def runUntilFinished(
      dut: RouterMapperArrayHarness,
      maxCycles: Int,
      pollCycles: Int = 1,
      progressEvery: Int = 512): Int = {
    require(maxCycles > 0)
    require(pollCycles > 0)
    dut.io.start.poke(1.U)

    var cycles = 0
    var observedNonComplete = false
    var complete = false
    var nextProgress = if (progressEvery > 0) progressEvery else Int.MaxValue
    while (cycles < maxCycles && !complete) {
      val requestedStep = if (observedNonComplete) math.max(64,pollCycles) else 1
      val stepCycles = math.min(requestedStep, maxCycles - cycles)
      dut.clock.step(stepCycles)
      cycles += stepCycles
      val currentlyComplete =
        dut.io.finished.peek().litValue == 1 &&
          (0 until CgraSize).forall(pe => dut.io.rerun(pe).peek().litValue == 1)
      if (!currentlyComplete) {
        observedNonComplete = true
      }
      require(
        observedNonComplete || cycles < 64,
        "router array did not leave its pre-start completed state within 64 cycles")
      complete = observedNonComplete && currentlyComplete
      if (!complete && cycles >= nextProgress) {
        println(s"[RouterMapperArrayDriver] cycles=$cycles/$maxCycles")
        nextProgress += progressEvery
      }
    }

    require(observedNonComplete,
      "router array never left its pre-start completed state")
    if (!complete) {
      val notIdle = (0 until CgraSize).filter(pe => dut.io.rerun(pe).peek().litValue != 1)
      val unmatched = (0 until CgraSize).flatMap { pe =>
        val pePorts = dut.io.resolverUnmatched(pe).peek().litValue
        val router = dut.io.routerUnmatched(pe).peek().litValue
        if (pePorts != 0 || router != 0) {
          Some(s"$pe:pe=0x${pePorts.toString(16)},router=0x${router.toString(16)}")
        } else None
      }
      println(
        s"[RouterMapperArrayDriver][timeout] finished=${dut.io.finished.peek().litValue} " +
          s"notIdlePes=${notIdle.mkString(",")} unmatched=${unmatched.mkString(",")}")
    }
    require(complete, s"router array did not finish within $maxCycles cycles")
    dut.io.start.poke(0.U)
    dut.clock.step(4)
    println(s"[RouterMapperArrayDriver] finished cycles=$cycles")
    cycles
  }
}
