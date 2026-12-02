#ifndef _CXX14_DETAIL_COMPILER_COMPILER_HPP
#define _CXX14_DETAIL_COMPILER_COMPILER_HPP 1

// ===========================================================================
// cxx14/detail/compiler/compiler.hpp —— 编译器设施统一封装（MSVC / GNU 共用）
//
// 目的
//   本库主体是「C++14 语义、C++98 语法」的移植：源码大量直接使用 GCC/Clang
//   扩展（__attribute__ / __builtin_* / __typeof__ / __alignof__ / __extension__
//   / #pragma GCC ...）。MSVC 19.51（VS2022，x64/x86，/std:c++14）没有这些
//   拼写，但每项都有等价设施：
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
//     __builtin_expect(x, c)             CXX14_BUILTIN_EXPECT -> (x)
//     __builtin_unreachable()            __assume(0)
//     __builtin_abort()                  abort()（<cstdlib>）
//     __builtin_memset/ceil              std::memset/std::ceil
//     __builtin_clz/clzl/popcountl/ctzl  内联循环（见文件末）
//     __builtin_constant_p(x)            0
//     __has_builtin(x)                   （19.51 未定义；CXX14_HAS_BUILTIN -> 0）
//
// 使用约定
//   1) 本头是 detail 内部设施，不承诺 ABI/接口兼容；只允许库头包含。
//   2) 使用前后**不要**再手写 __attribute__/__builtin_*；改用这里的宏，这样
//      新增编译器后端只改这一个文件。
//   3) 宏名统一 CXX14_ 前缀；个别带 CXX14_DETAIL_ 前缀的只在编译期折叠用。
//   4) 本头不定义任何 C++ 类型/函数接口（MSVC 分支的 C 库头与其辅助函数只为
//      给宏提供等价实现），对 C++98 调用方无侵入。
//   5) 不覆盖/不清理宿主宏；MSVC 分支需要 <cstring>/<cmath>/<cstdlib> 提供
//      memset/ceil/abort，故在这些后端上多拉三个 C 标准头（GNU 分支零额外
//      依赖，保持 C++98 老环境干净）。
// ===========================================================================

/* ---------------------------------------------------------------------------
 * 1. 编译器族探测
 * ------------------------------------------------------------------------- */
#if defined(_MSC_VER)
# define CXX14_COMPILER_MSVC 1
#elif defined(__clang__)
# define CXX14_COMPILER_MSVC 0
#else
# define CXX14_COMPILER_MSVC 0
#endif

#if defined(__clang__)
# define CXX14_COMPILER_CLANG 1
#else
# define CXX14_COMPILER_CLANG 0
#endif

/* 注意：clang 同时定义 __GNUC__；判定 GNU 后端时要排除 clang。 */
#if defined(__GNUC__) && !defined(__clang__)
# define CXX14_COMPILER_GNU 1
#else
# define CXX14_COMPILER_GNU 0
#endif

/* 是否属于本库已适配的三族后端（GNU/Clang/MSVC）。 */
#if CXX14_COMPILER_MSVC || CXX14_COMPILER_CLANG || CXX14_COMPILER_GNU
# define CXX14_COMPILER_KNOWN 1
#else
# define CXX14_COMPILER_KNOWN 0
#endif

/* 版本号：GNU/Clang 折算成 主*1000+次；MSVC 直接用 _MSC_VER。 */
#if CXX14_COMPILER_MSVC
# define CXX14_COMPILER_VERSION _MSC_VER
#elif CXX14_COMPILER_CLANG
# define CXX14_COMPILER_VERSION (__clang_major__ * 1000 + __clang_minor__)
#elif CXX14_COMPILER_GNU
# define CXX14_COMPILER_VERSION (__GNUC__ * 1000 + __GNUC_MINOR__)
#else
# define CXX14_COMPILER_VERSION 0
#endif

/* ---------------------------------------------------------------------------
 * 2. 能力探测（供条件编译用；不是接口）
 * ------------------------------------------------------------------------- */
/* GNU 风格 type attribute + 类型/表达式 alignof：三族都可用不同拼写表达。 */
#if CXX14_COMPILER_KNOWN
# define CXX14_HAS_ALIGNOF 1
# define CXX14_HAS_ALIGNAS 1
#else
# define CXX14_HAS_ALIGNOF 0
# define CXX14_HAS_ALIGNAS 0
#endif

/* 类型 trait 内建（__is_class 等）：GNU 4.4+ / Clang / MSVC 19.x 均有。 */
#if CXX14_COMPILER_KNOWN
# define CXX14_HAS_BUILTIN_IS_CLASS 1
#else
# define CXX14_HAS_BUILTIN_IS_CLASS 0
#endif

/* RTTI 是否开启：GCC/Clang 用 __GXX_RTTI（clang-cl 另有 _CPPRTTI），
 * MSVC 用 _CPPRTTI（/GR，默认开启；/GR- 关闭）。typeid 相关代码据此条件化。 */
#if CXX14_COMPILER_MSVC
# if defined(_CPPRTTI)
#  define CXX14_HAS_RTTI 1
# else
#  define CXX14_HAS_RTTI 0
# endif
#elif defined(__GXX_RTTI) || defined(_CPPRTTI)
# define CXX14_HAS_RTTI 1
#else
# define CXX14_HAS_RTTI 0
#endif

/* CXX14_HAS_BUILTIN(x)：与 GCC/Clang 的 __has_builtin 对齐的统一探测入口。
 *   - GCC 10+ / Clang：透传 __has_builtin；
 *   - 其它（含 MSVC 19.51，实测未定义 __has_builtin）：恒 0。
 * 注：atomic/atomic.hpp 也定义了同名宏；这里的 #ifndef 保证两者共存时以
 * 先出现者为准（token 一致时重定义也合法，不会告警）。 */
#ifndef CXX14_HAS_BUILTIN
# if defined(__has_builtin)
#  define CXX14_HAS_BUILTIN(x) __has_builtin(x)
# else
#  define CXX14_HAS_BUILTIN(x) 0
# endif
#endif

/* ---------------------------------------------------------------------------
 * 3. 声明/类型属性
 *
 * 位置约定（每个宏只有一种合法位置，调用点按此摆放）：
 *   CXX14_ALIGNAS(n)          放在 struct/class/union 关键字之后、名字之前；
 *   CXX14_ALIGNOF(type)       alignof 表达式；
 *   CXX14_NORETURN            声明说明符前缀；
 *   CXX14_FORCE_INLINE        声明说明符前缀（GNU 展开含 inline 关键字）；
 *   CXX14_NOINLINE            声明说明符前缀；
 *   CXX14_PURE / CXX14_CONST  声明尾部属性（GNU）；MSVC 空；
 *   CXX14_ATTRIBUTE_UNUSED    声明尾部；
 *   CXX14_ATTRIBUTE_MAY_ALIAS 成员声明尾部；
 *   CXX14_ATTRIBUTE_WEAK      声明前缀（GNU）；MSVC 空（无 weak 语义）。
 * ------------------------------------------------------------------------- */
#if CXX14_COMPILER_MSVC

# define CXX14_ALIGNAS(n) __declspec(align(n))
# define CXX14_ALIGNOF(T) __alignof(T)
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
# define CXX14_ALIGNOF(T) __alignof__(T)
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
 * 4. 语法扩展占位与类型推导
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
 * 5. pragma 封装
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

/* ---------------------------------------------------------------------------
 * 6. 分支预测 / 可达性 / 推断
 * ------------------------------------------------------------------------- */
#if CXX14_COMPILER_MSVC
# define CXX14_LIKELY(x) (x)
# define CXX14_UNLIKELY(x) (x)
# define CXX14_BUILTIN_EXPECT(x, c) (x)
# define CXX14_ASSUME(c) __assume(c)
# define CXX14_UNREACHABLE() __assume(0)
#else
# define CXX14_LIKELY(x) __builtin_expect(!!(x), 1)
# define CXX14_UNLIKELY(x) __builtin_expect(!!(x), 0)
# define CXX14_BUILTIN_EXPECT(x, c) __builtin_expect((x), (c))
# define CXX14_ASSUME(c) ((void)0)
# if CXX14_COMPILER_CLANG || (CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 4005)
#  define CXX14_UNREACHABLE() __builtin_unreachable()
# else
/* GCC 4.4 没有 __builtin_unreachable；退化为 trap（语义同为不返回）。 */
#  define CXX14_UNREACHABLE() __builtin_trap()
# endif
#endif

/* ---------------------------------------------------------------------------
 * 7. 常用 __builtin_* 的跨后端等价物
 *
 * 调用点原本是 __builtin_xxx(...)（GCC/Clang 内建）。MSVC 走标准库/内联兜底，
 * 语义保持「同一结果」；性能可接受的退化优先于不可编译。
 * ------------------------------------------------------------------------- */
#if CXX14_COMPILER_MSVC
# include <cstring> /* std::memset */
# include <cmath>   /* std::ceil   */
# include <cstdlib> /* std::abort  */

# define CXX14_BUILTIN_ABORT() ::std::abort()
# define CXX14_BUILTIN_MEMSET(p, v, n) ::std::memset((p), (v), (n))
# define CXX14_BUILTIN_CEIL(x) ::std::ceil((x))
# define CXX14_BUILTIN_CONSTANT_P(x) 0

namespace cxx14
{
namespace detail
{
/* MSVC 无 __builtin_clz 族：给 libstdc++ 等价语义的内联兜底（0 输入按位宽
   返回，与 GCC 的 UB 不同——本库调用点都保证输入非 0）。 */
namespace compiler_port
{

inline int
clz32(unsigned int __x)
{
	if (__x == 0)
	{
		return 32;
	}
	int __n = 0;
	for (unsigned int __m = 1u << 31; (__x & __m) == 0; __m >>= 1)
	{
		++__n;
	}
	return __n;
}

inline int
ctz32(unsigned int __x)
{
	if (__x == 0)
	{
		return 32;
	}
	int __n = 0;
	for (unsigned int __m = 1u; (__x & __m) == 0; __m <<= 1)
	{
		++__n;
	}
	return __n;
}

inline int
popcount32(unsigned int __x)
{
	int __n = 0;
	while (__x != 0)
	{
		__n += static_cast<int>(__x & 1u);
		__x >>= 1;
	}
	return __n;
}

} // namespace compiler_port
} // namespace detail
} // namespace cxx14

# define CXX14_BUILTIN_CLZ(x) ::cxx14::detail::compiler_port::clz32(static_cast<unsigned int>(x))
# define CXX14_BUILTIN_CLZL(x) ::cxx14::detail::compiler_port::clz32(static_cast<unsigned int>(x))
# define CXX14_BUILTIN_CTZL(x) ::cxx14::detail::compiler_port::ctz32(static_cast<unsigned int>(x))
# define CXX14_BUILTIN_POPCOUNTL(x) ::cxx14::detail::compiler_port::popcount32(static_cast<unsigned int>(x))
#else
# define CXX14_BUILTIN_ABORT() __builtin_abort()
# define CXX14_BUILTIN_MEMSET(p, v, n) __builtin_memset((p), (v), (n))
# define CXX14_BUILTIN_CEIL(x) __builtin_ceil((x))
# define CXX14_BUILTIN_CONSTANT_P(x) __builtin_constant_p(x)
# define CXX14_BUILTIN_CLZ(x) __builtin_clz(x)
# define CXX14_BUILTIN_CLZL(x) __builtin_clzl(x)
# define CXX14_BUILTIN_CTZL(x) __builtin_ctzl(x)
# define CXX14_BUILTIN_POPCOUNTL(x) __builtin_popcountl(x)
#endif

#endif // _CXX14_DETAIL_COMPILER_COMPILER_HPP
