// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：range access 自由函数（契约驱动，从
// docs/test-contract/iterator.md 的 A/B 契约行出发）。
//
// 契约行：#28（begin/end，容器泛型 B 边界 + 数组 A）、#29（cbegin/cend）、
//          #30（rbegin/rend，含 const）、#31（crbegin/crend）、
//          #32（std::valarray 宿主互操作，BUG-ITERATOR-005 回归）。
// 只使用公开接口：<cxx14/iterator/iterator.hpp> 与宿主 C++98 标准库容器/字符串/
// valarray（契约明确要求宿主互操作）。
// 无平台/编译器分支：元素 operator& 劫持的真实地址由指针算术/非空判定动态断言。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <string>
#include <valarray>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

// CONTRACT: iterator:28
// CONTRACT: iterator:29
TEST(RangeAccess, ContainerBeginEnd)
{
  std::vector<int> values(3);
  values[0] = 10;
  values[1] = 20;
  values[2] = 30;

  // 非 const 容器：返回可写 iterator（类型层面可赋值给嵌套 iterator 名）。
  std::vector<int>::iterator first = cxx14::begin(values);
  std::vector<int>::iterator last = cxx14::end(values);
  EXPECT_TRUE(first == values.begin());
  EXPECT_TRUE(last == values.end());
  EXPECT_EQ(3, cxx14::distance(first, last));
  *first = 11;
  EXPECT_EQ(11, values[0]);

  // const 容器重载：返回 const_iterator。
  const std::vector<int>& const_values = values;
  std::vector<int>::const_iterator const_first = cxx14::begin(const_values);
  std::vector<int>::const_iterator const_last = cxx14::end(const_values);
  EXPECT_TRUE(const_first == const_values.begin());
  EXPECT_TRUE(const_last == const_values.end());
  EXPECT_EQ(11, *const_first);

  // cbegin/cend：始终是 const_iterator 形态（与 begin 的 const 重载区分）。
  std::vector<int>::const_iterator cfirst = cxx14::cbegin(values);
  std::vector<int>::const_iterator clast = cxx14::cend(values);
  EXPECT_TRUE(cfirst == values.begin());
  EXPECT_TRUE(clast == values.end());
  EXPECT_EQ(3, cxx14::distance(cfirst, clast));

  // 宿主 std::string。
  std::string text("ab");
  EXPECT_EQ('a', *cxx14::begin(text));
  *cxx14::begin(text) = 'z';
  EXPECT_EQ(std::string("zb"), text);
  EXPECT_EQ(2, cxx14::distance(cxx14::begin(text), cxx14::end(text)));
}

// CONTRACT: iterator:28
// CONTRACT: iterator:29
TEST(RangeAccess, Arrays)
{
  int values[3] = {1, 2, 3};

  // 一维数组 A 类语义：返回首尾指针。
  int* first = cxx14::begin(values);
  int* last = cxx14::end(values);
  EXPECT_TRUE(first == values);
  EXPECT_TRUE(last == values + 3);
  EXPECT_EQ(3, last - first);
  EXPECT_EQ(1, *first);
  *first = 9;
  EXPECT_EQ(9, values[0]);

  // 只读数组：begin/end 去 const 元素得到 const T*。
  const int const_values[3] = {4, 5, 6};
  const int* const_first = cxx14::begin(const_values);
  const int* const_last = cxx14::end(const_values);
  EXPECT_TRUE(const_first == const_values);
  EXPECT_TRUE(const_last == const_values + 3);
  EXPECT_EQ(3, const_last - const_first);

  // cbegin/cend：数组特化返回 const T*。
  const int* cfirst = cxx14::cbegin(values);
  const int* clast = cxx14::cend(values);
  EXPECT_TRUE(cfirst == values);
  EXPECT_TRUE(clast == values + 3);
  EXPECT_EQ(9, *cfirst);

  // 多维数组：begin/end 作用在最外层（_Tp = 内层数组）。
  int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int (*row_first)[3] = cxx14::begin(grid);
  int (*row_last)[3] = cxx14::end(grid);
  EXPECT_TRUE(row_first == &grid[0]);
  EXPECT_TRUE(row_last == &grid[0] + 2);
  EXPECT_EQ(2, row_last - row_first);
  EXPECT_EQ(4, row_first[1][0]);
  EXPECT_EQ(2, cxx14::distance(row_first, row_last));

  // 内层数组同样可 range access。
  int* cell_first = cxx14::begin(grid[1]);
  int* cell_last = cxx14::end(grid[1]);
  EXPECT_EQ(3, cell_last - cell_first);
  EXPECT_EQ(6, *(cell_last - 1));
}

// CONTRACT: iterator:30
TEST(RangeAccess, ReverseAccess)
{
  std::vector<int> values(3);
  values[0] = 1;
  values[1] = 2;
  values[2] = 3;

  // 非 const 容器：rbegin/rend 返回 reverse_iterator。
  std::vector<int>::reverse_iterator rfirst = cxx14::rbegin(values);
  std::vector<int>::reverse_iterator rlast = cxx14::rend(values);
  EXPECT_TRUE(rfirst == values.rbegin());
  EXPECT_TRUE(rlast == values.rend());
  EXPECT_EQ(3, *rfirst);
  int collected[3] = {0, 0, 0};
  int index = 0;
  for (std::vector<int>::reverse_iterator it = rfirst; it != rlast; ++it)
    collected[index++] = *it;
  EXPECT_EQ(3, index);
  EXPECT_EQ(3, collected[0]);
  EXPECT_EQ(2, collected[1]);
  EXPECT_EQ(1, collected[2]);

  // const 容器：const_reverse_iterator。
  const std::vector<int>& const_values = values;
  std::vector<int>::const_reverse_iterator const_rfirst =
    cxx14::rbegin(const_values);
  std::vector<int>::const_reverse_iterator const_rlast =
    cxx14::rend(const_values);
  EXPECT_TRUE(const_rfirst == const_values.rbegin());
  EXPECT_TRUE(const_rlast == const_values.rend());
  EXPECT_EQ(3, *const_rfirst);

  // 数组：rbegin/rend 返回 reverse_iterator<_Tp*>。
  int array[3] = {7, 8, 9};
  cxx14::reverse_iterator<int*> array_first = cxx14::rbegin(array);
  cxx14::reverse_iterator<int*> array_last = cxx14::rend(array);
  EXPECT_TRUE(array_first.base() == array + 3);
  EXPECT_TRUE(array_last.base() == array);
  EXPECT_EQ(9, *array_first);
  ++array_first;
  EXPECT_EQ(8, *array_first);
}

// CONTRACT: iterator:31
TEST(RangeAccess, ConstReverseAccess)
{
  std::vector<int> values(2);
  values[0] = 5;
  values[1] = 6;

  // 容器 crbegin/crend：const_reverse_iterator 形态。
  std::vector<int>::const_reverse_iterator crfirst = cxx14::crbegin(values);
  std::vector<int>::const_reverse_iterator crlast = cxx14::crend(values);
  EXPECT_TRUE(crfirst == values.rbegin());
  EXPECT_TRUE(crlast == values.rend());
  EXPECT_EQ(6, *crfirst);

  // 数组特化：crbegin/crend 返回 reverse_iterator<const _Tp*>。
  int array[3] = {1, 2, 3};
  cxx14::reverse_iterator<const int*> array_first = cxx14::crbegin(array);
  cxx14::reverse_iterator<const int*> array_last = cxx14::crend(array);
  EXPECT_TRUE(array_first.base() == array + 3);
  EXPECT_TRUE(array_last.base() == array);
  EXPECT_EQ(3, *array_first);
  ++array_first;
  EXPECT_EQ(2, *array_first);
}

// CONTRACT: iterator:32
TEST(RangeAccess, ValarrayInterop)
{
  // 非 const valarray：begin/end 返回元素指针，写穿透。
  std::valarray<int> values(3);
  values[0] = 10;
  values[1] = 20;
  values[2] = 30;
  int* first = cxx14::begin(values);
  int* last = cxx14::end(values);
  EXPECT_TRUE(first == &values[0]);
  EXPECT_EQ(3, last - first);
  EXPECT_EQ(10, *first);
  *first = 11;
  EXPECT_EQ(11, values[0]);

  // const valarray：begin/end 返回 const 指针。
  const std::valarray<int>& const_values = values;
  const int* const_first = cxx14::begin(const_values);
  const int* const_last = cxx14::end(const_values);
  EXPECT_TRUE(const_first == &values[0]);
  EXPECT_EQ(3, const_last - const_first);
  EXPECT_EQ(11, *const_first);

  // cbegin/cend：const 形态。
  const int* cfirst = cxx14::cbegin(values);
  const int* clast = cxx14::cend(values);
  EXPECT_TRUE(cfirst == &values[0]);
  EXPECT_TRUE(clast == &values[0] + 3);
  EXPECT_EQ(3, cxx14::distance(cfirst, clast));

  // 单元素 valarray：end - begin == size。
  std::valarray<int> single(1);
  EXPECT_EQ(1, cxx14::end(single) - cxx14::begin(single));
  EXPECT_EQ(0, single[0]);
  single[0] = 99;
  EXPECT_EQ(99, *cxx14::begin(single));

  // 元素重载 operator&：DR 2188 同源，begin/end 必须取真实地址。
  std::valarray<iterator_test_support::address_hijack_null> trapped(2);
  trapped[0].value = 3;
  trapped[1].value = 4;
  iterator_test_support::address_hijack_null* trapped_first =
    cxx14::begin(trapped);
  iterator_test_support::address_hijack_null* trapped_last =
    cxx14::end(trapped);
  ASSERT_TRUE(trapped_first != 0);
  EXPECT_EQ(3, trapped_first->value);
  EXPECT_TRUE(trapped_last == trapped_first + 2);
  EXPECT_EQ(2, trapped_last - trapped_first);

  const std::valarray<iterator_test_support::address_hijack_null>& const_trapped =
    trapped;
  const iterator_test_support::address_hijack_null* const_trapped_first =
    cxx14::begin(const_trapped);
  ASSERT_TRUE(const_trapped_first != 0);
  EXPECT_EQ(3, const_trapped_first->value);
  const iterator_test_support::address_hijack_null* const_trapped_last =
    cxx14::end(const_trapped);
  EXPECT_TRUE(const_trapped_last == const_trapped_first + 2);
}

// ---------------------------------------------------------------------------
// B9（HUNT-EX-B9）：容器泛型 range access 的「成员兜底」。
//
// 缺陷形态（修复前）：begin/end/cbegin/cend/rbegin/rend/crbegin/crend 的返回
// 类型直接写 `typename _Container::iterator` 等嵌套 typedef —— C++98 无法推导
// 成员调用的返回类型；cpp-sort 的 span / sized_range / string_wrapper 这类
// 「只有成员 begin/end、没有嵌套 typedef」的 range 因此不满足 cxx14::begin
// （消费方只能保留宿主 std::begin/end）。
// 修复后按 std [iterator.range] 语义：
//   * 有嵌套 typedef → 用 typedef（既有行为逐字不变）；
//   * 无 typedef 但有成员 → 以成员调用类型为返回类型（CXX14_TYPEOF 推导）；
//   * 都没有 → 无匹配函数（SFINAE 失败，不是硬错误）。
// 判据：成员-only range 的 8 个入口与成员调用语义一致；指针/自定义迭代器返回
// 形态、const/非 const 对象、反向访问、写穿透、distance/advance 全部可用；
// 数组、宿主 std 容器、本库容器（有嵌套 typedef）行为不回退。
// ---------------------------------------------------------------------------
namespace
{

// 指针返回的成员-only range：没有任何嵌套 typedef。
struct member_only_range
{
  int data[3];
  member_only_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
};

// 带 const 成员重载的成员-only range：const 对象得到 const 指针。
struct member_only_const_range
{
  int data[3];
  member_only_const_range()
  {
    data[0] = 4;
    data[1] = 5;
    data[2] = 6;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
  const int* begin() const { return data; }
  const int* end() const { return data + 3; }
};

// 成员返回自定义迭代器（非指针）的成员-only range。
struct member_only_custom_range
{
  int data[3];
  iterator_test_support::counters ops;
  member_only_custom_range()
  {
    data[0] = 7;
    data[1] = 8;
    data[2] = 9;
  }
  iterator_test_support::random_counting_iterator begin()
  {
    return iterator_test_support::random_counting_iterator(data, &ops);
  }
  iterator_test_support::random_counting_iterator end()
  {
    return iterator_test_support::random_counting_iterator(data + 3, &ops);
  }
  iterator_test_support::random_counting_iterator begin() const
  {
    return iterator_test_support::random_counting_iterator(data, 0);
  }
  iterator_test_support::random_counting_iterator end() const
  {
    return iterator_test_support::random_counting_iterator(data + 3, 0);
  }
};

// 反向成员（rbegin/rend）返回 cxx14::reverse_iterator 的成员-only range。
struct member_only_reverse_range
{
  int data[3];
  member_only_reverse_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  cxx14::reverse_iterator<int*> rbegin()
  { return cxx14::reverse_iterator<int*>(data + 3); }
  cxx14::reverse_iterator<int*> rend()
  { return cxx14::reverse_iterator<int*>(data); }
  cxx14::reverse_iterator<const int*> rbegin() const
  { return cxx14::reverse_iterator<const int*>(data + 3); }
  cxx14::reverse_iterator<const int*> rend() const
  { return cxx14::reverse_iterator<const int*>(data); }
};

} // namespace

// CONTRACT: iterator:28
// CONTRACT: iterator:29
TEST(RangeAccess, MemberOnlyRangeBeginEnd)
{
  // 非 const 成员-only range：begin/end 返回成员调用类型（int*）。
  member_only_range values;
  int* first = cxx14::begin(values);
  int* last = cxx14::end(values);
  EXPECT_TRUE(first == values.data);
  EXPECT_TRUE(last == values.data + 3);
  EXPECT_EQ(1, *first);
  EXPECT_EQ(3, cxx14::distance(first, last));

  // cbegin/cend 走 const 成员形态：无 const 重载的成员-only range 不可用，
  // 这里只对带 const 成员的 range 断言（缺 const 成员时 cbegin 无匹配，
  // 与 std::cbegin 要求一致）。
  member_only_const_range writeable;
  int* writable_first = cxx14::begin(writeable);
  *writable_first = 40;
  EXPECT_EQ(40, writeable.data[0]);
  EXPECT_EQ(3, cxx14::distance(cxx14::begin(writeable), cxx14::end(writeable)));

  const member_only_const_range& read_only = writeable;
  const int* const_first = cxx14::begin(read_only);
  const int* const_last = cxx14::end(read_only);
  EXPECT_TRUE(const_first == writeable.data);
  EXPECT_TRUE(const_last == writeable.data + 3);
  EXPECT_EQ(40, *const_first);

  // cbegin/cend：const 形态（成员-only range 的 const 成员调用）。
  const int* cfirst = cxx14::cbegin(writeable);
  const int* clast = cxx14::cend(writeable);
  EXPECT_TRUE(cfirst == writeable.data);
  EXPECT_TRUE(clast == writeable.data + 3);
  EXPECT_EQ(3, cxx14::distance(cfirst, clast));

  // 成员返回自定义迭代器（非指针）：返回类型由成员调用推导。
  member_only_custom_range custom;
  iterator_test_support::random_counting_iterator cit = cxx14::begin(custom);
  iterator_test_support::random_counting_iterator cend = cxx14::end(custom);
  EXPECT_EQ(7, *cit);
  EXPECT_EQ(3, cxx14::distance(cit, cend));
  int sum = 0;
  for (; cit != cend; ++cit) sum += *cit;
  EXPECT_EQ(24, sum);

  // advance/next 与自定义迭代器类别（cxx14 tag）一致。
  iterator_test_support::random_counting_iterator advanced = cxx14::begin(custom);
  cxx14::advance(advanced, 2);
  EXPECT_EQ(9, *advanced);
  EXPECT_EQ(8, *cxx14::next(cxx14::begin(custom)));

  // 有嵌套 typedef 的宿主 std 容器仍走 typedef 档（既有行为不回退）。
  std::vector<int> host(3);
  host[0] = 10;
  std::vector<int>::iterator host_first = cxx14::begin(host);
  std::vector<int>::iterator host_last = cxx14::end(host);
  EXPECT_TRUE(host_first == host.begin());
  EXPECT_TRUE(host_last == host.end());

  // 本库容器迭代器同样走 typedef 档。
  cxx14::vector<int> own(2);
  own[0] = 21;
  cxx14::vector<int>::iterator own_first = cxx14::begin(own);
  cxx14::vector<int>::iterator own_last = cxx14::end(own);
  EXPECT_TRUE(own_first == own.begin());
  EXPECT_TRUE(own_last == own.end());
  EXPECT_EQ(21, *own_first);

  // 原生数组：既有重载优先级不变（成员/typedef 档对数组替换失败）。
  int native[3] = {11, 12, 13};
  int* native_first = cxx14::begin(native);
  int* native_last = cxx14::end(native);
  EXPECT_TRUE(native_first == native);
  EXPECT_EQ(3, native_last - native_first);
  const int* native_cfirst = cxx14::cbegin(native);
  EXPECT_TRUE(native_cfirst == native);
}

// CONTRACT: iterator:30
// CONTRACT: iterator:31
TEST(RangeAccess, MemberOnlyRangeReverseAccess)
{
  // 非 const：rbegin/rend 返回成员调用类型（cxx14::reverse_iterator<int*>）。
  member_only_reverse_range values;
  cxx14::reverse_iterator<int*> rfirst = cxx14::rbegin(values);
  cxx14::reverse_iterator<int*> rlast = cxx14::rend(values);
  EXPECT_EQ(3, *rfirst);
  EXPECT_TRUE(rlast.base() == values.data);
  int collected[3] = {0, 0, 0};
  int index = 0;
  for (cxx14::reverse_iterator<int*> it = rfirst; it != rlast; ++it)
    collected[index++] = *it;
  EXPECT_EQ(3, collected[0]);
  EXPECT_EQ(2, collected[1]);
  EXPECT_EQ(1, collected[2]);
  EXPECT_EQ(3, cxx14::distance(rfirst, rlast));

  // const：rbegin/rend/crbegin/crend 走 const 成员形态。
  const member_only_reverse_range& read_only = values;
  cxx14::reverse_iterator<const int*> crfirst = cxx14::rbegin(read_only);
  cxx14::reverse_iterator<const int*> crlast = cxx14::rend(read_only);
  EXPECT_EQ(3, *crfirst);
  EXPECT_TRUE(crlast.base() == values.data);
  EXPECT_EQ(3, cxx14::distance(crfirst, crlast));

  cxx14::reverse_iterator<const int*> ccrfirst = cxx14::crbegin(values);
  cxx14::reverse_iterator<const int*> ccrlast = cxx14::crend(values);
  EXPECT_EQ(3, *ccrfirst);
  EXPECT_TRUE(ccrlast.base() == values.data);

  // 数组反向访问（既有数组重载）行为不变。
  int native[3] = {1, 2, 3};
  cxx14::reverse_iterator<int*> arr_first = cxx14::rbegin(native);
  cxx14::reverse_iterator<int*> arr_last = cxx14::rend(native);
  EXPECT_EQ(3, *arr_first);
  EXPECT_TRUE(arr_last.base() == native);
  cxx14::reverse_iterator<const int*> arr_cfirst = cxx14::crbegin(native);
  EXPECT_EQ(3, *arr_cfirst);
}
