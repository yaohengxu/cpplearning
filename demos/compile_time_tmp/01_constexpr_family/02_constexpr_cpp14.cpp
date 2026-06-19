// ─────────────────────────────────────────────────────────────
// 主题: 编译期值计算 · C++14 放宽 constexpr
// 章节: 讲解文档 二.2
// 标准: C++14
// 单独编译: g++-13 -std=c++14 02_constexpr_cpp14.cpp -o t && ./t
// 演示: C++14 放宽——允许多条语句、局部变量、循环、if/switch，
//       编译期代码长得像普通函数。还能用 constexpr 修改局部变量、填充数组。
// ─────────────────────────────────────────────────────────────
#include <iostream>

// 同一个 factorial，C++14 可写成循环版，可读性远超 C++11 的三目递归
constexpr int factorial(int n) {
    int r = 1;                       // 允许局部变量
    for (int i = 2; i <= n; ++i)     // 允许循环
        r *= i;                      // 允许修改变量（C++14 起允许）
    return r;
}

// 编译期填充数组 —— C++11 做不到，C++14 可以
constexpr int N = 10;
constexpr int make_square(int i) { return i * i; }

// C++14 constexpr 函数可在编译期被用来初始化 std::array（配合 constexpr 上下文）
struct SquareTable {
    int data[N];
    constexpr SquareTable() : data{} {
        for (int i = 0; i < N; ++i) data[i] = make_square(i);
    }
};

constexpr int gcd(int a, int b) {   // 辗转相除，含 while 循环
    while (b != 0) {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

int main() {
    static_assert(factorial(5) == 120, "");
    static_assert(factorial(10) == 3628800, "");
    static_assert(gcd(48, 36) == 12, "");

    // 编译期构造的表
    constexpr SquareTable table{};
    static_assert(table.data[7] == 49, "");

    std::cout << "factorial(5)  = " << factorial(5) << "\n";
    std::cout << "factorial(10) = " << factorial(10) << "\n";
    std::cout << "gcd(48, 36)   = " << gcd(48, 36) << "\n";
    std::cout << "SquareTable: ";
    for (int i = 0; i < N; ++i) std::cout << table.data[i] << " ";
    std::cout << "\n";

    return 0;
}
