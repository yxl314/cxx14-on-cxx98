// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/typeindex/typeindex.hpp>
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <new>
#include <thread>
#include <type_traits>
#include <typeindex>
#include <typeinfo>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
}

typedef ::cxx14::type_index cxx14_ti;
typedef ::cxx14::hash<cxx14_ti> cxx14_ti_hash;
typedef ::std::type_index std_ti;

struct aligned_holder32 {
  alignas(32) cxx14_ti value;
};

struct aligned_holder64 {
  alignas(64) cxx14_ti value;
  char pad[3];
};

inline bool is_aligned_to(const void *pointer, ::std::size_t alignment) {
  return reinterpret_cast<::std::uintptr_t>(pointer) % alignment == 0;
}

inline cxx14_ti &thread_local_type_index() {
  thread_local cxx14_ti value(typeid(int));
  return value;
}

inline int &thread_local_counter() {
  thread_local int value = 0;
  return value;
}

}

TEST(TypeIndexCxx14AttrAlignTls,
     AlignedStorageAlignasAndOperatorNewRespectAlignment) {
  const ::std::size_t alignment = alignof(cxx14_ti);

  alignas(cxx14_ti) unsigned char alignas_buffer[sizeof(cxx14_ti)];
  cxx14_ti *alignas_object = new (alignas_buffer) cxx14_ti(typeid(int));
  EXPECT_TRUE(is_aligned_to(alignas_object, alignment));
  EXPECT_TRUE(*alignas_object == cxx14_ti(typeid(int)));
  EXPECT_STREQ(typeid(int).name(), alignas_object->name());
  alignas_object->~type_index();

  ::std::aligned_storage<sizeof(cxx14_ti), alignof(cxx14_ti)>::type storage;
  cxx14_ti *storage_object = new (&storage) cxx14_ti(typeid(double));
  EXPECT_TRUE(is_aligned_to(storage_object, alignment));
  EXPECT_TRUE(*storage_object == cxx14_ti(typeid(double)));
  EXPECT_STREQ(typeid(double).name(), storage_object->name());
  storage_object->~type_index();

  cxx14_ti *heap_object = new cxx14_ti(typeid(char));
  EXPECT_TRUE(is_aligned_to(heap_object, alignment));
  EXPECT_TRUE(*heap_object == cxx14_ti(typeid(char)));
  EXPECT_STREQ(typeid(char).name(), heap_object->name());
  delete heap_object;
}

TEST(TypeIndexCxx14AttrAlignTls,
     OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage) {
  const ::std::size_t alignment = alignof(cxx14_ti);

  alignas(aligned_holder32)
      unsigned char holder32_buffer[sizeof(aligned_holder32)];
  aligned_holder32 *holder32 =
      new (holder32_buffer) aligned_holder32{cxx14_ti(typeid(long))};
  EXPECT_TRUE(is_aligned_to(holder32, 32));
  EXPECT_TRUE(is_aligned_to(&holder32->value, alignment));
  EXPECT_TRUE(holder32->value == cxx14_ti(typeid(long)));
  EXPECT_STREQ(typeid(long).name(), holder32->value.name());
  holder32->~aligned_holder32();

  alignas(aligned_holder64) static unsigned char
      holder64_buffer[sizeof(aligned_holder64)];
  aligned_holder64 *holder64 = new (holder64_buffer) aligned_holder64{
      cxx14_ti(typeid(short)), {'x', 'y', 'z'}};
  EXPECT_TRUE(is_aligned_to(holder64, 64));
  EXPECT_TRUE(is_aligned_to(&holder64->value, alignment));
  EXPECT_TRUE(holder64->value == cxx14_ti(typeid(short)));
  EXPECT_STREQ(typeid(short).name(), holder64->value.name());
  holder64->~aligned_holder64();
}

TEST(TypeIndexCxx14AttrAlignTls,
     ThreadLocalStorageCarriesIndependentTypeIndexPerThread) {
  thread_local_counter() = 7;
  const cxx14_ti *main_object = &thread_local_type_index();
  const cxx14_ti *worker_object = 0;
  int worker_counter = -1;
  bool worker_equal = false;
  bool worker_name_matches = false;
  ::std::thread worker([&]() {
    worker_counter = thread_local_counter();
    worker_object = &thread_local_type_index();
    worker_equal = thread_local_type_index() == cxx14_ti(typeid(int));
    worker_name_matches =
        ::std::strcmp(thread_local_type_index().name(), typeid(int).name()) ==
        0;
  });
  worker.join();

  EXPECT_EQ(7, thread_local_counter());
  EXPECT_EQ(0, worker_counter);
  EXPECT_NE(main_object, worker_object);
  EXPECT_TRUE(worker_equal);
  EXPECT_TRUE(worker_name_matches);
  EXPECT_TRUE(*main_object == cxx14_ti(typeid(int)));
  EXPECT_STREQ(typeid(int).name(), main_object->name());
}

TEST(TypeIndexCxx14AttrAlignTls,
     PublicSurfaceIsUsableWithoutStandardAttributeConsumption) {
  cxx14_ti first(typeid(int));
  cxx14_ti same(typeid(int));
  cxx14_ti second(typeid(double));
  cxx14_ti_hash hasher;
  const std_ti host_first(typeid(int));
  const std_ti host_second(typeid(double));

  EXPECT_EQ(host_first == host_second, first == second);
  EXPECT_EQ(host_first != host_second, first != second);
  EXPECT_EQ(host_first < host_second, first < second);
  EXPECT_EQ(host_first <= host_second, first <= second);
  EXPECT_EQ(host_first > host_second, first > second);
  EXPECT_EQ(host_first >= host_second, first >= second);
  EXPECT_TRUE(first == same);
  EXPECT_TRUE(first != second);
  EXPECT_TRUE(hasher(first) == first.hash_code());
  EXPECT_TRUE(hasher(first) == hasher(same));
  EXPECT_TRUE(first.hash_code() == same.hash_code());
  EXPECT_STREQ(typeid(int).name(), first.name());
}
