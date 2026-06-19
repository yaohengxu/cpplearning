# cpplearning

现代 C++ 学习仓库 —— 用可运行的 demo 对照讲解文档，覆盖 C++11 → C++26 的演化脉络。

## 内容

### 讲解文档
- [`cpp-evolution-cpp11-to-cpp26.md`](cpp-evolution-cpp11-to-cpp26.md) —— C++ 演化全景：各版本主要特性、动机、方向
- [`编译期计算与模板元编程.md`](编译期计算与模板元编程.md) —— 编译期计算与 TMP 深度讲解

### 可运行 demo（`demos/`）

| 包 | 维度 | demo 数 |
|----|------|---------|
| [`demos/compile_time_tmp/`](demos/compile_time_tmp/) | 编译期计算 / 模板表达力 / TMP | 13 |
| [`demos/cpp_modern_toolkit/`](demos/cpp_modern_toolkit/) | 资源管理 / 并发 / 语法 / 标准库 | 18 |

共 **32 个**自包含、可单独编译、有输出的 `.cpp` 示例，每个 demo 钉在它引入时的 C++ 标准，体现代际演进。详见 [`demos/README.md`](demos/README.md)。

### 交互式 notebook（`demos.ipynb`）

**57 个**特性逐 cell 编译运行，覆盖 C++11 → C++23 主要特性：auto、decltype、range-for、lambda、移动语义、智能指针、constexpr、变参模板、thread/atomic、泛型 lambda、constexpr 放宽、结构化绑定、if constexpr、fold、optional/variant/string_view/filesystem、Concepts、Ranges、协程、<=>、format、chrono、jthread、expected、enumerate、if consteval 等。

```bash
# 启动 notebook（需先安装 jupyter）
jupyter notebook demos.ipynb

# 或用脚本验证全部片段
python3 demos/nb_build.py    # 应得「通过 57 / 失败 0」
```

### demo 逐个编译 notebook（`demos_run.ipynb`）

**32 个** demo `.cpp` 文件逐 cell 编译运行，每个 cell 编译一个完整 demo，从上到下手动执行查看效果。按 CMakeLists.txt 的标准编译，并发 demo 自动加 `-pthread`。

```bash
jupyter notebook demos_run.ipynb
```

### 环境脚本
- [`upgrade-gcc13.sh`](upgrade-gcc13.sh) —— Ubuntu 18.04 升级 g++ 到 13，支持 C++20/23

## 快速开始

```bash
# 1. 准备工具链（GCC 13 + cmake，已装可跳过）
./upgrade-gcc13.sh

# 2. 一键构建并运行所有 32 个 demo
cd demos
./build_and_run_all.sh
```

## 环境

- **编译器**：GCC 13.1（C++11–C++23）
- **构建**：CMake ≥ 3.16
- **平台**：Ubuntu 18.04（WSL）
- **依赖**：仅标准库，无第三方依赖

> 部分 C++23/26 特性在 GCC 13 不可用（`std::print`、`std::generator`、`mdspan`、`flat_map`、推导 `this`、`std::stacktrace`、Modules、反射、契约），相关 demo 已规避或用手写实现替代。

## demo 演进脉络

```
编译期计算   C++11 constexpr → C++14 放宽 → C++17 if constexpr → C++20 consteval/constinit
模板表达力   C++11 变参模板  → C++17 fold   → C++20 Concepts/Ranges
资源管理     C++11 智能指针  → C++14 make_unique → C++20 span
并发/异步    C++11 thread/future/atomic → C++20 jthread + 协程
日常语法     C++17 结构化绑定/CTAD → C++20 lambda模板/<=>/format
标准库       C++17 string_view/filesystem → C++20 chrono/source_location
```
