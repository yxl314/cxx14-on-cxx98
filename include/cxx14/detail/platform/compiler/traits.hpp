#ifndef CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP 1

// cxx14/detail/platform/compiler/traits.hpp —— 编译器能力宏
//
// 把「编译器能力判断」集中到 compiler 轴，业务头按归一化能力宏条件化实现：
//   CXX14_HAS_ALIGNOF / CXX14_HAS_ALIGNAS / CXX14_HAS_BUILTIN_IS_CLASS：
//     三族已知后端（GNU/Clang/MSVC）为 1，其它编译器为 0；
//   CXX14_HAS_RTTI：MSVC 看 _CPPRTTI（/GR 默认开、/GR- 关），其它看
//     __GXX_RTTI/_CPPRTTI（clang-cl 也走后者）。不用 __cpp_rtti：它是编译器/
//     libstdc++ 内建宏，宿主头 #undef 会触发 -Wbuiltin-macro-redefined。
//
// 本文件是 compiler 轴后端：允许读编译器原始能力宏（_CPPRTTI/__GXX_RTTI），
// 但族判断统一用 detect.hpp 的归一化宏；业务头/select/ 不出现原始宏。

#include <cxx14/detail/platform/compiler/version.hpp>

#if CXX14_COMPILER_KNOWN
# define CXX14_HAS_ALIGNOF 1
#else
# define CXX14_HAS_ALIGNOF 0
#endif

#if CXX14_COMPILER_KNOWN
# define CXX14_HAS_ALIGNAS 1
#else
# define CXX14_HAS_ALIGNAS 0
#endif

/* 类型 trait 内建（__is_class 等）：GNU 4.4+ / Clang / MSVC 19.x 均有。 */
#if CXX14_COMPILER_KNOWN
# define CXX14_HAS_BUILTIN_IS_CLASS 1
#else
# define CXX14_HAS_BUILTIN_IS_CLASS 0
#endif

/* RTTI 是否开启。 */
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


/* 业务头归一化消费名：业务头不再直接写 CXX14_HAS_* 分支；旧名保留，供测试
 * 与负向测试的 -D 覆盖。异常探测不看编译器族（__EXCEPTIONS / _CPPUNWIND）。 */
#define CXX14_COMPILER_HAS_RTTI             CXX14_HAS_RTTI
#define CXX14_COMPILER_HAS_ALIGNOF          CXX14_HAS_ALIGNOF
#define CXX14_COMPILER_HAS_ALIGNAS          CXX14_HAS_ALIGNAS
#define CXX14_COMPILER_HAS_BUILTIN_IS_CLASS CXX14_HAS_BUILTIN_IS_CLASS

#if defined(__EXCEPTIONS) || defined(_CPPUNWIND)
# define CXX14_COMPILER_HAS_EXCEPTIONS 1
#else
# define CXX14_COMPILER_HAS_EXCEPTIONS 0
#endif

#endif // CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP
