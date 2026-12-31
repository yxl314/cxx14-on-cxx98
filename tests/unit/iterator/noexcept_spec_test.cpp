// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <sstream>
#include <streambuf>
#include <string>
#include <vector>

namespace
{

typedef cxx14::istreambuf_iterator<char> unit_istreambuf;
typedef cxx14::ostreambuf_iterator<char> unit_ostreambuf;

}

TEST(IteratorNoexceptSpec, StreambufIteratorNothrowTraits)
{
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<unit_istreambuf>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<unit_istreambuf>::value));

	EXPECT_FALSE(
	    (cxx14::is_nothrow_default_constructible<unit_ostreambuf>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<unit_ostreambuf>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<unit_ostreambuf>::value));
}

TEST(IteratorNoexceptSpec, StreambufIteratorBehavior)
{
	std::istringstream is("ab");
	unit_istreambuf in(is);
	unit_istreambuf end;
	EXPECT_EQ('a', *in);
	++in;
	EXPECT_EQ('b', *in);
	++in;
	EXPECT_TRUE(in.equal(end));

	std::ostringstream os;
	unit_ostreambuf out(os);
	EXPECT_FALSE(out.failed());
	*out = 'x';
	++out;
	*out = 'y';
	EXPECT_FALSE(out.failed());
	EXPECT_EQ("xy", os.str());
}

TEST(IteratorNoexceptSpec, ArrayRangeAccessBehavior)
{
	int arr[3] = {10, 20, 30};
	const int carr[2] = {40, 50};
	EXPECT_EQ(arr, cxx14::begin(arr));
	EXPECT_EQ(arr + 3, cxx14::end(arr));
	EXPECT_EQ(arr, cxx14::cbegin(arr));
	EXPECT_EQ(arr + 3, cxx14::cend(arr));
	EXPECT_EQ(30, *cxx14::rbegin(arr));
	EXPECT_EQ(30, *cxx14::crbegin(arr));
	EXPECT_EQ(arr, cxx14::rend(arr).base());
	EXPECT_EQ(arr + 3, cxx14::crbegin(arr).base());
	EXPECT_EQ(arr, cxx14::crend(arr).base());
	EXPECT_EQ(carr, cxx14::begin(carr));
	EXPECT_EQ(carr + 2, cxx14::end(carr));
	EXPECT_EQ(50, *cxx14::rbegin(carr));
}

TEST(IteratorNoexceptSpec, ContainerRangeAccessBehavior)
{
	std::vector<int> v(2, 9);
	const std::vector<int>& cv = v;
	EXPECT_EQ(v.begin(), cxx14::begin(v));
	EXPECT_EQ(v.end(), cxx14::end(v));
	EXPECT_EQ(v.begin(), cxx14::cbegin(cv));
	EXPECT_EQ(v.end(), cxx14::cend(cv));
	EXPECT_EQ(v.rbegin(), cxx14::rbegin(v));
	EXPECT_EQ(v.rend(), cxx14::rend(v));
	EXPECT_EQ(v.rbegin(), cxx14::crbegin(cv));
	EXPECT_EQ(v.rend(), cxx14::crend(cv));
}
