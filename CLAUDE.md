# CLAUDE.md

本文件给 Claude Code 提供本仓库的工作指引。

## 仓库性质

现代 C++ 学习仓库：讲解文档 + 可运行 demo + 交互式 notebook，对照演示 C++11 → C++26 演化。非生产代码，目标是教学清晰、可编译可运行。

## 环境

- **平台**：Ubuntu 18.04，通过 WSL 访问（Windows 主机用 `wsl -d Ubuntu-18.04 -e bash -c '...'` 执行命令）
- **编译器**：GCC 13.1（`g++-13` / `g++`），支持 C++11–C++23
- **构建**：CMake 3.16（注意：3.16 不支持 C++23 全局 `CMAKE_CXX_STANDARD`、不支持 Modules）
- **Python**：3.8.10（`/usr/bin/python3`），已安装 `ipykernel` 6.29.5
- **依赖**：仅标准库（C++ 侧）

工具链安装：根目录 `upgrade-gcc13.sh`（Ubuntu 18.04 升级 g++ 到 13）。

## 代码结构

```
cpplearning/
├── README.md                          # 仓库导航（用户面向）
├── CLAUDE.md                          # 本文件
├── upgrade-gcc13.sh                   # 环境脚本
├── demos.ipynb                        # 交互式 notebook：57 个特性逐 cell 编译运行
├── demos_run.ipynb                    # 逐 cell 编译运行 32 个 demo .cpp 文件
├── .gitignore                         # 忽略 build/ 及编译/IDE/Python 产物
├── doc/                               # 讲解文档（C++ 知识）
│   ├── cpp-evolution-cpp11-to-cpp26.md    # 演化全景
│   ├── 编译期计算与模板元编程.md            # 编译期计算与 TMP
│   ├── 现代C++编译器优化详解.md            # 编译器优化
│   ├── C++版本更新四层结构详解.md          # 版本更新四层结构
│   ├── tmp-dsl-三层解析.md               # TMP-DSL 三层解析
│   ├── tmp-dsl-模板与重载的关系.md        # 模板与重载
│   ├── tmp-dsl-运算符重载与SFINAE详解.md  # 运算符重载与 SFINAE
│   ├── tmp-dsl-tag-dispatch详解.md       # Tag Dispatch
│   └── tmp-dsl-declval与void_t详解.md    # declval 与 void_t
└── demos/
    ├── CMakeLists.txt                 # 顶层聚合（add_subdirectory 两个包）
    ├── build_and_run_all.sh           # 一键构建+运行所有 32 个 demo
    ├── gen_nb_build.py                # 从 demos.ipynb 生成 nb_build.py 验证脚本
    ├── nb_build.py                    # notebook 特性片段验证（57 个，自动生成）
    ├── README.md                      # demo 聚合导航
    ├── compile_time_tmp/              # 包1：编译期计算/模板/TMP（13 demo）
    └── cpp_modern_toolkit/            # 包2：资源管理/并发/语法/标准库（18 demo）
```

## demo 约定（写新 demo 时遵守）

1. **自包含**：每个 `.cpp` 独立 `main()`，单文件可编译。
2. **文件头注释块**：主题、所属章节、引入的 C++ 标准、单独编译命令、演示要点。
3. **标准钉死**：在子目录 `CMakeLists.txt` 用 `target_compile_features(<tgt> PRIVATE cxx_std_XX)` 把每个 demo 钉在它引入时的标准上（体现代际演进）。不要设全局 `CMAKE_CXX_STANDARD`（CMake 3.16 不认 C++23）。
4. **验证断言**：用 `static_assert` 固化编译期结论；`main()` 返回 0 表示成功，打印关键结果。
5. **并发 demo**：`target_link_libraries(<tgt> PRIVATE Threads::Threads)`（顶层已 `find_package(Threads REQUIRED)`）。
6. **避免 C++ 输入**：demo 不要 `std::cin` 读取——会吞掉 `build_and_run.sh` 的 `while read` 管道导致脚本提前停止。用固定值或命令行参数。
7. **字符串引号**：中文文本里若要强调，用 `『』` 而非裸 `"`，避免在字符串字面量内出现未转义 `"` 导致编译错误。
8. **mutex 安全**：同一线程内不要对同一非递归 `std::mutex` 重复加锁（`lock_guard` 锁过的 mutex 不要再给 `scoped_lock`），否则死锁。用不同 mutex 或同一 mutex 放不同作用域。
9. **不可用特性规避**：见下方清单。

## notebook 约定（`demos.ipynb`）

- 每个特性单独一个 cell：**markdown**（特性名+说明+引入标准）+ **code**（`cpp(r'''...''', std='c++XX')` 内联片段）。
- `cpp()` 助手在顶部 setup cell 定义：用 `g++-13 -std=<标准> [-pthread]` 即时编译运行。
- `-std` 用**合并写法** `f'-std={std}'`（分离 `"-std","c++20"` 在 WSL 调用层有参数传递 bug）。
- 并发片段传 `pthread=True`；所有片段 `stdin=DEVNULL` + `timeout` 防阻塞。
- C++ 内联源码里中文强调用 `『』` 不用裸 `"`。
- 添加新特性 cell 后，运行 `python3 demos/gen_nb_build.py && python3 demos/nb_build.py` 复核（或直接 Run All）。

## GCC 13 不可用特性（写 demo 时规避）

`std::print/println`、`std::generator`（协程 demo 改手写 generator）、`mdspan`、`flat_map`、推导 `this`、`std::stacktrace`（特性宏未开，编译报错）、Modules（CMake 3.16 太旧）、C++26 反射/契约/Senders。

写新 demo 前若用到较新特性，先用一次性 probe 验证：
```bash
echo '#include <expected>
int main(){std::expected<int,int> e=1;return e.value();}' \
  | g++-13 -std=c++23 -x c++ - -o /dev/null && echo OK || echo MISSING
```

## 验证流程

```bash
# 全量（推荐，应得「通过 32 / 失败 0」）
cd demos && rm -rf build && ./build_and_run_all.sh

# 单包
cd demos/compile_time_tmp && ./build_and_run.sh

# 单文件快速验证
g++-13 -std=c++20 -pthread some_demo.cpp -o /tmp/t && /tmp/t

# notebook 特性片段验证（Python 脚本复刻 cpp() 助手逐段跑）
# 验证脚本从 notebook 自动生成：demos/gen_nb_build.py → demos/nb_build.py
python3 demos/nb_build.py    # 应得「通过 57 / 失败 0」
```

每个 demo 的 `build_and_run.sh` 会过滤掉 `CMakeFiles/` 和 `a.out`（CMake 内部测试二进制），只统计真实 demo。

## Git

仓库已初始化（默认分支 main）。`.gitignore` 忽略 `build/`、`*.o`/`*.exe`、`CMakeFiles/`、`__pycache__/`、`.ipynb_checkpoints/`、运行时临时目录等。

提交时注意：
- `build/` 目录不会进版本库
- 脚本 `chmod +x` 后提交（WSL 文件权限）
- commit message 中文即可，末尾附 `Co-Authored-By: Claude <noreply@anthropic.com>`

## 修改原则

- 优先**复用**已有结构与约定，新增 demo 按上面「demo 约定」走。
- 修改讲解文档时保持现有风格（中文、代码块、动机说明）。
- 不要破坏现有 demo 的可编译性——改完跑一次 `build_and_run_all.sh` 确认「通过 32 / 失败 0」。
- notebook 改完跑 `python3 demos/gen_nb_build.py && python3 demos/nb_build.py` 确认「通过 57 / 失败 0」。
- 仅标准库，不引入第三方依赖。
