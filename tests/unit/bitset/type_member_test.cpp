// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 1.1.10 属性复审（类型 / 成员 / 模板）· C++98 标准模式单元测试。
// 覆盖：`bitset<N>` / `reference` / `hash<bitset<N>>` / 内部实现设施
// `_Base_bitset` / `_Sanitize` / `_Sanitize_val` 在 C++98 下的类型属性
// （以 GCC 6.4 源码布局为基线，经 cxx14 自研 traits 断言——非 C++14 模式
// 不使用 std 类型特征 oracle）、成员布局与静态/运行期行为、模板默认实参
// 与偏特化解析、C++98 无 `noexcept`/`constexpr` 词法下的签名形态。
// 负向访问控制（reference 私有构造、聚合初始化、const 位调用）由负向用例
// 与 C++14 测试覆盖；本文件只做 C++98 可表达的正向与行为断言。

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

} // namespace

// 公开类型与内部实现设施的类型属性（C++98 模式；两编译器一致的口径）。
TEST(BitsetTypeMember, PublicTypeTraitsFollowGcc64BaselineInCxx98Mode)
{
  // bitset<N>：非 trivial（用户提供构造）、可平凡拷贝（隐式拷贝/赋值/析构）、
  // 非多态、非抽象；N=0 为空类（空基类优化）。标准布局与默认构造的精确值
  // 由 C++14 档对拍锁定（tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp
  // 与 bitset_cxx14_type_member_template_test.cpp）；旧 C++98 编译器仅以
  // __is_pod 近似 standard_layout/默认构造，非 POD 标准布局类会误判 false。
  EXPECT_FALSE((cxx14::is_trivial<B0>::value));
  EXPECT_FALSE((cxx14::is_trivial<B8>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<B8>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<B65>::value));
  EXPECT_TRUE((cxx14::is_empty<B0>::value));
  EXPECT_FALSE((cxx14::is_empty<B8>::value));
  {
    // 默认构造运行期行为（旧编译器可观察）：零初始化。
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

  // reference 代理：非平凡（用户提供析构）、不可平凡拷贝、非默认可构造、
  // 可拷贝/移动构造与赋值、非多态、非抽象；标准布局精确值由 C++14 对拍锁定。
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

  // hash<bitset<N>>：空类、可平凡拷贝/赋值/默认构造（C++98 无 noexcept
  // 词法；不承诺具体哈希数值，只承诺相等对象同值与 bitset<0> 恒 0）。
  // 平凡性精确值由 C++14 档 std_type_trait_parity（trivially_* 族）对拍；
  // 旧 GCC 4.4 / Clang 3.4 无 __is_trivial 精确内建，此处不做精确断言。
  EXPECT_TRUE((cxx14::is_empty<Hash8>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<Hash8>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<Hash8>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<Hash8>::value));
  EXPECT_TRUE((cxx14::is_empty<Hash0>::value));

  // 内部基类：可平凡拷贝、非 trivial（用户提供构造）、非空（除 0 字特化）；
  // N=0 无数据成员（可空基类）。standard_layout 的精确值在旧 C++98 编译器上
  // 以 __is_pod 近似不可用（含成员函数的基类判 false），由 C++14 档
  // tests/cxx14/bitset/bitset_cxx14_type_member_template_test.cpp 的
  // `_Base_bitset<0/1/2>` static_assert 锁定；此处保留旧编译器可保证的断言。
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::_Base_bitset<0> >::value));
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::_Base_bitset<1> >::value));
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::_Base_bitset<2> >::value));
  EXPECT_FALSE((cxx14::is_trivial<cxx14::_Base_bitset<1> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::_Base_bitset<1> >::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::_Base_bitset<2> >::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Base_bitset<0> >::value));
  EXPECT_FALSE((cxx14::is_empty<cxx14::_Base_bitset<1> >::value));
  EXPECT_FALSE((cxx14::is_empty<cxx14::_Base_bitset<2> >::value));

  // _Sanitize / _Sanitize_val：空类、平凡、标准布局、默认可构造。
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Sanitize<0> >::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Sanitize<8> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::_Sanitize<8> >::value));
  EXPECT_TRUE((cxx14::is_standard_layout<cxx14::_Sanitize<8> >::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Sanitize_val<8> >::value));
  EXPECT_TRUE((cxx14::is_empty<cxx14::_Sanitize_val<64> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::_Sanitize_val<8> >::value));
  EXPECT_TRUE((cxx14::is_default_constructible<
                 cxx14::_Sanitize_val<8> >::value));

  // 布局：内部类无额外成员；bitset<8> 只含 1 个字；bitset<65> 按
  // 「64 位与 32 位字宽通式」占用 words(65)*sizeof(unsigned long) 字节。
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

// 成员类型、模板默认实参与部分特化在 C++98 模式下的解析与行为。
TEST(BitsetTypeMember, TemplateDefaultsAndPartialSpecializationsInCxx98Mode)
{
  // _Sanitize_val 默认第二实参 = (_Nb < 64)、true 偏特化与恒等路径。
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

  // _Sanitize：_WordT 为 unsigned long；<0> 空操作；<8> 清高位。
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

  // _Base_bitset 的 _WordT 类型别名与 _M_w 成员（N>0 时 public）。
  EXPECT_TRUE((cxx14::is_same<cxx14::_Base_bitset<0>::_WordT,
                              unsigned long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::_Base_bitset<1>::_WordT,
                              unsigned long>::value));

  // 构造默认实参：字符串 ctor 的 pos/n/zero/one；char* ctor 的 n/zero/one。
  const std::string bits("10110010");
  B8 from_str(bits);
  B8 from_str_pos(bits, 2);
  B8 from_str_n(bits, 2, 3);
  EXPECT_EQ(from_str.to_string(), "10110010");
  EXPECT_EQ(from_str_pos.to_string(), "00110010");
  EXPECT_EQ(from_str_n.to_string(), "00000110");
  // 自定义零一字符：'-'->0、'+'->1。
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

  // 非法输入路径：空指针 -> logic_error；位置越界 -> out_of_range；
  // 非法字符 -> invalid_argument（默认实参生效路径）。
  EXPECT_THROW(B8(static_cast<const char*>(0)), std::logic_error);
  EXPECT_THROW(B8(bits, 9), std::out_of_range);
  EXPECT_THROW(B8(std::string("10x1")), std::invalid_argument);

  // to_string 重载族：非模板 char（默认 one='1'）与模板 <CharT> 默认实参。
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

  // 类型别名：每个 bitset 实例化各自嵌套 reference；_Base 选择与字宽无关的
  // N=0/8 情形。
  EXPECT_FALSE((cxx14::is_same<B8::reference, B65::reference>::value));
  EXPECT_TRUE((cxx14::is_same<B8::reference, Ref8>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::_Base_bitset<0>, B0>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::_Base_bitset<1>, B8>::value));
}

// 内部实现设施的运行期形状（字访问、hiword、data、空基类保护、位清零）。
TEST(BitsetTypeMember, InternalTypeMembersAndRuntimeShape)
{
  // _Base_bitset<2>：_M_w 公开可写；_M_getword 参数是「位位置」。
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

  // _Base_bitset<0>：无存储；非 const _M_getword 抛 out_of_range，
  // const 版与 hiword 恒 0。
  cxx14::_Base_bitset<0> base0;
  const cxx14::_Base_bitset<0>& cbase0 = base0;
  EXPECT_EQ(cbase0._M_getword(0), 0UL);
  EXPECT_EQ(cbase0._M_hiword(), 0UL);
  EXPECT_THROW(base0._M_getword(0), std::out_of_range);

  // bitset<8> 的基础行为；_M_w 的位与 to_ulong 一致。
  B8 b;
  b.set(0);
  b.set(3);
  EXPECT_EQ(b.to_ulong(), 0x09UL);
  EXPECT_EQ(b.count(), std::size_t(2));
  EXPECT_EQ(b._Find_first(), std::size_t(0));
  EXPECT_EQ(b._Find_next(0), std::size_t(3));
  EXPECT_EQ(b._Find_next(3), std::size_t(8));

  // bitset<65>：64 位值构造高位清零；N>64 的位不因值构造置位。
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

  // bitset<0>：空集语义（all/none 真空真，any 假，count 0）。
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

  // reference 代理：写位穿透原对象、代理间赋值拷贝位值、链式。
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

// hash 映射与 C++98 下的成员/模板形态（const 调用、相等对象同值、0 位恒 0）。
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

  // 成员函数 const 限定（C++98 以 const 引用实参验证可调用性）。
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
