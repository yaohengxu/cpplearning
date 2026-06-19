// ─────────────────────────────────────────────────────────────
// 主题: 资源管理 · 移动语义 + 完美转发
// 章节: 演化文档 C++11（移动语义、右值引用、完美转发）
// 标准: C++11（用 C++17 编译以用 static_assert + void 输出便利，语义本身是 C++11）
// 单独编译: g++-13 -std=c++17 01_move_forward.cpp -o t && ./t
// 演示: 移动构造/赋值避免深拷贝；std::move 触发移动；std::forward 在模板中
//       保持实参值类别（左值→左值、右值→右值），实现完美转发。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <utility>
#include <string>
#include <vector>
#include <type_traits>

// 带调用日志的可跟踪类：每次 copy/move 都打印
class Tracked {
    std::string name_;
    int* data_;        // 模拟资源
public:
    explicit Tracked(std::string n) : name_(std::move(n)), data_(new int(0)) {
        std::cout << "  构造 " << name_ << "\n";
    }
    ~Tracked() { delete data_; }

    // 拷贝：深拷贝，开销大
    Tracked(const Tracked& o) : name_(o.name_ + "_copy"), data_(new int(*o.data_)) {
        std::cout << "  拷贝构造 " << name_ << "\n";
    }
    Tracked& operator=(const Tracked& o) {
        name_ = o.name_ + "_copy"; *data_ = *o.data_;
        std::cout << "  拷贝赋值 " << name_ << "\n"; return *this;
    }

    // 移动：偷资源，源对象置空，O(1)
    Tracked(Tracked&& o) noexcept : name_(std::move(o.name_) + "_moved"), data_(o.data_) {
        o.data_ = nullptr;
        std::cout << "  移动构造 " << name_ << "\n";
    }
    Tracked& operator=(Tracked&& o) noexcept {
        delete data_; name_ = std::move(o.name_); data_ = o.data_; o.data_ = nullptr;
        std::cout << "  移动赋值 " << name_ << "\n"; return *this;
    }
    const std::string& name() const { return name_; }
};

// 完美转发工厂：T 的实参是左值就拷贝构造，右值就移动构造
template <class T>
Tracked make_wrapped(T&& arg) {
    return Tracked(std::forward<T>(arg));   // forward 保持值类别
}

int main() {
    std::cout << "=== 1) 拷贝 vs 移动 ===\n";
    Tracked a("A");
    std::cout << "-> 拷贝 b=a:\n";
    Tracked b = a;                          // 拷贝构造
    std::cout << "-> 移动 c=move(a):\n";
    Tracked c = std::move(a);               // 移动构造，a 资源被偷

    std::cout << "\n=== 2) 容器 push_back：右值触发移动 ===\n";
    std::vector<Tracked> v;
    v.reserve(3);                           // 预留避免扩容时的额外拷贝/移动
    std::cout << "-> push 左值:\n";
    Tracked t("T");
    v.push_back(t);                         // 拷贝
    std::cout << "-> push 右值(move):\n";
    v.push_back(std::move(t));              // 移动
    std::cout << "-> push 临时量:\n";
    v.push_back(Tracked("Temp"));           // 临时量直接移动

    std::cout << "\n=== 3) 完美转发 ===\n";
    std::cout << "-> 传左值:\n";
    auto w1 = make_wrapped(b);              // b 是左值 → 拷贝
    std::cout << "-> 传右值:\n";
    auto w2 = make_wrapped(Tracked("Rval"));// 临时量 → 移动

    // 编译期断言：移动构造必须 noexcept、可移动
    static_assert(std::is_move_constructible_v<Tracked>, "");
    static_assert(std::is_nothrow_move_constructible_v<Tracked>, "");
    static_assert(std::is_copy_constructible_v<Tracked>, "");

    std::cout << "\n结论：move 让资源所有权 O(1) 转移；forward 在模板里保持值类别，\n"
              << "      是写泛型工厂/容器/转发函数的基础。\n";
    return 0;
}
