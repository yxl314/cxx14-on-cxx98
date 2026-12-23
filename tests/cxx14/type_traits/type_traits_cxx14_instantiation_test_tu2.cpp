// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式 · 1.1.10 模板参数默认实参/偏特化/实例化与 ODR：
// TU2（extern template 声明 + 跨 TU 探针定义；与 TU1 链接为同一测试可执行文件）。
//
// 属性族 / 契约：`docs/test-contract/type_traits.md` §1 A29/A30/A31、A49、B05、B25/B27、
// §7 #26；1.1.10 §7.2 C 轴（默认实参 0–8 元、偏特化、实例化与 ODR）。
//
// 口径：与 TU1 共享 support_property_templates.hpp/support_property_fixtures.hpp 的
// 同名同义定义；本 TU 对 TU1 显式实例化的特化做 extern template 声明（禁止重复
// 隐式实例化），并提供跨 TU 地址/值探针供 TU1 断言。

#include <cxx14/type_traits/type_traits.hpp>

#include <type_traits>

#include "support_property_fixtures.hpp"
#include "support_property_templates.hpp"

/* TU1 已给出显式实例化定义；本 TU 只声明、使用，不重复实例化。 */
extern template class ::cxx14::integral_constant<bool, true>;
extern template class ::cxx14::integral_constant<int, 7>;
extern template struct ::cxx14::is_same<int, int>;
extern template struct ::cxx14::is_trivially_default_constructible<
    tt110_fixtures::DefaultedDefaultWithUserCopyAssign>;
extern template struct ::cxx14::common_type<int, long>;
extern template struct ::cxx14::aligned_storage<16, 8>;
extern template struct ::cxx14::aligned_union<8, int, double>;
extern template struct ::cxx14::remove_cv<const volatile int>;

bool tt110_tu2_user_trait_value()
{
    return ::cxx14::is_trivially_default_constructible<
        tt110_fixtures::DefaultedDefaultWithUserCopyAssign>::value;
}

bool tt110_tu2_implicit_trait_value()
{
    return ::cxx14::is_trivially_default_constructible<
        tt110_fixtures::ImplicitDefaultWithUserCopyAssign>::value;
}

const void* tt110_tu2_value_address()
{
    return static_cast<const void*>(&::cxx14::integral_constant<bool, true>::value);
}

const void* tt110_tu2_value_type_check()
{
    /* true_type 与 integral_constant<bool,true> 的 value 必须是同一对象。 */
    return static_cast<const void*>(&::cxx14::true_type::value);
}

void (*tt110_tu2_da4_address())()
{
    return &tt110_da4<int, char, long, short>;
}

int tt110_tu2_da8_sum()
{
    return tt110_da8<10, 20, 30>::sum;
}

int tt110_tu2_ps_ids()
{
    /* 与 TU1 相同的偏特化选择；返回值应等于 tt110_ps<int, long>::id。 */
    return (tt110_ps<int, long>::id + tt110_ps<int, int>::id
            + tt110_ps<int*, long>::id + tt110_ps<const int, long>::id
            + tt110_ps<const int, const int>::id + tt110_ps<int*, int*>::id
            + tt110_ps<int, int*>::id) - (1 + 2 + 3 + 1 + 2 + 0);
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

/* TU2 自己的显式实例化使用面：验证 extern template 声明与定义的链接一致性。 */
bool tt110_tu2_explicit_instantiation_usable()
{
    ::cxx14::integral_constant<int, 7> ci;
    ::cxx14::is_trivially_default_constructible<
        tt110_fixtures::DefaultedDefaultWithUserCopyAssign> triv;
    return ci.value == 7 && triv.value;
}
