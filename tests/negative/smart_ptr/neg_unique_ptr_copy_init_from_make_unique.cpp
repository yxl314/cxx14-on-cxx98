// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// neg_unique_ptr_copy_init_from_make_unique.cpp —— 工厂结果的 copy-init 形态
// 在本库 C++98 模拟载体下必须是编译错误（N2 / B 类 B2 载体边界）
//
// C++14 标准侧：`unique_ptr<X> p = make_unique<X>(...)` 合法（std::unique_ptr
// 有真实移动构造；宿主 std -std=c++14 实测接受）。本库以 `cxx14::rvalue<unique_ptr>`
// 载体模拟移动（B2：不伪造 T&&），`make_unique` 返回该载体；复制初始化从载体
// 出发落在私有拷贝构造而被拒绝（g++/clang++ 实测），不是 C++14 标准拒绝。
//     unique_ptr<X> p = make_unique<X>(...);      // 本库拒绝（copy-init 走私有拷贝）
//     unique_ptr<X> p(make_unique<X>(...));       // 合法（直接初始化，走 tag 载体构造）
//     unique_ptr<X> p; p = cxx14::move(q);        // 合法（tag 移动赋值）
// 1.1.11 复核：由原「N1/C++14 明确拒绝」纠正为 N2（B2 载体边界），替代写法见上；
// 保留 `NEG-STD: c++14` 以固定当前标准档口径。
// NEG-STD: c++14
// NEG-EXPECT: private|deleted|no viable conversion|cannot convert

#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
	cxx14::unique_ptr<int> p = cxx14::make_unique<int>(1); // NEG-LINE
	(void)p;
	return 0;
}
