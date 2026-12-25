#pragma once

#include "k3x_memory_map.h"
#include "peripherals/dpu/k3x_dpu.h"
#include "peripherals/multimedia_stubs/k3x_mm_stubs.h"
#include <vcml.h>

namespace k3x {

class k3x_multimedia_sub : public vcml::component {
public:
    k3x_dpu dpu0;
    k3x_dpu dpu1;
    k3x_vpu_csi_stub vpu_csi;
    k3x_gpu_stub gpu;

    explicit k3x_multimedia_sub(const sc_core::sc_module_name& nm);
    ~k3x_multimedia_sub() override = default;

    void bind_to_bus(vcml::generic::bus& fabrix);
};

} // namespace k3x
