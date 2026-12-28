// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/variadic/variadic.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "unit/variadic/support_variadic_targets.hpp"
#include "unit/variadic/support_variadic_types.hpp"

namespace
{

struct ReadOnlyTarget
{
  explicit ReadOnlyTarget(const int &v) : value(v) {}
  int value;
};

struct ConstRefTarget
{
  explicit ConstRefTarget(const int &v) : pointer(&v) {}
  const int *pointer;
};

typedef cxx14::typelist<int, cxx14::typelist<double> > plain_table;
typedef cxx14::typelist<const int, cxx14::typelist<volatile double> > cv_elems;
typedef cxx14::typelist<int &, cxx14::typelist<const int &> > ref_elems;
typedef cxx14::typelist<int(int), cxx14::typelist<int[3]> > fn_arr_elems;
typedef cxx14::typelist<int vtest::MemberHolder::*> member_ptr_elems;

template <typename TL>
struct const_tables
{
  typedef const TL c;
  typedef volatile TL v;
  typedef const volatile TL cv;
};

}

TEST(VariadicConstVolatile, CvTableTupleSize)
{
  typedef const_tables<plain_table>::c ctl;
  typedef const_tables<plain_table>::v vtl;
  typedef const_tables<plain_table>::cv cvtl;
  typedef cvtl cv_tl;

  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<ctl>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<vtl>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<cv_tl>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<plain_table>::value));

  typedef cxx14::typelist<int, cxx14::typelist<char> > deep_seed;
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<const deep_seed>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::tuple_size<volatile deep_seed>::value));
}

TEST(VariadicConstVolatile, CvTableTupleElement)
{
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const plain_table>::type,
               const int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, volatile plain_table>::type,
               volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, const volatile plain_table>::type,
               const volatile double>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const cv_elems>::type,
               const int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, const cv_elems>::type,
               const volatile double>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, volatile cv_elems>::type,
               volatile double>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const ref_elems>::type,
               int &>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, const ref_elems>::type,
               const int &>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, volatile ref_elems>::type,
               int &>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const fn_arr_elems>::type,
               int(int)>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, const fn_arr_elems>::type,
               const int[3]>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const member_ptr_elems>::type,
               int vtest::MemberHolder::* const>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, const volatile member_ptr_elems>::type,
               int vtest::MemberHolder::* const volatile>::value));
}

TEST(VariadicConstVolatile, CvTableContainsIndexOf)
{
  typedef const_tables<cv_elems>::c ctl;
  typedef const_tables<cv_elems>::v vtl;
  typedef const_tables<cv_elems>::cv cv_tl;

  EXPECT_TRUE((cxx14::contains<ctl, const int>::value));
  EXPECT_TRUE((cxx14::contains<vtl, volatile double>::value));
  EXPECT_TRUE((cxx14::contains<cv_tl, const int>::value));
  EXPECT_TRUE((!cxx14::contains<ctl, int>::value));

  EXPECT_EQ(1u, vtest::meta_value(cxx14::index_of<ctl, volatile double>::value));
  EXPECT_EQ(0u, vtest::meta_value(cxx14::index_of<vtl, const int>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::index_of<cv_tl, int>::value));
  EXPECT_EQ(2u, vtest::meta_value(cxx14::index_of<ctl, int>::npos));
}

TEST(VariadicConstVolatile, CvElementForwardParams)
{
  typedef cxx14::variadic::construct<
      ReadOnlyTarget, cxx14::typelist<const int> > c_const_elem;
  EXPECT_TRUE((cxx14::is_same<c_const_elem::param1, const int &>::value));

  typedef cxx14::variadic::construct<
      ReadOnlyTarget, cxx14::typelist<volatile int> > c_vol_elem;
  EXPECT_TRUE((cxx14::is_same<c_vol_elem::param1,
                              const volatile int &>::value));

  typedef cxx14::variadic::construct<
      ReadOnlyTarget, cxx14::typelist<const volatile int> > c_cv_elem;
  EXPECT_TRUE((cxx14::is_same<c_cv_elem::param1,
                              const volatile int &>::value));

  typedef cxx14::variadic::construct<
      vtest::RefTarget, cxx14::typelist<int &> > c_ref;
  EXPECT_TRUE((cxx14::is_same<c_ref::param1, int &>::value));

  typedef cxx14::variadic::construct<
      ConstRefTarget, cxx14::typelist<const int &> > c_cref;
  EXPECT_TRUE((cxx14::is_same<c_cref::param1, const int &>::value));

  typedef cxx14::variadic::construct<
      vtest::ArrayTarget, cxx14::typelist<int[4]> > c_arr;
  EXPECT_TRUE((cxx14::is_same<c_arr::param1, const int (&)[4]>::value));

  typedef cxx14::variadic::construct<
      vtest::FnCall, cxx14::typelist<int(int)> > c_fn;
  EXPECT_TRUE((cxx14::is_same<c_fn::param1, int (&)(int)>::value));

  typedef cxx14::variadic::construct<
      vtest::MemberPointerTarget,
      cxx14::typelist<int vtest::MemberHolder::*> > c_mem;
  EXPECT_TRUE((cxx14::is_same<
               c_mem::param1,
               int vtest::MemberHolder::* const &>::value));

  typedef cxx14::variadic::construct<
      ReadOnlyTarget, cxx14::typelist<const volatile int> > c_cv2;
  EXPECT_TRUE((cxx14::is_same<c_cv2::param1,
                              const volatile int &>::value));
}

TEST(VariadicConstVolatile, ConstArgumentsConstruct)
{
  const int const_value = 7;
  typedef cxx14::typelist<const int> const_int_list;

  ReadOnlyTarget *p =
      cxx14::variadic::construct<ReadOnlyTarget, const_int_list>::apply(
          const_value);
  EXPECT_EQ(7, p->value);
  delete p;

  vtest::storage<ReadOnlyTarget> storage;
  ReadOnlyTarget *q =
      cxx14::variadic::construct<ReadOnlyTarget, const_int_list>::in_place(
          storage.address(), const_value);
  EXPECT_EQ(storage.address(), static_cast<void *>(q));
  EXPECT_EQ(7, q->value);
  q->~ReadOnlyTarget();

  const vtest::CopyCounter source(42);
  typedef cxx14::typelist<vtest::CopyCounter> copy_list;
  vtest::reset_copy_ctor_count();
  vtest::CopySink1 *sink =
      cxx14::variadic::construct<vtest::CopySink1, copy_list>::apply(source);
  EXPECT_EQ(1, vtest::copy_ctor_count());
  EXPECT_EQ(42, sink->value);
  delete sink;
}

TEST(VariadicConstVolatile, ConstReferenceElementConstruct)
{
  int value = 11;
  const int &const_ref = value;
  typedef cxx14::typelist<const int &> cref_list;

  ConstRefTarget *p =
      cxx14::variadic::construct<ConstRefTarget, cref_list>::apply(const_ref);
  EXPECT_TRUE(p->pointer == &value);
  EXPECT_EQ(11, *p->pointer);
  delete p;
}

TEST(VariadicConstVolatile, VolatileElementConstruct)
{
  volatile int volatile_value = 9;
  int plain_value = 8;

  typedef cxx14::typelist<volatile int> vol_list;
  vtest::VolatileTarget *pv =
      cxx14::variadic::construct<vtest::VolatileTarget, vol_list>::apply(
          volatile_value);
  EXPECT_EQ(9, pv->read_value);
  delete pv;

  vtest::VolatileTarget *pp =
      cxx14::variadic::construct<vtest::VolatileTarget, vol_list>::apply(
          plain_value);
  EXPECT_EQ(8, pp->read_value);
  delete pp;

  const volatile int cv_value = 6;
  typedef cxx14::typelist<const volatile int> cv_list;
  vtest::VolatileTarget *pcv =
      cxx14::variadic::construct<vtest::VolatileTarget, cv_list>::apply(
          cv_value);
  EXPECT_EQ(6, pcv->read_value);
  delete pcv;
}

TEST(VariadicConstVolatile, StaticConstCarrierConstantExpression)
{
  enum
  {
    plain_size = cxx14::tuple_size<plain_table>::value,
    const_size = cxx14::tuple_size<const plain_table>::value,
    volatile_size = cxx14::tuple_size<volatile plain_table>::value,
    cv_size = cxx14::tuple_size<const volatile plain_table>::value,
    has_const_int = cxx14::contains<cv_elems, const int>::value ? 1 : 0,
    vol_index = cxx14::index_of<cv_elems, volatile double>::value
  };

  EXPECT_EQ(2, (int)plain_size);
  EXPECT_EQ(2, (int)const_size);
  EXPECT_EQ(2, (int)volatile_size);
  EXPECT_EQ(2, (int)cv_size);
  EXPECT_EQ(1, (int)has_const_int);
  EXPECT_EQ(1, (int)vol_index);

  char const_sized[plain_size == 2 ? 1 : -1];
  char cv_sized[cv_size == 2 ? 1 : -1];
  EXPECT_EQ(1u, (unsigned)sizeof(const_sized));
  EXPECT_EQ(1u, (unsigned)sizeof(cv_sized));

  enum
  {
    empty_size = cxx14::tuple_size<cxx14::null_type>::value
  };
  EXPECT_EQ(0, (int)empty_size);
}

template <typename TL>
::std::size_t table_size_const_ref(const TL &)
{
  return cxx14::tuple_size<TL>::value;
}

template <typename TL>
::std::size_t table_size_volatile_ref(volatile TL &)
{
  return cxx14::tuple_size<volatile TL>::value;
}

TEST(VariadicConstVolatile, ConstTableAsTemplateArgument)
{
  const plain_table table = plain_table();
  EXPECT_EQ(2u, (unsigned)table_size_const_ref(table));

  const cv_elems cv_table = cv_elems();
  EXPECT_EQ(2u, (unsigned)table_size_const_ref(cv_table));

  volatile plain_table volatile_table;
  EXPECT_EQ(2u, (unsigned)table_size_volatile_ref(volatile_table));
}
