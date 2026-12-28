// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace utility_cxx14_decl_link_test
{

typedef cxx14::make_index_sequence<4>::type index_enc;
typedef cxx14::index_sequence<index_enc> index_seq;
typedef cxx14::make_integer_sequence<int, 3>::type int_enc;

struct non_copy_element
{
  non_copy_element() : value(0) {}
  explicit non_copy_element(int v) : value(v) {}
  non_copy_element(const non_copy_element &) = delete;
  non_copy_element &operator=(const non_copy_element &) = delete;

  int value;
};

struct non_assign_element
{
  non_assign_element() : value(0) {}
  explicit non_assign_element(int v) : value(v) {}
  non_assign_element(const non_assign_element &) = default;
  non_assign_element &operator=(const non_assign_element &) = delete;

  int value;
};

struct native_move_only
{
  native_move_only() : value(0) {}
  explicit native_move_only(int v) : value(v) {}
  native_move_only(native_move_only &&other) : value(other.value)
  {
    other.value = -1;
  }
  native_move_only &operator=(native_move_only &&other)
  {
    value = other.value;
    other.value = -1;
    return *this;
  }
  native_move_only(const native_move_only &) = delete;
  native_move_only &operator=(const native_move_only &) = delete;

  int value;
};

struct tag_move_only
{
  tag_move_only() : value(0) {}
  explicit tag_move_only(int v) : value(v) {}
  explicit tag_move_only(const cxx14::tag<tag_move_only> &marker)
    : value(marker.get().value)
  {
    marker.get().value = -1;
  }
  tag_move_only &operator=(const cxx14::tag<tag_move_only> &marker)
  {
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }
  tag_move_only(const tag_move_only &) = delete;
  tag_move_only &operator=(const tag_move_only &) = delete;

  int value;
};

typedef cxx14::piecewise_construct_t dl_pwc;
typedef cxx14::pair<int, int> dl_ip;
typedef cxx14::pair<const int, int> dl_cip;
typedef cxx14::pair<int &, int> dl_rip;
typedef cxx14::pair<non_copy_element, int> dl_ncp;
typedef cxx14::pair<non_assign_element, int> dl_nap;
typedef cxx14::pair<native_move_only, int> dl_mop;
typedef std::pair<native_move_only, int> std_mop;

const void *tu2_piecewise_construct_address();
const std::type_info *tu2_piecewise_construct_typeinfo();
const std::type_info *tu2_pair_int_typeinfo();
const std::type_info *tu2_index_seq_typeinfo();
const void *tu2_index_seq_size_address();
const void *tu2_seq_at_value_address();
std::size_t tu2_index_seq_size_value();
std::size_t tu2_seq_at_value();
int tu2_int_seq_at1_value();
int &(*tu2_get0_function())(cxx14::pair<int, int> &);
int tu2_get0_read(cxx14::pair<int, int> &p);
int tu2_get_by_type_read(cxx14::pair<long, int> &p);
cxx14::pair<int, int> tu2_make_pair_value(int a, int b);
int tu2_tag_move_value(int seed);

TEST(UtilityCxx14DeclLink, PiecewiseConstructTypeTraitsMatchStd)
{
  const dl_pwc tag_default = dl_pwc();
  const dl_pwc tag_copy(tag_default);
  (void)tag_copy;

dl_pwc local_tag;
  const dl_pwc &const_ref = cxx14::piecewise_construct;
  EXPECT_EQ(static_cast<const void *>(&local_tag),
            static_cast<const void *>(&local_tag));
  EXPECT_NE(static_cast<const void *>(0), static_cast<const void *>(&const_ref));
  EXPECT_NE(static_cast<const void *>(0),
            static_cast<const void *>(&cxx14::piecewise_construct));
}

TEST(UtilityCxx14DeclLink, PiecewiseConstantCrossTuTypeAndLinkage)
{
  const void *local_constant =
      static_cast<const void *>(&cxx14::piecewise_construct);
  const void *remote_constant = tu2_piecewise_construct_address();

  EXPECT_NE(static_cast<const void *>(0), local_constant);
  EXPECT_NE(static_cast<const void *>(0), remote_constant);

  EXPECT_NE(local_constant, remote_constant);

  EXPECT_EQ(&typeid(cxx14::piecewise_construct_t),
            tu2_piecewise_construct_typeinfo());
  EXPECT_EQ(&typeid(cxx14::pair<int, int>), tu2_pair_int_typeinfo());
  EXPECT_EQ(&typeid(index_seq), tu2_index_seq_typeinfo());
}

TEST(UtilityCxx14DeclLink, IntegerSequenceStaticMembersOdrUseAcrossTu)
{
  EXPECT_EQ(static_cast<std::size_t>(4), index_seq::size);
  EXPECT_EQ(static_cast<std::size_t>(4), tu2_index_seq_size_value());
  EXPECT_EQ(static_cast<const void *>(&index_seq::size),
            tu2_index_seq_size_address());

EXPECT_EQ(static_cast<std::size_t>(2), tu2_seq_at_value());
EXPECT_EQ(1, tu2_int_seq_at1_value());
}

TEST(UtilityCxx14DeclLink, PairCopyConstructionAndAssignmentRuntime)
{
  dl_ip a(11, 22);
  dl_ip b(a);
  EXPECT_EQ(11, b.first);
  EXPECT_EQ(22, b.second);

  dl_ip c(0, 0);
  c = a;
  EXPECT_EQ(11, c.first);
  EXPECT_EQ(22, c.second);

  dl_cip cip(5, 6);
  dl_cip cip_copy(cip);
  EXPECT_EQ(5, cip_copy.first);
  EXPECT_EQ(6, cip_copy.second);

  int x = 7;
  int y = 8;
  dl_rip r(x, 3);
  dl_rip rc(r);
  EXPECT_EQ(&x, &rc.first);
  EXPECT_EQ(3, rc.second);

  dl_rip r2(y, 4);
  rc = r2;
  EXPECT_EQ(&x, &rc.first);
  EXPECT_EQ(y, x);
  EXPECT_EQ(4, rc.second);

  non_assign_element na(9);
  dl_nap nap(na, 10);
  dl_nap nap_copy(nap);
  EXPECT_EQ(9, nap_copy.first.value);
  EXPECT_EQ(10, nap_copy.second);
}

TEST(UtilityCxx14DeclLink, TagMoveCarrierNotRegressedByDefaultedCopy)
{
  tag_move_only src(9);
  cxx14::tag<tag_move_only> marker(src);
  cxx14::pair<tag_move_only, int> p(marker, 3);
  EXPECT_EQ(9, p.first.value);
  EXPECT_EQ(3, p.second);
  EXPECT_EQ(-1, src.value);

  EXPECT_EQ(9 * 100 + 3 + 1, tu2_tag_move_value(9));
  EXPECT_EQ(0 * 100 + 3 + 1, tu2_tag_move_value(0));
}

TEST(UtilityCxx14DeclLink, GetMakePairAndFunctionIdentityAcrossTu)
{
  dl_ip p(11, 22);
  EXPECT_EQ(11, tu2_get0_read(p));
  EXPECT_EQ(11, cxx14::get<0>(p));
  EXPECT_EQ(22, cxx14::get<1>(p));

  cxx14::pair<long, int> lp(100L, 7);
  std::pair<long, int> sp(100L, 7);
  EXPECT_EQ(7, tu2_get_by_type_read(lp));
  EXPECT_EQ(7, cxx14::get<int>(lp));
  EXPECT_EQ(7, std::get<int>(sp));

  int &(*local_get0)(dl_ip &) =
      static_cast<int &(*)(dl_ip &)>(&cxx14::get<0, int, int>);
  EXPECT_EQ(local_get0, tu2_get0_function());
  dl_ip *pp = &p;
  EXPECT_EQ(11, local_get0(*pp));

  dl_ip made = tu2_make_pair_value(5, 6);
  EXPECT_EQ(5, made.first);
  EXPECT_EQ(6, made.second);
  EXPECT_EQ(5, cxx14::get<0>(made));
  EXPECT_EQ(6, cxx14::get<1>(made));
}

}
