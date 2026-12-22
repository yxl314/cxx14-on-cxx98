// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// functional · 1.1.7 接口属性族（override / 虚析构 / 异常规范 / final 用户类型）回归
//
// 口径：functional 公开面唯一多态类是 cxx14::bad_function_call（派生 ::std::exception，
// 与 GCC 6.4 functional:1427 同形）；其余 function / reference_wrapper / bind /
// mem_fn / invoke / result_of 均非多态、无虚析构、无 override/final。GCC 6.4 的
// bad_function_call 仅在 `what()` 上未写 `override` 关键字（`virtual ~bad_function_call()
// noexcept`）；本库 1.1.7 按平台宏 CXX14_DETAIL_OVERRIDE 补标
// `what() const noexcept override`（C++14+ 生效、C++98/C++11 宏空），并保持
// 1.1.6 noexcept 口径不回退。本 TU 覆盖：
//   * bad_function_call 的异常基类关系、多态性、虚析构、override 后 what() 的
//     const noexcept 签名与经 std::exception 基类的虚派发；
//   * 经 std::exception* 与 bad_function_call* 基类指针的多态删除（派生析构执行）；
//   * 空 function 调用抛 bad_function_call、std::exception_ptr 跨边界重抛后
//     仍可按基类/派生类捕获；
//   * 用户 final 可调用体/目标类型经 function / reference_wrapper / bind / mem_fn /
//     invoke / result_of 的可用性；公开可调用对象保持非多态（无虚表/虚析构）。
// 负向：tests/negative/functional/neg_functional_bad_function_call_looser_noexcept.cpp
// （NEG-STD: c++14，锁定 what() 为 noexcept 虚覆盖，派生类不得声明更松的异常规范）。
// 不写平台/编译器条件分支；只断言标准强制属性与公开行为，不写宿主 std 实现定义差异
// 断言（不锁 what() 文案、不锁 sizeof/typeid 名称细节）；只经公开聚合头。
// 覆盖契约行：functional:32（bad_function_call）、functional:33（function 类）、
// functional:34（默认构造空 function）、functional:39（refwrap 构造）、
// functional:20（mem_fn）、functional:6（invoke）、functional:53（result_of）。

#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstring>
#include <exception>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>

namespace
{

// ---- final 用户可调用体 / 目标类型（C++14 final 语义） ----

struct FinalSum final
{
  typedef int result_type;

  int base;

  explicit FinalSum(int __b = 0) : base(__b) {}

  int operator()(int __a, int __b) const { return this->base + __a + __b; }
  int add(int __x) const { return this->base + __x; }
  void bump() { ++this->base; }
};

struct FinalBinder final
{
  typedef int result_type;

  int operator()(int __a, int __b) const { return __a - __b; }
};

struct BaseCall
{
  virtual ~BaseCall() {}

  virtual int compute(int __x) const = 0;
};

struct FinalCall final : BaseCall
{
  int compute(int __x) const override { return __x * 2; }

  int operator()(int __x) const { return this->compute(__x); }
};

// ---- 多态删除探针：派生自 bad_function_call，记录虚析构 / 虚 what() 派发 ----

class TrackedBadCall : public cxx14::bad_function_call
{
public:
  TrackedBadCall(int* __destroyed, int* __what_calls)
      : destroyed_(__destroyed), what_calls_(__what_calls)
  {
  }

  ~TrackedBadCall() noexcept override { ++*this->destroyed_; }

  const char* what() const noexcept override
  {
    ++*this->what_calls_;
    return "tracked_bad_function_call";
  }

private:
  int* destroyed_;
  int* what_calls_;
};

// 编译期属性自检：final 用户类型确实带 final 属性（负向由 tests/negative 锁定）。
static_assert(std::is_final<FinalSum>::value,
              "FinalSum 必须保持 final 以覆盖 final 目标类型路径");
static_assert(std::is_final<FinalCall>::value,
              "FinalCall 必须保持 final 以覆盖 final 可调用体路径");

} // namespace

// CONTRACT: functional:32
TEST(FunctionalCxx14Override, BadFunctionCallTypeProperties)
{
  // bad_function_call：派生 std::exception 的公开多态类，虚析构 + noexcept what()。
  static_assert(
      std::is_base_of<std::exception, cxx14::bad_function_call>::value,
      "bad_function_call 必须派生 std::exception");
  static_assert(std::is_polymorphic<cxx14::bad_function_call>::value,
                "bad_function_call 必须为多态类");
  static_assert(
      std::has_virtual_destructor<cxx14::bad_function_call>::value,
      "bad_function_call 必须提供虚析构");
  static_assert(!std::is_final<cxx14::bad_function_call>::value,
                "bad_function_call 不得被标 final（GCC 6.4 同形）");
  static_assert(!std::is_abstract<cxx14::bad_function_call>::value,
                "bad_function_call 必须可实例化");
  static_assert(
      std::is_default_constructible<cxx14::bad_function_call>::value,
      "bad_function_call 必须可默认构造");
  static_assert(
      std::is_copy_constructible<cxx14::bad_function_call>::value,
      "bad_function_call 必须可拷贝构造");
  static_assert(
      std::is_nothrow_destructible<cxx14::bad_function_call>::value,
      "bad_function_call 析构必须为 noexcept（1.1.6 noexcept 口径）");
  static_assert(
      std::is_same<decltype(std::declval<const cxx14::bad_function_call&>()
                                .what()),
                   const char*>::value,
      "what() 必须返回 const char*");
  static_assert(
      noexcept(std::declval<const cxx14::bad_function_call&>().what()),
      "what() 必须为 noexcept（GCC 6.4 同形）");
  static_assert(noexcept(cxx14::bad_function_call()),
                "bad_function_call 默认构造必须为 noexcept");

  // 与 std::bad_function_call 对拍：只断言标准强制属性（基类/多态/虚析构/
  // 非 final/可实例化/what() 签名与 noexcept），不涉及文案与对象尺寸。
  static_assert(
      std::is_base_of<std::exception, std::bad_function_call>::value,
      "std::bad_function_call 派生 std::exception");
  static_assert(std::is_polymorphic<std::bad_function_call>::value,
                "std::bad_function_call 为多态类");
  static_assert(std::has_virtual_destructor<std::bad_function_call>::value,
                "std::bad_function_call 有虚析构");
  static_assert(!std::is_final<std::bad_function_call>::value,
                "std::bad_function_call 非 final");
  static_assert(!std::is_abstract<std::bad_function_call>::value,
                "std::bad_function_call 可实例化");
  static_assert(
      std::is_same<decltype(std::declval<const std::bad_function_call&>()
                                .what()),
                   const char*>::value,
      "std::bad_function_call::what() 返回 const char*");
  static_assert(
      noexcept(std::declval<const std::bad_function_call&>().what()),
      "std::bad_function_call::what() 为 noexcept");

  cxx14::bad_function_call error;
  const cxx14::bad_function_call& const_error = error;
  EXPECT_TRUE(const_error.what() != 0);
  EXPECT_GT(std::strlen(const_error.what()), static_cast<std::size_t>(0));
}

// CONTRACT: functional:32
TEST(FunctionalCxx14Override, BadFunctionCallWhatVirtualDispatchAndDeletion)
{
  // 1) const 基类引用虚派发：what() 在 bad_function_call 中覆盖 std::exception::what()。
  cxx14::bad_function_call error;
  const cxx14::bad_function_call& const_error = error;
  const std::exception& base = error;

  const char* derived_text = const_error.what();
  const char* base_text = base.what();
  ASSERT_TRUE(derived_text != 0);
  ASSERT_TRUE(base_text != 0);
  EXPECT_GT(std::strlen(derived_text), static_cast<std::size_t>(0));
  // 经 std::exception 基类引用调用得到同一文案；重复调用稳定。
  EXPECT_EQ(std::string(derived_text), std::string(base_text));
  EXPECT_EQ(std::string(derived_text), std::string(error.what()));
  EXPECT_TRUE(dynamic_cast<const cxx14::bad_function_call*>(&base) != 0);
  EXPECT_EQ(typeid(cxx14::bad_function_call), typeid(error));

  // 2) 多态删除：派生类重写 what()，经 std::exception* 删除须执行派生析构与
  //    bad_function_call 虚析构链；经 std::exception* 调 what() 走虚派发。
  int destroyed = 0;
  int what_calls = 0;
  std::exception* std_ptr = new TrackedBadCall(&destroyed, &what_calls);
  EXPECT_EQ(0, destroyed);
  EXPECT_TRUE(dynamic_cast<TrackedBadCall*>(std_ptr) != 0);
  EXPECT_EQ(std::string("tracked_bad_function_call"),
            std::string(std_ptr->what()));
  EXPECT_EQ(1, what_calls);
  delete std_ptr;
  EXPECT_EQ(1, destroyed);

  // 3) 多态删除：经 bad_function_call* 删除派生对象（bad_function_call 虚析构生效）。
  int destroyed2 = 0;
  int what_calls2 = 0;
  cxx14::bad_function_call* bad_ptr =
      new TrackedBadCall(&destroyed2, &what_calls2);
  EXPECT_EQ(0, destroyed2);
  EXPECT_EQ(std::string("tracked_bad_function_call"),
            std::string(static_cast<const std::exception*>(bad_ptr)->what()));
  EXPECT_EQ(1, what_calls2);
  delete bad_ptr;
  EXPECT_EQ(1, destroyed2);

  // 4) 值语义实例的拷贝独立：what() 不依赖对象地址/单例状态。
  cxx14::bad_function_call copy(error);
  EXPECT_EQ(std::string(error.what()), std::string(copy.what()));
}

// CONTRACT: functional:32, functional:34
TEST(FunctionalCxx14Override, EmptyFunctionThrowsBadFunctionCallAcrossBoundaries)
{
  cxx14::function<void()> empty_void;
  cxx14::function<int(int)> empty_int;
  EXPECT_FALSE(static_cast<bool>(empty_void));
  EXPECT_FALSE(static_cast<bool>(empty_int));

  // 空 function 调用抛 bad_function_call，且可作为 std::exception 捕获。
  EXPECT_THROW(empty_void(), cxx14::bad_function_call);
  EXPECT_THROW(empty_void(), std::exception);
  EXPECT_THROW(empty_int(7), cxx14::bad_function_call);
  EXPECT_THROW(empty_int(7), std::exception);

  bool caught_as_bad = false;
  try
  {
    empty_int(7);
  }
  catch (const cxx14::bad_function_call& caught)
  {
    caught_as_bad = true;
    ASSERT_TRUE(caught.what() != 0);
    EXPECT_GT(std::strlen(caught.what()), static_cast<std::size_t>(0));
    const std::exception* as_base = &caught;
    EXPECT_EQ(std::string(caught.what()), std::string(as_base->what()));
    EXPECT_TRUE(dynamic_cast<const cxx14::bad_function_call*>(as_base) != 0);
  }
  EXPECT_TRUE(caught_as_bad);

  // std::exception_ptr 往返：动态类型保持 bad_function_call，虚析构/捕获正常。
  std::exception_ptr ptr = std::make_exception_ptr(cxx14::bad_function_call());
  ASSERT_TRUE(ptr != 0);
  bool rethrown_as_bad = false;
  try
  {
    std::rethrow_exception(ptr);
  }
  catch (const cxx14::bad_function_call& caught)
  {
    rethrown_as_bad = true;
    ASSERT_TRUE(caught.what() != 0);
    EXPECT_GT(std::strlen(caught.what()), static_cast<std::size_t>(0));
    try
    {
      throw;
    }
    catch (const std::exception& as_base)
    {
      EXPECT_TRUE(dynamic_cast<const cxx14::bad_function_call*>(&as_base) !=
                  0);
    }
  }
  catch (...)
  {
    ADD_FAILURE() << "exception_ptr 重抛类型不是 cxx14::bad_function_call";
  }
  EXPECT_TRUE(rethrown_as_bad);

  // std 对拍：空 std::function 调用的异常同样派生 std::exception 且 what() 非空。
  std::function<void()> std_empty;
  bool std_caught = false;
  try
  {
    std_empty();
  }
  catch (const std::exception& caught)
  {
    std_caught = true;
    EXPECT_TRUE(dynamic_cast<const std::bad_function_call*>(&caught) != 0);
    EXPECT_TRUE(caught.what() != 0);
  }
  EXPECT_TRUE(std_caught);
}

// CONTRACT: functional:33, functional:39, functional:20, functional:6, functional:53
TEST(FunctionalCxx14Override, NonPolymorphicCallableObjectsAndFinalTargets)
{
  // 公开可调用对象不引入虚表/虚析构（GCC 6.4 同形；1.1.7 属性审计门禁）：
  // function / reference_wrapper / mem_fn 结果类型均非多态、无虚析构。
  static_assert(!std::is_polymorphic<cxx14::function<void()> >::value,
                "function 不得引入虚表");
  static_assert(
      !std::has_virtual_destructor<cxx14::function<void()> >::value,
      "function 不得引入虚析构");
  static_assert(
      !std::is_polymorphic<cxx14::reference_wrapper<FinalSum> >::value,
      "reference_wrapper 不得引入虚表");
  static_assert(
      !std::has_virtual_destructor<cxx14::reference_wrapper<FinalSum> >::value,
      "reference_wrapper 不得引入虚析构");
  static_assert(
      !std::is_polymorphic<decltype(cxx14::mem_fn(&FinalSum::add))>::value,
      "mem_fn 结果类型不得引入虚表");

  // 1) final 目标类型经 function 保存/调用/拷贝/赋值/target 查询。
  FinalSum sum(10);
  cxx14::function<int(int, int)> f(sum);
  ASSERT_TRUE(static_cast<bool>(f));
  EXPECT_EQ(13, f(1, 2));
  EXPECT_EQ(typeid(FinalSum), f.target_type());
  ASSERT_TRUE(f.target<FinalSum>() != 0);
  EXPECT_EQ(10, f.target<FinalSum>()->base);

  cxx14::function<int(int, int)> f_copy(f);
  EXPECT_EQ(15, f_copy(2, 3));
  EXPECT_EQ(13, f(1, 2)); // 深拷贝互不影响
  f_copy = FinalSum(20);
  EXPECT_EQ(25, f_copy(2, 3));
  EXPECT_EQ(13, f(1, 2));

  // 2) final 目标经 reference_wrapper 保持引用语义，function 报告 refwrap 类型。
  cxx14::reference_wrapper<FinalSum> rw = cxx14::ref(sum);
  cxx14::function<int(int, int)> f_ref(rw);
  EXPECT_EQ(13, f_ref(1, 2));
  sum.base = 30;
  EXPECT_EQ(33, f_ref(1, 2));
  EXPECT_EQ(typeid(cxx14::reference_wrapper<FinalSum>), f_ref.target_type());

  // 3) final 可调用体经 bind / invoke；final 成员函数经 bind/mem_fn/invoke。
  const FinalBinder binder;
  auto bound = cxx14::bind(binder, 7, 3);
  EXPECT_EQ(4, bound());
  EXPECT_EQ(4, cxx14::invoke(bound));

  auto bound_mem = cxx14::bind(&FinalSum::add, &sum, 5);
  EXPECT_EQ(35, bound_mem());

  FinalSum mutable_sum(1);
  cxx14::reference_wrapper<FinalSum> mrw = cxx14::ref(mutable_sum);
  auto add_to = cxx14::bind(&FinalSum::add, mrw, cxx14::placeholders::_1);
  EXPECT_EQ(6, add_to(5));
  mutable_sum.base = 10;
  EXPECT_EQ(15, add_to(5)); // bind 中的 refwrap 保持对原对象的引用

  auto add_fn = cxx14::mem_fn(&FinalSum::add);
  EXPECT_EQ(33, add_fn(sum, 3)); // sum.base 已改为 30
  int three = 3; // C++14 invoke 的实参按左值引用转发，需传左值
  EXPECT_EQ(33, cxx14::invoke(add_fn, sum, three));
  auto base_mem = cxx14::mem_fn(&FinalSum::base);
  EXPECT_EQ(30, base_mem(sum));
  static_assert(
      std::is_same<decltype(cxx14::invoke(add_fn, sum, three)), int>::value,
      "invoke 对 final 目标成员函数的结果类型应为 int");
  static_assert(
      std::is_same<cxx14::result_of<FinalSum(int, int)>::type, int>::value,
      "result_of 对带 result_type 的 final 可调用体应解析为 int");

  // 4) final 派生类 + override 虚覆盖经 function/invoke/mem_fn 调用。
  FinalCall final_call;
  cxx14::function<int(int)> f_call(final_call);
  EXPECT_EQ(6, f_call(3));
  const BaseCall& call_base = final_call;
  int eight = 8; // invoke 的实参按左值引用转发
  EXPECT_EQ(16, cxx14::invoke(&BaseCall::compute, call_base, eight));
  EXPECT_EQ(16, cxx14::invoke(&BaseCall::compute, &final_call, eight));
  auto compute_fn = cxx14::mem_fn(&BaseCall::compute);
  EXPECT_EQ(6, compute_fn(call_base, 3));
  EXPECT_EQ(6, compute_fn(&final_call, 3));

  // 5) volatile/const 修饰与 final 组合的简单回归：final 对象可被 const 引用调用。
  const FinalSum const_sum(100);
  EXPECT_EQ(103, const_sum(1, 2));
  cxx14::function<int(int, int)> f_const(const_sum);
  EXPECT_EQ(103, f_const(1, 2));
}
