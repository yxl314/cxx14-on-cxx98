#ifndef _CXX14_DETAIL_EXCEPTION_ABI_HPP
#define _CXX14_DETAIL_EXCEPTION_ABI_HPP 1

// ===========================================================================
// cxx14/detail/exception/abi.hpp —— 兼容转发（P4b 起）
//
// 平台层差异优化方案 P4b：本头原先承载 Itanium C++ ABI 的**自包含**布局与
// 运行库原型声明（_Unwind_*、__cxa_exception、宿主 libstdc++ exception_ptr
// ABI 入口等）。P4b 把这些 ABI 选择与符号声明收拢到平台层：
//
//     旧：#include <cxx14/detail/exception/abi.hpp>
//     新：平台层内部路径（ABI 后端）
//         #include <cxx14/detail/platform/abi/eh.hpp>      （总选择器）
//         #include <cxx14/detail/platform/abi/itanium.hpp> （Itanium EH 后端）
//         #include <cxx14/detail/platform/abi/msvc.hpp>    （MSVC EH 后端）
//
// 本文件保留原 guard 名，只做转发；两个路径混用时 guard 保证只展开一次。
// 兼容宏 CXX14_HAS_ITANIUM_EH（名字/取值/-D 覆盖语义不变）现在由
// detail/platform/abi/select.hpp 定义，经本头可见——业务头
// <cxx14/error/exception.hpp>、<cxx14/concurrency/future.hpp> 与负向测试
// 不需要改动。cxx14::__cxxabiv1 / cxx14::detail::exception 兼容别名仍由
// Itanium 后端提供，名称与 P4b 前一致。
// ===========================================================================

#include <cxx14/detail/platform/abi/eh.hpp>

#endif // _CXX14_DETAIL_EXCEPTION_ABI_HPP
