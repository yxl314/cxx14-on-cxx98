// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（B 类边界：construct 只特化 0~8 元；9 元类型表没有匹配特化 →
// 主模板保持不完整类型，使用处必须编译失败——诚实不可用，不静默截断到 8 元）。
// 类型表本身无元数上限（这里用手写 9 层嵌套表验证），但 construct 分派只到 8。
// 1.1.11 分类：N2（C++14 合法 9 构参但 C++98 载体 0~8 定长近似；B16 边界）。
//   替代写法：拆成 ≤8 元分步构造（先构造聚合/临时对象再传入）或直接 `new T(...)`；
//   类型表侧手写 `typelist<...>` 无上限，`construct` 仅 0~8。
#include <cxx14/variadic/variadic.hpp>

struct NegNineTarget
{
  int v;
  NegNineTarget(int, int, int, int, int, int, int, int, int) : v(0) {}
};

typedef cxx14::typelist<
    int, cxx14::typelist<
             int, cxx14::typelist<
                      int, cxx14::typelist<
                               int, cxx14::typelist<
                                        int, cxx14::typelist<
                                                 int, cxx14::typelist<
                                                          int, cxx14::typelist<
                                                                   int,
                                                                   cxx14::typelist<
                                                                       int> > > > > > > > >
    nine;

int main()
{
  // NEG-EXPECT: (incomplete|no member|invalid use|implicit instantiation|no matching)
  // NEG-LINE: 9 元类型表的 construct 无特化，必须编译失败
  cxx14::variadic::construct<NegNineTarget, nine>::apply(1, 2, 3, 4, 5, 6, 7,
                                                         8, 9);
  return 0;
}
