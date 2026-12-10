#ifndef CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP 1

// cxx14/detail/platform/compiler/traits.hpp —— 编译器能力宏（归一化）
//
// 把「编译器能力判断」集中到 compiler 轴，业务头按归一化能力宏条件化实现；
// 编译器族/版本身份判断只在本轴出现，公共头不写 CXX14_COMPILER_{MSVC,GNU,
// CLANG,OTHER,VERSION}。命名按平台层统一模型：能力宏 CXX14_<FAMILY>_HAS_<CAP>
// 或 CXX14_COMPILER_HAS_<CAP>（业务头白名单形态）。
//
// 能力清单（每项都只由本文件一次推导）：
//   CXX14_HAS_RTTI / CXX14_COMPILER_HAS_RTTI：RTTI 是否开启（MSVC 看 _CPPRTTI，
//     其它看 __GXX_RTTI/_CPPRTTI）。不用 __cpp_rtti：它是编译器/libstdc++ 内建
//     宏，宿主头 #undef 会触发 -Wbuiltin-macro-redefined。
//   CXX14_COMPILER_HAS_EXCEPTIONS：是否开启 C++ 异常（__EXCEPTIONS/_CPPUNWIND）。
//   CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE：成员指针精确探针（把
//     `(对象 .* 成员指针)(实参...)` 放进 sizeof 未求值上下文）是否可用。
//     g++ 4.4.7 报硬错、MSVC 19.51 把正例判 false；GCC>=5 / clang 精确。
//   CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE：上述能力取反的旧兼容名
//     （functional 旧调用方/测试按 defined() 读取）。
//   CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA：`#pragma warning(push/pop/disable:n)`
//     MSVC 方言可用（cl / clang-cl），用于定点抑制 C4180 等 MSVC 专属告警。
//   CXX14_COMPILER_HAS_GNU_SYSTEM_HEADER_PRAGMA：`#pragma GCC system_header`
//     可用（GNU/Clang 族；MSVC 无等价物）。
//   CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA：`#pragma push_macro/pop_macro` 恢复
//     用户宏的档位（与既有实现一致：仅 GNU/Clang 档使用；MSVC 档不启用，
//     语义与迁移前逐字一致）。
//   CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER：形参类型里的依赖表达式
//     SFINAE 判定是否可靠。MSVC 会误判（同表达式放进 trailing return type +
//     decltype 才正确），GCC/Clang 两种写法等价。
//   CXX14_COMPILER_HAS_STRERROR_S：C 运行库提供 strerror_s（MSVC CRT/UCRT；
//     等价错误文本，避免 C4996 deprecated std::strerror 告警）。
//
// 本文件是 compiler 轴后端：允许读编译器原始能力宏（_CPPRTTI/__GXX_RTTI），
// 但族判断统一用 detect.hpp 的归一化宏；业务头/select/ 不出现原始宏。

#include <cxx14/detail/platform/compiler/version.hpp>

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

/* 业务头归一化消费名：旧名保留，供测试与负向测试的 -D 覆盖。 */
#define CXX14_COMPILER_HAS_RTTI CXX14_HAS_RTTI

/* 异常探测不看编译器族（__EXCEPTIONS / _CPPUNWIND）。 */
#if defined(__EXCEPTIONS) || defined(_CPPUNWIND)
# define CXX14_COMPILER_HAS_EXCEPTIONS 1
#else
# define CXX14_COMPILER_HAS_EXCEPTIONS 0
#endif

/* 成员指针精确探针可用性（functional/function.hpp 的 INVOKE 判定档位）：
 * MSVC（含 clang-cl）与真老 GCC（< 5.0，非 clang）用门控-only 保守探针；其余精确。 */
#if CXX14_COMPILER_MSVC || CXX14_COMPILER_GNU_BEFORE_5000
# define CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE 0
#else
# define CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE 1
#endif

/* 旧兼容名（functional 内部按名读取；测试/负向用例可能 -D 覆盖）。
 * 保留迁移前的 -D 覆盖语义：显式定义优先。 */
#ifndef CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE
# if CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE
#  define CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE 0
# else
#  define CXX14_FUNCTIONAL_LVALUE_PROBE_CONSERVATIVE 1
# endif
#endif

/* MSVC 方言的 #pragma warning 封装（C4180 等定点抑制）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA 1
#else
# define CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA 0
#endif

/* `#pragma GCC system_header` 可用档（GNU/Clang）。 */
#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG
# define CXX14_COMPILER_HAS_GNU_SYSTEM_HEADER_PRAGMA 1
#else
# define CXX14_COMPILER_HAS_GNU_SYSTEM_HEADER_PRAGMA 0
#endif

/* `#pragma push_macro/pop_macro` 恢复档（与迁移前一致：仅 GNU/Clang 档启用）。 */
#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG
# define CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA 1
#else
# define CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA 0
#endif

/* 形参类型里依赖表达式 SFINAE 的可靠性（MSVC 需 trailing-return 写法）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER 0
#else
# define CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER 1
#endif

/* C 运行库 strerror_s（MSVC CRT/UCRT）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_COMPILER_HAS_STRERROR_S 1
#else
# define CXX14_COMPILER_HAS_STRERROR_S 0
#endif

#endif // CXX14_DETAIL_PLATFORM_COMPILER_TRAITS_HPP
