// ─────────────────────────────────────────────────────────────
// 主题: 编译期值计算 · C++11 constexpr
// 章节: 讲解文档 二.1
// 标准: C++11
// 单独编译: g++-13 -std=c++11 01_constexpr_cpp11.cpp -o t && ./t
// 演示: C++11 constexpr 函数只能有单条 return 语句；
//       但已能在编译期求值，可用于 static_assert / 数组大小 / 模板实参。
// ─────────────────────────────────────────────────────────────
#include <iostream>

// C++11 写法：单 return + 三目递归
constexpr int factorial(int n) {
    return n <= 1 ? 1 : n * factorial(n - 1);
}

// 编译期斐波那契
constexpr int fib(int n) {
    return n < 2 ? n : fib(n - 1) + fib(n - 2);
}

int main() {
    // 1) static_assert —— 编译期即可断言
    static_assert(factorial(5) == 120, "5! must be 120");
    static_assert(fib(10) == 55, "fib(10) must be 55");

    // 2) 用作数组大小（编译期常量）
    int arr[factorial(3)];   // int arr[6]
    std::cout << "数组大小 = factorial(3) = " << sizeof(arr) / sizeof(int) << "\n";

    // 3) 用作模板非类型实参
    std::cout << "factorial(5) = " << factorial(5) << "\n";
    std::cout << "fib(10)      = " << fib(10) << "\n";

    // 4) 运行期也能调用（参数非常量时退化为运行期求值）
    //    这里用运行期变量 x 模拟"非常量参数"，编译期不会算，留给运行期。
    int x = 6;
    std::cout << "运行期 factorial(" << x << ") = " << factorial(x) << "\n";

    return 0;
}
