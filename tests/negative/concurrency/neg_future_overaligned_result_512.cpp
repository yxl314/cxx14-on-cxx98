// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 对齐属性审查负向证据（C++14）：future/promise 结果存储对齐桶上限 256。
// 契约 #33/#34：_Result<T> 经 aligned_buffer<T>（底层 aligned_storage）就地
// 存储结果，只提供 1/2/4/8/16/32/64/128/256 对齐桶；对齐 >256 的结果类型在
// 实例化 promise<T>/packaged_task<T()>/shared_future<T> 时由 aligned_storage
// 主模板（只声明未定义）拒绝，绝不静默降级为较小对齐或错位存储。
// C++14 标准 alignof 对 alignas(512) 如实报告 512（对齐值不静默封顶），因此
// alignas(512) 的结果类型必须编译失败。若未来把结果存储改回只按 max_align_t
// 对齐的手写 union（旧实现 i386 上仅 4 字节）或静默截断对齐值，本用例将不再
// 失败、NEG-EXPECT 不命中。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-STD: c++14
// NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template

struct alignas(512) Over512
{
	long long value;
	Over512() : value(0) {}
};

int main()
{
	cxx14::promise<Over512> p; // NEG-LINE: 全桶对齐（512>256）必须在结果存储实例化期拒绝
	return 0;
}
