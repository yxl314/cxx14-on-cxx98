// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/type_traits/support_property_templates.hpp
// 1.1.10 模板参数默认实参 / 偏特化共享夹具：TU1 与 TU2 必须同名同义（ODR），
// 故定义放在共享头中，供 type_traits_cxx14_instantiation_test.cpp 与其 _tu2.cpp 共用。
#ifndef CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_PROPERTY_TEMPLATES_HPP
#define CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_PROPERTY_TEMPLATES_HPP 1

/* 0–8 元模板参数默认实参（契约 §7 #26 与 A 轴模板参数）。 */
template <int I, int J = I + 1, int K = J + 1>
struct tt110_da3
{
    static const int value = I * 100 + J * 10 + K;
};

template <typename A, typename B = int, typename C = long, typename D = short>
struct tt110_da4
{
    typedef A first;
    typedef D last;
};

template <int A, int B, int C, int D = 40, int E = 50, int F = 60, int G = 70, int H = 80>
struct tt110_da8
{
    static const int sum = A + B + C + D + E + F + G + H;
};

/* 偏特化：主模板 + 3 个偏特化。 */
template <typename T, typename U>
struct tt110_ps
{
    static const int id = 0;
};

template <typename T>
struct tt110_ps<T, T>
{
    static const int id = 1;
};

template <typename T, typename U>
struct tt110_ps<T*, U>
{
    static const int id = 2;
};

template <typename T, typename U>
struct tt110_ps<const T, U>
{
    static const int id = 3;
};

#endif  // CXX14_TESTS_CXX14_TYPE_TRAITS_SUPPORT_PROPERTY_TEMPLATES_HPP
