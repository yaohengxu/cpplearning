# TMP-DSL 运算符重载与 SFINAE 详解

> 以 `06_units_dsl.cpp` 中的 `Quantity::operator+` 为例，逐行拆解模板运算符重载的写法。

---

## 1. is_same_dim — 编译期量纲比较

```cpp
template <typename D1, typename D2>
struct is_same_dim : std::bool_constant<
    D1::mass == D2::mass &&
    D1::length == D2::length &&
    D1::time == D2::time> {};

template <typename D1, typename D2>
inline constexpr bool is_same_dim_v = is_same_dim<D1, D2>::value;
```

### 逐层解释

**`std::bool_constant<expr>`**

- C++17 引入（`<type_traits>`），等价于 `std::integral_constant<bool, expr>`
- 它是一个"编译期布尔值的类型"——`::value` 就是 `expr` 的结果
- C++11/14 要写 `std::integral_constant<bool, expr>`，C++17 加了别名省打字

| 写法 | 标准 |
|------|------|
| `std::integral_constant<bool, expr>` | C++11 |
| `std::bool_constant<expr>` | C++17 |

**继承写法**

```cpp
struct is_same_dim : std::bool_constant<...> {};
```

继承自 `bool_constant`，自动获得 `::value`（`true` 或 `false`）。不需要手写 `value` 成员。

**`D1::mass` 是什么**

`Dimension` 模板里的 `static constexpr int`，编译器在实例化时直接用整数常量替换，不产生运行时代码。

**`&&` 编译期逻辑与**

三个条件全部为真，整个表达式才为真。

**效果示例**

```
is_same_dim<DimSpeed, DimSpeed>::value  → true
is_same_dim<DimSpeed, DimMass>::value   → false
```

**`is_same_dim_v` 变量模板**

C++14 引入变量模板（variable template）。`is_same_dim_v<D1,D2>` 直接是 `bool` 值，省写 `::value`。

---

## 2. operator+ 逐行拆解

```cpp
template <typename D2, typename R2>
constexpr auto operator+(Quantity<D2, R2> rhs) const
    -> std::enable_if_t<is_same_dim_v<Dim, D2>,
                         Quantity<Dim, decltype(value_ + rhs.value())>>
{
    return Quantity<Dim, decltype(value_ + rhs.value())>(
        value_ + rhs.value());
}
```

### 第一行：`template <typename D2, typename R2>`

模板化的运算符重载。`D2` 和 `R2` 由编译器从右操作数推导。

```cpp
Quantity<DimSpeed> a{10.0};
Quantity<DimSpeed> b{20.0};
auto c = a + b;
// 编译器推导：D2 = DimSpeed, R2 = double
```

### 第二行：`constexpr auto operator+(Quantity<D2, R2> rhs) const`

| 部分 | 含义 |
|------|------|
| `constexpr` | 可在编译期求值（允许 `constexpr Quantity` 相加） |
| `auto` | 返回类型暂时不写，等 `->` 后面推导 |
| `operator+` | 重载 `+` 运算符 |
| `Quantity<D2, R2> rhs` | 右操作数，按值传入 |
| `const` | 左操作数（`*this`）不被修改 |

`a + b` 编译器翻译成 `a.operator+(b)`：
- `a` 是 `*this`（左操作数，类型 `Quantity<Dim>`）
- `b` 是参数 `rhs`（右操作数，类型 `Quantity<D2, R2>`，推导得到）

### 第三行：`-> std::enable_if_t<...>`（尾置返回类型）

```cpp
-> std::enable_if_t<is_same_dim_v<Dim, D2>,
                     Quantity<Dim, decltype(value_ + rhs.value())>>
```

**尾置返回类型**（trailing return type），`->` 后面是返回类型。分两部分：

**条件部分：`is_same_dim_v<Dim, D2>`**

编译期求值，`true` 或 `false`。
- `Dim`：左操作数的量纲（类模板参数，定义时确定）
- `D2`：右操作数的量纲（函数模板参数，调用时推导）

**选择部分：`enable_if_t<条件, 返回类型>`**

```
enable_if_t<true,  SomeType>  →  SomeType    （函数存在）
enable_if_t<false, SomeType>  →  （删除）     （函数消失）
```

不是运行时 if-else，是编译期"这个函数存不存在"。

**返回类型：`Quantity<Dim, decltype(value_ + rhs.value())>`**

- `Dim`：量纲保持左操作数的（加法不改变量纲）
- `decltype(value_ + rhs.value())`：`double + double` → `double`

### 第四行起：函数体

```cpp
{
    return Quantity<Dim, decltype(value_ + rhs.value())>(
        value_ + rhs.value());
}
```

等价于：

```cpp
{
    double sum = value_ + rhs.value();   // double + double
    return Quantity<Dim, double>(sum);   // 包装回 Quantity
}
```

`decltype(...)` 只是为了让返回类型自动匹配（如果将来 `Rep` 不是 `double` 而是 `float`，也能正确推导）。

---

## 3. 完整展开示例

```cpp
Quantity<DimSpeed> a{10.0};   // Dim = DimSpeed = Dimension<0,1,-1>
Quantity<DimSpeed> b{20.0};
auto c = a + b;
```

编译器展开过程：

```
1. 匹配 operator+：D2 = DimSpeed, R2 = double

2. 检查 enable_if 条件：
   is_same_dim_v<DimSpeed, DimSpeed>
   = Dimension<0,1,-1>::mass   == Dimension<0,1,-1>::mass    (0==0 ✓)
   && Dimension<0,1,-1>::length == Dimension<0,1,-1>::length  (1==1 ✓)
   && Dimension<0,1,-1>::time   == Dimension<0,1,-1>::time    (-1==-1 ✓)
   = true

3. enable_if_t<true, Quantity<DimSpeed, double>>
   → Quantity<DimSpeed, double>   （函数存在）

4. 返回类型：Quantity<DimSpeed, double>

5. 函数体：
   return Quantity<DimSpeed, double>(10.0 + 20.0)
   → Quantity<DimSpeed, double>(30.0)

6. c 的类型：Quantity<DimSpeed, double>，值 30.0
```

---

## 4. 量纲不匹配时

```cpp
Quantity<DimSpeed> a{10.0};   // Dimension<0,1,-1>
Quantity<DimMass>  b{70.0};   // Dimension<1,0,0>
auto c = a + b;
```

```
1. D2 = DimMass

2. is_same_dim_v<DimSpeed, DimMass>
   = 0 == 1  →  false

3. enable_if_t<false, ...>  →  （类型删除）

4. 这个 operator+ 重载不存在了

5. 编译器：找不到匹配的 operator+
   → error: no match for 'operator+'
```

---

## 5. enable_if 可以放在四个位置

效果完全相同——条件为 false 时函数签名不存在（SFINAE）。

### 位置 1：尾置返回类型（我们用的）

```cpp
template <typename D2>
constexpr auto operator+(Quantity<D2> rhs) const
    -> std::enable_if_t<is_same_dim_v<Dim, D2>, Quantity<Dim>>
{
    return Quantity<Dim>(value_ + rhs.value());
}
```

### 位置 2：前置返回类型

```cpp
template <typename D2>
constexpr std::enable_if_t<is_same_dim_v<Dim, D2>, Quantity<Dim>>
operator+(Quantity<D2> rhs) const
{
    return Quantity<Dim>(value_ + rhs.value());
}
```

**为什么我们没用这个？** 返回类型里有 `decltype(value_ + rhs.value())`，`value_` 和 `rhs` 在函数签名前面还不可见，必须用尾置 `->` 写法。

### 位置 3：函数参数

```cpp
template <typename D2>
constexpr Quantity<Dim> operator+(
    std::enable_if_t<is_same_dim_v<Dim, D2>, Quantity<D2>> rhs
) const {
    return Quantity<Dim>(value_ + rhs.value());
}
```

### 位置 4：requires（C++20）

```cpp
template <typename D2>
    requires is_same_dim_v<Dim, D2>
constexpr Quantity<Dim> operator+(Quantity<D2> rhs) const {
    return Quantity<Dim>(value_ + rhs.value());
}
```

### 四种位置对比

| 位置 | 写法 | 适用场景 |
|------|------|---------|
| 尾置返回 | `-> enable_if_t<cond, Ret>` | 返回类型需要 `auto`/`decltype` 推导 |
| 前置返回 | `enable_if_t<cond, Ret> f()` | 返回类型确定，不需要推导 |
| 函数参数 | `f(enable_if_t<cond, T> x)` | 返回类型已定，约束放在参数上 |
| requires | `requires cond` | C++20，最清晰 |

### 为什么选尾置返回？

```cpp
-> std::enable_if_t<is_same_dim_v<Dim, D2>,
                     Quantity<Dim, decltype(value_ + rhs.value())>>
//                                  ^^^^^^^^^^^^^^^^^^^^^^^^^^^
//                                  这里需要访问 value_ 和 rhs
//                                  写在前面的话它们还不存在
```

`decltype(value_ + rhs.value())` 需要 `value_`（`this` 的成员）和 `rhs`（函数参数）在作用域内。尾置返回类型 `->` 写在参数列表之后，它们都可见了。

**一句话**：返回类型里需要用到函数参数时，必须用尾置 `->`。
