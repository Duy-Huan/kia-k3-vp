#pragma once

#include "k3x_memory_map.h"
#include "peripherals/lsio_custom/k3x_lsio_custom.h"
#include "peripherals/tsn_gmac/k3x_tsn_gmac.h"
#include "peripherals/ufs_qspi/k3x_ufs_qspi.h"
#include <vcml.h>

namespace k3x {

class k3x_connectivity_sub : public vcml::component {
public:
    vcml::sd::sdhci emmc;
    vcml::sd::card emmc_card;
    k3x_ufs_ctrl ufs;
    k3x_qspi qspi;
    vcml::generic::memory qspi_xip;
    sc_core::sc_vector<k3x_tsn_gmac> gmacs;
    k3x_usb_ctrl usb2;

    explicit k3x_connectivity_sub(const sc_core::sc_module_name& nm);
    ~k3x_connectivity_sub() override = default;

    void bind_to_bus(vcml::generic::bus& fabrix);
};

} // namespace k3x
