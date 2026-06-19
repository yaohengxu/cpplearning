// ─────────────────────────────────────────────────────────────
// 主题: 日常语法 · std::format
// 章节: 演化文档 C++20 std::format
// 标准: C++20（注：std::print 在 GCC13 不可用，故用 format + cout）
// 单独编译: g++-13 -std=c++20 05_format.cpp -o t && ./t
// 演示: 类型安全、比 printf 安全、比 iostream 简洁且快的格式化。
//       占位符 {}、格式说明 {:spec}、位置 {n}、宽度和精度、对齐填充。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <format>
#include <string>
#include <vector>

int main() {
    std::cout << "=== 1) 基础占位符 {} ===\n";
    std::cout << std::format("  {} + {} = {}", 2, 3, 5) << "\n";
    std::cout << std::format("  name={}, age={}", "Alice", 30) << "\n";

    std::cout << "\n=== 2) 位置参数 {n} ===\n";
    std::cout << std::format("  {0} 比 {1} 大，{1} 比 {0} 小", 10, 3) << "\n";
    std::cout << std::format("  重复: {0}{0}{0}", "ha") << "\n";

    std::cout << "\n=== 3) 类型无关：同一个 {} 处理多种类型 ===\n";
    std::cout << std::format("  int:    {}\n", 42);
    std::cout << std::format("  double: {}\n", 3.14159);
    std::cout << std::format("  string: {}\n", std::string("hello"));
    std::cout << std::format("  char:   {}\n", 'X');
    std::cout << std::format("  bool:   {}\n", true);

    std::cout << "\n=== 4) 格式说明：精度 / 宽度 / 对齐填充 ===\n";
    std::cout << std::format("  pi 默认:   {}\n", 3.14159265);
    std::cout << std::format("  pi 两位:   {:.2f}\n", 3.14159265);
    std::cout << std::format("  pi 科学:   {:.4e}\n", 3.14159265);
    std::cout << std::format("  宽度8:     [{:8}]\n", "hi");
    std::cout << std::format("  左对齐:    [{:<8}]\n", "hi");
    std::cout << std::format("  右对齐:    [{:>8}]\n", "hi");
    std::cout << std::format("  居中:      [{:^8}]\n", "hi");
    std::cout << std::format("  填充字符:  [{:*>8}]\n", "hi");

    std::cout << "\n=== 5) 整数格式：进制 / 符号 ===\n";
    int n = 255;
    std::cout << std::format("  十进制: {}\n", n);
    std::cout << std::format("  十六进制: {:#x}\n", n);   // 0xff
    std::cout << std::format("  八进制:   {:#o}\n", n);   // 0377
    std::cout << std::format("  二进制:   {:#b}\n", n);   // 0b11111111
    std::cout << std::format("  带符号:   {:+d}\n", 42);
    std::cout << std::format("  补零:     {:08d}\n", 42);

    std::cout << "\n=== 6) 对比三种格式化方式 ===\n";
    const char* name = "Bob";
    int age = 25;
    double score = 95.5;
    // printf: 不类型安全，参数类型错了不报错（运行期 UB）
    // std::printf("  printf:   %s age=%d score=%.1f\n", name, age, score);
    // iostream: 冗长，<< 串联
    std::cout << "  iostream: " << name << " age=" << age << " score=" << score << "\n";
    // format: 类型安全 + 简洁
    std::cout << std::format("  format:   {} age={} score={:.1f}\n", name, age, score);

    std::cout << "\n=== 7) format_to 写入容器（零分配）===\n";
    std::string out;
    std::format_to(std::back_inserter(out), "{}-{}", 2026, 6);
    std::cout << "  format_to 结果: " << out << "\n";

    std::cout << "\n=== 8) 批量格式化列表 ===\n";
    std::vector<int> nums = {1, 12, 123, 1234};
    for (int x : nums) {
        std::cout << std::format("  [{:5}] 二进制 {:#010b}\n", x, x);
    }

    std::cout << "\n结论：std::format 兼具 printf 的简洁与 iostream 的类型安全，\n"
              << "      格式说明丰富（进制/精度/对齐/填充），是现代 C++ 格式化首选。\n"
              << "      （C++23 的 std::print 直接输出更佳，但 GCC13 暂不可用）\n";
    return 0;
}
