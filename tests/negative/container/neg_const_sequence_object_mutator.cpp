// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：const 序列容器对象不得调用修改器（C++14 [container.requirements]
// 要求 const 对象只读；cxx14 用 const 成员函数限定实现 const 传播）。
// 1.1.1 const-volatile-mutable 轮次：const 对象 API 的正向由
// unit/container/const_volatile_mutable_test.cpp 锁定，这里锁反向。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  const cxx14::vector<int> &cv = v;
  cv.push_back(2); // NEG-LINE: const 对象不得修改容器（push_back 非 const 成员）
  return 0;
}

// NEG-EXPECT: discards qualifiers|no matching (member )?function|no match for|cannot bind|not viable
