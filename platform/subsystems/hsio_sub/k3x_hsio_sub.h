#pragma once

#include "k3x_memory_map.h"
#include "peripherals/iommu/k3x_iommu.h"
#include "peripherals/lsio_custom/k3x_lsio_custom.h"
#include "peripherals/phy_stubs/k3x_phy_stubs.h"
#include "peripherals/ucie/k3x_ucie.h"
#include <vcml.h>

namespace k3x {

class k3x_hsio_sub : public vcml::component {
public:
    k3x_iommu iommu;
    vcml::pci::host pcie;
    k3x_usb_ctrl usb3;
    k3x_ucie_bridge ucie;
    k3x_phy_stubs phy_stubs;

    explicit k3x_hsio_sub(const sc_core::sc_module_name& nm);
    ~k3x_hsio_sub() override = default;

    void bind_to_bus(vcml::generic::bus& fabrix);
};

} // namespace k3x
