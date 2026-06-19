# Tag Dispatch（编译期类型分派）详解

> 用空类标签让编译器根据类型自动选择最优实现，零运行时开销。

---

## 原始代码

```cpp
// 根据迭代器类型走不同算法
template<class It>
void advance_impl(It& it, int n, std::random_access_iterator_tag) {
    it += n;   // 随机访问：O(1)
}
template<class It>
void advance_impl(It& it, int n, std::input_iterator_tag) {
    while (n--) ++it;  // 输入迭代器：O(n)
}
```

---

## 问题：同一个操作，不同类型的最优实现不同

`std::advance` 的功能：把迭代器前进 n 步。但不同迭代器能力不同：

| 迭代器类型 | 能力 | 前进 n 步的最优方式 |
|-----------|------|-------------------|
| 随机访问（vector::iterator） | 可以 `it + n` | **O(1)** 直接加 |
| 双向（list::iterator） | 只能 `++it` / `--it` | O(n) 逐个走 |
| 输入（istream_iterator） | 只能 `++it` | O(n) 逐个走 |

如果只写一个版本，要么全用 `++`（慢），要么假设都能 `+ n`（某些类型编译失败）。

---

## Tag Dispatch 的解法

### 第一步：定义"标签类型"

标准库已经定义好了（`<iterator>`）：

```cpp
struct input_iterator_tag {};           // 最弱
struct forward_iterator_tag : input_iterator_tag {};
struct bidirectional_iterator_tag : forward_iterator_tag {};
struct random_access_iterator_tag : bidirectional_iterator_tag {};  // 最强
```

它们是**空类**，不存任何数据，只用来"标记"类型。继承关系表示能力递增。

每种迭代器内部定义自己的标签：

```cpp
// vector<int>::iterator 内部有：
using iterator_category = std::random_access_iterator_tag;

// list<int>::iterator 内部有：
using iterator_category = std::bidirectional_iterator_tag;
```

### 第二步：写多个重载，靠标签类型区分

```cpp
// 重载 1：随机访问迭代器 → 直接 it += n
template<class It>
void advance_impl(It& it, int n, std::random_access_iterator_tag) {
    it += n;   // O(1)
}

// 重载 2：输入迭代器 → 逐个 ++
template<class It>
void advance_impl(It& it, int n, std::input_iterator_tag) {
    while (n--) ++it;   // O(n)
}
```

**注意第三个参数没有名字**——只用来选择重载，函数体内不需要它。

### 第三步：统一入口，提取标签转发

```cpp
template<class It>
void advance(It& it, int n) {
    // 提取 It 的 iterator_category 类型
    using Tag = typename std::iterator_traits<It>::iterator_category;

    // 传入 Tag 类型的临时对象，编译器自动匹配对应重载
    advance_impl(it, n, Tag{});
}
```

`Tag{}` 构造一个标签类型的临时对象（空类，零开销），作为第三个参数传入。

---

## 运行时发生了什么

### 示例 1：vector（随机访问迭代器）

```cpp
std::vector<int> v = {1,2,3,4,5};
auto it = v.begin();
std::advance(it, 3);
```

```
1. It = vector<int>::iterator
2. iterator_traits<It>::iterator_category = random_access_iterator_tag
3. 调用 advance_impl(it, 3, random_access_iterator_tag{})
4. 匹配重载 1：it += 3  →  O(1)

// 生成的机器码就是：it += 3
// 没有虚函数，没有 if-else，没有分支
```

### 示例 2：list（双向迭代器）

```cpp
std::list<int> l = {1,2,3,4,5};
auto it = l.begin();
std::advance(it, 3);
```

```
1. It = list<int>::iterator
2. iterator_traits<It>::iterator_category = bidirectional_iterator_tag
3. 调用 advance_impl(it, 3, bidirectional_iterator_tag{})
4. 匹配重载 2（bidirectional 继承自 input，匹配 input_iterator_tag 重载）
5. while (n--) ++it;  →  O(n)

// 生成的机器码就是三次 ++it
```

### 为什么 bidirectional 匹配了 input_iterator_tag？

继承链：

```
random_access_iterator_tag
    ↑ 继承
bidirectional_iterator_tag
    ↑ 继承
forward_iterator_tag
    ↑ 继承
input_iterator_tag
```

只有两个重载：`random_access_iterator_tag` 和 `input_iterator_tag`。

- `random_access_iterator_tag` 参数：精确匹配 `random_access_iterator_tag` 类型
- `input_iterator_tag` 参数：可以匹配所有继承自它的类型（隐式转换）

`bidirectional_iterator_tag` 不是 `random_access_iterator_tag`，但可以隐式转换为 `input_iterator_tag`，所以匹配重载 2。

---

## Tag Dispatch vs 其他方案

### vs 虚函数（运行时多态）

```cpp
// 虚函数方案：运行时查 vtable
class Iterator {
    virtual void advance(int n) = 0;  // vtable 查找
};

// Tag Dispatch：编译期选定
advance_impl(it, n, tag);  // 直接调用，无间接跳转
```

| 对比 | Tag Dispatch | 虚函数 |
|------|-------------|--------|
| 选择时机 | 编译期 | 运行时 |
| 开销 | 零 | vtable 查找 + 间接跳转 |
| 内联 | 可以内联 | 通常无法内联 |
| 标准 | C++98 | C++98 |

### vs if constexpr（C++17）

```cpp
// if constexpr 方案
template<class It>
void advance(It& it, int n) {
    using Tag = typename std::iterator_traits<It>::iterator_category;
    if constexpr (std::is_same_v<Tag, std::random_access_iterator_tag>) {
        it += n;
    } else {
        while (n--) ++it;
    }
}
```

| 对比 | Tag Dispatch | if constexpr |
|------|-------------|-------------|
| 标准 | C++98 | C++17 |
| 可扩展 | 新增标签只需加重载 | 需要修改 if-else 链 |
| 模式匹配 | 基于继承链自动选择 | 需要手动写每个分支 |
| 标准库用法 | `advance`、`distance` 等 | 较新的内部实现 |

---

## 核心思想

```
运行时多态（虚函数）：
  调用者 → vtable 查找 → 运行时选函数  → 有开销

编译期多态（Tag Dispatch）：
  调用者 → 类型推导 → 编译期选函数    → 零开销
```

虚函数靠**对象里的 vtable 指针**在运行时选函数。Tag Dispatch 靠**类型信息**在编译期选函数。生成的机器码和手写特定版本完全一样。

---

## 自定义 Tag Dispatch 示例

```cpp
// 场景：根据数值类型选择不同的打印方式
struct int_tag {};
struct float_tag {};
struct string_tag {};

template<class T> struct tag_of;
template<> struct tag_of<int>         { using type = int_tag; };
template<> struct tag_of<float>       { using type = float_tag; };
template<> struct tag_of<std::string> { using type = string_tag; };

void print_impl(int v, int_tag)         { std::cout << "int: " << v; }
void print_impl(float v, float_tag)     { std::cout << "float: " << v; }
void print_impl(const std::string& v, string_tag) { std::cout << "str: " << v; }

template<class T>
void print(T v) {
    print_impl(v, typename tag_of<T>::type{});
}

print(42);           // → int: 42
print(3.14f);        // → float: 3.14
print(std::string("hi")); // → str: hi
```

---

## 一句话总结

用空类当"标签"，让编译器根据类型自动选最优实现，零运行时开销。是 C++ 标准库（`advance`、`distance`、`sort` 等）的核心手法之一。
