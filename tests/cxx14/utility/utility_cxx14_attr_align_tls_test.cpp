// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/utility/utility.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <type_traits>
#include <utility>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
}

struct over_aligned_32 {
  alignas(32) int value;
};

struct over_aligned_64 {
  alignas(64) int value;
};

struct empty_element_a {};
struct empty_element_b {};

typedef ::cxx14::pair<int, int> pair_ii;
typedef ::cxx14::pair<double, int> pair_di;
typedef ::cxx14::pair<over_aligned_32, int> pair_oa32;
typedef ::cxx14::pair<int, over_aligned_64> pair_oa64;
typedef ::cxx14::pair<empty_element_a, empty_element_b> pair_empty;

static_assert(alignof(pair_ii) == alignof(int),
              "pair<int,int> 对齐 == int 对齐");
static_assert(alignof(pair_ii) == alignof(::std::pair<int, int>),
              "pair<int,int> 自然对齐 == 宿主 std::pair 对齐");
static_assert(alignof(pair_di) == alignof(double),
              "pair<double,int> 对齐 == double 对齐");
static_assert(alignof(pair_di) == alignof(::std::pair<double, int>),
              "pair<double,int> 自然对齐 == 宿主 std::pair 对齐");
static_assert(alignof(pair_oa32) == 32,
              "pair<alignas(32) 元素,int> 对齐 32（元素对齐由 pair 自然携带）");
static_assert(alignof(pair_oa64) == 64,
              "pair<int,alignas(64) 元素> 对齐 64");
static_assert(alignof(pair_empty) == 1,
              "空元素 pair 对齐 1（无过对齐包装）");
static_assert(alignof(::std::pair<empty_element_a, empty_element_b>) == 1,
              "宿主空元素 std::pair 对齐 1（对拍）");
static_assert(::std::is_standard_layout<pair_ii>::value,
              "pair<int,int> 标准布局");
static_assert(::std::is_standard_layout<pair_oa32>::value,
              "pair<over-aligned,int> 标准布局");
static_assert(alignof(::cxx14::piecewise_construct_t) == 1,
              "piecewise_construct_t 空载体对齐 1");
static_assert(alignof(::cxx14::make_integer_sequence<int, 3>::type) == 1,
              "make_integer_sequence<int,3> 空载体对齐 1");
static_assert(alignof(::cxx14::make_index_sequence<3>::type) == 1,
              "make_index_sequence<3> 空载体对齐 1");
static_assert(sizeof(pair_oa32) >= 32,
              "含 alignas(32) 元素的 pair 至少容纳一个对齐单位");
static_assert(sizeof(pair_oa64) >= 64,
              "含 alignas(64) 元素的 pair 至少容纳一个对齐单位");

inline ::std::uintptr_t address_value(const void *pointer) {
  return reinterpret_cast< ::std::uintptr_t>(pointer);
}

inline bool is_aligned_to(const void *pointer, ::std::size_t alignment) {
  return address_value(pointer) % alignment == 0;
}

inline ::cxx14::pair<int, long> &thread_local_pair() {
  thread_local ::cxx14::pair<int, long> value(3, 4L);
  return value;
}

inline int &thread_local_counter() {
  thread_local int value = 0;
  return value;
}

}

TEST(UtilityCxx14AttrAlignTls,
     PairNaturalAlignmentMatchesElementAndHostLayout) {
  EXPECT_EQ(alignof(pair_ii), alignof(::std::pair<int, int>));
  EXPECT_EQ(sizeof(pair_ii), sizeof(::std::pair<int, int>));
  EXPECT_EQ(static_cast< ::std::size_t>(0), offsetof(pair_ii, first));
  EXPECT_EQ(sizeof(int), offsetof(pair_ii, second));
  EXPECT_EQ(alignof(pair_oa32), alignof(::std::pair<over_aligned_32, int>));

  over_aligned_32 first_value = {7};
  pair_oa32 stack_pair(first_value, 9);
  EXPECT_TRUE(is_aligned_to(&stack_pair, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(stack_pair), 32));
  EXPECT_EQ(7, ::cxx14::get<0>(stack_pair).value);
  EXPECT_EQ(9, ::cxx14::get<1>(stack_pair));

  pair_empty empty_pair =
      ::cxx14::make_pair(empty_element_a(), empty_element_b());
  EXPECT_EQ(alignof(pair_empty),
            alignof(::std::pair<empty_element_a, empty_element_b>));
  EXPECT_TRUE(is_aligned_to(&empty_pair, alignof(pair_empty)));

  ::cxx14::piecewise_construct_t tag;
  (void)tag;
  EXPECT_EQ(1u, alignof(::cxx14::piecewise_construct_t));
  EXPECT_NE(static_cast<const void *>(0),
            static_cast<const void *>(&::cxx14::piecewise_construct));
  EXPECT_EQ(0u, address_value(&::cxx14::piecewise_construct) %
                    alignof(::cxx14::piecewise_construct_t));

  EXPECT_EQ(1u, alignof(::cxx14::make_integer_sequence<int, 3>::type));
  EXPECT_EQ(1u, alignof(::cxx14::make_index_sequence<3>::type));
}

TEST(UtilityCxx14AttrAlignTls,
     AlignedStorageAlignasAndOperatorNewRespectAlignment) {
  alignas(32) unsigned char buffer32[sizeof(pair_oa32)];
  pair_oa32 *placed32 = new (buffer32) pair_oa32(over_aligned_32{11}, 13);
  EXPECT_TRUE(is_aligned_to(placed32, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(*placed32), 32));
  EXPECT_EQ(11, ::cxx14::get<0>(*placed32).value);
  EXPECT_EQ(13, ::cxx14::get<1>(*placed32));
  placed32->~pair_oa32();

  alignas(32) unsigned char storage_for_oa32[sizeof(pair_oa32)];
  pair_oa32 *stored = new (&storage_for_oa32) pair_oa32(over_aligned_32{17}, 19);
  EXPECT_TRUE(is_aligned_to(stored, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(*stored), 32));
  EXPECT_EQ(17, ::cxx14::get<0>(*stored).value);
  EXPECT_EQ(19, ::cxx14::get<1>(*stored));
  stored->~pair_oa32();

  pair_ii *heap_natural = new pair_ii(1, 2);
  EXPECT_TRUE(is_aligned_to(heap_natural, alignof(pair_ii)));
  EXPECT_EQ(1, heap_natural->first);
  EXPECT_EQ(2, heap_natural->second);
  delete heap_natural;

  pair_di *heap_double = new pair_di(3.5, 4);
  EXPECT_TRUE(is_aligned_to(heap_double, alignof(pair_di)));
  EXPECT_EQ(3.5, heap_double->first);
  EXPECT_EQ(4, heap_double->second);
  delete heap_double;

  alignas(pair_ii) unsigned char natural_buffer[sizeof(pair_ii)];
  pair_ii *natural_placed = new (natural_buffer) pair_ii(5, 6);
  EXPECT_TRUE(is_aligned_to(natural_placed, alignof(pair_ii)));
  EXPECT_EQ(5, natural_placed->first);
  EXPECT_EQ(6, natural_placed->second);
  natural_placed->~pair_ii();
}

TEST(UtilityCxx14AttrAlignTls,
     OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage) {
  pair_oa32 stack_pair(over_aligned_32{7}, 9);
  EXPECT_TRUE(is_aligned_to(&stack_pair, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(stack_pair), 32));
  EXPECT_EQ(7, ::cxx14::get<0>(stack_pair).value);
  EXPECT_EQ(9, ::cxx14::get<1>(stack_pair));

  static pair_oa32 static_pair(over_aligned_32{11}, 13);
  EXPECT_TRUE(is_aligned_to(&static_pair, 32));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<0>(static_pair), 32));
  EXPECT_EQ(11, ::cxx14::get<0>(static_pair).value);
  EXPECT_EQ(13, ::cxx14::get<1>(static_pair));

  alignas(64) unsigned char stack_buffer64[sizeof(pair_oa64)];
  pair_oa64 *stack_oa64 = new (stack_buffer64) pair_oa64(3, over_aligned_64{4});
  EXPECT_TRUE(is_aligned_to(stack_oa64, 64));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<1>(*stack_oa64), 64));
  EXPECT_EQ(3, ::cxx14::get<0>(*stack_oa64));
  EXPECT_EQ(4, ::cxx14::get<1>(*stack_oa64).value);
  stack_oa64->~pair_oa64();

  alignas(64) static unsigned char static_buffer64[sizeof(pair_oa64)];
  pair_oa64 *static_oa64 =
      new (static_buffer64) pair_oa64(5, over_aligned_64{6});
  EXPECT_TRUE(is_aligned_to(static_oa64, 64));
  EXPECT_TRUE(is_aligned_to(&::cxx14::get<1>(*static_oa64), 64));
  EXPECT_EQ(5, ::cxx14::get<0>(*static_oa64));
  EXPECT_EQ(6, ::cxx14::get<1>(*static_oa64).value);
  static_oa64->~pair_oa64();

}

TEST(UtilityCxx14AttrAlignTls,
     ThreadLocalStorageCarriesIndependentPairPerThread) {
  thread_local_counter() = 7;
  ::cxx14::pair<int, long> &main_pair = thread_local_pair();
  EXPECT_EQ(3, main_pair.first);
  EXPECT_EQ(4L, main_pair.second);
  const ::cxx14::pair<int, long> *main_address = &main_pair;
  const ::cxx14::piecewise_construct_t *main_tag =
      &::cxx14::piecewise_construct;

  bool worker_address_differs = false;
  int worker_counter_before = -1;
  int worker_counter_after = -1;
  int worker_first_before = -1;
  long worker_second_before = -1L;
  int worker_first_after = -1;
  long worker_second_after = -1L;
  bool worker_stable_tag = false;
  ::std::thread worker([&]() {
    worker_counter_before = thread_local_counter();
    thread_local_counter() = 5;
    worker_counter_after = thread_local_counter();
    ::cxx14::pair<int, long> &worker_pair = thread_local_pair();
    worker_address_differs = (&worker_pair != main_address);
    worker_first_before = worker_pair.first;
    worker_second_before = worker_pair.second;
    worker_pair.first = 11;
    worker_pair.second = 12L;
    worker_first_after = worker_pair.first;
    worker_second_after = worker_pair.second;
    worker_stable_tag = (&::cxx14::piecewise_construct == main_tag);
  });
  worker.join();

  EXPECT_EQ(7, thread_local_counter());
  EXPECT_EQ(3, main_pair.first);
  EXPECT_EQ(4L, main_pair.second);
  EXPECT_EQ(0, worker_counter_before);
  EXPECT_EQ(5, worker_counter_after);
  EXPECT_TRUE(worker_address_differs);
  EXPECT_EQ(3, worker_first_before);
  EXPECT_EQ(4L, worker_second_before);
  EXPECT_EQ(11, worker_first_after);
  EXPECT_EQ(12L, worker_second_after);
  EXPECT_TRUE(worker_stable_tag);
  EXPECT_TRUE(is_aligned_to(main_address, alignof(::cxx14::pair<int, long>)));
}

TEST(UtilityCxx14AttrAlignTls,
     PublicSurfaceIsUsableWithoutStandardAttributeConsumption) {
  ::cxx14::pair<int, long> first(1, 2L);
  ::cxx14::pair<int, long> second(3, 4L);
  ::cxx14::pair<int, long> copied(first);
  EXPECT_EQ(1, copied.first);
  EXPECT_EQ(2L, copied.second);

  EXPECT_TRUE(first == copied);
  EXPECT_TRUE(first != second);
  EXPECT_TRUE(first < second);
  EXPECT_TRUE(first <= second);
  EXPECT_TRUE(second > first);
  EXPECT_TRUE(second >= first);
  EXPECT_FALSE(first == second);

  ::cxx14::pair<int, long> moved(::cxx14::move(second));
  EXPECT_EQ(3, moved.first);
  EXPECT_EQ(4L, moved.second);
  EXPECT_EQ(1, ::cxx14::get<0>(first));
  EXPECT_EQ(2L, ::cxx14::get<1>(first));
  EXPECT_EQ(1, ::cxx14::get<int>(first));
  EXPECT_EQ(2L, ::cxx14::get<long>(first));
  EXPECT_EQ(3, ::cxx14::get<0>(moved));
  EXPECT_EQ(4L, ::cxx14::get<long>(moved));
  const ::cxx14::pair<int, long> &const_first = first;
  EXPECT_EQ(1, ::cxx14::get<0>(const_first));
  EXPECT_EQ(2L, ::cxx14::get<long>(const_first));

  ::cxx14::pair<int, long> made = ::cxx14::make_pair(5, 6L);
  EXPECT_EQ(5, made.first);
  EXPECT_EQ(6L, made.second);
  ::cxx14::swap(first, moved);
  EXPECT_EQ(3, first.first);
  EXPECT_EQ(4L, first.second);
  EXPECT_EQ(1, moved.first);
  EXPECT_EQ(2L, moved.second);
  first.swap(moved);
  EXPECT_EQ(1, first.first);
  EXPECT_EQ(2L, first.second);
  EXPECT_EQ(3, moved.first);
  EXPECT_EQ(4L, moved.second);

  ::cxx14::pair<int, int> exchange_target(1, 2);
  ::cxx14::pair<int, int> old_value =
      ::cxx14::exchange(exchange_target, ::cxx14::pair<int, int>(7, 8));
  EXPECT_EQ(1, old_value.first);
  EXPECT_EQ(2, old_value.second);
  EXPECT_EQ(7, exchange_target.first);
  EXPECT_EQ(8, exchange_target.second);

  typedef ::cxx14::make_integer_sequence<int, 3>::type int_sequence3;
  typedef ::cxx14::make_index_sequence<3>::type index_sequence3;
  typedef ::cxx14::index_sequence_for<
    ::cxx14::typelist<int, ::cxx14::typelist<long, ::cxx14::typelist<char> > > >::type
    for_sequence3;
  static_assert(::cxx14::tuple_size<int_sequence3>::value == 3u,
                "make_integer_sequence<int,3> 长度 3");
  static_assert(::cxx14::tuple_size<index_sequence3>::value == 3u,
                "make_index_sequence<3> 长度 3");
  static_assert(::cxx14::tuple_size<for_sequence3>::value == 3u,
                "index_sequence_for<typelist<3>> 长度 3");
  EXPECT_EQ(3u, ::cxx14::tuple_size<int_sequence3>::value);
  EXPECT_EQ(2, (::cxx14::seq_at<int_sequence3, 2>::value));
  EXPECT_EQ(2u, (::cxx14::seq_at<index_sequence3, 2>::value));
  EXPECT_EQ(2u, (::cxx14::seq_at<for_sequence3, 2>::value));

  ::cxx14::piecewise_construct_t piecewise_tag;
  (void)piecewise_tag;
  EXPECT_EQ(1u, alignof(::cxx14::piecewise_construct_t));
  EXPECT_NE(static_cast<const void *>(0),
            static_cast<const void *>(&::cxx14::piecewise_construct));
}
