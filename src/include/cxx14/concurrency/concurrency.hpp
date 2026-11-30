// -*- C++ -*-
// cxx14/concurrency/concurrency.hpp —— 并发模块聚合头。
//
// 组成（两级公开面纪律）：
//   <cxx14/concurrency/concurrency.hpp>   模块聚合头（消费者包含这个）
//     └─ <cxx14/concurrency/mutex.hpp>    mutex / recursive_mutex /
//                                         timed_mutex / recursive_timed_mutex /
//                                         lock_guard / unique_lock / once_flag /
//                                         call_once / lock / try_lock
//
// 来源：GCC 6.4 libstdc++ <mutex> + bits/std_mutex.h 的 C++14 分支，
// 纯 C++98 改造（详见 mutex.hpp 头注释与 docs/concurrency_mutex_对齐.md）。
// 后续 W2 的 condition_variable/thread/future 任务会各自把公共头追加到本文件。

#ifndef _CXX14_CONCURRENCY_CONCURRENCY_HPP
#define _CXX14_CONCURRENCY_CONCURRENCY_HPP 1

#include <cxx14/concurrency/mutex.hpp>

#endif // _CXX14_CONCURRENCY_CONCURRENCY_HPP
