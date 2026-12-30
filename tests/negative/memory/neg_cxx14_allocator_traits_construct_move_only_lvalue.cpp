// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: use of deleted function|call to deleted constructor|deleted function|is private|calling a private constructor|within this context|cannot access
#include <cxx14/memory/memory.hpp>

// 2.0.0 v16（w7 gcc4.5.4 实测）：原帧用 C++11 =delete/&&/noexcept 表达不可拷贝，
// 该语法在 -std=c++98 下本就报错，差异在解析恢复力——gcc4.5 系在结构体尾断裂、
// 到不了 NEG-LINE（w7 实证），4.8.5+/clang/gcc15 告警或错误后均恢复（本机与 c7
// 实证）。帧改用 C++98 私有能力声明，语义同构（不可拷贝：lvalue x 的 construct
// 必须被拒）；deleted 语义路径由 error/neg_error_throw_with_nested_deleted_copy
// 用例继续覆盖（4.5.4 实测无覆盖真空）。
struct move_only
{
  int v;
  move_only() : v(0) { }
  explicit move_only(int x) : v(x) { }

private:
  move_only(const move_only &);
  move_only &operator=(const move_only &);
};

void case_move_only_lvalue()
{
  cxx14::allocator<move_only> a;
  move_only *p = a.allocate(1);
  move_only x(5);
  cxx14::allocator_traits<cxx14::allocator<move_only> >::construct(a, p, x); // NEG-LINE
}
