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

static_assert(std::is_pod<cxx14::max_align_t>::value,
              "cxx14::max_align_t 必须是 POD（C++14 [cstddef.syn]）");

static_assert(std::is_same<decltype(alignof(cxx14::max_align_t)),
                           cxx14::size_t>::value,
              "alignof 的结果类型必须是 std::size_t（与 cxx14::size_t 同型）");

static_assert(alignof(cxx14::max_align_t) >= alignof(std::max_align_t),
              "cxx14::max_align_t 对齐不得弱于宿主 std::max_align_t（1.1.6 契约）");

static_assert(alignof(cxx14::max_align_t) >= alignof(char), "覆盖 char");
static_assert(alignof(cxx14::max_align_t) >= alignof(signed char), "覆盖 signed char");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned char), "覆盖 unsigned char");
static_assert(alignof(cxx14::max_align_t) >= alignof(wchar_t), "覆盖 wchar_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(char16_t), "覆盖 char16_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(char32_t), "覆盖 char32_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(bool), "覆盖 bool");
static_assert(alignof(cxx14::max_align_t) >= alignof(short), "覆盖 short");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned short), "覆盖 unsigned short");
static_assert(alignof(cxx14::max_align_t) >= alignof(int), "覆盖 int");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned int), "覆盖 unsigned int");
static_assert(alignof(cxx14::max_align_t) >= alignof(long), "覆盖 long");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned long), "覆盖 unsigned long");
static_assert(alignof(cxx14::max_align_t) >= alignof(long long), "覆盖 long long");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned long long),
              "覆盖 unsigned long long");
static_assert(alignof(cxx14::max_align_t) >= alignof(float), "覆盖 float");
static_assert(alignof(cxx14::max_align_t) >= alignof(double), "覆盖 double");
static_assert(alignof(cxx14::max_align_t) >= alignof(long double), "覆盖 long double");
static_assert(alignof(cxx14::max_align_t) >= alignof(void *), "覆盖 void*");
static_assert(alignof(cxx14::max_align_t) >= alignof(void (*)()), "覆盖函数指针");
static_assert(alignof(cxx14::max_align_t) >= alignof(std::nullptr_t), "覆盖 std::nullptr_t");

static_assert(alignof(cxx14::max_align_t) % alignof(long double) == 0,
              "max_align_t 对齐整除 long double 对齐");
static_assert(alignof(cxx14::max_align_t) % alignof(long long) == 0,
              "max_align_t 对齐整除 long long 对齐");
static_assert(alignof(cxx14::max_align_t) % alignof(void *) == 0,
              "max_align_t 对齐整除 void* 对齐");
static_assert(sizeof(cxx14::max_align_t) % alignof(cxx14::max_align_t) == 0,
              "max_align_t 的大小是其对齐的整数倍");
static_assert(alignof(cxx14::max_align_t[2]) == alignof(cxx14::max_align_t),
              "数组对齐等于元素对齐");
static_assert(alignof(const cxx14::max_align_t) == alignof(cxx14::max_align_t),
              "cv 限定不改变对齐");
static_assert(alignof(derived_max_align) >= alignof(cxx14::max_align_t),
              "派生类对齐不得弱于基类对齐");

static_assert(std::alignment_of<cxx14::max_align_t>::value ==
                  alignof(cxx14::max_align_t),
              "alignment_of<max_align_t> 与 alignof 一致");
static_assert(std::alignment_of<cxx14::size_t>::value == alignof(cxx14::size_t),
              "alignment_of<size_t> 与 alignof 一致");
static_assert(std::alignment_of<cxx14::ptrdiff_t>::value == alignof(cxx14::ptrdiff_t),
              "alignment_of<ptrdiff_t> 与 alignof 一致");

template <cxx14::size_t Value>
struct align_constant_tag
{
  static const cxx14::size_t value = Value;
};

template <cxx14::size_t Value>
const cxx14::size_t align_constant_tag<Value>::value;

typedef align_constant_tag<alignof(cxx14::max_align_t)> max_align_constant_tag;

static_assert(max_align_constant_tag::value == alignof(cxx14::max_align_t),
              "alignof 可作非类型模板实参并回读为常量");

typedef std::aligned_storage<sizeof(cxx14::max_align_t),
                             alignof(cxx14::max_align_t)>::type max_align_storage;

static_assert(alignof(max_align_storage) >= alignof(cxx14::max_align_t),
              "aligned_storage 对齐满足 max_align_t 要求");
static_assert(sizeof(max_align_storage) >= sizeof(cxx14::max_align_t),
              "aligned_storage 容量满足 max_align_t 要求");

static_assert(alignof(over_aligned_holder) == 32,
              "alignas(32) 类型对齐锁定 32（GCC 6.4 口径）");
static_assert(alignof(over_member_holder) == 32,
              "含 alignas(32) 成员的类型对齐锁定 32（GCC 6.4 口径）");
static_assert(alignof(double_max_holder) == 2 * alignof(cxx14::max_align_t),
              "alignas(2*alignof(max_align_t)) 不被 max_align_t 封顶");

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

static_assert(alignof(decltype(g_tls_max_align)) == alignof(cxx14::max_align_t),
              "thread_local 对象类型对齐与 max_align_t 一致");
static_assert(alignof(tls_aligned_probe) >= alignof(cxx14::max_align_t),
              "承载 max_align_t 成员的 TLS 对象对齐不减");
static_assert(std::is_same<decltype(g_tls_counter), cxx14::size_t>::value,
              "thread_local cxx14::size_t 的类型保持公开别名同型");

}

TEST(CstddefCxx14AlignAttrTls, AlignOfCoversScalarsAndMatchesAlignmentTrait)
{
  EXPECT_EQ(alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(
                std::alignment_of<cxx14::max_align_t>::value));
  EXPECT_EQ(alignof(cxx14::size_t),
            static_cast<cxx14::size_t>(std::alignment_of<cxx14::size_t>::value));
  EXPECT_EQ(alignof(cxx14::ptrdiff_t),
            static_cast<cxx14::size_t>(std::alignment_of<cxx14::ptrdiff_t>::value));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(std::max_align_t));
  EXPECT_EQ(alignof(cxx14::max_align_t) % alignof(long double),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(alignof(cxx14::max_align_t) % alignof(long long),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(alignof(cxx14::max_align_t) % alignof(void *),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(sizeof(cxx14::max_align_t) % alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(alignof(cxx14::max_align_t[2]), alignof(cxx14::max_align_t));
  EXPECT_EQ(alignof(const cxx14::max_align_t), alignof(cxx14::max_align_t));
  EXPECT_GE(alignof(derived_max_align), alignof(cxx14::max_align_t));
  EXPECT_EQ(max_align_constant_tag::value, alignof(cxx14::max_align_t));
}

TEST(CstddefCxx14AlignAttrTls, AlignAsStandardSpellingBuildsAlignedTypes)
{
  EXPECT_GE(alignof(max_align_holder), alignof(cxx14::max_align_t));
  EXPECT_EQ(alignof(max_align_holder) % alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(0));
  EXPECT_GE(alignof(max_align_expr_holder), alignof(cxx14::max_align_t));
  EXPECT_EQ(alignof(max_align_holder), alignof(max_align_expr_holder));

  EXPECT_EQ(alignof(over_aligned_holder), static_cast<cxx14::size_t>(32));
  EXPECT_EQ(alignof(over_member_holder), static_cast<cxx14::size_t>(32));
  EXPECT_EQ(sizeof(over_aligned_holder) % alignof(over_aligned_holder),
            static_cast<cxx14::size_t>(0));

  alignas(32) unsigned char over_buffer[sizeof(over_aligned_holder)] = {};
  over_aligned_holder *placed_over =
      ::new (static_cast<void *>(over_buffer)) over_aligned_holder();
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(placed_over) %
                static_cast<std::uintptr_t>(32),
            static_cast<std::uintptr_t>(0));
  placed_over->~over_aligned_holder();

  EXPECT_GE(alignof(member_aligned_holder), alignof(cxx14::max_align_t));
  member_aligned_holder holder = {};
  const char *base = reinterpret_cast<const char *>(&holder);
  const char *payload = reinterpret_cast<const char *>(&holder.payload);
  const cxx14::size_t payload_offset =
      static_cast<cxx14::size_t>(payload - base);
  EXPECT_EQ(payload_offset, offsetof(member_aligned_holder, payload));
  EXPECT_EQ(payload_offset % alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(0));
  EXPECT_GT(payload_offset, static_cast<cxx14::size_t>(0));

  over_member_holder over_holder = {};
  const char *over_base = reinterpret_cast<const char *>(&over_holder);
  const char *over_payload = reinterpret_cast<const char *>(&over_holder.payload);
  const cxx14::size_t over_offset =
      static_cast<cxx14::size_t>(over_payload - over_base);
  EXPECT_EQ(over_offset, offsetof(over_member_holder, payload));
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
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(placed) %
                static_cast<std::uintptr_t>(alignof(cxx14::max_align_t)),
            static_cast<std::uintptr_t>(0));
  placed->~max_align_t();

  void *block = ::operator new(64);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(block) %
                static_cast<std::uintptr_t>(alignof(std::max_align_t)),
            static_cast<std::uintptr_t>(0));
  ::operator delete(block);

  cxx14::max_align_t *heap = new cxx14::max_align_t();
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(heap) %
                static_cast<std::uintptr_t>(alignof(std::max_align_t)),
            static_cast<std::uintptr_t>(0));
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
  EXPECT_EQ(payload_offset, offsetof(tls_aligned_probe, payload));
  EXPECT_EQ(payload_offset % alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(0));
  EXPECT_GE(alignof(tls_aligned_probe), alignof(cxx14::max_align_t));
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(&g_tls_max_align) %
                static_cast<std::uintptr_t>(alignof(cxx14::max_align_t)),
            static_cast<std::uintptr_t>(0));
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
  EXPECT_EQ(child_tls_addr %
                static_cast<std::uintptr_t>(alignof(cxx14::max_align_t)),
            static_cast<std::uintptr_t>(0));
}
