// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 [class.virtual] 缺 const 不覆盖基类虚函数，派生类仍是抽象类，定义其对象 ill-formed；宿主 std 同拒。保留；2.0.0 纯 C++98 收敛：纯 C++98 无 override 关键字，改以「未覆盖纯虚函数的派生类仍抽象、定义对象必被拒」表达同一判定。

// NEG-EXPECT: abstract type|cannot declare variable|does not override|hides virtual member|is an abstract class
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/error/error.hpp>

class neg_missing_const_override : public cxx14::error_category
{
 public:
  const char *name() // 缺 const：与基类 name() const 不同签名，未覆盖纯虚函数
  { return "neg"; }
  ::std::string message(int) const { return "neg"; }
};

int main()
{
  neg_missing_const_override category; // NEG-LINE: 未覆盖 name() 纯虚函数，派生类仍抽象，不可定义对象
  (void)category;
  return 0;
}
