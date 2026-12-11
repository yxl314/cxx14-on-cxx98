#ifndef RANGES_V3_DETAIL_CXX14_COMPAT_HPP
#define RANGES_V3_DETAIL_CXX14_COMPAT_HPP

// range-v3 → cxx14 移植适配层（consumer-side glue，不属于 cxx14 库；只读引用
// 库，不修改库）。
//
// 历史：本层原先承担三类「库缺陷绕行」——B1（integral_constant 无 constexpr
// 转换/operator()）、A2（`T&&` 形态 trait 近似）、A4（move 族「移动即拷贝」）、
// A1/A3（析构族近似）。R4 类型萃取内建化（main `9b062289` / `e8f13a01`：
// C++11/14 标准模式精确 + C++98 档零回归）之后，这些 trait 在 **C++14 消费
// 方言**下已与 std 逐值一致，故本层把上述绕行**全部删除**，改为 cxx14 同名
// trait 的别名。
//
// 当前只剩两类内容：
//  1) [meta.trans] alias 模板（`xxx_t`）等 **C++14 语言特性**包装：cxx14 是
//     C++98 目标的库，不提供 alias 模板；range-v3 以 C++14 编译，故用语言
//     特性把 cxx14 facility 包成 `_t` 形态。仍然只用 cxx14 设施。
//  2) 两处**仍开放**的边界（库缺陷只报告不修）：
//     * copy 族 4 个 trait 对 `T&&` 实参与 std 有残余差异（见下）；
//     * B2：`std::tuple_size<std::pair>` 派生自 **std**::integral_constant，
//       与 cxx14 tag 不同源 → 按值等价比较绕行（见 tuple_size_is）。
//
// 纪律：只用 cxx14 设施或 C++14 语言特性，不引入 std 的同功能 trait。
//
// 迁移说明（相对旧版，`worktree v3` 的 472 行 → 本版）：
//  * `cxx14_port::integral_constant` 由「constexpr 派生壳」改为 cxx14 别名
//    （B5 已修复：cxx14::integral_constant 在 C++11+ 档成员已 constexpr）；
//  * `is_reference/is_*_reference/remove_reference/add_*_reference/add_pointer/
//    decay/is_function/is_convertible/is_constructible/is_assignable/
//    is_nothrow_*/is_move_*/is_nothrow_move_*/is_void/is_arithmetic/
//    is_default_constructible/is_nothrow_default_constructible/is_destructible/
//    is_nothrow_destructible` 全部改为 cxx14 别名（A1/A2/A3/A4 已修复）；
//  * 保留 copy 族 4 项自定义实现以覆盖 `T&&` 实参的残余差异，保留 tuple_size_is。
//
// 注：transform.py 的 POST_FIXES 仍把库内 `cxx14::X` 重定向到
// `ranges::cxx14_port::X`（名字不变、实现改为别名），因此重放结果与当前树
// 逐字节一致；库内调用点无需改动。

#include <cxx14/cxx14.hpp>

// 宿主 std 保留清单成员：std::tuple_size/tuple_element 是 range-v3 公开协议
// （range-v3 在 namespace std 内为自己类型特化它们），保留宿主 std。
#include <tuple>

#if __cplusplus >= 201103L

namespace cxx14
{
// [meta.trans] alias 模板（C++14 语言特性包装；未在 compat 精确重实现的）
template <bool B, class T = void>
using enable_if_t = typename enable_if<B, T>::type;

template <class T>
using remove_cv_t = typename remove_cv<T>::type;

template <class T>
using remove_const_t = typename remove_const<T>::type;

template <class T>
using remove_volatile_t = typename remove_volatile<T>::type;

template <class T>
using remove_pointer_t = typename remove_pointer<T>::type;

template <class T>
using remove_extent_t = typename remove_extent<T>::type;

template <class T>
using remove_all_extents_t = typename remove_all_extents<T>::type;

template <class T>
using add_const_t = typename add_const<T>::type;

template <class T>
using add_volatile_t = typename add_volatile<T>::type;

template <class T>
using add_cv_t = typename add_cv<T>::type;

template <class T>
using make_signed_t = typename make_signed<T>::type;

template <class T>
using make_unsigned_t = typename make_unsigned<T>::type;

template <bool B, class T, class F>
using conditional_t = typename conditional<B, T, F>::type;

template <class... T>
using common_type_t = typename common_type<T...>::type;

template <class T>
using underlying_type_t = typename underlying_type<T>::type;
} // namespace cxx14

namespace ranges
{
namespace cxx14_port
{
// ---------------------------------------------------------------------------
// B5 已修复（R4）：cxx14::integral_constant 在 C++11+ 档的转换运算符 /
// operator() 已是 constexpr（`Trait{}(...)` 可参与常量表达式）。此处保留
// 别名而非派生壳：tag 身份 = cxx14::integral_constant，整组自洽。
// ---------------------------------------------------------------------------
template <typename T, T V>
using integral_constant = cxx14::integral_constant<T, V>;
typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

// ---------------------------------------------------------------------------
// A1/A2/A3/A4 已修复（R4）：以下 trait 在 C++14 标准模式下与 std 逐值一致
// （T&& 形态、char16_t/char32_t、noexcept 析构、move 族），直接别名到 cxx14
// 同名 trait。名字保留使 transform 的 POST_FIXES 重定向无需改动。
// ---------------------------------------------------------------------------
// A2：引用/函数判定（T&& 偏特化）
template <typename T>
using is_reference = cxx14::is_reference<T>;
template <typename T>
using is_lvalue_reference = cxx14::is_lvalue_reference<T>;
template <typename T>
using is_rvalue_reference = cxx14::is_rvalue_reference<T>;
template <typename T>
using is_function = cxx14::is_function<T>;

// A2：变换（引用折叠 + void 特例）
template <typename T>
using remove_reference = cxx14::remove_reference<T>;
template <typename T>
using add_lvalue_reference = cxx14::add_lvalue_reference<T>;
template <typename T>
using add_rvalue_reference = cxx14::add_rvalue_reference<T>;
template <typename T>
using add_pointer = cxx14::add_pointer<T>;
template <typename T>
using decay = cxx14::decay<T>;

// A2/A4：能力判定（内建精确）
template <typename From, typename To>
using is_convertible = cxx14::is_convertible<From, To>;
// cxx14::is_constructible / is_nothrow_constructible 是 0~8 元定长重载；用
// 变参别名转发（range-v3 使用点均 <= 8 元）。
template <typename T, typename... Args>
using is_constructible = cxx14::is_constructible<T, Args...>;
template <typename T, typename U>
using is_assignable = cxx14::is_assignable<T, U>;
template <typename T, typename... Args>
using is_nothrow_constructible = cxx14::is_nothrow_constructible<T, Args...>;
template <typename T, typename U>
using is_nothrow_assignable = cxx14::is_nothrow_assignable<T, U>;

// A4：move 族（is_constructible<T, T&&> / is_assignable<T&, T&&>）
template <typename T>
using is_move_constructible =
    is_constructible<T, typename add_rvalue_reference<T>::type>;
template <typename T>
using is_move_assignable = is_assignable<typename add_lvalue_reference<T>::type,
                                         typename add_rvalue_reference<T>::type>;
template <typename T>
using is_nothrow_move_constructible =
    is_nothrow_constructible<T, typename add_rvalue_reference<T>::type>;
template <typename T>
using is_nothrow_move_assignable =
    is_nothrow_assignable<typename add_lvalue_reference<T>::type,
                          typename add_rvalue_reference<T>::type>;

// 残余差异（仍开放，库报告 A4 的 T&& 实参面）：cxx14 的
// is_copy_constructible/is_copy_assignable/is_nothrow_copy_* 对 `T&&` 实参与
// std 不同（实测 g++/clang：std::is_copy_constructible<int&&>=false 而
// cxx14=true 等 4 项）。这里按 std 定义（= is_constructible<T, const T&> /
// is_assignable<T&, const T&>）精确实现，保证 range-v3 概念判定与 std 一致。
template <typename T>
struct is_copy_constructible
    : is_constructible<
          T, typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_copy_assignable
    : is_assignable<
          typename add_lvalue_reference<T>::type,
          typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_nothrow_copy_constructible
    : is_nothrow_constructible<
          T, typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_nothrow_copy_assignable
    : is_nothrow_assignable<
          typename add_lvalue_reference<T>::type,
          typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};

// 其余会以**对象形态**参与 tag 派发的判定（库内 compose/counted_iterator/
// semiregular_box/linear_distribute 等处），结果必须是本层 tag（= cxx14 tag）。
template <typename T>
using is_void = cxx14::is_void<T>;
template <typename T>
using is_arithmetic = cxx14::is_arithmetic<T>;
template <typename T>
using is_default_constructible = cxx14::is_default_constructible<T>;
template <typename T>
using is_nothrow_default_constructible = cxx14::is_nothrow_default_constructible<T>;

// A1/A3 已修复（R4）：析构族（非平凡 noexcept 析构判真、私有/删除析构判假、
// 数组按元素递归，与 std 逐值一致）。
template <typename T>
using is_destructible = cxx14::is_destructible<T>;
template <typename T>
using is_nothrow_destructible = cxx14::is_nothrow_destructible<T>;

// ---------------------------------------------------------------------------
// B2（仍开放）：宿主 std 与 cxx14 tag 的边界适配——std::tuple_size<std::pair>
// 派生自 **std**::integral_constant，而 range-v3 的 meta::size_t<2> 是 cxx14
// tag，`derived_from<tuple_size<T>, meta::size_t<2>>` 因此恒假。按值等价比较
// 替代：完整类型且 tuple_size<T>::value == N（不完整类型 SFINAE 为 false）。
// ---------------------------------------------------------------------------
template <typename T, ::std::size_t N>
auto tuple_size_is_probe(int) -> integral_constant<bool, (T::value == N)>;
template <typename T, ::std::size_t N>
auto tuple_size_is_probe(...) -> false_type;
template <typename T, ::std::size_t N>
struct tuple_size_is : decltype(tuple_size_is_probe<T, N>(0))
{
};

// ---------------------------------------------------------------------------
// alias 模板（C++14 语言特性包装 cxx14 trait）
// ---------------------------------------------------------------------------
template <typename T>
using remove_reference_t = typename remove_reference<T>::type;
template <typename T>
using decay_t = typename decay<T>::type;
template <typename T>
using add_pointer_t = typename add_pointer<T>::type;
template <typename T>
using add_lvalue_reference_t = typename add_lvalue_reference<T>::type;
template <typename T>
using add_rvalue_reference_t = typename add_rvalue_reference<T>::type;
} // namespace cxx14_port
} // namespace ranges

#endif // __cplusplus >= 201103L

#endif // RANGES_V3_DETAIL_CXX14_COMPAT_HPP
