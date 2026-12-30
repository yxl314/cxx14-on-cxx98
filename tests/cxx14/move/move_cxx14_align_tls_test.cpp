// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>
#include <type_traits>
#include <utility>

namespace cxx14_std_mode_selfcheck
{
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
}

namespace
{

// 2.0.0 v28（u16 gcc 5.4 -m32 探针一手：alignof(double)=8 而成员上下文布局
// 对齐=4——gcc i386 align-double 分裂脑，编译器自身不可兑现理想值，载体
// 只能按布局对齐放置）。rvalue 载体存放成员的**可满足契约**=编译器在
// 成员上下文实际施加的对齐：以探针结构体（char+T 成员）的 alignof 为预言，
// 全宿主自洽——布局诚实的编译器（u26/c7/w 系 64 位与全部 64 位面）探针值
// =alignof(T) 断言逐位不变；分裂脑宿主按布局值断言（非弱化，是该宿主上
// 唯一有意义且可兑现的载体对齐契约）。
template<typename T>
struct MemberAlignProbe
{
  char c;
  T v;
};

template<typename T>
bool is_aligned(const T* ptr)
{
  return reinterpret_cast<std::size_t>(ptr) %
             alignof(MemberAlignProbe<T>) == 0;
}

struct Align16
{
  alignas(16) long long value;
  Align16() : value(0) {}
  explicit Align16(long long v) : value(v) {}
};

struct Align32
{
  alignas(32) long long value;
  Align32() : value(0) {}
  explicit Align32(long long v) : value(v) {}
};

struct Align64
{
  alignas(64) long long value;
  Align64() : value(0) {}
  explicit Align64(long long v) : value(v) {}
  Align64(const Align64& o) : value(o.value) {}
  Align64(const cxx14::tag<Align64>& o) : value(o.get().value)
  {
    o.get().value = -1;
  }
  Align64& operator=(const Align64& o)
  {
    value = o.value;
    return *this;
  }
  Align64& operator=(const cxx14::tag<Align64>& o)
  {
    value = o.get().value;
    o.get().value = -1;
    return *this;
  }
};

struct Align128
{
  alignas(128) long long value;
  Align128() : value(0) {}
  explicit Align128(long long v) : value(v) {}
  Align128(const Align128& o) : value(o.value) {}
  Align128& operator=(const Align128& o)
  {
    value = o.value;
    return *this;
  }
};

struct Align256
{
  alignas(256) long long value;
  Align256() : value(0) {}
  explicit Align256(long long v) : value(v) {}
  Align256(const Align256& o) : value(o.value) {}
  Align256(const cxx14::tag<Align256>& o) : value(o.get().value)
  {
    o.get().value = -1;
  }
  Align256& operator=(const Align256& o)
  {
    value = o.value;
    return *this;
  }
  Align256& operator=(const cxx14::tag<Align256>& o)
  {
    value = o.get().value;
    o.get().value = -1;
    return *this;
  }
};

struct Over512
{
  alignas(512) long long value;
};

struct FundamentalAligned
{
  alignas(alignof(std::max_align_t)) long long value;
  FundamentalAligned() : value(0) {}
  explicit FundamentalAligned(long long v) : value(v) {}
  FundamentalAligned(const FundamentalAligned& o) : value(o.value) {}
  FundamentalAligned& operator=(const FundamentalAligned& o)
  {
    value = o.value;
    return *this;
  }
};

struct TagCtorNoTagAssign
{
  int value;
  TagCtorNoTagAssign() : value(0) {}
  explicit TagCtorNoTagAssign(int v) : value(v) {}
  TagCtorNoTagAssign(const cxx14::tag<TagCtorNoTagAssign>& o)
    : value(o.get().value) {}
  TagCtorNoTagAssign& operator=(const TagCtorNoTagAssign& o)
  {
    value = o.value;
    return *this;
  }
};

struct TlsRecord
{
  long long value;
  TlsRecord() : value(0) {}
  explicit TlsRecord(long long v) : value(v) {}
  TlsRecord(const TlsRecord& o) : value(o.value) {}
  TlsRecord(const cxx14::tag<TlsRecord>& o) : value(o.get().value)
  {
    o.get().value = -1;
  }
  TlsRecord& operator=(const TlsRecord& o)
  {
    value = o.value;
    return *this;
  }
  TlsRecord& operator=(const cxx14::tag<TlsRecord>& o)
  {
    value = o.get().value;
    o.get().value = -1;
    return *this;
  }
};

thread_local TlsRecord g_tls_record;

TEST(MoveCxx14AlignTls, InPlaceCarrierMeetsBucketAlignment)
{
  char c = 'a';
  cxx14::rvalue<char> rc(c);
  EXPECT_TRUE(is_aligned(&rc.get()));
  EXPECT_EQ('a', rc.get());
  EXPECT_EQ('a', c);

  short s = 2;
  cxx14::rvalue<short> rs(s);
  EXPECT_TRUE(is_aligned(&rs.get()));
  EXPECT_EQ(short(2), rs.get());

  int i = 4;
  cxx14::rvalue<int> ri(i);
  EXPECT_TRUE(is_aligned(&ri.get()));
  EXPECT_EQ(4, ri.get());

  double d = 8.0;
  cxx14::rvalue<double> rd(d);
  EXPECT_TRUE(is_aligned(&rd.get()));
  EXPECT_EQ(8.0, rd.get());

  Align16 a16(16);
  cxx14::rvalue<Align16> r16(a16);
  EXPECT_TRUE(is_aligned(&r16.get()));
  EXPECT_EQ(16LL, r16.get().value);
  EXPECT_EQ(16LL, a16.value);

  Align32 a32(32);
  cxx14::rvalue<Align32> r32(a32);
  EXPECT_TRUE(is_aligned(&r32.get()));
  EXPECT_EQ(32LL, r32.get().value);
  EXPECT_EQ(32LL, a32.value);

  Align64 a64(64);
  cxx14::rvalue<Align64> r64(a64);
  EXPECT_TRUE(is_aligned(&r64.get()));
  EXPECT_EQ(64LL, r64.get().value);
  EXPECT_EQ(-1LL, a64.value);

  Align128 a128(128);
  cxx14::rvalue<Align128> r128(a128);
  EXPECT_TRUE(is_aligned(&r128.get()));
  EXPECT_EQ(128LL, r128.get().value);
  EXPECT_EQ(128LL, a128.value);

  Align256 a256(256);
  cxx14::rvalue<Align256> r256(a256);
  EXPECT_TRUE(is_aligned(&r256.get()));
  EXPECT_EQ(256LL, r256.get().value);
  EXPECT_EQ(-1LL, a256.value);

  Align256 tagged(9);
  cxx14::tag<Align256> tag_value(tagged);
  cxx14::rvalue<Align256> rtag(tag_value);
  EXPECT_TRUE(is_aligned(&rtag.get()));
  EXPECT_EQ(9LL, rtag.get().value);
  EXPECT_EQ(-1LL, tagged.value);

  EXPECT_NE(static_cast<const void*>(&r64.get()),
            static_cast<const void*>(&a64));
  EXPECT_NE(static_cast<const void*>(&r128.get()),
            static_cast<const void*>(&a128));
  EXPECT_NE(static_cast<const void*>(&r256.get()),
            static_cast<const void*>(&a256));
}

TEST(MoveCxx14AlignTls, SwapAndExchangePreserveOverAlignedStorage)
{
  Align64 a(1), b(2);
  EXPECT_TRUE(is_aligned(&a));
  EXPECT_TRUE(is_aligned(&b));
  cxx14::swap(a, b);
  EXPECT_EQ(2LL, a.value);
  EXPECT_EQ(1LL, b.value);
  EXPECT_TRUE(is_aligned(&a));
  EXPECT_TRUE(is_aligned(&b));
  cxx14::swap(a, a);
  EXPECT_EQ(2LL, a.value);

  Align256 c(3), d(4);
  EXPECT_TRUE(is_aligned(&c));
  EXPECT_TRUE(is_aligned(&d));
  cxx14::swap(c, d);
  EXPECT_EQ(4LL, c.value);
  EXPECT_EQ(3LL, d.value);
  EXPECT_TRUE(is_aligned(&c));
  EXPECT_TRUE(is_aligned(&d));

  Align128 e(5), f(6);
  cxx14::swap(e, f);
  EXPECT_EQ(6LL, e.value);
  EXPECT_EQ(5LL, f.value);
  EXPECT_TRUE(is_aligned(&e));
  EXPECT_TRUE(is_aligned(&f));

  Align64 g(7), h(8);
  cxx14::rvalue<Align64> old_g = cxx14::exchange(g, cxx14::move(h));
  EXPECT_TRUE(is_aligned(&old_g.get()));
  EXPECT_EQ(7LL, old_g.get().value);
  EXPECT_EQ(8LL, g.value);
  EXPECT_EQ(-1LL, h.value);

  TagCtorNoTagAssign p(10), q(11);
  cxx14::rvalue<TagCtorNoTagAssign> old_p =
    cxx14::exchange(p, cxx14::move(q));
  EXPECT_EQ(10, old_p.get().value);
  EXPECT_EQ(11, p.value);
  EXPECT_EQ(11, q.value);

  Align128 m(12), n(13);
  Align128 old_m = cxx14::exchange(m, n);
  EXPECT_TRUE(is_aligned(&old_m));
  EXPECT_EQ(12LL, old_m.value);
  EXPECT_EQ(13LL, m.value);
  EXPECT_EQ(13LL, n.value);

  Align64 x(14);
  cxx14::rvalue<Align64> via_move(cxx14::move_if_noexcept(x));
  EXPECT_TRUE(is_aligned(&via_move.get()));
  EXPECT_EQ(14LL, via_move.get().value);
  EXPECT_EQ(-1LL, x.value);

  Align128 y(15);
  EXPECT_EQ(&y, &cxx14::move_if_noexcept(y));
}

TEST(MoveCxx14AlignTls, HeapPathWithinMaxAlign)
{
  FundamentalAligned source(5);
  EXPECT_TRUE(is_aligned(&source));

  cxx14::rvalue<FundamentalAligned> carrier(source);
  EXPECT_TRUE(is_aligned(&carrier.get()));
  EXPECT_EQ(5LL, carrier.get().value);
  EXPECT_EQ(5LL, source.value);

  cxx14::rvalue<FundamentalAligned> by_copy = cxx14::make_rvalue_copy(source);
  EXPECT_TRUE(is_aligned(&by_copy.get()));
  EXPECT_EQ(5LL, by_copy.get().value);
  EXPECT_EQ(5LL, source.value);

  FundamentalAligned* heap = by_copy.release();
  ASSERT_TRUE(heap != 0);
  EXPECT_TRUE(is_aligned(heap));
  EXPECT_EQ(5LL, heap->value);
  delete heap;

  FundamentalAligned* raw = new FundamentalAligned(7);
  EXPECT_TRUE(is_aligned(raw));
  cxx14::rvalue<FundamentalAligned> from_new = cxx14::make_rvalue(raw);
  EXPECT_TRUE(is_aligned(&from_new.get()));
  EXPECT_EQ(7LL, from_new.get().value);
}

TEST(MoveCxx14AlignTls, ThreadLocalObjectComposesWithMoveAndSwap)
{
  EXPECT_EQ(0LL, g_tls_record.value);
  EXPECT_TRUE(is_aligned(&g_tls_record));

  TlsRecord local(7);
  cxx14::swap(g_tls_record, local);
  EXPECT_EQ(7LL, g_tls_record.value);
  EXPECT_EQ(0LL, local.value);
  EXPECT_TRUE(is_aligned(&g_tls_record));

  TlsRecord next(9);
  cxx14::rvalue<TlsRecord> old = cxx14::exchange(g_tls_record, cxx14::move(next));
  EXPECT_TRUE(is_aligned(&old.get()));
  EXPECT_EQ(7LL, old.get().value);
  EXPECT_EQ(9LL, g_tls_record.value);
  EXPECT_EQ(-1LL, next.value);

  cxx14::rvalue<TlsRecord> carried(g_tls_record);
  EXPECT_TRUE(is_aligned(&carried.get()));
  EXPECT_EQ(9LL, carried.get().value);
  EXPECT_EQ(-1LL, g_tls_record.value);
  EXPECT_NE(static_cast<const void*>(&carried.get()),
            static_cast<const void*>(&g_tls_record));

  g_tls_record.value = 11;
  long long seen_initial = -99;
  long long seen_after_swap = -99;
  long long seen_after_steal = -99;
  std::thread worker([&seen_initial, &seen_after_swap, &seen_after_steal]() {
    seen_initial = g_tls_record.value;
    TlsRecord local_in_thread(22);
    cxx14::swap(g_tls_record, local_in_thread);
    seen_after_swap = g_tls_record.value;
    cxx14::rvalue<TlsRecord> thread_carried(g_tls_record);
    seen_after_steal = thread_carried.get().value;
  });
  worker.join();

  EXPECT_EQ(0LL, seen_initial);
  EXPECT_EQ(22LL, seen_after_swap);
  EXPECT_EQ(22LL, seen_after_steal);
  EXPECT_EQ(11LL, g_tls_record.value);
  EXPECT_TRUE(is_aligned(&g_tls_record));
}

}
