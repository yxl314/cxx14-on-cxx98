#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_BUILTINS_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_BUILTINS_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/builtins.hpp —— 内建函数/分支提示适配（P4a）
//
// 平台层差异优化方案 P4a：GNU/Clang 的 __builtin_* 与 __has_builtin 探测在
// MSVC 上的等价物集中在本文件。宏名/展开值/退化语义与 P1 前的
// detail/compiler/compiler.hpp **逐字一致**（所有调用点不受影响）。
//
//   __has_builtin(x)               GCC 10+/Clang 透传；MSVC 19.51 未定义 → 0
//   __builtin_expect(x, c)         MSVC → (x)（无分支提示）
//   __builtin_unreachable()        MSVC → __assume(0)
//   __builtin_abort()              MSVC → std::abort()
//   __builtin_memset/ceil          MSVC → std::memset/std::ceil
//   __builtin_constant_p(x)        MSVC → 0
//   __builtin_clz/clzl/ctzl/popcountl  MSVC → 内联循环（见文件末）
//
// 使用约定（沿用旧头）：
//   1) 使用前后不要再手写 __builtin_*；改用这里的宏，这样新增编译器后端只改
//      平台层 compiler 轴。
//   2) 宏名统一 CXX14_ 前缀；CXX14_BUILTIN_* 一律为「函数式宏」。
//   3) 本文件不定义 C++ 类型/函数接口（MSVC 分支的 C 库头与其辅助函数只为给
//      宏提供等价实现），对 C++98 调用方无侵入。
//   4) 不覆盖/不清理宿主宏；MSVC 分支需要 <cstring>/<cmath>/<cstdlib> 提供
//      memset/ceil/abort，故在这些后端上多拉三个 C 标准头（GNU 分支零额外
//      依赖，保持 C++98 老环境干净）。
//   5) CXX14_HAS_BUILTIN 用 #ifndef 保护：atomic/atomic.hpp 也定义了同名宏，
//      两者共存时以先出现者为准（token 一致时重定义也合法）。
// ===========================================================================

#include <cxx14/detail/platform/compiler/version.hpp>

/* ---------------------------------------------------------------------------
 * 1. CXX14_HAS_BUILTIN(x)：与 GCC/Clang 的 __has_builtin 对齐的统一探测入口
 * ------------------------------------------------------------------------- */
#ifndef CXX14_HAS_BUILTIN
# if defined(__has_builtin)
#  define CXX14_HAS_BUILTIN(x) __has_builtin(x)
# else
#  define CXX14_HAS_BUILTIN(x) 0
# endif
#endif

/* ---------------------------------------------------------------------------
 * 2. 分支预测 / 可达性 / 推断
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
 * 3. 常用 __builtin_* 的跨后端等价物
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

#endif // _CXX14_DETAIL_PLATFORM_COMPILER_BUILTINS_HPP
