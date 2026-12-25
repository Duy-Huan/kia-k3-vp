#!/usr/bin/env python3
"""
Tier 4 Integration Test Orchestrator:
  1. Ensures self-generated test artifacts exist in build/artifacts/
  2. Verifies QEMU Option A (In-Process DMI + RV64 SMP bare-metal & ZephyrOS AP)
  3. Verifies QEMU Option B (Out-of-Process Remote-Port + ZephyrOS AP & RT24)
  4. Verifies gem5 TLM-2.0 Host with BOTH --option classic and --option ruby + stats.txt bounds
  5. Writes build/reports/raw/qemu_results.json and updates build/reports/
"""

import json
import os
import subprocess
import sys

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))
ART_DIR = os.path.join(REPO_ROOT, "build", "artifacts")
RAW_DIR = os.path.join(REPO_ROOT, "build", "reports", "raw")


def run_cmd(cmd, timeout=180):
    print(f"[integration] $ {' '.join(cmd)}")
    proc = subprocess.run(cmd, cwd=REPO_ROOT, capture_output=True, text=True, timeout=timeout)
    if proc.stdout:
        print(proc.stdout.strip())
    if proc.stderr:
        print(proc.stderr.strip(), file=sys.stderr)
    return proc.returncode, proc.stdout + "\n" + proc.stderr


def main():
    os.makedirs(RAW_DIR, exist_ok=True)
    if not os.path.exists(os.path.join(ART_DIR, "zephyr_ap.elf")):
        rc, _ = run_cmd([os.path.join(REPO_ROOT, "scripts", "build_test_artifacts.sh")], timeout=300)
        if rc != 0:
            sys.exit(rc)

    qemu_runs = []
    overall_ok = True

    # 1. Option A: Bare-metal System Smoke
    rc, out = run_cmd([
        os.path.join(REPO_ROOT, "scripts", "run_option_a.sh"),
        "--headless", "--timeout", "60",
        "--workload", os.path.join(ART_DIR, "k3x_sys_smoke.elf"),
    ])
    ok = (rc == 0) and ("DMI=ACTIVE" in out) and ("K3X_SYS_SMOKE_PASS" in out)
    qemu_runs.append({
        "name": "option_a_baremetal_smoke",
        "backend": "QEMU_OCX_DMI",
        "workload": "k3x_sys_smoke.elf",
        "status": "PASS" if ok else "FAIL",
        "notes": "Option A DMI + RV64 6-core SMP bare-metal smoke",
    })
    overall_ok = overall_ok and ok

    # 2. Option A: ZephyrOS AP SW/HW Co-Design
    rc, out = run_cmd([
        os.path.join(REPO_ROOT, "scripts", "run_option_a.sh"),
        "--headless", "--timeout", "60",
        "--workload", os.path.join(ART_DIR, "zephyr_ap.elf"),
    ])
    ok = (rc == 0) and ("[K3X-ZEPHYR-AP] HEARTBEAT_OK CO_DESIGN_PASS" in out)
    qemu_runs.append({
        "name": "option_a_zephyr_ap",
        "backend": "QEMU_OCX_DMI",
        "workload": "zephyr_ap.elf",
        "status": "PASS" if ok else "FAIL",
        "notes": "ZephyrOS AP SW/HW Co-Design (spinlock + memory check)",
    })
    overall_ok = overall_ok and ok

    # 3. Option B: Remote-Port + Dual ZephyrOS (AP + RT24)
    rc, out = run_cmd([
        os.path.join(REPO_ROOT, "scripts", "run_option_b.sh"),
        "--headless", "--timeout", "60",
    ])
    ok = (
        (rc == 0)
        and ("[K3X-ZEPHYR-AP] HEARTBEAT_OK CO_DESIGN_PASS" in out)
        and ("[K3X-ZEPHYR-RT24] HEARTBEAT_OK CO_DESIGN_PASS" in out)
    )
    qemu_runs.append({
        "name": "option_b_dual_zephyr_ap_rt24",
        "backend": "QEMU_REMOTE_PORT",
        "workload": "zephyr_ap.elf + zephyr_rt24.elf",
        "status": "PASS" if ok else "FAIL",
        "notes": "libsystemctlm-soc bridge + dual-domain AP & RT24 ZephyrOS boot",
    })
    overall_ok = overall_ok and ok

    with open(os.path.join(RAW_DIR, "qemu_results.json"), "w", encoding="utf-8") as f:
        json.dump({"status": "PASS" if overall_ok else "FAIL", "runs": qemu_runs}, f, indent=2)

    # 4. gem5 Pre-RTL Evaluation: BOTH --option classic and --option ruby
    rc, _ = run_cmd([
        os.path.join(REPO_ROOT, "scripts", "run_gem5.sh"),
        "--option", "both",
        "--workload", os.path.join(ART_DIR, "k3x_smoke.elf"),
    ], timeout=300)
    if rc != 0:
        overall_ok = False

    if not overall_ok:
        print("[integration] FAIL: One or more integration checks failed.", file=sys.stderr)
        sys.exit(1)

    print("[integration] PASS: All QEMU (Option A/B + ZephyrOS) and gem5 (classic + ruby) checks passed!")


if __name__ == "__main__":
    main()
