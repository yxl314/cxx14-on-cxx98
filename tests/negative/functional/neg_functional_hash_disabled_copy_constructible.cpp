// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（P0-3：禁用 hash 主模板声明面锁定 GCC 6.4 —— 不可拷贝）。
// NEG-STD: c++14
#include <cxx14/functional/functional.hpp>

struct __NegHashPlainCopy
{
};

typedef cxx14::hash<__NegHashPlainCopy> __NegHashPlainCopyT;
extern __NegHashPlainCopyT __neg_hash_plain_copy_src;

int main()
{
  // NEG-EXPECT: (deleted|no matching function|no match for|no matching constructor|implicitly-deleted)
  // NEG-LINE: hash<普通类> 不可拷贝构造（GCC 6.4 __hash_enum<T,false> 私有移动构造删除隐式拷贝）
  __NegHashPlainCopyT __h(__neg_hash_plain_copy_src);
  (void)__h;
  return 0;
}
