// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_CSTDDEF_HPP
#define CXX14_CSTDDEF_HPP 1

// cxx14/cstddef.hpp —— 尺寸/对齐类型（C++98 版 <cstddef> 的公开面）
//
// 背景（B13 / HUNT-EX-B13）：C++98 没有 <cstdint>，max_align_t 更是 C++11
// 才加入 <cstddef> 的类型；本库长期只在 detail 里放定宽整型别名，消费方
// （ConcurrentQueue 等）必须整组保留宿主 <cstddef> 才能拿到 size_t /
// max_align_t。本头把尺寸/对齐类型补齐为**公开面**。
//
// 公开面（与 C++11 <cstddef> 同名同形）：
//   * cxx14::size_t     —— 与 ::std::size_t 同一类型（typedef 转发，不是新类型，
//                          保证与宿主/容器的 size_type 可互换）；
//   * cxx14::ptrdiff_t  —— 与 ::std::ptrdiff_t 同一类型；
//   * cxx14::max_align_t —— 最大对齐 POD 类型（C++98 无 alignof，见
//                          detail/platform/compiler/stddef.hpp 的语义/边界说明）；
//   * offsetof           —— 转发宿主 <cstddef> 的 C 标准宏（宏无法命名空间化，
//                          包含本头后全局可用，与 <cstddef> 一致）。
//
// 不提供（C 类，见 docs/test-contract/cxx14.md）：
//   * cxx14::nullptr_t —— C++98 无 nullptr 关键字；没有 nullptr 的 nullptr_t
//     是虚假模拟（本库政策：纯 C++98 单标准，不做语言标准版本分支）。
//   * byte / byte 相关（C++17）。
//
// 与宿主 <cstddef> 共存：本头就是包含宿主 <cstddef> 后再 using 转发，重复
// include/任意顺序均无冲突（using-declaration 可重复）。
//
// 本头是公开头：只做 include + using 转发（0 可执行行，覆盖率按聚合头登记）。

#include <cstddef>

#include <cxx14/detail/platform/compiler/stddef.hpp>

namespace cxx14
{

/* C++98 <cstddef> 保证的尺寸类型：与宿主类型同一（using 转发，不引入新类型）。 */
using ::std::ptrdiff_t;
using ::std::size_t;

/* 最大对齐 POD 类型：定义在 compiler 轴（C++98 无 alignof，需要 ABI 对齐来源）。 */
using detail::max_align_t;

} // namespace cxx14

#endif // CXX14_CSTDDEF_HPP
