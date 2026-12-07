// ===========================================================================
// tests/unit/bitset/bitset_ops_test.cpp
//
// 契约簇：bitset 位运算与移位（[bitset.members] / [bitset.operators]）
//   & | ^ ~ 与 &= |= ^=；== !=；<< >> 与 <<= >>=（含 0/跨字/N-1/N/超界位置）；
//   覆盖 N=0/1/8/63/64/65/100/128 的跨字边界与 sanitize 分支。
// ===========================================================================

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "bitset_test_util.hpp"

/* v8.2 warning 矩阵：位运算用例刻意验证 `b ^= b` 自赋值语义（结果必须清零），
 * clang≥13 对显式自赋值报 -Wself-assign-overloaded；旧 clang 无该诊断，
 * 写 pragma 反而 -Wunknown-pragmas → 按 __has_warning 门控定点抑制。 */
#if defined(__clang__)
# if __has_warning("-Wself-assign-overloaded")
#  pragma clang diagnostic ignored "-Wself-assign-overloaded"
# endif
#endif

namespace
{

template <std::size_t _Nb>
::cxx14::bitset<_Nb> from_low_mask(bstest::u64_t __v)
{
  ::cxx14::bitset<_Nb> __b(__v);
  return __b;
}

} // namespace

// ---------------------------------------------------------------------------
// 位运算：& | ^ ~ 与复合赋值
// ---------------------------------------------------------------------------
TEST(BitsetOps, Bitwise)
{
  ::cxx14::bitset<8> __a(bstest::u64_t(0xF0));
  ::cxx14::bitset<8> __b(bstest::u64_t(0x3C));

  EXPECT_EQ("00110000", (__a & __b).to_string());
  EXPECT_EQ("11111100", (__a | __b).to_string());
  EXPECT_EQ("11001100", (__a ^ __b).to_string());
  EXPECT_EQ("00001111", (~__a).to_string());

  ::cxx14::bitset<8> __c(__a);
  __c &= __b;
  EXPECT_EQ("00110000", __c.to_string());
  __c = __a;
  __c |= __b;
  EXPECT_EQ("11111100", __c.to_string());
  __c = __a;
  __c ^= __b;
  EXPECT_EQ("11001100", __c.to_string());

  // 复合赋值返回 *this 引用，可链式
  ::cxx14::bitset<8> __d(__a);
  __d &= __b;
  __d |= bstest::u64_t(0x0F);
  EXPECT_EQ("00111111", __d.to_string());

  // 空集
  ::cxx14::bitset<0> __z0a, __z0b;
  EXPECT_EQ(0u, (__z0a & __z0b).count());
  EXPECT_EQ(0u, (__z0a | __z0b).count());
  EXPECT_EQ(0u, (__z0a ^ __z0b).count());
  EXPECT_EQ(0u, (~__z0a).count());

  // 跨字（N=65/100/128）
  ::cxx14::bitset<65> __e;
  __e.set(0);
  __e.set(64);
  ::cxx14::bitset<65> __f;
  __f.set(0);
  EXPECT_EQ(1u, (__e & __f).count());
  EXPECT_EQ(2u, (__e | __f).count());
  EXPECT_EQ(1u, (__e ^ __f).count());
  EXPECT_EQ(64u, (~__f).count()); // 65 位取反：只有 bit0 为 0 → 64 个 1
  EXPECT_FALSE((~__f).test(0));
  EXPECT_TRUE((~__f).test(64));
}

// ---------------------------------------------------------------------------
// 比较运算符
// ---------------------------------------------------------------------------
TEST(BitsetOps, Compare)
{
  ::cxx14::bitset<8> __a(bstest::u64_t(0xA5));
  ::cxx14::bitset<8> __b(bstest::u64_t(0xA5));
  ::cxx14::bitset<8> __c(bstest::u64_t(0x5A));
  EXPECT_TRUE(__a == __b);
  EXPECT_FALSE(__a != __b);
  EXPECT_TRUE(__a != __c);
  EXPECT_FALSE(__a == __c);

  // 高位不同（跨字）
  ::cxx14::bitset<100> __h1, __h2;
  __h1.set(99);
  EXPECT_FALSE(__h1 == __h2);
  __h2.set(99);
  EXPECT_TRUE(__h1 == __h2);

  // 空集比较
  EXPECT_TRUE(::cxx14::bitset<0>() == ::cxx14::bitset<0>());
}

// ---------------------------------------------------------------------------
// 移位：<< >> 与 <<= >>=（0 / 跨字 / N-1 / N / 超界）
// ---------------------------------------------------------------------------
TEST(BitsetOps, Shift)
{
  // 基本：N=8
  ::cxx14::bitset<8> __b(bstest::u64_t(0x11)); // 00010001
  EXPECT_EQ("00100010", (__b << 1).to_string());
  EXPECT_EQ("00001000", (__b >> 1).to_string());
  EXPECT_EQ("00010001", (__b << 0).to_string());
  EXPECT_EQ("00010001", (__b >> 0).to_string());
  EXPECT_EQ("00000000", (__b << 8).to_string()); // 超界 → reset
  EXPECT_EQ("00000000", (__b >> 8).to_string());
  EXPECT_EQ("00000000", (__b << 100).to_string());

  // 复合移位返回 *this 引用
  ::cxx14::bitset<8> __c(0xF0);
  __c <<= 4;
  EXPECT_EQ("00000000", __c.to_string());
  __c.set(1).set(5) <<= 2;
  EXPECT_EQ("10001000", __c.to_string()); // bit1,bit5 → bit3,bit7
  __c >>= 1;
  EXPECT_EQ("01000100", __c.to_string()); // bit7,bit3 → bit6,bit2

  // N-1 位移：只剩最高/最低位
  ::cxx14::bitset<8> __d(bstest::u64_t(0x01));
  EXPECT_EQ("10000000", (__d << 7).to_string());
  EXPECT_EQ("00000000", (__d >> 7).to_string());

  // 跨字：N=65，bit32 跨过 32 位字边界
  ::cxx14::bitset<65> __e;
  __e.set(0);
  ::cxx14::bitset<65> __e32 = __e << 32;
  EXPECT_TRUE(__e32.test(32));
  EXPECT_EQ(1u, __e32.count());
  ::cxx14::bitset<65> __e64 = __e << 64;
  EXPECT_TRUE(__e64.test(64));
  EXPECT_EQ(1u, __e64.count());
  ::cxx14::bitset<65> __e63 = __e << 63;
  EXPECT_TRUE(__e63.test(63));
  ::cxx14::bitset<65> __e65 = __e << 65;
  EXPECT_EQ(0u, __e65.count());
  ::cxx14::bitset<65> __er = __e64 >> 64;
  EXPECT_TRUE(__er.test(0));

  // 泛型特化（Nw>=2）的 shift==0 分支 + 非整字 offset 的右移循环
  ::cxx14::bitset<100> __f;
  __f.set(0);
  ::cxx14::bitset<100> __f99 = __f << 99;
  EXPECT_TRUE(__f99.test(99));
  EXPECT_TRUE((__f99 >> 99).test(0));
  EXPECT_EQ(100u, __f99.to_string().size());

  ::cxx14::bitset<100> __f1(__f99);
  EXPECT_EQ(100u, (__f1 << 0).to_string().size());
  EXPECT_EQ(__f99.to_string(), (__f1 << 0).to_string());
  EXPECT_EQ(__f99.to_string(), (__f1 >> 0).to_string());
  EXPECT_EQ(1u, (__f99 >> 1).count());  // offset!=0 且 limit>0：右移循环体
  EXPECT_EQ(1u, (__f99 >> 3).count());
  EXPECT_EQ(1u, (__f99 >> 99).count());

  ::cxx14::bitset<128> __g;
  __g.set(0);
  ::cxx14::bitset<128> __g127 = __g << 127;
  EXPECT_TRUE(__g127.test(127));
  EXPECT_EQ(0u, (__g << 128).count());
  EXPECT_TRUE((__g127 >> 127).test(0));

  // N=1 边界：<<=1/>>=1 都清零
  ::cxx14::bitset<1> __h1;
  __h1.set(0);
  EXPECT_EQ(0u, (__h1 << 1).count());
  EXPECT_EQ(0u, (__h1 >> 1).count());
  EXPECT_EQ(1u, (__h1 << 0).count());

  // N=0
  ::cxx14::bitset<0> __z;
  EXPECT_EQ(0u, (__z << 1).count());
  EXPECT_EQ(0u, (__z >> 1).count());

  // 高位填充为 0（右移不保留符号）
  ::cxx14::bitset<8> __i(bstest::u64_t(0x80));
  EXPECT_EQ("01000000", (__i >> 1).to_string());
  EXPECT_EQ("00000000", (__i << 1).to_string());

  // N=63 非整字倍数的 sanitize
  ::cxx14::bitset<63> __j;
  __j.set(61);
  EXPECT_EQ(1u, (__j << 1).count()); // bit61 → bit62
  EXPECT_EQ(0u, (__j << 2).count()); // bit61 → bit63 越界
  ::cxx14::bitset<63> __k;
  __k.set(0);
  EXPECT_TRUE((__k << 62).test(62));
  EXPECT_EQ(1u, (__k << 62).count());

  // N=33：bit32 恰好跨字
  ::cxx14::bitset<33> __l;
  __l.set(0);
  EXPECT_TRUE((__l << 32).test(32));
  EXPECT_EQ(1u, (__l << 32).count());
  ::cxx14::bitset<33> __m;
  __m.set(32);
  EXPECT_TRUE((__m >> 32).test(0));
  EXPECT_TRUE((__m >> 1).test(31));

  // 大位置单次复合位移（分支：position < N）
  ::cxx14::bitset<8> __n(0xFF);
  __n <<= 7;
  EXPECT_EQ("10000000", __n.to_string());
  __n >>= 7;
  EXPECT_EQ("00000001", __n.to_string());
}

// ---------------------------------------------------------------------------
// 多字（_Nw > 1）位运算/移位：< _Nw 循环与 <<= / >>= 跨字边界
// canary：在 bitset 对象后紧邻放置哨兵字；若循环/移位越界写 _M_w[_Nw]
// 会改写哨兵 ⇒ 断言失败（多字循环越界写是 hunt2 变异真空洞）。
// ---------------------------------------------------------------------------
namespace
{

template <std::size_t _Nb>
struct CanaryBitset
{
  ::cxx14::bitset<_Nb> bits;
  bstest::u64_t canary;
};

} // namespace

TEST(BitsetOps, MultiwordInPlaceOpsKeepCanary)
{
  const bstest::u64_t kCanary = (bstest::u64_t(0xDEADBEEFu) << 32)
                                 | bstest::u64_t(0xCAFEBABEu);

  CanaryBitset<128> __x;
  CanaryBitset<128> __y;
  __x.bits.reset();
  __y.bits.reset();
  __y.bits.set(0);
  __y.bits.set(127);
  __x.bits.set(64);

  __x.canary = kCanary;
  __x.bits &= __y.bits;
  EXPECT_EQ(kCanary, __x.canary);
  EXPECT_EQ(0u, __x.bits.count());

  __x.bits.set(127);
  __x.canary = kCanary;
  __x.bits |= __y.bits;
  EXPECT_EQ(kCanary, __x.canary);
  EXPECT_TRUE(__x.bits.test(0));
  EXPECT_FALSE(__x.bits.test(64));
  EXPECT_TRUE(__x.bits.test(127));

  __x.bits.reset();
  __x.bits.set(127);
  __y.bits.reset();
  __y.bits.set(127);
  __x.canary = kCanary;
  __x.bits ^= __y.bits;
  EXPECT_EQ(kCanary, __x.canary);
  EXPECT_EQ(0u, __x.bits.count());

  __x.bits.set(0);
  __x.canary = kCanary;
  __x.bits.flip();
  EXPECT_EQ(kCanary, __x.canary);
  EXPECT_TRUE(__x.bits.test(127));
  EXPECT_FALSE(__x.bits.test(0));

  __x.canary = kCanary;
  __x.bits.set();
  EXPECT_EQ(kCanary, __x.canary);
  EXPECT_EQ(128u, __x.bits.count());

  __x.canary = kCanary;
  __x.bits.reset();
  EXPECT_EQ(kCanary, __x.canary);
  EXPECT_EQ(0u, __x.bits.count());
}

TEST(BitsetOps, MultiwordBitwiseValues)
{
  // 192 位三字：& | ^ ~ 的值语义（非越界写：越界写由 canary 用例抓）
  ::cxx14::bitset<192> __a;
  ::cxx14::bitset<192> __b;
  __a.set(0);
  __a.set(64);
  __a.set(128);
  __a.set(191);
  __b.set(0);
  __b.set(65);
  __b.set(128);
  __b.set(190);

  EXPECT_EQ(2u, (__a & __b).count());
  EXPECT_EQ(6u, (__a | __b).count());
  EXPECT_EQ(4u, (__a ^ __b).count());
  EXPECT_EQ(188u, (~__a).count());

  __a &= __b;
  EXPECT_TRUE(__a.test(0));
  EXPECT_TRUE(__a.test(128));
  EXPECT_FALSE(__a.test(64));
  EXPECT_EQ(2u, __a.count());

  __a |= ::cxx14::bitset<192>(bstest::u64_t(0));
  __a.set(191);
  EXPECT_EQ(3u, __a.count());
  __a ^= __a;
  EXPECT_EQ(0u, __a.count());
}

TEST(BitsetOps, MultiwordShiftWordBoundary)
{
  // 跨字左移：偏移 0 / 1 / 63 / 64 / 65 / 128（含 offset != 0 的级联字）
  for (std::size_t __i = 0; __i < 3; ++__i)
  {
    CanaryBitset<192> __x;
    __x.bits.reset();
    __x.bits.set(0);       // 最低位
    __x.bits.set(64);      // 第 1 字最低位
    __x.bits.set(128);     // 第 2 字最低位
    const bstest::u64_t kCanary = (bstest::u64_t(0x01234567u) << 32)
                                   | bstest::u64_t(0x89ABCDEFu);
    __x.canary = kCanary;
    if (__i == 0)
    {
      __x.bits <<= 1;
      EXPECT_EQ(3u, __x.bits.count());
      EXPECT_TRUE(__x.bits.test(1));
      EXPECT_TRUE(__x.bits.test(65));
      EXPECT_TRUE(__x.bits.test(129));
    }
    else if (__i == 1)
    {
      __x.bits <<= 63;
      EXPECT_EQ(3u, __x.bits.count());
      EXPECT_TRUE(__x.bits.test(63));
      EXPECT_TRUE(__x.bits.test(127));
      EXPECT_TRUE(__x.bits.test(191));
    }
    else
    {
      __x.bits <<= 65;
      EXPECT_EQ(2u, __x.bits.count()); // 191 位移出
      EXPECT_TRUE(__x.bits.test(65));
      EXPECT_TRUE(__x.bits.test(129));
    }
    EXPECT_EQ(kCanary, __x.canary);
  }

  ::cxx14::bitset<192> __b;
  __b.set(0);
  __b.set(1);
  __b.set(64);
  __b.set(65);
  __b.set(128);
  __b.set(129);
  __b <<= 64; // {0,1,64,65,128,129} → {64,65,128,129}（192/193 移出）
  EXPECT_EQ(4u, __b.count());
  EXPECT_TRUE(__b.test(64));
  EXPECT_TRUE(__b.test(65));
  EXPECT_TRUE(__b.test(128));
  EXPECT_TRUE(__b.test(129));
  EXPECT_FALSE(__b.test(191));
  __b >>= 64;
  EXPECT_EQ(4u, __b.count());
  EXPECT_TRUE(__b.test(0));
  EXPECT_TRUE(__b.test(1));
  EXPECT_TRUE(__b.test(64));
  EXPECT_TRUE(__b.test(65));
  __b >>= 1;
  EXPECT_EQ(3u, __b.count());
  __b <<= 1;
  EXPECT_EQ(3u, __b.count());
}

TEST(BitsetOps, MultiwordRightShiftWordBoundary)
{
  // offset != 0 的右移级联字：<< / >> 各 1 / 63 / 65 / 127 位
  ::cxx14::bitset<192> __b;
  __b.set(0);
  __b.set(63);
  __b.set(64);
  __b.set(127);
  __b.set(128);
  __b.set(191);

  ::cxx14::bitset<192> __r = __b;
  __r >>= 1; // {0,63,64,127,128,191} → {62,63,126,127,190}
  EXPECT_EQ(5u, __r.count());
  EXPECT_FALSE(__r.test(0));
  EXPECT_TRUE(__r.test(62));
  EXPECT_TRUE(__r.test(63));
  EXPECT_TRUE(__r.test(126));
  EXPECT_TRUE(__r.test(127));
  EXPECT_TRUE(__r.test(190));

  __r = __b;
  __r >>= 65; // 191→126, 128→63, 127→62
  EXPECT_EQ(3u, __r.count());
  EXPECT_TRUE(__r.test(62));
  EXPECT_TRUE(__r.test(63));
  EXPECT_TRUE(__r.test(126));
  EXPECT_FALSE(__r.test(0));
  EXPECT_FALSE(__r.test(191));

  // 右移越界：全部清零
  __r = __b;
  __r >>= 192;
  EXPECT_EQ(0u, __r.count());
  __r = __b;
  __r >>= 191;
  EXPECT_EQ(1u, __r.count());
  EXPECT_TRUE(__r.test(0));
}
