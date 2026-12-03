// ===========================================================================
// src/tests/unit/bitset/bitset_64bit_test.cpp
//
// 契约簇：64 位高位构造（BUG-BITSET-001 / R12 回归；-m32/LLP64 专项）
//
// 背景：`bitset<N≥33>(64 位值)` 在 32 位 unsigned long 平台（Linux -m32 /
// Windows LLP64）曾只写低 32 位，bit32..63 静默丢弃；R12 测试门禁漏网的原因
// 是测试形参把 64 位字面量截成 unsigned long（LP64 上 64 位 -> 在 32 位平台
// 退化成 32 位，高位恒 0，断言假通过）。
//
// 本 TU 的宽度纪律：
//   1) 所有 64 位值用 cxx14::detail::uint64_t + mk64(高低两半) 构造；
//   2) 逐位绝对值断言（不依赖宿主 std::bitset 的构造能力）；
//   3) 平台条件断言：LP64 上 to_ulong 可表示 64 位；ILP32/LLP64 上
//      to_ulong 超 32 位必须抛 overflow_error（同一 TU 在两种平台都真断言）。
//
// 变体运行方式（本仓库 CMake 无 -m32 目标，由报告记录手工变体命令）：
//   g++ -m32 -std=c++98 -I src/include ... 编译本 TU（gtest 源码同 -m32）
// 本机 LP64 与 -m32 两份运行结果见 reports/test-rewrite-bitset.md。
// ===========================================================================

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <stdexcept>

#include "bitset_test_util.hpp"

namespace
{

// 输入值按 N 截断（N<=64 时保持原值；本测试用值均不超过 N 位）。
inline bstest::u64_t trunc_to_n(bstest::u64_t __v, std::size_t __nb)
{
  if (__nb >= 64)
    return __v;
  return __v & ((bstest::u64_t(1) << __nb) - 1);
}

// N=33/64/65/100/128 × 多个 64 位值：低 64 位逐位保留、高位清零。
template <std::size_t _Nb>
void check_high_bits(bstest::u64_t __v)
{
  ::cxx14::bitset<_Nb> __b(__v);
  for (std::size_t __i = 0; __i < 64 && __i < _Nb; ++__i)
    EXPECT_EQ(((__v >> __i) & bstest::u64_t(1)) ? 1 : 0,
              bstest::bit_value(__b, __i))
        << "N=" << _Nb << " bit=" << __i;
  for (std::size_t __i = 64; __i < _Nb; ++__i)
    EXPECT_FALSE(__b.test(__i)) << "N=" << _Nb << " high bit=" << __i;

  // to_ullong 往返（N<=64；N>64 时高位为 0 也必须成功）
  EXPECT_EQ(trunc_to_n(__v, _Nb), __b.to_ullong());
}

} // namespace

// ---------------------------------------------------------------------------
// 逐位保留：33/64/65/100/128
// ---------------------------------------------------------------------------
TEST(Bitset64, HighBitsPreserved)
{
  const bstest::u64_t __v = bstest::mk64(0x12345678UL, 0x9ABCDEF0UL);

  check_high_bits<33>(bstest::u64_t(1) << 32);
  check_high_bits<33>(bstest::mk64(0, 0xFFFFFFFFUL));
  check_high_bits<64>(__v);
  check_high_bits<65>(__v);
  check_high_bits<100>(__v);
  check_high_bits<128>(__v);

  // BUG-BITSET-001 最小红灯断言（修前在 ILP32/LLP64 上失败）：
  // 0x123456789ABCDEF0 的 popcount == 32（只写低 32 位 → 19）。
  ::cxx14::bitset<64> __b(__v);
  EXPECT_EQ(32u, __b.count());
  EXPECT_EQ(0x12345678UL, bstest::u64_hi(__b.to_ullong()));
  EXPECT_EQ(0x9ABCDEF0UL, bstest::u64_lo(__b.to_ullong()));
  EXPECT_FALSE(__b.test(32)); // hi bit0 == 0（截断缺陷时也为 false，需配合 count）
  EXPECT_FALSE(__b.test(63)); // hi bit31 == 0
  EXPECT_TRUE(__b.test(35)); // hi=0x12345678 的 bit3
  EXPECT_FALSE(__b.test(34));
}

// ---------------------------------------------------------------------------
// 32..63 位逐一：bit32 必须从 64 位值来（各值单独置位）
// ---------------------------------------------------------------------------
TEST(Bitset64, EachHighBit)
{
  for (std::size_t __i = 32; __i < 64; ++__i)
    {
      ::cxx14::bitset<64> __b(bstest::u64_t(1) << __i);
      EXPECT_EQ(1u, __b.count()) << "bit=" << __i;
      EXPECT_TRUE(__b.test(__i)) << "bit=" << __i;
      EXPECT_EQ(bstest::u64_t(1) << __i, __b.to_ullong());
      EXPECT_EQ(bstest::u64_hi(__b.to_ullong()),
                (bstest::u64_t(1) << (__i - 32)));
    }
}

// ---------------------------------------------------------------------------
// 平台差分：to_ulong 的表示宽度
// ---------------------------------------------------------------------------
TEST(Bitset64, ToULongWidth)
{
  // bit31 在 32/64 位 unsigned long 上都可表示
  ::cxx14::bitset<32> __b32(bstest::u64_t(1) << 31);
  EXPECT_EQ(1UL << 31, __b32.to_ulong());

  ::cxx14::bitset<64> __b63(bstest::u64_t(1) << 63);
#if ULONG_MAX > 0xFFFFFFFFUL
  // LP64：unsigned long 64 位，最高位可表示
  EXPECT_EQ(1UL << 63, __b63.to_ulong());
#else
  // ILP32 / LLP64：unsigned long 32 位，64 位值必须抛 overflow_error，
  // 绝不能静默截断（静默截断正是 BUG-BITSET-001 的"兄弟"缺陷面）。
  // 注意（task-154）：不能按 `_WIN64` 判 LP64——Windows x64 是 **LLP64**
  // （unsigned long 仍 32 位），用 ULONG_MAX 能力宏判宽度才可移植。
  EXPECT_THROW(__b63.to_ulong(), std::overflow_error);
#endif

  // 无论平台，N>unsigned long 位宽 + 高位为 1 → overflow_error
  ::cxx14::bitset<sizeof(unsigned long) * CHAR_BIT + 1> __over;
  __over.set(sizeof(unsigned long) * CHAR_BIT);
  EXPECT_THROW(__over.to_ulong(), std::overflow_error);
}

// ---------------------------------------------------------------------------
// -m32 / LP64 共同的 64 位边界：全 1、最高位、N=65 bit64=0
// ---------------------------------------------------------------------------
TEST(Bitset64, BoundaryValues)
{
  check_high_bits<64>(bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL));
  check_high_bits<64>(bstest::u64_t(1) << 63);
  check_high_bits<65>(bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL));
  check_high_bits<100>(bstest::u64_t(1) << 63);
  check_high_bits<128>(bstest::u64_t(1) << 63);

  // N=65：to_ullong 高 64 位可表示（bit64=0），to_ulong 按平台
  ::cxx14::bitset<65> __b(bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL));
  EXPECT_EQ(bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL), __b.to_ullong());
  EXPECT_FALSE(__b.test(64));
}
