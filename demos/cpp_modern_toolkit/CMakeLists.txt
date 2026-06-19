# ─────────────────────────────────────────────────────────────
# 现代 C++ 工具箱 demo 包 — 顶层 CMake
# 覆盖资源管理/并发/日常语法/标准库工具四个维度
# 不设全局 CXX_STANDARD：每个 demo 用 target_compile_features 钉自己标准
# ─────────────────────────────────────────────────────────────
cmake_minimum_required(VERSION 3.10)
project(cpp_modern_toolkit CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

add_subdirectory(01_move_and_ownership)
add_subdirectory(02_concurrency)
add_subdirectory(03_modern_syntax)
add_subdirectory(04_stdlib_utilities)
