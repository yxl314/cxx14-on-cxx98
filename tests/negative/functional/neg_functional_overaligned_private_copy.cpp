// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束，1.1.8 对齐族）：over-aligned 不豁免 function 对可调用体
// 的 CopyConstructible 要求。alignas(64) 可调用体若拷贝构造为 private，
// function 的模板构造（需把目标复制到堆上存储）必须编译失败；若实现为
// over-aligned 另开后门（例如只移动不拷贝、或绕过拷贝构造），本用例会
// 编译通过（COMPILED → FAIL）。
// 与正向 tests/cxx14/functional/functional_cxx14_align_tls_test.cpp 的
// OverAlignedFunctorStoredAndCopiedAligned 成对。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: (is private|private within this context|private copy constructor|private constructor|calling a private constructor|use of deleted function|deleted|implicitly deleted|no matching function|no match for|no matching constructor)
#include <cxx14/functional/functional.hpp>

namespace
{

struct alignas(64) over_aligned_private_copy
{
  int base;

  explicit over_aligned_private_copy(int __b = 0) : base(__b) {}

  int operator()() const { return this->base; }

private:
  over_aligned_private_copy(const over_aligned_private_copy&);
  over_aligned_private_copy& operator=(const over_aligned_private_copy&);
};

} // namespace

int main()
{
  over_aligned_private_copy __f(1);
  // NEG-LINE: over-aligned 可调用体仍须可拷贝；function 模板构造不得绕过私有拷贝构造
  cxx14::function<int()> __fn(__f);
  return __fn ? 1 : 0;
}
