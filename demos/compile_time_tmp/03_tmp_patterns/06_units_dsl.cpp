// ─────────────────────────────────────────────────────────────
// 主题: TMP-DSL · 编译期物理量/单位 DSL（compile-time units）
// 章节: 讲解文档 四.6
// 标准: C++17
// 单独编译: g++-13 -std=c++17 06_units_dsl.cpp -o t && ./t
// 演示: 用模板把物理量纲（质量 M、长度 L、时间 T）编码为类型，
//   运算符重载自动推导结果量纲，量纲不匹配时编译报错。
//   核心思想：维度即类型，类型即约束。
//   灵感来源：Boost.Units / mp-units 的简化教学版。
// ─────────────────────────────────────────────────────────────
#include <iostream>
#include <ratio>
#include <type_traits>

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 1. Dimension — 量纲三元组（M, L, T）编码为编译期整数
//    M = 质量幂次，L = 长度幂次，T = 时间幂次
//    例：速度 m/s = L¹T⁻¹ → Dimension<0,1,-1>
//        力 N = kg·m/s² = M¹L¹T⁻² → Dimension<1,1,-2>
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
template <int M, int L, int T>
struct Dimension {
    static constexpr int mass   = M;
    static constexpr int length = L;
    static constexpr int time   = T;
};

// 量纲类型别名 — 物理教科书里的基本量和导出量
using DimNone   = Dimension<0,  0,  0>;   // 无量纲（纯数）
using DimLength = Dimension<0,  1,  0>;   // 长度 (m)
using DimTime   = Dimension<0,  0,  1>;   // 时间 (s)
using DimMass   = Dimension<1,  0,  0>;   // 质量 (kg)
using DimSpeed  = Dimension<0,  1, -1>;   // 速度 (m/s)
using DimAccel  = Dimension<0,  1, -2>;   // 加速度 (m/s²)
using DimForce  = Dimension<1,  1, -2>;   // 力 (N = kg·m/s²)
using DimEnergy = Dimension<1,  2, -2>;   // 能量 (J = kg·m²/s²)

// ── 编译期量纲运算：乘法（指数相加）、除法（指数相减）──
template <typename D1, typename D2>
using DimMul = Dimension<D1::mass + D2::mass,
                         D1::length + D2::length,
                         D1::time + D2::time>;

template <typename D1, typename D2>
using DimDiv = Dimension<D1::mass - D2::mass,
                         D1::length - D2::length,
                         D1::time - D2::time>;

// ── 判断两个量纲是否相同 ──
//
// 写法详解：
//   std::bool_constant<expr> 等价于 std::integral_constant<bool, expr>
//   它是一个"编译期布尔值的类型"——::value 就是 expr 的结果。
//
//   struct is_same_dim : std::bool_constant<...> {};
//   继承自 bool_constant，自动获得 ::value（true 或 false）。
//
//   D1::mass 是 Dimension 模板里的 static constexpr int，
//   编译器在实例化时直接用整数常量替换，不产生运行时代码。
//
//   && 是编译期的"逻辑与"——三个条件全部为真，整个表达式才为真。
//
// 效果：
//   is_same_dim<DimSpeed, DimSpeed>::value  → true
//   is_same_dim<DimSpeed, DimMass>::value   → false
//
// 用法：
//   is_same_dim_v<DimSpeed, DimSpeed>  → true  （便捷变量模板）
//   用于 enable_if：量纲相同才允许加减法。
//
template <typename D1, typename D2>
struct is_same_dim : std::bool_constant<
    D1::mass == D2::mass &&
    D1::length == D2::length &&
    D1::time == D2::time> {};

// 便捷变量模板：is_same_dim_v<D1,D2> 直接是 bool 值，省写 ::value
template <typename D1, typename D2>
inline constexpr bool is_same_dim_v = is_same_dim<D1, D2>::value;

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 2. Quantity<Dim, Rep> — 带量纲的数值包装
//    Dim = Dimension 类型，Rep = 数值类型（默认 double）
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
template <typename Dim, typename Rep = double>
class Quantity {
    Rep value_;
public:
    using dim = Dim;   // 暴露量纲类型，便于外部提取
    using rep = Rep;   // 暴露数值类型

    // 构造
    constexpr explicit Quantity(Rep v) : value_(v) {}

    // 取值
    constexpr Rep value() const { return value_; }

    // ── 加法/减法：要求量纲相同，结果保持原量纲 ──
    //    用 SFINAE（enable_if）在编译期拦截量纲不匹配
    template <typename D2, typename R2>
    constexpr auto operator+(Quantity<D2, R2> rhs) const
        -> std::enable_if_t<is_same_dim_v<Dim, D2>,
                             Quantity<Dim, decltype(value_ + rhs.value())>>
    {
        return Quantity<Dim, decltype(value_ + rhs.value())>(
            value_ + rhs.value());
    }

    template <typename D2, typename R2>
    constexpr auto operator-(Quantity<D2, R2> rhs) const
        -> std::enable_if_t<is_same_dim_v<Dim, D2>,
                             Quantity<Dim, decltype(value_ - rhs.value())>>
    {
        return Quantity<Dim, decltype(value_ - rhs.value())>(
            value_ - rhs.value());
    }

    // ── 乘法/除法：量纲指数相加/相减，自动推导新类型 ──
    template <typename D2, typename R2>
    constexpr auto operator*(Quantity<D2, R2> rhs) const
        -> Quantity<DimMul<Dim, D2>, decltype(value_ * rhs.value())>
    {
        return Quantity<DimMul<Dim, D2>, decltype(value_ * rhs.value())>(
            value_ * rhs.value());
    }

    template <typename D2, typename R2>
    constexpr auto operator/(Quantity<D2, R2> rhs) const
        -> Quantity<DimDiv<Dim, D2>, decltype(value_ / rhs.value())>
    {
        return Quantity<DimDiv<Dim, D2>, decltype(value_ / rhs.value())>(
            value_ / rhs.value());
    }

    // ── 标量乘除（无量纲数）─ 不改变量纲 ──
    constexpr Quantity operator*(Rep scalar) const {
        return Quantity(value_ * scalar);
    }
    constexpr Quantity operator/(Rep scalar) const {
        return Quantity(value_ / scalar);
    }

    // ── 比较：要求量纲相同 ──
    template <typename D2, typename R2>
    constexpr auto operator==(Quantity<D2, R2> rhs) const
        -> std::enable_if_t<is_same_dim_v<Dim, D2>, bool>
    {
        return value_ == rhs.value();
    }

    template <typename D2, typename R2>
    constexpr auto operator!=(Quantity<D2, R2> rhs) const
        -> std::enable_if_t<is_same_dim_v<Dim, D2>, bool>
    {
        return value_ != rhs.value();
    }

    // ── 输出 ──
    friend std::ostream& operator<<(std::ostream& os, Quantity q) {
        return os << q.value_;
    }
};

// 便捷类型别名
using Length   = Quantity<DimLength>;
using Time     = Quantity<DimTime>;
using Mass     = Quantity<DimMass>;
using Speed    = Quantity<DimSpeed>;
using Accel    = Quantity<DimAccel>;
using Force    = Quantity<DimForce>;
using Energy   = Quantity<DimEnergy>;

// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
// 3. main — 用牛顿力学场景演示 DSL
// ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
int main() {
    // ── 基本量 ──
    constexpr Mass   boltz_mass{70.0};       // 博尔特体重 70 kg
    constexpr Length hundred_m{100.0};        // 100 米
    constexpr Time   record_time{9.58};       // 世界纪录 9.58 秒
    constexpr Accel  gravity{9.8};            // 重力加速度 9.8 m/s²

    // ── 自动推导导出量 ──
    constexpr auto speed = hundred_m / record_time;   // Length/Time → Speed
    constexpr auto force = boltz_mass * gravity;       // Mass*Accel → Force
    constexpr auto kinetic_energy =
        boltz_mass * speed * speed;                    // Mass*Speed² → Energy

    std::cout << "=== 编译期物理量 DSL ===\n\n";
    std::cout << "博尔特 100m 世界纪录：\n";
    std::cout << "  体重:     " << boltz_mass.value()   << " kg\n";
    std::cout << "  距离:     " << hundred_m.value()     << " m\n";
    std::cout << "  时间:     " << record_time.value()   << " s\n";
    std::cout << "  平均速度: " << speed.value()          << " m/s\n";
    std::cout << "  重力:     " << force.value()          << " N\n";
    std::cout << "  动能:     " << kinetic_energy.value() << " J\n\n";

    // ── 编译期验证：类型正确性 ──
    //   decltype(speed) 是 Quantity<DimSpeed>，用 ::dim 提取量纲类型
    static_assert(is_same_dim_v<decltype(speed)::dim, Speed::dim>,
                  "speed 的量纲应为 m/s");
    static_assert(is_same_dim_v<decltype(force)::dim, Force::dim>,
                  "force 的量纲应为 N (kg·m/s²)");
    static_assert(is_same_dim_v<decltype(kinetic_energy)::dim, Energy::dim>,
                  "动能的量纲应为 J (kg·m²/s²)");

    // ── 编译期验证：constexpr 全程可编译期求值 ──
    static_assert(std::is_same_v<decltype(speed), const Speed>,
                  "speed 是编译期常量");

    // ── 加减法：量纲必须相同 ──
    constexpr Length d1{50.0}, d2{30.0};
    constexpr auto d_sum = d1 + d2;       // Length + Length → Length ✓
    static_assert(is_same_dim_v<decltype(d_sum)::dim, DimLength>);

    // ── 演示：量纲不匹配时编译报错 ──
    // 如果取消下行注释，编译器会给出类似：
    //   error: no match for 'operator+' (operand types are 'Quantity<...>' ...)
    //   的 SFINAE 报错——量纲不同的物理量不能相加。
    // constexpr auto bad = boltz_mass + hundred_m;  // Mass + Length → 编译失败！

    std::cout << "验证：50m + 30m = " << d_sum.value() << " m\n\n";

    std::cout << "核心思想：维度即类型，类型即约束。\n"
              << "量纲不匹配的操作在编译期就被拦截，无需运行时检查。\n"
              << "这就是 TMP 构建 DSL 的力量——零运行时开销的领域校验。\n";

    return 0;
}
