// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// B 类：launch 模拟 scoped enum 的带值构造只接受嵌套 _enum（GCC 6.4 launch 为
// enum class，future:127-131），int 不隐式转换到 launch。1.1.9 去掉默认实参后
// launch() 值初始化为 0；带值仍须显式 launch(launch::async) 或 launch::async。
// 若未来改成接受 int 的隐式转换构造，本用例将不再失败。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-STD: c++14
// NEG-EXPECT: invalid conversion|no viable conversion|no matching|cannot convert

cxx14::launch make_launch()
{
  return 1; // NEG-LINE: int 不隐式转换到 launch
}

int main()
{
  return static_cast<int>(make_launch());
}
