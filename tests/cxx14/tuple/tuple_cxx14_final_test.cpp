// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple · C++14 标准模式测试（1.1.7 virtual/override/final 审计：final 用户类型与 EBO）
//
// 1.1.7 审计结论（证据见 docs/验证/1.1.7/tuple.md）：
//   * P0：tuple 的 EBO 基类选择 `detail::__empty_not_final` 原先只查
//     is_class/非 cv/is_empty，未排除 final；C++14 用户 final 空类作元素时
//     `_Head_base` 继承 final 类 → 库头硬错误。现经 T0 `CXX14_DETAIL_IS_FINAL`
//     （override_spec.hpp；C++11+ 走 `__is_final`，C++98/GCC<4.7 回退 0）排除
//     final 类，改为成员存储（与 GCC 6.4 `__empty_not_final` 对齐）；
//   * 可移植布局口径：final 空元素不 EBO（`sizeof(tuple<Final,int>) >
//     sizeof(int)`），非 final 空元素保持 EBO（`== sizeof(int)`）；具体字节数
//     属实现定义，不作为断言，也不拿宿主 std 的布局字节数当 benchmark；
//   * tuple 公开面无虚函数/虚析构/override 站点（1.1.7 A 层 void）；本 TU 以
//     用户 final 多态类型 + `override` 证明 C++14 模式下 override/final 语义
//     与 tuple 的构造/取值/比较协作正常；`is_final` 维持 C 类不提供；
//   * get/make_tuple/tie/tuple_cat/比较保持 1.1.6 语义；不引用内部名。
//
// 对拍口径：
//   * 编译期：final 空元素不 EBO、非 final 空元素 EBO 的可移植形态；
//     tuple_size / tuple_element / get 返回类型 / make_tuple 结果类型与 std 对拍；
//   * 运行期：std::tuple 同值对拍构造、get、比较、虚派发结果；负向（final 类
//     不可派生）见 tests/negative/tuple/neg_final_class_inheritance_rejected.cpp
//     （NEG-STD: c++14）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级标准旗标）；只经公开聚合头。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;

// final 空类：C++11+ 不可作基类，tuple 的 EBO 必须对其关闭。
struct final_empty_a final {};
struct final_empty_b final {};

// final 且派生自 tuple<> 的仍为空类：__is_empty_non_tuple 不排除它，
// 只能靠 __is_final 守卫识别。
struct final_empty_tuple final : cx::tuple<> {};

// 非 final 空类：对照组，EBO 必须保持启用。
struct nonfinal_empty {};

// final 数据类与不可默认构造 final 类。
struct final_data final
{
  int value;
};

struct final_no_default final
{
  explicit final_no_default(int v) : value(v) {}
  int value;
};

// final 多态类：C++14 override 编译期签名检查 + 虚派发；tuple 按成员存储。
struct poly_base
{
  virtual ~poly_base() {}
  virtual int id() const { return 1; }
};

struct final_poly final : poly_base
{
  int id() const override { return 2; }
};

inline bool operator==(final_empty_a, final_empty_a) { return true; }
inline bool operator<(final_empty_a, final_empty_a) { return false; }
inline bool operator==(final_empty_b, final_empty_b) { return true; }
inline bool operator<(final_empty_b, final_empty_b) { return false; }
inline bool operator==(final_empty_tuple, final_empty_tuple) { return true; }
inline bool operator<(final_empty_tuple, final_empty_tuple) { return false; }
inline bool operator==(const final_data &a, const final_data &b)
{
  return a.value == b.value;
}
inline bool operator<(const final_data &a, const final_data &b)
{
  return a.value < b.value;
}

// ---- 编译期布局：final 空元素不得走 EBO（否则需继承 final 类，硬错）----
static_assert(sizeof(cx::tuple<nonfinal_empty, int>) == sizeof(int),
              "非 final 空元素保持 EBO");
static_assert(sizeof(cx::tuple<final_empty_a, int>) > sizeof(int),
              "final 空元素不启用 EBO（首元素）");
static_assert(sizeof(cx::tuple<int, final_empty_a>) > sizeof(int),
              "final 空元素不启用 EBO（尾元素）");
static_assert(sizeof(cx::tuple<final_empty_a, final_empty_b, int>) > sizeof(int),
              "多个 final 空元素不启用 EBO");
static_assert(sizeof(cx::tuple<final_empty_tuple, int>) > sizeof(int),
              "final 的 tuple<> 派生类不启用 EBO");
static_assert(sizeof(cx::tuple<final_empty_a, final_empty_b>) >= 2,
              "两个 final 空元素各自占位（C++ 对象模型，成员不可共享首字节）");

// ---- 编译期对拍：元函数 / get 返回类型 / make_tuple 结果类型 ----
static_assert(std::is_same<cx::tuple_element<0, cx::tuple<final_empty_a, int> >::type,
                           std::tuple_element<0, std::tuple<final_empty_a, int> >::type>::value,
              "tuple_element 对 final 元素与 std 一致");
static_assert(std::is_same<cx::tuple_element<1, cx::tuple<final_empty_a, int> >::type,
                           std::tuple_element<1, std::tuple<final_empty_a, int> >::type>::value,
              "tuple_element 对 int 元素与 std 一致");
static_assert(cx::tuple_size<cx::tuple<final_empty_a, int> >::value ==
                  std::tuple_size<std::tuple<final_empty_a, int> >::value,
              "tuple_size 对 final 元素与 std 一致");
static_assert(std::is_same<decltype(cx::get<0>(std::declval<cx::tuple<final_empty_a, int> &>())),
                           decltype(std::get<0>(std::declval<std::tuple<final_empty_a, int> &>()))>::value,
              "get<0> 对 final 元素返回类型与 std 一致");
static_assert(std::is_same<decltype(cx::get<1>(std::declval<cx::tuple<final_empty_a, int> &>())),
                           decltype(std::get<1>(std::declval<std::tuple<final_empty_a, int> &>()))>::value,
              "get<1> 对 final 元素返回类型与 std 一致");
static_assert(std::is_same<decltype(cx::make_tuple(final_empty_a(), 7)),
                           cx::tuple<final_empty_a, int> >::value,
              "make_tuple 对 final 实参的结果类型保持 decay 规则");
static_assert(std::is_same<decltype(std::make_tuple(final_empty_a(), 7)),
                           std::tuple<final_empty_a, int> >::value,
              "std::make_tuple 对 final 实参的结果类型（标准强制）");

// ================= 运行期对拍 =================

TEST(TupleCxx14Final, FinalEmptyElementsDisableEbo)
{
  // CONTRACT: tuple:22 —— 布局 / EBO（final 空元素不继承、不 EBO）
  EXPECT_GT(sizeof(cx::tuple<final_empty_a, int>), sizeof(int));
  EXPECT_GT(sizeof(cx::tuple<int, final_empty_a>), sizeof(int));
  EXPECT_EQ(sizeof(cx::tuple<nonfinal_empty, int>), sizeof(int));
  EXPECT_EQ(sizeof(cx::tuple<final_empty_tuple>), sizeof(final_empty_tuple));

  cx::tuple<final_empty_a, int> t(final_empty_a(), 7);
  const std::tuple<final_empty_a, int> st(final_empty_a(), 7);
  EXPECT_EQ(cx::get<1>(t), std::get<1>(st));
  EXPECT_EQ(cx::get<1>(t), 7);
  EXPECT_EQ(&cx::get<0>(t), &cx::get<final_empty_a>(t));

  cx::tuple<final_empty_tuple, int> derived(final_empty_tuple(), 8);
  EXPECT_EQ(cx::get<1>(derived), 8);
  EXPECT_EQ(&cx::get<0>(derived), &cx::get<final_empty_tuple>(derived));
}

TEST(TupleCxx14Final, FinalElementPositionsCopyAndAssign)
{
  // CONTRACT: tuple:3 —— tuple 逐元素构造
  // CONTRACT: tuple:10 —— get<I>
  // CONTRACT: tuple:11 —— get<T>（final 类型唯一出现）
  cx::tuple<final_empty_a, int, final_empty_b> t(final_empty_a(), 4, final_empty_b());
  EXPECT_EQ(cx::get<1>(t), 4);
  EXPECT_EQ(&cx::get<0>(t), &cx::get<final_empty_a>(t));
  EXPECT_EQ(&cx::get<2>(t), &cx::get<final_empty_b>(t));

  cx::tuple<final_empty_a, int, final_empty_b> copy(t);
  EXPECT_EQ(cx::get<1>(copy), 4);
  cx::tuple<final_empty_a, int, final_empty_b> assigned(final_empty_a(), 0, final_empty_b());
  assigned = t;
  EXPECT_EQ(cx::get<1>(assigned), 4);
  EXPECT_TRUE(assigned == copy);

  // 8 元 arity：final 位于末位（走 8 元 EBO 选择路径）。
  cx::tuple<int, int, int, int, int, int, int, final_empty_a> t8(
      1, 2, 3, 4, 5, 6, 7, final_empty_a());
  EXPECT_EQ(cx::get<6>(t8), 7);
  EXPECT_EQ(&cx::get<7>(t8), &cx::get<final_empty_a>(t8));
  cx::tuple<int, int, int, int, int, int, int, final_empty_a> t8_copy(t8);
  EXPECT_EQ(cx::get<6>(t8_copy), 7);

  // final 数据类与不可默认构造 final 类。
  cx::tuple<final_data, int> fd(final_data{3}, 9);
  EXPECT_EQ(cx::get<0>(fd).value, 3);
  EXPECT_EQ(cx::get<1>(fd), 9);
  cx::tuple<final_no_default> nd(final_no_default(3));
  EXPECT_EQ(cx::get<0>(nd).value, 3);
  cx::tuple<final_no_default, final_no_default> nd2(final_no_default(1),
                                                    final_no_default(2));
  EXPECT_EQ(cx::get<0>(nd2).value, 1);
  EXPECT_EQ(cx::get<1>(nd2).value, 2);
}

TEST(TupleCxx14Final, FinalElementComparisonAndFactory)
{
  // CONTRACT: tuple:21 —— 比较六件套（短路与字典序）
  // CONTRACT: tuple:14 —— make_tuple
  // CONTRACT: tuple:18 —— tuple_cat
  cx::tuple<final_empty_a, int> a(final_empty_a(), 1);
  cx::tuple<final_empty_a, int> b(final_empty_a(), 2);
  cx::tuple<final_empty_a, int> c(final_empty_a(), 2);
  const std::tuple<final_empty_a, int> sa(final_empty_a(), 1);
  const std::tuple<final_empty_a, int> sb(final_empty_a(), 2);
  cx::tuple<final_empty_a, int> a_same(final_empty_a(), 1);
  EXPECT_TRUE(a == a_same);
  EXPECT_FALSE(a == b);
  EXPECT_TRUE(a != b);
  EXPECT_TRUE(a < b);
  EXPECT_FALSE(b < a);
  EXPECT_TRUE(a <= b);
  EXPECT_TRUE(b >= a);
  EXPECT_TRUE(b == c);
  EXPECT_EQ(a == b, sa == sb);
  EXPECT_EQ(a < b, sa < sb);
  EXPECT_EQ(a != b, sa != sb);

  cx::tuple<final_data, int> d1(final_data{1}, 1);
  cx::tuple<final_data, int> d2(final_data{2}, 0);
  EXPECT_TRUE(d1 < d2);
  EXPECT_FALSE(d2 < d1);
  EXPECT_FALSE(d1 == d2);

  // 两个 final 空元素与 final 的 tuple<> 派生类均参与比较（用到各自的 ==/<）。
  final_empty_a ea;
  final_empty_b eb;
  cx::tuple<final_empty_a, final_empty_b> ab1(ea, eb);
  cx::tuple<final_empty_a, final_empty_b> ab2(ea, eb);
  EXPECT_TRUE(ab1 == ab2);
  EXPECT_FALSE(ab1 < ab2);
  cx::tuple<final_empty_tuple> ft1;
  cx::tuple<final_empty_tuple> ft2;
  EXPECT_TRUE(ft1 == ft2);
  EXPECT_FALSE(ft1 < ft2);

  const cx::tuple<final_empty_a, int> made(cx::make_tuple(final_empty_a(), 11));
  const std::tuple<final_empty_a, int> std_made(std::make_tuple(final_empty_a(), 11));
  EXPECT_EQ(cx::get<1>(made), std::get<1>(std_made));
  EXPECT_EQ(cx::get<1>(made), 11);

  const cx::tuple<final_empty_a, final_empty_b> made2(
      cx::make_tuple(final_empty_a(), final_empty_b()));
  const std::tuple<final_empty_a, final_empty_b> std_made2(
      std::make_tuple(final_empty_a(), final_empty_b()));
  EXPECT_EQ(cx::tuple_size<decltype(made2)>::value,
            std::tuple_size<decltype(std_made2)>::value);
  EXPECT_EQ(&cx::get<0>(made2), &cx::get<final_empty_a>(made2));

  const cx::tuple<final_empty_a, int> cat(
      cx::tuple_cat(cx::tuple<final_empty_a>(), cx::tuple<int>(5)));
  const std::tuple<final_empty_a, int> std_cat(
      std::tuple_cat(std::tuple<final_empty_a>(), std::tuple<int>(5)));
  EXPECT_EQ(cx::get<1>(cat), std::get<1>(std_cat));
  EXPECT_EQ(cx::get<1>(cat), 5);
}

TEST(TupleCxx14Final, FinalPolymorphicAndReferenceElement)
{
  // CONTRACT: tuple:10 —— get<I>（final 多态元素按成员存储，虚派发正常）
  // CONTRACT: tuple:15 —— tie（final 类引用元素写穿/寻址）
  cx::tuple<final_poly> tp;
  const std::tuple<final_poly> stp;
  const poly_base *pb = &cx::get<0>(tp);
  EXPECT_EQ(pb->id(), std::get<0>(stp).id());
  EXPECT_EQ(pb->id(), 2);
  EXPECT_EQ(&cx::get<final_poly>(tp), &cx::get<0>(tp));

  cx::tuple<final_poly, int> tpi(final_poly(), 6);
  EXPECT_EQ(cx::get<1>(tpi), 6);
  EXPECT_EQ(cx::get<0>(tpi).id(), 2);

  final_empty_a fa;
  int gi = 0;
  const cx::tuple<final_empty_a &, int &> tr = cx::tie(fa, gi);
  EXPECT_EQ(&cx::get<0>(tr), &fa);
  cx::get<1>(tr) = 9;
  EXPECT_EQ(gi, 9);

  final_empty_a fb;
  int gi2 = 5;
  const cx::tuple<final_empty_a &, int &> fw = cx::forward_as_tuple(fb, gi2);
  EXPECT_EQ(&cx::get<0>(fw), &fb);
  EXPECT_EQ(cx::get<1>(fw), gi2);
}

} // namespace
