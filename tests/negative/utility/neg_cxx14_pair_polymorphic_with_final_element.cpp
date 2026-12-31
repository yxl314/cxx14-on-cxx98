// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// NEG-EXPECT: not polymorphic|expected initializer before
//   2.0.0 P5 老措辞矩阵：补 GCC 4.4.7（centos6 实测）诊断形态候选；行号关联由 NEG-ALLOW-LINE 或 NEG-LINE 窗口守护（非工具豁免）。（说明：GCC 4.4.7 指关键词/声明行（同源关联，非豁免））
// NEG-ALLOW-LINE: 20
#include <cxx14/utility/utility.hpp>

struct neg_final_poly_base
{
	virtual ~neg_final_poly_base() {}
	virtual int id() const { return 1; }
};

struct neg_final_poly_element final : neg_final_poly_base
{
	int id() const override { return 2; }
};

void case_pair_polymorphic_with_final_element()
{
	cxx14::pair<neg_final_poly_element, int> value((neg_final_poly_element()), 1);
	(void)dynamic_cast<void*>(&value); // NEG-LINE
}

