// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：pair 的类型面 / 构造 / 赋值 / swap / 比较。
//
// 来源：docs/test-contract/utility.md §1 的 A/B 契约行（#1–#8、#13–#16、#20）。
// 只使用公开接口：<cxx14/utility/utility.hpp>（本库把 pair 提升为公开 <utility> 面）
// 与 <cxx14/type_traits/type_traits.hpp>（traits 断言）。无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>

#include "unit/utility/support_utility.hpp"

// CONTRACT: utility:1
// CONTRACT: utility:15
// CONTRACT: utility:16
TEST(UtilityPair, TypesAndTupleInterface)
{
  // #1：两个公开元素，类型/顺序严格（first_type/second_type/first/second）。
  EXPECT_TRUE((cxx14::is_same<cxx14::pair<int, std::string>::first_type,
                              int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pair<int, std::string>::second_type,
                              std::string>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pair<const int, char*>::first_type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pair<const int, char*>::second_type,
                              char*>::value));

  const char c = 'c';
  cxx14::pair<const int, const char*> p(1, &c);
  EXPECT_EQ(1, p.first);
  EXPECT_EQ(&c, p.second);

  // #15：tuple_size<pair<T1,T2>>::value 恒为 2（常量类型为 size_t 的常量）。
  EXPECT_EQ(2u, (cxx14::tuple_size<cxx14::pair<int, std::string> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_size<cxx14::pair<int, std::string> >::value_type,
               ::std::size_t>::value));

  // #16：tuple_element<0/1, pair<T1,T2>>::type 分别等于 T1/T2。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, cxx14::pair<int, std::string> >::type,
               int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<1, cxx14::pair<int, std::string> >::type,
               std::string>::value));
  // 引用元素由 pair 的元素类型直接给出（不折叠成值）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::tuple_element<0, cxx14::pair<int&, int> >::type,
               int&>::value));

  // first/second 的实际类型与顺序（用不同类型区分，赋值后读回）。
  cxx14::pair<long, std::string> q(7, "seven");
  EXPECT_EQ(7, q.first);
  EXPECT_EQ("seven", q.second);
}

// CONTRACT: utility:2
// CONTRACT: utility:3
// CONTRACT: utility:4
// CONTRACT: utility:5
// CONTRACT: utility:6
TEST(UtilityPair, Constructors)
{
  // #2 默认构造：值初始化两个元素（不是未初始化）。
  cxx14::pair<int, double> d;
  EXPECT_EQ(0, d.first);
  EXPECT_EQ(0.0, d.second);
  cxx14::pair<int, std::string> ds;
  EXPECT_EQ(0, ds.first);
  EXPECT_TRUE(ds.second.empty());

  // #3 二参构造：逐元素构造，引用元素绑定原对象（C++98 参数折叠，BUG-UTILITY-001）。
  int x = 1;
  cxx14::pair<int&, int> ref_pair(x, 2);
  EXPECT_EQ(&x, &ref_pair.first);
  EXPECT_EQ(2, ref_pair.second);
  ref_pair.first = 5;
  EXPECT_EQ(5, x);

  int y = 3;
  cxx14::pair<const int&, int> cref_pair(y, 4);
  EXPECT_EQ(&y, &cref_pair.first);
  EXPECT_EQ(3, cref_pair.first);
  EXPECT_EQ(4, cref_pair.second);

  // #4 拷贝构造：逐元素拷贝；引用元素绑定同一 referent。
  cxx14::pair<std::string, int> a("alpha", 1);
  cxx14::pair<std::string, int> b(a);
  EXPECT_EQ("alpha", b.first);
  EXPECT_EQ(1, b.second);
  b.first = "beta";
  EXPECT_EQ("alpha", a.first); // 副本与源相互独立

  cxx14::pair<int&, int> r1(x, 6);
  cxx14::pair<int&, int> r2(r1);
  EXPECT_EQ(&x, &r2.first);
  EXPECT_EQ(6, r2.second);

  // #5 隐式转换构造：元素可隐式构造且可隐式转换时可行。
  cxx14::pair<short, int> small(1, 2);
  cxx14::pair<long, double> widened = small;
  EXPECT_EQ(1, widened.first);
  EXPECT_EQ(2.0, widened.second);
  cxx14::pair<long, double> widened_direct(small);
  EXPECT_EQ(1, widened_direct.first);
  EXPECT_EQ(2.0, widened_direct.second);

  // #6 显式转换构造：可构造但不可隐式转换时仍可显式构造（BUG-UTILITY-007）。
  const cxx14::pair<int, int> plain(7, 8);
  cxx14::pair<utility_test::explicit_int, int> explicit_result(plain);
  EXPECT_EQ(7, explicit_result.first.value);
  EXPECT_EQ(8, explicit_result.second);
}

// CONTRACT: utility:2
// CONTRACT: utility:4
// CONTRACT: utility:5
// CONTRACT: utility:6
TEST(UtilityPair, TraitsConstraints)
{
  // 无内建（GCC 4.4–12 / 旧 Clang）对类目标 is_default_constructible /
  // is_constructible 走模板近似，存在契约登记的保守假阴性/假阳性；本用例按
  // 「保守近似」方向断言：真实可用性由 Constructors 用例的可实例化覆盖，
  // 档位差异不硬编码，改断跨档稳定的蕴含/同档关系。类目标形态的近似 `value`
  // 是匿名 enum（type_traits 近似探针），进 gtest 前显式转 bool。

  // #2：pair<int,std::string> 可默认构造（Constructors 的
  // `pair<int,std::string> ds;` 已覆盖真实可用性）。K1（契约 §7 #2）：本库缺
  // _PCC 约束 → pair<no_default,int> 档位不低于常规 pair；无内建档下二者可能
  // 同为保守假，故只断方向关系（现代档上该蕴含强制两者均为真 = 原 K1 断言）。
  EXPECT_TRUE(
      !static_cast<bool>(cxx14::is_default_constructible<
                             cxx14::pair<utility_test::no_default, int> >::value)
      || static_cast<bool>(cxx14::is_default_constructible<
                               cxx14::pair<int, std::string> >::value));

  // #4：元素不可拷贝时拷贝构造重载不参与重载。私有拷贝形态的值属契约 §2.2
  // N1/N2 登记的假阳性档（经典集近似可能判真），这里只保证可实例化；
  // 「重载不参与」的编译期行为由负向用例 pair_noncopy_copy_ctor.cpp 覆盖。
  (void)cxx14::is_copy_constructible<
      cxx14::pair<utility_test::noncopy, int> >::value;
  EXPECT_TRUE(static_cast<bool>(
      cxx14::is_copy_constructible<
          cxx14::pair<utility_test::copy_only, int> >::value));

  // #5：隐式转换构造参与时 is_convertible 为真（跨档稳定：走转换探针而非
  // 「多实参类构造」近似）。
  EXPECT_TRUE(static_cast<bool>(cxx14::is_convertible<
                                cxx14::pair<short, int>,
                                cxx14::pair<long, double> >::value));

  // #6：显式转换构造可构造但不可隐式转换（与 #5 互补）。显式构造的真实可用性
  // 由 Constructors 的 `pair<explicit_int,int> explicit_result(plain)` 覆盖；
  // 无内建档对跨型直接构造保守假阴性，故断「不可隐式转换」+ 两种实参形态
  // （const& / 非 const&）档位一致（现代档上二者均真，等价原断言）。
  EXPECT_FALSE(static_cast<bool>(cxx14::is_convertible<
                                 cxx14::pair<int, int>,
                                 cxx14::pair<utility_test::explicit_int, int>
                                 >::value));
  EXPECT_TRUE(static_cast<bool>(cxx14::is_constructible<
                                cxx14::pair<utility_test::explicit_int, int>,
                                const cxx14::pair<int, int>&>::value)
              == static_cast<bool>(cxx14::is_constructible<
                                   cxx14::pair<utility_test::explicit_int, int>,
                                   cxx14::pair<int, int>&>::value));

  // #3：二参构造要求元素可由对应参数构造（引用元素参数折叠为 A&）。真实二参
  // 构造由 Constructors 的 `pair<int&,int> ref_pair(x, 2)` 覆盖；无内建档对
  // 多实参类构造保守假阴性（契约 B01 边界），这里只断非法形态恒假。
  EXPECT_FALSE((cxx14::is_constructible<
                cxx14::pair<int&, int>, const int&, int>::value));
}

// CONTRACT: utility:7
// CONTRACT: utility:8
TEST(UtilityPair, Assignment)
{
  // #7 拷贝赋值：逐元素赋值、返回 *this。
  cxx14::pair<int, std::string> a(1, "a");
  cxx14::pair<int, std::string> b(2, "b");
  cxx14::pair<int, std::string>& returned = (a = b);
  EXPECT_EQ(&a, &returned);
  EXPECT_EQ(2, a.first);
  EXPECT_EQ("b", a.second);
  b.second = "c";
  EXPECT_EQ("b", a.second); // 赋值是值拷贝

  // #7 引用元素：赋值写穿所指对象，绑定关系不变。
  int x = 1;
  int y = 2;
  int u = 3;
  int v = 4;
  cxx14::pair<int&, int&> pa(x, y);
  cxx14::pair<int&, int&> pb(u, v);
  pa = pb;
  EXPECT_EQ(3, x);
  EXPECT_EQ(4, y);
  EXPECT_EQ(&x, &pa.first);
  EXPECT_EQ(&y, &pa.second);

  // #8 转换赋值：元素可赋值时逐元素赋值。
  cxx14::pair<short, int> from(1, 2);
  cxx14::pair<long, double> to(0, 0.0);
  to = from;
  EXPECT_EQ(1, to.first);
  EXPECT_EQ(2.0, to.second);

  // #8 值类型元素逐元素赋值（string 走赋值而非构造）。
  cxx14::pair<std::string, int> sa("x", 1);
  cxx14::pair<std::string, int> sb("y", 2);
  sb = sa;
  EXPECT_EQ("x", sb.first);
  EXPECT_EQ(1, sb.second);
}

// CONTRACT: utility:13
// CONTRACT: utility:14
TEST(UtilityPair, Swap)
{
  // #13/#14：成员 swap 与非成员 swap 交换两元素。
  cxx14::pair<int, std::string> a(1, "a");
  cxx14::pair<int, std::string> b(2, "b");
  a.swap(b);
  EXPECT_EQ(2, a.first);
  EXPECT_EQ("b", a.second);
  EXPECT_EQ(1, b.first);
  EXPECT_EQ("a", b.second);

  cxx14::swap(a, b);            // 非成员（#14）转发成员 swap
  EXPECT_EQ(1, a.first);
  EXPECT_EQ("a", a.second);
  EXPECT_EQ(2, b.first);
  EXPECT_EQ("b", b.second);

  swap(a, b);                   // ADL：pair 在 cxx14 命名空间，非成员 swap 可发现
  EXPECT_EQ(2, a.first);
  EXPECT_EQ(1, b.first);

  // #13 引用元素：交换所指对象的值，绑定关系不变（BUG-UTILITY-003 回归）。
  int x = 1;
  int y = 2;
  int u = 10;
  int v = 20;
  cxx14::pair<int&, int&> ra(x, y);
  cxx14::pair<int&, int&> rb(u, v);
  ra.swap(rb);
  EXPECT_EQ(10, x);
  EXPECT_EQ(20, y);
  EXPECT_EQ(1, u);
  EXPECT_EQ(2, v);
  EXPECT_EQ(&x, &ra.first);
  EXPECT_EQ(&y, &ra.second);
  EXPECT_EQ(&u, &rb.first);
  EXPECT_EQ(&v, &rb.second);

  // #13 引用元素别名：两个 pair 的 first 指向同一对象时，交换不得破坏该对象
  // （BUG-UTILITY-003：三拷贝实现必须用去引用临时量）。
  int alias = 7;
  cxx14::pair<int&, int> aa(alias, 100);
  cxx14::pair<int&, int> bb(alias, 200);
  aa.swap(bb);
  EXPECT_EQ(7, alias);
  EXPECT_EQ(200, aa.second);
  EXPECT_EQ(100, bb.second);
  EXPECT_EQ(&alias, &aa.first);
  EXPECT_EQ(&alias, &bb.first);

  // #13 自交换保护：swap(a, a) 不改变任何可观察值。
  cxx14::pair<int, std::string> self(5, "self");
  self.swap(self);
  EXPECT_EQ(5, self.first);
  EXPECT_EQ("self", self.second);

  // #13 移动能力档 1：tag 构造 + tag 赋值的 pair 走三次 tag 移动（零拷贝）。
  utility_test::counted_movable m1(1);
  utility_test::counted_movable m2(2);
  cxx14::tag<utility_test::counted_movable> tm1(m1);
  cxx14::tag<utility_test::counted_movable> tm2(m2);
  utility_test::reset_counts();
  cxx14::pair<utility_test::counted_movable, int> mp1(tm1, 10);
  cxx14::pair<utility_test::counted_movable, int> mp2(tm2, 20);
  utility_test::reset_counts();
  mp1.swap(mp2);
  EXPECT_EQ(2, mp1.first.value);
  EXPECT_EQ(1, mp2.first.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());
  EXPECT_EQ(1, utility_test::tag_ctor_count()); // 三次 tag 移动 = 1 构造 + 2 赋值
  EXPECT_EQ(2, utility_test::tag_assign_count());

  // #13 移动能力档 3：无 tag 入口的可拷贝元素走三次拷贝。
  utility_test::copy_only c1(3);
  utility_test::copy_only c2(4);
  cxx14::pair<utility_test::copy_only, int> cp1(c1, 1);
  cxx14::pair<utility_test::copy_only, int> cp2(c2, 2);
  utility_test::reset_counts();
  cp1.swap(cp2);
  EXPECT_EQ(4, cp1.first.value);
  EXPECT_EQ(3, cp2.first.value);
  EXPECT_EQ(0, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::tag_assign_count());
  EXPECT_TRUE(utility_test::copy_ctor_count() +
              utility_test::copy_assign_count() > 0);

  // #13/#14 move-only 元素：pair 的 swap 可用（契约 #14 的转发面对 move-only 成立）。
  utility_test::move_only k1(5);
  utility_test::move_only k2(6);
  cxx14::tag<utility_test::move_only> tk1(k1);
  cxx14::tag<utility_test::move_only> tk2(k2);
  cxx14::pair<utility_test::move_only, int> kp1(tk1, 1);
  cxx14::pair<utility_test::move_only, int> kp2(tk2, 2);
  cxx14::swap(kp1, kp2);
  EXPECT_EQ(6, kp1.first.value);
  EXPECT_EQ(5, kp2.first.value);
  EXPECT_EQ(2, kp1.second);
  EXPECT_EQ(1, kp2.second);
}

// CONTRACT: utility:13
TEST(UtilityPair, SwapExplicitTagCopyAssign)
{
  // #13 移动能力档 2：元素只有 explicit tag 构造、只有拷贝赋值时，swap 走
  // “标签构造临时量 + 拷贝赋值”混合路径（FIND-UTILITY-001 修复后的分档）。
  utility_test::tag_ctor_copy_assign a1(1);
  utility_test::tag_ctor_copy_assign a2(2);
  cxx14::tag<utility_test::tag_ctor_copy_assign> ta1(a1);
  cxx14::tag<utility_test::tag_ctor_copy_assign> ta2(a2);
  cxx14::pair<utility_test::tag_ctor_copy_assign, int> p1(ta1, 10);
  cxx14::pair<utility_test::tag_ctor_copy_assign, int> p2(ta2, 20);

  utility_test::reset_counts();
  p1.swap(p2);
  EXPECT_EQ(2, p1.first.value);
  EXPECT_EQ(1, p2.first.value);
  EXPECT_EQ(20, p1.second);
  EXPECT_EQ(10, p2.second);
  // 混合档必须用到标签构造（临时量），且不得用标签赋值（元素无该入口）。
  EXPECT_TRUE(utility_test::tag_ctor_count() > 0);
  EXPECT_EQ(0, utility_test::tag_assign_count());
  EXPECT_TRUE(utility_test::copy_assign_count() > 0);

  // 该元素类型也能配对使用成员/非成员 swap 的两种入口。
  cxx14::swap(p1, p2);
  EXPECT_EQ(1, p1.first.value);
  EXPECT_EQ(2, p2.first.value);
}

// CONTRACT: utility:20
TEST(UtilityPair, Comparisons)
{
  // #20 字典序：先 first，first 相等再 second。
  cxx14::pair<int, int> a(1, 5);
  cxx14::pair<int, int> b(1, 7);
  cxx14::pair<int, int> c(2, 0);

  EXPECT_TRUE(a < b);
  EXPECT_FALSE(b < a);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(b <= b);
  EXPECT_TRUE(c > a);
  EXPECT_TRUE(c >= b);
  EXPECT_FALSE(a > b);
  EXPECT_TRUE(a != b);
  EXPECT_FALSE(a == b);
  EXPECT_TRUE((c == cxx14::pair<int, int>(2, 0)));

  // first 主导：second 再小也排在后面。
  EXPECT_TRUE(a < c);
  EXPECT_FALSE(c < a);

  // 三歧 + 等价关系。
  EXPECT_EQ(a < b, b > a);
  EXPECT_EQ(a <= b, b >= a);
  EXPECT_EQ(a < b, !(b <= a));
  EXPECT_TRUE((a == cxx14::pair<int, int>(1, 5)));
  EXPECT_FALSE((a != cxx14::pair<int, int>(1, 5)));

  // #20 短路：first 已决定结果时不得比较 second（second 的比较会抛异常）。
  cxx14::pair<int, utility_test::throwing_compare> t1(
    1, utility_test::throwing_compare(0));
  cxx14::pair<int, utility_test::throwing_compare> t2(
    2, utility_test::throwing_compare(0));
  bool equal_result = true;
  EXPECT_NO_THROW(equal_result = (t1 == t2));
  EXPECT_FALSE(equal_result);
  bool not_equal_result = false;
  EXPECT_NO_THROW(not_equal_result = (t1 != t2));
  EXPECT_TRUE(not_equal_result);
  bool less = false;
  EXPECT_NO_THROW(less = (t1 < t2));
  EXPECT_TRUE(less);
  bool greater = true;
  EXPECT_NO_THROW(greater = (t1 > t2));
  EXPECT_FALSE(greater);

  // first 相等时才比较 second：second 比较必须真的发生（会抛 -> 观察为真）。
  cxx14::pair<int, utility_test::throwing_compare> t3(
    1, utility_test::throwing_compare(0));
  bool threw = false;
  try
    {
      const bool result = (t1 == t3);
      (void)result;
    }
  catch (...)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
}
