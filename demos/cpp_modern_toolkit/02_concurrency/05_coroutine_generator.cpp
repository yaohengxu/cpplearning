// ─────────────────────────────────────────────────────────────
// 主题: 并发/异步 · 协程（C++20，手写 generator）
// 章节: 演化文档 C++20 协程 Coroutines
// 标准: C++20
// 单独编译: g++-13 -std=c++20 05_coroutine_generator.cpp -o t && ./t
// 演示: C++20 协程语言机制（co_yield/co_return/co_await + promise_type）。
//   注：std::generator 在 GCC13 不可用，故手写约 30 行 generator<T>，
//       展示协程挂起/恢复原理。协程本身无需 -pthread。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <coroutine>
#include <utility>

// ── 手写 generator<T>：惰性序列 ──
// 协程状态由编译器生成在堆上；每次 co_yield 挂起，resume 恢复。
template <class T>
class Generator {
public:
    struct promise_type {
        T current_;
        Generator get_return_object() {
            return Generator{handle_type::from_promise(*this)};
        }
        std::suspend_always initial_suspend() { return {}; }   // 创建即挂起（惰性）
        std::suspend_always final_suspend() noexcept { return {}; }
        std::suspend_always yield_value(T v) {                 // co_yield v
            current_ = std::move(v);
            return {};
        }
        void return_void() {}                                  // co_return;
        void unhandled_exception() { std::terminate(); }
    };
    using handle_type = std::coroutine_handle<promise_type>;

    explicit Generator(handle_type h) : h_(h) {}
    Generator(Generator&& o) noexcept : h_(std::exchange(o.h_, {})) {}
    ~Generator() { if (h_) h_.destroy(); }                    // RAII 销毁协程帧
    Generator(const Generator&) = delete;
    Generator& operator=(const Generator&) = delete;

    // 迭代器接口，配合 range-for
    struct iterator {
        handle_type h_;
        iterator& operator++() { h_.resume(); return *this; }
        T& operator*() const { return h_.promise().current_; }
        bool operator==(std::default_sentinel_t) const { return !h_ || h_.done(); }
    };
    iterator begin() { h_.resume(); return {h_}; }
    std::default_sentinel_t end() { return {}; }

private:
    handle_type h_;
};

// ── 用 co_yield 写协程：自然数序列 ──
Generator<int> naturals(int limit) {
    for (int i = 1; i <= limit; ++i)
        co_yield i;                  // 挂起，产出 i；resume 时从这里继续
}

// ── 无限斐波那契（靠调用方终止）──
Generator<long long> fibonacci() {
    long long a = 0, b = 1;
    while (true) {
        co_yield b;
        long long next = a + b;
        a = b;
        b = next;
    }
}

int main() {
    std::cout << "=== 1) naturals(8)：co_yield 产出序列 ===\n";
    std::cout << "  ";
    for (int x : naturals(8)) std::cout << x << " ";   // 1 2 3 4 5 6 7 8
    std::cout << "\n";

    std::cout << "\n=== 2) fibonacci：无限序列取前 10 个 ===\n";
    std::cout << "  ";
    int count = 0;
    for (long long x : fibonacci()) {
        std::cout << x << " ";       // 1 1 2 3 5 8 13 21 34 55
        if (++count == 10) break;    // 调用方控制何时停
    }
    std::cout << "\n";

    std::cout << "\n=== 3) 协程是惰性的：创建时不执行 ===\n";
    auto gen = naturals(3);
    std::cout << "  创建协程后（尚未 begin），未产出任何值\n";
    std::cout << "  开始迭代: ";
    for (int x : gen) std::cout << x << " ";
    std::cout << "\n";

    std::cout << "\n=== 4) 手动 resume（底层 coroutine_handle）===\n";
    auto g2 = naturals(5);
    auto h = std::coroutine_handle<Generator<int>::promise_type>::from_address(
        nullptr);
    (void)h;
    // 用迭代器手动推进
    auto it = g2.begin();
    std::cout << "  第1次: " << *it << "\n"; ++it;
    std::cout << "  第2次: " << *it << "\n"; ++it;
    std::cout << "  第3次: " << *it << "\n";

    std::cout << "\n结论：协程让函数能在 co_yield 处挂起、稍后恢复，状态存于编译器生成的协程帧。\n"
              << "      C++20 只提供机制（promise_type），generator/task 类型需库或手写。\n"
              << "      它是异步回调地狱、惰性序列生成的解药。\n";
    return 0;
}
