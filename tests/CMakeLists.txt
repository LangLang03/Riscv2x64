find_package(GTest QUIET)

if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(converter_tests
    test_converter.cpp
    test_elf_parser.cpp
    test_address_mapper.cpp
    test_syscall_converter.cpp
    test_integration.cpp
    test_performance.cpp
)

target_link_libraries(converter_tests
    PRIVATE
        riscv_to_x64_converter
        GTest::gtest
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(converter_tests)

add_executable(elf_generator_test
    test_elf_generator.cpp
)

target_link_libraries(elf_generator_test
    PRIVATE
        riscv_to_x64_converter
)
