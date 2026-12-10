#ifndef RANGES_V3_DETAIL_CXX14_COMPAT_HPP
#define RANGES_V3_DETAIL_CXX14_COMPAT_HPP

// range-v3 → cxx14 移植适配层（consumer-side glue，不属于 cxx14 库；只读引用
// 库，不修改库）。
//
// 两层内容：
//  1) [meta.trans] alias 模板（`xxx_t`）与变量模板等 **C++14 语言特性**包装：
//     cxx14 是 C++98 目标的库，不提供 alias 模板；range-v3 以 C++14 编译，
//     故用语言特性把 cxx14 facility 包成 `_t` 形态。仍然只用 cxx14 设施。
//  2) 库缺陷绕行（A1/A2/A4/B1，报告 A/B 类条目）：
//     * B1：cxx14::integral_constant 无 constexpr 转换/operator() → 这里补
//       同布局派生类型 `cxx14_port::integral_constant`（存储仍是 cxx14 的），
//       `true_type/false_type` 是它的 typedef，使 tag 身份在整组内自洽。
//     * A2：cxx14 的 `T&&` 形态 trait（remove_reference/decay/is_reference/
//       is_function/add_*）返回错误结果 → 用 C++14 偏特化精确实现。
//     * A4：is_move_*/is_nothrow_move_* 是「移动即拷贝」C++98 近似 →
//       按 `T&&`/`T&` 实参用内建 is_constructible/is_assignable 精确实现。
//     * A1：is_destructible/is_nothrow_destructible 对非平凡析构近似 →
//       用 SFINAE + noexcept 探针精确实现（删除/私有析构判 false，不硬错）。
//     以上绕行都只报告、不改库；与 cxx14 的 tag 体系保持一致（所有精确
//     trait 的基类都是本头的 integral_constant，避免跨 tag 派发失配）。
//
// 纪律：只用 cxx14 设施或 C++14 语言特性，不引入 std 的同功能 trait。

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
// B1 绕行：constexpr integral_constant（存储继承 cxx14，语义不变）
// ---------------------------------------------------------------------------
template <typename T, T V>
struct integral_constant : cxx14::integral_constant<T, V>
{
    constexpr operator T() const noexcept
    {
        return V;
    }
    constexpr T operator()() const noexcept
    {
        return V;
    }
};
typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

// ---------------------------------------------------------------------------
// A2 绕行：[meta.unary.prop] 引用/函数判定（T&& 偏特化）
// ---------------------------------------------------------------------------
template <typename T>
struct is_reference : false_type
{
};
template <typename T>
struct is_reference<T &> : true_type
{
};
template <typename T>
struct is_reference<T &&> : true_type
{
};

template <typename T>
struct is_lvalue_reference : false_type
{
};
template <typename T>
struct is_lvalue_reference<T &> : true_type
{
};

template <typename T>
struct is_rvalue_reference : false_type
{
};
template <typename T>
struct is_rvalue_reference<T &&> : true_type
{
};

template <typename T>
struct is_function : false_type
{
};
#define CXX14_PORT_FN(CV, REF)                                                 \
    template <typename R, typename... A>                                       \
    struct is_function<R(A...) CV REF> : true_type                             \
    {                                                                          \
    }
CXX14_PORT_FN(, );
CXX14_PORT_FN(const, );
CXX14_PORT_FN(volatile, );
CXX14_PORT_FN(const volatile, );
CXX14_PORT_FN(, &);
CXX14_PORT_FN(const, &);
CXX14_PORT_FN(volatile, &);
CXX14_PORT_FN(const volatile, &);
CXX14_PORT_FN(, &&);
CXX14_PORT_FN(const, &&);
CXX14_PORT_FN(volatile, &&);
CXX14_PORT_FN(const volatile, &&);
#undef CXX14_PORT_FN

// ---------------------------------------------------------------------------
// A2 绕行：[meta.trans.ref/ptr] 变换（引用折叠 + void 特例）
// ---------------------------------------------------------------------------
template <typename T>
struct remove_reference
{
    typedef T type;
};
template <typename T>
struct remove_reference<T &>
{
    typedef T type;
};
template <typename T>
struct remove_reference<T &&>
{
    typedef T type;
};

template <typename T>
struct add_lvalue_reference
{
    typedef T & type;
};
template <typename T>
struct add_lvalue_reference<T &>
{
    typedef T & type;
};
template <typename T>
struct add_lvalue_reference<T &&>
{
    typedef T & type;
};
template <>
struct add_lvalue_reference<void>
{
    typedef void type;
};
template <>
struct add_lvalue_reference<void const>
{
    typedef void const type;
};
template <>
struct add_lvalue_reference<void volatile>
{
    typedef void volatile type;
};
template <>
struct add_lvalue_reference<void const volatile>
{
    typedef void const volatile type;
};

template <typename T>
struct add_rvalue_reference
{
    typedef T && type;
};
template <typename T>
struct add_rvalue_reference<T &>
{
    typedef T & type;
};
template <typename T>
struct add_rvalue_reference<T &&>
{
    typedef T && type;
};
template <>
struct add_rvalue_reference<void>
{
    typedef void type;
};
template <>
struct add_rvalue_reference<void const>
{
    typedef void const type;
};
template <>
struct add_rvalue_reference<void volatile>
{
    typedef void volatile type;
};
template <>
struct add_rvalue_reference<void const volatile>
{
    typedef void const volatile type;
};

template <typename T>
struct add_pointer
{
    typedef typename remove_reference<T>::type *type;
};
template <typename T>
struct add_pointer<T &&>
{
    typedef typename remove_reference<T>::type *type;
};

template <typename T>
struct decay
{
private:
    typedef typename remove_reference<T>::type U;

public:
    typedef typename cxx14::conditional<
        cxx14::is_array<U>::value,
        typename cxx14::remove_extent<U>::type *,
        typename cxx14::conditional<
            is_function<U>::value,
            typename add_pointer<U>::type,
            typename cxx14::remove_cv<U>::type>::type>::type type;
};
template <typename T, ::std::size_t N>
struct decay<T[N]>
{
    typedef T *type;
};
template <typename T>
struct decay<T[]>
{
    typedef T *type;
};

// ---------------------------------------------------------------------------
// A2/A4 绕行：[meta.rel]/[meta.unary.prop] 能力判定（内建精确）
// ---------------------------------------------------------------------------
template <typename From, typename To>
struct is_convertible : integral_constant<bool, __is_convertible(From, To)>
{
};

template <typename T, typename... Args>
struct is_constructible : integral_constant<bool, __is_constructible(T, Args...)>
{
};
template <typename T, typename U>
struct is_assignable : integral_constant<bool, __is_assignable(T, U)>
{
};
template <typename T, typename... Args>
struct is_nothrow_constructible
    : integral_constant<bool, __is_nothrow_constructible(T, Args...)>
{
};
template <typename T, typename U>
struct is_nothrow_assignable
    : integral_constant<bool, __is_nothrow_assignable(T, U)>
{
};

template <typename T>
struct is_copy_constructible
    : is_constructible<T, typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_move_constructible
    : is_constructible<T, typename add_rvalue_reference<T>::type>
{
};
template <typename T>
struct is_copy_assignable
    : is_assignable<typename add_lvalue_reference<T>::type,
                    typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_move_assignable
    : is_assignable<typename add_lvalue_reference<T>::type,
                    typename add_rvalue_reference<T>::type>
{
};
template <typename T>
struct is_nothrow_copy_constructible
    : is_nothrow_constructible<
          T, typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_nothrow_move_constructible
    : is_nothrow_constructible<T, typename add_rvalue_reference<T>::type>
{
};
template <typename T>
struct is_nothrow_copy_assignable
    : is_nothrow_assignable<
          typename add_lvalue_reference<T>::type,
          typename add_lvalue_reference<typename cxx14::add_const<T>::type>::type>
{
};
template <typename T>
struct is_nothrow_move_assignable
    : is_nothrow_assignable<typename add_lvalue_reference<T>::type,
                            typename add_rvalue_reference<T>::type>
{
};

// 其余会以**对象形态**参与 tag 派发的判定（库内 compose/counted_iterator/
// semiregular_box/linear_distribute 等处），结果必须是 cxx14_port 的 tag。
template <typename T>
struct is_void : integral_constant<bool, cxx14::is_void<T>::value>
{
};
template <typename T>
struct is_arithmetic : integral_constant<bool, cxx14::is_arithmetic<T>::value>
{
};
template <typename T>
struct is_default_constructible : is_constructible<T>
{
};
template <typename T>
struct is_nothrow_default_constructible : is_nothrow_constructible<T>
{
};

// ---------------------------------------------------------------------------
// A1 绕行：析构判定（SFINAE + noexcept 探针；删除/私有析构 → false）
// ---------------------------------------------------------------------------
template <typename T>
auto nothrow_dtor_probe(int)
    -> integral_constant<bool, noexcept(cxx14::declval<T &>().~T())>;
template <typename T>
auto nothrow_dtor_probe(...) -> false_type;
template <typename T>
auto dtor_probe(int) -> decltype(cxx14::declval<T &>().~T(), true_type());
template <typename T>
auto dtor_probe(...) -> false_type;

template <typename T, bool = cxx14::is_class<T>::value || cxx14::is_union<T>::value>
struct is_destructible : cxx14::is_destructible<T>
{
};
template <typename T>
struct is_destructible<T, true> : decltype(dtor_probe<T>(0))
{
};
template <typename T>
struct is_destructible<T &, false> : true_type
{
};
template <typename T>
struct is_destructible<T &&, false> : true_type
{
};
template <typename T, ::std::size_t N>
struct is_destructible<T[N], false> : is_destructible<T>
{
};

template <typename T, bool = cxx14::is_class<T>::value || cxx14::is_union<T>::value>
struct is_nothrow_destructible : cxx14::is_nothrow_destructible<T>
{
};
template <typename T>
struct is_nothrow_destructible<T, true> : decltype(nothrow_dtor_probe<T>(0))
{
};
template <typename T>
struct is_nothrow_destructible<T &, false> : true_type
{
};
template <typename T>
struct is_nothrow_destructible<T &&, false> : true_type
{
};
template <typename T, ::std::size_t N>
struct is_nothrow_destructible<T[N], false> : is_nothrow_destructible<T>
{
};

// ---------------------------------------------------------------------------
// 宿主 std 与 cxx14 tag 的边界适配：std::tuple_size<std::pair<...>> 派生自
// **std**::integral_constant，而 range-v3 的 meta::size_t<2> 已是 cxx14 tag，
// `derived_from<tuple_size<T>, meta::size_t<2>>` 因此恒假（tag 身份边界，
// 属"宿主 std 保留设施"与"cxx14 tag 组"的交界）。按值等价比较替代：
// 完整类型且 tuple_size<T>::value == N（不完整类型 SFINAE 为 false）。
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
// alias 模板（C++14 语言特性包装 cxx14_port 精确 trait）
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

#endif
