// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/smart_ptr/hunt_r1_c4_01_test.cpp
//
// 回归：HUNT-R1-C4-01 —— `__shared_ptr<T, Lp>` 的**双指针对**有序比较
// （< <= > >=）曾因 compare_ops.hpp 的 lt_common 以 shared_ptr 自身类型做
// common_type（而非元素指针类型 element_type*）而不可实例化：`std::less<_CT>`
// 要求把 get() 的裸指针隐式转为 __shared_ptr（explicit 构造）→ 重载失败。
// 本用例在三档锁策略、同型/异型（含 const 元素）下断言 6 种比较可实例化，
// 且与「按存储指针的严格弱序」标准语义一致。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <functional>

namespace
{

struct base
{
  virtual ~base() { }
};

struct derived : base
{
};

template <cxx14::_Lock_policy _Lp>
void check_internal_shared_ordered()
{
  cxx14::__shared_ptr<int, _Lp> first(new int(10));
  cxx14::__shared_ptr<int, _Lp> second(new int(20));
  cxx14::__shared_ptr<int, _Lp> third(new int(30));
  cxx14::__shared_ptr<int, _Lp> first_copy(first);

  // 4 个有序运算符全部可实例化，且与存储指针的 std::less 严格全序一致
  // （标准：a < b 等价于 std::less<...>()(a.get(), b.get())）。
  EXPECT_EQ(std::less<int *>()(first.get(), second.get()), first < second);
  EXPECT_EQ(std::less<int *>()(second.get(), first.get()), second < first);
  EXPECT_EQ(!(second < first), first <= second);
  EXPECT_EQ(!(first < second), second <= first);
  EXPECT_EQ(second < first, first > second);
  EXPECT_EQ(!(first < second), first >= second);

  // 同一对象的别名拷贝：有序比较等价。
  EXPECT_TRUE(first <= first_copy);
  EXPECT_TRUE(first >= first_copy);
  EXPECT_FALSE(first < first_copy);
  EXPECT_FALSE(first > first_copy);

  // 严格弱序：非自反 + 反对称 + 三歧性 + 传递。
  EXPECT_FALSE(first < first);
  EXPECT_FALSE(first > first);
  EXPECT_FALSE(first < second && second < first);
  EXPECT_TRUE((first < second) != (second < first));
  if (first < second && second < third)
    {
      EXPECT_TRUE(first < third);
    }
  if (third < second && second < first)
    {
      EXPECT_TRUE(third < first);
    }

  // 泛型用法（std::less 主模板走 operator<）同样可用。
  EXPECT_EQ(first < second,
            (std::less<cxx14::__shared_ptr<int, _Lp> >()(first, second)));

  // 异型：同一对象在 Derived/Base 两个静态类型下的比较（common_type<D*, B*>
  // 取复合指针类型，派生→基地址调整），仍必须是严格弱序。
  cxx14::__shared_ptr<derived, _Lp> as_derived(new derived);
  cxx14::__shared_ptr<base, _Lp> as_base(as_derived, as_derived.get());
  cxx14::__shared_ptr<base, _Lp> unrelated_base(new base);
  EXPECT_TRUE(as_derived <= as_base);
  EXPECT_TRUE(as_derived >= as_base);
  EXPECT_FALSE(as_derived < as_base);
  EXPECT_FALSE(as_base < as_derived);
  EXPECT_TRUE(as_derived == as_base);

  // 无关对象之间三歧性成立（严格全序）。
  EXPECT_TRUE((as_derived < unrelated_base) != (unrelated_base < as_derived));
  EXPECT_FALSE(as_derived == unrelated_base);

  // 异型 const 元素：common_type<int*, const int*> == const int*。
  cxx14::__shared_ptr<int, _Lp> as_mutable(new int(5));
  cxx14::__shared_ptr<const int, _Lp> as_const(as_mutable, as_mutable.get());
  EXPECT_TRUE(as_const <= as_mutable);
  EXPECT_TRUE(as_const >= as_mutable);
  EXPECT_FALSE(as_const < as_mutable);
  EXPECT_FALSE(as_const > as_mutable);
}

} // namespace

// REGRESSION: HUNT-R1-C4-01
TEST(SmartPtrRegression, HuntR1C401InternalSharedOrderedComparison)
{
  check_internal_shared_ordered<cxx14::_S_single>();
  check_internal_shared_ordered<cxx14::_S_mutex>();
  check_internal_shared_ordered<cxx14::_S_atomic>();
}
