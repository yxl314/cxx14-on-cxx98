#ifndef _CXX14_DETAIL_PLATFORM_ABI_EH_HPP
#define _CXX14_DETAIL_PLATFORM_ABI_EH_HPP 1

// ===========================================================================
// cxx14/detail/platform/abi/eh.hpp —— 异常 ABI 总选择器（P1 占位 → P4b 实现）
//
// 平台层差异优化方案 P4b：异常 ABI 的**唯一选择点**。按 ABI 归一化事实
// （abi/select.hpp，来自 detect.hpp）只 include 一个 ABI 后端：
//
//   CXX14_HAS_ITANIUM_EH == 1                     → abi/itanium.hpp
//   CXX14_ABI_MSVC == 1 且 /EH 开档（CXX14_HAS_MSVC_EH） → abi/msvc.hpp
//   其它（未知 ABI / Itanium 族 -fno-exceptions / MSVC /EHs-）→ 不 include
//   任何后端：exception_ptr / nested_exception 族由业务头按旧兼容宏诚实降级，
//   abi/select.hpp 的宏仍可用。
//
// 两种后端的职责划分（P4b 收拢后）：
//   * abi/itanium.hpp：Itanium C++ ABI 的 _Unwind/__cxa_* 布局与运行库原型、
//     primary exception class、引用计数/类型查询辅助、宿主 libstdc++ C++11
//     ABI 入口声明（符号前缀/调用约定差异走 abi/symbols.hpp）；公开
//     exception_ptr 类本体仍在业务头 <cxx14/error/exception.hpp>（不改变公开
//     布局/ABI），本后端通过 cxx14::__cxxabiv1 / detail::exception 兼容别名
//     为其提供原语。
//   * abi/msvc.hpp：MS EH（SEH）的 EXCEPTION_RECORD/_ThrowInfo/_CatchableType
//     只读布局与动态类型解码、委托宿主 std::exception_ptr 的公开 exception_ptr
//     类本体与 nested_exception 族、exception_ptr ABI 原语。
//
// 兼容转发：
//   <cxx14/detail/exception/abi.hpp>            → 本头
//   <cxx14/detail/exception/msvc_exception.hpp> → abi/msvc.hpp
//
// 本目录是 ABI 后端，允许原始宏/系统头/裸属性；本头自身只做选择。
// ===========================================================================

#include <cxx14/detail/platform/abi/select.hpp>

#if CXX14_HAS_ITANIUM_EH

#include <cxx14/detail/platform/abi/itanium.hpp>

#elif CXX14_HAS_MSVC_EH

#include <cxx14/detail/platform/abi/msvc.hpp>

#endif

#endif // _CXX14_DETAIL_PLATFORM_ABI_EH_HPP
