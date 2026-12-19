// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator · 1.1.5 异常规范审计（C++14 标准模式）· A5：noexcept 直接断言与
// 标准强制项对拍（铁面测试整改后：无能力门控、无分档、无平台/编译器分支）。
//
// 契约：`docs/test-contract/iterator.md`；证据见
// `docs/验证/1.1.5/iterator.md`（含铁面测试整改节）。N4140 口径：
//   * [istreambuf.iterator]：默认/istream&/streambuf* 构造、拷贝构造、析构
//     `noexcept`；[ostreambuf.iterator]：ostream&/streambuf* 构造、`failed()`
//     `noexcept`；类类型 `is_nothrow_*` 为上述规范的精确推论。
//   * [iterator.range]：数组 `begin/end/cbegin/cend` 与 `cbegin/cend(const C&)`
//     `noexcept`；容器 `cbegin/cend` 为条件 `noexcept`（C++98 不可表达，B 类）。
//   * 其余迭代器（reverse/move/insert/stream iterator、数组 rbegin/rend、
//     valarray、泛型 begin/end 等）N4140 未声明 noexcept，按 1.1.5 契约保持
//     非 noexcept；该类标准未规定项一律统一直接断言，不以宿主 std 的 noexcept
//     为 oracle（契约选择，全机同断言）。
// 编译标准：-std=c++14（见 tests/cxx14/README.md）；只经公开聚合头。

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

namespace
{

typedef cxx14::istreambuf_iterator<char> a5_istreambuf;
typedef cxx14::ostreambuf_iterator<char> a5_ostreambuf;

/* 标准强制：streambuf 迭代器无条件 noexcept，逐表达式直接断言并与 std 对拍。 */
static_assert(noexcept(cxx14::istreambuf_iterator<char>()),
              "标准强制: istreambuf_iterator 默认构造须 noexcept");
static_assert(noexcept(cxx14::istreambuf_iterator<char>()) ==
                  noexcept(std::istreambuf_iterator<char>()),
              "istreambuf_iterator 默认构造 noexcept 与 std 不一致");
static_assert(noexcept(cxx14::istreambuf_iterator<char>(
                  std::declval<std::istream&>())),
              "标准强制: istreambuf_iterator(istream&) 须 noexcept");
static_assert(noexcept(cxx14::istreambuf_iterator<char>(
                  std::declval<std::istream&>())) ==
                  noexcept(std::istreambuf_iterator<char>(
                      std::declval<std::istream&>())),
              "istreambuf_iterator(istream&) noexcept 与 std 不一致");
static_assert(noexcept(cxx14::istreambuf_iterator<char>(
                  std::declval<std::streambuf*>())),
              "标准强制: istreambuf_iterator(streambuf*) 须 noexcept");
static_assert(noexcept(cxx14::istreambuf_iterator<char>(
                  std::declval<const a5_istreambuf&>())),
              "标准强制: istreambuf_iterator 拷贝构造须 noexcept（平凡拷贝）");
static_assert(noexcept(cxx14::ostreambuf_iterator<char>(
                  std::declval<std::ostream&>())),
              "标准强制: ostreambuf_iterator(ostream&) 须 noexcept");
static_assert(noexcept(cxx14::ostreambuf_iterator<char>(
                  std::declval<std::ostream&>())) ==
                  noexcept(std::ostreambuf_iterator<char>(
                      std::declval<std::ostream&>())),
              "ostreambuf_iterator(ostream&) noexcept 与 std 不一致");
static_assert(noexcept(cxx14::ostreambuf_iterator<char>(
                  std::declval<std::streambuf*>())),
              "标准强制: ostreambuf_iterator(streambuf*) 须 noexcept");
static_assert(noexcept(cxx14::ostreambuf_iterator<char>(
                  std::declval<const a5_ostreambuf&>())),
              "标准强制: ostreambuf_iterator 拷贝构造须 noexcept（平凡拷贝）");
static_assert(noexcept(std::declval<const a5_ostreambuf&>().failed()),
              "标准强制: ostreambuf_iterator::failed() 须 noexcept");
static_assert(noexcept(std::declval<const a5_ostreambuf&>().failed()) ==
                  noexcept(std::declval<const std::ostreambuf_iterator<char>&>()
                               .failed()),
              "ostreambuf_iterator::failed() noexcept 与 std 不一致");

/* 可构造性/赋值/自增等操作在 N4140 未声明 noexcept：不得添加。 */
static_assert(!noexcept(std::declval<const a5_istreambuf&>().equal(
                  std::declval<const a5_istreambuf&>())),
              "契约: istreambuf_iterator::equal 不应声明 noexcept");
static_assert(!noexcept(*std::declval<a5_istreambuf&>()),
              "契约: istreambuf_iterator::operator* 不应声明 noexcept");
static_assert(!noexcept(++std::declval<a5_istreambuf&>()),
              "契约: istreambuf_iterator::operator++ 不应声明 noexcept");
static_assert(!noexcept(std::declval<a5_ostreambuf&>() = 'a'),
              "契约: ostreambuf_iterator::operator= 不应声明 noexcept");

/* 标准强制：streambuf 迭代器的类类型 is_nothrow_* 精确值（直接断言）并与
   std trait 逐值对拍；全部无条件。 */
static_assert(cxx14::is_nothrow_default_constructible<a5_istreambuf>::value,
              "标准强制: istreambuf_iterator 默认构造 nothrow");
static_assert(cxx14::is_nothrow_copy_constructible<a5_istreambuf>::value,
              "标准强制: istreambuf_iterator 拷贝构造 nothrow");
static_assert((cxx14::is_nothrow_constructible<a5_istreambuf,
                                                std::istream&>::value),
              "标准强制: istreambuf_iterator(istream&) nothrow");
static_assert((cxx14::is_nothrow_constructible<a5_istreambuf,
                                                std::streambuf*>::value),
              "标准强制: istreambuf_iterator(streambuf*) nothrow");
static_assert(cxx14::is_nothrow_destructible<a5_istreambuf>::value,
              "标准强制: istreambuf_iterator 析构 nothrow");
static_assert(cxx14::is_nothrow_copy_constructible<a5_ostreambuf>::value,
              "标准强制: ostreambuf_iterator 拷贝构造 nothrow");
static_assert((cxx14::is_nothrow_constructible<a5_ostreambuf,
                                                std::ostream&>::value),
              "标准强制: ostreambuf_iterator(ostream&) nothrow");
static_assert((cxx14::is_nothrow_constructible<a5_ostreambuf,
                                                std::streambuf*>::value),
              "标准强制: ostreambuf_iterator(streambuf*) nothrow");
static_assert(cxx14::is_nothrow_destructible<a5_ostreambuf>::value,
              "标准强制: ostreambuf_iterator 析构 nothrow");
static_assert(!cxx14::is_nothrow_default_constructible<a5_ostreambuf>::value,
              "标准强制: ostreambuf_iterator 无默认构造（trait 为假）");

static_assert(cxx14::is_nothrow_default_constructible<a5_istreambuf>::value ==
                  std::is_nothrow_default_constructible<
                      std::istreambuf_iterator<char> >::value,
              "trait 对拍: is_nothrow_default_constructible<istreambuf>");
static_assert(cxx14::is_nothrow_copy_constructible<a5_istreambuf>::value ==
                  std::is_nothrow_copy_constructible<
                      std::istreambuf_iterator<char> >::value,
              "trait 对拍: is_nothrow_copy_constructible<istreambuf>");
static_assert((cxx14::is_nothrow_constructible<a5_istreambuf,
                                                std::istream&>::value ==
               std::is_nothrow_constructible<std::istreambuf_iterator<char>,
                                             std::istream&>::value),
              "trait 对拍: is_nothrow_constructible<istreambuf, istream&>");
static_assert((cxx14::is_nothrow_constructible<a5_istreambuf,
                                                std::streambuf*>::value ==
               std::is_nothrow_constructible<std::istreambuf_iterator<char>,
                                             std::streambuf*>::value),
              "trait 对拍: is_nothrow_constructible<istreambuf, streambuf*>");
static_assert(cxx14::is_nothrow_destructible<a5_istreambuf>::value ==
                  std::is_nothrow_destructible<
                      std::istreambuf_iterator<char> >::value,
              "trait 对拍: is_nothrow_destructible<istreambuf>");
static_assert(cxx14::is_nothrow_copy_constructible<a5_ostreambuf>::value ==
                  std::is_nothrow_copy_constructible<
                      std::ostreambuf_iterator<char> >::value,
              "trait 对拍: is_nothrow_copy_constructible<ostreambuf>");
static_assert((cxx14::is_nothrow_constructible<a5_ostreambuf,
                                                std::ostream&>::value ==
               std::is_nothrow_constructible<std::ostreambuf_iterator<char>,
                                             std::ostream&>::value),
              "trait 对拍: is_nothrow_constructible<ostreambuf, ostream&>");
static_assert((cxx14::is_nothrow_constructible<a5_ostreambuf,
                                                std::streambuf*>::value ==
               std::is_nothrow_constructible<std::ostreambuf_iterator<char>,
                                             std::streambuf*>::value),
              "trait 对拍: is_nothrow_constructible<ostreambuf, streambuf*>");
static_assert(cxx14::is_nothrow_destructible<a5_ostreambuf>::value ==
                  std::is_nothrow_destructible<
                      std::ostreambuf_iterator<char> >::value,
              "trait 对拍: is_nothrow_destructible<ostreambuf>");
static_assert(cxx14::is_nothrow_default_constructible<a5_ostreambuf>::value ==
                  std::is_nothrow_default_constructible<
                      std::ostreambuf_iterator<char> >::value,
              "trait 对拍: is_nothrow_default_constructible<ostreambuf>");

/* 标准强制：数组范围访问无条件 noexcept（N4140 [iterator.range]）与 std 一致。 */
static_assert(noexcept(cxx14::begin(std::declval<int (&)[3]>())),
              "标准强制: begin(T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::end(std::declval<int (&)[3]>())),
              "标准强制: end(T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::cbegin(std::declval<int (&)[3]>())),
              "标准强制: cbegin(T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::cend(std::declval<int (&)[3]>())),
              "标准强制: cend(T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::begin(std::declval<int (&)[3]>())) ==
                  noexcept(std::begin(std::declval<int (&)[3]>())),
              "begin(array) noexcept 与 std 不一致");
static_assert(noexcept(cxx14::end(std::declval<int (&)[3]>())) ==
                  noexcept(std::end(std::declval<int (&)[3]>())),
              "end(array) noexcept 与 std 不一致");
static_assert(noexcept(cxx14::cbegin(std::declval<int (&)[3]>())) ==
                  noexcept(std::cbegin(std::declval<int (&)[3]>())),
              "cbegin(array) noexcept 与 std 不一致");
static_assert(noexcept(cxx14::cend(std::declval<int (&)[3]>())) ==
                  noexcept(std::cend(std::declval<int (&)[3]>())),
              "cend(array) noexcept 与 std 不一致");
static_assert(noexcept(cxx14::begin(std::declval<const int (&)[3]>())),
              "标准强制: begin(const T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::end(std::declval<const int (&)[3]>())),
              "标准强制: end(const T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::cbegin(std::declval<const int (&)[3]>())),
              "标准强制: cbegin(const T(&)[N]) 须 noexcept");
static_assert(noexcept(cxx14::cend(std::declval<const int (&)[3]>())),
              "标准强制: cend(const T(&)[N]) 须 noexcept");

/* 契约选择：N4140 未声明 noexcept、按 1.1.5 契约保持非 noexcept 的项，
   统一直接断言（不作宿主 std 的 noexcept 对拍）。 */
static_assert(!noexcept(cxx14::rbegin(std::declval<int (&)[3]>())),
              "契约: 数组 rbegin 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::rend(std::declval<int (&)[3]>())),
              "契约: 数组 rend 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::crbegin(std::declval<int (&)[3]>())),
              "契约: 数组 crbegin 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::crend(std::declval<int (&)[3]>())),
              "契约: 数组 crend 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::begin(std::declval<std::valarray<int>&>())),
              "契约: valarray begin 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::end(std::declval<std::valarray<int>&>())),
              "契约: valarray end 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::cbegin(std::declval<const std::valarray<int>&>())),
              "契约: valarray cbegin 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::cend(std::declval<const std::valarray<int>&>())),
              "契约: valarray cend 保持非 noexcept（N4140 未声明）");

/* 泛型容器：N4140 仅 cbegin/cend 为条件 noexcept；C++98 无 noexcept 运算符/
   decltype 无法表达条件规范 → B（登记 docs/验证/1.1.5/iterator.md）。 */
static_assert(!noexcept(cxx14::begin(std::declval<std::vector<int>&>())),
              "契约: 容器 begin 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::end(std::declval<std::vector<int>&>())),
              "契约: 容器 end 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::rbegin(std::declval<std::vector<int>&>())),
              "契约: 容器 rbegin 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::rend(std::declval<std::vector<int>&>())),
              "契约: 容器 rend 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::crbegin(std::declval<const std::vector<int>&>())),
              "契约: 容器 crbegin 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::crend(std::declval<const std::vector<int>&>())),
              "契约: 容器 crend 保持非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::cbegin(std::declval<const std::vector<int>&>())),
              "B 契约: 容器 cbegin 条件 noexcept 在 C++98 不可表达，保持非 noexcept");
static_assert(!noexcept(cxx14::cend(std::declval<const std::vector<int>&>())),
              "B 契约: 容器 cend 条件 noexcept 在 C++98 不可表达，保持非 noexcept");

/* 其余迭代器：N4140 均未声明 noexcept，按 1.1.5 契约保持非 noexcept（直接断言）。 */
typedef cxx14::reverse_iterator<int*> a5_rev;
typedef cxx14::move_iterator<int*> a5_move;
static_assert(!noexcept(cxx14::reverse_iterator<int*>()),
              "契约: reverse_iterator 默认构造非 noexcept（N4140 未声明）");
static_assert(!noexcept(a5_rev(std::declval<int*>())),
              "契约: reverse_iterator(iterator) 非 noexcept（N4140 未声明）");
static_assert(!noexcept(a5_rev(std::declval<const a5_rev&>())),
              "契约: reverse_iterator 拷贝构造非 noexcept（N4140 未声明）");
static_assert(!noexcept(a5_rev(std::declval<const cxx14::reverse_iterator<const int*>&>())),
              "契约: reverse_iterator 转换拷贝非 noexcept（N4140 未声明）");
static_assert(!noexcept(std::declval<const a5_rev&>().base()),
              "契约: reverse_iterator::base 非 noexcept（N4140 未声明）");
static_assert(!noexcept(*std::declval<const a5_rev&>()),
              "契约: reverse_iterator::operator* 非 noexcept（N4140 未声明）");
static_assert(!noexcept(++std::declval<a5_rev&>()),
              "契约: reverse_iterator::operator++ 非 noexcept（N4140 未声明）");
static_assert(!noexcept(std::declval<a5_rev&>() + 1),
              "契约: reverse_iterator operator+ 非 noexcept（N4140 未声明）");
static_assert(!noexcept(a5_move()),
              "契约: move_iterator 默认构造非 noexcept（N4140 未声明）");
static_assert(!noexcept(a5_move(std::declval<int*>())),
              "契约: move_iterator(iterator) 非 noexcept（N4140 未声明）");
static_assert(noexcept(a5_move(std::declval<const a5_move&>())),
              "契约: move_iterator 拷贝构造为 noexcept（平凡成员；N4140 未规定，统一直接断言）");
static_assert(!noexcept(cxx14::move_iterator<const int*>(
                  std::declval<const a5_move&>())),
              "契约: move_iterator 转换构造非 noexcept（N4140 未声明）");
static_assert(!noexcept(std::declval<const a5_move&>().base()),
              "契约: move_iterator::base 非 noexcept（N4140 未声明）");
static_assert(!noexcept(*std::declval<const a5_move&>()),
              "契约: move_iterator::operator* 非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::istream_iterator<int>()),
              "契约: istream_iterator 默认构造非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::istream_iterator<int>(
                  std::declval<std::istream&>())),
              "契约: istream_iterator(istream&) 非 noexcept（N4140 未声明）");
static_assert(!noexcept(*std::declval<cxx14::istream_iterator<int>&>()),
              "契约: istream_iterator::operator* 非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::ostream_iterator<int>(
                  std::declval<std::ostream&>())),
              "契约: ostream_iterator(ostream&) 非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::ostream_iterator<int>(
                  std::declval<std::ostream&>(), "*")),
              "契约: ostream_iterator(ostream&, const char*) 非 noexcept（N4140 未声明）");
static_assert(!noexcept(std::declval<cxx14::ostream_iterator<int>&>() = 1),
              "契约: ostream_iterator::operator= 非 noexcept（N4140 未声明）");
static_assert(!noexcept(*std::declval<cxx14::ostream_iterator<int>&>()),
              "契约: ostream_iterator::operator* 非 noexcept（N4140 未声明）");
static_assert(!noexcept(++std::declval<cxx14::ostream_iterator<int>&>()),
              "契约: ostream_iterator::operator++ 非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::back_insert_iterator<std::vector<int>>(
                  std::declval<std::vector<int>&>())),
              "契约: back_insert_iterator 构造非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::front_insert_iterator<std::vector<int>>(
                  std::declval<std::vector<int>&>())),
              "契约: front_insert_iterator 构造非 noexcept（N4140 未声明）");
static_assert(!noexcept(cxx14::insert_iterator<std::vector<int>>(
                  std::declval<std::vector<int>&>(),
                  std::declval<std::vector<int>::iterator>())),
              "契约: insert_iterator 构造非 noexcept（N4140 未声明）");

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
  EXPECT_FALSE(noexcept(cxx14::rbegin(arr)));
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
