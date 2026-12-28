// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_UTILITY_SUPPORT_UTILITY_HPP
#define CXX14_TESTS_UNIT_UTILITY_SUPPORT_UTILITY_HPP 1

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace utility_test
{

template <typename A, typename B>
inline bool same_type(const A&, const B*)
{
  return cxx14::is_same<A, B>::value;
}

inline int& copy_ctor_count()
{
  static int value = 0;
  return value;
}

inline int& copy_assign_count()
{
  static int value = 0;
  return value;
}

inline int& tag_ctor_count()
{
  static int value = 0;
  return value;
}

inline int& tag_assign_count()
{
  static int value = 0;
  return value;
}

inline void reset_counts()
{
  copy_ctor_count() = 0;
  copy_assign_count() = 0;
  tag_ctor_count() = 0;
  tag_assign_count() = 0;
}

class move_only
{
public:
  explicit move_only(int value_ = 0) : value(value_) {}

  explicit move_only(const cxx14::tag<move_only>& marker)
    : value(marker.get().value)
  {
    marker.get().value = -1;
  }

  move_only& operator=(const cxx14::tag<move_only>& marker)
  {
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }

  int value;

private:
  move_only(const move_only&);
  move_only& operator=(const move_only&);
};

class counted_movable
{
public:
  explicit counted_movable(int value_ = 0) : value(value_) {}

  counted_movable(const counted_movable& other)
    : value(other.value)
  {
    ++copy_ctor_count();
  }

  counted_movable& operator=(const counted_movable& other)
  {
    value = other.value;
    ++copy_assign_count();
    return *this;
  }

  explicit counted_movable(const cxx14::tag<counted_movable>& marker)
    : value(marker.get().value)
  {
    ++tag_ctor_count();
    marker.get().value = -1;
  }

  counted_movable& operator=(const cxx14::tag<counted_movable>& marker)
  {
    value = marker.get().value;
    ++tag_assign_count();
    marker.get().value = -1;
    return *this;
  }

  int value;
};

class tag_ctor_copy_assign
{
public:
  explicit tag_ctor_copy_assign(int value_ = 0) : value(value_) {}

  tag_ctor_copy_assign(const tag_ctor_copy_assign& other)
    : value(other.value)
  {
    ++copy_ctor_count();
  }

  tag_ctor_copy_assign& operator=(const tag_ctor_copy_assign& other)
  {
    value = other.value;
    ++copy_assign_count();
    return *this;
  }

  explicit tag_ctor_copy_assign(
    const cxx14::tag<tag_ctor_copy_assign>& marker)
    : value(marker.get().value)
  {
    ++tag_ctor_count();
    marker.get().value = -1;
  }

  int value;
};

class copy_only
{
public:
  explicit copy_only(int value_ = 0) : value(value_) {}

  copy_only(const copy_only& other)
    : value(other.value)
  {
    ++copy_ctor_count();
  }

  copy_only& operator=(const copy_only& other)
  {
    value = other.value;
    ++copy_assign_count();
    return *this;
  }

  int value;
};

class counted_value
{
public:
  explicit counted_value(int value_ = 0) : value(value_) {}

  counted_value(const counted_value& other)
    : value(other.value)
  {
    ++copy_ctor_count();
  }

  counted_value& operator=(const counted_value& other)
  {
    value = other.value;
    ++copy_assign_count();
    return *this;
  }

  int value;
};

class throwing_move
{
public:
  explicit throwing_move(int value_ = 0) : value(value_) {}

  throwing_move(const throwing_move& other)
    : value(other.value)
  {
    ++copy_ctor_count();
  }

  throwing_move& operator=(const throwing_move& other)
  {
    value = other.value;
    ++copy_assign_count();
    return *this;
  }

  explicit throwing_move(const cxx14::tag<throwing_move>& marker)
    : value(marker.get().value)
  {
    ++tag_ctor_count();
    marker.get().value = -1;
  }

  throwing_move& operator=(const cxx14::tag<throwing_move>& marker)
  {
    value = marker.get().value;
    ++tag_assign_count();
    marker.get().value = -1;
    return *this;
  }

  int value;
};

struct explicit_int
{
  explicit explicit_int(int value_ = 0) : value(value_) {}

  int value;
};

struct no_default
{
  explicit no_default(int);
};

class noncopy
{
public:
  noncopy() {}

private:
  noncopy(const noncopy&);
  noncopy& operator=(const noncopy&);
};

class throwing_compare
{
public:
  explicit throwing_compare(int value_ = 0) : value(value_) {}

  bool operator==(const throwing_compare&) const { throw 1; }
  bool operator!=(const throwing_compare&) const { throw 2; }
  bool operator<(const throwing_compare&) const { throw 3; }
  bool operator>(const throwing_compare&) const { throw 4; }
  bool operator<=(const throwing_compare&) const { throw 5; }
  bool operator>=(const throwing_compare&) const { throw 6; }

  int value;
};

inline int free_function(int value)
{
  return value + 1;
}

inline char probe_int_lref(int&) { return 0; }
inline long probe_int_lref(const int&) { return 0; }

}

namespace cxx14
{

template <>
struct move_traits<utility_test::throwing_move>
  : move_traits_base<utility_test::throwing_move>
{
  enum { nothrow_move = 0 };
};

}

#endif
