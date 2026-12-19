// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试 · 1.1.5 异常规范审计（纯 C++98）。
//
// 契约：`docs/test-contract/iterator.md`；证据与分档见
// `docs/验证/1.1.5/iterator.md`。本 TU 只锁跨档稳定值：
//   * `istreambuf_iterator` 默认构造/`istream&`/`streambuf*` 构造、拷贝构造、
//     析构宣称为不抛；类类型 trait 精确断言受 `CXX14_TEST_TT_TRAIT_EXACT`
//     门控（旧编译器近似档跳过，现代档逐值精确）；
//   * `ostreambuf_iterator` `ostream&`/`streambuf*` 构造、拷贝构造、析构不抛，
//     `failed()` 不抛；该类无默认构造（`is_nothrow_default_constructible` 假）；
//   * 行为不因异常规范标注而改变（streambuf 迭代器读写、数组/容器 range 访问）。
// 只使用公开接口；纯 C++98，无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <sstream>
#include <streambuf>
#include <string>
#include <vector>

#include "support/cxx14_trait_exact.hpp"

namespace
{

typedef cxx14::istreambuf_iterator<char> unit_istreambuf;
typedef cxx14::ostreambuf_iterator<char> unit_ostreambuf;

} // namespace

TEST(IteratorNoexceptSpec, StreambufIteratorNothrowTraits)
{
	CXX14_EXPECT_TRAIT_TRUE((cxx14::is_nothrow_default_constructible<unit_istreambuf>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<unit_istreambuf>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<unit_istreambuf>::value));
	CXX14_EXPECT_TRAIT_TRUE((cxx14::is_nothrow_constructible<unit_istreambuf,
	                                                        std::istream&>::value));
	CXX14_EXPECT_TRAIT_TRUE((cxx14::is_nothrow_constructible<unit_istreambuf,
	                                                        std::streambuf*>::value));

	EXPECT_FALSE(
	    (cxx14::is_nothrow_default_constructible<unit_ostreambuf>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<unit_ostreambuf>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<unit_ostreambuf>::value));
	CXX14_EXPECT_TRAIT_TRUE((cxx14::is_nothrow_constructible<unit_ostreambuf,
	                                                        std::ostream&>::value));
	CXX14_EXPECT_TRAIT_TRUE((cxx14::is_nothrow_constructible<unit_ostreambuf,
	                                                        std::streambuf*>::value));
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
