#include "k3x_multimedia_sub.h"

namespace k3x {

using namespace k3x::memmap;

k3x_multimedia_sub::k3x_multimedia_sub(const sc_core::sc_module_name& nm)
    : vcml::component(nm), dpu0("dpu0"), dpu1("dpu1"), vpu_csi("vpu_csi"), gpu("gpu") {
    clk.bind(dpu0.clk);
    clk.bind(dpu1.clk);
    clk.bind(vpu_csi.clk);
    clk.bind(gpu.clk);

    rst.bind(dpu0.rst);
    rst.bind(dpu1.rst);
    rst.bind(vpu_csi.rst);
    rst.bind(gpu.rst);
}

void k3x_multimedia_sub::bind_to_bus(vcml::generic::bus& fabrix) {
    fabrix.bind(dpu0.dma_out);
    fabrix.bind(dpu1.dma_out);
    fabrix.bind(dpu0.in, DPU0_BASE, DPU0_END);
    fabrix.bind(dpu1.in, DPU1_BASE, DPU1_END);
    fabrix.bind(vpu_csi.in, VPU_CSI_BASE, VPU_CSI_END);
    fabrix.bind(gpu.in, GPU_BASE, GPU_END);
}

} // namespace k3x
