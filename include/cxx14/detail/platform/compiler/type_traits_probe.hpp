// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP 1

// cxx14/detail/platform/compiler/type_traits_probe.hpp —— 类型萃取内建探测
//
// type_traits 的「编译器内建 trait 能力探测」收口在 compiler 轴后端，输出归一化
// 宏 CXX14_TT_*；业务头只消费 CXX14_TT_*，不出现 __GNUC__/__clang__ 等原始宏。
//
// 探测分档：Clang 3+ / GCC 10+ 有 __has_builtin 逐项精确探测；GCC 5–9 假定
// 「现代集」；GCC 4.4–4.9 只有经典集；MSVC 19.x 经典集与现代集齐备；其余
// 编译器无内建 trait，走纯模板近似。
//
// 标准版本事实（C++98 / C++11+）由 type_traits_language.hpp 单独探测：那是唯一
// 允许出现 __cplusplus/_MSVC_LANG 的库头（用户裁决的 type_traits 政策例外），
// 本文件只使用 CXX14_TT_CXX11 / CXX14_TT_CXX11_EXPR_PROBE 并据此裁剪能力集。

#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/detail/platform/compiler/type_traits_language.hpp>

/* ── 编译器内建 trait 探测（B 类判定的精度来源）──
 * 规范依据：docs/cxx14模拟-01-类型萃取.md §5（优先用编译器内建保证语义精确，
 * 无内建时降级为模板近似并标注误判风险）。
 *
 * CXX14_TT_* 是编译器能力宏（不是接口）：测试/调用方可据 CXX14_TT_CONSTRUCTIBLE
 * / _TRIVIAL / _NOTHROW_CONSTRUCTIBLE / _DESTRUCTIBLE / _UNDERLYING_TYPE 分支
 * 「内建精确值」与「近似值」；公开头不做 #undef。
 * 依赖红线：这些内建是编译器设施，GCC/Clang/MinGW 均提供，不引入平台头。 */
#if defined(__clang__)
/* Clang 的 __has_builtin 对类型 trait 关键字（__is_class 等）在旧版本返回 0，
   但它们确是内建；直接按品牌给出经典集，避免退化成近似。 */
#define CXX14_TT_CLASSIC 1
#endif
/* 类别/关系内建 trait 关键字（__is_void 等）**统一走可移植回退**：
 *
 * 1) Clang 的 __is_* 是「上下文敏感关键字」：一旦同一 TU 中先包含的宿主标准库
 *    声明了同名标识符（典型：libstdc++ <bits/cpp_type_traits.h> 的
 *    std::__is_void / __is_pointer / __is_arithmetic / __is_scalar），clang 会把
 *    这些关键字降级为普通标识符（-Wkeyword-compat），此后 `__is_void(T)` 被当作
 *    函数式调用 → -Werror 下硬错误（aarch64 / GCC 13 头 + clang 18 实测，PAD-003）。
 *    公共头无法控制使用方 TU 的包含顺序，故不能安全依赖这些关键字。
 * 2) 项目纪律禁止在公共头引用 libstdc++ 专有宏（如 __GLIBCXX__）做平台判别
 *    （std_deps 门禁 S2），因此也不能按「是否 libstdc++」分流。
 * 3) 回退实现按标准语义精确，且 GCC 全档（无这些内建）本就使用回退并通过全部
 *    严格档 + C++14 标准模式测试；旧 clang（如 3.8）的 __has_builtin 对五项
 *    亦为 0、同样走回退并通过。故统一回退无语义损失。
 */

#if CXX14_COMPILER_MSVC
/* ── MSVC 19.x：经典集与现代集内建全部提供，另有 __underlying_type（按
 * _MSC_VER 整体启用；MSVC 未定义 __has_builtin）。 */
# define CXX14_TT_CLASSIC 1
# define CXX14_TT_TRIVIAL 1
# define CXX14_TT_STANDARD_LAYOUT 1
# define CXX14_TT_TRIVIALLY_COPYABLE 1
# define CXX14_TT_CONSTRUCTIBLE 1
# define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE 1
# define CXX14_TT_ASSIGNABLE 1
# define CXX14_TT_TRIVIALLY_ASSIGNABLE 1
# define CXX14_TT_NOTHROW_CONSTRUCTIBLE 1
# define CXX14_TT_NOTHROW_ASSIGNABLE 1
# define CXX14_TT_DESTRUCTIBLE 1
# define CXX14_TT_NOTHROW_DESTRUCTIBLE 1
# define CXX14_TT_TRIVIALLY_DESTRUCTIBLE 1
# define CXX14_TT_UNDERLYING_TYPE 1
/* MSVC 没有 __is_convertible 关键字（会 C2059），但提供内部内建
   __is_convertible_to(From, To)（<type_traits> 自用），语义与
   std::is_convertible 一致（含访问检查）。 */
# define CXX14_TT_IS_CONVERTIBLE(From, To) __is_convertible_to(From, To)
#endif
#if defined(__has_builtin)
/* ── Clang 3+ / GCC 10+：逐项精确探测 ── */
#if __has_builtin(__is_class) && __has_builtin(__is_union)                       \
	&& __has_builtin(__is_enum) && __has_builtin(__is_pod)                       \
	&& __has_builtin(__is_empty) && __has_builtin(__is_polymorphic)              \
	&& __has_builtin(__is_abstract)
#define CXX14_TT_CLASSIC 1
#endif
#if __has_builtin(__is_trivial)
#define CXX14_TT_TRIVIAL 1
#endif
#if __has_builtin(__is_standard_layout)
#define CXX14_TT_STANDARD_LAYOUT 1
#endif
#if __has_builtin(__is_trivially_copyable)
#define CXX14_TT_TRIVIALLY_COPYABLE 1
#endif
#if __has_builtin(__is_constructible)
#define CXX14_TT_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_trivially_constructible)
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_convertible)
/* GCC 13+/Clang：__is_convertible 内建（访问检查参与判定，语义与
   std::is_convertible 一致）。GCC 5.4–12 没有该关键字，继续走探针近似。 */
#define CXX14_TT_IS_CONVERTIBLE(From, To) __is_convertible(From, To)
#endif
#if __has_builtin(__is_assignable)
#define CXX14_TT_ASSIGNABLE 1
#endif
#if __has_builtin(__is_trivially_assignable)
#define CXX14_TT_TRIVIALLY_ASSIGNABLE 1
#endif
#if __has_builtin(__is_nothrow_constructible)
#define CXX14_TT_NOTHROW_CONSTRUCTIBLE 1
#endif
#if __has_builtin(__is_nothrow_assignable)
#define CXX14_TT_NOTHROW_ASSIGNABLE 1
#endif
#if __has_builtin(__is_destructible)
#define CXX14_TT_DESTRUCTIBLE 1
#endif
#if __has_builtin(__is_nothrow_destructible)
#define CXX14_TT_NOTHROW_DESTRUCTIBLE 1
#endif
#if __has_builtin(__is_trivially_destructible)
#define CXX14_TT_TRIVIALLY_DESTRUCTIBLE 1
#endif
#if __has_builtin(__underlying_type)
#define CXX14_TT_UNDERLYING_TYPE 1
#elif defined(__clang__) && CXX14_TT_CXX11 && \
    (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 8))
/* 旧 clang（3.8 实测）的 __has_builtin 对类型 trait 关键字（含 __underlying_type）
   一律返回 0，但关键字本身可用（clang 3.8 C++14 标准模式实测可编译）。仅在标准
   模式启用：C++98 档保持既有保守行为（无 __underlying_type → 枚举 make_signed/
   make_unsigned 诚实不可用，与契约 §8 #7 一致），不改变老档既定边界（F2）。 */
#define CXX14_TT_UNDERLYING_TYPE 1
#endif
#if defined(__GNUC__) && !defined(__clang__)
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE 1
/* GCC 的 `__is_constructible(T)` 在 -std=c++98 档按「值初始化」口径判定：对
 * `struct A { const int a; };` 判真，而 std C++14 的 is_default_constructible
 * 为假。故 GCC 档改用「`new X` 默认初始化 + 析构可达」探针并与内建取交（内建
 * 偏松、探针对基类/成员不可默认构造偏松，交集不引入新假阳性）。Clang 的 C++98
 * 档对私有构造做访问检查会硬错误（探针不可用），MSVC 恒为 C++14 语义，二者
 * 保持内建。 */
#define CXX14_TT_DEFAULT_CONSTRUCT_PROBE 1
#endif
#elif defined(__GNUC__) && __GNUC__ >= 5
/* ── GCC 5–9：无 __has_builtin，按版本假定现代集（GCC 4.8 起逐个引入） ── */
#define CXX14_TT_CLASSIC 1
#define CXX14_TT_TRIVIAL 1
#define CXX14_TT_STANDARD_LAYOUT 1
#define CXX14_TT_TRIVIALLY_COPYABLE 1
/* GCC 5.4 实测没有 __is_constructible / __is_assignable（GCC 6+ 才有）；
   这两项走纯模板近似，且不得在常量表达式里调用不存在的内建。 */
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE 1
#define CXX14_TT_TRIVIALLY_ASSIGNABLE 1
#define CXX14_TT_UNDERLYING_TYPE 1
/* GCC 的 0 元 `__is_trivially_constructible(T)` 在 -std=c++98 档要实例化 T 的
 * 隐式默认构造函数：若该构造在 C++98 语义下非法（引用成员 / const 非类成员 /
 * 不可默认构造的基类或成员 / 私有构造），实例化结果是**硬编译错误**而不是判假；
 * GCC 10+ 不再硬错误，但 C++98 档对引用/const 非类成员类仍判真（std=0）。
 * 此宏表示该档位的 0 元内建「C++98 语义不可靠」，业务头对类/联合改走
 * __is_trivial 的安全保守判定（非类目标仍用内建）。 */
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE 1
/* GCC 5–9 的 is_default_constructible 走「默认初始化探针」（该档无
 * __is_constructible 内建），把 const 成员/引用成员类从旧近似的假阳性修正为
 * 与 std C++14 一致的假。 */
#define CXX14_TT_DEFAULT_CONSTRUCT_PROBE 1
#elif defined(__GNUC__) && __GNUC__ >= 4
/* ── GCC 4.4–4.9：只有经典集（更早的 GCC 同样走“无内建”分支） ── */
#define CXX14_TT_CLASSIC 1
/* 无 __is_constructible 内建的 GCC 档：旧近似（__is_pod/__has_trivial_constructor，
 * C++98 POD 口径偏松）会把 const 成员类误判真，故走「默认初始化探针」。分版本：
 * GCC 4.4.7 的访问检查不参与替换失败（探针对私有默认构造/析构会硬错误），保留
 * 旧近似；GCC 4.8.5 / 4.9.4 访问错误可被替换失败捕获，启用探针。 */
#if (__GNUC__ > 4) || (defined(__GNUC_MINOR__) && (__GNUC_MINOR__ >= 8))
#define CXX14_TT_DEFAULT_CONSTRUCT_PROBE 1
#endif
#endif

/* ── 形态/表达式探针能力（实现选择宏）──
 *
 * CXX14_TT_CONSTRUCT_EXPR_SFINAE：无 __is_constructible 内建时，能否把
 *   “__typeof__(T(declval<A>())) 直接初始化表达式”嵌进函数模板形参做表达式
 *   SFINAE（访问错误 = 替换失败）。GCC 5.4 可用（私有拷贝构造返回假而非硬错）；
 *   GCC 4.4.7 / Clang 3.4 / Clang 3.8 是硬错误，不启用。仅用于 type_traits.hpp
 *   的**同型源**拷贝构造近似。
 *
 * CXX14_TT_DIRECT_INIT_EXPR_SFINAE：无 __is_constructible 内建时，能否对
 *   **跨类型源**做直接初始化表达式 SFINAE。GCC 4.4.7/5.4 可用（公有 explicit
 *   构造 = 真、无匹配 = 假、const 目标 = 真；访问错误在 GCC 上按 SFINAE
 *   折叠）。用于 pair 层的元素构造判定（__pair_direct_init）；
 *   旧引用探针（隐式转换到 const T&）把 explicit 构造判假，会使 pair 的 tag
 *   转发构造 / 跨类型转换构造在无内建老编译器上被 SFINAE 禁掉。
 *   不在 type_traits.hpp 全局 is_constructible 上启用：全局直接初始化探针会
 *   实例化 functional/function.hpp 的 ctor SFINAE 近似，GCC 4.4.7 上硬错误。
 *   **老 Clang 不启用**：Clang 3.4.2/3.8 对直接初始化表达式探针中的私有访问
 *   与函数指针/整型常量转换不做可移植的 SFINAE 折叠（实测 3.4.2 在 pair
 *   探针上产生 pointer-to-function 扩展告警与私有构造/operator= 硬错误），
 *   故 Clang 统一走 is_constructible 近似（B 类）；pair 层另有同型/非类目标
 *   保护（__pair_direct_init_ok），GCC 4.4.7 的私有 copy/赋值硬错误由该保护
 *   与 __pair_has_tag_assign 的旧编译器保守分支消除。
 *
 * CXX14_TT_IS_CONVERTIBLE(From, To)：是否有“访问检查
 *   参与”的 is_convertible 内建（GCC 13+/Clang 的 __is_convertible；MSVC 的
 *   __is_convertible_to）。有则 is_convertible 直接用内建；没有（GCC 4.4–12）
 *   继续用按值/引用探针近似。
 *
 * CXX14_TT_FUNCTION_SIZE_PROBE：MSVC 把“函数指针 → void*”当隐式扩展，指针转
 *   void* 探针无法区分对象指针/函数指针；改用 sizeof 探针判函数类型。 */
#if !defined(CXX14_TT_CONSTRUCTIBLE) && defined(__GNUC__) \
    && !defined(__clang__) && (__GNUC__ >= 5)
# define CXX14_TT_CONSTRUCT_EXPR_SFINAE 1
#endif
#if !defined(CXX14_TT_CONSTRUCTIBLE) && defined(__GNUC__) \
    && (__GNUC__ >= 4)
/* 旧 Clang（3.4/3.8）同样支持直接初始化表达式 SFINAE；其曾经触发的私有
   构造硬错误/指针转换告警已在 pair 层用“仅类目标、非同型源、tag 换载体
   显式构造”限制消除，故与 GCC 4.x 同档启用（1.1.5 旧编译器兼容）。 */
# define CXX14_TT_DIRECT_INIT_EXPR_SFINAE 1
#endif
#if CXX14_COMPILER_MSVC
# define CXX14_TT_FUNCTION_SIZE_PROBE 1
#endif

/* ── 类别/关系内建 trait 关键字的能力宏（CXX14_TT_BUILTIN_*，0/1）──
 *
 * 规范依据：docs/cxx14模拟-01-类型萃取.md §5「优先用编译器内建保证语义精确」。
 * 这些内建是 C++11 <type_traits> 各类别判定的关键字形态，各编译器族/版本支持面
 * 差异很大，故逐项探测并归一化为能力宏；业务头（type_traits.hpp）按宏选
 * 「内建」或「模板/字符表回退」，不写编译器品牌分支。
 *
 * 探测口径：
 *   - MSVC（未定义 __has_builtin）：不依赖这些类别内建——is_pointer/is_array/
 *     is_function/is_reference/is_member_pointer 族/const/volatile 的模板回退在
 *     标准类型范围内**精确**；is_integral/is_floating_point 的字符表同样精确。
 *     统一给 0，老 MSVC（无内建）与 19.x 同一路径，不引入平台分支。
 *   - Clang 3+ / GCC 10+：CXX14_HAS_BUILTIN 逐项**诚实**探测。实测（GCC 15.2）：
 *     __is_pointer/__is_array/__is_function/__is_object/__is_reference/
 *     __is_member_pointer/__is_member_object_pointer/
 *     __is_member_function_pointer/__is_const/__is_volatile = 1；
 *     __is_void/__is_integral/__is_floating_point/__is_arithmetic/
 *     __is_scalar/__is_compound/__is_fundamental/__is_signed/__is_unsigned = 0；
 *     Clang 22.1 全量 = 1。
 *   - GCC 4.4–9（无 __has_builtin）：CXX14_HAS_BUILTIN 恒 0 → 全部回退。
 *   - __is_base_of/__is_class/__is_union/__is_enum 等经典集由 CXX14_TT_CLASSIC
 *     统一表达（GCC 4.4+/Clang/MSVC 均提供），不在此重复。 */
#if CXX14_COMPILER_MSVC
# define CXX14_TT_BUILTIN_IS_POINTER 0
# define CXX14_TT_BUILTIN_IS_ARRAY 0
# define CXX14_TT_BUILTIN_IS_FUNCTION 0
# define CXX14_TT_BUILTIN_IS_OBJECT 0
# define CXX14_TT_BUILTIN_IS_REFERENCE 0
# define CXX14_TT_BUILTIN_IS_LVALUE_REFERENCE 0
# define CXX14_TT_BUILTIN_IS_RVALUE_REFERENCE 0
# define CXX14_TT_BUILTIN_IS_MEMBER_POINTER 0
# define CXX14_TT_BUILTIN_IS_MEMBER_OBJECT_POINTER 0
# define CXX14_TT_BUILTIN_IS_MEMBER_FUNCTION_POINTER 0
# define CXX14_TT_BUILTIN_IS_CONST 0
# define CXX14_TT_BUILTIN_IS_VOLATILE 0
# define CXX14_TT_BUILTIN_IS_VOID 0
# define CXX14_TT_BUILTIN_IS_INTEGRAL 0
# define CXX14_TT_BUILTIN_IS_FLOATING_POINT 0
# define CXX14_TT_BUILTIN_IS_ARITHMETIC 0
# define CXX14_TT_BUILTIN_IS_FUNDAMENTAL 0
# define CXX14_TT_BUILTIN_IS_COMPOUND 0
# define CXX14_TT_BUILTIN_IS_SCALAR 0
# define CXX14_TT_BUILTIN_IS_SIGNED 0
# define CXX14_TT_BUILTIN_IS_UNSIGNED 0
#else
/* 统一走可移植回退（详见上方说明）：探测宏恒 0，不引用宿主标准库宏。 */
# define CXX14_TT_PROBE_BUILTIN(x) 0
# define CXX14_TT_BUILTIN_IS_POINTER CXX14_TT_PROBE_BUILTIN(__is_pointer)
# define CXX14_TT_BUILTIN_IS_ARRAY CXX14_TT_PROBE_BUILTIN(__is_array)
# define CXX14_TT_BUILTIN_IS_FUNCTION CXX14_TT_PROBE_BUILTIN(__is_function)
# define CXX14_TT_BUILTIN_IS_OBJECT CXX14_TT_PROBE_BUILTIN(__is_object)
# define CXX14_TT_BUILTIN_IS_REFERENCE CXX14_TT_PROBE_BUILTIN(__is_reference)
# define CXX14_TT_BUILTIN_IS_LVALUE_REFERENCE \
	CXX14_TT_PROBE_BUILTIN(__is_lvalue_reference)
# define CXX14_TT_BUILTIN_IS_RVALUE_REFERENCE \
	CXX14_TT_PROBE_BUILTIN(__is_rvalue_reference)
# define CXX14_TT_BUILTIN_IS_MEMBER_POINTER \
	CXX14_TT_PROBE_BUILTIN(__is_member_pointer)
# define CXX14_TT_BUILTIN_IS_MEMBER_OBJECT_POINTER \
	CXX14_TT_PROBE_BUILTIN(__is_member_object_pointer)
# define CXX14_TT_BUILTIN_IS_MEMBER_FUNCTION_POINTER \
	CXX14_TT_PROBE_BUILTIN(__is_member_function_pointer)
# define CXX14_TT_BUILTIN_IS_CONST CXX14_TT_PROBE_BUILTIN(__is_const)
# define CXX14_TT_BUILTIN_IS_VOLATILE CXX14_TT_PROBE_BUILTIN(__is_volatile)
# define CXX14_TT_BUILTIN_IS_VOID CXX14_TT_PROBE_BUILTIN(__is_void)
# define CXX14_TT_BUILTIN_IS_INTEGRAL CXX14_TT_PROBE_BUILTIN(__is_integral)
# define CXX14_TT_BUILTIN_IS_FLOATING_POINT \
	CXX14_TT_PROBE_BUILTIN(__is_floating_point)
# define CXX14_TT_BUILTIN_IS_ARITHMETIC CXX14_TT_PROBE_BUILTIN(__is_arithmetic)
# define CXX14_TT_BUILTIN_IS_FUNDAMENTAL CXX14_TT_PROBE_BUILTIN(__is_fundamental)
# define CXX14_TT_BUILTIN_IS_COMPOUND CXX14_TT_PROBE_BUILTIN(__is_compound)
# define CXX14_TT_BUILTIN_IS_SCALAR CXX14_TT_PROBE_BUILTIN(__is_scalar)
# define CXX14_TT_BUILTIN_IS_SIGNED CXX14_TT_PROBE_BUILTIN(__is_signed)
# define CXX14_TT_BUILTIN_IS_UNSIGNED CXX14_TT_PROBE_BUILTIN(__is_unsigned)
#endif

#endif // CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP
