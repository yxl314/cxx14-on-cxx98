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
#include <type_traits>
#include <vector>

namespace {

template <typename Tag>
void expect_empty_literal_tag()
{
}

template <typename Adapter>
void expect_value_semantics_adapter()
{
}

}

TEST(IteratorCxx14TypeAttributes, MutableCacheMembersKeepConstStreambufIteratorUsable)
{
  std::istringstream input("AB");
  const cxx14::istreambuf_iterator<char> first(input);
  const cxx14::istreambuf_iterator<char> last;

  EXPECT_EQ('A', *first);
  EXPECT_EQ('A', *first);
  EXPECT_FALSE(first.equal(last));
  EXPECT_TRUE(last.equal(last));

  const cxx14::istreambuf_iterator<char> first_copy(first);
  EXPECT_TRUE(first_copy.equal(first));
  EXPECT_FALSE(first_copy.equal(last));

  cxx14::istreambuf_iterator<char> scan(input);
  EXPECT_EQ('A', *scan);
  ++scan;
  EXPECT_EQ('B', *scan);
  EXPECT_FALSE(scan.equal(last));
  EXPECT_EQ('B', *scan);

  const cxx14::istreambuf_iterator<char> scan_copy(scan);
  EXPECT_TRUE(scan_copy.equal(scan));
}
