// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std 同拒。保留；2.0.0 纯 C++98 收敛：删除 alignas 探针与 =default 声明（两者非 C++98），改以私有拷贝构造/赋值元素表达「stable_sort 不得字节拷贝绕过元素类型约束」。
// NEG-EXPECT: is private|private within this context|no matching|cannot access|calling a private constructor|within this context
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/algorithm/algorithm.hpp>

struct neg_private_copy_elem
{
  int key;
  neg_private_copy_elem() : key(0) {}
  bool operator<(const neg_private_copy_elem& other) const
  {
    return key < other.key;
  }

 private:
  neg_private_copy_elem(const neg_private_copy_elem&);
  neg_private_copy_elem& operator=(const neg_private_copy_elem&);
};

int main()
{
  neg_private_copy_elem values[4];
  for (int i = 0; i < 4; ++i)
    values[i].key = 3 - i;
  cxx14::stable_sort(values, values + 4); // NEG-LINE: 元素拷贝构造/赋值私有，排序缓冲区搬运必须经构造/赋值，不得字节拷贝绕过
  return 0;
}
