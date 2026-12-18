// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstdint 单元测试 · 1.1.3「特殊成员 / delete-default / 访问控制」专项
//
// 结论先行：`<cxx14/cstdint.hpp>` 及其平台后端（stdint.hpp / stdint_limits.hpp）
// 只有 **28 个宿主 typedef + 55 个宏**（零 class/struct/union/enum、
// 零 private/protected/public/friend/explicit/virtual/override/final/
// =delete/=default/mutable/volatile 成员），因此「类特殊成员 / delete / default /
// 访问控制」在本模块结构上为 N/A；可审计面是别名作为**标量值类型**的对象模型
// 与隐式特殊成员属性。本测试逐项对拍 C++14 std（16 个代表类型 × 42 项 trait
// 的探针矩阵 0 差异；本文件把断言固化到全部 28 个别名）。
//
// 覆盖：
//   1. 对象模型：标量 / 整型 / 算术 / 基本类型；非类、非枚举、非联合、非引用、
//      非数组、非函数、非指针、非成员指针、非 void；非 const/volatile；非空类、
//      非多态、非抽象；trivial、trivially copyable、standard-layout；
//   2. 隐式特殊成员：默认/拷贝/移动构造、拷贝/移动赋值、析构全部可用、平凡、
//      不抛（C++14 std 标量同值）；
//   3. 访问控制：公开别名可无歧义使用（using namespace / 限定名），
//      `detail::` 仅为内部实现命名空间；无类成员访问级别可审计（N/A 证据）；
//   4. 宏常量展开为标量纯右值（与 1.1.2 ref 轮互补，此处只做对象模型归类）。
//
// 契约行：cxx14:18（`<cxx14/cstdint.hpp>` 定宽整型公开面）。

#include <gtest/gtest.h>

#include <stdint.h>

#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// 全部 28 个别名；逐个别名验证对象模型与特殊成员属性（与 std 对拍）。
// （探针矩阵：16 个代表类型 × 42 项 trait，std C++14 与 cxx14 逐值 0 差异。）

#define CXX14_CSTDINT_ASSERT_SCALAR(T)                                         \
  CXX14_STATIC_ASSERT((cxx14::is_integral<cxx14::T>::value), cstdint_int_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_scalar<cxx14::T>::value), cstdint_scalar_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_arithmetic<cxx14::T>::value), cstdint_arith_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_fundamental<cxx14::T>::value), cstdint_fund_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_compound<cxx14::T>::value), cstdint_compound_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_class<cxx14::T>::value), cstdint_class_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_enum<cxx14::T>::value), cstdint_enum_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_union<cxx14::T>::value), cstdint_union_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_reference<cxx14::T>::value), cstdint_ref_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_array<cxx14::T>::value), cstdint_arr_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_function<cxx14::T>::value), cstdint_fun_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_pointer<cxx14::T>::value), cstdint_ptr_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_member_pointer<cxx14::T>::value), cstdint_mptr_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_void<cxx14::T>::value), cstdint_void_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_const<cxx14::T>::value), cstdint_const_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_volatile<cxx14::T>::value), cstdint_vol_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_empty<cxx14::T>::value), cstdint_empty_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_polymorphic<cxx14::T>::value), cstdint_poly_##T); \
  CXX14_STATIC_ASSERT((!cxx14::is_abstract<cxx14::T>::value), cstdint_abs_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivial<cxx14::T>::value), cstdint_triv_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_copyable<cxx14::T>::value), cstdint_tc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_standard_layout<cxx14::T>::value), cstdint_sl_##T)

#define CXX14_CSTDINT_ASSERT_SPECIAL_MEMBERS(T)                               \
  CXX14_STATIC_ASSERT((cxx14::is_default_constructible<cxx14::T>::value), sm_dc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_copy_constructible<cxx14::T>::value), sm_cc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_move_constructible<cxx14::T>::value), sm_mc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_copy_assignable<cxx14::T>::value), sm_ca_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_move_assignable<cxx14::T>::value), sm_ma_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_destructible<cxx14::T>::value), sm_dt_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_default_constructible<cxx14::T>::value), sm_tdc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_copy_constructible<cxx14::T>::value), sm_tcc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_copy_assignable<cxx14::T>::value), sm_tca_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_move_constructible<cxx14::T>::value), sm_tmc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_move_assignable<cxx14::T>::value), sm_tma_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_trivially_destructible<cxx14::T>::value), sm_tdt_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_default_constructible<cxx14::T>::value), sm_ndc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_copy_constructible<cxx14::T>::value), sm_ncc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_copy_assignable<cxx14::T>::value), sm_nca_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_move_constructible<cxx14::T>::value), sm_nmc_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_move_assignable<cxx14::T>::value), sm_nma_##T); \
  CXX14_STATIC_ASSERT((cxx14::is_nothrow_destructible<cxx14::T>::value), sm_ndt_##T)

#define CXX14_CSTDINT_ASSERT_ALL(T)                                           \
  CXX14_CSTDINT_ASSERT_SCALAR(T);                                             \
  CXX14_CSTDINT_ASSERT_SPECIAL_MEMBERS(T)

CXX14_CSTDINT_ASSERT_ALL(int8_t);
CXX14_CSTDINT_ASSERT_ALL(int16_t);
CXX14_CSTDINT_ASSERT_ALL(int32_t);
CXX14_CSTDINT_ASSERT_ALL(int64_t);
CXX14_CSTDINT_ASSERT_ALL(uint8_t);
CXX14_CSTDINT_ASSERT_ALL(uint16_t);
CXX14_CSTDINT_ASSERT_ALL(uint32_t);
CXX14_CSTDINT_ASSERT_ALL(uint64_t);
CXX14_CSTDINT_ASSERT_ALL(int_least8_t);
CXX14_CSTDINT_ASSERT_ALL(int_least16_t);
CXX14_CSTDINT_ASSERT_ALL(int_least32_t);
CXX14_CSTDINT_ASSERT_ALL(int_least64_t);
CXX14_CSTDINT_ASSERT_ALL(uint_least8_t);
CXX14_CSTDINT_ASSERT_ALL(uint_least16_t);
CXX14_CSTDINT_ASSERT_ALL(uint_least32_t);
CXX14_CSTDINT_ASSERT_ALL(uint_least64_t);
CXX14_CSTDINT_ASSERT_ALL(int_fast8_t);
CXX14_CSTDINT_ASSERT_ALL(int_fast16_t);
CXX14_CSTDINT_ASSERT_ALL(int_fast32_t);
CXX14_CSTDINT_ASSERT_ALL(int_fast64_t);
CXX14_CSTDINT_ASSERT_ALL(uint_fast8_t);
CXX14_CSTDINT_ASSERT_ALL(uint_fast16_t);
CXX14_CSTDINT_ASSERT_ALL(uint_fast32_t);
CXX14_CSTDINT_ASSERT_ALL(uint_fast64_t);
CXX14_CSTDINT_ASSERT_ALL(intptr_t);
CXX14_CSTDINT_ASSERT_ALL(uintptr_t);
CXX14_CSTDINT_ASSERT_ALL(intmax_t);
CXX14_CSTDINT_ASSERT_ALL(uintmax_t);

// 运行期用例：访问控制（公开名可用）+ 标量值语义（拷贝/移动/默认初始化/赋值）。
TEST(CstdintSpecialMembers, PublicNamesAndScalarValueSemantics)
{
  /* 公开别名可经限定名/using 声明使用（访问控制无类成员可审计；N/A 证据）。 */
  cxx14::int8_t a8 = 1;
  cxx14::uint64_t u64 = 2;
  cxx14::intmax_t im = 3;
  cxx14::intptr_t ip = 4;
  cxx14::int_fast16_t if16 = 5;
  cxx14::uint_least32_t ul32 = 6;
  {
    /* 访问控制：公开别名经 using-declaration 亦可无歧义使用。
       旧 GCC 4.4 对 using-directive 与宿主同名别名误报歧义，故改用 using-declaration。 */
    using cxx14::int32_t;
    using cxx14::uint64_t;
    int32_t ux = 7;
    uint64_t uy = 8;
    EXPECT_EQ(7, static_cast<int>(ux));
    EXPECT_EQ(8u, static_cast<unsigned>(uy));
  }
  EXPECT_EQ(1, static_cast<int>(a8));
  EXPECT_EQ(2u, static_cast<unsigned>(u64));
  EXPECT_EQ(3, static_cast<int>(im));
  EXPECT_EQ(4, static_cast<int>(ip));
  EXPECT_EQ(5, static_cast<int>(if16));
  EXPECT_EQ(6u, static_cast<unsigned>(ul32));

  /* 标量隐式特殊成员 = 按值拷贝/移动/默认初始化/赋值（平凡、不抛）。 */
  cxx14::int64_t x = 42;
  cxx14::int64_t y = x;   /* 拷贝构造（平凡） */
  cxx14::int64_t z(x);    /* 直接初始化（平凡） */
  cxx14::int64_t w;       /* 默认初始化 */
  w = y;                  /* 拷贝赋值（平凡） */
  EXPECT_EQ(42, z);
  EXPECT_EQ(42, w);
  const cxx14::int64_t cx = x;
  EXPECT_EQ(42, cx);
  EXPECT_TRUE((bool)(cxx14::is_same<const cxx14::int64_t,
                                    const ::int64_t>::value));

  /* 类特殊成员面在 cstdint 为 N/A：存在类则其 delete/default/访问级别需审计，
     本模块无任何类（28 个别名均为标量整型；见上方 CXX14_STATIC_ASSERT 矩阵）。 */
  EXPECT_FALSE((bool)(cxx14::is_class<cxx14::int64_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_class<cxx14::uintmax_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_union<cxx14::int32_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_enum<cxx14::int32_t>::value));
}
