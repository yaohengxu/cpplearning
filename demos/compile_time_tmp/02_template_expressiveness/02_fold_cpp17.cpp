// ─────────────────────────────────────────────────────────────
// 主题: 模板表达力 · C++17 Fold 表达式
// 章节: 讲解文档 三.2
// 标准: C++17
// 单独编译: g++-13 -std=c++17 02_fold_cpp17.cpp -o t && ./t
// 演示: 四种 fold 形态，一行展开参数包，彻底干掉样板递归。
//   一元右 fold:  (pack op ...)        → ((e1 op e2) op e3) ...
//   一元左 fold:  (... op pack)        → e1 op (e2 op (e3 ...))
//   二元右 fold:  (pack op ... op init)→ ((e1 op e2) op e3) op ... op init
//   二元左 fold:  (init op ... op pack)→ init op (e1 op (e2 op ...))
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <string>

// 一元右 fold：求和、求积
template <class... Args>
constexpr auto sum(Args... args) { return (args + ...); }          // 右 fold

template <class... Args>
constexpr auto product(Args... args) { return (args * ...); }

// 一元左 fold：累减、累除（方向影响结果，适合演示左 fold）
template <class... Args>
constexpr auto sub_left(Args... args) { return (... - args); }     // 左 fold: ((a-b)-c)-...

// 二元右 fold：带初值，空包也安全（返回初值）
template <class... Args>
constexpr auto sum_with_init(Args... args) { return (args + ... + 0); }

// 逗号 fold：按顺序执行（打印用）
template <class... Args>
void print_all(const Args&... args) {
    ((std::cout << args << " "), ...) << "\n";                     // 逗号右 fold
}

// 逻辑 fold：全部为真 / 任一为真
template <class... Args>
constexpr bool all(Args... args) { return (... && args); }         // 左 fold，空包为 true
template <class... Args>
constexpr bool any(Args... args) { return (args || ...); }         // 右 fold，空包为 false

int main() {
    std::cout << "sum(1,2,3,4)        = " << sum(1, 2, 3, 4) << "\n";          // 10
    std::cout << "product(1,2,3,4)    = " << product(1, 2, 3, 4) << "\n";      // 24
    std::cout << "sub_left(10,3,2)    = " << sub_left(10, 3, 2) << "\n";       // (10-3)-2=5
    std::cout << "sum_with_init()     = " << sum_with_init() << "\n";          // 空包→0
    std::cout << "sum_with_init(1,2)  = " << sum_with_init(1, 2) << "\n";      // 3

    std::cout << "print_all: ";
    print_all("hello", 42, 3.14);

    static_assert(all(true, true, false) == false, "");
    static_assert(any(false, false, true) == true, "");
    std::cout << "all(true,true) = " << all(true, true) << "\n";               // 1
    std::cout << "any(false,false) = " << any(false, false) << "\n";           // 0

    return 0;
}
