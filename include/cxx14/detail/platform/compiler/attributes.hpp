#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/attributes.hpp —— 声明/类型属性与语法扩展（P4a）
//
// 平台层差异优化方案 P4a：GNU 属性语法在 MSVC 上的等价物集中在本文件。
// 宏名/展开值/放置位置与 P1 前的 detail/compiler/compiler.hpp **逐字一致**
// （所有调用点不受影响）；旧 detail/compiler/compiler.hpp 兼容转发已在 P6b 删除。
//
//     GNU/Clang                          MSVC 19.51
//     __attribute__((aligned(N)))        __declspec(align(N))
//     __alignof__(T)                     __alignof(T)
//     __attribute__((noreturn))          __declspec(noreturn)
//     __attribute__((always_inline))     __forceinline
//     __attribute__((noinline))          __declspec(noinline)
//     __attribute__((pure/const))        （无等价；空）
//     __attribute__((unused/may_alias))  （无等价；空）
//     __extension__                      （空）
//     __typeof__(x)                      decltype(x)（C++11 起）
//     _Pragma("...") / #pragma GCC ...   __pragma(...)
//
// 位置约定（每个宏只有一种合法位置，调用点按此摆放）：
//   CXX14_ALIGNAS(n)          放在 struct/class/union 关键字之后、名字之前；
//   CXX14_ALIGNOF(type)       alignof 表达式；
//   CXX14_NORETURN            声明说明符前缀；
//   CXX14_FORCE_INLINE        声明说明符前缀（GNU 展开含 inline 关键字）；
//   CXX14_NOINLINE            声明说明符前缀；
//   CXX14_PURE / CXX14_CONST  声明尾部属性（GNU）；MSVC 空；
//   CXX14_ATTRIBUTE_UNUSED    声明尾部；
//   CXX14_ATTRIBUTE_MAY_ALIAS 成员声明尾部；
//   CXX14_ATTRIBUTE_WEAK      声明前缀（GNU）；MSVC 空（无 weak 语义）；
//   CXX14_EXTENSION           GNU 扩展语句前缀（压 -pedantic 告警）；MSVC 空；
//   CXX14_TYPEOF(x)           类型/表达式推导；
//   CXX14_PRAGMA(x)           pragma 算子；
//   CXX14_SYSTEM_HEADER       文件顶部独占一行（把本文件当系统头）。
//
// 业务头纪律（P4a 起，P6a platform_guard 机器校验）：不允许新增裸
// __attribute__ / __declspec / _MSC_VER；一律使用本文件的 CXX14_* 宏。
// 本目录是 compiler 轴后端：允许 GNU/MSVC 属性拼写与编译器原始宏。
// ===========================================================================

#include <cxx14/detail/platform/detect.hpp>

/* ---------------------------------------------------------------------------
 * 1. 声明/类型属性
 * ------------------------------------------------------------------------- */
#if CXX14_COMPILER_MSVC

# define CXX14_ALIGNAS(n) __declspec(align(n))
# define CXX14_ALIGNOF(T) __alignof(T)
/* 表达式版对齐（见下面 GNU 分支同名宏说明；MSVC 的 __alignof 接受表达式）。 */
# define CXX14_ALIGNOF_OBJ(x) __alignof(x)
# define CXX14_NORETURN __declspec(noreturn)
# define CXX14_NOINLINE __declspec(noinline)
# define CXX14_FORCE_INLINE __forceinline
# define CXX14_ATTRIBUTE_UNUSED
# define CXX14_ATTRIBUTE_MAY_ALIAS
# define CXX14_ATTRIBUTE_WEAK
# define CXX14_PURE
# define CXX14_CONST

#else /* GNU / Clang（以及其它支持 GNU 属性语法的后端） */

# define CXX14_ALIGNAS(n) __attribute__((aligned(n)))

/* AUD-002：C++98 无 alignof，GNU/Clang 的 `__alignof__` 在 **C++98 模式**
 * 返回“首选对齐”（preferred alignment）：i386 SysV 上 double / long long
 * 等 8 字节标量的首选对齐是 8，而 C++11 alignof / ABI 布局对齐是 4
 * （-m32 下 cxx14::alignment_of<double>=8 vs std=4，差分测试 FAIL）。
 * 用“char 前缀 + T 成员”的探针结构体反推 ABI 布局对齐：成员偏移 ==
 * alignof(T)，结构体自身对齐 == max(1, alignof(T)) == alignof(T)。该式由
 * 编译器实际布局决定，-malign-double、显式 aligned 属性、i386 Windows ABI
 * （double 对齐 8）等目标差异自动正确；同一表达式在 GCC 4.4.7 / GCC 15 /
 * Clang 18 上均为常量表达式。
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

/* 表达式版对齐查询（GNU/Clang 的 __alignof__ 也接受表达式实参）。
 * AUD-002 之后 CXX14_ALIGNOF 在 i386 上改为按 ABI 对齐的探针结构体求值，
 * 只接受**类型**实参；原子后端构造 __atomic_is_lock_free 的“最小对齐指针”
 * 提示时传的是成员表达式（`_M_i`），故单独保留表达式口径，语义与值都
 * 保持 AUD-002 之前完全一致（不参与 alignment_of 的 C++14 等价性）。 */
# define CXX14_ALIGNOF_OBJ(x) __alignof__(x)

# define CXX14_NORETURN __attribute__((noreturn))
# define CXX14_NOINLINE __attribute__((noinline))
# define CXX14_FORCE_INLINE inline __attribute__((always_inline))
# define CXX14_ATTRIBUTE_UNUSED __attribute__((unused))
# define CXX14_ATTRIBUTE_MAY_ALIAS __attribute__((__may_alias__))
# define CXX14_ATTRIBUTE_WEAK __attribute__((weak))
# define CXX14_PURE __attribute__((pure))
# define CXX14_CONST __attribute__((const))

#endif

/* ---------------------------------------------------------------------------
 * 2. 语法扩展占位与类型推导
 * ------------------------------------------------------------------------- */
/* __extension__：压 -pedantic 对 GNU 扩展语法（long long 等）的告警。 */
#if CXX14_COMPILER_MSVC
# define CXX14_EXTENSION
#else
# define CXX14_EXTENSION __extension__
#endif

/* typeof：C++98 无标准写法；GNU 用 __typeof__，MSVC 走 C++11 decltype
 * （MSVC 的 C++14 模式 /std:c++14 一定可用）。表达式/类型实参均可。 */
#if CXX14_COMPILER_MSVC
# define CXX14_TYPEOF(x) decltype(x)
#else
# define CXX14_TYPEOF(x) __typeof__(x)
#endif

/* ---------------------------------------------------------------------------
 * 3. pragma 封装
 * ------------------------------------------------------------------------- */
#if CXX14_COMPILER_MSVC
/* MSVC 的 _Pragma 支持因版本而异，统一用 __pragma（19.x 全支持）。 */
# define CXX14_PRAGMA(x) __pragma(x)
#else
/* 标准惯用法：_Pragma(#x) 把 token 串转成 pragma 字符串。 */
# define CXX14_PRAGMA(x) _Pragma(#x)
#endif

/* 把本文件剩余内容当系统头处理（只抑制告警，不改语义）。
 * GCC/Clang 支持 "#pragma GCC system_header"；MSVC 无等价物，退化为空。
 * 用法：文件顶部独占一行写 CXX14_SYSTEM_HEADER（宏展开为 pragma 算子）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_SYSTEM_HEADER
#else
# define CXX14_SYSTEM_HEADER _Pragma("GCC system_header")
#endif

#endif // _CXX14_DETAIL_PLATFORM_COMPILER_ATTRIBUTES_HPP
