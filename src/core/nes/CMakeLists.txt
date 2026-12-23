target_sources(zlemu_core
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Bus.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Cartridge.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Cpu.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dma.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Emulator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Input.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Interrupt.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Memory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Ppu.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Timer.cpp
)

add_subdirectory(tests)