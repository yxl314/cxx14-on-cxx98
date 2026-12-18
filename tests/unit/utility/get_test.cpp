// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：pair 的 tuple 接口 get<I>（可变 / const / tag 载体三形态）。
//
// 来源：docs/test-contract/utility.md §1 的 A/B 契约行（#17–#19）。
// 只使用公开接口：<cxx14/utility/utility.hpp>。无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <string>

#include "unit/utility/support_utility.hpp"

// CONTRACT: utility:17
TEST(UtilityGet, MutableReferences)
{
  // #17 get<0>/get<1>(pair&) 返回元素引用，可写穿原 pair。
  cxx14::pair<int, std::string> p(1, "one");

  int& first = cxx14::get<0>(p);
  EXPECT_EQ(&p.first, &first);
  first = 5;
  EXPECT_EQ(5, p.first);

  std::string& second = cxx14::get<1>(p);
  EXPECT_EQ(&p.second, &second);
  second = "changed";
  EXPECT_EQ("changed", p.second);

  // 非 const 元素返回非 const 引用（可绑定到非常量引用并修改）。
  int* raw = &cxx14::get<0>(p);
  EXPECT_EQ(&p.first, raw);
  *raw = 9;
  EXPECT_EQ(9, p.first);
}

// CONTRACT: utility:17
TEST(UtilityGet, ReferenceFolding)
{
  // #17 引用元素折叠为自身（BUG-UTILITY-001 回归）：pair<int&,int> 的 get<0>
  // 返回 int&，且地址就是被引用对象的地址。
  int x = 1;
  cxx14::pair<int&, int> rp(x, 2);
  int& r = cxx14::get<0>(rp);
  EXPECT_EQ(&x, &r);
  r = 42;
  EXPECT_EQ(42, x);
  EXPECT_EQ(42, rp.first);

  int y = 3;
  cxx14::pair<int, int&> rq(4, y);
  int& r2 = cxx14::get<1>(rq);
  EXPECT_EQ(&y, &r2);
  r2 = 43;
  EXPECT_EQ(43, y);

  // const 引用元素：值可读，仍折叠为同一 referent。
  int z = 5;
  cxx14::pair<const int&, int> cr(z, 6);
  const int& cz = cxx14::get<0>(cr);
  EXPECT_EQ(&z, &cz);
  EXPECT_EQ(5, cz);

  // 两个元素都是引用类型时两个下标都可用。
  int a = 7;
  int b = 8;
  cxx14::pair<int&, int&> both(a, b);
  EXPECT_EQ(&a, &cxx14::get<0>(both));
  EXPECT_EQ(&b, &cxx14::get<1>(both));
  cxx14::get<1>(both) = 80;
  EXPECT_EQ(80, b);
}

// CONTRACT: utility:18
TEST(UtilityGet, ConstReferences)
{
  // #18 get<I>(const pair&) 返回 const 元素引用（只读），地址与元素一致。
  const cxx14::pair<int, std::string> p(1, "one");

  const int& first = cxx14::get<0>(p);
  EXPECT_EQ(&p.first, &first);
  EXPECT_EQ(1, first);

  const std::string& second = cxx14::get<1>(p);
  EXPECT_EQ(&p.second, &second);
  EXPECT_EQ("one", second);

  // 常量引用可直接用于按 const 引用传参（不产生副本）。
  const int* raw = &cxx14::get<0>(p);
  EXPECT_EQ(&p.first, raw);

  // 非 const pair 也能以 const 引用视角读取（同一重载族）。
  cxx14::pair<int, std::string> q(2, "two");
  const cxx14::pair<int, std::string>& cq = q;
  EXPECT_EQ(2, cxx14::get<0>(cq));
  EXPECT_EQ("two", cxx14::get<1>(cq));
}

// CONTRACT: utility:19
TEST(UtilityGet, TagGetTrivialElement)
{
  // #19 get<I>(const tag<pair<T1,T2>>&) 返回 tag<元素>；平凡元素可直接写穿
  // 原 pair（BUG-UTILITY-004 回归：不能对 move() 返回值副本取 tag）。
  cxx14::pair<int, double> p(1, 2.0);

  cxx14::tag<int> first =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int, double> >(p));
  EXPECT_EQ(&p.first, &first.get());
  first.get() = 42;
  EXPECT_EQ(42, p.first);

  cxx14::tag<double> second =
    cxx14::get<1>(cxx14::tag<cxx14::pair<int, double> >(p));
  EXPECT_EQ(&p.second, &second.get());
  second.get() = 4.5;
  EXPECT_EQ(4.5, p.second);

  // 通过 tag<元素> 的 get() 做自增等改写也作用在原元素上。
  cxx14::tag<int> again =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int, double> >(p));
  ++again.get();
  EXPECT_EQ(43, p.first);
}

// CONTRACT: utility:19
TEST(UtilityGet, TagGetNonTrivialElement)
{
  // #19 非平凡元素（std::string）：tag 直接绑定成员左值，写穿原对象。
  cxx14::pair<std::string, int> p("before", 1);

  cxx14::tag<std::string> first =
    cxx14::get<0>(cxx14::tag<cxx14::pair<std::string, int> >(p));
  EXPECT_EQ(&p.first, &first.get());
  first.get() = "after";
  EXPECT_EQ("after", p.first);

  cxx14::tag<int> second =
    cxx14::get<1>(cxx14::tag<cxx14::pair<std::string, int> >(p));
  EXPECT_EQ(&p.second, &second.get());
  second.get() = 7;
  EXPECT_EQ(7, p.second);

  // 引用元素形态（1.1.2 ref 轮）：get<0>(tag<pair<int&,int>>) 经引用折叠返回
  // int&（C++14 get(pair&&) 的 tuple_element::type&& 对引用元素折叠为原引用），
  // 直接写穿 referent，不再套 tag<int&> 载体。
  int x = 3;
  cxx14::pair<int&, int> rp(x, 4);
  int& ref =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int&, int> >(rp));
  EXPECT_EQ(&x, &ref);
  ref = 30;
  EXPECT_EQ(30, x);

  // 可移动但不可拷贝的元素类型同样可经 tag 写穿。
  utility_test::move_only m(5);
  cxx14::tag<utility_test::move_only> tm(m);
  cxx14::pair<utility_test::move_only, int> mp(tm, 6);
  cxx14::tag<utility_test::move_only> moved_tag =
    cxx14::get<0>(cxx14::tag<cxx14::pair<utility_test::move_only, int> >(mp));
  EXPECT_EQ(&mp.first, &moved_tag.get());
  EXPECT_EQ(5, moved_tag.get().value);
}

// CONTRACT: utility:41
TEST(UtilityGet, ByTypePairForms)
{
  // #41 C++14 [pair.astuple]/4-7：get<T>(pair&) / get<T>(const pair&) 按类型
  // 取元素（T 在 pair 中恰出现一次）；返回元素引用且写穿。
  cxx14::pair<int, long> p(3, 4L);
  int& first = cxx14::get<int>(p);
  EXPECT_EQ(&p.first, &first);
  first = 30;
  EXPECT_EQ(30, p.first);

  long& second = cxx14::get<long>(p);
  EXPECT_EQ(&p.second, &second);
  second = 40L;
  EXPECT_EQ(40L, p.second);

  // const pair：const 元素引用，不可写穿。
  const cxx14::pair<int, long> cp(5, 6L);
  const int& cfirst = cxx14::get<int>(cp);
  const long& csecond = cxx14::get<long>(cp);
  EXPECT_EQ(cp.first, cfirst);
  EXPECT_EQ(cp.second, csecond);
  EXPECT_EQ(&cp.first, &cfirst);
  EXPECT_EQ(&cp.second, &csecond);

  // 顺序无关：int 在第二位时 get<int> 命中 second。
  cxx14::pair<long, int> q(7L, 8);
  EXPECT_EQ(8, cxx14::get<int>(q));
  EXPECT_EQ(&q.second, &cxx14::get<int>(q));

  // 引用元素折叠为自身（pair<int&, long> 的 get<int&> 写穿 referent）。
  int referent = 9;
  cxx14::pair<int&, long> rp(referent, 10L);
  cxx14::get<int&>(rp) = 90;
  EXPECT_EQ(90, referent);
  EXPECT_EQ(&referent, &cxx14::get<int&>(rp));
}
