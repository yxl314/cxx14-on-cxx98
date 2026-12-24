// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 [syserr.errcat.objects] `error_category` 拷贝构造私有/删除；GCC 6.4 同形，宿主 std 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

/* A 类约束：error_category 不可拷贝（标准 = delete；C++98 用私有声明模拟）。
 * 显式写出的派生类拷贝构造必须调用基类拷贝构造 → 在此处被拒绝。 */
#include <cxx14/error/error.hpp>

struct my_category : public cxx14::error_category
{
	my_category() { }
	my_category(const my_category &other)  // NEG-LINE
		: cxx14::error_category(other) { }
	virtual const char *name() const throw() { return "my"; }
	virtual ::std::string message(int) const { return "my"; }
};

int main()
{
	my_category first;
	my_category second(first);
	return second.name() == 0 ? 1 : 0;
}
// NEG-EXPECT: is private|within this context|cannot be copied|has private copy constructor
