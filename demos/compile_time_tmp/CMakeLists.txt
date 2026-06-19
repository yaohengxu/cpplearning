# ─────────────────────────────────────────────────────────────
# 编译期计算与模板元编程 demo 包 — 顶层 CMake
# 基线 C++23（GCC13 支持），各 demo 通过 target_compile_features 钉回引入标准
# ─────────────────────────────────────────────────────────────
cmake_minimum_required(VERSION 3.10)
project(compile_time_tmp CXX)

# 不设全局 CMAKE_CXX_STANDARD：每个 demo 用 target_compile_features 钉自己的标准。
# （也避免老版 CMake 不认识 23 的问题。）
set(CMAKE_CXX_EXTENSIONS OFF)

# 默认 Release，关掉优化外的噪音
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_subdirectory(01_constexpr_family)
add_subdirectory(02_template_expressiveness)
add_subdirectory(03_tmp_patterns)
