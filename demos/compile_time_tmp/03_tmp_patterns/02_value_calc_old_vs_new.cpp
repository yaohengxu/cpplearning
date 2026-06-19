// ─────────────────────────────────────────────────────────────
// 主题: TMP 范式 · 编译期值计算（旧 vs 新）
// 章节: 讲解文档 四.2
// 标准: C++17
// 单独编译: g++-13 -std=c++17 02_value_calc_old_vs_new.cpp -o t && ./t
// 演示: 同一个编译期计算，两种写法对照。
//   旧: 模板递归 + 特化终止（函数式编程风格，繁琐）
//   新: C++14 constexpr 函数（像普通函数，清晰）
// 结论: 值计算用 constexpr 函数，类型计算才用模板特化/traits。
// ─────────────────────────────────────────────────────────────
#include <iostream>

// ════════════════ 旧写法：模板递归 ════════════════
//   模板实例化 = 函数应用，特化 = 模式匹配，递归 = 循环
template <int N>
struct FactorialTMP {
    static constexpr int value = N * FactorialTMP<N - 1>::value;
};
template <>
struct FactorialTMP<0> {                // 终止：模式匹配 N==0
    static constexpr int value = 1;
};

// 旧写法：编译期 pow
template <int Base, int Exp>
struct PowTMP {
    static constexpr int value = Base * PowTMP<Base, Exp - 1>::value;
};
template <int Base>
struct PowTMP<Base, 0> {
    static constexpr int value = 1;
};

// ════════════════ 新写法：constexpr 函数 ════════════════
constexpr int factorial(int n) {
    int r = 1;
    for (int i = 2; i <= n; ++i) r *= i;
    return r;
}

constexpr int pow_int(int base, int exp) {
    int r = 1;
    for (int i = 0; i < exp; ++i) r *= base;
    return r;
}

int main() {
    // 两种写法结果完全一致，都在编译期求值
    static_assert(FactorialTMP<5>::value == 120, "");
    static_assert(factorial(5) == 120, "");
    static_assert(PowTMP<2, 10>::value == 1024, "");
    static_assert(pow_int(2, 10) == 1024, "");

    std::cout << "旧 FactorialTMP<5>::value = " << FactorialTMP<5>::value << "\n";
    std::cout << "新 factorial(5)           = " << factorial(5) << "\n";
    std::cout << "旧 PowTMP<2,10>::value    = " << PowTMP<2, 10>::value << "\n";
    std::cout << "新 pow_int(2,10)          = " << pow_int(2, 10) << "\n";

    // 新写法还能处理运行期输入，旧写法只能用编译期常量
    int n = 6;
    std::cout << "新写法运行期 factorial(" << n << ") = " << factorial(n) << "\n";
    // FactorialTMP<n>::value;  // ❌ n 不是编译期常量，模板实参必须是常量

    std::cout << "\n结论：值计算请用 constexpr 函数，可读、可复用、可运行期调用。\n";

    return 0;
}
