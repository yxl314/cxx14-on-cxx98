#ifndef _CXX14_TYPE_TRAITS_HPP
#define _CXX14_TYPE_TRAITS_HPP 1

/**
 * @file type_traits.hpp
 * @brief 纯 C++98 类型萃取模块：判定（is_*）、变换（remove_* / add_*）、
 *        编译期常量与静态断言。
 *
 * 本模块是智能指针等后续模块的基础设施。判定口径来自三份规范文档：
 *   - docs/cxx14兼容说明.md（P1–P6 原则、§3 语言特性映射、§7.13 对齐设施）；
 *   - docs/cxx14差分-01-类型萃取.md（120 条目的接口清单）；
 *   - docs/cxx14模拟-01-类型萃取.md（A/B/C/D 逐组判定）。
 *
 * 合规对照（本轮 2026-12 按文档清理后的状态）：
 *
 *   A 类（可模拟，必须有；语义等价或仅语言层边界）：
 *     - 类别判定 30 项：is_void/is_integral/is_floating_point/is_array/is_pointer/
 *       is_lvalue_reference/is_rvalue_reference/is_reference/is_enum/is_union/
 *       is_class/is_function/is_member_pointer/is_member_object_pointer/
 *       is_member_function_pointer/is_fundamental/is_arithmetic/is_scalar/
 *       is_object/is_compound/is_const/is_volatile/is_signed/is_unsigned/
 *       is_same/is_base_of/is_convertible/is_empty/is_polymorphic/is_abstract；
 *     - 变换：remove_const/volatile/cv、add_const/volatile/cv、remove_reference、
 *       add_lvalue_reference、add_rvalue_reference（**C++98 无右值引用：与
 *       add_lvalue_reference 同值，见该 trait 注释**）、remove_pointer/
 *       add_pointer、make_signed/make_unsigned、remove_extent/remove_all_extents、
 *       decay、conditional、enable_if；
 *     - 常量：integral_constant、true_type/false_type、rank、extent、
 *       declval、alignment_of、aligned_storage；
 *     - 数组版 swap：由 move 模块 cxx14::swap（move/move.hpp）提供，同 namespace
 *       复用；type_traits 不重复定义（P2 复用优先，重复定义会重定义冲突）。
 *
 *   B 类（有边界，必须有；依赖编译器内建 `__is_*`/`__alignof__`/
 *   `__underlying_type`，无内建时降级为近似并**可能误判**）：
 *     - 可构造/可赋值/可析构 8 项：is_default/copy/move_constructible、
 *       is_constructible、is_assignable、is_copy/move_assignable、
 *       is_destructible；
 *     - trivial 族：is_trivial、is_trivially_copyable、is_standard_layout、
 *       is_trivially_{default,copy,move}_constructible、is_trivially_constructible、
 *       is_trivially_assignable、is_trivially_{copy,move}_assignable、
 *       is_trivially_destructible；
 *     - nothrow 族 8 项：is_nothrow_{default,copy,move}_constructible、
 *       is_nothrow_constructible、is_nothrow_assignable、
 *       is_nothrow_{copy,move}_assignable、is_nothrow_destructible；
 *     - is_polymorphic、is_abstract、has_virtual_destructor；
 *     - alignment_of/aligned_storage/aligned_union（`__alignof__` +
 *       `__attribute__((aligned(N)))`；对齐桶 1/2/4/8/16/32/64/128/256；aligned_*
 *       元数上限 8）；
 *     - common_type（1~8 元定长，0 元形态不可表达；无公共类型时硬错误）；
 *     - underlying_type（依赖 `__underlying_type`；无该内建的老编译器**不提供
 *       type**——诚实失败，不伪造 int）。
 *     每个 B 项的边界写在该 trait 前的注释里；无内建编译器的近似方向以假阴性
 *     为主（宁可不判定，不返回误导性 true）。
 *
 *   C 类（不可诚实模拟，**不提供**；原近似实现已删除，负向测试固化）：
 *     - 23 个 `_t` 别名模板（C++98 无 alias template；等价写法 typename X<T>::type
 *       存在，但不是同一接口）；
 *     - is_null_pointer（C++98 无 nullptr_t，恒 false 属误导）；
 *     - is_final（C++98 无 final 语义，无法判定）；
 *     - 编译期求值型 trait（constexpr 语义）：本头的 integral_constant 用
 *       static const / 枚举给编译期常量，但**不承诺** C++14 constexpr 求值语义。
 *
 *   D 类（C++11/14 之后废弃/移除，P6 一律不提供；本模块从未提供，负向固化）：
 *     - is_pod（C++20 废弃）、is_literal_type（C++17 废弃/C++20 移除）、
 *       result_of（C++17 废弃/C++20 移除）、has_trivial_* 族（C++17 废弃）。
 *     内部实现使用内建 __is_pod/__has_trivial_* 做 B 类近似（内建不是公开接口名，
 *     不在 D 类禁令内）；公开面不出现这些名字。
 *
 * 编译器内建依赖（B 类精度来源，探测见文件前部 CXX14_HAS_TT_*）：
 *   - 经典集（GCC 4.4+ / Clang）：__is_class/__is_union/__is_enum/__is_pod/
 *     __is_empty/__is_polymorphic/__is_abstract/__has_virtual_destructor/
 *     __has_trivial_* / __has_nothrow_*；
 *   - 现代集（GCC 5+ / Clang）：__is_trivial/__is_standard_layout/
 *     __is_trivially_copyable/__is_constructible/__is_trivially_constructible/
 *     __is_assignable/__is_trivially_assignable/__underlying_type；
 *   - Clang 另有 __is_destructible/__is_nothrow_destructible/
 *     __is_trivially_destructible/__is_nothrow_constructible/__is_nothrow_assignable
 *     （GCC 15 也有后两者）。
 *   - GCC 4.4–4.9 无 __has_builtin：按版本分档假定现代集；GCC 4.4.7 实测只用
 *     经典集 + 纯 C++98 近似（B 类可编译、可用，误差见各 trait 注释）。
 *
 * 其它编译器设施（**非**标准 C++98 手段，仅在标准 C++98 无法表达处使用）：
 *   __alignof__ / __attribute__((aligned(N))) / __typeof__ / __extension__ /
 *   long long 告警抑制 pragma；均属 GCC/Clang 扩展，三端实测零告警。
 *
 * 编译器后端：以上设施统一经 <cxx14/detail/compiler/compiler.hpp> 的
 * CXX14_ALIGNOF / CXX14_ALIGNAS / CXX14_TYPEOF / CXX14_EXTENSION 宏表达。
 * MSVC 19.51（/std:c++14）走 __alignof / __declspec(align) / decltype / 空
 * 展开；B 类内建按 _MSC_VER 整体启用（实测经典集与现代集齐备）。
 *
 * C++98 固有边界（各 trait 处另有说明）：
 *   - 访问检查不参与 SFINAE：is_base_of/is_convertible 探测私有/歧义基类、
 *     私有拷贝构造会变成硬错误（已由负向测试固化）；
 *   - is_base_of 要求 D 为完整类型；is_empty/is_polymorphic 等要求 T 完整；
 *   - is_convertible 的目标类型 To 必须完整或为 void；
 *   - is_function 覆盖 0~8 元 + C 风格省略号 + cv 限定函数类型；ref 限定函数
 *     类型是 C++11 独占语法，C++98 无法拼写（语言范围差异）。
 *
 * 头文件自足：只依赖 <cstddef>，namespace cxx14。
 * 历史说明：旧注释提到的 docs/cxx14差分-01-类型萃取.md 已随文档体系重构删除，
 * 现行依据见上方三份文档。
 */

#include <cstddef>

/* 编译器设施统一封装（__alignof__ / __attribute__ / __extension__ / __typeof__
 * 的跨后端写法；MSVC 走 __alignof / __declspec / decltype）。 */
#include <cxx14/detail/compiler/compiler.hpp>

/* ── long long 族的 -pedantic 告警抑制（编译器设施，按编译器/版本分档）──
 *
 * long long / unsigned long long 是 C++11 扩展类型，在 -std=c++98 -pedantic 下
 * 会告警，但各编译器/版本的行为不一致（三端 + honor 主机 GCC 13.3 实测）：
 *   - GCC 4.4.7：`__extension__` 可抑制，但不支持 diagnostic push/pop；
 *   - GCC 13.3：`__extension__` **不**抑制，必须 `#pragma GCC diagnostic
 *     ignored "-Wlong-long"`；GCC 15.2 已放宽（无需抑制）；
 *   - Clang 22：告警名是 `-Wc++11-long-long`，需要 clang 专属 pragma。
 * 因此统一用“guarded pragma + __extension__”：GCC 4.4 只靠 __extension__，
 * GCC 4.6+ / Clang 用 diagnostic push/ignored/pop 把告警限定在 long long 表
 * 的四段区域内（is_integral / is_signed / make_signed / make_unsigned）。
 * 这两个宏是本模块内部设施，随文件结束不清理（宏名带 CXX14_DETAIL_ 前缀）。 */
#if defined(__clang__)
#define CXX14_DETAIL_LONG_LONG_PUSH                                           \
	_Pragma("clang diagnostic push")                                          \
		_Pragma("clang diagnostic ignored \"-Wc++11-long-long\"")
#define CXX14_DETAIL_LONG_LONG_POP _Pragma("clang diagnostic pop")
#elif defined(__GNUC__)                                                       \
	&& (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6))
#define CXX14_DETAIL_LONG_LONG_PUSH                                           \
	_Pragma("GCC diagnostic push")                                            \
		_Pragma("GCC diagnostic ignored \"-Wlong-long\"")
#define CXX14_DETAIL_LONG_LONG_POP _Pragma("GCC diagnostic pop")
#else
#define CXX14_DETAIL_LONG_LONG_PUSH
#define CXX14_DETAIL_LONG_LONG_POP
#endif

/* ═══════════════════ 编译器内建 trait 探测（B 类判定的精度来源）═══════════════════
 *
 * 规范依据：docs/cxx14模拟-01-类型萃取.md §5「优先用编译器内建（__is_*、
 * __alignof__、__underlying_type）保证语义精确；无内建时降级为模板近似，并在
 * 文档标注误判风险（不隐藏）」。
 *
 * 探测分档（GCC 4.4.7 / GCC 9.5 / GCC 15.2 / Clang 22 实测）：
 *   - Clang 3+ 与 GCC 10+：有 __has_builtin，**逐项精确探测**；
 *   - GCC 5–9：没有 __has_builtin，按版本假定「现代集」可用（GCC 9.5 实测齐备：
 *     __is_trivial / __is_standard_layout / __is_trivially_copyable /
 *     __is_constructible / __is_trivially_constructible / __is_assignable /
 *     __is_trivially_assignable / __underlying_type；__is_nothrow_constructible
 *     与 __is_destructible 族在此区间不存在）；
 *   - GCC 4.4–4.9：只有「经典集」（GCC 4.4.7 实测：__is_class / __is_union /
 *     __is_enum / __is_pod / __is_empty / __is_polymorphic / __is_abstract /
 *     __is_base_of / __has_virtual_destructor / __has_trivial_* / __has_nothrow_*）；
 *   - 其余编译器：无内建 trait，B 类全部走纯模板近似（各 trait 注释写边界）。
 *
 * CXX14_HAS_TT_* 是**编译器能力宏**（不是接口）：测试/调用方可据
 * CXX14_HAS_TT_CONSTRUCTIBLE / _TRIVIAL / _NOTHROW_CONSTRUCTIBLE / _DESTRUCTIBLE /
 * _UNDERLYING_TYPE 分支「内建精确值」与「近似值」。公开头不做 #undef。
 *
 * 依赖红线：这些内建是「编译器设施」，不是 glibc/libstdc++ 内部设施；GCC/Clang/
 * MinGW 均提供，不引入任何平台头。 */
#if defined(__clang__)
/* Clang 的 __has_builtin 对类型 trait 关键字（__is_class 等）在旧版本
   （3.4/3.8 实测）返回 0，但它们确实是内建；这里直接按品牌给出经典集，
   避免退化成“union 被 is_class 判真、is_union 恒 false”的近似。 */
#define CXX14_HAS_TT_CLASSIC 1
#endif
#if CXX14_COMPILER_MSVC
/* ── MSVC 19.x（VS2022 19.51 实测）：经典集与现代集内建全部提供，
 * 另有 __underlying_type；逐项按实测结果启用精确路径（与 GCC 5+/Clang 对齐）。
 * 注：MSVC 未定义 __has_builtin，无法逐项探测，故按 _MSC_VER 整体启用。 */
# define CXX14_HAS_TT_CLASSIC 1
# define CXX14_HAS_TT_TRIVIAL 1
# define CXX14_HAS_TT_STANDARD_LAYOUT 1
# define CXX14_HAS_TT_TRIVIALLY_COPYABLE 1
# define CXX14_HAS_TT_CONSTRUCTIBLE 1
# define CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE 1
# define CXX14_HAS_TT_ASSIGNABLE 1
# define CXX14_HAS_TT_TRIVIALLY_ASSIGNABLE 1
# define CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE 1
# define CXX14_HAS_TT_NOTHROW_ASSIGNABLE 1
# define CXX14_HAS_TT_DESTRUCTIBLE 1
# define CXX14_HAS_TT_NOTHROW_DESTRUCTIBLE 1
# define CXX14_HAS_TT_TRIVIALLY_DESTRUCTIBLE 1
# define CXX14_HAS_TT_UNDERLYING_TYPE 1
#endif
#if defined(__has_builtin)
/* ── Clang 3+ / GCC 10+：逐项精确探测 ── */
#if __has_builtin(__is_class) && __has_builtin(__is_union)                       \
	&& __has_builtin(__is_enum) && __has_builtin(__is_pod)                       \
	&& __has_builtin(__is_empty) && __has_builtin(__is_polymorphic)              \
	&& __has_builtin(__is_abstract)
#define CXX14_HAS_TT_CLASSIC 1
#endif
#if __has_builtin(__is_trivial)
#define CXX14_HAS_TT_TRIVIAL 1
#endif
#if __has_builtin(__is_standard_layout)
#define CXX14_HAS_TT_STANDARD_LAYOUT 1
#endif
#if __has_builtin(__is_trivially_copyable)
#define CXX14_HAS_TT_TRIVIALLY_COPYABLE 1
#endif
#if __has_builtin(__is_constructible)
#define CXX14_HAS_TT_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_trivially_constructible)
#define CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_assignable)
#define CXX14_HAS_TT_ASSIGNABLE 1
#endif
#if __has_builtin(__is_trivially_assignable)
#define CXX14_HAS_TT_TRIVIALLY_ASSIGNABLE 1
#endif
#if __has_builtin(__is_nothrow_constructible)
#define CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_nothrow_assignable)
#define CXX14_HAS_TT_NOTHROW_ASSIGNABLE 1
#endif
#if __has_builtin(__is_destructible)
#define CXX14_HAS_TT_DESTRUCTIBLE 1
#endif
#if __has_builtin(__is_nothrow_destructible)
#define CXX14_HAS_TT_NOTHROW_DESTRUCTIBLE 1
#endif
#if __has_builtin(__is_trivially_destructible)
#define CXX14_HAS_TT_TRIVIALLY_DESTRUCTIBLE 1
#endif
#if __has_builtin(__underlying_type)
#define CXX14_HAS_TT_UNDERLYING_TYPE 1
#endif
#elif defined(__GNUC__) && __GNUC__ >= 5
/* ── GCC 5–9：无 __has_builtin，按版本假定现代集（GCC 4.8 起逐个引入） ── */
#define CXX14_HAS_TT_CLASSIC 1
#define CXX14_HAS_TT_TRIVIAL 1
#define CXX14_HAS_TT_STANDARD_LAYOUT 1
#define CXX14_HAS_TT_TRIVIALLY_COPYABLE 1
/* GCC 5.4 实测没有 __is_constructible / __is_assignable（GCC 6+ 才有）；
   这两项走纯模板近似，且不得在常量表达式里调用不存在的内建。 */
#define CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE 1
#define CXX14_HAS_TT_TRIVIALLY_ASSIGNABLE 1
#define CXX14_HAS_TT_UNDERLYING_TYPE 1
#elif defined(__GNUC__) && __GNUC__ >= 4
/* ── GCC 4.4–4.9：只有经典集（更早的 GCC 同样走“无内建”分支） ── */
#define CXX14_HAS_TT_CLASSIC 1
#endif

namespace cxx14
{

/* ────────────────────────────── 编译期常量 ────────────────────────────── */

/* 编译期整型常量载体。value 是静态常量成员（C++98 的 in-class 初始化只允许
   整型/枚举，故本模块只服务 T = bool / size_t / int 这类整型场景）。 */
template <typename T, T V>
struct integral_constant
{
	static const T value = V;
	typedef T value_type;
	typedef integral_constant<T, V> type;

	operator value_type() const
	{
		return value;
	}

	/* C++14 起 integral_constant 可调用：operator() 返回 value（GCC 6.4 在
	   __cplusplus > 201103L 时提供，这里等价补上）。 */
	value_type operator()() const
	{
		return value;
	}
};

/* std::true_type / std::false_type 就是 integral_constant<bool, true/false>
 * 本身（类型身份一致），不是派生类。 */
typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

namespace detail
{
/* ─────────── cv 限定函数类型的探针（C++11 术语 abominable function）───────────
 *
 * `R() const` 这类 cv 限定函数类型在 C++98 里没有独立拼写，但它是成员函数
 * 指针的 pointee 类型，模板实参能够取到它；GCC/Clang 在 -std=c++98 -pedantic
 * 下接受这种偏特化写法（三端实测：GCC 4.4.7 / 13.3 / 15.2、Clang 22 零告警）。
 * 标准语义：is_function 对 cv 限定函数类型判真，但这些类型不可加引用/指针
 * （add_lvalue_reference/add_pointer 返回自身）；成员函数指针的 pointee 也可能
 * 是 cv 限定函数类型。
 *
 * 覆盖：0~8 元 × {const, volatile, const volatile} ×
 *       {无省略号, 纯省略号 R(...), 混合省略号 R(A1, ..., An, ...)}。
 * 超出覆盖：ref 限定（`R() &` / `R() &&`）是 C++11 独占语法，C++98 编译器不
 * 接受，无法在此拼出——文档记为语言范围差异（C++11+ 差分中 is_function 对
 * ref 限定函数类型仍判假）。 */
template <typename T>
struct is_cv_function_probe : false_type
{
};

/* 0~8 元 × const / volatile / const volatile。 */
template <typename R> struct is_cv_function_probe<R() const> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1) const> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const> : true_type {};
template <typename R> struct is_cv_function_probe<R() volatile> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1) volatile> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) volatile> : true_type {};
template <typename R> struct is_cv_function_probe<R() const volatile> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1) const volatile> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8) const volatile> : true_type {};

/* 纯省略号 + 混合省略号（C 风格 varargs）的 cv 限定版本。 */
template <typename R> struct is_cv_function_probe<R(...) const> : true_type {};
template <typename R> struct is_cv_function_probe<R(...) volatile> : true_type {};
template <typename R> struct is_cv_function_probe<R(...) const volatile> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1, ...) const> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) volatile> : true_type {};
template <typename R, typename A1> struct is_cv_function_probe<R(A1, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2> struct is_cv_function_probe<R(A1, A2, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3> struct is_cv_function_probe<R(A1, A2, A3, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4> struct is_cv_function_probe<R(A1, A2, A3, A4, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...) const volatile> : true_type {};
template <typename R, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8> struct is_cv_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...) const volatile> : true_type {};
} // namespace detail

/* ────────────────────── C++17 逻辑 trait：不提供（合规删除）──────────────────────
 *
 * std::conjunction / disjunction / negation / bool_constant 均为 **C++17** 接口，
 * 不在本库「C++11 计入 C++14、C++17 及以后排除」的目标范围内，故不提供：
 *   - 原实现按 C++98 定长 5 元模拟且**不短路实例化**（C++17 要求短路），语义上
 *     也无法诚实对齐；提供即误导（P3 诚实原则）；
 *   - 负向测试 neg_type_traits_conjunction.cpp / neg_type_traits_disjunction.cpp
 *     / neg_type_traits_negation.cpp 固化「不提供」。
 * （`bool_constant` 已按此口径删除；全库统一使用 `integral_constant<bool, B>`。）
 */

/* ────────────────────────────── 条件选择 ────────────────────────────── */

/* 条件启用：仅当 B 为真时提供 type，否则空类（配合 SFINAE 使用）。 */
template <bool B, typename T = void>
struct enable_if
{
};

template <typename T>
struct enable_if<true, T>
{
	typedef T type;
};

/* 二选一类型。 */
template <bool B, typename T, typename F>
struct conditional
{
	typedef T type;
};

template <typename T, typename F>
struct conditional<false, T, F>
{
	typedef F type;
};

/* ────────────────────────────── 类型判定 ────────────────────────────── */

template <typename T, typename U>
struct is_same : false_type
{
};

template <typename T>
struct is_same<T, T> : true_type
{
};

/* 注意：引用类型自身的顶层 const 不归 is_const（引用本身不能被 cv 限定）。 */
template <typename T>
struct is_const : false_type
{
};

template <typename T>
struct is_const<const T> : true_type
{
};

template <typename T>
struct is_volatile : false_type
{
};

template <typename T>
struct is_volatile<volatile T> : true_type
{
};

/* ────────────────────────────── cv 变换 ────────────────────────────── */

template <typename T>
struct remove_const
{
	typedef T type;
};

template <typename T>
struct remove_const<const T>
{
	typedef T type;
};

template <typename T>
struct remove_volatile
{
	typedef T type;
};

template <typename T>
struct remove_volatile<volatile T>
{
	typedef T type;
};

/* 先剥 volatile 再剥 const，两种顺序等价。 */
template <typename T>
struct remove_cv
{
	typedef typename remove_const<typename remove_volatile<T>::type>::type type;
};

/* ────────────────────────────── 引用变换 ────────────────────────────── */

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

/* add_lvalue_reference：C++98 没有引用折叠，且 void 不可引用。
   引用类型原样返回（`int &` -> `int &`），void 及其 cv 形态按标准返回自身。
   函数类型可以加引用（`int()` -> `int (&)()`），与标准一致。
   cv 限定函数类型（abominable function）不可引用：标准要求返回自身，
   直接写 `T &` 会成为硬错误，故用 is_cv_function_probe 分派。 */
namespace detail
{
template <typename T, bool = is_cv_function_probe<T>::value>
struct add_lvalue_reference_impl
{
	typedef T &type;
};

template <typename T>
struct add_lvalue_reference_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_lvalue_reference : detail::add_lvalue_reference_impl<T>
{
};

template <typename T>
struct add_lvalue_reference<T &>
{
	typedef T &type;
};

template <>
struct add_lvalue_reference<void>
{
	typedef void type;
};

template <>
struct add_lvalue_reference<const void>
{
	typedef const void type;
};

template <>
struct add_lvalue_reference<volatile void>
{
	typedef volatile void type;
};

template <>
struct add_lvalue_reference<const volatile void>
{
	typedef const volatile void type;
};

/* add_rvalue_reference（A 项，**C++98 语言边界**：无右值引用类型可用）
 *
 * C++11 语义：T 非引用/非 void/非不可引用函数时给出 `T&&`，否则返回 T。
 * C++98 类型空间里不存在右值引用，`T&&` 无法拼写；本库的“右值”用 move 模块的
 * 载体 cxx14::tag<T> 表达（docs/cxx14兼容说明.md §4.2）。类型层面唯一可表达的
 * “引用”形态是左值引用，故本 trait 与 add_lvalue_reference 同值（引用折叠到
 * 唯一可用形态）：
 *   - add_rvalue_reference<int>::type      == int &（C++11 为 int &&）
 *   - add_rvalue_reference<int &>::type    == int &（引用折叠等价）
 *   - add_rvalue_reference<void>::type     == void
 *   - 不可引用函数类型（cv 限定函数）返回自身
 * 使用效果一致：消费端“按引用接收 + 移动契约”由 tag<T> 重载承担；类型拼写
 * 不同是 C++98 语言的硬边界，文档化、不假装 `T&&`。 */
template <typename T>
struct add_rvalue_reference : add_lvalue_reference<T>
{
};

/* ────────────────────────────── 指针变换 ────────────────────────────── */

template <typename T>
struct remove_pointer
{
	typedef T type;
};

/* 标准语义：`int *const` 的 remove_pointer 仍是 `int`，故指针自身的 cv
   四种形态都要单独剥（否则顶层 cv 会落进主模板，结果原样返回）。 */
template <typename T>
struct remove_pointer<T *>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *const>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *volatile>
{
	typedef T type;
};

template <typename T>
struct remove_pointer<T *const volatile>
{
	typedef T type;
};

/* add_pointer：先剥引用再加星（void -> void*，函数类型 -> 函数指针）。
   cv 限定函数类型不可取指针（标准要求返回自身），用 is_cv_function_probe
   分派避免硬错误。 */
namespace detail
{
template <typename T, bool = is_cv_function_probe<T>::value>
struct add_pointer_impl
{
	typedef typename remove_reference<T>::type *type;
};

template <typename T>
struct add_pointer_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_pointer : detail::add_pointer_impl<T>
{
};

/* ────────────────────────────── 复合类型判定 ────────────────────────────── */

namespace detail
{
template <typename T>
struct is_pointer_impl : false_type
{
};

template <typename T>
struct is_pointer_impl<T *> : true_type
{
};
} // namespace detail

/* 先剥顶层 cv 再判：is_pointer<int *const> 为真（标准要求）。 */
template <typename T>
struct is_pointer
	: integral_constant<bool, detail::is_pointer_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_reference : false_type
{
};

template <typename T>
struct is_reference<T &> : true_type
{
};

template <typename T>
struct is_array : false_type
{
};

template <typename T>
struct is_array<T[]> : true_type
{
};

template <typename T, ::std::size_t N>
struct is_array<T[N]> : true_type
{
};

/* is_void：剥 cv 后与 void 比较即可，不需要专门的内建。 */
template <typename T>
struct is_void
	: integral_constant<bool, is_same<typename remove_cv<T>::type, void>::value>
{
};

/* ────────────────────── 基础类别判定 ──────────────────────
 *
 * 判定表逐类型全特化：C++98 没有内建 trait，也没有 std::is_* 可用。
 * 公开层先剥 cv（std::is_integral<const int> 为真）。
 *
 * 覆盖范围（C++98 语言 + GNU/Clang 扩展）：
 *   - 标准 C++98 整型：bool、char、signed char、unsigned char、wchar_t、
 *     short、unsigned short、int、unsigned int、long、unsigned long；
 *   - 扩展整型 long long / unsigned long long：GCC/Clang 在 -std=c++98
 *     -pedantic 下对这两个类型名告警，用 guarded diagnostic pragma +
 *     __extension__ 分档压住（编译器设施，见文件头部宏注释）；
 *   - char16_t / char32_t 是 C++11 类型，C++98 编译模式下不存在，不纳入。 */
namespace detail
{
template <typename T>
struct is_integral_impl : false_type
{
};

template <>
struct is_integral_impl<bool> : true_type
{
};

template <>
struct is_integral_impl<char> : true_type
{
};

template <>
struct is_integral_impl<signed char> : true_type
{
};

template <>
struct is_integral_impl<unsigned char> : true_type
{
};

template <>
struct is_integral_impl<wchar_t> : true_type
{
};

template <>
struct is_integral_impl<short> : true_type
{
};

template <>
struct is_integral_impl<unsigned short> : true_type
{
};

template <>
struct is_integral_impl<int> : true_type
{
};

template <>
struct is_integral_impl<unsigned int> : true_type
{
};

template <>
struct is_integral_impl<long> : true_type
{
};

template <>
struct is_integral_impl<unsigned long> : true_type
{
};

CXX14_DETAIL_LONG_LONG_PUSH
CXX14_EXTENSION template <>
struct is_integral_impl<long long> : true_type
{
};

CXX14_EXTENSION template <>
struct is_integral_impl<unsigned long long> : true_type
{
};
CXX14_DETAIL_LONG_LONG_POP
} // namespace detail

template <typename T>
struct is_integral
	: integral_constant<bool, 
		  detail::is_integral_impl<typename remove_cv<T>::type>::value>
{
};

namespace detail
{
template <typename T>
struct is_floating_point_impl : false_type
{
};

template <>
struct is_floating_point_impl<float> : true_type
{
};

template <>
struct is_floating_point_impl<double> : true_type
{
};

template <>
struct is_floating_point_impl<long double> : true_type
{
};
} // namespace detail

template <typename T>
struct is_floating_point
	: integral_constant<bool, 
		  detail::is_floating_point_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_arithmetic
	: integral_constant<bool, is_integral<T>::value || is_floating_point<T>::value>
{
};

template <typename T>
struct is_fundamental
	: integral_constant<bool, is_arithmetic<T>::value || is_void<T>::value>
{
};

/* ────────────────────── 有符号 / 无符号判定 ──────────────────────
 *
 * std 语义：is_signed<T> 为真当且仅当 T 是算术类型且 T(-1) < T(0)——因此
 * **浮点类型也判有符号**（is_signed<float> 为真、is_unsigned<float> 为假）。
 * C++98 没有内建的有符号性判定，整型按表逐项给出；char / wchar_t 的有符号性
 * 由实现定义，用常量表达式 ((char)-1 < 0) / ((wchar_t)-1 < 0) 在编译期取当前
 * 实现的事实（与 std 行为一致，不写死平台假设）。
 * bool 是无符号整型（::std::is_unsigned<bool> 为真）。 */
namespace detail
{
template <typename T>
struct is_signed_impl : false_type
{
};

template <>
struct is_signed_impl<signed char> : true_type
{
};

template <>
struct is_signed_impl<short> : true_type
{
};

template <>
struct is_signed_impl<int> : true_type
{
};

template <>
struct is_signed_impl<long> : true_type
{
};

CXX14_DETAIL_LONG_LONG_PUSH
CXX14_EXTENSION template <>
struct is_signed_impl<long long> : true_type
{
};
CXX14_DETAIL_LONG_LONG_POP

template <>
struct is_signed_impl<char> : integral_constant<bool, ((char)-1 < 0)>
{
};

template <>
struct is_signed_impl<wchar_t> : integral_constant<bool, ((wchar_t)-1 < 0)>
{
};
} // namespace detail

template <typename T>
struct is_signed
	: integral_constant<bool, is_floating_point<T>::value
	                || detail::is_signed_impl<
	                       typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_unsigned
	: integral_constant<bool, is_integral<T>::value && !is_signed<T>::value>
{
};

/* ────────────────────── 左值 / 右值引用 ──────────────────────
 *
 * C++98 只有左值引用，因此 is_rvalue_reference 恒 false——这是语言范围的
 * 等价判定（C++98 类型空间里不存在右值引用类型），文档记为“语言范围等价”。 */
template <typename T>
struct is_lvalue_reference : is_reference<T>
{
};

template <typename T>
struct is_rvalue_reference : false_type
{
};

/* ────────────────────────────── 数组变换 ────────────────────────────── */

template <typename T>
struct remove_extent
{
	typedef T type;
};

template <typename T, ::std::size_t N>
struct remove_extent<T[N]>
{
	typedef T type;
};

template <typename T>
struct remove_extent<T[]>
{
	typedef T type;
};

/* remove_all_extents：沿数组维度递归到底。 */
template <typename T>
struct remove_all_extents
{
	typedef T type;
};

template <typename T, ::std::size_t N>
struct remove_all_extents<T[N]>
{
	typedef typename remove_all_extents<T>::type type;
};

template <typename T>
struct remove_all_extents<T[]>
{
	typedef typename remove_all_extents<T>::type type;
};

/* extent<T, Dim>：第 Dim 维的长度；非数组、维度越界、无界数组均为 0。 */
template <typename T, unsigned Dim = 0>
struct extent : integral_constant< ::std::size_t, 0>
{
};

template <typename T, ::std::size_t N, unsigned Dim>
struct extent<T[N], Dim>
	: integral_constant< ::std::size_t,
	                    Dim == 0 ? N : extent<T, Dim - 1>::value>
{
};

/* 无界数组：第 0 维未知，取 0；更高维继续剥一层向内取
   （例如 extent<int[][4], 1> == 4；旧实现一律给 0，是 bug）。 */
template <typename T, unsigned Dim>
struct extent<T[], Dim>
	: integral_constant< ::std::size_t,
	                    Dim == 0 ? 0 : extent<T, Dim - 1>::value>
{
};

/* ────────────────────── rank（数组维数）────────────────────── */
template <typename T>
struct rank : integral_constant< ::std::size_t, 0>
{
};

template <typename T, ::std::size_t N>
struct rank<T[N]> : integral_constant< ::std::size_t, 1 + rank<T>::value>
{
};

template <typename T>
struct rank<T[]> : integral_constant< ::std::size_t, 1 + rank<T>::value>
{
};

/* ────────────────────────────── is_function ────────────────────────────── */

namespace detail
{
/* 主模板：非函数类型一律假。 */
template <typename T>
struct is_function_probe : false_type
{
};

/* 函数类型只能按"签名形态"逐个偏特化匹配（C++98 没有别的标准手段）。
   这里覆盖 0~8 个形参、C 风格纯省略号形态 `R(...)`，以及混合省略号形态
   `R(A1, ..., An, ...)`（C++98 同样可表达）。cv 限定函数类型由
   is_cv_function_probe 覆盖（见文件前部）。
   超出范围的形态（>8 个形参、ref 限定 `R() &`）会落到主模板判假——这是
   C++98 语法表达的覆盖上限，文档记录。 */
template <typename R>
struct is_function_probe<R()> : true_type
{
};

template <typename R, typename A1>
struct is_function_probe<R(A1)> : true_type
{
};

template <typename R, typename A1, typename A2>
struct is_function_probe<R(A1, A2)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3>
struct is_function_probe<R(A1, A2, A3)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_function_probe<R(A1, A2, A3, A4)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5>
struct is_function_probe<R(A1, A2, A3, A4, A5)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6, typename A7>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, A7)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6, typename A7, typename A8>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8)> : true_type
{
};

template <typename R>
struct is_function_probe<R(...)> : true_type
{
};

/* 混合省略号：R(A1, ..., An, ...)，1~8 个具名形参。 */
template <typename R, typename A1>
struct is_function_probe<R(A1, ...)> : true_type
{
};

template <typename R, typename A1, typename A2>
struct is_function_probe<R(A1, A2, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3>
struct is_function_probe<R(A1, A2, A3, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4>
struct is_function_probe<R(A1, A2, A3, A4, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5>
struct is_function_probe<R(A1, A2, A3, A4, A5, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6, typename A7>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, A7, ...)> : true_type
{
};

template <typename R, typename A1, typename A2, typename A3, typename A4,
          typename A5, typename A6, typename A7, typename A8>
struct is_function_probe<R(A1, A2, A3, A4, A5, A6, A7, A8, ...)> : true_type
{
};
} // namespace detail

/* is_function：标准语义含 cv 限定函数类型（0~8 元 + 省略号 + 混合省略号），
   ref 限定形态是 C++11 独占语法，C++98 无法表达（文档记为语言范围差异）。 */
template <typename T>
struct is_function
	: integral_constant<bool, detail::is_function_probe<T>::value
	                || detail::is_cv_function_probe<T>::value>
{
};

/* ────────────────────── 成员指针 / 对象类型 ────────────────────── */

namespace detail
{
template <typename T>
struct is_member_pointer_impl : false_type
{
};

template <typename M, typename C>
struct is_member_pointer_impl<M C::*> : true_type
{
};

template <typename T>
struct is_member_function_pointer_impl : false_type
{
};

/* M C::* 中 M 为函数类型时即成员函数指针；M 为对象类型时即成员对象指针。 */
template <typename M, typename C>
struct is_member_function_pointer_impl<M C::*>
	: integral_constant<bool, is_function<M>::value>
{
};
} // namespace detail

template <typename T>
struct is_member_pointer
	: integral_constant<bool, 
		  detail::is_member_pointer_impl<typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_member_function_pointer
	: integral_constant<bool, detail::is_member_function_pointer_impl<
		  typename remove_cv<T>::type>::value>
{
};

template <typename T>
struct is_member_object_pointer
	: integral_constant<bool, is_member_pointer<T>::value
					&& !is_member_function_pointer<T>::value>
{
};

/* is_object：非函数、非引用、非 void（数组/类/联合/标量都算对象类型）。
   C++98 没有 nullptr_t，无需特别排除。 */
template <typename T>
struct is_object
	: integral_constant<bool, !is_function<T>::value && !is_reference<T>::value
					&& !is_void<T>::value>
{
};

/* ────────────────────── cv 变换（add_*）──────────────────────
 *
 * 函数类型的 cv 限定无意义（标准 add_const 对函数类型返回 T 本身）。直接写
 * `const T` 在 Clang 上会触发 -Wignored-qualifiers（-Werror 下失败），故先按
 * is_function 分派。引用类型加 cv 会被语言忽略（const T& 仍是 T&），无需特判。 */
namespace detail
{
template <typename T, bool = is_function<T>::value>
struct add_const_impl
{
	typedef const T type;
};

template <typename T>
struct add_const_impl<T, true>
{
	typedef T type;
};

template <typename T, bool = is_function<T>::value>
struct add_volatile_impl
{
	typedef volatile T type;
};

template <typename T>
struct add_volatile_impl<T, true>
{
	typedef T type;
};
} // namespace detail

template <typename T>
struct add_const : detail::add_const_impl<T>
{
};

template <typename T>
struct add_volatile : detail::add_volatile_impl<T>
{
};

template <typename T>
struct add_cv
{
	typedef typename add_const<typename add_volatile<T>::type>::type type;
};

/* ────────────────────── make_signed / make_unsigned ──────────────────────
 *
 * 只覆盖整型表：
 *   - 枚举不支持：C++98 无法取得枚举的底层类型（标准靠 __underlying_type
 *     内建，本模块不使用内建 trait），文档记为差异；
 *   - bool 是标准明确排除的类型（make_signed<bool> 无 type）；
 *   - long long 族按扩展类型纳入（guarded pragma + __extension__ 压 -pedantic）；
 *   - wchar_t 映射为 int / unsigned int（与 libstdc++ __make_signed(wchar_t)
     的实测行为一致：x86_64 上 wchar_t 有符号、aarch64 上无符号，std 两端都
     返回 int / unsigned int；按 is_signed<wchar_t> 映射会在 x86_64 上错给
     wchar_t，是 bug）；
 *   - 公开层保留 cv（::std::make_signed<const int>::type 为 const int）。 */
namespace detail
{
template <typename T>
struct make_signed_impl
{
};

template <>
struct make_signed_impl<char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<signed char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<unsigned char>
{
	typedef signed char type;
};

template <>
struct make_signed_impl<short>
{
	typedef short type;
};

template <>
struct make_signed_impl<unsigned short>
{
	typedef short type;
};

template <>
struct make_signed_impl<int>
{
	typedef int type;
};

template <>
struct make_signed_impl<unsigned int>
{
	typedef int type;
};

template <>
struct make_signed_impl<long>
{
	typedef long type;
};

template <>
struct make_signed_impl<unsigned long>
{
	typedef long type;
};

CXX14_DETAIL_LONG_LONG_PUSH
CXX14_EXTENSION template <>
struct make_signed_impl<long long>
{
	typedef long long type;
};

CXX14_EXTENSION template <>
struct make_signed_impl<unsigned long long>
{
	typedef long long type;
};
CXX14_DETAIL_LONG_LONG_POP

/* wchar_t 映射到与自身同宽的带符号类型：有符号实现取自身，无符号实现取 int
   （Linux 上是 32 位，int 同宽）。 */
/* libstdc++ __make_signed(wchar_t) 实测两端（x86_64 / aarch64）均返回 int，
   即使 wchar_t 自身就是有符号类型；__make_unsigned(wchar_t) 返回 unsigned int。
   本实现与之对齐（目标平台 Linux 上 wchar_t 与 int 同宽）。 */
template <>
struct make_signed_impl<wchar_t>
{
	typedef int type;
};

template <typename T>
struct make_unsigned_impl
{
};

template <>
struct make_unsigned_impl<char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<signed char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<unsigned char>
{
	typedef unsigned char type;
};

template <>
struct make_unsigned_impl<short>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<unsigned short>
{
	typedef unsigned short type;
};

template <>
struct make_unsigned_impl<int>
{
	typedef unsigned int type;
};

template <>
struct make_unsigned_impl<unsigned int>
{
	typedef unsigned int type;
};

template <>
struct make_unsigned_impl<long>
{
	typedef unsigned long type;
};

template <>
struct make_unsigned_impl<unsigned long>
{
	typedef unsigned long type;
};

CXX14_DETAIL_LONG_LONG_PUSH
CXX14_EXTENSION template <>
struct make_unsigned_impl<long long>
{
	typedef unsigned long long type;
};

CXX14_EXTENSION template <>
struct make_unsigned_impl<unsigned long long>
{
	typedef unsigned long long type;
};
CXX14_DETAIL_LONG_LONG_POP

template <>
struct make_unsigned_impl<wchar_t>
{
	typedef unsigned int type;
};
} // namespace detail

template <typename T>
struct make_signed
{
	typedef typename detail::make_signed_impl<T>::type type;
};

/* cv 形态：在基础类型结果上原样恢复 cv（标准语义）。 */
template <typename T>
struct make_signed<const T>
{
	typedef typename make_signed<T>::type const type;
};

template <typename T>
struct make_signed<volatile T>
{
	typedef typename make_signed<T>::type volatile type;
};

template <typename T>
struct make_signed<const volatile T>
{
	typedef typename make_signed<T>::type const volatile type;
};

template <typename T>
struct make_unsigned
{
	typedef typename detail::make_unsigned_impl<T>::type type;
};

template <typename T>
struct make_unsigned<const T>
{
	typedef typename make_unsigned<T>::type const type;
};

template <typename T>
struct make_unsigned<volatile T>
{
	typedef typename make_unsigned<T>::type volatile type;
};

template <typename T>
struct make_unsigned<const volatile T>
{
	typedef typename make_unsigned<T>::type const volatile type;
};

/* ────────────────────── decay ──────────────────────
 *
 * 规则（[meta.trans.other]）：
 *   1) 先 remove_reference；
 *   2) 数组类型 → 去掉最外层维度后加指针（int[3] -> int*，
 *      int[3][4] -> int(*)[4]，const int[3] -> const int*）；
 *   3) 函数类型 → 函数指针；
 *   4) 其它 → remove_cv。 */
namespace detail
{
/* decay 分派：数组 -> 元素指针；函数 -> 加指针（cv 限定函数类型返回自身，
   由 add_pointer 分派）；其它 -> 去 cv。
   注意不能用 conditional 一次性写出三个分支——conditional 的类型实参不是
   惰性的，对 cv 限定函数类型会构造非法的"指向 cv 函数的指针"而硬错误。 */
template <typename T, bool = is_array<typename remove_reference<T>::type>::value,
          bool = is_function<typename remove_reference<T>::type>::value>
struct decay_impl
{
	typedef typename remove_cv<typename remove_reference<T>::type>::type type;
};

template <typename T>
struct decay_impl<T, true, false>
{
	typedef typename remove_extent<typename remove_reference<T>::type>::type
		*type;
};

template <typename T>
struct decay_impl<T, false, true>
{
	typedef typename add_pointer<typename remove_reference<T>::type>::type type;
};
} // namespace detail

template <typename T>
struct decay : detail::decay_impl<T>
{
};

/* ────────────────────────────── declval ────────────────────────────── */

namespace detail
{
/* declval 的返回形态：
   - 普通类型 T -> T &（C++98 没有右值引用，统一给左值引用，**这是近似**）；
   - 引用类型 T -> 剥引用后再加 &（`declval<const T &>()` 这种调用点形态很常见，
     直接 `T &` 会形成"引用的引用"硬错误）；
   - void 及其 cv 形态 -> void（`void &` 非法，标准里 declval<void>() 也是 void）。 */
template <typename T>
struct declval_result
{
	typedef typename remove_reference<T>::type &type;
};

template <>
struct declval_result<void>
{
	typedef void type;
};

template <>
struct declval_result<const void>
{
	typedef void type;
};

template <>
struct declval_result<volatile void>
{
	typedef void type;
};

template <>
struct declval_result<const volatile void>
{
	typedef void type;
};
} // namespace detail

/* 只声明不定义：declval 只能在 sizeof / 模板实参等**未求值**场景使用。
   C++98 里 `declval<T>()` 给的是左值引用，因此 is_convertible 对"目标是引用"
   的判定与 C++11 的 ::std::declval 存在差异（见 is_convertible 注释）。 */
template <typename T>
typename detail::declval_result<T>::type declval();

/* ────────────────────── common_type（B 项：1~8 元定长）──────────────────────
 *
 * C++14 的 common_type 是变参模板；C++98 用「哨兵 + 定长偏特化」模拟 1~8 元
 * （与 docs/cxx14兼容说明.md §5.4「变参接口统一 0~8 元」一致；超过 8 元 →
 * 编译失败 = 诚实失败；0 元形态只用于 SFINAE，C++98 无法表达，文档记边界）。
 *
 * 2 元语义与 std 一致：对 decay 后的两个类型求条件表达式
 *     false ? declval<A>() : declval<B>()
 * 的公共类型；两边都是 void 时结果为 void（[meta.trans.other]）。
 * C++98 没有 decltype，这里用 __typeof__（GNU/Clang 编译器设施，非标准
 * C++98 手段；三端实测零告警）。
 *
 * 边界（B 类）：
 *   - 无公共类型时，std 的 common_type 没有 type 成员（可用于 SFINAE），
 *     本实现在实例化 ::type 时是硬错误；
 *   - 元数上限 8；0 元形态不可表达（common_type<> 落到未定义的主模板）。
 */
namespace detail
{
/* 哨兵类型：表示尾随实参未使用。用户不应显式使用。 */
struct none
{
};

template <typename A, typename B, bool = is_void<A>::value && is_void<B>::value>
struct common_type2_impl
{
	// 与 std 定义一致：条件表达式结果再 decay。C++98 的 declval<A>() 返回
	// A&（左值），条件表达式因此是左值——MSVC 的 CXX14_TYPEOF=decltype 会给出
	// 「T&」（如 int*&），而 GNU __typeof__ 给出 T；统一 decay 后两端一致，
	// 否则 common_type<int*,int*>::type 在 MSVC 上是 int*&，unique_ptr 的
	// std::less<common_type<...>> 比较会因参数类型不匹配而编译失败。
	typedef typename decay<CXX14_TYPEOF(false ? declval<A>() : declval<B>())>::type type;
};

/* 两边（decay 后）都是 void：结果是 void。 */
template <typename A, typename B>
struct common_type2_impl<A, B, true>
{
	typedef void type;
};

template <typename A, typename B>
struct common_type2
	: common_type2_impl<typename decay<A>::type, typename decay<B>::type>
{
};
} // namespace detail

template <typename T1 = detail::none, typename T2 = detail::none,
          typename T3 = detail::none, typename T4 = detail::none,
          typename T5 = detail::none, typename T6 = detail::none,
          typename T7 = detail::none, typename T8 = detail::none>
struct common_type
	: detail::common_type2<
		  typename common_type<T1, T2, T3, T4, T5, T6, T7>::type, T8>
{
};

/* 1~7 元：左结合递归（1 元 = decay<T1>）。 */
template <typename T1>
struct common_type<T1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: decay<T1>
{
};

template <typename T1, typename T2>
struct common_type<T1, T2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<T1, T2>
{
};

template <typename T1, typename T2, typename T3>
struct common_type<T1, T2, T3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2>::type, T3>
{
};

template <typename T1, typename T2, typename T3, typename T4>
struct common_type<T1, T2, T3, T4, detail::none, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3>::type, T4>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5>
struct common_type<T1, T2, T3, T4, T5, detail::none, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4>::type, T5>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6>
struct common_type<T1, T2, T3, T4, T5, T6, detail::none, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4, T5>::type, T6>
{
};

template <typename T1, typename T2, typename T3, typename T4, typename T5, typename T6, typename T7>
struct common_type<T1, T2, T3, T4, T5, T6, T7, detail::none>
	: detail::common_type2<typename common_type<T1, T2, T3, T4, T5, T6>::type, T7>
{
};

/* 0 元形态不可表达（std 仅供 SFINAE）：common_type<> 落到全哨兵特化，
   只声明不定义（诚实失败）。 */
template <>
struct common_type<detail::none, detail::none, detail::none, detail::none,
                   detail::none, detail::none, detail::none, detail::none>;

/* ────────────────────────────── is_convertible ────────────────────────────── */

namespace detail
{
/* 尺寸探针：To 形参可接受 declval<From>() 时返回 char（尺寸 1），
   否则落到省略号版本（尺寸 2）。这就是 C++98 下判断"是否能隐式转换"的
   标准技巧，不依赖任何内建 trait。 */
template <typename From, typename To>
struct is_convertible_probe
{
	static char test(To);
	static char (&test(...))[2];

	static const bool value = sizeof(test(declval<From>())) == 1;
};

/* 按"源/目标是否为（可 cv）void"分派：
   0 = 普通情形，走探针；
   1 = 源为 void、目标非 void：不存在从 void 表达式到非 void 的转换，假；
   2 = 目标为 void、源非 void：没有"转换为 void"的隐式转换，假；
   3 = 两边都是 void（可带 cv）：真（std::is_convertible<void, void> 为真）。

   不能省掉 void 的直接原因：`char test(void)` / `char test(To)`（To 为 void）
   这种形参表达式本身就是硬错误，探针无法成形。 */
template <typename From, typename To,
          int = (is_void<From>::value ? 1 : 0) + (is_void<To>::value ? 2 : 0)>
struct is_convertible_impl;

template <typename From, typename To>
struct is_convertible_impl<From, To, 0>
	: integral_constant<bool, !is_function<To>::value && !is_array<To>::value
	                && is_convertible_probe<From, To>::value>
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 1> : false_type
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 2> : false_type
{
};

template <typename From, typename To>
struct is_convertible_impl<From, To, 3> : true_type
{
};
} // namespace detail

/* is_convertible<From, To>：From 能否隐式转换为 To。
 *
 * 实现：尺寸探针 + declval。判定的是"以 To 形参调用 test 是否可行"，
 * 因而覆盖隐式转换序列（算术转换、派生到基类指针、用户定义转换、数组/函数
 * 到指针退化）。
 *
 * 已知局限（C++98 固有，无法用标准手段完全对齐 std::is_convertible）：
 *   - declval 返回左值引用：判断"目标为引用"时比 C++11 宽松，例如
 *     is_convertible<int, int &> 判真（C++11 std 判假）；
 *   - 目标为函数/数组类型时按标准一律判假（否则形参调整会把
 *     `int (*)()` -> `int ()` 这类错误判真），已显式屏蔽；
 *   - 访问检查不参与 SFINAE：To 的拷贝构造私有 / 有歧义转换时是**硬错误**，
 *     不是 false；To 必须完整类型（按值传参需要完整类型）；
 *   - 目标为不可引用函数的 cv 形态不在 C++98 表达范围内。 */
template <typename From, typename To>
struct is_convertible : integral_constant<bool, detail::is_convertible_impl<From, To>::value>
{
};

/* ────────────────────── is_class / is_union（A 项：类别判定）──────────────────────
 *
 * 语义：std::is_class（**排除 union**）/ std::is_union（只判联合）。
 *
 * 精度分档：
 *   - 有经典集内建（GCC 4.4+ / Clang，CXX14_HAS_TT_CLASSIC）：用 __is_class /
 *     __is_union，**精确**（含 cv 剥离、完整/不完整类类型、union 区分）；
 *   - 无内建的编译器：is_class 回退成员数据指针探针（`int U::*` 对类与联合都
 *     合法），is_union **恒 false 近似**（C++98 标准手段无法区分类与联合）——
 *     即无内建时 `is_class<union>` 可能误判真、`is_union<union>` 误判假，
 *     回退前端不可用时文档记录为已知近似（P4：不假装精确）。
 */
namespace detail
{
#if defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct is_class_impl : integral_constant<bool, __is_class(T)>
{
};

template <typename T>
struct is_union_impl : integral_constant<bool, __is_union(T)>
{
};
#else
/* 成员数据指针重载技巧：
   - 若 U 是类（或联合）类型，`int U::*` 是合法类型，第一个重载可行，
     返回 char（尺寸 1）；
   - 否则 `int U::*` 在模板实参替换阶段失败（SFINAE），落到省略号重载，
     返回 char(&)[2]（尺寸 2）。 */
template <typename U>
char is_class_probe(int U::*);

template <typename U>
char (&is_class_probe(...))[2];

template <typename T>
struct is_class_impl : integral_constant<bool, sizeof(is_class_probe<T>(0)) == 1>
{
};

/* 无 __is_union 内建：恒 false（近似，误判风险见上）。 */
template <typename T>
struct is_union_impl : false_type
{
};
#endif
} // namespace detail

/* 先剥 cv：标准 ::std::is_class<const C> / is_union<const U> 与去 cv 同值。 */
template <typename T>
struct is_class : detail::is_class_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_union : detail::is_union_impl<typename remove_cv<T>::type>
{
};

/* ────────────────────── is_enum / is_scalar / is_compound ──────────────────────
 *
 * is_enum 精度分档：
 *   - 有 __is_enum 内建（CXX14_HAS_TT_CLASSIC，GCC 4.4+/Clang）：精确判定；
 *   - 无内建：C++98 **排除法近似**——在 C++98 类型空间里去掉 void、算术、指针、
 *     引用、数组、函数、成员指针、类/联合之后，剩下的只可能是枚举（实现私有的
 *     扩展类型可能被误判为枚举）；回退路径里 is_class 探针对 union 判真，故
 *     union 不会被误判成枚举。 */
namespace detail
{
#if defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct is_enum_impl : integral_constant<bool, __is_enum(T)>
{
};
#else
template <typename T>
struct is_enum_impl
	: integral_constant<bool, !is_void<T>::value && !is_arithmetic<T>::value
					&& !is_pointer<T>::value && !is_reference<T>::value
					&& !is_array<T>::value && !is_function<T>::value
					&& !is_member_pointer<T>::value && !is_class<T>::value>
{
};
#endif
} // namespace detail

template <typename T>
struct is_enum : detail::is_enum_impl<typename remove_cv<T>::type>
{
};

/* is_scalar：算术、枚举、指针、成员指针（C++98 无 nullptr_t）。 */
template <typename T>
struct is_scalar
	: integral_constant<bool, is_arithmetic<T>::value || is_enum<T>::value
					|| is_pointer<T>::value || is_member_pointer<T>::value>
{
};

/* is_compound：非基本类型且非 void（::std::is_compound<void> 为假）。 */
template <typename T>
struct is_compound
	: integral_constant<bool, !is_fundamental<T>::value && !is_void<T>::value>
{
};

/* ────────────────────────────── is_base_of ────────────────────────────── */

namespace detail
{
/* 尺寸探针：`test(B *)` 接受 `(D *)0` 说明 D* 能隐式转换为 B*，即 B 是 D 的
   基类（含 B == D 的退化情形）。否则落到省略号版本。
   先用 is_class 把非类类型挡掉：否则 is_base_of<int, int> 会因为
   `(int *)0` 精确匹配 `test(int *)` 而误判为真。 */
template <typename B, typename D,
          bool = is_class<B>::value && is_class<D>::value>
struct is_base_of_probe : false_type
{
};

template <typename B, typename D>
struct is_base_of_probe<B, D, true>
{
	static char test(B *);
	static char (&test(...))[2];

	static const bool value = sizeof(test(static_cast<D *>(0))) == 1;
};

/* 标准 is_base_of 忽略 cv：`is_base_of<const B, const D>` 与 <B, D> 同值。
   先剥 cv 再进探针，否则 `const D *` 无法转换为 `B *` 会误判为假。 */
template <typename B, typename D>
struct is_base_of_impl
	: is_base_of_probe<typename remove_cv<B>::type,
	                   typename remove_cv<D>::type>
{
};
} // namespace detail

/* is_base_of<B, D>：B 是否为 D 的基类（B == D 时为真，cv 限定忽略）。
 *
 * 强制要求 D 是**完整类型**：`D *` 到 `B *` 的基类转换必须在 D 完整时才能
 * 完成，因此对不完整 D 使用本 trait 是硬错误。
 *
 * 已知局限（标准 C++98 手段无法规避）：
 *   - 私有/保护/歧义基类：访问与歧义检查不参与 SFINAE，直接硬错误；
 *   - 不完整类型：B 可以是不完整指针目标，D 必须完整；
 *   - 非类类型一律判假（用 is_class 前置过滤，避免退化情形误真）；
 *   - B == D 且两者为非类类型时按标准判假（如 is_base_of<int, int>）。 */
template <typename B, typename D>
struct is_base_of : integral_constant<bool, detail::is_base_of_impl<B, D>::value>
{
};

/* ────────────────────── is_empty（A 项：属性判定）──────────────────────
 *
 * 精度分档：
 *   - 有 __is_empty 内建（CXX14_HAS_TT_CLASSIC）：精确判定（空类、空基类派生类、
 *     cv 剥离；union 按标准判假）；
 *   - 无内建：回退「是类类型且 sizeof(T) == 1」的**近似**——只有 char 成员的类
 *     也会判真（假阳性），文档化（P4：不隐藏误判风险）。
 */
namespace detail
{
#if defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct is_empty_impl : integral_constant<bool, __is_empty(T)>
{
};
#else
template <typename T, bool = is_class<T>::value>
struct is_empty_impl : false_type
{
};

template <typename T>
struct is_empty_impl<T, true> : integral_constant<bool, sizeof(T) == 1>
{
};
#endif
} // namespace detail

template <typename T>
struct is_empty : detail::is_empty_impl<typename remove_cv<T>::type>
{
};

/* ──────── is_polymorphic / is_abstract / has_virtual_destructor（B 项）────────
 *
 * 语义：类是否多态（含虚函数）/ 是否抽象类 / 是否有虚析构函数。
 *
 * 精度分档：
 *   - 三者都需要内建（__is_polymorphic / __is_abstract /
 *     __has_virtual_destructor），GCC 4.4+ 与 Clang 均提供
 *     （CXX14_HAS_TT_CLASSIC）→ **精确**；
 *   - 无内建的编译器：**恒 false 近似**（假阴性——多态/抽象/虚析构类会被判
 *     false；不会返回误导性 true）。C++98 标准模板技巧无法探测虚函数表。
 *   - 要求 T 为**完整类型**（标准要求；不完整类是硬错误），cv 先剥离。
 */
namespace detail
{
#if defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct is_polymorphic_impl : integral_constant<bool, __is_polymorphic(T)>
{
};

template <typename T>
struct is_abstract_impl : integral_constant<bool, __is_abstract(T)>
{
};

template <typename T>
struct has_virtual_destructor_impl : integral_constant<bool, __has_virtual_destructor(T)>
{
};
#else
template <typename T>
struct is_polymorphic_impl : false_type
{
};

template <typename T>
struct is_abstract_impl : false_type
{
};

template <typename T>
struct has_virtual_destructor_impl : false_type
{
};
#endif
} // namespace detail

template <typename T>
struct is_polymorphic : detail::is_polymorphic_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct is_abstract : detail::is_abstract_impl<typename remove_cv<T>::type>
{
};

template <typename T>
struct has_virtual_destructor
	: detail::has_virtual_destructor_impl<typename remove_cv<T>::type>
{
};

/* ═══════════════════════════════════════════════════════════════════════════
 * B 类：构造 / 赋值 / 析构可用性、trivial / nothrow 家族、underlying_type
 *
 * 规范依据：docs/cxx14模拟-01-类型萃取.md §2——「B 有边界」= 必须提供同名接口，
 * 但依赖编译器内建；无内建时只能近似且可能误判，边界逐项写在各 trait 注释里
 * （不隐藏）。**B 不是 A 的“精确等价物”**。
 *
 * 精度分档（CXX14_HAS_TT_* 见文件前部探测）：
 *   - CXX14_HAS_TT_CONSTRUCTIBLE / _TRIVIALLY_CONSTRUCTIBLE / _ASSIGNABLE /
 *     _TRIVIALLY_ASSIGNABLE：__is_constructible 等（GCC 5+、Clang）→ 精确；
 *   - GCC 4.4–4.9 没有这些内建、也没有表达式 SFINAE：按保守子集近似，误差
 *     方向以「假阴性」为主——宁可不判定，也不返回误导性 true；
 *   - CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE：__is_nothrow_constructible /
 *     __is_nothrow_assignable（Clang、GCC 11+）；否则用经典 __has_nothrow_*
 *     覆盖默认/拷贝构造成员（0/1 元），泛化形态近似；
 *     **语义边界（实测）**：现代内建在 `-std=c++98` 模式下按 **C++98 异常规格**
 *     判定——隐式默认构造/析构没有 `throw()` 规格，故 `is_nothrow_default_
 *     constructible<V>`（V 有虚析构、仅隐式构造）——现代内建判 false；而经典
 *     `__has_nothrow_constructor` 判 true（更接近 C++14 的“隐式构造默认
 *     noexcept”语义）。两种结果都属 B 类近似，测试按 CXX14_HAS_TT_* 分档断言；
 *     用户若需 C++14 语义的 nothrow 判定，应显式写 `throw()` 规格或改用
 *     move 模块的 move_traits 定制点。
 *   - CXX14_HAS_TT_DESTRUCTIBLE / _NOTHROW_DESTRUCTIBLE / _TRIVIALLY_DESTRUCTIBLE：
 *     __is_destructible 族（Clang）；GCC 无该组内建，析构族退化为保守近似
 *     （非 void/函数即真；类类型仅平凡析构判真——非平凡但可析构的类会误判
 *     false）。
 *
 * C++98 的「移动即拷贝」约定：C++98 没有右值引用/移动构造，任何“移动”操作都
 * 退化为拷贝（docs/cxx14兼容说明.md §4.5）。因此本组全部 *_move_* trait 定义为
 * 对应 *_copy_* trait 的同值（类型层面不存在“移动构造”），逐项注释注明。
 * ═══════════════════════════════════════════════════════════════════════════ */

namespace detail
{
/* ── 公共小工具 ── */

/* 可形成引用的类型：void 与函数类型（含 cv 限定函数类型）不可引用。 */
template <typename T>
struct is_referenceable
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value>
{
};

/* copy_arg<T>：std::is_copy_constructible 里的 `const T&`。
   C++98 没有引用折叠，T 本身是引用时不能拼 `const T&`（引用的引用非法），
   按 C++11 折叠规则取 T 本身（const 对引用无意义）。 */
template <typename T, bool = is_reference<T>::value>
struct copy_arg
{
	typedef const T &type;
};

template <typename T>
struct copy_arg<T, true>
{
	typedef T type;
};

/* copy_arg_safe<T>：对不可引用类型（void/函数）给出 void 占位，供模式匹配用。 */
template <typename T, bool = is_referenceable<T>::value>
struct copy_arg_safe
{
	typedef void type;
};

template <typename T>
struct copy_arg_safe<T, true>
{
	typedef typename copy_arg<T>::type type;
};

/* lref_arg<T>：is_assignable 左操作数的 `T&`，引用 T 时按折叠规则取 T 本身。 */
template <typename T, bool = is_reference<T>::value>
struct lref_arg
{
	typedef T &type;
};

template <typename T>
struct lref_arg<T, true>
{
	typedef T type;
};

/* ── 近似原语（无对应内建时使用；误差方向以假阴性为主）── */

#if !defined(CXX14_HAS_TT_CONSTRUCTIBLE)
/* 可默认构造（无 __is_constructible 时）：
   标量/枚举/指针/成员指针 → 真；类/联合 → POD 或平凡默认构造；其余 → 假。
   假阴性：用户提供普通（非平凡）默认构造的非 POD 类、带虚函数的类、数组。 */
template <typename T, bool = is_class<T>::value || is_union<T>::value>
struct default_constructible_approx : integral_constant<bool, is_scalar<T>::value>
{
};

template <typename T>
struct default_constructible_approx<T, true>
#if defined(CXX14_HAS_TT_CLASSIC)
	: integral_constant<bool, __is_pod(T) || __has_trivial_constructor(T)>
#else
	: false_type
#endif
{
};

/* 可由 1 个实参构造（无 __is_constructible 时）：is_convertible 近似。
   假阴性：explicit 构造函数（转换不允许而直接初始化允许）。 */
template <typename T, typename A1>
struct constructible1_approx
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && is_convertible<A1, T>::value>
{
};
#endif /* !CXX14_HAS_TT_CONSTRUCTIBLE */

/* 平凡默认构造（trivial default ctor）。 */
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
template <typename T>
struct trivial_default_ctor_impl : integral_constant<bool, __is_trivially_constructible(T)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct trivial_default_ctor_impl : integral_constant<bool, __has_trivial_constructor(T)>
{
};
#else
template <typename T>
struct trivial_default_ctor_impl : false_type
{
};
#endif

/* 平凡拷贝构造。 */
template <typename T, bool = is_referenceable<T>::value>
struct trivial_copy_ctor_impl : false_type
{
};

#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
template <typename T>
struct trivial_copy_ctor_impl<T, true>
	: integral_constant<bool, __is_trivially_constructible(
		  T, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct trivial_copy_ctor_impl<T, true> : integral_constant<bool, __has_trivial_copy(T)>
{
};
#endif

/* 平凡拷贝赋值。 */
template <typename T, bool = is_referenceable<T>::value>
struct trivial_copy_assign_impl : false_type
{
};

#if defined(CXX14_HAS_TT_TRIVIALLY_ASSIGNABLE)
template <typename T>
struct trivial_copy_assign_impl<T, true>
	: integral_constant<bool, __is_trivially_assignable(
		  typename lref_arg<T>::type, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct trivial_copy_assign_impl<T, true>
	: integral_constant<bool, __has_trivial_assign(T)>
{
};
#endif

/* 平凡析构。 */
#if defined(CXX14_HAS_TT_TRIVIALLY_DESTRUCTIBLE)
template <typename T>
struct trivial_dtor_impl : integral_constant<bool, __is_trivially_destructible(T)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct trivial_dtor_impl : integral_constant<bool, __has_trivial_destructor(T)>
{
};
#else
template <typename T>
struct trivial_dtor_impl : false_type
{
};
#endif

/* 不抛默认构造。 */
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
template <typename T>
struct nothrow_default_ctor_impl : integral_constant<bool, __is_nothrow_constructible(T)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct nothrow_default_ctor_impl
	: integral_constant<bool, __has_nothrow_constructor(T)>
{
};
#else
template <typename T>
struct nothrow_default_ctor_impl : false_type
{
};
#endif

/* 不抛拷贝构造。 */
template <typename T, bool = is_referenceable<T>::value>
struct nothrow_copy_ctor_impl : false_type
{
};

#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
template <typename T>
struct nothrow_copy_ctor_impl<T, true>
	: integral_constant<bool, __is_nothrow_constructible(
		  T, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct nothrow_copy_ctor_impl<T, true> : integral_constant<bool, __has_nothrow_copy(T)>
{
};
#endif

/* 不抛拷贝赋值。 */
template <typename T, bool = is_referenceable<T>::value>
struct nothrow_copy_assign_impl : false_type
{
};

#if defined(CXX14_HAS_TT_NOTHROW_ASSIGNABLE)
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: integral_constant<bool, __is_nothrow_assignable(
		  typename lref_arg<T>::type, typename copy_arg<T>::type)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct nothrow_copy_assign_impl<T, true>
	: integral_constant<bool, __has_nothrow_assign(T)>
{
};
#endif

/* 不抛析构（近似：非类类型恒真；类类型仅平凡析构判真——GCC 无
   __has_nothrow_destructor，非平凡但 noexcept 的析构会误判 false）。 */
#if defined(CXX14_HAS_TT_NOTHROW_DESTRUCTIBLE)
template <typename T>
struct nothrow_dtor_impl : integral_constant<bool, __is_nothrow_destructible(T)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct nothrow_dtor_impl
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && (!(is_class<T>::value || is_union<T>::value)
	                    || __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct nothrow_dtor_impl
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && !(is_class<T>::value || is_union<T>::value)>
{
};
#endif

/* 可析构（保守近似：非类类型恒真；类类型仅平凡析构判真——protected/private
   析构不会误判 true，但非平凡公共析构类会误判 false）。 */
#if defined(CXX14_HAS_TT_DESTRUCTIBLE)
template <typename T>
struct destructible_impl : integral_constant<bool, __is_destructible(T)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
template <typename T>
struct destructible_impl
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && (!(is_class<T>::value || is_union<T>::value)
	                    || __has_trivial_destructor(T))>
{
};
#else
template <typename T>
struct destructible_impl
	: integral_constant<bool, !is_void<T>::value && !is_function<T>::value
	                && !(is_class<T>::value || is_union<T>::value)>
{
};
#endif

#if !defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
/* 1 元平凡构造的近似（无内建时）：只认拷贝形态 `const T&`/`T&`。 */
template <typename T, typename A1>
struct trivial_construct1_approx
	: integral_constant<bool, is_same<A1, typename copy_arg_safe<T>::type>::value
	                && trivial_copy_ctor_impl<T>::value>
{
};
#endif /* !CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE */

#if !defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
/* 1 元不抛构造的近似（无内建时）：只认拷贝形态 `const T&`/`T&`。 */
template <typename T, typename A1>
struct nothrow_construct1_approx
	: integral_constant<bool, is_same<A1, typename copy_arg_safe<T>::type>::value
	                && nothrow_copy_ctor_impl<T>::value>
{
};
#endif /* !CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE */

/* 可赋值（无 __is_assignable 时）：左操作数必须是左值引用、referent 非 const、
   且右操作数能隐式转换为 referent（赋值经隐式转换近似）。
   假阴性：类类型自定义 operator= 可接受不可转换类型的场景；
   硬错误边界：private 赋值运算符（继承 is_convertible 的访问检查边界）。 */
#if defined(CXX14_HAS_TT_ASSIGNABLE)
template <typename T, typename U>
struct assign_impl : integral_constant<bool, __is_assignable(T, U)>
{
};
#else
template <typename T, typename U, bool = is_reference<T>::value>
struct assign_impl : false_type
{
};

template <typename T, typename U>
struct assign_impl<T, U, true>
	: integral_constant<bool, 
		  !is_const<typename remove_reference<T>::type>::value
		  && is_convertible<U, typename remove_reference<T>::type>::value>
{
};
#endif

/* 平凡赋值 / 不抛赋值（无内建时恒 false：保守假阴性，不返回误导性 true）。 */
#if defined(CXX14_HAS_TT_TRIVIALLY_ASSIGNABLE)
template <typename T, typename U>
struct trivial_assign_impl : integral_constant<bool, __is_trivially_assignable(T, U)>
{
};
#else
template <typename T, typename U>
struct trivial_assign_impl : false_type
{
};
#endif

#if defined(CXX14_HAS_TT_NOTHROW_ASSIGNABLE)
template <typename T, typename U>
struct nothrow_assign_impl : integral_constant<bool, __is_nothrow_assignable(T, U)>
{
};
#else
template <typename T, typename U>
struct nothrow_assign_impl : false_type
{
};
#endif

/* ── trivial / 标准布局（无内建时保守近似）── */

#if defined(CXX14_HAS_TT_TRIVIAL)
template <typename T>
struct trivial_impl : integral_constant<bool, __is_trivial(T)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
/* 近似：POD ⇒ trivial（充分不必要；非 POD 的 trivial 类会误判 false）。 */
template <typename T>
struct trivial_impl : integral_constant<bool, __is_pod(T)>
{
};
#else
template <typename T>
struct trivial_impl : false_type
{
};
#endif

#if defined(CXX14_HAS_TT_TRIVIALLY_COPYABLE)
template <typename T>
struct trivially_copyable_impl : integral_constant<bool, __is_trivially_copyable(T)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
/* 近似：平凡拷贝构造 + 平凡拷贝赋值 + 平凡析构（C++98 无移动操作）。
   对 C++11 的“trivially copyable 但默认构造非平凡”类会误判 false。 */
template <typename T>
struct trivially_copyable_impl
	: integral_constant<bool, __has_trivial_copy(T) && __has_trivial_assign(T)
	                && __has_trivial_destructor(T)>
{
};
#else
template <typename T>
struct trivially_copyable_impl : false_type
{
};
#endif

#if defined(CXX14_HAS_TT_STANDARD_LAYOUT)
template <typename T>
struct standard_layout_impl : integral_constant<bool, __is_standard_layout(T)>
{
};
#elif defined(CXX14_HAS_TT_CLASSIC)
/* 近似：POD ⇒ standard-layout（充分不必要；非 POD 的 standard-layout 类会
   误判 false，例如用户提供了构造函数的普通布局类）。 */
template <typename T>
struct standard_layout_impl : integral_constant<bool, __is_pod(T)>
{
};
#else
template <typename T>
struct standard_layout_impl : false_type
{
};
#endif

/* ── 0~8 元定长分派原语 ── */

template <typename T>
struct construct_impl_0
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T)>
#else
	: default_constructible_approx<T>
#endif
{
};

template <typename T, typename A1>
struct construct_impl_1
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1)>
#else
	: constructible1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct construct_impl_2
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct construct_impl_3
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct construct_impl_4
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct construct_impl_5
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct construct_impl_6
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct construct_impl_7
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct construct_impl_8
#if defined(CXX14_HAS_TT_CONSTRUCTIBLE)
	: integral_constant<bool, __is_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T>
struct trivial_construct_impl_0
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T)>
#else
	: trivial_default_ctor_impl<T>
#endif
{
};

template <typename T, typename A1>
struct trivial_construct_impl_1
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1)>
#else
	: trivial_construct1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct trivial_construct_impl_2
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct trivial_construct_impl_3
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct trivial_construct_impl_4
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct trivial_construct_impl_5
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct trivial_construct_impl_6
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct trivial_construct_impl_7
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct trivial_construct_impl_8
#if defined(CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE)
	: integral_constant<bool, __is_trivially_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

template <typename T>
struct nothrow_construct_impl_0
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T)>
#else
	: nothrow_default_ctor_impl<T>
#endif
{
};

template <typename T, typename A1>
struct nothrow_construct_impl_1
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1)>
#else
	: nothrow_construct1_approx<T, A1>
#endif
{
};

template <typename T, typename A1, typename A2>
struct nothrow_construct_impl_2
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3>
struct nothrow_construct_impl_3
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct nothrow_construct_impl_4
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct nothrow_construct_impl_5
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct nothrow_construct_impl_6
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct nothrow_construct_impl_7
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6, A7)>
#else
	: false_type
#endif
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
struct nothrow_construct_impl_8
#if defined(CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE)
	: integral_constant<bool, __is_nothrow_constructible(T, A1, A2, A3, A4, A5, A6, A7, A8)>
#else
	: false_type
#endif
{
};

/* 拷贝构造 / 拷贝赋值（复用 1 元分派原语；引用折叠见 copy_arg/lref_arg）。 */
template <typename T, bool = is_referenceable<T>::value>
struct copy_construct_impl : false_type
{
};

template <typename T>
struct copy_construct_impl<T, true>
	: construct_impl_1<T, typename copy_arg<T>::type>
{
};

template <typename T, bool = is_referenceable<T>::value>
struct copy_assign_impl : false_type
{
};

template <typename T>
struct copy_assign_impl<T, true>
	: assign_impl<typename lref_arg<T>::type, typename copy_arg<T>::type>
{
};

} // namespace detail

/* ────────────────────── 构造 / 赋值 / 析构可用性公开名 ────────────────────── */

template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_constructible
	: detail::construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>
{
};


template <typename T>
struct is_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_0<T>
{
};

template <typename T, typename A1>
struct is_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_1<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct is_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_2<T, A1, A2>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_3<T, A1, A2, A3>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: detail::construct_impl_4<T, A1, A2, A3, A4>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: detail::construct_impl_5<T, A1, A2, A3, A4, A5>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: detail::construct_impl_6<T, A1, A2, A3, A4, A5, A6>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: detail::construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>
{
};


/* is_default_constructible（B）：std 定义为 is_constructible<T>。
   精度同 is_constructible：有内建精确；无内建时假阴性见
   default_constructible_approx。 */
template <typename T>
struct is_default_constructible : is_constructible<T>
{
};

/* is_copy_constructible（B）：非可引用类型（void/函数）恒假；
   其余为 is_constructible<T, const T&>（引用 T 按折叠取 T 本身）。
   有 __is_constructible 时精确；无内建时为 is_convertible 近似（显式拷贝
   构造函数会假阴性；private 拷贝构造是硬错误——继承 is_convertible 的边界）。 */
template <typename T>
struct is_copy_constructible : detail::copy_construct_impl<T>
{
};

/* is_move_constructible（B，**C++98 的“移动即拷贝”约定**）：C++98 没有移动
   构造，移动操作退化为拷贝，故与 is_copy_constructible 同值（文档化差异）。 */
template <typename T>
struct is_move_constructible : is_copy_constructible<T>
{
};

/* is_assignable<T, U>（B）：T 为左操作数类型（std 语义，通常写引用形态）。
   有 __is_assignable 时精确；无内建时近似为“T 是左值引用 + referent 非 const +
   U 可隐式转换为 referent”（假阴性：类类型自定义赋值运算符）。 */
template <typename T, typename U>
struct is_assignable : detail::assign_impl<T, U>
{
};

/* is_copy_assignable（B）：等价 is_assignable<T&, const T&>（引用折叠）。
   无内建时近似，见 assign_impl。 */
template <typename T>
struct is_copy_assignable : detail::copy_assign_impl<T>
{
};

/* is_move_assignable（B，移动即拷贝）：与 is_copy_assignable 同值。 */
template <typename T>
struct is_move_assignable : is_copy_assignable<T>
{
};

/* is_destructible（B）：void/函数类型恒假，引用/数组/标量为真；类类型有内建
   （Clang）时精确，GCC 无该内建时保守近似（仅平凡析构判真，非平凡公共析构类
   会误判 false——假阴性，文档化）。 */
template <typename T>
struct is_destructible : detail::destructible_impl<T>
{
};

/* ── trivially 族（B）── */

/* is_trivially_constructible<T, A...>（0~8 元）：有
   __is_trivially_constructible 时精确；无内建时只认 0 元（平凡默认构造）与
   1 元拷贝形态（`const T&`/`T&`），其余恒假（保守假阴性）。 */
template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_trivially_constructible
	: detail::trivial_construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>
{
};


template <typename T>
struct is_trivially_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_0<T>
{
};

template <typename T, typename A1>
struct is_trivially_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_1<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct is_trivially_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_2<T, A1, A2>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_trivially_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_3<T, A1, A2, A3>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_trivially_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_4<T, A1, A2, A3, A4>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: detail::trivial_construct_impl_5<T, A1, A2, A3, A4, A5>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: detail::trivial_construct_impl_6<T, A1, A2, A3, A4, A5, A6>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_trivially_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: detail::trivial_construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>
{
};


/* is_trivially_default_constructible（B）= is_trivially_constructible<T>。 */
template <typename T>
struct is_trivially_default_constructible : is_trivially_constructible<T>
{
};

/* is_trivially_copy_constructible（B）：见 trivial_copy_ctor_impl 的近似边界。 */
template <typename T>
struct is_trivially_copy_constructible : detail::trivial_copy_ctor_impl<T>
{
};

/* is_trivially_move_constructible（B，移动即拷贝）：与
   is_trivially_copy_constructible 同值。 */
template <typename T>
struct is_trivially_move_constructible : is_trivially_copy_constructible<T>
{
};

/* is_trivially_assignable<T, U>（B）：有 __is_trivially_assignable 时精确；
   无内建时恒假（保守假阴性）。 */
template <typename T, typename U>
struct is_trivially_assignable : detail::trivial_assign_impl<T, U>
{
};

/* is_trivially_copy_assignable（B）= is_trivially_assignable<T&, const T&>
   （引用折叠）；无内建时用 __has_trivial_assign 近似。 */
template <typename T>
struct is_trivially_copy_assignable : detail::trivial_copy_assign_impl<T>
{
};

/* is_trivially_move_assignable（B，移动即拷贝）：与
   is_trivially_copy_assignable 同值。 */
template <typename T>
struct is_trivially_move_assignable : is_trivially_copy_assignable<T>
{
};

/* is_trivially_destructible（B）：见 trivial_dtor_impl 的近似边界。 */
template <typename T>
struct is_trivially_destructible : detail::trivial_dtor_impl<T>
{
};

/* is_trivial（B，C++11 定义 = 平凡默认构造 + 平凡拷贝/析构等）：有 __is_trivial
   精确；无内建时用 POD 近似（假阴性：非 POD 的 trivial 类）。
   注：C++11 的 is_trivial 是接口（非废弃名），D 类 has_trivial_* 不提供。 */
template <typename T>
struct is_trivial : detail::trivial_impl<T>
{
};

/* is_trivially_copyable（B，C++11 语义）：有 __is_trivially_copyable 精确；
   无内建时用“平凡拷贝构造 + 平凡拷贝赋值 + 平凡析构”近似。 */
template <typename T>
struct is_trivially_copyable : detail::trivially_copyable_impl<T>
{
};

/* is_standard_layout（B）：有 __is_standard_layout 精确；无内建时用 POD 近似
   （假阴性：非 POD 的 standard-layout 类）。 */
template <typename T>
struct is_standard_layout : detail::standard_layout_impl<T>
{
};

/* ────────────────────── nothrow 族（B）────────────────────── */

/* is_nothrow_constructible<T, A...>（0~8 元）：有
   __is_nothrow_constructible 时精确；否则用经典 __has_nothrow_* 覆盖 0 元与
   1 元拷贝形态，其余恒假（保守假阴性）。 */
template <typename T, typename A1 = detail::none, typename A2 = detail::none, typename A3 = detail::none, typename A4 = detail::none, typename A5 = detail::none, typename A6 = detail::none, typename A7 = detail::none, typename A8 = detail::none> struct is_nothrow_constructible
	: detail::nothrow_construct_impl_8<T, A1, A2, A3, A4, A5, A6, A7, A8>
{
};


template <typename T>
struct is_nothrow_constructible<T, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_0<T>
{
};

template <typename T, typename A1>
struct is_nothrow_constructible<T, A1, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_1<T, A1>
{
};

template <typename T, typename A1, typename A2>
struct is_nothrow_constructible<T, A1, A2, detail::none, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_2<T, A1, A2>
{
};

template <typename T, typename A1, typename A2, typename A3>
struct is_nothrow_constructible<T, A1, A2, A3, detail::none, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_3<T, A1, A2, A3>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4>
struct is_nothrow_constructible<T, A1, A2, A3, A4, detail::none, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_4<T, A1, A2, A3, A4>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, detail::none, detail::none, detail::none>
	: detail::nothrow_construct_impl_5<T, A1, A2, A3, A4, A5>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, A6, detail::none, detail::none>
	: detail::nothrow_construct_impl_6<T, A1, A2, A3, A4, A5, A6>
{
};

template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
struct is_nothrow_constructible<T, A1, A2, A3, A4, A5, A6, A7, detail::none>
	: detail::nothrow_construct_impl_7<T, A1, A2, A3, A4, A5, A6, A7>
{
};


/* is_nothrow_default_constructible（B）= is_nothrow_constructible<T>。 */
template <typename T>
struct is_nothrow_default_constructible : is_nothrow_constructible<T>
{
};

/* is_nothrow_copy_constructible（B）：见 nothrow_copy_ctor_impl 的近似边界。 */
template <typename T>
struct is_nothrow_copy_constructible : detail::nothrow_copy_ctor_impl<T>
{
};

/* is_nothrow_move_constructible（B，移动即拷贝）：与
   is_nothrow_copy_constructible 同值。 */
template <typename T>
struct is_nothrow_move_constructible : is_nothrow_copy_constructible<T>
{
};

/* is_nothrow_assignable<T, U>（B）：有 __is_nothrow_assignable 时精确；
   无内建时恒假（保守假阴性）。 */
template <typename T, typename U>
struct is_nothrow_assignable : detail::nothrow_assign_impl<T, U>
{
};

/* is_nothrow_copy_assignable（B）：无内建时用 __has_nothrow_assign 近似。 */
template <typename T>
struct is_nothrow_copy_assignable : detail::nothrow_copy_assign_impl<T>
{
};

/* is_nothrow_move_assignable（B，移动即拷贝）：与
   is_nothrow_copy_assignable 同值。 */
template <typename T>
struct is_nothrow_move_assignable : is_nothrow_copy_assignable<T>
{
};

/* is_nothrow_destructible（B）：见 nothrow_dtor_impl 的近似边界。 */
template <typename T>
struct is_nothrow_destructible : detail::nothrow_dtor_impl<T>
{
};

/* ─────────────────── underlying_type（B：依赖 __underlying_type）───────────────────
 *
 * std 语义：underlying_type<T>::type 是枚举 T 的底层整型；T 非枚举时无 type。
 * 精度：
 *   - 有 __underlying_type 内建（GCC 4.6+/Clang，
 *     CXX14_HAS_TT_UNDERLYING_TYPE）：精确；
 *   - 无内建（GCC 4.4）：**不提供 type**——C++98 标准手段无法取得枚举底层
 *     类型，伪造成 int 会误导（P3 诚实原则）；实例化 ::type 是编译错误 =
 *     诚实失败。负向测试 neg_type_traits_underlying_type.cpp 分别覆盖
 *     “非枚举必须失败”。
 */
#if defined(CXX14_HAS_TT_UNDERLYING_TYPE)
template <typename T>
struct underlying_type
{
	typedef __underlying_type(T) type;
};
#else
template <typename T>
struct underlying_type
{
};
#endif

/* ────────────────────── 对齐设施 ──────────────────────
 *
 * C++98 没有标准对齐设施。本组实现依赖三个编译器设施（GCC/Clang 扩展，
 * 非标准 C++98 手段；三端 GCC 4.4.7 / GCC 15.2 / Clang 22 实测零告警）：
 *   - __alignof__(T)：alignof 表达式；
 *   - __attribute__((aligned(N)))：给存储类型强制对齐；
 *   - 默认对齐取 __alignof__(long double)（实现的最严格标量对齐；与 GCC 6.4
 *     的默认（最大标量对齐）在常见平台一致，文档记为可配置差异）。
 *
 * 标准语义要求：alignment_of<T> 的 T 是完整对象类型（void/函数/不完整类型
 * 为硬错误，与 std 一致）；aligned_storage 的 Len > 0；aligned_union 的类型
 * 实参须为完整对象类型。
 */

template <typename T>
struct alignment_of : integral_constant< ::std::size_t, CXX14_ALIGNOF(T)>
{
};

namespace detail
{
/* 构造“大小 >= Len、对齐为 Align”的 POD 存储。
   GCC 4.4.7 不接受依赖模板参数的 __attribute__((aligned(Align)))（"要求的对齐
   边界不是常量"），故按对齐档位做偏特化，每个特化用字面量对齐：
   支持 1/2/4/8/16/32/64/128/256（覆盖所有常见对象类型的对齐）；其它 Align
   值落入只声明不定义的主模板，实例化 ::type 时是编译错误（文档记录边界）。
   __attribute__((aligned(N))) 是编译器设施（GNU/Clang 扩展），非标准 C++98。 */
template < ::std::size_t Len, ::std::size_t Align>
struct aligned_storage_impl;

#define CXX14_DETAIL_ALIGNED_STORAGE_SPEC(ALIGN)                              \
template < ::std::size_t Len>                                                    \
struct aligned_storage_impl<Len, ALIGN>                                       \
{                                                                             \
	/* 标准要求 Len > 0；用负数组尺寸在编译期拒绝，报错落在本头内。 */          \
	typedef char _cxx14_size_check[(Len > 0) ? 1 : -1];                        \
	union type                                                                 \
	{                                                                          \
		unsigned char data[Len];                                               \
		struct CXX14_ALIGNAS(ALIGN) aligner                         \
		{                                                                      \
			char _cxx14_pad;                                                   \
		} helper;                                                              \
	};                                                                         \
};

CXX14_DETAIL_ALIGNED_STORAGE_SPEC(1)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(2)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(4)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(8)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(16)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(32)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(64)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(128)
CXX14_DETAIL_ALIGNED_STORAGE_SPEC(256)

#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC

template < ::std::size_t A, ::std::size_t B>
struct max_size : integral_constant< ::std::size_t, (A > B ? A : B)>
{
};
} // namespace detail

template < ::std::size_t Len, ::std::size_t Align = CXX14_ALIGNOF(long double)>
struct aligned_storage : detail::aligned_storage_impl<Len, Align>
{
};

/* ────────────────────── aligned_union（B 项：1~8 元定长）──────────────────────
 *
 * C++11 起为变参模板；C++98 用「哨兵 + 定长」模拟 1~8 元（与全库 0~8 变参上限
 * 一致；超过 8 元编译失败 = 诚实失败）。std 语义：
 *   size_value      = max(Len, sizeof(Ts)...)
 *   alignment_value = max(alignof(Ts)...)
 *   type            = 大小/对齐足够的 POD 存储（aligned_storage 的 1/2/4/8/16/
 *                     32/64/128/256 对齐桶限制同样适用）。
 * 尾随未使用实参（none 哨兵）按 0 计入 max，不影响结果；T1..T8 必须是完整
 * 对象类型（sizeof/alignof 对不完整类型是硬错误，与 std 一致）。
 * 0 元形态按标准要求至少 1 个类型：aligned_union<Len> 无 type（诚实失败）。
 */
namespace detail
{
template <typename T>
struct union_size_of : integral_constant< ::std::size_t, sizeof(T)>
{
};

template <>
struct union_size_of<none> : integral_constant< ::std::size_t, 0>
{
};

template <typename T>
struct union_align_of : integral_constant< ::std::size_t, CXX14_ALIGNOF(T)>
{
};

template <>
struct union_align_of<none> : integral_constant< ::std::size_t, 0>
{
};

/* 8 元 max 链（尾随 none 为 0，不改变 max 结果）。 */
template < ::std::size_t A, ::std::size_t B, ::std::size_t C, ::std::size_t D,
          ::std::size_t E, ::std::size_t F, ::std::size_t G, ::std::size_t H>
struct max8
	: integral_constant<
		  ::std::size_t,
		  max_size<
			  max_size<
				  max_size<
					  max_size<max_size<max_size<max_size<A, B>::value, C>::value,
					           D>::value,
				           E>::value,
				  F>::value,
			  G>::value,
		  H>::value>
{
};
} // namespace detail

template < ::std::size_t Len, typename T1 = detail::none,
          typename T2 = detail::none, typename T3 = detail::none,
          typename T4 = detail::none, typename T5 = detail::none,
          typename T6 = detail::none, typename T7 = detail::none,
          typename T8 = detail::none>
struct aligned_union
{
	static const ::std::size_t size_value =
		detail::max_size<
			detail::max8<Len, detail::union_size_of<T1>::value,
			             detail::union_size_of<T2>::value,
			             detail::union_size_of<T3>::value,
			             detail::union_size_of<T4>::value,
			             detail::union_size_of<T5>::value,
			             detail::union_size_of<T6>::value,
			             detail::union_size_of<T7>::value>::value,
			detail::union_size_of<T8>::value>::value;
	static const ::std::size_t alignment_value =
		detail::max8<detail::union_align_of<T1>::value,
		             detail::union_align_of<T2>::value,
		             detail::union_align_of<T3>::value,
		             detail::union_align_of<T4>::value,
		             detail::union_align_of<T5>::value,
		             detail::union_align_of<T6>::value,
		             detail::union_align_of<T7>::value,
		             detail::union_align_of<T8>::value>::value;
	typedef typename aligned_storage<size_value, alignment_value>::type type;
};

/* 0 元形态（std 要求至少 1 个类型）：只声明不定义，实例化 ::type 是诚实失败。 */
template < ::std::size_t Len>
struct aligned_union<Len, detail::none, detail::none, detail::none,
                     detail::none, detail::none, detail::none, detail::none,
                     detail::none>;

/* ────────────────────── C / D 类：不提供（合规清理，2026-12）──────────────────────
 *
 * 依据 docs/cxx14模拟-01-类型萃取.md §3–§4：
 *
 * C 类（不可诚实模拟，**不提供**；本轮删除原近似实现）：
 *   - 23 个 `_t` 别名模板：C++98 无 alias template（代表负向：
 *     neg_type_traits_decay_t.cpp / _enable_if_t / _remove_cv_t 等）；
 *   - is_null_pointer：C++98 无 nullptr_t，恒 false 属误导（原实现已删；
 *     neg_type_traits_is_null_pointer.cpp）；
 *   - is_final：C++98 无 final 语义，无法判定（原恒 false 近似已删；
 *     neg_type_traits_is_final.cpp）；
 *   - 编译期求值型 trait（constexpr 语义）：C++98 只有运行时一致；本头的
 *     integral_constant 用 static const / 枚举给编译期常量，但**不承诺**
 *     constexpr 求值语义（例如不能保证在常量表达式上下文中与 C++14 等价）。
 *
 * D 类（C++11/14 之后被废弃/移除，P6 不模拟；本模块从未提供）：
 *   - is_pod（C++20 废弃）、is_literal_type（C++17 废弃/C++20 移除）、
 *     result_of（C++17 废弃/C++20 移除）、has_trivial_* 族（C++17 废弃）
 *     —— 负向测试 neg_type_traits_is_pod.cpp / _is_literal_type.cpp /
 *     _result_of.cpp / _has_trivial_*.cpp 固化「不提供」。
 * 说明：内部实现仍使用编译器内建 __is_pod 做 B 类近似（内建不是公开接口名，
 * 不在 D 类禁令内）；公开面不出现 is_pod。
 */

} // namespace cxx14

/* ──────────────────────── 编译期静态断言 ────────────────────────
 *
 * 用法：CXX14_STATIC_ASSERT((cond), tag);
 *   - cond 为 false 时：detail::static_assertion<false> 是不完整类型，
 *     取 ::type 触发编译错误；
 *   - cond 为 true 时：定义 typedef，并加 __attribute__((unused)) 压住
 *     -Wunused-local-typedefs（函数作用域内使用也不告警）；
 *   - 用数组尺寸 1 而非负尺寸，避免 -Wvla / 负数组尺寸诊断噪声；
 *   - tag 是标识符片段，与 __LINE__ 拼接以避免同一作用域重名；
 *   - cond 含逗号（模板实参）时用括号包一层，例如
 *     CXX14_STATIC_ASSERT((is_same<int, int>::value), tag);
 */
#define CXX14_DETAIL_PP_CAT_(a, b) a##b
#define CXX14_DETAIL_PP_CAT(a, b) CXX14_DETAIL_PP_CAT_(a, b)

#if defined(__GNUC__) || defined(__clang__) || defined(_MSC_VER)
#define CXX14_DETAIL_UNUSED CXX14_ATTRIBUTE_UNUSED
#else
#define CXX14_DETAIL_UNUSED
#endif

namespace cxx14
{
namespace detail
{
template <bool B>
struct static_assertion;

template <>
struct static_assertion<true>
{
	typedef char type;
};
} // namespace detail
} // namespace cxx14

#define CXX14_STATIC_ASSERT(cond, tag)                                       \
	typedef ::cxx14::detail::static_assertion<(bool)(cond)>::type           \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_DETAIL_UNUSED

// 依赖上下文版本：条件依赖模板参数（类模板内部）时，类型名是依赖名，
// C++98 要求加 typename。非依赖上下文请用 CXX14_STATIC_ASSERT。
#define CXX14_STATIC_ASSERT_DEPENDENT(cond, tag)                             \
	typedef typename ::cxx14::detail::static_assertion<(bool)(cond)>::type  \
		CXX14_DETAIL_PP_CAT(tag, CXX14_DETAIL_PP_CAT(_, __LINE__))          \
			CXX14_DETAIL_UNUSED

// ---------------------------------------------------------------------------
// 内部宏清理（F7）：只清「仅在本头内展开」的宏；CXX14_DETAIL_UNUSED /
// CXX14_DETAIL_PP_CAT / CXX14_STATIC_ASSERT* 会被其它模块头在展开点使用，保留。
// 其余跨头内部宏统一收敛到 CXX14_DETAIL_ 前缀（见 cxx14.hpp 的宏纪律说明）。
// ---------------------------------------------------------------------------
#undef CXX14_DETAIL_ALIGNED_STORAGE_SPEC
#undef CXX14_DETAIL_LONG_LONG_PUSH
#undef CXX14_DETAIL_LONG_LONG_POP

#endif // _CXX14_TYPE_TRAITS_HPP
