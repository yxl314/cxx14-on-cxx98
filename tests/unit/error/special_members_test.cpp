// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块特殊成员 / default / delete / 访问控制 1.1.3 回归测试。
//
// 对照 C++14：
//   * error_code / error_condition：隐式 `= default` 拷贝 → 平凡拷贝
//     （trivially copyable）、平凡析构；无默认成员初始化外的用户特殊成员；
//   * error_category：抽象基类、public 默认构造、virtual 析构、拷贝构造/赋值
//     不可用（C++14 `= delete`；C++98 私有未定义声明近似）；
//   * system_error：用户声明 virtual 析构；隐式拷贝构造/赋值保留 `_M_code`；
//   * exception_ptr：拷贝/析构用户提供（ABI 引用计数，非平凡）；move 由
//     `tag<exception_ptr>` 载体承担（源搬空）；
//   * nested_exception：默认构造捕获当前异常；拷贝/赋值保留 `_M_ptr`；
//     virtual 析构；非平凡拷贝。
//
// 契约行：docs/test-contract/error.md #5 / #6 / #14 / #19 / #22 / #23 / #26。
// 只包含公开聚合头与公开测试辅助头。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/error/error.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <exception>
#include <stdexcept>
#include <string>

#include "unit/error/support_error_categories.hpp"

namespace
{

// 派生类别：析构计数，用于验证经 error_category* delete 的虚析构分派。
int &derived_dtor_count()
{
  static int count = 0;
  return count;
}

class counting_category : public cxx14::error_category
{
 public:
  counting_category() : _M_name("counting") {}
  virtual ~counting_category() throw() { ++derived_dtor_count(); }

  virtual const char *name() const throw() { return _M_name; }
  virtual std::string message(int __value) const
  {
    return std::string("counting:") + char('0' + (__value % 10));
  }

 private:
  const char *_M_name;
};

// 派生 nested_exception：析构计数，用于验证经 nested_exception* delete。
int &nested_dtor_count()
{
  static int count = 0;
  return count;
}

class counting_nested : public cxx14::nested_exception
{
 public:
  counting_nested() {}
  virtual ~counting_nested() throw() { ++nested_dtor_count(); }
};

} // namespace

// CONTRACT: error:22
// CONTRACT: error:23
// error_code / error_condition：平凡拷贝 + 平凡析构（C++14 隐式 = default）；
// 拷贝构造/拷贝赋值保持值 + 类别。
TEST(ErrorSpecialMembers, ErrorCodeConditionTrivialCopy)
{
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::error_condition>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::error_condition>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_constructible<
               cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_trivially_copy_assignable<
               cxx14::error_code>::value));

  // 默认构造：error_code = 0/system，error_condition = 0/generic。
  cxx14::error_code ec;
  EXPECT_EQ(0, ec.value());
  EXPECT_TRUE(&ec.category() == &cxx14::system_category());
  cxx14::error_condition cond;
  EXPECT_EQ(0, cond.value());
  EXPECT_TRUE(&cond.category() == &cxx14::generic_category());

  // 拷贝构造 / 拷贝赋值 / 自赋值。
  const cxx14::error_code source(
      EINVAL, cxx14_test_error::alternate_category());
  cxx14::error_code copy(source);
  EXPECT_EQ(EINVAL, copy.value());
  EXPECT_TRUE(&copy.category() == &cxx14_test_error::alternate_category());

  cxx14::error_code assigned;
  assigned = source;
  EXPECT_EQ(EINVAL, assigned.value());
  EXPECT_TRUE(&assigned.category() ==
              &cxx14_test_error::alternate_category());
  cxx14::error_code &self = assigned;
  assigned = self;
  EXPECT_EQ(EINVAL, assigned.value());

  const cxx14::error_condition condition_source(
      EAGAIN, cxx14_test_error::other_category());
  cxx14::error_condition condition_copy(condition_source);
  cxx14::error_condition condition_assigned;
  condition_assigned = condition_source;
  EXPECT_EQ(EAGAIN, condition_copy.value());
  EXPECT_EQ(EAGAIN, condition_assigned.value());
  EXPECT_TRUE(&condition_assigned.category() ==
              &cxx14_test_error::other_category());

  // 枚举转换赋值（DR 804）后拷贝仍保持类别/值。
  cxx14::error_condition from_enum;
  from_enum = cxx14::errc::invalid_argument;
  EXPECT_TRUE(from_enum.category() == cxx14::generic_category());
  EXPECT_EQ((int)cxx14::errc::invalid_argument, from_enum.value());
}

// CONTRACT: error:26
// system_error：隐式拷贝构造/赋值保留 error_code；virtual 析构；隐式
// error_code -> system_error 转换构造（C++14 非 explicit 构造）。
TEST(ErrorSpecialMembers, SystemErrorCopyAndVirtualDestructor)
{
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::system_error>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::system_error>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::system_error>::value));

  const cxx14::error_code code(EACCES,
                               cxx14_test_error::alternate_category());
  cxx14::system_error original(code);
  EXPECT_EQ(EACCES, original.code().value());
  EXPECT_TRUE(&original.code().category() ==
              &cxx14_test_error::alternate_category());
  EXPECT_TRUE(original.what() != 0);

  // 拷贝构造 / 拷贝赋值 / 自赋值。
  cxx14::system_error copy(original);
  EXPECT_EQ(EACCES, copy.code().value());
  EXPECT_TRUE(std::string(copy.what()) == std::string(original.what()));

  cxx14::system_error assigned;
  assigned = original;
  EXPECT_EQ(EACCES, assigned.code().value());
  cxx14::system_error &self = assigned;
  assigned = self;
  EXPECT_EQ(EACCES, assigned.code().value());

  // 隐式转换构造（C++14 system_error(error_code = error_code()) 非 explicit）。
  cxx14::system_error implicit = code;
  EXPECT_EQ(EACCES, implicit.code().value());

  // 经 std::runtime_error* / std::exception* delete：多态析构安全。
  std::exception *base = new cxx14::system_error(code);
  delete base;
  std::runtime_error *runtime_base = new cxx14::system_error(code);
  delete runtime_base;
}

// CONTRACT: error:19
// error_category：抽象基类、public 默认构造、virtual 析构、拷贝不可用
// （C++14 = delete；C++98 私有未定义声明近似）。基类层面的 trait 判定可
// 观测为不可拷贝；派生类显式拷贝/赋值的拒绝由负向用例与编译探针锁定
// （C++98 档 type_traits 对私有成员判定保守，不能作为唯一证据）。
TEST(ErrorSpecialMembers, ErrorCategoryAbstractAndVirtualDestructor)
{
  EXPECT_TRUE((cxx14::is_abstract<cxx14::error_category>::value));
  EXPECT_FALSE((cxx14::is_copy_constructible<cxx14::error_category>::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_assignable<cxx14::error_category>::value));

  // public 默认构造 + 派生类可构造。
  derived_dtor_count() = 0;
  cxx14::error_category *base = new counting_category();
  EXPECT_TRUE(std::string(base->name()) == "counting");
  delete base;
  EXPECT_EQ(1, derived_dtor_count());

  // 身份比较成员运算符（C++14 按对象地址）。
  counting_category first;
  counting_category second;
  cxx14::error_category &first_base = first;
  cxx14::error_category &first_alias = first; // 同一对象的另一个引用（验证自反性）
  cxx14::error_category &second_base = second;
  EXPECT_TRUE(first_base == first_alias);
  EXPECT_FALSE(first_base == second_base);
  EXPECT_TRUE(first_base != second_base);
  EXPECT_FALSE(first_base < first_alias);
  EXPECT_FALSE(second_base < second_base);
}

// CONTRACT: error:5
// CONTRACT: error:6
// exception_ptr：默认/拷贝/赋值/析构为 ABI 引用计数（非平凡）；move 由
// `tag<exception_ptr>` 载体承担（源搬空）。
TEST(ErrorSpecialMembers, ExceptionPtrSpecialMembers)
{
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::exception_ptr>::value));
  EXPECT_FALSE((cxx14::is_trivially_destructible<cxx14::exception_ptr>::value));

  // 默认构造为空。
  cxx14::exception_ptr empty;
  EXPECT_FALSE(empty);

  // 拷贝构造/赋值共享同一异常对象；拷贝析构不影响持有者。
  cxx14::exception_ptr first = cxx14::make_exception_ptr(7);
  EXPECT_TRUE(first);
  {
    cxx14::exception_ptr copy(first);
    EXPECT_TRUE(copy);
    EXPECT_TRUE(copy == first);
  }
  EXPECT_TRUE(first); // 局部拷贝析构后原持有者仍有效

  cxx14::exception_ptr assigned;
  assigned = first;
  EXPECT_TRUE(assigned == first);
  cxx14::exception_ptr &self = assigned;
  assigned = self; // 自赋值安全
  EXPECT_TRUE(assigned == first);

  // tag 移动构造：源搬空、目标接管；目标仍可重抛原异常。
  cxx14::tag<cxx14::exception_ptr> first_tag(first);
  cxx14::exception_ptr moved(first_tag);
  EXPECT_TRUE(moved);
  EXPECT_FALSE(first);
  bool caught_after_move = false;
  try
    {
      cxx14::rethrow_exception(moved);
    }
  catch (int value)
    {
      caught_after_move = (value == 7);
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught_after_move);

  // tag 移动赋值：目标取源，源变空。
  cxx14::exception_ptr source = cxx14::make_exception_ptr(9);
  cxx14::exception_ptr target;
  target = cxx14::tag<cxx14::exception_ptr>(source);
  EXPECT_TRUE(target);
  EXPECT_FALSE(source);
}

// CONTRACT: error:5
// exception_ptr 拷贝赋值覆盖旧目标（释放旧引用后指向新异常）；类型由
// CXX14_EXCEPTION_TYPE_CXA 观察。
TEST(ErrorSpecialMembers, ExceptionPtrCopyAssignmentReplacesTarget)
{
  cxx14::exception_ptr first = cxx14::make_exception_ptr(1);
  cxx14::exception_ptr second = cxx14::make_exception_ptr(2.5);
  EXPECT_TRUE(first != second);

  first = second; // 覆盖旧目标
  EXPECT_TRUE(first == second);
  EXPECT_TRUE(first);
  EXPECT_TRUE(second); // 源不受影响

  // 重抛类型与赋值后一致。
  bool caught_double = false;
  try
    {
      cxx14::rethrow_exception(first);
    }
  catch (double value)
    {
      caught_double = (value == 2.5);
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught_double);
}

// CONTRACT: error:14
// nested_exception：默认构造捕获当前异常（catch 外为空）；拷贝构造/赋值保留
// `_M_ptr`；virtual 析构经基类指针分派。
TEST(ErrorSpecialMembers, NestedExceptionSpecialMembers)
{
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::nested_exception>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::nested_exception>::value));
  EXPECT_TRUE((cxx14::is_polymorphic<cxx14::nested_exception>::value));

  // catch 外默认构造：nested_ptr 为空。
  cxx14::nested_exception empty;
  EXPECT_FALSE(empty.nested_ptr());

  // catch 内默认构造捕获当前异常；拷贝构造/拷贝赋值保留同一 nested_ptr。
  bool checked_inside_catch = false;
  try
    {
      throw 31;
    }
  catch (int)
    {
      cxx14::nested_exception captured;
      EXPECT_TRUE(captured.nested_ptr());

      cxx14::nested_exception copied(captured);
      EXPECT_TRUE(copied.nested_ptr());
      EXPECT_TRUE(copied.nested_ptr() == captured.nested_ptr());

      // catch 内默认构造同样捕获当前异常；赋值后与源一致。
      cxx14::nested_exception assigned;
      assigned = captured;
      EXPECT_TRUE(assigned.nested_ptr() == captured.nested_ptr());
      cxx14::nested_exception &self = assigned;
      assigned = self;
      EXPECT_TRUE(assigned.nested_ptr() == captured.nested_ptr());
      checked_inside_catch = true;
    }
  EXPECT_TRUE(checked_inside_catch);

  // throw_with_nested 抛出的包装对象可被 nested_exception& 捕获；对其拷贝/
  // 赋值保留 nested_ptr（与源一致，可能为空——C++14 库实现保留其原值）。
  bool checked_wrapped = false;
  try
    {
      cxx14::throw_with_nested(std::runtime_error("outer"));
    }
  catch (const cxx14::nested_exception &wrapped)
    {
      cxx14::nested_exception copy(wrapped);
      EXPECT_TRUE(copy.nested_ptr() == wrapped.nested_ptr());
      cxx14::nested_exception assigned;
      assigned = wrapped;
      EXPECT_TRUE(assigned.nested_ptr() == wrapped.nested_ptr());
      checked_wrapped = true;
    }
  EXPECT_TRUE(checked_wrapped);

  // 经 nested_exception* delete：派生析构被调用（virtual dtor）。
  nested_dtor_count() = 0;
  cxx14::nested_exception *base = new counting_nested();
  delete base;
  EXPECT_EQ(1, nested_dtor_count());
}

// CONTRACT: error:19
// CONTRACT: error:22
// CONTRACT: error:23
// CONTRACT: error:26
// 特殊成员 trait 汇总矩阵：与 C++14 std 声明一致（平凡性/可构造性）。
TEST(ErrorSpecialMembers, TraitMatrix)
{
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<cxx14::error_code>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<cxx14::error_condition>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<cxx14::system_error>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<cxx14::exception_ptr>::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<cxx14::nested_exception>::value));

  EXPECT_FALSE((cxx14::is_trivially_default_constructible<
                cxx14::error_code>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::system_error>::value));

  // 隐式转换边界：errc 只可转 error_condition；error_code 可隐式转 system_error。
  EXPECT_TRUE((cxx14::is_convertible<cxx14::errc,
                                     cxx14::error_condition>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::errc,
                                      cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_convertible<cxx14::error_code,
                                     cxx14::system_error>::value));
}
