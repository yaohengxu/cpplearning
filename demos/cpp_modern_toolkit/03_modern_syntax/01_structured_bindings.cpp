// ─────────────────────────────────────────────────────────────
// 主题: 日常语法 · 结构化绑定 + if/switch 初始化器
// 章节: 演化文档 C++17 结构化绑定 / if-init
// 标准: C++17（用 C++20 编译以配 views::enumerate 对照）
// 单独编译: g++-13 -std=c++20 01_structured_bindings.cpp -o t && ./t
// 演示:
//   1) 解包 pair / tuple / array / 聚合体
//   2) 遍历 map 同时拿 key/value
//   3) if/switch 带初始化器缩小作用域
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <utility>
#include <tuple>
#include <array>
#include <map>
#include <string>
#include <optional>
#include <vector>

struct Point { int x, y; };

// 多返回值
std::tuple<int, double, std::string> get_data() {
    return {42, 3.14, "hello"};
}

std::optional<int> find_even(const std::vector<int>& v) {
    for (int x : v) if (x % 2 == 0) return x;
    return std::nullopt;
}

int main() {
    std::cout << "=== 1) 解包 pair / tuple / array / 聚合体 ===\n";
    std::pair p{1, 2.5};
    auto [i, d] = p;                          // pair → 两个变量
    std::cout << "  pair: i=" << i << " d=" << d << "\n";

    auto [a, b, c] = get_data();              // tuple → 三个变量
    std::cout << "  tuple: a=" << a << " b=" << b << " c=" << c << "\n";

    std::array arr{10, 20, 30};
    auto [x0, x1, x2] = arr;                  // array
    std::cout << "  array: " << x0 << " " << x1 << " " << x2 << "\n";

    auto [px, py] = Point{3, 4};              // 聚合体
    std::cout << "  Point: x=" << px << " y=" << py << "\n";

    std::cout << "\n=== 2) 遍历 map 同时拿 key/value ===\n";
    std::map<std::string, int> ages = {{"Alice", 30}, {"Bob", 25}, {"Carol", 28}};
    for (const auto& [name, age] : ages) {    // 告别 it->first / it->second
        std::cout << "  " << name << " : " << age << "\n";
    }

    std::cout << "\n=== 3) if 带初始化器：取值+判断合并 ===\n";
    std::map<std::string, int> score = {{"math", 90}, {"english", 85}};
    if (auto it = score.find("math"); it != score.end()) {   // it 仅在此作用域
        std::cout << "  math 分数 = " << it->second << "\n";
    }
    // it 在此已不可见，不污染外层作用域
    if (auto it = score.find("physics"); it == score.end()) {
        std::cout << "  physics 不存在\n";
    }

    std::cout << "\n=== 4) switch 带初始化器 ===\n";
    for (int n = 0; n < 3; ++n) {
        switch (auto val = n * 10; val) {     // val 仅在 switch 作用域
            case 0:  std::cout << "  n=" << n << " → 零\n"; break;
            case 10: std::cout << "  n=" << n << " → 十\n"; break;
            default: std::cout << "  n=" << n << " → " << val << "\n"; break;
        }
    }

    std::cout << "\n=== 5) 解包 optional（C++17 无 pattern，用 if-init 模拟）===\n";
    std::vector<int> v{1, 3, 5, 7, 8};
    if (auto r = find_even(v); r) {
        std::cout << "  找到偶数: " << *r << "\n";
    } else {
        std::cout << "  无偶数\n";
    }

    std::cout << "\n结论：结构化绑定让多值解包一行搞定；if/switch init 缩小变量作用域，\n"
              << "      避免『声明在外只为判断一次』的作用域泄漏。\n";
    return 0;
}
