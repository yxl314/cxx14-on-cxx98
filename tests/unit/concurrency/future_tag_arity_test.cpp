/* 覆盖率补充（A-R4 修复后置任务）：packaged_task / async 的 tag<_Fn> 构造
 * 0..8 元**每一种元数**都实例化并真实执行，thread 的丢弃结果调用补 8 元。
 *
 * 背景：A-R4-COMPOSITE-002/003 为 concurrency/future.hpp 新增了 tag 形参族
 * （packaged_task 9 个 tag 构造、async tag 策略/默认策略 0..8 元、
 * _Task_state/_Deferred_state/_Async_state_impl/_Bind_simple 的 tag 构造、
 * _Async_tag_maker::_M_make_async/_M_make_deferred 0..8 元、_Task_state::_M_reset
 * 的移动重建），既有测试只覆盖 0..2 元，其余元数模板实例化后代码行无执行记录。
 * 本 TU 对每种元数各建/执行/取值一次，并覆盖：
 *   * packaged_task tag 构造 0..8 元：构造 + get_future + operator() + get +
 *     reset()（_Task_state::_M_reset 的 tag 移动行）+ 异常传播（1 例）；
 *   * async tag 载体重载 0..8 元：launch::async（_M_make_async 行）、
 *     launch::deferred（_M_make_deferred 行）、默认策略（async|deferred），
 *     各自 wait/get；异常传播 1 例；
 *   * thread：无 result_type 非 void 函数对象 0..7 元 + tag 载体 8 元
 *     （_Invoke_discard 0..8 元直接调用行；thread 普通构造上限 callable+7，
 *      8 元经 tag 构造达成）。
 * 结构性不可达（不可注入）：__async_run 的 system_error 回退分支、任务体
 * 抛异常时的 EH landing-pad —— 由 lead 统一在覆盖率例外文件登记。
 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

#include <cxx14/move/move.hpp>

#include <stdexcept>

namespace
{

/* move-only 可调用体：0..8 元 operator() 都有；tag 移动构造搬走堆上累加器。
 * result_type 供 packaged_task/async 的弱结果类型推导（B 边界要求）。 */
struct MoveOnlyArity
{
  int *p;
  int base;
  typedef int result_type;

  explicit MoveOnlyArity(int b) : p(new int(0)), base(b) { }
  ~MoveOnlyArity() { delete p; }

  MoveOnlyArity(const cxx14::tag<MoveOnlyArity> &t)
      : p(t.get().p), base(t.get().base)
  { t.get().p = 0; }

  int operator()() { return *p += base; }
  int operator()(int a0) { return *p += base + a0; }
  int operator()(int a0, int a1) { return *p += base + a0 + a1; }
  int operator()(int a0, int a1, int a2) { return *p += base + a0 + a1 + a2; }
  int operator()(int a0, int a1, int a2, int a3) { return *p += base + a0 + a1 + a2 + a3; }
  int operator()(int a0, int a1, int a2, int a3, int a4) { return *p += base + a0 + a1 + a2 + a3 + a4; }
  int operator()(int a0, int a1, int a2, int a3, int a4, int a5) { return *p += base + a0 + a1 + a2 + a3 + a4 + a5; }
  int operator()(int a0, int a1, int a2, int a3, int a4, int a5, int a6) { return *p += base + a0 + a1 + a2 + a3 + a4 + a5 + a6; }
  int operator()(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7) { return *p += base + a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7; }

private:
  MoveOnlyArity(const MoveOnlyArity &);
  MoveOnlyArity &operator=(const MoveOnlyArity &);
};

/* 抛异常任务体（tag 移动构造），验证 packaged_task/async tag 路径的异常传播。 */
struct ThrowingArity
{
  int *p;
  typedef int result_type;

  ThrowingArity() : p(new int(0)) { }
  ~ThrowingArity() { delete p; }

  ThrowingArity(const cxx14::tag<ThrowingArity> &t) : p(t.get().p)
  { t.get().p = 0; }

  int operator()() { throw std::runtime_error("tag task boom"); }
  int operator()(int) { throw std::runtime_error("tag task boom"); }
  int operator()(int, int) { throw std::runtime_error("tag task boom"); }

private:
  ThrowingArity(const ThrowingArity &);
  ThrowingArity &operator=(const ThrowingArity &);
};

/* 无 result_type 的非 void 函数对象（thread 只丢弃结果）：把 base+实参和
 * 写入 sink；0..8 元全有。 */
struct NoResultArity
{
  int *sink;
  int base;

  explicit NoResultArity(int *s, int b) : sink(s), base(b) { }

  int operator()() { return *sink += base; }
  int operator()(int a0) { return *sink += base + a0; }
  int operator()(int a0, int a1) { return *sink += base + a0 + a1; }
  int operator()(int a0, int a1, int a2) { return *sink += base + a0 + a1 + a2; }
  int operator()(int a0, int a1, int a2, int a3) { return *sink += base + a0 + a1 + a2 + a3; }
  int operator()(int a0, int a1, int a2, int a3, int a4) { return *sink += base + a0 + a1 + a2 + a3 + a4; }
  int operator()(int a0, int a1, int a2, int a3, int a4, int a5) { return *sink += base + a0 + a1 + a2 + a3 + a4 + a5; }
  int operator()(int a0, int a1, int a2, int a3, int a4, int a5, int a6) { return *sink += base + a0 + a1 + a2 + a3 + a4 + a5 + a6; }
  int operator()(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7) { return *sink += base + a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7; }

  /* 普通 thread 构造按 decay 拷贝 callable，故 NoResultArity 需可拷贝
   *（无资源持有，编译器生成的拷贝即可）。 */
};

/* thread 8 元 tag 构造载体：move-only + 无 result_type（thread 丢弃结果）。 */
struct MoveOnlyNoResult8
{
  int *sink;

  explicit MoveOnlyNoResult8(int *s) : sink(s) { }
  MoveOnlyNoResult8(const cxx14::tag<MoveOnlyNoResult8> &t) : sink(t.get().sink)
  { t.get().sink = 0; }

  int operator()(int a0, int a1, int a2, int a3, int a4, int a5, int a6, int a7)
  { return *sink += a0 + a1 + a2 + a3 + a4 + a5 + a6 + a7; }

private:
  MoveOnlyNoResult8(const MoveOnlyNoResult8 &);
  MoveOnlyNoResult8 &operator=(const MoveOnlyNoResult8 &);
};

} // namespace

/* packaged_task tag 构造 0 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity0)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int()> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt();
  EXPECT_EQ(10 + 0, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt();
  EXPECT_EQ(20, fu2.get());
}
/* packaged_task tag 构造 1 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity1)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int(int)> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt(1);
  EXPECT_EQ(10 + 1, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt(1);
  EXPECT_EQ(22, fu2.get());
}
/* packaged_task tag 构造 2 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity2)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int(int, int)> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt(1, 1);
  EXPECT_EQ(10 + 2, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt(1, 1);
  EXPECT_EQ(24, fu2.get());
}
/* packaged_task tag 构造 3 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity3)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int(int, int, int)> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt(1, 1, 1);
  EXPECT_EQ(10 + 3, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt(1, 1, 1);
  EXPECT_EQ(26, fu2.get());
}
/* packaged_task tag 构造 4 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity4)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int(int, int, int, int)> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt(1, 1, 1, 1);
  EXPECT_EQ(10 + 4, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt(1, 1, 1, 1);
  EXPECT_EQ(28, fu2.get());
}
/* packaged_task tag 构造 5 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity5)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int(int, int, int, int, int)> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt(1, 1, 1, 1, 1);
  EXPECT_EQ(10 + 5, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt(1, 1, 1, 1, 1);
  EXPECT_EQ(30, fu2.get());
}
/* packaged_task tag 构造 6 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity6)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int(int, int, int, int, int, int)> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt(1, 1, 1, 1, 1, 1);
  EXPECT_EQ(10 + 6, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt(1, 1, 1, 1, 1, 1);
  EXPECT_EQ(32, fu2.get());
}
/* packaged_task tag 构造 7 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity7)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int(int, int, int, int, int, int, int)> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt(1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(10 + 7, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt(1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(34, fu2.get());
}
/* packaged_task tag 构造 8 元：构造 + get_future + 执行 + get + reset 移动重建。 */
TEST(FutureTagArity, PackagedTaskTagCtorArity8)
{
  MoveOnlyArity fn(10);
  cxx14::packaged_task<int(int, int, int, int, int, int, int, int)> pt(cxx14::move(fn));
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu1 = pt.get_future();
  pt(1, 1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(10 + 8, fu1.get());

  /* reset()：_Task_state::_M_reset 以 tag 移动重建状态（累加器状态保留）。 */
  pt.reset();
  EXPECT_TRUE(pt.valid());
  cxx14::future<int> fu2 = pt.get_future();
  pt(1, 1, 1, 1, 1, 1, 1, 1);
  EXPECT_EQ(36, fu2.get());
}

/* packaged_task tag 路径异常传播：任务体抛出 → future::get 重抛原异常类型。 */
TEST(FutureTagArity, PackagedTaskTagCtorPropagatesException)
{
  ThrowingArity fn;
  cxx14::packaged_task<int(int, int)> pt(cxx14::move(fn));
  cxx14::future<int> fu = pt.get_future();
  pt(1, 2);
  EXPECT_THROW(fu.get(), std::runtime_error);
}

/* async tag 重载 0 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity0)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn));
  fu.wait();
  EXPECT_EQ(10 + 0, fu.get());
}
/* async tag 重载 1 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity1)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn), 1);
  fu.wait();
  EXPECT_EQ(10 + 1, fu.get());
}
/* async tag 重载 2 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity2)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn), 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 2, fu.get());
}
/* async tag 重载 3 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity3)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn), 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 3, fu.get());
}
/* async tag 重载 4 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity4)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn), 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 4, fu.get());
}
/* async tag 重载 5 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity5)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn), 1, 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 5, fu.get());
}
/* async tag 重载 6 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity6)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn), 1, 1, 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 6, fu.get());
}
/* async tag 重载 7 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity7)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn), 1, 1, 1, 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 7, fu.get());
}
/* async tag 重载 8 元（launch::async）。 */
TEST(FutureTagArity, AsyncLaunchAsyncTagArity8)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async, cxx14::move(fn), 1, 1, 1, 1, 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 8, fu.get());
}
/* async tag 重载 0 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity0)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn));
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 0, fu.get());
}
/* async tag 重载 1 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity1)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn), 1);
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 1, fu.get());
}
/* async tag 重载 2 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity2)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn), 1, 1);
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 2, fu.get());
}
/* async tag 重载 3 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity3)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn), 1, 1, 1);
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 3, fu.get());
}
/* async tag 重载 4 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity4)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn), 1, 1, 1, 1);
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 4, fu.get());
}
/* async tag 重载 5 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity5)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn), 1, 1, 1, 1, 1);
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 5, fu.get());
}
/* async tag 重载 6 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity6)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn), 1, 1, 1, 1, 1, 1);
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 6, fu.get());
}
/* async tag 重载 7 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity7)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn), 1, 1, 1, 1, 1, 1, 1);
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 7, fu.get());
}
/* async tag 重载 8 元（launch::deferred）。 */
TEST(FutureTagArity, AsyncLaunchDeferredTagArity8)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::launch::deferred, cxx14::move(fn), 1, 1, 1, 1, 1, 1, 1, 1);
  /* deferred：get 时在调用线程执行（_M_make_deferred 行）。 */
  EXPECT_EQ(cxx14::future_status::deferred,
            fu.wait_for(cxx14::chrono::milliseconds(0)));
  fu.wait(); /* deferred：wait 触发任务执行 */
  EXPECT_EQ(10 + 8, fu.get());
}
/* async tag 重载 0 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity0)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn));
  fu.wait();
  EXPECT_EQ(10 + 0, fu.get());
}
/* async tag 重载 1 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity1)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1);
  fu.wait();
  EXPECT_EQ(10 + 1, fu.get());
}
/* async tag 重载 2 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity2)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 2, fu.get());
}
/* async tag 重载 3 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity3)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 3, fu.get());
}
/* async tag 重载 4 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity4)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 4, fu.get());
}
/* async tag 重载 5 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity5)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1, 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 5, fu.get());
}
/* async tag 重载 6 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity6)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1, 1, 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 6, fu.get());
}
/* async tag 重载 7 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity7)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1, 1, 1, 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 7, fu.get());
}
/* async tag 重载 8 元（默认策略 async|deferred）。 */
TEST(FutureTagArity, AsyncDefaultPolicyTagArity8)
{
  MoveOnlyArity fn(10);
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1, 1, 1, 1, 1, 1, 1, 1);
  fu.wait();
  EXPECT_EQ(10 + 8, fu.get());
}

/* async tag 路径异常传播：launch::async 任务体抛出 → get 重抛原异常类型。 */
TEST(FutureTagArity, AsyncTagCtorPropagatesException)
{
  ThrowingArity fn;
  cxx14::future<int> fu = cxx14::async(cxx14::launch::async,
                                      cxx14::move(fn), 5);
  EXPECT_THROW(fu.get(), std::runtime_error);
}

TEST(FutureTagArity, AsyncDefaultPolicyTagPropagatesException)
{
  ThrowingArity fn;
  cxx14::future<int> fu = cxx14::async(cxx14::move(fn), 1, 2);
  EXPECT_THROW(fu.get(), std::runtime_error);
}

/* thread 丢弃结果：无 result_type 的非 void 函数对象 0 元。 */
TEST(FutureTagArity, ThreadDiscardResultArity0)
{
  int sink = 0;
  NoResultArity fn(&sink, 1);
  cxx14::thread t(fn);
  t.join();
  EXPECT_EQ(1, sink);
}
/* thread 丢弃结果：无 result_type 的非 void 函数对象 1 元。 */
TEST(FutureTagArity, ThreadDiscardResultArity1)
{
  int sink = 0;
  NoResultArity fn(&sink, 1);
  cxx14::thread t(fn, 1);
  t.join();
  EXPECT_EQ(2, sink);
}
/* thread 丢弃结果：无 result_type 的非 void 函数对象 2 元。 */
TEST(FutureTagArity, ThreadDiscardResultArity2)
{
  int sink = 0;
  NoResultArity fn(&sink, 1);
  cxx14::thread t(fn, 1, 1);
  t.join();
  EXPECT_EQ(3, sink);
}
/* thread 丢弃结果：无 result_type 的非 void 函数对象 3 元。 */
TEST(FutureTagArity, ThreadDiscardResultArity3)
{
  int sink = 0;
  NoResultArity fn(&sink, 1);
  cxx14::thread t(fn, 1, 1, 1);
  t.join();
  EXPECT_EQ(4, sink);
}
/* thread 丢弃结果：无 result_type 的非 void 函数对象 4 元。 */
TEST(FutureTagArity, ThreadDiscardResultArity4)
{
  int sink = 0;
  NoResultArity fn(&sink, 1);
  cxx14::thread t(fn, 1, 1, 1, 1);
  t.join();
  EXPECT_EQ(5, sink);
}
/* thread 丢弃结果：无 result_type 的非 void 函数对象 5 元。 */
TEST(FutureTagArity, ThreadDiscardResultArity5)
{
  int sink = 0;
  NoResultArity fn(&sink, 1);
  cxx14::thread t(fn, 1, 1, 1, 1, 1);
  t.join();
  EXPECT_EQ(6, sink);
}
/* thread 丢弃结果：无 result_type 的非 void 函数对象 6 元。 */
TEST(FutureTagArity, ThreadDiscardResultArity6)
{
  int sink = 0;
  NoResultArity fn(&sink, 1);
  cxx14::thread t(fn, 1, 1, 1, 1, 1, 1);
  t.join();
  EXPECT_EQ(7, sink);
}
/* thread 丢弃结果：无 result_type 的非 void 函数对象 7 元。 */
TEST(FutureTagArity, ThreadDiscardResultArity7)
{
  int sink = 0;
  NoResultArity fn(&sink, 1);
  cxx14::thread t(fn, 1, 1, 1, 1, 1, 1, 1);
  t.join();
  EXPECT_EQ(8, sink);
}

/* thread 丢弃结果：8 元经 tag 构造（thread 普通构造上限 callable+7 元；
 * _Bound_call/_Invoke_discard 的 8 元行由此实例化执行）。 */
TEST(FutureTagArity, ThreadDiscardResultArity8ViaTag)
{
  int sink = 0;
  MoveOnlyNoResult8 fn(&sink);
  cxx14::thread t(cxx14::move(fn), 1, 1, 1, 1, 1, 1, 1, 1);
  t.join();
  EXPECT_EQ(8, sink);
}

