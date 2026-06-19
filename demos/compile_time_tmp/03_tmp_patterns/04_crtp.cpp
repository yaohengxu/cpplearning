// ─────────────────────────────────────────────────────────────
// 主题: TMP 范式 · CRTP（奇异递归模板模式）
// 章节: 讲解文档 四.4
// 标准: C++17
// 单独编译: g++-13 -std=c++17 04_crtp.cpp -o t && ./t
// 演示: CRTP 实现"静态多态"——编译期绑定，零运行期虚函数开销。
//   用途1: 静态多态 area()
//   用途2: CRTP 混入禁用拷贝（NonCopyable<Derived>）
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <vector>
#include <memory>

// ── 1) 静态多态：基类把派生类当模板参数 ──
template <class Derived>
struct Shape {
    // 在编译期转发到 Derived 的实现，无虚函数表开销
    double area() const { return static_cast<const Derived*>(this)->area_impl(); }
    const char* name() const { return static_cast<const Derived*>(this)->name_impl(); }
};

struct Circle : Shape<Circle> {
    double r;
    explicit Circle(double r_) : r(r_) {}
    double area_impl() const { return 3.14159 * r * r; }
    const char* name_impl() const { return "Circle"; }
};

struct Square : Shape<Square> {
    double side;
    explicit Square(double s) : side(s) {}
    double area_impl() const { return side * side; }
    const char* name_impl() const { return "Square"; }
};

// ── 2) CRTP 混入：禁用拷贝（任意派生类复用）──
template <class Derived>
struct NonCopyable {
    NonCopyable() = default;
    NonCopyable(const NonCopyable&) = delete;
    NonCopyable& operator=(const NonCopyable&) = delete;
};

struct Resource : NonCopyable<Resource> {
    int id;
    explicit Resource(int i) : id(i) {}
};

// ── 3) CRTP 提供通用算法：对所有 Shape<Derived> 统一打印 ──
template <class Derived>
void print_shape(const Shape<Derived>& s) {
    std::cout << s.name() << " area = " << s.area() << "\n";
}

int main() {
    Circle c(2.0);
    Square sq(3.0);

    print_shape(c);     // Circle area = 12.5664
    print_shape(sq);    // Square area = 9

    // 静态多态：每个类型独立，无虚函数表
    std::cout << "Circle::area() 直接调用 = " << c.area() << "\n";

    // NonCopyable 混入：拷贝被编译期禁止
    Resource r1(1);
    // Resource r2 = r1;   // ❌ 编译错误：拷贝构造被 delete
    std::cout << "Resource id = " << r1.id << " (不可拷贝)\n";

    // 但可以移动 / 重新构造
    std::unique_ptr<Resource> rp = std::make_unique<Resource>(2);
    std::cout << "堆上 Resource id = " << rp->id << "\n";

    return 0;
}
