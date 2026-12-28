// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/atomic/atomic.hpp>
#include <cxx14/cstddef.hpp>
#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <type_traits>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
}

typedef ::cxx14::atomic<bool> cxx14_bool_atomic;
typedef ::cxx14::atomic<int> cxx14_int_atomic;
typedef ::cxx14::atomic<long long> cxx14_llong_atomic;

static_assert(sizeof(cxx14_int_atomic) == sizeof(int),
              "atomic<int> 尺寸即 int 尺寸（GCC 6.4 ABI）");
static_assert(sizeof(cxx14_llong_atomic) == sizeof(long long),
              "atomic<long long> 尺寸即 long long 尺寸（GCC 6.4 ABI）");
static_assert(alignof(cxx14_llong_atomic) >= alignof(long long),
              "原子对齐不得弱于底座整型");
static_assert(alignof(cxx14_llong_atomic) >=
                  (sizeof(long long) > alignof(long long)
                       ? sizeof(long long)
                       : alignof(long long)),
              "B11：atomic<long long> 对齐不低于 GCC 6.4 _S_alignment = max(sizeof, alignof)（i386 为 8）");
static_assert(alignof(cxx14_llong_atomic) <= alignof(::cxx14::max_align_t),
              "B11：标准原子类型不得 over-aligned（须 <= max_align_t）");
static_assert(alignof(::cxx14::atomic<void *>) <= alignof(::cxx14::max_align_t),
              "B11：指针原子不得 over-aligned");
static_assert(alignof(::cxx14::atomic_flag) <= alignof(::cxx14::max_align_t),
              "B11：atomic_flag 不得 over-aligned");

bool same_size_and_align_llong()
{
  return sizeof(cxx14_llong_atomic) == sizeof(::std::atomic<long long>) &&
         alignof(cxx14_llong_atomic) == alignof(::std::atomic<long long>);
}

bool is_aligned_to(const void *pointer, ::std::size_t alignment)
{
  return (reinterpret_cast<::std::uintptr_t>(pointer) % alignment) == 0;
}

struct aligned_holder64 {
  alignas(64) cxx14_llong_atomic value;
  char tail;
};

static_assert(alignof(aligned_holder64) == 64,
              "alignas(64) 包装必须为 64 对齐");
static_assert(sizeof(aligned_holder64) % 64 == 0,
              "alignas(64) 包装尺寸必须为 64 的倍数");
static_assert(offsetof(aligned_holder64, value) % alignof(cxx14_llong_atomic) ==
                  0,
              "原子成员偏移必须满足原子对齐");
static_assert(offsetof(aligned_holder64, tail) % alignof(char) == 0,
              "char 成员偏移必须满足自然对齐");

struct atomic_member_holder {
  char prefix;
  cxx14_llong_atomic value;
  ::cxx14::atomic_flag flag;
};

static_assert(offsetof(atomic_member_holder, value) %
                      alignof(cxx14_llong_atomic) ==
                  0,
              "原子成员偏移必须满足原子自然对齐");
static_assert(offsetof(atomic_member_holder, flag) %
                      alignof(::cxx14::atomic_flag) ==
                  0,
              "flag 成员偏移必须满足 flag 自然对齐");

cxx14_llong_atomic &thread_local_atomic()
{
  static thread_local cxx14_llong_atomic value(5);
  return value;
}

int &thread_local_counter()
{
  static thread_local int value = 0;
  return value;
}

}

TEST(AtomicCxx14AttrAlignTls, NaturalSizeAndAlignmentMatchStd)
{
  EXPECT_TRUE((same_size_and_align_llong()));
  EXPECT_TRUE((std::is_same<cxx14_int_atomic,
                             ::cxx14::atomic_int>::value));
  EXPECT_EQ(sizeof(::std::atomic<bool>), sizeof(cxx14_bool_atomic));
  EXPECT_EQ(alignof(::std::atomic<bool>), alignof(cxx14_bool_atomic));
  EXPECT_EQ(sizeof(::std::atomic<char>), sizeof(::cxx14::atomic_char));
  EXPECT_EQ(alignof(::std::atomic<char>), alignof(::cxx14::atomic_char));
  EXPECT_EQ(sizeof(::std::atomic<signed char>),
            sizeof(::cxx14::atomic_schar));
  EXPECT_EQ(alignof(::std::atomic<signed char>),
            alignof(::cxx14::atomic_schar));
  EXPECT_EQ(sizeof(::std::atomic<unsigned char>),
            sizeof(::cxx14::atomic_uchar));
  EXPECT_EQ(alignof(::std::atomic<unsigned char>),
            alignof(::cxx14::atomic_uchar));
  EXPECT_EQ(sizeof(::std::atomic<short>), sizeof(::cxx14::atomic_short));
  EXPECT_EQ(alignof(::std::atomic<short>), alignof(::cxx14::atomic_short));
  EXPECT_EQ(sizeof(::std::atomic<unsigned short>),
            sizeof(::cxx14::atomic_ushort));
  EXPECT_EQ(alignof(::std::atomic<unsigned short>),
            alignof(::cxx14::atomic_ushort));
  EXPECT_EQ(sizeof(::std::atomic<int>), sizeof(cxx14_int_atomic));
  EXPECT_EQ(alignof(::std::atomic<int>), alignof(cxx14_int_atomic));
  EXPECT_EQ(sizeof(::std::atomic<unsigned int>),
            sizeof(::cxx14::atomic_uint));
  EXPECT_EQ(alignof(::std::atomic<unsigned int>),
            alignof(::cxx14::atomic_uint));
  EXPECT_EQ(sizeof(::std::atomic<long>), sizeof(::cxx14::atomic_long));
  EXPECT_EQ(alignof(::std::atomic<long>), alignof(::cxx14::atomic_long));
  EXPECT_EQ(sizeof(::std::atomic<unsigned long>),
            sizeof(::cxx14::atomic_ulong));
  EXPECT_EQ(alignof(::std::atomic<unsigned long>),
            alignof(::cxx14::atomic_ulong));
  EXPECT_EQ(sizeof(::std::atomic<long long>), sizeof(cxx14_llong_atomic));
  EXPECT_EQ(alignof(::std::atomic<long long>), alignof(cxx14_llong_atomic));
  EXPECT_EQ(sizeof(::std::atomic<unsigned long long>),
            sizeof(::cxx14::atomic_ullong));
  EXPECT_EQ(alignof(::std::atomic<unsigned long long>),
            alignof(::cxx14::atomic_ullong));
  EXPECT_EQ(sizeof(::std::atomic<wchar_t>), sizeof(::cxx14::atomic_wchar_t));
  EXPECT_EQ(alignof(::std::atomic<wchar_t>), alignof(::cxx14::atomic_wchar_t));
  EXPECT_EQ(sizeof(::std::atomic<int *>), sizeof(::cxx14::atomic<int *>));
  EXPECT_EQ(alignof(::std::atomic<int *>), alignof(::cxx14::atomic<int *>));
  EXPECT_EQ(sizeof(::std::atomic<long long *>),
            sizeof(::cxx14::atomic<long long *>));
  EXPECT_EQ(alignof(::std::atomic<long long *>),
            alignof(::cxx14::atomic<long long *>));
  EXPECT_EQ(sizeof(::std::atomic<void *>), sizeof(::cxx14::atomic<void *>));
  EXPECT_EQ(alignof(::std::atomic<void *>), alignof(::cxx14::atomic<void *>));
  EXPECT_EQ(sizeof(::std::atomic<::std::intptr_t>),
            sizeof(::cxx14::atomic_intptr_t));
  EXPECT_EQ(alignof(::std::atomic<::std::intptr_t>),
            alignof(::cxx14::atomic_intptr_t));
  EXPECT_EQ(sizeof(::std::atomic<::std::size_t>),
            sizeof(::cxx14::atomic_size_t));
  EXPECT_EQ(alignof(::std::atomic<::std::size_t>),
            alignof(::cxx14::atomic_size_t));
  EXPECT_EQ(std::size_t(1), sizeof(::cxx14::atomic_flag));
  EXPECT_EQ(std::size_t(1), alignof(::cxx14::atomic_flag));

  EXPECT_GE(alignof(cxx14_llong_atomic), alignof(long long));
  EXPECT_GE(alignof(::cxx14::atomic<int *>), alignof(int *));
  EXPECT_LE(alignof(cxx14_llong_atomic), alignof(::cxx14::max_align_t));
  EXPECT_LE(alignof(::cxx14::atomic<void *>),
            alignof(::cxx14::max_align_t));
  EXPECT_LE(alignof(::cxx14::atomic_flag), alignof(::cxx14::max_align_t));
}

TEST(AtomicCxx14AttrAlignTls,
     AtomicArraysMembersAndStaticStorageAreNaturallyAligned)
{
  cxx14_llong_atomic array[4];
  for (int i = 0; i < 4; ++i)
    array[i].store(i + 1);
  for (int i = 0; i < 4; ++i)
  {
    EXPECT_TRUE(is_aligned_to(&array[i], alignof(cxx14_llong_atomic)));
    EXPECT_TRUE(
        is_aligned_to(&array[i], alignof(::std::atomic<long long>)));
    EXPECT_EQ(i + 1, array[i].load());
  }

  atomic_member_holder holder;
  holder.prefix = 'p';
  holder.value.store(29);
  holder.flag.clear();
  EXPECT_TRUE(is_aligned_to(&holder.value, alignof(cxx14_llong_atomic)));
  EXPECT_TRUE(is_aligned_to(&holder.value,
                            alignof(::std::atomic<long long>)));
  EXPECT_TRUE(is_aligned_to(&holder.flag,
                            alignof(::cxx14::atomic_flag)));
  EXPECT_EQ(::std::size_t(0), offsetof(atomic_member_holder, value) %
                   alignof(cxx14_llong_atomic));
  EXPECT_EQ(::std::size_t(0), offsetof(atomic_member_holder, flag) %
                   alignof(::cxx14::atomic_flag));
  EXPECT_EQ(29, holder.value.load());
  EXPECT_EQ('p', holder.prefix);
  EXPECT_FALSE(holder.flag.test_and_set());
  EXPECT_TRUE(holder.flag.test_and_set());

  alignas(64) static cxx14_llong_atomic static_atomic(53);
  EXPECT_TRUE(is_aligned_to(&static_atomic, 64));
  EXPECT_TRUE(is_aligned_to(&static_atomic, alignof(cxx14_llong_atomic)));
  EXPECT_TRUE(is_aligned_to(&static_atomic,
                            alignof(::std::atomic<long long>)));
  EXPECT_EQ(53, static_atomic.load());
  static_atomic.store(59);
  EXPECT_EQ(59, static_atomic.load());
}

TEST(AtomicCxx14AttrAlignTls,
     AlignasBuffersAlignedStorageAndOperatorNewSatisfyAlignment)
{
  alignas(cxx14_int_atomic)
      unsigned char alignas_buffer[sizeof(cxx14_int_atomic)];
  EXPECT_TRUE(is_aligned_to(alignas_buffer, alignof(cxx14_int_atomic)));
  cxx14_int_atomic *alignas_object =
      new (alignas_buffer) cxx14_int_atomic(19);
  EXPECT_TRUE(is_aligned_to(alignas_object, alignof(cxx14_int_atomic)));
  EXPECT_TRUE(
      is_aligned_to(alignas_object, alignof(::std::atomic<int>)));
  EXPECT_EQ(19, alignas_object->load());
  alignas_object->store(23);
  EXPECT_EQ(23, alignas_object->load());
  alignas_object->~atomic();

  static ::std::aligned_storage<sizeof(cxx14_llong_atomic),
                                alignof(cxx14_llong_atomic)>::type storage;
  cxx14_llong_atomic *storage_object =
      new (&storage) cxx14_llong_atomic(31);
  EXPECT_TRUE(is_aligned_to(storage_object, alignof(cxx14_llong_atomic)));
  EXPECT_EQ(31, storage_object->load());
  storage_object->store(37);
  EXPECT_EQ(37, storage_object->load());
  storage_object->~atomic();

  cxx14_llong_atomic *heap_object = new cxx14_llong_atomic(41);
  EXPECT_TRUE(is_aligned_to(heap_object, alignof(cxx14_llong_atomic)));
  EXPECT_TRUE(
      is_aligned_to(heap_object, alignof(::std::atomic<long long>)));
  EXPECT_EQ(41, heap_object->load());
  heap_object->fetch_add(1);
  EXPECT_EQ(42, heap_object->load());
  delete heap_object;

  cxx14_int_atomic *heap_array = new cxx14_int_atomic[3];
  for (int i = 0; i < 3; ++i)
    heap_array[i].store(i + 5);
  for (int i = 0; i < 3; ++i)
  {
    EXPECT_TRUE(
        is_aligned_to(&heap_array[i], alignof(cxx14_int_atomic)));
    EXPECT_TRUE(
        is_aligned_to(&heap_array[i], alignof(::std::atomic<int>)));
    EXPECT_EQ(i + 5, heap_array[i].load());
  }
  delete[] heap_array;
}

TEST(AtomicCxx14AttrAlignTls, OverAlignedAtomicHoldersPreserveAtomicAlignment)
{
  aligned_holder64 stack_holder;
  stack_holder.value.store(61);
  stack_holder.tail = 's';
  EXPECT_TRUE(is_aligned_to(&stack_holder, 64));
  EXPECT_TRUE(is_aligned_to(&stack_holder.value,
                            alignof(cxx14_llong_atomic)));
  EXPECT_TRUE(is_aligned_to(&stack_holder.value,
                            alignof(::std::atomic<long long>)));
  EXPECT_EQ(61, stack_holder.value.load());
  EXPECT_EQ('s', stack_holder.tail);

  alignas(64) unsigned char holder_buffer[sizeof(aligned_holder64)];
  aligned_holder64 *placed_holder =
      new (holder_buffer) aligned_holder64();
  EXPECT_TRUE(is_aligned_to(placed_holder, 64));
  EXPECT_TRUE(is_aligned_to(&placed_holder->value,
                            alignof(cxx14_llong_atomic)));
  EXPECT_EQ(0, placed_holder->value.load());
  placed_holder->value.store(67);
  EXPECT_EQ(67, placed_holder->value.load());
  placed_holder->~aligned_holder64();

  alignas(aligned_holder64)
      static unsigned char static_holder_buffer[sizeof(aligned_holder64)];
  aligned_holder64 *static_holder =
      new (static_holder_buffer) aligned_holder64();
  EXPECT_TRUE(is_aligned_to(static_holder, 64));
  EXPECT_TRUE(is_aligned_to(&static_holder->value,
                            alignof(cxx14_llong_atomic)));
  static_holder->value.store(71);
  EXPECT_EQ(71, static_holder->value.load());
  static_holder->~aligned_holder64();

  alignas(32) cxx14_llong_atomic over_aligned32(73);
  EXPECT_TRUE(is_aligned_to(&over_aligned32, 32));
  EXPECT_TRUE(is_aligned_to(&over_aligned32, alignof(cxx14_llong_atomic)));
  EXPECT_EQ(73, over_aligned32.load());
}

TEST(AtomicCxx14AttrAlignTls, ThreadLocalAtomicCarriesIndependentPerThreadState)
{
  thread_local_counter() = 7;
  thread_local_atomic().store(70);
  const ::std::uintptr_t main_address = reinterpret_cast<::std::uintptr_t>(
      &thread_local_atomic());
  const bool main_aligned =
      is_aligned_to(&thread_local_atomic(), alignof(cxx14_llong_atomic));

  long long a_counter = -1;
  long long a_initial = -1;
  long long a_after_store = -1;
  ::std::uintptr_t a_address = 0;
  bool a_aligned = false;

  ::std::thread worker_a([&]() {
    a_counter = thread_local_counter();
    a_initial = thread_local_atomic().load();
    a_address = reinterpret_cast<::std::uintptr_t>(&thread_local_atomic());
    a_aligned =
        is_aligned_to(&thread_local_atomic(), alignof(cxx14_llong_atomic));
    thread_local_atomic().store(41);
    a_after_store = thread_local_atomic().load();
    thread_local_counter() = 1;
  });
  worker_a.join();

  long long b_counter = -1;
  long long b_initial = -1;
  long long b_after_store = -1;
  ::std::uintptr_t b_address = 0;
  bool b_aligned = false;

  ::std::thread worker_b([&]() {
    b_counter = thread_local_counter();
    b_initial = thread_local_atomic().load();
    b_address = reinterpret_cast<::std::uintptr_t>(&thread_local_atomic());
    b_aligned =
        is_aligned_to(&thread_local_atomic(), alignof(cxx14_llong_atomic));
    thread_local_atomic().store(42);
    b_after_store = thread_local_atomic().load();
    thread_local_counter() = 2;
  });
  worker_b.join();

  EXPECT_TRUE(main_aligned);
  EXPECT_TRUE(a_aligned);
  EXPECT_TRUE(b_aligned);
  EXPECT_EQ(0, a_counter);
  EXPECT_EQ(0, b_counter);
  EXPECT_EQ(5, a_initial);
  EXPECT_EQ(5, b_initial);
  EXPECT_EQ(41, a_after_store);
  EXPECT_EQ(42, b_after_store);
  EXPECT_NE(main_address, a_address);
  EXPECT_NE(main_address, b_address);
  EXPECT_EQ(70, thread_local_atomic().load());
  EXPECT_EQ(7, thread_local_counter());
}

TEST(AtomicCxx14AttrAlignTls,
     PublicSurfaceIsUsableWithoutStandardAttributeConsumption)
{
  cxx14_int_atomic value(1);
  ::std::atomic<int> host(1);
  value.store(5);
  host.store(5);
  EXPECT_EQ(host.load(), value.load());
  EXPECT_EQ(host.exchange(9), value.exchange(9));
  EXPECT_EQ(host.fetch_add(3), value.fetch_add(3));
  EXPECT_EQ(host.fetch_sub(1), value.fetch_sub(1));
  EXPECT_EQ(host.fetch_and(15), value.fetch_and(15));
  EXPECT_EQ(host.fetch_or(16), value.fetch_or(16));
  EXPECT_EQ(host.fetch_xor(3), value.fetch_xor(3));
  int expected_cxx = value.load();
  int expected_std = host.load();
  EXPECT_EQ(host.compare_exchange_strong(expected_std, 7),
            value.compare_exchange_strong(expected_cxx, 7));
  EXPECT_EQ(expected_std, expected_cxx);
  EXPECT_EQ(host.load(), value.load());

  cxx14_bool_atomic flag_value(false);
  ::std::atomic<bool> host_bool(false);
  EXPECT_EQ(host_bool.exchange(true), flag_value.exchange(true));
  EXPECT_EQ(host_bool.load(), flag_value.load());
  EXPECT_EQ(host_bool.exchange(false), flag_value.exchange(false));

  cxx14_llong_atomic wide(11);
  EXPECT_EQ(11, wide.load());
  EXPECT_EQ(11, wide.fetch_add(11));
  EXPECT_EQ(22, wide.load());
  wide.store(0);

  int target[3] = {1, 2, 3};
  ::cxx14::atomic<int *> pointer_atomic(&target[0]);
  EXPECT_EQ(&target[0], pointer_atomic.load());
  EXPECT_EQ(&target[0], pointer_atomic.fetch_add(1));
  EXPECT_EQ(&target[1], pointer_atomic.load());
  EXPECT_EQ(&target[1], pointer_atomic.fetch_sub(1));

  cxx14_int_atomic *member_pointer = &value;
  EXPECT_EQ(host.load(), ::cxx14::atomic_load(member_pointer));
  ::cxx14::atomic_store(member_pointer, 13);
  EXPECT_EQ(13, value.load());
  EXPECT_EQ(13, ::cxx14::atomic_exchange(member_pointer, 17));
  int free_expected = 17;
  EXPECT_TRUE(::cxx14::atomic_compare_exchange_strong(
      member_pointer, &free_expected, 19));
  EXPECT_EQ(19, value.load());
  EXPECT_EQ(19, ::cxx14::atomic_fetch_add(member_pointer, 2));
  EXPECT_EQ(21, value.load());
  EXPECT_EQ(::cxx14::atomic_is_lock_free(member_pointer),
            member_pointer->is_lock_free());

  ::cxx14::atomic_flag flag;
  flag.clear();
  EXPECT_FALSE(flag.test_and_set());
  EXPECT_TRUE(flag.test_and_set());
  flag.clear();
  EXPECT_FALSE(::cxx14::atomic_flag_test_and_set(&flag));
  ::cxx14::atomic_flag_clear(&flag);
  EXPECT_FALSE(flag.test_and_set());

  ::cxx14::atomic_size_t size_atomic(3);
  EXPECT_EQ(::std::size_t(3), size_atomic.load());
  ::cxx14::atomic_wchar_t wchar_atomic(L'w');
  EXPECT_EQ(L'w', wchar_atomic.load());
  ::cxx14::atomic_intptr_t intptr_atomic(0);
  intptr_atomic.store(reinterpret_cast<::std::intptr_t>(&target[0]));
  EXPECT_EQ(reinterpret_cast<::std::intptr_t>(&target[0]),
            intptr_atomic.load());
}
