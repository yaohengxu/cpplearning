// ─────────────────────────────────────────────────────────────
// 主题: 编译期值计算 · C++20 consteval / constinit
// 章节: 讲解文档 二.4
// 标准: C++20
// 单独编译: g++-13 -std=c++20 04_consteval_constinit_cpp20.cpp -o t && ./t
// 演示:
//   consteval —— 立即函数(immediate function)，强制必须在编译期求值；
//                传非常量参数会编译失败(下面有注释掉的失败行)。
//   constinit —— 保证变量编译期初始化，但运行期可变(区别于 const)。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <array>

// consteval: 必须编译期求值
consteval int square(int x) { return x * x; }

// consteval 可调用 constexpr，反过来 constexpr 函数里调用 consteval 仍要求编译期实参
consteval int cube(int x) { return x * square(x); }

// constinit: 编译期初始化，但运行期可改
constinit int counter = square(3);   // = 9，编译期初始化

// 对比：constexpr 变量既是编译期常量又不可变
constexpr int fixed_const = square(4);  // = 16

// 用 consteval 在编译期生成查找表
consteval std::array<int, 5> make_powers(int base) {
    std::array<int, 5> a{};
    int p = 1;
    for (int i = 0; i < 5; ++i) { p *= base; a[i] = p; }
    return a;
}

int main() {
    // 1) consteval 结果可用于 static_assert（编译期）
    static_assert(square(5) == 25, "");
    static_assert(cube(3) == 27, "");

    // 2) constinit 变量运行期可变
    std::cout << "counter 初始 = " << counter << "\n";   // 9
    counter = 100;                                        // OK，可变
    std::cout << "counter 修改 = " << counter << "\n";    // 100

    // 3) constexpr 变量不可变
    std::cout << "fixed_const = " << fixed_const << "\n"; // 16
    // fixed_const = 1;  // 错误：const

    // 4) 编译期生成表
    constexpr auto powers2 = make_powers(2);
    std::cout << "2 的幂: ";
    for (int x : powers2) std::cout << x << " ";          // 2 4 8 16 32
    std::cout << "\n";

    // 5) 取一个运行期值传给 consteval 会编译失败：
    //    int r; std::cin >> r; int s = square(r);   // ❌ 错误：r 不是常量表达式
    //    这正是 consteval 与 constexpr 的根本区别——它强制编译期求值。

    return 0;
}
