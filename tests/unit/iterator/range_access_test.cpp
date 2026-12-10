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
