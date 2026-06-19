// ─────────────────────────────────────────────────────────────
// 主题: 并发/异步 · std::thread + mutex + condition_variable
// 章节: 演化文档 C++11 并发支持
// 标准: C++11（用 C++17 编译以便用 static_assert/结构化绑定便利）
// 单独编译: g++-13 -std=c++17 -pthread 01_thread_mutex.cpp -o t && ./t
// 演示: 启动线程、mutex 保护共享数据、condition_variable 做生产-消费同步。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <chrono>

// 反例：不加锁多线程累加 → 数据竞争，结果错误
int unsafe_counter = 0;
void unsafe_inc(int n) { for (int i = 0; i < n; ++i) ++unsafe_counter; }

// 正例：mutex 保护
int safe_counter = 0;
std::mutex safe_mtx;
void safe_inc(int n) {
    for (int i = 0; i < n; ++i) {
        std::lock_guard<std::mutex> lk(safe_mtx);   // RAII 加锁，离开作用域解锁
        ++safe_counter;
    }
}

// 生产-消费：condition_variable 通知
std::queue<int> q;
std::mutex q_mtx;
std::condition_variable q_cv;
bool done = false;

void producer(int items) {
    for (int i = 0; i < items; ++i) {
        {
            std::lock_guard<std::mutex> lk(q_mtx);
            q.push(i);
            std::cout << "  生产 " << i << "\n";
        }
        q_cv.notify_one();                          // 通知消费者
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    {
        std::lock_guard<std::mutex> lk(q_mtx);
        done = true;
    }
    q_cv.notify_one();
}

void consumer() {
    while (true) {
        std::unique_lock<std::mutex> lk(q_mtx);
        q_cv.wait(lk, [] { return !q.empty() || done; });  // 等待条件满足
        while (!q.empty()) {
            int v = q.front(); q.pop();
            std::cout << "    消费 " << v << "\n";
        }
        if (done) break;
    }
}

int main() {
    std::cout << "=== 1) 数据竞争：不加锁累加 ===\n";
    const int N = 100000;
    std::vector<std::thread> ts;
    for (int i = 0; i < 4; ++i) ts.emplace_back(unsafe_inc, N);
    for (auto& t : ts) t.join();
    std::cout << "  期望 " << (4 * N) << "  实际 " << unsafe_counter
              << (unsafe_counter == 4 * N ? "" : "  ← 数据竞争！") << "\n";

    std::cout << "\n=== 2) mutex 保护：正确累加 ===\n";
    ts.clear();
    for (int i = 0; i < 4; ++i) ts.emplace_back(safe_inc, N);
    for (auto& t : ts) t.join();
    std::cout << "  期望 " << (4 * N) << "  实际 " << safe_counter
              << (safe_counter == 4 * N ? "  ✓" : "  ✗") << "\n";

    std::cout << "\n=== 3) condition_variable 生产-消费 ===\n";
    std::thread tp(producer, 5);
    std::thread tc(consumer);
    tp.join(); tc.join();
    std::cout << "  完成生产-消费\n";

    std::cout << "\n结论：thread 启动并发；mutex+lock_guard 保护共享数据防竞争；\n"
              << "      condition_variable 做线程间事件通知。注意 join 防 terminate。\n";
    return 0;
}
