#ifndef _CXX14_DETAIL_COMPILER_COMPILER_HPP
#define _CXX14_DETAIL_COMPILER_COMPILER_HPP 1

// ===========================================================================
// cxx14/detail/compiler/compiler.hpp —— 旧编译器设施头（P4a 起为兼容转发层）
//
// 平台层差异优化方案 P4a 把编译器差异收进
// detail/platform/compiler/（version / traits / attributes / builtins / 总伞头）
// 之后，旧 include 路径必须继续可用（大量既有实现头按 L5 纪律直接包含本路径）：
//
//     旧：#include <cxx14/detail/compiler/compiler.hpp>
//     新：#include <cxx14/detail/platform/compiler/compiler.hpp>   （推荐）
//
// 本文件保留原 guard 名 _CXX14_DETAIL_COMPILER_COMPILER_HPP，只做转发；
// **不保留重复定义**。宏名/展开值/放置位置、CXX14_COMPILER_*、CXX14_HAS_*、
// CXX14_ALIGNAS/ALIGNOF/NORETURN/ATTRIBUTE_*/EXTENSION/TYPEOF/PRAGMA/
// SYSTEM_HEADER、CXX14_LIKELY/UNLIKELY/ASSUME/UNREACHABLE、CXX14_BUILTIN_*
// 全部保持不变，旧调用点无需修改；新旧路径混用时 guard 保证只展开一次。
//
// 业务头纪律（P4a 起）：不允许新增裸 __attribute__ / __declspec / _MSC_VER；
// 一律使用 detail/platform/compiler/ 提供的归一化宏。
// ===========================================================================

#include <cxx14/detail/platform/compiler/compiler.hpp>

#endif // _CXX14_DETAIL_COMPILER_COMPILER_HPP
