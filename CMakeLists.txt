cmake_minimum_required(VERSION 3.14)
project(FluxVis VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(FLUXVIS_BUILD_TESTS "Build FluxVis unit tests" ON)
option(FLUXVIS_ENABLE_SANITIZERS "Enable ASan + UBSan (GCC/Clang)" OFF)

if(FLUXVIS_ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

add_library(fluxvis_core STATIC
    src/core/io.cpp
)
add_library(FluxVis::core ALIAS fluxvis_core)
target_include_directories(fluxvis_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

if(FLUXVIS_BUILD_TESTS)
    include(CTest)
    add_executable(fluxvis_io_tests tests/test_io_basic.cpp)
    target_link_libraries(fluxvis_io_tests PRIVATE FluxVis::core)
    add_test(NAME fluxvis_io_tests COMMAND fluxvis_io_tests)
endif()
