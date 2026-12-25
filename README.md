# K3x Series AI CPU Virtual Platform (`k3x-vp`)

> **Pre-RTL SW/HW Co-Design & Early Architecture Evaluation Virtual Platform**
> Built on **SystemC + MachineWare VCML + QEMU (Option A & Option B) + gem5 TLM-2.0 (Classic & Ruby) + ZephyrOS**, packaged inside a **single Rocky Linux 9 Rootless Podman container (`k3x-vp-env`)**.

---

## 1. Tổng quan Kiến trúc & Mục đích

`k3x-vp` mô phỏng trọn bộ SoC **K3x Series AI CPU** theo đặc tả chuẩn chỉ đọc tại [`golden_spec/k3x_systemc_vcml_qemu_architecture.html`](golden_spec/k3x_systemc_vcml_qemu_architecture.html) nhằm giải quyết 2 bài toán cốt lõi **trước khi có RTL**:

1. **QEMU Host (`option-a-ocx` & `option-b-rp`) — Đánh giá tương thích HW/SW (SW/HW Co-Design):**
   - Chạy firmware bare-metal và **ZephyrOS** trên cả **AP 6 nhân (2× X100 + 4× A100)** và **RT24 Always-On Core**.
   - Kiểm chứng bản đồ bộ nhớ 64-bit, RISC-V AIA (`APLIC` + `IMSIC`), Mailbox AP↔RT24, Hardware Spinlock, System DMA, OpenSSL-backed Ciphers (AES/SM4/SHA-256/SM3/TRNG/Efuse), IOMMU, PCIe 3.0, UCIe 64GB/s, UFS 2.2, QSPI, 3× GMAC TSN (PTP), DPU0/1 và LSIO.
2. **gem5 Host (`gem5-tlm` qua `--option classic|ruby|both`) — Đánh giá kiến trúc sớm qua `stats.txt`:**
   - Mô phỏng dị thể **2× X100 (`RiscvO3CPU`, 64KB L1, 4MB L2)** + **4× A100 (`RiscvMinorCPU`, 32KB L1, 1MB L2)** kết nối VCML qua chuẩn TLM-2.0 (`Gem5ToTlmBridge64`).
   - Đo lường tự động từ `stats.txt`: **Thông lượng BUS (MB/s)**, **Tranh chấp tài nguyên (Blocked Cycles / DRAM Queue Latency)**, **Coherent Caches & Cache Mismatch / Snoop & Directory Traffic**, **IPC** và **CPC (CPI)**.

---

## 2. Cấu trúc Repository

| Thư mục / Tệp | Vai trò |
|---|---|
| `golden_spec/` | Đặc tả kiến trúc gốc dạng HTML (CHỈ ĐỌC, kiểm tra SHA256 tự động). |
| `upgrade/` | Lịch sử kế hoạch triển khai theo version (`upgrade/1.0.0.md`). |
| `specs/` | Single Source of Truth (`memory_map.yaml`, `irq_routing.yaml`, `registers/*.yaml`). |
| `doc/` | Tài liệu phân tầng sinh song song **`.md` và `.html`** (`doc/index.html`, `architecture/`, `subsystems/`, `ips/`, `verification/`). |
| `platform/` | Toàn bộ IP (`peripherals/`), 6 phân hệ (`subsystems/`) và `soc/k3x_soc.*` (100% độc lập CPU backend). |
| `hosts/` | Giao diện `k3x_cpu_host.h` cùng 4 backend link-time: `stub_host`, `qemu_ocx`, `qemu_remoteport`, `gem5_tlm`. |
| `sw/` | BootROM (`bootrom/`), Smoke/Arch Benchmark (`smoke/`), Device Tree (`dts/`), và **ZephyrOS Co-Design Suite** (`zephyr/`). |
| `verify/` | Toàn bộ kiểm thử phân tầng 4 lớp (`unit/<ip>/` → `subsystem/` → `system/` → `integration/`) + `regression/` + script Coverage 100% & Regression. |
| `containers/Containerfile` | **1 container duy nhất** (`localhost/k3x-vp-env:latest`) chứa toàn bộ SDK (Rocky Linux 9). |
| `build/` *(gitignored)* | Toàn bộ đầu ra build, generated headers (`build/generated/`), test artifacts (`build/artifacts/`), `build/m5out/`, và **báo cáo phân cấp `.md` + `.html` (`build/reports/`)**. |

---

## 3. Luật Zero Host Pollution & `podman-mnt`

> **BẮT BUỘC:** Không cài đặt hay chạy bất kỳ công cụ biên dịch/kiểm thử nào trực tiếp trên máy Host.
> Trên máy trạm này, mọi script tự động ưu tiên **`podman-mnt`** thay cho `podman` để lưu layer container trên phân vùng dung lượng lớn `/mnt/nvme1n1p1` (tránh đầy ổ cứng hệ thống).

Kích hoạt Git hooks bảo vệ nhánh & hygiene (chạy 1 lần trên Host):

```bash
git config core.hooksPath .githooks
```

---

## 4. Hướng dẫn chạy cụ thể từng Kịch bản

### Kịch bản 1: Build & Export/Load 1 Container duy nhất (`k3x-vp-env`)

```bash
# Build 1 container duy nhất bằng podman-mnt
./scripts/build_container.sh --jobs 8

# Xuất 1 file tarball nén zstd + SHA256 để copy lên server công ty (air-gapped)
./scripts/build_container.sh --tag v1.0.0 --export

# Nạp container trên server công ty không có Internet:
zstd -dc release/containers/k3x-vp-env-v1.0.0.tar.zst | podman load
```

### Kịch bản 2: Sinh C++ Specs Headers & Đồng bộ Tài liệu phân tầng `doc/` (`.md` + `.html`)

```bash
./scripts/podman_exec.sh python3 scripts/gen_specs.py
./scripts/podman_exec.sh python3 scripts/gen_docs.py
# Mở doc/index.html hoặc doc/architecture/memory_map_io.html trên trình duyệt để xem kiến trúc & Memory Map IO.
```

### Kịch bản 3: Kiểm thử phân tầng 4 cấp trong `verify/` (ASan + UBSan)

```bash
# Tầng 1: Unit Test cho từng IP (15 IP suites)
./scripts/podman_exec.sh cmake --preset unit-test
./scripts/podman_exec.sh cmake --build --preset unit-test
./scripts/podman_exec.sh ctest --preset unit-test --output-on-failure

# Chạy riêng Unit Test của 1 IP cụ thể (ví dụ AIA hoặc Mailbox):
./scripts/podman_exec.sh ctest --preset unit-test -R unit_aia --output-on-failure

# Tầng 2: Subsystem Test (6 phân hệ độc lập)
./scripts/podman_exec.sh cmake --preset subsystem-test
./scripts/podman_exec.sh cmake --build --preset subsystem-test
./scripts/podman_exec.sh ctest --preset subsystem-test --output-on-failure

# Tầng 3: System Test (toàn SoC k3x_soc ghép nối)
./scripts/podman_exec.sh cmake --preset system-test
./scripts/podman_exec.sh cmake --build --preset system-test
./scripts/podman_exec.sh ctest --preset system-test --output-on-failure
```

### Kịch bản 4: Đo Coverage 100% & Chạy Full Regression Suite (tự động sinh `build/reports/`)

```bash
# Kiểm định cứng 100.0% Line & Function Coverage + sinh báo cáo .md & .html
./scripts/podman_exec.sh ./verify/scripts/run_coverage.sh --min-line 100 --min-func 100

# Chạy toàn bộ Regression Suite (Unit -> Subsystem -> System -> 100% Coverage -> Integration)
./scripts/podman_exec.sh ./verify/scripts/run_regression.sh
```

Toàn bộ báo cáo được sinh tự động song song **`.md` và `.html`** theo cấu trúc phân cấp tại:
- `build/reports/index.html` / `index.md` — Dashboard tổng hợp
- `build/reports/cpu/` — QEMU Co-Design, gem5 Classic, gem5 Ruby, và bảng so sánh Classic vs Ruby
- `build/reports/system/` — System Test, Master Regression Summary, Coverage 100% (`coverage.xml`)
- `build/reports/subsystems/` — Báo cáo riêng từng phân hệ (`rcpu`, `sysctl`, `hsio`, `connectivity`, `lsio`, `multimedia`)
- `build/reports/ips/` — Báo cáo Unit Test + 100% Coverage cho từng IP

### Kịch bản 5: Tự tạo Test Artifacts & Chạy QEMU SW/HW Co-Design (Option A & Option B + ZephyrOS)

```bash
# Tự tạo toàn bộ test artifacts (bootrom.bin, k3x_smoke.elf, k3x-vp.dtb, zephyr_ap.elf, zephyr_rt24.elf, disk images)
./scripts/podman_exec.sh ./scripts/build_test_artifacts.sh

# Chạy QEMU Option A (In-Process OCX/DMI + ZephyrOS AP 6 nhân)
./scripts/podman_exec.sh ./scripts/run_option_a.sh --headless --timeout 60

# Chạy QEMU Option B (Out-of-Process libsystemctlm-soc Remote-Port + ZephyrOS AP & RT24)
./scripts/podman_exec.sh ./scripts/run_option_b.sh --headless --timeout 60
```

### Kịch bản 6: Đánh giá kiến trúc sớm trước RTL bằng gem5 (`--option classic|ruby|both`)

```bash
# Chạy gem5 với Classic CoherentXBar (MOESI snooping)
./scripts/podman_exec.sh ./scripts/run_gem5.sh --option classic

# Chạy gem5 với Ruby MESI_Three_Level (Directory-based coherence)
./scripts/podman_exec.sh ./scripts/run_gem5.sh --option ruby

# Chạy cả 2 chế độ và tự động sinh bảng so sánh tại build/reports/cpu/gem5_comparison_report.html
./scripts/podman_exec.sh ./scripts/run_gem5.sh --option both
```

### Kịch bản 7: Chạy trọn bộ 6 cổng CI/CD cục bộ & Quy trình Release

```bash
# Chạy đủ 6 cổng CI/CD trước khi push lên nhánh dev
./scripts/ci_gate.sh --all

# [Chỉ dành cho Agent nhánh main] Tạo bản phát hành SemVer & bundle triển khai:
./scripts/release.sh v1.0.0 --export-container
```
