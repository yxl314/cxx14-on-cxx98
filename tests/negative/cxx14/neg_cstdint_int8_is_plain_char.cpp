// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 类型属性审查（1.1.10，cxx14 契约行 18）：C99 7.18.1.1 / C++14
 * [cstdint.syn] 规定 int8_t 为有符号整型且 8 位无填充的精确宽度类型；
 * 目标 ABI 上它是 signed char，与普通 char 恒为不同类型（char 的符号性由
 * 实现定义，但 char 本身是独立类型）。本负向用例固化「int8_t 不得等价于
 * 普通 char」；若误用 char 作为 int8_t 别名则断言变真、编译通过（COMPILED），
 * 从而暴露别名声明的类型属性回归。只用 cxx14 被测语义，不引用 std oracle、
 * 内部名或标准头；在正确实现下本断言恒假，故本 TU 必须编译失败。 */
// 1.1.11 N1 依据：C++14 [cstdint.syn]/C99 7.18.1.1：精确宽度 8 位有符号整型（int8_t）
// 不得为普通 char（char 是独立类型，符号性实现定义）；GCC 6.4/宿主 int8_t=signed char。
// std:: 对拍：std::is_same<std::int8_t, char>::value 为假，其断言同样 static_assert 失败。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstdint.hpp>
#include <cxx14/type_traits/type_traits.hpp>

static_assert(cxx14::is_same<cxx14::int8_t, char>::value,
              "int8_t must be distinct from plain char"); // NEG-LINE
