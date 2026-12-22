// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// error 单元测试 · const 对象 / const 引用 / const 成员 / safe-bool const
// （1.1.1 属性轮：const-volatile-mutable）
//
// 契约行：4/5/7（exception_ptr 与安全 bool、空值语义）、22（error_code）、
// 23（error_condition）、24（非成员比较）、26（system_error）、15/16
// （throw_with_nested / rethrow_if_nested 的 const 实参形态）。
//
// 覆盖维度（接口属性审查范围 §2.1 / §3）：
//   1. 全部观察者以 const 成员声明：`const error_code/error_condition/
//      system_error/exception_ptr/nested_exception` 对象与 const& 上可调用；
//   2. const 成员函数指针类型（`int (error_code::*)() const` 等）取证；
//   3. 安全 bool 的 const 形态：`if (const t)`、`!`、`&&`、`||`、三目、
//      `static_cast<bool>`、`_Bool_type` 从 const 对象取得；并锁定 B 类边界
//      （C++98 安全 bool 允许 `bool b = const t;`，C++14 explicit 不允许）；
//   4. const 错误类别派生类上的 const 虚函数分派；
//   5. `catch (const T&)` + const& 上的 `rethrow_if_nested`/`nested_ptr`，
//      以及 `throw_with_nested(const T&)` 的 const 左值实参；
//   6. cv 变换在 error 类型上的恒等性（`remove_cv<const error_code>` 等）。
//
// 纯 C++98：无标准版本分支；安全 bool 的 B 类边界按契约 §7 直接断言
// （既有 `SafeBoolBoundaries` 已锁非 const 形态，本文件补 const 形态）。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cstddef>
#include <exception>
#include <sstream>
#include <string>

namespace
{

// 测试用错误类别：全部虚函数按 C++14 的 const 声明实现。
class const_test_category : public cxx14::error_category
{
 public:
  // 用户提供默认构造函数：C++98 [dcl.init]/9 要求 const 默认初始化的类有用户声明
  // 默认构造函数（error_category 不可拷贝，不能用 `= T()` 值初始化）。
  const_test_category() throw() {}

  virtual const char *name() const throw()
  {
    return "const-test";
  }

  virtual ::std::string message(int value) const
  {
    char buffer[32];
    // 不依赖 std::to_string（C++11）：C++98 用 snprintf 风格的可移植写法。
    ::std::size_t length = 0;
    int magnitude = value < 0 ? -value : value;
    char digits[16];
    do
      {
        digits[length++] = static_cast<char>('0' + magnitude % 10);
        magnitude /= 10;
      }
    while (magnitude != 0);
    char *out = buffer;
    if (value < 0)
      *out++ = '-';
    while (length != 0)
      *out++ = digits[--length];
    *out = '\0';
    return ::std::string("const-test:") + buffer;
  }

  virtual cxx14::error_condition default_error_condition(int value) const throw()
  {
    return cxx14::error_condition(value, *this);
  }
};

// 仅用于嵌套异常测试：不带 nested_exception 基类的普通异常。
class plain_runtime_error : public ::std::runtime_error
{
 public:
  explicit plain_runtime_error(const ::std::string &what)
    : ::std::runtime_error(what)
  {
  }
};

} // namespace

// CONTRACT: error:22
TEST(ErrorConst, ErrorCodeConstObservers)
{
  const cxx14::error_code code(42, cxx14::generic_category());
  const cxx14::error_code &code_ref = code;

  EXPECT_EQ(42, code.value());
  EXPECT_EQ(42, code_ref.value());
  EXPECT_TRUE(&code.category() == &cxx14::generic_category());
  EXPECT_TRUE(&code_ref.category() == &cxx14::generic_category());
  EXPECT_TRUE(code.message() == code_ref.message());
  EXPECT_EQ(42, code.default_error_condition().value());
  EXPECT_EQ(42, code_ref.default_error_condition().value());

  // const 成员函数指针：同一声明既是类型证据也是调用证据。
  int (cxx14::error_code::*value_pmf)() const = &cxx14::error_code::value;
  const cxx14::error_category &(cxx14::error_code::*category_pmf)() const =
      &cxx14::error_code::category;
  ::std::string (cxx14::error_code::*message_pmf)() const =
      &cxx14::error_code::message;
  cxx14::error_condition (cxx14::error_code::*cond_pmf)() const =
      &cxx14::error_code::default_error_condition;

  EXPECT_EQ(42, (code.*value_pmf)());
  EXPECT_TRUE(&(code_ref.*category_pmf)() == &cxx14::generic_category());
  EXPECT_TRUE((code_ref.*message_pmf)() == code.message());
  EXPECT_EQ(42, (code.*cond_pmf)().value());
}

// CONTRACT: error:23
TEST(ErrorConst, ErrorConditionConstObservers)
{
  const cxx14::error_condition condition(7, cxx14::generic_category());
  const cxx14::error_condition &condition_ref = condition;

  EXPECT_EQ(7, condition.value());
  EXPECT_EQ(7, condition_ref.value());
  EXPECT_TRUE(&condition.category() == &cxx14::generic_category());
  EXPECT_TRUE(!condition.message().empty());
  EXPECT_TRUE(condition.message() == condition_ref.message());

  int (cxx14::error_condition::*value_pmf)() const =
      &cxx14::error_condition::value;
  ::std::string (cxx14::error_condition::*message_pmf)() const =
      &cxx14::error_condition::message;
  EXPECT_EQ(7, (condition.*value_pmf)());
  EXPECT_TRUE((condition_ref.*message_pmf)() == condition.message());
}

// CONTRACT: error:24
TEST(ErrorConst, ConstComparisonsAndNullComparison)
{
  const cxx14::error_code code(5, cxx14::generic_category());
  const cxx14::error_code same(5, cxx14::generic_category());
  const cxx14::error_code different_value(6, cxx14::generic_category());
  const cxx14::error_code different_category(5, cxx14::system_category());
  const cxx14::error_code zero;

  EXPECT_TRUE(code == same);
  EXPECT_FALSE(code != same);
  EXPECT_FALSE(code == different_value);
  EXPECT_FALSE(code == different_category);
  // error_code 的跨类别排序由实现定义，不锁定指针顺序。
  EXPECT_TRUE(zero == cxx14::error_code());

  // code ↔ condition 两个方向的 const& 比较：同类别同值按 [syserr.errcode.comparison]
  // 等价（两个方向均为真）；不同值均为假。
  const cxx14::error_condition condition(5, cxx14::generic_category());
  const cxx14::error_condition other_condition(6, cxx14::generic_category());
  EXPECT_TRUE(code == condition);
  EXPECT_TRUE(condition == code);
  EXPECT_FALSE(code == other_condition);
  EXPECT_FALSE(other_condition == code);

  // 与 errc 的 const 比较（隐式转换目标为 error_condition）。
  const cxx14::error_condition from_errc = cxx14::make_error_condition(
      cxx14::errc::invalid_argument);
  EXPECT_TRUE(from_errc == cxx14::errc::invalid_argument);
}

// CONTRACT: error:22
// CONTRACT: error:7（安全 bool 的 B 类边界同款）
TEST(ErrorConst, SafeBoolConstContexts)
{
  const cxx14::error_code zero;
  const cxx14::error_code nonzero(1, cxx14::generic_category());

  // 布尔上下文（constant condition）：if / ! / && / || / 三目 / while。
  EXPECT_FALSE(static_cast<bool>(zero));
  EXPECT_TRUE(static_cast<bool>(nonzero));
  EXPECT_TRUE(!zero);
  EXPECT_FALSE(!nonzero);
  EXPECT_FALSE(static_cast<bool>(zero && nonzero));
  EXPECT_TRUE(static_cast<bool>(zero || nonzero));
  EXPECT_EQ(1, nonzero ? 1 : 0);
  EXPECT_EQ(0, zero ? 1 : 0);

  int loop_count = 0;
  for (; nonzero && loop_count < 3; ++loop_count)
    {
    }
  EXPECT_EQ(3, loop_count);

  // 安全 bool 转换目标从 const 对象取得并可经 const 对象调用。
  cxx14::error_code::_Bool_type member = nonzero;
  EXPECT_TRUE(member != 0);
  (nonzero.*member)();
  const cxx14::error_code::_Bool_type zero_member = zero;
  EXPECT_TRUE(zero_member == 0);

  // 契约 §7 登记的 B 类边界：C++98 安全 bool 允许 `bool b = const code;`
  // （C++14 `explicit operator bool` 不允许）；不得写成 A。
  bool implicit_nonzero = nonzero;
  bool implicit_zero = zero;
  EXPECT_TRUE(implicit_nonzero);
  EXPECT_FALSE(implicit_zero);

  // 安全 bool 只经成员指针→bool，不得隐式转 int（C++14 明确禁止的方向）。
  EXPECT_FALSE((cxx14::is_convertible<const cxx14::error_code, int>::value));
  EXPECT_TRUE((cxx14::is_convertible<const cxx14::error_code, bool>::value));

  const cxx14::error_condition condition_nonzero(1, cxx14::generic_category());
  const cxx14::error_condition condition_zero;
  EXPECT_TRUE(static_cast<bool>(condition_nonzero));
  EXPECT_FALSE(static_cast<bool>(condition_zero));
  EXPECT_FALSE((cxx14::is_convertible<const cxx14::error_condition, int>::value));
}

// CONTRACT: error:4
// CONTRACT: error:5
// CONTRACT: error:7
TEST(ErrorConst, ExceptionPtrConstSafeBool)
{
  const cxx14::exception_ptr empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(!empty);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(empty != cxx14::exception_ptr());
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(empty != 0);
  EXPECT_FALSE(0 != empty);

  cxx14::exception_ptr mutable_ptr = cxx14::make_exception_ptr(41);
  const cxx14::exception_ptr captured = mutable_ptr;
  EXPECT_TRUE(static_cast<bool>(captured));
  EXPECT_FALSE(!captured);
  EXPECT_TRUE(captured == mutable_ptr);
  EXPECT_TRUE(captured != empty);
  EXPECT_TRUE(captured != 0);
  EXPECT_TRUE(0 != captured);

  // __safe_bool 从 const 对象取得；转换运算符本身是 const 成员。
  cxx14::exception_ptr::__safe_bool member = captured;
  EXPECT_TRUE(member != 0);
  cxx14::exception_ptr::__safe_bool null_member = empty;
  EXPECT_TRUE(null_member == 0);

  // B 类边界：安全 bool 允许隐式转 bool（同既有非 const 断言），不得转 int。
  bool implicit_captured = captured;
  EXPECT_TRUE(implicit_captured);
  EXPECT_TRUE((cxx14::is_convertible<const cxx14::exception_ptr, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<const cxx14::exception_ptr, int>::value));
}

// CONTRACT: error:26
TEST(ErrorConst, SystemErrorConstApi)
{
  const cxx14::error_code code(2, cxx14::generic_category());
  const cxx14::system_error error(code);

  EXPECT_TRUE(error.code() == code);
  EXPECT_TRUE(&error.code() == &error.code());
  EXPECT_TRUE(error.what() != 0);

  // 经 const exception& 观察 const what()。
  const cxx14::exception &base = error;
  EXPECT_TRUE(base.what() != 0);

  // const& 拷贝构造（隐式拷贝构造取 const&）。
  const cxx14::system_error copied(error);
  EXPECT_TRUE(copied.code() == code);
  EXPECT_TRUE(copied.what() != 0);

  // const 对象不可调用非 const 修改接口（error_code 无修改观察者，此处只锁
  // system_error::code() 返回 const 引用，不能写穿）。
  const cxx14::error_code &code_ref = error.code();
  EXPECT_EQ(2, code_ref.value());
}

// CONTRACT: error:22
// CONTRACT: error:23
TEST(ErrorConst, ConstErrorCategoryVirtuals)
{
  const const_test_category category;
  const cxx14::error_category &category_ref = category;

  EXPECT_STREQ("const-test", category_ref.name());
  EXPECT_TRUE(category_ref.message(3) == "const-test:3");
  EXPECT_TRUE(category_ref.message(-4) == "const-test:-4");
  EXPECT_EQ(3, category_ref.default_error_condition(3).value());
  EXPECT_TRUE(&category_ref.default_error_condition(3).category() == &category);

  const cxx14::error_code code(3, category_ref);
  const cxx14::error_condition condition(3, category_ref);
  EXPECT_TRUE(category_ref.equivalent(3, condition));
  EXPECT_TRUE(category_ref.equivalent(code, 3));
  EXPECT_FALSE(category_ref.equivalent(4, condition));
  EXPECT_FALSE(category_ref.equivalent(code, 4));

  EXPECT_TRUE(category_ref == category);
  EXPECT_FALSE(category_ref != category);
  EXPECT_FALSE(category < category);

  // const error_code 的 message 必须经 const 类别分派。
  EXPECT_TRUE(code.message() == "const-test:3");
  EXPECT_TRUE(code.default_error_condition().category() == category);
}

// CONTRACT: error:15
// CONTRACT: error:16
TEST(ErrorConst, NestedExceptionConstApi)
{
  // 空 nested_exception 的 const 观察者。
  const cxx14::nested_exception empty_nested;
  EXPECT_FALSE(static_cast<bool>(empty_nested.nested_ptr()));
  const cxx14::nested_exception copied_nested(empty_nested);
  EXPECT_FALSE(static_cast<bool>(copied_nested.nested_ptr()));

  // 标准嵌套流程：catch 内 throw_with_nested 捕获「正在处理的异常」，
  // const& 上 nested_ptr()/rethrow_if_nested() 必须可用。
  bool nested_seen = false;
  try
    {
      try
        {
          throw plain_runtime_error("first");
        }
      catch (const plain_runtime_error &first)
        {
          try
            {
              cxx14::throw_with_nested(first);
            }
          catch (const plain_runtime_error &second)
            {
              const plain_runtime_error &second_const = second;
              const cxx14::nested_exception *nested_base =
                  dynamic_cast<const cxx14::nested_exception *>(
                      &second_const);
              EXPECT_TRUE(nested_base != 0);
              if (nested_base != 0)
                {
                  EXPECT_TRUE(static_cast<bool>(nested_base->nested_ptr()));
                }
              try
                {
                  cxx14::rethrow_if_nested(second_const);
                }
              catch (const plain_runtime_error &third)
                {
                  nested_seen = true;
                  EXPECT_TRUE(third.what() != 0);
                }
            }
        }
    }
  catch (...)
    {
      ADD_FAILURE() << "unexpected outer catch";
    }
  EXPECT_TRUE(nested_seen);

  // const 左值实参给 throw_with_nested（C++98 形态 const _Tp&）。
  bool const_lvalue_thrown = false;
  try
    {
      throw plain_runtime_error("inner");
    }
  catch (const plain_runtime_error &handled)
    {
      const plain_runtime_error local("local");
      try
        {
          cxx14::throw_with_nested(local);
        }
      catch (const plain_runtime_error &nested)
        {
          const_lvalue_thrown = true;
          EXPECT_TRUE(nested.what() != 0);
        }
      (void)handled;
    }
  EXPECT_TRUE(const_lvalue_thrown);
}

// CONTRACT: error:26
// CONTRACT: error:22
TEST(ErrorConst, ConstObjectStreamOutputAndCvIdentity)
{
  const cxx14::error_code code(9, cxx14::generic_category());
  ::std::ostringstream stream;
  stream << code;
  EXPECT_FALSE(stream.str().empty());

  // cv 变换在 error 类型上的恒等性：删除 const 得到原类型。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const cxx14::error_code>::type,
               cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const cxx14::error_condition>::type,
               cxx14::error_condition>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<const cxx14::exception_ptr>::type,
               cxx14::exception_ptr>::value));
  EXPECT_TRUE((cxx14::is_const<const cxx14::error_code>::value));
  EXPECT_FALSE((cxx14::is_volatile<const cxx14::error_code>::value));
  EXPECT_TRUE((cxx14::is_const<const cxx14::exception_ptr>::value));
}
