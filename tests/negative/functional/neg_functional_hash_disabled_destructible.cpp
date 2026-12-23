// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（P0-3：禁用 hash 主模板声明面锁定 GCC 6.4 —— 不可析构）。
// NEG-STD: c++14
#include <cxx14/functional/functional.hpp>

struct __NegHashPlainDtor
{
};

typedef cxx14::hash<__NegHashPlainDtor> __NegHashPlainDtorT;
extern __NegHashPlainDtorT __neg_hash_plain_dtor_src;

int main()
{
  // NEG-EXPECT: (deleted|is private|private within this context|no matching function|no match for|cannot access)
  // NEG-LINE: hash<普通类> 析构被删/私有（GCC 6.4 __hash_enum<T,false> 私有析构）
  __neg_hash_plain_dtor_src.~__NegHashPlainDtorT();
  return 0;
}
