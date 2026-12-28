// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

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

  cxx14::error_category *final_cat = new umbrella_final_category();
  EXPECT_EQ(std::string("umbrella_final_category"), final_cat->name());
  EXPECT_EQ(std::string("umb-final:3"), final_cat->message(3));
  EXPECT_NE(nullptr, dynamic_cast<umbrella_final_category *>(final_cat));
  delete final_cat;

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

  cxx14::bad_function_call *bfc = new umbrella_probe_bad_function_call();
  EXPECT_EQ(std::string("umbrella_probe_bad_function_call"), bfc->what());
  EXPECT_NE(nullptr, dynamic_cast<umbrella_probe_bad_function_call *>(bfc));
  std::exception *bfc_exc = bfc;
  EXPECT_NE(nullptr, dynamic_cast<cxx14::bad_function_call *>(bfc_exc));
  delete bfc;

  cxx14::bad_weak_ptr *bwp = new umbrella_probe_bad_weak_ptr();
  EXPECT_EQ(std::string("umbrella_probe_bad_weak_ptr"), bwp->what());
  EXPECT_NE(nullptr, dynamic_cast<umbrella_probe_bad_weak_ptr *>(bwp));
  delete bwp;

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
  umbrella_probe_nested_exception src;
  umbrella_probe_nested_exception copy(src);
  EXPECT_TRUE(src.nested_ptr() == copy.nested_ptr());
  EXPECT_TRUE(copy.nested_ptr() == cxx14::exception_ptr());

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
  cxx14::tuple<umbrella_final_empty, int> values(umbrella_final_empty(), 4);
  EXPECT_EQ(4, cxx14::get<1>(values));
  EXPECT_GT(sizeof(values), sizeof(int));

  std::tuple<umbrella_final_empty, int> std_values(umbrella_final_empty(), 4);
  EXPECT_EQ(4, std::get<1>(std_values));
  EXPECT_GT(sizeof(std_values), sizeof(int));

  cxx14::unordered_set<int, umbrella_final_hash, umbrella_final_equal> set;
  set.insert(3);
  set.insert(10);
  EXPECT_EQ(static_cast<std::size_t>(2), set.size());
  EXPECT_TRUE(set.find(10) != set.end());
  EXPECT_EQ(static_cast<std::size_t>(0), set.count(99));

  umbrella_final_category final_cat;
  cxx14::error_code final_ec(5, final_cat);
  EXPECT_EQ(5, final_ec.value());
  EXPECT_TRUE(&final_ec.category() == &final_cat);
  EXPECT_EQ(std::string("umb-final:5"), final_ec.message());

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

}
