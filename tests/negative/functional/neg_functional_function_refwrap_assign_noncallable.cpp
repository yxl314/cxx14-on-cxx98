// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.5 新增 operator=(reference_wrapper<F>) 的语义约束：
// 引用包装的底层 F 必须对 function 签名可调用；不可调用体必须编译失败）。
// 1.1.5 只补异常规范（C++14 参考实现 functional:1999 无条件 noexcept），不改
// C++14 对 F 可调用性的要求；不满足时与 C++14 参考实现 同样在函数体实例化处报错。
#include <cxx14/functional/functional.hpp>

struct NegNotCallable
{
  int value;
};

int main()
{
  // NEG-EXPECT: (no match|no matching function|invalid|no viable|too many arguments)
  // NEG-LINE: 不可调用体 reference_wrapper 不能赋值给 function<int()>
  cxx14::function<int()> __f;
  NegNotCallable __n;
  __f = cxx14::ref(__n);
  return __f ? 1 : 0;
}
