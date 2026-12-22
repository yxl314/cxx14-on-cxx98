// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束，1.1.8 对齐族）：over-aligned 类型仍须满足 function
// 签名的可调用约束；alignas(64) 的普通数据体（无匹配 operator()）不得经
// over-aligned 存储路径被接受。若实现为对齐类型放宽了可调用性检查，本用例
// 会编译通过（COMPILED → FAIL）。
// 与正向 tests/cxx14/functional/functional_cxx14_align_tls_test.cpp 的
// OverAlignedFunctorStoredAndCopiedAligned 成对。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: (no match|no matching function|no matching constructor|invalid|no viable|too many arguments|no type named|candidate template ignored|enable_if)
#include <cxx14/functional/functional.hpp>

namespace
{

struct alignas(64) over_aligned_noncallable
{
  int value;

  explicit over_aligned_noncallable(int __v = 0) : value(__v) {}
};

} // namespace

int main()
{
  over_aligned_noncallable __n(1);
  // NEG-LINE: alignas(64) 普通数据体不可调用，不得被 function<int()> 接受
  cxx14::function<int()> __fn(__n);
  return __fn ? 1 : 0;
}
