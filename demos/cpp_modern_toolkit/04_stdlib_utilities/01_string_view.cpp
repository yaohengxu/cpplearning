// ─────────────────────────────────────────────────────────────
// 主题: 标准库 · std::string_view（零拷贝字符串视图）
// 章节: 演化文档 C++17 string_view
// 标准: C++17（用 C++20 编译以便用 ranges 对照）
// 单独编译: g++-13 -std=c++20 01_string_view.cpp -o t && ./t
// 演示: 非拥有的字符串视图，传参零分配；
//       接收 C 字符串/string/string_view 统一接口；
//       ⚠ 悬垂陷阱：view 不拥有数据，底层字符串销毁后 view 悬垂。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <string_view>
#include <string>
#include <vector>

// 函数参数用 string_view：C 字符串/string/string_view 都能传，零分配
void log_msg(std::string_view sv, int level) {
    const char* tag = (level == 0 ? "INFO" : level == 1 ? "WARN" : "ERROR");
    std::cout << "  [" << tag << "] " << sv << "\n";
}

// 子串/查找都零拷贝
std::string_view extension(std::string_view path) {
    auto pos = path.rfind('.');
    return pos == std::string_view::npos ? "" : path.substr(pos);  // substr 是 O(1) 视图
}

// 对比：传 const string& 在接收 C 字符串时会构造临时 string（分配）
void old_log(const std::string& s) { std::cout << "  (旧) " << s << "\n"; }

int main() {
    std::cout << "=== 1) 统一接口：三种字符串都能传 ===\n";
    log_msg("C 字符串字面量", 0);            // const char* → string_view，零分配
    std::string s = "std::string 参数";
    log_msg(s, 1);                           // string → string_view，零分配
    std::string_view sv = "直接 string_view";
    log_msg(sv, 2);                          // 已是 view，零开销

    std::cout << "\n=== 2) 零拷贝子串操作 ===\n";
    std::string url = "https://example.com/path/to/file.txt";
    std::string_view uv(url);
    std::cout << "  完整: " << uv << "\n";
    std::cout << "  协议: " << uv.substr(0, uv.find(':')) << "\n";   // https
    std::cout << "  扩展名: " << extension(uv) << "\n";              // .txt
    // substr 返回的是同一底层内存的视图，不拷贝

    std::cout << "\n=== 3) 对比：const string& 接收 C 字符串会分配 ===\n";
    old_log("临时构造 string");   // 此处会构造一个临时 std::string
    log_msg("不构造 string", 0);  // 直接绑定 view，无分配

    std::cout << "\n=== 4) 比较与查找 ===\n";
    std::string_view a = "hello world", b = "hello";
    std::cout << "  starts_with(hello): " << a.starts_with(b) << "\n";  // C++20
    auto pos = a.find("world");
    std::cout << "  find(world) 位置: " << pos << "\n";
    std::cout << "  a == b 前缀: " << (a.substr(0, b.size()) == b) << "\n";

    std::cout << "\n=== 5) ⚠ 悬垂陷阱：view 不拥有数据 ===\n";
    std::cout << "  反例（注释保留）：\n";
    // std::string_view bad = std::string("临时");  // ❌ 临时 string 析构后 view 悬垂
    // std::cout << bad;  // 未定义行为
    std::cout << "  临时 string 赋给 view → 临时析构后 view 指向已释放内存\n";
    std::cout << "  正确做法：保证底层字符串生命周期 ≥ view 生命周期\n";

    // 正确：底层 string 存活
    std::string keeper = "安全";
    std::string_view safe = keeper;
    std::cout << "  安全用法: " << safe << " (keeper 存活)\n";

    std::cout << "\n=== 6) 容器中存 string_view ===\n";
    std::vector<std::string_view> tokens;
    std::string text = "one two three";
    // 手动切分（演示 view 切分零拷贝）
    std::string_view tv(text);
    size_t start = 0;
    while (start <= tv.size()) {
        auto end = tv.find(' ', start);
        if (end == std::string_view::npos) end = tv.size();
        if (end > start) tokens.push_back(tv.substr(start, end - start));
        start = end + 1;
    }
    std::cout << "  tokens: ";
    for (auto t : tokens) std::cout << "[" << t << "] ";
    std::cout << "\n";

    std::cout << "\n结论：string_view 是字符串版的 span——零拷贝、统一接口。\n"
              << "      但它是非拥有视图，必须保证底层存活，别从临时 string 存 view。\n";
    return 0;
}
