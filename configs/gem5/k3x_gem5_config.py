#!/usr/bin/env python3
"""
K3x Series AI CPU — gem5 Pre-RTL Architectural Simulation Configuration
Models the K3x 6-Core Heterogeneous Computing Unit:
  - Cluster A & B: 2x X100 Big Cores (RiscvO3CPU, 64KB L1I, 64KB L1D, 4MB L2)
  - Cluster C & D: 4x A100 Efficiency Cores (RiscvMinorCPU, 32KB L1I, 32KB L1D, 1MB L2)
Supports BOTH cache coherency options via --option:
  --option classic : CoherentXBar + MOESI snooping L1/L2 caches
  --option ruby    : Ruby MESI_Three_Level directory-based cache coherence
Outputs stats.txt for scripts/analyze_gem5_stats.py (Bus BW, Contention, Coherent Caches,
Cache Mismatch, IPC, CPC/CPI).
"""

import argparse
import os
import sys

import m5
from m5.objects import *


class L1ICache(Cache):
    assoc = 4
    tag_latency = 2
    data_latency = 2
    response_latency = 2
    mshrs = 8
    tgts_per_mshr = 16


class L1DCache(Cache):
    assoc = 4
    tag_latency = 2
    data_latency = 2
    response_latency = 2
    mshrs = 16
    tgts_per_mshr = 20


class L2Cache(Cache):
    assoc = 8
    tag_latency = 12
    data_latency = 12
    response_latency = 12
    mshrs = 32
    tgts_per_mshr = 16


def build_classic_system(binary: str, num_x100: int, num_a100: int):
    system = System()
    system.clk_domain = SrcClockDomain(clock="1GHz", voltage_domain=VoltageDomain())
    system.mem_mode = "timing"
    system.mem_ranges = [AddrRange("256MB")]

    total_cpus = num_x100 + num_a100
    cpus = []
    for i in range(num_x100):
        cpus.append(RiscvO3CPU(cpu_id=i))
    for j in range(num_a100):
        cpus.append(RiscvMinorCPU(cpu_id=num_x100 + j))
    system.cpu = cpus

    # Coherent Main Fabrix Interconnect (MOESI snooping)
    system.membus = SystemXBar(width=32, frontend_latency=2, forward_latency=2, response_latency=2)
    system.l2bus = L2XBar(width=32)

    # Shared L2 (4MB representative cluster L2)
    system.l2cache = L2Cache(size="4MB")
    system.l2cache.cpu_side = system.l2bus.mem_side_ports
    system.l2cache.mem_side = system.membus.cpu_side_ports

    system.workload = SEWorkload.init_compatible(binary)

    for idx, cpu in enumerate(system.cpu):
        is_x100 = idx < num_x100
        l1_sz = "64kB" if is_x100 else "32kB"
        cpu.icache = L1ICache(size=l1_sz)
        cpu.dcache = L1DCache(size=l1_sz)
        cpu.icache.cpu_side = cpu.icache_port
        cpu.dcache.cpu_side = cpu.dcache_port
        cpu.icache.mem_side = system.l2bus.cpu_side_ports
        cpu.dcache.mem_side = system.l2bus.cpu_side_ports
        cpu.createInterruptController()
        proc = Process(pid=100 + idx)
        proc.cmd = [binary]
        cpu.workload = proc
        cpu.createThreads()

    system.mem_ctrl = MemCtrl()
    system.mem_ctrl.dram = DDR4_2400_16x4(range=system.mem_ranges[0])
    system.mem_ctrl.port = system.membus.mem_side_ports
    system.system_port = system.membus.cpu_side_ports
    return system


def build_ruby_system(binary: str, num_x100: int, num_a100: int):
    from gem5.components.boards.simple_board import SimpleBoard
    from gem5.components.cachehierarchies.ruby.mesi_three_level_cache_hierarchy import (
        MESIThreeLevelCacheHierarchy,
    )
    from gem5.components.memory.single_channel import SingleChannelDDR4_2400
    from gem5.components.processors.cpu_types import CPUTypes
    from gem5.components.processors.simple_processor import SimpleProcessor
    from gem5.isas import ISA
    from gem5.resources.resource import BinaryResource

    cache_hierarchy = MESIThreeLevelCacheHierarchy(
        l1d_size="64kB",
        l1d_assoc=4,
        l1i_size="64kB",
        l1i_assoc=4,
        l2_size="4MB",
        l2_assoc=8,
        l3_size="8MB",
        l3_assoc=16,
        num_l3_banks=2,
    )
    memory = SingleChannelDDR4_2400(size="256MB")
    processor = SimpleProcessor(
        cpu_type=CPUTypes.TIMING,
        isa=ISA.RISCV,
        num_cores=num_x100 + num_a100,
    )
    board = SimpleBoard(
        clk_freq="1GHz",
        processor=processor,
        memory=memory,
        cache_hierarchy=cache_hierarchy,
    )
    board.set_se_binary_workload(BinaryResource(local_path=binary))
    return board


def main():
    parser = argparse.ArgumentParser(description="K3x gem5 Pre-RTL Simulation")
    parser.add_argument("--option", choices=["classic", "ruby"], default="classic")
    parser.add_argument("--binary", required=True, help="Path to RISC-V64 ELF workload")
    parser.add_argument("--x100-cores", type=int, default=2)
    parser.add_argument("--a100-cores", type=int, default=4)
    parser.add_argument("--max-ticks", type=int, default=50_000_000_000)
    args = parser.parse_args()

    if not os.path.exists(args.binary):
        print(f"[k3x_gem5] ERROR: Workload binary not found: {args.binary}", file=sys.stderr)
        sys.exit(1)

    if args.option == "ruby":
        from gem5.simulate.simulator import Simulator

        board = build_ruby_system(args.binary, args.x100_cores, args.a100_cores)
        simulator = Simulator(board=board)
        simulator.run(max_ticks=args.max_ticks)
    else:
        system = build_classic_system(args.binary, args.x100_cores, args.a100_cores)
        root = Root(full_system=False, system=system)
        m5.instantiate()
        exit_ev = m5.simulate(args.max_ticks)
        print(f"[k3x_gem5] Classic exit @ tick {m5.curTick()}: {exit_ev.getCause()}")


if __name__ in ("__main__", "__m5_main__"):
    main()
