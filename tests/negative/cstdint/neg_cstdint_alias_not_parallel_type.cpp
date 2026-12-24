// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint · 1.1.9 声明/链接审查（别名同一性边界，C++14 标准模式负向用例）
//
// 契约点：docs/test-contract/cxx14.md #18（`cxx14::intN_t` 是宿主 `<stdint.h>`
// typedef 的 `using` 转发，与宿主 `::intN_t` 是**同一实体**，不是平行强类型；
// 1.1.9 登记见报告 B-15/B-16）。
// 语义：若实现把 `cxx14::int32_t` 做成平行类型（独立 struct/enum 包装、或
// 指向不同底层类型的 typedef），则 `cxx14::int32_t` 与 `::int32_t` 不再同型，
// 本 TU 的 `!is_same<...>::value` 为真并编译通过（COMPILED），从而暴露「公开
// 别名不再是宿主 typedef 的 using 转发」这一声明面/ODR 回归（跨 TU 将出现
// 平行类型实体，破坏 1:1 替换与重载/链接一致性）。正确实现下二者同型，
// `is_same` 为真，本断言恒假，故本 TU 必须编译失败。
// 说明：本 TU 只用本地 `is_same` 模板（不 include type_traits 模块，不依赖
// 其它公开头），只 include `<cxx14/cstdint.hpp>`；不引用 CXX14_DETAIL_* 或
// cxx14::detail::。
// 1.1.11 N1 依据：C++14 [cstdint.syn] 规定 cstdint 定义与 C 标准相同的类型；C99 7.18.1.1
// 的 32 位精确宽度有符号整型在目标 ABI（x86_64 LP64）下唯一为 int，GCC 6.4 <cstdint>
// 以 using ::int32_t 转发宿主 typedef，故 cxx14::int32_t 与 ::int32_t 必同型。std:: 对拍：
// !is_same<std::int32_t, ::int32_t> 同样 static_assert 失败（g++/clang++）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstdint.hpp>

namespace
{

template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

} // namespace

// cxx14::int32_t 与宿主 ::int32_t 必须同型（同一实体）；取反断言必失败。
static_assert(!same_type<cxx14::int32_t, ::int32_t>::value, // NEG-LINE: 别名与宿主 typedef 同型，不得为平行类型
              "cxx14::int32_t must be the same type as host ::int32_t");
