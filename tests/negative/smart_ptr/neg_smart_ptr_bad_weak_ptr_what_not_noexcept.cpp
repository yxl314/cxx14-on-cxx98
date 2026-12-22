// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。


// 异常规范守护（docs/test-contract/smart_ptr.md S20 / GCC 6.4
// `reference/bits/shared_ptr_base.h:72` `virtual char const* what() const noexcept;`）：
// `bad_weak_ptr::what()` 必须 noexcept。若实现漏标 noexcept（例如只写旧式
// throw() 或裸声明），下方断言成立并编译通过；正确实现下 `!noexcept(...)` 为
// false → 必然失败，暴露 noexcept 回归。
// 这是 [[noreturn]]/异常规范属性的负向面（不是 B 类库边界）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/smart_ptr/smart_ptr.hpp>

static_assert(!noexcept(cxx14::bad_weak_ptr().what()), // NEG-LINE
              "bad_weak_ptr::what() must be noexcept; this guard must fail");

int main()
{
  return 0;
}
