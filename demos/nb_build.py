#!/usr/bin/env python3
# 验证脚本：从 demos.ipynb 自动生成，共 57 个特性片段
# 用法：python3 demos/nb_build.py
import subprocess, shutil
from pathlib import Path

CXX = 'g++-13' if shutil.which('g++-13') else 'g++'
TMP = Path('/tmp/nb_feat')

def cpp(src, std, pthread=False, timeout=10, label=""):
    """编译运行内联 C++ 片段，打印输出，返回是否成功。"""
    TMP.mkdir(exist_ok=True)
    srcf = TMP / "src.cpp"
    outf = TMP / "out"
    srcf.write_text(src)
    cmd = [CXX, f"-std={std}", "-O0"]
    if pthread: cmd.append("-pthread")
    cmd += [str(srcf), "-o", str(outf)]
    c = subprocess.run(cmd, capture_output=True, text=True, stdin=subprocess.DEVNULL)
    if c.returncode != 0:
        print(f'  ❌ [{label}] 编译失败:\n{c.stderr}')
        return False
    try:
        r = subprocess.run([str(outf)], capture_output=True, text=True,
                           timeout=timeout, stdin=subprocess.DEVNULL)
        out = r.stdout + (r.stderr if r.stderr else "")
        print(f'  ✅ [{label}]')
        for line in out.rstrip().splitlines(): print('     ', line)
        return r.returncode == 0
    except subprocess.TimeoutExpired:
        print(f'  ⚠ [{label}] 超时')
        return False

# ── 特性清单 ──
FEATURES = []

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <vector>\nint main() {\n    auto i = 42;              // int\n    auto d = 3.14;            // double\n    auto s = std::string("hi");\n    std::vector<int> v{1,2,3};\n    auto it = v.begin();\n    std::cout << i << \' \' << d << \' \' << s << \' \' << *it << \'\\n\';\n}'))

FEATURES.append(('', 'c++14', False,
    '#include <iostream>\n#include <type_traits>\nint main() {\n    int x = 0;\n    int& r = x;\n    const int cx = 5;\n\n    // decltype(变量名) → 变量声明时的类型（含引用、const）\n    static_assert(std::is_same<decltype(x),  int>::value,   "x 是 int");\n    static_assert(std::is_same<decltype(r),  int&>::value,  "r 是 int&");\n    static_assert(std::is_same<decltype(cx), const int>::value, "cx 是 const int");\n\n    // decltype(表达式) → 表达式的类型和值类别\n    static_assert(std::is_same<decltype(x + 0), int>::value,  "表达式结果是 prvalue → int");\n    static_assert(std::is_same<decltype((x)),   int&>::value, "括号变 id-expression → int&");\n\n    // auto 会剥掉引用和 const，decltype 不会\n    auto a = r;            // int（剥掉了引用，是 x 的拷贝）\n    decltype(auto) b = r;  // int&（保留引用，b 就是 x 的别名）\n    b = 99;\n    std::cout << "a=" << a << " x=" << x << \'\\n\';  // a 仍是 0，x 变成 99\n\n    // 实用场景：泛型函数精确返回类型\n    auto& ref = cx;\n    decltype(ref) c = ref;  // c 的类型是 const int&，不是 int\n    std::cout << "c=" << c << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <vector>\nint main() {\n    std::vector<int> v{1,2,3,4,5};\n    int sum = 0;\n    for (int x : v) sum += x;          // 范围 for\n    for (int& x : v) x *= 2;           // 引用可修改\n    for (int x : v) std::cout << x << \' \';\n    std::cout << "\\nsum=" << sum << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    "#include <iostream>\n#include <vector>\n#include <algorithm>\nint main() {\n    int factor = 3;\n    auto mul = [factor](int x) { return x * factor; };   // 按值捕获\n    std::cout << mul(5) << '\\n';\n    std::vector<int> v{3,1,4,1,5};\n    std::sort(v.begin(), v.end(), [](int a, int b){ return a > b; }); // 降序\n    for (int x : v) std::cout << x << ' ';\n    std::cout << '\\n';\n}"))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <vector>\nstruct Buf {\n    int* p; size_t n;\n    Buf(size_t n_) : p(new int[n_]), n(n_) {}\n    Buf(const Buf& o) : p(new int[o.n]), n(o.n) { std::cout << "copy\\n"; }\n    Buf(Buf&& o) noexcept : p(o.p), n(o.n) { o.p=nullptr; o.n=0; std::cout << "move\\n"; }\n    ~Buf(){ delete[] p; }\n};\nint main() {\n    Buf a(10);\n    Buf b = std::move(a);     // 触发移动构造，O(1) 转移资源\n    std::cout << "a.n=" << a.n << " b.n=" << b.n << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <type_traits>\n#include <utility>\nstruct X {};\nint main() {\n    X a;\n    // std::move(a) 的类型是 X&&（右值引用），不是 X\n    static_assert(std::is_same<decltype(std::move(a)), X&&>::value, "move 只是转成右值引用");\n    // 对 int 这种简单类型，move 不会触发任何构造函数\n    int x = 42;\n    int y = std::move(x);   // 赋值，不是移动构造——int 没有资源可转移\n    std::cout << "x=" << x << " y=" << y << \'\\n\';  // x 仍是 42（只是赋值）\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <cstring>\nstruct Buf {\n    int* p; size_t n;\n    Buf(size_t n_) : p(new int[n_]), n(n_) { std::cout << "new\\n"; }\n    // 拷贝：必须 new 一块新内存，再复制内容\n    Buf(const Buf& o) : p(new int[o.n]), n(o.n) {\n        std::memcpy(p, o.p, n * sizeof(int));\n        std::cout << "copy: new+memcpy (" << n << " ints)\\n";\n    }\n    // 移动：直接转指针，O(1)，把源置空防 double-free\n    Buf(Buf&& o) noexcept : p(o.p), n(o.n) {\n        o.p = nullptr; o.n = 0;\n        std::cout << "move: steal pointer (" << n << " ints)\\n";\n    }\n    ~Buf(){ delete[] p; }\n};\nint main() {\n    Buf a(1000);\n    Buf b = a;               // 拷贝：new + 复制 1000 个 int\n    Buf c = std::move(a);    // 移动：转指针，O(1)\n    std::cout << "a.n=" << a.n << " b.n=" << b.n << " c.n=" << c.n << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <string>\nvoid take(std::string&& s) { std::cout << "got rvalue: " << s << \'\\n\'; }\nint main() {\n    std::string s = "hello";\n    take(std::move(s));        // move 把左值转成右值引用\n    std::cout << "after move, s size=" << s.size() << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <utility>\nstruct W { W(int){ std::cout<<"int ctor\\n"; } W(const W&){ std::cout<<"copy\\n"; } W(W&&){ std::cout<<"move\\n"; } };\ntemplate <class T> void wrap(T&& arg) { W w(std::forward<T>(arg)); }  // 保持值类别\nint main() {\n    W a(1);\n    wrap(a);           // 左值 → 拷贝\n    wrap(std::move(a));// 右值 → 移动\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <memory>\nint main() {\n    auto p = std::unique_ptr<int>(new int(42));\n    auto q = std::move(p);        // 独占所有权，只能移动\n    std::cout << *q << " p=" << (p?"非空":"空") << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <memory>\nint main() {\n    auto sp = std::make_shared<int>(7);\n    std::weak_ptr<int> wp = sp;   // 弱引用，不增计数\n    std::cout << "use_count=" << sp.use_count() << " expired=" << wp.expired() << \'\\n\';\n    if (auto lp = wp.lock()) std::cout << "locked=" << *lp << \'\\n\';\n    sp.reset();\n    std::cout << "reset后 expired=" << wp.expired() << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\nconstexpr int fact(int n) { return n <= 1 ? 1 : n * fact(n-1); }  // C++11 单 return\nint main() {\n    static_assert(fact(5) == 120, "");\n    int arr[fact(3)];\n    std::cout << "5!=" << fact(5) << " arrsize=" << sizeof(arr)/sizeof(int) << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\nvoid print() {}\ntemplate <class T, class... R>\nvoid print(T first, R... rest) { std::cout << first << \' \'; print(rest...); }\ntemplate <class... R> constexpr size_t count(){ return sizeof...(R); }\nint main() {\n    print(1, 2.5, "hello", \'x\');\n    std::cout << "\\ncount<int,double,char>=" << count<int,double,char>() << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\nvoid f(int)  { std::cout << "int\\n"; }\nvoid f(char*){ std::cout << "ptr\\n"; }\nint main() {\n    f(0);          // 选 f(int)\n    f(nullptr);    // 明确选指针重载\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\nenum class Color { Red, Green, Blue };\nint main() {\n    Color c = Color::Green;\n    // int x = c;       // ❌ 强类型枚举不能隐式转 int\n    int x = static_cast<int>(c);\n    std::cout << "Green=" << x << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <vector>\n#include <map>\ntemplate <class K, class V> using Map = std::map<K, V>;  // 模板别名\nusing Vec = std::vector<int>;\nint main() {\n    Vec v{1,2,3};\n    Map<std::string,int> m{{"a",1}};\n    std::cout << v.size() << \' \' << m["a"] << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\nstruct Base { virtual void f() { std::cout<<"base\\n"; } };\nstruct Derived : Base { void f() override { std::cout<<"derived\\n"; } }; // override\nstruct NoCopy { NoCopy() = default; NoCopy(const NoCopy&) = delete; };\nint main() {\n    Derived d; Base& b = d; b.f();\n    NoCopy n;\n    // NoCopy n2 = n; // ❌ 已删除\n    std::cout << "ok\\n";\n}'))

FEATURES.append(('', 'c++11', False,
    "#include <iostream>\n#include <vector>\n#include <initializer_list>\nstruct P { int x, y; };\nint main() {\n    int a{5};                  // 统一初始化\n    P p{3, 4};                 // 聚合\n    std::vector<int> v{1,2,3}; // initializer_list\n    auto il = {1, 2, 3};\n    std::cout << a << ' ' << p.x << ',' << p.y << ' ' << v.size() << ' ' << il.size() << '\\n';\n}"))

FEATURES.append(('', 'c++11', True,
    '#include <iostream>\n#include <thread>\n#include <mutex>\n#include <vector>\nint counter = 0;\nstd::mutex m;\nvoid inc(int n){ for(int i=0;i<n;++i){ std::lock_guard<std::mutex> lk(m); ++counter; } }\nint main() {\n    std::vector<std::thread> ts;\n    for(int i=0;i<4;++i) ts.emplace_back(inc, 10000);\n    for(auto& t: ts) t.join();\n    std::cout << "counter=" << counter << " (期望40000)\\n";\n}'))

FEATURES.append(('', 'c++11', True,
    '#include <iostream>\n#include <future>\nint slow_add(int a, int b){ return a + b; }\nint main() {\n    std::future<int> f = std::async(std::launch::async, slow_add, 3, 4);\n    std::cout << "async 结果=" << f.get() << \'\\n\';\n}'))

FEATURES.append(('', 'c++11', True,
    '#include <iostream>\n#include <atomic>\n#include <thread>\n#include <vector>\nstd::atomic<int> c{0};\nvoid inc(int n){ for(int i=0;i<n;++i) c.fetch_add(1, std::memory_order_relaxed); }\nint main() {\n    std::vector<std::thread> ts;\n    for(int i=0;i<4;++i) ts.emplace_back(inc, 10000);\n    for(auto& t: ts) t.join();\n    std::cout << "atomic=" << c.load() << " (期望40000)\\n";\n}'))

FEATURES.append(('', 'c++11', False,
    '#include <iostream>\n#include <tuple>\n#include <array>\nint main() {\n    std::tuple<int,double,std::string> t{1, 2.5, "hi"};\n    std::cout << std::get<0>(t) << \' \' << std::get<1>(t) << \' \' << std::get<2>(t) << \'\\n\';\n    std::array<int,3> a{4,5,6};\n    std::cout << a[0] << a[1] << a[2] << " size=" << a.size() << \'\\n\';\n}'))

FEATURES.append(('', 'c++14', False,
    '#include <iostream>\n#include <string>\nint main() {\n    auto add = [](auto a, auto b){ return a + b; };   // auto 参数 = 模板 operator()\n    std::cout << add(1, 2) << \' \' << add(1.5, 2.5) << \' \'\n              << add(std::string("a"), std::string("b")) << \'\\n\';\n}'))

FEATURES.append(('', 'c++14', False,
    "#include <iostream>\n#include <vector>\nauto f(int x){ return x * 2; }                 // 从 return 推导\ntemplate <class T> auto first(const T& v){ return v[0]; }\nint main() {\n    std::cout << f(21) << '\\n';\n    std::vector<double> v{1.5, 2.5};\n    std::cout << first(v) << '\\n';\n}"))

FEATURES.append(('', 'c++14', False,
    '#include <iostream>\nconstexpr int fact(int n){           // C++14 允许循环、局部变量\n    int r = 1;\n    for(int i=2;i<=n;++i) r *= i;\n    return r;\n}\nint main() {\n    static_assert(fact(5)==120, "");\n    std::cout << "10!=" << fact(10) << \'\\n\';\n}'))

FEATURES.append(('', 'c++14', False,
    "#include <iostream>\n#include <memory>\nstruct W { int v; W(int x):v(x){} };\nint main() {\n    auto p = std::make_unique<W>(42);   // C++14 补齐，异常安全\n    std::cout << p->v << '\\n';\n}"))

FEATURES.append(('', 'c++14', False,
    '#include <iostream>\nint main() {\n    int bin = 0b1010;            // 二进制字面量\n    long big = 1\'000\'000;        // 数字分隔符\n    using namespace std::string_literals;\n    auto s = "hello"s;           // std::string\n    std::cout << bin << \' \' << big << \' \' << s << " len=" << s.size() << \'\\n\';\n}'))

FEATURES.append(('', 'c++14', False,
    '#include <iostream>\n#include <utility>\nint& ref(){ static int x=5; return x; }\n\n// decltype(auto) 用于返回类型：精确保留引用\ndecltype(auto) fwd_ref(){ return ref(); }  // 返回 int&，不是 int\n\n// 完美转发用于参数传递：保持左值/右值类别\nstruct W { W(int&){ std::cout<<"lvalue\\n"; } W(int&&){ std::cout<<"rvalue\\n"; } };\ntemplate<class T> void wrap(T&& arg){ W w(std::forward<T>(arg)); }  // forward 保持值类别\n\nint main() {\n    // 1. decltype(auto) vs auto：返回类型\n    auto a = ref();            // int，丢了引用\n    decltype(auto) b = ref();  // int&，保留引用\n    b = 99;\n    std::cout << "a=" << a << " ref()=" << ref() << \'\\n\';  // a=5（拷贝）ref()=99\n\n    // 2. 完美转发：参数传递时保持值类别\n    int v = 1;\n    wrap(v);              // 左值 → 调用 W(int&)\n    wrap(std::move(v));   // 右值 → 调用 W(int&&)\n    // decltype 不能代替 forward：decltype 只查类型，不传递参数\n}'))

FEATURES.append(('', 'c++14', False,
    "#include <iostream>\ntemplate <class T> constexpr T pi = T(3.14159265358979);\nint main() {\n    std::cout << pi<double> << '\\n';\n    std::cout << pi<float> << '\\n';\n}"))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <map>\n#include <tuple>\nint main() {\n    std::pair p{1, 2.5};\n    auto [i, d] = p;\n    std::cout << i << \' \' << d << \'\\n\';\n    std::map<std::string,int> m{{"a",1},{"b",2}};\n    for (const auto& [k,v] : m) std::cout << k << \'=\' << v << \' \';\n    std::cout << \'\\n\';\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <type_traits>\ntemplate <class T> void show(T x){\n    if constexpr (std::is_integral_v<T>) std::cout << x << " 是整数\\n";\n    else std::cout << x << " 非整数\\n";\n}\nint main() { show(42); show(3.14); }'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <map>\nint main() {\n    std::map<std::string,int> m{{"x",1}};\n    if (auto it = m.find("x"); it != m.end()) std::cout << "found " << it->second << \'\\n\';\n    switch (auto v = 2; v) {\n        case 1: std::cout << "one\\n"; break;\n        case 2: std::cout << "two\\n"; break;\n    }\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\ntemplate <class... T> auto sum(T... t){ return (t + ...); }       // 一元右 fold\ntemplate <class... T> void print(const T&... t){ ((std::cout << t << \' \'), ...); }\nint main() {\n    print(1, 2.5, "hi");\n    std::cout << "\\nsum=" << sum(1,2,3,4) << \'\\n\';\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <optional>\n#include <vector>\nstd::optional<int> find_even(const std::vector<int>& v){\n    for(int x: v) if(x%2==0) return x;\n    return std::nullopt;\n}\nint main() {\n    auto a = find_even({1,3,4,5});\n    auto b = find_even({1,3,5});\n    if (a) std::cout << "found " << *a << \'\\n\';\n    std::cout << "b has_value=" << b.has_value() << \'\\n\';\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <variant>\n#include <string>\nint main() {\n    std::variant<int, double, std::string> v = "hello";\n    std::visit([](auto&& x){ std::cout << "值=" << x << \'\\n\'; }, v);\n    v = 42;\n    std::cout << "当前是int? " << std::holds_alternative<int>(v) << " = " << std::get<int>(v) << \'\\n\';\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <string_view>\nvoid log(std::string_view sv){ std::cout << "[" << sv << "]\\n"; }  // 零拷贝\nint main() {\n    log("C字符串");\n    std::string s = "std::string";\n    log(s);\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <fstream>\n#include <filesystem>\nnamespace fs = std::filesystem;\nint main() {\n    auto d = fs::current_path() / "nb_fs_tmp";\n    fs::create_directories(d);\n    std::ofstream(d/"f.txt") << "hi";\n    std::cout << "exists=" << fs::exists(d) << " files:\\n";\n    for (auto& e : fs::directory_iterator(d)) std::cout << "  " << e.path().filename() << \'\\n\';\n    fs::remove_all(d);\n    std::cout << "cleaned=" << !fs::exists(d) << \'\\n\';\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <vector>\n#include <utility>\ntemplate <class T> struct Wrap { T v; explicit Wrap(T x):v(x){} };\nWrap(const char*) -> Wrap<std::string>;   // 推导指引\nint main() {\n    std::pair p{1, 2.5};        // pair<int,double>\n    std::vector v{1,2,3};       // vector<int>\n    Wrap w{"hi"};               // Wrap<std::string>\n    std::cout << p.first << \' \' << v.size() << \' \' << w.v << \'\\n\';\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n[[nodiscard]] int important(){ return 42; }       // 返回值不可忽略\nint main() {\n    int x = important();          // 用了，OK\n    // important();              // ⚠ 若忽略会警告\n    switch(x){\n        case 42:\n            std::cout << "42\\n";\n            [[fallthrough]];      // 明确贯穿\n        default:\n            std::cout << "done\\n";\n    }\n    return 0;\n}'))

FEATURES.append(('', 'c++17', False,
    '#include <iostream>\n#include <any>\n#include <string>\nint main() {\n    std::any a = 42;\n    std::cout << std::any_cast<int>(a) << \'\\n\';\n    a = std::string("hello");\n    std::cout << std::any_cast<std::string>(a) << \'\\n\';\n    std::cout << "type=" << a.type().name() << \'\\n\';\n}'))

FEATURES.append(('', 'c++20', False,
    '#include <iostream>\n#include <concepts>\ntemplate <std::integral T> T twice(T x){ return x * 2; }   // 概念约束\ntemplate <class T> concept Addable = requires(T a, T b){ a + b; };\ntemplate <Addable T> T add(T a, T b){ return a + b; }\nint main() {\n    std::cout << twice(21) << \'\\n\';      // 42\n    std::cout << add(std::string("a"), std::string("b")) << \'\\n\';\n    // twice(3.14); // ❌ double 不满足 integral\n}'))

FEATURES.append(('', 'c++20', False,
    "#include <iostream>\n#include <ranges>\n#include <vector>\nnamespace rv = std::views;\nint main() {\n    std::vector<int> v{1,2,3,4,5,6};\n    auto r = v | rv::filter([](int x){return x%2==0;})\n               | rv::transform([](int x){return x*x;});\n    for (int x : r) std::cout << x << ' ';   // 4 16 36\n    std::cout << '\\n';\n    for (int x : std::views::iota(1) | rv::take(5)) std::cout << x << ' '; // 1 2 3 4 5\n    std::cout << '\\n';\n}"))

FEATURES.append(('', 'c++20', False,
    "#include <iostream>\n#include <coroutine>\n#include <utility>\ntemplate <class T> struct Gen {\n    struct promise_type {\n        T cur;\n        Gen get_return_object(){ return Gen(std::coroutine_handle<promise_type>::from_promise(*this)); }\n        std::suspend_always initial_suspend(){return{};}\n        std::suspend_always final_suspend() noexcept{return{};}\n        std::suspend_always yield_value(T v){ cur=v; return{}; }\n        void return_void(){} void unhandled_exception(){ std::terminate(); }\n    };\n    using H = std::coroutine_handle<promise_type>;\n    H h; explicit Gen(H h_):h(h_){}\n    ~Gen(){ if(h) h.destroy(); }\n    struct iter { H h; iter& operator++(){ h.resume(); return *this; } T& operator*()const{ return h.promise().cur; } bool operator!=(bool)const{ return !h || !h.done(); } };\n    iter begin(){ h.resume(); return {h}; } bool end(){ return false; }\n};\nGen<int> naturals(int n){ for(int i=1;i<=n;++i) co_yield i; }\nint main() {\n    for (int x : naturals(5)) std::cout << x << ' ';  // 1 2 3 4 5\n    std::cout << '\\n';\n}"))

FEATURES.append(('', 'c++20', False,
    "#include <iostream>\n#include <compare>\nstruct P { int x,y; auto operator<=>(const P&) const = default; };\nint main() {\n    P a{1,2}, b{1,3};\n    std::cout << std::boolalpha << (a<b) << ' ' << (a<=b) << ' ' << (a>b) << ' ' << (a==b) << '\\n';\n}"))

FEATURES.append(('', 'c++20', False,
    "#include <iostream>\nstruct Opt { int timeout=30; bool verbose=false; };\nint main() {\n    Opt o{.verbose=true};           // 按成员名，其余默认\n    std::cout << o.timeout << ' ' << o.verbose << '\\n';\n}"))

FEATURES.append(('', 'c++20', False,
    '#include <iostream>\nconsteval int sq(int x){ return x*x; }     // 强制编译期\nconstinit int counter = sq(3);             // 编译期初始化，运行期可变\nint main() {\n    constexpr int a = sq(5);\n    counter = 100;\n    std::cout << "a=" << a << " counter=" << counter << \'\\n\';\n}'))

FEATURES.append(('', 'c++20', False,
    "#include <iostream>\n#include <span>\n#include <vector>\n#include <array>\nint sum(std::span<const int> d){ int s=0; for(int x:d) s+=x; return s; }\nint main() {\n    int c[]={1,2,3};\n    std::array<int,3> a{4,5,6};\n    std::vector<int> v{7,8,9};\n    std::cout << sum(c) << ' ' << sum(a) << ' ' << sum(v) << '\\n';\n}"))

FEATURES.append(('', 'c++20', False,
    '#include <iostream>\n#include <format>\nint main() {\n    std::cout << std::format("{}+{}={}\\n", 2, 3, 5);\n    std::cout << std::format("pi={:.2f} hex={:#x}\\n", 3.14159, 255);\n}'))

FEATURES.append(('', 'c++20', False,
    '#include <iostream>\n#include <chrono>\nusing namespace std::chrono;\nint main() {\n    auto date = 2024y/February/14;\n    std::cout << "日期=" << date << \'\\n\';\n    std::cout << "2024闰年=" << year{2024}.is_leap() << \'\\n\';\n    auto dur = 1h + 30min;\n    std::cout << "1h30min=" << duration_cast<minutes>(dur).count() << "分钟\\n";\n}'))

FEATURES.append(('', 'c++20', True,
    '#include <iostream>\n#include <thread>\n#include <stop_token>\n#include <atomic>\n#include <chrono>\nint main() {\n    std::atomic<int> c{0};\n    std::jthread t([&c](std::stop_token st){\n        while(!st.stop_requested()){ ++c; std::this_thread::sleep_for(std::chrono::milliseconds(2)); }\n    });\n    std::this_thread::sleep_for(std::chrono::milliseconds(20));\n    t.request_stop();\n    // 析构自动 join\n    std::cout << "计数=" << c << \'\\n\';\n}'))

FEATURES.append(('', 'c++20', False,
    '#include <iostream>\n#include <source_location>\n#include <format>\nvoid log(std::string_view msg, const std::source_location& loc = std::source_location::current()){\n    std::cout << std::format("{}:{} {}\\n", loc.file_name(), loc.line(), msg);\n}\nint main() {\n    log("hello");   // 自动捕获调用点\n}'))

FEATURES.append(('', 'c++20', False,
    '#include <iostream>\n#include <type_traits>\nint main() {\n    auto type_size = []<class T>(const T&){ return sizeof(T); };\n    std::cout << type_size(1) << \' \' << type_size(1.0) << \' \' << type_size("x") << \'\\n\';\n    auto add = []<class T>(T a, T b){ return a + b; };\n    std::cout << add(3, 4) << \'\\n\';\n}'))

FEATURES.append(('', 'c++23', False,
    '#include <iostream>\n#include <expected>\n#include <string>\nstd::expected<int, std::string> parse(const std::string& s){\n    if (s.empty()) return std::unexpected("empty");\n    return s.size();\n}\nint main() {\n    auto a = parse("hello");\n    auto b = parse("");\n    if (a) std::cout << "ok=" << *a << \'\\n\';\n    std::cout << "err=" << b.error() << \'\\n\';\n}'))

FEATURES.append(('', 'c++23', False,
    '#include <iostream>\n#include <ranges>\n#include <vector>\nint main() {\n    std::vector<std::string> v{"a","b","c"};\n    for (auto [i, s] : std::views::enumerate(v))\n        std::cout << i << \':\' << s << \' \';   // 0:a 1:b 2:c\n    std::cout << \'\\n\';\n}'))

FEATURES.append(('', 'c++23', False,
    '#include <iostream>\n#include <optional>\nstd::optional<int> half(int x){ return x%2 ? std::optional<int>{} : x/2; }\nint main() {\n    auto r = std::make_optional(8).and_then(half).transform([](int x){ return x*10; });\n    if (r) std::cout << "结果=" << *r << \'\\n\';   // 40\n    auto r2 = std::make_optional(7).and_then(half);\n    std::cout << "奇数链=" << r2.has_value() << \'\\n\';\n}'))

FEATURES.append(('', 'c++23', False,
    '#include <iostream>\n#include <functional>\n#include <memory>\nint main() {\n    std::move_only_function<void()> f;\n    auto p = std::make_unique<int>(42);\n    f = [p = std::move(p)]{ std::cout << "捕获了unique_ptr=" << *p << \'\\n\'; };\n    f();\n    // std::move_only_function 不可拷贝，只能移动\n}'))

FEATURES.append(('', 'c++23', False,
    '#include <iostream>\n#include <cmath>\nconstexpr double compute(double x){\n    if consteval {               // 编译期上下文走这条\n        return x * 2;            // 编译期可用\n    }\n    return std::sqrt(x);         // 运行期才用 sqrt\n}\nint main() {\n    constexpr double a = compute(9.0);\n    std::cout << "编译期=" << a << \'\\n\';       // 18\n    std::cout << "运行期=" << compute(9.0) << \'\\n\';  // 3\n}'))

# ── 运行 ──
if __name__ == "__main__":
    print(f"编译器: {CXX}, 共 {len(FEATURES)} 个特性片段\n")
    ok = fail = 0
    for label, std, pthread, src in FEATURES:
        if cpp(src, std, pthread, label=label): ok += 1
        else: fail += 1
    print(f'\n{"="*40}\n总结果: 通过 {ok} / 失败 {fail}\n{"="*40}')
    exit(1 if fail else 0)
