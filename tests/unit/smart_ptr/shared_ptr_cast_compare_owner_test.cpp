// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 单元测试：shared_ptr 比较 / owner 语义 / pointer_cast / hash / less。
//
// 契约行：S10、S11、S12、S21。
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与 "unit/smart_ptr/support_smart_ptr_types.hpp"。
// 无平台/编译器分支；断言对象 = 相等/序关系、get()、use_count、hash 关系。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

namespace
{

using smart_ptr_test_support::base;
using smart_ptr_test_support::both_bases;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::left_base;
using smart_ptr_test_support::sibling_derived;

} // namespace

// CONTRACT: smart_ptr:S10
// swap（成员/非成员）：交换所持指针与控制块。
TEST(SharedPtrOrder, swap_exchanges_owners)
{
  cxx14::shared_ptr<int> a(new int(1));
  cxx14::shared_ptr<int> b(new int(2));
  int* const raw_a = a.get();
  int* const raw_b = b.get();

  a.swap(b);
  EXPECT_EQ(raw_b, a.get());
  EXPECT_EQ(raw_a, b.get());
  EXPECT_EQ(1L, a.use_count());
  EXPECT_EQ(1L, b.use_count());

  cxx14::swap(a, b);
  EXPECT_EQ(raw_a, a.get());
  EXPECT_EQ(raw_b, b.get());
}

// CONTRACT: smart_ptr:S10
// owner_before：同一控制块双向 false；不同控制块满足严格弱序（含别名）。
TEST(SharedPtrOrder, owner_before_same_and_different_blocks)
{
  cxx14::shared_ptr<int> a(new int(1));
  cxx14::shared_ptr<int> b(a);
  cxx14::shared_ptr<int> alias(a, a.get());
  cxx14::shared_ptr<int> other(new int(2));

  EXPECT_FALSE(a.owner_before(b));
  EXPECT_FALSE(b.owner_before(a));
  EXPECT_FALSE(a.owner_before(alias));
  EXPECT_FALSE(alias.owner_before(a));

  // 不同控制块：反对称、非自反。
  EXPECT_FALSE(a.owner_before(a));
  EXPECT_EQ(a.owner_before(other), !other.owner_before(a));

  // 三个不同控制块的 owner 序必须传递。
  cxx14::shared_ptr<int> third(new int(3));
  const bool ab = a.owner_before(other);
  const bool bc = other.owner_before(third);
  if (ab && bc)
    {
      EXPECT_TRUE(a.owner_before(third));
    }
  const bool ac = a.owner_before(third);
  if (ac && third.owner_before(other))
    {
      EXPECT_TRUE(a.owner_before(other));
    }
}

// CONTRACT: smart_ptr:S10
// owner_less：同 owner（含别名）双向 false；异 owner 与 owner_before 一致；
// 混合 shared_ptr/weak_ptr 形态可用。
TEST(SharedPtrOrder, owner_less)
{
  cxx14::shared_ptr<int> a(new int(1));
  cxx14::shared_ptr<int> alias(a, a.get());
  cxx14::shared_ptr<int> other(new int(2));

  cxx14::owner_less<cxx14::shared_ptr<int> > less;
  EXPECT_FALSE(less(a, alias));
  EXPECT_FALSE(less(alias, a));
  EXPECT_EQ(a.owner_before(other), less(a, other));
  EXPECT_EQ(other.owner_before(a), less(other, a));
  EXPECT_EQ(less(a, other), !less(other, a));   // 不同 owner 时为严格序

  cxx14::owner_less<cxx14::weak_ptr<int> > weak_less;
  cxx14::weak_ptr<int> wa(a);
  cxx14::weak_ptr<int> wother(other);
  EXPECT_FALSE(weak_less(wa, wa));
  EXPECT_EQ(wa.owner_before(wother), weak_less(wa, wother));

  // 混合实参：shared_ptr 与 weak_ptr 可直接比较 owner。
  cxx14::owner_less<cxx14::shared_ptr<int> > mixed;
  EXPECT_FALSE(mixed(a, wa));
  EXPECT_FALSE(mixed(wa, a));
}

// CONTRACT: smart_ptr:S11
// 6 种比较（同型/异型/nullptr 两侧）：按存储指针比较，与 get() 关系一致。
TEST(SharedPtrOrder, comparisons_same_and_cross_type)
{
  cxx14::shared_ptr<derived> d1(new derived(1));
  cxx14::shared_ptr<derived> d2(new derived(2));
  cxx14::shared_ptr<base> b1(d1);
  cxx14::shared_ptr<base> b2(d2);

  EXPECT_EQ(d1.get() == d2.get(), d1 == d2);
  EXPECT_EQ(d1.get() != d2.get(), d1 != d2);
  EXPECT_EQ(d1.get() < d2.get(), d1 < d2);
  EXPECT_EQ(d1.get() <= d2.get(), d1 <= d2);
  EXPECT_EQ(d1.get() > d2.get(), d1 > d2);
  EXPECT_EQ(d1.get() >= d2.get(), d1 >= d2);

  // 同型相等：拷贝构造持有同一指针。
  cxx14::shared_ptr<derived> d1_copy(d1);
  EXPECT_TRUE(d1 == d1_copy);
  EXPECT_FALSE(d1 != d1_copy);
  EXPECT_FALSE(d1 < d1_copy);
  EXPECT_TRUE(d1 <= d1_copy);
  EXPECT_FALSE(d1 > d1_copy);
  EXPECT_TRUE(d1 >= d1_copy);

  // 异型比较：派生 shared_ptr 与基 shared_ptr（同一对象/不同对象）。
  EXPECT_TRUE(d1 == b1);
  EXPECT_FALSE(d1 != b1);
  EXPECT_FALSE(d1 < b1);
  EXPECT_FALSE(b1 < d1);
  EXPECT_TRUE(d1 <= b1);
  EXPECT_TRUE(d1 >= b1);
  EXPECT_TRUE(d1 != b2);
  EXPECT_EQ(b1.get() < b2.get(), b1 < b2);
  EXPECT_EQ(b1.get() <= b2.get(), b1 <= b2);
  EXPECT_EQ(b1.get() > b2.get(), b1 > b2);
  EXPECT_EQ(b1.get() >= b2.get(), b1 >= b2);
}

// CONTRACT: smart_ptr:S11
// nullptr 两侧：空 shared_ptr 与非空对象、空 shared_ptr 与空指针常量的 6 种比较。
TEST(SharedPtrOrder, comparisons_against_nullptr)
{
  cxx14::shared_ptr<int> empty;
  cxx14::shared_ptr<int> nonnull(new int(1));

  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(0 != empty);
  EXPECT_FALSE(empty < 0);
  EXPECT_FALSE(0 < empty);
  EXPECT_TRUE(empty <= 0);
  EXPECT_TRUE(0 <= empty);
  EXPECT_FALSE(empty > 0);
  EXPECT_FALSE(0 > empty);
  EXPECT_TRUE(empty >= 0);
  EXPECT_TRUE(0 >= empty);

  EXPECT_FALSE(nonnull == 0);
  EXPECT_FALSE(0 == nonnull);
  EXPECT_TRUE(nonnull != 0);
  EXPECT_TRUE(0 != nonnull);
  EXPECT_FALSE(nonnull < 0);
  EXPECT_TRUE(0 < nonnull);
  EXPECT_FALSE(nonnull <= 0);
  EXPECT_TRUE(0 <= nonnull);
  EXPECT_TRUE(nonnull > 0);
  EXPECT_FALSE(0 > nonnull);
  EXPECT_TRUE(nonnull >= 0);
  EXPECT_FALSE(0 >= nonnull);

  // 两个空 shared_ptr 相等。
  cxx14::shared_ptr<int> empty2;
  EXPECT_TRUE(empty == empty2);
  EXPECT_FALSE(empty < empty2);
}

// CONTRACT: smart_ptr:S11
// 多继承回归（BUG-SMARTPTR-002）：同一对象经派生/基类别名的异型比较必须 ==
// 且双向不可 <（严格弱序一致），不得因地址调整而既 == 又 <。
TEST(SharedPtrOrder, mi_aliases_compare_consistently)
{
  cxx14::shared_ptr<both_bases> both(new both_bases);
  cxx14::shared_ptr<left_base> as_left(both);
  ASSERT_NE(static_cast<left_base*>(0), as_left.get());
  ASSERT_NE(static_cast<both_bases*>(0), both.get());
  EXPECT_EQ(static_cast<left_base*>(both.get()), as_left.get());

  // 同一对象、同一 owner：== 为真；< 两侧均假（严格弱序一致）。
  EXPECT_TRUE(both == as_left);
  EXPECT_TRUE(as_left == both);
  EXPECT_FALSE(both != as_left);
  EXPECT_FALSE(both < as_left);
  EXPECT_FALSE(as_left < both);
  EXPECT_TRUE(both <= as_left);
  EXPECT_TRUE(as_left <= both);
  EXPECT_FALSE(both > as_left);
  EXPECT_FALSE(as_left > both);
  EXPECT_TRUE(both >= as_left);
  EXPECT_TRUE(as_left >= both);

  // 另一个 both 对象与第一个对象/基类别名：全序方向一致。
  cxx14::shared_ptr<both_bases> other(new both_bases);
  const bool other_less = other.get() < both.get();
  EXPECT_EQ(other_less, other < both);
  EXPECT_EQ(!other_less, other >= both);
  EXPECT_EQ(other_less, !(both <= other));
  EXPECT_EQ(other_less, both > other);
}

// CONTRACT: smart_ptr:S12
// static_pointer_cast：地址按基类调整，共享计数；dynamic_pointer_cast 成功/失败；
// const_pointer_cast 去 const。
TEST(SharedPtrOrder, pointer_casts)
{
  cxx14::shared_ptr<derived> d(new derived(4));
  EXPECT_EQ(1L, d.use_count());

  cxx14::shared_ptr<base> up = cxx14::static_pointer_cast<base>(d);
  EXPECT_EQ(static_cast<base*>(d.get()), up.get());
  EXPECT_EQ(2L, d.use_count());
  EXPECT_EQ(2L, up.use_count());
  EXPECT_EQ(4, up->base_value);

  // dynamic_pointer_cast 成功：返回同一对象、共享计数。
  cxx14::shared_ptr<derived> down = cxx14::dynamic_pointer_cast<derived>(up);
  ASSERT_NE(static_cast<derived*>(0), down.get());
  EXPECT_EQ(d.get(), down.get());
  EXPECT_EQ(3L, d.use_count());
  EXPECT_EQ(2, down->kind());

  // dynamic_pointer_cast 失败：返回空 shared_ptr，不影响计数。
  cxx14::shared_ptr<base> sibling(new sibling_derived());
  cxx14::shared_ptr<derived> failed =
      cxx14::dynamic_pointer_cast<derived>(sibling);
  EXPECT_EQ(static_cast<derived*>(0), failed.get());
  EXPECT_EQ(0L, failed.use_count());
  EXPECT_EQ(1L, sibling.use_count());

  // 空 shared_ptr 上做 dynamic_cast：返回空。
  cxx14::shared_ptr<base> empty;
  EXPECT_EQ(static_cast<derived*>(0),
            cxx14::dynamic_pointer_cast<derived>(empty).get());

  // const_pointer_cast：去掉 const，指针值不变、共享计数。
  cxx14::shared_ptr<const derived> const_d(d);
  cxx14::shared_ptr<derived> mutable_d =
      cxx14::const_pointer_cast<derived>(const_d);
  EXPECT_EQ(d.get(), mutable_d.get());
  EXPECT_EQ(4, mutable_d->base_value);
  EXPECT_EQ(2, mutable_d->kind());

  // 同一指针经三种 cast 往返后仍共享控制块。
  EXPECT_EQ(d.get(), mutable_d.get());
  EXPECT_EQ(5L, mutable_d.use_count());
  EXPECT_EQ(5L, d.use_count());
}

// CONTRACT: smart_ptr:S21
// hash<shared_ptr>：按 get() 计算，与 hash<T*> 一致；同 owner 同指针同值。
TEST(SharedPtrOrder, hash_uses_stored_pointer)
{
  cxx14::shared_ptr<int> p(new int(7));
  cxx14::shared_ptr<int> copy(p);
  cxx14::shared_ptr<int> alias(p, p.get());

  cxx14::hash<cxx14::shared_ptr<int> > hasher;
  cxx14::hash<int*> pointer_hasher;

  EXPECT_EQ(pointer_hasher(p.get()), hasher(p));
  EXPECT_EQ(hasher(p), hasher(copy));
  EXPECT_EQ(hasher(p), hasher(alias));

  cxx14::shared_ptr<int> empty;
  EXPECT_EQ(pointer_hasher(static_cast<int*>(0)), hasher(empty));

  cxx14::shared_ptr<int> another(new int(8));
  EXPECT_EQ(pointer_hasher(another.get()), hasher(another));
}

// CONTRACT: smart_ptr:S21
// less<shared_ptr>：按存储指针的严格弱序；与 std::less<T*> 判定一致。
TEST(SharedPtrOrder, less_uses_stored_pointer)
{
  cxx14::shared_ptr<int> a(new int(1));
  cxx14::shared_ptr<int> b(new int(2));
  cxx14::less<cxx14::shared_ptr<int> > less;
  cxx14::less<int*> pointer_less;

  EXPECT_EQ(pointer_less(a.get(), b.get()), less(a, b));
  EXPECT_EQ(pointer_less(b.get(), a.get()), less(b, a));
  EXPECT_FALSE(less(a, a));
  EXPECT_FALSE(less(a, b) && less(b, a));

  cxx14::shared_ptr<int> a_copy(a);
  EXPECT_FALSE(less(a, a_copy));
  EXPECT_FALSE(less(a_copy, a));
}
