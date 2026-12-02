#ifndef _CXX14_DETAIL_PLATFORM_ABI_EH_HPP
#define _CXX14_DETAIL_PLATFORM_ABI_EH_HPP 1

// ===========================================================================
// cxx14/detail/platform/abi/eh.hpp —— 异常 ABI 接口（P1 占位）
//
// 平台层差异优化方案 P1：本文件是 P4b 的异常 ABI 接口占位。P1 不定义任何
// 符号/类型，也不改变现有行为 —— 现有实现仍在
// detail/exception/abi.hpp 与 detail/exception/msvc_exception.hpp。
//
// P4b 负责把 Itanium EH / MSVC EH / MinGW32 thiscall / i386 stdcall /
// Mach-O/PE 符号前缀等既有修复收拢到本目录，并把**操作**分发到
// select/exception_ops.hpp 的 exception_ptr_ops<id> 特化。
//
// 边界（方案 §4）：只收敛 ABI 结构与符号，不改 cxx14::exception_ptr 的公开
// 布局/ABI；abi 事实由 detect.hpp 的 CXX14_ABI_* 归一化宏给出。
//
// 本目录是后端轴：允许原始 ABI 宏、系统头、裸属性与符号声明。
// ===========================================================================

#endif // _CXX14_DETAIL_PLATFORM_ABI_EH_HPP
