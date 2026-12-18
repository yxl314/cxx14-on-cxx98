// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// move 单元测试：ref 限定 / 左右值对象调用 / ref 返回与绑定边界（1.1.2 第一轮）。
//
// 审计面（docs/验证/1.1.2/move.md）：
//   * `tag<T&>` 的引用归一必须覆盖**函数引用**与**函数类型**（C++14 侧对应
//     函数右值引用：`std::get<0>(std::move(std::pair<void(&)(), int>))` 为
//     `void(&&)()`）。1.1.1 的 tag 双单参构造（tag(T&) 与 tag(T*)）在函数左值
//     实参下因「函数引用绑定 vs 函数→函数指针转换」二义 → `tag<void(&)()>`
//     不可构造、utility 层 pair<void(&)(), V> 的 tag 版 get 硬错误（本轮 P0，
//     已修复：载体存储构造标记 + 函数类型取址分派）。
//   * 数组引用标签 `tag<T(&)[N]>` / `tag<T[N]>` 的取址与写穿；数组/函数左值
//     经 move()/fwd()/forward()/move_if_noexcept() 的引用返回与绑定。
//   * 左右值调用边界：move/forward/exchange/swap 对左值/右值/const/volatile
//     实参的接受面（负向由桌面探针 `run_move_ref_probes.py` 登记；本 TU 只做
//     可通过的正向契约）。
//   * 载体内部存储构造标记（tag_storage_tag）不改变 rvalue 载体语义（回归）。
//
// 只使用公开接口：<cxx14/move/move.hpp> 与 <cxx14/utility/utility.hpp>（pair 的
// tag 版 get 是本轮 P0 的可观察入口，move 契约 #3 明确 tag<T&> 用于 utility 层
// pair<T&,U>）；无平台/编译器/标准分支。
#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/utility/utility.hpp>

namespace
{

int invoked_value = 0;

void function_zero_arg() { invoked_value = 1; }
void function_one_arg(int value) { invoked_value = value; }
long function_return_long() { return 7L; }

int one_dimensional[3] = { 1, 2, 3 };
const int const_array[3] = { 4, 5, 6 };

} // namespace

// CONTRACT: move:3 —— tag<T&> 引用归一：函数引用/函数类型标签可构造、get() 返回
// 同一函数引用（C++14 侧对应函数右值引用 ref 边界）。
TEST(MoveRefBoundary, TagFunctionReferenceConstruction)
{
  cxx14::tag<void (&)()> zero_tag(function_zero_arg);
  void (&zero_reference)() = zero_tag.get();
  EXPECT_TRUE(&zero_reference == &function_zero_arg);
  zero_reference();
  EXPECT_EQ(1, invoked_value);

  cxx14::tag<void (&)(int)> one_tag(function_one_arg);
  one_tag.get()(42);
  EXPECT_EQ(42, invoked_value);

  cxx14::tag<long (&)()> return_tag(function_return_long);
  EXPECT_EQ(7L, return_tag.get()());

  /* const tag<T>& 上 get() 同样返回可调用引用（借用标记语义）。 */
  const cxx14::tag<void (&)()> &const_view = zero_tag;
  const_view.get()();
  EXPECT_EQ(1, invoked_value);
}

// CONTRACT: move:3 —— 函数类型（非引用）标签：tag_value 归一到函数类型，
// get() 返回函数左值引用；C++14 侧对应函数类型右值引用。
TEST(MoveRefBoundary, TagFunctionTypeConstruction)
{
  cxx14::tag<void ()> zero_tag(function_zero_arg);
  zero_tag.get()();
  EXPECT_EQ(1, invoked_value);

  cxx14::tag<long ()> return_tag(function_return_long);
  EXPECT_EQ(7L, return_tag.get()());
}

// CONTRACT: move:3 —— tag<T&> 数组引用归一：可构造、get() 返回原数组引用、
// 元素写穿；const 数组标签返回 const 引用；数组类型标签同样可用。
TEST(MoveRefBoundary, TagArrayReferenceNormalization)
{
  int mutable_array[3] = { 1, 2, 3 };
  int (&mutable_reference)[3] = mutable_array;
  cxx14::tag<int (&)[3]> mutable_tag(mutable_reference);
  mutable_tag.get()[1] = 20;
  EXPECT_EQ(20, mutable_array[1]);
  EXPECT_TRUE(&mutable_tag.get()[0] == &mutable_array[0]);

  cxx14::tag<int[3]> array_type_tag(mutable_array);
  array_type_tag.get()[2] = 30;
  EXPECT_EQ(30, mutable_array[2]);

  const int (&const_reference)[3] = const_array;
  cxx14::tag<const int (&)[3]> const_tag(const_reference);
  const int (&read_only)[3] = const_tag.get();
  EXPECT_TRUE(&read_only[0] == &const_array[0]);
  EXPECT_EQ(6, read_only[2]);

  EXPECT_TRUE((cxx14::is_tag<cxx14::tag<int (&)[3]> >::value));
  EXPECT_TRUE((cxx14::is_tag<cxx14::tag<void (&)()> >::value));
  EXPECT_TRUE((cxx14::is_tag<cxx14::tag<void ()> >::value));
}

// CONTRACT: move:3 —— P0 回归：utility pair 的元素为函数引用时，tag 版 get
// （pair 右值转移入口）必须可构造 tag<函数引用> 并调用（C++14：
// std::get<0>(std::move(pair<void(&)(), int>)) 为 void(&&)()，合法 ref 边界）。
TEST(MoveRefBoundary, PairFunctionReferenceTagGet)
{
  invoked_value = 0;
  cxx14::pair<void (&)(), int> owner(function_zero_arg, 11);
  cxx14::tag<void (&)()> moved = cxx14::get<0>(cxx14::move(owner));
  moved.get()();
  EXPECT_EQ(1, invoked_value);
  EXPECT_EQ(11, cxx14::get<1>(owner));

  cxx14::pair<void (&)(int), int> with_arg(function_one_arg, 12);
  cxx14::tag<void (&)(int)> moved_with_arg = cxx14::get<0>(cxx14::move(with_arg));
  moved_with_arg.get()(43);
  EXPECT_EQ(43, invoked_value);
}

// CONTRACT: move:3 —— pair 元素为数组引用时 tag 版 get：构造 tag<数组引用>、
// 元素写穿（与 C++14 pair 引用成员 + std::get 右值形态可观察一致）。
TEST(MoveRefBoundary, PairArrayReferenceTagGet)
{
  int elements[3] = { 7, 8, 9 };
  int (&reference)[3] = elements;
  cxx14::pair<int (&)[3], int> owner(reference, 13);
  cxx14::tag<int (&)[3]> moved = cxx14::get<0>(cxx14::move(owner));
  moved.get()[1] = 80;
  EXPECT_EQ(80, elements[1]);
  EXPECT_EQ(13, cxx14::get<1>(owner));
}

// CONTRACT: move:6 —— move()/fwd()/forward() 对数组/函数左值的引用返回与绑定：
// 数组返回同 cv 引用（no-op）、函数返回函数左值引用（no-op）。
TEST(MoveRefBoundary, MoveForwardArrayAndFunctionReferences)
{
  int (&moved_array)[3] = cxx14::move(one_dimensional);
  moved_array[0] = 10;
  EXPECT_EQ(10, one_dimensional[0]);

  const int (&forwarded_array)[3] = cxx14::fwd(const_array);
  EXPECT_TRUE(&forwarded_array[0] == &const_array[0]);

  void (&moved_function)() = cxx14::move(function_zero_arg);
  EXPECT_TRUE(&moved_function == &function_zero_arg);
  void (&forwarded_function)() = cxx14::forward(function_zero_arg);
  EXPECT_TRUE(&forwarded_function == &function_zero_arg);

  const int (&noexcept_array)[3] = cxx14::move_if_noexcept(const_array);
  EXPECT_TRUE(&noexcept_array[0] == &const_array[0]);
  void (&noexcept_function)() = cxx14::move_if_noexcept(function_zero_arg);
  EXPECT_TRUE(&noexcept_function == &function_zero_arg);
}

// CONTRACT: move:4 —— 载体内部存储构造标记不改变 rvalue 载体语义（本轮 tag 构造
// 调整的回归）：构造/复制即转移/消费/释放均与原行为一致。
TEST(MoveRefBoundary, RvalueCarrierSemanticsUnchanged)
{
  int source_value = 21;
  cxx14::rvalue<int> carrier(source_value); /* rvalue(T&) 构造即窃取/拷贝 */
  EXPECT_FALSE(carrier.empty());
  EXPECT_EQ(21, carrier.get());

  cxx14::rvalue<int> transferred(carrier); /* 复制即转移 */
  EXPECT_TRUE(carrier.empty());
  EXPECT_FALSE(transferred.empty());

  cxx14::tag<int> tag_view = cxx14::move(transferred); /* ④ 载体 -> tag 借用 */
  EXPECT_EQ(21, tag_view.get());

  int target(tag_view.get());
  EXPECT_EQ(21, target);
}

// CONTRACT: move:14 —— 数组 swap 的左右值边界：左值数组可交换（含二维递归），
// 自交换 no-op；右值/const 数组不参与重载（负向由探针登记）。
TEST(MoveRefBoundary, SwapArrayLvalueBoundary)
{
  int left[2] = { 1, 2 };
  int right[2] = { 3, 4 };
  cxx14::swap(left, right);
  EXPECT_EQ(3, left[0]);
  EXPECT_EQ(1, right[0]);

  int matrix_left[2][2] = { { 1, 2 }, { 3, 4 } };
  int matrix_right[2][2] = { { 5, 6 }, { 7, 8 } };
  cxx14::swap(matrix_left, matrix_right);
  EXPECT_EQ(5, matrix_left[0][0]);
  EXPECT_EQ(1, matrix_right[0][0]);

  cxx14::swap(left, left); /* 自交换 no-op */
  EXPECT_EQ(3, left[0]);
}
