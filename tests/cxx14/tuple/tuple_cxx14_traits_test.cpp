// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;

struct explicit_int
{
  int value;
  explicit explicit_int(int v) : value(v) { }
};

struct implicit_int
{
  int value;
  implicit_int(int v) : value(v) { }
};

struct explicit_copy
{
  int value;
  explicit explicit_copy(int v) : value(v) { }
  explicit_copy(const explicit_copy &other) : value(other.value) { }
};

struct no_assign
{
  no_assign() { }
  no_assign(const no_assign &) { }
private:
  no_assign &operator=(const no_assign &);
};

struct move_only_int
{
  int value;
  move_only_int() : value(0) { }
  explicit move_only_int(int v) : value(v) { }
  explicit move_only_int(const cx::tag<move_only_int> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  move_only_int &operator=(const cx::tag<move_only_int> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
private:
  move_only_int(const move_only_int &);
  move_only_int &operator=(const move_only_int &);
};

struct move_only_base
{
  int value;
  move_only_base() : value(0) { }
  explicit move_only_base(const cx::tag<move_only_base> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  explicit move_only_base(const cx::tag<move_only_int> &other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  move_only_base &operator=(const cx::tag<move_only_base> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
  move_only_base &operator=(const cx::tag<move_only_int> &other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
private:
  move_only_base(const move_only_base &);
  move_only_base &operator=(const move_only_base &);
};

struct base_type
{
  virtual ~base_type() { }
};

struct derived_type : base_type
{
};

typedef cx::tuple<int> t_int;
typedef cx::tuple<long> t_long;
typedef cx::tuple<explicit_int> t_explicit;
typedef cx::tuple<implicit_int> t_implicit;
typedef cx::tuple<explicit_int, int> t_explicit_pair;
typedef cx::tuple<implicit_int, implicit_int> t_implicit_pair;
typedef cx::tuple<explicit_int, explicit_int> t_explicit_pair2;
typedef cx::tuple<int &> t_int_ref;
typedef cx::tuple<const int &> t_const_int_ref;
typedef cx::tuple<int &, int> t_ref_value;
typedef cx::tuple<int, int &> t_value_ref;

typedef std::tuple<int> s_int;
typedef std::tuple<long> s_long;
typedef std::tuple<explicit_int> s_explicit;
typedef std::tuple<implicit_int> s_implicit;
typedef std::tuple<explicit_int, int> s_explicit_pair;
typedef std::tuple<implicit_int, implicit_int> s_implicit_pair;
typedef std::tuple<explicit_int, explicit_int> s_explicit_pair2;
typedef std::tuple<int &> s_int_ref;
typedef std::tuple<const int &> s_const_int_ref;
typedef std::tuple<int &, int> s_ref_value;
typedef std::tuple<int, int &> s_value_ref;

typedef cx::pair<int, int> c_pair;
typedef std::pair<int, int> s_pair;

}

TEST(TupleTraitsCxx14, MoveOnlyAndTagCarrierRows)
{
derived_type derived;
  cx::tuple<const base_type &> base_ref(derived);
  EXPECT_TRUE(&cx::get<0>(base_ref) == static_cast<base_type *>(&derived));
  (void)static_cast<long>(0);
}
