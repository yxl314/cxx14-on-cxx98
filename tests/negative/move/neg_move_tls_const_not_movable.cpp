// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：B 类边界：const 对象不可被 rvalue 载体窃取；宿主 std 同拒。保留；2.0.0 纯 C++98 收敛：纯 C++98 无 thread_local，改以函数内 const 局部对象表达「const 载体不可窃取」。
#include <cxx14/move/move.hpp>

// NEG-EXPECT: discards qualifiers|no matching constructor|no matching function|cannot bind|would lose const qualifier

struct TlsRecord
{
	long long value;
	explicit TlsRecord(long long v) : value(v) {}
	TlsRecord(const cxx14::tag<TlsRecord>& o) : value(o.get().value)
	{
		o.get().value = -1;
	}
	TlsRecord& operator=(const cxx14::tag<TlsRecord>& o)
	{
		value = o.get().value;
		o.get().value = -1;
		return *this;
	}
};

int main()
{
	const TlsRecord c_record(7);
	cxx14::rvalue<TlsRecord> holder(cxx14::move(c_record)); // NEG-LINE: const 对象不可被 rvalue 载体窃取
	return holder.empty() ? 0 : 1;
}
