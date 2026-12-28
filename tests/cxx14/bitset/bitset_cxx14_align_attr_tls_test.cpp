// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <gtest/gtest.h>

#include <atomic>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
}

typedef ::cxx14::bitset<8> bitset8;
typedef ::cxx14::bitset<16> bitset16;
typedef ::cxx14::bitset<64> bitset64;
typedef ::cxx14::bitset<65> bitset65;
typedef ::cxx14::bitset<100> bitset100;

constexpr ::std::size_t kBitsPerWord = sizeof(unsigned long) * 8u;

constexpr ::std::size_t bitset_words(::std::size_t n) {
  return (n + kBitsPerWord - 1u) / kBitsPerWord;
}

static_assert(alignof(::cxx14::bitset<0>) == 1,
              "bitset<0> 空类对齐 1（GCC 6.4 _Base_bitset<0> 无成员）");
static_assert(sizeof(::cxx14::bitset<0>) == 1,
              "bitset<0> 空类大小 1（GCC 6.4 _Base_bitset<0> 无成员）");

static_assert(alignof(::cxx14::bitset<1>) == alignof(unsigned long),
              "bitset<1> 对齐 == unsigned long 对齐");
static_assert(alignof(::cxx14::bitset<33>) == alignof(unsigned long),
              "bitset<33> 对齐 == unsigned long 对齐");
static_assert(alignof(bitset64) == alignof(unsigned long),
              "bitset<64> 对齐 == unsigned long 对齐");
static_assert(alignof(bitset65) == alignof(unsigned long),
              "bitset<65> 对齐 == unsigned long 对齐");
static_assert(alignof(bitset100) == alignof(unsigned long),
              "bitset<100> 对齐 == unsigned long 对齐");
static_assert(alignof(::cxx14::bitset<128>) == alignof(unsigned long),
              "bitset<128> 对齐 == unsigned long 对齐");

static_assert(sizeof(::cxx14::bitset<1>) ==
                  bitset_words(1) * sizeof(unsigned long),
              "bitset<1> 大小 == 1 字");
static_assert(sizeof(::cxx14::bitset<32>) ==
                  bitset_words(32) * sizeof(unsigned long),
              "bitset<32> 大小 == 1 字（32 位字宽时恰满字）");
static_assert(sizeof(::cxx14::bitset<33>) ==
                  bitset_words(33) * sizeof(unsigned long),
              "bitset<33> 大小 == ceil(33/字宽) 字（LP64 1 字 / ILP32 2 字）");
static_assert(sizeof(bitset64) ==
                  bitset_words(64) * sizeof(unsigned long),
              "bitset<64> 大小 == ceil(64/字宽) 字");
static_assert(sizeof(bitset65) ==
                  bitset_words(65) * sizeof(unsigned long),
              "bitset<65> 大小 == ceil(65/字宽) 字");
static_assert(sizeof(bitset100) ==
                  bitset_words(100) * sizeof(unsigned long),
              "bitset<100> 大小 == ceil(100/字宽) 字");
static_assert(sizeof(::cxx14::bitset<128>) ==
                  bitset_words(128) * sizeof(unsigned long),
              "bitset<128> 大小 == ceil(128/字宽) 字");

static_assert(alignof(const bitset64) == alignof(bitset64),
              "const 不改变对齐");
static_assert(alignof(volatile ::cxx14::bitset<33>) ==
                  alignof(::cxx14::bitset<33>),
              "volatile 不改变对齐");
static_assert(alignof(bitset64[4]) == alignof(bitset64),
              "数组对齐 == 元素对齐");
static_assert(::std::alignment_of<bitset64>::value == alignof(bitset64),
              "std::alignment_of 与 alignof 一致");

static_assert(alignof(bitset64) <= alignof(::std::max_align_t),
              "bitset<64> 非 over-aligned（<= max_align_t）");
static_assert(alignof(bitset65) <= alignof(::std::max_align_t),
              "bitset<65> 非 over-aligned（<= max_align_t）");

static_assert(::std::is_standard_layout<::cxx14::bitset<0> >::value,
              "bitset<0> 标准布局");
static_assert(::std::is_standard_layout<bitset64>::value,
              "bitset<64> 标准布局");
static_assert(::std::is_standard_layout<bitset65>::value,
              "bitset<65> 标准布局");

static_assert(alignof(::cxx14::bitset<64>::reference) ==
                  alignof(unsigned long *),
              "reference 对齐 == 指针对齐");
static_assert(sizeof(::cxx14::bitset<64>::reference) ==
                  sizeof(unsigned long *) + sizeof(::std::size_t),
              "reference 大小 == 指针 + size_t（GCC 6.4 成员布局）");
static_assert(alignof(::cxx14::bitset<0>::reference) ==
                  alignof(unsigned long *),
              "bitset<0>::reference 对齐 == 指针对齐");
static_assert(sizeof(::cxx14::bitset<0>::reference) ==
                  sizeof(unsigned long *) + sizeof(::std::size_t),
              "bitset<0>::reference 大小 == 指针 + size_t");
static_assert(alignof(bitset65::reference) == alignof(unsigned long *),
              "bitset<65>::reference 对齐 == 指针对齐");

static_assert(alignof(::cxx14::hash<bitset64>) == 1,
              "hash<bitset<64>> 空类对齐 1");
static_assert(sizeof(::cxx14::hash<bitset64>) == 1,
              "hash<bitset<64>> 空类大小 1");
static_assert(alignof(::cxx14::hash<::cxx14::bitset<0> >) == 1,
              "hash<bitset<0>> 空类对齐 1");
static_assert(sizeof(::cxx14::hash<::cxx14::bitset<0> >) == 1,
              "hash<bitset<0>> 空类大小 1");

struct aligned_holder32 {
  alignas(32) bitset64 value;
  char pad;
};

struct aligned_holder64 {
  alignas(64) bitset65 value[3];
};

static_assert(alignof(aligned_holder32) == 32, "alignas(32) 容器对齐 32");
static_assert(alignof(aligned_holder64) == 64, "alignas(64) 容器对齐 64");
static_assert(sizeof(aligned_holder64) >= 3 * sizeof(bitset65),
              "alignas(64) 容器容纳 3 个 bitset<65>");
static_assert(sizeof(aligned_holder64) % 64 == 0,
              "alignas(64) 容器大小按 64 对齐补齐");
static_assert(alignof(::std::aligned_storage<sizeof(bitset64),
                                             alignof(bitset64)>::type) >=
                  alignof(bitset64),
              "aligned_storage<sizeof,alignof> 至少与 bitset 同对齐");

alignas(64) bitset65 g_aligned_static_bitset;
alignas(32) aligned_holder32 g_aligned_static_holder;

[[noreturn]] inline void user_noreturn_thrower() {
  throw ::std::runtime_error("bitset attribute sentinel");
}

}

[[deprecated("user-side attribute must remain usable after bitset include")]]
int user_deprecated_declaration();

namespace {

inline bitset65 &thread_local_bitset() {
  thread_local bitset65 value;
  return value;
}

inline bitset8 &thread_local_initialized_bitset(unsigned value) {
  thread_local bitset8 instance(value);
  return instance;
}

inline int &thread_local_counter() {
  thread_local int value = 0;
  return value;
}

inline bool is_aligned_to(const void *pointer, ::std::size_t alignment) {
  return reinterpret_cast<::std::uintptr_t>(pointer) % alignment == 0;
}

}

TEST(BitsetCxx14AlignAttrTls, LayoutAndAlignmentMatchGcc64Baseline) {
  EXPECT_EQ(alignof(unsigned long), alignof(bitset64));
  EXPECT_EQ(alignof(unsigned long), alignof(bitset65));
  EXPECT_EQ(alignof(unsigned long), alignof(bitset100));
  EXPECT_EQ(std::size_t(1), alignof(::cxx14::bitset<0>));
  EXPECT_EQ(std::size_t(1), sizeof(::cxx14::bitset<0>));
  EXPECT_EQ(sizeof(unsigned long), sizeof(::cxx14::bitset<1>));
  EXPECT_EQ(bitset_words(33) * sizeof(unsigned long), sizeof(::cxx14::bitset<33>));
  EXPECT_EQ(bitset_words(64) * sizeof(unsigned long), sizeof(bitset64));
  EXPECT_EQ(bitset_words(65) * sizeof(unsigned long), sizeof(bitset65));
  EXPECT_EQ(bitset_words(100) * sizeof(unsigned long), sizeof(bitset100));
  EXPECT_EQ(bitset_words(128) * sizeof(unsigned long), sizeof(::cxx14::bitset<128>));

  EXPECT_LE(alignof(bitset64), alignof(::std::max_align_t));
  bitset65 value(0x0123456789ABCDEFULL);
  value.set(64);
  EXPECT_TRUE(value.test(0));
  EXPECT_TRUE(value.test(64));
  EXPECT_EQ(std::size_t(65), value.size());
}

TEST(BitsetCxx14AlignAttrTls, ReferenceAndHashLayoutFollowGcc64Baseline) {
  EXPECT_EQ(alignof(unsigned long *), alignof(bitset64::reference));
  EXPECT_EQ(sizeof(unsigned long *) + sizeof(::std::size_t),
            sizeof(bitset64::reference));
  EXPECT_EQ(alignof(unsigned long *), alignof(bitset65::reference));
  EXPECT_EQ(alignof(unsigned long *), alignof(::cxx14::bitset<0>::reference));

  EXPECT_EQ(std::size_t(1), alignof(::cxx14::hash<bitset64>));
  EXPECT_EQ(std::size_t(1), sizeof(::cxx14::hash<bitset64>));
  EXPECT_EQ(std::size_t(1), alignof(::cxx14::hash<::cxx14::bitset<0> >));
  EXPECT_EQ(std::size_t(1), sizeof(::cxx14::hash<::cxx14::bitset<0> >));

  ::cxx14::hash<bitset8> hasher;
  bitset8 a(0x5Au);
  bitset8 b(0x5Au);
  EXPECT_EQ(hasher(a), hasher(b));
  EXPECT_EQ(hasher(bitset8(0x5Au)), hasher(a));
  ::cxx14::hash<::cxx14::bitset<0> > empty_hasher;
  EXPECT_EQ(std::size_t(0), empty_hasher(::cxx14::bitset<0>()));
}

TEST(BitsetCxx14AlignAttrTls, AlignasAlignedStorageAndOperatorNewKeepAlignment) {
  alignas(32) bitset64 stack_bitset32;
  alignas(64) bitset65 stack_bitset64;
  stack_bitset32.set(7);
  stack_bitset64.set(64);
  EXPECT_TRUE(is_aligned_to(&stack_bitset32, 32));
  EXPECT_TRUE(is_aligned_to(&stack_bitset64, 64));
  EXPECT_EQ(std::size_t(1), stack_bitset32.count());
  EXPECT_EQ(std::size_t(1), stack_bitset64.count());

  g_aligned_static_bitset.set(1);
  g_aligned_static_holder.value.set(2);
  EXPECT_TRUE(is_aligned_to(&g_aligned_static_bitset, 64));
  EXPECT_TRUE(is_aligned_to(&g_aligned_static_holder, 32));
  EXPECT_EQ(std::size_t(1), g_aligned_static_bitset.count());
  EXPECT_EQ(std::size_t(1), g_aligned_static_holder.value.count());

  aligned_holder64 holder;
  holder.value[1].set(64);
  EXPECT_TRUE(is_aligned_to(&holder, 64));
  EXPECT_TRUE(is_aligned_to(&holder.value[0], alignof(bitset65)));
  EXPECT_TRUE(is_aligned_to(&holder.value[1], alignof(bitset65)));
  EXPECT_TRUE(is_aligned_to(&holder.value[2], alignof(bitset65)));
  EXPECT_EQ(std::size_t(1), holder.value[1].count());

  ::std::aligned_storage<sizeof(bitset64), alignof(bitset64)>::type natural_storage;
  EXPECT_TRUE(is_aligned_to(&natural_storage, alignof(bitset64)));
  bitset64 *placed =
      new (&natural_storage) bitset64(0xF0F0F0F0F0F0F0F0ULL);
  EXPECT_EQ(std::size_t(32), placed->count());
  EXPECT_TRUE(placed->test(63));
  EXPECT_TRUE(placed->test(4));
  EXPECT_FALSE(placed->test(0));
  placed->~bitset64();

  alignas(64) unsigned char over_aligned_storage[sizeof(bitset64)];
  EXPECT_TRUE(is_aligned_to(&over_aligned_storage, 64));
  bitset64 *placed64 = new (&over_aligned_storage) bitset64(0x00000000000000FFULL);
  EXPECT_EQ(std::size_t(8), placed64->count());
  EXPECT_TRUE(placed64->test(7));
  EXPECT_FALSE(placed64->test(8));
  placed64->~bitset64();

  void *raw = ::operator new(sizeof(bitset64));
  EXPECT_TRUE(is_aligned_to(raw, alignof(bitset64)));
  ::operator delete(raw);

  bitset64 *heap = new bitset64(0x123456789ABCDEF0ULL);
  EXPECT_TRUE(is_aligned_to(heap, alignof(bitset64)));
  EXPECT_EQ(std::size_t(32), heap->count());
  delete heap;

  bitset65 *heap65 = new bitset65(0xFFFFFFFFFFFFFFFFULL);
  EXPECT_TRUE(is_aligned_to(heap65, alignof(bitset65)));
  EXPECT_EQ(std::size_t(64), heap65->count());
  delete heap65;
}

TEST(BitsetCxx14AlignAttrTls,
     PublicSurfaceIsFullyUsableWithoutStandardAttributeConsumption) {
  EXPECT_THROW(user_noreturn_thrower(), ::std::runtime_error);

  bitset8 zero;
  EXPECT_TRUE(zero.none());
  EXPECT_EQ(std::size_t(8), zero.size());
  EXPECT_EQ(std::size_t(0), zero.count());
  bitset8 v(0xABu);
  EXPECT_EQ(std::string("10101011"), v.to_string());
  EXPECT_EQ(std::string("#_#_#_##"), v.to_string('_', '#'));
  bitset8 from_string(std::string("10101011"));
  EXPECT_EQ(v, from_string);
  bitset8 from_cstr("10101011");
  EXPECT_EQ(v, from_cstr);
  bitset65 wide(0x0123456789ABCDEFULL);
  wide.set(64);
  EXPECT_EQ(std::size_t(65), wide.size());

  bitset16 r;
  r[0] = true;
  r[3] = 1;
  r.set(15);
  EXPECT_TRUE(r.test(0));
  EXPECT_TRUE(static_cast<bool>(r[3]));
  EXPECT_FALSE(static_cast<bool>(r[1]));
  r.flip(3);
  EXPECT_FALSE(r.test(3));
  r.set();
  EXPECT_TRUE(r.all());
  EXPECT_TRUE(r.any());
  EXPECT_FALSE(r.none());
  r.flip();
  EXPECT_TRUE(r.none());
  r.set();
  EXPECT_EQ(std::size_t(16), r.count());
  const bitset16 &cr = r;
  EXPECT_TRUE(static_cast<bool>(cr[0]));
  EXPECT_EQ(std::size_t(16), cr.count());

  bitset8 x(0xF0u);
  bitset8 y(0x3Cu);
  EXPECT_EQ(bitset8(0x30u), x & y);
  EXPECT_EQ(bitset8(0xFCu), x | y);
  EXPECT_EQ(bitset8(0xCCu), x ^ y);
  EXPECT_EQ(bitset8(0x0Fu), ~x);
  EXPECT_EQ(bitset8(0xE0u), x << 1);
  EXPECT_EQ(bitset8(0x78u), x >> 1);
  EXPECT_TRUE(x != y);
  EXPECT_FALSE(x == y);
  bitset8 compound(0xF0u);
  compound &= y;
  EXPECT_EQ(bitset8(0x30u), compound);
  compound |= x;
  EXPECT_EQ(bitset8(0xF0u), compound);
  compound ^= y;
  EXPECT_EQ(bitset8(0xCCu), compound);
  compound = x;
  compound <<= 1;
  EXPECT_EQ(bitset8(0xE0u), compound);
  compound >>= 2;
  EXPECT_EQ(bitset8(0x38u), compound);

  bitset64 small(0x12345678ULL);
  EXPECT_EQ(0x12345678UL, small.to_ulong());
  bitset64 big(0x0123456789ABCDEFULL);
  EXPECT_EQ(0x0123456789ABCDEFULL, big.to_ullong());
  bitset65 full;
  full.set();
  EXPECT_THROW(full.to_ulong(), ::std::overflow_error);
  EXPECT_THROW(full.to_ullong(), ::std::overflow_error);

  bitset65 finder;
  finder.set(3);
  finder.set(64);
  EXPECT_EQ(std::size_t(3), finder._Find_first());
  EXPECT_EQ(std::size_t(64), finder._Find_next(3));
  EXPECT_EQ(std::size_t(65), finder._Find_next(64));

  ::std::ostringstream out;
  out << v;
  EXPECT_EQ(std::string("10101011"), out.str());
  ::std::istringstream in("10101011");
  bitset8 parsed;
  in >> parsed;
  EXPECT_EQ(v, parsed);

  ::cxx14::hash<bitset8> hasher;
  EXPECT_EQ(hasher(v), hasher(from_string));

  EXPECT_THROW(v.test(8), ::std::out_of_range);
  EXPECT_THROW(v.set(8), ::std::out_of_range);
  EXPECT_THROW(v.reset(8), ::std::out_of_range);
  EXPECT_THROW(v.flip(8), ::std::out_of_range);
  EXPECT_THROW(bitset8(std::string("102")), ::std::invalid_argument);
  EXPECT_THROW(bitset8(static_cast<const char *>(0)), ::std::logic_error);

  ::cxx14::bitset<0> empty;
  EXPECT_EQ(std::size_t(0), empty.size());
  EXPECT_EQ(std::size_t(0), empty.count());
  EXPECT_TRUE(empty.none());
  EXPECT_TRUE(empty.all());
  EXPECT_FALSE(empty.any());
  EXPECT_EQ(std::string(), empty.to_string());
  EXPECT_EQ(std::size_t(0), empty._Find_first());
  EXPECT_THROW(empty.test(0), ::std::out_of_range);

}

TEST(BitsetCxx14AlignAttrTls, ThreadLocalBitsetInstancesArePerThreadAndIsolated) {
  bitset65 &main_tls = thread_local_bitset();
  EXPECT_TRUE(main_tls.none());
  main_tls.set(5);

  bitset8 &main_init = thread_local_initialized_bitset(0xABu);
  EXPECT_EQ(std::size_t(5), main_init.count());
  EXPECT_TRUE(main_init.test(0));
  EXPECT_TRUE(main_init.test(1));
  EXPECT_FALSE(main_init.test(2));
  EXPECT_TRUE(main_init.test(7));
  bitset8 &main_init_again = thread_local_initialized_bitset(0x00u);
  EXPECT_EQ(std::size_t(5), main_init_again.count());
  EXPECT_TRUE(main_init_again.test(7));

  thread_local_counter() = 7;

  bool worker_a_ok = false;
  bool worker_b_ok = false;
  std::uintptr_t worker_a_addr = 0;
  std::uintptr_t worker_b_addr = 0;
  std::atomic<int> ready(0);

  ::std::thread worker_a([&]() {
    bitset65 &tls = thread_local_bitset();
    worker_a_addr = reinterpret_cast<::std::uintptr_t>(&tls);
    bool saw_zero = tls.none();
    int counter_before = thread_local_counter();
    bitset8 &init = thread_local_initialized_bitset(0x0Fu);
    bool init_ok = (init.count() == 4) && init.test(0) && init.test(1) &&
                   init.test(2) && init.test(3) && !init.test(4);
    bitset8 &init_again = thread_local_initialized_bitset(0xABu);
    init_ok = init_ok && (init_again.count() == 4) && !init_again.test(7);
    tls.set(1);
    thread_local_counter() = 11;
    worker_a_ok = saw_zero && (counter_before == 0) && init_ok &&
                  is_aligned_to(&tls, alignof(bitset65));
    ready.fetch_add(1);
    while (ready.load() != 2)
    {
      std::this_thread::yield();
    }
  });
  ::std::thread worker_b([&]() {
    bitset65 &tls = thread_local_bitset();
    worker_b_addr = reinterpret_cast<::std::uintptr_t>(&tls);
    bool saw_zero = tls.none();
    int counter_before = thread_local_counter();
    bitset8 &init = thread_local_initialized_bitset(0xABu);
    bool init_ok = (init.count() == 5) && init.test(0) && init.test(7);
    tls.set(2);
    thread_local_counter() = 22;
    worker_b_ok = saw_zero && (counter_before == 0) && init_ok &&
                  is_aligned_to(&tls, alignof(bitset65));
    ready.fetch_add(1);
    while (ready.load() != 2)
    {
      std::this_thread::yield();
    }
  });
  worker_a.join();
  worker_b.join();

  EXPECT_TRUE(worker_a_ok);
  EXPECT_TRUE(worker_b_ok);
  EXPECT_NE(reinterpret_cast<::std::uintptr_t>(&main_tls), worker_a_addr);
  EXPECT_NE(reinterpret_cast<::std::uintptr_t>(&main_tls), worker_b_addr);
  EXPECT_NE(worker_a_addr, worker_b_addr);

  EXPECT_TRUE(main_tls.test(5));
  EXPECT_FALSE(main_tls.test(1));
  EXPECT_FALSE(main_tls.test(2));
  EXPECT_EQ(std::size_t(1), main_tls.count());
  EXPECT_EQ(7, thread_local_counter());
  EXPECT_EQ(std::size_t(5), thread_local_initialized_bitset(0x00u).count());
  EXPECT_TRUE(thread_local_initialized_bitset(0x00u).test(7));
}
