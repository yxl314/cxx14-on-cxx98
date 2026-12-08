/* 覆盖率收口 TU（task-71）：invoke 0 元重载的异常穿透路径（invoke.hpp:259
 * 收尾行的 EH landing-pad）。可调用体抛异常时 unwinding 经过 invoke 函数体，
 * 使该收尾行产生执行记录。 */
#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

namespace
{

struct ThrowingCall
{
  typedef int result_type;
  int operator()() { throw std::runtime_error("invoke unwind"); }
};

struct ThrowingMember
{
  int value;
  ThrowingMember() : value(0) {}
  int boom() { throw std::runtime_error("member unwind"); }
};

} // namespace

TEST(FunctionalInvokeUnwind, ZeroArityCallableExceptionPropagates)
{
  ThrowingCall call;
  bool caught = false;
  try
  {
    cxx14::invoke(call);
  }
  catch (const std::runtime_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

TEST(FunctionalInvokeUnwind, ZeroArityMemberFunctionExceptionPropagates)
{
  ThrowingMember obj;
  bool caught = false;
  try
  {
    cxx14::invoke(&ThrowingMember::boom, obj);
  }
  catch (const std::runtime_error&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}
