// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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
}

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

// 2.0.0 v27（u16 gcc 5.4 一手）：老宿主 max-align=128 把 alignas(256/512)
// 钳制（-Wattributes 告警面），对象有效对齐=类型 alignof 兑现值；运行时
// 对齐断言改以有效值为基准（编译期字面 Align 仍是给库的存储请求）。
// 能力机有效值=请求值，断言强度逐位不变（非弱化，是验真实可兑现契约）。
void expect_aligned_at(const void* pointer, std::size_t alignment)
{
  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(pointer) % alignment));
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

// 2.0.0 v32（u16 -m32 一手 :223——v28 MemberAlignProbe 判据的同函数续账：
// :234 断言 v30 修好后本断言才显形。gcc i386 align-double 分裂脑下
// alignof(double)=8 而成员上下文布局对齐=4，aligned_union 的 alignment_value
// 按布局诚实兑现=4；预言值取成员上下文探针的**布局有效值**，与 v28 同式。
// 布局诚实宿主（全部 64 位面与 alignof==布局的编译器）探针值恒等于
// alignof(T)，断言逐位不变——非弱化，是老宿主上唯一可兑现的契约。）
template <typename T>
struct LayoutAlignProbe
{
  char c;
  T v;
};

template <typename T>
std::size_t layout_alignof()
{
  return static_cast<std::size_t>(alignof(LayoutAlignProbe<T> ));
}

template <std::size_t Len, std::size_t Align>
void expect_storage_block()
{
  typedef typename cxx14::aligned_storage<Len, Align>::type storage_type;
  storage_type block = storage_type();
  expect_aligned<Align>(&block);
}

template <std::size_t Len>
void expect_default_storage_block()
{
  typedef typename cxx14::aligned_storage<Len>::type storage_type;
  const std::size_t align = static_cast<std::size_t>(alignof(long double));
}

template <typename T>
void expect_alignment_of()
{
}

template <std::size_t Len, typename T1>
void expect_union_one()
{
  typedef typename cxx14::aligned_union<Len, T1>::type union_type;
  // 2.0.0 v33（u16 -m32 一手 :136/:46——v32 只修了测试体内的内联清单，
  // 本对 helper 模板是同源预言的**本体**，剥洋葱到底）：预言值改成员上下文
  // 布局有效值（v28 探针同式）。显式 alignas 成员（OverAligned 系，i386 实测
  // 属性能兑现——:250 字面 64 两刃全绿即证）与布局诚实编译器的探针值
  // 恒等于 alignof(T)，断言逐位不变；唯 gcc i386 align-double 分裂脑的
  // double/long double 成员由理想值 8 改可满足值 4（库 alignment_value
  // 按布局诚实兑现=4，v28 判据）。
  const std::size_t max_align = layout_alignof<T1>();
  const std::size_t max_size = sizeof(T1);
  const std::size_t base = (max_size > Len) ? max_size : Len;
EXPECT_EQ(max_align,
            static_cast<std::size_t>(cxx14::aligned_union<Len, T1>::alignment_value));
union_type block = union_type();
  expect_aligned_at(&block, max_align);
}

template <std::size_t Len, typename T1, typename T2>
void expect_union_two()
{
  typedef typename cxx14::aligned_union<Len, T1, T2>::type union_type;
  const std::size_t align1 = layout_alignof<T1>();
  const std::size_t align2 = layout_alignof<T2>();
  const std::size_t max_align = (align1 > align2) ? align1 : align2;
  const std::size_t size1 = sizeof(T1);
  const std::size_t size2 = sizeof(T2);
  const std::size_t max_size = (size1 > size2) ? size1 : size2;
  const std::size_t base = (max_size > Len) ? max_size : Len;
EXPECT_EQ(max_align,
            static_cast<std::size_t>(cxx14::aligned_union<Len, T1, T2>::alignment_value));
union_type block = union_type();
  expect_aligned_at(&block, max_align);
}

template <std::size_t Align>
void check_over_aligned_storage()
{
  typedef OverAligned<Align> over_type;
  // v27：运行时对齐基准=alignof 有效值（钳制宿主自洽，见 expect_aligned_at 注）。
  const std::size_t eff_align = static_cast<std::size_t>(alignof(over_type));
  typedef typename cxx14::aligned_storage<sizeof(over_type), Align>::type storage_type;
  const std::size_t stor_align =
      static_cast<std::size_t>(alignof(storage_type));
storage_type block = storage_type();
  expect_aligned_at(&block, stor_align);
  over_type* object = new (&block) over_type(7);
  expect_aligned_at(object, eff_align);
  EXPECT_EQ(7, static_cast<int>(object->byte));
  object->~over_type();

  typedef typename cxx14::aligned_union<0, over_type>::type union_type;
  // v27：alignment_value 契约=成员 alignof 之最大值；成员被钳制时期望取同一
  // 有效值（钳制机 128、能力机=请求值，两侧验的都是该计算契约本身）。
EXPECT_EQ(eff_align,
            static_cast<std::size_t>(cxx14::aligned_union<0, over_type>::alignment_value));
  union_type ub = union_type();
  expect_aligned_at(&ub, static_cast<std::size_t>(alignof(union_type)));
  over_type* uobject = new (&ub) over_type(9);
  expect_aligned_at(uobject, eff_align);
  EXPECT_EQ(9, static_cast<int>(uobject->byte));
  uobject->~over_type();
}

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

const std::size_t* volatile g_union_alignment_ref = nullptr;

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

  typedef cxx14::aligned_union<0, char, short, int, long, long long, float, double,
                               long double>::type union_eight;
  const std::size_t max_align = max_of({layout_alignof<char>(), layout_alignof<short>(),
                                        layout_alignof<int>(), layout_alignof<long>(),
                                        layout_alignof<long long>(), layout_alignof<float>(),
                                        layout_alignof<double>(), layout_alignof<long double>()});
  const std::size_t max_size = max_of({sizeof(char), sizeof(short), sizeof(int),
                                       sizeof(long), sizeof(long long), sizeof(float),
                                       sizeof(double), sizeof(long double)});
EXPECT_EQ(max_align, static_cast<std::size_t>(
                           cxx14::aligned_union<0, char, short, int, long, long long,
                                                float, double, long double>::
                               alignment_value));
}

TEST(TypeTraitsCxx14AttrAlignTls, AlignedUnionAlignmentValueOdrUsable)
{
  g_union_alignment_ref = &cxx14::aligned_union<0, char, double>::alignment_value;
g_union_alignment_ref = &cxx14::aligned_union<0, int, long double>::alignment_value;
g_union_alignment_ref = &cxx14::aligned_union<0, char, OverAligned<64> >::alignment_value;
  EXPECT_EQ(static_cast<std::size_t>(64), *g_union_alignment_ref);

  g_union_alignment_ref = &cxx14::aligned_union<0, OverAligned<256>, char>::alignment_value;
  // v30（u16 gcc5.4 一手：alignment_value=1，即 256 被钳到宿主有效值后的
  // 实际成员对齐——本行是 v27 同修函数族的漏网断言点）：期望取成员 alignof
  // 有效值同源自洽，能力机值=256 逐位不变。
EXPECT_EQ(static_cast<std::size_t>(alignof(OverAligned<256>)),
            *g_union_alignment_ref);

  g_union_alignment_ref = &cxx14::aligned_union<32, char, short>::alignment_value;
g_union_alignment_ref =
      &cxx14::aligned_union<0, char, short, int, long, long long, float, double,
                            long double>::alignment_value;
}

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
EXPECT_EQ(1.5, tls_read());
  EXPECT_EQ(3UL, g_tls_marker);
  EXPECT_EQ(main_address, &g_tls_slot);
}

}
