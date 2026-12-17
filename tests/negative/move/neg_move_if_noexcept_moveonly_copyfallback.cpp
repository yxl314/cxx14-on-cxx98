// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界（move_traits 定制点）：move-only 类型若把 nothrow_move 申报为 0，
 * move_if_noexcept 走“拷贝回退”返回 const T&，对不可拷贝类型的消费在消费端
 * 报错 —— 与 C++14 对不可拷贝类型返回右值后的失败面一致（文档化边界）。 */
#include <cxx14/move/move.hpp>
// NEG-EXPECT: is (private|protected)|within this context|no matching function|no match for|deleted|calling a private constructor

struct MoveOnlyBoundary
{
	int v;
	explicit MoveOnlyBoundary(int x) : v(x) {}
	MoveOnlyBoundary(const cxx14::tag<MoveOnlyBoundary> &o) : v(o.get().v) { o.get().v = -1; }

private:
	MoveOnlyBoundary(const MoveOnlyBoundary &);
	MoveOnlyBoundary &operator=(const MoveOnlyBoundary &);
};

namespace cxx14
{
template <>
struct move_traits<MoveOnlyBoundary> : move_traits_base<MoveOnlyBoundary>
{
	enum
	{
		nothrow_move = 0
	};
};
} // namespace cxx14

int main()
{
	MoveOnlyBoundary x(1);
	MoveOnlyBoundary y(cxx14::move_if_noexcept(x)); // NEG-LINE: 拷贝回退对 move-only 类型不可用
	return y.v;
}
