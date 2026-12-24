// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：algorithm-shuffle 是 B 类（1.0.5 B 边界）。
// C++14 std::shuffle 接受 URBG 右值（转发引用）；本库 C++98 载体把引擎形参写成
// 非 const 左值引用 `_UniformRandomNumberGenerator&` —— 临时引擎对象不可绑定，
// 证明「引擎须非 const 左值」边界真实存在（合法左值引擎语义与 std 一致，见正向
// 用例 AlgorithmModify.ShuffleEngineContractAndDeterminism）。
/* N2 依据（1.1.11）：C++14 [alg.random.shuffle] std::shuffle 接受 URBG&&（宿主对拍 std::minstd_rand(1) 通过）；C++98 无转发引用/右值绑定，本库形参为 URNG&；替代写法：具名左值引擎或引擎包装对象；不改库。 */
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/container/container.hpp>

struct Engine
{
  unsigned long operator()(unsigned long) const { return 0; }
};

int main()
{
  cxx14::vector<int> values(4, 7);
  cxx14::shuffle(values.begin(), values.end(), Engine()); // NEG-LINE: 临时引擎不可绑定非 const 左值引用
  return 0;
}

// NEG-EXPECT: no matching (function|member function)|no match for .call|no matching function for call|cannot bind
