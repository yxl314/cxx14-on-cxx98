#ifndef _CXX14_DETAIL_EXCEPTION_MSVC_EXCEPTION_HPP
#define _CXX14_DETAIL_EXCEPTION_MSVC_EXCEPTION_HPP 1

// ===========================================================================
// cxx14/detail/exception/msvc_exception.hpp —— 兼容转发（P4b 起）
//
// 平台层差异优化方案 P4b：本头原先承载 MSVC（MS ABI / SEH）后端的全部实现
// （EXCEPTION_RECORD/_ThrowInfo 只读布局与类型解码、公开 exception_ptr 包装、
// current_exception/rethrow_exception/make_exception_ptr、nested_exception 族）。
// P4b 把它收拢到 MSVC EH ABI 后端：
//
//     旧：#include <cxx14/detail/exception/msvc_exception.hpp>
//     新：#include <cxx14/detail/platform/abi/msvc.hpp>
//
// 本文件保留原 guard 名，只做转发；两个路径混用时 guard 保证只展开一次。
// 平台守卫（仅 MSVC + /EH；/EHs- 时 #error；与 Itanium 分支互斥）与
// 兼容命名空间 cxx14::detail::exception::msvc 的别名都随后端文件。
// <cxx14/error/exception.hpp> 的 #if _MSC_VER 接入点不需要改动。
// ===========================================================================

#include <cxx14/detail/platform/abi/msvc.hpp>

#endif // _CXX14_DETAIL_EXCEPTION_MSVC_EXCEPTION_HPP
