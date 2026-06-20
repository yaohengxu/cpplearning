# 现代 C++ 编译器优化详解

## 总览

编译器优化发生在编译流水线的**中端（IR 优化）**和**后端（代码生成）**。核心思路是**消除不必要的开销**——不必要的拷贝、不必要的函数调用、不必要的运行期计算。

C++ 特有的优化（拷贝消除、移动语义、`constexpr`）让"零开销抽象"成为现实：高级写法不比手写的等价代码慢。

---

## 优化级别

| 级别 | 含义 | 主要优化 |
|------|------|---------|
| `-O0` | 不优化 | 调试用，编译最快 |
| `-O1` | 基本优化 | 常量折叠、死代码消除、基本内联 |
| `-O2` | 推荐级别 | 循环优化、向量化、更积极的内联 |
| `-O3` | 激进优化 | 更大的内联阈值、更激进的向量化、循环展开 |
| `-Os` | 体积优化 | 类似 O2，但避免增大代码体积的优化 |
| `-Ofast` | 最激进 | O3 + `-ffast-math`（允许牺牲浮点精度换速度） |

---

## 各类优化详解

### 1. 拷贝消除（Copy Elision）—— C++ 特有，最重要的优化

返回值优化（RVO）：直接在调用者的内存上构造，省掉拷贝/移动。

```cpp
std::vector<int> make_vec() {
    std::vector<int> v{1,2,3};
    return v;  // 编译器直接在调用者栈帧上构造 v，不拷贝不移动
}
auto v = make_vec();  // 零拷贝
```

C++17 起：**guaranteed copy elision**（强制要求），某些场景必须消除拷贝：

```cpp
T obj = T(42);  // C++17 保证：T(42) 直接构造到 obj，绝无临时对象
```

C++17 之前，编译器**可以优化**但不保证；C++17 起，某些场景**强制消除**，语言规则直接不允许拷贝存在。

### 2. 内联展开（Inlining）—— 消除函数调用开销

```cpp
inline int square(int x) { return x * x; }

int result = square(5);
// 编译器直接生成：int result = 5 * 5;  // 没有函数调用
```

内联是几乎所有优化的基础——内联之后，编译器才能对展开后的代码做进一步优化（常量折叠、死代码消除等）。`inline` 关键字只是**建议**，编译器自己会根据函数大小、调用频率决定是否内联。

### 3. 常量折叠与常量传播（Constant Folding & Propagation）

```cpp
int x = 3 + 4;        // 常量折叠：编译期直接算出 x = 7
int y = x * 2;        // 常量传播：y = 14
int z = y + 0;        // 代数简化：z = y（去掉 +0）
```

编译器在 IR 层面识别出"全部是常量"的表达式，直接替换为结果。

### 4. 死代码消除（Dead Code Elimination）

```cpp
int f(int x) {
    int unused = compute_expensive();  // 结果没被使用
    return x + 1;
}
// 编译器直接删掉 compute_expensive() 的调用
```

`if constexpr` 不满足的分支、未使用的变量、不可达代码，全部被删除。

### 5. 循环优化

#### 循环展开（Loop Unrolling）

```cpp
for (int i = 0; i < 4; ++i) a[i] = b[i];
// 展开为：a[0]=b[0]; a[1]=b[1]; a[2]=b[2]; a[3]=b[3];
```

#### 循环不变量外提（Loop-Invariant Code Motion）

```cpp
for (int i = 0; i < n; ++i) {
    x[i] = a * b + i;  // a*b 不依赖 i，提到循环外
}
```

#### 自动向量化（Auto-Vectorization）

```cpp
for (int i = 0; i < n; ++i) {
    c[i] = a[i] + b[i];  // 编译器用 SIMD 指令（SSE/AVX）一次算 4/8 个
}
```

### 6. 尾调用优化（Tail Call Optimization）

```cpp
int factorial(int n, int acc = 1) {
    if (n <= 1) return acc;
    return factorial(n - 1, n * acc);  // 尾位置调用
}
// 编译器优化为循环，不增加栈帧
```

递归函数如果尾调用自身，编译器可以优化成循环，避免栈溢出。

### 7. 虚函数去虚拟化（Devirtualization）

```cpp
struct Base { virtual void f(); };
struct Derived : Base { void f() override; };

void g(Derived& d) {
    d.f();  // 编译器知道 d 的确切类型是 Derived
            // 直接调用 Derived::f()，不走虚表
}

// 更多可去虚拟化的场景
Derived d;
d.f();  // 类型已知，直接调用，不走虚表
```

编译器通过类型推导发现对象的**确切类型**时，跳过虚表直接调用，消除间接调用开销。

### 8. 移动语义优化

```cpp
// 编译器识别右值，自动选择移动而非拷贝
std::vector<int> v1 = {1,2,3};
std::vector<int> v2 = std::move(v1);  // v1 的资源直接"偷"给 v2，O(1)

// 即使不写 std::move，编译器也可能自动移动
std::vector<int> make() {
    std::vector<int> v{1,2,3};
    return v;  // 编译器自动 move（返回局部变量时）
}
```

C++11 引入的移动语义让"转移所有权"变成 O(1) 操作，编译器会自动识别右值场景。

### 9. 链接时优化（Link-Time Optimization, LTO）

```bash
g++ -O2 -flto a.cpp b.cpp -o program
```

传统编译：每个 `.cpp` 文件独立编译，链接器只做符号合并，**看不到跨文件调用**。

LTO：链接时保留 IR，实现：
- **跨文件内联**：a.cpp 调用 b.cpp 的函数，直接内联展开
- **跨文件常量传播**：跨编译单元传递常量
- **跨文件死代码消除**：删除只在内部调用、外部未使用的函数

对大型项目提升显著（头文件多、跨文件调用频繁）。

### 10. `constexpr` 编译期求值

```cpp
constexpr int factorial(int n) {
    int r = 1;
    for (int i = 2; i <= n; ++i) r *= i;
    return r;
}

int x = factorial(5);  // 编译器直接替换为 int x = 120;  // 零运行期开销
int arr[factorial(3)]; // 编译期确定数组大小 = 6
```

`constexpr` 不是"优化"，是**编译期执行**——函数调用直接消失，替换为常量。这是 C++ 独有的能力：让计算从运行期移到编译期。

---

## 总结

| 优化 | 消除了什么 | C++ 特有？ |
|------|-----------|-----------|
| 拷贝消除 / RVO | 临时对象的拷贝/移动 | ✅ C++17 保证 |
| 内联 | 函数调用开销 | ❌ 所有语言都有 |
| 常量折叠 | 运行期算术 | ❌ 所有语言都有 |
| 死代码消除 | 无用代码 | ❌ 所有语言都有 |
| 循环优化 | 循环开销、SIMD 加速 | ❌ 所有语言都有 |
| 尾调用优化 | 递归栈帧 | ❌ 所有语言都有 |
| 去虚拟化 | 虚函数间接调用 | ✅ C++ 虚函数特有 |
| 移动语义 | 深拷贝 | ✅ C++11 特有 |
| LTO | 跨文件调用开销 | ❌ 但 C++ 头文件多，收益大 |
| `constexpr` | 运行期计算 | ✅ C++11/14/20 扩展 |

**一句话**：编译器优化的核心是**消除不必要的开销**。C++ 特有的优化（拷贝消除、移动语义、`constexpr`）让高级抽象不比手写代码慢——这就是"零开销抽象"的实现基础。
