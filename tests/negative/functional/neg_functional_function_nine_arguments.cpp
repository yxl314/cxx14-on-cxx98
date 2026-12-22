// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（B 类边界：C++98 定长分派，std::function 只有 0~8 元 9 个偏特化；
// 9 元签名是不完整类型 —— 诚实不可用，不是静默截断）。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: (incomplete type|incomplete|no type named|implicit instantiation of undefined template)
  // NEG-LINE: function<int(int*9)> 无 9 元偏特化，实例化即编译失败
  cxx14::function<int(int, int, int, int, int, int, int, int, int)> __f;
  (void)__f;
  return 0;
}
