// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 伞头单元测试（七）：ref 限定 / 左右值调用 / ref 返回与绑定（1.1.2 第一轮）。
//
// 审计面（docs/验证/1.1.2/umbrella-version.md）：
//   * `version.hpp` 的版本宏是**纯右值整型/字符串字面量表达式**：可绑 const 引用、
//     可用于常量表达式；`smart_ptr_module_version()` 返回 `const char*`（指针只读，
//     非引用），可绑 `const char* const&`，`char*` 赋值编译期拒绝（负向由探针登记）。
//   * 伞头 `cxx14.hpp` 自身无声明，其 ref 属性落点是**聚合导出的左右值/ref 接口**：
//     `cxx14::move` 的 const/volatile/数组/函数左值降级、`fwd/forward(const)`、
//     `move_if_noexcept(const)`、`swap` 的左值类/数组/pair/unique_ptr 与自交换、
//     `exchange` 的左值 obj 与 tag 入口、`ref/cref` 的左值/const 左值绑定、
//     `get` 的左值引用与右值 tag 载体——只 include 伞头即可用，且与 C++14 可观察
//     语义一致（C++14 合法形态照抄，见桌面探针 15/15）。
//   * 包含顺序/重复包含：本 TU 先 include 模块聚合头（move/utility）再 include 伞头
//     两次；ref/左右值接口与版本宏语义不因顺序/重复包含改变（契约 #3/#8）。
//   * 跨模块已知 P0 说明：伞头聚合面暴露的「pair 函数引用元素 tag 版 get」缺陷在
//     move 模块（`tag<T&>` 函数引用二义），由 1.1.2 task-59 move 分支修复；本分支
//     基线（1.1.1）尚未合并该修复，故本 TU 不重复断言该形态（报告登记跨模块依赖）。
//
// 只使用公开接口：模块聚合头与伞头；无平台/编译器/标准分支。
#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>
#include <cxx14/utility/utility.hpp>

#include <cxx14/cxx14.hpp>
// 重复包含幂等（契约 #3 的包含面部分）。
#include <cxx14/cxx14.hpp>

#include <string>

namespace
{

void reference_function() {}

struct exchange_value
{
  int value;

  explicit exchange_value(int v) : value(v) { }
  exchange_value(const cxx14::tag<exchange_value> &other)
    : value(other.get().value) { }
  exchange_value &operator=(const cxx14::tag<exchange_value> &other)
  {
    value = other.get().value;
    return *this;
  }
};

} // namespace

// CONTRACT: cxx14:8 —— 版本宏是纯右值表达式：可绑 const 引用、可作常量表达式，
// 值/编码/版本串一致；字符串宏可绑 const char* const&。
TEST(UmbrellaRef, VersionMacrosInRefAndConstContexts)
{
  const int &version_reference = CXX14_VERSION;
  EXPECT_EQ(CXX14_VERSION, version_reference);
  const int &encoded_reference = CXX14_VERSION_ENCODE(
      CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, CXX14_VERSION_PATCH);
  EXPECT_EQ(CXX14_VERSION, encoded_reference);
  const bool &atleast_reference = CXX14_VERSION_ATLEAST(
      CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, CXX14_VERSION_PATCH);
  EXPECT_TRUE(atleast_reference);
  const char *const &string_reference = CXX14_VERSION_STRING;
  EXPECT_STREQ(CXX14_VERSION_STRING, string_reference);
}

// CONTRACT: cxx14:8 —— 版本函数返回 `const char*`（指针只读、非引用）：可绑
// const 指针与 const 指针引用；内容稳定、嵌入编译期版本串；写入必须编译期拒绝。
TEST(UmbrellaRef, VersionFunctionPointerConstAndRefBinding)
{
  const char *text = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(text != 0);
  const char *const const_pointer = text;
  const char *const &pointer_reference = cxx14::smart_ptr_module_version();
  EXPECT_STREQ(const_pointer, pointer_reference);
  /* 运行期串与模块名 + 编译期版本串 + 构建标识精确一致。 */
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               pointer_reference);
  /* 同一实现返回同一字符串字面量：指针相等（只读，不复制）。 */
  EXPECT_TRUE(cxx14::smart_ptr_module_version()
              == cxx14::smart_ptr_module_version());
}

// CONTRACT: cxx14:1 —— 伞头导出的 move 左右值/ref 边界：平凡左值按值、const 左值
// 降级 const T&、volatile 左值降级 volatile T&、数组四 cv 形态、函数左值引用。
TEST(UmbrellaRef, UmbrellaMoveLvalueRefBoundaries)
{
  int value = 1;
  int copied = cxx14::move(value);
  EXPECT_EQ(1, copied);

  const int constant = 2;
  const int &constant_reference = cxx14::move(constant);
  EXPECT_TRUE(&constant_reference == &constant);

  volatile int volatile_value = 3;
  volatile int &volatile_reference = cxx14::move(volatile_value);
  EXPECT_TRUE(&volatile_reference == &volatile_value);

  int mutable_array[2] = { 4, 5 };
  int (&mutable_array_reference)[2] = cxx14::move(mutable_array);
  mutable_array_reference[0] = 40;
  EXPECT_EQ(40, mutable_array[0]);

  const int constant_array[2] = { 6, 7 };
  const int (&constant_array_reference)[2] = cxx14::move(constant_array);
  EXPECT_TRUE(&constant_array_reference[1] == &constant_array[1]);

  volatile int volatile_array[2] = { 8, 9 };
  volatile int (&volatile_array_reference)[2] = cxx14::move(volatile_array);
  EXPECT_TRUE(&volatile_array_reference[0] == &volatile_array[0]);

  void (&function_reference)() = cxx14::move(reference_function);
  EXPECT_TRUE(&function_reference == &reference_function);
}

// CONTRACT: cxx14:1 —— 伞头导出的 fwd/forward(const P&) 与 move_if_noexcept(const)
// 的 ref 返回/绑定：const 左值/数组/函数均可用。
TEST(UmbrellaRef, UmbrellaForwardAndMoveIfNoexceptRefBoundaries)
{
  const int constant = 1;
  const int &forwarded = cxx14::fwd(constant);
  const int &forwarded_explicit = cxx14::forward(constant);
  EXPECT_TRUE(&forwarded == &constant);
  EXPECT_TRUE(&forwarded_explicit == &constant);

  const int constant_array[2] = { 2, 3 };
  const int (&forwarded_array)[2] = cxx14::fwd(constant_array);
  EXPECT_TRUE(&forwarded_array[1] == &constant_array[1]);

  void (&forwarded_function)() = cxx14::forward(reference_function);
  EXPECT_TRUE(&forwarded_function == &reference_function);

  const exchange_value source(4);
  const exchange_value &fallback = cxx14::move_if_noexcept(source);
  EXPECT_TRUE(&fallback == &source);
  const int (&noexcept_array)[2] = cxx14::move_if_noexcept(constant_array);
  EXPECT_TRUE(&noexcept_array[0] == &constant_array[0]);
}

// CONTRACT: cxx14:1 —— 伞头导出的 swap 左值边界：类/数组/pair/unique_ptr 左值可交换，
// 自交换 no-op；右值/const 实参由探针登记为两侧一致拒绝。
TEST(UmbrellaRef, UmbrellaSwapLvalueBoundary)
{
  cxx14::vector<int> left_vector(2, 1);
  cxx14::vector<int> right_vector(2, 2);
  cxx14::swap(left_vector, right_vector);
  EXPECT_EQ(2, left_vector[0]);
  cxx14::swap(left_vector, left_vector);
  EXPECT_EQ(2, left_vector[0]);

  int left_array[2] = { 1, 2 };
  int right_array[2] = { 3, 4 };
  cxx14::swap(left_array, right_array);
  EXPECT_EQ(3, left_array[0]);
  EXPECT_EQ(1, right_array[0]);

  cxx14::pair<int, int> left_pair(1, 2);
  cxx14::pair<int, int> right_pair(3, 4);
  cxx14::swap(left_pair, right_pair);
  EXPECT_EQ(3, left_pair.first);

  cxx14::unique_ptr<int> left_pointer(new int(5));
  cxx14::unique_ptr<int> right_pointer(new int(6));
  cxx14::swap(left_pointer, right_pointer);
  ASSERT_TRUE(left_pointer.get() != 0);
  EXPECT_EQ(6, *left_pointer);
}

// CONTRACT: cxx14:1 —— 伞头导出的 exchange 左值 obj 边界：拷贝入口 const 新值 +
// tag 入口载体交付；obj 必须是非 const 左值（const/右值拒绝由探针登记）。
TEST(UmbrellaRef, UmbrellaExchangeLvalueAndTagEntry)
{
  int value = 1;
  const int const_new_value = 2;
  int previous = cxx14::exchange(value, const_new_value);
  EXPECT_EQ(1, previous);
  EXPECT_EQ(2, value);

  exchange_value destination(3);
  exchange_value source(4);
  cxx14::rvalue<exchange_value> old_value =
      cxx14::exchange(destination, cxx14::move(source));
  EXPECT_EQ(3, old_value.get().value);
  EXPECT_EQ(4, destination.value);
}

// CONTRACT: cxx14:1 —— 伞头导出的 ref/cref 左值边界：可写/只读绑定与写穿；
// 右值实参由探针登记为两侧一致拒绝。
TEST(UmbrellaRef, UmbrellaReferenceWrapperLvalueBoundary)
{
  int value = 5;
  cxx14::reference_wrapper<int> mutable_wrapper = cxx14::ref(value);
  mutable_wrapper.get() = 6;
  EXPECT_EQ(6, value);
  cxx14::reference_wrapper<int> copied_wrapper = mutable_wrapper;
  copied_wrapper.get() = 7;
  EXPECT_EQ(7, value);

  const int constant = 8;
  cxx14::reference_wrapper<const int> const_wrapper = cxx14::cref(constant);
  EXPECT_EQ(8, const_wrapper.get());
}

// CONTRACT: cxx14:1 —— 伞头导出的 get：左值返回引用（写穿）、const 左值返回
// const 引用（只读）、右值经 tag 载体延迟转移（C++14 对应 T&&/T& 绑定）。
TEST(UmbrellaRef, UmbrellaPairGetLvalueRvalueBoundary)
{
  cxx14::pair<int, int> pair_value(1, 2);
  int &mutable_first = cxx14::get<0>(pair_value);
  mutable_first = 10;
  EXPECT_EQ(10, pair_value.first);

  const cxx14::pair<int, int> const_pair(3, 4);
  const int &read_only_first = cxx14::get<0>(const_pair);
  EXPECT_TRUE(&read_only_first == &const_pair.first);

  cxx14::tag<int> moved_first = cxx14::get<0>(cxx14::move(pair_value));
  EXPECT_EQ(10, moved_first.get());
}

// CONTRACT: cxx14:3 —— 伞头在「先模块头、后伞头、重复伞头」的包含顺序下，ref 与
// 版本语义不变（本 TU 顶部即该顺序）。
TEST(UmbrellaRef, RefSemanticsAfterModuleFirstAndRepeatedInclude)
{
  EXPECT_EQ(CXX14_VERSION, CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR,
                                                CXX14_VERSION_MINOR,
                                                CXX14_VERSION_PATCH));
  const char *version = cxx14::smart_ptr_module_version();
  ASSERT_TRUE(version != 0);
  EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
               " (pure C++98, ported from GCC 6.4 libstdc++)",
               version);

  int value = 9;
  cxx14::vector<int> vector_value;
  vector_value.push_back(value);
  int &element = vector_value[0];
  element = 10;
  EXPECT_EQ(10, vector_value[0]);

  cxx14::pair<int, int> pair_value(1, 2);
  cxx14::swap(pair_value, pair_value);
  EXPECT_EQ(1, pair_value.first);
}

// CONTRACT: cxx14:3 —— cxx14 类左值经 cxx14::swap 交换（vector / unique_ptr）；
// `std::swap` ADL 惯用法对拍迁至
// tests/cxx14/move/move_cxx14_std_swap_test.cpp（C++98 测试不引入 std 交换惯用法）。
TEST(UmbrellaRef, Cxx14SwapOnLvalueContainersAndUniquePtr)
{
  cxx14::vector<int> left_vector(2, 1);
  cxx14::vector<int> right_vector(2, 2);
  cxx14::swap(left_vector, right_vector);
  EXPECT_EQ(2, left_vector[0]);
  EXPECT_EQ(1, right_vector[0]);

  cxx14::unique_ptr<int> left_pointer(new int(3));
  cxx14::unique_ptr<int> right_pointer(new int(4));
  cxx14::swap(left_pointer, right_pointer);
  ASSERT_TRUE(left_pointer.get() != 0);
  EXPECT_EQ(4, *left_pointer);
  EXPECT_EQ(3, *right_pointer);
}
