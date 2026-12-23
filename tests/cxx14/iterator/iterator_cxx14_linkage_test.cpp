// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 1.1.9 跨 TU 链接/ODR、默认实参与 using 声明/无隐藏友元用例。
// 第二翻译单元 iterator_cxx14_linkage_test_tu2.cpp 与本文件链接为同一测试
// 可执行文件（tests/CMakeLists.txt 按 <stem>_test_*.cpp 自动收拢）。

#include "iterator_cxx14_linkage_shared.hpp"

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

namespace
{

// ---- 静态断言：默认实参/模板默认实参的公开类型与 using 声明同实体 ----

static_assert(cxx14::is_same<cxx14::size_t, ::std::size_t>::value,
              "cxx14::size_t 必须是 std::size_t 的同一类型");
static_assert(cxx14::is_same<cxx14::ptrdiff_t, ::std::ptrdiff_t>::value,
              "cxx14::ptrdiff_t 必须是 std::ptrdiff_t 的同一类型");
static_assert(
    cxx14::is_same<cxx14::iterator_traits<int*>::iterator_category,
                   cxx14::random_access_iterator_tag>::value,
    "iterator_traits<T*> 的迭代器类别");
static_assert(
    cxx14::is_same<cxx14::iterator_traits<int*>::difference_type,
                   std::ptrdiff_t>::value,
    "iterator_traits<T*>::difference_type 必须是 ptrdiff_t");
static_assert(cxx14::is_same<cxx14::istream_iterator<int>::char_type,
                             char>::value,
              "istream_iterator<T> 默认 char_type = char");
static_assert(cxx14::is_same<cxx14::istream_iterator<int>::traits_type,
                             std::char_traits<char> >::value,
              "istream_iterator<T> 默认 traits_type = char_traits<char>");
static_assert(cxx14::is_same<cxx14::istream_iterator<int>::difference_type,
                             std::ptrdiff_t>::value,
              "istream_iterator<T> 默认 difference_type = ptrdiff_t");
static_assert(cxx14::is_same<cxx14::ostream_iterator<int>::char_type,
                             char>::value,
              "ostream_iterator<T> 默认 char_type = char");
static_assert(cxx14::is_same<cxx14::ostream_iterator<int>::traits_type,
                             std::char_traits<char> >::value,
              "ostream_iterator<T> 默认 traits_type = char_traits<char>");
static_assert(
    cxx14::is_same<cxx14::istreambuf_iterator<char>::traits_type,
                   std::char_traits<char> >::value,
    "istreambuf_iterator<C> 默认 traits_type = char_traits<C>");
static_assert(
    cxx14::is_same<cxx14::ostreambuf_iterator<char>::traits_type,
                   std::char_traits<char> >::value,
    "ostreambuf_iterator<C> 默认 traits_type = char_traits<C>");

// 主 TU 侧取地址表：与 tu2 的 tu2_addresses() 字段逐项比较。
iterator_linkage_test::AddressTable main_addresses()
{
  iterator_linkage_test::AddressTable __t = {
      &cxx14::next<int*>,
      &cxx14::prev<int*>,
      &cxx14::advance<int*, std::ptrdiff_t>,
      &cxx14::distance<int*>,
      &cxx14::make_reverse_iterator<int*>,
      &cxx14::make_move_iterator<int*>,
      &cxx14::begin<int, 5>,
      &cxx14::end<int, 5>,
      &cxx14::cbegin<int, 5>,
      &cxx14::cend<int, 5>,
      &cxx14::rbegin<int, 5>,
      &cxx14::rend<int, 5>,
      &cxx14::crbegin<int, 5>,
      &cxx14::crend<int, 5>,
      &cxx14::begin<std::vector<int> >,
      &cxx14::end<std::vector<int> >,
      &cxx14::cbegin<std::vector<int> >,
      &cxx14::cend<std::vector<int> >,
      &cxx14::rbegin<std::vector<int> >,
      &cxx14::rend<std::vector<int> >,
      &cxx14::crbegin<std::vector<int> >,
      &cxx14::crend<std::vector<int> >,
      &cxx14::begin<int>,
      &cxx14::end<int>,
      &cxx14::cbegin<int>,
      &cxx14::cend<int>,
      &cxx14::back_inserter<std::vector<int> >,
      &cxx14::front_inserter<std::vector<int> >,
      &cxx14::inserter<std::vector<int> >,
      &cxx14::operator==<int*, int*>,
      &cxx14::operator==<int*, int*>,
      &cxx14::operator==<int, char, std::char_traits<char>, std::ptrdiff_t>,
      &cxx14::operator==<char, std::char_traits<char> >,
  };
  return __t;
}

} // namespace

// CONTRACT: iterator:41
TEST(IteratorLinkage, InlineFunctionTemplatesShareOneAddressAcrossTUs)
{
  const iterator_linkage_test::AddressTable __a = main_addresses();
  const iterator_linkage_test::AddressTable& __b =
      iterator_linkage_test::tu2_addresses();

  EXPECT_TRUE(__a.next_int == __b.next_int);
  EXPECT_TRUE(__a.prev_int == __b.prev_int);
  EXPECT_TRUE(__a.advance_int == __b.advance_int);
  EXPECT_TRUE(__a.distance_int == __b.distance_int);
  EXPECT_TRUE(__a.make_reverse_int == __b.make_reverse_int);
  EXPECT_TRUE(__a.make_move_int == __b.make_move_int);
  EXPECT_TRUE(__a.begin_arr == __b.begin_arr);
  EXPECT_TRUE(__a.end_arr == __b.end_arr);
  EXPECT_TRUE(__a.cbegin_arr == __b.cbegin_arr);
  EXPECT_TRUE(__a.cend_arr == __b.cend_arr);
  EXPECT_TRUE(__a.rbegin_arr == __b.rbegin_arr);
  EXPECT_TRUE(__a.rend_arr == __b.rend_arr);
  EXPECT_TRUE(__a.crbegin_arr == __b.crbegin_arr);
  EXPECT_TRUE(__a.crend_arr == __b.crend_arr);
  EXPECT_TRUE(__a.begin_vec == __b.begin_vec);
  EXPECT_TRUE(__a.end_vec == __b.end_vec);
  EXPECT_TRUE(__a.cbegin_vec == __b.cbegin_vec);
  EXPECT_TRUE(__a.cend_vec == __b.cend_vec);
  EXPECT_TRUE(__a.rbegin_vec == __b.rbegin_vec);
  EXPECT_TRUE(__a.rend_vec == __b.rend_vec);
  EXPECT_TRUE(__a.crbegin_vec == __b.crbegin_vec);
  EXPECT_TRUE(__a.crend_vec == __b.crend_vec);
  EXPECT_TRUE(__a.begin_va == __b.begin_va);
  EXPECT_TRUE(__a.end_va == __b.end_va);
  EXPECT_TRUE(__a.cbegin_va == __b.cbegin_va);
  EXPECT_TRUE(__a.cend_va == __b.cend_va);
  EXPECT_TRUE(__a.back_inserter_vec == __b.back_inserter_vec);
  EXPECT_TRUE(__a.front_inserter_vec == __b.front_inserter_vec);
  EXPECT_TRUE(__a.inserter_vec == __b.inserter_vec);
}

// CONTRACT: iterator:41
// CONTRACT: iterator:43
TEST(IteratorLinkage, ComparisonOperatorTemplatesAreInlineAcrossTUs)
{
  const iterator_linkage_test::AddressTable __a = main_addresses();
  const iterator_linkage_test::AddressTable& __b =
      iterator_linkage_test::tu2_addresses();

  // 非成员运算符模板：namespace 作用域 inline 模板（§13.5），无隐藏友元。
  EXPECT_TRUE(__a.reverse_eq == __b.reverse_eq);
  EXPECT_TRUE(__a.move_eq == __b.move_eq);
  EXPECT_TRUE(__a.istream_eq == __b.istream_eq);
  EXPECT_TRUE(__a.istreambuf_eq == __b.istreambuf_eq);

  int __arr[4] = {1, 2, 3, 4};
  cxx14::reverse_iterator<int*> __r1(__arr + 4);
  cxx14::reverse_iterator<int*> __r2(__arr + 4);
  cxx14::reverse_iterator<int*> __r3(__arr + 3);
  EXPECT_TRUE(cxx14::operator==(__r1, __r2));
  EXPECT_FALSE(cxx14::operator==(__r1, __r3));
  cxx14::move_iterator<int*> __m1(__arr);
  cxx14::move_iterator<int*> __m2(__arr);
  cxx14::move_iterator<int*> __m3(__arr + 1);
  EXPECT_TRUE(cxx14::operator==(__m1, __m2));
  EXPECT_FALSE(cxx14::operator==(__m1, __m3));
}

// CONTRACT: iterator:42
TEST(IteratorLinkage, DefaultArgumentsAndTemplateDefaultsAcrossTUs)
{
  int __arr[5] = {1, 2, 3, 4, 5};
  int* __p = __arr;

  // next/prev 的 __n = 1 默认实参（GCC 6.4 基准）。
  EXPECT_EQ(cxx14::next(__p), __arr + 1);
  EXPECT_EQ(cxx14::prev(__arr + 4), __arr + 3);
  EXPECT_EQ(iterator_linkage_test::tu2_next_default(__p), __arr + 1);
  EXPECT_EQ(iterator_linkage_test::tu2_prev_default(__arr + 4), __arr + 3);
  EXPECT_EQ(cxx14::next(__p), iterator_linkage_test::tu2_next_default(__p));
  EXPECT_EQ(cxx14::prev(__arr + 4),
            iterator_linkage_test::tu2_prev_default(__arr + 4));

  // 两个 TU 对同一指针调用单参 next/prev 结果一致（同一 inline 特化）。
  std::vector<int> __v(__arr, __arr + 5);
  EXPECT_EQ(cxx14::next(__v.begin()), __v.begin() + 1);
  EXPECT_EQ(cxx14::prev(__v.end()), __v.end() - 1);

  EXPECT_EQ(cxx14::distance(__p, __arr + 5), 5);
  EXPECT_EQ(iterator_linkage_test::tu2_distance(__p, __arr + 5), 5);
  cxx14::advance(__p, 3);
  EXPECT_EQ(__p, __arr + 3);

  // 流迭代器的模板默认实参：istream_iterator<T, char, char_traits<char>,
  // ptrdiff_t>、ostream_iterator<T, char, char_traits<char>>。
  EXPECT_EQ(iterator_linkage_test::tu2_read_istream_default(), 7);
  std::istringstream __in("9 10");
  cxx14::istream_iterator<int> __it(__in);
  cxx14::istream_iterator<int> __end;
  EXPECT_EQ(*__it, 9);
  ++__it;
  EXPECT_EQ(*__it, 10);
  ++__it;
  EXPECT_TRUE(__it == __end);

  std::ostringstream __out;
  cxx14::ostream_iterator<int> __oi(__out);
  *__oi++ = 4;
  *__oi++ = 2;
  EXPECT_EQ(__out.str(), "42");

  // 迭代器范围工厂的数组重载与容器/valarray 重载（同一公开模板族）。
  EXPECT_EQ(cxx14::begin(__arr), __arr);
  EXPECT_EQ(cxx14::end(__arr), __arr + 5);
  EXPECT_EQ(cxx14::cbegin(__arr), __arr);
  EXPECT_EQ(cxx14::cend(__arr), __arr + 5);
  EXPECT_EQ(cxx14::rbegin(__arr).base(), __arr + 5);
  EXPECT_EQ(cxx14::rend(__arr).base(), __arr);
  EXPECT_EQ(cxx14::crbegin(__arr).base(), __arr + 5);
  EXPECT_EQ(cxx14::crend(__arr).base(), __arr);
  EXPECT_EQ(cxx14::begin(__v), __v.begin());
  EXPECT_EQ(cxx14::end(__v), __v.end());
  const std::vector<int>& __cv = __v;
  EXPECT_EQ(cxx14::cbegin(__cv), __cv.begin());
  EXPECT_EQ(cxx14::cend(__cv), __cv.end());
  std::vector<int> __dst;
  cxx14::copy(cxx14::begin(__arr), cxx14::end(__arr),
              cxx14::back_inserter(__dst));
  EXPECT_EQ(__dst.size(), std::size_t(5));
  EXPECT_EQ(__dst[4], 5);
}

// CONTRACT: iterator:43
TEST(IteratorLinkage, GenericAlgorithmsUseOnlyPublicIteratorInterface)
{
  // 迭代器无隐藏友元依赖：通用算法只经 * / ++ / == / != 等公开成员与自由
  // 运算符工作（streambuf 迭代器不含容器式成员类型，仍可被 copy/find 使用）。
  std::istringstream __in("abc");
  cxx14::istreambuf_iterator<char> __first(__in);
  cxx14::istreambuf_iterator<char> __last;
  cxx14::istreambuf_iterator<char> __hit =
      cxx14::find(__first, __last, 'b');
  EXPECT_FALSE(__hit == __last);

  std::istringstream __in2("abc");
  cxx14::istreambuf_iterator<char> __first2(__in2);
  cxx14::istreambuf_iterator<char> __last2;
  std::ostringstream __out;
  cxx14::copy(__first2, __last2, cxx14::ostreambuf_iterator<char>(__out));
  EXPECT_EQ(__out.str(), "abc");

  // 跨 TU：tu2 的 copy/find 与主 TU 使用同一批 inline 迭代器模板。
  EXPECT_EQ(iterator_linkage_test::tu2_copy_streambuf_default("xyz"), "xyz");
  EXPECT_TRUE(iterator_linkage_test::tu2_find_streambuf_default("abc", 'b'));
  EXPECT_FALSE(iterator_linkage_test::tu2_find_streambuf_default("abc", 'z'));
}
