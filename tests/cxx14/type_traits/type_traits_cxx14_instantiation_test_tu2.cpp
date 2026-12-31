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
// 2.0.0 v24（铁面 purity R2 冲突重做，取代 v23 的 __GNUC__ 守卫版；u16 符号
// 取证在案）：本特化的 extern template 声明无条件移除。依据：①gcc5.4 上
// extern × 库头类外再声明的交互 bug 发强 .rodata 撞 TU1 的 u(GNU_UNIQUE)
// =multiple definition（u16 实验 B2 实证删行后链接+用例全过）；②无 extern
// 时各编译器隐式实例化发射为 u/GNU_UNIQUE（nm 对照=同目标 odr_link 两 TU
// 双 u 链接通过），u+u/强+弱均共存=全编译器安全；③行存在与否不携带任何
// gtest 断言（extern 抑制是符号层结构，不可在断言层观察），联结语义的
// 断言面由 odr_link_test 的地址唯一性用例承担，覆盖度无净损失。其余
// extern 行（无类外再声明的模板）保留——它们不触发该 bug。库面零动。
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
