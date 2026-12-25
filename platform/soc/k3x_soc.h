#pragma once

#include "k3x_cpu_host.h"
#include "k3x_memory_map.h"
#include "subsystems/connectivity_sub/k3x_connectivity_sub.h"
#include "subsystems/hsio_sub/k3x_hsio_sub.h"
#include "subsystems/lsio_sub/k3x_lsio_sub.h"
#include "subsystems/multimedia_sub/k3x_multimedia_sub.h"
#include "subsystems/rcpu_sub/k3x_rcpu_sub.h"
#include "subsystems/sysctl_sub/k3x_sysctl_sub.h"
#include <memory>
#include <vcml.h>

namespace k3x {

class k3x_soc : public vcml::system {
public:
    vcml::generic::clock clk_24m;
    vcml::generic::clock clk_fabrix;
    vcml::generic::reset rst;

    vcml::generic::bus fabrix;

    vcml::generic::memory boot_rom;
    vcml::generic::memory int_sram;
    vcml::generic::memory tcm_c;
    vcml::generic::memory tcm_d;
    vcml::generic::memory lpddr;

    k3x_sysctl_sub sysctl;
    k3x_lsio_sub lsio;
    k3x_connectivity_sub conn;
    k3x_multimedia_sub mm;
    k3x_hsio_sub hsio;
    k3x_rcpu_sub rcpu;

    explicit k3x_soc(const sc_core::sc_module_name& nm);
    ~k3x_soc() override = default;

    k3x_cpu_host* ap_host();
    k3x_cpu_host* rt24_host();

private:
    std::unique_ptr<k3x_cpu_host> m_ap_host;
    std::unique_ptr<k3x_cpu_host> m_rt24_host;
};

} // namespace k3x
