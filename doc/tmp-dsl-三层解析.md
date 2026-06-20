# TMP-DSL 三层解析：语法糖 → 编译期校验 → 零运行时开销

> 本文详细讲解模板元编程构建 DSL 的三个层次，配合仓库中 `demos/compile_time_tmp/03_tmp_patterns/06_units_dsl.cpp`（编译期单位 DSL）的代码实例。

---

## 层次 1：语法糖 — 让代码读起来像领域语言

### 核心问题：C++ 默认语法太通用，看不出领域意图

```cpp
// 没有 DSL：全是 double，看不出这个 9.8 是加速度还是价格
double mass = 70.0;
double accel = 9.8;
double force = mass * accel;  // 能算，但你得靠变量名猜语义
```

变量名是给**人**看的，编译器不关心。你写 `double force = mass * price;` 编译器也照过。

### TMP-DSL 做了什么：把语义编码进类型

```cpp
// 有 DSL：类型本身就是语义
Quantity<DimMass>   mass{70.0};     // 类型告诉你"这是质量"
Quantity<DimAccel>  accel{9.8};    // 类型告诉你"这是加速度"
auto force = mass * accel;          // 类型告诉你"结果是力"
```

`auto force = mass * accel` 这行代码，**不需要任何注释**就能看出是 F=ma。这不是靠变量命名，是靠**类型系统**。

### 为什么叫"语法糖"？

因为这一层**不改变运行行为**——和手写 `double force = 70.0 * 9.8;` 生成的机器码完全一样。它只是让代码**可读性更强**。

### 其他领域的例子

```cpp
// SQL DSL（Boost.Spirit 风格）
auto query = select(name, age).from(users).where(age > 18);
// 读起来就是 SQL：SELECT name, age FROM users WHERE age > 18

// 状态机 DSL（Boost.SML 风格）
auto sm = make_transition_table(
    *"idle"_s    + event<start>  = "running"_s,
    "running"_s  + event<pause>  = "paused"_s,
    "paused"_s   + event<resume> = "running"_s
);
// 读起来就是状态转换表
```

### 这一层的局限

**只管好看，不管对错。** 你写 `mass + accel` 如果没加约束，编译照样过。所以需要第二层。

---

## 层次 2：编译期校验 — 非法操作编译失败

### 核心问题：类型安全不够，需要"语义安全"

C++ 自带类型安全：`int + string` 编译不过。但这只是**语法层面**的安全。

```cpp
// C++ 原生类型安全能防这个：
int x = 1;
string s = "hello";
x + s;  // ❌ 编译错误：类型不匹配

// 但防不了这个：
double mass = 70.0;
double distance = 100.0;
double bad = mass + distance;  // ✅ 编译通过！但物理上毫无意义
```

两个 `double` 相加，C++ 认为合法。但物理学家知道：**质量加长度是荒谬的**。

### TMP-DSL 做了什么：把"语义规则"编码进类型系统

```cpp
// 加法的声明：要求两个量纲必须相同
template <typename D2, typename R2>
constexpr auto operator+(Quantity<D2, R2> rhs) const
    -> std::enable_if_t<is_same_dim_v<Dim, D2>,   // ← 这一行是关键
                         Quantity<Dim, decltype(value_ + rhs.value())>>
```

`std::enable_if_t<is_same_dim_v<Dim, D2>, ...>` 这句话翻译成人话就是：

> "如果两个量的量纲不同，这个 `operator+` 就**不存在**。"

编译器找不到匹配的 `operator+`，直接报错。不是运行时抛异常，是**编译不过**。

### 错误信息长什么样？

```cpp
auto bad = Mass{70.0} + Length{100.0};
```

```
error: no match for 'operator+' (operand types are
  'Quantity<Dimension<1, 0, 0>>' and 'Quantity<Dimension<0, 1, 0>>')
```

编译器告诉你：`Dimension<1,0,0>`（质量）和 `Dimension<0,1,0>`（长度）不能相加。**这就是编译器变成了你的领域专家。**

### 与运行时检查的对比

```cpp
// 运行时方案（差）：
double add(double a, double b, Unit ua, Unit ub) {
    if (ua != ub) throw std::runtime_error("unit mismatch");  // 运行时才报错
    return a + b;
}
// 问题：测试覆盖不到 → 用户踩坑

// TMP-DSL 方案（好）：
auto result = mass + distance;  // 编译失败，根本不会有运行时
// 问题：不存在。错误在编译期就被消灭了。
```

### 这一层的关键洞察

**类型系统不只是区分 int/string，它可以编码任意复杂的领域规则。**

量纲只是一例。同样的手法可以做：
- 状态机：`idle + start_event` 合法，`idle + pause_event` 非法
- 矩阵：`Matrix<3,4> * Matrix<4,5>` 合法，`Matrix<3,4> * Matrix<3,5>` 非法
- SQL：`select().from(table)` 合法，`select().where(cond)` 没有 from 非法

### 但这里有个陷阱

SFINAE/Concepts 只是**拒绝非法操作**。合法操作的**计算逻辑**还是要运行时执行。那怎么做到零开销？

---

## 层次 3：零运行时开销 — 校验全在编译期完成

### 核心问题：校验本身会不会拖慢运行时？

不会。因为**校验发生在编译期，编译完成后什么都不留下**。

### 我们的单位 DSL 最终生成什么代码？

```cpp
// 你写的：
Quantity<DimSpeed> speed = Quantity<DimLength>{100.0} / Quantity<DimTime>{9.58};
Quantity<DimForce> force = Quantity<DimMass>{70.0} * Quantity<DimAccel>{9.8};
auto energy = force * Quantity<DimLength>{100.0};

// 编译器最终生成的机器码（伪代码）：
double speed = 100.0 / 9.58;       // 一条除法
double force = 70.0 * 9.8;         // 一条乘法
double energy = force * 100.0;     // 一条乘法
```

**和你手写 double 运算完全一样。** `Quantity` 这个类、`Dimension` 这些模板参数、`enable_if` 这些约束——全部在编译期被"擦除"了。

### 为什么能零开销？

```
编译过程：
  源码（DSL 语法）
    ↓  模板实例化
  类型推导完成，Dimension<0,1,-1> 等具体类型确定
    ↓  SFINAE/Concepts 校验
  量纲检查通过（不通过就报错，不会继续）
    ↓  内联 + 优化
  Quantity<DimSpeed>::value_ 就是一个 double
  operator/(Quantity<DimTime>) 就是一条 double 除法
    ↓  生成机器码
  和手写 double 一模一样
```

模板参数（`Dimension<0,1,-1>`）在编译期就确定了，不会出现在运行时。`Quantity` 类的 `value_` 成员就是一个 `double`，`operator/` 内联后就是一条除法指令。

### 对比：哪些方案有运行时开销？

| 方案 | 校验时机 | 运行时开销 |
|------|---------|-----------|
| 手写 double | 无校验 | 零，但不安全 |
| 运行时 Unit 类 | 运行时 if/throw | 有分支 + 异常开销 |
| **TMP-DSL** | **编译期** | **零** |

### 表达式模板也是同一原理

`05_expression_templates.cpp` 中的例子：

```cpp
// 你写的：
ETVec result = a + b + c;

// 编译器看到的类型：
VecAdd<VecAdd<ETVec, ETVec>, ETVec>

// 编译器生成的代码：
for (size_t i = 0; i < N; ++i)
    result[i] = a[i] + b[i] + c[i];  // 一次遍历，无临时变量
```

类型编码了整个表达式树，求值时融合成一次循环。**中间节点的类型在编译期被完全展开，运行时就是一趟 for 循环。**

---

## 三层之间的关系

```
层次 1（语法糖）    →  让 DSL 读起来像领域语言
                       ↓ 不够，还需要保证正确性
层次 2（编译期校验） →  非法操作编译失败
                       ↓ 不够，还要保证高效
层次 3（零运行时开销）→  校验和类型信息全部擦除，运行时 = 手写代码
```

**三层缺一不可：**
- 只有 1 → 好看但不安全（`mass + distance` 编译通过）
- 只有 1+2 → 安全但可能有开销（如果用运行时检查）
- 1+2+3 → 好看、安全、高效

---

## 为什么 TMP 能做到这三层？

因为 C++ 模板是**图灵完备的编译期计算系统**：

| 能力 | 对应层次 |
|------|---------|
| 运算符重载 → 自定义语法 | 层次 1 |
| SFINAE/Concepts → 条件性地启用/禁用函数 | 层次 2 |
| 模板实例化 + 内联 → 类型信息擦除 | 层次 3 |

编译器在编译期执行模板推导（相当于运行 DSL 解析器），校验约束（相当于运行类型检查器），然后把所有类型信息擦除，生成和手写底层代码完全等价的机器码。

**这就是"让编译器成为领域专家"的完整含义：它理解你的领域规则，帮你检查，然后默默退场，运行时什么都不留。**

---

## 对应代码

完整实现见 `demos/compile_time_tmp/03_tmp_patterns/06_units_dsl.cpp`。

关键代码结构：

```
Dimension<M,L,T>           ← 量纲编码（类型）
  ↓
DimMul / DimDiv            ← 量纲运算（类型计算）
  ↓
is_same_dim<D1, D2>       ← 量纲比较（编译期断言）
  ↓
Quantity<Dim, Rep>         ← 带量纲的数值（DSL 的值）
  ├─ operator+/-  → enable_if 量纲相同  ← 层次 2
  ├─ operator*//  → 自动推导新量纲     ← 层次 1
  └─ value_ : double                   ← 层次 3（运行时只有一个 double）
```
