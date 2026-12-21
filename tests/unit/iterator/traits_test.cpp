// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator 单元测试：迭代器类别标签 + iterator_traits（契约驱动，从
// docs/test-contract/iterator.md 的 A/B 契约行出发）。
//
// 契约行：#1 #2 #3 #4（标签层次）、#6（iterator_traits 通用转发）、
//         #7（指针偏特化）、#8（const 指针偏特化）、#36（宿主 std 迭代器转发）、
//         #37（适配器迭代器五件套）、#38（反向互操作 B 类边界）。
// 只使用公开接口：<cxx14/iterator/iterator.hpp>、<cxx14/type_traits/type_traits.hpp>、
// <cxx14/move/move.hpp> 与宿主 C++98 标准库容器/流（公开契约明确要求宿主互操作）。
// 无平台/编译器分支：类型断言全部经 cxx14::is_same/is_base_of，不硬编码平台期望。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <deque>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <vector>

#include "unit/iterator/support_iterator_fixtures.hpp"

namespace
{

// 标签层次的可观察转换：forward/bidirectional/random 必须能隐式转成 input。
int tag_depth(cxx14::input_iterator_tag) { return 1; }
int tag_depth(cxx14::forward_iterator_tag) { return 2; }
int tag_depth(cxx14::bidirectional_iterator_tag) { return 3; }
int tag_depth(cxx14::random_access_iterator_tag) { return 4; }

// output 与 input 是两套独立标签：output 实参只能命中 output 重载。
int output_only(cxx14::output_iterator_tag) { return 10; }

// 隐式向上转换的独立观察点：实参 forward 只能绑定到 input 形参。
int to_input(cxx14::input_iterator_tag) { return 1; }
int to_output(cxx14::output_iterator_tag) { return 2; }

// 宿主类型仅用于输入数据与类型转发观察；断言只出现以下别名与 cxx14 类型。
typedef ::std::random_access_iterator_tag host_random_access_category;
typedef ::std::bidirectional_iterator_tag host_bidirectional_category;
typedef ::std::forward_iterator_tag host_forward_category;
typedef ::std::input_iterator_tag host_input_category;
typedef ::std::output_iterator_tag host_output_category;
typedef ::std::char_traits<char> host_char_traits;
typedef ::std::vector<int>::iterator host_vector_iterator;
typedef ::std::list<int>::iterator host_list_iterator;
typedef ::std::deque<int>::iterator host_deque_iterator;
typedef ::std::istream_iterator<int> host_istream_iterator;

} // namespace

// CONTRACT: iterator:1
// CONTRACT: iterator:2
// CONTRACT: iterator:3
// CONTRACT: iterator:4
TEST(IteratorTraits, TagHierarchyAndOutputIndependence)
{
  // 精确指针：每个类别 tag 命中自己的重载。
  EXPECT_EQ(1, tag_depth(cxx14::input_iterator_tag()));
  EXPECT_EQ(2, tag_depth(cxx14::forward_iterator_tag()));
  EXPECT_EQ(3, tag_depth(cxx14::bidirectional_iterator_tag()));
  EXPECT_EQ(4, tag_depth(cxx14::random_access_iterator_tag()));

  // 派生关系（#2/#3/#4 逐级派生；#1 input 是层次根）。
  EXPECT_TRUE((cxx14::is_base_of<cxx14::input_iterator_tag,
                                  cxx14::forward_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::forward_iterator_tag,
                                  cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::bidirectional_iterator_tag,
                                  cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::input_iterator_tag,
                                  cxx14::random_access_iterator_tag>::value));

  // 派生方向唯一：反向不成立。
  EXPECT_FALSE((cxx14::is_base_of<cxx14::forward_iterator_tag,
                                   cxx14::input_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_base_of<cxx14::bidirectional_iterator_tag,
                                   cxx14::forward_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_base_of<cxx14::random_access_iterator_tag,
                                   cxx14::bidirectional_iterator_tag>::value));

  // #1 output 独立：与 input 层次互不为基类。
  EXPECT_FALSE((cxx14::is_base_of<cxx14::output_iterator_tag,
                                   cxx14::input_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_base_of<cxx14::input_iterator_tag,
                                   cxx14::output_iterator_tag>::value));
  EXPECT_EQ(10, output_only(cxx14::output_iterator_tag()));

  // 派生 → 基类转换可观察：forward 实参绑定 input 形参。
  EXPECT_EQ(1, to_input(cxx14::forward_iterator_tag()));
  EXPECT_EQ(1, to_input(cxx14::bidirectional_iterator_tag()));
  EXPECT_EQ(1, to_input(cxx14::random_access_iterator_tag()));
  EXPECT_EQ(2, to_output(cxx14::output_iterator_tag()));
}

// CONTRACT: iterator:6
TEST(IteratorTraits, CustomIteratorForwarding)
{
  typedef cxx14::iterator_traits<iterator_test_support::input_counting_iterator>
    traits_type;

  // 通用版本原样转发五件套（不重写、不丢失 cv）。
  EXPECT_TRUE((cxx14::is_same<traits_type::iterator_category,
                              cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::reference, const int&>::value));

  // 同一个转发结构对另一套五件套也必须逐项保持。
  typedef cxx14::iterator_traits<iterator_test_support::random_counting_iterator>
    random_traits;
  EXPECT_TRUE((cxx14::is_same<random_traits::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<random_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<random_traits::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<random_traits::reference, const int&>::value));
}

// CONTRACT: iterator:7
TEST(IteratorTraits, PointerSpecialization)
{
  typedef cxx14::iterator_traits<int*> traits_type;

  EXPECT_TRUE((cxx14::is_same<traits_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::reference, int&>::value));
}

// CONTRACT: iterator:8
TEST(IteratorTraits, ConstPointerSpecialization)
{
  typedef cxx14::iterator_traits<const int*> traits_type;

  // const 指针偏特化：value_type 去 const，pointer/reference 保留 const。
  EXPECT_TRUE((cxx14::is_same<traits_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<traits_type::reference, const int&>::value));

  // 非 const 指针与 const 指针是两份不同的映射（不是同一个偏特化）。
  EXPECT_FALSE((cxx14::is_same<cxx14::iterator_traits<int*>::pointer,
                               cxx14::iterator_traits<const int*>::pointer>::value));
}

// CONTRACT: iterator:36
TEST(IteratorTraits, HostStdIteratorForwarding)
{
  // 宿主 std tag 原样转发（不归一化到 cxx14 tag），五件套逐项保持。
  typedef cxx14::iterator_traits< host_vector_iterator> vector_traits;
  EXPECT_TRUE((cxx14::is_same<vector_traits::iterator_category,
                              host_random_access_category>::value));
  EXPECT_TRUE((cxx14::is_same<vector_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<vector_traits::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<vector_traits::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<vector_traits::reference, int&>::value));

  typedef cxx14::iterator_traits< host_list_iterator> list_traits;
  EXPECT_TRUE((cxx14::is_same<list_traits::iterator_category,
                              host_bidirectional_category>::value));
  EXPECT_TRUE((cxx14::is_same<list_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<list_traits::reference, int&>::value));

  typedef cxx14::iterator_traits< host_istream_iterator > stream_traits;
  EXPECT_TRUE((cxx14::is_same<stream_traits::iterator_category,
                              host_input_category>::value));
  EXPECT_TRUE((cxx14::is_same<stream_traits::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<stream_traits::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<stream_traits::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<stream_traits::reference, const int&>::value));

  // 自定义 std tag 迭代器同样按宿主五件套转发。
  typedef cxx14::iterator_traits<
    iterator_test_support::host_forward_counting_iterator> custom_traits;
  EXPECT_TRUE((cxx14::is_same<custom_traits::iterator_category,
                              host_forward_category>::value));
  EXPECT_TRUE((cxx14::is_same<custom_traits::value_type, int>::value));
}

// CONTRACT: iterator:37
TEST(IteratorTraits, AdapterIteratorTraits)
{
  typedef cxx14::reverse_iterator<int*> reverse_type;
  EXPECT_TRUE((cxx14::is_same<reverse_type::iterator_type, int*>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<reverse_type::reference, int&>::value));

  typedef cxx14::move_iterator<iterator_test_support::movable*> move_type;
  EXPECT_TRUE((cxx14::is_same<move_type::iterator_type,
                              iterator_test_support::movable*>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<move_type::value_type,
                              iterator_test_support::movable>::value));
  // DR 680：pointer 是底层迭代器本身。
  EXPECT_TRUE((cxx14::is_same<move_type::pointer,
                              iterator_test_support::movable*>::value));
  // B 类载体：类类型的 reference 是 tag<T>（C++14 的 T&& 的 C++98 载体）。
  EXPECT_TRUE((cxx14::is_same<move_type::reference,
                              cxx14::tag<iterator_test_support::movable> >::value));

  // 插入迭代器：输出迭代器五件套 = void，category = output。
  typedef cxx14::back_insert_iterator<iterator_test_support::tag_sequence> back_type;
  EXPECT_TRUE((cxx14::is_same<back_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::difference_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::pointer, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::reference, void>::value));
  EXPECT_TRUE((cxx14::is_same<back_type::container_type,
                              iterator_test_support::tag_sequence>::value));

  typedef cxx14::front_insert_iterator<iterator_test_support::tag_sequence>
    front_type;
  EXPECT_TRUE((cxx14::is_same<front_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<front_type::value_type, void>::value));

  typedef cxx14::insert_iterator<iterator_test_support::tag_sequence> insert_type;
  EXPECT_TRUE((cxx14::is_same<insert_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<insert_type::reference, void>::value));

  // 流迭代器：pointer/reference 形态按标准定义。
  typedef cxx14::istream_iterator<int> istream_type;
  EXPECT_TRUE((cxx14::is_same<istream_type::iterator_category,
                              cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::difference_type,
                              cxx14::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::pointer, const int*>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::reference, const int&>::value));
  EXPECT_TRUE((cxx14::is_same<istream_type::char_type, char>::value));

  typedef cxx14::ostream_iterator<int> ostream_type;
  EXPECT_TRUE((cxx14::is_same<ostream_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<ostream_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<ostream_type::pointer, void>::value));

  typedef cxx14::istreambuf_iterator<char> ibuf_type;
  EXPECT_TRUE((cxx14::is_same<ibuf_type::iterator_category,
                              cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<ibuf_type::value_type, char>::value));
  EXPECT_TRUE((cxx14::is_same<ibuf_type::difference_type,
                              host_char_traits::off_type>::value));
  EXPECT_TRUE((cxx14::is_same<ibuf_type::pointer, char*>::value));
  // LWG 445 口径：reference 是 _CharT 而不是 _CharT&。
  EXPECT_TRUE((cxx14::is_same<ibuf_type::reference, char>::value));

  typedef cxx14::ostreambuf_iterator<char> obuf_type;
  EXPECT_TRUE((cxx14::is_same<obuf_type::iterator_category,
                              cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<obuf_type::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<obuf_type::difference_type, void>::value));
}

// CONTRACT: iterator:38
TEST(IteratorTraits, StdFacilitiesOverCxx14Adapters)
{
  // B 类边界（文档化）：cxx14 适配器的 iterator_category 是 cxx14 tag，不是宿主
  // std tag；见 docs/test-contract/iterator.md §6.1。宿主 std::distance/advance
  // 按 std tag 分派会拒绝 cxx14 迭代器（C++98 无法让同一 typedef 同时是两套标签），
  // 因此正测口径是 cxx14::iterator_traits 可读五件套 + cxx14 设施可用。
  typedef cxx14::reverse_iterator<int*> reverse_type;
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<reverse_type>::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<cxx14::iterator_traits<reverse_type>::iterator_category,
                               host_random_access_category>::value));

  typedef cxx14::move_iterator<int*> move_type;
  EXPECT_TRUE((cxx14::is_same<cxx14::iterator_traits<move_type>::iterator_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<cxx14::iterator_traits<move_type>::iterator_category,
                               host_random_access_category>::value));

  int values[3] = {10, 20, 30};
  // cxx14 自身设施对 cxx14 适配器可用（宿主 std 设施的另一半是不可移植的负向面）。
  EXPECT_EQ(3, cxx14::distance(cxx14::reverse_iterator<int*>(values + 3),
                               cxx14::reverse_iterator<int*>(values)));
  EXPECT_EQ(3, cxx14::distance(cxx14::move_iterator<int*>(values),
                               cxx14::move_iterator<int*>(values + 3)));
}

// ---------------------------------------------------------------------------
// B6（HUNT-EX-B6）：公开迭代器类别归一入口。
//
// 缺陷形态（修复前）：iterator_traits 对宿主迭代器原样转发宿主
// 宿主 std 的 *_iterator_tag；库内 algorithm / distance / advance 入口由内部
// __host_iterator_tag 归一，但**消费方自身**按 tag 分派时没有公开入口，只能
// 各自手写 normalize_iterator_tag + iterator_category_t 绕行（cpp-sort
// detail/iterator_traits.h 即此形态）。
// 修复后公开 normalize_iterator_tag<Tag> / iterator_category_t<Iter> /
// normalize_iterator_category(iter)，与 distance/advance、algorithm 入口同一口径。
// ---------------------------------------------------------------------------
namespace
{

// 派生宿主 tag（宿主合法写法；range-v3 contiguous_iterator_tag 同族）。
struct derived_host_category : public host_random_access_category
{
};

// 派生本库 tag：归一入口必须原样保留（不吞/不改写）。
struct derived_cxx_category : public cxx14::random_access_iterator_tag
{
};

// 类别由模板参数给出的随机访问迭代器（完整表达式，可进 distance/advance）。
template <typename Tag>
struct tag_carrier_iterator
{
  typedef Tag iterator_category;
  typedef int value_type;
  typedef cxx14::ptrdiff_t difference_type;
  typedef int* pointer;
  typedef int& reference;

  int* p;

  tag_carrier_iterator() : p(0) {}
  explicit tag_carrier_iterator(int* q) : p(q) {}

  reference operator*() const { return *p; }
  pointer operator->() const { return p; }
  reference operator[](difference_type n) const { return p[n]; }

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
  tag_carrier_iterator& operator--()
  {
    --p;
    return *this;
  }
  tag_carrier_iterator operator--(int)
  {
    tag_carrier_iterator old(*this);
    --p;
    return old;
  }
  tag_carrier_iterator& operator+=(difference_type n)
  {
    p += n;
    return *this;
  }
  tag_carrier_iterator& operator-=(difference_type n)
  {
    p -= n;
    return *this;
  }
  tag_carrier_iterator operator+(difference_type n) const
  {
    return tag_carrier_iterator(p + n);
  }
  tag_carrier_iterator operator-(difference_type n) const
  {
    return tag_carrier_iterator(p - n);
  }
  difference_type operator-(const tag_carrier_iterator& rhs) const
  {
    return p - rhs.p;
  }
  bool operator==(const tag_carrier_iterator& rhs) const { return p == rhs.p; }
  bool operator!=(const tag_carrier_iterator& rhs) const { return p != rhs.p; }
  bool operator<(const tag_carrier_iterator& rhs) const { return p < rhs.p; }
};

} // namespace

// CONTRACT: iterator:39
TEST(IteratorTraits, PublicNormalizeIteratorTag)
{
  // exact 宿主 std tag → 对应 cxx14 tag（5 个类别；与库内分派同一映射）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag< host_input_category>::type,
               cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag< host_output_category>::type,
               cxx14::output_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag< host_forward_category>::type,
               cxx14::forward_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<
                 host_bidirectional_category>::type,
               cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<
                 host_random_access_category>::type,
               cxx14::random_access_iterator_tag>::value));

  // 派生自宿主 std tag 的用户 tag → 最派生类别归一（HUNT-R2-B-01 同一口径）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<derived_host_category>::type,
               cxx14::random_access_iterator_tag>::value));

  // 本库 tag 原样保留（exact 与派生两形态；不削弱既有行为）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<
                 cxx14::random_access_iterator_tag>::type,
               cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::normalize_iterator_tag<derived_cxx_category>::type,
               derived_cxx_category>::value));

  // 非类 tag（畸形）原样保留（不对非类实例化 is_base_of 语义）。
  EXPECT_TRUE((cxx14::is_same<cxx14::normalize_iterator_tag<int>::type,
                              int>::value));
}

// CONTRACT: iterator:40
TEST(IteratorTraits, PublicIteratorCategoryEntryPoints)
{
  // iterator_category_t<迭代器>::type：宿主 std 迭代器 → cxx14 tag。
  typedef cxx14::iterator_category_t< host_vector_iterator>::type
    vector_category;
  typedef cxx14::iterator_category_t< host_list_iterator>::type
    list_category;
  typedef cxx14::iterator_category_t< host_deque_iterator>::type
    deque_category;
  typedef cxx14::iterator_category_t< host_istream_iterator >::type
    stream_category;
  typedef cxx14::iterator_category_t<int*>::type pointer_category;
  typedef cxx14::iterator_category_t<tag_carrier_iterator<
    derived_host_category> >::type derived_host_iterator_category;

  EXPECT_TRUE((cxx14::is_same<vector_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<list_category,
                              cxx14::bidirectional_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<deque_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<stream_category,
                              cxx14::input_iterator_tag>::value));
  EXPECT_TRUE((cxx14::is_same<pointer_category,
                              cxx14::random_access_iterator_tag>::value));
  // 派生 tag 的迭代器（HUNT-R2-B-01 形态）同样按类别归一。
  EXPECT_TRUE((cxx14::is_same<derived_host_iterator_category,
                              cxx14::random_access_iterator_tag>::value));

  // 本库容器迭代器已是 cxx14 tag：归一后保持 cxx14 tag（不回退成宿主 tag）。
  typedef cxx14::iterator_category_t<cxx14::vector<int>::iterator>::type
    own_vector_category;
  EXPECT_TRUE((cxx14::is_same<own_vector_category,
                              cxx14::random_access_iterator_tag>::value));
  EXPECT_FALSE((cxx14::is_same<own_vector_category,
                               host_random_access_category>::value));

  // 派生自本库 tag 的用户 tag：原样保留。
  typedef cxx14::iterator_category_t<tag_carrier_iterator<
    derived_cxx_category> >::type derived_cxx_iterator_category;
  EXPECT_TRUE((cxx14::is_same<derived_cxx_iterator_category,
                              derived_cxx_category>::value));

  // 值入口 normalize_iterator_category(it)：与 cxx14 tag 分派同一口径
  // （tag_depth 是 cxx14 层次的重载观察点，能证明返回的确实是 cxx14 tag）。
  std::vector<int> host_vector(3);
  std::list<int> host_list;
  host_list.push_back(1);
  std::deque<int> host_deque(2);
  EXPECT_EQ(4, tag_depth(cxx14::normalize_iterator_category(host_vector.begin())));
  EXPECT_EQ(3, tag_depth(cxx14::normalize_iterator_category(host_list.begin())));
  EXPECT_EQ(4, tag_depth(cxx14::normalize_iterator_category(host_deque.begin())));
  EXPECT_EQ(1, tag_depth(cxx14::normalize_iterator_category(
                      host_istream_iterator())));

  // 与 distance/advance 入口一致：同一宿主迭代器在两者下都按随机访问/双向
  // 语义工作（distance 只做 O(1) - 或逐次 ++，归一结果已由上段证明）。
  EXPECT_EQ(3, static_cast<int>(
                cxx14::distance(host_vector.begin(), host_vector.end())));
  EXPECT_EQ(1, static_cast<int>(
                cxx14::distance(host_list.begin(), host_list.end())));
}
