/* ===========================================================================
 * bitset 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸）
 *
 * 目的：把 docs/test-contract/bitset.md §1 的 55 条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」。行为正确性由 bitset_*_test.cpp /
 * oracle 差分保证；本文件抓行为测试与行覆盖率抓不到的一类缺陷：
 * 接口不存在 / 重载缺失 / 返回类型不符 / 参数或引用性不符 / 模板未实例化
 * （gcov 不度量未实例化模板；bitset 曾是逃逸重灾区）。
 *
 * 门禁：tools/conformance_guard.py 强制每条 A/B 行有
 * `// CONFORMANCE-ROW: bitset:<行号>` 标记且块内至少一个 CXX14_CONFORMANCE_*
 * 宏；探针文件禁止条件编译。宏全部 C++98 语法。
 * =========================================================================== */

#include <cxx14/bitset/bitset.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <sstream>
#include <string>

#include "api_probe/conformance.hpp"

namespace
{

// bitset 构造函数的 64 位值载体（公开签名类型，非 detail include）。
typedef ::cxx14::detail::uint64_t u64_t;

// 高低 32 位两半拼接：任何宿主 unsigned long 宽度都可精确表达（R12 教训）。
inline u64_t mk64(unsigned long hi, unsigned long lo)
{
  return (u64_t(hi) << 32) | u64_t(lo);
}

typedef ::cxx14::bitset<0> B0;
typedef ::cxx14::bitset<1> B1;
typedef ::cxx14::bitset<8> B8;
typedef ::cxx14::bitset<33> B33;
typedef ::cxx14::bitset<63> B63;
typedef ::cxx14::bitset<64> B64;
typedef ::cxx14::bitset<65> B65;
typedef ::cxx14::bitset<100> B100;
typedef ::cxx14::bitset<128> B128;

typedef B8::reference B8Ref;
typedef std::basic_string<char, std::char_traits<char>, std::allocator<char> > SChar;

} // namespace

// #1 bitset<N>（N=0/1/33/63/64/65/100/128 全实例化）
TEST(ApiConformanceBitset, ClassTemplateAllWidths)
{
  // CONFORMANCE-ROW: bitset:1
  CXX14_CONFORMANCE_TYPE(B0);
  CXX14_CONFORMANCE_TYPE(B1);
  CXX14_CONFORMANCE_TYPE(B33);
  CXX14_CONFORMANCE_TYPE(B63);
  CXX14_CONFORMANCE_TYPE(B64);
  CXX14_CONFORMANCE_TYPE(B65);
  CXX14_CONFORMANCE_TYPE(B100);
  CXX14_CONFORMANCE_TYPE(B128);
  EXPECT_EQ(std::size_t(0), B0().size());
  EXPECT_EQ(std::size_t(1), B1().size());
  EXPECT_EQ(std::size_t(33), B33().size());
  EXPECT_EQ(std::size_t(63), B63().size());
  EXPECT_EQ(std::size_t(64), B64().size());
  EXPECT_EQ(std::size_t(65), B65().size());
  EXPECT_EQ(std::size_t(100), B100().size());
  EXPECT_EQ(std::size_t(128), B128().size());
}

// #2 默认构造
TEST(ApiConformanceBitset, DefaultCtor)
{
  // CONFORMANCE-ROW: bitset:2
  CXX14_CONFORMANCE_TYPE(B8); // 默认构造：下一行真实声明锁定
  CXX14_CONFORMANCE_TYPE(B0);
  B8 b;
  EXPECT_EQ(std::size_t(0), b.count());
  EXPECT_TRUE(b.none());
  EXPECT_FALSE(b.any());
}

// #3 uint64 值构造（B 类：C++98 无 unsigned long long 词法 → detail::uint64_t）
TEST(ApiConformanceBitset, Uint64Ctor)
{
  // CONFORMANCE-ROW: bitset:3
  CXX14_CONFORMANCE_CTOR(B64, (mk64(0x12345678UL, 0x9ABCDEF0UL)));
  CXX14_CONFORMANCE_CTOR(B65, (mk64(0x80000000UL, 0)));
  B64 b(mk64(0x80000000UL, 0x9ABCDEF0UL));
  EXPECT_TRUE(b.test(63));
  EXPECT_TRUE(b.test(4));
  B65 hi(mk64(0x80000000UL, 0));
  EXPECT_TRUE(hi.test(63));
  EXPECT_FALSE(hi.test(64));
}

// #4 explicit bitset(const string&, pos=0)
TEST(ApiConformanceBitset, FromStringPos)
{
  // CONFORMANCE-ROW: bitset:4
  CXX14_CONFORMANCE_CTOR(B8, (std::string("10101010")));
  CXX14_CONFORMANCE_CTOR(B8, (std::string("10101010"), std::size_t(2)));
  B8 b(std::string("10101010"));
  EXPECT_EQ(std::size_t(4), b.count());
  B8 c(std::string("101"), std::size_t(1));
  EXPECT_EQ(1u, (unsigned)c.to_ulong());
}

// #5 bitset(const string&, pos, n)
TEST(ApiConformanceBitset, FromStringPosN)
{
  // CONFORMANCE-ROW: bitset:5
  CXX14_CONFORMANCE_CTOR(B8, (std::string("1010"), std::size_t(1), std::size_t(2)));
  CXX14_CONFORMANCE_CTOR(B8, (std::string("1010"), std::size_t(1), std::size_t(0)));
  B8 b(std::string("1010"), std::size_t(1), std::size_t(2));
  EXPECT_EQ(1u, (unsigned)b.to_ulong());
  B8 z(std::string("1010"), std::size_t(1), std::size_t(0));
  EXPECT_TRUE(z.none());
}

// #6 bitset(const string&, pos, n, zero, one)
TEST(ApiConformanceBitset, FromStringCustomChars)
{
  // CONFORMANCE-ROW: bitset:6
  CXX14_CONFORMANCE_CTOR(B8, (std::string("xyxy"), std::size_t(0),
                              std::size_t(4), 'x', 'y'));
  B8 b(std::string("xyxy"), std::size_t(0), std::size_t(4), 'x', 'y');
  EXPECT_EQ(5u, (unsigned)b.to_ulong());
}

// #7 explicit bitset(const CharT* str, n=npos, zero='0', one='1')
TEST(ApiConformanceBitset, FromCharPtr)
{
  // CONFORMANCE-ROW: bitset:7
  CXX14_CONFORMANCE_CTOR(B8, ((const char*)"101"));
  CXX14_CONFORMANCE_CTOR(B8, ((const char*)"101", std::size_t(2)));
  CXX14_CONFORMANCE_CTOR(B8, ((const wchar_t*)L"11"));
  B8 b((const char*)"101");
  EXPECT_EQ(5u, (unsigned)b.to_ulong());
  B8 n((const char*)"101", std::size_t(2));
  EXPECT_EQ(2u, (unsigned)n.to_ulong());
  B8 w((const wchar_t*)L"11");
  EXPECT_EQ(3u, (unsigned)w.to_ulong());
  const char* nullp = 0;
  EXPECT_THROW(B8 bad(nullp), std::logic_error);
}

// #8 size()
TEST(ApiConformanceBitset, Size)
{
  // CONFORMANCE-ROW: bitset:8
  CXX14_CONFORMANCE_MEMBER(B8, std::size_t, size, () const);
  B8 b;
  EXPECT_EQ(std::size_t(8), b.size());
}

// #9 count()
TEST(ApiConformanceBitset, Count)
{
  // CONFORMANCE-ROW: bitset:9
  CXX14_CONFORMANCE_MEMBER(B8, std::size_t, count, () const);
  B8 b(std::string("101"));
  EXPECT_EQ(std::size_t(2), b.count());
}

// #10 all()
TEST(ApiConformanceBitset, All)
{
  // CONFORMANCE-ROW: bitset:10
  CXX14_CONFORMANCE_MEMBER(B8, bool, all, () const);
  CXX14_CONFORMANCE_MEMBER(B0, bool, all, () const);
  B8 b;
  b.set();
  EXPECT_TRUE(b.all());
  EXPECT_TRUE(B0().all()); // N=0 vacuous true（DR 693）
}

// #11 any()
TEST(ApiConformanceBitset, Any)
{
  // CONFORMANCE-ROW: bitset:11
  CXX14_CONFORMANCE_MEMBER(B8, bool, any, () const);
  B8 b;
  EXPECT_FALSE(b.any());
  b.set(3);
  EXPECT_TRUE(b.any());
}

// #12 none()
TEST(ApiConformanceBitset, None)
{
  // CONFORMANCE-ROW: bitset:12
  CXX14_CONFORMANCE_MEMBER(B8, bool, none, () const);
  B8 b;
  EXPECT_TRUE(b.none());
  b.set(0);
  EXPECT_FALSE(b.none());
}

// #13 test(pos)
TEST(ApiConformanceBitset, Test)
{
  // CONFORMANCE-ROW: bitset:13
  CXX14_CONFORMANCE_MEMBER(B8, bool, test, (std::size_t) const);
  B8 b(std::string("1001"));
  EXPECT_TRUE(b.test(0));
  EXPECT_TRUE(b.test(3));
  EXPECT_FALSE(b.test(1));
  EXPECT_THROW(b.test(8), std::out_of_range);
}

// #14 reference operator[](pos)（非 const）
TEST(ApiConformanceBitset, OperatorIndex)
{
  // CONFORMANCE-ROW: bitset:14
  CXX14_CONFORMANCE_MEMBER(B8, B8Ref, operator[], (std::size_t));
  B8 b;
  B8Ref r = b[2];
  r = true;
  EXPECT_TRUE(b.test(2));
}

// #15 bool operator[](pos) const
TEST(ApiConformanceBitset, OperatorIndexConst)
{
  // CONFORMANCE-ROW: bitset:15
  CXX14_CONFORMANCE_MEMBER(B8, bool, operator[], (std::size_t) const);
  const B8 b(std::string("00000001"));
  EXPECT_TRUE(b[0]);
  EXPECT_FALSE(b[1]);
}

// #16 reference::operator=(bool)
TEST(ApiConformanceBitset, ReferenceAssignBool)
{
  // CONFORMANCE-ROW: bitset:16
  CXX14_CONFORMANCE_MEMBER(B8Ref, B8Ref&, operator=, (bool));
  B8 b;
  B8Ref r = b[0];
  B8Ref& rr = (r = true);
  EXPECT_EQ(&rr, &r);
  EXPECT_TRUE(b.test(0));
}

// #17 reference::operator=(const reference&)
TEST(ApiConformanceBitset, ReferenceAssignReference)
{
  // CONFORMANCE-ROW: bitset:17
  CXX14_CONFORMANCE_MEMBER(B8Ref, B8Ref&, operator=, (const B8Ref&));
  B8 b;
  b.set(1);
  B8Ref dst = b[3];
  B8Ref src = b[1];
  dst = src;
  EXPECT_TRUE(b.test(3));
}

// #18 bool reference::operator~() const
TEST(ApiConformanceBitset, ReferenceComplement)
{
  // CONFORMANCE-ROW: bitset:18
  CXX14_CONFORMANCE_MEMBER(B8Ref, bool, operator~, () const);
  B8 b;
  EXPECT_TRUE((bool)~b[0]);
  b.set(0);
  EXPECT_FALSE((bool)~b[0]);
}

// #19 reference::operator bool() const
TEST(ApiConformanceBitset, ReferenceBool)
{
  // CONFORMANCE-ROW: bitset:19
  CXX14_CONFORMANCE_MEMBER(B8Ref, bool, operator bool, () const);
  B8 b(std::string("00000001"));
  B8Ref r0 = b[0];
  B8Ref r1 = b[1];
  EXPECT_TRUE((bool)r0);
  EXPECT_FALSE((bool)r1);
}

// #20 reference& reference::flip()
TEST(ApiConformanceBitset, ReferenceFlip)
{
  // CONFORMANCE-ROW: bitset:20
  CXX14_CONFORMANCE_MEMBER(B8Ref, B8Ref&, flip, ());
  B8 b;
  B8Ref r = b[0];
  B8Ref& rr = r.flip();
  EXPECT_EQ(&rr, &r);
  EXPECT_TRUE(b.test(0));
}

// #21 set()
TEST(ApiConformanceBitset, Set)
{
  // CONFORMANCE-ROW: bitset:21
  CXX14_CONFORMANCE_MEMBER(B8, B8&, set, ());
  B8 b;
  B8& rr = b.set();
  EXPECT_EQ(&rr, &b);
  EXPECT_EQ(std::size_t(8), b.count());
}

// #22 set(pos, val=true)
TEST(ApiConformanceBitset, SetPosVal)
{
  // CONFORMANCE-ROW: bitset:22
  CXX14_CONFORMANCE_MEMBER(B8, B8&, set, (std::size_t, bool));
  B8 b;
  b.set(1, false);
  EXPECT_FALSE(b.test(1));
  b.set(1);
  EXPECT_TRUE(b.test(1));
  EXPECT_THROW(b.set(8), std::out_of_range);
}

// #23 reset()
TEST(ApiConformanceBitset, Reset)
{
  // CONFORMANCE-ROW: bitset:23
  CXX14_CONFORMANCE_MEMBER(B8, B8&, reset, ());
  B8 b;
  b.set();
  b.reset();
  EXPECT_TRUE(b.none());
}

// #24 reset(pos)
TEST(ApiConformanceBitset, ResetPos)
{
  // CONFORMANCE-ROW: bitset:24
  CXX14_CONFORMANCE_MEMBER(B8, B8&, reset, (std::size_t));
  B8 b(std::string("1"));
  b.reset(0);
  EXPECT_FALSE(b.test(0));
  EXPECT_THROW(b.reset(8), std::out_of_range);
}

// #25 flip()
TEST(ApiConformanceBitset, Flip)
{
  // CONFORMANCE-ROW: bitset:25
  CXX14_CONFORMANCE_MEMBER(B8, B8&, flip, ());
  B8 b(std::string("101"));
  b.flip();
  EXPECT_EQ(std::size_t(6), b.count());
}

// #26 flip(pos)
TEST(ApiConformanceBitset, FlipPos)
{
  // CONFORMANCE-ROW: bitset:26
  CXX14_CONFORMANCE_MEMBER(B8, B8&, flip, (std::size_t));
  B8 b;
  b.flip(0);
  EXPECT_TRUE(b.test(0));
  EXPECT_THROW(b.flip(8), std::out_of_range);
}

// #27 bitset operator~() const
TEST(ApiConformanceBitset, OperatorComplement)
{
  // CONFORMANCE-ROW: bitset:27
  CXX14_CONFORMANCE_MEMBER(B8, B8, operator~, () const);
  B8 b(std::string("101"));
  B8 c = ~b;
  EXPECT_EQ(std::size_t(6), c.count());
}

// #28 unsigned long to_ulong() const
TEST(ApiConformanceBitset, ToUlong)
{
  // CONFORMANCE-ROW: bitset:28
  CXX14_CONFORMANCE_MEMBER(B8, unsigned long, to_ulong, () const);
  B8 b(std::string("101"));
  EXPECT_EQ(5UL, b.to_ulong());
}

// #29 detail::uint64_t to_ullong() const（B 类）
TEST(ApiConformanceBitset, ToUllong)
{
  // CONFORMANCE-ROW: bitset:29
  CXX14_CONFORMANCE_MEMBER(B64, u64_t, to_ullong, () const);
  B64 b(mk64(0xDEADBEEFUL, 0xCAFEBABEUL));
  EXPECT_EQ(mk64(0xDEADBEEFUL, 0xCAFEBABEUL), b.to_ullong());
}

// #30 to_string<CharT,Traits,Alloc>()
TEST(ApiConformanceBitset, ToStringAll3)
{
  // CONFORMANCE-ROW: bitset:30
  typedef SChar (B8::*cxx14_probe_to_string_t)() const;
  cxx14_probe_to_string_t f = static_cast<cxx14_probe_to_string_t>(
      &B8::to_string<char, std::char_traits<char>, std::allocator<char> >);
  (void)f;
  CXX14_CONFORMANCE_TYPE(SChar);
  B8 b(std::string("101"));
  SChar s = b.to_string<char, std::char_traits<char>, std::allocator<char> >();
  EXPECT_EQ(SChar("00000101"), s);
}

// #31 to_string<CharT,Traits,Alloc>(zero, one='1')
TEST(ApiConformanceBitset, ToStringCustom3)
{
  // CONFORMANCE-ROW: bitset:31
  typedef SChar (B8::*cxx14_probe_to_string_t)(char, char) const;
  cxx14_probe_to_string_t f = static_cast<cxx14_probe_to_string_t>(
      &B8::to_string<char, std::char_traits<char>, std::allocator<char> >);
  (void)f;
  CXX14_CONFORMANCE_TYPE(SChar);
  B8 b(std::string("101"));
  SChar s = b.to_string<char, std::char_traits<char>, std::allocator<char> >('x', 'y');
  EXPECT_EQ(SChar("xxxxxyxy"), s);
  SChar s1 = b.to_string<char, std::char_traits<char>, std::allocator<char> >('x');
  EXPECT_EQ(SChar("xxxxx1x1"), s1);
}

// #32 to_string<CharT,Traits>()（默认 allocator）
TEST(ApiConformanceBitset, ToStringAll2)
{
  // CONFORMANCE-ROW: bitset:32
  typedef SChar (B8::*cxx14_probe_to_string_t)() const;
  cxx14_probe_to_string_t f = static_cast<cxx14_probe_to_string_t>(
      &B8::to_string<char, std::char_traits<char> >);
  (void)f;
  CXX14_CONFORMANCE_TYPE(SChar);
  B8 b(std::string("101"));
  SChar s = b.to_string<char, std::char_traits<char> >();
  EXPECT_EQ(SChar("00000101"), s);
}

// #33 to_string<CharT,Traits>(zero, one='1')
TEST(ApiConformanceBitset, ToStringCustom2)
{
  // CONFORMANCE-ROW: bitset:33
  typedef SChar (B8::*cxx14_probe_to_string_t)(char, char) const;
  cxx14_probe_to_string_t f = static_cast<cxx14_probe_to_string_t>(
      &B8::to_string<char, std::char_traits<char> >);
  (void)f;
  CXX14_CONFORMANCE_TYPE(SChar);
  B8 b(std::string("101"));
  SChar s = b.to_string<char, std::char_traits<char> >('x', 'y');
  EXPECT_EQ(SChar("xxxxxyxy"), s);
}

// #34 to_string<CharT>()（默认 traits/allocator）
TEST(ApiConformanceBitset, ToStringAll1)
{
  // CONFORMANCE-ROW: bitset:34
  typedef SChar (B8::*cxx14_probe_to_string_t)() const;
  cxx14_probe_to_string_t f = static_cast<cxx14_probe_to_string_t>(
      &B8::to_string<char>);
  (void)f;
  CXX14_CONFORMANCE_TYPE(SChar);
  B8 b(std::string("101"));
  SChar s = b.to_string<char>();
  EXPECT_EQ(SChar("00000101"), s);
}

// #35 to_string<CharT>(zero, one='1')
TEST(ApiConformanceBitset, ToStringCustom1)
{
  // CONFORMANCE-ROW: bitset:35
  typedef SChar (B8::*cxx14_probe_to_string_t)(char, char) const;
  cxx14_probe_to_string_t f = static_cast<cxx14_probe_to_string_t>(
      &B8::to_string<char>);
  (void)f;
  CXX14_CONFORMANCE_TYPE(SChar);
  B8 b(std::string("101"));
  SChar s = b.to_string<char>('x', 'y');
  EXPECT_EQ(SChar("xxxxxyxy"), s);
}

// #36 to_string()（char 非模板）
TEST(ApiConformanceBitset, ToStringNonTemplate)
{
  // CONFORMANCE-ROW: bitset:36
  typedef SChar (B8::*cxx14_probe_to_string_t)() const;
  cxx14_probe_to_string_t f = static_cast<cxx14_probe_to_string_t>(&B8::to_string);
  (void)f;
  CXX14_CONFORMANCE_TYPE(SChar);
  B8 b(std::string("101"));
  EXPECT_EQ(SChar("00000101"), b.to_string());
  EXPECT_EQ(std::size_t(0), B0().to_string().size());
}

// #37 to_string(char zero, char one='1')
TEST(ApiConformanceBitset, ToStringNonTemplateCustom)
{
  // CONFORMANCE-ROW: bitset:37
  typedef SChar (B8::*cxx14_probe_to_string_t)(char, char) const;
  cxx14_probe_to_string_t f = static_cast<cxx14_probe_to_string_t>(&B8::to_string);
  (void)f;
  CXX14_CONFORMANCE_TYPE(SChar);
  B8 b(std::string("101"));
  EXPECT_EQ(SChar("xxxxxyxy"), b.to_string('x', 'y'));
  EXPECT_EQ(SChar("xxxxx1x1"), b.to_string('x'));
}

// #38 operator&=
TEST(ApiConformanceBitset, OperatorAndAssign)
{
  // CONFORMANCE-ROW: bitset:38
  CXX14_CONFORMANCE_MEMBER(B8, B8&, operator&=, (const B8&));
  B8 a(std::string("1010"));
  B8 b(std::string("1100"));
  B8& rr = (a &= b);
  EXPECT_EQ(&rr, &a);
  EXPECT_EQ(std::size_t(1), a.count());
}

// #39 operator|=
TEST(ApiConformanceBitset, OperatorOrAssign)
{
  // CONFORMANCE-ROW: bitset:39
  CXX14_CONFORMANCE_MEMBER(B8, B8&, operator|=, (const B8&));
  B8 a(std::string("1010"));
  B8 b(std::string("1100"));
  a |= b;
  EXPECT_EQ(std::size_t(3), a.count());
}

// #40 operator^=
TEST(ApiConformanceBitset, OperatorXorAssign)
{
  // CONFORMANCE-ROW: bitset:40
  CXX14_CONFORMANCE_MEMBER(B8, B8&, operator^=, (const B8&));
  B8 a(std::string("1010"));
  B8 b(std::string("1100"));
  a ^= b;
  EXPECT_EQ(std::size_t(2), a.count());
}

// #41 operator<<=
TEST(ApiConformanceBitset, OperatorLeftShiftAssign)
{
  // CONFORMANCE-ROW: bitset:41
  CXX14_CONFORMANCE_MEMBER(B8, B8&, operator<<=, (std::size_t));
  B8 a(std::string("1"));
  a <<= 2;
  EXPECT_TRUE(a.test(2));
  B8 z(std::string("111"));
  z <<= 100;
  EXPECT_TRUE(z.none()); // pos >= N 全清（非 UB）
}

// #42 operator>>=
TEST(ApiConformanceBitset, OperatorRightShiftAssign)
{
  // CONFORMANCE-ROW: bitset:42
  CXX14_CONFORMANCE_MEMBER(B8, B8&, operator>>=, (std::size_t));
  B8 a(std::string("100"));
  a >>= 2;
  EXPECT_TRUE(a.test(0));
  B8 z(std::string("111"));
  z >>= 100;
  EXPECT_TRUE(z.none());
}

// #43 operator==
TEST(ApiConformanceBitset, OperatorEqual)
{
  // CONFORMANCE-ROW: bitset:43
  CXX14_CONFORMANCE_MEMBER(B8, bool, operator==, (const B8&) const);
  EXPECT_TRUE(B8(std::string("101")) == B8(std::string("101")));
  EXPECT_FALSE(B8(std::string("101")) == B8(std::string("110")));
}

// #44 operator!=
TEST(ApiConformanceBitset, OperatorNotEqual)
{
  // CONFORMANCE-ROW: bitset:44
  CXX14_CONFORMANCE_MEMBER(B8, bool, operator!=, (const B8&) const);
  EXPECT_TRUE(B8(std::string("101")) != B8(std::string("110")));
  EXPECT_FALSE(B8(std::string("101")) != B8(std::string("101")));
}

// #45 自由 operator&
TEST(ApiConformanceBitset, FreeAnd)
{
  // CONFORMANCE-ROW: bitset:45
  CXX14_CONFORMANCE_FUNC_T(B8, cxx14::operator&, <8>, (const B8&, const B8&));
  B8 r = B8(std::string("1010")) & B8(std::string("1100"));
  EXPECT_EQ(std::size_t(1), r.count());
}

// #46 自由 operator|
TEST(ApiConformanceBitset, FreeOr)
{
  // CONFORMANCE-ROW: bitset:46
  CXX14_CONFORMANCE_FUNC_T(B8, cxx14::operator|, <8>, (const B8&, const B8&));
  B8 r = B8(std::string("1010")) | B8(std::string("1100"));
  EXPECT_EQ(std::size_t(3), r.count());
}

// #47 自由 operator^
TEST(ApiConformanceBitset, FreeXor)
{
  // CONFORMANCE-ROW: bitset:47
  CXX14_CONFORMANCE_FUNC_T(B8, cxx14::operator^, <8>, (const B8&, const B8&));
  B8 r = B8(std::string("1010")) ^ B8(std::string("1100"));
  EXPECT_EQ(std::size_t(2), r.count());
}

// #48 自由 operator<<
TEST(ApiConformanceBitset, FreeLeftShift)
{
  // CONFORMANCE-ROW: bitset:48
  // 契约更正（v8.3 探针发现）：移位只有成员形态，std::bitset 无自由
  // operator<<(bitset, size_t)（[bitset.operators] 仅 &/|/^ 与流 I/O）。
  CXX14_CONFORMANCE_MEMBER(B8, B8, operator<<, (std::size_t) const);
  B8 a(std::string("1"));
  B8 r = a << 2;
  EXPECT_TRUE(r.test(2));
  EXPECT_TRUE(a.test(0)); // 不改原对象
}

// #49 自由 operator>>
TEST(ApiConformanceBitset, FreeRightShift)
{
  // CONFORMANCE-ROW: bitset:49
  CXX14_CONFORMANCE_MEMBER(B8, B8, operator>>, (std::size_t) const);
  B8 a(std::string("100"));
  B8 r = a >> 2;
  EXPECT_TRUE(r.test(0));
}

// #50 operator>>(istream&, bitset&)：非 0/1 字符不置 failbit（BUG-BITSET-002）
TEST(ApiConformanceBitset, StreamInput)
{
  // CONFORMANCE-ROW: bitset:50
  typedef std::istream& (*cxx14_probe_in_t)(std::istream&, B8&);
  cxx14_probe_in_t f = static_cast<cxx14_probe_in_t>(
      &cxx14::operator>><char, std::char_traits<char>, 8>);
  (void)f;
  CXX14_CONFORMANCE_TYPE(std::istream);
  std::istringstream in("110");
  B8 b;
  in >> b;
  EXPECT_EQ(6u, (unsigned)b.to_ulong());
  EXPECT_FALSE(in.fail());
  std::istringstream bad("1102");
  B8 b2;
  bad >> b2;
  EXPECT_FALSE(bad.fail());
  EXPECT_EQ(6u, (unsigned)b2.to_ulong());
}

// #51 operator<<(ostream&, const bitset&)
TEST(ApiConformanceBitset, StreamOutput)
{
  // CONFORMANCE-ROW: bitset:51
  typedef std::ostream& (*cxx14_probe_out_t)(std::ostream&, const B8&);
  cxx14_probe_out_t f = static_cast<cxx14_probe_out_t>(
      &cxx14::operator<<<char, std::char_traits<char>, 8>);
  (void)f;
  CXX14_CONFORMANCE_TYPE(std::ostream);
  std::ostringstream out;
  out << B8(std::string("101"));
  EXPECT_EQ("00000101", out.str());
}

// #52 hash<bitset<N>>（B 类：只锁「相等对象 hash 相同」+ hash<0> 恒 0）
TEST(ApiConformanceBitset, Hash)
{
  // CONFORMANCE-ROW: bitset:52
  typedef cxx14::hash<B8> B8Hash;
  typedef cxx14::hash<B0> B0Hash;
  CXX14_CONFORMANCE_TYPE(B8Hash);
  CXX14_CONFORMANCE_MEMBER(B8Hash, std::size_t, operator(), (const B8&) const);
  B8 a(std::string("101"));
  B8 b(std::string("101"));
  B8Hash h;
  EXPECT_EQ(h(a), h(b));
  B0Hash h0;
  EXPECT_EQ(std::size_t(0), h0(B0()));
}

// #53 _Find_first()（B 类：SGI 扩展）
TEST(ApiConformanceBitset, FindFirst)
{
  // CONFORMANCE-ROW: bitset:53
  CXX14_CONFORMANCE_MEMBER(B8, std::size_t, _Find_first, () const);
  B8 b;
  EXPECT_EQ(std::size_t(8), b._Find_first());
  b.set(3);
  EXPECT_EQ(std::size_t(3), b._Find_first());
  EXPECT_EQ(std::size_t(0), B0()._Find_first());
}

// #54 _Find_next(pos)（B 类：SGI 扩展）
TEST(ApiConformanceBitset, FindNext)
{
  // CONFORMANCE-ROW: bitset:54
  CXX14_CONFORMANCE_MEMBER(B8, std::size_t, _Find_next, (std::size_t) const);
  B8 b;
  b.set(2);
  b.set(5);
  EXPECT_EQ(std::size_t(2), b._Find_first());
  EXPECT_EQ(std::size_t(5), b._Find_next(2));
  EXPECT_EQ(std::size_t(8), b._Find_next(5));
  EXPECT_EQ(std::size_t(8), b._Find_next(8));
}

// #55 头内宏卫生（A 类）：宏 #undef 条件面由 bitset_hash_macro_test 的 #ifdef
// 探针承担；本块锁公开面可用与类型等价。
TEST(ApiConformanceBitset, MacroHygiene)
{
  // CONFORMANCE-ROW: bitset:55
  CXX14_CONFORMANCE_TYPE(B8);
  CXX14_CONFORMANCE_SAME(B8, cxx14::bitset<8>);
  B8 b(std::string("101"));
  EXPECT_EQ(std::size_t(2), b.count());
}
