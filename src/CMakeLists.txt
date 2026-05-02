add_library(riscv_to_x64_converter
    converter.cpp
    riscv_decoder.cpp
    x64_encoder.cpp
    elf_parser.cpp
    elf_generator.cpp
    address_mapper.cpp
    syscall_converter.cpp
)

target_include_directories(riscv_to_x64_converter
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

add_executable(riscv_to_x64_converter_cli main.cpp)
target_link_libraries(riscv_to_x64_converter_cli PRIVATE riscv_to_x64_converter)
set_target_properties(riscv_to_x64_converter_cli PROPERTIES OUTPUT_NAME "riscv2x64")
