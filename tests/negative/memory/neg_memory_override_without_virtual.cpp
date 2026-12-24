// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（C++14 [dcl.fct.def.general]/3、[class.virtual]）：override 只能
// 用于覆盖基类虚函数。memory 模块公开面无虚函数（不存在 override 覆盖点），
// 用户侧在非虚成员上写 override 必须被拒绝；本用例锁定 C++14 override 语言
// 约束，并作为「memory 无虚函数覆盖点」的负向对照。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 1.1.11 N1 依据：[class.virtual] 的 override 只能标注覆盖基类虚函数的成员；无基类虚函数即 ill-formed；std C++14 对拍 p15 rc=1；契约 #15。
// NEG-STD: c++14
// NEG-EXPECT: marked .override.|does not override
#include <cxx14/memory/memory.hpp>

struct MemoryNegNoVirtual
{
  void f() {}
  void g() override; // NEG-LINE: 非虚函数不可标 override
};

int main()
{
  return 0;
}
