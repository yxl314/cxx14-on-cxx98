// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：const 关联容器对象没有 operator[]（C++14 [map.access] 的
// operator[] 为非 const 成员，const 对象不可插入默认值）。const map 上
// 取 operator[] 必须编译失败；只读访问走 at/find。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m;
  const cxx14::map<int, int> &cm = m;
  cm[0] = 1; // NEG-LINE: const map 无 operator[]（非 const 成员）
  return 0;
}

// NEG-EXPECT: discards qualifiers|no viable overloaded|no match for|cannot bind|no matching
