// -*- C++ -*-
// cxx14/error/error.hpp —— 错误/异常模块聚合头。
// 来源：GCC 6.4 libstdc++ `<system_error>` / `<exception>` 的 C++14 分支，
// 纯 C++98 改造（详见各细头注释与 docs/cxx14差分-02-STL.md）。

#ifndef CXX14_ERROR_ERROR_HPP
#define CXX14_ERROR_ERROR_HPP 1

#include <cxx14/error/exception.hpp>
#include <cxx14/error/system_error.hpp>
// 跨模块共享的 __throw_* 助手（owner=error；消费者经本聚合头取得）
#include <cxx14/detail/error/throw_helpers.hpp>

#endif // CXX14_ERROR_ERROR_HPP
