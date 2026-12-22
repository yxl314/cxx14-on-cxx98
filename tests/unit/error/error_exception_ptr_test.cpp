// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块 exception_ptr 族单元测试。
//
// 契约行：docs/test-contract/error.md 的 #4–#13（#4/#5/#8/#9/#11/#12 为 A 类
// 语义；#6/#7/#10 为 B 类 C++98 载体边界；#13 为 B 类C++98 编译器环境边界，只测
// 现代 参考实现/std 实现 行为）。只包含公开聚合头 <cxx14/error/error.hpp> 与
// <cxx14/move/move.hpp>（tag 移动载体）；不依赖实现差异。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>
#include <cxx14/move/move.hpp>

#include <string>
#include <typeinfo>

namespace
{

struct base_failure
{
  virtual ~base_failure() { }
  virtual int identity() const { return 1; }
};

struct derived_failure : base_failure
{
  virtual int identity() const { return 2; }
};

} // namespace

// CONTRACT: error:4 —— 类整体：持有任意异常的不透明指针；默认构造为空值
// CONTRACT: error:5 —— 默认构造为空，析构安全
// CONTRACT: error:7 —— 空值的安全 bool 为假、operator! 为真
TEST(ErrorExceptionPtr, DefaultIsNullAndSafeBool)
{
  cxx14::exception_ptr empty;
  EXPECT_FALSE(empty);
  EXPECT_TRUE(!empty);
  EXPECT_TRUE(cxx14::exception_ptr::__safe_bool(empty) == 0);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(empty != cxx14::exception_ptr());
}

// CONTRACT: error:5 —— 拷贝构造/拷贝赋值：同一异常对象的多个持有者
TEST(ErrorExceptionPtr, CopySemantics)
{
  cxx14::exception_ptr original = cxx14::make_exception_ptr(41);
  cxx14::exception_ptr copied(original);
  EXPECT_TRUE(original == copied);
  EXPECT_FALSE(original != copied);

  cxx14::exception_ptr assigned = cxx14::make_exception_ptr(42);
  assigned = original;
  EXPECT_TRUE(assigned == original);

  int value = 0;
  try
    {
      cxx14::rethrow_exception(copied);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(41, value);
}

// CONTRACT: error:5 —— 多个副本同时存活（引用计数语义）
TEST(ErrorExceptionPtr, MultipleOwnersSurvive)
{
  cxx14::exception_ptr owners[3];
  try
    {
      throw 51;
    }
  catch (int)
    {
      owners[0] = cxx14::current_exception();
    }

  owners[1] = owners[0];
  owners[2] = owners[0];
  EXPECT_TRUE(owners[0] == owners[1]);
  EXPECT_TRUE(owners[1] == owners[2]);

  int value = 0;
  try
    {
      cxx14::rethrow_exception(owners[2]);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(51, value);
}

// CONTRACT: error:6 —— tag 移动构造/赋值（C++98 载体）：源被搬空、目标保留值
TEST(ErrorExceptionPtr, TagMoveEmptiesSource)
{
  cxx14::exception_ptr source = cxx14::make_exception_ptr(61);
  cxx14::exception_ptr destination(cxx14::move(source));
  EXPECT_FALSE(source);
  EXPECT_TRUE(destination);
  EXPECT_TRUE(destination != source);

  int value = 0;
  try
    {
      cxx14::rethrow_exception(destination);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(61, value);

  source = cxx14::make_exception_ptr(62);
  cxx14::exception_ptr target = cxx14::make_exception_ptr(63);
  target = cxx14::move(source);
  EXPECT_FALSE(source);

  value = 0;
  try
    {
      cxx14::rethrow_exception(target);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(62, value);
}

// CONTRACT: error:7 —— 从 0 构造得到空值（__safe_bool 构造）
TEST(ErrorExceptionPtr, ConstructFromZeroIsNull)
{
  cxx14::exception_ptr from_zero(0);
  cxx14::exception_ptr copy_initialized = 0;
  EXPECT_FALSE(from_zero);
  EXPECT_FALSE(copy_initialized);
  EXPECT_TRUE(from_zero == copy_initialized);
  EXPECT_TRUE(!from_zero);
}

// CONTRACT: error:7 —— __safe_bool 是公开 typedef，非空值可经成员指针调用哑函数
TEST(ErrorExceptionPtr, SafeBoolDummyCallableThroughPointer)
{
  cxx14::exception_ptr value = cxx14::make_exception_ptr(71);
  cxx14::exception_ptr::__safe_bool member = value;
  EXPECT_TRUE(member != 0);
  (value.*member)(); // 安全 bool 的哑成员函数：走到即证明转换目标有效

  // C++98 无 explicit operator bool：隐式转 bool 是本 B 类边界的既定行为。
  bool implicit_true = value;
  EXPECT_TRUE(implicit_true);

  cxx14::exception_ptr empty;
  cxx14::exception_ptr::__safe_bool null_member = empty;
  EXPECT_TRUE(null_member == 0);
  bool implicit_false = empty;
  EXPECT_FALSE(implicit_false);
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!value);
}

// CONTRACT: error:8 —— 成员 swap（自由 swap 的 ADL 断言见 C++14 对拍 TU）
TEST(ErrorExceptionPtr, SwapKeepsIdentity)
{
  cxx14::exception_ptr a = cxx14::make_exception_ptr(81);
  cxx14::exception_ptr b = cxx14::make_exception_ptr(82);
  const cxx14::exception_ptr a_origin = a;
  const cxx14::exception_ptr b_origin = b;

  a.swap(b);
  EXPECT_TRUE(a == b_origin);
  EXPECT_TRUE(b == a_origin);
  EXPECT_TRUE(a != b);

  // 再以成员 swap 还原；ADL 自由 swap 的精确身份子断言已迁至
  // tests/cxx14/error/error_exception_spec_cxx14_test.cpp。
  a.swap(b);
  EXPECT_TRUE(a == a_origin);
  EXPECT_TRUE(b == b_origin);

  // 空 ↔ 非空
  cxx14::exception_ptr empty;
  a.swap(empty);
  EXPECT_FALSE(a);
  EXPECT_TRUE(empty == a_origin);

  empty.swap(a);
  EXPECT_TRUE(a == a_origin);
  EXPECT_FALSE(empty);
}

// CONTRACT: error:9 —— == / != 比较是否指向同一异常对象
TEST(ErrorExceptionPtr, EqualityComparesExceptionIdentity)
{
  cxx14::exception_ptr first = cxx14::make_exception_ptr(91);
  cxx14::exception_ptr second = cxx14::make_exception_ptr(91);
  EXPECT_FALSE(first == second); // 两次 make：两个不同的异常对象
  EXPECT_TRUE(first != second);

  cxx14::exception_ptr copy(first);
  EXPECT_TRUE(first == copy);
  EXPECT_FALSE(first != copy);
}

// CONTRACT: error:10 —— CXX14_EXCEPTION_TYPE_CXA：非空→动态类型，空→null
// CONTRACT: error:13 —— make_exception_ptr 以副本构造 exception_ptr（不抛）
TEST(ErrorExceptionPtr, MakeExceptionPtrAndType)
{
  cxx14::exception_ptr empty;
  EXPECT_TRUE(empty.CXX14_EXCEPTION_TYPE_CXA() == 0);

  cxx14::exception_ptr integer = cxx14::make_exception_ptr(5);
  const std::type_info *integer_type = integer.CXX14_EXCEPTION_TYPE_CXA();
  ASSERT_TRUE(integer_type != 0);
  EXPECT_STREQ(typeid(int).name(), integer_type->name());
  EXPECT_TRUE(*integer_type == typeid(int));

  int value = 0;
  try
    {
      cxx14::rethrow_exception(integer);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(5, value);

  cxx14::exception_ptr failure = cxx14::make_exception_ptr(derived_failure());
  const std::type_info *failure_type = failure.CXX14_EXCEPTION_TYPE_CXA();
  ASSERT_TRUE(failure_type != 0);
  EXPECT_STREQ(typeid(derived_failure).name(), failure_type->name());
}

// CONTRACT: error:11 —— 无异常上下文→空；catch 内捕获当前异常
// CONTRACT: error:11 —— BUG-error-006 回归：重抛产生的 catch 结束后必须为空
TEST(ErrorExceptionPtr, CurrentExceptionInsideCatch)
{
  EXPECT_FALSE(cxx14::current_exception());

  cxx14::exception_ptr captured;
  try
    {
      throw 31;
    }
  catch (int)
    {
      captured = cxx14::current_exception();
      EXPECT_FALSE(!captured);

      cxx14::exception_ptr again = cxx14::current_exception();
      EXPECT_FALSE(!again);
      const std::type_info *type = again.CXX14_EXCEPTION_TYPE_CXA();
      ASSERT_TRUE(type != 0);
      EXPECT_STREQ(typeid(int).name(), type->name());
    }
  EXPECT_FALSE(captured == cxx14::exception_ptr());

  int value = 0;
  try
    {
      cxx14::rethrow_exception(captured);
    }
  catch (int caught)
    {
      value = caught;
    }
  EXPECT_EQ(31, value);

  // catch 上下文之外（含刚才重抛产生并已结束的 catch）必须为空。
  EXPECT_FALSE(cxx14::current_exception());
}

// CONTRACT: error:1 —— 重抛的异常可被宿主 std::exception 的派生基类捕获
// CONTRACT: error:12 —— rethrow_exception 重抛所指异常并保留动态类型
TEST(ErrorExceptionPtr, RethrowPreservesDynamicType)
{
  cxx14::exception_ptr pointer = cxx14::make_exception_ptr(derived_failure());
  ASSERT_TRUE(pointer);

  try
    {
      cxx14::rethrow_exception(pointer);
    }
  catch (const base_failure &caught)
    {
      EXPECT_EQ(2, caught.identity());
      EXPECT_TRUE(typeid(caught) == typeid(derived_failure));
    }
  catch (...)
    {
      FAIL() << "重抛的异常必须保留动态类型（可被 BaseFailure 捕获）";
    }
}

// CONTRACT: error:7 —— exception_ptr 与空指针值的比较（std 惯用写法）
TEST(ErrorExceptionPtr, NullPointerValueComparisons)
{
  cxx14::exception_ptr empty;
  int object = 0;
  void *non_null = &object;

  // 两侧为空值才相等：空 ptr 与 NULL/0 相等、与非空指针不等。
  EXPECT_TRUE(empty == 0);
  EXPECT_FALSE(empty != 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_FALSE(0 != empty);
  EXPECT_FALSE(empty == non_null);
  EXPECT_TRUE(empty != non_null);
  EXPECT_FALSE(non_null == empty);
  EXPECT_TRUE(non_null != empty);

  // 非空 ptr：与任何空指针值都不相等（含非空指针值）。
  cxx14::exception_ptr non_empty =
      cxx14::make_exception_ptr(cxx14::system_error(cxx14::error_code(1, cxx14::generic_category())));
  EXPECT_FALSE(non_empty == 0);
  EXPECT_TRUE(non_empty != 0);
  EXPECT_FALSE(0 == non_empty);
  EXPECT_TRUE(0 != non_empty);
  EXPECT_FALSE(non_empty == non_null);
  EXPECT_TRUE(non_empty != non_null);
  EXPECT_FALSE(non_null == non_empty);
  EXPECT_TRUE(non_null != non_empty);

  // 与既有布尔/空 ptr 比较保持一致。
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(!non_empty);
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_FALSE(non_empty == cxx14::exception_ptr());
}
