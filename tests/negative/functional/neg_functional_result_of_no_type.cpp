// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（B 类边界：弱结果类型只对提供 result_type 的函数对象成立；
// 无 result_type 的可调用体没有 result_of::type，必须编译失败）。
#include <cxx14/functional/functional.hpp>

struct NegNoResult
{
  int operator()(int __x) const { return __x; }
};

int main()
{
  typedef cxx14::functional_contract::result_of<NegNoResult(int)> __res;
  // NEG-EXPECT: (no type named|'type' in|is not a member|no member)
  // NEG-LINE: 无 result_type 的可调用体没有 result_of::type
  typename __res::type __v = 0;
  return (int)__v;
}
