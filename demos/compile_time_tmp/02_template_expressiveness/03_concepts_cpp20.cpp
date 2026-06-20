// ─────────────────────────────────────────────────────────────
// 主题: 模板表达力 · C++20 Concepts 详解
// 章节: 讲解文档 三.3
// 标准: C++20
// 单独编译: g++-13 -std=c++20 03_concepts_cpp20.cpp -o t && ./t
// 演示: 1) 标准 concept 约束  2) 自定义 concept  3) requires 表达式
//       4) 约束重载优先级  5) 短语法  6) 与 SFINAE 对比
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <concepts>
#include <string>
#include <vector>
#include <type_traits>

// ═══════════════════════════════════════════════════════════════
// 1) 标准 concept 约束 — 直接用 <concepts> 里的 concept
// ═══════════════════════════════════════════════════════════════

// C++20 之前：template<typename T> T twice(T x)
// C++20：在模板参数上直接写 concept 名，语义一目了然
template <std::integral T>
T twice(T x) { return x * 2; }

// 等价写法：requires 子句（长语法）
template <typename T>  requires std::integral<T>
T twice_v2(T x) { return x * 2; }

// 等价写法：尾置 requires（放在参数列表后）
// template <typename T>
// T twice_v3(T x) requires std::integral<T> { return x * 2; }

// ═══════════════════════════════════════════════════════════════
// 2) 自定义 concept — requires 表达式
// ═══════════════════════════════════════════════════════════════

// requires 表达式的语法：
//   requires (参数列表) {
//       表达式;               // 简单要求：表达式必须合法
//       { 表达式 } -> 类型约束; // 类型要求：表达式结果必须满足约束
//       requires 条件;        // 嵌套要求：编译期布尔条件
//   }

// 2a) 最简单的 concept：只要 a+b 合法即可
template <class T>
concept Addable = requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
};

template <Addable T>
T add(T a, T b) { return a + b; }

// 2b) 多重要求：有 size()、可迭代、可下标访问
//
// requires 表达式里有三种要求：
//   - 简单要求（无 {}）：只检查表达式能否编译通过，如 c.begin();
//   - 复合要求（{ expr } -> constraint）：既检查表达式合法，又约束返回类型
//   - 嵌套要求（requires 条件）：编译期布尔条件，如 requires sizeof(T) <= 4;
//
// { c.size() } -> std::convertible_to<std::size_t> 是复合要求，逐部分拆解：
//   { c.size() }                         —— 要求 c.size() 调用合法（T 必须有 size() 成员）
//   -> std::convertible_to<std::size_t>  —— 对返回类型的约束：size() 返回值必须能隐式转换为 size_t
//
// std::convertible_to<From, To> 定义在 <concepts> 中，等价于：
//   std::is_convertible_v<From, To> &&
//   requires { static_cast<To>(std::declval<From>()); };
// 即：From 可隐式转为 To，且 static_cast 也能转。
//
// 对 std::vector<int>，size() 返回 size_type（即 size_t），满足约束；
// 对 std::string，size() 同样返回 size_type，也满足。
template <class T>
concept Indexable = requires(T c, std::size_t i) {
    { c.size() }  -> std::convertible_to<std::size_t>;  // 复合要求：size() 合法且返回值可转 size_t
    c.begin();                                           // 简单要求：只要表达式合法
    c.end();                                             // 简单要求
    c[i];                                                // 简单要求
};

// 用 Indexable 约束的函数
template <Indexable C>
void print_first(const C& c) {
    if (c.size() > 0)
        std::cout << "first=" << c[0] << "\n";
}

// 2c) 嵌套 requires：编译期布尔条件
template <class T>
concept SmallType = requires {
    requires sizeof(T) <= 4;   // 嵌套 requires + 编译期布尔
};

// 2d) 组合 concept：用 && 和 || 组合
template <class T>
concept PrintableAddable = Addable<T> && requires(T a) {
    { std::cout << a };  // 支持 operator<<
};

// ═══════════════════════════════════════════════════════════════
// 3) 约束重载优先级 — 更"严格"的 concept 优先
//    规则：约束越多（子集越小），优先级越高。
//    C++20 通过"子包含"（subsumption）自动排序：signed_integral 包含 integral，
//    所以 requires signed_integral<T> 比 requires integral<T> 更特化，自动优先。
// ═══════════════════════════════════════════════════════════════

// 通用版：任意 Addable
template <class T>  requires Addable<T>
std::string describe(T) { return "generic addable"; }

// 更严格版：Addable + integral（子集更小，优先级更高）
template <class T>  requires Addable<T> && std::integral<T>
std::string describe(T) { return "addable + integral"; }

// 最严格版：Addable + signed_integral（最特化，最高优先级）
// signed_integral<T> 子包含 integral<T>，形成完整排序
template <class T>  requires Addable<T> && std::signed_integral<T>
std::string describe(T) { return "addable + signed_integral"; }

// ═══════════════════════════════════════════════════════════════
// 4) 短语法：auto + concept 直接约束参数
// ═══════════════════════════════════════════════════════════════

// 不用 template<>，直接在参数类型写 concept 名
auto triple(std::integral auto x) { return x * 3; }

// 等价于:
// template <std::integral T> auto triple(T x) { return x * 3; }

// 多参数各自约束
auto multiply(std::integral auto a, std::integral auto b) { return a * b; }

// ═══════════════════════════════════════════════════════════════
// 5) 与旧式 SFINAE 对比
// ═══════════════════════════════════════════════════════════════

// 旧写法（C++17）：enable_if + type_traits，错误信息晦涩
template <typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
T old_twice(T x) { return x * 2; }

// 新写法（C++20）：concept，错误信息清晰
// template <std::integral T> T twice(T x) { ... }   // 就是上面定义的

// ──── main ────
int main() {
    // 1) 标准 concept 约束
    std::cout << "=== 标准 concept ===\n";
    std::cout << "twice(21) = " << twice(21) << "\n";        // 42
    std::cout << "twice_v2(21) = " << twice_v2(21) << "\n";  // 42
    // twice(3.14);  // ❌ 编译错误：double 不满足 std::integral
    //                // 错误信息直接说 "double does not satisfy integral"

    // 2) 自定义 concept
    std::cout << "\n=== 自定义 concept ===\n";
    std::cout << "add(3, 4) = " << add(3, 4) << "\n";
    std::cout << "add(string) = " << add(std::string("a"), std::string("b")) << "\n";

    std::vector<int> v{10, 20, 30};
    print_first(v);                                        // first=10
    std::string s = "hello";
    print_first(s);                                        // first=h (operator[] on string)

    // SmallType 检查
    std::cout << "SmallType<int>   = " << SmallType<int> << "\n";    // 1 (4 bytes)
    std::cout << "SmallType<double>= " << SmallType<double> << "\n"; // 0 (8 bytes)

    // 3) 重载优先级：约束越多越优先
    //    signed_integral > integral > Addable（子包含排序）
    std::cout << "\n=== 约束重载优先级 ===\n";
    std::cout << "describe(1)    = " << describe(1) << "\n";      // addable + signed_integral
    std::cout << "describe(1u)   = " << describe(1u) << "\n";     // addable + integral（unsigned 不是 signed）
    std::cout << "describe(3.14) = " << describe(3.14) << "\n";   // generic addable

    // 4) 短语法
    std::cout << "\n=== 短语法 ===\n";
    std::cout << "triple(7) = " << triple(7) << "\n";        // 21
    std::cout << "multiply(3, 4) = " << multiply(3, 4) << "\n"; // 12
    // triple(3.14);  // ❌ double 不满足 integral

    // 5) SFINAE 对比（两者行为一致，但 concept 错误信息更友好）
    std::cout << "\n=== SFINAE 对比 ===\n";
    std::cout << "old_twice(21) = " << old_twice(21) << "\n";  // 42
    // old_twice(3.14);  // ❌ 也能拦住，但错误信息是一堆模板展开堆栈

    std::cout << "\n全部通过 ✅\n";
    return 0;
}
