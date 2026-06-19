// ─────────────────────────────────────────────────────────────
// 主题: 日常语法 · 类模板参数推导 CTAD
// 章节: 演化文档 C++17 CTAD
// 标准: C++17（用 C++20 编译以配 ranges 对照）
// 单独编译: g++-13 -std=c++20 03_ctad.cpp -o t && ./t
// 演示: 构造时不必再写模板参数，编译器从构造实参推导；
//       自定义类型用"推导指引"做更复杂推导。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <utility>
#include <vector>
#include <string>
#include <mutex>
#include <memory>
#include <complex>
#include <type_traits>

// 自定义类模板
template <class T>
struct Wrapper {
    T value;
    explicit Wrapper(T v) : value(v) {}
    const T& get() const { return value; }
};

// 推导指引：让 Wrapper("literal") 推导成 Wrapper<std::string> 而非 Wrapper<const char*>
Wrapper(const char*) -> Wrapper<std::string>;

// 双参数容器，靠推导指引推 key/value 类型
template <class K, class V>
struct Pair {
    K key; V value;
    Pair(K k, V v) : key(std::move(k)), value(std::move(v)) {}
};

int main() {
    std::cout << "=== 1) 标准库容器 CTAD ===\n";
    std::pair   p{1, 2.5};        // pair<int,double>，不必写 <int,double>
    std::vector v{1, 2, 3, 4};    // vector<int>
    std::tuple  t{1, 2.0, "x"};   // tuple<int,double,const char*>
    std::complex c{3.0, 4.0};     // complex<double>

    std::cout << "  pair  : " << p.first << "," << p.second << "\n";
    std::cout << "  vector: size=" << v.size() << "\n";
    std::cout << "  complex: " << c << "\n";

    std::cout << "\n=== 2) 智能指针 / 锁 CTAD ===\n";
    std::mutex m1, m2;
    std::lock_guard lk(m1);       // lock_guard<std::mutex>，免写模板参数
    {
        std::scoped_lock sl(m2);  // scoped_lock 推导；锁与 lk 不同的 mutex，避免重复加锁死锁
    }
    auto up = std::make_unique<int>(7);
    std::cout << "  lock_guard / scoped_lock 自动推导互斥量类型\n";
    std::cout << "  unique_ptr = " << *up << "\n";

    std::cout << "\n=== 3) 自定义类模板 CTAD ===\n";
    Wrapper w1(42);               // Wrapper<int>
    Wrapper w2(3.14);             // Wrapper<double>
    std::cout << "  w1 = " << w1.get() << "  w2 = " << w2.get() << "\n";
    static_assert(std::is_same_v<decltype(w1), Wrapper<int>>, "");

    std::cout << "\n=== 4) 推导指引：让 const char* 推成 string ===\n";
    Wrapper w3("hello");          // 靠推导指引 → Wrapper<std::string>
    std::cout << "  w3 = " << w3.get() << " (类型是 std::string)\n";
    static_assert(std::is_same_v<decltype(w3), Wrapper<std::string>>, "");

    std::cout << "\n=== 5) 双参数推导 ===\n";
    Pair kv{std::string("name"), 100};   // Pair<std::string,int>
    std::cout << "  kv: " << kv.key << " = " << kv.value << "\n";
    static_assert(std::is_same_v<decltype(kv), Pair<std::string, int>>, "");

    std::cout << "\n=== 6) CTAD 与迭代器构造 ===\n";
    int raw[] = {5, 4, 3, 2, 1};
    std::vector v2(raw, raw + 5);  // 迭代器范围构造也能推导 vector<int>
    std::cout << "  从 C 数组构造: ";
    for (auto x : v2) std::cout << x << " ";
    std::cout << "\n";

    std::cout << "\n结论：CTAD 消除『构造时再写一遍模板参数』的冗余，\n"
              << "      推导指引让自定义类型的推导行为可定制。日常代码更简洁。\n";
    return 0;
}
