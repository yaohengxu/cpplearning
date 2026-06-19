// ─────────────────────────────────────────────────────────────
// 主题: 标准库 · <chrono> 日历与时钟
// 章节: 演化文档 C++20 chrono 日历与时区
// 标准: C++20（日历字面量、year_month_day）
// 单独编译: g++-13 -std=c++20 03_chrono_calendar.cpp -o t && ./t
// 演示: duration 运算、时钟、日历字面量(2021y/February/14)、日期算术。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <chrono>
#include <thread>

namespace ch = std::chrono;
using namespace std::chrono_literals;   // 启用 1h, 30min, 1s 等字面量

int main() {
    std::cout << "=== 1) duration 字面量与运算 ===\n";
    auto d1 = 1h + 30min;               // 1 小时 30 分
    auto d2 = 2500ms;
    std::cout << "  1h+30min = " << d1.count() << " 分钟\n";        // 90
    std::cout << "  2500ms = " << ch::duration_cast<ch::seconds>(d2).count() << " 秒\n"; // 2
    std::cout << "  1天 = " << (24h).count() << " 小时\n";

    std::cout << "\n=== 2) 不同单位 duration 转换 ===\n";
    ch::seconds s = 90s;
    auto m = ch::duration_cast<ch::minutes>(s);     // 截断
    std::cout << "  90s = " << m.count() << " 分钟 (截断)\n";
    auto ms = ch::duration_cast<ch::milliseconds>(s);
    std::cout << "  90s = " << ms.count() << " 毫秒\n";

    std::cout << "\n=== 3) steady_clock 计时（单调时钟，适合测时长）===\n";
    auto start = ch::steady_clock::now();
    std::this_thread::sleep_for(20ms);
    auto elapsed = ch::steady_clock::now() - start;
    std::cout << "  sleep 20ms 实测: "
              << ch::duration_cast<ch::milliseconds>(elapsed).count() << " ms\n";

    std::cout << "\n=== 4) C++20 日历字面量 ===\n";
    using namespace ch;
    auto date = 2024y / February / 14;          // year_month_day
    std::cout << "  2024y/February/14 = " << date << "\n";
    auto date2 = 14d / February / 2024;         // 日/月/年 也行
    std::cout << "  14d/February/2024 = " << date2 << "\n";
    std::cout << "  是否同年同月日: " << (date == date2) << "\n";

    std::cout << "\n=== 5) 日期属性与算术 ===\n";
    year_month_day ymd{2024y, February, 14d};
    std::cout << "  year:  " << int(ymd.year()) << "\n";
    std::cout << "  month: " << unsigned(ymd.month()) << "\n";
    std::cout << "  day:   " << unsigned(ymd.day()) << "\n";
    // 2024 是闰年？
    std::cout << "  2024 是闰年: " << year{2024}.is_leap() << "\n";
    std::cout << "  2023 是闰年: " << year{2023}.is_leap() << "\n";

    std::cout << "\n=== 6) 日期加减月/年 ===\n";
    auto next_month = ymd + months{1};          // +1 月
    std::cout << "  +1 月 = " << next_month << "\n";
    auto next_year = ymd + years{1};            // +1 年
    std::cout << "  +1 年 = " << next_year << "\n";

    std::cout << "\n=== 7) weekday 星期几 ===\n";
    auto sys_days = ch::sys_days{ymd};          // 转 sys_days
    auto wd = ch::weekday{sys_days};            // 2024-02-14 是周几
    std::cout << "  2024-02-14 是 " << wd << "\n";

    std::cout << "\n=== 8) time_point 与当前时间 ===\n";
    auto now = ch::system_clock::now();
    auto now_days = ch::floor<ch::days>(now);   // 截到天
    year_month_day today{now_days};
    std::cout << "  今天(系统时钟): " << today << "\n";

    std::cout << "\n=== 9) 实用：计算两个日期间隔天数 ===\n";
    auto d_from = ch::sys_days{2024y/January/1};
    auto d_to   = ch::sys_days{2024y/February/14};
    auto diff = d_to - d_from;
    std::cout << "  2024-01-01 → 2024-02-14 相差 " << diff.count() << " 天\n";

    std::cout << "\n结论：chrono 从『纯时长』扩展到完整日历——字面量直观、类型安全、\n"
              << "      闰年/星期/时区都内置，是日期时间处理的标准库。\n";
    return 0;
}
