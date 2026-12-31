// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std 同拒，保留并补依据。2.0.0 纯 C++98 收敛：static_assert 改负数组 tripwire；期望措辞改为只匹配真实的负数组尺寸诊断（原 `EBO` 备选项会命中用例文件名中的 ebo，构成假绿）。

// NEG-EXPECT: is negative|negative size|size of array
#include <cxx14/tuple/tuple.hpp>

struct Empty
{
};

typedef char neg_tripwire[((!(sizeof(cxx14::tuple<Empty, int>) <= sizeof(int))) ? 1 : -1)]; // NEG-LINE: 非 final 空元素已启用 EBO（sizeof == sizeof(int)），若回退则本 tripwire 反向触发

