# K3x Management Unit (PMU, Clock/PLL, Reset, SP805 WDOG, T-Sensor)

- **IP Key:** `pmu`
- **Subsystem:** `sysctl_sub`
- **Base Address:** `0x10000000`
- **Authoritative Standard Reference:** OpenTitan pwrmgr/clkmgr/rstmgr + ARM PrimeCell SP805 Watchdog Specification
- **Unit Test Directory (TDD):** `verify/unit/pmu/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `PWR_CTRL` | `0x0000` | 32-bit | `RW` | `0x0000003F` | Power domain enable bits: [0]=ClA, [1]=ClB, [2]=ClC, [3]=ClD, [4]=MM, [5]=HSIO |
| `PWR_STAT` | `0x0004` | 32-bit | `RO` | `0x0000003F` | Active power domain status mirror |
| `PLL_CFG` | `0x0010` | 32-bit | `RW` | `0x0000002A` | Main PLL multiplier (x 24MHz XTALOSC, default 42 => 1008 MHz) |
| `PLL_STAT` | `0x0014` | 32-bit | `RO` | `0x00000003` | Bit0: XTAL_24M_RDY; Bit1: PLL_LOCKED (stub returns locked immediately) |
| `RST_CTRL` | `0x0020` | 32-bit | `RW` | `0x00000000` | Subsystem soft reset request bits (Bit0: AP pulse, Bit1: HSIO, Bit2: MM) |
| `RST_CAUSE` | `0x0024` | 32-bit | `W1C` | `0x00000001` | Bit0: POR; Bit1: SW_RST; Bit2: WDOG_RST; Bit3: THERMAL_RST |
| `TSENS_CTRL` | `0x0040` | 32-bit | `RW` | `0x00000001` | Bit0: EN; Bits[15:8]: Thermal trip threshold in degC (default 95C = 0x5F via init) |
| `TSENS_DATA` | `0x0044` | 32-bit | `RW` | `0x0000002D` | Current die temperature in degC (default 45C; writable for VSP thermal injection) |
| `TSENS_THRESH` | `0x0048` | 32-bit | `RW` | `0x0000005F` | Thermal trip threshold in degC (default 95C) |
| `PMU_IRQ_STAT` | `0x0050` | 32-bit | `W1C` | `0x00000000` | Bit0: Thermal trip IRQ; Bit1: Power transition done IRQ |
| `WDOG_LOAD` | `0x0100` | 32-bit | `RW` | `0xFFFFFFFF` | ARM SP805 Watchdog Load Value |
| `WDOG_VALUE` | `0x0104` | 32-bit | `RO` | `0xFFFFFFFF` | ARM SP805 Watchdog Current Counter Value |
| `WDOG_CTRL` | `0x0108` | 32-bit | `RW` | `0x00000000` | Bit0: INTEN; Bit1: RESEN |
| `WDOG_INTCLR` | `0x010C` | 32-bit | `WO` | `0x00000000` | Write any value to clear WDOG IRQ and reload counter |
| `WDOG_RIS` | `0x0110` | 32-bit | `RO` | `0x00000000` | Bit0: Raw WDOG interrupt status |
| `WDOG_LOCK` | `0x01C0` | 32-bit | `RW` | `0x00000000` | Write 0x1ACCE551 to unlock; read returns 0=unlocked, 1=locked |
