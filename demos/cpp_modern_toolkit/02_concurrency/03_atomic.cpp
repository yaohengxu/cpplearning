// ─────────────────────────────────────────────────────────────
// 主题: 并发/异步 · std::atomic + memory_order
// 章节: 演化文档 C++11 atomic、内存模型
// 标准: C++11（用 C++17 编译）
// 单独编译: g++-13 -std=c++17 -pthread 03_atomic.cpp -o t && ./t
// 演示: atomic 无锁累加（比 mutex 轻量）；fetch_add/CAS；
//       简述 memory_order_relaxed / acquire-release / seq_cst。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <atomic>
#include <thread>
#include <mutex>
#include <vector>

std::atomic<long long> atomic_counter{0};
long long locked_counter = 0;
std::mutex mtx;

void atomic_inc(int n) {
    for (int i = 0; i < n; ++i)
        atomic_counter.fetch_add(1, std::memory_order_relaxed);  // 无锁累加
}

void locked_inc(int n) {
    for (int i = 0; i < n; ++i) {
        std::lock_guard<std::mutex> lk(mtx);
        ++locked_counter;
    }
}

int main() {
    const int N = 200000;
    const int T = 4;

    std::cout << "=== 1) atomic 无锁累加 ===\n";
    atomic_counter = 0;
    std::vector<std::thread> ts;
    for (int i = 0; i < T; ++i) ts.emplace_back(atomic_inc, N);
    for (auto& t : ts) t.join();
    std::cout << "  期望 " << (T * N) << "  实际 " << atomic_counter.load()
              << (atomic_counter.load() == T * N ? "  ✓" : "  ✗") << "\n";

    std::cout << "\n=== 2) mutex 加锁累加（对比）===\n";
    locked_counter = 0;
    ts.clear();
    for (int i = 0; i < T; ++i) ts.emplace_back(locked_inc, N);
    for (auto& t : ts) t.join();
    std::cout << "  期望 " << (T * N) << "  实际 " << locked_counter
              << (locked_counter == T * N ? "  ✓" : "  ✗") << "\n";

    std::cout << "\n=== 3) compare_exchange_strong (CAS) ===\n";
    // 用 CAS 实现"仅当当前值==期望时才更新"，常用于无锁数据结构
    std::atomic<int> ai{10};
    int expected = 10;
    bool ok = ai.compare_exchange_strong(expected, 20);  // 10==10 → 改成 20
    std::cout << "  CAS(10→20): " << (ok ? "成功" : "失败")
              << "  当前值=" << ai.load() << "\n";
    expected = 10;
    ok = ai.compare_exchange_strong(expected, 30);       // 当前20≠10 → 失败
    std::cout << "  CAS(10→30): " << (ok ? "成功" : "失败")
              << "  当前值=" << ai.load()
              << "  (expected 被更新为当前值 " << expected << ")\n";

    std::cout << "\n=== 4) 原子标志：自旋锁示例 ===\n";
    std::atomic<bool> lock_flag{false};
    auto try_lock = [&lock_flag] {
        bool expected = false;
        // 自旋 CAS：直到拿到锁
        while (!lock_flag.compare_exchange_weak(expected, true))
            expected = false;
    };
    auto unlock = [&lock_flag] { lock_flag.store(false); };
    try_lock();
    std::cout << "  加锁后 lock_flag = " << lock_flag.load() << "\n";
    unlock();
    std::cout << "  解锁后 lock_flag = " << lock_flag.load() << "\n";

    std::cout << "\n=== 5) memory_order 简述 ===\n";
    std::cout << "  relaxed        : 只保证原子，不管顺序（计数器够用）\n";
    std::cout << "  acquire/release: 建立同步，读端 acquire 看见写端 release 之前的所有写\n";
    std::cout << "  seq_cst        : 全局顺序一致，最强（默认），开销最大\n";
    std::atomic<int> x{0}, y{0};
    x.store(1, std::memory_order_release);              // release 写
    int v = y.load(std::memory_order_acquire);          // acquire 读
    (void)v;
    std::cout << "  (acquire/release 配对可建立 happens-before 关系)\n";

    std::cout << "\n结论：atomic 提供无锁原子操作，比 mutex 轻量；CAS 是无锁数据结构基石；\n"
              << "      memory_order 让你在正确性与性能间取舍，默认 seq_cst 最安全。\n";
    return 0;
}
