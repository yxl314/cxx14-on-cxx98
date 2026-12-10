// bitset 容器哈希设施 + 头内宏卫生契约：
//   #52 hash<bitset<N>>（[unord.hash]，B 类：只承诺"相等对象 hash 相同"与返回
//       size_t；具体数值标准未规定，本测试不比数值）与 hash<bitset<0>> 恒 0；
//   #55 头内宏 CXX14_BITSET_WORDS / CXX14_BITSET_BITS_PER_WORD /
//       CXX14_BITSET_BITS_PER_ULL 在 include 后不得泄漏（BUG-BITSET-003）。
// 只经公开聚合头；无平台/编译器分支。宏卫生用"把宏名当普通标识符声明"的编译期
// 探针实现（support_bitset_macro_probe.hpp），不使用 #ifdef/#error。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "unit/bitset/support_bitset_types.hpp"
#include "unit/bitset/support_bitset_macro_probe.hpp"

// CONTRACT: bitset:52
TEST(BitsetHash, HashOfBitset)
{
  cxx14::hash< cxx14::bitset<8> > h;
  const cxx14::bitset<8> a(bstest::u64_t(0xA5UL));
  const cxx14::bitset<8> b(bstest::u64_t(0xA5UL));
  const cxx14::bitset<8> c(bstest::u64_t(0x5AUL));

  // 相等对象 → 相同 hash
  EXPECT_EQ(h(a), h(b));
  // 不同对象只要求"可计算"（标准不保证不同对象 hash 不同；边界见契约 §7.4）
  (void)h(c);

  // const 调用与拷贝/赋值后的调用
  const cxx14::hash< cxx14::bitset<8> >& ch = h;
  EXPECT_EQ(h(a), ch(b));
  cxx14::hash< cxx14::bitset<8> > h_copy(h);
  EXPECT_EQ(h(a), h_copy(b));

  // 返回 size_t
  EXPECT_EQ(sizeof(std::size_t), sizeof(h(a)));

  // 跨字 N=65 / N=100 / N=128：相等对象同值
  cxx14::hash< cxx14::bitset<65> > h65;
  cxx14::bitset<65> g1;
  g1.set(0);
  g1.set(64);
  const cxx14::bitset<65> g2(g1);
  EXPECT_EQ(h65(g1), h65(g2));

  cxx14::hash< cxx14::bitset<100> > h100;
  cxx14::bitset<100> d1;
  d1.set(0);
  d1.set(70);
  cxx14::bitset<100> d2(d1);
  EXPECT_EQ(h100(d1), h100(d2));

  cxx14::hash< cxx14::bitset<128> > h128;
  const cxx14::bitset<128> e1(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL));
  const cxx14::bitset<128> e2(bstest::mk64(0x12345678UL, 0x9ABCDEF0UL));
  EXPECT_EQ(h128(e1), h128(e2));

  // bitset<0> 特化：恒 0
  cxx14::hash< cxx14::bitset<0> > h0;
  EXPECT_EQ(0u, h0(cxx14::bitset<0>()));
}

// CONTRACT: bitset:55
TEST(BitsetHash, HeaderInternalMacrosDoNotLeak)
{
  // 编译期探针（support_bitset_macro_probe.hpp）：三个头内宏名被当作普通
  // C++ 标识符声明。任一宏泄漏都会在包含本头时被展开成非法声明 → 本 TU 编译
  // 失败，因此本用例"能编译并通过"即等价于 #55 的宏卫生承诺成立。
  EXPECT_EQ(1, bitset_macro_probe::CXX14_BITSET_BITS_PER_WORD);
  EXPECT_EQ(2, bitset_macro_probe::CXX14_BITSET_BITS_PER_ULL);

  // 同时锁定一个真实的公开可观察量（非空用例）：hash<bitset<0>> 恒 0。
  EXPECT_EQ(0u, cxx14::hash< cxx14::bitset<0> >()(cxx14::bitset<0>()));
}
