// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP
#define CXX14_CONTAINER_ADAPTOR_CTOR_PASS_HPP 1

namespace cxx14
{

template<typename _Tp, typename _Sequence>
class queue;
template<typename _Tp, typename _Sequence>
class stack;
template<typename _Tp, typename _Sequence, typename _Compare>
class priority_queue;

namespace detail
{
namespace container
{

struct __adaptor_ctor_pass
{
  __adaptor_ctor_pass(const __adaptor_ctor_pass &) { }

 private:
  __adaptor_ctor_pass() { }
  template<typename _Tp, typename _Sequence>
  friend class ::cxx14::queue;
  template<typename _Tp, typename _Sequence>
  friend class ::cxx14::stack;
  template<typename _Tp, typename _Sequence, typename _Compare>
  friend class ::cxx14::priority_queue;
};

}
}
}

#endif
