# 编译期计算与模板元编程 — 可运行 demo 包

配套讲解文档：[`../../编译期计算与模板元编程.md`](../../编译期计算与模板元编程.md)

本目录用 13 个自包含、可编译、有输出的 `.cpp` 示例，把讲解文档中的功能演变与特性逐一落地。每个 demo 都能独立编译运行。

## 演进脉络

```
编译期值计算   C++11 constexpr  →  C++14 放宽  →  C++17 if constexpr  →  C++20 consteval/constinit
模板表达力     C++11 变参模板   →  C++17 fold   →  C++20 Concepts/Ranges
TMP 范式       类型计算 / 值计算(旧vs新) / SFINAE vs Concepts / CRTP / 表达式模板
```

> 环境：GCC 13，支持 C++11–C++23。C++26 反射暂不支持，本包不涉及。

## demo 导航

| 文件 | 章节 | 标准 | 演示要点 |
|------|------|------|----------|
| `01_constexpr_family/01_constexpr_cpp11.cpp` | 二.1 | C++11 | 单 return 严格 constexpr，static_assert + 数组大小 |
| `01_constexpr_family/02_constexpr_cpp14.cpp` | 二.2 | C++14 | 放宽：循环/局部变量，编译期填充数组 |
| `01_constexpr_family/03_if_constexpr_cpp17.cpp` | 二.3 | C++17 | 编译期分支裁剪，不满足分支不实例化 |
| `01_constexpr_family/04_consteval_constinit_cpp20.cpp` | 二.4 | C++20 | consteval 强制编译期 + constinit 编译期初始化 |
| `02_template_expressiveness/01_variadic_cpp11.cpp` | 三.1 | C++11 | 变参模板 + 递归展开 + sizeof... |
| `02_template_expressiveness/02_fold_cpp17.cpp` | 三.2 | C++17 | fold 四种形态 |
| `02_template_expressiveness/03_concepts_cpp20.cpp` | 三.3 | C++20 | Concepts 约束 + 重载优先级 |
| `02_template_expressiveness/04_ranges_cpp20.cpp` | 三.4 | C++20 | Ranges 管道 + iota 惰性 |
| `03_tmp_patterns/01_type_traits.cpp` | 四.1 | C++17 | 手写 remove_const vs 标准库 *_t |
| `03_tmp_patterns/02_value_calc_old_vs_new.cpp` | 四.2 | C++17 | 模板递归 vs constexpr 函数 |
| `03_tmp_patterns/03_sfinae_vs_concepts.cpp` | 四.3 | C++20 | void_t SFINAE vs Concepts |
| `03_tmp_patterns/04_crtp.cpp` | 四.4 | C++17 | CRTP 静态多态 + 禁用拷贝 |
| `03_tmp_patterns/05_expression_templates.cpp` | 四.5 | C++17 | 表达式模板融合求值 |

## 编译运行

### 方式一：一键全部（推荐）

```bash
cd demos/compile_time_tmp
./build_and_run.sh
```

构建到 `build/`，并按顺序运行所有 demo 打印结果与退出码。

### 方式二：cmake 手动

```bash
cd demos/compile_time_tmp
cmake -B build -S .
cmake --build build -j$(nproc)
./build/01_constexpr_family/01_constexpr_cpp11     # 运行单个
```

### 方式三：单文件直接编译（脱离 CMake）

每个 `.cpp` 头部注释里都有单独编译命令，例如：

```bash
g++-13 -std=c++20 03_tmp_patterns/03_sfinae_vs_concepts.cpp -o /tmp/t && /tmp/t
```

> 若 `g++-13` 未注册为默认，先跑 `../../upgrade-gcc13.sh`。

## 约定

- 每个 demo 独立 `main()`，打印关键结果，并用 `static_assert` 在编译期固化断言，退出码 0 表示成功。
- CMake 通过 `target_compile_features(... cxx_std_XX)` 把每个 demo 钉在它引入时的标准上，体现代际演进。
- 仅使用标准库，无第三方依赖。
