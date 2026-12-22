// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// error · C++14 标准模式测试（1.1.7 virtual / override / final 审查）
//
// 1.1.7 审计结论（证据见 docs/验证/1.1.7/error.md）：
//   * P0（已修）：`throw_with_nested` 原先只按 `!is_class || is_base_of<nested_exception>`
//     判断是否包装，缺少参考实现 GCC 6.4 `bits/nested_exception.h` 的 `!__is_final(_Tp)`
//     守卫；用户 `final` 类（非 nested_exception 派生）被派生出 `_Nested_exception<_Tp>`
//     时触发库头硬错误（g++：`cannot derive from 'final' base`；clang++：`base class
//     '...' is marked 'final'`）。修复后 final 类按标准语义原样抛出，不实例化包装类。
//   * override 补齐：`_Nested_exception::~_Nested_exception` 与
//     `system_error`/`_Generic_error_category`/`_System_error_category` 的 9 处虚覆盖补
//     `CXX14_DETAIL_OVERRIDE`（C++14 展开 `override`、C++98/11 为空）；`-Wsuggest-override`
//     9 告警清零。
//   * 公开多态类 3 个（`nested_exception` / `error_category` / `system_error`）虚析构、
//     多态性、纯虚、不可拷贝、非 final 与宿主 std 同值；本库保持用户可派生。
//
// 本 TU 锁定上述结论：
//   * 编译期：公开多态类的 `has_virtual_destructor`/`is_polymorphic`/`is_abstract`/
//     `is_final`/`is_copy_*`/基类关系与 `std::` 对拍；派生类别与派生异常类用 C++14
//     `override`/`final` 关键字直接编译（库头虚函数签名、const、返回型、异常规范或
//     虚析构一旦改动，本 TU 编译失败）；`error_category` 纯虚契约（缺 `message` 仍抽象）。
//   * 运行期：经基类指针/引用的虚派发、虚析构与多态删除；`system_error::what()` 经
//     `std::runtime_error&`/`std::exception&` 的覆写派发；`final` 用户类经
//     `throw_with_nested` 原样抛出、非 final 类正确包装；`final` 类经
//     `rethrow_if_nested` 的正确处理（非多态/多态非 nested 无效果；final 派生
//     nested_exception 仍重抛内层）。
//
// 对拍口径：本文件只断言标准强制且各实现一致的可观察语义（trait 值、动态类型、
// 派发目标、异常类型及文本自洽）；不写宿主 std 实现定义差异断言，不依赖 ABI 名、
// 具体诊断文案或 `error_category::operator<` 的指针序方向；`what()`/`message()`
// 文本只做本库自洽断言（契约 #20 B 边界）。
// 分类行来源：docs/test-contract/error.md §1（A 行 #14/#15/#16/#19/#26）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 对 `cxx14/*/*_test.cpp` 追加源文件级
// `-std=c++14`；旧编译器不注册本目录，见 tests/cxx14/README.md）。只经公开聚合头。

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

// ===========================================================================
// 1. 编译期不变量：3 个公开多态类 × 宿主 std 对拍
// ===========================================================================
static_assert(
  std::has_virtual_destructor<cxx14::error_category>::value
    == std::has_virtual_destructor<std::error_category>::value,
  "error_category 虚析构 trait 必须与 std 对拍");
static_assert(
  std::has_virtual_destructor<cxx14::nested_exception>::value
    == std::has_virtual_destructor<std::nested_exception>::value,
  "nested_exception 虚析构 trait 必须与 std 对拍");
static_assert(
  std::has_virtual_destructor<cxx14::system_error>::value
    == std::has_virtual_destructor<std::system_error>::value,
  "system_error 虚析构 trait 必须与 std 对拍");

static_assert(
  std::is_polymorphic<cxx14::error_category>::value
    == std::is_polymorphic<std::error_category>::value,
  "error_category 多态性必须与 std 对拍");
static_assert(
  std::is_polymorphic<cxx14::nested_exception>::value
    == std::is_polymorphic<std::nested_exception>::value,
  "nested_exception 多态性必须与 std 对拍");
static_assert(
  std::is_polymorphic<cxx14::system_error>::value
    == std::is_polymorphic<std::system_error>::value,
  "system_error 多态性必须与 std 对拍");

static_assert(
  std::is_abstract<cxx14::error_category>::value
    == std::is_abstract<std::error_category>::value,
  "error_category 抽象性必须与 std 对拍");
static_assert(
  std::is_abstract<cxx14::nested_exception>::value
    == std::is_abstract<std::nested_exception>::value,
  "nested_exception 抽象性必须与 std 对拍");
static_assert(
  std::is_abstract<cxx14::system_error>::value
    == std::is_abstract<std::system_error>::value,
  "system_error 抽象性必须与 std 对拍");

// 公开多态类必须保持用户可派生（非 final）：若库头误加 final，本文件派生编译失败。
static_assert(
  std::is_final<cxx14::error_category>::value
    == std::is_final<std::error_category>::value,
  "error_category 不得为 final");
static_assert(
  std::is_final<cxx14::nested_exception>::value
    == std::is_final<std::nested_exception>::value,
  "nested_exception 不得为 final");
static_assert(
  std::is_final<cxx14::system_error>::value
    == std::is_final<std::system_error>::value,
  "system_error 不得为 final");

static_assert(
  !std::is_copy_constructible<cxx14::error_category>::value
    && !std::is_copy_constructible<std::error_category>::value,
  "error_category 拷贝构造须与 std 同为不可拷贝");
static_assert(
  !std::is_copy_assignable<cxx14::error_category>::value
    && !std::is_copy_assignable<std::error_category>::value,
  "error_category 拷贝赋值须与 std 同为不可拷贝");
static_assert(
  !std::is_constructible<cxx14::error_category>::value
    && !std::is_constructible<std::error_category>::value,
  "error_category 抽象基类不可直接构造");

static_assert(
  std::is_base_of<std::exception, cxx14::nested_exception>::value
    == std::is_base_of<std::exception, std::nested_exception>::value,
  "nested_exception 的 std::exception 基类关系须与 std 对拍（标准：两者均不派生）");
static_assert(
  std::is_base_of<std::exception, cxx14::system_error>::value
    == std::is_base_of<std::exception, std::system_error>::value,
  "system_error 须派生 std::exception 且与 std 对拍");
static_assert(
  std::is_base_of<std::runtime_error, cxx14::system_error>::value
    == std::is_base_of<std::runtime_error, std::system_error>::value,
  "system_error 须派生 std::runtime_error 且与 std 对拍");

// 1.1.6 已锁的 noexcept 面在本轮 override 补齐后保持：what() 与析构仍 noexcept。
static_assert(
  noexcept(std::declval<const cxx14::system_error &>().what()),
  "system_error::what() 必须保持 noexcept");
static_assert(
  noexcept(std::declval<cxx14::error_category &>().~error_category())
    && noexcept(std::declval<cxx14::nested_exception &>().~nested_exception())
    && noexcept(std::declval<cxx14::system_error &>().~system_error()),
  "3 个公开多态类析构必须保持 noexcept");

// ===========================================================================
// 2. 用户派生类型（C++14 关键字直接锁定库头虚函数签名）
// ===========================================================================

// 2.1 用户类别：以 `override` 逐一覆写 error_category 的全部 5 个虚函数。
//     若库头任一虚函数的签名/const/返回型/异常规范不符合 C++14 契约，本类编译失败。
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

// 同一语义的宿主 std 对照类别。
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

// 2.2 纯虚契约：只覆写 name() 时仍为抽象类；两条纯虚都覆写后可实例化。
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

static_assert(std::is_abstract<partial_category>::value,
              "缺 message() 覆写的派生类别必须仍为抽象类");
static_assert(std::is_abstract<partial_category>::value
                == std::is_abstract<std_partial_category>::value,
              "纯虚抽象性须与 std 对拍");
static_assert(!std::is_abstract<user_category>::value,
              "5 个虚函数均覆写后派生类别必须可实例化");
static_assert(std::is_default_constructible<user_category>::value,
              "error_category 默认构造必须 public 且可被派生类使用");

// 2.3 虚析构/多态删除跟踪类别（final 用户类 + 非 final 基类）。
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

// 2.4 用户派生 system_error：final 类覆写 what()，校验基类虚析构/what 虚性。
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

// 2.5 用户派生 nested_exception：final 类覆写虚析构，校验基类虚析构。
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

// 2.6 throw_with_nested / rethrow_if_nested 的 final 用户类型矩阵。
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

// ===========================================================================
// 3. 探针函数：异常路径以返回值编码结果，断言集中在 TEST 体内。
// ===========================================================================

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

// ===========================================================================
// 4. 测试
// ===========================================================================

// CONTRACT: error:14
// CONTRACT: error:19
// CONTRACT: error:26
TEST(ErrorOverrideFinal, PublicPolymorphicTraitsMatchStd)
{
  EXPECT_TRUE(std::has_virtual_destructor<cxx14::error_category>::value);
  EXPECT_TRUE(std::has_virtual_destructor<cxx14::nested_exception>::value);
  EXPECT_TRUE(std::has_virtual_destructor<cxx14::system_error>::value);
  EXPECT_TRUE(std::is_polymorphic<cxx14::error_category>::value);
  EXPECT_TRUE(std::is_polymorphic<cxx14::nested_exception>::value);
  EXPECT_TRUE(std::is_polymorphic<cxx14::system_error>::value);
  EXPECT_TRUE(std::is_abstract<cxx14::error_category>::value);
  EXPECT_FALSE(std::is_abstract<cxx14::nested_exception>::value);
  EXPECT_FALSE(std::is_abstract<cxx14::system_error>::value);
  EXPECT_FALSE(std::is_final<cxx14::error_category>::value);
  EXPECT_FALSE(std::is_final<cxx14::nested_exception>::value);
  EXPECT_FALSE(std::is_final<cxx14::system_error>::value);
  EXPECT_FALSE(std::is_copy_constructible<cxx14::error_category>::value);
  EXPECT_FALSE(std::is_copy_assignable<cxx14::error_category>::value);
  EXPECT_FALSE((std::is_base_of<std::exception, cxx14::nested_exception>::value));
  EXPECT_TRUE((std::is_base_of<std::exception, cxx14::system_error>::value));
  EXPECT_TRUE((std::is_base_of<std::runtime_error, cxx14::system_error>::value));
}

// CONTRACT: error:19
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

  // 与宿主 std 同名对照类别逐值对拍派发结果。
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

// CONTRACT: error:19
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

// CONTRACT: error:26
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

// CONTRACT: error:26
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

// CONTRACT: error:14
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

// CONTRACT: error:15
TEST(ErrorOverrideFinal, ThrowWithNestedFinalClassThrowsAsIs)
{
  EXPECT_EQ(0, throw_final_plain_probe());
  EXPECT_EQ(0, throw_final_std_exception_probe());
  EXPECT_EQ(0, throw_final_nested_probe());
}

// CONTRACT: error:15
TEST(ErrorOverrideFinal, ThrowWithNestedNonFinalSemanticsUnchanged)
{
  EXPECT_EQ(0, throw_plain_payload_probe());
  EXPECT_EQ(0, throw_derived_payload_probe());
  EXPECT_EQ(0, throw_int_probe());
}

// CONTRACT: error:16
TEST(ErrorOverrideFinal, RethrowIfNestedFinalTypeSemantics)
{
  EXPECT_EQ(0, rethrow_final_non_polymorphic_probe());
  EXPECT_EQ(0, rethrow_final_polymorphic_probe());
  EXPECT_EQ(0, rethrow_final_nested_capture_probe());
  EXPECT_EQ(0, rethrow_final_thrown_payload_probe());
}

} // namespace
