// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：1.1.7 P0：`throw_with_nested` 对 final/删除拷贝类型不包装、原样抛出；若回归包装路径则报删除拷贝；C++14 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 不再命中本 NEG-EXPECT，从而暴露回归。
// NEG-EXPECT: use of deleted|call to deleted|deleted constructor|deleted function|has initializer but incomplete type
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。
// NEG-ALLOW-LINE: 15
#include <cxx14/error/error.hpp>

struct neg_final_noncopyable final
{
  neg_final_noncopyable() {}
  neg_final_noncopyable(const neg_final_noncopyable &) = delete;
  neg_final_noncopyable &operator=(const neg_final_noncopyable &) = delete;
};

void neg_throw_final_noncopyable()
{
  cxx14::throw_with_nested(neg_final_noncopyable()); // NEG-LINE: final 且不可拷贝，须报拷贝被删除
}

