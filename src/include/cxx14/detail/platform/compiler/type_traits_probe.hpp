#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/type_traits_probe.hpp —— 类型萃取内建探测
//
// 平台层差异优化方案 P6b：type_traits 的「编译器内建 trait 能力探测」整体从
// 业务头 <cxx14/type_traits/type_traits.hpp> 搬入 compiler 轴后端（原探测
// 块逐字迁移，只是输出宏改为归一化名 CXX14_TT_*）。业务头只消费
// CXX14_TT_*，不再出现 __GNUC__/__clang__/__has_builtin 等原始宏，也不再
// 出现 CXX14_HAS_* 能力分支。
//
// 兼容：旧名 CXX14_HAS_TT_*（测试/历史调用方只做 defined() 探测）在本头末尾
// 按同名可见性补齐为 1，检测块本身仍用原始宏（本目录允许）。
//
// 探测分档（GCC 4.4.7 / GCC 9.5 / GCC 15.2 / Clang 22 / MSVC 19.51 实测）：
//   - Clang 3+ 与 GCC 10+：有 __has_builtin，逐项精确探测；
//   - GCC 5–9：无 __has_builtin，按版本假定「现代集」；
//   - GCC 4.4–4.9：只有经典集；
//   - MSVC 19.x：经典集与现代集齐备（按编译器族整体启用）；
//   - 其余编译器：无内建 trait，走纯模板近似。
// ===========================================================================

#include <cxx14/detail/platform/compiler/compiler.hpp>

/* ── 编译器内建 trait 探测（B 类判定的精度来源）──
 * 规范依据：docs/cxx14模拟-01-类型萃取.md §5「优先用编译器内建（__is_*、
 * __alignof__、__underlying_type）保证语义精确；无内建时降级为模板近似」。
 *
 * CXX14_TT_* 是归一化「实现选择」宏（非接口）：type_traits 据其选择
 * 内建精确值或模板近似；值只在可用时定义（与旧 CXX14_HAS_TT_* 可见性一致）。 */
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
 * CXX14_TT_* 是**编译器能力宏**（不是接口）：测试/调用方可据
 * CXX14_TT_CONSTRUCTIBLE / _TRIVIAL / _NOTHROW_CONSTRUCTIBLE / _DESTRUCTIBLE /
 * _UNDERLYING_TYPE 分支「内建精确值」与「近似值」。公开头不做 #undef。
 *
 * 依赖红线：这些内建是「编译器设施」，不是 glibc/libstdc++ 内部设施；GCC/Clang/
 * MinGW 均提供，不引入任何平台头。 */
#if defined(__clang__)
/* Clang 的 __has_builtin 对类型 trait 关键字（__is_class 等）在旧版本
   （3.4/3.8 实测）返回 0，但它们确实是内建；这里直接按品牌给出经典集，
   避免退化成“union 被 is_class 判真、is_union 恒 false”的近似。 */
#define CXX14_TT_CLASSIC 1
#endif
#if CXX14_COMPILER_MSVC
/* ── MSVC 19.x（VS2022 19.51 实测）：经典集与现代集内建全部提供，
 * 另有 __underlying_type；逐项按实测结果启用精确路径（与 GCC 5+/Clang 对齐）。
 * 注：MSVC 未定义 __has_builtin，无法逐项探测，故按 _MSC_VER 整体启用。 */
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
/* MSVC 没有 __is_convertible 关键字（实测 cl 19.51：`__is_convertible(...)`
   → C2059），但提供编译器内部内建 **__is_convertible_to(From, To)**（<type_traits>
   自身用它实现 is_convertible 系列）。实测语义与 std::is_convertible 一致：
   私有拷贝构造 `__is_convertible_to(NoCopy&, NoCopy)` == 0（task-106 探针矩阵）。 */
# define CXX14_TT_CONVERTIBLE 1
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
   std::is_convertible 一致，无 C++98 按值探针的访问硬错误/近似）。
   注意 GCC 5.4–12 没有该关键字（GCC 11.4 实测：`__has_builtin(__is_convertible)`
   == 0、直接书写会语法错误），这些编译器继续走 type_traits.hpp 的探针近似。 */
#define CXX14_TT_CONVERTIBLE 1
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
#endif
#if defined(__GNUC__) && !defined(__clang__)
/* A-R5-TT-003：GCC 10+ 的 0 元 `__is_trivially_constructible` 虽不再硬错误，
 * 但 `-std=c++98` 档值口径仍偏松（GCC 10.5/11.4/12.5 实测对引用/const 非类
 * 成员类判真，std=0；14.3+ 才判假）。统一启用安全分派，使 GCC 各版本值一致，
 * 见下方同名宏的完整说明。 */
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE 1
/* A-R5-TT-010：GCC 的 `__is_constructible(T)` 在 `-std=c++98` 档按「值初始化」
 * 口径判定 —— 对 `struct A { const int a; };` 判真，而 std C++14 的
 * is_default_constructible 语义（默认初始化 `A x;` 良构）为假，C++98 语言
 * 本身也拒绝该定义（uninitialized const member）。g++ 15.2 与 g++ 16.2 实测
 * 内建与 std 在该形态上不一致，故 GCC 档改用「`new X` 默认初始化 + 析构可达」
 * 探针（业务头实现），并与该内建**取交**（内建偏松、探针对「基类/成员不可
 * 默认构造」偏松，两者交集不再引入新的假阳性）。Clang 的 C++98 档对私有构造
 * 在替换期做访问检查会硬错误（探针不可用），保持内建；MSVC 恒为 C++14 语义，
 * 内建正确，保持内建。 */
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
/* A-R5-TT-003：GCC 的 0 元 `__is_trivially_constructible(T)` 在 `-std=c++98`
 * 档要实例化 T 的**隐式默认构造函数**来判断平凡性；若该构造在 C++98 语义下
 * 非法（引用成员 / const 非类成员 / 不可默认构造的基类或成员 / 私有默认
 * 构造），实例化结果是**硬编译错误**而不是判假（GCC 5.4/6.5 对前四类、
 * GCC 8.5/9.5 对私有构造实测；std C++14 真值均为 0）。GCC 10+ 不再硬错误，
 * 但 C++98 档的值口径仍偏松：GCC 10.5 / 11.4 / 12.5 实测对引用/const 非类
 * 成员的类判真（std=0；GCC 14.3+ / 15.2 / 16.2 实测已判假，但版本边界不可
 * 依赖）。此宏表示该编译器档位的 0 元内建「C++98 语义不可靠」，业务头对
 * **类/联合**改走 __is_trivial 的安全保守判定（非类目标仍用内建，对非类安全）。 */
#define CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE 1
/* A-R5-TT-010：GCC 5–9 的 is_default_constructible 走「默认初始化探针」（不依赖
 * __is_constructible：GCC 5.4 没有该内建，该档业务头本来走近似；探针把 const
 * 成员/引用成员类从旧近似的假阳性修正为与 std C++14 一致的假）。 */
#define CXX14_TT_DEFAULT_CONSTRUCT_PROBE 1
#elif defined(__GNUC__) && __GNUC__ >= 4
/* ── GCC 4.4–4.9：只有经典集（更早的 GCC 同样走“无内建”分支） ── */
#define CXX14_TT_CLASSIC 1
/* A-R5-TT-010：无 __is_constructible 内建的 GCC 档，is_default_constructible
   走「默认初始化探针」（旧近似 __is_pod/__has_trivial_constructor 对 C++98
   POD 口径偏松：const 成员类被误判真）。
   分版本：GCC 4.4.7 的「访问检查」不参与替换失败 —— 探针对私有默认构造/
   私有析构会硬错误（实机实测），不启用，保留旧近似；GCC 4.8.5 / 4.9.4 实机
   / docker 实测访问错误可被替换失败捕获，启用。 */
#if (__GNUC__ > 4) || (defined(__GNUC_MINOR__) && (__GNUC_MINOR__ >= 8))
#define CXX14_TT_DEFAULT_CONSTRUCT_PROBE 1
#endif
#endif

/* ── 形态/表达式探针能力（六机预验证 N1/N2 修复，实现选择宏）──
 *
 * CXX14_TT_CONSTRUCT_EXPR_SFINAE：无 __is_constructible 内建时，能否把
 *   “__typeof__(T(declval<A>())) 直接初始化表达式”嵌进**函数模板形参**做
 *   表达式 SFINAE（访问错误 = 替换失败）。实测：GCC 5.4 可用（私有拷贝构造
 *   返回假而非硬错误）；GCC 4.4.7 / Clang 3.4 / Clang 3.8 是硬错误，不启用，
 *   走保守近似。仅用于 type_traits.hpp 的**同型源**拷贝构造近似（N1）。
 *
 * CXX14_TT_DIRECT_INIT_EXPR_SFINAE：无 __is_constructible 内建时，能否对
 *   **跨类型源**做直接初始化表达式 SFINAE（`__typeof__(T(declval<A>()))`）。
 *   与上一条的区别：跨类型源不触碰目标 T 的拷贝构造，故不会遇到 GCC 4.4.7
 *   的“私有拷贝构造 = 硬错误”问题 —— 实测 GCC 4.4.7/5.4 与 Clang 3.4/3.8
 *   均可用（公有 explicit 构造 = 真、无匹配 = 假、const 目标 = 真）。用于
 *   pair 层的元素构造判定（detail/container/pair.hpp 的 __pair_direct_init）：
 *   旧引用探针（隐式转换到 const T&）把 explicit 构造判假，使 pair 的 tag
 *   转发构造 / 跨类型转换构造在无内建老编译器上被 SFINAE 禁掉（task-124：
 *   g++5.4/4.4.7 下 pair_tag_test/pair_test 编译失败）。Clang 3.x 也没有
 *   __is_constructible 内建，同一宏启用（Clang 定义 __GNUC__=4）。
 *   不在 type_traits.hpp 全局 is_constructible 上启用：全局直接初始化探针会
 *   实例化 functional/function.hpp 的 ctor SFINAE 近似，GCC 4.4.7 上硬错误。
 *   访问性错误（私有**转换**构造）在 GCC 4.4.7 / 老 Clang 上仍可能硬错误，
 *   与既有引用探针同类风险，按 B 类近似登记。
 *
 * CXX14_TT_CONVERTIBLE / CXX14_TT_IS_CONVERTIBLE(From, To)：是否有
 *   “访问检查参与”的 is_convertible 内建（GCC 13+/Clang 的 __is_convertible；
 *   MSVC 的 __is_convertible_to）。有则 type_traits.hpp 的 is_convertible 直接
 *   用内建，恢复与 std 一致的精确语义（task-106）；没有（GCC 4.4–12）继续用
 *   按值/引用探针近似，边界见 type_traits.hpp 的 is_convertible 注释。
 *
 * CXX14_TT_FUNCTION_SIZE_PROBE：MSVC 把“函数指针 → void*”当隐式扩展
 *   （实测 cl 19.51：函数指针可隐式转任意 cv void*，四个重载全部可行且
 *   C2668 二义），指针转 void* 探针无法区分对象指针/函数指针；改用 sizeof
 *   探针判函数类型（N2）。
 */
#if !defined(CXX14_TT_CONSTRUCTIBLE) && defined(__GNUC__) \
    && !defined(__clang__) && (__GNUC__ >= 5)
# define CXX14_TT_CONSTRUCT_EXPR_SFINAE 1
#endif
#if !defined(CXX14_TT_CONSTRUCTIBLE) && defined(__GNUC__) \
    && (__GNUC__ >= 4)
# define CXX14_TT_DIRECT_INIT_EXPR_SFINAE 1
#endif
#if CXX14_COMPILER_MSVC
# define CXX14_TT_FUNCTION_SIZE_PROBE 1
#endif

/* 兼容旧名（测试/历史调用方按 defined(CXX14_HAS_TT_*) 分档）。 */
# if defined(CXX14_TT_CLASSIC)
#  define CXX14_HAS_TT_CLASSIC 1
# endif
# if defined(CXX14_TT_TRIVIAL)
#  define CXX14_HAS_TT_TRIVIAL 1
# endif
# if defined(CXX14_TT_STANDARD_LAYOUT)
#  define CXX14_HAS_TT_STANDARD_LAYOUT 1
# endif
# if defined(CXX14_TT_TRIVIALLY_COPYABLE)
#  define CXX14_HAS_TT_TRIVIALLY_COPYABLE 1
# endif
# if defined(CXX14_TT_CONVERTIBLE)
#  define CXX14_HAS_TT_CONVERTIBLE 1
# endif
# if defined(CXX14_TT_CONSTRUCTIBLE)
#  define CXX14_HAS_TT_CONSTRUCTIBLE 1
# endif
# if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
#  define CXX14_HAS_TT_TRIVIALLY_CONSTRUCTIBLE 1
# endif
# if defined(CXX14_TT_ASSIGNABLE)
#  define CXX14_HAS_TT_ASSIGNABLE 1
# endif
# if defined(CXX14_TT_TRIVIALLY_ASSIGNABLE)
#  define CXX14_HAS_TT_TRIVIALLY_ASSIGNABLE 1
# endif
# if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
#  define CXX14_HAS_TT_NOTHROW_CONSTRUCTIBLE 1
# endif
# if defined(CXX14_TT_NOTHROW_ASSIGNABLE)
#  define CXX14_HAS_TT_NOTHROW_ASSIGNABLE 1
# endif
# if defined(CXX14_TT_DESTRUCTIBLE)
#  define CXX14_HAS_TT_DESTRUCTIBLE 1
# endif
# if defined(CXX14_TT_NOTHROW_DESTRUCTIBLE)
#  define CXX14_HAS_TT_NOTHROW_DESTRUCTIBLE 1
# endif
# if defined(CXX14_TT_TRIVIALLY_DESTRUCTIBLE)
#  define CXX14_HAS_TT_TRIVIALLY_DESTRUCTIBLE 1
# endif
# if defined(CXX14_TT_UNDERLYING_TYPE)
#  define CXX14_HAS_TT_UNDERLYING_TYPE 1
# endif

#endif // _CXX14_DETAIL_PLATFORM_COMPILER_TYPE_TRAITS_PROBE_HPP
