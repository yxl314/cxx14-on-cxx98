// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// umbrella/version · C++14 标准模式测试（1.1.7 virtual / override / final 审计）
//
// 1.1.7 T0 在平台层新增 override/final 适配宏（C++14+ 展开为语言关键字，
// C++98/C++11 展开为空）并提供内部 is_final 能力入口；库内 6 个公开多态类与
// 若干异常/智能指针类据此在 C++14 档启用编译器 override/final 校验。本测试只
// include 伞头 <cxx14/cxx14.hpp>，从用户代码视角固化 1.1.7 对外契约：
//   * 6 个公开多态类（nested_exception、error_category、system_error、
//     bad_function_call、bad_weak_ptr、future_error）均可被用户类继承，用户直接
//     使用标准 C++14 `override` 覆写虚函数即可通过签名检查；经基类指针虚派发、
//     经基类指针 delete 调用派生析构、dynamic_cast 至派生类均按 C++14 语义工作。
//   * 用户 `final` 类与伞头各模块按 C++14 语义协作：final error_category 派生
//     可实例化并参与 error_code/error_condition；final 异常经 throw_with_nested
//     按 GCC 6.4 守卫语义原样抛出（不包装为 nested_exception）；final 空类进入
//     tuple 时关闭 EBO；final 哈希/相等函子可用于 unordered_set。
//   * throw_with_nested / rethrow_if_nested / nested_exception 的 C++14 行为与
//     宿主 std 同表达式对拍（同表达式、同观察值）。
// 边界（诚实登记）：
//   * C++98/C++11 档内库宏展开为空，无 override/final 关键字语义（B 类边界，
//     由 tests/unit 的 C++98 语义测试与负向用例互补验证）；本 TU 仅 C++14 档。
//   * cxx14::is_final 不导出（C 类）；负向用例固化其缺失，用户应使用 std::is_final。
//   * 用户 final 类不可再派生属编译错误，由负向用例固化；本 TU 不实例化该错误。
//   * `__is_final` 是编译器内建、库内部/兼容入口，不是公开 API；本测试不引用。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_set>

namespace
{

int umbrella_nested_dtor_count = 0;

// ---- 6 个公开多态类的用户派生类：只用标准 C++14 override 关键字 ----

struct umbrella_probe_category : cxx14::error_category
{
  const char *name() const noexcept override
  { return "umbrella_probe_category"; }

  std::string message(int __value) const override
  { return "umb:" + std::to_string(__value); }

  cxx14::error_condition
  default_error_condition(int __value) const noexcept override
  { return cxx14::error_condition(__value + 100, *this); }

  bool equivalent(int __value,
                  const cxx14::error_condition &__cond) const noexcept override
  { return &__cond.category() == this && __cond.value() == __value + 100; }

  bool equivalent(const cxx14::error_code &__code,
                  int __value) const noexcept override
  { return &__code.category() == this && __code.value() == __value; }
};

struct umbrella_final_category final : cxx14::error_category
{
  const char *name() const noexcept override
  { return "umbrella_final_category"; }

  std::string message(int __value) const override
  { return "umb-final:" + std::to_string(__value); }
};

struct umbrella_probe_system_error : cxx14::system_error
{
  int marker;

  explicit umbrella_probe_system_error(int __value,
                                       const cxx14::error_category &__cat)
    : cxx14::system_error(__value, __cat), marker(17)
  { }

  const char *what() const noexcept override
  { return "umbrella_probe_system_error"; }
};

struct umbrella_probe_bad_function_call : cxx14::bad_function_call
{
  const char *what() const noexcept override
  { return "umbrella_probe_bad_function_call"; }
};

struct umbrella_probe_bad_weak_ptr : cxx14::bad_weak_ptr
{
  const char *what() const noexcept override
  { return "umbrella_probe_bad_weak_ptr"; }
};

struct umbrella_probe_future_error : cxx14::future_error
{
  explicit umbrella_probe_future_error(cxx14::error_code __ec)
    : cxx14::future_error(__ec)
  { }

  const char *what() const noexcept override
  { return "umbrella_probe_future_error"; }
};

struct umbrella_probe_nested_exception : cxx14::nested_exception
{
  ~umbrella_probe_nested_exception() noexcept override
  { ++umbrella_nested_dtor_count; }
};

// ---- 用户 final 类型与对照异常类型 ----

struct umbrella_final_exception final : std::runtime_error
{
  explicit umbrella_final_exception(const char *__what)
    : std::runtime_error(__what)
  { }
};

struct umbrella_plain_exception : std::runtime_error
{
  explicit umbrella_plain_exception(const char *__what)
    : std::runtime_error(__what)
  { }
};

struct umbrella_final_empty final
{
};

struct umbrella_final_hash final
{
  std::size_t operator()(int __value) const noexcept
  { return static_cast<std::size_t>(__value) * 7u; }
};

struct umbrella_final_equal final
{
  bool operator()(int __lhs, int __rhs) const noexcept
  { return __lhs == __rhs; }
};

// ---- 6 个公开多态类的多态/虚析构/抽象性契约 ----

static_assert(std::is_polymorphic<cxx14::nested_exception>::value,
              "nested_exception must be polymorphic");
static_assert(std::has_virtual_destructor<cxx14::nested_exception>::value,
              "nested_exception must have virtual destructor");
static_assert(std::is_abstract<cxx14::error_category>::value,
              "error_category must be abstract");
static_assert(std::is_polymorphic<cxx14::error_category>::value,
              "error_category must be polymorphic");
static_assert(std::has_virtual_destructor<cxx14::error_category>::value,
              "error_category must have virtual destructor");
static_assert(std::is_base_of<std::runtime_error, cxx14::system_error>::value,
              "system_error must derive from std::runtime_error");
static_assert(std::is_polymorphic<cxx14::system_error>::value,
              "system_error must be polymorphic");
static_assert(std::has_virtual_destructor<cxx14::system_error>::value,
              "system_error must have virtual destructor");
static_assert(std::is_base_of<std::exception, cxx14::bad_function_call>::value,
              "bad_function_call must derive from std::exception");
static_assert(std::has_virtual_destructor<cxx14::bad_function_call>::value,
              "bad_function_call must have virtual destructor");
static_assert(std::is_base_of<std::exception, cxx14::bad_weak_ptr>::value,
              "bad_weak_ptr must derive from std::exception");
static_assert(std::has_virtual_destructor<cxx14::bad_weak_ptr>::value,
              "bad_weak_ptr must have virtual destructor");
static_assert(std::is_base_of<std::logic_error, cxx14::future_error>::value,
              "future_error must derive from std::logic_error");
static_assert(std::has_virtual_destructor<cxx14::future_error>::value,
              "future_error must have virtual destructor");

// ---- 用户 final 类型语义（final 关键字在 C++14 档真实生效）----

static_assert(std::is_final<umbrella_final_category>::value,
              "final error_category derivation must be final");
static_assert(std::is_final<umbrella_final_exception>::value,
              "final exception derivation must be final");
static_assert(std::is_final<umbrella_final_empty>::value,
              "final empty type must be final");
static_assert(std::is_final<umbrella_final_hash>::value,
              "final hash functor must be final");
static_assert(std::is_final<umbrella_final_equal>::value,
              "final equal functor must be final");
static_assert(!std::is_final<umbrella_probe_category>::value,
              "non-final error_category derivation must not be final");

TEST(UmbrellaCxx14OverrideFinal, PublicPolymorphicClassesSupportUserOverride)
{
  umbrella_probe_category probe_cat;
  cxx14::error_category *cat_base = &probe_cat;
  EXPECT_EQ(std::string("umbrella_probe_category"), cat_base->name());
  EXPECT_EQ(std::string("umb:7"), cat_base->message(7));

  cxx14::error_condition cond = cat_base->default_error_condition(7);
  EXPECT_EQ(107, cond.value());
  EXPECT_TRUE(&cond.category() == &probe_cat);
  EXPECT_TRUE(cat_base->equivalent(7, cxx14::error_condition(107, probe_cat)));
  EXPECT_FALSE(cat_base->equivalent(7, cxx14::error_condition(108, probe_cat)));

  cxx14::error_code ec(7, probe_cat);
  EXPECT_TRUE(cat_base->equivalent(ec, 7));
  EXPECT_FALSE(cat_base->equivalent(ec, 8));
  EXPECT_EQ(std::string("umb:7"), ec.message());
  EXPECT_EQ(107, cat_base->default_error_condition(ec.value()).value());

  // 用户 final error_category 派生：可实例化、经基类指针虚派发与多态删除。
  cxx14::error_category *final_cat = new umbrella_final_category();
  EXPECT_EQ(std::string("umbrella_final_category"), final_cat->name());
  EXPECT_EQ(std::string("umb-final:3"), final_cat->message(3));
  EXPECT_NE(nullptr, dynamic_cast<umbrella_final_category *>(final_cat));
  delete final_cat;

  // system_error：派生类 what() override + 经基类指针/基类异常层次派发。
  umbrella_probe_system_error probe_sys(7, probe_cat);
  cxx14::system_error *sys_base = &probe_sys;
  std::runtime_error *rt_base = &probe_sys;
  std::exception *exc_base = &probe_sys;
  EXPECT_EQ(std::string("umbrella_probe_system_error"), sys_base->what());
  EXPECT_EQ(17, probe_sys.marker);
  EXPECT_EQ(7, sys_base->code().value());
  EXPECT_TRUE(&sys_base->code().category() == &probe_cat);
  EXPECT_NE(nullptr, dynamic_cast<umbrella_probe_system_error *>(rt_base));
  EXPECT_NE(nullptr, dynamic_cast<cxx14::system_error *>(exc_base));

  // bad_function_call：用户覆写 what()，经基类指针删除须调用派生析构。
  cxx14::bad_function_call *bfc = new umbrella_probe_bad_function_call();
  EXPECT_EQ(std::string("umbrella_probe_bad_function_call"), bfc->what());
  EXPECT_NE(nullptr, dynamic_cast<umbrella_probe_bad_function_call *>(bfc));
  std::exception *bfc_exc = bfc;
  EXPECT_NE(nullptr, dynamic_cast<cxx14::bad_function_call *>(bfc_exc));
  delete bfc;

  // bad_weak_ptr：同上。
  cxx14::bad_weak_ptr *bwp = new umbrella_probe_bad_weak_ptr();
  EXPECT_EQ(std::string("umbrella_probe_bad_weak_ptr"), bwp->what());
  EXPECT_NE(nullptr, dynamic_cast<umbrella_probe_bad_weak_ptr *>(bwp));
  delete bwp;

  // future_error：用户覆写 what()，code() 与 future_category 联动。
  cxx14::error_code future_ec =
    cxx14::make_error_code(cxx14::future_errc::broken_promise);
  umbrella_probe_future_error probe_fe(future_ec);
  cxx14::future_error *fe_base = &probe_fe;
  std::logic_error *le_base = &probe_fe;
  EXPECT_EQ(std::string("umbrella_probe_future_error"), fe_base->what());
  EXPECT_EQ(4, fe_base->code().value());
  EXPECT_EQ(std::string("future"), fe_base->code().category().name());
  EXPECT_NE(nullptr, dynamic_cast<umbrella_probe_future_error *>(le_base));
  EXPECT_NE(nullptr, dynamic_cast<cxx14::future_error *>(
                       static_cast<std::exception *>(&probe_fe)));

  // nested_exception：用户覆写虚析构，经基类指针 delete 须调用派生析构。
  umbrella_probe_nested_exception *nested =
    new umbrella_probe_nested_exception();
  cxx14::nested_exception *nested_base = nested;
  EXPECT_NE(nullptr, dynamic_cast<umbrella_probe_nested_exception *>(
                       nested_base));
  EXPECT_TRUE(nested_base->nested_ptr() == cxx14::exception_ptr());
  delete nested_base;
  EXPECT_EQ(1, umbrella_nested_dtor_count);
}

TEST(UmbrellaCxx14OverrideFinal, NestedExceptionCopyAndThrowHelpers)
{
  // nested_exception 复制：nested_ptr() 随复制保留（当前上下文无活动异常 → 空）。
  umbrella_probe_nested_exception src;
  umbrella_probe_nested_exception copy(src);
  EXPECT_TRUE(src.nested_ptr() == copy.nested_ptr());
  EXPECT_TRUE(copy.nested_ptr() == cxx14::exception_ptr());

  // 非 final 异常：throw_with_nested 包装，catch(nested_exception&) 命中，
  // rethrow_if_nested 抛回被包装的内层异常（GCC 6.4 语义，与宿主 std 对拍）。
  bool caught_nested = false;
  bool nested_nonnull = false;
  std::string rethrown_what;
  try
    {
      try
	{
	  throw umbrella_plain_exception("inner");
	}
      catch (const umbrella_plain_exception &)
	{
	  cxx14::throw_with_nested(umbrella_plain_exception("wrapped"));
	}
    }
  catch (const cxx14::nested_exception &__ne)
    {
      caught_nested = true;
      nested_nonnull = (__ne.nested_ptr() != cxx14::exception_ptr());
      try
	{
	  cxx14::rethrow_if_nested(__ne);
	}
      catch (const umbrella_plain_exception &__inner)
	{
	  rethrown_what = __inner.what();
	}
    }
  EXPECT_TRUE(caught_nested);
  EXPECT_TRUE(nested_nonnull);
  EXPECT_EQ(std::string("inner"), rethrown_what);

  bool std_caught_nested = false;
  std::string std_rethrown_what;
  try
    {
      try
	{
	  throw umbrella_plain_exception("std-inner");
	}
      catch (const umbrella_plain_exception &)
	{
	  std::throw_with_nested(umbrella_plain_exception("std-wrapped"));
	}
    }
  catch (const std::nested_exception &__ne)
    {
      std_caught_nested = true;
      try
	{
	  std::rethrow_if_nested(__ne);
	}
      catch (const umbrella_plain_exception &__inner)
	{
	  std_rethrown_what = __inner.what();
	}
    }
  EXPECT_TRUE(std_caught_nested);
  EXPECT_EQ(std::string("std-inner"), std_rethrown_what);

  // final 异常：GCC 6.4 的 !is_final 守卫使其原样抛出，不包装为 nested_exception；
  // 宿主 std 同表达式行为一致（final 类经 throw_with_nested 原样传播）。
  bool final_caught_by_nested = false;
  std::string final_what;
  try
    {
      try
	{
	  cxx14::throw_with_nested(umbrella_final_exception("final-boom"));
	}
      catch (const cxx14::nested_exception &)
	{
	  final_caught_by_nested = true;
	}
    }
  catch (const umbrella_final_exception &__final)
    {
      final_what = __final.what();
    }
  EXPECT_FALSE(final_caught_by_nested);
  EXPECT_EQ(std::string("final-boom"), final_what);

  bool std_final_caught_by_nested = false;
  std::string std_final_what;
  try
    {
      try
	{
	  std::throw_with_nested(umbrella_final_exception("std-final-boom"));
	}
      catch (const std::nested_exception &)
	{
	  std_final_caught_by_nested = true;
	}
    }
  catch (const umbrella_final_exception &__final)
    {
      std_final_what = __final.what();
    }
  EXPECT_FALSE(std_final_caught_by_nested);
  EXPECT_EQ(std::string("std-final-boom"), std_final_what);
}

TEST(UmbrellaCxx14OverrideFinal, FinalUserTypesInteroperateWithUmbrellaModules)
{
  // final 空类进入 tuple：EBO 关闭（与 std::tuple 一致，体积大于单个 int）。
  cxx14::tuple<umbrella_final_empty, int> values(umbrella_final_empty(), 4);
  EXPECT_EQ(4, cxx14::get<1>(values));
  EXPECT_GT(sizeof(values), sizeof(int));

  std::tuple<umbrella_final_empty, int> std_values(umbrella_final_empty(), 4);
  EXPECT_EQ(4, std::get<1>(std_values));
  EXPECT_GT(sizeof(std_values), sizeof(int));

  // final 哈希/相等函子用于 unordered_set。
  cxx14::unordered_set<int, umbrella_final_hash, umbrella_final_equal> set;
  set.insert(3);
  set.insert(10);
  EXPECT_EQ(static_cast<std::size_t>(2), set.size());
  EXPECT_TRUE(set.find(10) != set.end());
  EXPECT_EQ(static_cast<std::size_t>(0), set.count(99));

  // final error_category 派生参与 error_code 文本/值/category 联动。
  umbrella_final_category final_cat;
  cxx14::error_code final_ec(5, final_cat);
  EXPECT_EQ(5, final_ec.value());
  EXPECT_TRUE(&final_ec.category() == &final_cat);
  EXPECT_EQ(std::string("umb-final:5"), final_ec.message());

  // final 异常按 std::runtime_error 异常层次正常抛出/捕获。
  std::string caught_what;
  try
    {
      throw umbrella_final_exception("final-caught");
    }
  catch (const std::runtime_error &__re)
    {
      caught_what = __re.what();
    }
  EXPECT_EQ(std::string("final-caught"), caught_what);
}

} // namespace
