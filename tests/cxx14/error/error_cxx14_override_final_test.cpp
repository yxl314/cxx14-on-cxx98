// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

namespace
{

class user_category final : public cxx14::error_category
{
 public:
  user_category() {}

  const char *name() const noexcept override { return "user-category"; }

  std::string message(int __v) const override
  {
    return __v == 42 ? std::string("user:42") : std::string("user:other");
  }

  cxx14::error_condition
  default_error_condition(int __v) const noexcept override
  {
    return cxx14::error_condition(__v + 100, *this);
  }

  bool equivalent(int __v,
                  const cxx14::error_condition &__cond) const noexcept override
  {
    return __cond.category() == *this && __cond.value() == __v;
  }

  bool equivalent(const cxx14::error_code &__code, int __v) const noexcept override
  {
    return __code.category() == *this && __code.value() == __v;
  }
};

class std_user_category final : public std::error_category
{
 public:
  std_user_category() {}

  const char *name() const noexcept override { return "user-category"; }

  std::string message(int __v) const override
  {
    return __v == 42 ? std::string("user:42") : std::string("user:other");
  }

  std::error_condition default_error_condition(int __v) const noexcept override
  {
    return std::error_condition(__v + 100, *this);
  }

  bool equivalent(int __v,
                  const std::error_condition &__cond) const noexcept override
  {
    return __cond.category() == *this && __cond.value() == __v;
  }

  bool equivalent(const std::error_code &__code, int __v) const noexcept override
  {
    return __code.category() == *this && __code.value() == __v;
  }
};

class partial_category : public cxx14::error_category
{
 public:
  const char *name() const noexcept override { return "partial-category"; }
};

class std_partial_category : public std::error_category
{
 public:
  const char *name() const noexcept override { return "partial-category"; }
};

class tracked_category final : public cxx14::error_category
{
 public:
  explicit tracked_category(int *__alive) : _alive(__alive) { ++*_alive; }

  ~tracked_category() noexcept override { --*_alive; }

  const char *name() const noexcept override { return "tracked-category"; }

  std::string message(int __v) const override
  {
    (void)__v;
    return "tracked";
  }

 private:
  int *_alive;
};

class std_tracked_category final : public std::error_category
{
 public:
  explicit std_tracked_category(int *__alive) : _alive(__alive) { ++*_alive; }

  ~std_tracked_category() noexcept override { --*_alive; }

  const char *name() const noexcept override { return "tracked-category"; }

  std::string message(int __v) const override
  {
    (void)__v;
    return "tracked";
  }

 private:
  int *_alive;
};

class user_system_error final : public cxx14::system_error
{
 public:
  user_system_error(const cxx14::error_code &__ec, int *__alive)
    : cxx14::system_error(__ec, "user-ctx"), _alive(__alive)
  {
    ++*_alive;
  }

  ~user_system_error() noexcept override { --*_alive; }

  const char *what() const noexcept override { return "user-system-error"; }

 private:
  int *_alive;
};

class user_nested final : public cxx14::nested_exception
{
 public:
  explicit user_nested(int *__alive) : _alive(__alive) { ++*_alive; }

  ~user_nested() noexcept override { --*_alive; }

 private:
  int *_alive;
};

class std_user_nested final : public std::nested_exception
{
 public:
  explicit std_user_nested(int *__alive) : _alive(__alive) { ++*_alive; }

  ~std_user_nested() noexcept override { --*_alive; }

 private:
  int *_alive;
};

struct final_plain_payload final
{
  int value;
};

struct final_std_exception final : public std::exception
{
  const char *what() const noexcept override { return "final-msg"; }
};

struct final_nested_payload final : public cxx14::nested_exception
{
  int tag;
  explicit final_nested_payload(int __tag = 0) : tag(__tag) {}
};

struct plain_payload
{
  int value;
};

struct derived_payload : public cxx14::nested_exception
{
  int value;
  explicit derived_payload(int __v) : value(__v) {}
};

struct final_polymorphic final : public std::exception
{
  int value;
  final_polymorphic() : value(3) {}
};

struct final_non_polymorphic final
{
  int value;
};

struct final_nested_capture final : public cxx14::nested_exception
{
  int tag;
  explicit final_nested_capture(int __tag) : tag(__tag) {}
};

int throw_final_plain_probe()
{
  try
    {
      cxx14::throw_with_nested(final_plain_payload{7});
    }
  catch (const cxx14::nested_exception &)
    {
      return 1;
    }
  catch (const final_plain_payload &caught)
    {
      return caught.value == 7 ? 0 : 2;
    }
  catch (...)
    {
      return 3;
    }
}

int throw_final_std_exception_probe()
{
  try
    {
      cxx14::throw_with_nested(final_std_exception{});
    }
  catch (const cxx14::nested_exception &)
    {
      return 1;
    }
  catch (const final_std_exception &caught)
    {
      const bool not_wrapped =
        dynamic_cast<const cxx14::nested_exception *>(&caught) == 0;
      const bool text_ok = std::string(caught.what()) == "final-msg";
      return (not_wrapped && text_ok) ? 0 : 2;
    }
  catch (...)
    {
      return 3;
    }
  return 4;
}

int throw_final_nested_probe()
{
  try
    {
      cxx14::throw_with_nested(final_nested_payload{9});
    }
  catch (const final_nested_payload &caught)
    {
      const bool as_is = caught.tag == 9;
      const bool empty_nested = caught.nested_ptr() == cxx14::exception_ptr();
      return (as_is && empty_nested) ? 0 : 2;
    }
  catch (...)
    {
      return 3;
    }
  return 4;
}

int throw_plain_payload_probe()
{
  try
    {
      cxx14::throw_with_nested(plain_payload{5});
    }
  catch (const cxx14::nested_exception &caught_nested)
    {
      const plain_payload *payload =
        dynamic_cast<const plain_payload *>(&caught_nested);
      return (payload != 0 && payload->value == 5) ? 0 : 2;
    }
  catch (const plain_payload &)
    {
      return 3;
    }
  catch (...)
    {
      return 4;
    }
}

int throw_derived_payload_probe()
{
  try
    {
      cxx14::throw_with_nested(derived_payload(6));
    }
  catch (const derived_payload &caught)
    {
      const bool exact_type = typeid(caught) == typeid(derived_payload);
      return (exact_type && caught.value == 6) ? 0 : 2;
    }
  catch (...)
    {
      return 3;
    }
}

int throw_int_probe()
{
  try
    {
      cxx14::throw_with_nested(11);
    }
  catch (const cxx14::nested_exception &)
    {
      return 1;
    }
  catch (int caught)
    {
      return caught == 11 ? 0 : 2;
    }
  catch (...)
    {
      return 3;
    }
}

int rethrow_final_non_polymorphic_probe()
{
  final_non_polymorphic payload = {4};
  cxx14::rethrow_if_nested(payload);
  return payload.value == 4 ? 0 : 2;
}

int rethrow_final_polymorphic_probe()
{
  final_polymorphic payload;
  cxx14::rethrow_if_nested(payload);
  return payload.value == 3 ? 0 : 2;
}

int rethrow_final_nested_capture_probe()
{
  try
    {
      throw 5;
    }
  catch (int)
    {
      final_nested_capture payload(9);
      try
        {
          cxx14::rethrow_if_nested(payload);
        }
      catch (int caught)
        {
          return caught == 5 ? 0 : 2;
        }
      catch (...)
        {
          return 3;
        }
      return 4;
    }
  return 5;
}

int rethrow_final_thrown_payload_probe()
{
  try
    {
      cxx14::throw_with_nested(final_plain_payload{7});
    }
  catch (const final_plain_payload &caught)
    {
      cxx14::rethrow_if_nested(caught);
      return caught.value == 7 ? 0 : 2;
    }
  catch (...)
    {
      return 3;
    }
}

TEST(ErrorOverrideFinal, ErrorCategoryOverridesDispatchThroughBase)
{
  user_category cat;
  cxx14::error_category &base = cat;

  EXPECT_STREQ("user-category", base.name());
  EXPECT_EQ("user:42", base.message(42));
  EXPECT_EQ("user:other", base.message(1));

  cxx14::error_condition def_cond = base.default_error_condition(7);
  EXPECT_TRUE(def_cond.category() == cat);
  EXPECT_EQ(107, def_cond.value());

  EXPECT_TRUE(base.equivalent(7, cxx14::error_condition(7, cat)));
  EXPECT_FALSE(base.equivalent(7, cxx14::error_condition(8, cat)));
  EXPECT_TRUE(base.equivalent(cxx14::error_code(7, cat), 7));
  EXPECT_FALSE(base.equivalent(cxx14::error_code(7, cat), 8));

  std_user_category std_cat;
  std::error_category &std_base = std_cat;
  EXPECT_STREQ(std_base.name(), base.name());
  EXPECT_EQ(std_base.message(42), base.message(42));
  EXPECT_EQ(std_base.message(1), base.message(1));
  EXPECT_EQ(std_base.default_error_condition(7).value(), def_cond.value());
  EXPECT_EQ(std_base.equivalent(7, std::error_condition(7, std_cat)),
            base.equivalent(7, cxx14::error_condition(7, cat)));
  EXPECT_EQ(std_base.equivalent(7, std::error_condition(8, std_cat)),
            base.equivalent(7, cxx14::error_condition(8, cat)));
  EXPECT_EQ(std_base.equivalent(std::error_code(7, std_cat), 7),
            base.equivalent(cxx14::error_code(7, cat), 7));
}

TEST(ErrorOverrideFinal, ErrorCategoryVirtualDestructorRunsThroughBase)
{
  int alive = 0;
  {
    cxx14::error_category *base = new tracked_category(&alive);
    EXPECT_EQ(1, alive);
    EXPECT_STREQ("tracked-category", base->name());
    EXPECT_EQ("tracked", base->message(1));
    delete base;
  }
  EXPECT_EQ(0, alive);

  int std_alive = 0;
  {
    std::error_category *std_base = new std_tracked_category(&std_alive);
    EXPECT_EQ(1, std_alive);
    EXPECT_STREQ("tracked-category", std_base->name());
    EXPECT_EQ("tracked", std_base->message(1));
    delete std_base;
  }
  EXPECT_EQ(0, std_alive);
}

TEST(ErrorOverrideFinal, SystemErrorWhatOverrideDispatchesThroughStandardBases)
{
  user_category cat;
  cxx14::error_code code(7, cat);
  cxx14::system_error err(code, "ctx");

  const std::runtime_error &as_runtime = err;
  const std::exception &as_exception = err;

  EXPECT_STREQ(err.what(), as_runtime.what());
  EXPECT_STREQ(err.what(), as_exception.what());
  EXPECT_EQ("ctx: user:other", std::string(err.what()));
}

TEST(ErrorOverrideFinal, SystemErrorSupportsUserOverrideAndPolymorphicDelete)
{
  user_category cat;
  cxx14::error_code code(7, cat);
  int alive = 0;

  {
    std::exception *base = new user_system_error(code, &alive);
    EXPECT_EQ(1, alive);
    EXPECT_STREQ("user-system-error", base->what());
    delete base;
  }
  EXPECT_EQ(0, alive);

  {
    cxx14::system_error *base = new user_system_error(code, &alive);
    EXPECT_EQ(1, alive);
    const std::runtime_error *runtime_base = base;
    EXPECT_STREQ("user-system-error", runtime_base->what());
    delete base;
  }
  EXPECT_EQ(0, alive);
}

TEST(ErrorOverrideFinal, NestedExceptionSupportsUserOverrideAndPolymorphicDelete)
{
  int alive = 0;
  {
    cxx14::nested_exception *base = new user_nested(&alive);
    EXPECT_EQ(1, alive);
    EXPECT_TRUE(base->nested_ptr() == cxx14::exception_ptr());
    delete base;
  }
  EXPECT_EQ(0, alive);

  int std_alive = 0;
  {
    std::nested_exception *std_base = new std_user_nested(&std_alive);
    EXPECT_EQ(1, std_alive);
    EXPECT_TRUE(std_base->nested_ptr() == std::exception_ptr());
    delete std_base;
  }
  EXPECT_EQ(0, std_alive);
}

TEST(ErrorOverrideFinal, ThrowWithNestedFinalClassThrowsAsIs)
{
  EXPECT_EQ(0, throw_final_plain_probe());
  EXPECT_EQ(0, throw_final_std_exception_probe());
  EXPECT_EQ(0, throw_final_nested_probe());
}

TEST(ErrorOverrideFinal, ThrowWithNestedNonFinalSemanticsUnchanged)
{
  EXPECT_EQ(0, throw_plain_payload_probe());
  EXPECT_EQ(0, throw_derived_payload_probe());
  EXPECT_EQ(0, throw_int_probe());
}

TEST(ErrorOverrideFinal, RethrowIfNestedFinalTypeSemantics)
{
  EXPECT_EQ(0, rethrow_final_non_polymorphic_probe());
  EXPECT_EQ(0, rethrow_final_polymorphic_probe());
  EXPECT_EQ(0, rethrow_final_nested_capture_probe());
  EXPECT_EQ(0, rethrow_final_thrown_payload_probe());
}

}
