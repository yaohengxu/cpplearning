# 现代 C++ 工具箱 — 可运行 demo 包

配套讲解文档：[`../../cpp-evolution-cpp11-to-cpp26.md`](../../cpp-evolution-cpp11-to-cpp26.md)

姊妹包：[`../compile_time_tmp/`](../compile_time_tmp/)（编译期计算 + 模板元编程）。

本包用 18 个自包含、可编译、有输出的 `.cpp` 示例，覆盖 `compile_time_tmp` 未涉及的演化维度：**资源管理、并发/异步、日常语法、标准库工具**。

## 演进脉络

```
资源管理   C++11 移动/智能指针  →  C++14 make_unique  →  C++20 span
并发/异步  C++11 thread/future/atomic  →  C++20 jthread + 协程
日常语法   C++17 结构化绑定/CTAD  →  C++20 lambda模板/<=>/format
标准库     C++17 string_view/filesystem  →  C++20 chrono/source_location
```

> 环境：GCC 13.1，支持 C++11–C++23。以下特性 GCC13 不可用，本包不涉及：
> `std::print/println`、`std::generator`（协程 demo 改手写 generator）、
> `mdspan`、`flat_map`、推导 `this`、`std::stacktrace`、Modules。

## demo 导航

### 01_move_and_ownership — 资源管理
| 文件 | 标准 | 演示要点 |
|------|------|----------|
| `01_move_forward.cpp` | C++11/17 | 移动语义 + 完美转发，copy/move 调用计数 |
| `02_unique_ptr.cpp` | C++14 | unique_ptr + make_unique + 自定义删除器管 C 资源 |
| `03_shared_weak_ptr.cpp` | C++14 | shared_ptr 引用计数 + weak_ptr 打破循环引用 |
| `04_span.cpp` | C++20 | span 统一数组/vector/array，零拷贝视图 |

### 02_concurrency — 并发/异步
| 文件 | 标准 | 演示要点 |
|------|------|----------|
| `01_thread_mutex.cpp` | C++11 | thread + mutex + condition_variable |
| `02_future_async.cpp` | C++11 | async/promise/packaged_task |
| `03_atomic.cpp` | C++11 | atomic 无锁累加 vs 加锁 |
| `04_jthread_stop.cpp` | C++20 | jthread 自动 join + stop_token 协作取消 |
| `05_coroutine_generator.cpp` | C++20 | 手写 generator 协程，co_yield 产出序列 |

### 03_modern_syntax — 日常语法
| 文件 | 标准 | 演示要点 |
|------|------|----------|
| `01_structured_bindings.cpp` | C++17 | 解包 tuple/pair/map + if/switch init |
| `02_lambda_evolution.cpp` | C++14/20 | 泛型 lambda → init 捕获 → 模板 lambda |
| `03_ctad.cpp` | C++17 | 类模板参数推导 + 推导指引 |
| `04_spaceship_designated.cpp` | C++20 | <=> 飞船 + 指定初始化 |
| `05_format.cpp` | C++20 | std::format 类型安全格式化 |

### 04_stdlib_utilities — 标准库工具
| 文件 | 标准 | 演示要点 |
|------|------|----------|
| `01_string_view.cpp` | C++17 | 零拷贝视图 + 悬垂陷阱 |
| `02_filesystem.cpp` | C++17 | 目录遍历/查询/创建 |
| `03_chrono_calendar.cpp` | C++20 | 日历字面量 + duration 运算 |
| `04_source_location.cpp` | C++20 | 取代 __LINE__ 拿调用点 |

## 编译运行

### 方式一：一键全部（推荐）

```bash
cd demos/cpp_modern_toolkit
./build_and_run.sh
```

### 方式二：cmake 手动

```bash
cmake -B build -S .
cmake --build build -j$(nproc)
./build/02_concurrency/04_jthread_stop     # 运行单个
```

### 方式三：单文件直接编译

每个 `.cpp` 头注释有单独编译命令，注意并发 demo 要加 `-pthread`：

```bash
g++-13 -std=c++20 -pthread 02_concurrency/04_jthread_stop.cpp -o /tmp/t && /tmp/t
g++-13 -std=c++20 05_coroutine_generator.cpp -o /tmp/t && /tmp/t   # 协程无需 pthread
```

> 若 `g++-13` 未注册为默认，先跑 `../../upgrade-gcc13.sh`。

## 约定

- 每个 demo 独立 `main()`，打印关键结果，`static_assert` 编译期固化断言，退出码 0 表示成功。
- 仅标准库，无第三方依赖。
