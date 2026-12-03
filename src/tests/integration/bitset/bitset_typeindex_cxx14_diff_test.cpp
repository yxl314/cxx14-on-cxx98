// ===========================================================================
// bitset_typeindex_cxx14_diff_test.cpp —— C++14 下 std::bitset/std::type_index
// 与 cxx14::bitset/cxx14::type_index 的可观察行为差分测试。
//
// 布局：src/tests/integration/bitset/；CMake 对路径含 `_cxx14_diff` 的目标
// 设置 CXX_STANDARD 14，因此在 C++14 构建里注册为 CTest（C++98 门禁不编译）。
//
// 编译运行（开发机 C++14；CMake 构建亦可直接跑该 CTest）：
//   g++ -std=c++14 -O2 -Wall -Wextra -pedantic -Werror -I src/include
//       src/tests/integration/bitset/bitset_typeindex_cxx14_diff_test.cpp -o /tmp/bs_diff
//   /tmp/bs_diff
//
// 不比较项：libstdc++ 内部 _Base_bitset 布局/字序（只比可观察值）、hash 数值
// 本身（不同算法，只比“同值稳定/异值大概率不同”）、C++11 宿主 type_info::
// hash_code() 与 C++98 name() 哈希的具体数值（只比同类型一致/跨类型不同）。
// ===========================================================================
#include <gtest/gtest.h>

#if __cplusplus < 201402L
# error "本差分 TU 需 -std=c++14 或更高（CMake 按路径含 _cxx14_diff 设 CXX_STANDARD 14）"
#endif
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/typeindex/typeindex.hpp>

#include <bitset>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <vector>

// 差分断言：条件不一致即 gtest 失败，失败信息带观测项名称。
#define DIFF_CHECK(cond, what) EXPECT_TRUE(cond) << what


// BUG-BITSET-001 / 基线 R12 修复：形参必须是 64 位载体。原实现为 `unsigned long`，
// 在 LLP64（Windows MinGW/MSVC）与 Linux -m32 上把下面的 64 位实参在调用点截断成
// 低 32 位 → 既触发 4 条 -Woverflow，又让 bitset<64>/<65>/<100>/<130> 的高位差分
// 退化为假通过（BUG-BITSET-001 因此在 Windows CI 漏网）。形参改 detail::uint64_t
// 后，十六进制 `UL` 字面量按宿主自动选 unsigned long / unsigned long long，
// 均可精确转换为 uint64_t，调用点无需改动。
template <std::size_t N>
static void diff_bitset_ops(cxx14::detail::uint64_t v)
{
  std::bitset<N> s(v);
  cxx14::bitset<N> c(v);
  DIFF_CHECK(s.to_string() == c.to_string(), "to_string");
  DIFF_CHECK(s.count() == c.count(), "count");
  DIFF_CHECK(s.size() == c.size(), "size");
  DIFF_CHECK(s.none() == c.none(), "none");
  DIFF_CHECK(s.any() == c.any(), "any");
  // to_ulong 的溢出行为也要一致：32 位 unsigned long 宿主（Windows LLP64 /
  // Linux -m32）上 N>32 或值超出 unsigned long 时，std 与 cxx14 都必须抛
  // overflow_error（本 TU 的 64 位实参在 R12 修复后才会真正走到这里）。
  {
    unsigned long su = 0, cu = 0;
    bool s_ok = true, c_ok = true;
    try { su = s.to_ulong(); } catch (const std::overflow_error&) { s_ok = false; }
    try { cu = c.to_ulong(); } catch (const std::overflow_error&) { c_ok = false; }
    DIFF_CHECK(s_ok == c_ok, "to_ulong throw");
    if (s_ok && c_ok)
      {
        DIFF_CHECK(su == cu, "to_ulong");
      }
  }

  // BUG-BITSET-001 回归：32..min(N,64)-1 位必须与 std 逐位一致；若把上面的形参
  // 退回 `unsigned long`（或回退库内高层补写修复），本断言在 Windows/-m32 上必失败。
  if (N > 32)
    {
      const std::size_t hi_end = (N < 64) ? N : 64;
      for (std::size_t i = 32; i < hi_end; ++i)
        DIFF_CHECK(s.test(i) == c.test(i), "u64 high bit");
      DIFF_CHECK(s.count() == c.count(), "u64 high count");
    }

  // 逐位读改写序列
  for (std::size_t i = 0; i < N; ++i)
    {
      bool bit = ((i * 37 + 11) % 7) < 3;
      s[i] = bit;
      c[i] = bit;
    }
  DIFF_CHECK(s.to_string() == c.to_string(), "reference write");

  // 位运算与移位
  std::bitset<N> s2(v);
  cxx14::bitset<N> c2(v);
  s2.flip(); c2.flip();
  DIFF_CHECK((s & s2).to_string() == (c & c2).to_string(), "and");
  DIFF_CHECK((s | s2).to_string() == (c | c2).to_string(), "or");
  DIFF_CHECK((s ^ s2).to_string() == (c ^ c2).to_string(), "xor");
  DIFF_CHECK((~s).to_string() == (~c).to_string(), "not");
  for (std::size_t sh = 0; sh <= N + 2; ++sh)
    {
      DIFF_CHECK((s << sh).to_string() == (c << sh).to_string(), "shl");
      DIFF_CHECK((s >> sh).to_string() == (c >> sh).to_string(), "shr");
    }
  DIFF_CHECK((s == s) == (c == c), "eq");
  // 字符串构造（std::bitset 支持 (str,pos,n) 与 C++14 的 (str,pos,n,zero,one)）
  const std::string str("101100101110");
  for (std::size_t pos = 0; pos <= str.size(); ++pos)
    for (std::size_t n = 0; n <= str.size() + 2; n += 3)
      {
        std::bitset<N> ss;
        cxx14::bitset<N> cc;
        bool ok = true;
        try
          {
            ss = std::bitset<N>(str, pos, n);
          }
        catch (...)
          {
            ok = false;
          }
        if (ok)
          {
            cc = cxx14::bitset<N>(str, pos, n);
            DIFF_CHECK(ss.to_string() == cc.to_string(), "string ctor");
          }
      }
  // to_ullong（C++14 std 与 cxx14 detail::uint64_t 载体）
  if (N <= 64)
    {
      DIFF_CHECK(static_cast<cxx14::detail::uint64_t>(s.to_ullong())
                   == c.to_ullong(),
                 "to_ullong");
    }
}

static void diff_bitset_stream()
{
  {
    std::istringstream a("10101010110011");
    std::bitset<8> s;
    a >> s;
    std::istringstream b("10101010110011");
    cxx14::bitset<8> c;
    b >> c;
    DIFF_CHECK(s.to_string() == c.to_string(), "stream in value");
    DIFF_CHECK(a.fail() == b.fail(), "stream in fail");
    DIFF_CHECK(a.eof() == b.eof(), "stream in eof");
  }
  {
    std::bitset<16> s(0xBEEFUL);
    cxx14::bitset<16> c(0xBEEFUL);
    std::ostringstream so, co;
    so << s;
    co << c;
    DIFF_CHECK(so.str() == co.str(), "stream out");
  }
  {
    // 自定义 0/1 字符输入
    std::istringstream a("xyxy");
    std::bitset<4> s;
    a >> s;
    std::istringstream b("xyxy");
    cxx14::bitset<4> c;
    b >> c;
    DIFF_CHECK(s.to_string() == c.to_string(), "stream in custom");
  }
  {
    // BUG-BITSET-002 回归：提取到部分位后遇到非 0/1 字符只终止提取、字符留在
    // 流中，**不置 failbit**（GCC 6.4/libstdc++/libc++/MSVC 一致）；随后对同一
    // 流的继续提取必须不受影响。
    std::istringstream a("1102");
    std::bitset<4> s;
    a >> s;
    std::istringstream b("1102");
    cxx14::bitset<4> c;
    b >> c;
    DIFF_CHECK(s.to_string() == c.to_string(), "stream in stop value");
    DIFF_CHECK(a.fail() == b.fail(), "stream in stop fail");
    DIFF_CHECK(a.eof() == b.eof(), "stream in stop eof");
    int x1 = -1, x2 = -1;
    a >> x1;
    b >> x2;
    DIFF_CHECK(a.fail() == b.fail(), "stream in stop chain fail");
    DIFF_CHECK(x1 == x2, "stream in stop chain value");
  }
}

static void diff_bitset_hash()
{
  std::bitset<8> s(0xABUL);
  cxx14::bitset<8> c(0xABUL);
  std::hash<std::bitset<8> > sh;
  cxx14::hash<cxx14::bitset<8> > ch;
  DIFF_CHECK(sh(s) == sh(s), "std hash stable");
  DIFF_CHECK(ch(c) == ch(c), "cxx14 hash stable");
  DIFF_CHECK((sh(s) == sh(std::bitset<8>(0xABUL))), "std hash same value");
  DIFF_CHECK((ch(c) == ch(cxx14::bitset<8>(0xABUL))), "cxx14 hash same value");
}

struct A { };
struct B { };
struct C : A { };

static void diff_typeindex()
{
  std::type_index s1(typeid(A)), s2(typeid(A)), s3(typeid(B));
  cxx14::type_index c1(typeid(A)), c2(typeid(A)), c3(typeid(B));

  DIFF_CHECK((s1 == s2) == (c1 == c2), "eq same");
  DIFF_CHECK((s1 != s3) == (c1 != c3), "ne diff");
  DIFF_CHECK((s1 < s3) == (c1 < c3), "lt order");
  DIFF_CHECK((s1 <= s2) == (c1 <= c2), "le");
  DIFF_CHECK((s1 > s3) == (c1 > c3), "gt");
  DIFF_CHECK((s1 >= s2) == (c1 >= c2), "ge");
  DIFF_CHECK(s1.hash_code() == s2.hash_code(),
             "std hash_code same");
  DIFF_CHECK(c1.hash_code() == c2.hash_code(),
             "cxx14 hash_code same");
  DIFF_CHECK((s1.hash_code() != s3.hash_code())
               == (c1.hash_code() != c3.hash_code()),
             "hash_code diff");
  DIFF_CHECK(std::strcmp(s1.name(), c1.name()) == 0, "name A");
  DIFF_CHECK(std::strcmp(s3.name(), c3.name()) == 0, "name B");

  std::hash<std::type_index> sh;
  cxx14::hash<cxx14::type_index> ch;
  DIFF_CHECK(sh(s1) == s1.hash_code(), "std hash<type_index>");
  DIFF_CHECK(ch(c1) == c1.hash_code(), "cxx14 hash<type_index>");
  DIFF_CHECK(sh(s1) == sh(s2), "std hash eq");
  DIFF_CHECK(ch(c1) == ch(c2), "cxx14 hash eq");
}


TEST(BitsetTypeindexDiff, bitset_ops)
{
  diff_bitset_ops<0>(0);
  diff_bitset_ops<1>(1);
  diff_bitset_ops<8>(0xABUL);
  diff_bitset_ops<63>(0x7FFFFFFFFFFFFFFFUL);
  diff_bitset_ops<64>(0xFFFFFFFFFFFFFFFFUL);
  diff_bitset_ops<65>(0xFFFFFFFFFFFFFFFFUL);
  diff_bitset_ops<100>(0xDEADBEEFUL);
  diff_bitset_ops<130>(0x123456789ABCDEFUL);
}

TEST(BitsetTypeindexDiff, bitset_stream)
{
  diff_bitset_stream();
}

TEST(BitsetTypeindexDiff, bitset_hash)
{
  diff_bitset_hash();
}

TEST(BitsetTypeindexDiff, typeindex)
{
  diff_typeindex();
}
