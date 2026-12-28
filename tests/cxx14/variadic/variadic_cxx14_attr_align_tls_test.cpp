// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/variadic/variadic.hpp>

#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
}

struct over_aligned_32 {
  alignas(32) int value;
  over_aligned_32() : value(0) {}
  explicit over_aligned_32(int value_) : value(value_) {}
};

struct over_aligned_64 {
  alignas(64) int value;
  over_aligned_64() : value(0) {}
  explicit over_aligned_64(int value_) : value(value_) {}
};

struct long_double_target {
  long double value;
  explicit long_double_target(long double value_) : value(value_) {}
};

struct eight_target {
  int a;
  long b;
  double c;
  char d;
  short e;
  long f;
  float g;
  int h;
  eight_target(int a_, long b_, double c_, char d_, short e_, long f_, float g_,
               int h_)
      : a(a_), b(b_), c(c_), d(d_), e(e_), f(f_), g(g_), h(h_) {}
};

struct tls_target {
  int value;
  long tag;
  tls_target(int value_, long tag_) : value(value_), tag(tag_) {
    ++tls_constructed_count();
  }
  ~tls_target() { ++tls_destroyed_count(); }
  static int &tls_constructed_count() {
    thread_local int count = 0;
    return count;
  }
  static int &tls_destroyed_count() {
    thread_local int count = 0;
    return count;
  }
};

typedef ::cxx14::typelist<int> tl1;
typedef CXX14_TYPELIST_2(int, long) tl2;
typedef CXX14_TYPELIST_3(int, long, char) tl3;
typedef CXX14_TYPELIST_8(int, long, double, char, short, long, float, int) tl8;
typedef CXX14_TYPELIST(int, long, char) unified_tl3;
typedef ::cxx14::typelist<long double, ::cxx14::null_type> ld_tl;
typedef ::cxx14::typelist<double, ::cxx14::null_type> d_tl;

inline bool is_aligned_to(const void *pointer, ::std::size_t alignment) {
  return reinterpret_cast<::std::uintptr_t>(pointer) % alignment == 0;
}

inline unsigned char *tls_storage() {
  alignas(tls_target) thread_local unsigned char storage[sizeof(tls_target)];
  return storage;
}

typedef ::cxx14::push_front<tl2, char>::type pf_t;
typedef ::cxx14::push_back<tl2, char>::type pb_t;
typedef ::cxx14::concat<tl1, tl1>::type cat_t;
typedef ::cxx14::variadic::construct<
    tls_target, ::cxx14::typelist<int, ::cxx14::typelist<long, ::cxx14::null_type> > >
    construct_tls_t;

TEST(VariadicCxx14AttrAlignTls,
     InPlaceRespectsTargetAlignmentIncludingOverAlignedCarriers) {
  alignas(over_aligned_32) unsigned char buffer32[sizeof(over_aligned_32)];
  over_aligned_32 *placed32 =
      ::cxx14::variadic::construct<over_aligned_32, tl1>::in_place(buffer32, 7);
  EXPECT_EQ(static_cast<const void *>(buffer32),
            static_cast<const void *>(placed32));
EXPECT_EQ(7, placed32->value);
  placed32->~over_aligned_32();

  alignas(over_aligned_64) unsigned char buffer64[sizeof(over_aligned_64)];
  over_aligned_64 *placed64 =
      ::cxx14::variadic::construct<over_aligned_64, ::cxx14::null_type>::in_place(
          buffer64);
  EXPECT_EQ(static_cast<const void *>(buffer64),
            static_cast<const void *>(placed64));
EXPECT_EQ(0, placed64->value);
  placed64->~over_aligned_64();

  alignas(32) unsigned char storage_32[sizeof(over_aligned_32)];
  over_aligned_32 *placed_storage =
      ::cxx14::variadic::construct<over_aligned_32, tl1>::in_place(storage_32, 19);
EXPECT_EQ(19, placed_storage->value);
  placed_storage->~over_aligned_32();

  alignas(eight_target) unsigned char buffer8[sizeof(eight_target)];
  eight_target *placed8 =
      ::cxx14::variadic::construct<eight_target, tl8>::in_place(
          buffer8, 1, 2L, 3.5, 'e', static_cast<short>(5), 6L, 7.5f, 8);
  EXPECT_EQ(static_cast<const void *>(buffer8),
            static_cast<const void *>(placed8));
EXPECT_EQ(1, placed8->a);
  EXPECT_EQ(2L, placed8->b);
  EXPECT_EQ(3.5, placed8->c);
  EXPECT_EQ('e', placed8->d);
  EXPECT_EQ(static_cast<short>(5), placed8->e);
  EXPECT_EQ(6L, placed8->f);
  EXPECT_EQ(7.5f, placed8->g);
  EXPECT_EQ(8, placed8->h);
  placed8->~eight_target();

  alignas(long_double_target) unsigned char buffer_ld[sizeof(long_double_target)];
  long_double_target *placed_ld =
      ::cxx14::variadic::construct<long_double_target, ld_tl>::in_place(
          buffer_ld, 2.5L);
EXPECT_EQ(2.5L, placed_ld->value);
  placed_ld->~long_double_target();
}

TEST(VariadicCxx14AttrAlignTls, ApplyUsesNaturalAlignmentForFundamentalTargets) {
  int *int_pointer = ::cxx14::variadic::construct<int, tl1>::apply(42);
EXPECT_EQ(42, *int_pointer);
  delete int_pointer;

  int source = 9;
  int *lvalue_pointer = ::cxx14::variadic::construct<int, tl1>::apply(source);
EXPECT_EQ(9, *lvalue_pointer);
  delete lvalue_pointer;

  double *double_pointer = ::cxx14::variadic::construct<double, d_tl>::apply(4.5);
EXPECT_EQ(4.5, *double_pointer);
  delete double_pointer;

  long_double_target *ld_pointer =
      ::cxx14::variadic::construct<long_double_target, ld_tl>::apply(2.5L);
EXPECT_EQ(2.5L, ld_pointer->value);
  delete ld_pointer;

  eight_target *eight_pointer =
      ::cxx14::variadic::construct<eight_target, tl8>::apply(
          1, 2L, 3.5, 'e', static_cast<short>(5), 6L, 7.5f, 8);
EXPECT_EQ(8, eight_pointer->h);
  delete eight_pointer;

}

TEST(VariadicCxx14AttrAlignTls,
     ThreadLocalStorageCarriesIndependentConstructedTargets) {
  unsigned char *main_storage = tls_storage();
const int base_constructed = tls_target::tls_constructed_count();
  const int base_destroyed = tls_target::tls_destroyed_count();

  tls_target *main_target = construct_tls_t::in_place(main_storage, 7, 11L);
  EXPECT_EQ(static_cast<const void *>(main_storage),
            static_cast<const void *>(main_target));
  EXPECT_EQ(7, main_target->value);
  EXPECT_EQ(11L, main_target->tag);
  EXPECT_EQ(base_constructed + 1, tls_target::tls_constructed_count());
  EXPECT_EQ(base_destroyed, tls_target::tls_destroyed_count());

  bool worker_ok = false;
  const unsigned char *main_address = main_storage;
  std::thread worker([main_address, &worker_ok]() {
    unsigned char *worker_storage = tls_storage();
    const bool aligned =
        is_aligned_to(worker_storage, alignof(tls_target));
    const bool distinct = static_cast<const void *>(worker_storage) !=
                          static_cast<const void *>(main_address);
    const bool fresh = (tls_target::tls_constructed_count() == 0) &&
                       (tls_target::tls_destroyed_count() == 0);
    tls_target *worker_target =
        construct_tls_t::in_place(worker_storage, 21, 31L);
    const bool constructed =
        (static_cast<const void *>(worker_target) ==
         static_cast<const void *>(worker_storage)) &&
        (worker_target->value == 21) && (worker_target->tag == 31L) &&
        (tls_target::tls_constructed_count() == 1) &&
        (tls_target::tls_destroyed_count() == 0);
    worker_target->value = 121;
    const bool mutated = (worker_target->value == 121);
    worker_target->~tls_target();
    const bool destroyed = (tls_target::tls_constructed_count() == 1) &&
                           (tls_target::tls_destroyed_count() == 1);
    worker_ok = aligned && distinct && fresh && constructed && mutated &&
                destroyed;
  });
  worker.join();
  EXPECT_TRUE(worker_ok);

  EXPECT_EQ(7, main_target->value);
  EXPECT_EQ(11L, main_target->tag);
  EXPECT_EQ(base_constructed + 1, tls_target::tls_constructed_count());
  EXPECT_EQ(base_destroyed, tls_target::tls_destroyed_count());
  main_target->~tls_target();
  EXPECT_EQ(base_destroyed + 1, tls_target::tls_destroyed_count());
}

TEST(VariadicCxx14AttrAlignTls,
     PublicSurfaceIsUsableWithoutStandardAttributeConsumption) {
EXPECT_EQ(8u, (::cxx14::index_of<tl8, void>::npos));
EXPECT_EQ(3u, (::cxx14::index_of<const tl3, char>::npos));

::cxx14::tag<over_aligned_32> *tag_pointer = 0;
  EXPECT_TRUE(tag_pointer == 0);

  int *zero = ::cxx14::variadic::construct<int, ::cxx14::null_type>::apply();
EXPECT_EQ(0, *zero);
  delete zero;
  alignas(int) unsigned char zero_storage[sizeof(int)];
  int *zero_placed =
      ::cxx14::variadic::construct<int, ::cxx14::null_type>::in_place(
          zero_storage);
EXPECT_EQ(0, *zero_placed);

  int *one = ::cxx14::variadic::construct<int, tl1>::apply(31);
EXPECT_EQ(31, *one);
  delete one;
  alignas(int) unsigned char one_storage[sizeof(int)];
  int *one_placed = ::cxx14::variadic::construct<int, tl1>::in_place(one_storage,
                                                                     17);
EXPECT_EQ(17, *one_placed);

  eight_target *eight = ::cxx14::variadic::construct<eight_target, tl8>::apply(
      1, 2L, 3.5, 'e', static_cast<short>(5), 6L, 7.5f, 8);
EXPECT_EQ(1, eight->a);
  EXPECT_EQ(8, eight->h);
  delete eight;
}

}
