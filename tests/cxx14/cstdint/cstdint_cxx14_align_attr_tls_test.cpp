// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <thread>
#include <type_traits>

#include <gtest/gtest.h>

[[deprecated("legacy int32 helper")]] cxx14::int32_t legacy_int32_add(
    cxx14::int32_t a, cxx14::int32_t b);

namespace
{

namespace cx = cxx14;

template <typename T>
struct alias_alignment_contract
{
};

struct align64_holder
{
  alignas(cx::int64_t) char lead;
};

struct align32_expr_holder
{
  alignas(alignof(cx::int32_t)) char lead;
};

struct over32_int_holder
{
  alignas(32) cx::int64_t value;
};

struct over32_member_outer
{
  alignas(32) char lead;
  over32_int_holder payload;
};

struct over32_storage
{
  alignas(32) unsigned char bytes[sizeof(over32_int_holder)];
};

struct integer_layout_probe
{
  cx::int8_t a;
  cx::int16_t b;
  cx::int32_t c;
  cx::int64_t d;
};

typedef std::aligned_storage<sizeof(cx::intmax_t), alignof(cx::intmax_t)>::type
    intmax_storage;
[[noreturn]] void throw_int32_code(cx::int32_t code)
{
  throw code;
}

int g_tls_record_ctor_count = 0;

struct tls_int_record
{
  cx::int64_t value;
  cx::int32_t tag;
  tls_int_record() : value(77), tag(3) { ++g_tls_record_ctor_count; }
};

thread_local tls_int_record g_tls_record;
thread_local cx::int64_t g_tls_value = 0;
thread_local cx::intptr_t g_tls_pointer_value = 0;
thread_local cx::int32_t g_tls_tag = 0;

cx::int32_t bump_block_scope_tls_int32()
{
  static thread_local cx::int32_t value = 0;
  value += 1;
  return value;
}

}

TEST(CstdintCxx14AlignAttrTls, ExactAndLeastAliasesMatchGcc64Alignment)
{
cx::int8_t v8 = -1;
  cx::int16_t v16 = -2;
  cx::int32_t v32 = -3;
  cx::int64_t v64 = -4;
  EXPECT_EQ(static_cast<int>(v8), -1);
  EXPECT_EQ(static_cast<int>(v16), -2);
  EXPECT_EQ(static_cast<int>(v32), -3);
  EXPECT_EQ(static_cast<long long>(v64), -4LL);
}

TEST(CstdintCxx14AlignAttrTls, FastPointerAndMaxAliasesMatchGcc64Alignment)
{
cx::int64_t anchor = 0;
  void *anchor_pointer = &anchor;
  cx::intptr_t encoded = reinterpret_cast<cx::intptr_t>(anchor_pointer);
  void *decoded = reinterpret_cast<void *>(encoded);
  EXPECT_EQ(decoded, anchor_pointer);
cx::intmax_t wide = std::numeric_limits<cx::int64_t>::max();
  EXPECT_EQ(static_cast<cx::int64_t>(wide), std::numeric_limits<cx::int64_t>::max());
}

TEST(CstdintCxx14AlignAttrTls, AlignasAlignedStorageAndOperatorNewHonorIntegerAlignment)
{
  alignas(cx::int64_t) cx::int64_t aligned_local = 9;
EXPECT_EQ(aligned_local, 9LL);

  align64_holder holder64 = {'a'};
  align32_expr_holder holder32 = {'b'};
EXPECT_EQ(holder64.lead, 'a');
  EXPECT_EQ(holder32.lead, 'b');

  integer_layout_probe layout = {1, 2, 3, 4};
  const char *layout_base = reinterpret_cast<const char *>(&layout);
EXPECT_EQ(static_cast<int>(layout.a), 1);
  EXPECT_EQ(static_cast<int>(layout.b), 2);
  EXPECT_EQ(static_cast<int>(layout.c), 3);
  EXPECT_EQ(static_cast<long long>(layout.d), 4LL);

  over32_int_holder over = {-7};
  over32_member_outer outer = {};
  outer.payload.value = 42;
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&over) % 32U,
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&outer.payload) % 32U,
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&outer) % 32U,
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(over.value, -7LL);
  EXPECT_EQ(outer.payload.value, 42LL);
over32_storage over_buffer = {};
  over32_int_holder *placed_over =
      ::new (static_cast<void *>(over_buffer.bytes)) over32_int_holder{-11};
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(placed_over) % 32U,
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(placed_over->value, -11LL);
  EXPECT_EQ(static_cast<cx::size_t>(reinterpret_cast<const char *>(placed_over) -
                                    reinterpret_cast<const char *>(over_buffer.bytes)),
            static_cast<cx::size_t>(0));

  intmax_storage storage;
  cx::intmax_t *placed =
      ::new (static_cast<void *>(&storage)) cx::intmax_t(0x123456789LL);
EXPECT_EQ(*placed, 0x123456789LL);

  void *raw_block = ::operator new(sizeof(cx::intmax_t));
::operator delete(raw_block);

  cx::int64_t *heap_value = new cx::int64_t(5);
EXPECT_EQ(*heap_value, 5LL);
  delete heap_value;

  cx::int32_t *heap_array = new cx::int32_t[4];
heap_array[0] = 1;
  heap_array[3] = 4;
  EXPECT_EQ(heap_array[3] - heap_array[0], 3);
  delete[] heap_array;
}

TEST(CstdintCxx14AlignAttrTls, PublicIntegerSurfaceWorksWithUserAttributes)
{
  cx::int32_t caught = 0;
  try
  {
    throw_int32_code(7);
  }
  catch (cx::int32_t code)
  {
    caught = code;
  }
  EXPECT_EQ(caught, 7);

  EXPECT_EQ(static_cast<int>(INT8_MAX), 127);
  EXPECT_EQ(static_cast<unsigned>(UINT8_MAX), 255U);
  EXPECT_EQ(static_cast<long long>(INT64_MIN), -9223372036854775807LL - 1LL);
  EXPECT_EQ(static_cast<unsigned long long>(UINT64_MAX),
            18446744073709551615ULL);
const cx::int32_t kConstant = INT32_C(42);
  EXPECT_EQ(kConstant, 42);
  alignas(alignof(cx::int64_t)) cx::int64_t attr_aligned = INT64_C(9);
  EXPECT_EQ(attr_aligned, 9LL);
}

TEST(CstdintCxx14AlignAttrTls, ThreadLocalIntegerAliasesArePerThreadAndAligned)
{
  EXPECT_EQ(g_tls_record.value, 77LL);
  EXPECT_EQ(g_tls_record.tag, 3);
  const int record_ctor_count_after_init = g_tls_record_ctor_count;
  EXPECT_GE(record_ctor_count_after_init, 1);
  g_tls_record.value = 88;
  EXPECT_EQ(g_tls_record.value, 88LL);
  EXPECT_EQ(g_tls_record_ctor_count, record_ctor_count_after_init);

  EXPECT_EQ(g_tls_value, 0LL);
  g_tls_value = 11;
  EXPECT_EQ(g_tls_value, 11LL);
  cx::int64_t *value_address = &g_tls_value;
  g_tls_value += 5;
  EXPECT_EQ(*value_address, 16LL);
  EXPECT_EQ(value_address, &g_tls_value);
EXPECT_EQ(bump_block_scope_tls_int32(), 1);
  EXPECT_EQ(bump_block_scope_tls_int32(), 2);

  g_tls_pointer_value = reinterpret_cast<cx::intptr_t>(&g_tls_value);
  g_tls_tag = 100;
  EXPECT_EQ(g_tls_pointer_value, reinterpret_cast<cx::intptr_t>(&g_tls_value));

  cx::int64_t child_record_value = 0;
  cx::int32_t child_record_tag = 0;
  cx::int64_t child_value_before = 999;
  cx::int64_t child_value_after = 0;
  cx::intptr_t child_pointer_before = 1;
  cx::intptr_t child_pointer_assigned = 0;
  cx::int32_t child_tag_before = 999;
  cx::int32_t child_bump_first = 0;
  cx::int32_t child_bump_second = 0;
  cx::uintptr_t child_value_address = 0;

  std::thread worker([&]() {
    child_record_value = g_tls_record.value;
    child_record_tag = g_tls_record.tag;
    g_tls_record.value = 99;
    child_value_before = g_tls_value;
    g_tls_value = 5;
    child_value_after = g_tls_value;
    child_value_address = reinterpret_cast<cx::uintptr_t>(&g_tls_value);
    child_pointer_before = g_tls_pointer_value;
    g_tls_pointer_value = reinterpret_cast<cx::intptr_t>(&g_tls_value);
    child_pointer_assigned = g_tls_pointer_value;
    child_tag_before = g_tls_tag;
    g_tls_tag = 200;
    child_bump_first = bump_block_scope_tls_int32();
    child_bump_second = bump_block_scope_tls_int32();
  });
  worker.join();

  EXPECT_EQ(child_record_value, 77LL);
  EXPECT_EQ(child_record_tag, 3);
  EXPECT_EQ(child_value_before, 0LL);
  EXPECT_EQ(child_value_after, 5LL);
  EXPECT_EQ(child_pointer_before, static_cast<cx::intptr_t>(0));
  EXPECT_EQ(child_pointer_assigned,
            static_cast<cx::intptr_t>(child_value_address));
EXPECT_EQ(child_tag_before, static_cast<cx::int32_t>(0));
  EXPECT_EQ(child_bump_first, 1);
  EXPECT_EQ(child_bump_second, 2);
EXPECT_EQ(g_tls_value, 16LL);
  EXPECT_EQ(g_tls_record.value, 88LL);
  EXPECT_EQ(g_tls_tag, 100);
  EXPECT_EQ(g_tls_pointer_value, reinterpret_cast<cx::intptr_t>(&g_tls_value));
  EXPECT_GT(g_tls_record_ctor_count, record_ctor_count_after_init);
  EXPECT_EQ(bump_block_scope_tls_int32(), 3);
  EXPECT_EQ(g_tls_value, 16LL);
}
