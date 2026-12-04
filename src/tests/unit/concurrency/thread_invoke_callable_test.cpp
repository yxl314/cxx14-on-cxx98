/* thread 构造的可调用对象 INVOKE 全形态回归（A 类能力缺陷修复）。
 *
 * 背景：[thread.thread.class] 30.3.1 要求 thread 构造等价于
 *   INVOKE(decay-copy(f), decay-copy(args)...)
 * 其中 INVOKE 必须支持函数指针、函数对象、bind 结果、reference_wrapper、
 * 成员函数指针（PMF）、成员数据指针（PMD）。修复前 thread 走
 * detail/platform/support/callable_invoke.hpp 的 _M_invoke() 直接调用
 * `_M_fn(args...)`，PMF/PMD 硬编译失败（future/async 走 _M_invoke_result 正常）。
 * 修复后 _M_invoke() 与 _M_invoke_result() 统一走 cxx14::invoke 分派。
 *
 * 并发握手：全部 join 后再断言副作用（join 建立 happens-before，无数据竞争）。
 */
#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

namespace
{

struct C
{
  int value;
  int data;
  C() : value(0), data(42) { }
  void mark() { value = 1; }
  void add(int n) { value += n; }
};

void set_to(int *p, int v) { *p = v; }

struct Functor
{
  int *out;
  explicit Functor(int *p) : out(p) { }
  void operator()() const { *out = 7; }
};

int g_free_called = 0;
void free_inc() { ++g_free_called; }

} // namespace

TEST(ThreadInvokeCallable, FreeFunctionPointer)
{
  int x = 0;
  cxx14::thread t(set_to, &x, 5);
  t.join();
  EXPECT_EQ(5, x);
}

TEST(ThreadInvokeCallable, Functor)
{
  int x = 0;
  Functor f(&x);
  cxx14::thread t(f);
  t.join();
  EXPECT_EQ(7, x);
}

TEST(ThreadInvokeCallable, ReferenceWrapper)
{
  int x = 0;
  Functor f(&x);
  cxx14::thread t(cxx14::ref(f));
  t.join();
  EXPECT_EQ(7, x);
}

TEST(ThreadInvokeCallable, BindResult)
{
  C c;
  cxx14::thread t(cxx14::bind(&C::add, &c, 5));
  t.join();
  EXPECT_EQ(5, c.value);
}

TEST(ThreadInvokeCallable, BindWithRefArgument)
{
  C c;
  cxx14::thread t(cxx14::bind(&C::add, &c, cxx14::placeholders::_1), 11);
  t.join();
  EXPECT_EQ(11, c.value);
}

TEST(ThreadInvokeCallable, MemberFunctionPointer)
{
  C c;
  cxx14::thread t(&C::mark, &c);
  t.join();
  EXPECT_EQ(1, c.value);
}

TEST(ThreadInvokeCallable, MemberFunctionPointerWithArgs)
{
  C c;
  cxx14::thread t(&C::add, &c, 3);
  t.join();
  EXPECT_EQ(3, c.value);
}

TEST(ThreadInvokeCallable, MemberFunctionPointerViaReferenceWrapper)
{
  C c;
  cxx14::thread t(&C::add, cxx14::ref(c), 4);
  t.join();
  EXPECT_EQ(4, c.value);
}

TEST(ThreadInvokeCallable, MemberDataPointer)
{
  C c;
  cxx14::thread t(&C::data, &c); // INVOKE(PMD, obj) 结果为 data 的值，thread 丢弃
  t.join();
  EXPECT_EQ(42, c.data); // PMD 只读取，不修改
}

TEST(ThreadInvokeCallable, MemberDataPointerViaReferenceWrapper)
{
  C c;
  cxx14::thread t(&C::data, cxx14::ref(c));
  t.join();
  EXPECT_EQ(42, c.data);
}

// async 走 _M_invoke_result 路径：修复不得回归（PMF 在 async 上原本可用）
TEST(ThreadInvokeCallable, AsyncMemberFunctionPointerUnchanged)
{
  C c;
  cxx14::future<void> f = cxx14::async(&C::add, &c, 6);
  f.get();
  EXPECT_EQ(6, c.value);
}

TEST(ThreadInvokeCallable, FreeFunctionPointerNoArgs)
{
  g_free_called = 0;
  cxx14::thread t(free_inc);
  t.join();
  EXPECT_EQ(1, g_free_called);
}
