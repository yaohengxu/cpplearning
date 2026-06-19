# 模板函数与重载的关系

> 解释 Tag Dispatch 中"既是模板函数又是重载"的写法。

---

## 原始代码

```cpp
template<class It>
void advance_impl(It& it, int n, std::random_access_iterator_tag) {
    it += n;   // 随机访问：O(1)
}
template<class It>
void advance_impl(It& it, int n, std::input_iterator_tag) {
    while (n--) ++it;  // 输入迭代器：O(n)
}
```

问题：这不是模板函数吗？参数用不同类型怎么区分？

---

## 答案：既是模板函数，又是重载

一个函数可以**同时有模板参数和普通参数**：

```cpp
template<class It>                           // ← 模板参数：It 是模板
void advance_impl(It& it, int n, std::random_access_iterator_tag) {
//               ^^^^^^^       ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
//               模板参数       普通参数（固定类型）
}
```

| 参数 | 类型 | 来源 |
|------|------|------|
| `it` | `It&` | 模板参数，调用时推导 |
| `n` | `int` | 普通参数，固定类型 |
| 第三个参数 | `random_access_iterator_tag` | 普通参数，固定类型 |

---

## 两个函数为什么能重载？

```cpp
// 函数 1
template<class It>
void advance_impl(It& it, int n, std::random_access_iterator_tag);
//                                                  ^^^^^^^^^^^^^^^
//                                                  固定类型 A

// 函数 2
template<class It>
void advance_impl(It& it, int n, std::input_iterator_tag);
//                                               ^^^^^^^
//                                               固定类型 B
```

第三个参数的类型不同：一个是 `random_access_iterator_tag`，一个是 `input_iterator_tag`。

**这就是重载**——同名函数，参数类型不同。

`It` 是模板参数不影响重载判断。编译器先推导 `It`，然后看第三个参数的类型选重载。

---

## 调用时的推导过程

### 示例 1：vector（随机访问迭代器）

```cpp
std::vector<int> v = {1,2,3};
auto it = v.begin();
advance_impl(it, 3, std::random_access_iterator_tag{});
```

```
1. It 从第一个参数推导：It = vector<int>::iterator
2. 第三个参数：random_access_iterator_tag{} 类型是 random_access_iterator_tag
3. 匹配函数 1（精确匹配），不匹配函数 2
4. 调用函数 1：it += 3
```

### 示例 2：list（双向迭代器）

```cpp
std::list<int> l = {1,2,3};
auto it = l.begin();
advance_impl(it, 3, std::bidirectional_iterator_tag{});
```

```
1. It 从第一个参数推导：It = list<int>::iterator
2. 第三个参数：bidirectional_iterator_tag
3. 函数 1 要求 random_access_iterator_tag → 不匹配
4. 函数 2 要求 input_iterator_tag → bidirectional 可以隐式转换为 input
5. 匹配函数 2：while (n--) ++it;
```

---

## 如果第三个参数也是模板会怎样？

```cpp
// 错误写法：第三个参数也是模板参数
template<class It, class Tag>
void advance_impl(It& it, int n, Tag) { ... }
```

这样就**只有一个函数**，无法根据 Tag 选不同实现。必须写成**两个重载**，第三个参数是固定类型。

---

## 模板参数 vs 普通参数的作用

```
模板参数 It    → 让函数适用于各种迭代器类型（泛型）
普通参数 Tag   → 让编译器根据类型选不同重载（分派）
```

模板负责**泛化**，重载负责**分派**。两者配合：先推导模板参数，再用普通参数的类型做重载选择。

---

## 完整调用链

```cpp
// 统一入口
template<class It>
void advance(It& it, int n) {
    using Tag = typename std::iterator_traits<It>::iterator_category;
    advance_impl(it, n, Tag{});
    //                  ^^^^^
    //                  传入标签临时对象，触发重载选择
}
```

```
advance(it, 3)
    ↓ 提取 Tag = random_access_iterator_tag
advance_impl(it, 3, random_access_iterator_tag{})
    ↓ 重载决议：第三个参数精确匹配函数 1
函数 1 执行：it += 3
```

---

## 总结

| 问题 | 答案 |
|------|------|
| 是模板函数吗？ | 是，`It` 是模板参数 |
| 能重载吗？ | 能，第三个参数是固定类型，类型不同就是重载 |
| 模板参数干什么？ | 泛化——让函数适用于各种迭代器 |
| 普通参数干什么？ | 分派——让编译器根据类型选不同实现 |
