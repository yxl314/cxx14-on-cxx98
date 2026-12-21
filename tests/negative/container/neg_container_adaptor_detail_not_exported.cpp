// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* 公开面收缩（1.0.3，extra-audit L5）：queue/stack 适配器的比较助手只在
 * detail::container::adaptor 内可见，不再以 cxx14 顶层命名空间公开。 */
// NEG-EXPECT: not a namespace-name|no namespace named|no member named|is not a member|has not been declared|expected namespace name
#include <cxx14/container/container.hpp>

using namespace cxx14::container_adaptor_detail; // NEG-LINE
