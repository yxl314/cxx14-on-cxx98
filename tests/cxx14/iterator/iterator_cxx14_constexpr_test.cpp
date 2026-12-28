// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/iterator/iterator.hpp>

#include <cstddef>
#include <deque>
#include <iterator>
#include <sstream>
#include <type_traits>
#include <utility>
#include <valarray>
#include <vector>

namespace
{

namespace cx = cxx14;

constexpr int carr[3] = {10, 20, 30};

constexpr const int* cx_abegin = cx::begin(carr);
constexpr const int* std_abegin = std::begin(carr);
constexpr const int* cx_aend = cx::end(carr);
constexpr const int* std_aend = std::end(carr);
constexpr const int* cx_acbegin = cx::cbegin(carr);
constexpr const int* std_acbegin = std::cbegin(carr);
constexpr const int* cx_acend = cx::cend(carr);
constexpr const int* std_acend = std::cend(carr);

static_assert(cx_abegin == std_abegin && cx_aend == std_aend
                  && cx_acbegin == std_acbegin && cx_acend == std_acend,
              "数组 begin/end/cbegin/cend 常量求值结果与 std 逐项对拍");
static_assert(cx_abegin == carr && cx_acbegin == carr,
              "数组 begin/cbegin 常量求值指向首元素");
static_assert(cx_aend == carr + 3 && cx_acend == carr + 3,
              "数组 end/cend 常量求值指向尾后");
static_assert(*cx_abegin == 10 && *cx_acbegin == 10
                  && *(cx_aend - 1) == 30 && *(cx_acend - 1) == 30,
              "数组范围访问常量求值可读首尾元素");

static_assert(std::is_same<decltype(cx::begin(carr)),
                           decltype(std::begin(carr))>::value,
              "decltype(cx::begin(const T(&)[N])) 与 std 同型");
static_assert(std::is_same<decltype(cx::end(carr)),
                           decltype(std::end(carr))>::value,
              "decltype(cx::end(const T(&)[N])) 与 std 同型");
static_assert(std::is_same<decltype(cx::cbegin(carr)),
                           decltype(std::cbegin(carr))>::value,
              "decltype(cx::cbegin(const T(&)[N])) 与 std 同型");
static_assert(std::is_same<decltype(cx::cend(carr)),
                           decltype(std::cend(carr))>::value,
              "decltype(cx::cend(const T(&)[N])) 与 std 同型");
static_assert(std::is_same<decltype(cx::begin(std::declval<int (&)[3]>())),
                           int*>::value,
              "非 const 数组 begin 返回 int*");
static_assert(std::is_same<decltype(cx::begin(std::declval<int (&)[3]>())),
                           decltype(std::begin(std::declval<int (&)[3]>()))>::value,
              "非 const 数组 begin 返回型与 std 同型");
static_assert(std::is_same<decltype(cx::end(std::declval<int (&)[3]>())),
                           int*>::value,
              "非 const 数组 end 返回 int*");
static_assert(std::is_same<decltype(cx::cbegin(std::declval<int (&)[3]>())),
                           const int*>::value,
              "数组 cbegin 返回 const int*");
static_assert(std::is_same<decltype(cx::cend(std::declval<int (&)[3]>())),
                           const int*>::value,
              "数组 cend 返回 const int*");

constexpr int mutate_array_via_range_access()
{
  int a[3] = {1, 2, 3};
  *cx::begin(a) = 10;
  cx::begin(a)[1] = 20;
  *(cx::end(a) - 1) = 30;
  return a[0] + a[1] + a[2];
}
static_assert(mutate_array_via_range_access() == 60,
              "数组 begin/end 常量求值可用于读写局部数组元素");

struct constexpr_range
{
  int data[3];

  constexpr const int* begin() const { return data; }
  constexpr const int* end() const { return data + 3; }
};

constexpr constexpr_range crange = {{4, 5, 6}};

constexpr const int* cr_begin = cx::cbegin(crange);
constexpr const int* cr_end = cx::cend(crange);

static_assert(cr_begin == crange.data && cr_end == crange.data + 3,
              "泛型 cbegin/cend 常量求值指向 range 首元素/尾后");
static_assert(*cr_begin == 4 && *(cr_end - 1) == 6,
              "泛型 cbegin/cend 常量求值可读首尾元素");

struct typedef_range
{
  typedef const int* const_iterator;

  int data[2];

  constexpr const_iterator begin() const { return data; }
  constexpr const_iterator end() const { return data + 2; }
};

constexpr typedef_range trange = {{7, 8}};

constexpr const int* tr_begin = cx::cbegin(trange);
constexpr const int* tr_end = cx::cend(trange);

static_assert(tr_begin == trange.data && tr_end == trange.data + 2,
              "typedef 档 range 的 cbegin/cend 常量求值");
static_assert(std::is_same<decltype(cx::cbegin(trange)), const int*>::value,
              "typedef 档 range 的 cbegin 返回 const_iterator");
static_assert(std::is_same<decltype(cx::cend(trange)), const int*>::value,
              "typedef 档 range 的 cend 返回 const_iterator");

static_assert(std::is_same<decltype(cx::begin(crange)),
                           decltype(std::begin(crange))>::value,
              "decltype(cx::begin(const range&)) 与 std 同型");
static_assert(std::is_same<decltype(cx::end(crange)),
                           decltype(std::end(crange))>::value,
              "decltype(cx::end(const range&)) 与 std 同型");
static_assert(std::is_same<decltype(cx::cbegin(crange)),
                           decltype(std::cbegin(crange))>::value,
              "decltype(cx::cbegin(const range&)) 与 std 同型");
static_assert(std::is_same<decltype(cx::cend(crange)),
                           decltype(std::cend(crange))>::value,
              "decltype(cx::cend(const range&)) 与 std 同型");

typedef cx::istream_iterator<int> cx_istream_iter;
typedef std::istream_iterator<int> std_istream_iter;

static_assert(std::is_literal_type<cx_istream_iter>::value,
              "istream_iterator<int> 为字面类型（默认构造 constexpr）");
static_assert(std::is_literal_type<cx_istream_iter>::value
                  == std::is_literal_type<std_istream_iter>::value,
              "istream_iterator<int> 字面类型性与 std 对拍");

constexpr cx_istream_iter iend;
constexpr cx_istream_iter iend_copy(iend);

static_assert(std::is_trivially_copy_constructible<cx_istream_iter>::value,
              "N4140 24.6.1.1/5：literal T 时 istream_iterator 拷贝构造平凡");
static_assert(std::is_nothrow_copy_constructible<cx_istream_iter>::value,
              "istream_iterator 隐式平凡拷贝构造为 noexcept");
static_assert(std::is_trivially_destructible<cx_istream_iter>::value,
              "istream_iterator 析构平凡（N4140 24.6.1.1/7）");

static_assert(std::is_same<decltype(*std::declval<cx_istream_iter&>()),
                           const int&>::value,
              "istream_iterator<int>::operator* 返回 const int&");
static_assert(std::is_same<decltype(*std::declval<cx_istream_iter&>()),
                           decltype(*std::declval<std_istream_iter&>())>::value,
              "istream_iterator::operator* 返回型与 std 同型");
static_assert(std::is_same<decltype(std::declval<cx_istream_iter&>().operator->()),
                           const int*>::value,
              "istream_iterator<int>::operator-> 返回 const int*（DR 2188）");
static_assert(std::is_same<decltype(std::declval<cx_istream_iter&>()++),
                           cx_istream_iter>::value,
              "istream_iterator 后置 ++ 按值返回");

typedef cx::istreambuf_iterator<char> cx_streambuf_iter;
typedef std::istreambuf_iterator<char> std_streambuf_iter;

static_assert(std::is_literal_type<cx_streambuf_iter>::value,
              "istreambuf_iterator<char> 为字面类型（默认构造 constexpr）");
static_assert(std::is_literal_type<cx_streambuf_iter>::value
                  == std::is_literal_type<std_streambuf_iter>::value,
              "istreambuf_iterator<char> 字面类型性与 std 对拍");
static_assert(std::is_trivially_copy_constructible<cx_streambuf_iter>::value,
              "istreambuf_iterator 拷贝构造平凡（N4140 24.6.3）");
static_assert(std::is_trivially_destructible<cx_streambuf_iter>::value,
              "istreambuf_iterator 析构平凡（N4140 24.6.3）");
static_assert(std::is_nothrow_copy_constructible<cx_streambuf_iter>::value,
              "istreambuf_iterator 隐式平凡拷贝构造为 noexcept");

constexpr cx_streambuf_iter sb_end;

static_assert(std::is_same<decltype(*std::declval<cx_streambuf_iter&>()),
                           char>::value,
              "istreambuf_iterator<char>::operator* 按值返回 char");
static_assert(std::is_same<decltype(*std::declval<cx_streambuf_iter&>()),
                           decltype(*std::declval<std_streambuf_iter&>())>::value,
              "istreambuf_iterator::operator* 返回型与 std 同型");
static_assert(std::is_same<decltype(std::declval<cx_streambuf_iter&>()++),
                           cx_streambuf_iter>::value,
              "istreambuf_iterator 后置 ++ 按值返回");

static_assert(std::is_same<decltype(cx::make_reverse_iterator(std::declval<int*>())),
                           cx::reverse_iterator<int*> >::value,
              "make_reverse_iterator 返回 reverse_iterator<Iterator> 值");
static_assert(std::is_same<decltype(std::make_reverse_iterator(std::declval<int*>())),
                           std::reverse_iterator<int*> >::value,
              "std::make_reverse_iterator 返回 std::reverse_iterator<Iterator>");
static_assert(std::is_same<decltype(cx::make_move_iterator(std::declval<int*>())),
                           cx::move_iterator<int*> >::value,
              "make_move_iterator 返回 move_iterator<Iterator> 值");
static_assert(std::is_same<decltype(std::make_move_iterator(std::declval<int*>())),
                           std::move_iterator<int*> >::value,
              "std::make_move_iterator 返回 std::move_iterator<Iterator>");

static_assert(std::is_same<decltype(std::declval<cx::reverse_iterator<int*> >()++),
                           cx::reverse_iterator<int*> >::value,
              "reverse_iterator 后置 ++ 按值返回");
static_assert(std::is_same<decltype(std::declval<cx::move_iterator<int*> >()++),
                           cx::move_iterator<int*> >::value,
              "move_iterator 后置 ++ 按值返回");
static_assert(std::is_same<decltype(std::declval<cx::back_insert_iterator<std::vector<int> > >()++),
                           cx::back_insert_iterator<std::vector<int> > >::value,
              "back_insert_iterator 后置 ++ 按值返回（N4140 24.5.2.1）");
static_assert(std::is_same<decltype(std::declval<cx::front_insert_iterator<std::deque<int> > >()++),
                           cx::front_insert_iterator<std::deque<int> > >::value,
              "front_insert_iterator 后置 ++ 按值返回（N4140 24.5.2.3）");
static_assert(std::is_same<decltype(std::declval<cx::insert_iterator<std::vector<int> > >()++),
                           cx::insert_iterator<std::vector<int> >&>::value,
              "insert_iterator 后置 ++ 按引用返回（N4140 24.5.2.5）");
static_assert(std::is_same<decltype(std::declval<cx::ostream_iterator<int> >()++),
                           cx::ostream_iterator<int>&>::value,
              "ostream_iterator 后置 ++ 按引用返回（N4140 24.6.2）");
static_assert(std::is_same<decltype(std::declval<cx::ostreambuf_iterator<char> >()++),
                           cx::ostreambuf_iterator<char>&>::value,
              "ostreambuf_iterator 后置 ++ 按引用返回（N4140 24.6.4）");

static_assert(std::is_lvalue_reference<decltype(std::declval<cx::insert_iterator<std::vector<int> > >()++)>::value
                  == std::is_lvalue_reference<decltype(std::declval<std::insert_iterator<std::vector<int> > >()++)>::value,
              "insert_iterator 后置 ++ 值类别与 std 对拍");
static_assert(std::is_lvalue_reference<decltype(std::declval<cx::istream_iterator<int> >()++)>::value
                  == std::is_lvalue_reference<decltype(std::declval<std::istream_iterator<int> >()++)>::value,
              "istream_iterator 后置 ++ 值类别与 std 对拍");
static_assert(std::is_lvalue_reference<decltype(std::declval<cx::ostreambuf_iterator<char> >()++)>::value
                  == std::is_lvalue_reference<decltype(std::declval<std::ostreambuf_iterator<char> >()++)>::value,
              "ostreambuf_iterator 后置 ++ 值类别与 std 对拍");

TEST(IteratorConstexpr, ArrayRangeAccessRuntime)
{
  int arr[3] = {1, 2, 3};
  EXPECT_EQ(cx::begin(arr), arr);
  EXPECT_EQ(cx::end(arr), arr + 3);
  EXPECT_EQ(cx::cbegin(arr), static_cast<const int*>(arr));
  EXPECT_EQ(cx::cend(arr), static_cast<const int*>(arr) + 3);
  EXPECT_EQ(*cx::begin(arr), 1);
  EXPECT_EQ(*(cx::end(arr) - 1), 3);
  EXPECT_EQ(*cx::cbegin(arr), 1);
  EXPECT_EQ(*(cx::cend(arr) - 1), 3);

  const int carr2[2] = {5, 6};
  EXPECT_EQ(cx::begin(carr2), carr2);
  EXPECT_EQ(cx::end(carr2), carr2 + 2);
  EXPECT_EQ(cx::cbegin(carr2), carr2);
  EXPECT_EQ(cx::cend(carr2), carr2 + 2);
}

TEST(IteratorConstexpr, GenericRangeAccessRuntime)
{
  EXPECT_EQ(*cx::cbegin(crange), 4);
  EXPECT_EQ(*(cx::cend(crange) - 1), 6);
  EXPECT_EQ(*cx::cbegin(trange), 7);
  EXPECT_EQ(*(cx::cend(trange) - 1), 8);
  EXPECT_EQ(*cx::begin(crange), 4);
  EXPECT_EQ(*(cx::end(crange) - 1), 6);

  std::vector<int> v;
  v.push_back(11);
  v.push_back(12);
  EXPECT_EQ(*cx::begin(v), 11);
  EXPECT_EQ(*(cx::end(v) - 1), 12);
  EXPECT_EQ(*cx::cbegin(v), 11);
  EXPECT_EQ(*(cx::cend(v) - 1), 12);
  EXPECT_EQ(*std::cbegin(v), 11);
  EXPECT_EQ(*(std::cend(v) - 1), 12);

  std::valarray<int> va(3);
  va[0] = 7;
  va[1] = 8;
  va[2] = 9;
  EXPECT_EQ(*cx::begin(va), 7);
  EXPECT_EQ(*(cx::end(va) - 1), 9);
  EXPECT_EQ(*cx::cbegin(va), 7);
  EXPECT_EQ(*(cx::cend(va) - 1), 9);
}

TEST(IteratorConstexpr, IstreamIteratorConstexprConstruction)
{
  EXPECT_TRUE(iend == cx::istream_iterator<int>());
  EXPECT_TRUE(iend_copy == iend);

  std::istringstream iss("7 8");
  cx::istream_iterator<int> it(iss);
  cx::istream_iterator<int> copy(it);
  ASSERT_EQ(*copy, 7);
  ASSERT_EQ(*it, 7);
  ++copy;
  ASSERT_EQ(*copy, 8);
  ASSERT_EQ(*it, 7);

  std::istringstream iss_post("7 8");
  cx::istream_iterator<int> it_post(iss_post);
  cx::istream_iterator<int> post = it_post++;
  ASSERT_EQ(*post, 7);
  ASSERT_EQ(*it_post, 8);

  std::istringstream iss_std("7 8");
  std::istream_iterator<int> sit(iss_std);
  std::istream_iterator<int> scopy(sit);
  ASSERT_EQ(*scopy, 7);
  ++scopy;
  ASSERT_EQ(*scopy, 8);
}

TEST(IteratorConstexpr, IstreambufIteratorConstexprConstruction)
{
  EXPECT_TRUE(sb_end == cx::istreambuf_iterator<char>());

  std::istringstream iss("abc");
  cx::istreambuf_iterator<char> it(iss);
  ASSERT_EQ(*it, 'a');
  ++it;
  ASSERT_EQ(*it, 'b');

  cx::istreambuf_iterator<char> end;
  while (it != end)
    ++it;
  EXPECT_TRUE(it == end);

  std::istringstream iss_std("abc");
  std::istreambuf_iterator<char> sit(iss_std);
  ASSERT_EQ(*sit, 'a');
  ++sit;
  ASSERT_EQ(*sit, 'b');
}

TEST(IteratorConstexpr, NonConstexprIteratorCategoriesRuntime)
{
  int arr[3] = {1, 2, 3};

  cx::reverse_iterator<int*> rit(arr + 3);
  EXPECT_EQ(*rit, 3);
  ++rit;
  EXPECT_EQ(*rit, 2);
  cx::reverse_iterator<int*> mrit = cx::make_reverse_iterator(arr + 3);
  EXPECT_EQ(*mrit, 3);
  ++mrit;
  EXPECT_EQ(*mrit, 2);

  cx::move_iterator<int*> mit = cx::make_move_iterator(arr);
  EXPECT_EQ(*mit, 1);
  ++mit;
  EXPECT_EQ(*mit, 2);

  std::vector<int> v;
  cx::back_insert_iterator<std::vector<int> > bi(v);
  *bi = 1;
  ++bi;
  *bi = 2;
  ASSERT_EQ(v.size(), 2u);
  EXPECT_EQ(v[0], 1);
  EXPECT_EQ(v[1], 2);

  std::vector<int> w;
  cx::insert_iterator<std::vector<int> > ii(w, w.begin());
  *ii = 5;
  ++ii;
  *ii = 6;
  ASSERT_EQ(w.size(), 2u);
  EXPECT_EQ(w[0], 5);
  EXPECT_EQ(w[1], 6);

  std::deque<int> dq;
  cx::front_insert_iterator<std::deque<int> > fi(dq);
  *fi = 9;
  ++fi;
  *fi = 8;
  ASSERT_EQ(dq.size(), 2u);
  EXPECT_EQ(dq[0], 8);
  EXPECT_EQ(dq[1], 9);

  std::vector<int> cv;
  cv.push_back(1);
  cv.push_back(2);
  EXPECT_EQ(*cx::begin(cv), 1);
  EXPECT_EQ(*(cx::end(cv) - 1), 2);
  EXPECT_EQ(*cx::cbegin(cv), 1);
  EXPECT_EQ(*(cx::cend(cv) - 1), 2);

  typedef std::vector<int>::reverse_iterator vec_rit;
  vec_rit r1 = cx::rbegin(cv);
  EXPECT_EQ(*r1, 2);
  ++r1;
  EXPECT_EQ(*r1, 1);
  vec_rit r2 = cx::rend(cv);
  --r2;
  EXPECT_EQ(*r2, 1);

  typedef std::vector<int>::const_reverse_iterator vec_rcrit;
  vec_rcrit cr1 = cx::crbegin(cv);
  EXPECT_EQ(*cr1, 2);
  vec_rcrit cr2 = cx::crend(cv);
  --cr2;
  EXPECT_EQ(*cr2, 1);

  int a[4] = {1, 2, 3, 4};
  EXPECT_EQ(cx::distance(a, a + 4), 4);
  int* p = a;
  cx::advance(p, 3);
  EXPECT_EQ(*p, 4);
  EXPECT_EQ(*cx::next(a, 2), 3);
  EXPECT_EQ(*cx::prev(a + 4, 2), 3);
}

}
