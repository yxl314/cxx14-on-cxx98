// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类约束，C++14 [alg.stable_sort]、[basic.stc.thread]；1.1.8 对齐/TLS 审查）：
// thread_local 的 over-aligned 元素进入算法临时缓冲区时，不因对齐分配或 TLS
// 存储期而豁免元素的可构造/可赋值要求：拷贝构造/赋值均被删除且无 tag 搬移
// 入口的类型必须编译失败；库不得以字节拷贝或伪造入口来“适配”对齐/TLS。
// 不引用任何内部名。
// N1 依据（1.1.11）：C++14 [alg.stable_sort]/[basic.stc.thread]；宿主 std::stable_sort 对 deleted-copy+thread_local 类型对拍同样失败。
// NEG-STD: c++14
// NEG-EXPECT: use of deleted|deleted function|deleted constructor|no matching constructor|no matching function
#include <cxx14/algorithm/algorithm.hpp>

struct alignas(64) neg_overaligned_tls_deleted_copy
{
  int key;
  neg_overaligned_tls_deleted_copy() : key(0) {}
  neg_overaligned_tls_deleted_copy(const neg_overaligned_tls_deleted_copy&) = delete;
  neg_overaligned_tls_deleted_copy& operator=(
      const neg_overaligned_tls_deleted_copy&) = delete;
  bool operator<(const neg_overaligned_tls_deleted_copy& other) const
  {
    return key < other.key;
  }
};

thread_local neg_overaligned_tls_deleted_copy g_neg_tls_values[4];

int main()
{
  for (int i = 0; i < 4; ++i)
    g_neg_tls_values[i].key = 3 - i;
  cxx14::stable_sort(g_neg_tls_values, g_neg_tls_values + 4); // NEG-LINE: TLS 与对齐不豁免元素可构造/可赋值要求
  return 0;
}
