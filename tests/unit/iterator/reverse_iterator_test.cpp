// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：reverse_iterator / make_reverse_iterator（契约驱动，从
// docs/test-contract/iterator.md 的 A/B 契约行出发）。
//
// 契约行：#12（类型/构造/base）、#13（operator*）、#14（operator-> 绕过重载
//          operator&）、#15（算术 ++/--/+/+=/-/-=/[]）、#16（比较/差，含跨
//          const）、#17（make_reverse_iterator）。
// 只使用公开接口：<cxx14/iterator/iterator.hpp> 与宿主 C++98 标准库容器。
// 无平台/编译器分支：operator& 劫持的真实地址一律由数组指针算术给出，不硬编码平台。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <iterator>
#include <list>

#include "unit/iterator/support_iterator_fixtures.hpp"

namespace
{
typedef ::std::bidirectional_iterator_tag host_bidirectional_category;
} // namespace

// CONTRACT: iterator:12
TEST(ReverseIterator, TypedefsAndConstruction)
{
  int values[3] = {10, 20, 30};

  // 五件套 = 底层 iterator_traits 映射。
  typedef cxx14::reverse_iterator<int*> reverse_type;
  EXPECT_TRUE((cxx14::is_same<reverse_type::iterator_type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::reference, int&>::value));

  // 默认构造：底层指针值为 0（不要求可解引用）。
  reverse_type default_constructed;
  EXPECT_TRUE(default_constructed.base() == 0);

  // 显式构造 + base()。
  reverse_type from_pointer(values + 3);
  EXPECT_TRUE(from_pointer.base() == values + 3);
  EXPECT_EQ(30, *from_pointer);

  // 拷贝构造保持底层位置。
  reverse_type copy_constructed(from_pointer);
  EXPECT_TRUE(copy_constructed.base() == values + 3);
  EXPECT_EQ(30, *copy_constructed);

  // 跨类型（const 方向）转换构造。
  cxx14::reverse_iterator<const int*> const_reverse(from_pointer);
  EXPECT_TRUE(const_reverse.base() == values + 3);
  EXPECT_EQ(30, *const_reverse);

  // 非指针底层：双向迭代器也能适配（类别/值类型随底层 traits）。
  std::list<int> list_values;
  list_values.push_back(1);
  list_values.push_back(2);
  list_values.push_back(3);
  typedef cxx14::reverse_iterator<std::list<int>::iterator> list_reverse_type;
  // 底层是宿主 std 迭代器：category 原样转发宿主 tag（::std::bidirectional）。
  EXPECT_TRUE((cxx14::is_same<list_reverse_type::iterator_category,
                              host_bidirectional_category>::value));
  EXPECT_TRUE((cxx14::is_same<list_reverse_type::value_type, int>::value));
  list_reverse_type list_reverse(list_values.end());
  EXPECT_EQ(3, *list_reverse);
  ++list_reverse;
  EXPECT_EQ(2, *list_reverse);
}

// CONTRACT: iterator:13
// CONTRACT: iterator:15
// CONTRACT: iterator:16
// CONTRACT: iterator:17
TEST(ReverseIterator, DereferenceAndArithmetic)
{
  int values[6] = {0, 1, 2, 3, 4, 5};
  typedef cxx14::reverse_iterator<int*> reverse_type;

  // #13：*r == *(base() - 1)，且不把值缓存进迭代器。
  reverse_type r(values + 3);
  EXPECT_EQ(*(values + 2), *r);
  EXPECT_EQ(values + 2, &*r);
  *r = 42;                       // 返回真实引用：写穿透到底层数组
  EXPECT_EQ(42, values[2]);

  // #15：[] 等价 *(r + n)，n 任意正负。
  EXPECT_EQ(values[2], r[0]);
  EXPECT_EQ(values[1], r[1]);
  EXPECT_EQ(values[0], r[2]);
  EXPECT_EQ(values[3], r[-1]);

  // #15：++/-- 与底层方向相反；后缀返回旧值。
  reverse_type step(values + 3);
  EXPECT_TRUE((++step).base() == values + 2);
  EXPECT_EQ(values[1], *step);
  reverse_type post_increment = step++;
  EXPECT_TRUE(post_increment.base() == values + 2);
  EXPECT_TRUE(step.base() == values + 1);
  reverse_type post_decrement = step--;
  EXPECT_TRUE(post_decrement.base() == values + 1);
  EXPECT_TRUE(step.base() == values + 2);
  EXPECT_TRUE((--step).base() == values + 3);

  // #15：r + n 底层 -n；r - n 底层 +n；+= / -= 同向。
  EXPECT_TRUE((r + 2).base() == values + 1);
  EXPECT_TRUE((r - 2).base() == values + 5);
  reverse_type compound(values + 3);
  compound += 2;
  EXPECT_TRUE(compound.base() == values + 1);
  compound -= 3;
  EXPECT_TRUE(compound.base() == values + 4);

  // #16：同一类型的全套比较 + 差。
  reverse_type low(values + 1);
  reverse_type high(values + 4);
  EXPECT_EQ(high.base(), (high + 0).base());
  reverse_type low_copy(values + 1);
  EXPECT_TRUE(low == low_copy);
  EXPECT_FALSE(low == high);
  EXPECT_TRUE(low != high);
  // 迭代器方向反转：base 越大，reverse_iterator 越小。
  EXPECT_TRUE(high < low);
  EXPECT_TRUE(low > high);
  EXPECT_TRUE(high <= low);
  EXPECT_TRUE(low >= high);
  EXPECT_TRUE(low <= low_copy);
  EXPECT_TRUE(low >= low_copy);
  EXPECT_EQ(high.base() - low.base(), low - high);

  // #16：跨 const 比较/差（混合类型重载）。
  cxx14::reverse_iterator<const int*> const_low(values + 1);
  EXPECT_TRUE(const_low == low);
  EXPECT_FALSE(const_low == high);
  EXPECT_TRUE(const_low != high);
  EXPECT_TRUE(high < const_low);
  EXPECT_TRUE(const_low > high);
  EXPECT_TRUE(const_low <= low);
  EXPECT_TRUE(const_low >= low);
  EXPECT_EQ(high.base() - low.base(), const_low - high);

  // #15/#16：混合类型 operator+ 左侧消费（n + r）。
  EXPECT_TRUE(((1 + low)).base() == low.base() - 1);
  EXPECT_TRUE((0 + low).base() == low.base());

  // #17：make_reverse_iterator 等价于 reverse_iterator(i)。
  reverse_type made = cxx14::make_reverse_iterator(values + 3);
  EXPECT_TRUE(made.base() == values + 3);
  EXPECT_EQ(*r, *made);

  // #13：反向遍历整段（双向迭代器适配）。
  std::list<int> list_values;
  list_values.push_back(1);
  list_values.push_back(2);
  list_values.push_back(3);
  cxx14::reverse_iterator<std::list<int>::iterator> list_first(list_values.end());
  cxx14::reverse_iterator<std::list<int>::iterator> list_last(list_values.begin());
  int collected[3] = {0, 0, 0};
  int index = 0;
  for (; list_first != list_last; ++list_first)
    collected[index++] = *list_first;
  EXPECT_EQ(3, index);
  EXPECT_EQ(3, collected[0]);
  EXPECT_EQ(2, collected[1]);
  EXPECT_EQ(1, collected[2]);
}

// CONTRACT: iterator:14
TEST(ReverseIterator, OperatorArrowUsesAddressof)
{
  // 普通指针：operator-> 返回元素真实地址。
  int values[3] = {10, 20, 30};
  cxx14::reverse_iterator<int*> plain(values + 3);
  EXPECT_TRUE(plain.operator->() == values + 2);
  EXPECT_EQ(30, *(plain.operator->()));

  // DR 2188/LWG 1052 三形态回归（BUG-ITERATOR-002）：裸 & 会得到代理地址 /
  // 空指针 / const 指针；必须用 addressof 语义取元素真实地址。
  // 真实地址由数组指针算术给出（不经过被重载的 operator&）。

  // 形态一：operator& 返回代理地址。
  iterator_test_support::address_hijack_proxy proxy_values[3];
  proxy_values[0].value = 11;
  proxy_values[1].value = 21;
  proxy_values[2].value = 31;
  cxx14::reverse_iterator<iterator_test_support::address_hijack_proxy*> proxy_it(
    proxy_values + 3);
  ASSERT_TRUE(proxy_it.operator->() != 0);
  EXPECT_TRUE(proxy_it.operator->() == proxy_values + 2);
  EXPECT_EQ(31, proxy_it->value);
  EXPECT_EQ(21, (proxy_it + 1)->value);

  // 形态二：operator& 返回空指针。
  iterator_test_support::address_hijack_null null_values[3];
  null_values[0].value = 12;
  null_values[1].value = 22;
  null_values[2].value = 32;
  cxx14::reverse_iterator<iterator_test_support::address_hijack_null*> null_it(
    null_values + 3);
  ASSERT_TRUE(null_it.operator->() != 0);
  EXPECT_TRUE(null_it.operator->() == null_values + 2);
  EXPECT_EQ(32, null_it->value);

  // 形态三：只有 const 限定 operator&（裸 & 得到 const 指针）。
  iterator_test_support::address_hijack_const_only const_values[3];
  const_values[0].value = 13;
  const_values[1].value = 23;
  const_values[2].value = 33;
  cxx14::reverse_iterator<iterator_test_support::address_hijack_const_only*>
    const_it(const_values + 3);
  ASSERT_TRUE(const_it.operator->() != 0);
  EXPECT_TRUE(const_it.operator->() == const_values + 2);
  EXPECT_EQ(33, const_it->value);
}
