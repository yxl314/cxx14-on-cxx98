// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>

namespace tuple_attr_test
{

namespace cxx14_std_mode_selfcheck
{
constexpr int tuple_mode_sum() { return 1 + 2 + 3; }
}

namespace cx = cxx14;

struct empty_type
{
};

struct final_empty_type final
{
};

inline bool operator==(const empty_type &, const empty_type &) { return true; }
inline bool operator<(const empty_type &, const empty_type &) { return false; }
inline bool operator==(const final_empty_type &, const final_empty_type &)
{
  return true;
}
inline bool operator<(const final_empty_type &, const final_empty_type &)
{
  return false;
}

struct over16
{
  alignas(16) int value;
};

struct over32
{
  alignas(32) int value;
};

struct over64
{
  alignas(64) int value;
};

inline bool operator==(const over16 &a, const over16 &b)
{
  return a.value == b.value;
}
inline bool operator<(const over16 &a, const over16 &b)
{
  return a.value < b.value;
}
inline bool operator==(const over32 &a, const over32 &b)
{
  return a.value == b.value;
}
inline bool operator<(const over32 &a, const over32 &b)
{
  return a.value < b.value;
}
inline bool operator==(const over64 &a, const over64 &b)
{
  return a.value == b.value;
}
inline bool operator<(const over64 &a, const over64 &b)
{
  return a.value < b.value;
}

bool is_aligned_to(const void *pointer, std::size_t alignment)
{
  return (reinterpret_cast<std::uintptr_t>(pointer) % alignment) == 0;
}

cx::tuple<int, long long> &tls_slot()
{
  static thread_local cx::tuple<int, long long> slot(0, 0);
  return slot;
}

struct tls_snapshot
{
  const void *address;
  int first;
  long long second;
};

TEST(TupleCxx14AttrAlignTls, StandardAttributeSurfaceIsClean)
{
  cx::tuple<int, double> value(1, 2.5);
  ASSERT_EQ(cx::get<0>(value), 1);
  ASSERT_EQ(cx::get<1>(value), 2.5);
  ASSERT_EQ(cx::get<int>(value), 1);
cx::tuple<int, double> copied(value);
  cx::tuple<int, double> moved(cx::move(copied));
  ASSERT_EQ(cx::get<0>(moved), 1);
  ASSERT_EQ(cx::get<1>(moved), 2.5);
  cx::tuple<int, double> assigned(0, 0.0);
  assigned = value;
  ASSERT_EQ(cx::get<0>(assigned), 1);

  int tied_int = 0;
  double tied_double = 0.0;
  cx::tie(tied_int, tied_double) = value;
  ASSERT_EQ(tied_int, 1);
  ASSERT_EQ(tied_double, 2.5);
  cx::tie(tied_int, cx::ignore) = cx::make_tuple(7, 8.5);
  ASSERT_EQ(tied_int, 7);
  cx::ignore = value;

  cx::tuple<long, int> first(cx::make_tuple(3L, 4));
  cx::tuple<char, double> second(cx::make_tuple('x', 6.5));
  cx::tuple<long, int, char, double> joined = cx::tuple_cat(first, second);
  ASSERT_EQ(cx::get<0>(joined), 3L);
  ASSERT_EQ(cx::get<1>(joined), 4);
  ASSERT_EQ(cx::get<2>(joined), 'x');
  ASSERT_EQ(cx::get<3>(joined), 6.5);

  cx::tuple<int &, double &> forwarded = cx::forward_as_tuple(tied_int, tied_double);
  cx::get<0>(forwarded) = 11;
  ASSERT_EQ(tied_int, 11);
  ASSERT_EQ(&cx::get<1>(forwarded), &tied_double);

  cx::tuple<int, double> lower(1, 2.5), upper(2, 2.5), same(1, 2.5);
  ASSERT_TRUE(lower == same);
  ASSERT_TRUE(lower != upper);
  ASSERT_TRUE(lower < upper);
  ASSERT_TRUE(lower <= upper);
  ASSERT_TRUE(upper > lower);
  ASSERT_TRUE(upper >= lower);
  lower.swap(upper);
  ASSERT_EQ(cx::get<0>(lower), 2);
  ASSERT_EQ(cx::get<0>(upper), 1);
  cx::swap(lower, upper);
  ASSERT_EQ(cx::get<0>(lower), 1);
  ASSERT_EQ(cx::get<0>(upper), 2);
}

TEST(TupleCxx14AttrAlignTls, OverAlignedTupleLayoutAndPlacement)
{
  cx::tuple<over16, int> on_stack16(over16{16}, 1);
  cx::tuple<over32, int> on_stack32(over32{32}, 2);
  cx::tuple<over64, char> on_stack64(over64{64}, 'z');
  ASSERT_TRUE(is_aligned_to(&on_stack16, 16));
  ASSERT_TRUE(is_aligned_to(&on_stack32, 32));
  ASSERT_TRUE(is_aligned_to(&on_stack64, 64));
  ASSERT_EQ(cx::get<0>(on_stack32).value, 32);
  ASSERT_EQ(cx::get<1>(on_stack32), 2);

  cx::tuple<over32, int> array32[3] = {cx::tuple<over32, int>(over32{1}, 10),
                                       cx::tuple<over32, int>(over32{2}, 20),
                                       cx::tuple<over32, int>(over32{3}, 30)};
  for (std::size_t i = 0; i < 3; ++i)
  {
    ASSERT_TRUE(is_aligned_to(&array32[i], 32));
    ASSERT_EQ(cx::get<0>(array32[i]).value, static_cast<int>(i + 1));
  }

  alignas(32) unsigned char storage32[sizeof(cx::tuple<over32, int>)];
  cx::tuple<over32, int> *placed32 =
      ::new (static_cast<void *>(storage32)) cx::tuple<over32, int>(over32{7}, 9);
  ASSERT_TRUE(is_aligned_to(placed32, 32));
  ASSERT_EQ(cx::get<0>(*placed32).value, 7);
  ASSERT_EQ(cx::get<1>(*placed32), 9);
  placed32->~tuple();

  alignas(64) unsigned char storage64[sizeof(cx::tuple<over64, char>)];
  cx::tuple<over64, char> *placed64 =
      ::new (static_cast<void *>(storage64)) cx::tuple<over64, char>(over64{8}, 'q');
  ASSERT_TRUE(is_aligned_to(placed64, 64));
  ASSERT_EQ(cx::get<0>(*placed64).value, 8);
  placed64->~tuple();

  cx::tuple<int, double> *heap_natural = new cx::tuple<int, double>(5, 6.5);
ASSERT_EQ(cx::get<1>(*heap_natural), 6.5);
  delete heap_natural;

  cx::tuple<empty_type, int> *heap_ebo = new cx::tuple<empty_type, int>(empty_type(), 6);
ASSERT_EQ(cx::get<1>(*heap_ebo), 6);
  delete heap_ebo;

}

TEST(TupleCxx14AttrAlignTls, EboAndCvEmptyBoundary)
{
  empty_type empty;
  cx::tuple<empty_type, int> ebo(empty, 41);
  ASSERT_EQ(cx::get<1>(ebo), 41);
final_empty_type final_empty;
  cx::tuple<final_empty_type, int> final_slot(final_empty, 42);
  ASSERT_EQ(cx::get<1>(final_slot), 42);
const empty_type const_empty = empty_type();
  cx::tuple<const empty_type, int> const_slot(const_empty, 43);
  ASSERT_EQ(cx::get<1>(const_slot), 43);
  ASSERT_EQ(cx::get<0>(const_slot), const_empty);
cx::tuple<empty_type, empty_type> two_empties(empty, empty);
  ASSERT_NE(&cx::get<0>(two_empties), &cx::get<1>(two_empties));
}

TEST(TupleCxx14AttrAlignTls, TlsPerThreadTupleIndependence)
{
  cx::get<0>(tls_slot()) = 1;
  cx::get<1>(tls_slot()) = 10;
  const void *main_address = static_cast<const void *>(&tls_slot());
tls_snapshot snapshots[2] = {
      {static_cast<const void *>(0), 0, 0},
      {static_cast<const void *>(0), 0, 0}};

  std::atomic<int> ready(0);
  auto worker = [&snapshots, &ready](int idx, int first_value, int second_value) {
    cx::get<0>(tls_slot()) = first_value;
    cx::get<1>(tls_slot()) = second_value;
    snapshots[idx].address = static_cast<const void *>(&tls_slot());
    snapshots[idx].first = cx::get<0>(tls_slot());
    snapshots[idx].second = cx::get<1>(tls_slot());
    ready.fetch_add(1);
    while (ready.load() != 2)
    {
      std::this_thread::yield();
    }
  };
  std::thread first(worker, 0, 2, 20);
  std::thread second(worker, 1, 3, 30);
  first.join();
  second.join();

  ASSERT_EQ(snapshots[0].first, 2);
  ASSERT_EQ(snapshots[0].second, 20);
  ASSERT_EQ(snapshots[1].first, 3);
  ASSERT_EQ(snapshots[1].second, 30);
  ASSERT_NE(snapshots[0].address, snapshots[1].address);
  ASSERT_NE(snapshots[0].address, main_address);
  ASSERT_NE(snapshots[1].address, main_address);
ASSERT_EQ(cx::get<0>(tls_slot()), 1);
  ASSERT_EQ(cx::get<1>(tls_slot()), 10);
}

TEST(TupleCxx14AttrAlignTls, StdOracleParityForOverAlignedAndEbo)
{
  cx::tuple<over32, int> c(over32{5}, 6);
  std::tuple<over32, int> s(over32{5}, 6);
ASSERT_EQ(cx::get<0>(c).value, std::get<0>(s).value);
  ASSERT_EQ(cx::get<1>(c), std::get<1>(s));
  ASSERT_TRUE(cx::get<0>(c) == std::get<0>(s));
  ASSERT_TRUE(cx::get<1>(c) < 7);

  cx::tuple<empty_type, int> c_ebo(empty_type(), 8);
  std::tuple<empty_type, int> s_ebo(empty_type(), 8);
ASSERT_EQ(cx::get<1>(c_ebo), std::get<1>(s_ebo));

  cx::tuple<over64, long> c_made = cx::make_tuple(over64{9}, 10L);
  std::tuple<over64, long> s_made = std::make_tuple(over64{9}, 10L);
ASSERT_EQ(cx::get<0>(c_made).value, std::get<0>(s_made).value);
  ASSERT_EQ(cx::get<1>(c_made), std::get<1>(s_made));
over32 tied_value{11};
  cx::tie(tied_value, cx::ignore) = cx::make_tuple(over32{12}, 0);
  ASSERT_EQ(tied_value.value, 12);
  ASSERT_EQ(&cx::get<0>(cx::tie(tied_value, cx::ignore)), &tied_value);

  cx::tuple<over32, char> c_cat =
      cx::tuple_cat(cx::make_tuple(over32{13}), cx::make_tuple('k'));
ASSERT_EQ(cx::get<0>(c_cat).value, 13);
  ASSERT_EQ(cx::get<1>(c_cat), 'k');
}

}
