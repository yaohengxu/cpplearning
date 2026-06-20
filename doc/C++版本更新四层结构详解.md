# C++ 版本更新到底更新了什么？

一个 C++ 标准版本（如 C++11、C++17、C++20）更新的是 **ISO 标准文档**，编译器厂商根据文档实现支持。更新内容分四层：

```
┌─────────────────────────────────────────────┐
│  第一层：语言核心（语法 + 语义）               │  编译器前端实现
├─────────────────────────────────────────────┤
│  第二层：标准库（头文件 + 模板 + 类）          │  libstdc++ / libc++ 实现
├─────────────────────────────────────────────┤
│  第三层：编译器行为（求值规则、实例化规则）      │  编译器中端实现
├─────────────────────────────────────────────┤
│  第四层：ABI / 链接模型                       │  编译器后端 + 链接器
└─────────────────────────────────────────────┘
```

---

## 第一层：语言核心——新的语法和语义

### 新语法（前端解析器要改）

```cpp
// C++11：auto、lambda、range-for、初始化列表
auto x = 42;
auto f = [](int a){ return a * 2; };
for (auto& item : vec) { ... }

// C++14：泛型 lambda、返回类型推导
auto f = [](auto a){ return a * 2; };  // 参数也是 auto

// C++17：结构化绑定、折叠表达式
auto [a, b] = pair{1, 2};
(args + ...);  // fold

// C++20：concepts、三向比较、requires
template<std::integral T> T f(T x);
auto r = a <=> b;  // 三向比较
```

每加一种新语法，编译器的**词法分析器**和**语法分析器**都要改——识别新关键字、新语法结构、构建新的 AST 节点。

### 新语义（语义分析器要改）

```cpp
// C++11：右值引用 —— 编译器需要理解"移动"语义
T(T&& other);           // 移动构造函数
T& operator=(T&&);      // 移动赋值

// C++17：guaranteed copy elision —— 编译器必须省略拷贝
T obj = T(42);          // C++11 可能优化，C++17 保证不拷贝

// C++20：concepts —— 重载决议规则改变
template<std::integral T> void f(T);    // 更特化
template<std::signed_integral T> void f(T);  // 最特化，优先匹配
```

语义变了，编译器的**类型检查**、**重载决议**、**生命周期分析**都要跟着改。

---

## 第二层：标准库——新的头文件、类、函数

标准库不是语言核心，是用 C++ 写的库代码，但它是标准的一部分：

```cpp
// C++11 新增头文件
#include <thread>       // std::thread
#include <mutex>        // std::mutex
#include <atomic>       // std::atomic
#include <regex>        // std::regex
#include <chrono>       // std::chrono
#include <tuple>        // std::tuple
#include <type_traits>  // std::is_same, std::enable_if

// C++17 新增
#include <optional>     // std::optional
#include <variant>      // std::variant
#include <any>          // std::any
#include <filesystem>   // std::filesystem
#include <string_view>  // std::string_view

// C++20 新增
#include <concepts>     // std::integral, std::same_as
#include <ranges>       // std::ranges::views
#include <coroutine>    // 协程支持
#include <format>       // std::format（GCC 13 不可用）
```

标准库的更新依赖第一层——比如 `<concepts>` 需要编译器先支持 concept 语法，`<ranges>` 需要先支持 Concepts。

---

## 第三层：编译器行为——求值规则改变

有些特性不改语法，改的是**编译器什么时候能算、怎么算**：

```cpp
// C++11：constexpr 函数只能有 1 条 return
constexpr int f(int n) { return n + 1; }  // OK
constexpr int f(int n) { int r = n+1; return r; }  // ❌ C++11 不行

// C++14：constexpr 函数可以写循环、局部变量
constexpr int f(int n) { int r=0; for(int i=0;i<n;++i) r+=i; return r; }  // OK

// C++20：constexpr 可以用 new/delete、虚函数
constexpr auto p = new int(42);  // C++20 OK
```

编译器内部需要一个**编译期解释器**，C++14 扩展了这个解释器能执行的指令集（加了循环），C++20 又扩展了（加了堆分配）。

---

## 第四层：ABI / 链接模型

### ABI（Application Binary Interface）

ABI 定义了编译后的二进制如何布局：

```cpp
// C++11：lambda 的类型是编译器生成的匿名类
auto f = [](int x){ return x; };
// 编译器生成类似 __lambda_42 这样的类型名

// C++17：inline 变量 —— 改变了全局变量的链接规则
inline int global_counter = 0;  // 多个翻译单元共享，不重复定义
```

### Modules（C++20）—— 链接模型重写

```cpp
// 传统：#include 是文本替换，每次编译都重新解析头文件
#include <iostream>  // 每个 .cpp 文件都重新解析几千行

// C++20 Modules：预编译模块接口，直接导入编译结果
import std;  // 直接导入已编译的标准库模块，不再文本替换
```

这是**编译 + 链接的整个模型**都改了，不只是前端。

---

## 不同 C++ 版本编译出的二进制可以相同吗？

取决于特性类型：

```cpp
// 1. 语法糖类 → 二进制通常相同
auto [a, b] = pair{1, 2};           // C++17
// 和 C++11 的手动分解 → 编译器优化后机器码一样

// 2. 编译期计算类 → 二进制通常更好
constexpr int x = factorial(5);     // C++14，编译期算出 120
// 和运行期调用 factorial(5) → C++14 版本在编译期就消除了函数调用

// 3. 语义变化类 → 二进制可能不同
std::move(vec);                     // C++11，移动而非拷贝
// 和 C++03 的拷贝 → 机器码完全不同（一个 memcpy，一个 pointer swap）
```

---

## 常见误解澄清

| 误解 | 准确度 | 说明 |
|------|--------|------|
| 版本更新只是优化了代码写法 | 部分正确 | 很多特性确实是语法糖，但 `constexpr` 循环、移动语义、`if constexpr` 裁剪、Concepts 约束求解，在旧版本中**根本做不到** |
| 之前也能实现对应功能，只是麻烦 | ❌ 不完全对 | `constexpr` 编译期循环、零拷贝移动、编译期分支裁剪，是**能力边界扩展**，不是写法简化 |
| 不同版本最终编译的二进制可以相同 | 部分正确 | 语法糖类成立；语义变化（移动语义）和编译期计算（constexpr）不成立 |
| 版本更迭只改变上层写法与编译翻译 | ❌ 不完整 | 改了前端（语法）、中端（IR/优化）、后端（代码生成），甚至改了链接模型（Modules） |

---

## 总结：每层改了什么

| 层次 | 改了什么 | 例子 |
|------|---------|------|
| **语法** | 新关键字、新符号、新语法结构 | `auto`、`[]`、`<=>`、`requires` |
| **语义** | 类型检查、重载决议、生命周期规则 | 移动语义、guaranteed elision、concepts 排序 |
| **标准库** | 新头文件、新类、新函数 | `<optional>`、`<ranges>`、`<concepts>` |
| **编译器行为** | 编译期求值能力、实例化规则 | `constexpr` 循环、`if constexpr` 裁剪 |
| **ABI/链接** | 二进制布局、链接规则 | inline 变量、Modules |

**一句话**：C++ 版本更新 = 编译器标准文档里写明的**所有改动**的集合，涉及前端（语法）、中端（语义/优化）、后端（ABI）、标准库四层，不只是"换写法"。
