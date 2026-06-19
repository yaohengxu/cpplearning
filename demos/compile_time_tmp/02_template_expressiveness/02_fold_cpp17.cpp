// ─────────────────────────────────────────────────────────────
// 主题: 模板表达力 · C++17 Fold 表达式
// 章节: 讲解文档 三.2
// 标准: C++17
// 单独编译: g++-13 -std=c++17 02_fold_cpp17.cpp -o t && ./t
// ─────────────────────────────────────────────────────────────
//
// 【背景】
// C++11/14 中要展开可变参数包，必须手写递归终止条件：
//   void print() {}                          // 空包终止
//   template<class T, class... Args>
//   void print(T first, Args... rest) {
//       std::cout << first;                  // 处理头部
//       print(rest...);                      // 递归展开尾部
//   }
// C++17 引入 fold 表达式，一行搞定，无需递归终止。
//
// 【四种 fold 形态】
//   一元右 fold:  (pack op ...)        → (E1 op (E2 op (E3 op E4)))
//   一元左 fold:  (... op pack)        → (((E1 op E2) op E3) op E4)
//   二元右 fold:  (pack op ... op init)→ (E1 op (E2 op (E3 op init)))
//   二元左 fold:  (init op ... op pack)→ (((init op E1) op E2) op E3)
//
//   * 二元形式带初始值 init，空参数包也能编译（返回 init）。
//   * 一元形式在参数包为空时，除 && → true、|| → false、逗号 → void 外，
//     均编译失败。
//
// 【可使用的运算符】
//   +  -  *  /  %  ^  &  |  =  <  >  <<  >>
//   +=  -=  *=  /=  %=  ^=  &=  |=  <<=  >>=
//   ==  !=  <=  >=  &&  ||  ,  .*  ->*
//
// 【预期输出】
//   sum(1,2,3,4)        = 10
//   product(1,2,3,4)    = 24
//   sub_left(10,3,2)    = 5
//   sum_with_init()     = 0
//   sum_with_init(1,2)  = 3
//   print_all: hello 42 3.14
//   all(true,true) = 1
//   any(false,false) = 0
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <string>

// ── 一元右 fold：(args + ...) ────────────────────────────────
// 展开为 ((1+2)+3)+4，结果 10。
// 注意：参数类型必须一致或可隐式转换，否则可能触发指针算术等意外行为。
template <class... Args>
constexpr auto sum(Args... args) { return (args + ...); }

// 一元右 fold 求积：(args * ...) → ((1*2)*3)*4 = 24
template <class... Args>
constexpr auto product(Args... args) { return (args * ...); }

// ── 一元左 fold：(... - args) ────────────────────────────────
// 展开为 ((10-3)-2) = 5。左 fold 与右 fold 对非交换运算符结果不同：
//   左 fold: (... - args) → ((a-b)-c)-d   ← 从左往右结合
//   右 fold: (args - ...) → a-(b-(c-d))   ← 从右往左结合
template <class... Args>
constexpr auto sub_left(Args... args) { return (... - args); }

// ── 二元右 fold：(args + ... + 0) ───────────────────────────
// 末尾的 0 是初始值（init）。
// 有 init 后，空参数包也合法——直接返回 init（即 0）。
// 这是 C++17 解决"空包编译失败"的标准技巧。
template <class... Args>
constexpr auto sum_with_init(Args... args) { return (args + ... + 0); }

// ── 逗号 fold：((std::cout << args << " "), ...) ────────────
// 逗号运算符保证从左到右求值，所以 print_all 严格按参数顺序打印。
// 外层括号不能省：(expr, ...) 才是 fold；没有括号的 expr, ... 只是逗号表达式。
template <class... Args>
void print_all(const Args&... args) {
    ((std::cout << args << " "), ...) << "\n";
}

// ── 逻辑 fold ───────────────────────────────────────────────
// (... && args)  左 fold：空包返回 true  （&& 的单位元）
// (args || ...)  右 fold：空包返回 false （|| 的单位元）
template <class... Args>
constexpr bool all(Args... args) { return (... && args); }
template <class... Args>
constexpr bool any(Args... args) { return (args || ...); }

int main() {
    // 一元右 fold 求和
    std::cout << "sum(1,2,3,4)        = " << sum(1, 2, 3, 4) << "\n";          // 10
    // 一元右 fold 求积
    std::cout << "product(1,2,3,4)    = " << product(1, 2, 3, 4) << "\n";      // 24
    // 一元左 fold 累减：((10-3)-2) = 5
    std::cout << "sub_left(10,3,2)    = " << sub_left(10, 3, 2) << "\n";       // 5
    // 二元右 fold，空包 → 返回初值 0
    std::cout << "sum_with_init()     = " << sum_with_init() << "\n";          // 0
    // 二元右 fold，(1+2)+0 = 3
    std::cout << "sum_with_init(1,2)  = " << sum_with_init(1, 2) << "\n";      // 3

    // 逗号 fold：按参数顺序逐个打印
    std::cout << "print_all: ";
    print_all("hello", 42, 3.14);

    // 逻辑 fold：编译期可求值，用 static_assert 验证
    static_assert(all(true, true, false) == false, "");
    static_assert(any(false, false, true) == true, "");
    std::cout << "all(true,true) = " << all(true, true) << "\n";               // 1
    std::cout << "any(false,false) = " << any(false, false) << "\n";           // 0

    return 0;
}
