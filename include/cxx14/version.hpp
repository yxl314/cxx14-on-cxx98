// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_VERSION_HPP
#define CXX14_VERSION_HPP 1

#define CXX14_VERSION_MAJOR 2
#define CXX14_VERSION_MINOR 0
#define CXX14_VERSION_PATCH 0

#define CXX14_VERSION_ENCODE(major, minor, patch) \
  (((major) * 10000) + ((minor) * 100) + (patch))

#define CXX14_VERSION \
  CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, \
                       CXX14_VERSION_PATCH)

#define CXX14_VERSION_STRING "2.0.0"

#define CXX14_VERSION_ATLEAST(major, minor, patch) \
  (CXX14_VERSION >= CXX14_VERSION_ENCODE(major, minor, patch))

namespace cxx14
{

// 全库版本标识（2.0.0 起的正名入口）：返回 "cxx14 <version> (pure C++98,
// ported from GCC 6.4 libstdc++)"。定义在唯一实现 TU src/libs.cpp。
const char *cxx14_module_version();

// 1.x 历史名（项目早期只有 smart_ptr 面）。保留向后兼容：恒转发
// cxx14_module_version()，返回同一字符串。新代码请用 cxx14_module_version()。
const char *smart_ptr_module_version();

}

#endif
