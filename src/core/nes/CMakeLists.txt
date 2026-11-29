target_sources(zlemu_core
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Cpu.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Memory.cpp
)

add_subdirectory(tests)