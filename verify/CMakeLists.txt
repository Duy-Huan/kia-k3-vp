find_package(GTest REQUIRED)

function(k3x_add_test TARGET_NAME LABEL SRC_FILE)
    add_executable(${TARGET_NAME} ${SRC_FILE})
    target_include_directories(${TARGET_NAME} PRIVATE
        "${CMAKE_SOURCE_DIR}/verify/common"
        "${CMAKE_SOURCE_DIR}/platform"
        "${CMAKE_SOURCE_DIR}/hosts/include"
        "${CMAKE_SOURCE_DIR}/hosts/stub_host"
        "${CMAKE_SOURCE_DIR}/build/generated"
    )
    target_link_libraries(${TARGET_NAME} PRIVATE
        k3x_soc_lib
        k3x_host_backend
        GTest::gtest
    )
    add_test(NAME ${TARGET_NAME} COMMAND ${TARGET_NAME})
    set_tests_properties(${TARGET_NAME} PROPERTIES LABELS "${LABEL}")
endfunction()

# Tier 1: Unit Tests (dedicated directory per IP)
k3x_add_test(unit_aia              unit unit/aia/test_aia.cpp)
k3x_add_test(unit_mailbox          unit unit/mailbox/test_mailbox.cpp)
k3x_add_test(unit_spinlock         unit unit/spinlock/test_spinlock.cpp)
k3x_add_test(unit_dma              unit unit/dma/test_dma.cpp)
k3x_add_test(unit_pmu              unit unit/pmu/test_pmu.cpp)
k3x_add_test(unit_ciphers          unit unit/ciphers/test_ciphers.cpp)
k3x_add_test(unit_dpu              unit unit/dpu/test_dpu.cpp)
k3x_add_test(unit_multimedia_stubs unit unit/multimedia_stubs/test_mm_stubs.cpp)
k3x_add_test(unit_iommu            unit unit/iommu/test_iommu.cpp)
k3x_add_test(unit_ucie             unit unit/ucie/test_ucie.cpp)
k3x_add_test(unit_phy_stubs        unit unit/phy_stubs/test_phy_stubs.cpp)
k3x_add_test(unit_ufs_qspi         unit unit/ufs_qspi/test_ufs_qspi.cpp)
k3x_add_test(unit_tsn_gmac         unit unit/tsn_gmac/test_tsn_gmac.cpp)
k3x_add_test(unit_lsio_custom      unit unit/lsio_custom/test_lsio_custom.cpp)
k3x_add_test(unit_memory_map       unit unit/memory_map/test_memory_map.cpp)

# Tier 2: Subsystem Tests
k3x_add_test(subsystem_sysctl       subsystem subsystem/sysctl_sub/test_sysctl_sub.cpp)
k3x_add_test(subsystem_lsio         subsystem subsystem/lsio_sub/test_lsio_sub.cpp)
k3x_add_test(subsystem_connectivity subsystem subsystem/connectivity_sub/test_connectivity_sub.cpp)
k3x_add_test(subsystem_multimedia   subsystem subsystem/multimedia_sub/test_multimedia_sub.cpp)
k3x_add_test(subsystem_hsio         subsystem subsystem/hsio_sub/test_hsio_sub.cpp)
k3x_add_test(subsystem_rcpu         subsystem subsystem/rcpu_sub/test_rcpu_sub.cpp)

# Tier 3: System Tests (Full k3x_soc)
k3x_add_test(system_soc_flows       system system/test_soc_flows.cpp)

# Regression Suite (Golden reset values & protocol edge-cases)
k3x_add_test(regression_golden      regression regression/test_reg_reset_golden.cpp)
