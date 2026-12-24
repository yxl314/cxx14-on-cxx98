// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 对齐属性审查负向证据（C++14）：rvalue 载体的对齐桶上限为 256。
// 契约 #4/#33：rvalue<T> 以 aligned_storage 就地持有 T，只提供
// 1/2/4/8/16/32/64/128/256 对齐桶；超出桶范围的对齐在实例化期由
// aligned_storage 主模板（只声明未定义）拒绝，绝不静默降级到较小对齐。
// C++14 标准 alignof 对 alignas(512) 如实报告 512（对齐值不静默封顶），
// 因此 alignas(512) 类型进入 rvalue 载体必须编译失败。若未来把载体改回
// 堆壳（只存指针）或静默截断对齐值，本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/move/move.hpp>

// 1.1.11 N2 依据：C++14 `alignas(512)` 栈对象合法（宿主对拍 rc=0）；本库 `rvalue<T>` 载体 `aligned_storage` 对齐桶上限 256（B 环境边界，§6.5）；替代写法：直接在栈上持有或堆分配（over-aligned 堆路径受 C++14 `new` 限制）。
// NEG-STD: c++14
// NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template

struct alignas(512) Over512
{
	long long value;
	Over512() : value(0) {}
};

int main()
{
	Over512 obj;
	cxx14::rvalue<Over512> holder(obj); // NEG-LINE: 超 256 对齐桶必须在载体实例化期拒绝
	return holder.get().value == 0 ? 0 : 1;
}
