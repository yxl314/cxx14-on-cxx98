// -*- C++ -*-
// cxx14/concurrency/concurrency.hpp —— 并发模块聚合头。
//
// 组成（两级公开面纪律）：
//   <cxx14/concurrency/concurrency.hpp>   模块聚合头（消费者包含这个）
//     ├─ <cxx14/concurrency/mutex.hpp>               mutex / recursive_mutex /
//     │                                              timed_mutex / recursive_timed_mutex /
//     │                                              lock_guard / unique_lock / once_flag /
//     │                                              call_once / lock / try_lock
//     ├─ <cxx14/concurrency/shared_mutex.hpp>        shared_timed_mutex / shared_lock
//     │                                              （C++14 <shared_mutex>；无 timed
//     │                                              平台退化见该头 B 边界注释）
//     ├─ <cxx14/concurrency/condition_variable.hpp>  condition_variable /
//     │                                              condition_variable_any / cv_status /
//     │                                              notify_all_at_thread_exit
//     └─ <cxx14/concurrency/thread.hpp>              thread / thread::id / this_thread /
//                                                    hash<thread::id>
//   （future/promise/async 由 W2 后续任务并入）
//
// 来源：GCC 6.4 libstdc++ <mutex> + bits/std_mutex.h、<condition_variable>、<thread>
// 的 C++14 分支，纯 C++98 改造（详见各细头头注释与 docs/cxx14差分-04-并发套件.md）。
//
// 装配顺序：mutex → condition_variable → thread（cv 的 wait 依赖 unique_lock<mutex>；
// thread 依赖 chrono/gthread）。消费者只应包含本聚合头或伞头 <cxx14/cxx14.hpp>。

#ifndef _CXX14_CONCURRENCY_CONCURRENCY_HPP
#define _CXX14_CONCURRENCY_CONCURRENCY_HPP 1

#include <cxx14/concurrency/mutex.hpp>
#include <cxx14/concurrency/shared_mutex.hpp>
#include <cxx14/concurrency/condition_variable.hpp>
#include <cxx14/concurrency/thread.hpp>
#include <cxx14/concurrency/future.hpp>

#endif // _CXX14_CONCURRENCY_CONCURRENCY_HPP
