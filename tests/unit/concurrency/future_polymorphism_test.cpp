// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// concurrency · C++98 档公开多态面与虚派发测试（1.1.7 virtual/override/final 审查配套）
//
// 用途：
//   * 锁定 C++98 模式下 future_error 的虚析构与多态删除语义（delete 基类指针
//     触发派生析构）、what() 覆写经 future_error&/logic_error&/exception& 的
//     虚派发；
//   * 锁定 error_category 的虚删与 future_category() 虚派发（name/message/
//     default_error_condition/equivalent），以及用户派生类别经 error_code/
//     future_error 的可用性；
//   * 锁定 broken_promise 路径仍按 future_error 抛出并可按逻辑基类捕获。
//
// 说明：C++98 无 override/final 关键字，本文件按 C++98 虚覆写语法编写；C++14 档
// 的 override/final 编译期语义面由 tests/cxx14/concurrency/
// concurrency_cxx14_override_final_test.cpp 锁定。本文件只经公开聚合头，不引用
// 内部名（CXX14_DETAIL_* / cxx14::detail::）。

#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <exception>
#include <stdexcept>
#include <string>

namespace
{

bool starts_with(const char *s, const char *prefix)
{
  while (*prefix != '\0')
    {
      if (*s != *prefix)
        return false;
      ++s;
      ++prefix;
    }
  return true;
}

class user_future_error : public cxx14::future_error
{
 public:
  explicit user_future_error(const cxx14::error_code &__ec, int *__dtors)
    : cxx14::future_error(__ec), _dtors(__dtors)
  {
  }

  ~user_future_error() throw() { ++*_dtors; }

  const char *what() const throw() { return "user future error"; }

 private:
  int *_dtors;
};

class user_error_category : public cxx14::error_category
{
 public:
  explicit user_error_category(int *__dtors) : _dtors(__dtors) {}

  ~user_error_category() throw() { ++*_dtors; }

  const char *name() const throw() { return "user-errc"; }

  std::string message(int __value) const
  {
    return __value == 7 ? std::string("user:7") : std::string("user-other");
  }

 private:
  int *_dtors;
};

} // namespace

// future_error 的可观察多态面：what() 经三档基类引用一致派发，code/category 保真。
// CONTRACT: concurrency:20
TEST(FuturePolymorphism, FutureErrorBaseReferenceDispatch)
{
  cxx14::future_error __err(
      cxx14::make_error_code(cxx14::future_errc::broken_promise));
  cxx14::future_error &__fref = __err;
  std::logic_error &__lref = __err;
  std::exception &__eref = __err;

  EXPECT_TRUE(__fref.what() == __lref.what());
  EXPECT_TRUE(__fref.what() == __eref.what());
  EXPECT_TRUE(starts_with(__fref.what(), "std::future_error: "));
  EXPECT_TRUE(__err.code()
              == cxx14::make_error_code(cxx14::future_errc::broken_promise));
  EXPECT_EQ(&__err.code().category(), &cxx14::future_category());

  bool __caught = false;
  try
    {
      throw cxx14::future_error(
          cxx14::make_error_code(cxx14::future_errc::no_state));
    }
  catch (const std::logic_error &__e)
    {
      __caught = true;
      EXPECT_TRUE(starts_with(__e.what(), "std::future_error: "));
    }
  catch (...)
    {
      ADD_FAILURE() << "future_error 未按 logic_error 捕获";
    }
  EXPECT_TRUE(__caught);
}

// broken_promise：promise 未 set 即销毁，future::get() 抛 future_error。
// CONTRACT: concurrency:20
TEST(FuturePolymorphism, BrokenPromiseThrowsFutureError)
{
  cxx14::promise<int> *__p = new cxx14::promise<int>();
  cxx14::future<int> __f = __p->get_future();
  delete __p;

  bool __caught = false;
  try
    {
      (void)__f.get();
    }
  catch (const cxx14::future_error &__e)
    {
      __caught = true;
      EXPECT_TRUE(__e.code()
                  == cxx14::make_error_code(
                      cxx14::future_errc::broken_promise));
      EXPECT_EQ(&__e.code().category(), &cxx14::future_category());
    }
  catch (...)
    {
      ADD_FAILURE() << "broken_promise 应抛 cxx14::future_error";
    }
  EXPECT_TRUE(__caught);
}

// 用户派生 future_error：what() 覆写经各基类引用派发；经基类指针删除命中派生析构。
// CONTRACT: concurrency:20
TEST(FuturePolymorphism, UserDerivedFutureErrorVirtualDispatchAndDeletion)
{
  int __dtors = 0;
  {
    user_future_error __err(
        cxx14::make_error_code(cxx14::future_errc::promise_already_satisfied),
        &__dtors);
    cxx14::future_error &__fref = __err;
    std::logic_error &__lref = __err;
    std::exception &__eref = __err;
    EXPECT_TRUE(std::string(__fref.what()) == std::string("user future error"));
    EXPECT_TRUE(std::string(__lref.what()) == std::string("user future error"));
    EXPECT_TRUE(std::string(__eref.what()) == std::string("user future error"));
    EXPECT_TRUE(__fref.code()
                == cxx14::make_error_code(
                    cxx14::future_errc::promise_already_satisfied));

    std::exception *__heap = new user_future_error(
        cxx14::make_error_code(cxx14::future_errc::future_already_retrieved),
        &__dtors);
    EXPECT_EQ(__dtors, 0);
    delete __heap;
    EXPECT_EQ(__dtors, 1);

    cxx14::future_error *__heap2 = new user_future_error(
        cxx14::make_error_code(cxx14::future_errc::no_state), &__dtors);
    delete __heap2;
    EXPECT_EQ(__dtors, 2);
  }
  EXPECT_EQ(__dtors, 3);

  bool __caught = false;
  try
    {
      throw user_future_error(
          cxx14::make_error_code(cxx14::future_errc::broken_promise), &__dtors);
    }
  catch (const std::exception &__e)
    {
      __caught = true;
      EXPECT_TRUE(std::string(__e.what()) == std::string("user future error"));
    }
  catch (...)
    {
      ADD_FAILURE() << "派生 future_error 未按 std::exception 捕获";
    }
  EXPECT_TRUE(__caught);
}

// 用户派生 error_category：name/message/default_error_condition 经基类引用虚派发；
// 经基类指针删除命中派生析构；error_code/future_error 携带用户类别自洽。
// CONTRACT: concurrency:20
TEST(FuturePolymorphism, UserErrorCategoryVirtualDispatchAndDeletion)
{
  int __dtors = 0;
  {
    user_error_category __cat(&__dtors);
    const cxx14::error_code __ec(7, __cat);
    EXPECT_EQ(&__ec.category(), &__cat);
    EXPECT_TRUE(std::string(__ec.category().name()) == std::string("user-errc"));
    EXPECT_TRUE(__ec.message() == std::string("user:7"));

    const cxx14::error_category &__cref = __ec.category();
    EXPECT_TRUE(std::string(__cref.name()) == std::string("user-errc"));
    EXPECT_TRUE(__cref.message(7) == std::string("user:7"));
    EXPECT_EQ(__cref.default_error_condition(7).value(), 7);
    EXPECT_EQ(&__cref.default_error_condition(7).category(), &__cat);

    cxx14::future_error __err(__ec);
    EXPECT_TRUE(__err.code() == __ec);
    EXPECT_EQ(&__err.code().category(), &__cat);
    EXPECT_TRUE(std::string(__err.what()).find("user:7") != std::string::npos);

    cxx14::error_category *__heap = new user_error_category(&__dtors);
    EXPECT_EQ(__dtors, 0);
    delete __heap;
    EXPECT_EQ(__dtors, 1);
  }
  EXPECT_EQ(__dtors, 2);
}

// future_category() 提供的虚派发面：单例、name/message、error_code/error_condition 自洽。
// CONTRACT: concurrency:20
TEST(FuturePolymorphism, FutureCategoryVirtualDispatch)
{
  const cxx14::error_category &__cat = cxx14::future_category();
  EXPECT_EQ(&__cat, &cxx14::future_category());
  EXPECT_TRUE(std::string(__cat.name()) == std::string("future"));
  EXPECT_FALSE(__cat.message(1).empty());
  EXPECT_FALSE(__cat.message(4).empty());

  const cxx14::future_errc __errs[4] = {
      cxx14::future_errc::future_already_retrieved,
      cxx14::future_errc::promise_already_satisfied,
      cxx14::future_errc::no_state,
      cxx14::future_errc::broken_promise};
  for (int __i = 0; __i < 4; ++__i)
    {
      const cxx14::error_code __ec = cxx14::make_error_code(__errs[__i]);
      const cxx14::error_condition __cond =
          cxx14::make_error_condition(__errs[__i]);
      EXPECT_EQ(__ec.value(), static_cast<int>(__errs[__i]));
      EXPECT_EQ(&__ec.category(), &__cat);
      EXPECT_EQ(&__cond.category(), &__cat);
      EXPECT_EQ(__cond.value(), static_cast<int>(__errs[__i]));
      EXPECT_TRUE(__ec == cxx14::make_error_code(__errs[__i]));
      EXPECT_TRUE(__ec.message() == __cat.message(__ec.value()));
      EXPECT_EQ(&__ec.default_error_condition().category(), &__cat);
      EXPECT_EQ(__ec.default_error_condition().value(), __ec.value());
    }
}
