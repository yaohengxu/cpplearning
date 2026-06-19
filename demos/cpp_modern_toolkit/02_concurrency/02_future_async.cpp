// ─────────────────────────────────────────────────────────────
// 主题: 并发/异步 · future / promise / async / packaged_task
// 章节: 演化文档 C++11 future
// 标准: C++11（用 C++17 编译）
// 单独编译: g++-13 -std=c++17 -pthread 02_future_async.cpp -o t && ./t
// 演示: 三种获取异步结果的方式：
//   1) std::async —— 最简单，启动任务返回 future
//   2) std::promise<T> —— 跨线程手动设值/传异常
//   3) std::packaged_task —— 把可调用对象包装成 future 产出器
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <future>
#include <thread>
#include <chrono>
#include <numeric>
#include <vector>

long long slow_sum(int a, int b) {
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    return 1LL * a + b;
}

int main() {
    std::cout << "=== 1) std::async：异步求值取 future ===\n";
    // launch::async 强制在新线程运行；默认可能延迟到 get() 才执行
    std::future<long long> f = std::async(std::launch::async, slow_sum, 100, 200);
    std::cout << "  任务已提交，主线程可继续干活...\n";
    std::cout << "  结果 = " << f.get() << "\n";   // 阻塞等待

    std::cout << "\n=== 2) std::promise：跨线程手动设值 ===\n";
    std::promise<int> prom;
    std::future<int> pf = prom.get_future();
    std::thread worker([&prom] {
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
        prom.set_value(42);                          // 在工作线程设结果
    });
    std::cout << "  等待 worker 设值...\n";
    std::cout << "  promise 结果 = " << pf.get() << "\n";
    worker.join();

    // promise 还能传异常到 future 端
    std::cout << "\n=== 3) promise 传递异常 ===\n";
    std::promise<int> eprom;
    std::future<int> ef = eprom.get_future();
    std::thread ew([&eprom] {
        try { throw std::runtime_error("worker 出错"); }
        catch (...) { eprom.set_exception(std::current_exception()); }  // 传异常
    });
    try {
        ef.get();                                    // 在主线程重新抛出
    } catch (const std::exception& e) {
        std::cout << "  捕获到跨线程异常: " << e.what() << "\n";
    }
    ew.join();

    std::cout << "\n=== 4) std::packaged_task：包装可调用对象 ===\n";
    std::packaged_task<long long(int,int)> task(slow_sum);
    std::future<long long> tf = task.get_future();
    std::thread tt(std::move(task), 7, 8);
    std::cout << "  packaged_task 结果 = " << tf.get() << "\n";  // 15
    tt.join();

    std::cout << "\n=== 5) 多任务并行：future::wait_for 超时轮询 ===\n";
    std::vector<std::future<long long>> fs;
    for (int i = 0; i < 4; ++i)
        fs.push_back(std::async(std::launch::async, slow_sum, i * 10, i));
    long long total = 0;
    for (auto& x : fs) total += x.get();             // 依次收结果
    std::cout << "  4 个任务结果总和 = " << total << "\n";

    std::cout << "\n结论：async 最简、promise 手动控制、packaged_task 包装可调用对象；\n"
              << "      future.get() 阻塞取值，是值传递式并发的标准工具。\n";
    return 0;
}
