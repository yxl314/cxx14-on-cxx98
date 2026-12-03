#ifndef _CXX14_CONCURRENCY_DETAIL_NATIVE_OPS_INCLUDE_HPP
#define _CXX14_CONCURRENCY_DETAIL_NATIVE_OPS_INCLUDE_HPP 1

// raw_guard 收口：__gthread_* 原生类型/操作与 current_concurrency_backend 胶水
// 的唯一实现已下沉 detail/platform/os/（owner=platform）。本头是 concurrency
// 模块的私有薄转发，公开头只包含本头，不出现 raw 标识符。
#include <cxx14/detail/platform/os/native_ops.hpp>

#endif
