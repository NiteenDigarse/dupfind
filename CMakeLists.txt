
cmake_minimum_required(VERSION 3.20)

project(dupfind
    VERSION 1.0.0
    DESCRIPTION "Cross-platform duplicate file finder"
    LANGUAGES CXX
)

find_package(OpenSSL REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Main application
add_executable(dupfind
    src/main.cpp
)

target_include_directories(dupfind
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(dupfind
    PRIVATE
        OpenSSL::Crypto
)

target_compile_definitions(dupfind
    PRIVATE
        DUPFIND_VERSION="${PROJECT_VERSION}"
)

# Automated testing
include(CTest)

if(BUILD_TESTING)

    # Existing test suite (11 tests)
    add_executable(dupfind_tests
        tests/test_main.cpp
        src/main.cpp
    )

    target_include_directories(dupfind_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(dupfind_tests
        PRIVATE
            OpenSSL::Crypto
    )

    target_compile_definitions(dupfind_tests
        PRIVATE
            DUPFIND_TESTING
    )

    add_test(
        NAME dupfind_tests
        COMMAND dupfind_tests
    )

    # Advanced test suite (9 tests)
    add_executable(dupfind_advanced_tests
        tests/test_advanced.cpp
        src/main.cpp
    )

    target_include_directories(dupfind_advanced_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(dupfind_advanced_tests
        PRIVATE
            OpenSSL::Crypto
    )

    target_compile_definitions(dupfind_advanced_tests
        PRIVATE
            DUPFIND_TESTING
    )

    add_test(
        NAME dupfind_advanced_tests
        COMMAND dupfind_advanced_tests
    )

endif()


# Performance Benchmark
add_executable(dupfind_benchmark
    benchmarks/benchmark.cpp
    src/main.cpp
)

target_include_directories(dupfind_benchmark
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(dupfind_benchmark
    PRIVATE
        OpenSSL::Crypto
)

target_compile_definitions(dupfind_benchmark
    PRIVATE
        DUPFIND_TESTING
        DUPFIND_VERSION="${PROJECT_VERSION}"
)
