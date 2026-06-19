// ─────────────────────────────────────────────────────────────
// 主题: 并发/异步 · std::jthread + stop_token（C++20）
// 章节: 演化文档 C++20 jthread + 协作式取消
// 标准: C++20
// 单独编译: g++-13 -std=c++20 -pthread 04_jthread_stop.cpp -o t && ./t
// 演示:
//   1) jthread 析构自动 join（对比 thread 析构会 std::terminate）
//   2) stop_token 协作式取消：主线程请求停止，工作线程主动响应
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <thread>
#include <stop_token>
#include <chrono>
#include <atomic>

// 工作线程循环干活，定期检查 stop_token
void worker(std::stop_token st, std::atomic<int>& counter) {
    while (!st.stop_requested()) {          // 协作式：主动检查是否该停
        ++counter;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    std::cout << "  [worker] 收到停止信号，退出循环\n";
}

int main() {
    std::cout << "=== 1) jthread 自动 join ===\n";
    {
        std::atomic<int> c{0};
        std::jthread t(worker, std::ref(c));   // 启动
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        std::cout << "  工作期间计数 = " << c << "\n";
        // t 离开作用域析构：自动 join（不 detach 也不 terminate）
        std::cout << "  jthread 即将析构（自动 join）...\n";
    }
    std::cout << "  jthread 已安全结束\n";

    std::cout << "\n=== 2) request_stop 主动取消 ===\n";
    std::atomic<int> c{0};
    std::jthread t(worker, std::ref(c));
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    std::cout << "  请求停止前计数 = " << c << "\n";
    t.request_stop();                       // 请求停止（协作式，非强制 kill）
    t.join();                               // 等待 worker 响应并退出
    std::cout << "  停止后计数 = " << c << "\n";

    std::cout << "\n=== 3) stop_callback：停止时触发回调 ===\n";
    std::atomic<int> c2{0};
    std::jthread t2(worker, std::ref(c2));
    // 注册回调：当 stop 被请求时自动执行
    std::stop_callback cb(t2.get_stop_token(), [] {
        std::cout << "  [callback] 检测到停止请求！\n";
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(15));
    t2.request_stop();
    t2.join();

    std::cout << "\n=== 4) 对比 std::thread 的痛点 ===\n";
    std::cout << "  thread 析构时若未 join/detach → std::terminate（崩溃）\n";
    std::cout << "  thread 无内置取消机制 → 只能靠共享标志位手工同步\n";
    std::cout << "  jthread 解决两者：RAII 自动 join + 内置 stop_token\n";

    std::cout << "\n结论：jthread 是 thread 的现代替代——析构自动 join、内置协作式取消，\n"
              << "      stop_callback 让你响应停止事件，告别手工取消标志位。\n";
    return 0;
}
