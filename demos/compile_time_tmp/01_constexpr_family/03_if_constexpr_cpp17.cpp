// ─────────────────────────────────────────────────────────────
// 主题: 编译期值计算 · C++17 if constexpr
// 章节: 讲解文档 二.3
// 标准: C++17
// 单独编译: g++-13 -std=c++17 03_if_constexpr_cpp17.cpp -o t && ./t
// 演示: if constexpr 在编译期裁剪分支——不满足的分支不会被实例化，
//       解决了大量 SFINAE 难题。对比普通 if（运行期，两分支都要编译）。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <type_traits>
#include <vector>
#include <string>

// 编译期分支示例：根据类型选择不同行为。
// 对指针解引用，对算术类型原样返回，对容器累加元素。
template <class T>
auto first_value(const T& v) {
    if constexpr (std::is_pointer_v<T>) {
        return *v;                       // 仅 T 为指针时实例化
    } else if constexpr (std::is_arithmetic_v<T>) {
        return v;
    } else {
        return *v.begin();               // 仅容器分支编译这行
    }
}
template <class T>
long long sum_all(const T& container) {
    long long s = 0;
    for (const auto& x : container) {
        if constexpr (std::is_arithmetic_v<std::decay_t<decltype(x)>>)
            s += x;
        else
            s += x.size();  // 对字符串等累加其长度
    }
    return s;
}

int main() {
    int value = 42;
    int* ptr = &value;
    std::vector<int> v = {1, 2, 3, 4, 5};
    std::vector<std::string> words = {"hi", "world", "cpp"};

    std::cout << "first_value(ptr) = " << first_value(ptr) << "\n";   // 42
    std::cout << "first_value(v)   = " << first_value(v) << "\n";     // 1
    std::cout << "first_value(7)   = " << first_value(7) << "\n";     // 7

    std::cout << "sum_all(v)    = " << sum_all(v) << "\n";         // 15
    std::cout << "sum_all(words)= " << sum_all(words) << "\n";     // 2+5+3 = 10

    // 关键点：sum_all 对 std::vector<std::string> 时，
    // if constexpr 裁剪掉了 s += x 那一支（x.size() 才被编译），
    // 反之亦然。普通 if 做不到——两分支都得能编译。

    return 0;
}
