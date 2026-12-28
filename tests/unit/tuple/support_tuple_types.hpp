// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_TUPLE_SUPPORT_TUPLE_TYPES_HPP
#define CXX14_TESTS_UNIT_TUPLE_SUPPORT_TUPLE_TYPES_HPP

#include <cxx14/functional/functional.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace tuple_test_support
{

struct empty1
{
};

struct empty2
{
};

struct counted
{
  int value;
  counted() : value(0) { }
  explicit counted(int v) : value(v) { }
};

inline int &counted_eq_calls()
{
  static int calls = 0;
  return calls;
}

inline int &counted_lt_calls()
{
  static int calls = 0;
  return calls;
}

inline void counted_reset()
{
  counted_eq_calls() = 0;
  counted_lt_calls() = 0;
}

inline bool operator==(const counted &lhs, const counted &rhs)
{
  ++counted_eq_calls();
  return lhs.value == rhs.value;
}

inline bool operator!=(const counted &lhs, const counted &rhs)
{
  return !(lhs == rhs);
}

inline bool operator<(const counted &lhs, const counted &rhs)
{
  ++counted_lt_calls();
  return lhs.value < rhs.value;
}

inline bool operator>(const counted &lhs, const counted &rhs)
{
  return rhs < lhs;
}

inline bool operator<=(const counted &lhs, const counted &rhs)
{
  return !(rhs < lhs);
}

inline bool operator>=(const counted &lhs, const counted &rhs)
{
  return !(lhs < rhs);
}

struct adl_swapped
{
  int value;
  adl_swapped() : value(0) { }
  explicit adl_swapped(int v) : value(v) { }
};

inline int &adl_swap_calls()
{
  static int calls = 0;
  return calls;
}

inline void swap(adl_swapped &lhs, adl_swapped &rhs)
{
  ++adl_swap_calls();
  const int tmp = lhs.value;
  lhs.value = rhs.value;
  rhs.value = tmp;
}

class move_only
{
public:
  int value;

  move_only() : value(0) { }
  explicit move_only(int v) : value(v) { }

  move_only(const cxx14::tag<move_only> &marker) : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  move_only &operator=(const cxx14::tag<move_only> &marker)
  {
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }

private:
  move_only(const move_only &);
  move_only &operator=(const move_only &);
};

struct tag_moved
{
  int value;

  tag_moved() : value(0) { }
  explicit tag_moved(int v) : value(v) { }
  tag_moved(const tag_moved &other) : value(other.value) { }

  tag_moved &operator=(const tag_moved &other)
  {
    value = other.value;
    return *this;
  }

  tag_moved(const cxx14::tag<tag_moved> &marker) : value(marker.get().value)
  {
    ++tag_calls();
    marker.get().value = -1;
  }

  tag_moved &operator=(const cxx14::tag<tag_moved> &marker)
  {
    ++tag_calls();
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }

  static int &tag_calls()
  {
    static int calls = 0;
    return calls;
  }
};

struct test_error
{
};

struct throwing_value
{
  int value;

  throwing_value() : value(0) { ++live(); }
  explicit throwing_value(int v) : value(v) { ++live(); }

  throwing_value(const throwing_value &other) : value(other.value)
  {
    ++copies();
    if (throw_at() > 0 && copies() >= throw_at())
      {
        throw test_error();
      }
    ++live();
  }

  throwing_value &operator=(const throwing_value &other)
  {
    value = other.value;
    return *this;
  }

  ~throwing_value() { --live(); }

  static int &live()
  {
    static int alive = 0;
    return alive;
  }

  static int &copies()
  {
    static int count = 0;
    return count;
  }

  static int &throw_at()
  {
    static int at = 0;
    return at;
  }

  static void reset()
  {
    live() = 0;
    copies() = 0;
    throw_at() = 0;
  }
};

struct throwing_compare
{
  int value;
  throwing_compare() : value(0) { }
  explicit throwing_compare(int v) : value(v) { }
};

inline bool operator==(const throwing_compare &lhs, const throwing_compare &rhs)
{
  if (lhs.value == 7 || rhs.value == 7)
    {
      throw test_error();
    }
  return lhs.value == rhs.value;
}

inline bool operator<(const throwing_compare &lhs, const throwing_compare &rhs)
{
  if (lhs.value == 7 || rhs.value == 7)
    {
      throw test_error();
    }
  return lhs.value < rhs.value;
}

struct nested_value
{
  int value;
  nested_value() : value(0) { }
  explicit nested_value(int v) : value(v) { }
};

inline bool operator==(const nested_value &lhs, const nested_value &rhs)
{
  return lhs.value == rhs.value;
}

inline bool operator<(const nested_value &lhs, const nested_value &rhs)
{
  return lhs.value < rhs.value;
}

struct six_compare_result
{
  bool eq;
  bool ne;
  bool lt;
  bool le;
  bool gt;
  bool ge;
};

template <typename Tuple>
six_compare_result compare_six(const Tuple &lhs, const Tuple &rhs)
{
  six_compare_result result;
  result.eq = (lhs == rhs);
  result.ne = (lhs != rhs);
  result.lt = (lhs < rhs);
  result.le = (lhs <= rhs);
  result.gt = (lhs > rhs);
  result.ge = (lhs >= rhs);
  return result;
}

template <typename Tuple>
void free_swap(Tuple &lhs, Tuple &rhs)
{
  using cxx14::swap;
  swap(lhs, rhs);
}

inline int make_tuple_type_code(const cxx14::tuple<int> &) { return 1; }
inline int make_tuple_type_code(const cxx14::tuple<long> &) { return 2; }
inline int make_tuple_type_code(const cxx14::tuple<unsigned long> &) { return 3; }
inline int make_tuple_type_code(const cxx14::tuple<const char *> &) { return 4; }
inline int make_tuple_type_code(const cxx14::tuple<char *> &) { return 5; }
inline int make_tuple_type_code(const cxx14::tuple<int &> &) { return 6; }
inline int make_tuple_type_code(const cxx14::tuple<const int &> &) { return 7; }
inline int make_tuple_type_code(const cxx14::tuple<cxx14::reference_wrapper<int> > &) { return 8; }

inline int forward_tuple_type_code(const cxx14::tuple<int &> &) { return 1; }
inline int forward_tuple_type_code(const cxx14::tuple<long &> &) { return 2; }
inline int forward_tuple_type_code(const cxx14::tuple<int> &) { return 3; }

inline int cat_type_code(const cxx14::tuple<int &> &) { return 1; }
inline int cat_type_code(const cxx14::tuple<const int> &) { return 2; }
inline int cat_type_code(const cxx14::tuple<int &, const int> &) { return 3; }
inline int cat_type_code(const cxx14::tuple<const int &> &) { return 4; }
inline int cat_type_code(const cxx14::tuple<int> &) { return 5; }

}

#endif
