# C++ 演化全景：C++11 → C++26

## 整体方向

C++ 的演化有一条清晰的主线，可以用三个关键词概括：**现代化、安全性、表达力**。

1. **从"难用且易错"到"易用且安全"**：用类型系统和编译期机制消灭整类错误（裸指针 → 智能指针，手写循环 → 算法 + 范围，裸线程 → 协程/异步）。
2. **编译期计算不断扩张**：从 `constexpr` 到 `consteval`、`constinit`，再到 C++26 的反射与 `constexpr` 几乎覆盖一切，目标是"能在编译期算就别留到运行期"。
3. **零开销抽象的持续推进**：每个新特性都坚守 Stroustrup 的原则——不比你手写的等价代码慢，且不破坏已有代码。
4. **3 年一次的稳定节奏**：C++11 后采用"火车模型"，每 3 年一个标准，小步快跑、特性按成熟度准入，避免再出现 C++11 前长达 13 年的停滞。
5. **库先于语言、TS 先于标准**：先用库/技术规范试水（Concepts TS、Ranges TS、Reflection TS），成熟后才进核心语言，降低风险。

---

## 各版本主要特性

### C++11（2011）—— "现代 C++" 的起点
最大的一次跨越，几乎重塑了语言。
- **移动语义**（右值引用 `&&`、`move`、`forward`）—— 性能关键
- **智能指针** `unique_ptr` / `shared_ptr` / `weak_ptr`—— 取代裸 `new`/`delete`
- **Lambda 表达式** —— 函数式编程入门
- **`auto` 类型推导** 与 **尾随返回类型**
- **范围 for** (`for (auto& x : v)`)
- **右值引用 + 完美转发**
- **可变参数模板** (variadic templates)
- **`constexpr`** —— 编译期计算萌芽
- **并发支持**：`std::thread`、`mutex`、`future`、`atomic`、内存模型
- **初始化列表、统一初始化 `{}`**
- **`nullptr`、强类型枚举 `enum class`、`using` 类型别名**
- **`override` / `final`、`=default` / `=delete`**
- **容器大改**：`emplace`、`unordered_*`、`array`、`tuple`

### C++14（2014）—— 11 的"补全版"
小版本，主要是修缺陷和轻度增强，把 C++11"能用但别扭"的地方打磨顺滑。

#### 1. 泛型 Lambda（`auto` 参数）
C++11 的 lambda 参数必须写明类型，无法泛化。C++14 允许参数写成 `auto`，本质上是把 lambda 变成一个**模板 `operator()`**。

```cpp
auto add = [](auto a, auto b) { return a + b; };   // 相当于模板
add(1, 2);                 // int
add(1.5, 2.5);             // double
add(std::string("a"), std::string("b"));
```

**动机**：以前要写一个能处理多种类型的 lambda，得用模板函数或宏；现在一个 lambda 搞定，函数式风格更顺手。

#### 2. 返回类型推导（`auto f() { ... }`）
C++11 要求 `auto f() -> decltype(expr)` 写尾随返回类型，仍要写明。C++14 让编译器直接从 `return` 推导：

```cpp
auto f(int x) { return x * 2; }        // 返回 int
template<class T>
auto g(const T& v) { return v.size(); } // 对任意有 size() 的容器成立
```

**注意**：多个 `return` 必须推导出同一类型；递归调用要求至少有一个可见的 `return` 能确定类型后再用。这是为模板写"短小转发函数"的关键便利。

#### 3. `constexpr` 放宽
C++11 的 `constexpr` 函数只能写**单条 `return`**，几乎无法写循环、局部变量。C++14 放开：允许 `if`、`for`、局部变量、`void` 返回等。

```cpp
constexpr int fact(int n) {
    int r = 1;
    for (int i = 2; i <= n; ++i) r *= i;  // C++11 不允许
    return r;
}
static_assert(fact(5) == 120, "");        // 编译期求值
```

**动机**：让"能在编译期算就别留到运行期"真正可行——以前只能递归一行的 `constexpr` 写起来极其痛苦。

#### 4. 变量模板（variable templates）
C++11 有函数模板、类模板，但常量没有模板形式。C++14 引入变量模板：

```cpp
template<class T>
constexpr T pi = T(3.1415926535897932385);

pi<double>;   // 3.14159...
pi<float>;    // 3.14159f
```

常被用来为不同精度定义同名常量，配合 `constexpr` 成为编译期常量库的基础设施。

#### 5. `std::make_unique`
C++11 给了 `make_shared` 却漏了 `make_unique`，导致大家要么写 `unique_ptr<T>(new T(...))`，要么误用 `make_shared`。C++14 补齐：

```cpp
auto p = std::make_unique<Widget>(args...);
```

**动机**：异常安全（避免 `f(unique_ptr<T>(new T), g())` 中 `new` 与 `g()` 交错导致的泄漏）、与 `make_shared` 对称、明确表达"独占所有权"。

#### 6. 字面量增强
```cpp
0b1010;          // 二进制字面量
1'000'000;       // 数字分隔符（单引号），提高可读性，编译器忽略
0xFF'FF'FF;
```

另外**用户定义字面量（UDL）的标准库后缀**在 C++14 大量补充，如 `"hello"s`（`std::string`）、`1.5h`（小时）、`1i`（虚数）：

```cpp
using namespace std::string_literals;
auto s = "hello"s;   // std::string，不是 const char*
```

**动机**：可读性 + 类型直接到位（不必再 `"str", strlen` 地绕）。

#### 7. `decltype(auto)`
`auto` 按"值"推导（丢引用与 cv 限定）；`decltype(auto)` 按 `decltype` 规则推导（保留引用与 `const`）。

```cpp
int& f();
auto x = f();              // int（丢了引用）
decltype(auto) y = f();    // int&（保留引用）
```

**动机**：写转发函数/`constexpr` 返回时，常常需要"原样转发返回类型"，`decltype(auto)` 正好表达"和我 `return` 表达式的类型完全一致"。

### C++17（2017）—— "实用主义"版本
中等规模，集中落地了一批日常高频特性，把日常痛点一次性解决。

#### 1. 结构化绑定 `auto [a, b] = ...`
一行解包 tuple/pair/数组/聚合体，告别 `.first/.second` 地狱：

```cpp
std::pair p{1, 2.0};
auto [i, d] = p;          // i=1, d=2.0

for (auto& [key, val] : my_map) { /* 同时拿到键值 */ }

struct Point { int x, y; };
auto [x, y] = Point{3, 4};
```

**动机**：遍历 map、解包多返回值时极大提升可读性。

#### 2. `if constexpr` —— 模板元编程大简化
编译期分支：**不满足条件的分支不会被实例化**（直接丢弃），相当于编译期 `if`。

```cpp
template<class T>
void f(T x) {
    if constexpr (std::is_integral_v<T>)
        std::cout << x << " is int-like\n";
    else
        std::cout << x << " is other\n";   // 非整型时不实例化这分支
}
```

**动机**：以前要靠 SFINAE / 标签分发 / 模板特化才能做的"按类型选分支"，现在像写普通 `if` 一样。比 `if` 强在"另一分支的代码可以引用当前类型不存在的成员"而不会报错。（文中"`constexpr if`"即指此特性。）

#### 3. `if` / `switch` 带初始化器
把"取值 + 判断"合并，缩小变量作用域：

```cpp
if (auto it = m.find(key); it != m.end()) {
    use(it->second);
}   // it 在此出作用域，不污染外层

switch (auto x = compute(); x) {
    case 1: ...
}
```

**动机**：避免"在外面声明变量只为判断一次"造成的作用域泄漏与误用。

#### 4. 折叠表达式（fold expressions）
可变参数模板里把一包参数用二元运算符"折叠"，告别手写递归终止：

```cpp
template<class... Ts>
auto sum(Ts... ts) {
    return (ts + ...);          // 右折叠：((t0+t1)+t2)+...
}

template<class... Ts>
void print_all(const Ts&... ts) {
    ((std::cout << ts << ' '), ...);  // 逗号折叠，逐个打印
}

sum(1,2,3,4);   // 10
```

有空包时还有 `(... op init)` 形式提供初值。**动机**：variadic 模板从"递归展开"变成"一行表达式"，是模板写法现代化的关键。

#### 5. `std::optional` / `std::variant` / `std::any`
三种"和式/可选"类型，替代裸指针、`union`、`void*`：

```cpp
std::optional<int> find(const std::vector<int>& v, int x) {
    auto it = std::find(v.begin(), v.end(), x);
    if (it != v.end()) return *it;
    return std::nullopt;           // 明确表达"可能没有"
}

std::variant<int, double, std::string> v = "hi";
std::visit([](auto&& x){ std::cout << x; }, v);   // 类型安全的访问

std::any a = 42;                   // 任意类型，按需 any_cast
```

**动机**：把"可能失败/可能为空/多选一"这三种语义用类型表达出来，消除"返回 -1 表示失败"这类约定俗成的坑。

#### 6. `std::string_view` —— 零拷贝字符串视图
**非拥有**的字符串视图（一对指针 + 长度），零拷贝：

```cpp
void log(std::string_view sv) { /* 不分配内存 */ }
log("literal");        // 不构造 std::string
log(some_string);      // 隐式转换
```

**动机**：函数参数传 `const std::string&` 会在传入 C 字符串时被迫构造临时 `string`；`string_view` 统一并消除这次分配。**注意**：它不拥有数据，调用方必须保证底层字符串存活——别从临时 `string` 存 `string_view`。

#### 7. `std::filesystem` —— 跨平台文件系统
跨平台文件系统操作，告别手写 `opendir`/`FindFirstFile` 与 `boost::filesystem`：

```cpp
namespace fs = std::filesystem;
for (auto& e : fs::directory_iterator("/tmp"))
    std::cout << e.path() << '\n';
fs::create_directories("a/b/c");
auto sz = fs::file_size("x.txt");
```

#### 8. 并行算法 `std::execution::par`
`std::sort`、`std::transform` 等接受执行策略参数，可由实现并行化/向量化：

```cpp
#include <execution>
std::sort(std::execution::par, v.begin(), v.end());   // 允许并行
std::for_each(std::execution::par_unseq, v.begin(), v.end(), f);
```

**动机**：多核时代"一行启用并行"，无需自己切线程。

#### 9. 类模板参数推导 CTAD
```cpp
std::pair p{1, 2.0};          // 推导出 pair<int,double>，不必写 <int,double>
std::vector v{1, 2, 3};       // vector<int>
std::lock_guard lk(mtx);      // 推导出 lock_guard<mutex>
```

**动机**：消除"构造时还要把模板参数再写一遍"的冗余。靠"推导指引"做更复杂的推导演绎。

#### 10. 其他要点
- **内联变量**：`inline` 变量可在头文件中定义而不违反 ODR，简化单例/常量头文件分发。
- **属性**：`[[nodiscard]]`（返回值不可忽略，用于 `malloc`/`empty()` 类函数）、`[[maybe_unused]]`（抑制未用警告）、`[[fallthrough]]`（明确 `switch` 贯穿是有意为之）。
- **`std::invoke`**：统一调用语法（普通函数、成员函数指针、函数对象都能用一种方式调用），是写泛型库的基础工具。
- **`std::byte`**：专门表示"原始字节"的类型，不再用 `char` 语义混淆。

### C++20（2020）—— 继 C++11 后又一次"大爆炸"
四大支柱 + 一批配套特性，写法整体换代。

#### 支柱 1：概念 Concepts
给模板参数加**语义约束**，错误信息从"几千行模板报错"变成一句人话：

```cpp
template<class T>
concept Integral = std::is_integral_v<T>;

template<Integral T>      // 约束：T 必须是整型
T gcd(T a, T b) { /* ... */ }

// 还能用 requires 子句、组合概念 (&& ||)
template<class T>
requires std::integral<T> && std::signed_integral<T>
T neg(T x) { return -x; }
```

重载也能基于约束分派（更"特化"的概念优先）。**动机**：约束即文档 + 更好报错 + 替代 SFINAE/`enable_if` 的繁琐写法。

#### 支柱 2：范围 Ranges
把"算法 + 迭代器"升级为**惰性、可组合的管道**：

```cpp
namespace rv = std::ranges::views;
auto r = vec
    | rv::filter([](int x){ return x % 2 == 0; })
    | rv::transform([](int x){ return x * x; });

for (int x : r) { ... }   // 惰性求值，不构造中间容器
```

`std::ranges::sort(v)` 还能接受"投影"（按某个成员排序）。**动机**：消除临时 vector、写出"声明式数据处理"代码；视图是惰性的，零开销。

#### 支柱 3：协程 Coroutines
**无栈协程**：函数可在 `co_await`/`co_yield` 处挂起、恢复，状态由编译器生成在堆上。异步回调地狱的解药：

```cpp
Generator<int> naturals() {
    for (int i = 1;; ++i) co_yield i;     // 每次调用产出下一个
}
```

`co_await expr` 表示"等待异步操作完成并挂起当前协程"。**注意**：C++20 只提供了**协程语言机制**（`promise_type` 接口），不提供现成的 `task`/`generator` 类型——它们要靠库（C++23 才有 `std::generator`）或第三方（cppcoro、folly）。这是它"门槛偏高"的根源。

#### 支柱 4：模块 Modules
`import` 取代 `#include`，**编译模型 30 年来最大变革**：

```cpp
// math.cppm  —— 模块接口单元
export module math;
export int square(int x) { return x * x; }

// main.cpp
import math;
import std;            // 标准库也可模块化
int main() { return square(3); }
```

**动机**：① 编译加速（一个模块只解析一次，宏不外泄）；② 真正的封装（不导出的符号外部不可见）；③ 消除头文件包含顺序地雷。

#### 5. `<=>` 飞船运算符（三向比较）
定义一个 `<=>`，编译器自动生成 `<, <=, >, >=, ==, !=` 全家桶：

```cpp
struct Point {
    int x, y;
    auto operator<=>(const Point&) const = default;  // 全部比较自动生成
};
```

返回 `strong_ordering`/`weak_ordering`/`partial_ordering`，区分"严格全序/弱序/偏序"。**动机**：以前写一个可比较类型要手写 6 个运算符还容易写错；现在一行。

#### 6. 指定初始化 `Point{.x=1, .y=2}`
按成员名初始化聚合，更清晰、抗重构：

```cpp
struct Options { int timeout = 30; bool verbose = false; };
Options o{.verbose = true};     // timeout 用默认值
```

> 限制：C++ 的指定初始化要求**按声明顺序**写，且不能跳跃，这是与 C 的区别。

#### 7. `consteval` / `constinit`
- `consteval`：**强制**编译期求值的函数（"immediate function"），运行期调用即编译错误。
- `constinit`：保证变量**静态初始化**（无静态初始化顺序难题），但仍可变。

```cpp
consteval int sq(int x) { return x*x; }   // 必须 constexpr 上下文调用
constexpr int a = sq(3);                  // OK
// int b = sq(3);                         // 错：不能运行期调用

constinit int counter = 0;                // 静态初始化，避免 SIOF
```

**动机**：`constexpr` 是"可以编译期也能运行期"，而 `consteval` 把"必须编译期"这一意图编码进类型，`constinit` 解决全局变量初始化竞态。

#### 8. `std::span` —— 数组视图
连续内存的**非拥有视图**（"指针 + 长度"的现代化版本），统一数组、`vector`、`std::array` 的接口：

```cpp
void process(std::span<int> data) { /* 数组/vector/array 都能传进来 */ }
int arr[5] = {...};
std::vector<int> v = {...};
process(arr);
process(v);
```

#### 9. `std::format` —— 类 Python 格式化
类型安全、比 `printf` 安全、比 `iostream` 简洁且快：

```cpp
std::cout << std::format("x={}, pi={:.2f}", x, 3.14159);
```

#### 10. `<chrono>` 日历与时区
`2021y/February/14`、`15h + 30min`、时区转换、`year_month_day` 等真正可用的日历库。

#### 11. `std::jthread` + 协作式取消
`jthread` 析构时**自动 join**（`thread` 析构会 `std::terminate`），并带 `stop_token` 支持协作式取消：

```cpp
std::jthread t([](std::stop_token st){
    while (!st.stop_requested()) { /* 干活 */ }
});
t.request_stop();
```

#### 12. `std::source_location` —— 取代 `__LINE__`
作为函数默认参数干净地拿到调用点信息：

```cpp
void log(std::string_view msg,
         const std::source_location& loc = std::source_location::current()) {
    std::cout << loc.file_name() << ':' << loc.line() << ' ' << msg;
}
```

### C++23（2023）—— "完成 C++20 未竟之业"
中等规模，主要是补全 C++20 的库缺口并加实用工具。
- **`std::expected<T,E>`** —— 取代异常做错误处理（类 Rust `Result`）
- **`std::print` / `std::println`** —— `std::format` 的直接输出
- **`std::format_string`**
- **范围增强**：`views::enumerate`、`zip`、`adjacent`、`chunk`、`slide`、`stride` 等大量新视图
- **`std::mdspan`** —— 多维数组视图
- **`std::flat_map` / `flat_set`** —— 基于连续存储的关联容器适配器
- **`std::generator`** —— 协程生成器
- **`std::optional` 增强**：`and_then` / `transform` / `or_else` 单子操作
- **`std::stacktrace`** —— 标准化调用栈
- **`std::span` 的静态与动态混合**
- **`if consteval`**
- **显式 `this` 参数（推导 this）** `void f(this Self& self)`—— 简化 CRTP、实现递归 lambda
- **`std::move_only_function`**
- **`#elifdef` / `#elifndef`**

### C++26（2026，定稿中）—— "反射与契约"时代
> 截至 2026 年中，C++26 处于最终投票阶段，已确认进入的大特性如下。

- **静态反射 (Reflection, P2996)** —— 头号特性。`^^T` 取类型元信息，`[: ... :]` 实例化，可在编译期枚举成员、生成序列化/绑定代码。数十年来最大的元编程跃迁。
- **契约 (Contracts, P2900)** —— `pre`/`post`/`assert`，运行期可配置检查，为可靠软件铺路。
- **`<debugging>`** —— 标准化断点 `std::breakpoint()`、调试注解。
- **`std::execution` (Senders/Receivers, P2300)** —— 异步执行模型，统一的可组合异步框架，被看作"下一个 `std::thread`"。
- **`std::linalg`** —— 标准 BLAS 线性代数接口。
- **`std::submdspan` / mdspan 增强**
- **`constexpr` 进一步扩展**：更多容器/算法/`placement new` 可在编译期运行。
- **`std::text_format`**（部分）、**`std::execution_context`**
- **`@` 占位符、`_` 通配**等语言小特性
- **删除危险/废弃特性**：继续清理历史包袱
- **Hazard pointer / RCU** 进入并发库

> 注：C++26 的最终特性集以 ISO 投票结果为准；反射与契约是已基本确定的两张王牌，Senders/Receivers 视成熟度可能部分顺延。

---

## C++ 版本更新到底更新了什么？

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

### 第一层：语言核心——新的语法和语义

#### 新语法（前端解析器要改）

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

#### 新语义（语义分析器要改）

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

### 第二层：标准库——新的头文件、类、函数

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

### 第三层：编译器行为——求值规则改变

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

### 第四层：ABI / 链接模型

#### ABI（Application Binary Interface）

ABI 定义了编译后的二进制如何布局：

```cpp
// C++11：lambda 的类型是编译器生成的匿名类
auto f = [](int x){ return x; };
// 编译器生成类似 __lambda_42 这样的类型名

// C++17：inline 变量 —— 改变了全局变量的链接规则
inline int global_counter = 0;  // 多个翻译单元共享，不重复定义
```

#### Modules（C++20）—— 链接模型重写

```cpp
// 传统：#include 是文本替换，每次编译都重新解析头文件
#include <iostream>  // 每个 .cpp 文件都重新解析几千行

// C++20 Modules：预编译模块接口，直接导入编译结果
import std;  // 直接导入已编译的标准库模块，不再文本替换
```

这是**编译 + 链接的整个模型**都改了，不只是前端。

### 不同 C++ 版本编译出的二进制可以相同吗？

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

### 常见误解澄清

| 误解 | 准确度 | 说明 |
|------|--------|------|
| 版本更新只是优化了代码写法 | 部分正确 | 很多特性确实是语法糖，但 `constexpr` 循环、移动语义、`if constexpr` 裁剪、Concepts 约束求解，在旧版本中**根本做不到** |
| 之前也能实现对应功能，只是麻烦 | ❌ 不完全对 | `constexpr` 编译期循环、零拷贝移动、编译期分支裁剪，是**能力边界扩展**，不是写法简化 |
| 不同版本最终编译的二进制可以相同 | 部分正确 | 语法糖类成立；语义变化（移动语义）和编译期计算（constexpr）不成立 |
| 版本更迭只改变上层写法与编译翻译 | ❌ 不完整 | 改了前端（语法）、中端（IR/优化）、后端（代码生成），甚至改了链接模型（Modules） |

### 总结：每层改了什么

| 层次 | 改了什么 | 例子 |
|------|---------|------|
| **语法** | 新关键字、新符号、新语法结构 | `auto`、`[]`、`<=>`、`requires` |
| **语义** | 类型检查、重载决议、生命周期规则 | 移动语义、guaranteed elision、concepts 排序 |
| **标准库** | 新头文件、新类、新函数 | `<optional>`、`<ranges>`、`<concepts>` |
| **编译器行为** | 编译期求值能力、实例化规则 | `constexpr` 循环、`if constexpr` 裁剪 |
| **ABI/链接** | 二进制布局、链接规则 | inline 变量、Modules |

**一句话**：C++ 版本更新 = 编译器标准文档里写明的**所有改动**的集合，涉及前端（语法）、中端（语义/优化）、后端（ABI）、标准库四层，不只是"换写法"。

---

## 用一张表看演化脉络

| 维度 | 起步 | 成熟 |
|---|---|---|
| 编译期计算 | C++11 `constexpr` | C++14 放宽 → C++20 `consteval` → C++26 反射 |
| 资源管理 | C++11 智能指针 | C++20 Ranges/Concepts → C++26 契约 |
| 错误处理 | C++11 异常 | C++23 `expected` → C++26 契约 |
| 并发/异步 | C++11 thread | C++20 协程 → C++26 Senders/Receivers |
| 模板表达力 | C++11 variadic | C++17 fold → C++20 Concepts/Ranges |
| 编译模型 | 头文件 | C++20 模块 |

**一句话总结方向**：让 C++ 既保留"贴近硬件、零开销"的硬核底色，又通过类型系统、编译期计算、模块化与库的扩张，把复杂性和错误推向编译期，让"写得像高级语言、跑得像 C"成为常态。C++26 的反射 + 契约 + 统一异步，是这个方向迄今最激进的一次推进。
