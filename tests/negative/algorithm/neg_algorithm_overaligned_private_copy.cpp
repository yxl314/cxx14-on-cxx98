// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（A 类访问控制，C++14 [class.copy]/1、[alg.stable_sort]；1.1.8 对齐审查）：
// over-aligned 元素的稳定排序临时缓冲区必须在原始存储上逐个构造/搬移元素，
// 不得为规避对齐问题而对元素做字节拷贝。下面类型 alignas(64)，拷贝构造/赋值
// default 且 private——它仍是可平凡复制类型；若实现走 memcpy/字节拷贝捷径，
// 本用例会编译通过（COMPILED → FAIL）。正确实现经 placement-new 构造与
// move/copy 赋值，必须因拷贝构造/赋值不可访问而编译失败。
// 不引用任何内部名。
// N1 依据（1.1.11）：C++14 [alg.stable_sort] 元素需可构造/可赋值；宿主 std::stable_sort 对同类 private-copy 类型对拍同样失败。
// NEG-STD: c++14
// NEG-EXPECT: is private|within this context|private constructor|cannot access
#include <cxx14/algorithm/algorithm.hpp>

struct alignas(64) neg_overaligned_private_copy
{
  int key;
  neg_overaligned_private_copy() : key(0) {}
  bool operator<(const neg_overaligned_private_copy& other) const
  {
    return key < other.key;
  }

 private:
  neg_overaligned_private_copy(const neg_overaligned_private_copy&) = default;
  neg_overaligned_private_copy& operator=(
      const neg_overaligned_private_copy&) = default;
};

int main()
{
  alignas(64) neg_overaligned_private_copy values[4];
  for (int i = 0; i < 4; ++i)
    values[i].key = 3 - i;
  cxx14::stable_sort(values, values + 4); // NEG-LINE: over-aligned 缓冲区仍须构造/赋值元素，不得字节拷贝绕过私有拷贝
  return 0;
}
