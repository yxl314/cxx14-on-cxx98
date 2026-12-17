// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/iterator/hunt_ex_b9_b6_test.cpp
//
// HUNT-EX-B9 / HUNT-EX-B6：example 移植（cpp-sort / range-v3）暴露的两个
// iterator 模块 B 类边界，本轮按纯 C++98 修复后的防回退用例。
//
// B9（`example/移植问题发现.md` B9）：容器泛型 begin/end/cbegin/cend/rbegin/
// rend/crbegin/crend 的返回类型直接要求嵌套 typedef，C++98 无法推导成员调用
// 返回类型；cpp-sort 的 span / sized_range / string_wrapper 是「只有成员
// begin/end、没有嵌套 typedef」的 range，修复前不满足 cxx14::begin/end
// （消费方只能保留宿主 std::begin/end）。修复后按 std [iterator.range] 语义
// 优先成员、无成员再退回数组/容器重载链，且缺成员时仍是 SFINAE 失败。
//
// B6（同文档 B6）：iterator_traits 对宿主迭代器原样返回宿主 std tag；库内
// algorithm/distance/advance 入口已归一，但消费方自身按 tag 分派没有公开入口，
// 只能各自手写 normalize_iterator_tag + iterator_category_t 绕行。修复后公开
// normalize_iterator_tag / iterator_category_t / normalize_iterator_category，
// 与库内入口同一口径。
//
// 判据：修复前必然失败的编译/行为在修复后成立；既有 exact-tag、派生 cxx14
// tag、宿主 std 迭代器行为不回退。纯 C++98、只用公开聚合头/伞头。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <iterator>
#include <list>
#include <vector>

namespace hunt_ex_iterator
{

// ---------------------------------------------------------------------------
// B9：成员-only range（无嵌套 typedef）——修复前 cxx14::begin/end 无匹配。
// ---------------------------------------------------------------------------
struct member_only_range
{
  int data[3];
  member_only_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
};

struct member_only_const_range
{
  int data[3];
  member_only_const_range()
  {
    data[0] = 4;
    data[1] = 5;
    data[2] = 6;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
  const int* begin() const { return data; }
  const int* end() const { return data + 3; }
};

// 自定义迭代器（非指针）返回形态：C++98 下返回类型只能靠成员调用推导。
struct member_only_custom_iterator
{
  typedef cxx14::random_access_iterator_tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef int& reference;

  int* p;

  member_only_custom_iterator() : p(0) {}
  explicit member_only_custom_iterator(int* q) : p(q) {}

  reference operator*() const { return *p; }
  pointer operator->() const { return p; }
  reference operator[](difference_type n) const { return p[n]; }

  member_only_custom_iterator& operator++()
  {
    ++p;
    return *this;
  }
  member_only_custom_iterator operator++(int)
  {
    member_only_custom_iterator old(*this);
    ++p;
    return old;
  }
  member_only_custom_iterator& operator--()
  {
    --p;
    return *this;
  }
  member_only_custom_iterator operator--(int)
  {
    member_only_custom_iterator old(*this);
    --p;
    return old;
  }
  member_only_custom_iterator& operator+=(difference_type n)
  {
    p += n;
    return *this;
  }
  member_only_custom_iterator operator+(difference_type n) const
  {
    return member_only_custom_iterator(p + n);
  }
  member_only_custom_iterator operator-(difference_type n) const
  {
    return member_only_custom_iterator(p - n);
  }
  difference_type operator-(const member_only_custom_iterator& rhs) const
  {
    return p - rhs.p;
  }
  bool operator==(const member_only_custom_iterator& rhs) const
  {
    return p == rhs.p;
  }
  bool operator!=(const member_only_custom_iterator& rhs) const
  {
    return p != rhs.p;
  }
  bool operator<(const member_only_custom_iterator& rhs) const
  {
    return p < rhs.p;
  }
};

struct member_only_custom_range
{
  int data[3];
  member_only_custom_range()
  {
    data[0] = 7;
    data[1] = 8;
    data[2] = 9;
  }
  member_only_custom_iterator begin()
  {
    return member_only_custom_iterator(data);
  }
  member_only_custom_iterator end()
  {
    return member_only_custom_iterator(data + 3);
  }
  member_only_custom_iterator begin() const
  {
    return member_only_custom_iterator(const_cast<int*>(data));
  }
  member_only_custom_iterator end() const
  {
    return member_only_custom_iterator(const_cast<int*>(data) + 3);
  }
};

// 只有反向成员、没有嵌套 typedef 的 range。
struct member_only_reverse_range
{
  int data[3];
  member_only_reverse_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  cxx14::reverse_iterator<int*> rbegin()
  {
    return cxx14::reverse_iterator<int*>(data + 3);
  }
  cxx14::reverse_iterator<int*> rend()
  {
    return cxx14::reverse_iterator<int*>(data);
  }
  cxx14::reverse_iterator<const int*> rbegin() const
  {
    return cxx14::reverse_iterator<const int*>(data + 3);
  }
  cxx14::reverse_iterator<const int*> rend() const
  {
    return cxx14::reverse_iterator<const int*>(data);
  }
};

// 无 range 成员的类型：cxx14::begin/end 必须仍为替换失败（SFINAE），
// 修复不得把「非 range 的 begin/end 调用」变成实例化硬错误。
struct not_a_range
{
  int x;
};

// MSVC 19.5x 对「函数模板形参里的 sizeof(依赖调用表达式)」有替换限制：候选恒
// 替换失败。标准模式（C++14）下用 `sizeof(decltype(...))` 规避；C++98 档保持
// 原写法。能力守卫形态遵循 tests 纯净度 R2 的公开能力宏白名单（见
// tools/gate/profiles/cxx14.json 的 purity_capability_guards）。
#if defined(CXX14_TT_CXX11) && CXX14_TT_CXX11
# define CXX14_TEST_RANGE_BEGIN_SIZE(T) sizeof(decltype(cxx14::begin(*(T *)0)))
# define CXX14_TEST_RANGE_END_SIZE(T)   sizeof(decltype(cxx14::end(*(T *)0)))
#else
# define CXX14_TEST_RANGE_BEGIN_SIZE(T) sizeof(cxx14::begin(*(T *)0))
# define CXX14_TEST_RANGE_END_SIZE(T)   sizeof(cxx14::end(*(T *)0))
#endif

struct probe_yes
{
  char pad[2];
};
struct probe_no
{
  char pad;
};

template <typename T>
probe_yes has_cxx14_begin(char (*)[CXX14_TEST_RANGE_BEGIN_SIZE(T)]);
template <typename T>
probe_no has_cxx14_begin(...);

template <typename T>
probe_yes has_cxx14_end(char (*)[CXX14_TEST_RANGE_END_SIZE(T)]);
template <typename T>
probe_no has_cxx14_end(...);

// ---------------------------------------------------------------------------
// B6：消费方按归一类别 tag 分派（cpp-sort detail 的 normalize_iterator_tag +
// iterator_category_t 绕行的替代形态）。
// ---------------------------------------------------------------------------
struct derived_host_category : public ::std::random_access_iterator_tag
{
};
struct derived_cxx_category : public cxx14::random_access_iterator_tag
{
};

template <typename Tag>
struct tag_carrier_iterator
{
  typedef Tag iterator_category;
  typedef int value_type;
  typedef ::std::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef int& reference;

  int* p;

  tag_carrier_iterator() : p(0) {}
  explicit tag_carrier_iterator(int* q) : p(q) {}

  reference operator*() const { return *p; }
  tag_carrier_iterator& operator++()
  {
    ++p;
    return *this;
  }
  tag_carrier_iterator operator++(int)
  {
    tag_carrier_iterator old(*this);
    ++p;
    return old;
  }
};

int category_rank(cxx14::random_access_iterator_tag) { return 4; }
int category_rank(cxx14::bidirectional_iterator_tag) { return 3; }
int category_rank(cxx14::forward_iterator_tag) { return 2; }
int category_rank(cxx14::input_iterator_tag) { return 1; }
int category_rank(cxx14::output_iterator_tag) { return 0; }

} // namespace hunt_ex_iterator

// ---------------------------------------------------------------------------
// B9：成员-only range 的 8 个 range access 入口按成员语义可用。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-EX-B9
TEST(IteratorRegression, HuntExB9MemberOnlyRangeAccess)
{
  using namespace hunt_ex_iterator;

  member_only_range values;
  int* first = cxx14::begin(values);
  int* last = cxx14::end(values);
  EXPECT_TRUE(first == values.begin());
  EXPECT_TRUE(last == values.end());
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(first, last)));
  EXPECT_EQ(1, *first);
  *first = 10;
  EXPECT_EQ(10, values.data[0]);

  member_only_const_range writeable;
  int* writable_first = cxx14::begin(writeable);
  *writable_first = 40;
  EXPECT_EQ(40, writeable.data[0]);

  const member_only_const_range& read_only = writeable;
  const int* const_first = cxx14::begin(read_only);
  const int* const_last = cxx14::end(read_only);
  EXPECT_TRUE(const_first == writeable.data);
  EXPECT_TRUE(const_last == writeable.data + 3);
  EXPECT_EQ(40, *const_first);

  const int* cfirst = cxx14::cbegin(writeable);
  const int* clast = cxx14::cend(writeable);
  EXPECT_TRUE(cfirst == writeable.data);
  EXPECT_TRUE(clast == writeable.data + 3);

  // 成员返回自定义迭代器（非指针）：返回类型由成员调用推导。
  member_only_custom_range custom;
  member_only_custom_iterator custom_first = cxx14::begin(custom);
  member_only_custom_iterator custom_last = cxx14::end(custom);
  EXPECT_EQ(7, *custom_first);
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(custom_first, custom_last)));
  EXPECT_EQ(8, *cxx14::next(custom_first));

  // 反向成员-only range。
  member_only_reverse_range reversed;
  cxx14::reverse_iterator<int*> rfirst = cxx14::rbegin(reversed);
  cxx14::reverse_iterator<int*> rlast = cxx14::rend(reversed);
  EXPECT_EQ(3, *rfirst);
  EXPECT_TRUE(rlast.base() == reversed.data);
  const member_only_reverse_range& const_reversed = reversed;
  cxx14::reverse_iterator<const int*> crfirst = cxx14::crbegin(const_reversed);
  cxx14::reverse_iterator<const int*> crlast = cxx14::crend(const_reversed);
  EXPECT_EQ(3, *crfirst);
  EXPECT_TRUE(crlast.base() == const_reversed.data);

  // 既有精确形态不回退：数组 / 宿主 std 容器 / 本库容器。
  int native[3] = {1, 2, 3};
  EXPECT_TRUE(cxx14::begin(native) == native);
  EXPECT_EQ(3, cxx14::end(native) - cxx14::begin(native));
  std::vector<int> host(2);
  EXPECT_TRUE(cxx14::begin(host) == host.begin());
  EXPECT_TRUE(cxx14::end(host) == host.end());
  cxx14::vector<int> own(2);
  EXPECT_TRUE(cxx14::begin(own) == own.begin());
  EXPECT_TRUE(cxx14::end(own) == own.end());
}

// ---------------------------------------------------------------------------
// B9：非 range 的 begin/end 仍是 SFINAE 失败（不是硬错误）——修复不应引入
// 「所有类型都匹配」的泛化重载。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-EX-B9
TEST(IteratorRegression, HuntExB9NonRangeStaysSfinaeFriendly)
{
  using namespace hunt_ex_iterator;

  // probe_yes = char[2]（size 2），probe_no = char（size 1）。
  EXPECT_EQ(2, (int)sizeof(has_cxx14_begin<member_only_range>(0)));
  EXPECT_EQ(2, (int)sizeof(has_cxx14_end<member_only_range>(0)));
  EXPECT_EQ(1, (int)sizeof(has_cxx14_begin<not_a_range>(0)));
  EXPECT_EQ(1, (int)sizeof(has_cxx14_end<not_a_range>(0)));
  // 数组走数组重载（SFINAE 探针仍可观察）。
  EXPECT_EQ(2, (int)sizeof(has_cxx14_begin<int[3]>(0)));
}

// ---------------------------------------------------------------------------
// B6：消费方公开归一入口可用，替代手写 normalize_iterator_tag 绕行。
// ---------------------------------------------------------------------------
// REGRESSION: HUNT-EX-B6
TEST(IteratorRegression, HuntExB6ConsumerNormalizedTagDispatch)
{
  using namespace hunt_ex_iterator;

  // 宿主 std 迭代器：iterator_category_t<It>::type 归一为 cxx14 tag。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::iterator_category_t< ::std::vector<int>::iterator>::type,
               cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::iterator_category_t< ::std::list<int>::iterator>::type,
               cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::iterator_category_t< ::std::istream_iterator<int> >::type,
               cxx14::input_iterator_tag>::value));

  // tag 层入口：exact 宿主 tag → cxx14 tag；派生宿主 tag → 最派生类别。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<
                 ::std::random_access_iterator_tag>::type,
               cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<derived_host_category>::type,
               cxx14::random_access_iterator_tag>::value));

  // 消费方按归一 tag 分派（修复前需各自手写 normalize_iterator_tag）。
  std::vector<int> host_vector(3);
  std::list<int> host_list;
  host_list.push_back(1);
  EXPECT_EQ(4, category_rank(
                 cxx14::normalize_iterator_category(host_vector.begin())));
  EXPECT_EQ(3, category_rank(
                 cxx14::normalize_iterator_category(host_list.begin())));
  EXPECT_EQ(4, category_rank(cxx14::normalize_iterator_category(
                 tag_carrier_iterator<derived_host_category>())));
  EXPECT_EQ(4, category_rank(cxx14::normalize_iterator_category(
                 tag_carrier_iterator<derived_cxx_category>())));

  // 归一结果与 distance/advance 入口一致，且与宿主 std::distance 数值一致。
  EXPECT_EQ(3, static_cast<int>(
                cxx14::distance(host_vector.begin(), host_vector.end())));
  EXPECT_EQ(3, static_cast<int>(
                ::std::distance(host_vector.begin(), host_vector.end())));

  // 本库迭代器（cxx14 tag）不被误归一：保持 cxx14 tag（同 #38 边界不受影响）。
  typedef cxx14::iterator_category_t<cxx14::vector<int>::iterator>::type
    own_category;
  EXPECT_TRUE((cxx14::is_same<own_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<own_category,
                               ::std::random_access_iterator_tag>::value));
  cxx14::vector<int> own(2);
  EXPECT_EQ(4, category_rank(
                 cxx14::normalize_iterator_category(own.begin())));
}
