// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/bitset/bitset.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

namespace {

typedef cxx14::bitset<0> B0;
typedef cxx14::bitset<8> B8;
typedef cxx14::bitset<65> B65;
typedef B8::reference Ref8;
typedef cxx14::hash<B8> Hash8;
typedef cxx14::hash<B0> Hash0;

}

TEST(BitsetTypeMember, PublicTypeTraitsFollowGcc64BaselineInCxx98Mode)
{
  EXPECT_FALSE((cxx14::is_trivial<B0>::value));
  EXPECT_FALSE((cxx14::is_trivial<B8>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<B8>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<B65>::value));
  EXPECT_TRUE((cxx14::is_empty<B0>::value));
  EXPECT_FALSE((cxx14::is_empty<B8>::value));
  {
    B0 b0_default;
    B8 b8_default;
    EXPECT_EQ(b0_default.count(), std::size_t(0));
    EXPECT_EQ(b8_default.count(), std::size_t(0));
    EXPECT_TRUE(b0_default.none());
    EXPECT_TRUE(b8_default.none());
  }
  EXPECT_TRUE((cxx14::is_copy_constructible<B8>::value));
  EXPECT_TRUE((cxx14::is_move_constructible<B8>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<B65>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<B65>::value));
  EXPECT_FALSE((cxx14::is_polymorphic<B8>::value));
  EXPECT_FALSE((cxx14::is_abstract<B8>::value));

  EXPECT_FALSE((cxx14::is_trivial<Ref8>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<Ref8>::value));
  EXPECT_FALSE((cxx14::is_empty<Ref8>::value));
  EXPECT_FALSE((cxx14::is_default_constructible<Ref8>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<Ref8>::value));
  EXPECT_TRUE((cxx14::is_move_constructible<Ref8>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<Ref8>::value));
  EXPECT_TRUE((cxx14::is_move_assignable<Ref8>::value));
  EXPECT_FALSE((cxx14::is_polymorphic<Ref8>::value));
  EXPECT_FALSE((cxx14::is_abstract<Ref8>::value));

  EXPECT_TRUE((cxx14::is_empty<Hash8>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<Hash8>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<Hash8>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<Hash8>::value));
  EXPECT_TRUE((cxx14::is_empty<Hash0>::value));

  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::_Base_bitset<0> >::value));
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::_Base_bitset<1> >::value));
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::_Base_bitset<2> >::value));
  EXPECT_FALSE((cxx14::is_trivial<cxx14::_Base_bitset<1> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::_Base_bitset<1> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::_Base_bitset<2> >::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Base_bitset<0> >::value));
  EXPECT_FALSE((cxx14::is_empty<cxx14::_Base_bitset<1> >::value));
  EXPECT_FALSE((cxx14::is_empty<cxx14::_Base_bitset<2> >::value));

  EXPECT_TRUE((cxx14::is_empty<cxx14::_Sanitize<0> >::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Sanitize<8> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::_Sanitize<8> >::value));
  EXPECT_TRUE((cxx14::is_standard_layout<cxx14::_Sanitize<8> >::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Sanitize_val<8> >::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Sanitize_val<64> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::_Sanitize_val<8> >::value));
  EXPECT_TRUE((cxx14::is_default_constructible<
                 cxx14::_Sanitize_val<8> >::value));

  EXPECT_EQ(sizeof(cxx14::_Base_bitset<1>), sizeof(unsigned long));
  EXPECT_EQ(sizeof(cxx14::_Base_bitset<2>), 2 * sizeof(unsigned long));
  EXPECT_EQ(sizeof(B8), sizeof(unsigned long));
  {
    const std::size_t wbits = sizeof(unsigned long) * 8;
    const std::size_t words65 = (65 + wbits - 1) / wbits;
    EXPECT_EQ(sizeof(B65), words65 * sizeof(unsigned long));
    EXPECT_EQ(sizeof(B65), (65 + wbits - 1) / wbits * sizeof(unsigned long));
  }
}

TEST(BitsetTypeMember, TemplateDefaultsAndPartialSpecializationsInCxx98Mode)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::_Sanitize_val<8>,
                              cxx14::_Sanitize_val<8, true> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::_Sanitize_val<63>,
                              cxx14::_Sanitize_val<63, true> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::_Sanitize_val<64>,
                              cxx14::_Sanitize_val<64, false> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::_Sanitize_val<65>,
                              cxx14::_Sanitize_val<65, false> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::_Sanitize_val<0>,
                              cxx14::_Sanitize_val<0, true> >::value));

  const cxx14::uint64_t all64 = bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL);
  const cxx14::uint64_t high63 = bstest::mk64(0x7FFFFFFFUL, 0xFFFFFFFFUL);
  EXPECT_EQ((cxx14::_Sanitize_val<0, true>::_S_do_sanitize_val(all64)),
            (cxx14::uint64_t(0)));
  EXPECT_EQ((cxx14::_Sanitize_val<1, true>::_S_do_sanitize_val(all64)),
            (cxx14::uint64_t(1)));
  EXPECT_EQ((cxx14::_Sanitize_val<8, true>::_S_do_sanitize_val(all64)),
            (cxx14::uint64_t(0xFF)));
  EXPECT_EQ((cxx14::_Sanitize_val<63, true>::_S_do_sanitize_val(all64)),
            high63);
  EXPECT_EQ((cxx14::_Sanitize_val<64, false>::_S_do_sanitize_val(all64)),
            all64);
  EXPECT_EQ((cxx14::_Sanitize_val<65, false>::_S_do_sanitize_val(all64)),
            all64);

  EXPECT_TRUE((cxx14::is_same<cxx14::_Sanitize<0>::_WordT,
                              unsigned long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::_Sanitize<8>::_WordT,
                              unsigned long>::value));
  {
    unsigned long w = 0x1FFUL;
    cxx14::_Sanitize<8>::_S_do_sanitize(w);
    EXPECT_EQ(w, 0xFFUL);
    unsigned long w0 = 0x12345678UL;
    cxx14::_Sanitize<0>::_S_do_sanitize(w0);
    EXPECT_EQ(w0, 0x12345678UL);
  }

  EXPECT_TRUE((cxx14::is_same<cxx14::_Base_bitset<0>::_WordT,
                              unsigned long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::_Base_bitset<1>::_WordT,
                              unsigned long>::value));

  const std::string bits("10110010");
  B8 from_str(bits);
  B8 from_str_pos(bits, 2);
  B8 from_str_n(bits, 2, 3);
  EXPECT_EQ(from_str.to_string(), "10110010");
  EXPECT_EQ(from_str_pos.to_string(), "00110010");
  EXPECT_EQ(from_str_n.to_string(), "00000110");
  const std::string dash_bits("--++--++");
  B8 from_str_custom(dash_bits, 1, 4, '-', '+');
  B8 from_dash(dash_bits, 0, 8, '-', '+');
  EXPECT_EQ(from_str_custom.to_string(), "00000110");
  EXPECT_EQ(from_dash.to_string(), "00110011");

  B8 from_cstr("10110010");
  B8 from_cstr_n("10110010", 3);
  B8 from_cstr_custom("10110010", 4, '1', '0');
  EXPECT_EQ(from_cstr.to_string(), "10110010");
  EXPECT_EQ(from_cstr_n.to_string(), "00000101");
  EXPECT_EQ(from_cstr_custom.to_string(), "00000100");

  EXPECT_THROW(B8(static_cast<const char*>(0)), std::logic_error);
  EXPECT_THROW(B8(bits, 9), std::out_of_range);
  EXPECT_THROW(B8(std::string("10x1")), std::invalid_argument);

  {
    B8 b(0x5AUL);
    EXPECT_EQ(b.to_string(), "01011010");
    EXPECT_EQ(b.to_string('x'), "x1x11x1x");
    EXPECT_EQ(b.to_string('x', 'y'), "xyxyyxyx");
    EXPECT_EQ(b.to_string<char>(), "01011010");
    EXPECT_EQ(b.to_string<char>('x', 'y'), "xyxyyxyx");
    EXPECT_EQ(b.to_string<wchar_t>(), std::wstring(L"01011010"));
    EXPECT_EQ(b.to_string<wchar_t>(L'x', L'y'), std::wstring(L"xyxyyxyx"));
  }

  EXPECT_FALSE((cxx14::is_same<B8::reference, B65::reference>::value));
  EXPECT_TRUE((cxx14::is_same<B8::reference, Ref8>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::_Base_bitset<0>, B0>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::_Base_bitset<1>, B8>::value));
}

TEST(BitsetTypeMember, InternalTypeMembersAndRuntimeShape)
{
  cxx14::_Base_bitset<2> base2;
  base2._M_w[0] = 0x11111111UL;
  base2._M_w[1] = 0x22222222UL;
  const std::size_t wbits = sizeof(unsigned long) * 8;
  EXPECT_EQ(base2._M_getword(0), 0x11111111UL);
  EXPECT_EQ(base2._M_getword(wbits), 0x22222222UL);
  EXPECT_EQ(base2._M_hiword(), 0x22222222UL);
  EXPECT_EQ(base2._M_getdata()[0], 0x11111111UL);
  EXPECT_EQ(base2._M_getdata()[1], 0x22222222UL);
  const cxx14::_Base_bitset<2>& cbase2 = base2;
  EXPECT_EQ(cbase2._M_getword(0), 0x11111111UL);
  EXPECT_EQ(cbase2._M_getword(wbits), 0x22222222UL);
  EXPECT_EQ(cbase2._M_hiword(), 0x22222222UL);
  EXPECT_EQ(cbase2._M_getdata()[0], 0x11111111UL);

  cxx14::_Base_bitset<0> base0;
  const cxx14::_Base_bitset<0>& cbase0 = base0;
  EXPECT_EQ(cbase0._M_getword(0), 0UL);
  EXPECT_EQ(cbase0._M_hiword(), 0UL);
  EXPECT_THROW(base0._M_getword(0), std::out_of_range);

  B8 b;
  b.set(0);
  b.set(3);
  EXPECT_EQ(b.to_ulong(), 0x09UL);
  EXPECT_EQ(b.count(), std::size_t(2));
  EXPECT_EQ(b._Find_first(), std::size_t(0));
  EXPECT_EQ(b._Find_next(0), std::size_t(3));
  EXPECT_EQ(b._Find_next(3), std::size_t(8));

  {
    cxx14::uint64_t v = bstest::mk64(0xFFFFFFFFUL, 0xFFFFFFFFUL);
    B65 b65(v);
    EXPECT_EQ(b65.count(), std::size_t(64));
    EXPECT_FALSE(b65.test(64));
    EXPECT_TRUE(b65.test(0));
    EXPECT_TRUE(b65.test(63));
    EXPECT_EQ(b65.to_string(),
              std::string("0") + std::string(64, '1'));
    B65 b65z;
    EXPECT_EQ(b65z.count(), std::size_t(0));
    EXPECT_TRUE(b65z.none());
    EXPECT_FALSE(b65z.all());
  }

  B0 b0;
  EXPECT_EQ(b0.size(), std::size_t(0));
  EXPECT_EQ(b0.count(), std::size_t(0));
  EXPECT_TRUE(b0.none());
  EXPECT_FALSE(b0.any());
  EXPECT_TRUE(b0.all());
  EXPECT_EQ(b0.to_ulong(), 0UL);
  EXPECT_EQ(b0.to_ullong(), cxx14::uint64_t(0));
  EXPECT_EQ(b0.to_string(), std::string(""));
  EXPECT_EQ(b0._Find_first(), std::size_t(0));

  {
    B8 bits;
    Ref8 r0 = bits[0];
    Ref8 r1 = bits[1];
    r1 = true;
    r0 = r1;
    EXPECT_TRUE(bits.test(0));
    EXPECT_TRUE(bits.test(1));
    EXPECT_FALSE(static_cast<bool>(r0.flip()));
    EXPECT_EQ(static_cast<bool>(r0), false);
    Ref8 r2 = bits[3];
    r2 = r1;
    EXPECT_TRUE(bits.test(3));
    EXPECT_EQ(bits.count(), std::size_t(2));
  }
}

TEST(BitsetTypeMember, HashAndMemberSignaturesInCxx98Mode)
{
  Hash8 h;
  const Hash8& ch = h;
  const B8 a(0xA5UL);
  const B8 b(0xA5UL);
  const B8 c(0x5AUL);
  EXPECT_EQ(ch(a), ch(b));
  EXPECT_EQ(h(a), h(b));
  EXPECT_EQ(ch(c), h(c));
  EXPECT_EQ(sizeof(ch(a)), sizeof(std::size_t));

  Hash0 h0;
  const B0 b0;
  EXPECT_EQ(h0(b0), std::size_t(0));
  EXPECT_EQ(h0(b0), std::size_t(0));

  const B8& cb = a;
  EXPECT_EQ(cb.size(), std::size_t(8));
  EXPECT_EQ(cb.count(), std::size_t(4));
  EXPECT_TRUE(cb.test(0));
  EXPECT_EQ(cb.to_ulong(), 0xA5UL);
  EXPECT_EQ(cb.to_ullong(), cxx14::uint64_t(0xA5));
  EXPECT_EQ(cb.to_string(), std::string("10100101"));
  EXPECT_EQ(cb.to_string<wchar_t>(), std::wstring(L"10100101"));
  EXPECT_EQ(cb._Find_first(), std::size_t(0));
  EXPECT_EQ(cb._Find_next(0), std::size_t(2));
}
