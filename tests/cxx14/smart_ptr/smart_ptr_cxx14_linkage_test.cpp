// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include "smart_ptr_cxx14_linkage_shared.hpp"

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>

namespace
{

struct link_base
{
  virtual ~link_base() { }
};

struct link_derived : link_base
{
};

struct long_pointer_deleter
{
  typedef long* pointer;
  void operator()(long* __p) const { delete __p; }
};

struct void_pointer_deleter
{
  typedef void* pointer;
  void operator()(void* __p) const { ::operator delete(__p); }
};

static_assert(
    cxx14::is_same<cxx14::hash<cxx14::unique_ptr<int> >::argument_type,
                   cxx14::unique_ptr<int> >::value,
    "P0-1: hash<unique_ptr<int>>::argument_type 必须为 unique_ptr<int>");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::unique_ptr<int> >::result_type,
                   std::size_t>::value,
    "P0-1: hash<unique_ptr<int>>::result_type 必须为 size_t");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::unique_ptr<int[]> >::argument_type,
                   cxx14::unique_ptr<int[]> >::value,
    "P0-1: hash<unique_ptr<int[]>>::argument_type 必须为 unique_ptr<int[]>");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::unique_ptr<int[]> >::result_type,
                   std::size_t>::value,
    "P0-1: hash<unique_ptr<int[]>>::result_type 必须为 size_t");
static_assert(
    cxx14::is_same<
        cxx14::hash<cxx14::unique_ptr<int,
                                    cxx14::default_delete<int> > >::argument_type,
        cxx14::unique_ptr<int> >::value,
    "P0-1: 显式默认删除器的 hash<unique_ptr> 与默认形式同特化");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::shared_ptr<int> >::argument_type,
                   cxx14::shared_ptr<int> >::value,
    "hash<shared_ptr<int>>::argument_type 与 C++14 Hash 契约一致（对照）");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::shared_ptr<int> >::result_type,
                   std::size_t>::value,
    "hash<shared_ptr<int>>::result_type 为 size_t（对照）");

typedef bool (cxx14::__shared_ptr<int>::*owner_before_shared_base_t)(
    const cxx14::__shared_ptr<int>&) const;
typedef bool (cxx14::__shared_ptr<int>::*owner_before_weak_base_t)(
    const cxx14::__weak_ptr<int>&) const;
typedef bool (cxx14::shared_ptr<int>::*owner_before_own_forwarder_t)(
    const cxx14::shared_ptr<int>&) const;

static_assert(
    cxx14::is_same<
        decltype(static_cast<owner_before_shared_base_t>(
            &cxx14::shared_ptr<int>::owner_before<int>)),
        owner_before_shared_base_t>::value,
    "P0-2: shared_ptr::owner_before 的 __shared_ptr 参数重载由基类提供");
static_assert(
    cxx14::is_same<
        decltype(static_cast<owner_before_weak_base_t>(
            &cxx14::shared_ptr<int>::owner_before<int>)),
        owner_before_weak_base_t>::value,
    "P0-2: shared_ptr::owner_before 的 __weak_ptr 参数重载由基类提供");
static_assert(
    !cxx14::is_convertible<
        decltype(static_cast<owner_before_shared_base_t>(
            &cxx14::shared_ptr<int>::owner_before<int>)),
        owner_before_own_forwarder_t>::value,
    "P0-2: 基类 owner_before 不是 shared_ptr 自有转发器类型");

static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<double> > >::value,
    "P0-3: shared_ptr<int> 不得从 unique_ptr<double> 构造（double* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<const int> > >::value,
    "P0-3: shared_ptr<int> 不得从 unique_ptr<const int> 构造（const int* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<int, long_pointer_deleter> > >::value,
    "P0-3: 约束按 unique_ptr<Y,D>::pointer 判断（long* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<int, void_pointer_deleter> > >::value,
    "P0-3: 约束按 unique_ptr<Y,D>::pointer 判断（void* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<link_derived>,
        cxx14::tag<cxx14::unique_ptr<link_base> > >::value,
    "P0-3: 基类 unique_ptr 不得构造派生 shared_ptr（基类* 不可转派生*）");
static_assert(
    !cxx14::is_convertible<cxx14::tag<cxx14::unique_ptr<double> >,
                            cxx14::shared_ptr<int> >::value,
    "P0-3: 不匹配的 unique_ptr 不得隐式转换构造 shared_ptr");
static_assert(
    cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<int> > >::value,
    "shared_ptr<int> 仍可从 unique_ptr<int> 构造");
static_assert(
    cxx14::is_convertible<cxx14::tag<cxx14::unique_ptr<int> >,
                           cxx14::shared_ptr<int> >::value,
    "shared_ptr<int> 从 unique_ptr<int> 的隐式转换保持");
static_assert(
    cxx14::is_constructible<
        cxx14::shared_ptr<const int>,
        cxx14::tag<cxx14::unique_ptr<int> > >::value,
    "shared_ptr<const int> 可从 unique_ptr<int> 构造（int* → const int*）");
static_assert(
    cxx14::is_constructible<
        cxx14::shared_ptr<link_base>,
        cxx14::tag<cxx14::unique_ptr<link_derived> > >::value,
    "shared_ptr<Base> 可从 unique_ptr<Derived> 构造");
static_assert(
    cxx14::is_constructible<
        cxx14::shared_ptr<int[]>,
        cxx14::tag<cxx14::unique_ptr<int[]> > >::value,
    "P0-3 数组扩展（B 边界）：shared_ptr<T[]> 保留接受 unique_ptr<T[]>");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int[]>,
        cxx14::tag<cxx14::unique_ptr<double[]> > >::value,
    "P0-3: 数组形态不匹配仍被拒绝（double* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::__shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<double> > >::value,
    "P0-3: __shared_ptr<int> 同等约束（double* 不可转 int*）");
static_assert(
    cxx14::is_constructible<
        cxx14::__shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<int> > >::value,
    "__shared_ptr<int> 仍可从 unique_ptr<int> 构造");

static_assert(
    cxx14::is_same<cxx14::unique_ptr<int>,
                   cxx14::unique_ptr<int, cxx14::default_delete<int> > >::value,
    "unique_ptr<T> 默认 _Dp = default_delete<T>");
static_assert(
    cxx14::is_same<
        cxx14::unique_ptr<int[]>,
        cxx14::unique_ptr<int[], cxx14::default_delete<int[]> > >::value,
    "unique_ptr<T[]> 默认 _Dp = default_delete<T[]>");
static_assert(
    cxx14::is_same<
        cxx14::__shared_ptr<int>,
        cxx14::__shared_ptr<int, cxx14::__default_lock_policy> >::value,
    "__shared_ptr<T> 默认 _Lp = __default_lock_policy");
static_assert(
    cxx14::is_base_of<cxx14::__shared_ptr<int>,
                       cxx14::shared_ptr<int> >::value,
    "shared_ptr<T> 继承 __shared_ptr<T, __default_lock_policy>（默认锁策略）");

}

namespace smart_ptr_linkage_test
{

AddressTable main_addresses()
{
  AddressTable __t = {
      &cxx14::make_shared<int>,
      &cxx14::make_shared<int, int>,
      &cxx14::make_unique<int>,
      &cxx14::make_unique<int, int>,
      &cxx14::make_unique<int[]>,
      &cxx14::static_pointer_cast<int, void>,
      &cxx14::const_pointer_cast<const int, int>,
      &cxx14::atomic_is_lock_free<int>,
      &cxx14::swap<int>,
      &cxx14::swap<int>,
      &cxx14::swap<int, cxx14::default_delete<int> >,
      &cxx14::operator==,
      &cxx14::operator<,
      &cxx14::operator==,
      &cxx14::operator<,
      static_cast<bool (cxx14::__shared_ptr<int>::*)(
          const cxx14::__shared_ptr<int>&) const>(
          &cxx14::shared_ptr<int>::owner_before<int>),
      static_cast<bool (cxx14::__shared_ptr<int>::*)(
          const cxx14::__weak_ptr<int>&) const>(
          &cxx14::shared_ptr<int>::owner_before<int>),
      &cxx14::hash<cxx14::shared_ptr<int> >::operator(),
      &cxx14::hash<cxx14::unique_ptr<int> >::operator(),
      &cxx14::less<cxx14::shared_ptr<int> >::operator(),
      &cxx14::shared_ptr<int>::get,
      &cxx14::shared_ptr<int>::use_count,
      &cxx14::unique_ptr<int>::get,
      &cxx14::unique_ptr<int>::release,
  };
  return __t;
}

}

TEST(SmartPtrCxx14Linkage, InlineTemplatesAndMembersShareOneAddressAcrossTUs)
{
  const smart_ptr_linkage_test::AddressTable __a =
      smart_ptr_linkage_test::main_addresses();
  const smart_ptr_linkage_test::AddressTable& __b =
      smart_ptr_linkage_test::tu2_addresses();

  EXPECT_TRUE(__a.make_shared_int == __b.make_shared_int);
  EXPECT_TRUE(__a.make_shared_int_arg == __b.make_shared_int_arg);
  EXPECT_TRUE(__a.make_unique_int == __b.make_unique_int);
  EXPECT_TRUE(__a.make_unique_int_arg == __b.make_unique_int_arg);
  EXPECT_TRUE(__a.make_unique_array == __b.make_unique_array);
  EXPECT_TRUE(__a.static_pointer_cast_int == __b.static_pointer_cast_int);
  EXPECT_TRUE(__a.const_pointer_cast_const == __b.const_pointer_cast_const);
  EXPECT_TRUE(__a.atomic_is_lock_free_int == __b.atomic_is_lock_free_int);
  EXPECT_TRUE(__a.swap_shared_int == __b.swap_shared_int);
  EXPECT_TRUE(__a.swap_weak_int == __b.swap_weak_int);
  EXPECT_TRUE(__a.swap_unique_int == __b.swap_unique_int);
  EXPECT_TRUE(__a.eq_shared_int == __b.eq_shared_int);
  EXPECT_TRUE(__a.lt_shared_int == __b.lt_shared_int);
  EXPECT_TRUE(__a.eq_unique_int == __b.eq_unique_int);
  EXPECT_TRUE(__a.lt_unique_int == __b.lt_unique_int);
  EXPECT_TRUE(__a.owner_before_shared_base == __b.owner_before_shared_base);
  EXPECT_TRUE(__a.owner_before_weak_base == __b.owner_before_weak_base);
  EXPECT_TRUE(__a.hash_shared_int == __b.hash_shared_int);
  EXPECT_TRUE(__a.hash_unique_int == __b.hash_unique_int);
  EXPECT_TRUE(__a.less_shared_int == __b.less_shared_int);
  EXPECT_TRUE(__a.shared_get == __b.shared_get);
  EXPECT_TRUE(__a.shared_use_count == __b.shared_use_count);
  EXPECT_TRUE(__a.unique_get == __b.unique_get);
  EXPECT_TRUE(__a.unique_release == __b.unique_release);

  cxx14::shared_ptr<int> __sp = smart_ptr_linkage_test::tu2_make_shared_int(7);
  EXPECT_EQ(*__sp, 7);
  EXPECT_EQ(__sp.use_count(), 1L);
  cxx14::unique_ptr<int> __u(cxx14::make_unique<int>(8));
  EXPECT_EQ(*__u, 8);
  EXPECT_EQ(cxx14::atomic_is_lock_free(&__sp),
            __a.atomic_is_lock_free_int(&__sp));
}

TEST(SmartPtrCxx14Linkage, HashUniquePtrExposesCxx14HashTypedefs)
{
  cxx14::hash<cxx14::unique_ptr<int> > __hu;
  cxx14::hash<cxx14::unique_ptr<int[]> > __hua;
  cxx14::hash<cxx14::shared_ptr<int> > __hs;
  cxx14::hash<int*> __hp;

  cxx14::unique_ptr<int> __u(new int(42));
  cxx14::unique_ptr<int> __v(new int(43));
  EXPECT_EQ(__hp(__u.get()), __hu(__u));
  EXPECT_EQ(__hp(__v.get()), __hu(__v));
  EXPECT_EQ(__hp(static_cast<int*>(0)), __hu(cxx14::unique_ptr<int>()));
  EXPECT_EQ(__hu(__u), __hu(__u));

  cxx14::unique_ptr<int[]> __au(new int[2]());
  EXPECT_EQ(__hp(__au.get()), __hua(__au));
  EXPECT_EQ(__hp(static_cast<int*>(0)), __hua(cxx14::unique_ptr<int[]>()));

  cxx14::shared_ptr<int> __sp(new int(44));
  EXPECT_EQ(__hp(__sp.get()), __hs(__sp));
}

TEST(SmartPtrCxx14Linkage, SharedPtrOwnerBeforeInheritsBaseOverloads)
{
  cxx14::shared_ptr<int> __a(new int(1));
  cxx14::shared_ptr<int> __b(new int(2));
  cxx14::weak_ptr<int> __wa(__a);
  cxx14::weak_ptr<int> __wb(__b);

  EXPECT_FALSE(__a.owner_before(__a));
  EXPECT_FALSE(__a.owner_before(__wa));
  EXPECT_FALSE(__wa.owner_before(__a));
  EXPECT_FALSE(__wa.owner_before(__wa));
  EXPECT_EQ(__a.owner_before(__b), !__b.owner_before(__a));
  EXPECT_EQ(__wa.owner_before(__wb), !__wb.owner_before(__wa));
  EXPECT_EQ(__a.owner_before(__wb), !__wb.owner_before(__a));
  EXPECT_EQ(__a.owner_before(__b), !__b.owner_before(__a));
  EXPECT_TRUE(__a.owner_before(__b) != __b.owner_before(__a));

  cxx14::__shared_ptr<int> __ba(__a);
  cxx14::__shared_ptr<int> __bb(__b);
  cxx14::__weak_ptr<int> __wba(__wa);
  cxx14::__weak_ptr<int> __wbb(__wb);

  EXPECT_FALSE(__a.owner_before(__ba));
  EXPECT_FALSE(__a.owner_before(__wba));
  EXPECT_FALSE(__ba.owner_before(__a));
  EXPECT_FALSE(__ba.owner_before(__wba));
  EXPECT_EQ(__a.owner_before(__b), __a.owner_before(__bb));
  EXPECT_EQ(__a.owner_before(__b), __a.owner_before(__wbb));
  EXPECT_EQ(__wa.owner_before(__b), __wa.owner_before(__bb));
  EXPECT_EQ(__wa.owner_before(__b), __wa.owner_before(__wbb));
  EXPECT_EQ(__a.owner_before(__bb), !__b.owner_before(__ba));
  EXPECT_EQ(__a.owner_before(__wbb), !__b.owner_before(__wba));
  EXPECT_EQ(__wa.owner_before(__wbb), !__wb.owner_before(__wba));

  cxx14::shared_ptr<int> __alias(__a, __a.get());
  cxx14::__shared_ptr<int> __balias(__alias);
  EXPECT_FALSE(__a.owner_before(__alias));
  EXPECT_FALSE(__alias.owner_before(__a));
  EXPECT_FALSE(__a.owner_before(__balias));
  EXPECT_FALSE(__balias.owner_before(__a));

  cxx14::shared_ptr<int> __empty_a;
  cxx14::shared_ptr<int> __empty_b;
  cxx14::__shared_ptr<int> __bempty(__empty_b);
  EXPECT_FALSE(__empty_a.owner_before(__empty_b));
  EXPECT_FALSE(__empty_a.owner_before(__bempty));
  EXPECT_EQ(__empty_a.owner_before(__ba), !__ba.owner_before(__empty_a));

  cxx14::owner_less<cxx14::shared_ptr<int> > __less;
  EXPECT_EQ(__a.owner_before(__b), __less(__a, __b));
  EXPECT_EQ(__a.owner_before(__wb), __less(__a, __wb));
  EXPECT_EQ(__wa.owner_before(__b), __less(__wa, __b));

  EXPECT_EQ(__a.owner_before(__b),
            smart_ptr_linkage_test::tu2_owner_before(__a, __b));
}

TEST(SmartPtrCxx14Linkage, UniquePtrConversionConstraintsMatchLwg2399)
{
  cxx14::unique_ptr<int> __u(new int(7));
  cxx14::shared_ptr<int> __sp(cxx14::move(__u));
  EXPECT_TRUE(__u.get() == 0);
  EXPECT_EQ(*__sp, 7);
  EXPECT_EQ(__sp.use_count(), 1L);

  cxx14::unique_ptr<int> __u2(new int(8));
  cxx14::__shared_ptr<int> __bsp(cxx14::move(__u2));
  EXPECT_TRUE(__u2.get() == 0);
  EXPECT_EQ(*__bsp, 8);

  cxx14::unique_ptr<link_derived> __derived(new link_derived());
  cxx14::shared_ptr<link_base> __base(cxx14::move(__derived));
  EXPECT_TRUE(__base.get() != 0);
  EXPECT_TRUE(__derived.get() == 0);

  cxx14::unique_ptr<int[]> __au(new int[3]());
  __au[1] = 9;
  cxx14::shared_ptr<int[]> __asp(cxx14::move(__au));
  EXPECT_TRUE(__au.get() == 0);
  EXPECT_EQ(__asp.get()[1], 9);

  cxx14::shared_ptr<int> __from_tu2 =
      smart_ptr_linkage_test::tu2_share_from_unique(31);
  EXPECT_EQ(*__from_tu2, 31);

  cxx14::shared_ptr<int[]> __arr_tu2 =
      smart_ptr_linkage_test::tu2_share_array_from_unique(4);
  ASSERT_TRUE(__arr_tu2.get() != 0);
  EXPECT_EQ(__arr_tu2.get()[0], 17);
}

TEST(SmartPtrCxx14Linkage, DefaultArgumentsAndTemplateDefaultsAcrossTUs)
{
  cxx14::shared_ptr<int> __s0 = cxx14::make_shared<int>();
  EXPECT_EQ(*__s0, 0);
  cxx14::shared_ptr<int> __s1 = cxx14::make_shared<int>(12);
  EXPECT_EQ(*__s1, 12);
  cxx14::shared_ptr<int> __s2 = smart_ptr_linkage_test::tu2_make_shared_int(13);
  EXPECT_EQ(*__s2, 13);
  EXPECT_EQ(__s1.use_count(), 1L);

  cxx14::unique_ptr<int> __u0(cxx14::make_unique<int>());
  EXPECT_EQ(*__u0, 0);
  cxx14::unique_ptr<int> __u1(cxx14::make_unique<int>(14));
  EXPECT_EQ(*__u1, 14);
  cxx14::unique_ptr<int[]> __ua(cxx14::make_unique<int[]>(3));
  __ua[2] = 15;
  EXPECT_EQ(__ua[2], 15);

  cxx14::unique_ptr<int> __u(new int(16));
  int* __raw = __u.get();
  cxx14::unique_ptr<int> __dst;
  smart_ptr_linkage_test::tu2_transfer_unique(__dst, __u);
  EXPECT_TRUE(__u.get() == 0);
  EXPECT_EQ(__dst.get(), __raw);
  EXPECT_EQ(*__dst, 16);

  __dst.reset();
  EXPECT_TRUE(__dst.get() == 0);
  cxx14::unique_ptr<int> __ur(new int(17));
  __ur.reset(static_cast<int*>(0));
  EXPECT_TRUE(__ur.get() == 0);

  cxx14::shared_ptr<int> __a = cxx14::make_shared<int>(21);
  cxx14::shared_ptr<int> __b = cxx14::make_shared<int>(22);
  smart_ptr_linkage_test::tu2_swap_shared(__a, __b);
  EXPECT_EQ(*__a, 22);
  EXPECT_EQ(*__b, 21);
  using cxx14::swap;
  swap(__a, __b);
  EXPECT_EQ(*__a, 21);
  EXPECT_EQ(*__b, 22);

  cxx14::unique_ptr<int> __via_memory(cxx14::memory::make_unique<int>(18));
  EXPECT_EQ(*__via_memory, 18);

  EXPECT_TRUE(cxx14::operator==(__a, __a));
  EXPECT_FALSE(cxx14::operator<(__a, __a));
  EXPECT_TRUE(cxx14::operator<(__a, __b) || cxx14::operator<(__b, __a));
  cxx14::unique_ptr<int> __m(new int(31));
  cxx14::unique_ptr<int> __n(new int(32));
  EXPECT_TRUE(cxx14::operator==(__m, __m));
  EXPECT_TRUE(cxx14::operator<(__m, __m) == false);
  EXPECT_TRUE(cxx14::operator!=(__m, __n));
}
