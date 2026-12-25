# RCPU Subsystem (Always-On RT24 Real-Time Domain)

Encapsulated in `platform/subsystems/rcpu_sub/` as an independent `vcml::component`:

- **Window:** `0x1800_0000` (16 MB), containing RT24 Local SRAM (256 KB), Local PLIC, Local CLINT, 6× R_UART, 36× R_GPIO, 2× R_I2C (Virtual PMIC), 2× R_SPI (Virtual IMU), 5× R_CAN-FD, R_GMAC, and Always-On Wakeup/PWM/I2S/eSPI.
- **OS Target:** ZephyrOS (`zephyr_rt24.elf`) communicating with AP via Mailbox (`0x1001_0000`) & Hardware Spinlock (`0x1002_0000`).
