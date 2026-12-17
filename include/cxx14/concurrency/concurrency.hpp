// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <shared_mutex>、bits/std_mutex.h、<mutex>、<condition_variable>、<thread>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//
// -*- C++ -*-
// cxx14/concurrency/concurrency.hpp —— 并发模块聚合头。
//
// 组成（消费者只应包含本聚合头或伞头 <cxx14/cxx14.hpp>）：
//   mutex.hpp              mutex / recursive_mutex / timed_mutex /
//                          recursive_timed_mutex / lock_guard / unique_lock /
//                          once_flag / call_once / lock / try_lock
//   shared_mutex.hpp       shared_timed_mutex / shared_lock（C++14 <shared_mutex>；
//                          无 timed 平台退化见该头 B 边界注释）
//   condition_variable.hpp condition_variable / condition_variable_any / cv_status /
//                          notify_all_at_thread_exit
//   thread.hpp             thread / thread::id / this_thread / hash<thread::id>
//
// 来源：GCC 6.4 libstdc++ <mutex> + bits/std_mutex.h、<condition_variable>、<thread>
// 的 C++14 分支（C++98 改造，详见各细头与 docs/cxx14差分-04-并发套件.md）。
// 装配顺序：mutex -> condition_variable -> thread（cv 的 wait 依赖
// unique_lock<mutex>；thread 依赖 chrono/gthread）。

#ifndef CXX14_CONCURRENCY_CONCURRENCY_HPP
#define CXX14_CONCURRENCY_CONCURRENCY_HPP 1

#include <cxx14/concurrency/mutex.hpp>
#include <cxx14/concurrency/shared_mutex.hpp>
#include <cxx14/concurrency/condition_variable.hpp>
#include <cxx14/concurrency/thread.hpp>
#include <cxx14/concurrency/future.hpp>

#endif // CXX14_CONCURRENCY_CONCURRENCY_HPP
