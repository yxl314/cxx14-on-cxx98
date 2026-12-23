// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（六）：1.1.9 声明/链接/ODR —— 平台层专用翻译单元。
//
// 与 umbrella_linkage_test.cpp 由 tests/CMakeLists.txt 的
// `<stem>_test_*.cpp` 自动链接为同一测试可执行文件（不改 CMake）。
// 本 TU 只包含顶层公开头 <cxx14/version.hpp> 与模块聚合头
// <cxx14/algorithm/algorithm.hpp>：不引入 error/exception 及其异常 ABI
// 分发头，也不含任何异常后端；用于验证：
//   * 平台层专用 TU 单独可编译（严格档无告警）；
//   * 版本函数 cxx14::smart_ptr_module_version() 在本 TU 取址与其它 TU 相同；
//   * 算法（cxx14::reverse）在本 TU 正常工作；
//   * 与异常后端 TU 混合链接后无重复/未定义符号、无 ODR 告警。
// R2：命名空间作用域无 static，导出函数外部链接以便跨 TU 比较。

#include <cxx14/version.hpp>
#include <cxx14/algorithm/algorithm.hpp>

namespace cxx14_test_umbrella_linkage
{

typedef const char *(*version_fn_type)(void);

version_fn_type platform_only_version_function()
{
  return &::cxx14::smart_ptr_module_version;
}

const char *platform_only_version_string()
{
  return CXX14_VERSION_STRING;
}

int platform_only_reverse_first()
{
  int __values[3] = { 1, 2, 3 };
  ::cxx14::reverse(__values, __values + 3);
  return __values[0] * 100 + __values[1] * 10 + __values[2];
}

} // namespace cxx14_test_umbrella_linkage
