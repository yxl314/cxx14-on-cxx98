// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/cxx14.hpp>

template struct cxx14::array<int, 3>;
template class cxx14::bitset<65>;
template struct cxx14::pair<int, long>;
template class cxx14::tuple<int, char>;
template struct cxx14::chrono::duration<int>;
template class cxx14::shared_ptr<int>;
template class cxx14::unique_ptr<int>;
template class cxx14::function<int(int)>;
