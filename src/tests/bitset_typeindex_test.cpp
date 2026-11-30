// ===========================================================================
// bitset_typeindex_test.cpp —— cxx14::bitset + cxx14::type_index 自测
//
// 覆盖：
//   1. bitset 构造族：默认、unsigned long / detail::uint64_t、字符串（子串/区间/
//      自定义 0/1 字符）、C 字符数组
//   2. 位操作：set/reset/flip、operator[] 代理读写、count/size/test/any/none/all
//   3. 位运算与移位：& | ^ ~ << >> <<= >>= &= |= ^=；比较运算符
//   4. 边界 N = 0 / 1 / 63 / 64 / 65 / 100
//   5. to_ulong / to_ullong / to_string（含自定义字符）/ 输入输出运算符 / hash
//   6. type_index：构造、==/!=/</<=/>/>=、hash_code/name、hash<type_index>、容器键
//   7. 与真实 std::bitset 的逐项差分（同一 TU，C++98 可用面）；C++14 差分另见
//      src/tests/diff/bitset_typeindex_cxx14_diff.cpp
// ===========================================================================
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <string>
#include <bitset>
#include <typeinfo>
#include <map>

static int g_fail = 0;

#define CHECK(cond)                                                          \
  do                                                                         \
    {                                                                        \
      if (!(cond))                                                           \
        {                                                                    \
          std::printf("FAIL line %d: %s\n", __LINE__, #cond);                \
          ++g_fail;                                                          \
        }                                                                    \
    }                                                                        \
  while (0)

#define CHECK_EQ(a, b)                                                       \
  do                                                                         \
    {                                                                        \
      if (!((a) == (b)))                                                     \
        {                                                                    \
          std::printf("FAIL line %d: %s != %s\n", __LINE__, #a, #b);         \
          ++g_fail;                                                          \
        }                                                                    \
    }                                                                        \
  while (0)

// 逐项差分辅助：同一操作分别作用于 std::bitset / cxx14::bitset，比较可观察量。
template <std::size_t N>
static void diff_ctor_ulong(unsigned long v)
{
  std::bitset<N> s(v);
  cxx14::bitset<N> c(v);
  CHECK_EQ(s.to_ulong(), c.to_ulong());
  CHECK_EQ(s.count(), c.count());
  CHECK_EQ(s.size(), c.size());
  CHECK_EQ(s.none(), c.none());
  CHECK_EQ(s.any(), c.any());
  CHECK_EQ(s.to_string(), c.to_string());
  for (std::size_t i = 0; i < N; ++i)
    CHECK_EQ(s.test(i), c.test(i));
}

template <std::size_t N>
static void diff_ops(const std::bitset<N>& s, const cxx14::bitset<N>& c)
{
  CHECK_EQ(s.to_string(), c.to_string());
  CHECK_EQ(s.count(), c.count());
  std::bitset<N> s2 = ~s;
  cxx14::bitset<N> c2 = ~c;
  CHECK_EQ(s2.to_string(), c2.to_string());
  CHECK_EQ((s & s2).to_string(), (c & c2).to_string());
  CHECK_EQ((s | s2).to_string(), (c | c2).to_string());
  CHECK_EQ((s ^ s2).to_string(), (c ^ c2).to_string());
  std::bitset<N> s3 = s << 3;
  cxx14::bitset<N> c3 = c << 3;
  CHECK_EQ(s3.to_string(), c3.to_string());
  CHECK_EQ((s >> 3).to_string(), (c >> 3).to_string());
  CHECK(c == c);
}

// ---------------------------------------------------------------------------
// 1. 构造族与基本操作
// ---------------------------------------------------------------------------
static void test_bitset_basic()
{
  cxx14::bitset<8> b;                        // 默认全 0
  CHECK_EQ(b.to_ulong(), 0UL);
  CHECK_EQ(b.count(), std::size_t(0));
  CHECK(b.none());
  CHECK(!b.any());
  CHECK_EQ(b.size(), std::size_t(8));

  cxx14::bitset<8> b2(0xABUL);               // unsigned long 位拷贝
  CHECK_EQ(b2.to_ulong(), 0xABUL);
  CHECK_EQ(b2.count(), std::size_t(5));
  CHECK(b2.test(0) && b2.test(1) && b2.test(3) && b2.test(5) && b2.test(7));
  CHECK(!b2.test(2) && !b2.test(4) && !b2.test(6));
  CHECK(b2.any());
  CHECK(!b2.none());

  cxx14::bitset<8> b3(cxx14::detail::uint64_t(0xF0));  // 64 位载体（高字截断）
  CHECK_EQ(b3.to_ulong(), 0xF0UL);
  CHECK_EQ(b3.to_ullong(), cxx14::detail::uint64_t(0xF0));

  cxx14::bitset<8> b4(0xABUL);
  b4.set();
  CHECK_EQ(b4.to_ulong(), 0xFFUL);
  b4.reset(3);
  CHECK(!b4.test(3));
  b4.flip();                        // set 后 reset(3) 再全翻：0x08
  CHECK_EQ(b4.to_ulong(), 0x08UL);
  b4.flip(0);
  CHECK(b4.test(0));
  b4.reset();
  CHECK_EQ(b4.count(), std::size_t(0));
  CHECK_EQ(b4.to_string(), std::string("00000000"));

  // set(pos, value)
  b4.set(2, true);
  CHECK(b4.test(2));
  b4.set(2, false);
  CHECK(!b4.test(2));

  CHECK_EQ(b2.to_string(), std::string("10101011"));
  CHECK_EQ(b2.to_string('x', 'y'), std::string("yxyxyxyy"));
  CHECK_EQ(b2.to_string<char>(), std::string("10101011"));
  CHECK_EQ(b2.to_string<char>(char('x'), char('y')), std::string("yxyxyxyy"));

  CHECK_EQ(b2.to_ulong(), 0xABUL);
  CHECK_EQ(b2.to_ullong(), cxx14::detail::uint64_t(0xAB));

  diff_ctor_ulong<8>(0);
  diff_ctor_ulong<8>(0xABUL);
  // 注：0xFFFFFFFFFFFFFFFFUL 在 LLP64（Windows）上超出 unsigned long 范围，
  // 触发 -Wlong-long/-Woverflow；~0UL 表示"unsigned long 全 1"，语义等价。
  diff_ctor_ulong<64>(~0UL);
  diff_ctor_ulong<1>(1);
}

// ---------------------------------------------------------------------------
// 2. operator[] 代理
// ---------------------------------------------------------------------------
static void test_bitset_reference()
{
  cxx14::bitset<16> b(0x00FFUL);
  b[8] = true;
  CHECK(b.test(8));
  b[8] = false;
  CHECK(!b.test(8));

  // 用代理式读写
  b[0] = b[1];
  CHECK_EQ(b[0], b[1]);
  b[3] = true;
  bool v = b[3];
  CHECK(v);
  b.flip(3);
  CHECK(!b[3]);
  CHECK(b[0] == true);
  b[0] = true;
  b[0].flip();
  CHECK(!b[0]);
  CHECK_EQ(~b[0], true);
  CHECK_EQ(static_cast<bool>(b[1]), true);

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
  CHECK_EQ(s.to_string(), c.to_string());
}

// ---------------------------------------------------------------------------
// 3. 位运算 / 移位 / 比较
// ---------------------------------------------------------------------------
static void test_bitset_operators()
{
  cxx14::bitset<12> a(0x5A5UL), b(0x3C3UL);
  CHECK_EQ((a & b).to_ulong(), 0x5A5UL & 0x3C3UL);
  CHECK_EQ((a | b).to_ulong(), 0x5A5UL | 0x3C3UL);
  CHECK_EQ((a ^ b).to_ulong(), 0x5A5UL ^ 0x3C3UL);
  cxx14::bitset<12> c;
  c = a;
  c &= b;
  CHECK_EQ(c.to_ulong(), a.to_ulong() & b.to_ulong());
  c = a;
  c |= b;
  CHECK_EQ(c.to_ulong(), a.to_ulong() | b.to_ulong());
  c = a;
  c ^= b;
  CHECK_EQ(c.to_ulong(), a.to_ulong() ^ b.to_ulong());

  CHECK_EQ((a << 3).to_ulong(), (0x5A5UL << 3) & 0xFFFUL);
  CHECK_EQ((a >> 3).to_ulong(), 0x5A5UL >> 3);
  c = a;
  c <<= 3;
  CHECK_EQ(c.to_ulong(), (0x5A5UL << 3) & 0xFFFUL);
  c = a;
  c >>= 3;
  CHECK_EQ(c.to_ulong(), 0x5A5UL >> 3);
  // 位移 >= 位宽 → 全 0
  CHECK_EQ((a << 12).to_ulong(), 0UL);
  CHECK_EQ((a >> 12).to_ulong(), 0UL);
  CHECK_EQ((a << 100).to_ulong(), 0UL);

  cxx14::bitset<12> x(0x5A5UL), y(0x5A5UL), z(0x001UL);
  CHECK(x == y);
  CHECK(!(x != y));
  CHECK(x != z);

  diff_ops<12>(std::bitset<12>(0x5A5UL), cxx14::bitset<12>(0x5A5UL));
  diff_ops<1>(std::bitset<1>(1), cxx14::bitset<1>(1));
}

// ---------------------------------------------------------------------------
// 4. 字符串构造 / to_string / 流运算符
// ---------------------------------------------------------------------------
static void test_bitset_string_io()
{
  std::string s("01010101");
  cxx14::bitset<8> b1(s);
  CHECK_EQ(b1.to_ulong(), 0x55UL);
  cxx14::bitset<8> b2(s, 2);            // 从 position=2 起
  cxx14::bitset<8> b3(s, 2, 3);         // 从 position=2 起 3 位
  cxx14::bitset<8> b4(s, 0, 8, '0', '1');
  cxx14::bitset<8> b5(s, 0, 8, '1', '0');  // 0/1 反转
  CHECK_EQ(b4.to_string(), s);
  CHECK_EQ(b5.to_string(), std::string("10101010"));
  // 与 std::bitset 的 (str, pos) / (str, pos, n) 构造差分（C++98 均可用）
  {
    std::bitset<8> sb2(s, 2), sb3(s, 2, 3);
    CHECK_EQ(sb2.to_string(), b2.to_string());
    CHECK_EQ(sb3.to_string(), b3.to_string());
  }

  // C 字符数组构造（C++11 分支）
  cxx14::bitset<8> b6("10101010");
  CHECK_EQ(b6.to_string(), std::string("10101010"));
  const char* cs = "1100";
  cxx14::bitset<8> b7(cs, 4);
  // 字符数组 ctor：右侧对齐（短于 N 时高位补 0），GCC 字符串构造语义
  CHECK_EQ(b7.to_string(), std::string("00001100"));
  cxx14::bitset<4> b8("1010", 4, '1', '0');  // zero='1', one='0'
  CHECK_EQ(b8.to_string(), std::string("0101"));

  // 与 std::bitset 字符串构造差分
  std::bitset<8> s1(s);
  CHECK_EQ(s1.to_ulong(), b1.to_ulong());
  std::bitset<8> s3(s, 2, 3);
  CHECK_EQ(s3.to_string(), b3.to_string());

  // 流输入输出
  std::istringstream in("10101010");
  cxx14::bitset<8> ib;
  in >> ib;
  CHECK_EQ(ib.to_string(), std::string("10101010"));

  std::ostringstream out;
  out << ib;
  CHECK_EQ(out.str(), std::string("10101010"));

  std::istringstream in2("110011");
  cxx14::bitset<8> ib2;
  in2 >> ib2;
  std::istringstream sin2("110011");
  std::bitset<8> sib2;
  sin2 >> sib2;
  CHECK_EQ(sib2.to_string(), ib2.to_string());
  CHECK_EQ(sin2.fail(), in2.fail());

  std::istringstream in3("1102");
  cxx14::bitset<4> ib3;
  in3 >> ib3;
  std::istringstream sin3("1102");
  std::bitset<4> sib3;
  sin3 >> sib3;
  CHECK_EQ(sib3.to_string(), ib3.to_string());
  // 宿主 g++ 4.4 的 std::bitset 对非法字符不置 failbit（不符合 C++14
  // [bitset.operators]，GCC 6.4 源是置 failbit）；本库按 GCC 6.4 源码行为断言，
  // 不与 g++4.4 std 差分该位。
  CHECK(in3.fail());  // 非 0/1 字符 → failbit

  // 与 std:: 流行为差分
  std::istringstream sin("10101010");
  std::bitset<8> sib;
  sin >> sib;
  CHECK_EQ(sib.to_string(), ib.to_string());

  // 自定义 0/1 字符的 to_string
  cxx14::bitset<8> cb(0x0FUL);
  // 0x0F = bits7..0 = 00001111 → 前四个 0 用 '.'，后四个 1 用 '#'
  CHECK_EQ(cb.to_string('.', '#'), std::string("....####"));
}

// ---------------------------------------------------------------------------
// 5. 边界 N = 0 / 1 / 63 / 64 / 65 / 100
// ---------------------------------------------------------------------------
template <std::size_t N>
static void boundary_case()
{
  cxx14::bitset<N> b;
  CHECK_EQ(b.size(), N);
  CHECK_EQ(b.count(), std::size_t(0));
  CHECK(b.none());
  CHECK_EQ(b.to_ulong(), 0UL);
  CHECK_EQ(b.to_string().size(), N);
  if (N > 0)
    {
      b.flip();
      CHECK_EQ(b.count(), N);
      CHECK(b.all());
      CHECK_EQ(b.to_string(), std::string(N, '1'));
      b.reset();
      CHECK(b.none());
      CHECK_EQ(b.to_ulong(), 0UL);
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
      CHECK(threw);
      threw = false;
      try
        {
          b.set(0);
        }
      catch (const std::out_of_range&)
        {
          threw = true;
        }
      CHECK(threw);
    }
}

template <std::size_t N>
static void boundary_set_high_bit()
{
  if (N == 0)
    return;
  cxx14::bitset<N> b;
  b.set(N - 1);                    // 最高位
  CHECK(b.test(N - 1));
  CHECK_EQ(b.count(), std::size_t(1));
  std::bitset<N> s;
  s.set(N - 1);
  CHECK_EQ(s.to_string(), b.to_string());
  if (N <= sizeof(unsigned long) * CHAR_BIT)
    CHECK_EQ(s.to_ulong(), b.to_ulong());
  b.set();                        // 全 1，再验证 count/size
  CHECK_EQ(b.count(), N);
  CHECK(b.all());
  CHECK_EQ(b.to_string(), std::string(N, '1'));
}

static void test_bitset_boundaries()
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
  CHECK_EQ(big.count(), std::size_t(5));
  CHECK(big.test(0) && big.test(63) && big.test(64) && big.test(65)
        && big.test(129));
  CHECK(!big.test(1) && !big.test(62) && !big.test(66) && !big.test(128));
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
  CHECK(threw);
  // 位移跨字
  cxx14::bitset<130> sh;
  sh.set(0);
  cxx14::bitset<130> l = sh << 64;
  CHECK(l.test(64));
  CHECK_EQ(l.count(), std::size_t(1));
  cxx14::bitset<130> r = l >> 64;
  CHECK(r.test(0));
}

// ---------------------------------------------------------------------------
// 6. hash<bitset>
// ---------------------------------------------------------------------------
static void test_bitset_hash()
{
  cxx14::bitset<8> a(0xABUL), b(0xABUL), c(0xCDUL);
  cxx14::hash<cxx14::bitset<8> > h;
  CHECK_EQ(h(a), h(b));
  CHECK(h(a) != h(c));
  cxx14::hash<cxx14::bitset<0> > h0;
  CHECK_EQ(h0(cxx14::bitset<0>()), std::size_t(0));
  // 同一进程内稳定
  CHECK_EQ(h(a), h(a));
}

// ---------------------------------------------------------------------------
// 7. type_index
// ---------------------------------------------------------------------------
static void test_typeindex()
{
  cxx14::type_index ti(typeid(int));
  cxx14::type_index ti2(typeid(int));
  cxx14::type_index td(typeid(double));

  CHECK(ti == ti2);
  CHECK(!(ti != ti2));
  CHECK(ti != td);
  CHECK_EQ(ti.hash_code(), ti2.hash_code());
  CHECK(ti.hash_code() != td.hash_code());
  CHECK_EQ(std::string(ti.name()), std::string(typeid(int).name()));
  CHECK_EQ(std::string(td.name()), std::string(typeid(double).name()));

  // 严格弱序（std::map 键要求）
  CHECK(!(ti < ti2));
  CHECK(ti < td || td < ti);
  CHECK(ti <= ti2);
  CHECK(ti >= ti2);
  bool consistent = (ti < td) ? !(td < ti) : true;
  CHECK(consistent);

  // hash<type_index>
  cxx14::hash<cxx14::type_index> h;
  CHECK_EQ(h(ti), ti.hash_code());
  CHECK_EQ(h(ti), h(ti2));
  cxx14::hash<cxx14::type_index>::result_type r = h(td);
  (void)r;

  // 容器键用法
  cxx14::map<cxx14::type_index, int> m;
  m[ti] = 1;
  m[td] = 2;
  CHECK_EQ(m.size(), std::size_t(2));
  CHECK_EQ(m[ti], 1);
  CHECK_EQ(m[td], 2);

  cxx14::set<cxx14::type_index> st;
  st.insert(ti);
  st.insert(ti2);
  st.insert(td);
  CHECK_EQ(st.size(), std::size_t(2));

  // std::map 键用法（宿主 C++98 也有 std::type_info 排序，但用自定义比较器）
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main()
{
  test_bitset_basic();
  test_bitset_reference();
  test_bitset_operators();
  test_bitset_string_io();
  test_bitset_boundaries();
  test_bitset_hash();
  test_typeindex();
  std::printf("bitset_typeindex_test: %s (fails=%d)\n",
              g_fail == 0 ? "PASS" : "FAIL", g_fail);
  return g_fail == 0 ? 0 : 1;
}
