#!/usr/bin/env python3
"""
Parse gem5 m5out/<option>/stats.txt (for BOTH --option classic and --option ruby)
and extract Pre-RTL architectural feasibility KPIs:
  - IPC and CPC (CPI)
  - Bus Throughput (bytes, packets, MB/s)
  - Resource Contention (blocked cycles, DRAM queue latency, bus utilization)
  - Coherent Caches & Cache Mismatch (L1/L2 miss rates, MSHR misses, snoops/invalidations)
Validates against configs/gem5/gem5_regression_bounds.json and writes JSON for scripts/gen_reports.py.
"""

import argparse
import json
import os
import re
import sys

STAT_RE = re.compile(r"^([A-Za-z0-9_.:-]+)\s+([+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?|nan|inf)")


def parse_stats(stats_path: str) -> dict:
    raw = {}
    with open(stats_path, "r", encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#") or line.startswith("-"):
                continue
            m = STAT_RE.match(line)
            if m:
                k, v = m.group(1), m.group(2)
                if v in ("nan", "inf", "-inf"):
                    continue
                raw[k] = float(v)
    return raw


def sum_matching(raw: dict, pattern: str) -> float:
    rx = re.compile(pattern)
    return sum(v for k, v in raw.items() if rx.search(k))


def avg_matching(raw: dict, pattern: str) -> float:
    rx = re.compile(pattern)
    vals = [v for k, v in raw.items() if rx.search(k)]
    return (sum(vals) / len(vals)) if vals else 0.0


def extract_metrics(raw: dict, option: str) -> dict:
    sim_sec = raw.get("simSeconds", 0.0)
    sim_ticks = raw.get("simTicks", 0.0)
    sim_insts = raw.get("simInsts", 0.0)

    # IPC & CPC (CPI)
    ipc = avg_matching(raw, r"\.ipc$")
    cpi = avg_matching(raw, r"\.cpi$")
    total_cycles = sum_matching(raw, r"cpu\d*\.numCycles$") or sum_matching(raw, r"core\d*\.numCycles$")
    if ipc == 0.0 and total_cycles > 0 and sim_insts > 0:
        ipc = sim_insts / total_cycles
    if cpi == 0.0 and ipc > 0:
        cpi = 1.0 / ipc

    # Bus throughput (bytes/sec -> MB/s)
    if option == "classic":
        bus_bytes = (
            sum_matching(raw, r"membus\.pktSize::total$")
            + sum_matching(raw, r"l2bus\.pktSize::total$")
        )
        trans_dist = sum_matching(raw, r"transDist::")
        blocked_cycles = sum_matching(raw, r"blockedCycles::") + sum_matching(raw, r"retryResp")
        l1_miss_rate = avg_matching(raw, r"(icache|dcache)\.overallMissRate::total$")
        l2_miss_rate = avg_matching(raw, r"l2cache\.overallMissRate::total$")
        coherence_events = (
            sum_matching(raw, r"snoop_filter\.totRequests$")
            + sum_matching(raw, r"\.snoops$")
            + sum_matching(raw, r"transDist::(ReadExReq|UpgradeReq|WritebackDirty|CleanEvict)$")
        )
        mshr_misses = sum_matching(raw, r"overallMshrMisses::total$")
    else:
        bus_bytes = (
            sum_matching(raw, r"ruby_system\.network\..*\.total_msg_bytes$")
            + sum_matching(raw, r"mem_ctrl\.bytesRead::total$")
            + sum_matching(raw, r"mem_ctrl\.bytesWritten::total$")
        )
        trans_dist = (
            sum_matching(raw, r"directory_controllers\..*\.m_msg_count$")
            + sum_matching(raw, r"l1_controllers\d+\.buffer(From|To)L1\.m_msg_count$")
        )
        blocked_cycles = sum_matching(raw, r"ruby_system\.network\..*\.msg_count_stalled$") + sum_matching(
            raw, r"retryResp"
        )
        l1_misses = sum_matching(raw, r"l1_controllers\d+\.(Dcache|Icache)\.m_demand_misses$")
        l1_acc = sum_matching(raw, r"l1_controllers\d+\.(Dcache|Icache)\.m_demand_accesses$")
        l1_miss_rate = (l1_misses / l1_acc) if l1_acc > 0 else 0.0
        l2_misses = sum_matching(raw, r"l2_controllers\d+\.cache\.m_demand_misses$")
        l2_acc = sum_matching(raw, r"l2_controllers\d+\.cache\.m_demand_accesses$")
        l2_miss_rate = (l2_misses / l2_acc) if l2_acc > 0 else 0.0
        coherence_events = (
            sum_matching(raw, r"L2Cache_Controller\.(L1_GETS|L1_GETX|Mem_Data)::total$")
            + sum_matching(raw, r"directory_controllers\.requestToDir\.m_msg_count$")
        )
        mshr_misses = l1_misses + l2_misses

    bus_bw_mbs = (bus_bytes / sim_sec / (1024.0 * 1024.0)) if sim_sec > 0 else 0.0
    dram_avg_qlat = avg_matching(raw, r"dram\.avgQLat$")
    dram_bus_util = avg_matching(raw, r"dram\.busUtil$")

    return {
        "sim_seconds": round(sim_sec, 9),
        "sim_ticks": int(sim_ticks),
        "sim_insts": int(sim_insts),
        "avg_ipc": round(ipc, 4),
        "avg_cpc_cpi": round(cpi, 4),
        "bus_bytes_total": int(bus_bytes),
        "bus_throughput_MB_s": round(bus_bw_mbs, 2),
        "bus_contention_blocked_cycles": int(blocked_cycles),
        "bus_transactions_total": int(trans_dist),
        "dram_avg_queue_latency_ticks": round(dram_avg_qlat, 2),
        "dram_bus_utilization_pct": round(dram_bus_util, 2),
        "l1_avg_miss_rate": round(l1_miss_rate, 4),
        "l2_avg_miss_rate": round(l2_miss_rate, 4),
        "coherence_and_mismatch_events": int(coherence_events),
        "mshr_misses_total": int(mshr_misses),
        "coherence_protocol": "Classic CoherentXBar (MOESI)" if option == "classic" else "Ruby MESI_Three_Level",
    }


def main():
    parser = argparse.ArgumentParser(description="Analyze gem5 stats.txt")
    parser.add_argument("--stats", required=True)
    parser.add_argument("--option", choices=["classic", "ruby"], required=True)
    parser.add_argument("--workload", default="k3x_arch_bench.elf")
    parser.add_argument("--out-json", required=True)
    parser.add_argument("--bounds", default="")
    args = parser.parse_args()

    if not os.path.exists(args.stats):
        print(f"[analyze_gem5] ERROR: stats.txt not found: {args.stats}", file=sys.stderr)
        sys.exit(1)

    raw = parse_stats(args.stats)
    metrics = extract_metrics(raw, args.option)
    status = "PASS"
    violations = []

    if args.bounds and os.path.exists(args.bounds):
        with open(args.bounds, "r", encoding="utf-8") as f:
            b = json.load(f).get(args.option, {})
        if metrics["sim_insts"] < b.get("min_insts", 1):
            violations.append(f"sim_insts={metrics['sim_insts']} < min_insts={b.get('min_insts')}")
        if metrics["avg_ipc"] < b.get("min_ipc", 0.01):
            violations.append(f"avg_ipc={metrics['avg_ipc']} < min_ipc={b.get('min_ipc')}")
        if violations:
            status = "FAIL"

    os.makedirs(os.path.dirname(args.out_json), exist_ok=True)
    out = {
        "option": args.option,
        "workload": args.workload,
        "stats_file": args.stats,
        "status": status,
        "violations": violations,
        "metrics": metrics,
    }
    with open(args.out_json, "w", encoding="utf-8") as f:
        json.dump(out, f, indent=2)

    print(f"=== gem5 Architecture Analysis ({args.option.upper()}) ===")
    for k, v in metrics.items():
        print(f"  {k:34s}: {v}")
    print(f"  {'regression_status':34s}: {status}")
    if violations:
        print("  VIOLATIONS:", violations, file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
