// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。


// 异常规范守护（docs/test-contract/smart_ptr.md S5 / GCC 6.4 `bits/shared_ptr_base.h:860`
// `shared_ptr(const __weak_ptr<_Tp, _Lp>&)` 无 noexcept）：构造可能因 weak_ptr
// 过期而抛 `bad_weak_ptr`。若实现被误标 noexcept，下方断言成立并编译通过；
// 正确实现下本断言成立（noexcept 求值为 false）→ 必然失败，从而暴露回归。
// 这是 [[noreturn]]/异常规范属性的负向面（不是 B 类库边界）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/smart_ptr/smart_ptr.hpp>

static_assert(noexcept(cxx14::shared_ptr<int>(cxx14::weak_ptr<int>())), // NEG-LINE
              "shared_ptr(const weak_ptr&) may throw bad_weak_ptr; this guard must fail");

int main()
{
  return 0;
}
