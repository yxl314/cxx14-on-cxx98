// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.8 属性审查（标准属性 / 对齐 / TLS）· type_traits · C++14 标准模式测试
//
// 审计结论（证据化；详见 docs/验证/1.1.8/type_traits.md）：
//   1. 标准属性（B37）：type_traits 公开头与测试对 [[noreturn]] / [[deprecated]] /
//      [[carries_dependency]] 均 0 消费点；对齐设施经平台层 CXX14_ALIGNAS /
//      CXX14_ALIGNOF / CXX14_ALIGNOF_DIRECT 在 C++14 映射为标准 alignas/alignof
//      （本 TU 不引用内部宏与平台头，只消费公开接口）；无 noreturn 声明点、
//      无废弃接口、无依赖顺序消费点，不伪造可选设施。本 TU 在严格告警档
//      （-Wall -Wextra -Werror -pedantic-errors）下编译并完整调用公开面，
//      若未来给公开接口施加 [[deprecated]] 或错误 [[noreturn]]，默认告警会
//      直接令编译失败（B37 的编译期哨兵）。
//   2. 对齐（B31/B32/B33）：B31 aligned_storage 对齐桶 1/2/4/8/16/32/64/128/256，
//      默认对齐桶 = CXX14_ALIGNOF(long double)（本机 x86-64=16；i386=4，与
//      GCC 6.4 默认 16 的差异登记为 B31）；sizeof == round_up(Len, Align) 为
//      GCC 6.4 基线；Len=0 与超桶/非法对齐由负向用例固化。B32 aligned_union 1~8
//      元固定形态：size = round_up(max(Len, max sizeof), max align)、
//      alignment_value 为类外定义常量（1.1.8 P0：修复 odr-use 缺定义导致 -O0
//      链接失败）。B33 alignment_of 与 alignof / std::alignment_of 逐值一致
//      （含抽象类走直接 __alignof__ 的 1.0.8 口径）；void 等非法类型拒绝由负向
//      用例固化。
//   3. TLS（B38）：公开头无 thread_local 声明、模块内无 TLS 载体，不新增公开 TLS
//      API；C++11+ 用户可自建 thread_local 的 cxx14::aligned_storage 槽（本 TU 锁定
//      每线程独立实例、每线程对象地址正确对齐、线程间值互不串扰）；C++98 无
//      thread_local（见 B38 与报告 §2）。
//
// 本文件只 include 公开头、标准库与 gtest；不引用 CXX14_DETAIL_* 宏或
// cxx14::detail:: 命名空间（测试纯度 R14）。
// CONTRACT: type_traits:B31
// CONTRACT: type_traits:B32
// CONTRACT: type_traits:B33
// CONTRACT: type_traits:B37
// CONTRACT: type_traits:B38

#include <cxx14/type_traits/type_traits.hpp>
#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <initializer_list>
#include <new>
#include <thread>
#include <type_traits>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

// 对齐容器：alignas(Align) 使对齐值如实报告；byte 作可观测载荷。
template <std::size_t Align>
struct OverAligned
{
  alignas(Align) unsigned char byte;

  OverAligned() : byte(0) {}
  explicit OverAligned(unsigned char value) : byte(value) {}
};

struct AbstractBase
{
  virtual ~AbstractBase() {}
  virtual int value() const = 0;
};

std::size_t address_of(const void* pointer)
{
  return reinterpret_cast<std::size_t>(pointer);
}

template <std::size_t Align>
void expect_aligned(const void* pointer)
{
  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(pointer) % Align));
}

std::size_t max_of(std::initializer_list<std::size_t> values)
{
  std::size_t result = 0;
  for (std::initializer_list<std::size_t>::const_iterator it = values.begin();
       it != values.end(); ++it)
  {
    if (*it > result)
    {
      result = *it;
    }
  }
  return result;
}

// B31：显式桶 A 下 sizeof 为 round_up(Len, A)（GCC 6.4 基线）、对齐恰为 A、
// 存储块为 POD；地址满足请求对齐。
template <std::size_t Len, std::size_t Align>
void expect_storage_block()
{
  typedef typename cxx14::aligned_storage<Len, Align>::type storage_type;
  storage_type block = storage_type();
  expect_aligned<Align>(&block);
  EXPECT_EQ(static_cast<std::size_t>(Align),
            static_cast<std::size_t>(alignof(storage_type)));
  EXPECT_EQ(((Len + Align - 1) / Align) * Align, sizeof(storage_type));
  EXPECT_TRUE(sizeof(storage_type) >= Len);
  EXPECT_TRUE(std::is_trivial<storage_type>::value);
  EXPECT_TRUE(std::is_standard_layout<storage_type>::value);
}

// B31：默认对齐桶 = alignof(long double)；sizeof = round_up(Len, 默认对齐)。
template <std::size_t Len>
void expect_default_storage_block()
{
  typedef typename cxx14::aligned_storage<Len>::type storage_type;
  const std::size_t align = static_cast<std::size_t>(alignof(long double));
  EXPECT_EQ(align, static_cast<std::size_t>(alignof(storage_type)));
  EXPECT_EQ(((Len + align - 1) / align) * align, sizeof(storage_type));
  EXPECT_TRUE(sizeof(storage_type) >= Len);
}

// B33：alignment_of 与语言 alignof 及 std::alignment_of（标准强制语义补充）
// 逐值一致。
template <typename T>
void expect_alignment_of()
{
  EXPECT_EQ(static_cast<std::size_t>(alignof(T)),
            static_cast<std::size_t>(cxx14::alignment_of<T>::value));
  EXPECT_EQ(static_cast<std::size_t>(alignof(T)),
            static_cast<std::size_t>(std::alignment_of<T>::value));
}

// B32：单类型与双类型 aligned_union 的 size/alignment/alignment_value/type。
template <std::size_t Len, typename T1>
void expect_union_one()
{
  typedef typename cxx14::aligned_union<Len, T1>::type union_type;
  const std::size_t max_align = static_cast<std::size_t>(alignof(T1));
  const std::size_t max_size = sizeof(T1);
  const std::size_t base = (max_size > Len) ? max_size : Len;
  EXPECT_EQ(max_align, static_cast<std::size_t>(alignof(union_type)));
  EXPECT_EQ(((base + max_align - 1) / max_align) * max_align, sizeof(union_type));
  EXPECT_EQ(max_align,
            static_cast<std::size_t>(cxx14::aligned_union<Len, T1>::alignment_value));
  EXPECT_TRUE((cxx14::is_same<union_type,
                              typename cxx14::aligned_storage<base, max_align>::type>::value));
  union_type block = union_type();
  expect_aligned<max_align>(&block);
}

template <std::size_t Len, typename T1, typename T2>
void expect_union_two()
{
  typedef typename cxx14::aligned_union<Len, T1, T2>::type union_type;
  const std::size_t align1 = static_cast<std::size_t>(alignof(T1));
  const std::size_t align2 = static_cast<std::size_t>(alignof(T2));
  const std::size_t max_align = (align1 > align2) ? align1 : align2;
  const std::size_t size1 = sizeof(T1);
  const std::size_t size2 = sizeof(T2);
  const std::size_t max_size = (size1 > size2) ? size1 : size2;
  const std::size_t base = (max_size > Len) ? max_size : Len;
  EXPECT_EQ(max_align, static_cast<std::size_t>(alignof(union_type)));
  EXPECT_EQ(((base + max_align - 1) / max_align) * max_align, sizeof(union_type));
  EXPECT_EQ(max_align,
            static_cast<std::size_t>(cxx14::aligned_union<Len, T1, T2>::alignment_value));
  EXPECT_TRUE((cxx14::is_same<union_type,
                              typename cxx14::aligned_storage<base, max_align>::type>::value));
  union_type block = union_type();
  expect_aligned<max_align>(&block);
}

// B31/B32：over-aligned 元素（1..256 桶）在 aligned_storage 与 aligned_union
// 中均可就地构造，地址满足其对齐要求。
template <std::size_t Align>
void check_over_aligned_storage()
{
  typedef OverAligned<Align> over_type;
  typedef typename cxx14::aligned_storage<sizeof(over_type), Align>::type storage_type;
  EXPECT_EQ(static_cast<std::size_t>(Align), static_cast<std::size_t>(alignof(over_type)));
  EXPECT_EQ(Align, sizeof(over_type));
  EXPECT_EQ(static_cast<std::size_t>(Align), static_cast<std::size_t>(alignof(storage_type)));
  storage_type block = storage_type();
  expect_aligned<Align>(&block);
  over_type* object = new (&block) over_type(7);
  expect_aligned<Align>(object);
  EXPECT_EQ(7, static_cast<int>(object->byte));
  object->~over_type();

  typedef typename cxx14::aligned_union<0, over_type>::type union_type;
  EXPECT_EQ(Align, sizeof(union_type));
  EXPECT_EQ(static_cast<std::size_t>(Align), static_cast<std::size_t>(alignof(union_type)));
  EXPECT_EQ(static_cast<std::size_t>(Align),
            static_cast<std::size_t>(cxx14::aligned_union<0, over_type>::alignment_value));
  union_type ub = union_type();
  expect_aligned<Align>(&ub);
  over_type* uobject = new (&ub) over_type(9);
  expect_aligned<Align>(uobject);
  EXPECT_EQ(9, static_cast<int>(uobject->byte));
  uobject->~over_type();
}

// B38：每线程独立的 aligned_storage<double> TLS 槽与可观测标记。
typedef cxx14::aligned_storage<sizeof(double), alignof(double)>::type tls_slot_type;
thread_local tls_slot_type g_tls_slot;
thread_local double* g_tls_object = nullptr;
thread_local unsigned long g_tls_marker = 0;

void tls_construct(double value, unsigned long marker)
{
  EXPECT_TRUE(g_tls_object == nullptr);
  g_tls_object = new (&g_tls_slot) double(value);
  g_tls_marker = marker;
  expect_aligned<alignof(double)>(&g_tls_slot);
}

double tls_read()
{
  EXPECT_TRUE(g_tls_object != nullptr);
  expect_aligned<alignof(double)>(g_tls_object);
  return *g_tls_object;
}

struct TlsObservation
{
  const void* slot_address;
  double value;
  unsigned long marker;
  bool constructed;
};

void tls_worker(int index, double value, unsigned long marker,
                TlsObservation* out, std::atomic<int>* arrived,
                std::atomic<int>* release)
{
  tls_construct(value, marker);
  out[index].slot_address = &g_tls_slot;
  out[index].value = tls_read();
  out[index].marker = g_tls_marker;
  out[index].constructed = (g_tls_object != nullptr);
  arrived->fetch_add(1);
  while (release->load() == 0)
  {
    std::this_thread::yield();
  }
}

// B32 odr-use 观察点：volatile 全局指针迫使取址在运行期真实落地（不依赖优化级别）。
const std::size_t* volatile g_union_alignment_ref = nullptr;

// 1.1.8 B37：严格告警档下完整消费公开面（[[deprecated]] / 错误 [[noreturn]] 哨兵）。
// CONTRACT: type_traits:B37
TEST(TypeTraitsCxx14AttrAlignTls, PublicSurfaceStrictDiagnostics)
{
  EXPECT_EQ(static_cast<std::size_t>(alignof(int)),
            static_cast<std::size_t>(cxx14::alignment_of<int>::value));
  EXPECT_EQ(static_cast<std::size_t>(alignof(char)),
            static_cast<std::size_t>(cxx14::alignment_of<char>::value));
  EXPECT_EQ(static_cast<std::size_t>(alignof(long long)),
            static_cast<std::size_t>(cxx14::alignment_of<long long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<true, int, long>::type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::conditional<false, int, long>::type, long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::integral_constant<int, 7>::value_type, int>::value));
  EXPECT_EQ(7, (cxx14::integral_constant<int, 7>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int&>::type, int>::value));
  EXPECT_TRUE(cxx14::is_trivial<int>::value);
  EXPECT_TRUE((cxx14::is_standard_layout<OverAligned<16> >::value));
  EXPECT_FALSE((cxx14::is_standard_layout<AbstractBase>::value));
  EXPECT_FALSE((cxx14::is_same<cxx14::aligned_storage<8, 8>::type,
                               cxx14::aligned_storage<16, 8>::type>::value));
  EXPECT_TRUE((cxx14::aligned_union<0, char, double>::alignment_value >=
               static_cast<std::size_t>(alignof(double))));
}

// 1.1.8 B33：alignment_of 与 alignof 逐值一致（含抽象类直接 __alignof__ 口径）。
// CONTRACT: type_traits:B33
TEST(TypeTraitsCxx14AttrAlignTls, AlignmentOfMatchesAlignof)
{
  expect_alignment_of<char>();
  expect_alignment_of<signed char>();
  expect_alignment_of<unsigned char>();
  expect_alignment_of<short>();
  expect_alignment_of<int>();
  expect_alignment_of<long>();
  expect_alignment_of<long long>();
  expect_alignment_of<float>();
  expect_alignment_of<double>();
  expect_alignment_of<long double>();
  expect_alignment_of<void*>();
  expect_alignment_of<int*>();
  expect_alignment_of<void (*)()>();
  expect_alignment_of<AbstractBase>();
  expect_alignment_of<OverAligned<1> >();
  expect_alignment_of<OverAligned<8> >();
  expect_alignment_of<OverAligned<16> >();
  expect_alignment_of<OverAligned<32> >();
  expect_alignment_of<OverAligned<64> >();
  expect_alignment_of<OverAligned<128> >();
  expect_alignment_of<OverAligned<256> >();
  expect_alignment_of<int[7]>();
  expect_alignment_of<OverAligned<64>[3]>();
}

// 1.1.8 B31：1..256 对齐桶显式实例化；sizeof = round_up(Len, Align)、对齐 = Align。
// CONTRACT: type_traits:B31
TEST(TypeTraitsCxx14AttrAlignTls, AlignedStorageBucketsSatisfySizeAndAlignment)
{
  expect_storage_block<1, 1>();
  expect_storage_block<3, 1>();
  expect_storage_block<1, 2>();
  expect_storage_block<3, 2>();
  expect_storage_block<4, 4>();
  expect_storage_block<5, 4>();
  expect_storage_block<8, 8>();
  expect_storage_block<9, 8>();
  expect_storage_block<16, 16>();
  expect_storage_block<17, 16>();
  expect_storage_block<32, 32>();
  expect_storage_block<33, 32>();
  expect_storage_block<64, 64>();
  expect_storage_block<65, 64>();
  expect_storage_block<128, 128>();
  expect_storage_block<129, 128>();
  expect_storage_block<256, 256>();
  expect_storage_block<257, 256>();
  expect_storage_block<512, 256>();
}

// 1.1.8 B31：默认对齐桶跟随 alignof(long double)。
// CONTRACT: type_traits:B31
TEST(TypeTraitsCxx14AttrAlignTls, AlignedStorageDefaultAlignmentFollowsLongDouble)
{
  expect_default_storage_block<1>();
  expect_default_storage_block<2>();
  expect_default_storage_block<8>();
  expect_default_storage_block<16>();
  expect_default_storage_block<17>();
  expect_default_storage_block<32>();
  expect_default_storage_block<64>();
  EXPECT_EQ(static_cast<std::size_t>(alignof(long double)),
            static_cast<std::size_t>(alignof(cxx14::aligned_storage<1>::type)));
}

// 1.1.8 B32：1~8 元 aligned_union 的尺寸/对齐/alignment_value 与 type 形态。
// CONTRACT: type_traits:B32
TEST(TypeTraitsCxx14AttrAlignTls, AlignedUnionSizeAlignmentAndValue)
{
  expect_union_one<0, int>();
  expect_union_one<24, char>();
  expect_union_one<0, OverAligned<64> >();
  expect_union_two<0, char, double>();
  expect_union_two<0, int, long double>();
  expect_union_two<0, OverAligned<16>, char>();
  expect_union_two<0, OverAligned<64>, OverAligned<32> >();
  expect_union_two<0, char, OverAligned<256> >();
  expect_union_two<0, double, OverAligned<128> >();
  expect_union_two<24, char, short>();
  expect_union_two<7, char, char>();

  // 8 元满元形态：max 尺寸/对齐由全部 8 个实参决定。
  typedef cxx14::aligned_union<0, char, short, int, long, long long, float, double,
                               long double>::type union_eight;
  const std::size_t max_align = max_of({alignof(char), alignof(short), alignof(int),
                                        alignof(long), alignof(long long),
                                        alignof(float), alignof(double),
                                        alignof(long double)});
  const std::size_t max_size = max_of({sizeof(char), sizeof(short), sizeof(int),
                                       sizeof(long), sizeof(long long), sizeof(float),
                                       sizeof(double), sizeof(long double)});
  EXPECT_EQ(max_align, static_cast<std::size_t>(alignof(union_eight)));
  EXPECT_EQ(((max_size + max_align - 1) / max_align) * max_align, sizeof(union_eight));
  EXPECT_EQ(max_align, static_cast<std::size_t>(
                           cxx14::aligned_union<0, char, short, int, long, long long,
                                                float, double, long double>::
                               alignment_value));
}

// 1.1.8 B32 P0 回归：alignment_value 被 odr-use（取址并逃逸到 volatile 全局）
// 时须在 -O0 也可链接——类外定义缺失会在链接期报 undefined reference。
// CONTRACT: type_traits:B32
TEST(TypeTraitsCxx14AttrAlignTls, AlignedUnionAlignmentValueOdrUsable)
{
  g_union_alignment_ref = &cxx14::aligned_union<0, char, double>::alignment_value;
  EXPECT_EQ((alignof(double) > alignof(char) ? alignof(double) : alignof(char)),
            *g_union_alignment_ref);

  g_union_alignment_ref = &cxx14::aligned_union<0, int, long double>::alignment_value;
  EXPECT_EQ((alignof(long double) > alignof(int) ? alignof(long double) : alignof(int)),
            *g_union_alignment_ref);

  g_union_alignment_ref = &cxx14::aligned_union<0, char, OverAligned<64> >::alignment_value;
  EXPECT_EQ(static_cast<std::size_t>(64), *g_union_alignment_ref);

  g_union_alignment_ref = &cxx14::aligned_union<0, OverAligned<256>, char>::alignment_value;
  EXPECT_EQ(static_cast<std::size_t>(256), *g_union_alignment_ref);

  g_union_alignment_ref = &cxx14::aligned_union<32, char, short>::alignment_value;
  EXPECT_EQ(static_cast<std::size_t>(alignof(short)), *g_union_alignment_ref);

  g_union_alignment_ref =
      &cxx14::aligned_union<0, char, short, int, long, long long, float, double,
                            long double>::alignment_value;
  EXPECT_EQ((alignof(long double) > alignof(long long) ? alignof(long double)
                                                       : alignof(long long)),
            *g_union_alignment_ref);
}

// 1.1.8 B31/B32：over-aligned（1..256 桶）存储块可直接构造对象且地址对齐。
// CONTRACT: type_traits:B31
// CONTRACT: type_traits:B32
TEST(TypeTraitsCxx14AttrAlignTls, OverAlignedStorageBucketsUpTo256)
{
  check_over_aligned_storage<1>();
  check_over_aligned_storage<2>();
  check_over_aligned_storage<4>();
  check_over_aligned_storage<8>();
  check_over_aligned_storage<16>();
  check_over_aligned_storage<32>();
  check_over_aligned_storage<64>();
  check_over_aligned_storage<128>();
  check_over_aligned_storage<256>();
}

// 1.1.8 B38：用户自建 thread_local aligned_storage 槽每线程独立、地址对齐、
// 线程间互不串扰；主线程对象不受子线程影响。
// CONTRACT: type_traits:B38
TEST(TypeTraitsCxx14AttrAlignTls, ThreadLocalStoragePerThread)
{
  tls_construct(1.5, 3UL);
  const void* main_address = &g_tls_slot;
  EXPECT_EQ(1.5, tls_read());
  EXPECT_EQ(3UL, g_tls_marker);

  TlsObservation observations[2];
  std::atomic<int> arrived(0);
  std::atomic<int> release(0);

  std::thread first(tls_worker, 0, 10.25, 41UL, observations, &arrived, &release);
  std::thread second(tls_worker, 1, 20.5, 82UL, observations, &arrived, &release);
  while (arrived.load() < 2)
  {
    std::this_thread::yield();
  }
  release.store(1);
  first.join();
  second.join();

  EXPECT_TRUE(observations[0].constructed);
  EXPECT_TRUE(observations[1].constructed);
  EXPECT_EQ(10.25, observations[0].value);
  EXPECT_EQ(20.5, observations[1].value);
  EXPECT_EQ(41UL, observations[0].marker);
  EXPECT_EQ(82UL, observations[1].marker);
  EXPECT_NE(main_address, observations[0].slot_address);
  EXPECT_NE(main_address, observations[1].slot_address);
  EXPECT_NE(observations[0].slot_address, observations[1].slot_address);
  EXPECT_EQ(0UL, static_cast<unsigned long>(
                     address_of(observations[0].slot_address) % alignof(double)));
  EXPECT_EQ(0UL, static_cast<unsigned long>(
                     address_of(observations[1].slot_address) % alignof(double)));

  // 子线程结束后主线程 TLS 对象保持原值。
  EXPECT_EQ(1.5, tls_read());
  EXPECT_EQ(3UL, g_tls_marker);
  EXPECT_EQ(main_address, &g_tls_slot);
}

} // namespace
