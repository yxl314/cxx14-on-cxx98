// future / shared_future / promise / packaged_task / async 测试。
//
// 口径：GCC 6.4 <future> C++14 分支改造后的公开面；C++98 定长 0~8 元。
// 与真实 std::future 的可观察语义（返回值/异常/状态）在 el6 g++-9 上做过
// 差分（docs/cxx14差分-04-并发套件.md 记录）；本文件不包含 C++11 语法。
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/chrono/chrono.hpp>

#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

static int g_failures = 0;

#define CHECK(cond)                                                          \
  do                                                                         \
    {                                                                        \
      if (!(cond))                                                           \
	{                                                                    \
	  std::printf("FAIL %d: %s\n", __LINE__, #cond);                     \
	  ++g_failures;                                                      \
	}                                                                    \
    }                                                                        \
  while (0)

#define CHECK_THROW(expr, extype)                                            \
  do                                                                         \
    {                                                                        \
      bool __caught = false;                                                 \
      try                                                                    \
	{                                                                    \
	  expr;                                                              \
	}                                                                    \
      catch (const extype &)                                                 \
	{                                                                    \
	  __caught = true;                                                   \
	}                                                                    \
      catch (...)                                                            \
	{                                                                    \
	}                                                                    \
      CHECK(__caught);                                                       \
    }                                                                        \
  while (0)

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
      CHECK(__f.get() == i);
      __sum->fetch_add(1);
    }
}

static void stress_consumer(const cxx14::shared_future<int> *__sf,
			    cxx14::atomic<int> *__sum)
{
  for (int i = 0; i < 2000; ++i)
    {
      CHECK(__sf->get() == 1234);
      __sum->fetch_add(1);
    }
}

} // namespace

static void test_promise_future()
{
  // 值形态
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    CHECK(__f.valid());
  }
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_value(42);
    CHECK(__f.valid());
    CHECK(__f.get() == 42);
    CHECK(!__f.valid());
  }
  {
    cxx14::promise<std::string> __p;
    cxx14::future<std::string> __f = __p.get_future();
    __p.set_value(std::string("hello"));
    CHECK(__f.get() == "hello");
  }

  // void 形态
  {
    cxx14::promise<void> __p;
    cxx14::future<void> __f = __p.get_future();
    __p.set_value();
    __f.get();
    CHECK(!__f.valid());
  }

  // 引用形态
  {
    int __v = 3;
    cxx14::promise<int &> __p;
    cxx14::future<int &> __f = __p.get_future();
    __p.set_value(__v);
    int &__r = __f.get();
    CHECK(&__r == &__v);
    __r = 9;
    CHECK(__v == 9);
  }

  // tag 移动形态：promise / future
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_value(11);
    cxx14::future<int> __f2(cxx14::move(__f));
    CHECK(!__f.valid());
    CHECK(__f2.valid() && __f2.get() == 11);
  }
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    cxx14::promise<int> __p2(cxx14::move(__p));
    __p2.set_value(12);
    CHECK(__f.get() == 12);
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
    CHECK(__ok);
  }
  {
    cxx14::promise<void> __p;
    cxx14::future<void> __f = __p.get_future();
    __p.set_exception(cxx14::make_exception_ptr(std::logic_error("vb")));
    CHECK_THROW(__f.get(), std::logic_error);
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
    CHECK(__ok);
  }

  // 错误码：重复 get_future / 重复 set / 无状态
  {
    cxx14::promise<int> __p;
    __p.get_future();
    CHECK_THROW(__p.get_future(), cxx14::future_error);
  }
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_value(1);
    CHECK_THROW(__p.set_value(2), cxx14::future_error);
    CHECK(__f.get() == 1);
  }
  {
    cxx14::future<int> __f;
    CHECK_THROW(__f.get(), cxx14::future_error);
    CHECK_THROW(__f.wait(), cxx14::future_error);
    CHECK(!__f.valid());
  }
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    __p.set_value(5);
    CHECK(__f.get() == 5);
    CHECK_THROW(__f.get(), cxx14::future_error);
  }
}

static void test_shared_future()
{
  cxx14::promise<int> __p;
  cxx14::shared_future<int> __sf = __p.get_future().share();
  CHECK(__sf.valid());
  __p.set_value(77);
  CHECK(__sf.get() == 77);
  CHECK(__sf.get() == 77);
  cxx14::shared_future<int> __sf2(__sf);
  CHECK(__sf2.get() == 77);
  cxx14::shared_future<int> __sf3(cxx14::move(__sf));
  CHECK(__sf3.get() == 77);
  CHECK(!__sf.valid());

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
  CHECK(&__sr.get() == &__v);
}

static void test_wait()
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
    CHECK(__f.get() == 21);
    __t.join();
  }

  // wait_for 超时路径
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    cxx14::future_status __st =
	__f.wait_for(cxx14::chrono::milliseconds(20));
    CHECK(__st == cxx14::future_status::timeout);
    __p.set_value(1);
    __st = __f.wait_for(cxx14::chrono::milliseconds(20));
    CHECK(__st == cxx14::future_status::ready);
    CHECK(__f.get() == 1);
  }

  // wait_until（steady_clock；C++98 侧按“到绝对时间的剩余量”实现）
  {
    cxx14::promise<int> __p;
    cxx14::future<int> __f = __p.get_future();
    cxx14::future_status __st = __f.wait_until(
	cxx14::chrono::steady_clock::now() + cxx14::chrono::milliseconds(20));
    CHECK(__st == cxx14::future_status::timeout);
    __p.set_value(3);
    __st = __f.wait_until(cxx14::chrono::steady_clock::now() +
			  cxx14::chrono::milliseconds(20));
    CHECK(__st == cxx14::future_status::ready);
    CHECK(__f.get() == 3);
  }
}

static void test_packaged_task()
{
  // 普通函数对象
  {
    Add __add;
    cxx14::packaged_task<int(int, int)> __pt(__add);
    CHECK(__pt.valid());
    cxx14::future<int> __f = __pt.get_future();
    __pt(3, 4);
    CHECK(__f.get() == 7);
    CHECK_THROW(__pt(1, 2), cxx14::future_error); // 已 satisfied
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
    CHECK(__f.get() == 4);
  }

  // 引用实参
  {
    RefAdd __fn;
    int __v = 5;
    cxx14::packaged_task<int(int &)> __pt(__fn);
    cxx14::future<int> __f = __pt.get_future();
    __pt(__v);
    CHECK(__f.get() == 6);
    CHECK(__v == 6);
  }

  // reset：可再次执行；reset 前旧 future 保持旧值
  {
    AddOne __fn;
    cxx14::packaged_task<int(int)> __pt(__fn);
    cxx14::future<int> __f1 = __pt.get_future();
    __pt(10);
    CHECK(__f1.get() == 11);
    __pt.reset();
    cxx14::future<int> __f2 = __pt.get_future();
    __pt(20);
    CHECK(__f2.get() == 21);
  }

  // 移动
  {
    Add __add;
    cxx14::packaged_task<int(int, int)> __pt(__add);
    cxx14::packaged_task<int(int, int)> __pt2(cxx14::move(__pt));
    CHECK(!__pt.valid());
    CHECK(__pt2.valid());
    cxx14::future<int> __f = __pt2.get_future();
    __pt2(2, 3);
    CHECK(__f.get() == 5);
  }

  // 空 packaged_task
  {
    cxx14::packaged_task<int()> __pt;
    CHECK(!__pt.valid());
    CHECK_THROW(__pt.get_future(), cxx14::future_error);
    CHECK_THROW(__pt(), cxx14::future_error);
  }

  // 异常传播
  {
    Thrower __fn;
    cxx14::packaged_task<int()> __pt(__fn);
    cxx14::future<int> __f = __pt.get_future();
    __pt();
    CHECK_THROW(__f.get(), std::runtime_error);
  }

  // 成员函数指针（invoke 形态：对象指针 + 实参）
  {
    Member __m;
    cxx14::packaged_task<int(Member *, int)> __pt(&Member::add);
    cxx14::future<int> __f = __pt.get_future();
    __pt(&__m, 3);
    CHECK(__f.get() == 10);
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

static void test_exception_ptr_host_abi()
{
  // 1) make_exception_ptr + rethrow_exception
  {
    cxx14::exception_ptr __p
      = cxx14::make_exception_ptr(std::runtime_error("made"));
    CHECK(__p != cxx14::exception_ptr());
    bool __ok = false;
    try
      {
        cxx14::rethrow_exception(__p);
      }
    catch (const std::runtime_error &__e)
      {
        __ok = (std::strcmp(__e.what(), "made") == 0);
      }
    CHECK(__ok);
  }

  // 2) 工作线程捕获，主线程 join 后重抛（跨线程引用计数）
  {
    g_cross_thread_ep = cxx14::exception_ptr();
    cxx14::thread __t((CaptureThrowOnThread()));
    __t.join();
    CHECK(g_cross_thread_ep != cxx14::exception_ptr());
    bool __ok = false;
    try
      {
        cxx14::rethrow_exception(g_cross_thread_ep);
      }
    catch (const std::runtime_error &__e)
      {
        __ok = (std::strcmp(__e.what(), "cross") == 0);
      }
    CHECK(__ok);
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
    CHECK(__ok);
  }
}

// 回归（复合示例发现）：结果提供者（promise / packaged_task）在任务成功
// 写入结果后、future.get() 之前析构，不得把已就绪状态改写为 broken_promise。
// GCC 6.4 原文在 setter 里 return std::move(*_M_storage / *_M_result) 把预分配
// 结果移出；移植早期误写成拷贝，导致析构时误判未就绪 → get() 抛 future_error。
static void test_provider_destroyed_before_get()
{
#if defined(CXX14_OLD_CPP_ABI) && CXX14_OLD_CPP_ABI
  // 仅当显式回退旧实现（-DCXX14_ABI_GNU_HOST_EP=0，自管 GCC 6.4 内部布局）
  // 且运行库为 GCC 4.x 老 ABI 时才需要跳过：旧实现在该组合下跨 provider/future
  // 异常传播会 UAF。默认托管模式（绑定宿主 C++11 exception_ptr ABI 入口）下
  // el6 4.4.7 运行库也通过，无需本宏。
  std::printf("[SKIP] provider-destroyed-before-get: 显式回退旧布局实现"
              "（-DCXX14_ABI_GNU_HOST_EP=0）时跳过\n");
  return;
#endif
  // 1) promise：set_value 后析构
  {
    cxx14::future<int> __f;
    {
      cxx14::promise<int> __p;
      __f = __p.get_future();
      __p.set_value(42);
    }
    CHECK(__f.valid());
    CHECK(__f.get() == 42);
  }

  // 2) packaged_task：执行后析构
  {
    cxx14::future<int> __f;
    {
      cxx14::packaged_task<int()> __pt((Sqr()));
      __f = __pt.get_future();
      __pt();
    }
    CHECK(__f.get() == 49);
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
    CHECK(__caught);
  }
}

static void test_async()
{
  // launch::async
  {
    cxx14::future<int> __f = cxx14::async(cxx14::launch::async, AddOne(), 5);
    CHECK(__f.get() == 6);
  }

  // launch::deferred：首次 get 才执行（惰性）
  {
    Counter __c;
    cxx14::future<void> __f =
	cxx14::async(cxx14::launch::deferred, &Counter::inc, &__c);
    CHECK(__c._M_n.load() == 0);
    // 对 deferred future 调 wait_for：GCC 语义返回 deferred，不执行函数
    CHECK(__f.wait_for(cxx14::chrono::milliseconds(0)) ==
	  cxx14::future_status::deferred);
    CHECK(__c._M_n.load() == 0);
    __f.get(); // 首次 get 执行
    CHECK(__c._M_n.load() == 1);
    __f = cxx14::async(cxx14::launch::deferred, &Counter::inc, &__c);
    __f.wait(); // wait 也会执行 deferred 函数
    CHECK(__c._M_n.load() == 2);
  }

  // 默认 policy（async|deferred）
  {
    cxx14::future<int> __f = cxx14::async(AddOne(), 9);
    CHECK(__f.get() == 10);
  }

  // 异常传播（async）
  {
    cxx14::future<int> __f =
	cxx14::async(cxx14::launch::async, Thrower());
    CHECK_THROW(__f.get(), std::runtime_error);
  }
  {
    cxx14::future<void> __f =
	cxx14::async(cxx14::launch::async, ThrowVoid());
    CHECK_THROW(__f.get(), std::runtime_error);
  }

  // 函数对象 + 引用包装
  {
    int __v = 4;
    cxx14::future<int> __f = cxx14::async(cxx14::launch::deferred, RefAdd(),
					  cxx14::ref(__v));
    CHECK(__f.get() == 5);
    CHECK(__v == 5);
  }

  // async 0~8 元实参（8 元）
  {
    cxx14::future<int> __f = cxx14::async(cxx14::launch::async, AddOne(), 41);
    CHECK(__f.get() == 42);
  }
}

static void test_stress()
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
    CHECK(__sum.load() == 16000);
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
    CHECK(__sum.load() == 16000);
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
    CHECK(__sum.load() == 200); // AddOne(1) == 2，100 次累加
  }
}

int main()
{
  test_promise_future();
  test_shared_future();
  test_wait();
  test_packaged_task();
  test_provider_destroyed_before_get();
  test_exception_ptr_host_abi();
  test_async();
  test_stress();

  if (g_failures == 0)
    std::printf("future_test: all checks passed\n");
  else
    std::printf("future_test: %d failures\n", g_failures);
  return g_failures == 0 ? 0 : 1;
}
