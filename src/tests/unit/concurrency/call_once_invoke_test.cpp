/* call_once INVOKE 语义（BUG-TW-CONCURRENCY-002 回归、task-113 修复后的绿色正向用例）。
 * 契约：[thread.once.callonce] 要求 INVOKE(decay-copy(f), decay-copy(args)...)；
 * C++14 下成员函数指针/成员数据指针/mem_fn 结果均可作为 callable 传给 call_once。
 * C++98 边界：字面量/临时量无法绑定成员函数形参——本测试按 invoke 文档口径
 * 先存局部变量或直接用成员指针（INVOKE 分派在库内完成）。 */
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include "concurrency_test_helpers.hpp"

using cxx14_test::Latch;

namespace
{

struct Counter
{
  int value;
  int data;

  Counter() : value(0), data(7) { }

  void bump() { ++value; }
  void add(int n) { value += n; }
  int read() const { return value; }
};

struct OnceCaller
{
  cxx14::once_flag *flag;
  Counter *counter;
  Latch *ready;
  void operator()() const
  {
    ready->set();
    cxx14::call_once(*flag, &Counter::bump, counter);
  }
};

} // namespace

TEST(CallOnceInvoke, MemberFunctionPointerWithObjectPointer)
{
  cxx14::once_flag flag;
  Counter c;
  cxx14::call_once(flag, &Counter::bump, &c);
  EXPECT_EQ(1, c.value);
  /* once 语义：同一 flag 第二次不执行 */
  cxx14::call_once(flag, &Counter::bump, &c);
  EXPECT_EQ(1, c.value);
}

TEST(CallOnceInvoke, MemberFunctionPointerWithArgument)
{
  cxx14::once_flag flag;
  Counter c;
  cxx14::call_once(flag, &Counter::add, &c, 5);
  EXPECT_EQ(5, c.value);
}

TEST(CallOnceInvoke, ConstMemberFunctionPointer)
{
  /* const 成员函数：INVOKE 分派必须保留 const 限定 */
  cxx14::once_flag flag;
  Counter c;
  c.value = 9;
  cxx14::call_once(flag, &Counter::read, &c);
  EXPECT_EQ(9, c.read());
}

/* 注：call_once(flag, &T::data, &t)（成员数据指针 + 对象指针）在当前修复后
 * 仍编译失败 —— 已登记 BUG-TW-CONCURRENCY-003（invoke 对 const 指针左值实参的
 * 重载分派缺口），修复后应补正例，故此处暂不写期望失败的用例。 */

TEST(CallOnceInvoke, MemberFunctionWithObjectReference)
{
  /* 对象引用形态：用 reference_wrapper 显式表达"对原对象的引用"（std 合法）。
   * 注：cxx14 实现对裸对象实参按引用转发而非 std 的 decay-copy（复制入参），
   * 属 B/C 类边界（见报告），故正向用例统一用 ref() 表达可见副作用。 */
  cxx14::once_flag flag;
  Counter c;
  cxx14::call_once(flag, &Counter::bump, cxx14::ref(c));
  EXPECT_EQ(1, c.value);
}

TEST(CallOnceInvoke, MemFnForm)
{
  cxx14::once_flag flag;
  Counter c;
  cxx14::call_once(flag, cxx14::mem_fn(&Counter::bump), &c);
  EXPECT_EQ(1, c.value);
}

TEST(CallOnceInvoke, ConcurrentMemberPointerOnceOnly)
{
  /* 并发握手下成员指针 call_once 只执行一次（无 sleep） */
  cxx14::once_flag flag;
  Counter c;
  Latch ready1;
  Latch ready2;
  OnceCaller caller1;
  caller1.flag = &flag;
  caller1.counter = &c;
  caller1.ready = &ready1;
  OnceCaller caller2;
  caller2.flag = &flag;
  caller2.counter = &c;
  caller2.ready = &ready2;
  cxx14::thread t1(caller1);
  cxx14::thread t2(caller2);
  ready1.wait();
  ready2.wait();
  t1.join();
  t2.join();
  EXPECT_EQ(1, c.value);
}

// BUG-TW-CONCURRENCY-003 回归：成员数据指针形态（std C++14 合法）。
namespace
{
struct DataHolder
{
  int d;
  DataHolder() : d(0) {}
};

struct CountInc
{
  int *p;
  void operator()() const { ++*p; }
};
} // namespace

TEST(CallOnceInvoke, member_data_pointer_forms)
{
  DataHolder c;
  cxx14::once_flag f1;
  cxx14::call_once(f1, &DataHolder::d, &c);
  EXPECT_EQ(0, c.d);

  cxx14::once_flag f2;
  cxx14::call_once(f2, &DataHolder::d, c);

  cxx14::once_flag f3;
  cxx14::call_once(f3, &DataHolder::d, cxx14::ref(c));

  int v = cxx14::invoke(&DataHolder::d, static_cast<DataHolder *const>(&c));
  EXPECT_EQ(0, v);

  // once-only：第二次同一 callable 不再执行
  cxx14::once_flag f4;
  int n = 0;
  CountInc inc;
  inc.p = &n;
  cxx14::call_once(f4, inc);
  cxx14::call_once(f4, inc);
  EXPECT_EQ(1, n);
}
