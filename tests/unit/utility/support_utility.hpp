// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试共享辅助类型（不是 *_test.cpp，不单独注册为 CTest）。
//
// 只放纯 C++98 的类型/模板辅助：契约 #9–#13/#25 的 move 载体元素、#20 的短路
// 比较探针、#29 的 declval 形态探针，以及 #13 的三档 swap 分派计数。
// 不含断言、不依赖实现差异、不 include detail：这些类型都只经公开接口
// （tag / move / pair）被使用。
#ifndef CXX14_TESTS_UNIT_UTILITY_SUPPORT_UTILITY_HPP
#define CXX14_TESTS_UNIT_UTILITY_SUPPORT_UTILITY_HPP 1

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace utility_test
{

// 精确判定“表达式类型 == 期望类型”：第一实参按值/引用推导（不做隐式转换），
// 第二实参用空指针只传类型（避免实例化期望 pair 的默认构造，引用元素 pair 没有
// 默认构造）。任一侧类型漂移都会让 same_type 返回 false。
template <typename A, typename B>
inline bool same_type(const A&, const B*)
{
  return cxx14::is_same<A, B>::value;
}

// 拷贝/赋值/标签构造/标签赋值的可观察计数（swap 三档分派的行为探针）。
// 用 inline 函数内静态变量：inline 函数全程序唯一，多 TU 共享同一计数。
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

// 可移动、不可拷贝：只提供 tag 移动构造/赋值（契约 #9/#13/#25 的 move-only 载体）。
// 被标记搬走后 value 置 -1，使“源是否被移动”可观察。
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

// 可拷贝 + 有 tag 移动构造/赋值：swap 的“三次 tag 移动”档（契约 #13）。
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

// 只有 tag 移动构造、没有 tag 赋值的可拷贝元素：swap 的“混合档”
// （标签构造临时量 + 拷贝赋值，契约 #13）。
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

// 纯拷贝类型：既无 tag 构造也无 tag 赋值，swap 走三次拷贝档（契约 #30）。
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

// 纯值类型：无 tag 入口，用于 exchange(T&, const T&) 的自赋值保护观察。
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

// 有 tag 移动入口、但 move_traits 申报“移动可能抛”（nothrow_move = 0）：
// move_if_noexcept 必须回退到 const T&（契约 #27）。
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

// 只能显式构造（int -> T）：pair 的显式转换构造必须可用、隐式转换构造必须不可用。
struct explicit_int
{
  explicit explicit_int(int value_ = 0) : value(value_) {}

  int value;
};

// 不能默认构造（契约 #2 的 C++98 已知差异 K1 残留边界用；1.1.10 起 C++14 档已约束化）。
struct no_default
{
  explicit no_default(int);
};

// 私有拷贝构造：pair 的元素不可拷贝时，拷贝构造重载不参与重载（traits=false）。
class noncopy
{
public:
  noncopy() {}

private:
  noncopy(const noncopy&);
  noncopy& operator=(const noncopy&);
};

// 所有比较都抛异常：pair 比较的短路语义探针（契约 #20：先 first，相等再 second）。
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

// 函数左值：make_pair 的函数 decay（#21）与 move 的函数降级（#26）用。
inline int free_function(int value)
{
  return value + 1;
}

// declval 返回形态探针（#29）：左值引用形参比 const 左值引用形参更优匹配；
// 若 declval<int>() 不是 int&（例如退化为值），重载 1 不可行，sizeof 变大。
inline char probe_int_lref(int&) { return 0; }
inline long probe_int_lref(const int&) { return 0; }

} // namespace utility_test

namespace cxx14
{

// 公开定制点 move_traits<T>::nothrow_move（契约 #27）：申报“移动可能抛”。
template <>
struct move_traits<utility_test::throwing_move>
  : move_traits_base<utility_test::throwing_move>
{
  enum { nothrow_move = 0 };
};

} // namespace cxx14

#endif // CXX14_TESTS_UNIT_UTILITY_SUPPORT_UTILITY_HPP
