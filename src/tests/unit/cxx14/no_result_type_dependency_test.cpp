/* ===========================================================================
 * 已知结果类型设施「去 result_type 依赖」契约（v8.1 P1，未来改进清单 #1）
 *
 * 背景：CXX14 参考项目吸收评估 + 未来改进清单 v8.1 P1。C++14 已移除
 * 「类函数对象必须提供 result_type」的要求，本库对**已知签名**的设施不得再
 * 依赖弱结果类型：
 *   * function<R(Args...)>：handler 直接调用可调用体（历史实现已不要求
 *     result_type，本测试把它固化为契约）；
 *   * packaged_task<R(Args...)>：v8.1 修复 —— 旧实现经 _Bind_simple 的
 *     _Bound_result 推导 result_type；本轮改用 _Task_functor 按签名 R 直接
 *     调用，无 result_type 的类函数对象可用；
 *   * async：返回类型在 C++98 无 decltype 时必须由弱结果类型推导（B 边界，
 *     文档见 docs/test-contract/concurrency.md #18/#19），本测试不涉及。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

// 无 result_type 的类函数对象（C++14 合法可调用体）。
struct NoResultType
{
  int operator()(int __x) const { return __x * 2; }
};

// 无 result_type 的 void 结果类函数对象。
struct NoResultTypeVoid
{
  explicit NoResultTypeVoid(int *__p) : _M_count(__p) { }
  void operator()() const { ++(*_M_count); }
  int *_M_count;
};

// 无 result_type 且有状态：packaged_task::reset() 后可复用。
struct NoResultTypeStateful
{
  NoResultTypeStateful() : _M_calls(0) { }
  int operator()() { return ++_M_calls; }
  int _M_calls;
};

} // namespace

TEST(NoResultTypeDependency, FunctionAcceptsFunctorWithoutResultType)
{
  cxx14::function<int(int)> __f((NoResultType()));
  EXPECT_EQ(42, __f(21));

  int __count = 0;
  cxx14::function<void()> __g((NoResultTypeVoid(&__count)));
  __g();
  EXPECT_EQ(1, __count);
}

TEST(NoResultTypeDependency, PackagedTaskAcceptsFunctorWithoutResultType)
{
  cxx14::packaged_task<int(int)> __task((NoResultType()));
  cxx14::future<int> __fut = __task.get_future();
  __task(21);
  EXPECT_EQ(42, __fut.get());
}

TEST(NoResultTypeDependency, PackagedTaskZeroArityAndResetReuse)
{
  cxx14::packaged_task<int()> __task((NoResultTypeStateful()));
  cxx14::future<int> __first = __task.get_future();
  __task();
  EXPECT_EQ(1, __first.get());

  __task.reset();
  cxx14::future<int> __second = __task.get_future();
  __task();
  EXPECT_EQ(2, __second.get());
}

TEST(NoResultTypeDependency, PackagedTaskVoidResultDiscardsReturnValue)
{
  // R = void：可调用体返回值必须被丢弃（INVOKE<R> 口径），而不是编译失败。
  cxx14::packaged_task<void(int)> __task((NoResultType()));
  cxx14::future<void> __fut = __task.get_future();
  __task(7);
  EXPECT_NO_THROW(__fut.get());
}
