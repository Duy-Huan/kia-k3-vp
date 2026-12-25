#pragma once
// Shared SystemC + GoogleTest runner for K3x VP verification (Unit / Subsystem / System /
// Regression) All TLM non-debug accesses execute inside a proper SystemC SC_THREAD as required by
// VCML.

#include <functional>
#include <gtest/gtest.h>
#include <systemc>
#include <vcml.h>

namespace k3x::test {

class sc_thread_runner : public sc_core::sc_module {
public:
    SC_HAS_PROCESS(sc_thread_runner);

    sc_thread_runner(const sc_core::sc_module_name& nm, std::function<void()> fn)
        : sc_core::sc_module(nm), m_fn(std::move(fn)) {
        SC_THREAD(entry);
    }

private:
    std::function<void()> m_fn;
    void entry() {
        m_fn();
        sc_core::sc_stop();
    }
};

inline void run_in_sc_thread(std::function<void()> fn) {
    sc_thread_runner runner("k3x_test_runner", std::move(fn));
    sc_core::sc_start();
}

// Deterministic test harness for any single vcml::peripheral with a TLM target socket
class peripheral_harness : public vcml::component {
public:
    vcml::generic::clock clk_src;
    vcml::generic::reset rst_src;
    vcml::tlm_initiator_socket out;
    vcml::gpio_target_array<> irq_in;
    vcml::clk_target_socket clk_mon;
    vcml::gpio_target_socket rst_mon;

    explicit peripheral_harness(const sc_core::sc_module_name& nm)
        : vcml::component(nm), clk_src("clk_src", 100 * vcml::MHz), rst_src("rst_src"), out("out"),
          irq_in("irq_in"), clk_mon("clk_mon"), rst_mon("rst_mon") {
        clk_src.clk.bind(clk);
        rst_src.rst.bind(rst);
    }

    void before_end_of_elaboration() override {
        vcml::component::before_end_of_elaboration();
        if (!clk_mon.is_bound()) {
            clk_mon.stub();
        }
        if (!rst_mon.is_bound()) {
            rst_mon.stub();
        }
    }

    bool read32(uint64_t addr, uint32_t& val) {
        val = 0;
        return out.readw(addr, val) == tlm::TLM_OK_RESPONSE;
    }

    bool write32(uint64_t addr, uint32_t val) {
        return out.writew(addr, val) == tlm::TLM_OK_RESPONSE;
    }

    uint32_t rd(uint64_t addr) {
        uint32_t v = 0;
        EXPECT_TRUE(read32(addr, v)) << "Read failed at 0x" << std::hex << addr;
        return v;
    }

    void wr(uint64_t addr, uint32_t val) {
        EXPECT_TRUE(write32(addr, val)) << "Write failed at 0x" << std::hex << addr;
    }

    void pulse_reset() {
        rst_src.rst.pulse();
        sc_core::wait(1, sc_core::SC_US);
    }
};

} // namespace k3x::test

// Standard sc_main entry point shared by all GoogleTest binaries
#define K3X_SC_GTEST_MAIN()                                                                        \
    int sc_main(int argc, char** argv) {                                                           \
        ::testing::InitGoogleTest(&argc, argv);                                                    \
        return RUN_ALL_TESTS();                                                                    \
    }
