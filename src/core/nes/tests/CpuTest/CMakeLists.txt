include_directories(BEFORE
    ${CMAKE_CURRENT_SOURCE_DIR}/mock
    ${CMAKE_CURRENT_SOURCE_DIR}/../CommonMocks
)
include_directories(
    ../../
    ../../../
)

find_package(GTest REQUIRED)
find_package(Qt5 REQUIRED COMPONENTS Core)

add_executable(NesCpuTest
    CpuTest.cpp
    ../CommonMocks/Bus.cpp
    ../CommonMocks/Memory.cpp
    ../CommonMocks/Dma.cpp
    ../CommonMocks/Timer.cpp
    ../../Cpu.cpp
    ../../Interrupt.cpp
    ../../../Logger.cpp
    ../../../Utils.cpp
)

target_link_libraries(NesCpuTest
    GTest::gtest_main
    Qt5::Core
)

add_test(NAME NesCpuTest COMMAND NesCpuTest)
set_property(TEST NesCpuTest PROPERTY WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

add_compile_definitions("TESTING")