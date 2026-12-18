// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：容器拷贝构造对 move-only 元素必须失败（C++14 [container.reqmts]：
// 拷贝构造要求元素 CopyInsertable；本库 C++98 载体下元素拷贝构造为 private）。
// 注意：vector 的拷贝构造**声明存在**（is_copy_constructible 为真，与 std 一致），
// 失败发生在实例化元素拷贝处——因此这里锁的是「实际拷贝必须编译失败」。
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
  cxx14::vector<PrivCopy> a;
  cxx14::vector<PrivCopy> b(a); // NEG-LINE: 元素私有拷贝 → 容器拷贝实例化失败
  (void)b;
  return 0;
}

// NEG-EXPECT: is private|within this context|calling a private|private constructor|inaccessible|cannot access
