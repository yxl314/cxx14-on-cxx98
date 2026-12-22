// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move · C++14 标准模式 alignas/alignof/thread_local 属性审查（1.1.8）
//
// 审查口径（C++14 标准 / GCC 6.4 参考实现 / 审查范围 §5）：
//   * 对齐桶：契约 #4/#33 声明 rvalue<T> 载体覆盖 1/2/4/8/16/32/64/128/256
//     对齐桶。C++14 档 cxx14::alignment_of<T> 由标准 alignof 提供，应与
//     alignof(T)、std::alignment_of<T> 逐桶一致；超 256 桶（如 alignas(512)）
//     的 alignment_of 仍须报告真实对齐值，载体实例化由 aligned_storage 拒绝
//     （不静默错位；负向 tests/negative/move/neg_move_rvalue_align_over_256_bucket.cpp）。
//   * 载体对齐：alignof(rvalue<T>) >= alignof(T)，sizeof(rvalue<T>) 为对齐值
//     整数倍；就地对象地址满足对齐桶（#33）。
//   * max_align_t / over-aligned：C++14 全局 operator new 只保证
//     alignof(std::max_align_t) 的基本对齐。对齐 == max_align_t 的类型走堆路径
//     （make_rvalue / make_rvalue_copy / release()）必须满足自身对齐；对齐 >
//     max_align_t 的堆对象对齐是 C++17 前环境级限制（契约 §6 第 5 条 B 边界，
//     非本模块缺陷），载体栈内就地存储不受影响。
//   * thread_local：C++14 标准存储期说明符。move 公开面不提供 TLS API（内部
//     TLS 载体在并发/平台层，B/C 登记）；本用例验证 thread_local 对象可被
//     swap/exchange/rvalue 消费且载体保持对齐，并且 thread_local 实例按线程
//     独立（子线程不读写主线程实例）。
//   * [[noreturn]]：move 公开函数无 noreturn 声明（grep 证据见 1.1.8 报告），
//     不在本用例伪造消费点；noexcept/throw() 交互用 static_assert 锁
//     tag/move/fwd 的无条件 noexcept，不引入任何 throw() 回退。
#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>
#include <type_traits>
#include <utility>

namespace cxx14_std_mode_selfcheck
{
// 纯语言设施自检：循环体 constexpr 为 C++14 新增（C++11 不允许），
// 不依赖任何配置宏；旧标准模式编译即失败。
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

namespace
{

// 对齐辅助：返回对象地址是否为 alignof(T) 的整数倍。
template<typename T>
bool is_aligned(const T* ptr)
{
  return reinterpret_cast<std::size_t>(ptr) % alignof(T) == 0;
}

// 对齐桶 16/32：纯拷贝类型（无 tag 入口，载体回退拷贝，源不变）。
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

// 对齐桶 64：tag 移动类型（tag 构造/赋值把源置 -1，便于观察窃取路径）。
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

// 对齐桶 128：纯拷贝类型（over-aligned 的拷贝回退路径）。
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

// 对齐桶 256：tag 移动类型（载体支持的最大对齐桶）。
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

// 超 256 桶：只用于 alignment_of 真实值对拍，不实例化 rvalue 载体
// （载体超桶拒绝由负向用例固化）。
struct Over512
{
  alignas(512) long long value;
};

// 对齐恰为 alignof(std::max_align_t) 的纯拷贝类型：堆路径（new T）属于
// “基本对齐”保证范围，必须满足自身对齐。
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

// exchange(tag 入口) 的拷贝赋值回退形态：有 tag 构造、无 tag 赋值、可拷贝
// 赋值（has_tag_ctor=true / has_tag_assign=false / has_copy_assign=true）。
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

// 非平凡 TLS 对象类型（tag 移动 + 拷贝回退）；线程局部实例在下面定义。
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

// ---- 对齐桶 1/2/4/8：标量核对（C++14 标准 alignof 与 cxx14::alignment_of）----
static_assert(alignof(char) == 1, "char 对齐 1");
static_assert(cxx14::alignment_of<char>::value == std::size_t(1), "桶 1");
static_assert(std::alignment_of<char>::value == std::size_t(1), "std 桶 1");

static_assert(alignof(short) == 2, "short 对齐 2");
static_assert(cxx14::alignment_of<short>::value == std::size_t(2), "桶 2");
static_assert(std::alignment_of<short>::value == std::size_t(2), "std 桶 2");

static_assert(alignof(int) == 4, "int 对齐 4");
static_assert(cxx14::alignment_of<int>::value == std::size_t(4), "桶 4");
static_assert(std::alignment_of<int>::value == std::size_t(4), "std 桶 4");

static_assert(alignof(double) == 8, "double 对齐 8");
static_assert(cxx14::alignment_of<double>::value == std::size_t(8), "桶 8");
static_assert(std::alignment_of<double>::value == std::size_t(8), "std 桶 8");

// ---- 对齐桶 16/32/64/128/256 与超桶 512：alignment_of 如实报告对齐值 ----
static_assert(alignof(Align16) == 16, "Align16 对齐 16");
static_assert(cxx14::alignment_of<Align16>::value == std::size_t(16), "桶 16");
static_assert(std::alignment_of<Align16>::value == std::size_t(16), "std 桶 16");

static_assert(alignof(Align32) == 32, "Align32 对齐 32");
static_assert(cxx14::alignment_of<Align32>::value == std::size_t(32), "桶 32");
static_assert(std::alignment_of<Align32>::value == std::size_t(32), "std 桶 32");

static_assert(alignof(Align64) == 64, "Align64 对齐 64");
static_assert(cxx14::alignment_of<Align64>::value == std::size_t(64), "桶 64");
static_assert(std::alignment_of<Align64>::value == std::size_t(64), "std 桶 64");

static_assert(alignof(Align128) == 128, "Align128 对齐 128");
static_assert(cxx14::alignment_of<Align128>::value == std::size_t(128), "桶 128");
static_assert(std::alignment_of<Align128>::value == std::size_t(128), "std 桶 128");

static_assert(alignof(Align256) == 256, "Align256 对齐 256");
static_assert(cxx14::alignment_of<Align256>::value == std::size_t(256), "桶 256");
static_assert(std::alignment_of<Align256>::value == std::size_t(256), "std 桶 256");

static_assert(alignof(Over512) == 512, "Over512 对齐 512");
static_assert(cxx14::alignment_of<Over512>::value == std::size_t(512), "超桶 512");
static_assert(std::alignment_of<Over512>::value == std::size_t(512), "std 超桶 512");

// ---- 载体自身对齐/大小：rvalue<T> 的对齐不低于 T，大小为对齐整数倍 ----
static_assert(alignof(cxx14::rvalue<Align16>) >= 16, "载体 16 对齐");
static_assert(sizeof(cxx14::rvalue<Align16>) % 16 == 0, "载体 16 大小");
static_assert(alignof(cxx14::rvalue<Align32>) >= 32, "载体 32 对齐");
static_assert(sizeof(cxx14::rvalue<Align32>) % 32 == 0, "载体 32 大小");
static_assert(alignof(cxx14::rvalue<Align64>) >= 64, "载体 64 对齐");
static_assert(sizeof(cxx14::rvalue<Align64>) % 64 == 0, "载体 64 大小");
static_assert(alignof(cxx14::rvalue<Align128>) >= 128, "载体 128 对齐");
static_assert(sizeof(cxx14::rvalue<Align128>) % 128 == 0, "载体 128 大小");
static_assert(alignof(cxx14::rvalue<Align256>) >= 256, "载体 256 对齐");
static_assert(sizeof(cxx14::rvalue<Align256>) % 256 == 0, "载体 256 大小");
static_assert(alignof(cxx14::rvalue<TlsRecord>) >= alignof(TlsRecord),
              "载体不低于 TlsRecord 对齐");
static_assert(alignof(cxx14::rvalue<FundamentalAligned>)
              >= alignof(FundamentalAligned),
              "载体不低于 FundamentalAligned 对齐");

// max_align_t 口径：FundamentalAligned 的对齐等于 std::max_align_t 对齐。
static_assert(alignof(FundamentalAligned) == alignof(std::max_align_t),
              "FundamentalAligned 对齐 == max_align_t");

// ---- [[noreturn]]/noexcept/throw() 交互：无 noreturn 回退，tag/move/fwd 无抛 ----
static_assert(noexcept(cxx14::tag<Align64>(std::declval<Align64&>())),
              "tag<T>(T&) 无条件 noexcept");
static_assert(noexcept(cxx14::move(std::declval<Align64&>())),
              "move(非平凡左值) 无条件 noexcept");
static_assert(noexcept(cxx14::fwd(std::declval<const cxx14::tag<Align64>&>())),
              "fwd(tag) 无条件 noexcept");
static_assert(noexcept(cxx14::move_if_noexcept(std::declval<Align64&>())),
              "move_if_noexcept 无条件 noexcept");

// ---------------------------------------------------------------------------
// 对齐桶 1..256：alignment_of 与 alignof / std 逐桶对拍（运行期复核 + 报文）。
// ---------------------------------------------------------------------------
TEST(MoveCxx14AlignTls, AlignmentBucketsMatchAlignofAndStd)
{
  EXPECT_EQ(std::size_t(1), cxx14::alignment_of<char>::value);
  EXPECT_EQ(std::size_t(2), cxx14::alignment_of<short>::value);
  EXPECT_EQ(std::size_t(4), cxx14::alignment_of<int>::value);
  EXPECT_EQ(std::size_t(8), cxx14::alignment_of<double>::value);

  EXPECT_EQ(static_cast<std::size_t>(alignof(Align16)),
            cxx14::alignment_of<Align16>::value);
  EXPECT_EQ(std::size_t(16), std::alignment_of<Align16>::value);
  EXPECT_EQ(static_cast<std::size_t>(alignof(Align32)),
            cxx14::alignment_of<Align32>::value);
  EXPECT_EQ(std::size_t(32), std::alignment_of<Align32>::value);
  EXPECT_EQ(static_cast<std::size_t>(alignof(Align64)),
            cxx14::alignment_of<Align64>::value);
  EXPECT_EQ(std::size_t(64), std::alignment_of<Align64>::value);
  EXPECT_EQ(static_cast<std::size_t>(alignof(Align128)),
            cxx14::alignment_of<Align128>::value);
  EXPECT_EQ(std::size_t(128), std::alignment_of<Align128>::value);
  EXPECT_EQ(static_cast<std::size_t>(alignof(Align256)),
            cxx14::alignment_of<Align256>::value);
  EXPECT_EQ(std::size_t(256), std::alignment_of<Align256>::value);

  // 超 256 桶仍须报告真实对齐值（不静默封顶到 16/256）。
  EXPECT_EQ(static_cast<std::size_t>(alignof(Over512)),
            cxx14::alignment_of<Over512>::value);
  EXPECT_EQ(std::size_t(512), cxx14::alignment_of<Over512>::value);
  EXPECT_EQ(std::size_t(512), std::alignment_of<Over512>::value);

  // max_align_t 与 FundamentalAligned 对齐一致。
  EXPECT_EQ(static_cast<std::size_t>(alignof(std::max_align_t)),
            cxx14::alignment_of<FundamentalAligned>::value);
  EXPECT_EQ(static_cast<std::size_t>(alignof(std::max_align_t)),
            static_cast<std::size_t>(alignof(FundamentalAligned)));
}

// ---------------------------------------------------------------------------
// 载体就地存储对齐：1/2/4/8/16/32/64/128/256 桶地址满足 alignof(T)，
// 且与源对象地址独立（就地存储而非共享堆壳）。
// ---------------------------------------------------------------------------
TEST(MoveCxx14AlignTls, InPlaceCarrierMeetsBucketAlignment)
{
  // 1/2/4/8 桶（标量：move 即拷贝，源不变）。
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

  // 16/32 桶（纯拷贝回退，源保持原值）。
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

  // 64 桶（tag 窃取路径：源被搬空）。
  Align64 a64(64);
  cxx14::rvalue<Align64> r64(a64);
  EXPECT_TRUE(is_aligned(&r64.get()));
  EXPECT_EQ(64LL, r64.get().value);
  EXPECT_EQ(-1LL, a64.value);

  // 128 桶（纯拷贝回退路径）。
  Align128 a128(128);
  cxx14::rvalue<Align128> r128(a128);
  EXPECT_TRUE(is_aligned(&r128.get()));
  EXPECT_EQ(128LL, r128.get().value);
  EXPECT_EQ(128LL, a128.value);

  // 256 桶（tag 窃取路径；载体支持的最大对齐桶）。
  Align256 a256(256);
  cxx14::rvalue<Align256> r256(a256);
  EXPECT_TRUE(is_aligned(&r256.get()));
  EXPECT_EQ(256LL, r256.get().value);
  EXPECT_EQ(-1LL, a256.value);

  // 直接由 tag 构造 over-aligned 载体：就地地址同样对齐。
  Align256 tagged(9);
  cxx14::tag<Align256> tag_value(tagged);
  cxx14::rvalue<Align256> rtag(tag_value);
  EXPECT_TRUE(is_aligned(&rtag.get()));
  EXPECT_EQ(9LL, rtag.get().value);
  EXPECT_EQ(-1LL, tagged.value);

  // 就地存储：载体中对象地址与源对象不同（不共享存储、不额外堆壳）。
  EXPECT_NE(static_cast<const void*>(&r64.get()),
            static_cast<const void*>(&a64));
  EXPECT_NE(static_cast<const void*>(&r128.get()),
            static_cast<const void*>(&a128));
  EXPECT_NE(static_cast<const void*>(&r256.get()),
            static_cast<const void*>(&a256));
}

// ---------------------------------------------------------------------------
// swap / exchange / move_if_noexcept 在 over-aligned 类型上的对齐保持：
// 三交换与 exchange 旧值载体均在栈内就地完成，对齐桶不因搬运而丢失。
// ---------------------------------------------------------------------------
TEST(MoveCxx14AlignTls, SwapAndExchangePreserveOverAlignedStorage)
{
  // tag 三交换（64 桶）：over-aligned 对象与载体对齐保持；自交换无操作。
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

  // tag 三交换（256 桶）。
  Align256 c(3), d(4);
  EXPECT_TRUE(is_aligned(&c));
  EXPECT_TRUE(is_aligned(&d));
  cxx14::swap(c, d);
  EXPECT_EQ(4LL, c.value);
  EXPECT_EQ(3LL, d.value);
  EXPECT_TRUE(is_aligned(&c));
  EXPECT_TRUE(is_aligned(&d));

  // 纯拷贝类（128 桶）：拷贝三交换。
  Align128 e(5), f(6);
  cxx14::swap(e, f);
  EXPECT_EQ(6LL, e.value);
  EXPECT_EQ(5LL, f.value);
  EXPECT_TRUE(is_aligned(&e));
  EXPECT_TRUE(is_aligned(&f));

  // exchange(tag 入口)：旧值在载体中（对齐保持），新值经 tag 赋值移动进 obj。
  Align64 g(7), h(8);
  cxx14::rvalue<Align64> old_g = cxx14::exchange(g, cxx14::move(h));
  EXPECT_TRUE(is_aligned(&old_g.get()));
  EXPECT_EQ(7LL, old_g.get().value);
  EXPECT_EQ(8LL, g.value);
  EXPECT_EQ(-1LL, h.value);

  // exchange(tag 入口) 拷贝赋值回退：有 tag 构造、无 tag 赋值、可拷贝赋值
  // 的类型走 `obj = new_value.get()`，新值源保持原值（B 边界语义；纯拷贝
  // 类型无 tag 构造时 tag 入口不可用，由 neg_exchange_purecopy_tag_entry 固化）。
  TagCtorNoTagAssign p(10), q(11);
  cxx14::rvalue<TagCtorNoTagAssign> old_p =
    cxx14::exchange(p, cxx14::move(q));
  EXPECT_EQ(10, old_p.get().value);
  EXPECT_EQ(11, p.value);
  EXPECT_EQ(11, q.value);

  // exchange(const T& 入口)：返回 T 旧值（拷贝回退），over-aligned 局部仍对齐。
  Align128 m(12), n(13);
  Align128 old_m = cxx14::exchange(m, n);
  EXPECT_TRUE(is_aligned(&old_m));
  EXPECT_EQ(12LL, old_m.value);
  EXPECT_EQ(13LL, m.value);
  EXPECT_EQ(13LL, n.value);

  // move_if_noexcept：tag 分支保留载体对齐；拷贝分支返回 const T&。
  Align64 x(14);
  cxx14::rvalue<Align64> via_move(cxx14::move_if_noexcept(x));
  EXPECT_TRUE(is_aligned(&via_move.get()));
  EXPECT_EQ(14LL, via_move.get().value);
  EXPECT_EQ(-1LL, x.value);

  Align128 y(15);
  EXPECT_EQ(&y, &cxx14::move_if_noexcept(y));
}

// ---------------------------------------------------------------------------
// max_align_t 级堆对齐：make_rvalue / make_rvalue_copy / release() 的堆对象
// 属于基本对齐（<= alignof(std::max_align_t)），必须满足 FundamentalAligned
// 自身对齐；载体就地地址同样满足。
// ---------------------------------------------------------------------------
TEST(MoveCxx14AlignTls, HeapPathWithinMaxAlign)
{
  FundamentalAligned source(5);
  EXPECT_TRUE(is_aligned(&source));

  // rvalue(T&)：纯拷贝回退，源保持原值。
  cxx14::rvalue<FundamentalAligned> carrier(source);
  EXPECT_TRUE(is_aligned(&carrier.get()));
  EXPECT_EQ(5LL, carrier.get().value);
  EXPECT_EQ(5LL, source.value);

  // make_rvalue_copy：堆分配副本由工厂接管并回收，载体就地持有。
  cxx14::rvalue<FundamentalAligned> by_copy = cxx14::make_rvalue_copy(source);
  EXPECT_TRUE(is_aligned(&by_copy.get()));
  EXPECT_EQ(5LL, by_copy.get().value);
  EXPECT_EQ(5LL, source.value);

  // release()：搬回堆的新对象须满足 max_align_t 级对齐（基本对齐保证）。
  FundamentalAligned* heap = by_copy.release();
  ASSERT_TRUE(heap != 0);
  EXPECT_TRUE(is_aligned(heap));
  EXPECT_EQ(5LL, heap->value);
  delete heap;

  // make_rvalue(new T)：调用方堆对象在对齐地址上构造，由工厂接管并回收。
  FundamentalAligned* raw = new FundamentalAligned(7);
  EXPECT_TRUE(is_aligned(raw));
  cxx14::rvalue<FundamentalAligned> from_new = cxx14::make_rvalue(raw);
  EXPECT_TRUE(is_aligned(&from_new.get()));
  EXPECT_EQ(7LL, from_new.get().value);
}

// ---------------------------------------------------------------------------
// thread_local 组合：move 公开面不提供 TLS API，但 thread_local 对象应能作为
// 普通左值被 swap/exchange/rvalue 载体消费（对齐保持）；thread_local 实例按
// 线程独立：子线程看到自己的初始实例，且不改变主线程实例。
// ---------------------------------------------------------------------------
TEST(MoveCxx14AlignTls, ThreadLocalObjectComposesWithMoveAndSwap)
{
  // 主线程实例：动态初始化到位，对齐满足 alignof(TlsRecord)。
  EXPECT_EQ(0LL, g_tls_record.value);
  EXPECT_TRUE(is_aligned(&g_tls_record));

  // swap：thread_local 对象与栈对象交换，值正确、对齐保持。
  TlsRecord local(7);
  cxx14::swap(g_tls_record, local);
  EXPECT_EQ(7LL, g_tls_record.value);
  EXPECT_EQ(0LL, local.value);
  EXPECT_TRUE(is_aligned(&g_tls_record));

  // exchange(tag)：旧值进载体（就地存储、对齐保持），新值移动进 TLS 对象。
  TlsRecord next(9);
  cxx14::rvalue<TlsRecord> old = cxx14::exchange(g_tls_record, cxx14::move(next));
  EXPECT_TRUE(is_aligned(&old.get()));
  EXPECT_EQ(7LL, old.get().value);
  EXPECT_EQ(9LL, g_tls_record.value);
  EXPECT_EQ(-1LL, next.value);

  // rvalue 载体从 TLS 对象窃取：载体内部存储与 TLS 对象地址独立。
  cxx14::rvalue<TlsRecord> carried(g_tls_record);
  EXPECT_TRUE(is_aligned(&carried.get()));
  EXPECT_EQ(9LL, carried.get().value);
  EXPECT_EQ(-1LL, g_tls_record.value);
  EXPECT_NE(static_cast<const void*>(&carried.get()),
            static_cast<const void*>(&g_tls_record));

  // 主线程实例置为哨兵值 11，再起子线程观察 TLS 独立性。
  g_tls_record.value = 11;
  long long seen_initial = -99;
  long long seen_after_swap = -99;
  long long seen_after_steal = -99;
  std::thread worker([&seen_initial, &seen_after_swap, &seen_after_steal]() {
    // 子线程的 thread_local 实例独立动态初始化（值 0，不是主线程的 11）。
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
  // 主线程实例未被工作线程触碰。
  EXPECT_EQ(11LL, g_tls_record.value);
  EXPECT_TRUE(is_aligned(&g_tls_record));
}

} // namespace
