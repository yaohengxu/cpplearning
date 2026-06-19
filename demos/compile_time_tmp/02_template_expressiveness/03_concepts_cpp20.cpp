// ─────────────────────────────────────────────────────────────
// 主题: 模板表达力 · C++20 Concepts
// 章节: 讲解文档 三.3
// 标准: C++20
// 单独编译: g++-13 -std=c++20 03_concepts_cpp20.cpp -o t && ./t
// 演示: 自定义 concept、requires 子句、concept 约束重载优先级。
//       取代晦涩的 enable_if/SFINAE，错误信息清晰、可读、可排序。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <concepts>
#include <string>

// ── 1) 用标准 concept 直接约束 ──
template <std::integral T>
T twice(T x) { return x * 2; }    // 只接受整数类型

// ── 2) 自定义 concept ──
template <class T>
concept Addable = requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
};

template <Addable T>
T add(T a, T b) { return a + b; }

// ── 3) 更复杂的 concept：要求有 size()、可迭代 ──
template <class T>
concept SizedContainer = requires(T c) {
    { c.size() } -> std::convertible_to<std::size_t>;
    c.begin();
    c.end();
};

template <SizedContainer C>
std::size_t total_size(const C& c) { return c.size(); }

// ── 4) 重载优先级：更"严格/特化"的 concept 优先 ──
//      通用版：任意 Addable
template <class T>  requires Addable<T>
std::string describe(T) { return "generic addable"; }

//      更严格版：既是 Addable 又是 integral
template <class T>  requires Addable<T> && std::integral<T>
std::string describe(T) { return "addable + integral"; }

int main() {
    std::cout << "twice(21)       = " << twice(21) << "\n";        // 42
    // twice(3.14);  // ❌ 编译错误：double 不满足 std::integral

    std::cout << "add(3,4)        = " << add(3, 4) << "\n";
    std::cout << "add(std::string) = " << add(std::string("a"), std::string("b")) << "\n";

    std::string s = "hello";
    std::cout << "total_size(str) = " << total_size(s) << "\n";    // 5

    // 重载排序：int 同时满足两个 concept，更严格的胜出
    std::cout << "describe(1)     = " << describe(1) << "\n";      // addable + integral
    std::cout << "describe(3.14)  = " << describe(3.14) << "\n";   // generic addable

    return 0;
}
