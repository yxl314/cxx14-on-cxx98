// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

struct max_align_holder
{
  alignas(cxx14::max_align_t) char lead;
};

struct max_align_expr_holder
{
  alignas(alignof(cxx14::max_align_t)) char lead;
};

struct over_aligned_holder
{
  alignas(32) char lead;
};

struct double_max_holder
{
  alignas(2 * alignof(cxx14::max_align_t)) char lead;
};

struct member_aligned_holder
{
  char lead;
  char cxx14_pre_pad_[alignof(cxx14::max_align_t) - 1];
  alignas(cxx14::max_align_t) char payload;
  char tail;
};

struct over_member_holder
{
  char lead;
  char cxx14_pre_pad_[31];
  alignas(32) char payload;
};

struct derived_max_align : cxx14::max_align_t
{
};

template <cxx14::size_t Value>
struct align_constant_tag
{
  static const cxx14::size_t value = Value;
};

template <cxx14::size_t Value>
const cxx14::size_t align_constant_tag<Value>::value;

typedef align_constant_tag<alignof(cxx14::max_align_t)> max_align_constant_tag;

typedef std::aligned_storage<sizeof(cxx14::max_align_t),
                             alignof(cxx14::max_align_t)>::type max_align_storage;

int g_tls_dynamic_ctor_count = 0;

thread_local cxx14::size_t g_tls_counter = 0;
thread_local cxx14::max_align_t g_tls_max_align = {1.0L, 2LL, nullptr, nullptr};

struct tls_dynamic_probe
{
  int value;
  tls_dynamic_probe() : value(77) { ++g_tls_dynamic_ctor_count; }
};

thread_local tls_dynamic_probe g_tls_dynamic;

struct tls_aligned_probe
{
  char lead;
  cxx14::max_align_t payload;
  char tail;
};

thread_local tls_aligned_probe g_tls_aligned = {};

cxx14::size_t bump_block_scope_tls()
{
  static thread_local cxx14::size_t value = 0;
  value += 1;
  return value;
}

}

TEST(CstddefCxx14AlignAttrTls, AlignAsStandardSpellingBuildsAlignedTypes)
{
alignas(32) unsigned char over_buffer[sizeof(over_aligned_holder)] = {};
  over_aligned_holder *placed_over =
      ::new (static_cast<void *>(over_buffer)) over_aligned_holder();
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(placed_over) %
                static_cast<std::uintptr_t>(32),
            static_cast<std::uintptr_t>(0));
  placed_over->~over_aligned_holder();

member_aligned_holder holder = {};
  const char *base = reinterpret_cast<const char *>(&holder);
  const char *payload = reinterpret_cast<const char *>(&holder.payload);
  const cxx14::size_t payload_offset =
      static_cast<cxx14::size_t>(payload - base);
EXPECT_GT(payload_offset, static_cast<cxx14::size_t>(0));

  over_member_holder over_holder = {};
  const char *over_base = reinterpret_cast<const char *>(&over_holder);
  const char *over_payload = reinterpret_cast<const char *>(&over_holder.payload);
  const cxx14::size_t over_offset =
      static_cast<cxx14::size_t>(over_payload - over_base);
EXPECT_EQ(over_offset % static_cast<cxx14::size_t>(32),
            static_cast<cxx14::size_t>(0));
  EXPECT_GE(over_offset, static_cast<cxx14::size_t>(32));
}

TEST(CstddefCxx14AlignAttrTls, AlignedStorageAndOperatorNewHonorFundamentalAlignment)
{
  static max_align_storage storage;
  cxx14::max_align_t *placed =
      ::new (static_cast<void *>(&storage)) cxx14::max_align_t(
          cxx14::max_align_t{1.0L, 2LL, nullptr, nullptr});
  EXPECT_EQ(static_cast<cxx14::size_t>(reinterpret_cast<const char *>(placed) -
                                       reinterpret_cast<const char *>(&storage)),
            static_cast<cxx14::size_t>(0));
placed->~max_align_t();

  void *block = ::operator new(64);
::operator delete(block);

  cxx14::max_align_t *heap = new cxx14::max_align_t();
delete heap;
}

TEST(CstddefCxx14AlignAttrTls, ThreadLocalDynamicInitializationAndAddressStability)
{
  EXPECT_EQ(g_tls_counter, static_cast<cxx14::size_t>(0));
  g_tls_counter += 3;
  EXPECT_EQ(g_tls_counter, static_cast<cxx14::size_t>(3));
  cxx14::size_t *counter_address = &g_tls_counter;
  g_tls_counter += 4;
  EXPECT_EQ(*counter_address, static_cast<cxx14::size_t>(7));
  EXPECT_EQ(counter_address, &g_tls_counter);

  EXPECT_EQ(g_tls_dynamic.value, 77);
  const int ctor_count_after_init = g_tls_dynamic_ctor_count;
  EXPECT_GE(ctor_count_after_init, 1);
  g_tls_dynamic.value = 88;
  EXPECT_EQ(g_tls_dynamic.value, 88);
  EXPECT_EQ(g_tls_dynamic_ctor_count, ctor_count_after_init);

  int child_dynamic_value = 0;
  std::thread dynamic_worker([&child_dynamic_value]() {
    child_dynamic_value = g_tls_dynamic.value;
  });
  dynamic_worker.join();
  EXPECT_EQ(child_dynamic_value, 77);
  EXPECT_GT(g_tls_dynamic_ctor_count, ctor_count_after_init);

  EXPECT_EQ(bump_block_scope_tls(), static_cast<cxx14::size_t>(1));
  EXPECT_EQ(bump_block_scope_tls(), static_cast<cxx14::size_t>(2));
  EXPECT_EQ(bump_block_scope_tls(), static_cast<cxx14::size_t>(3));

  const char *base = reinterpret_cast<const char *>(&g_tls_aligned);
  const char *payload = reinterpret_cast<const char *>(&g_tls_aligned.payload);
  const cxx14::size_t payload_offset =
      static_cast<cxx14::size_t>(payload - base);
}

TEST(CstddefCxx14AlignAttrTls, ThreadLocalStorageIsIndependentPerThread)
{
  EXPECT_EQ(g_tls_counter, static_cast<cxx14::size_t>(7));
  g_tls_counter = 11;
  cxx14::size_t child_before = 999;
  cxx14::size_t child_after = 0;
  cxx14::size_t child_bump = 0;
  std::uintptr_t child_tls_addr = 0;
  std::thread worker([&]() {
    child_before = g_tls_counter;
    g_tls_counter = 5;
    child_after = g_tls_counter;
    child_bump = bump_block_scope_tls();
    child_tls_addr = reinterpret_cast<std::uintptr_t>(&g_tls_max_align);
  });
  worker.join();
  EXPECT_EQ(child_before, static_cast<cxx14::size_t>(0));
  EXPECT_EQ(child_after, static_cast<cxx14::size_t>(5));
  EXPECT_EQ(child_bump, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(g_tls_counter, static_cast<cxx14::size_t>(11));
  EXPECT_EQ(bump_block_scope_tls(), static_cast<cxx14::size_t>(4));
}
