// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 不再失败、NEG-EXPECT 不命中。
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

thread_local const TlsRecord c_tls_record(7);

int main()
{
// NEG-LINE: const thread_local 对象不可被 rvalue 载体窃取
	cxx14::rvalue<TlsRecord> holder(cxx14::move(c_tls_record));
	return holder.empty() ? 0 : 1;
}

