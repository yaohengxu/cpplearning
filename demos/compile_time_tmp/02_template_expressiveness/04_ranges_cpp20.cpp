// ─────────────────────────────────────────────────────────────
// 主题: 模板表达力 · C++20 Ranges
// 章节: 讲解文档 三.4
// 标准: C++20
// 单独编译: g++-13 -std=c++20 04_ranges_cpp20.cpp -o t && ./t
// 演示: 视图(view)管道、惰性求值、iota 无限序列。
//       Ranges 把"算法+迭代器"升级为可组合的惰性管道，类型在编译期确定。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <ranges>
#include <vector>
#include <algorithm>

namespace rv = std::ranges::views;

int main() {
    std::vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

    // 1) 管道：过滤偶数 → 平方 → 取前 3 个
    auto result = v
        | rv::filter([](int x) { return x % 2 == 0; })   // 2,4,6,8,10
        | rv::transform([](int x) { return x * x; })     // 4,16,36,64,100
        | rv::take(3);                                    // 4,16,36  (惰性，只算到第3个)

    std::cout << "filter偶|平方|take3: ";
    for (int x : result) std::cout << x << " ";
    std::cout << "\n";

    // 2) iota 无限序列 + take —— 无需预分配，惰性生成
    std::cout << "自然数前 5 个的平方: ";
    for (int x : std::views::iota(1) | rv::transform([](int n){ return n*n; }) | rv::take(5))
        std::cout << x << " ";                            // 1 4 9 16 25
    std::cout << "\n";

    // 3) ranges 版算法：直接接受容器，无需 begin()/end()
    std::vector<int> data = {5, 3, 8, 1, 9, 2};
    std::ranges::sort(data);
    std::cout << "排序后: ";
    std::ranges::for_each(data, [](int x){ std::cout << x << " "; });
    std::cout << "\n";
    std::cout << "最小: " << *std::ranges::min_element(data) << "\n";

    // 4) 惰性证明：对无限序列取 take，不会真的无限循环
    auto first_evens = std::views::iota(1)
        | rv::filter([](int x){ return x % 2 == 0; })
        | rv::take(4);
    std::cout << "前4个偶数: ";
    for (int x : first_evens) std::cout << x << " ";      // 2 4 6 8
    std::cout << "\n";

    return 0;
}
