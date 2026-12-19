// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 定宽整型公开面（B13 / HUNT-EX-B13）的共享声明（辅助 TU 机制）。
//
// 每个辅助 TU 只做一件事：用不同**宿主头 include 顺序**包含 <cxx14/cstdint.hpp>，
// 然后定义本文件声明的 probe。主 TU 只 include <cxx14/cstdint.hpp> + gtest，
// 链接全部辅助 TU 后逐个调用 probe：
//   * 宿主头在前（<stdint.h> → <cxx14/cstdint.hpp>）：本头 `#ifndef` 守卫必须
//     跳过宿主已定义宏，且类型同一；
//   * 本库头在前（<cxx14/cstdint.hpp> → <stdint.h>）：宿主系统头的重定义不得
//     产生告警（-Wmacro-redefined 只报非系统头重定义点），且类型同一。
// 这是编译期证据，不是运行期弱断言。
//
// 本头只声明普通函数，不包含任何 cxx14 头——保证辅助 TU 的 include 面由各自
// 显式给出。

#ifndef CXX14_TESTS_UNIT_CXX14_SUPPORT_CSTDINT_HPP
#define CXX14_TESTS_UNIT_CXX14_SUPPORT_CSTDINT_HPP

namespace cxx14_test_cstdint
{

// 宿主 <stdint.h> 先于 <cxx14/cstdint.hpp>：返回 1 表示类型/宏与宿主一致。
int host_header_first_probe();

// <cxx14/cstdint.hpp> 先于宿主 <stdint.h>：返回 1 表示类型/宏与宿主一致。
int lib_header_first_probe();

} // namespace cxx14_test_cstdint

#endif // CXX14_TESTS_UNIT_CXX14_SUPPORT_CSTDINT_HPP
