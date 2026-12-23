// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple · C++14 标准模式测试（1.1.9 声明与链接 / ODR 审计）
//
// 审计口径（证据见 docs/验证/1.1.9/tuple.md）：C++14 参照基准为
// third_party/gcc-6.4/include/c++/6/tuple；宿主 std::tuple 仅作标准强制可观察
// 语义的补充对拍。1.1.9 模块内补内部探测计数 static 成员类外定义
// （BUG-TUPLE-010，契约 K15 边界行）；公开 API 的 ODR 面以本 2-TU 测试锁定：
//   * tuple_size<tuple<...>>::value 经继承 integral_constant<T,V>::value 的
//     类外定义（type_traits 模块）在跨 TU 取址 / const& 绑定时落到唯一实体；
//     cv 形式经 variadic 的 cv 转发继承同一实体；
//   * 公开函数模板实例（make_tuple / tie 等）inline 外部链接，跨 TU 地址一致；
//   * ignore / piecewise_construct 在 C++14 为每 TU 内部链接对象（static
//     const；GCC 6.4 `constexpr const` 同为内部链接；C++17 inline variable
//     才有跨 TU 唯一实体），跨 TU 地址互异是设计行为而非 ODR 缺陷。
//
// 2-TU 约定：本文件（主 TU）+ `tuple_cxx14_odr_link_test_tu2.cpp`（辅助 TU，由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。只使用公开
// 聚合头，不引用实现细节名（铁面测试规范 R14），不做条件编译分支。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

// 1.1.9 F1：先包含 tuple.hpp（早于 utility.hpp / 聚合头）时，piecewise_construct_t
// 的默认构造仍须为平凡默认构造（对齐 C++14 [pair.piecewise] / GCC 6.4
// stl_pair.h:76 `explicit piecewise_construct_t() = default;` 与 utility-first）。
static_assert(std::is_trivially_default_constructible<
		cxx14::piecewise_construct_t>::value,
	      "tuple-first: piecewise_construct_t 默认构造须平凡（1.1.9 F1）");
static_assert(std::is_default_constructible<
		cxx14::piecewise_construct_t>::value,
	      "piecewise_construct_t 默认构造可用");

namespace tuple_odr
{

const ::std::size_t* tuple_size2_address_tu2();
const ::std::size_t* tuple_size0_address_tu2();
const ::std::size_t* tuple_size_const_address_tu2();
const ::std::size_t* tuple_size_volatile_address_tu2();
const ::std::size_t& tuple_size2_ref_tu2();
::std::size_t tuple_size2_value_tu2();

const cxx14::_Swallow_assign* ignore_address_tu2();
const cxx14::piecewise_construct_t* piecewise_address_tu2();

cxx14::tuple<int, char> (*make_tuple_address_tu2())(int, char);
cxx14::tuple<int&, char&> (*tie_address_tu2())(int&, char&);

cxx14::tuple<int, char> make_tuple_tu2(int i, char c);
int get0_tu2(const cxx14::tuple<int, char>& t);
char get1_tu2(const cxx14::tuple<int, char>& t);
void set0_tu2(cxx14::tuple<int, char>& t, int v);
bool eq_tu2(const cxx14::tuple<int, char>& a, const cxx14::tuple<int, char>& b);
bool lt_tu2(const cxx14::tuple<int, char>& a, const cxx14::tuple<int, char>& b);
void swap_tu2(cxx14::tuple<int, char>& a, cxx14::tuple<int, char>& b);
void tie_write_tu2(int& i, char& c, int vi, char vc);
cxx14::tuple<int, char, long> cat_tu2(const cxx14::tuple<int, char>& first,
                                      const cxx14::tuple<long>& rest);

} // namespace tuple_odr

namespace
{

typedef cxx14::tuple<int, char> t2;
typedef cxx14::tuple<int, char> (*make_fn_t)(int, char);
typedef cxx14::tuple<int&, char&> (*tie_fn_t)(int&, char&);

} // namespace

// 契约 #12 / #16 / K14 / K15：公开静态数据成员取址跨 TU 落到唯一类外定义实体；
// 内部链接对象（ignore / piecewise_construct）每 TU 独立（C++14 语义）。
// CONTRACT: tuple:12
// CONTRACT: tuple:16
// CONTRACT: tuple:K14
// CONTRACT: tuple:K15
TEST(TupleCxx14OdrLink, PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs)
{
  const ::std::size_t* size2 = &cxx14::tuple_size<t2>::value;
  const ::std::size_t* size0 = &cxx14::tuple_size<cxx14::tuple<> >::value;
  const ::std::size_t* size_const = &cxx14::tuple_size<const t2>::value;
  const ::std::size_t* size_volatile = &cxx14::tuple_size<volatile t2>::value;
  ASSERT_TRUE(size2 != 0);
  ASSERT_TRUE(size0 != 0);

  // 跨 TU 同一实体
  EXPECT_EQ(size2, tuple_odr::tuple_size2_address_tu2());
  EXPECT_EQ(size0, tuple_odr::tuple_size0_address_tu2());
  EXPECT_EQ(size_const, tuple_odr::tuple_size_const_address_tu2());
  EXPECT_EQ(size_volatile, tuple_odr::tuple_size_volatile_address_tu2());

  // cv 形式经 variadic 的 cv 转发继承同一 tuple_size 实体
  EXPECT_EQ(size2, size_const);
  EXPECT_EQ(size2, size_volatile);
  EXPECT_EQ(static_cast<::std::size_t>(2), *size2);
  EXPECT_EQ(static_cast<::std::size_t>(0), *size0);
  EXPECT_TRUE(size2 != size0);

  // 公开函数模板实例（inline 外部链接）：跨 TU 同一函数地址
  make_fn_t make_fn = &cxx14::make_tuple<int, char>;
  tie_fn_t tie_fn = &cxx14::tie<int, char>;
  EXPECT_EQ(make_fn, tuple_odr::make_tuple_address_tu2());
  EXPECT_EQ(tie_fn, tuple_odr::tie_address_tu2());

  // 内部链接对象：每 TU 独立对象（C++14 无 inline variable；GCC 6.4 同）
  const cxx14::_Swallow_assign* ignore_local = &cxx14::ignore;
  const cxx14::piecewise_construct_t* piecewise_local =
      &cxx14::piecewise_construct;
  ASSERT_TRUE(ignore_local != 0);
  ASSERT_TRUE(piecewise_local != 0);
  EXPECT_TRUE(ignore_local != tuple_odr::ignore_address_tu2());
  EXPECT_TRUE(piecewise_local != tuple_odr::piecewise_address_tu2());
}

// 契约 #13/#14/#15/#17/#19/#20/#21：工厂、类型访问、比较、swap 与 tuple_cat
// 跨 TU 调用结果与 std::tuple 逐项对拍（K1 边界：forward_as_tuple 返回 T& 载体）。
// CONTRACT: tuple:13
// CONTRACT: tuple:14
// CONTRACT: tuple:15
// CONTRACT: tuple:17
// CONTRACT: tuple:19
// CONTRACT: tuple:20
// CONTRACT: tuple:21
TEST(TupleCxx14OdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)
{
  cxx14::tuple<int, char> t = tuple_odr::make_tuple_tu2(7, 'q');
  EXPECT_EQ(7, cxx14::get<0>(t));
  EXPECT_EQ('q', cxx14::get<1>(t));
  EXPECT_EQ(7, tuple_odr::get0_tu2(t));
  EXPECT_EQ('q', tuple_odr::get1_tu2(t));

  // std 对拍：工厂结果、tuple_size、tuple_element、元素值
  std::tuple<int, char> st = std::make_tuple(7, 'q');
  EXPECT_EQ(std::get<0>(st), cxx14::get<0>(t));
  EXPECT_EQ(std::get<1>(st), cxx14::get<1>(t));
  const ::std::size_t std_size =
      static_cast<::std::size_t>(std::tuple_size<std::tuple<int, char> >::value);
  const ::std::size_t cxx_size =
      static_cast<::std::size_t>(cxx14::tuple_size<t2>::value);
  EXPECT_EQ(std_size, cxx_size);
  EXPECT_TRUE((std::is_same<std::tuple_element<0, std::tuple<int, char> >::type,
                            cxx14::tuple_element<0, t2>::type>::value));
  EXPECT_TRUE((std::is_same<std::tuple_element<1, std::tuple<int, char> >::type,
                            cxx14::tuple_element<1, t2>::type>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<1, t2>::type, char>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple<int&, char&>,
                            decltype(cxx14::forward_as_tuple(cxx14::get<0>(t),
                                                             cxx14::get<1>(t)))>::value));

  // 写穿：经辅助 TU 的 get 调用写回本 TU 对象
  tuple_odr::set0_tu2(t, 11);
  EXPECT_EQ(11, cxx14::get<0>(t));

  // 比较：与 std 逐项对拍（== / != / <）
  cxx14::tuple<int, char> same = tuple_odr::make_tuple_tu2(11, 'q');
  cxx14::tuple<int, char> less = tuple_odr::make_tuple_tu2(10, 'z');
  EXPECT_TRUE(tuple_odr::eq_tu2(t, same));
  EXPECT_FALSE(tuple_odr::eq_tu2(t, less));
  EXPECT_TRUE(tuple_odr::lt_tu2(less, t));
  EXPECT_FALSE(tuple_odr::lt_tu2(t, less));
  EXPECT_TRUE(t == same);
  EXPECT_TRUE(t != less);
  EXPECT_TRUE(less < t);
  EXPECT_FALSE(t < same);
  EXPECT_TRUE((less < t) ==
              (std::make_tuple(10, 'z') < std::make_tuple(11, 'q')));

  // 自由 swap 跨 TU + std 对拍
  cxx14::tuple<int, char> a = tuple_odr::make_tuple_tu2(1, 'a');
  cxx14::tuple<int, char> b = tuple_odr::make_tuple_tu2(2, 'b');
  std::tuple<int, char> sa = std::make_tuple(1, 'a');
  std::tuple<int, char> sb = std::make_tuple(2, 'b');
  tuple_odr::swap_tu2(a, b);
  std::swap(sa, sb);
  EXPECT_EQ(std::get<0>(sa), cxx14::get<0>(a));
  EXPECT_EQ(std::get<1>(sa), cxx14::get<1>(a));
  EXPECT_EQ(std::get<0>(sb), cxx14::get<0>(b));
  EXPECT_EQ(std::get<1>(sb), cxx14::get<1>(b));

  // tie 写穿跨 TU + ignore 占位与 std 对拍
  int tied_i = 0;
  char tied_c = 'x';
  tuple_odr::tie_write_tu2(tied_i, tied_c, 21, 'w');
  std::tuple<int, char> tied_std(0, 'x');
  std::tie(std::get<0>(tied_std), std::get<1>(tied_std)) =
      std::make_tuple(21, 'w');
  EXPECT_EQ(std::get<0>(tied_std), tied_i);
  EXPECT_EQ(std::get<1>(tied_std), tied_c);

  int only_i = 0;
  cxx14::tie(cxx14::ignore, only_i) = cxx14::make_tuple(5, 42);
  int std_i = 0;
  std::tie(std::ignore, std_i) = std::make_tuple(5, 42);
  EXPECT_EQ(std_i, only_i);

  // tuple_cat 跨 TU：2+1 源
  cxx14::tuple<int, char, long> cat =
      tuple_odr::cat_tu2(t, cxx14::make_tuple(9L));
  EXPECT_EQ(11, cxx14::get<0>(cat));
  EXPECT_EQ('q', cxx14::get<1>(cat));
  EXPECT_EQ(9L, cxx14::get<2>(cat));
}

// 契约 #12 / #16 / K14 / K15：const& 绑定必须链接到类外定义实体；同值 trait 共享
// integral_constant<T,V>::value 实体，不同 V 的实体地址互异。
// CONTRACT: tuple:12
// CONTRACT: tuple:16
// CONTRACT: tuple:K14
// CONTRACT: tuple:K15
TEST(TupleCxx14OdrLink, ConstReferenceBindingsLinkToSingleDefinition)
{
  const ::std::size_t& size2_ref = cxx14::tuple_size<t2>::value;
  const ::std::size_t& size0_ref = cxx14::tuple_size<cxx14::tuple<> >::value;
  EXPECT_EQ(&size2_ref, &cxx14::tuple_size<t2>::value);
  EXPECT_EQ(&size2_ref, tuple_odr::tuple_size2_address_tu2());
  EXPECT_EQ(&size2_ref, &tuple_odr::tuple_size2_ref_tu2());
  EXPECT_EQ(&size0_ref, tuple_odr::tuple_size0_address_tu2());
  EXPECT_EQ(static_cast<::std::size_t>(2), size2_ref);
  EXPECT_EQ(static_cast<::std::size_t>(0), size0_ref);

  // cv 形式：const& 指向同一 integral_constant 实体
  const ::std::size_t& size_const_ref = cxx14::tuple_size<const t2>::value;
  EXPECT_EQ(&size2_ref, &size_const_ref);
  EXPECT_EQ(size2_ref, size_const_ref);

  // 同值 trait（tuple_size<tuple<int,char>> 的两种写法）共享同一值实体
  const ::std::size_t& same_value_ref =
      cxx14::tuple_size<cxx14::tuple<int, char> >::value;
  EXPECT_EQ(&size2_ref, &same_value_ref);

  // 不同 V：实体地址互异
  const ::std::size_t* size3 = &cxx14::tuple_size<cxx14::tuple<int, char, long> >::value;
  ASSERT_TRUE(size3 != 0);
  EXPECT_TRUE(&size2_ref != size3);

  // 内部链接对象的 const& 绑定到本 TU 自己的对象
  const cxx14::_Swallow_assign& ignore_ref = cxx14::ignore;
  const cxx14::piecewise_construct_t& piecewise_ref = cxx14::piecewise_construct;
  EXPECT_EQ(&ignore_ref, &cxx14::ignore);
  EXPECT_EQ(&piecewise_ref, &cxx14::piecewise_construct);
}

// 契约 #16/#19/#20/#21/#28：内部链接对象与不同实体保持各自身份（不误合并）；
// 公开访问/交换函数在跨 TU 调用后保持值语义与 std 对拍。
// CONTRACT: tuple:16
// CONTRACT: tuple:19
// CONTRACT: tuple:20
// CONTRACT: tuple:21
// CONTRACT: tuple:28
TEST(TupleCxx14OdrLink, DistinctEntitiesAndInternalLinkageObjectsStayDistinct)
{
  // ignore / piecewise_construct：本 TU 对象与辅助 TU 对象互异
  const cxx14::_Swallow_assign* ignore_local = &cxx14::ignore;
  const cxx14::piecewise_construct_t* piecewise_local =
      &cxx14::piecewise_construct;
  EXPECT_TRUE(ignore_local != 0);
  EXPECT_TRUE(piecewise_local != 0);
  EXPECT_TRUE(ignore_local != tuple_odr::ignore_address_tu2());
  EXPECT_TRUE(piecewise_local != tuple_odr::piecewise_address_tu2());

  // 不同 arity 的 tuple_size 实体互异
  const ::std::size_t* size0_local = &cxx14::tuple_size<cxx14::tuple<> >::value;
  const ::std::size_t* size2_local = &cxx14::tuple_size<t2>::value;
  const ::std::size_t* size3_local =
      &cxx14::tuple_size<cxx14::tuple<int, char, long> >::value;
  ASSERT_TRUE(size0_local != 0);
  ASSERT_TRUE(size2_local != 0);
  ASSERT_TRUE(size3_local != 0);
  EXPECT_TRUE(size0_local != size2_local);
  EXPECT_TRUE(size2_local != size3_local);

  // 成员/自由 swap 与比较经辅助 TU 调用后仍与 std 一致
  cxx14::tuple<int, char> m = tuple_odr::make_tuple_tu2(3, 'm');
  cxx14::tuple<int, char> n = tuple_odr::make_tuple_tu2(4, 'n');
  m.swap(n);
  EXPECT_EQ(4, cxx14::get<0>(m));
  EXPECT_EQ('n', cxx14::get<1>(m));
  EXPECT_EQ(3, cxx14::get<0>(n));
  EXPECT_EQ('m', cxx14::get<1>(n));
  EXPECT_TRUE(tuple_odr::lt_tu2(n, m));
  EXPECT_FALSE(tuple_odr::lt_tu2(m, n));

  // piecewise_construct_t 类型与常量对象可见（K28 B 边界：pair 构造属 utility）
  EXPECT_TRUE((std::is_same<cxx14::piecewise_construct_t,
                            std::remove_const<decltype(cxx14::piecewise_construct)>::type>::value));
  EXPECT_EQ(static_cast<::std::size_t>(1), sizeof(cxx14::piecewise_construct_t));
  EXPECT_TRUE((std::is_same<std::piecewise_construct_t,
                            std::remove_const<decltype(std::piecewise_construct)>::type>::value));
}
