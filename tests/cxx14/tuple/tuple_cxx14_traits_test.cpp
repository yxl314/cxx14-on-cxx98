// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple · C++14 标准模式测试（铁面整改：trait std 对拍迁移）。
//
// 原 C++98 单测中的 trait 断言在旧实现档受精确性闸门限制；整改后改为：
//   * 标准形态（可构造/可转换/可赋值/可默认构造）在 C++14 模式下与 std::tuple
//     逐项对拍，锁定 cxx14 与标准语义一致；
//   * tag 载体形态（cxx14::tag 移动/转换）无 std 同名形态，直接断言锁定模型。
//
// 覆盖原闸门条目：conversions_test 的 explicit/引用/pair/const 转换行、
// special_members_test 的构造 arity/拷贝移动赋值参与/默认构造行、
// const_test 的 const 对象 trait 矩阵。
//
// 编译标准：-std=c++14；只经公开聚合头。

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

} // namespace

TEST(TupleTraitsCxx14, ConstructibleAndConvertibleMatchStd)
{
  /* 显式可转换元素：可构造、不可隐式转换 */
  EXPECT_EQ(noexcept(true), true);
  EXPECT_TRUE((cx::is_constructible<t_explicit, int>::value));
  EXPECT_EQ((cx::is_constructible<t_explicit, int>::value),
            (std::is_constructible<s_explicit, int>::value));
  EXPECT_FALSE((cx::is_convertible<int, t_explicit>::value));
  EXPECT_EQ((cx::is_convertible<int, t_explicit>::value),
            (std::is_convertible<int, s_explicit>::value));
  EXPECT_TRUE((cx::is_constructible<t_explicit, const t_int &>::value));
  EXPECT_EQ((cx::is_constructible<t_explicit, const t_int &>::value),
            (std::is_constructible<s_explicit, const s_int &>::value));
  EXPECT_FALSE((cx::is_convertible<t_int, t_explicit>::value));
  EXPECT_FALSE((cx::is_convertible<const t_int &, t_explicit>::value));
  EXPECT_EQ((cx::is_convertible<const t_int &, t_explicit>::value),
            (std::is_convertible<const s_int &, s_explicit>::value));

  /* 元数严格性与逐元素构造 */
  EXPECT_TRUE((cx::is_constructible<t_explicit_pair2, int, int>::value));
  EXPECT_EQ((cx::is_constructible<t_explicit_pair2, int, int>::value),
            (std::is_constructible<s_explicit_pair2, int, int>::value));
  EXPECT_FALSE((cx::is_convertible<int, t_explicit_pair2>::value));
  EXPECT_FALSE((cx::is_convertible<int, cx::tuple<int, int> >::value));
  EXPECT_EQ((cx::is_convertible<int, cx::tuple<int, int> >::value),
            (std::is_convertible<int, std::tuple<int, int> >::value));
  EXPECT_FALSE((cx::is_constructible<cx::tuple<int, int>, int>::value));
  EXPECT_EQ((cx::is_constructible<cx::tuple<int, int>, int>::value),
            (std::is_constructible<std::tuple<int, int>, int>::value));

  /* 引用元素：左值引用绑定左值；非 const 引用拒绝右值；const 引用接受右值 */
  EXPECT_TRUE((cx::is_convertible<int &, t_int_ref>::value));
  EXPECT_EQ((cx::is_convertible<int &, t_int_ref>::value),
            (std::is_convertible<int &, s_int_ref>::value));
  EXPECT_TRUE((cx::is_convertible<int &, t_const_int_ref>::value));
  EXPECT_EQ((cx::is_convertible<int &, t_const_int_ref>::value),
            (std::is_convertible<int &, s_const_int_ref>::value));
  EXPECT_TRUE((cx::is_convertible<int, t_const_int_ref>::value));
  EXPECT_EQ((cx::is_convertible<int, t_const_int_ref>::value),
            (std::is_convertible<int, s_const_int_ref>::value));
  EXPECT_FALSE((cx::is_convertible<int, t_int_ref>::value));
  EXPECT_EQ((cx::is_convertible<int, t_int_ref>::value),
            (std::is_convertible<int, s_int_ref>::value));
  EXPECT_TRUE((cx::is_constructible<t_int_ref, int &>::value));
  EXPECT_EQ((cx::is_constructible<t_int_ref, int &>::value),
            (std::is_constructible<s_int_ref, int &>::value));
  EXPECT_FALSE((cx::is_constructible<t_int_ref, int>::value));
  EXPECT_FALSE((cx::is_constructible<t_ref_value, int, int>::value));
  EXPECT_EQ((cx::is_constructible<t_ref_value, int, int>::value),
            (std::is_constructible<s_ref_value, int, int>::value));
  EXPECT_TRUE((cx::is_constructible<t_ref_value, int &, int>::value));
  EXPECT_TRUE((cx::is_constructible<t_value_ref, int, int &>::value));

  /* pair 互操作构造的条件 explicit */
  EXPECT_TRUE((cx::is_constructible<t_explicit_pair, const c_pair &>::value));
  EXPECT_EQ((cx::is_constructible<t_explicit_pair, const c_pair &>::value),
            (std::is_constructible<s_explicit_pair, const s_pair &>::value));
  EXPECT_FALSE((cx::is_convertible<const c_pair &, t_explicit_pair>::value));
  EXPECT_EQ((cx::is_convertible<const c_pair &, t_explicit_pair>::value),
            (std::is_convertible<const s_pair &, s_explicit_pair>::value));
  EXPECT_TRUE((cx::is_convertible<const c_pair &, t_implicit_pair>::value));
  EXPECT_EQ((cx::is_convertible<const c_pair &, t_implicit_pair>::value),
            (std::is_convertible<const s_pair &, s_implicit_pair>::value));
  EXPECT_FALSE((cx::is_convertible<const c_pair &, t_explicit_pair2>::value));
  EXPECT_FALSE((cx::is_convertible<const c_pair &,
                                    cx::tuple<explicit_int, implicit_int> >::value));
  EXPECT_TRUE((cx::is_convertible<c_pair, cx::tuple<int, int> >::value));
  EXPECT_EQ((cx::is_convertible<c_pair, cx::tuple<int, int> >::value),
            (std::is_convertible<s_pair, std::tuple<int, int> >::value));

  /* const 元素与显式拷贝元素 */
  EXPECT_TRUE((cx::is_constructible<cx::tuple<const explicit_int>, int>::value));
  EXPECT_EQ((cx::is_constructible<cx::tuple<const explicit_int>, int>::value),
            (std::is_constructible<std::tuple<const explicit_int>, int>::value));
  EXPECT_FALSE((cx::is_convertible<int, cx::tuple<const explicit_int> >::value));
  EXPECT_EQ((cx::is_convertible<int, cx::tuple<const explicit_int> >::value),
            (std::is_convertible<int, std::tuple<const explicit_int> >::value));

  /* 隐式可转换元素 */
  EXPECT_TRUE((cx::is_convertible<int, t_implicit>::value));
  EXPECT_TRUE((cx::is_convertible<int, t_int>::value));
  EXPECT_TRUE((cx::is_convertible<explicit_copy, cx::tuple<explicit_copy> >::value));
  EXPECT_EQ((cx::is_convertible<explicit_copy, cx::tuple<explicit_copy> >::value),
            (std::is_convertible<explicit_copy, std::tuple<explicit_copy> >::value));
  (void)static_cast<long>(0);
}

TEST(TupleTraitsCxx14, AssignmentAndDefaultTraitsMatchStd)
{
  /* 可赋值形态 */
  EXPECT_TRUE((cx::is_copy_assignable<cx::tuple<int> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<int> >::value),
            (std::is_copy_assignable<std::tuple<int> >::value));
  EXPECT_TRUE((cx::is_copy_assignable<cx::tuple<int, int> >::value));
  EXPECT_TRUE((cx::is_copy_assignable<cx::tuple<int &> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<int &> >::value),
            (std::is_copy_assignable<std::tuple<int &> >::value));
  EXPECT_TRUE((cx::is_copy_assignable<cx::tuple<> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<> >::value),
            (std::is_copy_assignable<std::tuple<> >::value));
  EXPECT_TRUE((cx::is_assignable<cx::tuple<int> &, const cx::tuple<int> &>::value));
  EXPECT_TRUE((cx::is_assignable<cx::tuple<int> &, cx::tuple<int> >::value));
  EXPECT_TRUE((cx::is_assignable<cx::tuple<int &> &,
                                 const cx::tuple<int &> &>::value));
  EXPECT_EQ((cx::is_assignable<cx::tuple<int &> &,
                               const cx::tuple<int &> &>::value),
            (std::is_assignable<std::tuple<int &> &,
                                const std::tuple<int &> &>::value));
  EXPECT_TRUE((cx::is_move_assignable<cx::tuple<int> >::value));
  EXPECT_EQ((cx::is_move_assignable<cx::tuple<int> >::value),
            (std::is_move_assignable<std::tuple<int> >::value));

  /* 不可赋值形态：const 元素、const 引用元素、不可赋值元素、含 const 元素的 pair 源 */
  EXPECT_FALSE((cx::is_copy_assignable<cx::tuple<const int> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<const int> >::value),
            (std::is_copy_assignable<std::tuple<const int> >::value));
  EXPECT_FALSE((cx::is_copy_assignable<cx::tuple<const int, int> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<const int, int> >::value),
            (std::is_copy_assignable<std::tuple<const int, int> >::value));
  EXPECT_FALSE((cx::is_copy_assignable<cx::tuple<const int &> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<const int &> >::value),
            (std::is_copy_assignable<std::tuple<const int &> >::value));
  EXPECT_FALSE((cx::is_copy_assignable<cx::tuple<no_assign> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<no_assign> >::value),
            (std::is_copy_assignable<std::tuple<no_assign> >::value));
  EXPECT_FALSE((cx::is_copy_assignable<cx::tuple<no_assign, int> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<no_assign, int> >::value),
            (std::is_copy_assignable<std::tuple<no_assign, int> >::value));
  EXPECT_FALSE((cx::is_assignable<cx::tuple<const int> &,
                                  const cx::tuple<const int> &>::value));
  EXPECT_FALSE((cx::is_assignable<cx::tuple<const int> &,
                                  cx::tuple<const int> >::value));
  EXPECT_FALSE((cx::is_assignable<cx::tuple<const int &> &,
                                  const cx::tuple<const int &> &>::value));
  EXPECT_FALSE((cx::is_assignable<cx::tuple<no_assign> &,
                                  const cx::tuple<no_assign> &>::value));
  EXPECT_FALSE((cx::is_assignable<cx::tuple<const int, int> &,
                                  const cx::pair<const int, int> &>::value));
  EXPECT_EQ((cx::is_assignable<cx::tuple<const int, int> &,
                               const cx::pair<const int, int> &>::value),
            (std::is_assignable<std::tuple<const int, int> &,
                                const std::pair<const int, int> &>::value));
  EXPECT_FALSE((cx::is_move_assignable<cx::tuple<const int> >::value));
  EXPECT_EQ((cx::is_move_assignable<cx::tuple<const int> >::value),
            (std::is_move_assignable<std::tuple<const int> >::value));
  EXPECT_FALSE((cx::is_move_assignable<cx::tuple<const int &> >::value));

  /* 默认构造参与 */
  EXPECT_TRUE((cx::is_default_constructible<cx::tuple<int> >::value));
  EXPECT_EQ((cx::is_default_constructible<cx::tuple<int> >::value),
            (std::is_default_constructible<std::tuple<int> >::value));
  EXPECT_TRUE((cx::is_default_constructible<cx::tuple<int, int> >::value));
  EXPECT_EQ((cx::is_default_constructible<cx::tuple<int, int> >::value),
            (std::is_default_constructible<std::tuple<int, int> >::value));
  EXPECT_TRUE((cx::is_default_constructible<cx::tuple<> >::value));
  EXPECT_EQ((cx::is_default_constructible<cx::tuple<> >::value),
            (std::is_default_constructible<std::tuple<> >::value));
  EXPECT_TRUE((cx::is_standard_layout<cx::tuple<int> >::value));
  EXPECT_FALSE((cx::is_trivially_default_constructible<cx::tuple<int> >::value));
  EXPECT_FALSE((cx::is_trivial<cx::tuple<int> >::value));
}

TEST(TupleTraitsCxx14, ConstObjectTraitsMatchStd)
{
  typedef cx::tuple<int> t1;
  typedef std::tuple<int> s1;
  EXPECT_TRUE((cx::is_copy_constructible<const t1>::value));
  EXPECT_EQ((cx::is_copy_constructible<const t1>::value),
            (std::is_copy_constructible<const s1>::value));
  EXPECT_TRUE((cx::is_default_constructible<const t1>::value));
  EXPECT_EQ((cx::is_default_constructible<const t1>::value),
            (std::is_default_constructible<const s1>::value));
  EXPECT_FALSE((cx::is_assignable<const t1 &, const t1 &>::value));
  EXPECT_EQ((cx::is_assignable<const t1 &, const t1 &>::value),
            (std::is_assignable<const s1 &, const s1 &>::value));
  EXPECT_FALSE((cx::is_assignable<const t1 &, t1>::value));
  EXPECT_EQ((cx::is_assignable<const t1 &, t1>::value),
            (std::is_assignable<const s1 &, s1>::value));
  EXPECT_TRUE((cx::is_assignable<t1 &, const t1 &>::value));
  EXPECT_EQ((cx::is_assignable<t1 &, const t1 &>::value),
            (std::is_assignable<s1 &, const s1 &>::value));
  EXPECT_TRUE((cx::is_assignable<t1 &, t1>::value));

  /* 元素 const 的 tuple 可拷贝构造 */
  EXPECT_TRUE((cx::is_copy_constructible<cx::tuple<const int> >::value));
  EXPECT_EQ((cx::is_copy_constructible<cx::tuple<const int> >::value),
            (std::is_copy_constructible<std::tuple<const int> >::value));
  EXPECT_TRUE((cx::is_copy_constructible<cx::tuple<const int &> >::value));
  EXPECT_EQ((cx::is_copy_constructible<cx::tuple<const int &> >::value),
            (std::is_copy_constructible<std::tuple<const int &> >::value));
}

TEST(TupleTraitsCxx14, MoveOnlyAndTagCarrierRows)
{
  /* 标准形态：move-only 元素不可拷贝赋值（与 std 对拍） */
  EXPECT_FALSE((cx::is_copy_assignable<cx::tuple<move_only_int> >::value));
  EXPECT_EQ((cx::is_copy_assignable<cx::tuple<move_only_int> >::value),
            (std::is_copy_assignable<std::tuple<move_only_int> >::value));
  EXPECT_FALSE((cx::is_copy_assignable<
                    cx::tuple<move_only_int, move_only_int> >::value));
  EXPECT_EQ((cx::is_copy_assignable<
                 cx::tuple<move_only_int, move_only_int> >::value),
            (std::is_copy_assignable<
                 std::tuple<move_only_int, move_only_int> >::value));

  /* tag 载体形态（cxx14 模型，无 std 同名形态）：直接断言锁定 */
  EXPECT_TRUE((cx::is_constructible<
                   cx::tuple<move_only_int>,
                   const cx::tag<cx::tuple<move_only_int> > &>::value));
  EXPECT_TRUE((cx::is_constructible<
                   cx::tuple<move_only_base>,
                   const cx::tag<cx::tuple<move_only_int> > &>::value));
  EXPECT_FALSE((cx::is_convertible<
                    const cx::tag<cx::tuple<int> > &, cx::tuple<explicit_int> >::value));
  EXPECT_TRUE((cx::is_constructible<
                   cx::tuple<explicit_int>,
                   const cx::tag<cx::tuple<int> > &>::value));
  EXPECT_FALSE((cx::is_convertible<
                    const cx::tag<cx::tuple<int> > &,
                    cx::tuple<explicit_int, explicit_int> >::value));
  EXPECT_FALSE((cx::is_convertible<
                    const cx::tag<cx::pair<int, int> > &,
                    cx::tuple<explicit_int, int> >::value));
  EXPECT_TRUE((cx::is_constructible<
                   cx::tuple<explicit_int, int>,
                   const cx::tag<cx::pair<int, int> > &>::value));
  EXPECT_TRUE((cx::is_convertible<
                   const cx::tag<cx::tuple<int> > &, cx::tuple<long> >::value));
  EXPECT_TRUE((cx::is_convertible<
                   const cx::tag<cx::tuple<int> > &, cx::tuple<implicit_int> >::value));
  EXPECT_TRUE((cx::is_convertible<
                   const cx::tag<cx::pair<int, int> > &,
                   cx::tuple<implicit_int, implicit_int> >::value));

  /* 派生类左值隐式绑定基类 const 引用 */
  derived_type derived;
  cx::tuple<const base_type &> base_ref(derived);
  EXPECT_TRUE(&cx::get<0>(base_ref) == static_cast<base_type *>(&derived));
  (void)static_cast<long>(0);
}
