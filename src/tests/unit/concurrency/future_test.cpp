// future / shared_future / promise / packaged_task / async 测试。
//
// 口径：GCC 6.4 <future> C++14 分支改造后的公开面；C++98 定长 0~8 元。
// 与真实 std::future 的可观察语义（返回值/异常/状态）在 el6 g++-9 上做过
// 差分（docs/cxx14差分-04-并发套件.md 记录）；本文件不包含 C++11 语法。
// ---- gtest 迁移 -----------------------------------------------------------
// 已从 src/tests/future_test.cpp 迁移到 src/tests/unit/concurrency/ 并 GoogleTest 化：
// 原 test_*() 用例 -> TEST(Future, <case>)，校验统一为 EXPECT_* 断言；构建/运行
// 走 CMake 目标 cxx14_test_unit_concurrency_future_test。

#include <gtest/gtest.h>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/chrono/chrono.hpp>

#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

namespace
{

struct Add
{
  typedef int result_type;
  int operator()(int a, int b) const { return a + b; }
};

struct AddOne
{
  typedef int result_type;
  int operator()(int a) const { return a + 1; }
};

struct VoidFn
{
  typedef void result_type;
  void operator()() const { }
};

// 结果提供者析构回归用（0 元、返回 49）
struct Sqr
{
  typedef int result_type;
  int operator()() const { return 49; }
};

struct Setter
{
  cxx14::promise<int> *_M_p;
  int _M_v;
  void operator()() const { _M_p->set_value(_M_v); }
};

struct Thrower
{
  typedef int result_type;
  int operator()() const { throw std::runtime_error("boom"); }
};

struct ThrowVoid
{
  typedef void result_type;
  void operator()() const { throw std::runtime_error("void boom"); }
};

struct RefAdd
{
  typedef int result_type;
  int operator()(int &x) const
  {
    x += 1;
    return x;
  }
};

struct Member
{
  int _M_v;
  Member() : _M_v(7) { }
  int add(int a) { return _M_v + a; }
  int cadd(int a) const { return _M_v + a; }
};

struct Counter
{
  cxx14::atomic<int> _M_n;
  Counter() : _M_n(0) { }
  void inc() { _M_n.fetch_add(1); }
};

static void stress_producer(cxx14::atomic<int> *__sum)
{
  for (int i = 0; i < 2000; ++i)
    {
      cxx14::promise<int> __p;
      cxx14::future<int> __f = __p.get_future();
      __p.set_value(i);
      EXPECT_TRUE(__f.get() == i);
      __sum->fetch_add(1);
    }
}

static void stress_consumer(const cxx14::shared_future<int> *__sf,
			    cxx14::atomic<int> *__sum)
{
  for (int i = 0; i < 2000; ++i)
    {
      EXPECT_TRUE(__sf->get() == 1234);
      __sum->fetch_add(1);
    }
}

} // namespace

TEST(Future, promise_future)
{
  // 值形态
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    EXPECT_TRUE(__f.valid());
  }
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_value(42);
    EXPECT_TRUE(__f.valid());
    EXPECT_TRUE(__f.get() == 42);
    EXPECT_TRUE(!__f.valid());
  }
  {
    cxx14::promise<std::string> __p;
    cxx14::future<std::string> __f = __p.get_future();
    __p.set_value(std::string("hello"));
    EXPECT_TRUE(__f.get() == "hello");
  }

  // void 形态
  {
    cxx14::promise<void> __p;
    cxx14::future<void> __f = __p.get_future();
    __p.set_value();
    __f.get();
    EXPECT_TRUE(!__f.valid());
  }

  // 引用形态
  {
    int __v = 3;
    cxx14::promise<int &> __p;
    cxx14::future<int &> __f = __p.get_future();
    __p.set_value(__v);
    int &__r = __f.get();
    EXPECT_TRUE(&__r == &__v);
    __r = 9;
    EXPECT_TRUE(__v == 9);
  }

  // tag 移动形态：promise / future
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_value(11);
    cxx14::future<int> __f2(cxx14::move(__f));
    EXPECT_TRUE(!__f.valid());
    EXPECT_TRUE(__f2.valid() && __f2.get() == 11);
  }
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    cxx14::promise<int> __p2(cxx14::move(__p));
    __p2.set_value(12);
    EXPECT_TRUE(__f.get() == 12);
  }

  // set_exception
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_exception(cxx14::make_exception_ptr(std::runtime_error("bad")));
    bool __ok = false;
    try
      {
	__f.get();
      }
    catch (const std::runtime_error &__e)
      {
	__ok = std::strcmp(__e.what(), "bad") == 0;
      }
    EXPECT_TRUE(__ok);
  }
  {
    cxx14::promise<void> __p;
    cxx14::future<void> __f = __p.get_future();
    __p.set_exception(cxx14::make_exception_ptr(std::logic_error("vb")));
    EXPECT_THROW(__f.get(), std::logic_error);
  }

  // broken_promise
  {
    cxx14::future<int> __f;
    {
      cxx14::promise<int> __p;
      cxx14::future<int> __tmp = __p.get_future();
      __f = cxx14::move(__tmp);
    }
    bool __ok = false;
    try
      {
	__f.get();
      }
    catch (const cxx14::future_error &__e)
      {
	__ok = (__e.code() ==
		cxx14::make_error_code(cxx14::future_errc::broken_promise));
      }
    EXPECT_TRUE(__ok);
  }

  // 错误码：重复 get_future / 重复 set / 无状态
  {
    cxx14::promise<int> __p;
    __p.get_future();
    EXPECT_THROW(__p.get_future(), cxx14::future_error);
  }
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_value(1);
    EXPECT_THROW(__p.set_value(2), cxx14::future_error);
    EXPECT_TRUE(__f.get() == 1);
  }
  {
    cxx14::future<int> __f;
    EXPECT_THROW(__f.get(), cxx14::future_error);
    EXPECT_THROW(__f.wait(), cxx14::future_error);
    EXPECT_TRUE(!__f.valid());
  }
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_value(5);
    EXPECT_TRUE(__f.get() == 5);
    EXPECT_THROW(__f.get(), cxx14::future_error);
  }
}

TEST(Future, shared_future)
{
  cxx14::promise<int> __p;
  cxx14::shared_future<int> __sf = __p.get_future().share();
  EXPECT_TRUE(__sf.valid());
  __p.set_value(77);
  EXPECT_TRUE(__sf.get() == 77);
  EXPECT_TRUE(__sf.get() == 77);
  cxx14::shared_future<int> __sf2(__sf);
  EXPECT_TRUE(__sf2.get() == 77);
  cxx14::shared_future<int> __sf3(cxx14::move(__sf));
  EXPECT_TRUE(__sf3.get() == 77);
  EXPECT_TRUE(!__sf.valid());

  // shared_future<void> / <T&>
  cxx14::promise<void> __pv;
  cxx14::shared_future<void> __sv = __pv.get_future().share();
  __pv.set_value();
  __sv.get();
  __sv.get();

  int __v = 8;
  cxx14::promise<int &> __pr;
  cxx14::shared_future<int &> __sr = __pr.get_future().share();
  __pr.set_value(__v);
  EXPECT_TRUE(&__sr.get() == &__v);
}

TEST(Future, wait)
{
  // wait 阻塞直到 set
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    Setter __s;
    __s._M_p = &__p;
    __s._M_v = 21;
    cxx14::thread __t(__s);
    __f.wait();
    EXPECT_TRUE(__f.get() == 21);
    __t.join();
  }

  // wait_for 超时路径
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    cxx14::future_status __st =
	__f.wait_for(cxx14::chrono::milliseconds(20));
    EXPECT_TRUE(__st == cxx14::future_status::timeout);
    __p.set_value(1);
    __st = __f.wait_for(cxx14::chrono::milliseconds(20));
    EXPECT_TRUE(__st == cxx14::future_status::ready);
    EXPECT_TRUE(__f.get() == 1);
  }

  // wait_until（steady_clock；C++98 侧按“到绝对时间的剩余量”实现）
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    cxx14::future_status __st = __f.wait_until(
	cxx14::chrono::steady_clock::now() + cxx14::chrono::milliseconds(20));
    EXPECT_TRUE(__st == cxx14::future_status::timeout);
    __p.set_value(3);
    __st = __f.wait_until(cxx14::chrono::steady_clock::now() +
			  cxx14::chrono::milliseconds(20));
    EXPECT_TRUE(__st == cxx14::future_status::ready);
    EXPECT_TRUE(__f.get() == 3);
  }
}

TEST(Future, packaged_task)
{
  // 普通函数对象
  {
    Add __add;
    cxx14::packaged_task<int(int, int)> __pt(__add);
    EXPECT_TRUE(__pt.valid());
    cxx14::future<int> __f = __pt.get_future();
    __pt(3, 4);
    EXPECT_TRUE(__f.get() == 7);
    EXPECT_THROW(__pt(1, 2), cxx14::future_error); // 已 satisfied
  }

  // void
  {
    VoidFn __fn;
    cxx14::packaged_task<void()> __pt(__fn);
    cxx14::future<void> __f = __pt.get_future();
    __pt();
    __f.get();
  }

  // 函数指针
  {
    struct Len { static int _S_len(const char *s) { return (int)std::strlen(s); } };
    cxx14::packaged_task<int(const char *)> __pt(&Len::_S_len);
    cxx14::future<int> __f = __pt.get_future();
    __pt("abcd");
    EXPECT_TRUE(__f.get() == 4);
  }

  // 引用实参
  {
    RefAdd __fn;
    int __v = 5;
    cxx14::packaged_task<int(int &)> __pt(__fn);
    cxx14::future<int> __f = __pt.get_future();
    __pt(__v);
    EXPECT_TRUE(__f.get() == 6);
    EXPECT_TRUE(__v == 6);
  }

  // reset：可再次执行；reset 前旧 future 保持旧值
  {
    AddOne __fn;
    cxx14::packaged_task<int(int)> __pt(__fn);
    cxx14::future<int> __f1 = __pt.get_future();
    __pt(10);
    EXPECT_TRUE(__f1.get() == 11);
    __pt.reset();
    cxx14::future<int> __f2 = __pt.get_future();
    __pt(20);
    EXPECT_TRUE(__f2.get() == 21);
  }

  // 移动
  {
    Add __add;
    cxx14::packaged_task<int(int, int)> __pt(__add);
    cxx14::packaged_task<int(int, int)> __pt2(cxx14::move(__pt));
    EXPECT_TRUE(!__pt.valid());
    EXPECT_TRUE(__pt2.valid());
    cxx14::future<int> __f = __pt2.get_future();
    __pt2(2, 3);
    EXPECT_TRUE(__f.get() == 5);
  }

  // 空 packaged_task
  {
    cxx14::packaged_task<int()> __pt;
    EXPECT_TRUE(!__pt.valid());
    EXPECT_THROW(__pt.get_future(), cxx14::future_error);
    EXPECT_THROW(__pt(), cxx14::future_error);
  }

  // 异常传播
  {
    Thrower __fn;
    cxx14::packaged_task<int()> __pt(__fn);
    cxx14::future<int> __f = __pt.get_future();
    __pt();
    EXPECT_THROW(__f.get(), std::runtime_error);
  }

  // 成员函数指针（invoke 形态：对象指针 + 实参）
  {
    Member __m;
    cxx14::packaged_task<int(Member *, int)> __pt(&Member::add);
    cxx14::future<int> __f = __pt.get_future();
    __pt(&__m, 3);
    EXPECT_TRUE(__f.get() == 10);
  }
}

// 回归（el6 旧运行库边界修复）：exception_ptr 的 GNU 路径委托宿主 libstdc++
// 的 C++11 ABI 入口（current_exception / rethrow_exception / 拷贝构造 / 析构），
// 不再按 GCC 6.4 内部布局自管引用计数。这里覆盖：make_exception_ptr、跨线程
// 捕获后重抛、容器副本在原始 exception_ptr 释放后仍可重抛。
static cxx14::exception_ptr g_cross_thread_ep;

struct CaptureThrowOnThread
{
  void operator()() const
  {
    try
      {
        throw std::runtime_error("cross");
      }
    catch (...)
      {
        g_cross_thread_ep = cxx14::current_exception();
      }
  }
};

TEST(Future, exception_ptr_host_abi)
{
  // 1) make_exception_ptr + rethrow_exception
  {
    cxx14::exception_ptr __p
      = cxx14::make_exception_ptr(std::runtime_error("made"));
    EXPECT_TRUE(__p != cxx14::exception_ptr());
    bool __ok = false;
    try
      {
        cxx14::rethrow_exception(__p);
      }
    catch (const std::runtime_error &__e)
      {
        __ok = (std::strcmp(__e.what(), "made") == 0);
      }
    EXPECT_TRUE(__ok);
  }

  // 2) 工作线程捕获，主线程 join 后重抛（跨线程引用计数）
  {
    g_cross_thread_ep = cxx14::exception_ptr();
    cxx14::thread __t((CaptureThrowOnThread()));
    __t.join();
    EXPECT_TRUE(g_cross_thread_ep != cxx14::exception_ptr());
    bool __ok = false;
    try
      {
        cxx14::rethrow_exception(g_cross_thread_ep);
      }
    catch (const std::runtime_error &__e)
      {
        __ok = (std::strcmp(__e.what(), "cross") == 0);
      }
    EXPECT_TRUE(__ok);
  }

  // 3) vector 副本在原始 exception_ptr 释放后仍可重抛
  {
    cxx14::vector<cxx14::exception_ptr> __v;
    __v.push_back(g_cross_thread_ep);
    __v.push_back(__v[0]);
    g_cross_thread_ep = cxx14::exception_ptr();
    bool __ok = false;
    try
      {
        cxx14::rethrow_exception(__v[1]);
      }
    catch (const std::runtime_error &__e)
      {
        __ok = (std::strcmp(__e.what(), "cross") == 0);
      }
    EXPECT_TRUE(__ok);
  }
}

// 回归（复合示例发现）：结果提供者（promise / packaged_task）在任务成功
// 写入结果后、future.get() 之前析构，不得把已就绪状态改写为 broken_promise。
// GCC 6.4 原文在 setter 里 return std::move(*_M_storage / *_M_result) 把预分配
// 结果移出；移植早期误写成拷贝，导致析构时误判未就绪 → get() 抛 future_error。
TEST(Future, provider_destroyed_before_get)
{
  // 1) promise：set_value 后析构
  {
    cxx14::future<int> __f;
    {
      cxx14::promise<int> __p;
      __f = __p.get_future();
      __p.set_value(42);
    }
    EXPECT_TRUE(__f.valid());
    EXPECT_TRUE(__f.get() == 42);
  }

  // 2) packaged_task：执行后析构
  {
    cxx14::future<int> __f;
    {
      cxx14::packaged_task<int()> __pt((Sqr()));
      __f = __pt.get_future();
      __pt();
    }
    EXPECT_TRUE(__f.get() == 49);
  }

  // 3) set_exception 后析构：异常必须原样传播（而非 broken_promise）
  {
    cxx14::future<int> __f;
    {
      cxx14::promise<int> __p;
      __f = __p.get_future();
      __p.set_exception(cxx14::make_exception_ptr(std::runtime_error("boom")));
    }
    bool __caught = false;
    try
      {
        (void)__f.get();
      }
    catch (const std::runtime_error &__e)
      {
        __caught = (std::string(__e.what()) == "boom");
      }
    EXPECT_TRUE(__caught);
  }
}

TEST(Future, async)
{
  // launch::async
  {
    cxx14::future<int> __f = cxx14::async(cxx14::launch::async, AddOne(), 5);
    EXPECT_TRUE(__f.get() == 6);
  }

  // launch::deferred：首次 get 才执行（惰性）
  {
    Counter __c;
    cxx14::future<void> __f =
	cxx14::async(cxx14::launch::deferred, &Counter::inc, &__c);
    EXPECT_TRUE(__c._M_n.load() == 0);
    // 对 deferred future 调 wait_for：GCC 语义返回 deferred，不执行函数
    EXPECT_TRUE(__f.wait_for(cxx14::chrono::milliseconds(0)) ==
	  cxx14::future_status::deferred);
    EXPECT_TRUE(__c._M_n.load() == 0);
    __f.get(); // 首次 get 执行
    EXPECT_TRUE(__c._M_n.load() == 1);
    __f = cxx14::async(cxx14::launch::deferred, &Counter::inc, &__c);
    __f.wait(); // wait 也会执行 deferred 函数
    EXPECT_TRUE(__c._M_n.load() == 2);
  }

  // 默认 policy（async|deferred）
  {
    cxx14::future<int> __f = cxx14::async(AddOne(), 9);
    EXPECT_TRUE(__f.get() == 10);
  }

  // 异常传播（async）
  {
    cxx14::future<int> __f =
	cxx14::async(cxx14::launch::async, Thrower());
    EXPECT_THROW(__f.get(), std::runtime_error);
  }
  {
    cxx14::future<void> __f =
	cxx14::async(cxx14::launch::async, ThrowVoid());
    EXPECT_THROW(__f.get(), std::runtime_error);
  }

  // 函数对象 + 引用包装
  {
    int __v = 4;
    cxx14::future<int> __f = cxx14::async(cxx14::launch::deferred, RefAdd(),
					  cxx14::ref(__v));
    EXPECT_TRUE(__f.get() == 5);
    EXPECT_TRUE(__v == 5);
  }

  // async 0~8 元实参（8 元）
  {
    cxx14::future<int> __f = cxx14::async(cxx14::launch::async, AddOne(), 41);
    EXPECT_TRUE(__f.get() == 42);
  }
}

TEST(Future, stress)
{
  // 8 线程 × 2000 次 = 16000 个 promise/future 共享状态
  {
    cxx14::atomic<int> __sum(0);
    cxx14::thread __t[8];
    for (int i = 0; i < 8; ++i)
      {
	cxx14::thread __tmp(&stress_producer, &__sum);
	__t[i] = cxx14::move(__tmp);
      }
    for (int i = 0; i < 8; ++i)
      __t[i].join();
    EXPECT_TRUE(__sum.load() == 16000);
  }

  // 多消费者共享一个 shared_future
  {
    cxx14::promise<int> __p;
    cxx14::shared_future<int> __sf = __p.get_future().share();
    __p.set_value(1234);
    cxx14::atomic<int> __sum(0);
    cxx14::thread __t[8];
    for (int i = 0; i < 8; ++i)
      {
	cxx14::thread __tmp(&stress_consumer, &__sf, &__sum);
	__t[i] = cxx14::move(__tmp);
      }
    for (int i = 0; i < 8; ++i)
      __t[i].join();
    EXPECT_TRUE(__sum.load() == 16000);
  }

  // async 短循环
  {
    cxx14::atomic<int> __sum(0);
    for (int i = 0; i < 100; ++i)
      {
	cxx14::future<int> __f =
	    cxx14::async(cxx14::launch::async, &AddOne::operator(), AddOne(), 1);
	__sum.fetch_add(__f.get());
      }
    EXPECT_TRUE(__sum.load() == 200); // AddOne(1) == 2，100 次累加
  }
}

// ---------------------------------------------------------------------------
// [P3/task-24 D11] 共享状态管理收敛后的边界回归：
//   * promise 三形态共用 detail::_Promise_ops：tag 赋值/swap/移动后源不可用；
//   * packaged_task 九形态共用 detail::_Packaged_task_ops：tag 赋值/移动边界、
//     reset 的旧状态中断、operator() 的异常注入；
//   * future/shared_future 主模板合并（detail::_Future_get_result /
//     _Shared_future_get_result）：值/引用/void 三形态 get、拷贝与移动。
// 这些都是「与结果形态无关的状态管理」抽出后最容易漂移的路径。
// ---------------------------------------------------------------------------
TEST(Future, state_ops_move_and_exception_boundaries)
{
  // 1) promise::swap：交换的是共享状态，各自的 future 跟随自己的状态
  {
    cxx14::promise<int> __p1;
    cxx14::promise<int> __p2;
    cxx14::future<int> __f1 = __p1.get_future();
    cxx14::future<int> __f2 = __p2.get_future();
    __p1.swap(__p2);
    __p1.set_value(21); // 写 p2 原来的状态
    __p2.set_value(22); // 写 p1 原来的状态
    EXPECT_TRUE(__f1.get() == 22);
    EXPECT_TRUE(__f2.get() == 21);
  }

  // 2) promise tag 赋值（移动）：源对象失去状态，get_future 抛 future_error
  {
    cxx14::promise<int> __p;
    cxx14::promise<int> __p2;
    __p2 = cxx14::move(__p);
    EXPECT_THROW(__p.get_future(), cxx14::future_error);
    cxx14::future<int> __f = __p2.get_future();
    __p2.set_value(7);
    EXPECT_TRUE(__f.get() == 7);
  }

  // 3) promise<int&>：引用形态 get 指向原对象；异常注入按值语义传播
  {
    cxx14::promise<int &> __p;
    cxx14::future<int &> __f = __p.get_future();
    int __x = 3;
    __p.set_value(__x);
    EXPECT_TRUE(&__f.get() == &__x);
  }
  {
    cxx14::promise<int &> __p;
    cxx14::future<int &> __f = __p.get_future();
    __p.set_exception(cxx14::make_exception_ptr(std::runtime_error("rb")));
    EXPECT_THROW(__f.get(), std::runtime_error);
  }
  {
    cxx14::promise<void> __p;
    cxx14::future<void> __f = __p.get_future();
    __p.set_exception(cxx14::make_exception_ptr(std::logic_error("vb2")));
    EXPECT_THROW(__f.get(), std::logic_error);
  }

  // 4) packaged_task tag 赋值/移动边界：源对象 valid()==false 且调用抛错
  {
    cxx14::packaged_task<int()> __t((Sqr()));
    cxx14::future<int> __f = __t.get_future();
    cxx14::packaged_task<int()> __t2;
    __t2 = cxx14::move(__t);
    EXPECT_TRUE(!__t.valid());
    EXPECT_THROW(__t(), cxx14::future_error);
    __t2();
    EXPECT_TRUE(__f.get() == 49);
  }

  // 5) packaged_task::reset：旧状态移入临时对象，析构时中断 → broken_promise
  {
    cxx14::packaged_task<int()> __t((Sqr()));
    cxx14::future<int> __f = __t.get_future();
    __t.reset();
    bool __ok = false;
    try
      {
	__f.get();
      }
    catch (const cxx14::future_error &__e)
      {
	__ok = (__e.code() ==
		cxx14::make_error_code(cxx14::future_errc::broken_promise));
      }
    EXPECT_TRUE(__ok);
  }

  // 6) packaged_task 执行异常注入：异常进入共享状态，get 原样重抛
  {
    cxx14::packaged_task<int()> __t((Thrower()));
    cxx14::future<int> __f = __t.get_future();
    __t();
    EXPECT_THROW(__f.get(), std::runtime_error);
  }

  // 7) packaged_task 未取 future 就析构：状态无人等待，不产生 broken_promise
  {
    cxx14::packaged_task<int()> __t((Sqr()));
    EXPECT_TRUE(__t.valid());
  }

  // 8) shared_future<int&>/<void>：拷贝共享 + tag 移动，引用指向不变
  {
    cxx14::promise<int &> __p;
    int __x = 8;
    cxx14::shared_future<int &> __s = __p.get_future().share();
    __p.set_value(__x);
    cxx14::shared_future<int &> __s2(__s);
    cxx14::shared_future<int &> __s3(cxx14::move(__s));
    EXPECT_TRUE(&__s2.get() == &__x);
    EXPECT_TRUE(&__s3.get() == &__x);
  }
  {
    cxx14::promise<void> __p;
    cxx14::shared_future<void> __s = __p.get_future().share();
    cxx14::shared_future<void> __s2;
    __s2 = cxx14::move(__s);
    __p.set_value();
    __s2.get();
    EXPECT_TRUE(__s2.valid());
  }
}

// ===========================================================================
// [BUG-CONCURRENCY-001 回归] packaged_task 必须按引用调用**存储的任务**
// （GCC 6.4 _Task_state::_M_run 用 std::ref(_M_impl._M_fn)）。移植早期按值
// 拷贝 _M_fn，有状态函数对象的状态在每次调用后丢失：reset() 后第二次调用
// r2 错误地等于 1（正确为 2）。
// ===========================================================================
namespace
{

struct StateCounter
{
  typedef int result_type;
  int _M_n;
  StateCounter() : _M_n(0) { }
  int operator()() { return ++_M_n; }
  int operator()(int __add) { _M_n += __add; return _M_n; }
};

} // namespace

TEST(Future, packaged_task_invokes_stored_task)
{
  // 0 元：reset() 后第二次调用结果必须是 2（不是 1）
  {
    cxx14::packaged_task<int()> __pt((StateCounter()));
    cxx14::future<int> __f1 = __pt.get_future();
    __pt();
    EXPECT_TRUE(__f1.get() == 1);
    __pt.reset();
    cxx14::future<int> __f2 = __pt.get_future();
    __pt();
    EXPECT_TRUE(__f2.get() == 2) << "reset 后必须调用存储任务本体（状态延续）";
  }
  // 1 元：首次 5，reset 后累积为 10
  {
    cxx14::packaged_task<int(int)> __pt((StateCounter()));
    cxx14::future<int> __f1 = __pt.get_future();
    __pt(5);
    EXPECT_TRUE(__f1.get() == 5);
    __pt.reset();
    cxx14::future<int> __f2 = __pt.get_future();
    __pt(5);
    EXPECT_TRUE(__f2.get() == 10) << "reset 后累积状态必须延续（5+5）";
  }
}

// ===========================================================================
// [BUG-CONCURRENCY-003 回归] future_error::what() 文本前缀与 GCC 6.4 原文一致
// （logic_error("std::future_error: " + code.message())，无前导 "::"）。
// ===========================================================================
TEST(Future, future_error_what_matches_reference)
{
  cxx14::future<int> __f;
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __tmp = __p.get_future();
    __f = cxx14::move(__tmp);
  }
  try
    {
      (void)__f.get();
      EXPECT_TRUE(false) << "broken_promise 必须抛 future_error";
    }
  catch (const cxx14::future_error &__e)
    {
      const char *__w = __e.what();
      EXPECT_TRUE(std::strncmp(__w, "std::future_error: ", 19) == 0)
          << "what() 前 19 字节应为 \"std::future_error: \"（无前导 ::）: " << __w;
    }
}
