// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// C++14 [dcl.fct.def]/3、[class.virtual]/12：`override` 只能用于确实覆盖基类虚函数
// 的成员函数。1.1.7 给 `bad_weak_ptr::what()` 标注了 `CXX14_DETAIL_OVERRIDE`，本用例
// 锁定 C++14 档 `override` 检查生效：错误签名（缺 const 限定，未覆盖基类虚函数）
// 必须被编译器拒绝。这是接口属性契约的负向面（不是 B 类库边界）。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: does not override|hides virtual member function
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct BadWeakBadOverride final : cxx14::bad_weak_ptr
{
  char const* what() override { return "bad"; } // NEG-LINE: 缺 const，不是覆盖
};

int main()
{
  BadWeakBadOverride object;
  return object.what() != 0 ? 0 : 1;
}
