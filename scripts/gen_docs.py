#!/usr/bin/env python3
"""
Generate synchronized hierarchical documentation in BOTH Markdown (.md) and HTML (.html)
under doc/ directly from Single Source of Truth specs/ (memory_map.yaml, irq_routing.yaml,
registers/*.yaml).
"""

import os
import glob
import html
import yaml
import markdown

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SPECS_DIR = os.path.join(REPO_ROOT, "specs")
DOC_DIR = os.path.join(REPO_ROOT, "doc")

HTML_TEMPLATE = """<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>{title} — K3x VP Documentation</title>
<style>
  :root {{
    --bg: #f8fafc; --surface: #ffffff; --surface2: #f1f5f9;
    --border: #cbd5e1; --text: #0f172a; --muted: #475569;
    --accent: #2563eb; --code-bg: #0f172a; --code-fg: #e2e8f0;
  }}
  [data-theme="dark"] {{
    --bg: #0b1120; --surface: #111827; --surface2: #1e293b;
    --border: #334155; --text: #f1f5f9; --muted: #94a3b8;
    --accent: #60a5fa; --code-bg: #020617; --code-fg: #e2e8f0;
  }}
  * {{ box-sizing: border-box; }}
  body {{ margin: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
          background: var(--bg); color: var(--text); display: grid; grid-template-columns: 270px 1fr; min-height: 100vh; }}
  aside {{ background: var(--surface); border-right: 1px solid var(--border); padding: 18px 14px;
           position: sticky; top: 0; height: 100vh; overflow-y: auto; }}
  aside h2 {{ font-size: 14px; text-transform: uppercase; letter-spacing: 0.6px; color: var(--accent); margin: 0 0 12px; }}
  aside h3 {{ font-size: 11px; text-transform: uppercase; color: var(--muted); margin: 14px 0 6px; }}
  aside a {{ display: block; padding: 5px 8px; border-radius: 6px; text-decoration: none;
             color: var(--text); font-size: 13px; margin-bottom: 2px; }}
  aside a:hover, aside a.active {{ background: var(--surface2); color: var(--accent); font-weight: 600; }}
  main {{ padding: 28px 36px; max-width: 1180px; width: 100%; }}
  .topbar {{ display: flex; justify-content: space-between; align-items: center; gap: 12px;
             padding-bottom: 14px; margin-bottom: 20px; border-bottom: 1px solid var(--border); }}
  .search-box {{ padding: 6px 10px; border: 1px solid var(--border); border-radius: 6px;
                 background: var(--surface); color: var(--text); width: 280px; font-size: 13px; }}
  .btn {{ padding: 6px 12px; border: 1px solid var(--border); border-radius: 6px; cursor: pointer;
          background: var(--surface2); color: var(--text); font-size: 12px; font-weight: 600; }}
  table {{ width: 100%; border-collapse: collapse; margin: 14px 0; font-size: 13px; background: var(--surface); }}
  th, td {{ border: 1px solid var(--border); padding: 8px 10px; text-align: left; vertical-align: top; }}
  th {{ background: var(--surface2); font-size: 11.5px; text-transform: uppercase; color: var(--muted); }}
  code {{ font-family: ui-monospace, SFMono-Regular, Menlo, monospace; font-size: 12px;
          background: var(--surface2); padding: 2px 5px; border-radius: 4px; }}
  pre {{ background: var(--code-bg); color: var(--code-fg); padding: 14px; border-radius: 8px; overflow-x: auto; }}
  pre code {{ background: transparent; color: inherit; padding: 0; }}
  h1 {{ margin-top: 0; font-size: 24px; }}
  h2 {{ border-bottom: 1px solid var(--border); padding-bottom: 6px; margin-top: 26px; font-size: 18px; }}
  .badge {{ display: inline-block; padding: 2px 8px; border-radius: 999px; font-size: 11px;
            font-weight: 700; background: var(--surface2); border: 1px solid var(--border); color: var(--accent); }}
  @media (max-width: 900px) {{ body {{ grid-template-columns: 1fr; }} aside {{ position: static; height: auto; }} }}
</style>
</head>
<body>
<aside>
  <h2>K3x Series AI CPU VP</h2>
  {sidebar}
</aside>
<main>
  <div class="topbar">
    <div><span class="badge">Pre-RTL Virtual Platform Docs</span></div>
    <div>
      <input class="search-box" id="tableFilter" placeholder="Filter tables (address, register, IRQ)..." />
      <button class="btn" id="themeBtn">Toggle Dark/Light</button>
    </div>
  </div>
  <article>{body}</article>
</main>
<script>
  document.getElementById('themeBtn').onclick = () => {{
    const d = document.documentElement;
    d.setAttribute('data-theme', d.getAttribute('data-theme') === 'dark' ? 'light' : 'dark');
  }};
  const filter = document.getElementById('tableFilter');
  filter.oninput = () => {{
    const q = filter.value.toLowerCase();
    document.querySelectorAll('table tbody tr').forEach(tr => {{
      tr.style.display = tr.textContent.toLowerCase().includes(q) ? '' : 'none';
    }});
  }};
</script>
</body>
</html>
"""


def load_yaml(path: str):
    with open(path, "r", encoding="utf-8") as f:
        return yaml.safe_load(f)


def build_sidebar(rel_depth: int, ip_list: list, current_rel: str) -> str:
    prefix = "../" * rel_depth
    groups = [
        ("Overview", [
            ("index.html", "Home / Navigation"),
            ("architecture/system_architecture.html", "System Architecture"),
            ("architecture/memory_map_io.html", "Memory Map & IRQ Routing"),
            ("architecture/codesign_and_arch_eval.html", "SW/HW Co-Design & gem5 Eval"),
        ]),
        ("Subsystems", [
            ("subsystems/computing_unit.html", "Computing Unit (X100/A100)"),
            ("subsystems/rcpu_subsystem.html", "RCPU Subsystem (RT24)"),
            ("subsystems/system_control.html", "System Control & Security"),
            ("subsystems/hsio_subsystem.html", "High Speed I/O (HSIO)"),
            ("subsystems/connectivity_subsystem.html", "Connectivity Subsystem"),
            ("subsystems/lsio_subsystem.html", "Low Speed I/O (LSIO)"),
            ("subsystems/multimedia_subsystem.html", "Multimedia & Display"),
        ]),
        ("IP Designs", [(f"ips/{ip}.html", ip.upper()) for ip in ip_list]),
        ("Verification", [("verification/verification_plan.html", "Verification & 100% Coverage")]),
    ]
    out = []
    for title, items in groups:
        out.append(f"<h3>{html.escape(title)}</h3>")
        for rel, label in items:
            cls = ' class="active"' if rel == current_rel else ""
            out.append(f'<a href="{prefix}{rel}"{cls}>{html.escape(label)}</a>')
    return "\n  ".join(out)


def write_dual(rel_no_ext: str, title: str, md_content: str, ip_list: list):
    md_path = os.path.join(DOC_DIR, rel_no_ext + ".md")
    html_path = os.path.join(DOC_DIR, rel_no_ext + ".html")
    os.makedirs(os.path.dirname(md_path), exist_ok=True)
    with open(md_path, "w", encoding="utf-8") as f:
        f.write(md_content)
    depth = rel_no_ext.count("/")
    body_html = markdown.markdown(md_content, extensions=["tables", "fenced_code"])
    sidebar = build_sidebar(depth, ip_list, rel_no_ext + ".html")
    full_html = HTML_TEMPLATE.format(title=html.escape(title), sidebar=sidebar, body=body_html)
    with open(html_path, "w", encoding="utf-8") as f:
        f.write(full_html)


def format_size(sz: int) -> str:
    if sz >= 1024 ** 3:
        return f"{sz // (1024 ** 3)} GiB"
    if sz >= 1024 ** 2:
        return f"{sz // (1024 ** 2)} MiB"
    if sz >= 1024:
        return f"{sz // 1024} KiB"
    return f"{sz} B"


def generate_all():
    mm = load_yaml(os.path.join(SPECS_DIR, "memory_map.yaml"))
    irqs = load_yaml(os.path.join(SPECS_DIR, "irq_routing.yaml"))
    reg_files = sorted(glob.glob(os.path.join(SPECS_DIR, "registers", "*.yaml")))
    reg_specs = [load_yaml(p) for p in reg_files]
    ip_list = [r["ip"] for r in reg_specs]

    # 1. Index
    index_md = f"""# K3x Series AI CPU Virtual Platform — Documentation Portal

Welcome to the hierarchical design documentation for **`k3x-vp`** (Pre-RTL SW/HW Co-Design & Early Architecture Evaluation Virtual Platform).

Every document in `doc/` is generated in **both Markdown (`.md`) and interactive HTML (`.html`)** from Single Source of Truth YAML specifications under `specs/`.

## Quick Links

- **Golden Reference:** `golden_spec/k3x_systemc_vcml_qemu_architecture.html` (READ-ONLY)
- **System Architecture:** [System Architecture](architecture/system_architecture.md)
- **Memory Map & IRQ Routing:** [Memory Map & IO](architecture/memory_map_io.md)
- **SW/HW Co-Design & gem5 Evaluation:** [Co-Design & Pre-RTL Evaluation](architecture/codesign_and_arch_eval.md)
- **Verification Strategy:** [Verification & 100% Coverage Plan](verification/verification_plan.md)

## Subsystems ({7} Domains)

| Subsystem | Description | Document |
|---|---|---|
| Computing Unit | 2× Cluster A/B (X100 Big Core) + 2× Cluster C/D (4× A100 + 3 MB TCM) | [computing_unit](subsystems/computing_unit.md) |
| RCPU Subsystem | Always-On RT24 Real-Time Domain (ZephyrOS, Virtual PMIC/IMU, R_GMAC, 5×R_CAN-FD) | [rcpu_subsystem](subsystems/rcpu_subsystem.md) |
| System Control | RISC-V AIA (APLIC+IMSIC), Mailbox, Spinlock, DMA, PMU/WDOG/RTC, Ciphers | [system_control](subsystems/system_control.md) |
| High Speed I/O | RISC-V IOMMU, PCIe 3.0 Root Complex, USB 3.0, UCIe 64GB/s, SerDes/PHY Stubs | [hsio_subsystem](subsystems/hsio_subsystem.md) |
| Connectivity | eMMC 5.1, UFS 2.2 (UFSHCI), QSPI Flash, 3× GMAC TSN (PTP), USB 2.0 | [connectivity_subsystem](subsystems/connectivity_subsystem.md) |
| Low Speed I/O | APB Bridge: 11×UART, 4×SPI, 7×I2C, 2×SDIO, 5×CAN-FD, 132×GPIO, I2S/PWM/IR/eSPI | [lsio_subsystem](subsystems/lsio_subsystem.md) |
| Multimedia & Display | DPU0/DPU1 (`vcml::ui::display`), VPU 4K + 4×MIPI-CSI, GPU Job Stub | [multimedia_subsystem](subsystems/multimedia_subsystem.md) |

## Custom & Standardized IPs ({len(ip_list)} Blocks)

""" + "\n".join(f"- [{r['title']}](ips/{r['ip']}.md) — *{r['standard_ref']}*" for r in reg_specs) + "\n"
    write_dual("index", "Home", index_md, ip_list)

    # 2. System Architecture
    sys_arch_md = """# K3x System Architecture (SystemC / VCML + QEMU + gem5)

## Purpose: Pre-RTL SW/HW Co-Design & Early Architecture Exploration

`k3x-vp` decouples the SystemC/VCML SoC (`platform/soc/k3x_soc`) from the CPU host via a single link-time hardware interface (`hosts/include/k3x_cpu_host.h`), enabling **four interchangeable CPU backends** with zero `#ifdef` in `k3x_soc.cpp`:

| Backend (`K3X_CPU_BACKEND`) | Purpose | Fast-Path / Timing |
|---|---|---|
| `STUB` | Unit, Subsystem, System, Regression & 100% Coverage (`<5s` build) | Direct TLM-2.0 + DMI mock |
| `OCX` (Option A) | QEMU In-Process (DMI fast-path) HW/SW Co-Design | TLM-2.0 LT + DMI (`50 us` quantum) |
| `REMOTE_PORT` (Option B) | Out-of-Process `Xilinx/qemu` + `libsystemctlm-soc` (AP + RT24) | Unix Socket + shared `mmap` RAM |
| `GEM5` | Pre-RTL Microarchitecture Evaluation (`--option classic|ruby`) | `Gem5ToTlmBridge64` / `TlmToGem5Bridge64` → `stats.txt` |

## Topology Overview

```text
  [ QEMU AP 6-Core / gem5 Cluster A-D ]      [ QEMU RT24 / RCPU Host ]
                    |                                    |
         hosts/include/k3x_cpu_host.h         k3x_rcpu_sub (Always-On)
                    |                                    |
        +===========v====================================v===========+
        |       Main Fabrix Bus (vcml::generic::bus 64-bit TLM2)     |
        +===+=========+===========+===========+===========+==========+
            |         |           |           |           |
         Memory    SysCtl       HSIO     Connectivity   LSIO / MM
        ROM/SRAM  AIA/MBox     IOMMU     eMMC/UFS/QSPI  11xUART/CAN
        TCM/DDR   DMA/PMU    PCIe/USB3    3xGMAC TSN    GPIO/PWM/I2S
                  Ciphers    UCIe/PHYs       USB2       DPU0-1/VPU/GPU
```

## Interconnect & Synchronization

- **Loosely-Timed (LT) Quantum:** `50 us` default (`specs/memory_map.yaml`).
- **DMI Fast-Path:** Boot ROM (`0x0000_0000`), Internal SRAM (`0x0010_0000`), Cluster C/D TCM (`0x0040_0000`), QSPI XIP (`0x0800_0000`), and LPDDR4x/5 (`0x8000_0000`).
- **Interrupt Architecture:** RISC-V AIA v1.0 (`APLIC` for wired IRQs 1..55, `IMSIC` for HSIO MSI) on AP Cluster; independent local `PLIC` + `CLINT` on RT24.
"""
    write_dual("architecture/system_architecture", "System Architecture", sys_arch_md, ip_list)

    # 3. Memory Map & IRQ Routing (auto-generated directly from specs/)
    mm_rows = []
    sub_sections = []
    for r in mm["regions"]:
        base = int(r["base"])
        size = int(r["size"])
        end = base + size - 1
        dmi = "Yes (DMI)" if r.get("dmi") else "MMIO"
        mm_rows.append(
            f"| `{r['name']}` | `0x{base:08X}` | `0x{end:08X}` | {format_size(size)} | "
            f"`{r['subsystem']}` | `{r['model']}` | {r['access']} / {dmi} | {r['description']} |"
        )
        if r.get("subregions"):
            sr_rows = [
                f"| `{sr['name']}` | `0x{base + int(sr['offset']):08X}` | `+0x{int(sr['offset']):06X}` | "
                f"{format_size(int(sr['size']))} | `{sr['model']}` | {sr['desc']} |"
                for sr in r["subregions"]
            ]
            sub_sections.append(
                f"### Sub-Bus Map: `{r['name']}` (Base `0x{base:08X}`)\n\n"
                "| Subregion | Absolute Addr | Offset | Size | Model | Description |\n"
                "|---|---|---|---|---|---|\n" + "\n".join(sr_rows) + "\n"
            )

    ap_irq_rows = [
        f"| `{i['id']}` | `{i['source']}` | `{i['target']}` | {i['trigger']} | {i['desc']} |"
        for i in irqs["ap_aplic_irqs"]
    ]
    msi_rows = [
        f"| `{i['msi_id']}` | `{i['source']}` | IMSIC (`0x{int(irqs['ap_imsic_msi']['base_m']):08X}`) | {i['desc']} |"
        for i in irqs["ap_imsic_msi"]["sources"]
    ]
    rcpu_irq_rows = [
        f"| `{i['id']}` | `{i['source']}` | `{i['target']}` | {i['trigger']} | {i['desc']} |"
        for i in irqs["rcpu_plic_irqs"]
    ]

    mm_md = (
        "# K3x 64-Bit Memory Map & Interrupt Routing\n\n"
        "> Auto-generated from `specs/memory_map.yaml` and `specs/irq_routing.yaml`.\n\n"
        "## 1. Global Main Fabrix Address Map\n\n"
        "| Region | Base | End | Size | Subsystem | Model | Access / Path | Description |\n"
        "|---|---|---|---|---|---|---|---|\n"
        + "\n".join(mm_rows) + "\n\n"
        + "\n".join(sub_sections)
        + "\n## 2. AP Cluster Wired Interrupts (RISC-V AIA APLIC)\n\n"
        "| IRQ ID | Source | Target | Trigger | Description |\n"
        "|---|---|---|---|---|\n"
        + "\n".join(ap_irq_rows) + "\n\n"
        "## 3. AP Cluster MSI Interrupts (RISC-V AIA IMSIC)\n\n"
        "| MSI ID | Source | Target | Description |\n"
        "|---|---|---|---|\n"
        + "\n".join(msi_rows) + "\n\n"
        "## 4. RCPU RT24 Local Interrupts (PLIC)\n\n"
        "| IRQ ID | Source | Target | Trigger | Description |\n"
        "|---|---|---|---|---|\n"
        + "\n".join(rcpu_irq_rows) + "\n"
    )
    write_dual("architecture/memory_map_io", "Memory Map & IRQ Routing", mm_md, ip_list)

    # 4. SW/HW Co-Design & gem5 Evaluation
    codesign_md = """# SW/HW Co-Design (ZephyrOS) & Pre-RTL Architecture Evaluation (gem5)

## Dual-Host Workflow

1. **QEMU Host (Option A & Option B) — HW/SW Functional Compatibility:**
   - Runs custom ZephyrOS boards (`k3x_ap` 6-core SMP & `k3x_rt24`) and bare-metal smoke (`k3x_smoke.elf`).
   - Validates UART0/R_UART console, AIA APLIC/IMSIC interrupts, AP ↔ RT24 Mailbox doorbell, Hardware Spinlock mutual exclusion, System DMA copies, OpenSSL-backed Ciphers (AES/SHA/SM3/SM4), and storage/display drivers.
2. **gem5 Host (`./scripts/run_gem5.sh --option <classic|ruby|both>`) — Early Microarchitectural Exploration:**
   - Couples gem5 (`DerivO3CPU` for 2× X100 Big Cores + `MinorCPU` for 4× A100 Efficiency Cores) to the **exact same VCML peripherals** via `Gem5ToTlmBridge64` / `TlmToGem5Bridge64`.
   - `--option classic`: Classic `CoherentXBar` + MOESI snooping L1/L2 caches.
   - `--option ruby`: Ruby `MESI_Three_Level` directory-based coherence protocol.
   - Parses `build/m5out/<option>/stats.txt` via `scripts/analyze_gem5_stats.py` and emits `.md` + `.html` reports in `build/reports/cpu/`:
     - **IPC & CPC (CPI)** per X100 / A100 core
     - **Bus Throughput (MB/s & req/s)** on coherent interconnect & TLM MMIO bridge
     - **Resource Contention** (`avgBlockedCycles`, `transDist`, memory queueing latency)
     - **Coherent Caches & Cache Mismatch** (L1I/L1D/L2 miss rates, snoops, invalidations, upgrade requests, writeback dirty counts)
"""
    write_dual("architecture/codesign_and_arch_eval", "SW/HW Co-Design & gem5 Evaluation", codesign_md, ip_list)

    # 5. Subsystems docs
    subsystems_info = {
        "computing_unit": (
            "Computing Unit (Cluster A/B X100 + Cluster C/D A100)",
            "6-core heterogeneous RISC-V 64-bit AP cluster:\n\n"
            "- **Cluster A & B:** 2× X100 Big Cores (`RV64GCVBH`, 64 KB L1I, 64 KB L1D, 4 MB L2 each, `DerivO3CPU` in gem5).\n"
            "- **Cluster C & D:** 4× A100 Efficiency Cores (`RV64GCVB`, 32 KB L1I, 32 KB L1D, 1 MB L2 + 1.5 MB TCM per cluster, `MinorCPU` in gem5).\n"
            "- **Memory Mapping:** Cluster C TCM at `0x0040_0000` (1.5 MB), Cluster D TCM at `0x0058_0000` (1.5 MB), LPDDR4x/5 at `0x8000_0000`."
        ),
        "rcpu_subsystem": (
            "RCPU Subsystem (Always-On RT24 Real-Time Domain)",
            "Encapsulated in `platform/subsystems/rcpu_sub/` as an independent `vcml::component`:\n\n"
            "- **Window:** `0x1800_0000` (16 MB), containing RT24 Local SRAM (256 KB), Local PLIC, Local CLINT, 6× R_UART, 36× R_GPIO, 2× R_I2C (Virtual PMIC), 2× R_SPI (Virtual IMU), 5× R_CAN-FD, R_GMAC, and Always-On Wakeup/PWM/I2S/eSPI.\n"
            "- **OS Target:** ZephyrOS (`zephyr_rt24.elf`) communicating with AP via Mailbox (`0x1001_0000`) & Hardware Spinlock (`0x1002_0000`)."
        ),
        "system_control": (
            "System Control & Security Subsystem",
            "Encapsulated in `platform/subsystems/sysctl_sub/`:\n\n"
            "- **RISC-V AIA (`k3x_aplic` + `k3x_imsic`)** per RISC-V AIA Spec v1.0 + AP CLINT (`vcml::riscv::clint`).\n"
            "- **IPC & DMA:** `k3x_mailbox` (AP↔RT24 doorbell), `k3x_spinlock` (32 HW locks), `k3x_dma` (4-ch TLM Initiator).\n"
            "- **Management:** `k3x_pmu` (PMU, PLL/24M XTAL, Reset, ARM SP805 WDOG, T-Sensor) + `vcml::timers::rtc1742`.\n"
            "- **Security:** `k3x_ciphers` (TRNG, AES-128-CBC, SM4-CBC, SHA-256, SM3 via OpenSSL 3.x + OTP Efuse)."
        ),
        "hsio_subsystem": (
            "High Speed I/O (HSIO) Subsystem",
            "Encapsulated in `platform/subsystems/hsio_sub/`:\n\n"
            "- **RISC-V IOMMU (`k3x_iommu`):** IOVA → PA TLM proxy with bypass & translation windows (`0x1A00_0000`).\n"
            "- **PCIe 3.0 Root Complex (`vcml::pci::root`):** ECAM at `0x2000_0000`, MMIO32 at `0x5000_0000`, MSI → IMSIC.\n"
            "- **USB 3.0 xHCI (`k3x_usb_ctrl`)** at `0x1A02_0000`.\n"
            "- **UCIe 64GB/s Chiplet Bridge (`k3x_ucie_bridge`)** at `0x4000_0000` (loopback & remote die forwarding).\n"
            "- **PHY Stubs (`k3x_phy_stubs`)** at `0x1A10_0000` (DDR, 8-lane SerDes, USB3, MIPI/eDP)."
        ),
        "connectivity_subsystem": (
            "Connectivity Subsystem",
            "Encapsulated in `platform/subsystems/connectivity_sub/`:\n\n"
            "- **eMMC 5.1 / SD 3.0:** `vcml::sd::sdhci` + `vcml::sd::sdcard` at `0x1400_0000`.\n"
            "- **UFS 2.2 (`k3x_ufs_ctrl`):** JEDEC JESD223D UFSHCI 2.2 at `0x1401_0000`.\n"
            "- **QSPI Flash (`k3x_qspi`):** Chipyard/SiFive QSPI at `0x1401_8000` + 16 MB XIP window at `0x0800_0000`.\n"
            "- **3× GMAC TSN (`k3x_tsn_gmac`):** `0x1402_0000..0x1402_2FFF` with IEEE 1588 PTP PHC.\n"
            "- **USB 2.0 Host (`k3x_usb_ctrl`):** `0x1403_0000`."
        ),
        "lsio_subsystem": (
            "Low Speed I/O (LSIO) Subsystem",
            "Encapsulated in `platform/subsystems/lsio_sub/` behind APB bridge `0x1200_0000` (16 MB):\n\n"
            "- **VCML Built-ins:** 11× `vcml::serial::uart`, 4× `vcml::spi::ocspi`, 7× `vcml::i2c::ocores`, 2× `vcml::sd::sdhci`, 5× `vcml::gpio::mmgpio` (132 active pins).\n"
            "- **Custom Standard IPs:** 5× `k3x_canfd`, 6× `k3x_i2s` (dw_i2s), 20× `k3x_pwm` (OpenTitan pwm), 2× `k3x_ir_rx` (NEC), `k3x_espi` (Intel eSPI)."
        ),
        "multimedia_subsystem": (
            "Multimedia & Display Subsystem",
            "Encapsulated in `platform/subsystems/multimedia_sub/`:\n\n"
            "- **DPU0 & DPU1 (`k3x_dpu`):** `0x1600_0000` & `0x1600_4000`, DMA framebuffer scanout + VSYNC IRQ.\n"
            "- **VPU 4K & 4× MIPI-CSI (`k3x_vpu_csi_stub`):** `0x1601_0000`, decode/encode job & frame-injector IRQ.\n"
            "- **GPU (`k3x_gpu_stub`):** `0x1602_0000`, job-submit & completion IRQ stub."
        ),
    }
    for key, (title, body) in subsystems_info.items():
        write_dual(f"subsystems/{key}", title, f"# {title}\n\n{body}\n", ip_list)

    # 6. Per-IP Design Docs (auto-generated from specs/registers/*.yaml)
    for r in reg_specs:
        rows = [
            f"| `{reg['name']}` | `0x{int(reg['offset']):04X}` | {reg['width']}-bit | `{reg['access']}` | "
            f"`0x{int(reg['reset']):08X}` | {reg['desc']} |"
            for reg in r["registers"]
        ]
        ip_md = (
            f"# {r['title']}\n\n"
            f"- **IP Key:** `{r['ip']}`\n"
            f"- **Subsystem:** `{r['subsystem']}`\n"
            f"- **Base Address:** `{r['base_addr']}`\n"
            f"- **Authoritative Standard Reference:** {r['standard_ref']}\n"
            f"- **Unit Test Directory (TDD):** `verify/unit/{r['ip']}/`\n\n"
            "## Register Map\n\n"
            "| Register | Offset | Width | Access | Reset Value | Description |\n"
            "|---|---|---|---|---|---|\n"
            + "\n".join(rows) + "\n"
        )
        write_dual(f"ips/{r['ip']}", r["title"], ip_md, ip_list)

    # 7. Verification Plan Doc
    ver_md = """# Verification Plan & 100% Coverage Policy

All tests reside under `verify/` and follow a strict bottom-up 4-tier pyramid + mandatory regression and 100% coverage enforcement:

1. **Tier 1 — Unit Tests (`verify/unit/<ip>/`):** Written BEFORE every IP (TDD). Verifies reset values, RW/RO/W1C semantics, edge cases, clock/reset, DMA, and IRQ lines under ASan + UBSan.
2. **Tier 2 — Subsystem Tests (`verify/subsystem/<subsys>/`):** Verifies each subsystem (`rcpu_sub`, `sysctl_sub`, `hsio_sub`, `connectivity_sub`, `lsio_sub`, `multimedia_sub`) in isolation.
3. **Tier 3 — System Tests (`verify/system/`):** Verifies full `k3x_soc` interconnect routing, DMA+AIA flow, IOMMU translation, AP↔RT24 Mailbox/Spinlock IPC, and Ciphers+DPU flows.
4. **Tier 4 — Integration Tests (`verify/integration/`):**
   - Cross-backend bare-metal smoke parity (`QEMU Option A` vs `QEMU Option B` vs `gem5 TLM`)
   - ZephyrOS SW/HW Co-Design (`k3x_ap` + `k3x_rt24`) on QEMU
   - Pre-RTL Architecture Evaluation on gem5 (`--option classic` & `--option ruby`) with `stats.txt` regression bounds
5. **Regression & 100% Coverage Gate (`verify/scripts/run_coverage.sh` & `run_regression.sh`):**
   - Requires **100.0% Line Coverage & 100.0% Function Coverage** across `platform/` and `hosts/stub_host/`.
   - Automatically generates hierarchical `.md` and `.html` reports in `build/reports/` (`cpu/`, `system/`, `subsystems/`, `ips/`).
"""
    write_dual("verification/verification_plan", "Verification Plan", ver_md, ip_list)
    print(f"[gen_docs] Generated synchronized .md + .html docs in {DOC_DIR} ({len(ip_list)} IPs, 7 subsystems)")


if __name__ == "__main__":
    generate_all()
