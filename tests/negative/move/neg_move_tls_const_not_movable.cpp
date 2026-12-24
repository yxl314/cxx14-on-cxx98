// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 标准属性/TLS 审查负向证据（C++14）：thread_local 不改变 cv 限定与
// 可修改性。C++14 [dcl.stc] 规定 thread_local 只指定存储期；`thread_local
// const T` 仍是 const 对象，其状态不可被窃取搬空。cxx14::move(const T&) 走
// const 左值降级入口返回 const T&（对齐 C++14 std::move(const T&) 返回
// const T&& 的不可窃取语义），而 rvalue<T> 的窃取入口只接受非 const 左值
// T& / 可转换 tag，拒绝 const 对象；载体不会用 const_cast 绕过 TLS 对象的
// 写保护（C++14 对 const thread_local 的写操作同样是 UB/ill-formed 的）。
// 若未来误加 rvalue(const T&) 或对 const 源做 const_cast 窃取，本用例将
// 不再失败、NEG-EXPECT 不命中。
#include <cxx14/move/move.hpp>

// 1.1.11 N2 依据：C++14 `std::move(const thread_local T&)` 返回 `const T&&`，对可拷贝类型走拷贝构造（宿主对拍 rc=0；不可绑定非 const `T&&` rc=1）；本库 `rvalue<T>` 窃取载体只接受非 const 左值/tag，不做 `const_cast`；替代写法：直接拷贝 `T copy(c_tls)` / 传 `const T&`。
// NEG-STD: c++14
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
