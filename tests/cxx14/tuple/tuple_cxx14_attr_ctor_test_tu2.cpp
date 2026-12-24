// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple · C++14 标准模式测试辅助 TU（1.1.10，task-246）。
//
// 与 tuple_cxx14_attr_ctor_test.cpp 链接为同一测试可执行文件（tests/CMakeLists.txt
// 按 `<stem>_*.cpp` 自动收拢，不改 CMake）。本 TU 在另一翻译单元实例化同一批
// 1.1.10 受约束默认构造/隐式转换/tuple_cat 模板，验证 SFINAE 约束与默认模板
// 实参选路跨 TU 一致（只经公开聚合头，不引用实现细节名，无平台/标准宏）。

#include <cxx14/tuple/tuple.hpp>

namespace
{

struct tu2_explicit_default
{
  int value;
  explicit tu2_explicit_default() : value(7) { }
};

struct tu2_implicit_default
{
  int value;
  tu2_implicit_default() : value(3) { }
};

} // namespace

bool tuple_attr_ctor_tu2_probe()
{
  using cxx14::tuple;

  tuple<int> a;
  tuple<int> b = 1;
  tuple<tu2_explicit_default> c;
  tuple<tu2_explicit_default> d{};
  tuple<tu2_implicit_default> e = {};
  tuple<int, tu2_implicit_default> f;
  tuple<int, long> g(4, 5L);
  const tuple<int> h(6);
  const tuple<long> i(8L);
  const tuple<int, long> cat = cxx14::tuple_cat(h, i);
  const tuple<int> cat_one = cxx14::tuple_cat(h);

  return cxx14::get<0>(a) == 0 && cxx14::get<0>(b) == 1 &&
         cxx14::get<0>(c).value == 7 && cxx14::get<0>(d).value == 7 &&
         cxx14::get<0>(e).value == 3 && cxx14::get<0>(f) == 0 &&
         cxx14::get<1>(f).value == 3 && cxx14::get<0>(g) == 4 &&
         cxx14::get<1>(g) == 5L && cxx14::get<0>(cat) == 6 &&
         cxx14::get<1>(cat) == 8L && cxx14::get<0>(cat_one) == 6;
}
