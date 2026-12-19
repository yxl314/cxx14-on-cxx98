// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint 单元测试 · 1.1.4 属性轮：explicit / safe-bool / 隐式转换 / move-only
//
// 契约行：cxx14:18（`<cxx14/cstdint.hpp>` 定宽整型公开面）。
//
// 覆盖维度（接口属性审查范围 §2.1 / §2.6 / §2.12）：
//   1. explicit：cstdint 无类/构造/转换运算符（结构面 N/A）；28 别名与宿主
//      typedef 同型 → 标准隐式转换（整型提升/算术/浮点/枚举/指针）与宿主一致；
//   2. safe-bool：无用户 bool 转换对象；整型→bool 为语言标准隐式转换（零假/非零真）；
//   3. 隐式转换：28 别名重载决议与宿主同；is_convertible 边界（指针↔整数仅显式、
//      nullptr/有作用域枚举不可隐式转整数、类无转换运算符）；值/浮点/枚举/char/bool
//      隐式转换与宿主同值；
//   4. move-only：28 别名均为可拷贝可移动标量（trivially copyable / standard layout），
//      无 move-only 类型、无用户析构；
//   5. 宏：INT*_C/UINT*_C/INTMAX_C/UINTMAX_C 宽度与目标类型一致；INT32/64/MAX 与
//      UINT32/64/MAX 的符号性；MIN/MAX/SIZE_MAX/PTRDIFF_* 宽度与符号。
//
// 本测试只含公开头 <cxx14/cstdint.hpp>、<cxx14/cstddef.hpp>、<cxx14/type_traits/type_traits.hpp>
// 与宿主 <stdint.h>（作同型参照）；纯 C++98，无平台/编译器分支；平台无关断言
// （不写死 LP64/LLP64 的 long 宽度与 fast 族类型）。

#include <gtest/gtest.h>

#include <cstddef>
#include <stdint.h>

#include <cxx14/cstdint.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

/* 重载决议探针：每个内建整型/浮点/布尔一个重载，返回唯一编号 */
int pick(bool) { return 1; }
int pick(char) { return 2; }
int pick(signed char) { return 3; }
int pick(unsigned char) { return 4; }
int pick(short) { return 5; }
int pick(unsigned short) { return 6; }
int pick(int) { return 7; }
int pick(unsigned) { return 8; }
/* 64 位重载用 cxx14 定宽类型拼写：LP64 下即 long/unsigned long，LLP64
   （MSVC）下即 long long/unsigned long long；覆盖两种数据模型且 C++98 无
   `long long` 词法。 */
int pick(cxx14::int64_t) { return 11; }
int pick(cxx14::uint64_t) { return 12; }
int pick(float) { return 13; }
int pick(double) { return 14; }
int pick(long double) { return 15; }

/* 未被上面显式列出的整型（不同数据模型下的 long / long long 及其别名）
   由函数模板精确匹配兜底：避免 64 位类型经转换落入 int/long/... 多重候选
   产生歧义；两侧同型必选中同一重载或同一模板实例。 */
template <typename T>
int pick(T) { return 16; }

/* 有/无符号探针：以表达式自身类型比较 -1 与 1（避免 sizeof/平台分支与
   unsigned 常量比较告警；unsigned char/short 亦不因整型提升误判为有符号） */
template <typename T>
bool type_is_signed(T)
{
  const T minus_one = T(-1);
  const T one = T(1);
  return minus_one < one;
}

enum unscoped_enum { ENUM_A = 1 };
struct no_conversion { };

/* 逐别名检查放在匿名命名空间模板函数中（断言以 EXPECT_* 直接写出），
   由各 TEST 显式展开；不使用含断言的测试宏。 */
template <typename C, typename H>
void check_same_alias()
{
  EXPECT_TRUE(((bool)cxx14::is_same<C, H>::value));
}

template <typename C, typename H>
void check_pick_alias()
{
  EXPECT_EQ(pick(C()), pick(H()));
}

template <typename C, typename H>
void check_conv_from_host_alias()
{
  EXPECT_EQ(((bool)cxx14::is_convertible<int, C>::value),
            ((bool)cxx14::is_convertible<int, H>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<double, C>::value),
            ((bool)cxx14::is_convertible<double, H>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<void*, C>::value),
            ((bool)cxx14::is_convertible<void*, H>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<C, double>::value),
            ((bool)cxx14::is_convertible<H, double>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<C, bool>::value),
            ((bool)cxx14::is_convertible<H, bool>::value));
  EXPECT_EQ(((bool)cxx14::is_convertible<C, void*>::value),
            ((bool)cxx14::is_convertible<H, void*>::value));
}

template <typename C, typename H>
void check_bool_alias()
{
  const C zero = C(0);
  const C one = C(1);
  bool bz = zero;
  bool bo = one;
  EXPECT_FALSE(bz);
  EXPECT_TRUE(bo);
  EXPECT_TRUE(!zero);
  EXPECT_FALSE(!one);
  EXPECT_FALSE(zero && one);
  EXPECT_TRUE(zero || one);
  EXPECT_EQ(2, zero ? 1 : 2);
  EXPECT_EQ(1, one ? 1 : 2);
  const H host_minus_one = H(-1);
  const H host_one = H(1);
  EXPECT_EQ(static_cast<int>(type_is_signed(zero)),
            static_cast<int>(host_minus_one < host_one));
}

template <typename C>
void check_scalar_alias()
{
  EXPECT_TRUE(((bool)cxx14::is_copy_constructible<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_copy_assignable<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_move_constructible<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_move_assignable<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_trivially_copyable<C>::value));
  EXPECT_TRUE(((bool)cxx14::is_standard_layout<C>::value));
  EXPECT_FALSE(((bool)cxx14::is_class<C>::value));
  EXPECT_FALSE(((bool)cxx14::is_enum<C>::value));
}

} // namespace

// CONTRACT: cxx14:18
TEST(CstdintConversion, AliasesAreHostTypesAndOverloadResolutionMatches)
{
  /* 28 别名与宿主 <stdint.h> typedef 同型（宿主即 std 定宽类型来源） */
  check_same_alias<cxx14::int8_t, ::int8_t>();
  check_same_alias<cxx14::int16_t, ::int16_t>();
  check_same_alias<cxx14::int32_t, ::int32_t>();
  check_same_alias<cxx14::int64_t, ::int64_t>();
  check_same_alias<cxx14::uint8_t, ::uint8_t>();
  check_same_alias<cxx14::uint16_t, ::uint16_t>();
  check_same_alias<cxx14::uint32_t, ::uint32_t>();
  check_same_alias<cxx14::uint64_t, ::uint64_t>();
  check_same_alias<cxx14::int_least8_t, ::int_least8_t>();
  check_same_alias<cxx14::int_least16_t, ::int_least16_t>();
  check_same_alias<cxx14::int_least32_t, ::int_least32_t>();
  check_same_alias<cxx14::int_least64_t, ::int_least64_t>();
  check_same_alias<cxx14::uint_least8_t, ::uint_least8_t>();
  check_same_alias<cxx14::uint_least16_t, ::uint_least16_t>();
  check_same_alias<cxx14::uint_least32_t, ::uint_least32_t>();
  check_same_alias<cxx14::uint_least64_t, ::uint_least64_t>();
  check_same_alias<cxx14::int_fast8_t, ::int_fast8_t>();
  check_same_alias<cxx14::int_fast16_t, ::int_fast16_t>();
  check_same_alias<cxx14::int_fast32_t, ::int_fast32_t>();
  check_same_alias<cxx14::int_fast64_t, ::int_fast64_t>();
  check_same_alias<cxx14::uint_fast8_t, ::uint_fast8_t>();
  check_same_alias<cxx14::uint_fast16_t, ::uint_fast16_t>();
  check_same_alias<cxx14::uint_fast32_t, ::uint_fast32_t>();
  check_same_alias<cxx14::uint_fast64_t, ::uint_fast64_t>();
  check_same_alias<cxx14::intptr_t, ::intptr_t>();
  check_same_alias<cxx14::uintptr_t, ::uintptr_t>();
  check_same_alias<cxx14::intmax_t, ::intmax_t>();
  check_same_alias<cxx14::uintmax_t, ::uintmax_t>();

  /* 重载决议：cxx14 别名与宿主同名 typedef 选中同一重载（隐式转换等级一致） */
  check_pick_alias<cxx14::int8_t, ::int8_t>();
  check_pick_alias<cxx14::int16_t, ::int16_t>();
  check_pick_alias<cxx14::int32_t, ::int32_t>();
  check_pick_alias<cxx14::int64_t, ::int64_t>();
  check_pick_alias<cxx14::uint8_t, ::uint8_t>();
  check_pick_alias<cxx14::uint16_t, ::uint16_t>();
  check_pick_alias<cxx14::uint32_t, ::uint32_t>();
  check_pick_alias<cxx14::uint64_t, ::uint64_t>();
  check_pick_alias<cxx14::int_least8_t, ::int_least8_t>();
  check_pick_alias<cxx14::int_least16_t, ::int_least16_t>();
  check_pick_alias<cxx14::int_least32_t, ::int_least32_t>();
  check_pick_alias<cxx14::int_least64_t, ::int_least64_t>();
  check_pick_alias<cxx14::uint_least8_t, ::uint_least8_t>();
  check_pick_alias<cxx14::uint_least16_t, ::uint_least16_t>();
  check_pick_alias<cxx14::uint_least32_t, ::uint_least32_t>();
  check_pick_alias<cxx14::uint_least64_t, ::uint_least64_t>();
  check_pick_alias<cxx14::int_fast8_t, ::int_fast8_t>();
  check_pick_alias<cxx14::int_fast16_t, ::int_fast16_t>();
  check_pick_alias<cxx14::int_fast32_t, ::int_fast32_t>();
  check_pick_alias<cxx14::int_fast64_t, ::int_fast64_t>();
  check_pick_alias<cxx14::uint_fast8_t, ::uint_fast8_t>();
  check_pick_alias<cxx14::uint_fast16_t, ::uint_fast16_t>();
  check_pick_alias<cxx14::uint_fast32_t, ::uint_fast32_t>();
  check_pick_alias<cxx14::uint_fast64_t, ::uint_fast64_t>();
  check_pick_alias<cxx14::intptr_t, ::intptr_t>();
  check_pick_alias<cxx14::uintptr_t, ::uintptr_t>();
  check_pick_alias<cxx14::intmax_t, ::intmax_t>();
  check_pick_alias<cxx14::uintmax_t, ::uintmax_t>();

  /* 整型提升：cxx14 别名提升结果与宿主同名类型一致（uint8_t/int16_t → int 等） */
  EXPECT_EQ(pick(+cxx14::int8_t(0)), pick(+(::int8_t)0));
  EXPECT_EQ(pick(+cxx14::uint8_t(0)), pick(+(::uint8_t)0));
  EXPECT_EQ(pick(+cxx14::int16_t(0)), pick(+(::int16_t)0));
  EXPECT_EQ(pick(+cxx14::uint16_t(0)), pick(+(::uint16_t)0));
  EXPECT_EQ(pick(+cxx14::int32_t(0)), pick(+(::int32_t)0));
  EXPECT_EQ(pick(+cxx14::uint32_t(0)), pick(+(::uint32_t)0));
  EXPECT_EQ(pick(+cxx14::int64_t(0)), pick(+(::int64_t)0));
  EXPECT_EQ(pick(+cxx14::uint64_t(0)), pick(+(::uint64_t)0));
  EXPECT_EQ(pick(+cxx14::int_fast16_t(0)), pick(+(::int_fast16_t)0));
  EXPECT_EQ(pick(+cxx14::uint_fast32_t(0)), pick(+(::uint_fast32_t)0));

  /* 探针表自检（含 bool/char/浮点与 64 位重载） */
  EXPECT_EQ(1, pick(true));
  EXPECT_EQ(2, pick('a'));
  EXPECT_EQ(11, pick(cxx14::int64_t(1)));
  EXPECT_EQ(12, pick(cxx14::uint64_t(1)));
  EXPECT_EQ(13, pick(1.5f));
  EXPECT_EQ(14, pick(1.5));
  EXPECT_EQ(15, pick(1.5L));
}

// CONTRACT: cxx14:18
TEST(CstdintConversion, ImplicitConversionBoundaries)
{
  /* 整型↔整型/浮点/布尔/字符：标准隐式转换均允许 */
  EXPECT_TRUE(((bool)cxx14::is_convertible<int, cxx14::int8_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<int, cxx14::uint64_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<double, cxx14::int64_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::int64_t, double>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::uint64_t,
                                          cxx14::int32_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<bool, cxx14::uint8_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<char, cxx14::int32_t>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::int32_t, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::uint64_t, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<double, bool>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<unscoped_enum,
                                          cxx14::int32_t>::value));

  /* 指针↔整数：仅显式（reinterpret_cast/C 风格）；隐式转换均不允许 */
  EXPECT_FALSE(((bool)cxx14::is_convertible<void*, cxx14::intptr_t>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<void*, cxx14::uintptr_t>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::intptr_t, void*>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::uintptr_t, void*>::value));
  EXPECT_TRUE(((bool)cxx14::is_convertible<cxx14::intptr_t,
                                          cxx14::uintptr_t>::value));
  /* 指针→bool 是标准隐式转换；整数→指针不是 */
  EXPECT_TRUE(((bool)cxx14::is_convertible<void*, bool>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::intptr_t, int*>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<int, int*>::value));
  /* 无转换运算符的类、非零整数变量、nullptr 均不可隐式转整数 */
  EXPECT_FALSE(((bool)cxx14::is_convertible<no_conversion,
                                           cxx14::int32_t>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::int32_t,
                                           no_conversion>::value));
  EXPECT_FALSE(((bool)cxx14::is_convertible<cxx14::int32_t,
                                           unscoped_enum>::value));

  /* 与宿主同名类型逐项对拍（选代表源/目标） */
  check_conv_from_host_alias<cxx14::int8_t, ::int8_t>();
  check_conv_from_host_alias<cxx14::int16_t, ::int16_t>();
  check_conv_from_host_alias<cxx14::int32_t, ::int32_t>();
  check_conv_from_host_alias<cxx14::int64_t, ::int64_t>();
  check_conv_from_host_alias<cxx14::uint8_t, ::uint8_t>();
  check_conv_from_host_alias<cxx14::uint16_t, ::uint16_t>();
  check_conv_from_host_alias<cxx14::uint32_t, ::uint32_t>();
  check_conv_from_host_alias<cxx14::uint64_t, ::uint64_t>();
  check_conv_from_host_alias<cxx14::int_least8_t, ::int_least8_t>();
  check_conv_from_host_alias<cxx14::int_least16_t, ::int_least16_t>();
  check_conv_from_host_alias<cxx14::int_least32_t, ::int_least32_t>();
  check_conv_from_host_alias<cxx14::int_least64_t, ::int_least64_t>();
  check_conv_from_host_alias<cxx14::uint_least8_t, ::uint_least8_t>();
  check_conv_from_host_alias<cxx14::uint_least16_t, ::uint_least16_t>();
  check_conv_from_host_alias<cxx14::uint_least32_t, ::uint_least32_t>();
  check_conv_from_host_alias<cxx14::uint_least64_t, ::uint_least64_t>();
  check_conv_from_host_alias<cxx14::int_fast8_t, ::int_fast8_t>();
  check_conv_from_host_alias<cxx14::int_fast16_t, ::int_fast16_t>();
  check_conv_from_host_alias<cxx14::int_fast32_t, ::int_fast32_t>();
  check_conv_from_host_alias<cxx14::int_fast64_t, ::int_fast64_t>();
  check_conv_from_host_alias<cxx14::uint_fast8_t, ::uint_fast8_t>();
  check_conv_from_host_alias<cxx14::uint_fast16_t, ::uint_fast16_t>();
  check_conv_from_host_alias<cxx14::uint_fast32_t, ::uint_fast32_t>();
  check_conv_from_host_alias<cxx14::uint_fast64_t, ::uint_fast64_t>();
  check_conv_from_host_alias<cxx14::intptr_t, ::intptr_t>();
  check_conv_from_host_alias<cxx14::uintptr_t, ::uintptr_t>();
  check_conv_from_host_alias<cxx14::intmax_t, ::intmax_t>();
  check_conv_from_host_alias<cxx14::uintmax_t, ::uintmax_t>();
}

// CONTRACT: cxx14:18
TEST(CstdintConversion, ImplicitValuesMatchHost)
{
  /* 隐式标准转换的值语义与宿主同型同值（无库级 explicit 限制） */
  const double one_point_nine = 1.9;  /* 经变量走标准转换，避免字面量直转告警 */
  const cxx14::int32_t i_from_double = one_point_nine;  /* 浮点→整型截断 */
  const ::int32_t host_i = one_point_nine;
  EXPECT_EQ(host_i, i_from_double);
  EXPECT_EQ(1, i_from_double);

  const cxx14::int64_t l_from_int = 5;
  EXPECT_EQ(5, static_cast<int>(l_from_int));
  const cxx14::int32_t c_from_char = 'A';
  EXPECT_EQ(65, c_from_char);
  const cxx14::int32_t b_from_bool = true;
  EXPECT_EQ(1, b_from_bool);
  const cxx14::uint8_t u_from_int = 7;
  EXPECT_EQ(7u, static_cast<unsigned>(u_from_int));
  const double d_from_i64 = cxx14::int64_t(5);
  EXPECT_EQ(5.0, d_from_i64);

  /* 有符号/无符号混合算术：结果类型与宿主一致（按值比较） */
  const cxx14::int8_t a8 = -5;
  const cxx14::uint8_t b8 = 250;
  const ::int8_t host_a8 = -5;
  const ::uint8_t host_b8 = 250;
  EXPECT_EQ(static_cast<int>(host_a8 + host_b8),
            static_cast<int>(a8 + b8));
  EXPECT_EQ(245, static_cast<int>(a8 + b8));

  /* 枚举→整数隐式转换 */
  const cxx14::int32_t e = ENUM_A;
  EXPECT_EQ(1, e);

  /* 显式（指针↔整数）：reinterpret_cast 往返 */
  int object = 42;
  const cxx14::intptr_t ip = reinterpret_cast<cxx14::intptr_t>(&object);
  const cxx14::uintptr_t up = reinterpret_cast<cxx14::uintptr_t>(&object);
  int* from_ip = reinterpret_cast<int*>(ip);
  int* from_up = reinterpret_cast<int*>(up);
  EXPECT_EQ(&object, from_ip);
  EXPECT_EQ(&object, from_up);
  EXPECT_EQ(42, *from_ip);
  EXPECT_EQ(static_cast<cxx14::uintptr_t>(ip), up);
}

// CONTRACT: cxx14:18
TEST(CstdintConversion, BoolConversionsAreStandardImplicit)
{
  /* 整型→bool：零为假、非零为真（语言标准隐式转换；cstdint 无 safe-bool 对象） */
  check_bool_alias<cxx14::int8_t, ::int8_t>();
  check_bool_alias<cxx14::int16_t, ::int16_t>();
  check_bool_alias<cxx14::int32_t, ::int32_t>();
  check_bool_alias<cxx14::int64_t, ::int64_t>();
  check_bool_alias<cxx14::uint8_t, ::uint8_t>();
  check_bool_alias<cxx14::uint16_t, ::uint16_t>();
  check_bool_alias<cxx14::uint32_t, ::uint32_t>();
  check_bool_alias<cxx14::uint64_t, ::uint64_t>();
  check_bool_alias<cxx14::int_least8_t, ::int_least8_t>();
  check_bool_alias<cxx14::int_least16_t, ::int_least16_t>();
  check_bool_alias<cxx14::int_least32_t, ::int_least32_t>();
  check_bool_alias<cxx14::int_least64_t, ::int_least64_t>();
  check_bool_alias<cxx14::uint_least8_t, ::uint_least8_t>();
  check_bool_alias<cxx14::uint_least16_t, ::uint_least16_t>();
  check_bool_alias<cxx14::uint_least32_t, ::uint_least32_t>();
  check_bool_alias<cxx14::uint_least64_t, ::uint_least64_t>();
  check_bool_alias<cxx14::int_fast8_t, ::int_fast8_t>();
  check_bool_alias<cxx14::int_fast16_t, ::int_fast16_t>();
  check_bool_alias<cxx14::int_fast32_t, ::int_fast32_t>();
  check_bool_alias<cxx14::int_fast64_t, ::int_fast64_t>();
  check_bool_alias<cxx14::uint_fast8_t, ::uint_fast8_t>();
  check_bool_alias<cxx14::uint_fast16_t, ::uint_fast16_t>();
  check_bool_alias<cxx14::uint_fast32_t, ::uint_fast32_t>();
  check_bool_alias<cxx14::uint_fast64_t, ::uint_fast64_t>();
  check_bool_alias<cxx14::intptr_t, ::intptr_t>();
  check_bool_alias<cxx14::uintptr_t, ::uintptr_t>();
  check_bool_alias<cxx14::intmax_t, ::intmax_t>();
  check_bool_alias<cxx14::uintmax_t, ::uintmax_t>();

  /* 指针→bool：空指针假、非空真；无用户 safe-bool 类型 */
  int object = 1;
  int* non_null = &object;
  int* null_ptr = 0;
  const bool bp = non_null;
  const bool bn = null_ptr;
  EXPECT_TRUE(bp);
  EXPECT_FALSE(bn);
}

// CONTRACT: cxx14:18
TEST(CstdintConversion, PointerIntegerAndMacroWidths)
{
  /* 指针宽度族：sizeof 与 void* 一致；极限宏宽度与类型一致 */
  EXPECT_EQ(sizeof(void*), sizeof(cxx14::intptr_t));
  EXPECT_EQ(sizeof(void*), sizeof(cxx14::uintptr_t));
  EXPECT_EQ(sizeof(cxx14::intptr_t), sizeof(INTPTR_MAX));
  EXPECT_EQ(sizeof(cxx14::intptr_t), sizeof(INTPTR_MIN));
  EXPECT_EQ(sizeof(cxx14::uintptr_t), sizeof(UINTPTR_MAX));
  EXPECT_TRUE(type_is_signed(INTPTR_MAX));
  EXPECT_FALSE(type_is_signed(UINTPTR_MAX));

  /* 最大宽度族 */
  EXPECT_TRUE(sizeof(cxx14::intmax_t) >= 8);
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(INTMAX_MAX));
  EXPECT_EQ(sizeof(cxx14::uintmax_t), sizeof(UINTMAX_MAX));
  EXPECT_TRUE(type_is_signed(INTMAX_MAX));
  EXPECT_FALSE(type_is_signed(UINTMAX_MAX));

  /* 尺寸/差值域宏（cstddef 跨模块） */
  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(SIZE_MAX));
  EXPECT_EQ(sizeof(cxx14::ptrdiff_t), sizeof(PTRDIFF_MAX));
  EXPECT_EQ(sizeof(cxx14::ptrdiff_t), sizeof(PTRDIFF_MIN));
  EXPECT_TRUE(type_is_signed(PTRDIFF_MAX));
  EXPECT_FALSE(type_is_signed(SIZE_MAX));
  EXPECT_TRUE(PTRDIFF_MIN < 0);
}

// CONTRACT: cxx14:18
TEST(CstdintConversion, ConstantMacroTypesAndValues)
{
  /* 常量构造宏：值与宽度；32/64/max 的符号性与 least/max 目标类型一致 */
  EXPECT_EQ(1, static_cast<int>(INT8_C(1)));
  EXPECT_EQ(1, static_cast<int>(INT16_C(1)));
  EXPECT_EQ(1, static_cast<int>(INT32_C(1)));
  EXPECT_EQ(1, static_cast<cxx14::int64_t>(INT64_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT8_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT16_C(1)));
  EXPECT_EQ(1u, static_cast<unsigned>(UINT32_C(1)));
  EXPECT_EQ(cxx14::uint64_t(1), static_cast<cxx14::uint64_t>(UINT64_C(1)));
  EXPECT_EQ(1, static_cast<cxx14::int64_t>(INTMAX_C(1)));
  EXPECT_EQ(cxx14::uint64_t(1), static_cast<cxx14::uint64_t>(UINTMAX_C(1)));

  /* 宽度：8/16 常量宿主为 int（≥ 目标宽度）；32/64/max 与目标类型同宽 */
  EXPECT_TRUE(sizeof(INT8_C(1)) >= sizeof(cxx14::int_least8_t));
  EXPECT_TRUE(sizeof(INT16_C(1)) >= sizeof(cxx14::int_least16_t));
  EXPECT_TRUE(sizeof(UINT8_C(1)) >= sizeof(cxx14::uint_least8_t));
  EXPECT_TRUE(sizeof(UINT16_C(1)) >= sizeof(cxx14::uint_least16_t));
  EXPECT_EQ(sizeof(cxx14::int_least32_t), sizeof(INT32_C(1)));
  EXPECT_EQ(sizeof(cxx14::uint_least32_t), sizeof(UINT32_C(1)));
  EXPECT_EQ(sizeof(cxx14::int_least64_t), sizeof(INT64_C(1)));
  EXPECT_EQ(sizeof(cxx14::uint_least64_t), sizeof(UINT64_C(1)));
  EXPECT_EQ(sizeof(cxx14::intmax_t), sizeof(INTMAX_C(1)));
  EXPECT_EQ(sizeof(cxx14::uintmax_t), sizeof(UINTMAX_C(1)));

  /* 32/64/max 常量符号性（8/16 宿主展开为 int，符号性随宿主，不作强断言） */
  EXPECT_TRUE(type_is_signed(INT32_C(1)));
  EXPECT_FALSE(type_is_signed(UINT32_C(1)));
  EXPECT_TRUE(type_is_signed(INT64_C(1)));
  EXPECT_FALSE(type_is_signed(UINT64_C(1)));
  EXPECT_TRUE(type_is_signed(INTMAX_C(1)));
  EXPECT_FALSE(type_is_signed(UINTMAX_C(1)));

  /* 极值宏代表性值（精确宽度/least/fast/ptr/max 的二进制补码边界） */
  EXPECT_EQ(-128, static_cast<int>(INT8_MIN));
  EXPECT_EQ(127, static_cast<int>(INT8_MAX));
  EXPECT_EQ(255u, static_cast<unsigned>(UINT8_MAX));
  EXPECT_EQ(32767, static_cast<int>(INT16_MAX));
  EXPECT_EQ(65535u, static_cast<unsigned>(UINT16_MAX));
  EXPECT_EQ(2147483647, INT32_MAX);
  EXPECT_EQ(4294967295u, UINT32_MAX);
  EXPECT_EQ(static_cast<cxx14::int64_t>(cxx14::uint64_t(-1) / 2), INT64_MAX);
  EXPECT_EQ(cxx14::uint64_t(-1), UINT64_MAX);
  EXPECT_EQ(static_cast<cxx14::int64_t>(INT64_MIN), -INT64_MAX - 1);
  EXPECT_EQ(static_cast<cxx14::int64_t>(INTMAX_MIN), -INTMAX_MAX - 1);
  EXPECT_EQ(static_cast<cxx14::uint64_t>(UINTMAX_MAX), UINT64_MAX);
}

// CONTRACT: cxx14:18
TEST(CstdintConversion, MoveOnlyNotApplicableToScalarAliases)
{
  /* 28 别名均为可拷贝可移动标量：trivially copyable / standard layout / 非类 */
  check_scalar_alias<cxx14::int8_t>();
  check_scalar_alias<cxx14::int16_t>();
  check_scalar_alias<cxx14::int32_t>();
  check_scalar_alias<cxx14::int64_t>();
  check_scalar_alias<cxx14::uint8_t>();
  check_scalar_alias<cxx14::uint16_t>();
  check_scalar_alias<cxx14::uint32_t>();
  check_scalar_alias<cxx14::uint64_t>();
  check_scalar_alias<cxx14::int_least8_t>();
  check_scalar_alias<cxx14::int_least16_t>();
  check_scalar_alias<cxx14::int_least32_t>();
  check_scalar_alias<cxx14::int_least64_t>();
  check_scalar_alias<cxx14::uint_least8_t>();
  check_scalar_alias<cxx14::uint_least16_t>();
  check_scalar_alias<cxx14::uint_least32_t>();
  check_scalar_alias<cxx14::uint_least64_t>();
  check_scalar_alias<cxx14::int_fast8_t>();
  check_scalar_alias<cxx14::int_fast16_t>();
  check_scalar_alias<cxx14::int_fast32_t>();
  check_scalar_alias<cxx14::int_fast64_t>();
  check_scalar_alias<cxx14::uint_fast8_t>();
  check_scalar_alias<cxx14::uint_fast16_t>();
  check_scalar_alias<cxx14::uint_fast32_t>();
  check_scalar_alias<cxx14::uint_fast64_t>();
  check_scalar_alias<cxx14::intptr_t>();
  check_scalar_alias<cxx14::uintptr_t>();
  check_scalar_alias<cxx14::intmax_t>();
  check_scalar_alias<cxx14::uintmax_t>();

  /* 标量拷贝独立；数组可拷贝；无用户析构/移动语义需求 */
  cxx14::int64_t original = 123;
  cxx14::int64_t copied(original);
  cxx14::int64_t assigned = 0;
  assigned = original;
  copied = 456;
  EXPECT_EQ(123, static_cast<int>(original));
  EXPECT_EQ(456, static_cast<int>(copied));
  EXPECT_EQ(123, static_cast<int>(assigned));

  cxx14::int32_t array[3] = { 1, 2, 3 };
  cxx14::int32_t array_copy[3] = { 0, 0, 0 };
  for (int i = 0; i < 3; ++i) array_copy[i] = array[i];
  EXPECT_EQ(2, array_copy[1]);
}
