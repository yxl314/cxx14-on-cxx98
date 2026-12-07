#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_DIAGNOSTICS_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_DIAGNOSTICS_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/diagnostics.hpp —— 诊断 pragma 封装（P6b 新增）
//
// 平台层差异优化方案 P6b：把「#pragma GCC diagnostic / clang diagnostic 的
// 版本差异」收进 compiler 轴（原分散在 detail/pre47_compat.hpp 与
// detail/ext_shim_end.hpp）。GCC 4.4 没有 diagnostic push/pop，宏退化为空操作。
//
// 本目录是 compiler 轴后端：允许读编译器原始宏/写 pragma；业务头不得模仿。
// ===========================================================================

#include <cxx14/detail/platform/compiler/version.hpp>

#if CXX14_COMPILER_CLANG
# define CXX14_DETAIL_DIAG_PUSH _Pragma("clang diagnostic push")
# define CXX14_DETAIL_DIAG_POP _Pragma("clang diagnostic pop")
# define CXX14_DETAIL_DIAG_IGNORE_CXX11COMPAT \
	_Pragma("clang diagnostic ignored \"-Wc++11-compat\"")
# define CXX14_DETAIL_DIAG_IGNORE_VARIADIC \
	_Pragma("clang diagnostic ignored \"-Wvariadic-macros\"")
#elif CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 4006
# define CXX14_DETAIL_DIAG_PUSH _Pragma("GCC diagnostic push")
# define CXX14_DETAIL_DIAG_POP _Pragma("GCC diagnostic pop")
# define CXX14_DETAIL_DIAG_IGNORE_CXX11COMPAT \
	_Pragma("GCC diagnostic ignored \"-Wc++11-compat\"")
# define CXX14_DETAIL_DIAG_IGNORE_VARIADIC \
	_Pragma("GCC diagnostic ignored \"-Wvariadic-macros\"")
#else
# define CXX14_DETAIL_DIAG_PUSH
# define CXX14_DETAIL_DIAG_POP
# define CXX14_DETAIL_DIAG_IGNORE_CXX11COMPAT
# define CXX14_DETAIL_DIAG_IGNORE_VARIADIC
#endif

#endif // _CXX14_DETAIL_PLATFORM_COMPILER_DIAGNOSTICS_HPP
