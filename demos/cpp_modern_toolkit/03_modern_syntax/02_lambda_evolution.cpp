// ─────────────────────────────────────────────────────────────
// 主题: 日常语法 · Lambda 演进
// 章节: 演化文档 C++11 lambda → C++14 泛型 lambda → C++20 模板 lambda
// 标准: C++20（覆盖 C++11/14/20 三代写法）
// 单独编译: g++-13 -std=c++20 02_lambda_evolution.cpp -o t && ./t
// 演示: lambda 从 C++11 到 C++20 的演进：
//   C++11: 基础 lambda（固定类型参数、捕获）
//   C++14: 泛型 lambda（auto 参数）+ init 捕获（[p=expr]）
//   C++20: 模板 lambda（[]<class T>(T)）+ 泛型 lambda 显式类型
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
#include <memory>
#include <functional>

int main() {
    std::cout << "=== 1) C++11 基础 lambda：固定类型 + 捕获 ===\n";
    int factor = 3;
    auto mul = [factor](int x) { return x * factor; };   // 按值捕获 factor
    std::cout << "  mul(5) = " << mul(5) << "\n";        // 15

    int counter = 0;
    auto bump = [&counter] { ++counter; };                // 按引用捕获
    bump(); bump(); bump();
    std::cout << "  bump 三次后 counter = " << counter << "\n";  // 3

    std::cout << "\n=== 2) C++14 泛型 lambda：auto 参数（模板 operator()）===\n";
    auto add = [](auto a, auto b) { return a + b; };      // 一个 lambda 通吃多类型
    std::cout << "  add(1,2)        = " << add(1, 2) << "\n";
    std::cout << "  add(1.5,2.5)    = " << add(1.5, 2.5) << "\n";
    std::cout << "  add(string)     = " << add(std::string("a"), std::string("b")) << "\n";

    std::cout << "\n=== 3) C++14 init 捕获：[p=expr] 在捕获处求值/移动 ===\n";
    auto sp = std::make_unique<int>(42);
    // 把 unique_ptr 移动进 lambda（C++14 init capture 才能做到）
    auto owner = [p = std::move(sp)] { return *p; };
    std::cout << "  owner() = " << owner() << "\n";
    std::cout << "  移动后原 sp = " << (sp ? "非空" : "空") << "\n";

    // init 捕获也用于捕获移动语义值或计算值
    auto with_size = [n = std::vector<int>{1,2,3}.size()] { return n; };
    std::cout << "  with_size() = " << with_size() << "\n";

    std::cout << "\n=== 4) C++20 模板 lambda：显式模板参数 ===\n";
    // []<class T>(T x) 明确写出模板参数，可对 T 做约束/特化
    auto type_name = []<class T>(const T&) {
        if constexpr (std::is_integral_v<T>) return "integral";
        else if constexpr (std::is_floating_point_v<T>) return "floating";
        else return "other";
    };
    std::cout << "  int:    " << type_name(1) << "\n";
    std::cout << "  double: " << type_name(1.0) << "\n";
    std::cout << "  string: " << type_name(std::string("x")) << "\n";

    // 模板 lambda 接收"参数包"，转调打印每个元素类型大小
    auto sizes = []<class... Ts>(Ts... ts) {
        return ((sizeof(ts)) + ...);   // 配 fold 累加字节数
    };
    std::cout << "  sizes(int,char,double) = " << sizes(1, 'a', 1.0) << " 字节\n";

    std::cout << "\n=== 5) 实战：泛型 lambda 做自定义排序/变换 ===\n";
    std::vector<std::string> words = {"banana", "apple", "cherry"};
    std::ranges::sort(words, [](const auto& a, const auto& b) { return a < b; });
    std::cout << "  排序: ";
    for (const auto& w : words) std::cout << w << " ";
    std::cout << "\n";
    std::vector<int> nums = {1, 2, 3, 4, 5};
    std::vector<int> squared;
    std::ranges::transform(nums, std::back_inserter(squared),
                           [](auto x) { return x * x; });
    std::cout << "  平方: ";
    for (auto x : squared) std::cout << x << " ";
    std::cout << "\n";

    // lambda 类型可存进 std::function / move_only_function
    std::function<int(int)> f = [factor](int x) { return x * factor; };
    std::cout << "  std::function f(5) = " << f(5) << "\n";

    std::cout << "\n结论：lambda 从『固定类型』→『泛型(auto)』→『模板(<class T>)』逐步增强；\n"
              << "      init 捕获让移动捕获成为可能，模板 lambda 让泛型算法用 lambda 更灵活。\n";
    return 0;
}
