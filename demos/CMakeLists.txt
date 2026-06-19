# ─────────────────────────────────────────────────────────────
# C++ 学习仓库 — 顶层 CMake
# 一处构建所有 demo 包：
#   compile_time_tmp   编译期计算 + 模板元编程
#   cpp_modern_toolkit 资源管理/并发/语法/标准库工具
#
# 用法:
#   cmake -B build -S demos
#   cmake --build build -j$(nproc)
#   find build -type f -executable -not -path "*/CMakeFiles/*" | sort | xargs -I{} sh -c '{}; echo'
#
# 每个包内部各自管理 C++ 标准与依赖，顶层只做聚合。
# ─────────────────────────────────────────────────────────────
cmake_minimum_required(VERSION 3.10)
project(cpplearning_demos CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_subdirectory(compile_time_tmp)
add_subdirectory(cpp_modern_toolkit)
