cmake_minimum_required(VERSION 3.15)
project(ChronosEngine CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Optimization flags for ultra-low latency (O3, native architecture)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native -flto")

# Include directories
include_directories(include)

# 1. Standalone Tool: Data Converter (Phase 1)
add_executable(csv_to_bin tools/csv_to_bin.cpp)

# 2. Python Bindings: Pybind11 (Phase 3)
# Note: You must have pybind11 installed (e.g., pip install pybind11)
find_package(pybind11 REQUIRED)

pybind11_add_module(chronos_core 
    bindings/chronos_pybind.cpp
    # Note: If mmap_reader or others had .cpp files, you would list them here.
    # Since we heavily utilized headers/templates, we just compile the binding file.
)