// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/type_traits/type_traits.hpp>

#include <type_traits>

#include "support_property_fixtures.hpp"
#include "support_property_templates.hpp"

extern template struct ::cxx14::integral_constant<bool, true>;
extern template struct ::cxx14::integral_constant<int, 7>;
extern template struct ::cxx14::is_same<int, int>;
extern template struct ::cxx14::common_type<int, long>;
extern template struct ::cxx14::aligned_storage<16, 8>;
// 2.0.0 v23（u16 gcc5.4 符号取证，nm 一手）：本特化在库头有一条类外再声明
// （odr_link/align/umbrella 等隐式 odr-use 目标的定义支撑，u16 实验 A 与本机
// 反证均证明**不可删**）。gcc 5.x 存在 extern template × 类外再声明的交互 bug：
// extern 声明不抑制该成员的存储发射且发射为强 .rodata（nm 'R'），与 TU1 显式
// 实例化的 u(GNU_UNIQUE) 相冲=链接期 multiple definition；gcc≥6/clang 发射
// 正常（u16 实验 D 实证 clang3.8 零冲突）。修法=仅对 gcc<6 编译面摘除本行
// extern 声明（u16 实验 B2 实证：隐式路径零发射、链接+用例全过），gcc≥6 与
// clang 保留显式实例化联结对拍覆盖度。库面与其余 extern 行零动。
#if !(defined(__GNUC__) && !defined(__clang__) && \
      (__GNUC__ * 100 + __GNUC_MINOR__) < 600)
extern template struct ::cxx14::aligned_union<8, int, double>;
#endif
extern template struct ::cxx14::remove_cv<const volatile int>;

int (*tt110_tu2_da4_address())()
{
    return &tt110_da4_fn<int, char, long, short>;
}

int tt110_tu2_da8_sum()
{
    return tt110_da8<10, 20, 30>::sum;
}

int tt110_tu2_ps_ids()
{
    return tt110_ps<int, long>::id;
}

bool tt110_tu2_final_properties()
{
    return ::cxx14::is_class<tt110_fixtures::FinalPoly>::value
           && ::cxx14::is_polymorphic<tt110_fixtures::FinalPoly>::value
           && ::cxx14::has_virtual_destructor<tt110_fixtures::FinalPoly>::value
           && !::cxx14::is_trivially_copyable<tt110_fixtures::FinalPoly>::value
           && ::cxx14::is_standard_layout<tt110_fixtures::FinalTriv>::value
           && ::cxx14::is_same<::cxx14::common_type<int, long>::type, long>::value
           && ::cxx14::is_same<::cxx14::remove_cv<const volatile int>::type, int>::value;
}
