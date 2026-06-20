// ─────────────────────────────────────────────────────────────
// 主题: TMP 范式 · 类型计算 (type traits)
// 章节: 讲解文档 四.1
// 标准: C++17
// 单独编译: g++-13 -std=c++17 01_type_traits.cpp -o t && ./t
// 演示: 用模板特化做"类型上的 if-else"。
//       手写 remove_const 与标准库 std::remove_const_t 对照；
//       模板特化 = 模式匹配，using = 类型别名返回。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <cstdint>
#include <type_traits>

// ── 手写 remove_const：主模板 + 偏特化 ──
template <class T> struct my_remove_const          { using type = T; };
template <class T> struct my_remove_const<const T> { using type = T; };
template <class T> using my_remove_const_t = typename my_remove_const<T>::type;

// ── 手写 add_const ──
template <class T> struct my_add_const { using type = const T; };
template <class T> using my_add_const_t = typename my_add_const<T>::type;

// ── 条件类型选择（手写 std::conditional）──
template <bool Cond, class T, class F>
struct my_conditional { using type = T; };
template <class T, class F>
struct my_conditional<false, T, F> { using type = F; };
template <bool C, class T, class F>
using my_conditional_t = typename my_conditional<C, T, F>::type;

// 辅助：打印类型名（编译期不可直接拿名字，这里用 is_same 验证）
//
// std::is_same_v<A, B> 是 C++17 引入的变量模板（variable template），
// 等价于 std::is_same<A, B>::value（C++11 写法），返回编译期 bool：
//   - A 和 B 是同一类型 → true
//   - A 和 B 不是同一类型 → false
// 用途：在编译期或运行期验证类型变换的结果是否符合预期。
template <class A, class B>
void check_same(const char* label) {
    std::cout << label << ": "
              << (std::is_same_v<A, B> ? "✓ 相同" : "✗ 不同") << "\n";
}

int main() {
    // 1) remove_const
    check_same<my_remove_const_t<const int>, int>("remove_const<const int>");
    check_same<std::remove_const_t<const int>, int>("std 版本");

    // 2) add_const
    check_same<my_add_const_t<int>, const int>("add_const<int>");

    // 3) conditional —— 编译期三元
    using chosen = my_conditional_t<sizeof(int) == 4, int, long>;
    check_same<chosen, int>("conditional(4字节?int:long)");

    // 4) 标准库 traits 一览（值 traits 用 *_v）
    std::cout << "\nis_integral_v<int>       = " << std::is_integral_v<int> << "\n";
    std::cout << "is_integral_v<double>    = " << std::is_integral_v<double> << "\n";
    std::cout << "is_pointer_v<int*>       = " << std::is_pointer_v<int*> << "\n";
    std::cout << "is_same_v<int,int32_t>   = " << std::is_same_v<int, std::int32_t> << "\n";

    // 5) 组合：decay —— 去引用、去顶层 const、数组/函数转指针
    check_same<std::decay_t<const int&>, int>("decay<const int&>");

    // 编译期断言
    static_assert(std::is_same_v<my_remove_const_t<const double>, double>, "");
    static_assert(std::is_same_v<my_conditional_t<true, char, long>, char>, "");

    return 0;
}
