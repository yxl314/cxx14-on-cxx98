// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: is private|private within this context|no matching|cannot access|calling a private constructor|within this context
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/functional/functional.hpp>

namespace
{

struct private_copy_callable
{
  int base;

  explicit private_copy_callable(int __b = 0) : base(__b) {}

  int operator()() const { return this->base; }

private:
  private_copy_callable(const private_copy_callable&);
  private_copy_callable& operator=(const private_copy_callable&);
};

}

int main()
{
  private_copy_callable __f(1);
  cxx14::function<int()> __fn(__f); // NEG-LINE: 可调用体仍须可拷贝；function 模板构造不得绕过私有拷贝构造（2.0.0：去 alignas 探针）
  return __fn ? 1 : 0;
}
