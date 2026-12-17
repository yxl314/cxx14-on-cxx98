// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：pair 的 tag 载体构造（tag+tag / tag+值 / 值+tag）、std::pair
// 互操作构造、tag 移动构造/赋值，以及 piecewise_construct_t 类型面。
//
// 来源：docs/test-contract/utility.md §1 的 A/B 契约行（#9–#12、#22、#25）。
// 只使用公开接口：<cxx14/utility/utility.hpp>。无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <string>
#include <utility>

#include "unit/utility/support_utility.hpp"

// CONTRACT: utility:9
TEST(UtilityPairTag, TagTagCtor)
{
  // #9 tag+tag 构造：两个元素都由 tag 载体就地移动构造（move-only 可用）。
  utility_test::move_only a(1);
  utility_test::move_only b(2);
  cxx14::tag<utility_test::move_only> ta(a);
  cxx14::tag<utility_test::move_only> tb(b);
  cxx14::pair<utility_test::move_only, utility_test::move_only> p(ta, tb);
  EXPECT_EQ(1, p.first.value);
  EXPECT_EQ(2, p.second.value);
  EXPECT_EQ(-1, a.value); // 源被搬空（tag 移动构造的契约行为）
  EXPECT_EQ(-1, b.value);

  // 可拷贝 + 有 tag 移动入口的元素：仍走 tag 构造（可观察计数）。
  utility_test::counted_movable c(3);
  utility_test::counted_movable d(4);
  cxx14::tag<utility_test::counted_movable> tc(c);
  cxx14::tag<utility_test::counted_movable> td(d);
  utility_test::reset_counts();
  cxx14::pair<utility_test::counted_movable, utility_test::counted_movable>
    counted(tc, td);
  EXPECT_EQ(3, counted.first.value);
  EXPECT_EQ(4, counted.second.value);
  EXPECT_EQ(2, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(-1, c.value);
  EXPECT_EQ(-1, d.value);

  // 两个元素类型不同也能各自 tag 构造。
  utility_test::move_only e(5);
  cxx14::tag<utility_test::move_only> te(e);
  cxx14::pair<utility_test::move_only, int> mixed(te, 6);
  EXPECT_EQ(5, mixed.first.value);
  EXPECT_EQ(6, mixed.second);
}

// CONTRACT: utility:10
// CONTRACT: utility:11
TEST(UtilityPairTag, TagValueCtor)
{
  // #10 tag + 值：首元素移动、次元素按值构造。
  utility_test::move_only a(1);
  cxx14::tag<utility_test::move_only> ta(a);
  cxx14::pair<utility_test::move_only, std::string> first_moved(ta, "value");
  EXPECT_EQ(1, first_moved.first.value);
  EXPECT_EQ("value", first_moved.second);
  EXPECT_EQ(-1, a.value);

  // #11 值 + tag：次元素移动、首元素按值构造。
  utility_test::move_only b(2);
  cxx14::tag<utility_test::move_only> tb(b);
  cxx14::pair<std::string, utility_test::move_only> second_moved("value2", tb);
  EXPECT_EQ("value2", second_moved.first);
  EXPECT_EQ(2, second_moved.second.value);
  EXPECT_EQ(-1, b.value);

  // #10/#11 元素为可拷贝 + tag 入口时同样走 tag 构造。
  utility_test::counted_movable c(3);
  cxx14::tag<utility_test::counted_movable> tc(c);
  utility_test::reset_counts();
  cxx14::pair<utility_test::counted_movable, int> counted(tc, 4);
  EXPECT_EQ(3, counted.first.value);
  EXPECT_EQ(4, counted.second);
  EXPECT_EQ(1, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::copy_ctor_count());

  // 非标签元素按值构造（普通二参路径），标签元素与之组合。
  utility_test::move_only d(5);
  cxx14::tag<utility_test::move_only> td(d);
  cxx14::pair<int, utility_test::move_only> leading_value(9, td);
  EXPECT_EQ(9, leading_value.first);
  EXPECT_EQ(5, leading_value.second.value);
}

// CONTRACT: utility:12
TEST(UtilityPairTag, StdPairInteropCtor)
{
  // #12 宿主 std::pair 可转成本库 pair（统一隐式；元素可构造即可）。
  const std::pair<int, std::string> host(1, "one");
  cxx14::pair<long, std::string> widened = host;
  EXPECT_EQ(1, widened.first);
  EXPECT_EQ("one", widened.second);

  cxx14::pair<long, std::string> direct(host);
  EXPECT_EQ(1, direct.first);
  EXPECT_EQ("one", direct.second);

  // C++98 std::make_pair 的结果可直接初始化本库 pair。
  cxx14::pair<int, int> from_make_pair = std::make_pair(3, 4);
  EXPECT_EQ(3, from_make_pair.first);
  EXPECT_EQ(4, from_make_pair.second);

  // #12 + K2：tag 载体的 move-only 键可经 std::pair 转成本库 pair。
  utility_test::move_only key(7);
  cxx14::tag<utility_test::move_only> tagged_key(key);
  const std::pair<cxx14::tag<utility_test::move_only>, int> carrier(tagged_key, 8);
  cxx14::pair<utility_test::move_only, int> moved(carrier);
  EXPECT_EQ(7, moved.first.value);
  EXPECT_EQ(8, moved.second);
  EXPECT_EQ(-1, key.value); // 元素由 tag 载体就地移动构造
}

// CONTRACT: utility:25
TEST(UtilityPairTag, TagMoveCtorAndAssign)
{
  // #25 pair(const tag<pair>&)（pair(pair&&) 的 C++98 载体）：逐元素 tag 移动构造。
  utility_test::move_only a(1);
  cxx14::tag<utility_test::move_only> ta(a);
  cxx14::pair<utility_test::move_only, int> source(ta, 10);
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > source_tag(source);
  cxx14::pair<utility_test::move_only, int> moved(source_tag);
  EXPECT_EQ(1, moved.first.value);
  EXPECT_EQ(10, moved.second);
  EXPECT_EQ(-1, source.first.value); // 源被搬空

  // #25 pair& operator=(const tag<pair>&)：元素 tag 赋值优先。
  utility_test::move_only b(2);
  cxx14::tag<utility_test::move_only> tb(b);
  cxx14::pair<utility_test::move_only, int> target(tb, 20);
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > target_tag(target);
  source = target_tag;
  EXPECT_EQ(2, source.first.value);
  EXPECT_EQ(20, source.second);
  EXPECT_EQ(-1, target.first.value); // 源被搬空

  // #25 无 tag 构造的元素：tag 移动构造回退为拷贝（源保持原值）。
  utility_test::copy_only c(3);
  cxx14::pair<utility_test::copy_only, int> copy_source(c, 30);
  cxx14::tag<cxx14::pair<utility_test::copy_only, int> > copy_tag(copy_source);
  cxx14::pair<utility_test::copy_only, int> copy_moved(copy_tag);
  EXPECT_EQ(3, copy_moved.first.value);
  EXPECT_EQ(30, copy_moved.second);
  EXPECT_EQ(3, c.value); // 拷贝回退：源不被搬空

  // #25 引用元素：tag 移动构造绑定同一 referent。
  int x = 4;
  cxx14::pair<int&, int> ref_source(x, 40);
  cxx14::tag<cxx14::pair<int&, int> > ref_tag(ref_source);
  cxx14::pair<int&, int> ref_moved(ref_tag);
  EXPECT_EQ(&x, &ref_moved.first);
  EXPECT_EQ(4, ref_moved.first);
  EXPECT_EQ(40, ref_moved.second);
  ref_moved.first = 41;
  EXPECT_EQ(41, x);
}

// CONTRACT: utility:22
TEST(UtilityPairTag, PiecewiseConstructType)
{
  // #22 该行是 B 类“仅类型可用”契约（C 类的 pair 分段构造入口不提供，见 #23）：
  // 类型可构造/拷贝，常量对象可 ODR 使用；运行时无可观察数据成员，故用编译期
  // 使用面 + 地址可取得来固化“对象已定义且可被引用”。
  cxx14::piecewise_construct_t local;
  cxx14::piecewise_construct_t copied(local);
  cxx14::piecewise_construct_t temporary = cxx14::piecewise_construct_t();
  copied = temporary;

  // ODR 使用常量对象：绑定引用 + 取地址（缺定义/不可访问会编译或链接失败）。
  const cxx14::piecewise_construct_t& reference = cxx14::piecewise_construct;
  const cxx14::piecewise_construct_t* address = &reference;
  EXPECT_TRUE(address != 0);

  // 可用常量对象拷贝构造局部对象（再次 ODR 使用）。
  cxx14::piecewise_construct_t global_copy(cxx14::piecewise_construct);
  copied = global_copy;
}
