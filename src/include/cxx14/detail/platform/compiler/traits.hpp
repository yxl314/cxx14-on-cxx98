#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/traits.hpp —— 编译器能力宏（P4a）
//
// 平台层差异优化方案 P4a：把「编译器能力判断」集中到 compiler 轴。
// 业务头按这些归一化能力宏条件化实现（宏取值口径与 P1 前的
// detail/compiler/compiler.hpp **完全一致**，所有调用点不受影响）：
//
//   CXX14_HAS_ALIGNOF            1 = 可用 CXX14_ALIGNOF(T) 表达式
//   CXX14_HAS_ALIGNAS            1 = 可用 CXX14_ALIGNAS(n) 声明属性
//   CXX14_HAS_BUILTIN_IS_CLASS   1 = 有 __is_class 类内建 trait
//   CXX14_HAS_RTTI               1 = 编译期 RTTI 开启（-frtti / /GR）
//
// 判定口径（沿用旧头）：
//   * ALIGNOF/ALIGNAS/BUILTIN_IS_CLASS：三族已知后端（GNU/Clang/MSVC）均为 1，
//     其它编译器为 0（attributes.hpp 在该情况下仍展开 GNU 拼写，保持旧行为）；
//   * HAS_RTTI：MSVC 看 _CPPRTTI（/GR 默认开、/GR- 关）；其它看 __GXX_RTTI
//     或 _CPPRTTI（clang-cl 也走 _CPPRTTI）。不用 __cpp_rtti：它是编译器/
//     libstdc++ 内建宏，宿主头 #undef 会触发 -Wbuiltin-macro-redefined。
//
// 本文件是 compiler 轴后端：允许读编译器原始能力宏（_CPPRTTI/__GXX_RTTI），
// 但族判断统一用 detect.hpp 的归一化宏；业务头/select/ 不出现原始宏。
// ===========================================================================

#include <cxx14/detail/platform/compiler/version.hpp>

/* 对齐/类型 trait 内建：三族已知后端都可用不同拼写表达。 */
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

/* RTTI 是否开启：见文件头口径。 */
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


/* ---------------------------------------------------------------------------
 * 业务头归一化消费名（P6b）。能力事实仍在本后端按原始能力宏探测；业务头不再
 * 直接写 CXX14_HAS_* 能力分支（P6a platform_guard 规则 R5），改消费本节名字：
 *
 *   CXX14_COMPILER_HAS_RTTI              = CXX14_HAS_RTTI
 *   CXX14_COMPILER_HAS_ALIGNOF           = CXX14_HAS_ALIGNOF
 *   CXX14_COMPILER_HAS_ALIGNAS           = CXX14_HAS_ALIGNAS
 *   CXX14_COMPILER_HAS_BUILTIN_IS_CLASS  = CXX14_HAS_BUILTIN_IS_CLASS
 *   CXX14_COMPILER_HAS_EXCEPTIONS        异常开启（GCC/Clang __EXCEPTIONS，
 *                                        MSVC /EH 的 _CPPUNWIND）
 *
 * 旧名保留：测试/历史调用方（含负向测试的 -D 覆盖）继续可用。
 * ------------------------------------------------------------------------- */
#define CXX14_COMPILER_HAS_RTTI             CXX14_HAS_RTTI
#define CXX14_COMPILER_HAS_ALIGNOF          CXX14_HAS_ALIGNOF
#define CXX14_COMPILER_HAS_ALIGNAS          CXX14_HAS_ALIGNAS
#define CXX14_COMPILER_HAS_BUILTIN_IS_CLASS CXX14_HAS_BUILTIN_IS_CLASS

#if defined(__EXCEPTIONS) || defined(_CPPUNWIND)
# define CXX14_COMPILER_HAS_EXCEPTIONS 1
#else
# define CXX14_COMPILER_HAS_EXCEPTIONS 0
#endif

#endif // _CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP
