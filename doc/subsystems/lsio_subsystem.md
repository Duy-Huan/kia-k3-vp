# Low Speed I/O (LSIO) Subsystem

Encapsulated in `platform/subsystems/lsio_sub/` behind APB bridge `0x1200_0000` (16 MB):

- **VCML Built-ins:** 11× `vcml::serial::uart`, 4× `vcml::spi::ocspi`, 7× `vcml::i2c::ocores`, 2× `vcml::sd::sdhci`, 5× `vcml::gpio::mmgpio` (132 active pins).
- **Custom Standard IPs:** 5× `k3x_canfd`, 6× `k3x_i2s` (dw_i2s), 20× `k3x_pwm` (OpenTitan pwm), 2× `k3x_ir_rx` (NEC), `k3x_espi` (Intel eSPI).
