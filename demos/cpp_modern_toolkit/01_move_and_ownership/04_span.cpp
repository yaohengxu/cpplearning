// ─────────────────────────────────────────────────────────────
// 主题: 资源管理 · std::span（C++20）
// 章节: 演化文档 C++20 std::span 数组视图
// 标准: C++20
// 单独编译: g++-13 -std=c++20 04_span.cpp -o t && ./t
// 演示: span 是"指针+长度"的现代化版本，非拥有视图，
//       统一 C 数组 / std::array / std::vector 的接口，零拷贝传参。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <span>
#include <array>
#include <vector>
#include <numeric>

// 一个函数处理所有连续内存容器——传 span，零拷贝
int sum(std::span<const int> data) {
    int s = 0;
    for (int x : data) s += x;
    return s;
}

// 修改视图指向的数据（非 const span）
void double_all(std::span<int> data) {
    for (int& x : data) x *= 2;
}

// 固定长度 span：编译期已知大小
long long dot(std::span<const int, 3> a, std::span<const int, 3> b) {
    return 1LL * a[0] * b[0] + 1LL * a[1] * b[1] + 1LL * a[2] * b[2];
}

int main() {
    int c_arr[]      = {1, 2, 3, 4, 5};
    std::array<int,5> arr = {10, 20, 30, 40, 50};
    std::vector<int>  vec = {100, 200, 300};

    std::cout << "=== 1) 统一接口：C数组/array/vector 都能传 ===\n";
    std::cout << "  sum(c_arr) = " << sum(c_arr) << "\n";   // 15
    std::cout << "  sum(arr)   = " << sum(arr) << "\n";     // 150
    std::cout << "  sum(vec)   = " << sum(vec) << "\n";     // 600

    std::cout << "\n=== 2) 零拷贝视图：可修改底层数据 ===\n";
    std::cout << "  原 vec: ";
    for (int x : vec) std::cout << x << " ";
    std::cout << "\n";
    double_all(vec);                  // 通过视图原地翻倍
    std::cout << "  double_all 后: ";
    for (int x : vec) std::cout << x << " ";
    std::cout << "\n";

    std::cout << "\n=== 3) 子视图 first/last/subspan ===\n";
    std::span<const int> s(c_arr);
    std::cout << "  完整: ";
    for (int x : s) std::cout << x << " ";
    std::cout << "\n  first(3): ";
    for (int x : s.first(3)) std::cout << x << " ";        // 1 2 3
    std::cout << "\n  last(2): ";
    for (int x : s.last(2)) std::cout << x << " ";         // 4 5
    std::cout << "\n  subspan(1,3): ";
    for (int x : s.subspan(1, 3)) std::cout << x << " ";   // 2 3 4
    std::cout << "\n";

    std::cout << "\n=== 4) 固定长度 span (编译期大小) ===\n";
    std::array<int,3> v1 = {1, 2, 3};
    std::array<int,3> v2 = {4, 5, 6};
    std::cout << "  dot({1,2,3},{4,5,6}) = " << dot(v1, v2) << "\n"; // 32

    std::cout << "\n=== 5) size/empty 信息 ===\n";
    std::span<int> empty;
    std::cout << "  empty.size()=" << empty.size()
              << "  empty.empty()=" << empty.empty() << "\n";
    std::cout << "  s.size()=" << s.size()
              << "  s.size_bytes()=" << s.size_bytes() << "\n";

    // span 本身小：动态 span = 2 个字（指针+大小），固定 span = 1 个指针
    std::cout << "\n  sizeof(span<int>)      = " << sizeof(std::span<int>) << "\n";
    std::cout << "  sizeof(span<int,5>)    = " << sizeof(std::span<int,5>) << "\n";

    static_assert(std::is_same_v<std::span<int,5>::element_type, int>, "");

    std::cout << "\n结论：span 用一个类型统一了所有连续内存容器，零拷贝传参，\n"
              << "      比 (T*, size) 更安全（带边界信息），是现代 C++ 数组接口首选。\n";
    return 0;
}
