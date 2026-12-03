// ===========================================================================
// bitset_test.cpp —— cxx14::bitset 自测
//                    （原 bitset_typeindex_test.cpp 已拆分为 bitset + typeindex 两个 TU）
//
// 覆盖：
//   1. 构造族：默认、unsigned long / detail::uint64_t、字符串（子串/区间/
//      自定义 0/1 字符）、C 字符数组
//   2. 位操作：set/reset/flip、operator[] 代理读写、count/size/test/any/none/all
//   3. 位运算与移位：& | ^ ~ << >> <<= >>= &= |= ^=；比较运算符
//   4. 边界 N = 0 / 1 / 63 / 64 / 65 / 100
//   5. to_ulong / to_ullong / to_string（含自定义字符）/ 输入输出运算符 / hash
//   6. 与真实 std::bitset 的逐项差分（同一 TU，C++98 可用面）；C++14 差分另见
//      src/tests/integration/bitset/bitset_typeindex_cxx14_diff_test.cpp
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/container/container.hpp>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>
#include <bitset>


// 逐项差分辅助：同一操作分别作用于 std::bitset / cxx14::bitset，比较可观察量。
template <std::size_t N>
static void diff_ctor_ulong(unsigned long v)
{
  std::bitset<N> s(v);
  cxx14::bitset<N> c(v);
  EXPECT_EQ(s.to_ulong(), c.to_ulong());
  EXPECT_EQ(s.count(), c.count());
  EXPECT_EQ(s.size(), c.size());
  EXPECT_EQ(s.none(), c.none());
  EXPECT_EQ(s.any(), c.any());
  EXPECT_EQ(s.to_string(), c.to_string());
  for (std::size_t i = 0; i < N; ++i)
    {
      EXPECT_EQ(s.test(i), c.test(i));
    }
}

// BUG-BITSET-001 回归：64 位载体构造必须逐位保留（32 位 unsigned long 平台——
// Windows LLP64 / Linux -m32——曾静默丢弃 32..63 位）。这里用"位 i == 值第 i 位"
// 的绝对值断言（不依赖 C++98 宿主 std::bitset 是否有 64 位构造），修前在 -m32
// 上必失败。
template <std::size_t N>
static void expect_u64_ctor(cxx14::detail::uint64_t v)
{
  cxx14::bitset<N> c(v);
  std::size_t cnt = 0;
  for (std::size_t i = 0; i < N; ++i)
    {
      bool bit = (i < 64) && (((v >> i) & 1) != 0);
      EXPECT_EQ(c.test(i), bit) << "bit " << i;
      if (bit) ++cnt;
    }
  EXPECT_EQ(c.count(), cnt);
  EXPECT_EQ(c.size(), std::size_t(N));
  // N<=128 时只有低 64 位可能非零：to_ullong 必须等于输入值的截断
  cxx14::detail::uint64_t expect = v;
  if (N < 64)
    expect = v & ((cxx14::detail::uint64_t(1) << N) - 1);
  EXPECT_EQ(c.to_ullong(), expect);
}

template <std::size_t N>
static void diff_ops(const std::bitset<N>& s, const cxx14::bitset<N>& c)
{
  EXPECT_EQ(s.to_string(), c.to_string());
  EXPECT_EQ(s.count(), c.count());
  std::bitset<N> s2 = ~s;
  cxx14::bitset<N> c2 = ~c;
  EXPECT_EQ(s2.to_string(), c2.to_string());
  EXPECT_EQ((s & s2).to_string(), (c & c2).to_string());
  EXPECT_EQ((s | s2).to_string(), (c | c2).to_string());
  EXPECT_EQ((s ^ s2).to_string(), (c ^ c2).to_string());
  std::bitset<N> s3 = s << 3;
  cxx14::bitset<N> c3 = c << 3;
  EXPECT_EQ(s3.to_string(), c3.to_string());
  EXPECT_EQ((s >> 3).to_string(), (c >> 3).to_string());
  EXPECT_TRUE(c == c);
}

// ---------------------------------------------------------------------------
// 1. 构造族与基本操作
// ---------------------------------------------------------------------------
TEST(Bitset, bitset_basic)
{
  cxx14::bitset<8> b;                        // 默认全 0
  EXPECT_EQ(b.to_ulong(), 0UL);
  EXPECT_EQ(b.count(), std::size_t(0));
  EXPECT_TRUE(b.none());
  EXPECT_TRUE(!b.any());
  EXPECT_EQ(b.size(), std::size_t(8));

  cxx14::bitset<8> b2(0xABUL);               // unsigned long 位拷贝
  EXPECT_EQ(b2.to_ulong(), 0xABUL);
  EXPECT_EQ(b2.count(), std::size_t(5));
  EXPECT_TRUE(b2.test(0) && b2.test(1) && b2.test(3) && b2.test(5) && b2.test(7));
  EXPECT_TRUE(!b2.test(2) && !b2.test(4) && !b2.test(6));
  EXPECT_TRUE(b2.any());
  EXPECT_TRUE(!b2.none());

  cxx14::bitset<8> b3(cxx14::detail::uint64_t(0xF0));  // 64 位载体（值按 N 位截断）
  EXPECT_EQ(b3.to_ulong(), 0xF0UL);
  EXPECT_EQ(b3.to_ullong(), cxx14::detail::uint64_t(0xF0));

  cxx14::bitset<8> b4(0xABUL);
  b4.set();
  EXPECT_EQ(b4.to_ulong(), 0xFFUL);
  b4.reset(3);
  EXPECT_TRUE(!b4.test(3));
  b4.flip();                        // set 后 reset(3) 再全翻：0x08
  EXPECT_EQ(b4.to_ulong(), 0x08UL);
  b4.flip(0);
  EXPECT_TRUE(b4.test(0));
  b4.reset();
  EXPECT_EQ(b4.count(), std::size_t(0));
  EXPECT_EQ(b4.to_string(), std::string("00000000"));

  // set(pos, value)
  b4.set(2, true);
  EXPECT_TRUE(b4.test(2));
  b4.set(2, false);
  EXPECT_TRUE(!b4.test(2));

  EXPECT_EQ(b2.to_string(), std::string("10101011"));
  EXPECT_EQ(b2.to_string('x', 'y'), std::string("yxyxyxyy"));
  EXPECT_EQ(b2.to_string<char>(), std::string("10101011"));
  EXPECT_EQ(b2.to_string<char>(char('x'), char('y')), std::string("yxyxyxyy"));

  EXPECT_EQ(b2.to_ulong(), 0xABUL);
  EXPECT_EQ(b2.to_ullong(), cxx14::detail::uint64_t(0xAB));

  diff_ctor_ulong<8>(0);
  diff_ctor_ulong<8>(0xABUL);
  // 注：0xFFFFFFFFFFFFFFFFUL 在 LLP64（Windows）上超出 unsigned long 范围，
  // 触发 -Wlong-long/-Woverflow；~0UL 表示"unsigned long 全 1"，语义等价。
  diff_ctor_ulong<64>(~0UL);
  diff_ctor_ulong<1>(1);

  // BUG-BITSET-001 回归（绝对值断言，LP64 与 ILP32/LLP64 必须一致）
  {
    const cxx14::detail::uint64_t bit32 =
        (cxx14::detail::uint64_t(0x1UL) << 32) | cxx14::detail::uint64_t(0x9ABCDEF0UL);
    expect_u64_ctor<33>(bit32);   // 边界：第 32 位（第二个字最低位）
    expect_u64_ctor<64>(bit32);
    expect_u64_ctor<65>(bit32);
    expect_u64_ctor<100>(bit32);

    const cxx14::detail::uint64_t mixed =
        (cxx14::detail::uint64_t(0x12345678UL) << 32) | cxx14::detail::uint64_t(0x9ABCDEF0UL);
    expect_u64_ctor<64>(mixed);
    expect_u64_ctor<65>(mixed);
    expect_u64_ctor<100>(mixed);
    expect_u64_ctor<128>(mixed);

    const cxx14::detail::uint64_t all = ~cxx14::detail::uint64_t(0);
    expect_u64_ctor<33>(all);
    expect_u64_ctor<64>(all);
    expect_u64_ctor<65>(all);
    expect_u64_ctor<100>(all);
  }
}

// ---------------------------------------------------------------------------
// 2. operator[] 代理
// ---------------------------------------------------------------------------
TEST(Bitset, bitset_reference)
{
  cxx14::bitset<16> b(0x00FFUL);
  b[8] = true;
  EXPECT_TRUE(b.test(8));
  b[8] = false;
  EXPECT_TRUE(!b.test(8));

  // 用代理式读写
  b[0] = b[1];
  EXPECT_EQ(b[0], b[1]);
  b[3] = true;
  bool v = b[3];
  EXPECT_TRUE(v);
  b.flip(3);
  EXPECT_TRUE(!b[3]);
  EXPECT_TRUE(b[0] == true);
  b[0] = true;
  b[0].flip();
  EXPECT_TRUE(!b[0]);
  EXPECT_EQ(~b[0], true);
  EXPECT_EQ(static_cast<bool>(b[1]), true);

  // 与 std::bitset 对同一读改写序列差分
  std::bitset<16> s(0x00FFUL);
  cxx14::bitset<16> c(0x00FFUL);
  for (int i = 0; i < 16; ++i)
    {
      bool x = ((i * 7 + 3) % 5) != 0;
      s[i] = x;
      c[i] = x;
      if (i % 3 == 0)
        {
          s.flip(i);
          c.flip(i);
        }
    }
  EXPECT_EQ(s.to_string(), c.to_string());
}

// ---------------------------------------------------------------------------
// 3. 位运算 / 移位 / 比较
// ---------------------------------------------------------------------------
TEST(Bitset, bitset_operators)
{
  cxx14::bitset<12> a(0x5A5UL), b(0x3C3UL);
  EXPECT_EQ((a & b).to_ulong(), 0x5A5UL & 0x3C3UL);
  EXPECT_EQ((a | b).to_ulong(), 0x5A5UL | 0x3C3UL);
  EXPECT_EQ((a ^ b).to_ulong(), 0x5A5UL ^ 0x3C3UL);
  cxx14::bitset<12> c;
  c = a;
  c &= b;
  EXPECT_EQ(c.to_ulong(), a.to_ulong() & b.to_ulong());
  c = a;
  c |= b;
  EXPECT_EQ(c.to_ulong(), a.to_ulong() | b.to_ulong());
  c = a;
  c ^= b;
  EXPECT_EQ(c.to_ulong(), a.to_ulong() ^ b.to_ulong());

  EXPECT_EQ((a << 3).to_ulong(), (0x5A5UL << 3) & 0xFFFUL);
  EXPECT_EQ((a >> 3).to_ulong(), 0x5A5UL >> 3);
  c = a;
  c <<= 3;
  EXPECT_EQ(c.to_ulong(), (0x5A5UL << 3) & 0xFFFUL);
  c = a;
  c >>= 3;
  EXPECT_EQ(c.to_ulong(), 0x5A5UL >> 3);
  // 位移 >= 位宽 → 全 0
  EXPECT_EQ((a << 12).to_ulong(), 0UL);
  EXPECT_EQ((a >> 12).to_ulong(), 0UL);
  EXPECT_EQ((a << 100).to_ulong(), 0UL);

  cxx14::bitset<12> x(0x5A5UL), y(0x5A5UL), z(0x001UL);
  EXPECT_TRUE(x == y);
  EXPECT_TRUE(!(x != y));
  EXPECT_TRUE(x != z);

  diff_ops<12>(std::bitset<12>(0x5A5UL), cxx14::bitset<12>(0x5A5UL));
  diff_ops<1>(std::bitset<1>(1), cxx14::bitset<1>(1));
}

// ---------------------------------------------------------------------------
// 4. 字符串构造 / to_string / 流运算符
// ---------------------------------------------------------------------------
TEST(Bitset, bitset_string_io)
{
  std::string s("01010101");
  cxx14::bitset<8> b1(s);
  EXPECT_EQ(b1.to_ulong(), 0x55UL);
  cxx14::bitset<8> b2(s, 2);            // 从 position=2 起
  cxx14::bitset<8> b3(s, 2, 3);         // 从 position=2 起 3 位
  cxx14::bitset<8> b4(s, 0, 8, '0', '1');
  cxx14::bitset<8> b5(s, 0, 8, '1', '0');  // 0/1 反转
  EXPECT_EQ(b4.to_string(), s);
  EXPECT_EQ(b5.to_string(), std::string("10101010"));
  // 与 std::bitset 的 (str, pos) / (str, pos, n) 构造差分（C++98 均可用）
  {
    std::bitset<8> sb2(s, 2), sb3(s, 2, 3);
    EXPECT_EQ(sb2.to_string(), b2.to_string());
    EXPECT_EQ(sb3.to_string(), b3.to_string());
  }

  // C 字符数组构造（C++11 分支）
  cxx14::bitset<8> b6("10101010");
  EXPECT_EQ(b6.to_string(), std::string("10101010"));
  const char* cs = "1100";
  cxx14::bitset<8> b7(cs, 4);
  // 字符数组 ctor：右侧对齐（短于 N 时高位补 0），GCC 字符串构造语义
  EXPECT_EQ(b7.to_string(), std::string("00001100"));
  cxx14::bitset<4> b8("1010", 4, '1', '0');  // zero='1', one='0'
  EXPECT_EQ(b8.to_string(), std::string("0101"));

  // 与 std::bitset 字符串构造差分
  std::bitset<8> s1(s);
  EXPECT_EQ(s1.to_ulong(), b1.to_ulong());
  std::bitset<8> s3(s, 2, 3);
  EXPECT_EQ(s3.to_string(), b3.to_string());

  // 流输入输出
  std::istringstream in("10101010");
  cxx14::bitset<8> ib;
  in >> ib;
  EXPECT_EQ(ib.to_string(), std::string("10101010"));

  std::ostringstream out;
  out << ib;
  EXPECT_EQ(out.str(), std::string("10101010"));

  std::istringstream in2("110011");
  cxx14::bitset<8> ib2;
  in2 >> ib2;
  std::istringstream sin2("110011");
  std::bitset<8> sib2;
  sin2 >> sib2;
  EXPECT_EQ(sib2.to_string(), ib2.to_string());
  EXPECT_EQ(sin2.fail(), in2.fail());

  std::istringstream in3("1102");
  cxx14::bitset<4> ib3;
  in3 >> ib3;
  std::istringstream sin3("1102");
  std::bitset<4> sib3;
  sin3 >> sib3;
  EXPECT_EQ(sib3.to_string(), ib3.to_string());
  // BUG-BITSET-002（已修）：C++14 [bitset.operators] 与 GCC 6.4 实现语义——
  // 提取到部分位后遇到非 0/1 字符只终止提取、字符留在流中，**不置 failbit**；
  // 仅当"一个字符都没提取到"时才置 failbit。
  EXPECT_FALSE(in3.fail());
  EXPECT_EQ(sin3.fail(), in3.fail());   // 与宿主 std::bitset 差分
  EXPECT_EQ(sin3.eof(), in3.eof());

  // 与 std:: 流行为差分
  std::istringstream sin("10101010");
  std::bitset<8> sib;
  sin >> sib;
  EXPECT_EQ(sib.to_string(), ib.to_string());

  // 自定义 0/1 字符的 to_string
  cxx14::bitset<8> cb(0x0FUL);
  // 0x0F = bits7..0 = 00001111 → 前四个 0 用 '.'，后四个 1 用 '#'
  EXPECT_EQ(cb.to_string('.', '#'), std::string("....####"));
}

// ---------------------------------------------------------------------------
// 5. 边界 N = 0 / 1 / 63 / 64 / 65 / 100
// ---------------------------------------------------------------------------
template <std::size_t N>
static void boundary_case()
{
  cxx14::bitset<N> b;
  EXPECT_EQ(b.size(), N);
  EXPECT_EQ(b.count(), std::size_t(0));
  EXPECT_TRUE(b.none());
  EXPECT_EQ(b.to_ulong(), 0UL);
  EXPECT_EQ(b.to_string().size(), N);
  if (N > 0)
    {
      b.flip();
      EXPECT_EQ(b.count(), N);
      EXPECT_TRUE(b.all());
      EXPECT_EQ(b.to_string(), std::string(N, '1'));
      b.reset();
      EXPECT_TRUE(b.none());
      EXPECT_EQ(b.to_ulong(), 0UL);
    }
  else
    {
      // bitset<0> 的 test/set/flip(pos) 越界行为由 _M_check 抛 out_of_range
      bool threw = false;
      try
        {
          b.test(0);
        }
      catch (const std::out_of_range&)
        {
          threw = true;
        }
      EXPECT_TRUE(threw);
      threw = false;
      try
        {
          b.set(0);
        }
      catch (const std::out_of_range&)
        {
          threw = true;
        }
      EXPECT_TRUE(threw);
    }
}

template <std::size_t N>
static void boundary_set_high_bit()
{
  if (N == 0)
    return;
  cxx14::bitset<N> b;
  b.set(N - 1);                    // 最高位
  EXPECT_TRUE(b.test(N - 1));
  EXPECT_EQ(b.count(), std::size_t(1));
  std::bitset<N> s;
  s.set(N - 1);
  EXPECT_EQ(s.to_string(), b.to_string());
  if (N <= sizeof(unsigned long) * CHAR_BIT)
    {
      EXPECT_EQ(s.to_ulong(), b.to_ulong());
    }
  b.set();                        // 全 1，再验证 count/size
  EXPECT_EQ(b.count(), N);
  EXPECT_TRUE(b.all());
  EXPECT_EQ(b.to_string(), std::string(N, '1'));
}

TEST(Bitset, bitset_boundaries)
{
  boundary_case<0>();
  boundary_case<1>();
  boundary_case<63>();
  boundary_case<64>();
  boundary_case<65>();
  boundary_case<100>();

  boundary_set_high_bit<1>();
  boundary_set_high_bit<63>();
  boundary_set_high_bit<64>();
  boundary_set_high_bit<65>();
  boundary_set_high_bit<100>();

  // 跨字边界位索引
  cxx14::bitset<130> big;
  big.set(0); big.set(63); big.set(64); big.set(65); big.set(129);
  EXPECT_EQ(big.count(), std::size_t(5));
  EXPECT_TRUE(big.test(0) && big.test(63) && big.test(64) && big.test(65)
        && big.test(129));
  EXPECT_TRUE(!big.test(1) && !big.test(62) && !big.test(66) && !big.test(128));
  // to_ulong 溢出应抛 overflow_error
  bool threw = false;
  try
    {
      big.to_ulong();
    }
  catch (const std::overflow_error&)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  // 位移跨字
  cxx14::bitset<130> sh;
  sh.set(0);
  cxx14::bitset<130> l = sh << 64;
  EXPECT_TRUE(l.test(64));
  EXPECT_EQ(l.count(), std::size_t(1));
  cxx14::bitset<130> r = l >> 64;
  EXPECT_TRUE(r.test(0));
}

// ---------------------------------------------------------------------------
// 6. hash<bitset>
// ---------------------------------------------------------------------------
TEST(Bitset, bitset_hash)
{
  cxx14::bitset<8> a(0xABUL), b(0xABUL), c(0xCDUL);
  cxx14::hash<cxx14::bitset<8> > h;
  EXPECT_EQ(h(a), h(b));
  EXPECT_TRUE(h(a) != h(c));
  cxx14::hash<cxx14::bitset<0> > h0;
  EXPECT_EQ(h0(cxx14::bitset<0>()), std::size_t(0));
  // 同一进程内稳定
  EXPECT_EQ(h(a), h(a));
}
