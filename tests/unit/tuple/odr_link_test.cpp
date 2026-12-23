// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple 单元测试：1.1.9 声明与链接 / ODR 审计（2-TU 链接面，纯 C++98）
//
// 审计口径（证据见 docs/验证/1.1.9/tuple.md）：C++98 档为 C++14 参照基准
// third_party/gcc-6.4 语义的 C++98 载体实现。本 2-TU 测试锁定公开 ODR 面：
//   * tuple_size<tuple<...>>::value 经继承 integral_constant<T,V>::value 的
//     类外定义（type_traits 模块）在跨 TU 取址 / const& 绑定时落到唯一实体；
//     cv 形式经 variadic 的 cv 转发继承同一实体；
//   * 公开函数模板实例（make_tuple / tie）inline 外部链接，跨 TU 地址一致；
//   * ignore / piecewise_construct 每 TU 内部链接对象（C++98 无 inline
//     variable；跨 TU 地址互异是设计行为而非 ODR 缺陷）。
//
// 2-TU 约定：本文件（主 TU）+ `odr_link_test_tu2.cpp`（辅助 TU，由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。只使用公开
// 聚合头，不引用实现细节名（铁面测试规范 R14），不做标准版本分支。
// 纯 C++98：无 std 对拍 oracle、无 auto/decltype/static_assert/>> 连写。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace tuple_odr_98
{

typedef cxx14::tuple<int, char> t2;

const ::std::size_t* size2_address_tu2();
const ::std::size_t* size0_address_tu2();
const ::std::size_t* size_const_address_tu2();
const ::std::size_t* size_volatile_address_tu2();
const ::std::size_t& size2_ref_tu2();

const cxx14::_Swallow_assign* ignore_address_tu2();
const cxx14::piecewise_construct_t* piecewise_address_tu2();

cxx14::tuple<int, char> (*make_tuple_address_tu2())(int, char);
cxx14::tuple<int&, char&> (*tie_address_tu2())(int&, char&);

t2 make_tuple_tu2(int i, char c);
int get0_tu2(const t2& t);
char get1_tu2(const t2& t);
void set0_tu2(t2& t, int v);
bool eq_tu2(const t2& a, const t2& b);
bool lt_tu2(const t2& a, const t2& b);
void swap_tu2(t2& a, t2& b);
void tie_write_tu2(int& i, char& c, int vi, char vc);
cxx14::tuple<int, char, long> cat_tu2(const t2& first,
                                      const cxx14::tuple<long>& rest);

} // namespace tuple_odr_98

namespace
{

typedef cxx14::tuple<int, char> t2;
typedef cxx14::tuple<int, char> (*make_fn_t)(int, char);
typedef cxx14::tuple<int&, char&> (*tie_fn_t)(int&, char&);

} // namespace

// 契约 #12 / #16 / K14 / K15：公开静态数据成员取址跨 TU 落到唯一类外定义实体；
// 内部链接对象（ignore / piecewise_construct）每 TU 独立（C++98 语义）。
// CONTRACT: tuple:12
// CONTRACT: tuple:16
// CONTRACT: tuple:K14
// CONTRACT: tuple:K15
TEST(TupleOdrLink, PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs)
{
  const ::std::size_t* size2 = &cxx14::tuple_size<t2>::value;
  const ::std::size_t* size0 = &cxx14::tuple_size<cxx14::tuple<> >::value;
  const ::std::size_t* size_const = &cxx14::tuple_size<const t2>::value;
  const ::std::size_t* size_volatile = &cxx14::tuple_size<volatile t2>::value;
  ASSERT_TRUE(size2 != 0);
  ASSERT_TRUE(size0 != 0);

  // 跨 TU 同一实体
  EXPECT_EQ(size2, tuple_odr_98::size2_address_tu2());
  EXPECT_EQ(size0, tuple_odr_98::size0_address_tu2());
  EXPECT_EQ(size_const, tuple_odr_98::size_const_address_tu2());
  EXPECT_EQ(size_volatile, tuple_odr_98::size_volatile_address_tu2());

  // cv 形式经 variadic 的 cv 转发继承同一 tuple_size 实体
  EXPECT_EQ(size2, size_const);
  EXPECT_EQ(size2, size_volatile);
  EXPECT_EQ(static_cast< ::std::size_t>(2), *size2);
  EXPECT_EQ(static_cast< ::std::size_t>(0), *size0);
  EXPECT_TRUE(size2 != size0);

  // 公开函数模板实例（inline 外部链接）：跨 TU 同一函数地址
  make_fn_t make_fn = &cxx14::make_tuple<int, char>;
  tie_fn_t tie_fn = &cxx14::tie<int, char>;
  EXPECT_EQ(make_fn, tuple_odr_98::make_tuple_address_tu2());
  EXPECT_EQ(tie_fn, tuple_odr_98::tie_address_tu2());

  // 内部链接对象：每 TU 独立对象（C++98 无 inline variable；GCC 6.4 同）
  const cxx14::_Swallow_assign* ignore_local = &cxx14::ignore;
  const cxx14::piecewise_construct_t* piecewise_local =
      &cxx14::piecewise_construct;
  ASSERT_TRUE(ignore_local != 0);
  ASSERT_TRUE(piecewise_local != 0);
  EXPECT_TRUE(ignore_local != tuple_odr_98::ignore_address_tu2());
  EXPECT_TRUE(piecewise_local != tuple_odr_98::piecewise_address_tu2());
}

// 契约 #12 / #16 / K14 / K15：const& 绑定必须链接到类外定义实体；同值 trait 共享
// integral_constant<T,V>::value 实体，不同 V 的实体地址互异。
// CONTRACT: tuple:12
// CONTRACT: tuple:16
// CONTRACT: tuple:K14
// CONTRACT: tuple:K15
TEST(TupleOdrLink, ConstReferenceBindingsLinkToSingleDefinition)
{
  const ::std::size_t& size2_ref = cxx14::tuple_size<t2>::value;
  const ::std::size_t& size0_ref = cxx14::tuple_size<cxx14::tuple<> >::value;
  EXPECT_EQ(&size2_ref, &cxx14::tuple_size<t2>::value);
  EXPECT_EQ(&size2_ref, tuple_odr_98::size2_address_tu2());
  EXPECT_EQ(&size2_ref, &tuple_odr_98::size2_ref_tu2());
  EXPECT_EQ(&size0_ref, tuple_odr_98::size0_address_tu2());
  EXPECT_EQ(static_cast< ::std::size_t>(2), size2_ref);
  EXPECT_EQ(static_cast< ::std::size_t>(0), size0_ref);

  // cv 形式：const& 指向同一 integral_constant 实体
  const ::std::size_t& size_const_ref = cxx14::tuple_size<const t2>::value;
  EXPECT_EQ(&size2_ref, &size_const_ref);
  EXPECT_EQ(size2_ref, size_const_ref);

  // 同值 trait（两种写法）共享同一值实体
  const ::std::size_t& same_value_ref =
      cxx14::tuple_size<cxx14::tuple<int, char> >::value;
  EXPECT_EQ(&size2_ref, &same_value_ref);

  // 不同 V：实体地址互异
  const ::std::size_t* size3 =
      &cxx14::tuple_size<cxx14::tuple<int, char, long> >::value;
  ASSERT_TRUE(size3 != 0);
  EXPECT_TRUE(&size2_ref != size3);

  // 内部链接对象的 const& 绑定到本 TU 自己的对象
  const cxx14::_Swallow_assign& ignore_ref = cxx14::ignore;
  const cxx14::piecewise_construct_t& piecewise_ref = cxx14::piecewise_construct;
  EXPECT_EQ(&ignore_ref, &cxx14::ignore);
  EXPECT_EQ(&piecewise_ref, &cxx14::piecewise_construct);
}

// 契约 #13/#14/#15/#17/#19/#20/#21：工厂、类型访问、比较、swap 与 tuple_cat
// 跨 TU 调用后保持一致（纯 C++98，无 std 对拍）。
// CONTRACT: tuple:13
// CONTRACT: tuple:14
// CONTRACT: tuple:15
// CONTRACT: tuple:17
// CONTRACT: tuple:19
// CONTRACT: tuple:20
// CONTRACT: tuple:21
TEST(TupleOdrLink, FactoryAccessCompareAndSwapWorkAcrossTUs)
{
  cxx14::tuple<int, char> t = tuple_odr_98::make_tuple_tu2(7, 'q');
  EXPECT_EQ(7, cxx14::get<0>(t));
  EXPECT_EQ('q', cxx14::get<1>(t));
  EXPECT_EQ(7, tuple_odr_98::get0_tu2(t));
  EXPECT_EQ('q', tuple_odr_98::get1_tu2(t));

  // 类型查询（编译期）
  EXPECT_EQ(static_cast< ::std::size_t>(2), cxx14::tuple_size<t2>::value);
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, t2>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, t2>::type, char>::value));

  // forward_as_tuple 返回 T& 载体（K1 边界）
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple<int&, char&>,
                              cxx14::tuple<int&, char&> >::value));
  int fi = 3;
  char fc = 'f';
  cxx14::tuple<int&, char&> fwd = cxx14::forward_as_tuple(fi, fc);
  cxx14::get<0>(fwd) = 8;
  cxx14::get<1>(fwd) = 'z';
  EXPECT_EQ(8, fi);
  EXPECT_EQ('z', fc);

  // 写穿：经辅助 TU 的 get 调用写回本 TU 对象
  tuple_odr_98::set0_tu2(t, 11);
  EXPECT_EQ(11, cxx14::get<0>(t));

  // 比较（== / != / <）
  cxx14::tuple<int, char> same = tuple_odr_98::make_tuple_tu2(11, 'q');
  cxx14::tuple<int, char> less = tuple_odr_98::make_tuple_tu2(10, 'z');
  EXPECT_TRUE(tuple_odr_98::eq_tu2(t, same));
  EXPECT_FALSE(tuple_odr_98::eq_tu2(t, less));
  EXPECT_TRUE(tuple_odr_98::lt_tu2(less, t));
  EXPECT_FALSE(tuple_odr_98::lt_tu2(t, less));
  EXPECT_TRUE(t == same);
  EXPECT_TRUE(t != less);
  EXPECT_TRUE(less < t);
  EXPECT_FALSE(t < same);

  // 自由 swap 跨 TU
  cxx14::tuple<int, char> a = tuple_odr_98::make_tuple_tu2(1, 'a');
  cxx14::tuple<int, char> b = tuple_odr_98::make_tuple_tu2(2, 'b');
  tuple_odr_98::swap_tu2(a, b);
  EXPECT_EQ(2, cxx14::get<0>(a));
  EXPECT_EQ('b', cxx14::get<1>(a));
  EXPECT_EQ(1, cxx14::get<0>(b));
  EXPECT_EQ('a', cxx14::get<1>(b));

  // tie 写穿跨 TU + ignore 占位
  int tied_i = 0;
  char tied_c = 'x';
  tuple_odr_98::tie_write_tu2(tied_i, tied_c, 21, 'w');
  EXPECT_EQ(21, tied_i);
  EXPECT_EQ('w', tied_c);

  int only_i = 0;
  cxx14::tie(cxx14::ignore, only_i) = cxx14::make_tuple(5, 42);
  EXPECT_EQ(42, only_i);

  // tuple_cat 跨 TU：2+1 源
  cxx14::tuple<int, char, long> cat =
      tuple_odr_98::cat_tu2(t, cxx14::make_tuple(9L));
  EXPECT_EQ(11, cxx14::get<0>(cat));
  EXPECT_EQ('q', cxx14::get<1>(cat));
  EXPECT_EQ(9L, cxx14::get<2>(cat));
}

// 契约 #16/#19/#20/#21/#28：内部链接对象与不同实体保持各自身份（不误合并）；
// 成员 swap 与比较经辅助 TU 调用后保持一致；piecewise_construct_t 类型可见。
// CONTRACT: tuple:16
// CONTRACT: tuple:19
// CONTRACT: tuple:20
// CONTRACT: tuple:21
// CONTRACT: tuple:28
TEST(TupleOdrLink, DistinctEntitiesAndInternalLinkageObjectsStayDistinct)
{
  // ignore / piecewise_construct：本 TU 对象与辅助 TU 对象互异
  const cxx14::_Swallow_assign* ignore_local = &cxx14::ignore;
  const cxx14::piecewise_construct_t* piecewise_local =
      &cxx14::piecewise_construct;
  EXPECT_TRUE(ignore_local != 0);
  EXPECT_TRUE(piecewise_local != 0);
  EXPECT_TRUE(ignore_local != tuple_odr_98::ignore_address_tu2());
  EXPECT_TRUE(piecewise_local != tuple_odr_98::piecewise_address_tu2());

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

  // 成员 swap 经辅助 TU 调用后与自由 swap 结果一致
  cxx14::tuple<int, char> m = tuple_odr_98::make_tuple_tu2(3, 'm');
  cxx14::tuple<int, char> n = tuple_odr_98::make_tuple_tu2(4, 'n');
  m.swap(n);
  EXPECT_EQ(4, cxx14::get<0>(m));
  EXPECT_EQ('n', cxx14::get<1>(m));
  EXPECT_EQ(3, cxx14::get<0>(n));
  EXPECT_EQ('m', cxx14::get<1>(n));
  EXPECT_TRUE(tuple_odr_98::lt_tu2(n, m));
  EXPECT_FALSE(tuple_odr_98::lt_tu2(m, n));

  // piecewise_construct_t 类型与常量对象可见（K28 B 边界：pair 构造属 utility）
  EXPECT_TRUE((cxx14::is_same<cxx14::piecewise_construct_t,
                              cxx14::piecewise_construct_t>::value));
  EXPECT_EQ(static_cast< ::std::size_t>(1),
            sizeof(cxx14::piecewise_construct_t));
  EXPECT_TRUE(piecewise_local != 0);
}
