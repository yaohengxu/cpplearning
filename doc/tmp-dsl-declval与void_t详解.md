# declval、void_t 与 SFINAE 类型探测详解

> 解释 `has_size` 这类编译期类型探测的写法原理。

---

## 原始代码

```cpp
// 只对有 size() 方法的类型生效
template <class T, class = void>
struct has_size : std::false_type {};

template <class T>
struct has_size<T, std::void_t<decltype(std::declval<T>().size())>>
    : std::true_type {};
```

---

## 核心部件逐个拆解

### 1. std::declval<T>() — 假装有对象

```cpp
std::declval<T>()
```

意思是：**假装我有一个 T 类型的对象，但我真的不构造它**。

```cpp
// 正常构造对象——需要 T 有默认构造函数
T obj;           // 如果 T 没有默认构造函数，编译报错
obj.size();      // 调用 size()

// declval——不需要构造，只在编译期"假装"有这个对象
std::declval<T>().size()   // 只检查"如果我有 T 对象，能不能调 size()"
                           // 不真的构造 T，不产生运行时代码
```

**为什么需要它？** 因为有些类型没有默认构造函数：

```cpp
struct NoDefault {
    NoDefault(int x);   // 只有带参构造
    int size() const { return 0; }
};

T obj;                    // ❌ 编译失败，没有默认构造函数
std::declval<T>().size()  // ✅ 编译通过，只做类型检查
```

**注意**：`declval` 只能用在**不求值的上下文**（`decltype`、`sizeof` 等）里，不能真的调用它。

---

### 2. decltype(expr) — 获取表达式的类型

```cpp
decltype(std::declval<T>().size())
```

`decltype` 只看表达式的类型，**不真的执行表达式**。

```cpp
decltype(1 + 2)         → int
decltype(3.14 + 2.0f)   → double
decltype(declval<Vec>().size())  → int（如果 Vec 有 size()）
```

---

### 3. std::void_t<...> — 探测表达式是否合法

```cpp
std::void_t<任意类型>  →  永远等于 void
```

它的真正威力在于 **SFINAE**：

```
括号里的表达式合法  → void_t<...> = void  → 匹配特化版本
括号里的表达式非法  → SFINAE 失败        → 特化版本被丢弃
```

```cpp
void_t<int>      → void  ✅
void_t<double>   → void  ✅
void_t<decltype(declval<Vec>().size())>    → void  ✅（Vec 有 size()）
void_t<decltype(declval<Point>().size())>  → SFINAE 失败（Point 没有 size()）
```

---

## 整体推导过程

### 默认版本 vs 特化版本

```cpp
// 默认版本：第二个参数 = void（默认值）
template <class T, class = void>
struct has_size : std::false_type {};
//  → has_size<T>::value = false

// 特化版本：第二个参数 = void_t<...>（只有表达式合法时才是 void）
template <class T>
struct has_size<T, std::void_t<decltype(std::declval<T>().size())>>
    : std::true_type {};
//  → has_size<T>::value = true
```

编译器选择规则：
- 特化版本比默认版本更"精确"，优先匹配
- 但特化版本的第二个参数必须是 `void` 才能匹配
- 如果 `void_t<...>` 失败（表达式非法），特化版本不存在，退回默认版本

---

### 示例 1：有 size() 的类型

```cpp
struct Vec {
    int size() const { return 0; }
};

has_size<Vec>::value  → ???
```

```
1. 尝试匹配特化版本：
   has_size<Vec, void_t<decltype(declval<Vec>().size())>>

2. 推导内部表达式：
   declval<Vec>()           → 假装有一个 Vec 对象
   declval<Vec>().size()    → Vec 有 size()，返回 int
   decltype(...)            → int

3. void_t<int>             → void

4. has_size<Vec, void>     → 匹配特化版本（第二个参数 = void）

5. 结果：true_type → has_size<Vec>::value = true
```

---

### 示例 2：没有 size() 的类型

```cpp
struct Point { int x, y; };

has_size<Point>::value  → ???
```

```
1. 尝试匹配特化版本：
   has_size<Point, void_t<decltype(declval<Point>().size())>>

2. 推导内部表达式：
   declval<Point>()         → 假装有一个 Point 对象
   declval<Point>().size()  → Point 没有 size()，表达式非法！

3. SFINAE：特化版本被丢弃（不是报错，是静默跳过）

4. 匹配默认版本：has_size<Point, void>

5. 结果：false_type → has_size<Point>::value = false
```

---

### 示例 3：标准容器

```cpp
has_size<std::vector<int>>::value  → true   （有 size()）
has_size<std::array<int,3>>::value → true   （有 size()）
has_size<int>::value               → false  （没有 size()）
has_size<std::pair<int,int>>::value→ false  （没有 size()）
```

---

## 实际用法

```cpp
// 只对有 size() 的类型启用这个函数
template <class T>
auto print_size(const T& container)
    -> std::enable_if_t<has_size<T>::value>
{
    std::cout << container.size() << "\n";
}

print_size(std::vector{1,2,3});  // ✅ 输出 3
// print_size(42);               // ❌ 编译失败：int 没有 size()
```

---

## 四个部件总结

| 部件 | 作用 | 求值时机 |
|------|------|---------|
| `declval<T>()` | 假装有 T 对象，不需要构造函数 | 编译期，不求值 |
| `decltype(...)` | 获取表达式的类型 | 编译期，不求值 |
| `void_t<...>` | 探测表达式是否合法，合法 → void | 编译期 |
| `false_type` / `true_type` | 编译期布尔值的类型 | 编译期 |

**整句话**：在编译期检查 `T` 能不能调 `size()`，能 → `true`，不能 → `false`，不产生任何运行时代码。

---

## SFINAE 探测的通用模式

```cpp
// 探测任意成员函数/类型/表达式的通用写法：
template <class T, class = void>
struct has_xxx : std::false_type {};

template <class T>
struct has_xxx<T, std::void_t<decltype(std::declval<T>().xxx())>>
    : std::true_type {};
```

把 `xxx()` 换成任何你想探测的东西：

```cpp
// 有没有 begin()
decltype(std::declval<T>().begin())

// 有没有 value_type 类型
typename T::value_type

// 能不能用 + 运算符
decltype(std::declval<T>() + std::declval<T>())
```
