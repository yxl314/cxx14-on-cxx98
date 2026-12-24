// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：1.1.7 P0：`throw_with_nested` 对 final/删除拷贝类型不包装、原样抛出；若回归包装路径则报删除拷贝；C++14 同拒。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// A 类约束（C++14 [class.derived]/1、[except.nested]/8）：`final` 用户类型不得被库
// 内部包装类派生；`throw_with_nested` 的 `throw` 拷贝要求实参类型可拷贝。对 final 且
// 拷贝构造被删除的类型，错误必须报在“拷贝构造被删除”，而不是“不能从 final 派生”。
// 本用例锁定 1.1.7 P0 的一部分：修复后 final 类型走原样 throw 分支，不再实例化
// `_Nested_exception<_Tp>`；若回归为包装路径，编译错误会是 derived from final，
// 不再命中本 NEG-EXPECT，从而暴露回归。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: use of deleted|call to deleted|deleted constructor|deleted function
#include <cxx14/error/error.hpp>

struct neg_final_noncopyable final
{
  neg_final_noncopyable() {}
  neg_final_noncopyable(const neg_final_noncopyable &) = delete;
  neg_final_noncopyable &operator=(const neg_final_noncopyable &) = delete;
};

void neg_throw_final_noncopyable()
{
  cxx14::throw_with_nested(neg_final_noncopyable()); // NEG-LINE: final 且不可拷贝，须报拷贝被删除
}
