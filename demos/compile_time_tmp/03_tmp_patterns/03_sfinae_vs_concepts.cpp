// ─────────────────────────────────────────────────────────────
// 主题: TMP 范式 · SFINAE/enable_if vs Concepts —— 同一件事的新旧对照
// 章节: 讲解文档 四.3（"把 SFINAE 变成人话"）
// 标准: C++20（同时演示 SFINAE 旧法与 Concepts 新法）
// 单独编译: g++-13 -std=c++20 03_sfinae_vs_concepts.cpp -o t && ./t
//
// 演示三种场景，每场都给「enable_if/SFINAE 旧法」与「Concepts 新法」对照：
//   场景1: 约束函数只接受整数 (最经典的 enable_if 用法)
//   场景2: 检测类型是否有 size() 成员
//   场景3: 按是否有 size() 选重载
// 结论: enable_if/SFINAE 晦涩、错误信息灾难；Concepts 清晰、可读、可排序。
//
// 错误信息对比 (放开 main() 里 twice(3.14) 各跑一次可见):
//   enable_if 旧法: "no type named 'type' in 'struct std::enable_if<false, void>'"
//                   —— 报的是 enable_if 内部实现细节, 不告诉你是"不是整数"。
//   Concept  新法: "constraints not satisfied ... required for the satisfaction of
//                   'integral<T>' [with T = double] ... 'is_integral_v<double>' = false"
//                   —— 直接说清: double 不满足 integral 概念。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <type_traits>
#include <vector>
#include <string>

// ═══════════════════════════════════════════════════════════════
// 场景1: 函数只接受整数类型 —— 最经典的 enable_if vs Concepts
// ═══════════════════════════════════════════════════════════════

// ── 旧法: enable_if 把约束塞进"默认模板参数"，靠 SFINAE 剔除非整数重载 ──
// 写法晦涩: bool 条件 + enable_if_t<..., type> = 0，约束藏在类型参数里。
template <class T,
          class = std::enable_if_t<std::is_integral_v<T>>>
T twice_sfinae(T x) { return x * 2; }
// 调用 twice_sfinae(3.14) 不会报"不接受浮点"，而是一长串模板替换失败。

// ── 新法: Concept 直接当约束，意图一目了然，错误信息会说"T 不满足 integral" ──
template <std::integral T>
T twice_concept(T x) { return x * 2; }

// ═══════════════════════════════════════════════════════════════
// 场景2: 检测类型是否有 size() 成员
// ═══════════════════════════════════════════════════════════════

// ── 旧法: void_t + 偏特化 (检测成员表达式的标准 SFINAE 套路) ──
template <class T, class = void>
struct has_size_sfinae : std::false_type {};
template <class T>
struct has_size_sfinae<T, std::void_t<decltype(std::declval<T>().size())>>
    : std::true_type {};

// ── 新法: requires 表达式直接定义一个 concept ──
template <class T>
concept HasSize = requires(T x) {
    { x.size() } -> std::convertible_to<std::size_t>;
};

// ═══════════════════════════════════════════════════════════════
// 场景3: 按是否有 size() 选重载
// ═══════════════════════════════════════════════════════════════

// ── 旧法: 两个重载都用 enable_if 互斥，凑出 if-else ──
template <class T,
          std::enable_if_t<has_size_sfinae<T>::value, int> = 0>
std::size_t get_size_sfinae(const T& x) { return x.size(); }
template <class T,
          std::enable_if_t<!has_size_sfinae<T>::value, int> = 0>
std::size_t get_size_sfinae(const T&) { return 0; }

// ── 新法: concept 约束的简写重载 + 通用回退 ──
std::size_t get_size_concept(const HasSize auto& x) { return x.size(); }
std::size_t get_size_concept(const auto&) { return 0; }

struct NoSize { int v; };

// 打印布尔值时显示 1/0 之外再给文字
const char* yn(bool b) { return b ? "yes" : "no"; }

int main() {
    std::cout << "=== 场景1: 只接受整数 (enable_if vs Concept) ===\n";
    std::cout << "twice_sfinae(21) = " << twice_sfinae(21) << "\n";
    std::cout << "twice_concept(21)= " << twice_concept(21) << "\n";
    // twice_sfinae(3.14);  // ❌ 替换失败一长串
    // twice_concept(3.14); // ❌ 但报错会说 "double 不满足 std::integral"，清晰
    std::cout << "(放开上面两行可对比错误信息质量)\n";

    std::cout << "\n=== 场景2: 检测 size() (void_t vs requires) ===\n";
    std::cout << "vector<int>  SFINAE=" << yn(has_size_sfinae<std::vector<int>>::value)
              << "  Concept=" << yn(HasSize<std::vector<int>>) << "\n";
    std::cout << "string       SFINAE=" << yn(has_size_sfinae<std::string>::value)
              << "  Concept=" << yn(HasSize<std::string>) << "\n";
    std::cout << "NoSize       SFINAE=" << yn(has_size_sfinae<NoSize>::value)
              << "  Concept=" << yn(HasSize<NoSize>) << "\n";

    std::cout << "\n=== 场景3: 按 size() 选重载 ===\n";
    std::vector<int> v(7);
    std::string s = "hello";
    NoSize ns{42};
    std::cout << "vector (SFINAE)=" << get_size_sfinae(v)
              << "  (Concept)=" << get_size_concept(v) << "\n";
    std::cout << "NoSize (SFINAE)=" << get_size_sfinae(ns)
              << "  (Concept)=" << get_size_concept(ns) << "\n";

    // 编译期断言
    static_assert(std::integral<int> && !std::integral<double>, "");
    static_assert(HasSize<std::string> && !HasSize<NoSize>, "");

    std::cout << "\n结论: Concepts 把晦涩的 enable_if/SFINAE 变成人话——\n"
              << "      约束像普通概念名, 报错说清不满足什么, 重载按概念严格度排序。\n";
    return 0;
}
