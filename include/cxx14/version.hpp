// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_VERSION_HPP
#define CXX14_VERSION_HPP 1

#define CXX14_VERSION_MAJOR 1
#define CXX14_VERSION_MINOR 1
#define CXX14_VERSION_PATCH 12

#define CXX14_VERSION_ENCODE(major, minor, patch) \
  (((major) * 10000) + ((minor) * 100) + (patch))

#define CXX14_VERSION \
  CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, \
                       CXX14_VERSION_PATCH)

#define CXX14_VERSION_STRING "1.1.12"

#define CXX14_VERSION_ATLEAST(major, minor, patch) \
  (CXX14_VERSION >= CXX14_VERSION_ENCODE(major, minor, patch))

namespace cxx14
{

const char *smart_ptr_module_version();

}

#endif
