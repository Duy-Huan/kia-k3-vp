cmake_minimum_required(VERSION 3.20)
project(k3x_vp VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# CPU Host Backend selection (strictly link-time; NEVER use #ifdef in k3x_soc.cpp)
set(K3X_CPU_BACKEND "STUB" CACHE STRING "CPU host backend: STUB | OCX | REMOTE_PORT | GEM5")
set_property(CACHE K3X_CPU_BACKEND PROPERTY STRINGS STUB OCX REMOTE_PORT GEM5)

option(K3X_ENABLE_ASAN "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(K3X_ENABLE_COVERAGE "Enable gcov code coverage instrumentation" OFF)
option(K3X_BUILD_VERIFY "Build verify/ unit, subsystem, system, and regression targets" ON)

# Locate SystemC, MWR, VCML, OpenSSL (100% offline inside k3x-vp-env container)
find_package(SystemCLanguage REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SLIRP QUIET slirp)

set(VCML_ROOT "$ENV{VCML_HOME}")
if(NOT VCML_ROOT)
    set(VCML_ROOT "/opt/k3x-sdk/vcml")
endif()

add_library(k3x_vcml_sdk INTERFACE)
target_include_directories(k3x_vcml_sdk SYSTEM INTERFACE
    "${VCML_ROOT}/include"
)
target_compile_definitions(k3x_vcml_sdk INTERFACE
    SC_INCLUDE_DYNAMIC_PROCESSES
    SC_DISABLE_API_VERSION_CHECK
)
target_link_libraries(k3x_vcml_sdk INTERFACE
    "${VCML_ROOT}/lib/libvcml.a"
    "${VCML_ROOT}/lib/libmwr.a"
    SystemC::systemc
    elf
    ${SLIRP_LIBRARIES}
    Threads::Threads
    dl
)

# Auto-generate specs headers into build/generated/
set(K3X_GEN_DIR "${CMAKE_SOURCE_DIR}/build/generated")
execute_process(
    COMMAND python3 "${CMAKE_SOURCE_DIR}/scripts/gen_specs.py"
    RESULT_VARIABLE GEN_SPECS_RES
)
if(NOT GEN_SPECS_RES EQUAL 0)
    message(FATAL_ERROR "Failed to generate specs headers via scripts/gen_specs.py")
endif()

# Common compile flags interface
add_library(k3x_build_flags INTERFACE)
target_compile_options(k3x_build_flags INTERFACE
    -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers
)

if(K3X_ENABLE_ASAN)
    target_compile_options(k3x_build_flags INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g)
    target_link_options(k3x_build_flags INTERFACE -fsanitize=address,undefined)
endif()

if(K3X_ENABLE_COVERAGE)
    target_compile_options(k3x_build_flags INTERFACE --coverage -O0 -g -fno-inline -fno-elide-constructors)
    target_link_options(k3x_build_flags INTERFACE --coverage)
endif()

# ------------------------------------------------------------------------------
# Platform Peripherals & Subsystems (100% independent of CPU backend)
# ------------------------------------------------------------------------------
add_library(k3x_peripherals STATIC
    platform/peripherals/aia/k3x_aia.cpp
    platform/peripherals/mailbox/k3x_mailbox.cpp
    platform/peripherals/spinlock/k3x_spinlock.cpp
    platform/peripherals/dma/k3x_dma.cpp
    platform/peripherals/pmu/k3x_pmu.cpp
    platform/peripherals/ciphers/k3x_ciphers.cpp
    platform/peripherals/dpu/k3x_dpu.cpp
    platform/peripherals/multimedia_stubs/k3x_mm_stubs.cpp
    platform/peripherals/iommu/k3x_iommu.cpp
    platform/peripherals/ucie/k3x_ucie.cpp
    platform/peripherals/phy_stubs/k3x_phy_stubs.cpp
    platform/peripherals/ufs_qspi/k3x_ufs_qspi.cpp
    platform/peripherals/tsn_gmac/k3x_tsn_gmac.cpp
    platform/peripherals/lsio_custom/k3x_lsio_custom.cpp
)
target_include_directories(k3x_peripherals PUBLIC
    "${CMAKE_SOURCE_DIR}/platform"
    "${CMAKE_SOURCE_DIR}/hosts/include"
    "${K3X_GEN_DIR}"
)
target_link_libraries(k3x_peripherals PUBLIC
    k3x_vcml_sdk
    OpenSSL::Crypto
    k3x_build_flags
)

add_library(k3x_subsystems STATIC
    platform/subsystems/sysctl_sub/k3x_sysctl_sub.cpp
    platform/subsystems/lsio_sub/k3x_lsio_sub.cpp
    platform/subsystems/connectivity_sub/k3x_connectivity_sub.cpp
    platform/subsystems/multimedia_sub/k3x_multimedia_sub.cpp
    platform/subsystems/hsio_sub/k3x_hsio_sub.cpp
    platform/subsystems/rcpu_sub/k3x_rcpu_sub.cpp
)
target_link_libraries(k3x_subsystems PUBLIC k3x_peripherals)

add_library(k3x_soc_lib STATIC
    platform/soc/k3x_soc.cpp
)
target_link_libraries(k3x_soc_lib PUBLIC k3x_subsystems)

# ------------------------------------------------------------------------------
# CPU Host Backend Library (Link-time selection via K3X_CPU_BACKEND)
# ------------------------------------------------------------------------------
if(K3X_CPU_BACKEND STREQUAL "STUB")
    add_library(k3x_host_backend STATIC
        hosts/stub_host/k3x_stub_host.cpp
    )
    target_include_directories(k3x_host_backend PUBLIC
        "${CMAKE_SOURCE_DIR}/hosts/include"
        "${CMAKE_SOURCE_DIR}/hosts/stub_host"
    )
    target_link_libraries(k3x_host_backend PUBLIC k3x_vcml_sdk k3x_build_flags)

elseif(K3X_CPU_BACKEND STREQUAL "OCX")
    add_library(k3x_host_backend STATIC
        hosts/qemu_ocx/k3x_qemu_ocx_host.cpp
    )
    target_include_directories(k3x_host_backend PUBLIC
        "${CMAKE_SOURCE_DIR}/hosts/include"
        "${CMAKE_SOURCE_DIR}/hosts/qemu_ocx"
        "${K3X_GEN_DIR}"
    )
    target_link_libraries(k3x_host_backend PUBLIC k3x_vcml_sdk k3x_build_flags)

elseif(K3X_CPU_BACKEND STREQUAL "REMOTE_PORT")
    set(RP_HOME "$ENV{LIBSYSTEMCTLM_SOC_HOME}")
    if(NOT RP_HOME)
        set(RP_HOME "/opt/k3x-sdk/libsystemctlm-soc")
    endif()
    add_library(k3x_rp_ats STATIC
        "${RP_HOME}/include/libremote-port/remote-port-tlm-ats.cc"
    )
    target_include_directories(k3x_rp_ats PRIVATE
        "${RP_HOME}/include"
        "${RP_HOME}/include/libremote-port"
    )
    target_link_libraries(k3x_rp_ats PUBLIC k3x_vcml_sdk)

    add_library(k3x_host_backend STATIC
        hosts/qemu_remoteport/k3x_qemu_rp_host.cpp
    )
    target_include_directories(k3x_host_backend PUBLIC
        "${CMAKE_SOURCE_DIR}/hosts/include"
        "${CMAKE_SOURCE_DIR}/hosts/qemu_remoteport"
        "${RP_HOME}/include"
        "${RP_HOME}/include/libremote-port"
        "${K3X_GEN_DIR}"
    )
    target_link_libraries(k3x_host_backend PUBLIC
        k3x_vcml_sdk
        "${RP_HOME}/lib/libsystemctlm-soc.a"
        k3x_rp_ats
        k3x_build_flags
    )

elseif(K3X_CPU_BACKEND STREQUAL "GEM5")
    add_library(k3x_host_backend STATIC
        hosts/gem5_tlm/k3x_gem5_tlm_host.cpp
    )
    set(GEM5_SDK "$ENV{GEM5_HOME}")
    if(NOT GEM5_SDK)
        set(GEM5_SDK "/opt/k3x-sdk/gem5")
    endif()
    target_include_directories(k3x_host_backend PUBLIC
        "${CMAKE_SOURCE_DIR}/hosts/include"
        "${CMAKE_SOURCE_DIR}/hosts/gem5_tlm"
        "${GEM5_SDK}/include"
        "${K3X_GEN_DIR}"
    )
    target_link_libraries(k3x_host_backend PUBLIC
        k3x_vcml_sdk
        k3x_build_flags
    )

else()
    message(FATAL_ERROR "Unsupported K3X_CPU_BACKEND: ${K3X_CPU_BACKEND}")
endif()

# Top-level Virtual Platform Executable
add_executable(k3x_vp platform/soc/main.cpp)
target_link_libraries(k3x_vp PRIVATE k3x_soc_lib k3x_host_backend)

# ------------------------------------------------------------------------------
# Verification Tree (verify/)
# ------------------------------------------------------------------------------
if(K3X_BUILD_VERIFY)
    enable_testing()
    add_subdirectory(verify)
endif()
