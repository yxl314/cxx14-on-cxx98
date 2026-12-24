// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.9 声明与链接审查（tuple:K14/K15）：`tuple_size<tuple<...>>::value` 是
// `integral_constant` 的只读静态成员，唯一类外定义实体落在 type_traits.hpp；
// 用户代码不得对其赋值。C++14 档以赋值触发只读错误，锁定静态成员只读边界。
// NEG-STD: c++14
// NEG-EXPECT: assignment of read-only|cannot assign to variable|read-only variable
#include <cxx14/tuple/tuple.hpp>

int main()
{
  cxx14::tuple_size<cxx14::tuple<int, char> >::value = 5; // NEG-LINE
  return 0;
}
