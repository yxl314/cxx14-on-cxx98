// -*- C++ -*-
// cxx14/detail/platform/os/win32/gthread.hpp —— Win32 gthread 后端（P1 转发占位）
//
// 平台层 P1：本文件由 detail/concurrency/gthread.hpp 在选中
// CXX14_GTHREAD_WIN32 时包含（薄转发层只做 include 选择，不实现语义）。
//
// P1 状态：Win32 真实线程后端（__gthread_* 原语、读写锁、绝对时间换算、
// once 异常重试语义）目前仍在旧路径 detail/concurrency/win32_thread.hpp，
// 本文件先原样转发以保证行为不变。后续 P2b 在**本目录**（os/win32/）内实现
// Win32 gthread 原语与 wait_address（WaitOnAddress 或事件/condvar 回退），
// 完成后把旧文件降级为转发/删除由 P6b 整合时处理；P1 不移动 38KB 实现，
// 避免与 P2a/P2b 的写范围冲突。
//
// 本目录是 OS 后端轴：允许原始平台宏、系统头（<windows.h> 等）与内建；
// 业务头/select/ 不得模仿。

#ifndef _CXX14_DETAIL_PLATFORM_OS_WIN32_GTHREAD_HPP
#define _CXX14_DETAIL_PLATFORM_OS_WIN32_GTHREAD_HPP 1

/* P2b will implement the backend here; P1 forwards to the existing one. */
#include <cxx14/detail/concurrency/win32_thread.hpp>

#endif // _CXX14_DETAIL_PLATFORM_OS_WIN32_GTHREAD_HPP
