# Multimedia & Display Subsystem

Encapsulated in `platform/subsystems/multimedia_sub/`:

- **DPU0 & DPU1 (`k3x_dpu`):** `0x1600_0000` & `0x1600_4000`, DMA framebuffer scanout + VSYNC IRQ.
- **VPU 4K & 4× MIPI-CSI (`k3x_vpu_csi_stub`):** `0x1601_0000`, decode/encode job & frame-injector IRQ.
- **GPU (`k3x_gpu_stub`):** `0x1602_0000`, job-submit & completion IRQ stub.
