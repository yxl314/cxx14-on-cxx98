// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14::smart_ptr 版本标识。库本体是 header-only，这个 TU 只提供一个常量，
// 让下游可以确认链接到的实现版本。
//
// 版本串的唯一事实源是 include/cxx14/version.hpp 的 CXX14_VERSION_STRING；
// 这里只做字面量拼接（编译期完成，无运行期分配、不引入 C++98 之外特性），
// 保证「包版本 / 编译期版本宏 / 运行期函数」三者永不漂移。
#include <cxx14/version.hpp>

namespace cxx14
{

const char *
smart_ptr_module_version()
{
  return "cxx14::smart_ptr " CXX14_VERSION_STRING
         " (pure C++98, ported from GCC 6.4 libstdc++)";
}

} // namespace cxx14
