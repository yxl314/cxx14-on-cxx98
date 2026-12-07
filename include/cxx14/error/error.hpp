// -*- C++ -*-
// cxx14/error/error.hpp —— 错误/异常模块聚合头。
//
// 组成（与容器/智能指针模块同一两级公开面纪律）：
//   <cxx14/error/error.hpp>          模块聚合头（消费者包含这个）
//     ├─ <cxx14/error/system_error.hpp>  error_category/error_code/
//     │                                  error_condition/system_error/errc
//     └─ <cxx14/error/exception.hpp>     exception_ptr 族 / nested_exception
//
// 来源：GCC 6.4 libstdc++ `<system_error>` / `<exception>` 的 C++14 分支，
// 纯 C++98 改造（详见各细头注释与 docs/cxx14差分-02-STL.md）。

#ifndef _CXX14_ERROR_ERROR_HPP
#define _CXX14_ERROR_ERROR_HPP 1

#include <cxx14/error/exception.hpp>
#include <cxx14/error/system_error.hpp>
// 跨模块共享的 __throw_* 助手（owner=error；消费者经本聚合头取得）
#include <cxx14/detail/error/throw_helpers.hpp>

#endif // _CXX14_ERROR_ERROR_HPP
