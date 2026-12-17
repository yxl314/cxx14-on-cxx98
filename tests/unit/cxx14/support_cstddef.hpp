// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 尺寸/对齐类型公开面（B13 / HUNT-EX-B13）的共享声明（辅助 TU 机制）。
//
// 每个辅助 TU 只做一件事：用不同**宿主头 include 顺序**包含 <cxx14/cstddef.hpp>，
// 然后定义本文件声明的 probe：
//   * 宿主头在前（<stddef.h> → <cxx14/cstddef.hpp>）；
//   * 本库头在前（<cxx14/cstddef.hpp> → <stddef.h>）。
// 两种顺序都必须编译且类型同一（using 转发到 ::std::size_t / ::std::ptrdiff_t）。
//
// 本头只声明普通函数，不包含任何 cxx14 头——保证辅助 TU 的 include 面由各自
// 显式给出。

#ifndef CXX14_TEST_UNIT_CXX14_SUPPORT_CSTDDEF_HPP
#define CXX14_TEST_UNIT_CXX14_SUPPORT_CSTDDEF_HPP

namespace cxx14_test_cstddef
{

int host_header_first_probe();
int lib_header_first_probe();

} // namespace cxx14_test_cstddef

#endif // CXX14_TEST_UNIT_CXX14_SUPPORT_CSTDDEF_HPP
