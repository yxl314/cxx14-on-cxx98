// -*- C++ -*-
// cxx14/concurrency/concurrency.hpp —— 并发模块聚合头。
//
// 组成（两级公开面纪律）：
//   <cxx14/concurrency/concurrency.hpp>   模块聚合头（消费者包含这个）
//     └─ <cxx14/concurrency/mutex.hpp>               mutex / recursive_mutex /
//                                                    timed_mutex / recursive_timed_mutex /
//                                                    lock_guard / unique_lock / once_flag /
//                                                    call_once / lock / try_lock
//     └─ <cxx14/concurrency/thread.hpp>              thread / thread::id / this_thread /
//                                                    hash<thread::id>
//   （condition_variable / future 由 W2 后续任务并入）
//
// 来源：GCC 6.4 libstdc++ <mutex> + bits/std_mutex.h、<thread> 的 C++14 分支，
// 纯 C++98 改造（详见各细头头注释与 docs/concurrency_*_对齐.md）。

#ifndef _CXX14_CONCURRENCY_CONCURRENCY_HPP
#define _CXX14_CONCURRENCY_CONCURRENCY_HPP 1

#include <cxx14/concurrency/mutex.hpp>
#include <cxx14/concurrency/thread.hpp>

#endif // _CXX14_CONCURRENCY_CONCURRENCY_HPP
