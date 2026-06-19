// ─────────────────────────────────────────────────────────────
// 主题: 资源管理 · unique_ptr + 自定义删除器
// 章节: 演化文档 C++11 智能指针 / C++14 make_unique
// 标准: C++14（make_unique）
// 单独编译: g++-13 -std=c++14 02_unique_ptr.cpp -o t && ./t
// 演示: make_unique 创建、独占语义、move 转移所有权、自定义删除器管 C 资源。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <memory>
#include <cstdio>
#include <vector>

struct Widget {
    int id;
    explicit Widget(int i) : id(i) { std::cout << "  Widget(" << id << ") 构造\n"; }
    ~Widget() { std::cout << "  Widget(" << id << ") 析构\n"; }
};

// RAII 管 C 资源：FILE* 用自定义删除器封装成 unique_ptr
struct FileCloser {
    void operator()(FILE* fp) const {
        if (fp) { std::fclose(fp); std::cout << "  [FileCloser] fclose 完成\n"; }
    }
};
using FilePtr = std::unique_ptr<FILE, FileCloser>;

// 工厂函数返回 unique_ptr：所有权清晰交出
std::unique_ptr<Widget> make_widget(int id) {
    return std::make_unique<Widget>(id);   // C++14
}

int main() {
    std::cout << "=== 1) make_unique + 独占语义 ===\n";
    auto p1 = std::make_unique<Widget>(1);
    // auto p2 = p1;            // ❌ 编译错误：unique_ptr 不可拷贝（独占）
    auto p2 = std::move(p1);    // ✅ 只能移动转移所有权
    std::cout << "  move 后 p1=" << (p1 ? "非空" : "空")
              << "  p2=" << (p2 ? "非空" : "空") << "\n";
    std::cout << "  p2->id = " << p2->id << "\n";

    std::cout << "\n=== 2) 容器存放 unique_ptr ===\n";
    std::vector<std::unique_ptr<Widget>> vec;
    vec.push_back(std::make_unique<Widget>(10));
    vec.push_back(std::make_unique<Widget>(11));
    vec.emplace_back(std::make_unique<Widget>(12));
    std::cout << "  容器内 " << vec.size() << " 个 Widget\n";
    for (const auto& w : vec) std::cout << "    id=" << w->id << "\n";
    std::cout << "  容器析构时自动逐个释放（见下方析构输出）\n";

    std::cout << "\n=== 3) 自定义删除器管 C 资源 (FILE*) ===\n";
    {
        // 以写方式打开临时文件，RAII 保证离开作用域即 fclose
        FilePtr fp(std::fopen("/tmp/uniq_demo.txt", "w"));
        if (fp) {
            std::fputs("hello unique_ptr", fp.get());
            std::cout << "  写入文件完成\n";
        }
        std::cout << "  离开作用域 → FileCloser 触发:\n";
    }
    std::cout << "  (FILE* 已安全关闭)\n";

    std::cout << "\n=== 4) 工厂函数返回所有权 ===\n";
    auto w = make_widget(99);
    std::cout << "  工厂返回的 Widget id=" << w->id << "\n";

    // 编译期断言：unique_ptr 不可拷贝、可移动
    static_assert(!std::is_copy_constructible_v<std::unique_ptr<Widget>>, "");
    static_assert(std::is_move_constructible_v<std::unique_ptr<Widget>>, "");

    std::cout << "\n结论：unique_ptr 表达独占所有权，零开销（与裸指针同大小，\n"
              << "      单删除器时）；make_unique 异常安全；自定义删除器可包管任意资源。\n";
    return 0;
}
