// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP 1

// cxx14/detail/platform/compiler/attributes.hpp —— 声明/类型属性与语法扩展
//
// GNU 属性语法在 MSVC 上的等价物集中在本文件（GNU 无等价的属性在 MSVC 展开为空；
// __typeof__ → decltype、_Pragma → __pragma）。
//
// 位置约定（每个宏只有一种合法位置，调用点按此摆放）：CXX14_ALIGNAS(n) 放
// struct/class/union 关键字之后、名字之前；CXX14_ALIGNED_TYPE(T, n) 是
// 「typedef 定义里的类型说明」；CXX14_NORETURN / CXX14_FORCE_INLINE
// 是声明说明符前缀；CXX14_PURE / CXX14_ATTRIBUTE_UNUSED /
// CXX14_ATTRIBUTE_MAY_ALIAS 是声明尾部；CXX14_ALIGNOF / CXX14_ALIGNOF_DIRECT 是表达式、
// CXX14_TYPEOF 是类型/表达式推导；CXX14_SYSTEM_HEADER 独占文件顶部一行。
// 只保留有消费点的设施（死宏由 platform_guard R8 拦截）。
//
// 业务头纪律：不允许新增裸 __attribute__ / __declspec / _MSC_VER；一律使用本文件
// 的 CXX14_* 宏。本目录是 compiler 轴后端：允许 GNU/MSVC 属性拼写与编译器原始宏。

#include <cxx14/detail/platform/detect.hpp>
#include <cxx14/detail/platform/compiler/type_traits_language.hpp>

/* ---------------------------------------------------------------------------
 * 1. 声明/类型属性
 * ------------------------------------------------------------------------- */
#if CXX14_COMPILER_MSVC

# if CXX14_TT_CXX14
/* 1.1.8：C++14 标准模式优先使用标准属性/对齐拼写；C++98/C++11 走编译器扩展。 */
#  define CXX14_ALIGNAS(n) alignas(n)
#  define CXX14_ALIGNOF(T) alignof(T)
#  define CXX14_ALIGNOF_DIRECT(T) alignof(T)
#  define CXX14_NORETURN [[noreturn]]
# else
#  define CXX14_ALIGNAS(n) __declspec(align(n))
#  define CXX14_ALIGNOF(T) __alignof(T)
/* 直接对齐：不经 i386 ABI 探针（见 GNU 分支注释）。MSVC 的 __alignof 已是
   ABI 对齐，与 CXX14_ALIGNOF 同形；抽象类等不能作数据成员的类型（B33
   1.0.8 收口）由 type_traits 的 alignment_of 分派到此。 */
#  define CXX14_ALIGNOF_DIRECT(T) __alignof(T)
#  define CXX14_NORETURN __declspec(noreturn)
# endif
# define CXX14_FORCE_INLINE __forceinline
# define CXX14_ATTRIBUTE_UNUSED
# define CXX14_ATTRIBUTE_MAY_ALIAS
# define CXX14_PURE

#else /* GNU / Clang（以及其它支持 GNU 属性语法的后端） */

# if CXX14_TT_CXX14
/* 1.1.8：C++14 标准模式使用 alignas/alignof/[[noreturn]]；C++98/C++11 走下方扩展。 */
#  define CXX14_ALIGNAS(n) alignas(n)
#  define CXX14_ALIGNOF(T) alignof(T)
#  define CXX14_ALIGNOF_DIRECT(T) alignof(T)
#  define CXX14_NORETURN [[noreturn]]
# else
#  define CXX14_ALIGNAS(n) __attribute__((aligned(n)))

/* C++98 无 alignof，GNU/Clang 的 `__alignof__` 在 **C++98 模式**返回
 * “首选对齐”（preferred alignment）：i386 SysV 上 double / long long 等 8
 * 字节标量的首选对齐是 8，而 C++11 alignof / ABI 布局对齐是 4（-m32 下
 * cxx14::alignment_of<double>=8 vs std=4）。用“char 前缀 + T 成员”的探针结构体
 * 反推 ABI 布局对齐：成员偏移 == alignof(T)，结构体自身对齐 == max(1, alignof(T))
 * == alignof(T)。该式由编译器实际布局决定，-malign-double、显式 aligned 属性、
 * i386 Windows ABI（double 对齐 8）等目标差异自动正确；同一表达式在 GCC/Clang
 * 各版本上均为常量表达式。
 * 仅在 32 位 x86（__i386__）启用；64 位目标 `__alignof__` 与 alignof 一致，
 * 保持原展开不变（最小影响面）。MSVC 分支的 __alignof(T) 已返回 ABI 对齐。 */
#if defined(__i386__)
namespace cxx14
{
namespace detail
{
namespace platform
{
namespace compiler
{
template <typename T>
struct alignof_abi
{
	struct probe
	{
		char __cxx14_alignof_pad;
		T __cxx14_alignof_value;
	};
	enum { value = __alignof__(probe) };
};
} // namespace compiler
} // namespace platform
} // namespace detail
} // namespace cxx14

/* 枚举常量显式转无符号整型：避免在条件表达式里与 sizeof 的 size_t 混用时
 * 触发 -Wextra“enumerated and non-enumerated type in conditional expression”
 * （atomic.hpp 的 _S_alignment 直接用 CXX14_ALIGNOF 参与三元条件）。 */
# define CXX14_ALIGNOF(T)                                                     \
	(static_cast<unsigned long>(                                          \
		::cxx14::detail::platform::compiler::alignof_abi<T>::value))
#else
# define CXX14_ALIGNOF(T) __alignof__(T)
#endif

/* 直接对齐（不经 i386 ABI 探针）：i386 的 alignof_abi 探针需要一个 T 数据
   成员，抽象类不能作数据成员（探针实例化硬错误），而 B33 alignment_of 对
   抽象类必须可用（std 合法）。仅对齐“类类型且抽象”的形态由 type_traits 的
   alignment_of 分派到本宏：类类型的 __alignof__ 即 ABI 对齐（-m32 实测与
   std 同值，含 over-aligned 类）。 */
# define CXX14_ALIGNOF_DIRECT(T) __alignof__(T)

#  define CXX14_NORETURN __attribute__((noreturn))
# endif

# define CXX14_FORCE_INLINE inline __attribute__((always_inline))
# define CXX14_ATTRIBUTE_UNUSED __attribute__((unused))
# define CXX14_ATTRIBUTE_MAY_ALIAS __attribute__((__may_alias__))
# define CXX14_PURE __attribute__((pure))

#endif

/* 「带对齐承诺的类型」：typedef 定义位置使用，例如
 *     typedef CXX14_ALIGNED_TYPE(T, sizeof(T)) _Aligned;
 * 让该类型的指针携带 >= n 的对齐信息。用途：__atomic_* 内建的
 * -Watomic-alignment 依据**指针实参的类型对齐**判定，经 `T*` 形参转发
 * 会丢掉存储对象的 aligned 属性（ILP32 上 8 字节原子存储已是 8 对齐的
 * 事实无法表达）；用本宏在转发点重新声明该承诺。GNU/Clang 支持 typedef
 * 上的 aligned 属性；MSVC 无该告警、也不需要（32 位 x86 的 long long
 * 本就 8 对齐），展开为原类型。 */
#if CXX14_COMPILER_MSVC
# define CXX14_ALIGNED_TYPE(T, n) T
#else
# define CXX14_ALIGNED_TYPE(T, n) T __attribute__((aligned(n)))
#endif

/* ---------------------------------------------------------------------------
 * 1b. MSVC /W4 实例化点告警窗口（归一化，非 MSVC 展开为空）
 * ------------------------------------------------------------------------- */
/* MSVC /W4 会对「库头里定义的模板」产生一批**实例化点/异常规范**专有
 * 告警（C4702 不可达代码、C4244 同型转换、C4121 联合体成员对齐、
 * C4290 忽略异常规范）；这些站点在 GCC/Clang 下无对应告警，且多为
 * MSVC 的模板实例化产物而非库代码缺陷。业务头按「库头不产生 MSVC
 * 告警」边界，在头文件作用域内 push + 定点 disable + pop（非 MSVC
 * 展开为空，不引入平台分支）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_DIAGNOSTIC_PUSH_MSVC() __pragma(warning(push))
# define CXX14_DIAGNOSTIC_POP_MSVC() __pragma(warning(pop))
# define CXX14_DIAGNOSTIC_IGNORE_MSVC(n) __pragma(warning(disable : n))
#else
# define CXX14_DIAGNOSTIC_PUSH_MSVC()
# define CXX14_DIAGNOSTIC_POP_MSVC()
# define CXX14_DIAGNOSTIC_IGNORE_MSVC(n)
#endif

/* ---------------------------------------------------------------------------
 * 1c. over-aligned new 实例化点告警窗口（-Waligned-new）
 *
 * C++17 前全局 new 不保证 over-aligned（alignof(T) > alignof(max_align_t)）对齐：
 * 本库 move 的 heap_dispatch（release() 搬回堆的实例化点）会在用户 TU 实例化。
 * 该告警语义归属「C++98 无 aligned new」的环境级限制（契约 move:33 已登记），
 * 警告位置在库头实例化点，按「库头不产生告警」边界定点抑制。
 *
 * 实测（1.1.8，2026-12-22）：
 * - GCC 15.2.0：`-Wall` 隐含 `-Waligned-new=`，`-Werror` 下在 `new T` 实例化点
 *   报错；`#pragma GCC diagnostic ignored "-Waligned-new"` 被拒绝
 *   （`'-Waligned-new' is not an option that controls warnings`，`-Werror=pragmas`），
 *   仅命令行 `-Wno-aligned-new` 可关 → 库头无法抑制，属用户侧的既有环境限制
 *   （不提供可移植回归测试）。
 * - Clang 22.1.2（本机）与 23.1.8（win11）实测**没有** `-Waligned-new` 选项
 *   （`__has_warning("-Waligned-new")` 为假、`-Waligned-new` 报 unknown warning
 *   option），窗口空展开、严格档不告警；保留 __has_warning 探测以便支持该选项的
 *   Clang/未来版本自动启用（不认识该选项的 Clang 不展开任何 pragma）。
 * - MSVC：对应告警 C4316 由业务头用 CXX14_DIAGNOSTIC_IGNORE_MSVC(4316) 关闭
 *   （move.hpp 既有窗口）。
 * ------------------------------------------------------------------------- */
#if CXX14_COMPILER_CLANG
# if defined(__has_warning)
#  if __has_warning("-Waligned-new")
#   define CXX14_HAS_ALIGNED_NEW_DIAG 1
#  endif
# endif
#endif
#if defined(CXX14_HAS_ALIGNED_NEW_DIAG)
# define CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW() _Pragma("clang diagnostic push")
# define CXX14_DIAGNOSTIC_IGNORE_ALIGNED_NEW() \
	_Pragma("clang diagnostic ignored \"-Waligned-new\"")
# define CXX14_DIAGNOSTIC_POP_ALIGNED_NEW() _Pragma("clang diagnostic pop")
# undef CXX14_HAS_ALIGNED_NEW_DIAG
#else
# define CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW()
# define CXX14_DIAGNOSTIC_IGNORE_ALIGNED_NEW()
# define CXX14_DIAGNOSTIC_POP_ALIGNED_NEW()
#endif

/* ---------------------------------------------------------------------------
 * 2. 类型推导
 * ------------------------------------------------------------------------- */
/* typeof：C++98 无标准写法；GNU 用 __typeof__，MSVC 走 C++11 decltype
 * （MSVC 的 C++14 模式 /std:c++14 一定可用）。表达式/类型实参均可。 */
#if CXX14_COMPILER_MSVC
# define CXX14_TYPEOF(x) decltype(x)
#else
# define CXX14_TYPEOF(x) __typeof__(x)
#endif

/* ---------------------------------------------------------------------------
 * 3. system_header 封装
 * ------------------------------------------------------------------------- */
/* 把本文件剩余内容当系统头处理（只抑制告警，不改语义）。
 * GCC/Clang 支持 "#pragma GCC system_header"；MSVC 无等价物，退化为空。
 * 用法：文件顶部独占一行写 CXX14_SYSTEM_HEADER（宏展开为 pragma 算子）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_SYSTEM_HEADER
#else
# define CXX14_SYSTEM_HEADER _Pragma("GCC system_header")
#endif

#endif // CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
