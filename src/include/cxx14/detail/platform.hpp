#ifndef _CXX14_DETAIL_PLATFORM_HPP
#define _CXX14_DETAIL_PLATFORM_HPP 1

// ===========================================================================
// cxx14/detail/platform.hpp —— 旧平台探测头（P1 起为兼容 shim）
//
// 平台层差异优化方案 P1 把平台层拆到 detail/platform/ 目录后，旧 include
// 路径必须继续可用（大量既有实现头按 L5 纪律直接包含本路径）：
//
//     旧：#include <cxx14/detail/platform.hpp>
//     新：#include <cxx14/detail/platform/platform.hpp>   （推荐）
//
// 本文件保留原 guard 名 _CXX14_DETAIL_PLATFORM_HPP，只做转发；两个路径混用时
// guard 保证内容只展开一次。旧宏（CXX14_PLATFORM_POSIX / _WINDOWS /
// CXX14_PLATFORM_HAS_PTHREAD / _HAS_FUTEX / _HAS_CLOCK_GETTIME / _HAS_SYSCALL、
// CXX14_GTHREAD_PTHREAD / _WIN32 / _SINGLE 及各用户覆盖开关）的取值与语义全部
// 保持不变 —— P1 只搬家、不改行为。
//
// 探测边界：原始平台宏现在只出现在 detail/platform/detect.hpp；select/ 与业务
// 头只消费归一化宏/ID 与 platform_traits / platform_backend（见
// detail/platform/README.md）。
// ===========================================================================

#include <cxx14/detail/platform/platform.hpp>

#endif // _CXX14_DETAIL_PLATFORM_HPP
