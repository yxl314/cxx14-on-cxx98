// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 单元测试：1.1.3 属性轮 —— 特殊成员 / default / delete / 访问控制。
//
// 覆盖（docs/验证/1.1.3/bitset.md）：
//   1. `bitset` 隐式特殊成员：默认构造（零初始化）、拷贝构造/拷贝赋值
//      （独立副本）、析构；trivially copyable / standard layout（C++14 同形）；
//   2. `bitset::reference` 代理特殊成员：拷贝构造/拷贝赋值公开；默认构造
//      不可用；非 trivially copyable、standard layout；**`(bitset&, size_t)`
//      构造不公开（1.1.3 P0 修复：`is_constructible<reference, bitset&, size_t>`
//      与 C++14 std 同为 false）**；只能经 `operator[]` 获得；
//   3. `hash<bitset>` 特殊成员：默认构造/拷贝/const 调用；
//   4. explicit 构造边界：`const char*`/字符串构造可显式构造、不可隐式转换；
//   5. 公开扩展面：`_Find_first/_Find_next`（SGI 扩展）与 `_Unchecked_*`；
//   6. N=0 空集、数组、大位宽对象的拷贝/赋值/哈希。
//
// 否定形态（直接构造 reference、私有成员/私有基类访问、默认构造 reference、
// bool 隐式构造 reference）无法在 gtest 内表达，由桌面 tmp 探针锁定（§6）。
// 只经公开聚合头；无平台/编译器分支；纯 C++98。
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cstddef>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

// CONTRACT: bitset:1
// CONTRACT: bitset:2
TEST(BitsetSpecialMembers, DefaultCopyAssignAndLifetime)
{
  /* 默认构造：全零 */
  cxx14::bitset<8> zero;
  EXPECT_EQ(8u, zero.size());
  EXPECT_EQ(0u, zero.count());
  EXPECT_TRUE(zero.none());

  /* 拷贝构造：独立副本 */
  cxx14::bitset<8> source(bstest::u64_t(0xA5UL));
  cxx14::bitset<8> copied(source);
  EXPECT_EQ(source, copied);
  copied.reset(0);
  EXPECT_NE(source, copied);

  /* 拷贝赋值：独立副本；自赋值安全 */
  cxx14::bitset<8> assigned;
  assigned = source;
  EXPECT_EQ(source, assigned);
  assigned.flip();
  EXPECT_NE(source, assigned);
  assigned = assigned;              /* 自赋值安全：保持翻转后的值 */
  EXPECT_EQ(4u, assigned.count());
  EXPECT_NE(source, assigned);

  /* 数组与作用域生命周期 */
  cxx14::bitset<8> array[3];
  array[1] = source;
  EXPECT_EQ(source, array[1]);
  {
    cxx14::bitset<8> local(source);
    EXPECT_EQ(source, local);
  }
  EXPECT_EQ(source, array[1]);
}

// CONTRACT: bitset:1
TEST(BitsetSpecialMembers, BitsetSpecialMemberTraits)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef cxx14::bitset<0> empty_bitset;

  CXX14_EXPECT_TRAIT_TRUE((bool)cxx14::is_default_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_move_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_assignable<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_move_assignable<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_trivially_copyable<byte_bitset>::value);
  CXX14_EXPECT_TRAIT_TRUE((bool)cxx14::is_standard_layout<byte_bitset>::value);

  CXX14_EXPECT_TRAIT_TRUE((bool)cxx14::is_default_constructible<empty_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<empty_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_trivially_copyable<empty_bitset>::value);
  CXX14_EXPECT_TRAIT_TRUE((bool)cxx14::is_standard_layout<empty_bitset>::value);
}

// CONTRACT: bitset:14
// CONTRACT: bitset:19
TEST(BitsetSpecialMembers, ReferenceSpecialMemberTraits)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef cxx14::bitset<8>::reference reference;

  /* 默认构造不可用（private 未定义，C++14 同） */
  EXPECT_FALSE((bool)cxx14::is_default_constructible<reference>::value);

  /* 拷贝构造/拷贝赋值公开可用（代理可拷贝） */
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<reference>::value);
  EXPECT_TRUE((bool)cxx14::is_move_constructible<reference>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_assignable<reference>::value);
  EXPECT_TRUE((bool)cxx14::is_move_assignable<reference>::value);

  /* 代理非 trivially copyable（用户声明析构/赋值），standard layout */
  EXPECT_FALSE((bool)cxx14::is_trivially_copyable<reference>::value);
  CXX14_EXPECT_TRAIT_TRUE((bool)cxx14::is_standard_layout<reference>::value);

  /* 1.1.3 P0 回归：reference 的 (bitset&, size_t) 构造不公开（C++14 std 同） */
  typedef cxx14::is_constructible<reference, byte_bitset&, std::size_t>
      ctor_lvalue_ref;
  typedef cxx14::is_constructible<reference, const byte_bitset&, std::size_t>
      ctor_const_ref;
  EXPECT_FALSE((bool)ctor_lvalue_ref::value);
  EXPECT_FALSE((bool)ctor_const_ref::value);

  /* 代理与 bool 的单向转换：reference -> bool 可（隐式），bool -> reference 不可 */
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<bool, reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, bool>::value));
}

// CONTRACT: bitset:14
// CONTRACT: bitset:17
TEST(BitsetSpecialMembers, ReferenceCopyAndViewSemantics)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  /* 只能经 operator[] 获得代理；拷贝构造得到同一代理视图 */
  cxx14::bitset<8>::reference first = bits[1];
  cxx14::bitset<8>::reference second(first);
  EXPECT_TRUE(static_cast<bool>(second));
  second = false;
  EXPECT_FALSE(bits.test(1));        /* 视图共享：写经 second 反映到原 bitset */
  EXPECT_FALSE(static_cast<bool>(first));

  /* 代理间赋值是位值拷贝，不重绑定：源位清除后目标保持 */
  bits.set(1);
  cxx14::bitset<8>::reference target = bits[5];
  target = first;                    /* first 指向 bit1 = 1 */
  EXPECT_TRUE(bits.test(5));
  bits.reset(1);
  EXPECT_TRUE(bits.test(5));

  /* const 代理可拷贝、可读 */
  const cxx14::bitset<8>::reference copied = bits[5];
  EXPECT_TRUE(static_cast<bool>(copied));
}

// CONTRACT: bitset:16
// CONTRACT: bitset:18
// CONTRACT: bitset:20
TEST(BitsetSpecialMembers, ReferencePublicOperations)
{
  cxx14::bitset<8> bits;
  (bits[0] = true) = false;
  EXPECT_FALSE(bits.test(0));
  bits[1] = bits[2] = true;
  EXPECT_TRUE(bits.test(1));
  EXPECT_TRUE(bits.test(2));
  (bits[3].flip()).flip();
  EXPECT_FALSE(bits.test(3));
  bits[4].flip();
  EXPECT_TRUE(bits.test(4));
  EXPECT_TRUE(~bits[0]);
  EXPECT_FALSE(~bits[1]);
  bool value = bits[1];
  EXPECT_TRUE(value);
  EXPECT_TRUE(static_cast<bool>(bits[4]));
}

// CONTRACT: bitset:51
// CONTRACT: bitset:52
TEST(BitsetSpecialMembers, HashSpecialMembers)
{
  cxx14::hash< cxx14::bitset<8> > hasher;
  const cxx14::hash< cxx14::bitset<8> > const_hasher = cxx14::hash< cxx14::bitset<8> >();
  cxx14::hash< cxx14::bitset<8> > copied(hasher);
  cxx14::hash< cxx14::bitset<8> > assigned;
  assigned = hasher;

  const cxx14::bitset<8> value(bstest::u64_t(0xA5UL));
  EXPECT_EQ(hasher(value), copied(value));
  EXPECT_EQ(hasher(value), assigned(value));
  EXPECT_EQ(hasher(value), const_hasher(value));

  /* hash 特殊成员属性 */
  EXPECT_TRUE((bool)cxx14::is_default_constructible<
              cxx14::hash< cxx14::bitset<8> > >::value);
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<
              cxx14::hash< cxx14::bitset<8> > >::value);
  EXPECT_TRUE((bool)cxx14::is_trivially_copyable<
              cxx14::hash< cxx14::bitset<8> > >::value);
}

// CONTRACT: bitset:1
// CONTRACT: bitset:2
TEST(BitsetSpecialMembers, ZeroWidthAndLargeBitsetCopy)
{
  /* N=0 空集：默认构造/拷贝/赋值/哈希 */
  cxx14::bitset<0> empty;
  cxx14::bitset<0> empty_copy(empty);
  cxx14::bitset<0> empty_assigned;
  empty_assigned = empty;
  EXPECT_EQ(0u, empty.size());
  EXPECT_TRUE(empty.none());
  EXPECT_EQ(empty, empty_copy);
  EXPECT_EQ(empty, empty_assigned);
  cxx14::hash< cxx14::bitset<0> > empty_hash;
  EXPECT_EQ(0u, empty_hash(empty));

  /* N=100 跨字对象：拷贝/赋值/比较/哈希 */
  cxx14::bitset<100> wide;
  wide.set(0);
  wide.set(64);
  wide.set(99);
  cxx14::bitset<100> wide_copy(wide);
  cxx14::bitset<100> wide_assigned;
  wide_assigned = wide;
  EXPECT_EQ(wide, wide_copy);
  EXPECT_EQ(wide, wide_assigned);
  EXPECT_EQ(3u, wide_copy.count());
  cxx14::hash< cxx14::bitset<100> > wide_hash;
  EXPECT_EQ(wide_hash(wide), wide_hash(wide_copy));
  cxx14::bitset<100> not_wide = ~wide;
  EXPECT_NE(wide, not_wide);
}

// CONTRACT: bitset:4
// CONTRACT: bitset:7
TEST(BitsetSpecialMembers, ExplicitConstructionBoundary)
{
  typedef cxx14::bitset<8> byte_bitset;
  /* 字符串/字符数组可显式构造，但不可隐式转换（explicit 构造） */
  typedef cxx14::is_constructible<byte_bitset, const char*> ctor_from_cstr;
  typedef cxx14::is_constructible<byte_bitset, const std::string&>
      ctor_from_string;
  typedef cxx14::is_convertible<const char*, byte_bitset> conv_from_cstr;
  typedef cxx14::is_convertible<const std::string&, byte_bitset>
      conv_from_string;
  typedef cxx14::is_convertible<bstest::u64_t, byte_bitset> conv_from_u64;
  CXX14_EXPECT_TRAIT_TRUE((bool)ctor_from_cstr::value);
  CXX14_EXPECT_TRAIT_TRUE((bool)ctor_from_string::value);
  EXPECT_FALSE((bool)conv_from_cstr::value);
  EXPECT_FALSE((bool)conv_from_string::value);
  /* uint64 值构造在 C++14 非 explicit（可隐式转换） */
  EXPECT_TRUE((bool)conv_from_u64::value);
  const char* literal = "10101010";
  const byte_bitset from_literal(literal);
  EXPECT_EQ(0xAAUL, from_literal.to_ulong());
}

// CONTRACT: bitset:53
// CONTRACT: bitset:54
TEST(BitsetSpecialMembers, PublicExtensionSurface)
{
  /* SGI 扩展与 _Unchecked_* 为公开扩展面（GCC 6.4 同；契约 #53/#54 B 行） */
  cxx14::bitset<100> bits;
  bits._Unchecked_set(3);
  bits._Unchecked_set(64, 1);
  bits._Unchecked_set(70, 0);
  EXPECT_TRUE(bits._Unchecked_test(3));
  EXPECT_TRUE(bits._Unchecked_test(64));
  EXPECT_FALSE(bits._Unchecked_test(70));
  EXPECT_EQ(3u, bits._Find_first());
  EXPECT_EQ(64u, bits._Find_next(3));
  EXPECT_EQ(100u, bits._Find_next(64));
  bits._Unchecked_reset(3);
  EXPECT_FALSE(bits._Unchecked_test(3));
  EXPECT_EQ(64u, bits._Find_first());
  bits._Unchecked_flip(65);
  EXPECT_TRUE(bits._Unchecked_test(65));
  EXPECT_EQ(65u, bits._Find_next(64));
}
