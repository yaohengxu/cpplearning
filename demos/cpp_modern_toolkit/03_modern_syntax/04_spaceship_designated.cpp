// ─────────────────────────────────────────────────────────────
// 主题: 日常语法 · <=> 飞船运算符 + 指定初始化
// 章节: 演化文档 C++20 三向比较 / 指定初始化
// 标准: C++20
// 单独编译: g++-13 -std=c++20 04_spaceship_designated.cpp -o t && ./t
// 演示:
//   1) operator<=> 默认实现自动生成全套比较（< <= > >= == !=）
//   2) 三向比较返回 strong/weak/partial_ordering
//   3) 指定初始化 Point{.x=1, .y=2}
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <compare>
#include <string>
#include <vector>
#include <algorithm>

// 1) 一行 default <=> → 6 个比较运算符全有
struct Point {
    int x, y;
    auto operator<=>(const Point&) const = default;
};

// 2) 自定义 <=>：按字典序比较
struct Version {
    int major, minor, patch;
    auto operator<=>(const Version& o) const {
        if (auto c = major <=> o.major; c != 0) return c;
        if (auto c = minor <=> o.minor; c != 0) return c;
        return patch <=> o.patch;
    }
    bool operator==(const Version& o) const = default;  // <=> 不自动生成 ==
};

// 3) 浮点用 partial_ordering（NaN 不可比）
struct FloatWrap {
    double v;
    auto operator<=>(const FloatWrap&) const = default;  // double → partial_ordering
};

struct Options {
    int timeout = 30;
    bool verbose = false;
    std::string mode = "default";
};

int main() {
    std::cout << "=== 1) default <=> 全套比较自动生成 ===\n";
    Point a{1, 2}, b{1, 3};
    std::cout << std::boolalpha;
    std::cout << "  a < b  : " << (a < b) << "\n";   // true
    std::cout << "  a <= b : " << (a <= b) << "\n";  // true
    std::cout << "  a > b  : " << (a > b) << "\n";   // false
    std::cout << "  a >= b : " << (a >= b) << "\n";  // false
    std::cout << "  a == b : " << (a == b) << "\n";  // false
    std::cout << "  a != b : " << (a != b) << "\n";  // true

    // constexpr 上下文验证：<=> 生成的比较是编译期可用的
    constexpr Point ca{1, 2}, cb{1, 3};
    static_assert(ca < cb);
    static_assert(!(ca > cb));
    static_assert(ca != cb);

    std::cout << "\n=== 2) 自定义 <=> 字典序 ===\n";
    Version v1{1, 2, 3}, v2{1, 2, 5}, v3{1, 2, 3};
    std::cout << "  v1 < v2 : " << (v1 < v2) << "\n";   // true
    std::cout << "  v1 == v3: " << (v1 == v3) << "\n";  // true
    std::cout << "  v2 > v1 : " << (v2 > v1) << "\n";   // true

    std::cout << "\n=== 3) 三向比较的返回值类型 ===\n";
    auto c1 = 1 <=> 2;                 // int → strong_ordering
    auto c2 = FloatWrap{1.0} <=> FloatWrap{2.0};  // partial_ordering
    std::cout << "  1 <=> 2 = ";
    if (c1 < 0) std::cout << "less\n";
    auto c3 = 2 <=> 2;
    std::cout << "  2 <=> 2 = ";
    if (c3 == 0) std::cout << "equal\n";

    std::cout << "\n=== 4) 指定初始化：按成员名初始化 ===\n";
    Options o1{.verbose = true};                  // timeout/mode 用默认
    Options o2{.timeout = 60, .mode = "strict"};  // verbose 用默认
    std::cout << "  o1: timeout=" << o1.timeout
              << " verbose=" << o1.verbose
              << " mode=" << o1.mode << "\n";
    std::cout << "  o2: timeout=" << o2.timeout
              << " verbose=" << o2.verbose
              << " mode=" << o2.mode << "\n";

    // 聚合体指定初始化
    Point p{.x = 10, .y = 20};
    std::cout << "  Point{.x=10,.y=20} → " << p.x << "," << p.y << "\n";

    std::cout << "\n=== 5) 在容器排序/查找中的应用 ===\n";
    std::vector<Version> vs = {{1,0,0}, {2,0,0}, {1,5,0}, {1,0,1}};
    std::sort(vs.begin(), vs.end());   // 用 <=> 提供的比较
    std::cout << "  排序后版本: ";
    for (const auto& v : vs)
        std::cout << v.major << "." << v.minor << "." << v.patch << " ";
    std::cout << "\n";

    std::cout << "\n结论：<=> 一行生成全套比较，区分 strong/weak/partial_ordering；\n"
              << "      指定初始化按成员名赋值更清晰、抗重构（加成员不破坏旧代码）。\n"
              << "      注意：C++ 指定初始化须按声明顺序写、不能跳跃。\n";
    return 0;
}
