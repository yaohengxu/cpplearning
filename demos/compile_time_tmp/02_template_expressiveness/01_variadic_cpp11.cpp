// ─────────────────────────────────────────────────────────────
// 主题: 模板表达力 · C++11 变参模板 (variadic templates)
// 章节: 讲解文档 三.1
// 标准: C++11
// 单独编译: g++-13 -std=c++11 01_variadic_cpp11.cpp -o t && ./t
// 演示: 参数包 (parameter pack) + 递归展开 + 终止重载 + sizeof...
//       C++11 时代只能靠递归展开，C++17 后可改用 fold(见 02_fold_cpp17)。
// ─────────────────────────────────────────────────────────────
#include <iostream>

// ── 经典三件套：终止重载 + 递归重载 ──
void print() { /* 终止：参数包为空 */ }

template <class T, class... Rest>
void print(const T& first, const Rest&... rest) {
    std::cout << first;
    if (sizeof...(rest) != 0) std::cout << ", ";  // sizeof... 取包大小
    print(rest...);                                // 递归，每次剥一个
}

// ── 编译期求和：递归 + 终止 ──
constexpr int sum() { return 0; }                  // 终止
template <class T, class... Rest>
constexpr int sum(const T& first, const Rest&... rest) {
    return first + sum(rest...);
}

// ── 类型统计：把参数包大小当作编译期常量 ──
template <class... Args>
struct count_types {
    static constexpr int value = sizeof...(Args);
};

int main() {
    print(1, 3.14, "hello", 'x');                 // 1, 3.14, hello, x
    std::cout << "\n";

    std::cout << "sum(1,2,3,4,5) = " << sum(1, 2, 3, 4, 5) << "\n";   // 15
    static_assert(sum(1, 2, 3, 4, 5) == 15, "");

    std::cout << "count_types<int,double,char>::value = "
              << count_types<int, double, char>::value << "\n";        // 3
    static_assert(count_types<int, double, char>::value == 3, "");

    return 0;
}
