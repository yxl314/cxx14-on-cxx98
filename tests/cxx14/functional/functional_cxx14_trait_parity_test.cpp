// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/functional/functional_cxx14_trait_parity_test.cpp
//
// functional · C++14 模式类类型 trait/异常规范精确对拍（从 C++98 单元测试迁入）：
//   * bind/mem_fn/reference_wrapper/function 的构造与 nothrow trait；
//   * `hash<std::string>` / `hash<std::wstring>` 的 noexcept 对拍（1.1.5 X-2）。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>

namespace
{

struct Nullary
{
  int operator()() const { return 7; }
};

struct Unary
{
  int operator()(int v) const { return v + 1; }
};

struct Widget
{
  Widget() : value(0) {}
  explicit Widget(int v) : value(v) {}

  int read() { return value; }
  int read_const() const { return value; }

  int value;
};

typedef decltype(cxx14::bind(Nullary())) nullary_bind_type;
typedef decltype(cxx14::bind(Unary(), 4)) unary_bind_type;
typedef decltype(cxx14::mem_fn(&Widget::read_const)) const_read_mem_fn_type;
typedef decltype(cxx14::mem_fn(&Widget::read)) read_mem_fn_type;
typedef decltype(cxx14::mem_fn(&Widget::value)) data_mem_fn_type;

typedef int (Widget::*widget_const_pmf)() const;
typedef int (Widget::*widget_pmf)();
typedef int Widget::*widget_pmd;

// bind 结果类型构造 trait。
static_assert(cxx14::is_constructible<nullary_bind_type, Nullary>::value,
              "bind 结果可由原可调用体构造");
static_assert(cxx14::is_constructible<nullary_bind_type, cxx14::tag<Nullary> >::value,
              "bind 结果可由 tag 载体构造");
static_assert(cxx14::is_constructible<unary_bind_type, Unary, int>::value,
              "已绑定实参的 bind 结果可由原可调用体与绑定实参构造");

// mem_fn / _Mem_fn 构造 trait。
static_assert(cxx14::is_constructible<const_read_mem_fn_type, widget_const_pmf>::value,
              "mem_fn(const 成员函数指针) 结果可由同型成员指针构造");
static_assert(cxx14::is_nothrow_constructible<const_read_mem_fn_type,
                                             widget_const_pmf>::value,
              "mem_fn(const 成员函数指针) 结果构造应 nothrow");
static_assert(cxx14::is_nothrow_constructible<read_mem_fn_type, widget_pmf>::value,
              "mem_fn(成员函数指针) 结果构造应 nothrow");
static_assert(cxx14::is_nothrow_constructible<data_mem_fn_type, widget_pmd>::value,
              "mem_fn(成员数据指针) 结果构造应 nothrow");
static_assert(std::is_nothrow_constructible<const_read_mem_fn_type,
                                            widget_const_pmf>::value
                  == cxx14::is_nothrow_constructible<const_read_mem_fn_type,
                                                     widget_const_pmf>::value,
              "mem_fn 构造 nothrow trait 与 std 对同型对象一致");

// reference_wrapper 构造 trait（与 C++14 [refwrap.const] 一致）。
static_assert(cxx14::is_nothrow_constructible<cxx14::reference_wrapper<int>,
                                              int &>::value,
              "reference_wrapper<int>(int&) 应 nothrow");
static_assert(cxx14::is_nothrow_constructible<cxx14::reference_wrapper<const int>,
                                              cxx14::reference_wrapper<int> >::value,
              "reference_wrapper 包装-包装转换构造应 nothrow");
static_assert(std::is_nothrow_constructible<std::reference_wrapper<const int>,
                                            std::reference_wrapper<int> >::value
                  == cxx14::is_nothrow_constructible<
                      cxx14::reference_wrapper<const int>,
                      cxx14::reference_wrapper<int> >::value,
              "reference_wrapper 转换构造 nothrow trait 与 std 一致");

// function 构造 trait（与 std::function 对拍；move/nothrow-move 差异属 1.1.5 B 类。
static_assert(cxx14::is_constructible<cxx14::function<int()>, Nullary>::value,
              "function<int()> 可由 Nullary 构造");
static_assert(cxx14::is_constructible<cxx14::function<int()>,
                                      cxx14::tag<cxx14::function<int()> > >::value,
              "function<int()> 可由 tag<function> 移动载体构造");
static_assert(cxx14::is_default_constructible<cxx14::function<int()> >::value,
              "function<int()> 应可默认构造");
static_assert(cxx14::is_nothrow_default_constructible<cxx14::function<int()> >::value,
              "function<int()> 默认构造应 nothrow");
static_assert(cxx14::is_copy_constructible<cxx14::function<int()> >::value,
              "function<int()> 应可拷贝构造");
static_assert(cxx14::is_copy_constructible<cxx14::function<int()> >::value
                  == std::is_copy_constructible<std::function<int()> >::value,
              "function 拷贝构造 trait 与 std 一致");
static_assert(cxx14::is_copy_assignable<cxx14::function<int()> >::value
                  == std::is_copy_assignable<std::function<int()> >::value,
              "function 拷贝赋值 trait 与 std 一致");
static_assert(cxx14::is_default_constructible<cxx14::bad_function_call>::value,
              "bad_function_call 应可默认构造");

} // namespace

TEST(FunctionalCxx14TraitParity, ClassTraitsMatchStd)
{
  EXPECT_TRUE((cxx14::is_constructible<nullary_bind_type, Nullary>::value));
  EXPECT_TRUE((cxx14::is_constructible<nullary_bind_type, cxx14::tag<Nullary> >::value));
  EXPECT_TRUE((cxx14::is_constructible<unary_bind_type, Unary, int>::value));

  EXPECT_TRUE((cxx14::is_nothrow_constructible<const_read_mem_fn_type,
                                               widget_const_pmf>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<data_mem_fn_type, widget_pmd>::value));

  EXPECT_TRUE((cxx14::is_nothrow_constructible<cxx14::reference_wrapper<int>,
                                               int &>::value));
  EXPECT_TRUE((cxx14::is_nothrow_constructible<cxx14::reference_wrapper<const int>,
                                               cxx14::reference_wrapper<int> >::value));

  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<cxx14::function<int()> >::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::function<int()> >::value));
  EXPECT_TRUE((cxx14::is_default_constructible<cxx14::bad_function_call>::value));
}

TEST(FunctionalCxx14TraitParity, StringHashNoexceptMatchesStd)
{
  const std::string text("cxx14 functional hash");
  EXPECT_EQ(noexcept(std::hash<std::string>()(text)),
            noexcept(cxx14::hash<std::string>()(text)));
  EXPECT_TRUE(noexcept(cxx14::hash<std::string>()(text)));
  EXPECT_EQ(cxx14::hash<std::string>()(text), cxx14::hash<std::string>()(text));

  const std::wstring wide(L"cxx14 functional hash");
  EXPECT_EQ(noexcept(std::hash<std::wstring>()(wide)),
            noexcept(cxx14::hash<std::wstring>()(wide)));
  EXPECT_TRUE(noexcept(cxx14::hash<std::wstring>()(wide)));
  EXPECT_EQ(cxx14::hash<std::wstring>()(wide), cxx14::hash<std::wstring>()(wide));

  // 整型/浮点/指针特化：notrow 对拍（值不要求与 std 相同）。
  EXPECT_EQ(noexcept(std::hash<int>()(1)), noexcept(cxx14::hash<int>()(1)));
  EXPECT_EQ(noexcept(std::hash<double>()(1.5)), noexcept(cxx14::hash<double>()(1.5)));
  int value = 0;
  EXPECT_EQ(noexcept(std::hash<int *>()(&value)),
            noexcept(cxx14::hash<int *>()(&value)));
}
