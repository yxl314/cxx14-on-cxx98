// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 [syserr.errcode.constructors] 多参构造无匹配；1.1.9 默认实参约束 P0 回归。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

#include <cxx14/error/error.hpp>

namespace neg_error_code_enum_extra_arg
{

enum probe_errc
{
  probe_fail = 35
};

inline cxx14::error_code
make_error_code(probe_errc __e)
{ return cxx14::error_code(static_cast<int>(__e), cxx14::generic_category()); }

}

namespace cxx14
{

template <>
struct is_error_code_enum<neg_error_code_enum_extra_arg::probe_errc>
  : public true_type
{ };

}

int main()
{
	cxx14::error_code ec(neg_error_code_enum_extra_arg::probe_fail, 0); // NEG-LINE
	return ec.value();
}
// NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert

