// -*- C++ -*-
// cxx14/detail/concurrency/gthread.hpp —— 平台层薄转发层（P1）
//
// 本文件从「探测 + 后端实现一体」改为**只做后端 include 选择**：
//
//   1. 平台探测/归一化宏统一来自 <cxx14/detail/platform/platform.hpp>
//      （旧宏 CXX14_PLATFORM_* / CXX14_GTHREAD_* 语义不变，见
//      detail/platform/detect.hpp）；
//   2. 按归一化宏只 include 一个 OS 后端：
//        CXX14_GTHREAD_PTHREAD → detail/platform/os/posix/gthread.hpp
//        CXX14_GTHREAD_WIN32   → detail/platform/os/win32/gthread.hpp
//        CXX14_GTHREAD_SINGLE  → detail/platform/os/single/gthread.hpp
//   3. 本文件**不实现任何语义**；三套后端对公共头提供同一套 __gthread_* C API
//      （类型/函数名/参数名与 GCC 6.4 bits/gthr*.h 逐字一致）。
//
// 语义边界（P1 前后不变）：
//   * pthread 后端：POSIX/MinGW winpthreads，真实线程原语；
//   * Win32 后端：MSVC 无 <pthread.h>，用 Win32 API 实现的真实线程后端
//     （递归 mutex/绝对时间换算/once 异常重试/读写锁语义见 os/win32/）；
//   * 单线程后端：CXX14_GTHREAD_SINGLE（显式开关，或平台既无 pthread 也无
//     Win32 后端时自动退化）——不包含任何线程系统头，语义为 gthr-single。
//
// 目录职责与 P2a/P2b 的接手约定见 detail/platform/README.md：
//   * 新增/调整 OS 原语只改 detail/platform/os/<name>/gthread.hpp；
//   * 本转发层保持不出现原始宏、系统头、裸属性（P6a platform_guard 约束）；
//   * 旧 include 路径 <cxx14/detail/concurrency/gthread.hpp> 保持不变，
//     公共头与既有测试（concurrency_gthread_test）的包含点不用改。
//
// 该头是 detail 内部实现，不承诺兼容；后续 mutex/condition_variable/thread
// 任务只读使用，应逐行对照各 OS 后端的 `__gthread_*` 命名。

#ifndef _CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP
#define _CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP 1

#include <cxx14/detail/platform/platform.hpp>

#if defined(CXX14_GTHREAD_WIN32)
# include <cxx14/detail/platform/os/win32/gthread.hpp>
#elif defined(CXX14_GTHREAD_PTHREAD)
# include <cxx14/detail/platform/os/posix/gthread.hpp>
#else
# include <cxx14/detail/platform/os/single/gthread.hpp>
#endif

#endif /* _CXX14_DETAIL_CONCURRENCY_GTHREAD_HPP */
