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
    return static_cast<const void*>(&::cxx14::true_type::value);
}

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

bool tt110_tu2_explicit_instantiation_usable()
{
    ::cxx14::integral_constant<int, 7> ci;
    ::cxx14::is_trivially_default_constructible<
        tt110_fixtures::DefaultedDefaultWithUserCopyAssign> triv;
    return ci.value == 7 && triv.value;
}
