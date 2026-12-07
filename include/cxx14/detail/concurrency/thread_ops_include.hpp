#ifndef _CXX14_DETAIL_CONCURRENCY_THREAD_OPS_INCLUDE_HPP
#define _CXX14_DETAIL_CONCURRENCY_THREAD_OPS_INCLUDE_HPP 1

// 无主 detail 收口（first batch）：concurrency 模块私有转发头。
// thread.hpp 需要 platform::thread_ops 的原生线程操作；thread_ops.hpp 依赖
// chrono/container 等模块公开头，不能放进 platform facade（facade 反包含模块
// 会成环）。由 concurrency owner 的私有 detail 转发，公共头只含本模块 detail。
#include <cxx14/detail/platform/os/thread_ops.hpp>

#endif
