cmake_minimum_required(VERSION 3.20)
project(FastIntersection VERSION 0.1.0 LANGUAGES CXX)

# ============================================================================
# OPTIONS & CONFIGURATION
# ============================================================================
option(BUILD_TESTING "Build tests" ON)
option(BUILD_BENCHMARKS "Build benchmarks" ON)
option(ENABLE_SANITIZERS "Enable ASan/UBSan for debugging" OFF)
option(ENABLE_COVERAGE "Enable code coverage reporting" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compilateur flags
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Sanitizers
if(ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address -fsanitize=undefined -fno-sanitize-recover=all)
        add_link_options(-fsanitize=address -fsanitize=undefined)
    endif()
endif()

# Code Coverage
if(ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        add_compile_options(--coverage)
        add_link_options(--coverage)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-fprofile-instr-generate -fcoverage-mapping)
        add_link_options(-fprofile-instr-generate)
    endif()
endif()

# ============================================================================
# DEPENDANCES EXTERNES (FetchContent)
# ============================================================================
include(FetchContent)

# --- Google Test ---
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.15.2
    GIT_SHALLOW TRUE
)

# Pour que Google Test soit construit avec nos flags
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# --- Google Benchmark ---
if(BUILD_BENCHMARKS)
    FetchContent_Declare(
        benchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG v1.9.0
        GIT_SHALLOW TRUE
    )
    # Désactiver les tests de benchmark lui-même
    set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(benchmark)
endif()

# ============================================================================
# BIBLIOTHEQUE PRINCIPALE
# ============================================================================
add_library(fast_intersection_lib
    src/mesh_generator.cpp
)

target_include_directories(fast_intersection_lib
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(fast_intersection_lib PUBLIC cxx_std_20)

# ============================================================================
# STRATEGIES (Chaque stratégie est une bibliothèque séparée)
# ============================================================================
# Stratégie Naïve
add_library(strategy_naive
    strategies/naive_intersection.cpp
)

target_link_libraries(strategy_naive
    PUBLIC fast_intersection_lib
)

target_compile_features(strategy_naive PUBLIC cxx_std_20)

# ============================================================================
# GOOGLE TEST
# ============================================================================
if(BUILD_TESTING)
    enable_testing()

    add_executable(fast_intersection_tests
        tests/main_test.cpp
        tests/test_interval.cpp
        tests/test_mesh.cpp
        tests/test_intersection_strategies.cpp
        tests/test_properties.cpp
    )

    target_link_libraries(fast_intersection_tests
        PRIVATE
            fast_intersection_lib
            strategy_naive
            gtest_main
            gmock
    )

    include(GoogleTest)
    gtest_discover_tests(fast_intersection_tests)
endif()

# ============================================================================
# GOOGLE BENCHMARK
# ============================================================================
if(BUILD_BENCHMARKS)
    add_executable(fast_intersection_benchmarks
        benchmarks/benchmark_intersection.cpp
    )

    target_link_libraries(fast_intersection_benchmarks
        PRIVATE
            fast_intersection_lib
            strategy_naive
            benchmark::benchmark
            benchmark::benchmark_main
    )
endif()

# ============================================================================
# INSTALL & EXPORT (pour être utilisé comme sous-module)
# ============================================================================
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS fast_intersection_lib strategy_naive
    EXPORT fast_intersection_targets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT fast_intersection_targets
    FILE fast_intersection_targets.cmake
    NAMESPACE fast_intersection::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/fast_intersection
)

configure_package_config_file(
    cmake/fast_intersection-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/fast_intersection-config.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/fast_intersection
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/fast_intersection-config-version.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/fast_intersection-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/fast_intersection-config-version.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/fast_intersection
)

# ============================================================================
# OPTIONS D'AFFICHAGE
# ============================================================================
message(STATUS "Fast Intersection Configuration:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Build Testing: ${BUILD_TESTING}")
message(STATUS "  Build Benchmarks: ${BUILD_BENCHMARKS}")
message(STATUS "  Sanitizers: ${ENABLE_SANITIZERS}")
message(STATUS "  Coverage: ${ENABLE_COVERAGE}")
