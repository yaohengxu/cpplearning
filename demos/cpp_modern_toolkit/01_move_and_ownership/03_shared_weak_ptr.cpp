// ─────────────────────────────────────────────────────────────
// 主题: 资源管理 · shared_ptr + weak_ptr
// 章节: 演化文档 C++11 智能指针（shared_ptr / weak_ptr）
// 标准: C++14（make_shared）
// 单独编译: g++-13 -std=c++14 03_shared_weak_ptr.cpp -o t && ./t
// 演示:
//   1) shared_ptr 引用计数（use_count 变化）
//   2) 循环引用导致内存泄漏
//   3) weak_ptr 打破循环 + lock() 安全提升为 shared_ptr
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <memory>
#include <vector>

struct Node {
    int id;
    explicit Node(int i) : id(i) { std::cout << "  Node(" << id << ") 构造\n"; }
    ~Node() { std::cout << "  Node(" << id << ") 析构\n"; }

    std::shared_ptr<Node> next;        // 强引用
    std::weak_ptr<Node>     next_weak; // 弱引用：不增加引用计数
};

int main() {
    std::cout << "=== 1) shared_ptr 引用计数 ===\n";
    auto p = std::make_shared<Node>(1);
    std::cout << "  make_shared 后 use_count = " << p.use_count() << "\n";  // 1
    {
        auto q = p;                    // 拷贝：引用计数 +1
        std::cout << "  拷贝 q 后 use_count = " << p.use_count() << "\n";  // 2
    }                                  // q 析构：引用计数 -1
    std::cout << "  q 出作用域后 use_count = " << p.use_count() << "\n";   // 1

    std::cout << "\n=== 2) 循环引用 → 泄漏（注释演示）===\n";
    {
        auto a = std::make_shared<Node>(10);
        auto b = std::make_shared<Node>(11);
        a->next = b;                   // a → b（强）
        b->next = a;                   // b → a（强）→ 循环！
        std::cout << "  a.use_count=" << a.use_count()   // 2 (a + b->next)
                  << "  b.use_count=" << b.use_count() << "\n"; // 2
        std::cout << "  作用域结束：a/b 引用计数各降为 1，但互相引用 → 永不析构（泄漏）\n";
        std::cout << "  (本 demo 用 weak_ptr 避免真正泄漏，见下)\n";
        // 手动断开以避免本进程泄漏：
        a->next.reset(); b->next.reset();
    }

    std::cout << "\n=== 3) weak_ptr 打破循环 + 安全提升 ===\n";
    std::weak_ptr<Node> observer;      // 不拥有的观察者
    {
        auto sp = std::make_shared<Node>(20);
        observer = sp;                 // weak 不增加 use_count
        std::cout << "  shared use_count = " << sp.use_count() << "\n";     // 1
        std::cout << "  weak.expired()   = " << observer.expired() << "\n"; // 0 (仍存活)
        if (auto locked = observer.lock()) {   // lock() 安全提升为 shared_ptr
            std::cout << "  lock() 成功，访问 id = " << locked->id << "\n";
        }
    }                                  // sp 析构，对象释放
    std::cout << "  shared 释放后 weak.expired() = " << observer.expired() << "\n"; // 1
    if (auto locked = observer.lock()) {
        std::cout << "  (不应到达) lock 成功\n";
    } else {
        std::cout << "  lock() 返回空 → 安全，不会访问已释放对象\n";
    }

    std::cout << "\n结论：shared_ptr 适合共享所有权；但循环引用会泄漏——\n"
              << "      用 weak_ptr 持有『非拥有』引用，lock() 安全提升，避免悬垂。\n";
    return 0;
}
