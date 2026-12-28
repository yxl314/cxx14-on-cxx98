// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// CONFORMANCE: mode=run; expect=accept
#include "conformance_shim.hpp"
struct E : cf::runtime_error { E() : cf::runtime_error("e") {} };
int main() {
    try {
        try { throw E(); }
        catch (...) { cf::throw_with_nested(cf::runtime_error("wrap")); }
    } catch (const cf::exception& e) {
        std::cout << (e.what()[0] == 'w') << "\n";
    }
    return 0;
}

