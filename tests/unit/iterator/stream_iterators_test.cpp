// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <sstream>
#include <string>

#include "unit/iterator/support_iterator_fixtures.hpp"

TEST(StreamIterators, IstreamIteratorReads)
{
  typedef cxx14::istream_iterator<int> int_iterator;
  const int_iterator end;

  EXPECT_TRUE(int_iterator() == end);

  std::istringstream in("10 20 30");
  int_iterator first(in);
  ASSERT_TRUE(first != end);
  EXPECT_EQ(10, *first);
  const int& reference = *first;
  EXPECT_EQ(10, reference);
  ++first;
  EXPECT_EQ(20, *first);
  int_iterator previous = first++;
  EXPECT_EQ(20, *previous);
  EXPECT_EQ(30, *first);
  ++first;
  EXPECT_TRUE(first == end);

  std::istringstream left("1");
  std::istringstream right("2");
  int_iterator left_it(left);
  int_iterator right_it(right);
  int_iterator left_copy(left_it);
  EXPECT_TRUE(left_it == left_copy);
  EXPECT_TRUE(left_it != right_it);
  EXPECT_EQ(1, *left_it);
  EXPECT_EQ(2, *right_it);

  std::istringstream empty("");
  EXPECT_TRUE(int_iterator(empty) == end);

  std::istringstream failed("abc");
  int probe = 0;
  failed >> probe;
  ASSERT_TRUE(failed.fail());
  EXPECT_TRUE(int_iterator(failed) == end);

  std::istringstream invalid("not-a-number");
  EXPECT_TRUE(int_iterator(invalid) == end);

  int_iterator null_end;
  ++null_end;
  EXPECT_TRUE(null_end == end);
  null_end++;
  EXPECT_TRUE(null_end == end);

  std::wistringstream wide(L"42 43");
  cxx14::istream_iterator<int, wchar_t> wide_it(wide);
  EXPECT_EQ(42, *wide_it);
  ++wide_it;
  EXPECT_EQ(43, *wide_it);
}

TEST(StreamIterators, IstreamIteratorOperatorArrowAddressof)
{
  std::istringstream in("7 8");
  cxx14::istream_iterator<iterator_test_support::stream_read_trap> it(in);
  ASSERT_TRUE(it.operator->() != 0);
  EXPECT_EQ(7, it.operator->()->value);
  ++it;
  ASSERT_TRUE(it.operator->() != 0);
  EXPECT_EQ(8, it.operator->()->value);
  EXPECT_EQ(8, (*it).value);
}

TEST(StreamIterators, OstreamIteratorWrites)
{
  std::ostringstream plain;
  cxx14::ostream_iterator<int> plain_it(plain);
  *plain_it = 42;
  EXPECT_EQ("42", plain.str());

  std::ostringstream delimited;
  cxx14::ostream_iterator<int> delimited_it(delimited, ",");
  *delimited_it = 1;
  *delimited_it = 2;
  *delimited_it = 3;
  EXPECT_EQ("1,2,3,", delimited.str());

  std::ostringstream chained;
  cxx14::ostream_iterator<int> chained_it(chained);
  *chained_it++ = 5;
  *chained_it++ = 6;
  EXPECT_EQ("56", chained.str());
  EXPECT_TRUE(&*chained_it == &chained_it);
  EXPECT_TRUE(&(++chained_it) == &chained_it);
  EXPECT_TRUE(&(chained_it++) == &chained_it);

  std::ostringstream copied;
  cxx14::ostream_iterator<int> copied_source(copied, ";");
  cxx14::ostream_iterator<int> copied_it(copied_source);
  *copied_it = 9;
  EXPECT_EQ("9;", copied.str());

  std::wostringstream wide;
  cxx14::ostream_iterator<int, wchar_t> wide_it(wide, L"|");
  *wide_it = 7;
  *wide_it = 8;
  EXPECT_TRUE(wide.str() == L"7|8|");
}

TEST(StreamIterators, StreambufIterators)
{
  typedef cxx14::istreambuf_iterator<char> char_iterator;
  const char_iterator end;

  std::istringstream in("a b");
  char_iterator first(in);
  ASSERT_TRUE(first != end);
  const char cached_first = *first;
  const char cached_second = *first;
  EXPECT_EQ('a', cached_first);
  EXPECT_EQ('a', cached_second);
  char_iterator previous = first++;
  EXPECT_EQ('a', *previous);
  EXPECT_EQ(' ', *first);
  ++first;
  EXPECT_EQ('b', *first);
  ++first;
  EXPECT_TRUE(first == end);

  std::istringstream empty("");
  EXPECT_TRUE(char_iterator(empty) == end);

  char_iterator default_it;
  ++default_it;
  default_it++;
  EXPECT_TRUE(default_it == end);

  char buffer[3] = {'x', 'y', 'z'};
  iterator_test_support::range_streambuf range(buffer, buffer + 3);
  char_iterator range_it(&range);
  EXPECT_EQ('x', *range_it);
  ++range_it;
  EXPECT_EQ('y', *range_it);
  ++range_it;
  EXPECT_EQ('z', *range_it);
  ++range_it;
  EXPECT_TRUE(range_it == end);

  iterator_test_support::one_char_streambuf single('q');
  char_iterator single_it(&single);
  EXPECT_EQ('q', *single_it);
  ++single_it;
  EXPECT_TRUE(single_it == end);

  std::wistringstream wide(L"z");
  cxx14::istreambuf_iterator<wchar_t> wide_it(wide);
  EXPECT_EQ(L'z', *wide_it);
  ++wide_it;
  EXPECT_TRUE(wide_it == cxx14::istreambuf_iterator<wchar_t>());
}

TEST(StreamIterators, OstreambufIteratorWrites)
{
  std::ostringstream out;
  cxx14::ostreambuf_iterator<char> it(out);
  it = 'a';
  it = 'b';
  EXPECT_FALSE(it.failed());
  EXPECT_EQ("ab", out.str());

  EXPECT_TRUE(&*it == &it);
  EXPECT_TRUE(&(++it) == &it);
  EXPECT_TRUE(&(it++) == &it);
  EXPECT_EQ("ab", out.str());

  std::ostringstream raw_stream;
  cxx14::ostreambuf_iterator<char> raw(raw_stream.rdbuf());
  raw = 'z';
  EXPECT_FALSE(raw.failed());
  EXPECT_EQ("z", raw_stream.str());

  iterator_test_support::failing_write_streambuf failing;
  cxx14::ostreambuf_iterator<char> failing_it(&failing);
  EXPECT_FALSE(failing_it.failed());
  failing_it = 'x';
  EXPECT_TRUE(failing_it.failed());
  failing_it = 'y';
  EXPECT_TRUE(failing_it.failed());

  cxx14::ostreambuf_iterator<char> null_it(
    static_cast< ::std::streambuf*>(0));
  EXPECT_TRUE(null_it.failed());

  std::wostringstream wide;
  cxx14::ostreambuf_iterator<wchar_t> wide_it(wide);
  wide_it = L'q';
  EXPECT_FALSE(wide_it.failed());
  EXPECT_TRUE(wide.str() == L"q");
}
