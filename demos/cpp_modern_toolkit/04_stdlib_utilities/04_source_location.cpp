// ─────────────────────────────────────────────────────────────
// 主题: 标准库 · std::source_location（取代 __LINE__ 宏）
// 章节: 演化文档 C++20 source_location
// 标准: C++20
// 单独编译: g++-13 -std=c++20 04_source_location.cpp -o t && ./t
// 演示: 用函数默认参数干净拿到调用点信息（文件名/行号/函数名/列号），
//       取代手写 __FILE__/__LINE__ 宏。配合自定义日志/断言。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <source_location>
#include <string_view>
#include <format>

// 经典日志：默认参数 = source_location::current()，
// 调用时不传 loc，编译器自动填入"调用点"的位置。
void log(std::string_view msg,
         const std::source_location& loc = std::source_location::current()) {
    std::cout << std::format("[{}:{}] `{}`: {}\n",
        loc.file_name(), loc.line(), loc.function_name(), msg);
}

// 分级日志
void log_level(int level, std::string_view msg,
               const std::source_location& loc = std::source_location::current()) {
    const char* tag = level == 0 ? "INFO" : level == 1 ? "WARN" : "ERROR";
    std::cout << std::format("[{}] {}:{} → {}\n",
        tag, loc.file_name(), loc.line(), msg);
}

// 自定义断言：失败时打印位置
void ensure(bool cond, std::string_view expr,
            const std::source_location& loc = std::source_location::current()) {
    if (!cond) {
        std::cout << std::format("ASSERT FAILED @ {}:{} : {}\n",
            loc.file_name(), loc.line(), expr);
    }
}

// 对比：旧式宏写法（需手动传 __FILE__/__LINE__，容易忘）
#define OLD_LOG(msg) std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << msg << "\n"

int main() {
    log("程序启动");                      // 自动记录调用点
    log("处理数据中");
    log_level(0, "信息级消息");
    log_level(2, "错误级消息");

    std::cout << "\n=== 对比：source_location vs 宏 ===\n";
    std::cout << "旧式宏（行号固定为宏展开处，函数名拿不到）:\n";
    OLD_LOG("宏日志");
    std::cout << "新式 source_location（自动、含函数名）:\n";
    log("source_location 日志");

    std::cout << "\n=== ensure 自定义断言 ===\n";
    ensure(1 + 1 == 2, "1+1==2");          // 通过
    ensure(1 + 1 == 3, "1+1==3");          // 失败 → 打印位置

    std::cout << "\n=== 在不同函数中调用，自动记录各自位置 ===\n";
    auto helper = [] {
        log("在 lambda 内调用");
    };
    helper();

    struct Worker {
        void run() { log("在成员函数内调用"); }
    };
    Worker w; w.run();

    std::cout << "\n=== 直接访问 source_location 字段 ===\n";
    const auto here = std::source_location::current();
    std::cout << "  file_name:    " << here.file_name() << "\n";
    std::cout << "  line:         " << here.line() << "\n";
    std::cout << "  column:       " << here.column() << "\n";
    std::cout << "  function_name:" << here.function_name() << "\n";

    std::cout << "\n结论：source_location 作为默认参数自动捕获调用点，\n"
              << "      比 __FILE__/__LINE__ 宏更干净（无需宏、含函数名、类型安全），\n"
              << "      是写日志/断言/错误报告的基础设施。\n";
    return 0;
}
