// ─────────────────────────────────────────────────────────────
// 主题: TMP 范式 · 表达式模板 (expression templates)
// 章节: 讲解文档 四.5
// 标准: C++17
// 单独编译: g++-13 -std=c++17 05_expression_templates.cpp -o t && ./t
// 演示: 把"表达式"编码成类型，延迟求值、融合循环。
//   a + b + c 朴素写法产生两个临时 Vec、遍历两次；
//   表达式模板把整棵表达式编码成 Add<Add<Vec,Vec>,Vec>，
//   求值时一次遍历完成（融合）。Eigen/Blitz 即此原理。
//   本 demo 用全局计数器验证"遍历次数"。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <vector>
#include <cstddef>

// 全局遍历计数，用于证明"融合"——只在求值时遍历一次
static std::size_t g_traverse_count = 0;

// ── 朴素 Vec：每次 operator+ 都立即求值，产生临时量、多次遍历 ──
class NaiveVec {
    std::vector<double> data_;
public:
    NaiveVec(std::initializer_list<double> l) : data_(l) {}
    explicit NaiveVec(std::size_t n) : data_(n) {}
    std::size_t size() const { return data_.size(); }
    double operator[](std::size_t i) const { return data_[i]; }
    double& operator[](std::size_t i) { return data_[i]; }
};

NaiveVec operator+(const NaiveVec& a, const NaiveVec& b) {
    NaiveVec r(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        ++g_traverse_count;                 // 每次加法遍历一次
        r[i] = a[i] + b[i];
    }
    return r;
}

// ── 表达式模板：表达式节点用类型编码，求值时融合 ──
template <class L, class R>
struct VecAdd {
    const L& l; const R& r;
    VecAdd(const L& l_, const R& r_) : l(l_), r(r_) {}
    std::size_t size() const { return l.size(); }
    double operator[](std::size_t i) const { return l[i] + r[i]; }  // 不立即求值
};

// 表达式模板版 Vec
class ETVec {
    std::vector<double> data_;
public:
    ETVec(std::initializer_list<double> l) : data_(l) {}
    explicit ETVec(std::size_t n) : data_(n) {}
    std::size_t size() const { return data_.size(); }
    double operator[](std::size_t i) const { return data_[i]; }
    double& operator[](std::size_t i) { return data_[i]; }

    // 从任意表达式节点赋值：一次遍历融合求值
    template <class Expr>
    ETVec& operator=(const Expr& e) {
        for (std::size_t i = 0; i < e.size(); ++i) {
            ++g_traverse_count;             // 整棵树只遍历一次
            data_[i] = e[i];
        }
        return *this;
    }
};

// operator+ 只构造表达式节点，不求值
template <class L, class R>
VecAdd<L, R> operator+(const L& l, const R& r) {
    return VecAdd<L, R>(l, r);
}

int main() {
    const std::size_t N = 5;

    // ── 朴素：a+b+c 产生 2 次遍历 ──
    NaiveVec a{1,2,3,4,5}, b{10,20,30,40,50}, c{100,200,300,400,500};
    g_traverse_count = 0;
    NaiveVec r_naive(N);
    r_naive = a + b + c;     // (a+b) 遍历1次 → 临时；(+c) 遍历1次 → 共2次
    std::cout << "[朴素] a+b+c 结果: ";
    for (std::size_t i = 0; i < N; ++i) std::cout << r_naive[i] << " ";
    std::cout << "  遍历次数=" << g_traverse_count << " (应为 " << 2 * N << ")\n";

    // ── 表达式模板：a+b+c 只遍历 1 次 ──
    ETVec x{1,2,3,4,5}, y{10,20,30,40,50}, z{100,200,300,400,500};
    g_traverse_count = 0;
    ETVec r_et(N);
    r_et = x + y + z;        // 编码为 VecAdd<VecAdd<ETVec,ETVec>,ETVec>，求值时融合
    std::cout << "[ET]   x+y+z 结果: ";
    for (std::size_t i = 0; i < N; ++i) std::cout << r_et[i] << " ";
    std::cout << "  遍历次数=" << g_traverse_count << " (应为 " << N << ")\n";

    std::cout << "\n结论：表达式模板把多次遍历融合成一次，无中间临时量。\n"
              << "这是 Eigen/Blitz 等数值库高性能的核心 TMP 技巧。\n";

    return 0;
}
