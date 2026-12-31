// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstdint.hpp>

#include <gtest/gtest.h>

#include <bitset>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace cxx14 {

extern template class bitset<65>;
extern template struct hash< bitset<65> >;
extern template struct _Base_bitset<2>;
extern template struct _Sanitize_val<8>;
extern template struct _Sanitize_val<64>;
extern template std::wstring
bitset<65>::to_string<wchar_t, std::char_traits<wchar_t>,
                      std::allocator<wchar_t> >() const;

}

namespace bitset_tmt_test {

cxx14::bitset<65> tu2_make_bitset65();
std::wstring tu2_wstring65();
cxx14::uint64_t tu2_sanitize8(cxx14::uint64_t __v);
cxx14::uint64_t tu2_sanitize64(cxx14::uint64_t __v);
unsigned long tu2_base2_getword(const cxx14::_Base_bitset<2>& __b,
                                std::size_t __i);
unsigned long tu2_base2_hiword(const cxx14::_Base_bitset<2>& __b);
std::size_t tu2_hash65(const cxx14::bitset<65>& __b);

template <class C, class S>
void std_type_trait_parity()
{
}

template <std::size_t N>
void std_observable_parity()
{
  typedef cxx14::bitset<N> C;
  typedef std::bitset<N> S;

  std_type_trait_parity<C, S>();
C c0;
  S s0;
  EXPECT_EQ(c0.size(), s0.size());
  EXPECT_EQ(c0.count(), s0.count());
  EXPECT_EQ(c0.none(), s0.none());
  EXPECT_EQ(c0.any(), s0.any());
  EXPECT_EQ(c0.all(), s0.all());
  EXPECT_EQ(c0.to_string(), s0.to_string());
  EXPECT_EQ(c0.to_ulong(), s0.to_ulong());
  EXPECT_EQ(static_cast<cxx14::uint64_t>(c0.to_ullong()),
            static_cast<cxx14::uint64_t>(s0.to_ullong()));

  C c1(static_cast<cxx14::uint64_t>(0x0123456789ABCDEFULL));
  S s1(static_cast<unsigned long long>(0x0123456789ABCDEFULL));
  EXPECT_EQ(c1.size(), s1.size());
  EXPECT_EQ(c1.count(), s1.count());
  EXPECT_EQ(c1.to_string(), s1.to_string());
  EXPECT_EQ(c1.to_string('x', 'y'), s1.to_string('x', 'y'));
  EXPECT_EQ(c1.template to_string<wchar_t>(),
            s1.template to_string<wchar_t>());
  if (N <= sizeof(unsigned long) * 8) {
    EXPECT_EQ(c1.to_ulong(), s1.to_ulong());
  }
  EXPECT_EQ(static_cast<cxx14::uint64_t>(c1.to_ullong()),
            static_cast<cxx14::uint64_t>(s1.to_ullong()));

  C c2(static_cast<cxx14::uint64_t>(0xF0F0F0F0F0F0F0F0ULL));
  S s2(static_cast<unsigned long long>(0xF0F0F0F0F0F0F0F0ULL));
  c2.set();  s2.set();
  c2.reset(); s2.reset();
  c2.flip();  s2.flip();
  EXPECT_EQ(c2.to_string(), s2.to_string());
  EXPECT_EQ((c1 & c2).to_string(), (s1 & s2).to_string());
  EXPECT_EQ((c1 | c2).to_string(), (s1 | s2).to_string());
  EXPECT_EQ((c1 ^ c2).to_string(), (s1 ^ s2).to_string());
  EXPECT_EQ((~c1).to_string(), (~s1).to_string());
  EXPECT_EQ((c1 << 3).to_string(), (s1 << 3).to_string());
  EXPECT_EQ((c1 >> 3).to_string(), (s1 >> 3).to_string());
  EXPECT_EQ((c1 == c2), (s1 == s2));
  EXPECT_EQ((c1 != c2), (s1 != s2));
  EXPECT_EQ((c1 & c2).count(), (s1 & s2).count());

  if (N > 0)
    {
      C *pc = &c1;
      S *ps = &s1;
      EXPECT_EQ(pc->test(0), ps->test(0));
      EXPECT_EQ((*pc)[0], (*ps)[0]);
      EXPECT_EQ(pc->test(N - 1), ps->test(N - 1));
      EXPECT_EQ((*pc)[N - 1], (*ps)[N - 1]);

      (*pc)[0] = true;
      (*ps)[0] = true;
      EXPECT_TRUE(pc->test(0) && ps->test(0));

      pc->set(N - 1);
      ps->set(N - 1);
      EXPECT_EQ(pc->to_string(), ps->to_string());
      pc->reset(N - 1);
      ps->reset(N - 1);
      EXPECT_EQ(pc->to_string(), ps->to_string());
      pc->flip(0);
      ps->flip(0);
      EXPECT_EQ(pc->to_string(), ps->to_string());
    }
}

template <class T>
void member_types_and_signatures()
{
  typedef typename T::reference Ref;
  (void)sizeof(Ref);
}

}

TEST(BitsetTypeMemberTemplate, MemberTypesCvQualificationAndSignatures)
{
  using namespace bitset_tmt_test;
  typedef cxx14::bitset<8> B;
  typedef cxx14::bitset<8>::reference Ref;
  typedef cxx14::hash< cxx14::bitset<8> > H8;

  (void)member_types_and_signatures<B>();

B b;
  const B& cb = b;
  EXPECT_EQ(b.size(), std::size_t(8));
  EXPECT_EQ(cb.size(), std::size_t(8));
  EXPECT_EQ(b.count(), std::size_t(0));
  EXPECT_TRUE(cb.none());
  EXPECT_FALSE(cb[0]);
  b[0] = true;
  EXPECT_TRUE(cb[0]);
  EXPECT_TRUE(cb.test(0));
  EXPECT_EQ(b.to_ulong(), 1UL);
  EXPECT_EQ(b.to_ullong(), cxx14::uint64_t(1));
  EXPECT_EQ(b._Find_first(), std::size_t(0));
  EXPECT_EQ(cb._Find_next(0), std::size_t(8));
  EXPECT_EQ(b._Unchecked_test(0), true);
  EXPECT_EQ(b.to_string(), std::string("00000001"));
  EXPECT_EQ(b.to_string<wchar_t>(), std::wstring(L"00000001"));
  EXPECT_EQ(b.to_string<char>('x', 'y'), std::string("xxxxxxxy"));
  EXPECT_EQ(b.to_string<wchar_t>(L'x', L'y'), std::wstring(L"xxxxxxxy"));

  typedef cxx14::_Base_bitset<2> Base2;
}

TEST(BitsetTypeMemberTemplate, PartialSpecializationsAndDefaultsResolve)
{
  using namespace bitset_tmt_test;
EXPECT_EQ(bitset_tmt_test::tu2_sanitize8(0x1FFULL), 0xFFULL);
  EXPECT_EQ(bitset_tmt_test::tu2_sanitize64(0xFFFFFFFFFFFFFFFFULL),
            0xFFFFFFFFFFFFFFFFULL);

  unsigned long w = 0x1FFUL;
  cxx14::_Sanitize<8>::_S_do_sanitize(w);
  EXPECT_EQ(w, 0xFFUL);
  unsigned long w0 = 0x12345678UL;
  cxx14::_Sanitize<0>::_S_do_sanitize(w0);
  EXPECT_EQ(w0, 0x12345678UL);

  cxx14::_Base_bitset<2> base2;
  base2._M_w[0] = 0x11111111UL;
  base2._M_w[1] = 0x22222222UL;
  const std::size_t __wbits = sizeof(unsigned long) * 8;
  EXPECT_EQ(base2._M_getword(0), 0x11111111UL);
  EXPECT_EQ(base2._M_getword(__wbits), 0x22222222UL);
  EXPECT_EQ(base2._M_hiword(), 0x22222222UL);
  EXPECT_EQ(base2._M_getdata()[0], 0x11111111UL);
  EXPECT_EQ(base2._M_getdata()[1], 0x22222222UL);
  const cxx14::_Base_bitset<2>& cbase2 = base2;
  EXPECT_EQ(cbase2._M_getword(0), 0x11111111UL);
  EXPECT_EQ(cbase2._M_getword(__wbits), 0x22222222UL);
  EXPECT_EQ(cbase2._M_hiword(), 0x22222222UL);

  EXPECT_EQ(bitset_tmt_test::tu2_base2_getword(base2, __wbits),
            0x22222222UL);
  EXPECT_EQ(bitset_tmt_test::tu2_base2_hiword(base2), 0x22222222UL);

  cxx14::_Base_bitset<0> base0;
  EXPECT_EQ(base0._M_hiword(), 0UL);
  const cxx14::_Base_bitset<0>& cbase0 = base0;
  EXPECT_EQ(cbase0._M_getword(0), 0UL);
  EXPECT_THROW(base0._M_getword(0), std::out_of_range);

  cxx14::bitset<65> b65;
  EXPECT_EQ(b65.size(), std::size_t(65));
  EXPECT_EQ(b65.count(), std::size_t(0));
  EXPECT_TRUE(b65.none());
  cxx14::bitset<65> b65v(static_cast<cxx14::uint64_t>(0xFFFFFFFFFFFFFFFFULL));
  EXPECT_EQ(b65v.count(), std::size_t(64));
  EXPECT_FALSE(b65v.test(64));
  EXPECT_EQ(b65v.to_string(),
            std::string("0") + std::string(64, '1'));

  cxx14::bitset<100> b100v(
    static_cast<cxx14::uint64_t>(0xFFFFFFFFFFFFFFFFULL));
  EXPECT_EQ(b100v.count(), std::size_t(64));
  EXPECT_FALSE(b100v.test(64));
  EXPECT_FALSE(b100v.test(99));
  std::string s100(100, '0');
  for (std::size_t i = 0; i < 64; ++i)
    s100[99 - i] = '1';
  EXPECT_EQ(b100v.to_string(), s100);
}

TEST(BitsetTypeMemberTemplate, ExplicitInstantiationLinksAcrossTus)
{
  using namespace bitset_tmt_test;
  typedef cxx14::bitset<65> B65;

  B65 b = bitset_tmt_test::tu2_make_bitset65();
  EXPECT_EQ(b.size(), std::size_t(65));
  EXPECT_EQ(b.count(), std::size_t(2));
  EXPECT_TRUE(b.test(0));
  EXPECT_TRUE(b.test(64));

  std::size_t (B65::*pcount)() const = &B65::count;
  EXPECT_EQ((b.*pcount)(), std::size_t(2));
  B65& (B65::*pset)(std::size_t, bool) =
    static_cast<B65& (B65::*)(std::size_t, bool)>(&B65::set);
  (b.*pset)(1, true);
  EXPECT_TRUE(b.test(1));
  EXPECT_EQ(b.count(), std::size_t(3));

  cxx14::hash< B65 > h;
  const std::size_t h_local = h(b);
  const std::size_t h_tu2 = bitset_tmt_test::tu2_hash65(b);
  EXPECT_EQ(h_local, h_tu2);
  B65 b_same = bitset_tmt_test::tu2_make_bitset65();
  b_same.set(1);
  EXPECT_EQ(h(b), h(b_same));
  EXPECT_EQ(bitset_tmt_test::tu2_hash65(b_same), h_local);

  std::wstring ws_local =
    b.to_string<wchar_t, std::char_traits<wchar_t>,
                std::allocator<wchar_t> >();
  std::wstring ws_tu2 = bitset_tmt_test::tu2_wstring65();
  EXPECT_EQ(ws_local, ws_tu2);
  EXPECT_EQ(ws_local.size(), std::size_t(65));
  EXPECT_EQ(ws_local[64], L'1');
  EXPECT_EQ(ws_local[0], L'1');
  EXPECT_EQ(ws_local[63], L'1');
  EXPECT_EQ(ws_local[2], L'0');

  typedef std::wstring (B65::*ToWString3)() const;
  ToWString3 pw = static_cast<ToWString3>(
    &B65::to_string<wchar_t, std::char_traits<wchar_t>,
                    std::allocator<wchar_t> >);
  EXPECT_EQ((b.*pw)(), ws_local);
  ToWString3 pw2 = static_cast<ToWString3>(
    &B65::to_string<wchar_t, std::char_traits<wchar_t>,
                    std::allocator<wchar_t> >);
  EXPECT_EQ(pw, pw2);
}

TEST(BitsetTypeMemberTemplate, TemplateOverloadFamilyAndSfinaeBoundaries)
{
  using namespace bitset_tmt_test;
  typedef cxx14::bitset<8> B;
  typedef std::bitset<8> S;

  const std::string str("10110010");
  B b_str(str);
  S s_str(str);
  EXPECT_EQ(b_str.to_string(), s_str.to_string());
  B b_str_pos(str, 2);
  S s_str_pos(str, 2);
  EXPECT_EQ(b_str_pos.to_string(), s_str_pos.to_string());
  B b_str_n(str, 2, 3);
  S s_str_n(str, 2, 3);
  EXPECT_EQ(b_str_n.to_string(), s_str_n.to_string());
  const std::string custom("+--++--+");
  B b_str_custom(custom, 1, 4, '-', '+');
  S s_str_custom(custom, 1, 4, '-', '+');
  EXPECT_EQ(b_str_custom.to_string(), s_str_custom.to_string());
  B b_cstr("10110010");
  S s_cstr("10110010");
  EXPECT_EQ(b_cstr.to_string(), s_cstr.to_string());
  B b_cstr_n("10110010", 3);
  S s_cstr_n("10110010", 3);
  EXPECT_EQ(b_cstr_n.to_string(), s_cstr_n.to_string());
  B b_cstr_custom("10110010", 4, '1', '0');
  S s_cstr_custom("10110010", 4, '1', '0');
  EXPECT_EQ(b_cstr_custom.to_string(), s_cstr_custom.to_string());

EXPECT_THROW(B(static_cast<const char*>(0)), std::logic_error);
  EXPECT_THROW(B(str, 9), std::out_of_range);
  EXPECT_THROW(B(std::string("10x1")), std::invalid_argument);

  B b(static_cast<cxx14::uint64_t>(0xA5));
  S s(static_cast<unsigned long long>(0xA5));
  EXPECT_EQ(b.to_string(), s.to_string());
  EXPECT_EQ(b.to_string('x'), s.to_string('x'));
  EXPECT_EQ(b.to_string('x', 'y'), s.to_string('x', 'y'));
  EXPECT_EQ(b.to_string<char>(), s.to_string<char>());
  EXPECT_EQ(b.to_string<char>('x', 'y'), s.to_string<char>('x', 'y'));
  EXPECT_EQ((b.to_string<char, std::char_traits<char> >()),
            (s.to_string<char, std::char_traits<char> >()));
  EXPECT_EQ((b.to_string<char, std::char_traits<char> >('x', 'y')),
            (s.to_string<char, std::char_traits<char> >('x', 'y')));
  EXPECT_EQ((b.to_string<char, std::char_traits<char>,
                         std::allocator<char> >()),
            (s.to_string<char, std::char_traits<char>,
                         std::allocator<char> >()));
  EXPECT_EQ((b.to_string<char, std::char_traits<char>,
                         std::allocator<char> >('x', 'y')),
            (s.to_string<char, std::char_traits<char>,
                         std::allocator<char> >('x', 'y')));
  EXPECT_EQ(b.to_string<wchar_t>(), s.to_string<wchar_t>());
  EXPECT_EQ(b.to_string<wchar_t>(L'x', L'y'),
            s.to_string<wchar_t>(L'x', L'y'));
  EXPECT_EQ((b.to_string<wchar_t, std::char_traits<wchar_t> >()),
            (s.to_string<wchar_t, std::char_traits<wchar_t> >()));
  EXPECT_EQ((b.to_string<wchar_t, std::char_traits<wchar_t>,
                         std::allocator<wchar_t> >(L'x', L'y')),
            (s.to_string<wchar_t, std::char_traits<wchar_t>,
                         std::allocator<wchar_t> >(L'x', L'y')));

B b2(static_cast<cxx14::uint64_t>(0x5A));
  S s2(static_cast<unsigned long long>(0x5A));
  EXPECT_EQ(b2.to_string('x'), s2.to_string('x'));
B b3;
  b3[0] = true;
  b3[1] = b3[0];
  b3[2] = ~b3[0];
  b3[3] = b3[2];
  EXPECT_EQ(b3.to_string(), std::string("00000011"));
  b3[0].flip();
  EXPECT_FALSE(b3[0]);
  EXPECT_EQ(static_cast<bool>(b3[0]), false);
  EXPECT_EQ((b3[0] = true, b3[0].flip(), b3.test(0)), false);
  EXPECT_EQ(b3.count(), std::size_t(1));
}
