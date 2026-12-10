#ifndef CXX14_CONCURRENCY_DETAIL_NATIVE_OPS_INCLUDE_HPP
#define CXX14_CONCURRENCY_DETAIL_NATIVE_OPS_INCLUDE_HPP 1

// concurrency 模块私有薄转发：__gthread_* 原生类型/操作与
// current_concurrency_backend 胶水的唯一实现在 detail/platform/os/；
// 公开头只包含本头，不出现 raw 标识符。
#include <cxx14/detail/platform/os/native_ops.hpp>

#endif
