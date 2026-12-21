// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// container · C++14 标准模式 constexpr 对拍测试（1.1.6 constexpr/auto/返回类型审查）。
//
// 目标：锁定 C++14 模式下 array 与容器支撑层 min/max 的公开常量表达式能力、
// 异常规范与返回类型（A-CONTAINER-1.1.6-001/002/003）：
//   * A-CONTAINER-1.1.6-001：按 N4140 [array.overview]/[array.special] 与 GCC 6.4 基线，
//     size()/max_size()/empty()、const operator[]/at/front/back 与
//     get(array&)/get(const array&) 必须能在常量表达式中求值（static_assert 直接对拍）；
//   * A-CONTAINER-1.1.6-002：按 N4140 [array.tuple] 与 GCC 6.4 基线，get 三个重载
//     （含 tag<array> 载体）必须 noexcept，并与 ::std::get 对拍；
//   * A-CONTAINER-1.1.6-003：容器支撑层 cxx14::min/max 四个重载按 C++14
//     [alg.min.max] 必须可常量求值，返回类型与 ::std::min/max 一致；
//   * 零长 array 的容量观察器与 get 返回类型（const T&/T&）与 ::std::array 对拍；
//   * array 保持 literal type（聚合、无用户构造函数）；
//   * 运行期把编译期求值结果与 ::std::array 同表达式运行期结果逐项对拍。
//
// 口径说明：begin/end/rbegin/rend/cbegin..crend/data 与非 const operator[]/at/front/back
// 在 C++14 标准中不是 constexpr（C++17 才加），本文件不要求其参与常量表达式；
// get(array&&) 的 C++14 右值重载在本库以 tag 载体近似（B 类，见
// docs/验证/1.1.6/container.md），tag 构造/解引用不模拟 constexpr，不在本文件断言。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级）；只经公开聚合头。
// 不含条件编译/平台探测/实现宏。

#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

typedef cxx14::array<int, 3> CxxArray3;
typedef ::std::array<int, 3> StdArray3;
typedef cxx14::array<int, 0> CxxArray0;
typedef ::std::array<int, 0> StdArray0;

// ===========================================================================
// 1. 编译期常量求值：容量观察器（C++14 [array.overview] 要求 constexpr）
// ===========================================================================
constexpr CxxArray3 g_cxx = {{10, 20, 30}};
constexpr StdArray3 g_std = {{10, 20, 30}};

static_assert(g_cxx.size() == 3, "array::size() must be constexpr");
static_assert(g_cxx.size() == g_std.size(), "array::size() value matches std");
static_assert(g_cxx.max_size() == 3, "array::max_size() must be constexpr");
static_assert(g_cxx.max_size() == g_std.max_size(), "array::max_size() value matches std");
static_assert(!g_cxx.empty(), "array::empty() must be constexpr");
static_assert(g_cxx.empty() == g_std.empty(), "array::empty() value matches std");

// 零长 array：容量观察器同样是常量表达式。
constexpr CxxArray0 g_cxx0 = {};
constexpr StdArray0 g_std0 = {};
static_assert(g_cxx0.size() == 0, "zero array::size() constexpr");
static_assert(g_cxx0.max_size() == 0, "zero array::max_size() constexpr");
static_assert(g_cxx0.empty(), "zero array::empty() constexpr");
static_assert(g_cxx0.size() == g_std0.size() && g_cxx0.empty() == g_std0.empty(),
              "zero array observers match std");

// ===========================================================================
// 2. 编译期常量求值：const 元素访问（operator[]/at/front/back）
// ===========================================================================
static_assert(g_cxx[0] == 10 && g_cxx[1] == 20 && g_cxx[2] == 30,
              "const array::operator[] must be constexpr");
static_assert(g_cxx[0] == g_std[0] && g_cxx[1] == g_std[1] && g_cxx[2] == g_std[2],
              "const array::operator[] values match std");
static_assert(g_cxx.at(0) == g_std.at(0) && g_cxx.at(2) == g_std.at(2),
              "const array::at must be constexpr and match std");
static_assert(g_cxx.front() == g_std.front() && g_cxx.front() == 10,
              "const array::front must be constexpr and match std");
static_assert(g_cxx.back() == g_std.back() && g_cxx.back() == 30,
              "const array::back must be constexpr and match std");

// ===========================================================================
// 3. 编译期常量求值：get<I> 两个标准重载（array& / const array&）与返回类型
// ===========================================================================
static_assert(cxx14::get<0>(g_cxx) == 10, "get<0>(const array&) must be constexpr");
static_assert(cxx14::get<1>(g_cxx) == 20, "get<1>(const array&) must be constexpr");
static_assert(cxx14::get<2>(g_cxx) == 30, "get<2>(const array&) must be constexpr");
static_assert(cxx14::get<0>(g_cxx) == ::std::get<0>(g_std) &&
                  cxx14::get<1>(g_cxx) == ::std::get<1>(g_std) &&
                  cxx14::get<2>(g_cxx) == ::std::get<2>(g_std),
              "get values match std");

// get(array&) 必须真正可常量求值（不能经非 const operator[] 转发而失效）：
// 在 constexpr 函数内以局部数组验证可写引用语义。
constexpr int cxx_get_lvalue_and_write()
{
	CxxArray3 a = {{1, 2, 3}};
	cxx14::get<1>(a) = 99;
	cxx14::get<0>(a) += 1;
	return cxx14::get<0>(a) + cxx14::get<1>(a) + cxx14::get<2>(a);
}

static_assert(cxx_get_lvalue_and_write() == 104,
              "get(array&) must be constexpr and yield a writable reference");

// 返回类型与 ::std::array 对拍（C++14 [array.tuple]）：
// get(array&) -> T&；get(const array&) -> const T&。
using std::declval;
static_assert(::std::is_same<decltype(cxx14::get<0>(declval<CxxArray3 &>())),
                             decltype(::std::get<0>(declval<StdArray3 &>()))>::value,
              "get(array&) return type matches std (T&)");
static_assert(::std::is_same<decltype(cxx14::get<0>(declval<CxxArray3 &>())), int &>::value,
              "get(array&) returns int&");
static_assert(::std::is_same<decltype(cxx14::get<0>(declval<const CxxArray3 &>())),
                             decltype(::std::get<0>(declval<const StdArray3 &>()))>::value,
              "get(const array&) return type matches std (const T&)");
static_assert(::std::is_same<decltype(cxx14::get<0>(declval<const CxxArray3 &>())),
                             const int &>::value,
              "get(const array&) returns const int&");

// 异常规范与 ::std::get 对拍（C++14 [array.tuple]：三个 get 重载均 noexcept；
// 本库 get(array&&) 以 tag 载体近似，载体链本身不抛）。
static_assert(noexcept(cxx14::get<0>(declval<CxxArray3 &>())) ==
                  noexcept(::std::get<0>(declval<StdArray3 &>())),
              "get(array&) noexcept must match std");
static_assert(noexcept(cxx14::get<0>(declval<const CxxArray3 &>())) ==
                  noexcept(::std::get<0>(declval<const StdArray3 &>())),
              "get(const array&) noexcept must match std");
static_assert(noexcept(cxx14::get<0>(declval<const cxx14::tag<CxxArray3> &>())) ==
                  noexcept(::std::get<0>(declval<StdArray3 &&>())),
              "get(tag<array>) noexcept must match std get(array&&)");

// ===========================================================================
// 3b. 编译期常量求值：min/max 四个重载（容器支撑层 detail/container/algorithm.hpp，
//     经 container.hpp 公开；C++14 [alg.min.max] 与 GCC 6.4
//     `stl_algobase.h:193/217/241/263` 均为 constexpr）
// ===========================================================================
static_assert(cxx14::min(3, 7) == 3, "min(a,b) must be constexpr");
static_assert(cxx14::max(3, 7) == 7, "max(a,b) must be constexpr");
static_assert(cxx14::min(3, 7) == ::std::min(3, 7) && cxx14::max(3, 7) == ::std::max(3, 7),
              "min/max values match std");
static_assert(cxx14::min(3, 7, cxx14::container::less<int>()) == 3,
              "min(a,b,comp) must be constexpr");
static_assert(cxx14::max(3, 7, cxx14::container::less<int>()) == 7,
              "max(a,b,comp) must be constexpr");
static_assert(cxx14::min(3, 7, cxx14::greater<int>()) == 7 &&
                  cxx14::max(3, 7, cxx14::greater<int>()) == 3,
              "min/max comparator overloads apply comparator");
// 返回类型与 ::std::min/max 对拍：const T&（不复制元素）。
static_assert(::std::is_same<decltype(cxx14::min(declval<const int &>(), declval<const int &>())),
                             decltype(::std::min(declval<const int &>(), declval<const int &>()))>::value,
              "min(a,b) return type matches std (const T&)");
static_assert(::std::is_same<decltype(cxx14::max(declval<const int &>(), declval<const int &>())),
                             decltype(::std::max(declval<const int &>(), declval<const int &>()))>::value,
              "max(a,b) return type matches std (const T&)");

// ===========================================================================
// 4. literal 属性保持（聚合、无用户构造函数；C++14 [array.overview]）
// ===========================================================================
static_assert(::std::is_literal_type<CxxArray3>::value, "array<int,3> must remain literal");
static_assert(::std::is_literal_type<CxxArray0>::value, "array<int,0> must remain literal");
static_assert(::std::is_literal_type<CxxArray3>::value == ::std::is_literal_type<StdArray3>::value,
              "array literal type matches std");

// ===========================================================================
// 5. 运行期对拍：编译期结果与 std 运行期结果一致；非 const 路径仍可用
// ===========================================================================
TEST(ContainerConstexpr, ArrayObserversMatchStdAtRuntime)
{
	const CxxArray3 cxx = {{10, 20, 30}};
	const StdArray3 std_arr = {{10, 20, 30}};
	EXPECT_EQ(cxx.size(), std_arr.size());
	EXPECT_EQ(cxx.max_size(), std_arr.max_size());
	EXPECT_EQ(cxx.empty(), std_arr.empty());
	EXPECT_EQ(g_cxx.size(), cxx.size());

	const CxxArray0 cxx0 = {};
	const StdArray0 std0 = {};
	EXPECT_EQ(cxx0.size(), std0.size());
	EXPECT_EQ(cxx0.max_size(), std0.max_size());
	EXPECT_EQ(cxx0.empty(), std0.empty());
	EXPECT_TRUE(cxx0.empty());
}

TEST(ContainerConstexpr, ArrayConstAndMutableAccessMatchStd)
{
	CxxArray3 cxx = {{10, 20, 30}};
	StdArray3 std_arr = {{10, 20, 30}};

	// const 路径：可读且与 std 一致。
	const CxxArray3 &ccxx = cxx;
	const StdArray3 &cstd = std_arr;
	EXPECT_EQ(ccxx[0], cstd[0]);
	EXPECT_EQ(ccxx.at(1), cstd.at(1));
	EXPECT_EQ(ccxx.front(), cstd.front());
	EXPECT_EQ(ccxx.back(), cstd.back());
	EXPECT_EQ(cxx14::get<2>(ccxx), ::std::get<2>(cstd));
	EXPECT_EQ(ccxx.data(), &ccxx[0]);

	// 非 const 路径：operator[]/at/front/back 可写且与 std 一致。
	cxx[0] = 11;
	std_arr[0] = 11;
	cxx.at(1) = 22;
	std_arr.at(1) = 22;
	cxx.front() = 33;
	std_arr.front() = 33;
	cxx.back() = 44;
	std_arr.back() = 44;
	EXPECT_EQ(cxx[0], std_arr[0]);
	EXPECT_EQ(cxx[1], std_arr[1]);
	EXPECT_EQ(cxx[2], std_arr[2]);
	EXPECT_EQ(cxx.data(), &cxx[0]);
}

TEST(ContainerConstexpr, ArrayGetReturnsWritableReference)
{
	CxxArray3 cxx = {{1, 2, 3}};
	StdArray3 std_arr = {{1, 2, 3}};

	cxx14::get<1>(cxx) = 42;
	::std::get<1>(std_arr) = 42;
	cxx14::get<0>(cxx) += 5;
	::std::get<0>(std_arr) += 5;
	EXPECT_EQ(cxx[0], std_arr[0]);
	EXPECT_EQ(cxx[1], std_arr[1]);

	const CxxArray3 &ccxx = cxx;
	EXPECT_EQ(cxx14::get<0>(ccxx), 6);
	EXPECT_EQ(cxx14::get<1>(ccxx), 42);
	EXPECT_EQ(cxx14::get<2>(ccxx), 3);
}

TEST(ContainerConstexpr, ZeroLengthArrayRuntimeContract)
{
	CxxArray0 cxx0 = {};
	EXPECT_EQ(cxx0.size(), static_cast<std::size_t>(0));
	EXPECT_TRUE(cxx0.empty());
	EXPECT_EQ(cxx0.begin(), cxx0.end());
	EXPECT_EQ(cxx0.data(), static_cast<int *>(0));

	// tuple 接口与 std 对拍：tuple_size/tuple_element 的常量。
	EXPECT_EQ(cxx14::tuple_size<CxxArray3>::value, ::std::tuple_size<StdArray3>::value);
	EXPECT_EQ(cxx14::tuple_size<CxxArray3>::value, static_cast<std::size_t>(3));
	static_assert(::std::is_same<cxx14::tuple_element<1, CxxArray3>::type,
	                             ::std::tuple_element<1, StdArray3>::type>::value,
	              "tuple_element type matches std");
}

TEST(ContainerConstexpr, MinMaxRuntimeSemanticsMatchStd)
{
	const int a = 3;
	const int b = 7;
	EXPECT_EQ(&cxx14::min(a, b), &::std::min(a, b));
	EXPECT_EQ(&cxx14::max(a, b), &::std::max(a, b));
	EXPECT_EQ(cxx14::min(a, b), ::std::min(a, b));
	EXPECT_EQ(cxx14::max(a, b), ::std::max(a, b));

	// 相等时返回第一实参（C++14 [alg.min.max]）：与 std 同一性对拍。
	const int x = 5;
	const int y = 5;
	EXPECT_EQ(&cxx14::min(x, y), &x);
	EXPECT_EQ(&cxx14::min(x, y), &::std::min(x, y));
	EXPECT_EQ(&cxx14::max(x, y), &x);
	EXPECT_EQ(&cxx14::max(x, y), &::std::max(x, y));

	// 比较器重载：less 语义同 std::less；greater 语义同 std::greater。
	EXPECT_EQ(&cxx14::min(a, b, cxx14::container::less<int>()),
	          &::std::min(a, b, ::std::less<int>()));
	EXPECT_EQ(&cxx14::max(a, b, cxx14::container::less<int>()),
	          &::std::max(a, b, ::std::less<int>()));
	EXPECT_EQ(&cxx14::min(a, b, cxx14::greater<int>()),
	          &::std::min(a, b, ::std::greater<int>()));
	EXPECT_EQ(&cxx14::max(a, b, cxx14::greater<int>()),
	          &::std::max(a, b, ::std::greater<int>()));
	EXPECT_EQ(cxx14::min(a, b, cxx14::greater<int>()), b);
	EXPECT_EQ(cxx14::max(a, b, cxx14::greater<int>()), a);
}

} // namespace
