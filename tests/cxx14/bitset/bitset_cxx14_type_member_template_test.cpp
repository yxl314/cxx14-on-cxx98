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
  static_assert(std::is_default_constructible<C>::value
                == std::is_default_constructible<S>::value,
                "default constructible parity");
  static_assert(std::is_copy_constructible<C>::value
                == std::is_copy_constructible<S>::value,
                "copy constructible parity");
  static_assert(std::is_move_constructible<C>::value
                == std::is_move_constructible<S>::value,
                "move constructible parity");
  static_assert(std::is_copy_assignable<C>::value
                == std::is_copy_assignable<S>::value,
                "copy assignable parity");
  static_assert(std::is_move_assignable<C>::value
                == std::is_move_assignable<S>::value,
                "move assignable parity");
  static_assert(std::is_destructible<C>::value
                == std::is_destructible<S>::value,
                "destructible parity");
  static_assert(std::is_trivially_default_constructible<C>::value
                == std::is_trivially_default_constructible<S>::value,
                "trivially default constructible parity");
  static_assert(std::is_trivially_copy_assignable<C>::value
                == std::is_trivially_copy_assignable<S>::value,
                "trivially copy assignable parity");
  static_assert(std::is_trivially_move_assignable<C>::value
                == std::is_trivially_move_assignable<S>::value,
                "trivially move assignable parity");
  static_assert(std::is_nothrow_default_constructible<C>::value
                == std::is_nothrow_default_constructible<S>::value,
                "nothrow default constructible parity");
  static_assert(std::is_nothrow_copy_constructible<C>::value
                == std::is_nothrow_copy_constructible<S>::value,
                "nothrow copy constructible parity");
  static_assert(std::is_nothrow_move_constructible<C>::value
                == std::is_nothrow_move_constructible<S>::value,
                "nothrow move constructible parity");
  static_assert(std::is_nothrow_copy_assignable<C>::value
                == std::is_nothrow_copy_assignable<S>::value,
                "nothrow copy assignable parity");
  static_assert(std::is_nothrow_move_assignable<C>::value
                == std::is_nothrow_move_assignable<S>::value,
                "nothrow move assignable parity");
  static_assert(std::is_nothrow_destructible<C>::value
                == std::is_nothrow_destructible<S>::value,
                "nothrow destructible parity");
  static_assert(std::is_standard_layout<C>::value
                == std::is_standard_layout<S>::value,
                "standard layout parity");
  static_assert(std::is_trivially_copyable<C>::value
                == std::is_trivially_copyable<S>::value,
                "trivially copyable parity");
  static_assert(std::is_polymorphic<C>::value
                == std::is_polymorphic<S>::value,
                "polymorphic parity");
  static_assert(std::is_abstract<C>::value == std::is_abstract<S>::value,
                "abstract parity");
  static_assert(std::is_final<C>::value == std::is_final<S>::value,
                "final parity");
  static_assert(std::is_literal_type<C>::value
                == std::is_literal_type<S>::value,
                "literal type parity");
}

template <std::size_t N>
void std_observable_parity()
{
  typedef cxx14::bitset<N> C;
  typedef std::bitset<N> S;

  std_type_trait_parity<C, S>();
  static_assert(std::is_trivially_copy_constructible<C>::value
                && std::is_trivially_move_constructible<C>::value
                && std::is_trivially_destructible<C>::value,
                "bitset<N> 平凡拷贝/移动构造与平凡析构（GCC 6.4）");
  static_assert(N == 0 || sizeof(unsigned long) != 8 || sizeof(C) == sizeof(S),
                "bitset object size parity (N>0, LP64 host)");
  static_assert(N == 0 || sizeof(unsigned long) != 8 || alignof(C) == alignof(S),
                "bitset object alignment parity (N>0, LP64 host)");
  static_assert(sizeof(C) % alignof(C) == 0, "bitset object size multiple of alignment");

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

TEST(BitsetTypeMemberTemplate, PublicTypeTraitsFollowGcc64Baseline)
{
  using namespace bitset_tmt_test;

  std_observable_parity<0>();
  std_observable_parity<1>();
  std_observable_parity<8>();
  std_observable_parity<32>();
  std_observable_parity<33>();
  std_observable_parity<63>();
  std_observable_parity<64>();
  std_observable_parity<65>();
  std_observable_parity<100>();
  std_observable_parity<128>();

  std_type_trait_parity<cxx14::hash< cxx14::bitset<8> >,
                        std::hash< std::bitset<8> > >();
  std_type_trait_parity<cxx14::hash< cxx14::bitset<0> >,
                        std::hash< std::bitset<0> > >();
  static_assert(
      std::is_trivially_copy_constructible<cxx14::hash<cxx14::bitset<8> > >::value
          && std::is_trivially_move_constructible<cxx14::hash<cxx14::bitset<8> > >::value
          && std::is_trivially_destructible<cxx14::hash<cxx14::bitset<8> > >::value
          && std::is_trivially_copyable<cxx14::hash<cxx14::bitset<0> > >::value,
      "hash<bitset<N>> 平凡可拷贝/析构（GCC 6.4 空仿函数）");

  typedef cxx14::bitset<8>::reference Ref8;
  static_assert(std::is_copy_constructible<Ref8>::value
                && std::is_move_constructible<Ref8>::value
                && std::is_copy_assignable<Ref8>::value
                && std::is_move_assignable<Ref8>::value,
                "reference 可拷贝/移动构造与赋值（GCC 6.4）");
  static_assert(std::is_nothrow_copy_constructible<Ref8>::value
                && std::is_nothrow_move_constructible<Ref8>::value
                && std::is_nothrow_copy_assignable<Ref8>::value
                && std::is_nothrow_move_assignable<Ref8>::value
                && std::is_nothrow_destructible<Ref8>::value,
                "reference 拷贝/移动/赋值/析构均 noexcept（GCC 6.4）");
  static_assert(!std::is_trivially_destructible<Ref8>::value
                && !std::is_trivially_copy_assignable<Ref8>::value
                && !std::is_trivially_move_assignable<Ref8>::value
                && !std::is_trivially_copyable<Ref8>::value,
                "reference 非平凡析构/赋值（GCC 6.4 用户提供成员）");
  static_assert(!std::is_empty<Ref8>::value
                && !std::is_literal_type<Ref8>::value,
                "reference 非空、非 literal（GCC 6.4）");

  static_assert(!std::is_same<cxx14::bitset<8>::reference,
                              cxx14::bitset<9>::reference>::value,
                "reference type is per-instantiation");
  static_assert(std::is_base_of<cxx14::_Base_bitset<0>,
                                cxx14::bitset<0> >::value,
                "bitset<0> derives from _Base_bitset<0>");
  static_assert(std::is_base_of<cxx14::_Base_bitset<1>,
                                cxx14::bitset<8> >::value,
                "bitset<8> derives from _Base_bitset<1>");
  static_assert(std::is_standard_layout<cxx14::_Base_bitset<0> >::value,
                "_Base_bitset<0> standard layout");
  static_assert(std::is_standard_layout<cxx14::_Base_bitset<1> >::value,
                "_Base_bitset<1> standard layout");
  static_assert(std::is_standard_layout<cxx14::_Base_bitset<2> >::value,
                "_Base_bitset<2> standard layout");
  typedef cxx14::bitset<8>::reference Ref;
  static_assert(!std::is_default_constructible<Ref>::value,
                "reference not default constructible");
  static_assert(std::is_copy_constructible<Ref>::value,
                "reference copy constructible");
  static_assert(!std::is_constructible<Ref, cxx14::bitset<8>&,
                                       std::size_t>::value,
                "reference (bitset&,size_t) ctor is not public "
                "(1.1.3 P0 boundary)");
  static_assert(std::is_standard_layout<Ref>::value,
                "reference standard layout");
  static_assert(!std::is_polymorphic<Ref>::value, "reference not polymorphic");
  static_assert(!std::is_final<Ref>::value, "reference not final");
}

TEST(BitsetTypeMemberTemplate, MemberTypesCvQualificationAndSignatures)
{
  using namespace bitset_tmt_test;
  typedef cxx14::bitset<8> B;
  typedef cxx14::bitset<8>::reference Ref;
  typedef cxx14::hash< cxx14::bitset<8> > H8;

  (void)member_types_and_signatures<B>();

  static_assert(std::is_same<B::reference, Ref>::value,
                "nested reference type");
  static_assert(std::is_same<cxx14::bitset<8>::reference,
                             cxx14::bitset<8>::reference>::value,
                "reference identity");

  static_assert(std::is_same<decltype(&B::size),
                             std::size_t (B::*)() const>::value,
                "size const");
  static_assert(std::is_same<decltype(&B::count),
                             std::size_t (B::*)() const>::value,
                "count const");
  static_assert(std::is_same<decltype(&B::all),
                             bool (B::*)() const>::value,
                "all const");
  static_assert(std::is_same<decltype(&B::any),
                             bool (B::*)() const>::value,
                "any const");
  static_assert(std::is_same<decltype(&B::none),
                             bool (B::*)() const>::value,
                "none const");
  static_assert(std::is_same<decltype(&B::test),
                             bool (B::*)(std::size_t) const>::value,
                "test const");
  static_assert(std::is_same<decltype(&B::to_ulong),
                             unsigned long (B::*)() const>::value,
                "to_ulong const");
  static_assert(std::is_same<decltype(&B::to_ullong),
                             cxx14::uint64_t (B::*)() const>::value,
                "to_ullong const, cxx14::uint64_t carrier (B#29)");
  static_assert(std::is_same<decltype(&B::_Find_first),
                             std::size_t (B::*)() const>::value,
                "_Find_first const");
  static_assert(std::is_same<decltype(&B::_Find_next),
                             std::size_t (B::*)(std::size_t) const>::value,
                "_Find_next const");
  static_assert(std::is_same<decltype(&B::_Unchecked_test),
                             bool (B::*)(std::size_t) const>::value,
                "_Unchecked_test const");

  static_assert(std::is_same<decltype(static_cast<
                             bool (B::*)(std::size_t) const>(&B::operator[])),
                             bool (B::*)(std::size_t) const>::value,
                "operator[] const returns bool");
  static_assert(std::is_same<decltype(static_cast<
                             Ref (B::*)(std::size_t)>(&B::operator[])),
                             Ref (B::*)(std::size_t)>::value,
                "operator[] non-const returns reference");

  static_assert(std::is_same<decltype(static_cast<B& (B::*)()>(&B::set)),
                             B& (B::*)()>::value,
                "set()");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t, bool)>(&B::set)),
                             B& (B::*)(std::size_t, bool)>::value,
                "set(pos,val)");
  static_assert(std::is_same<decltype(static_cast<B& (B::*)()>(&B::reset)),
                             B& (B::*)()>::value,
                "reset()");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t)>(&B::reset)),
                             B& (B::*)(std::size_t)>::value,
                "reset(pos)");
  static_assert(std::is_same<decltype(static_cast<B& (B::*)()>(&B::flip)),
                             B& (B::*)()>::value,
                "flip()");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t)>(&B::flip)),
                             B& (B::*)(std::size_t)>::value,
                "flip(pos)");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t)>(&B::_Unchecked_set)),
                             B& (B::*)(std::size_t)>::value,
                "_Unchecked_set(pos)");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t, int)>(&B::_Unchecked_set)),
                             B& (B::*)(std::size_t, int)>::value,
                "_Unchecked_set(pos,val)");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t)>(&B::_Unchecked_reset)),
                             B& (B::*)(std::size_t)>::value,
                "_Unchecked_reset(pos)");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t)>(&B::_Unchecked_flip)),
                             B& (B::*)(std::size_t)>::value,
                "_Unchecked_flip(pos)");

  static_assert(std::is_same<decltype(&B::operator~),
                             B (B::*)() const>::value,
                "operator~ const returns bitset");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(const B&)>(&B::operator&=)),
                             B& (B::*)(const B&)>::value,
                "operator&= returns bitset&");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(const B&)>(&B::operator|=)),
                             B& (B::*)(const B&)>::value,
                "operator|= returns bitset&");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(const B&)>(&B::operator^=)),
                             B& (B::*)(const B&)>::value,
                "operator^= returns bitset&");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t)>(&B::operator<<=)),
                             B& (B::*)(std::size_t)>::value,
                "operator<<= returns bitset&");
  static_assert(std::is_same<decltype(static_cast<
                             B& (B::*)(std::size_t)>(&B::operator>>=)),
                             B& (B::*)(std::size_t)>::value,
                "operator>>= returns bitset&");
  static_assert(std::is_same<decltype(static_cast<
                             B (B::*)(std::size_t) const>(&B::operator<<)),
                             B (B::*)(std::size_t) const>::value,
                "operator<< const returns bitset");
  static_assert(std::is_same<decltype(static_cast<
                             B (B::*)(std::size_t) const>(&B::operator>>)),
                             B (B::*)(std::size_t) const>::value,
                "operator>> const returns bitset");

  static_assert(std::is_same<decltype(static_cast<
                             std::string (B::*)() const>(&B::to_string)),
                             std::string (B::*)() const>::value,
                "to_string() non-template char");
  static_assert(std::is_same<decltype(static_cast<
                             std::string (B::*)(char, char) const>(
                               &B::to_string)),
                             std::string (B::*)(char, char) const>::value,
                "to_string(char,char) non-template char");
  static_assert(std::is_same<decltype(static_cast<
                             std::wstring (B::*)() const>(
                               &B::to_string<wchar_t, std::char_traits<wchar_t>,
                                              std::allocator<wchar_t> >)),
                             std::wstring (B::*)() const>::value,
                "to_string<wchar_t,Traits,Alloc>() const");
  static_assert(std::is_same<decltype(static_cast<
                             std::wstring (B::*)(wchar_t, wchar_t) const>(
                               &B::to_string<wchar_t, std::char_traits<wchar_t>,
                                              std::allocator<wchar_t> >)),
                             std::wstring (B::*)(wchar_t, wchar_t) const>::value,
                "to_string<wchar_t,Traits,Alloc>(zero,one) const");

  static_assert(std::is_same<decltype(&Ref::operator~),
                             bool (Ref::*)() const>::value,
                "reference operator~ const");
  static_assert(std::is_same<decltype(&Ref::operator bool),
                             bool (Ref::*)() const>::value,
                "reference operator bool const");
  static_assert(std::is_same<decltype(&Ref::flip),
                             Ref& (Ref::*)()>::value,
                "reference flip returns reference&");
  static_assert(std::is_same<decltype(static_cast<
                             Ref& (Ref::*)(bool)>(&Ref::operator=)),
                             Ref& (Ref::*)(bool)>::value,
                "reference operator=(bool)");
  static_assert(std::is_same<decltype(static_cast<
                             Ref& (Ref::*)(const Ref&)>(&Ref::operator=)),
                             Ref& (Ref::*)(const Ref&)>::value,
                "reference operator=(const reference&)");

  static_assert(std::is_same<decltype(&H8::operator()),
                             std::size_t (H8::*)(const cxx14::bitset<8>&)
                               const>::value,
                "hash operator() const");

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
  static_assert(std::is_same<decltype(static_cast<
                             unsigned long& (Base2::*)(std::size_t)>(
                               &Base2::_M_getword)),
                             unsigned long& (Base2::*)(std::size_t)>::value,
                "_M_getword non-const returns WordT&");
  static_assert(std::is_same<decltype(static_cast<
                             unsigned long (Base2::*)(std::size_t) const>(
                               &Base2::_M_getword)),
                             unsigned long (Base2::*)(std::size_t) const>::value,
                "_M_getword const");
  static_assert(std::is_same<decltype(&Base2::_M_getdata),
                             const unsigned long* (Base2::*)() const>::value,
                "_M_getdata const");
  static_assert(std::is_same<decltype(static_cast<
                             unsigned long& (Base2::*)()>(&Base2::_M_hiword)),
                             unsigned long& (Base2::*)()>::value,
                "_M_hiword non-const");
  static_assert(std::is_same<decltype(static_cast<
                             unsigned long (Base2::*)() const>(&Base2::_M_hiword)),
                             unsigned long (Base2::*)() const>::value,
                "_M_hiword const");
  static_assert(std::is_same<Base2::_WordT, unsigned long>::value,
                "_Base_bitset::_WordT is unsigned long");

}

TEST(BitsetTypeMemberTemplate, PartialSpecializationsAndDefaultsResolve)
{
  using namespace bitset_tmt_test;
  static_assert(cxx14::_Sanitize_val<0>::_S_do_sanitize_val(
                  0xFFFFFFFFFFFFFFFFULL) == 0x0ULL,
                "sanitize_val<0> keeps no bits");
  static_assert(cxx14::_Sanitize_val<1>::_S_do_sanitize_val(
                  0xFFFFFFFFFFFFFFFFULL) == 0x1ULL,
                "sanitize_val<1> keeps 1 bit");
  static_assert(cxx14::_Sanitize_val<8>::_S_do_sanitize_val(
                  0x1FFULL) == 0xFFULL,
                "sanitize_val<8> keeps low 8 bits");
  static_assert(cxx14::_Sanitize_val<63>::_S_do_sanitize_val(
                  0xFFFFFFFFFFFFFFFFULL) == 0x7FFFFFFFFFFFFFFFULL,
                "sanitize_val<63> keeps low 63 bits");
  static_assert(cxx14::_Sanitize_val<64>::_S_do_sanitize_val(
                  0xFFFFFFFFFFFFFFFFULL) == 0xFFFFFFFFFFFFFFFFULL,
                "sanitize_val<64> identity (bool=false path)");
  static_assert(cxx14::_Sanitize_val<65>::_S_do_sanitize_val(
                  0xFFFFFFFFFFFFFFFFULL) == 0xFFFFFFFFFFFFFFFFULL,
                "sanitize_val<65> identity (bool=false path)");

  static_assert(std::is_same<cxx14::_Sanitize_val<8>,
                             cxx14::_Sanitize_val<8, true> >::value,
                "default bool = (_Nb < 64): <8> is <8,true>");
  static_assert(std::is_same<cxx14::_Sanitize_val<64>,
                             cxx14::_Sanitize_val<64, false> >::value,
                "default bool = (_Nb < 64): <64> is <64,false>");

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

TEST(BitsetTypeMemberTemplate, InternalHelperNoexceptClassificationLocked)
{
  cxx14::_Base_bitset<0> base0;
  static_assert(!noexcept(base0._M_getword(0)),
                "1.1.5 参考漂移：_Base_bitset<0>::_M_getword 非 const 保持可抛");
  const cxx14::_Base_bitset<0>& cbase0 = base0;
  static_assert(noexcept(cbase0._M_getword(0)),
                "const _M_getword 不抛");

  unsigned long w = 0;
  static_assert(noexcept(cxx14::_Sanitize<8>::_S_do_sanitize(w)),
                "_Sanitize 内部助手不抛");
  static_assert(noexcept(cxx14::_Sanitize<0>::_S_do_sanitize(w)),
                "_Sanitize<0> 内部助手不抛");
  static_assert(noexcept(cxx14::_Sanitize_val<8>::_S_do_sanitize_val(0)),
                "_Sanitize_val 内部助手不抛（B4 内部实现差异）");
  static_assert(noexcept(cxx14::_Sanitize_val<64>::_S_do_sanitize_val(0)),
                "_Sanitize_val<64> 内部助手不抛（B4 内部实现差异）");

  static_assert(noexcept(cxx14::_Base_bitset<0>()),
                "空基类默认构造不抛");
  static_assert(noexcept(cxx14::_Base_bitset<1>()),
                "_Base_bitset<1> 默认构造不抛");
  static_assert(noexcept(cxx14::_Base_bitset<1>(0)),
                "_Base_bitset<1> 值构造不抛");
  static_assert(noexcept(cxx14::_Base_bitset<2>(0)),
                "_Base_bitset<2> 值构造不抛");

  static_assert(noexcept(cxx14::bitset<8>(
                  static_cast<cxx14::uint64_t>(0))),
                "bitset 值构造不抛");
  static_assert(noexcept(std::bitset<8>(
                  static_cast<unsigned long long>(0))),
                "std 值构造不抛");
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

  static_assert(!std::is_convertible<const std::string&, B>::value,
                "string ctor is explicit");
  static_assert(!std::is_convertible<const char*, B>::value,
                "char* ctor is explicit");
  static_assert(std::is_constructible<B, const std::string&>::value,
                "string ctor");
  static_assert(std::is_constructible<B, const char*>::value,
                "char* ctor");
  static_assert(std::is_constructible<B, const wchar_t*>::value,
                "wchar_t* ctor");
  static_assert(std::is_constructible<B, unsigned long long>::value,
                "64-bit value ctor");
  static_assert(std::is_constructible<B, const std::string&,
                                      std::size_t>::value,
                "string,pos ctor");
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

  static_assert(std::is_same<decltype(b.to_string<char>()),
                             std::string>::value,
                "to_string<char>() defaults Traits/Alloc");
  static_assert(std::is_same<decltype(b.to_string<wchar_t>()),
                             std::wstring>::value,
                "to_string<wchar_t>() defaults Traits/Alloc");
  static_assert(std::is_same<decltype(b.to_string<char>('x', 'y')),
                             std::string>::value,
                "to_string<char>(zero,one) defaults one='1'");
  static_assert(std::is_same<decltype(b.to_string<wchar_t>(L'x', L'y')),
                             std::wstring>::value,
                "to_string<wchar_t>(zero,one)");

  B b2(static_cast<cxx14::uint64_t>(0x5A));
  S s2(static_cast<unsigned long long>(0x5A));
  EXPECT_EQ(b2.to_string('x'), s2.to_string('x'));
  static_assert(!std::is_convertible<decltype(b2.to_string('x')),
                                     std::wstring>::value,
                "non-template to_string is char-only");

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
