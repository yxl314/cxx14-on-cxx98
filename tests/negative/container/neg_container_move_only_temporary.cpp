// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例（B 类可复现边界）：C++98 无右值引用，**裸临时量不能打 tag 移动**
// （tag 构造 explicit；move.hpp 文件头已登记）。C++14 `v.push_back(T())` 走
// `push_back(T&&)` 移动；cxx14 同形态退回 `const T&` 拷贝，move-only 元素因此
// 编译失败。移植写法：先具名左值，再 `v.push_back(cxx14::move(x))`。
#include <cxx14/container/container.hpp>

class PrivCopy
{
public:
  PrivCopy() { }
private:
  PrivCopy(const PrivCopy &);
  PrivCopy &operator=(const PrivCopy &);
};

int main()
{
  cxx14::vector<PrivCopy> v;
  v.push_back(PrivCopy()); // NEG-LINE: 临时量不能打 tag -> 退回拷贝 -> 私有拷贝失败
  (void)v;
  return 0;
}

// NEG-EXPECT: is private|within this context|calling a private|private constructor|inaccessible|cannot access
