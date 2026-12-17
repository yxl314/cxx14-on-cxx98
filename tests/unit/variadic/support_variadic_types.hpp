// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TYPES_HPP
#define CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TYPES_HPP 1

// variadic 单元测试的共享类型辅助设施。
//
// 这里只有**测试脚手架**：用公开 typelist/null_type 拼类型表、给就地构造提供
// 对齐原始存储；不含任何被测实现细节，也不假设内部布局。
// 包含方式："unit/variadic/support_variadic_types.hpp"。

#include <cxx14/variadic/variadic.hpp>

namespace vtest
{

// 元编程 static 常量的按值读取：公开头里的 tuple_size::value / index_of::value
// 只有类内初始化、没有类外定义；若把它们直接作为 EXPECT_EQ 的 const 引用实参
// 会产生 ODR-use（链接期需要定义）。按值传参只做左值到右值的转换，不 ODR-use。
template <typename T>
inline unsigned long meta_value(T v)
{
  return static_cast<unsigned long>(v);
}

// 同上，用于 bool 结果（contains::value）。
template <typename T>
inline bool meta_bool(T v)
{
  return v != 0;
}

// 可编号的独立类型：构造深层类型表时逐元区分（元素全同会让断言没有分辨力）。
template <int N>
struct numbered
{
  enum
  {
    id = N
  };
};

// 测试脚手架：从 0 到 N-1 升序排列的 numbered 类型表
// （只使用公开的 typelist/null_type）。
template <int N, int I>
struct numbered_list_impl
{
  typedef cxx14::typelist<numbered<I>,
                          typename numbered_list_impl<N - 1, I + 1>::type> type;
};

template <int I>
struct numbered_list_impl<0, I>
{
  typedef cxx14::null_type type;
};

template <int N>
struct numbered_list
{
  typedef typename numbered_list_impl<N, 0>::type type;
};

typedef numbered_list<3>::type list3;
typedef numbered_list<8>::type list8;
typedef numbered_list<16>::type list16;
typedef numbered_list<64>::type list64;
typedef numbered_list<96>::type list96;

// 就地构造（in_place）用的原始存储：union 含 long double，用 union 的最大成员
// 对齐保证至少达到 long double 的对齐（纯 C++98 无 alignof）。
template <typename T>
struct storage
{
  union region
  {
    char bytes[sizeof(T)];
    void* pointer;
    long integer;
    double real;
    long double wide_real;
  } u;

  void* address() { return &u; }
};

} // namespace vtest

#endif // CXX14_TESTS_UNIT_VARIADIC_SUPPORT_VARIADIC_TYPES_HPP
