// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 迁移] 自 tests/unit/bitset/special_members_test.cpp 迁出的 C++14 精确类类型 trait / 特殊成员测试；
// 仅在现代 C++14 标准模式下构建运行（旧 C++98 编译器不注册）。
//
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
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

// CONTRACT: bitset:1
TEST(BitsetSpecialMembers, BitsetSpecialMemberTraits)
{
  typedef cxx14::bitset<8> byte_bitset;
  typedef cxx14::bitset<0> empty_bitset;

  EXPECT_TRUE((bool)cxx14::is_default_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_move_constructible<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_assignable<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_move_assignable<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_trivially_copyable<byte_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_standard_layout<byte_bitset>::value);

  EXPECT_TRUE((bool)cxx14::is_default_constructible<empty_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_copy_constructible<empty_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_trivially_copyable<empty_bitset>::value);
  EXPECT_TRUE((bool)cxx14::is_standard_layout<empty_bitset>::value);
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
  EXPECT_TRUE((bool)cxx14::is_standard_layout<reference>::value);

  /* 1.1.3 P0 回归：reference 的 (bitset&, size_t) 构造不公开（C++14 std 同） */
  typedef cxx14::is_constructible<reference, byte_bitset&, cxx14::size_t>
      ctor_lvalue_ref;
  typedef cxx14::is_constructible<reference, const byte_bitset&, cxx14::size_t>
      ctor_const_ref;
  EXPECT_FALSE((bool)ctor_lvalue_ref::value);
  EXPECT_FALSE((bool)ctor_const_ref::value);

  /* 代理与 bool 的单向转换：reference -> bool 可（隐式），bool -> reference 不可 */
  EXPECT_TRUE(((bool)cxx14::is_convertible<reference, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<bool, reference>::value));
  EXPECT_FALSE(((bool)cxx14::is_constructible<reference, bool>::value));
}

// CONTRACT: bitset:4
// CONTRACT: bitset:7
TEST(BitsetSpecialMembers, ExplicitConstructionBoundary)
{
  typedef cxx14::bitset<8> byte_bitset;
  /* 字符串/字符数组可显式构造，但不可隐式转换（explicit 构造） */
  typedef cxx14::is_constructible<byte_bitset, const char*> ctor_from_cstr;
  typedef cxx14::is_constructible<byte_bitset, const bstest::string&>
      ctor_from_string;
  typedef cxx14::is_convertible<const char*, byte_bitset> conv_from_cstr;
  typedef cxx14::is_convertible<const bstest::string&, byte_bitset>
      conv_from_string;
  typedef cxx14::is_convertible<bstest::u64_t, byte_bitset> conv_from_u64;
  EXPECT_TRUE((bool)ctor_from_cstr::value);
  EXPECT_TRUE((bool)ctor_from_string::value);
  EXPECT_FALSE((bool)conv_from_cstr::value);
  EXPECT_FALSE((bool)conv_from_string::value);
  /* uint64 值构造在 C++14 非 explicit（可隐式转换） */
  EXPECT_TRUE((bool)conv_from_u64::value);
  const char* literal = "10101010";
  const byte_bitset from_literal(literal);
  EXPECT_EQ(0xAAUL, from_literal.to_ulong());
}
