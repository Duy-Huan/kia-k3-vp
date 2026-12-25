#include "k3x_soc.h"
#include <iostream>

int sc_main(int argc, char** argv) {
    vcml::broker_arg arg_broker(argc, argv);
    k3x::k3x_soc soc("k3x");
    std::cout << "[k3x-vp] Initialized K3x SoC | AP Backend=" << soc.ap_host()->backend_name()
              << " (" << soc.ap_host()->num_cores() << " cores)"
              << " | RT24 Backend=" << soc.rt24_host()->backend_name() << std::endl;
    return soc.run();
}
