// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：流迭代器（契约驱动，从 docs/test-contract/iterator.md 的
// A/B 契约行出发）。
//
// 契约行：#24（istream_iterator）、#25（ostream_iterator）、
//          #26（istreambuf_iterator）、#27（ostreambuf_iterator）。
// 只使用公开接口：<cxx14/iterator/iterator.hpp> 与宿主 C++98 iostream
// （契约明确：本库不重写 iostream，读写行为按宿主 C++98 语义）。
// 无平台/编译器分支：operator& 劫持用例按 DR 2188 语义动态断言真实地址。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <sstream>
#include <string>

#include "unit/iterator/support_iterator_fixtures.hpp"

// CONTRACT: iterator:24
TEST(StreamIterators, IstreamIteratorReads)
{
  typedef cxx14::istream_iterator<int> int_iterator;
  const int_iterator end;

  // 默认构造 = 流结束迭代器。
  EXPECT_TRUE(int_iterator() == end);

  // 读取 formatted 输入：* 返回 const T&，++ 读取下一值。
  std::istringstream in("10 20 30");
  int_iterator first(in);
  ASSERT_TRUE(first != end);
  EXPECT_EQ(10, *first);
  const int& reference = *first;
  EXPECT_EQ(10, reference);
  ++first;
  EXPECT_EQ(20, *first);
  int_iterator previous = first++;              // 后缀自增返回旧值
  EXPECT_EQ(20, *previous);
  EXPECT_EQ(30, *first);
  ++first;
  EXPECT_TRUE(first == end);                    // 读尽后等于 end

  // 两个不同 stream 的非结束迭代器不相等；同一 stream 的副本相等。
  std::istringstream left("1");
  std::istringstream right("2");
  int_iterator left_it(left);
  int_iterator right_it(right);
  int_iterator left_copy(left_it);
  EXPECT_TRUE(left_it == left_copy);
  EXPECT_TRUE(left_it != right_it);
  EXPECT_EQ(1, *left_it);
  EXPECT_EQ(2, *right_it);

  // 空流：构造即 end（*_M_stream 为假）。
  std::istringstream empty("");
  EXPECT_TRUE(int_iterator(empty) == end);

  // 已失败流：构造时 *_M_stream 即为假（三目表达式的 false 形态）。
  std::istringstream failed("abc");
  int probe = 0;
  failed >> probe;
  ASSERT_TRUE(failed.fail());
  EXPECT_TRUE(int_iterator(failed) == end);

  // 非法输入：formatted 提取失败 → 立刻成为 end。
  std::istringstream invalid("not-a-number");
  EXPECT_TRUE(int_iterator(invalid) == end);

  // 默认迭代器（_M_stream == 0）自增：空操作且保持 end 语义。
  int_iterator null_end;
  ++null_end;
  EXPECT_TRUE(null_end == end);
  null_end++;
  EXPECT_TRUE(null_end == end);

  // 宽字符实例化：CharT/Traits 显式给出。
  std::wistringstream wide(L"42 43");
  cxx14::istream_iterator<int, wchar_t> wide_it(wide);
  EXPECT_EQ(42, *wide_it);
  ++wide_it;
  EXPECT_EQ(43, *wide_it);
}

// CONTRACT: iterator:24
TEST(StreamIterators, IstreamIteratorOperatorArrowAddressof)
{
  // DR 2188/BUG-ITERATOR-003 回归：operator-> 必须绕过元素重载的 operator&。
  std::istringstream in("7 8");
  cxx14::istream_iterator<iterator_test_support::stream_read_trap> it(in);
  ASSERT_TRUE(it.operator->() != 0);
  EXPECT_EQ(7, it.operator->()->value);
  ++it;
  ASSERT_TRUE(it.operator->() != 0);
  EXPECT_EQ(8, it.operator->()->value);
  EXPECT_EQ(8, (*it).value);
}

// CONTRACT: iterator:25
TEST(StreamIterators, OstreamIteratorWrites)
{
  // 不带分隔串：只写格式化值。
  std::ostringstream plain;
  cxx14::ostream_iterator<int> plain_it(plain);
  *plain_it = 42;
  EXPECT_EQ(std::string("42"), plain.str());

  // 带分隔串：每个值后追加分隔串。
  std::ostringstream delimited;
  cxx14::ostream_iterator<int> delimited_it(delimited, ",");
  *delimited_it = 1;
  *delimited_it = 2;
  *delimited_it = 3;
  // 分隔串在每次 operator= 后追加（含最后一个值之后）。
  EXPECT_EQ(std::string("1,2,3,"), delimited.str());

  // 链式 `*out++ = v`；* 与 ++ 均返回自身。
  std::ostringstream chained;
  cxx14::ostream_iterator<int> chained_it(chained);
  *chained_it++ = 5;
  *chained_it++ = 6;
  EXPECT_EQ(std::string("56"), chained.str());
  EXPECT_TRUE(&*chained_it == &chained_it);
  EXPECT_TRUE(&(++chained_it) == &chained_it);
  EXPECT_TRUE(&(chained_it++) == &chained_it);

  // 拷贝构造保持流与分隔串。
  std::ostringstream copied;
  cxx14::ostream_iterator<int> copied_source(copied, ";");
  cxx14::ostream_iterator<int> copied_it(copied_source);
  *copied_it = 9;
  EXPECT_EQ(std::string("9;"), copied.str());

  // 宽字符实例化。
  std::wostringstream wide;
  cxx14::ostream_iterator<int, wchar_t> wide_it(wide, L"|");
  *wide_it = 7;
  *wide_it = 8;
  EXPECT_TRUE(std::wstring(L"7|8|") == wide.str());
}

// CONTRACT: iterator:26
TEST(StreamIterators, StreambufIterators)
{
  typedef cxx14::istreambuf_iterator<char> char_iterator;
  const char_iterator end;

  // 原始字符读取（含空白），缓存字符语义：重复解引用不消费。
  std::istringstream in("a b");
  char_iterator first(in);
  ASSERT_TRUE(first != end);
  const char cached_first = *first;
  const char cached_second = *first;
  EXPECT_EQ('a', cached_first);
  EXPECT_EQ('a', cached_second);
  char_iterator previous = first++;             // 后缀自增返回旧字符
  EXPECT_EQ('a', *previous);
  EXPECT_EQ(' ', *first);
  ++first;
  EXPECT_EQ('b', *first);
  ++first;
  EXPECT_TRUE(first == end);                    // EOF：等于默认 end 迭代器

  // 空流：构造即 end。
  std::istringstream empty("");
  EXPECT_TRUE(char_iterator(empty) == end);

  // 默认迭代器 ++ / ++(int) 为空操作。
  char_iterator default_it;
  ++default_it;
  default_it++;
  EXPECT_TRUE(default_it == end);

  // 自定义 streambuf：区间读取 + EOF 相等。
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

  // 单字符 streambuf：读一个字符后 sbumpc 返回 eof。
  iterator_test_support::one_char_streambuf single('q');
  char_iterator single_it(&single);
  EXPECT_EQ('q', *single_it);
  ++single_it;
  EXPECT_TRUE(single_it == end);

  // 宽字符实例化。
  std::wistringstream wide(L"z");
  cxx14::istreambuf_iterator<wchar_t> wide_it(wide);
  EXPECT_EQ(L'z', *wide_it);
  ++wide_it;
  EXPECT_TRUE(wide_it == cxx14::istreambuf_iterator<wchar_t>());
}

// CONTRACT: iterator:27
TEST(StreamIterators, OstreambufIteratorWrites)
{
  // 成功路径：operator= 调 sputc 原样写出。
  std::ostringstream out;
  cxx14::ostreambuf_iterator<char> it(out);
  it = 'a';
  it = 'b';
  EXPECT_FALSE(it.failed());
  EXPECT_EQ(std::string("ab"), out.str());

  // * / ++ / ++(int) 均返回自身（no-op）。
  EXPECT_TRUE(&*it == &it);
  EXPECT_TRUE(&(++it) == &it);
  EXPECT_TRUE(&(it++) == &it);
  EXPECT_EQ(std::string("ab"), out.str());

  // 从 streambuf 直接构造。
  std::ostringstream raw_stream;
  cxx14::ostreambuf_iterator<char> raw(raw_stream.rdbuf());
  raw = 'z';
  EXPECT_FALSE(raw.failed());
  EXPECT_EQ(std::string("z"), raw_stream.str());

  // 失败路径：sputc 返回 eof → failed() 置位；之后写入被短路（不再触碰缓冲）。
  iterator_test_support::failing_write_streambuf failing;
  cxx14::ostreambuf_iterator<char> failing_it(&failing);
  EXPECT_FALSE(failing_it.failed());
  failing_it = 'x';
  EXPECT_TRUE(failing_it.failed());
  failing_it = 'y';
  EXPECT_TRUE(failing_it.failed());

  // 空 streambuf 指针构造：构造即 failed。
  cxx14::ostreambuf_iterator<char> null_it(
    static_cast< ::std::streambuf*>(0));
  EXPECT_TRUE(null_it.failed());

  // 宽字符实例化。
  std::wostringstream wide;
  cxx14::ostreambuf_iterator<wchar_t> wide_it(wide);
  wide_it = L'q';
  EXPECT_FALSE(wide_it.failed());
  EXPECT_TRUE(std::wstring(L"q") == wide.str());
}
