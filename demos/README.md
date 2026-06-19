# demos/ — C++ 学习 demo 聚合

仓库根目录讲解文档：
- [`../cpp-evolution-cpp11-to-cpp26.md`](../cpp-evolution-cpp11-to-cpp26.md) — C++ 演化全景
- [`../编译期计算与模板元编程.md`](../编译期计算与模板元编程.md) — 编译期计算与 TMP 详解

## demo 包

| 包 | 维度 | demo 数 | 说明 |
|----|------|---------|------|
| [`compile_time_tmp/`](compile_time_tmp/) | 编译期计算 / 模板表达力 / TMP | 14 | constexpr 家族、变参/fold/Concepts/Ranges、traits/SFINAE/CRTP/表达式模板/单位DSL |
| [`cpp_modern_toolkit/`](cpp_modern_toolkit/) | 资源管理 / 并发 / 语法 / 标准库 | 18 | 移动与智能指针、thread/协程、结构化绑定/lambda/CTAD/飞船、string_view/filesystem/chrono/source_location |

## 一键构建运行全部

```bash
cd demos
./build_and_run_all.sh      # 构建所有包的全部 32 个 demo 并逐一运行
```

或单独构建某个包（各包有自己的 `build_and_run.sh`）：

```bash
cd compile_time_tmp && ./build_and_run.sh
cd cpp_modern_toolkit && ./build_and_run.sh
```

## 手动 cmake

```bash
cmake -B build -S demos          # 顶层聚合配置
cmake --build build -j$(nproc)   # 编译所有 demo
./build/compile_time_tmp/01_constexpr_family/01_constexpr_cpp11   # 运行单个
```

## 环境

- GCC 13.1（C++11–C++23），见根目录 `upgrade-gcc13.sh`
- CMake ≥ 3.16
- 仅标准库，无第三方依赖
