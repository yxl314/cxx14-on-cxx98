// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator · 1.1.5 异常规范审计（C++14 标准模式）· A5：noexcept 精确定位与 std 对拍。
//
// 契约：`docs/test-contract/iterator.md`；证据与分档见
// `docs/验证/1.1.5/iterator.md`。N4140 与 GCC 6.4 参考口径：
//   * [istreambuf.iterator]：默认/istream&/streambuf* 构造、拷贝构造、析构
//     `noexcept`；[ostreambuf.iterator]：ostream&/streambuf* 构造、`failed()`
//     `noexcept`；
//   * [iterator.range]：数组 `begin/end/cbegin/cend` 与 `cbegin/cend(const C&)`
//     `noexcept`；容器 `cbegin/cend` 为条件 `noexcept`（C++98 不可表达，B 类）；
//   * 其余迭代器（reverse/move/insert/stream iterator、数组 rbegin/rend、
//     valarray、泛型 begin/end 等）在 N4140 与 GCC 6.4 均无 noexcept。
// 现代 libstdc++（GCC 13）按 C++17 强化了其中若干项，属已登记 P2；本 TU 对
// P0/P2 分别断言 cxx14 值与参考值，并与 std 对拍“参考一致”的行。
// 编译标准：-std=c++14（见 tests/cxx14/README.md）；测试源码不写平台/版本分支。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <istream>
#include <iterator>
#include <ostream>
#include <sstream>
#include <streambuf>
#include <string>
#include <type_traits>
#include <utility>
#include <valarray>
#include <vector>

#include <gtest/gtest.h>

#include "support/cxx14_std14_checks.hpp"

namespace
{

typedef cxx14::istreambuf_iterator<char> a5_istreambuf;
typedef cxx14::ostreambuf_iterator<char> a5_ostreambuf;

/* P0：streambuf 迭代器无条件 noexcept 与 std（C++14 口径）逐表达式一致。 */
static_assert(noexcept(cxx14::istreambuf_iterator<char>()),
              "P0: istreambuf_iterator 默认构造须 noexcept");
static_assert(noexcept(cxx14::istreambuf_iterator<char>()) ==
                  noexcept(std::istreambuf_iterator<char>()),
              "istreambuf_iterator 默认构造与 std 不一致");
static_assert(noexcept(cxx14::istreambuf_iterator<char>(
                  std::declval<std::istream&>())),
              "P0: istreambuf_iterator(istream&) 须 noexcept");
static_assert(noexcept(cxx14::istreambuf_iterator<char>(
                  std::declval<std::istream&>())) ==
                  noexcept(cxx14::istreambuf_iterator<char>(
                      std::declval<std::istream&>())),
              "istreambuf_iterator(istream&) 表达式稳定性");
static_assert(noexcept(cxx14::istreambuf_iterator<char>(
                  std::declval<std::streambuf*>())),
              "P0: istreambuf_iterator(streambuf*) 须 noexcept");
static_assert(noexcept(cxx14::istreambuf_iterator<char>(
                  std::declval<const a5_istreambuf&>())),
              "P0: istreambuf_iterator 拷贝构造须 noexcept（平凡拷贝）");
static_assert(noexcept(cxx14::ostreambuf_iterator<char>(
                  std::declval<std::ostream&>())),
              "P0: ostreambuf_iterator(ostream&) 须 noexcept");
static_assert(noexcept(cxx14::ostreambuf_iterator<char>(
                  std::declval<std::ostream&>())) ==
                  noexcept(std::ostreambuf_iterator<char>(
                      std::declval<std::ostream&>())),
              "ostreambuf_iterator(ostream&) 与 std 不一致");
static_assert(noexcept(cxx14::ostreambuf_iterator<char>(
                  std::declval<std::streambuf*>())),
              "P0: ostreambuf_iterator(streambuf*) 须 noexcept");
static_assert(noexcept(cxx14::ostreambuf_iterator<char>(
                  std::declval<const a5_ostreambuf&>())),
              "P0: ostreambuf_iterator 拷贝构造须 noexcept（平凡拷贝）");
static_assert(noexcept(std::declval<const a5_ostreambuf&>().failed()),
              "P0: ostreambuf_iterator::failed() 须 noexcept");
static_assert(noexcept(std::declval<const a5_ostreambuf&>().failed()) ==
                  noexcept(std::declval<const std::ostreambuf_iterator<char>&>()
                               .failed()),
              "ostreambuf_iterator::failed() 与 std 不一致");

/* 可构造性/赋值/自增等操作在 N4140 与 GCC 6.4 均非 noexcept：不得添加。 */
static_assert(!noexcept(std::declval<const a5_istreambuf&>().equal(
                  std::declval<const a5_istreambuf&>())),
              "istreambuf_iterator::equal 不应声明 noexcept");
static_assert(!noexcept(*std::declval<a5_istreambuf&>()),
              "istreambuf_iterator::operator* 不应声明 noexcept");
static_assert(!noexcept(++std::declval<a5_istreambuf&>()),
              "istreambuf_iterator::operator++ 不应声明 noexcept");
static_assert(!noexcept(std::declval<a5_ostreambuf&>() = 'a'),
              "ostreambuf_iterator::operator= 不应声明 noexcept");

/* A4 精确档：nothrow trait 与 std 逐值对拍（GCC 5–12 回退档按 type_traits
   1.1.4 B-1 能力契约降级，见 docs/验证/1.1.5/iterator.md §5）。 */
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_default_constructible, a5_istreambuf);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_copy_constructible, a5_istreambuf);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_constructible, a5_istreambuf, std::istream&);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_constructible, a5_istreambuf,
                        std::streambuf*);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_destructible, a5_istreambuf);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_copy_constructible, a5_ostreambuf);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_constructible, a5_ostreambuf, std::ostream&);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_constructible, a5_ostreambuf,
                        std::streambuf*);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_destructible, a5_ostreambuf);
CXX14_STD14_VALUE_EQ_IF(CXX14_TEST_TT_A4_NOTHROW_EXACT,
                        is_nothrow_default_constructible, a5_ostreambuf);

/* P0：数组范围访问无条件 noexcept（N4140 [iterator.range]）与 std 一致。 */
static_assert(noexcept(cxx14::begin(std::declval<int (&)[3]>())),
              "P0: begin(T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::end(std::declval<int (&)[3]>())),
              "P0: end(T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::cbegin(std::declval<int (&)[3]>())),
              "P0: cbegin(T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::cend(std::declval<int (&)[3]>())),
              "P0: cend(T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::begin(std::declval<int (&)[3]>())) ==
                  noexcept(std::begin(std::declval<int (&)[3]>())),
              "begin(array) 与 std 不一致");
static_assert(noexcept(cxx14::end(std::declval<int (&)[3]>())) ==
                  noexcept(std::end(std::declval<int (&)[3]>())),
              "end(array) 与 std 不一致");
static_assert(noexcept(cxx14::cbegin(std::declval<int (&)[3]>())) ==
                  noexcept(std::cbegin(std::declval<int (&)[3]>())),
              "cbegin(array) 与 std 不一致");
static_assert(noexcept(cxx14::cend(std::declval<int (&)[3]>())) ==
                  noexcept(std::cend(std::declval<int (&)[3]>())),
              "cend(array) 与 std 不一致");
static_assert(noexcept(cxx14::begin(std::declval<const int (&)[3]>())),
              "P0: begin(const T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::end(std::declval<const int (&)[3]>())),
              "P0: end(const T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::cbegin(std::declval<const int (&)[3]>())),
              "P0: cbegin(const T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::cend(std::declval<const int (&)[3]>())),
              "P0: cend(const T(&)[N]) 须 noexcept");

/* P2：N4140/GCC 6.4 无 noexcept、现代 libstdc++ 强化项——保持参考值。 */
static_assert(!noexcept(cxx14::rbegin(std::declval<int (&)[3]>())),
              "P2: 数组 rbegin 在 N4140/GCC 6.4 无 noexcept");
static_assert(!noexcept(cxx14::rend(std::declval<int (&)[3]>())),
              "P2: 数组 rend 在 N4140/GCC 6.4 无 noexcept");
static_assert(!noexcept(cxx14::crbegin(std::declval<int (&)[3]>())),
              "crbegin(array) 无 noexcept（与 std 一致）");
static_assert(!noexcept(cxx14::crend(std::declval<int (&)[3]>())),
              "crend(array) 无 noexcept（与 std 一致）");
static_assert(!noexcept(cxx14::begin(std::declval<std::valarray<int>&>())),
              "P2: valarray begin 在 N4140/GCC 6.4 无 noexcept");
static_assert(!noexcept(cxx14::end(std::declval<std::valarray<int>&>())),
              "P2: valarray end 在 N4140/GCC 6.4 无 noexcept");
static_assert(!noexcept(cxx14::cbegin(std::declval<const std::valarray<int>&>())),
              "P2: valarray cbegin 在 N4140/GCC 6.4 无 noexcept");
static_assert(!noexcept(cxx14::cend(std::declval<const std::valarray<int>&>())),
              "P2: valarray cend 在 N4140/GCC 6.4 无 noexcept");

/* 泛型容器：N4140 仅 cbegin/cend 为条件 noexcept；C++98 无 noexcept 运算符/
   decltype 无法表达条件规范 → B（登记 docs/验证/1.1.5/iterator.md §2/§5）。 */
static_assert(!noexcept(cxx14::begin(std::declval<std::vector<int>&>())),
              "容器 begin 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::end(std::declval<std::vector<int>&>())),
              "容器 end 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::rbegin(std::declval<std::vector<int>&>())),
              "容器 rbegin 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::rend(std::declval<std::vector<int>&>())),
              "容器 rend 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::crbegin(std::declval<const std::vector<int>&>())),
              "容器 crbegin 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::crend(std::declval<const std::vector<int>&>())),
              "容器 crend 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::cbegin(std::declval<const std::vector<int>&>())),
              "B: 容器 cbegin 条件 noexcept 在 C++98 不可表达");
static_assert(!noexcept(cxx14::cend(std::declval<const std::vector<int>&>())),
              "B: 容器 cend 条件 noexcept 在 C++98 不可表达");

/* 其余迭代器在 N4140 与 GCC 6.4 全无 noexcept：保持；现代 std 强化项为 P2。 */
typedef cxx14::reverse_iterator<int*> a5_rev;
typedef cxx14::move_iterator<int*> a5_move;
static_assert(!noexcept(cxx14::reverse_iterator<int*>()),
              "P2: reverse_iterator 默认构造无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(a5_rev(std::declval<int*>())),
              "P2: reverse_iterator(iterator) 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(a5_rev(std::declval<const a5_rev&>())),
              "P2: reverse_iterator 拷贝构造无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(a5_rev(std::declval<const cxx14::reverse_iterator<const int*>&>())),
              "P2: reverse_iterator 转换拷贝无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(std::declval<const a5_rev&>().base()),
              "P2: reverse_iterator::base 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(*std::declval<const a5_rev&>()),
              "reverse_iterator::operator* 无 noexcept（与 std 一致）");
static_assert(!noexcept(++std::declval<a5_rev&>()),
              "reverse_iterator::operator++ 无 noexcept（与 std 一致）");
static_assert(!noexcept(std::declval<a5_rev&>() + 1),
              "reverse_iterator operator+ 无 noexcept（与 std 一致）");
static_assert(!noexcept(a5_move()),
              "move_iterator 默认构造无 noexcept（与 std 一致）");
static_assert(!noexcept(a5_move(std::declval<int*>())),
              "move_iterator(iterator) 无 noexcept（与 std 一致）");
static_assert(noexcept(a5_move(std::declval<const a5_move&>())),
              "move_iterator 拷贝构造（平凡成员）应 noexcept");
static_assert(noexcept(a5_move(std::declval<const a5_move&>())) ==
                  noexcept(std::move_iterator<int*>(
                      std::declval<const std::move_iterator<int*>&>())),
              "move_iterator 拷贝构造 noexcept 与 std 不一致");
static_assert(!noexcept(cxx14::move_iterator<const int*>(
                  std::declval<const a5_move&>())),
              "move_iterator 转换构造无 noexcept（与 std 一致）");
static_assert(!noexcept(std::declval<const a5_move&>().base()),
              "move_iterator::base 无 noexcept（与 std 一致）");
static_assert(!noexcept(*std::declval<const a5_move&>()),
              "move_iterator::operator* 无 noexcept（与 std 一致）");
static_assert(!noexcept(cxx14::istream_iterator<int>()),
              "P2: istream_iterator 默认构造无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::istream_iterator<int>(
                  std::declval<std::istream&>())),
              "istream_iterator(istream&) 无 noexcept（与 std 一致）");
static_assert(!noexcept(*std::declval<cxx14::istream_iterator<int>&>()),
              "istream_iterator::operator* 无 noexcept（与 std 一致）");
static_assert(!noexcept(cxx14::ostream_iterator<int>(
                  std::declval<std::ostream&>())),
              "P2: ostream_iterator(ostream&) 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::ostream_iterator<int>(
                  std::declval<std::ostream&>(), "*")),
              "P2: ostream_iterator(ostream&, const char*) 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(std::declval<cxx14::ostream_iterator<int>&>() = 1),
              "ostream_iterator::operator= 无 noexcept（与 std 一致）");
static_assert(!noexcept(*std::declval<cxx14::ostream_iterator<int>&>()),
              "P2: ostream_iterator::operator* 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(++std::declval<cxx14::ostream_iterator<int>&>()),
              "P2: ostream_iterator::operator++ 无 noexcept（N4140/GCC 6.4）");
static_assert(!noexcept(cxx14::back_insert_iterator<std::vector<int>>(
                  std::declval<std::vector<int>&>())),
              "back_insert_iterator 构造无 noexcept（与 std 一致）");
static_assert(!noexcept(cxx14::front_insert_iterator<std::vector<int>>(
                  std::declval<std::vector<int>&>())),
              "front_insert_iterator 构造无 noexcept（与 std 一致）");
static_assert(!noexcept(cxx14::insert_iterator<std::vector<int>>(
                  std::declval<std::vector<int>&>(),
                  std::declval<std::vector<int>::iterator>())),
              "insert_iterator 构造无 noexcept（与 std 一致）");

TEST(IteratorCxx14A5Noexcept, StreambufIteratorsNoexceptAndBehavior)
{
	std::istringstream is("hi");
	cxx14::istreambuf_iterator<char> it(is);
	cxx14::istreambuf_iterator<char> end;
	EXPECT_TRUE(noexcept(cxx14::istreambuf_iterator<char>()));
	EXPECT_TRUE(noexcept(cxx14::istreambuf_iterator<char>(is)));
	EXPECT_EQ('h', *it);
	++it;
	EXPECT_EQ('i', *it);
	++it;
	EXPECT_TRUE(it.equal(end));

	std::ostringstream os;
	cxx14::ostreambuf_iterator<char> oit(os);
	EXPECT_TRUE(noexcept(cxx14::ostreambuf_iterator<char>(os)));
	EXPECT_TRUE(noexcept(oit.failed()));
	EXPECT_FALSE(oit.failed());
	*oit = 'o';
	++oit;
	*oit = 'k';
	EXPECT_FALSE(oit.failed());
	EXPECT_EQ("ok", os.str());
}

TEST(IteratorCxx14A5Noexcept, ArrayRangeNoexceptAndBehavior)
{
	int arr[3] = {1, 2, 3};
	const int carr[2] = {4, 5};

	EXPECT_TRUE(noexcept(cxx14::begin(arr)));
	EXPECT_TRUE(noexcept(cxx14::end(arr)));
	EXPECT_TRUE(noexcept(cxx14::cbegin(arr)));
	EXPECT_TRUE(noexcept(cxx14::cend(arr)));
	EXPECT_TRUE(noexcept(cxx14::rbegin(arr)) == false);
	EXPECT_EQ(arr, cxx14::begin(arr));
	EXPECT_EQ(arr + 3, cxx14::end(arr));
	EXPECT_EQ(arr, cxx14::cbegin(arr));
	EXPECT_EQ(arr + 3, cxx14::cend(arr));
	EXPECT_EQ(3, *cxx14::rbegin(arr));
	EXPECT_EQ(arr, cxx14::rend(arr).base());
	EXPECT_EQ(arr + 3, cxx14::crbegin(arr).base());
	EXPECT_EQ(arr, cxx14::crend(arr).base());

	EXPECT_EQ(carr, cxx14::begin(carr));
	EXPECT_EQ(carr + 2, cxx14::end(carr));
	EXPECT_EQ(carr, cxx14::cbegin(carr));
	EXPECT_EQ(carr + 2, cxx14::cend(carr));
	EXPECT_EQ(5, *cxx14::rbegin(carr));
	EXPECT_EQ(carr, cxx14::rend(carr).base());
}

TEST(IteratorCxx14A5Noexcept, ContainerRangeNoexceptAndBehavior)
{
	std::vector<int> v(2, 7);
	const std::vector<int>& cv = v;

	EXPECT_FALSE(noexcept(cxx14::begin(v)));
	EXPECT_FALSE(noexcept(cxx14::cbegin(cv)));
	EXPECT_EQ(v.begin(), cxx14::begin(v));
	EXPECT_EQ(v.end(), cxx14::end(v));
	EXPECT_EQ(v.begin(), cxx14::cbegin(cv));
	EXPECT_EQ(v.end(), cxx14::cend(cv));
	EXPECT_EQ(v.rbegin(), cxx14::rbegin(v));
	EXPECT_EQ(v.rend(), cxx14::rend(v));
	EXPECT_EQ(v.rbegin(), cxx14::crbegin(cv));
	EXPECT_EQ(v.rend(), cxx14::crend(cv));
	EXPECT_EQ(7, *cxx14::crbegin(cv));
}

} // namespace
