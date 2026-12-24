// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_VERSION_HPP
#define CXX14_VERSION_HPP 1

// cxx14 版本标识。
//
// 库本体 header-only；运行时版本串实现在 src/libs.cpp（唯一 TU），下游可用
// cxx14::smart_ptr_module_version() 确认链接到的实现版本。
// 编译期版本宏（本头是伞头第一个 include，包含 <cxx14/cxx14.hpp> 即可在预处理
// 阶段按版本分支）：
//   CXX14_VERSION_MAJOR / MINOR / PATCH —— 与发布版本号一致的三元组；
//   CXX14_VERSION —— 编码整数（major*10000 + minor*100 + patch），
//     可用于 `#if CXX14_VERSION >= 10112`（单调可比）；
//   CXX14_VERSION_STRING —— 版本串字面量 "1.1.12"；
//   CXX14_VERSION_ATLEAST(major, minor, patch) —— 版本 >= 指定三元组。
// 一致性由 tests/unit/cxx14/umbrella_version_test.cpp 与
// tests/regression/cxx14/hunt_r1_c9_01_test.cpp 锁定（三元组 == 字符串展开 == 编码展开）；
// CMake/install 侧从本头抽取三元组生成包版本（单一事实源，避免版本漂移）。

#define CXX14_VERSION_MAJOR 1
#define CXX14_VERSION_MINOR 1
#define CXX14_VERSION_PATCH 12

// 编码：三段十进制拼接入同一整数（major 最大 3 位 → *10000）。
#define CXX14_VERSION_ENCODE(major, minor, patch) \
  (((major) * 10000) + ((minor) * 100) + (patch))

#define CXX14_VERSION \
  CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, \
                       CXX14_VERSION_PATCH)

#define CXX14_VERSION_STRING "1.1.12"

// 版本比较：任一段更大即视为更新（按编码单调性等价）。
#define CXX14_VERSION_ATLEAST(major, minor, patch) \
  (CXX14_VERSION >= CXX14_VERSION_ENCODE(major, minor, patch))

namespace cxx14
{

// 版本标识，实现在 src/libs.cpp。
const char *smart_ptr_module_version();

} // namespace cxx14

#endif // CXX14_VERSION_HPP
