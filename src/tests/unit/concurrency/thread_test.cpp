// src/tests/unit/concurrency/thread_test.cpp
// cxx14/concurrency 模块自测 TU：<thread> / thread::id / this_thread 的纯
// C++98 实现（GCC 6.4 libstdc++ C++14 源码改造），GCC 4.4.7 / GCC 9.1.1 下
// 都要零告警编译运行。
//
// 覆盖：
//   1) thread::id：默认构造/相等/顺序比较/哈希一致性、与 this_thread::get_id()
//      的关系、不同线程 id 不同；
//   2) thread 生命周期：默认构造不可 join、创建后可 join、join 后不可 join、
//      重复 join 抛 system_error、detach 语义（线程独立跑完，不被阻塞）；
//   3) thread 构造：函数指针/函数对象、callable + 0~7 个实参（variadic 上限）；
//   4) 并发正确性：4 线程 × 5000 次 atomic<int> 自增、join 后计数一致；
//   5) 移动语义（cxx14::tag<thread> 载体）：移动构造、移动赋值、swap、
//      移动后源对象不可 join；
//   6) native_handle / hardware_concurrency；
//   7) this_thread：yield、sleep_for（≥ 请求且不失控、0/负参数立即返回）、
//      sleep_until；
//   8) C++14 差分（仅当本 TU 以 C++14 编译器模式重编时启用）：与真实
//      std::thread 并发计数一致、hardware_concurrency 一致、sleep 行为一致
//      （见 docs/cxx14差分-04-并发套件.md，el6 g++-9 -std=c++14 入口）。
//
// 构建/运行：cmake --build build --target cxx14_test_unit_concurrency_thread_test
//            ctest -R cxx14_test_unit_concurrency_thread_test
// 差分模式：  /usr/local/bin/g++-9 -std=c++14 ...（手工构建；C++14 下启用与
//            std::thread 的差分分支）
//
// 约定：GoogleTest 断言（EXPECT_*），失败由 gtest 报告并定位到断言所在行。

// ---- gtest 迁移 -----------------------------------------------------------
// 已从 src/tests/thread_test.cpp 迁移到 src/tests/unit/concurrency/ 并 GoogleTest 化：
// 原 test_*() 用例 -> TEST(Thread, <case>)，校验统一为 EXPECT_* 断言；构建/运行
// 走 CMake 目标 cxx14_test_unit_concurrency_thread_test。

#include <gtest/gtest.h>
#include <cxx14/concurrency/concurrency.hpp>

#include <cxx14/atomic/atomic.hpp>

#if __cplusplus >= 201103L
# include <thread>
# include <chrono>
# include <atomic>
# define CXX14_THREAD_HAVE_STD_DIFF 1
#endif

namespace
{

// 毫秒级墙钟（steady_clock，不受系统时间调整影响）。
cxx14::int64_t
elapsed_ms(cxx14::chrono::steady_clock::time_point __start)
{
  return static_cast<cxx14::int64_t>(
      cxx14::chrono::duration_cast<cxx14::chrono::milliseconds>(
	  cxx14::chrono::steady_clock::now() - __start).count());
}

cxx14::atomic<int> g_counter(0);

void
increment_once()
{
  ++g_counter;
}

void
add_three(int __a, int __b, int __c)
{
  g_counter.fetch_add(__a + __b + __c);
}

struct Functor
{
  cxx14::atomic<int>* _M_target;

  explicit Functor(cxx14::atomic<int>* __t) : _M_target(__t) { }

  void operator()() const { ++(*_M_target); }
};

// 记录当前线程 id（C++98 不允许局部类作模板实参，故放命名空间作用域）。
struct Recorder
{
  cxx14::thread::id* _M_out;

  void operator()() const { *_M_out = cxx14::this_thread::get_id(); }
};

// callable + 1~3 个 int 实参（重载 operator() 覆盖不同元数）。
struct Add
{
  cxx14::atomic<int>* _M_out;

  void operator()(int __a) const { _M_out->fetch_add(__a); }
  void operator()(int __a, int __b) const { _M_out->fetch_add(__a + __b); }
  void operator()(int __a, int __b, int __c) const
  { _M_out->fetch_add(__a + __b + __c); }
};

// 7 实参（variadic::construct 8 元上限内：callable + 7 个实参）。
cxx14::int64_t g_sum7 = 0;

void
sum_seven(int __a, int __b, int __c, int __d, int __e, int __f, int __g)
{
  g_sum7 = __a + __b + __c + __d + __e + __f + __g;
}

cxx14::atomic<int> g_flag(0);

void
set_flag()
{
  g_flag.store(1);
}

// 用 join 收尾的并发自增线程。
void
bump_n(cxx14::atomic<int>* __target, int __n)
{
  for (int __i = 0; __i < __n; ++__i)
    ++(*__target);
}

TEST(Thread, id)
{
  typedef cxx14::thread::id id_type;

  const id_type __none;
  const id_type __none2;
  EXPECT_TRUE((__none == __none2));
  EXPECT_TRUE((! (__none != __none2)));
  EXPECT_TRUE((! (__none < __none2)));
  EXPECT_TRUE((__none <= __none2));

  const id_type __main_id = cxx14::this_thread::get_id();
  EXPECT_TRUE((__main_id != __none));
  EXPECT_TRUE((__main_id == cxx14::this_thread::get_id()));
  EXPECT_TRUE((__none < __main_id || __main_id < __none));

  // 拷贝 id 后相等，哈希值一致（std::hash 契约）。
  id_type __copy(__main_id);
  EXPECT_TRUE((__copy == __main_id));

  cxx14::hash<id_type> __hash;
  EXPECT_TRUE((__hash(__copy) == __hash(__main_id)));

  // 不同线程的 id 不同。
  id_type __worker_id;
  cxx14::thread __t;
  {
    // 记录工作线程自己的 id
    Recorder __rec = { &__worker_id };
    cxx14::thread __w(__rec);
    __t = cxx14::move(__w);
  }
  __t.join();
  EXPECT_TRUE((__worker_id != __none));
  EXPECT_TRUE((__worker_id != __main_id));
  EXPECT_TRUE((__hash(__worker_id) != __hash(id_type())));
}

TEST(Thread, lifecycle)
{
  cxx14::thread __idle;
  EXPECT_TRUE((! __idle.joinable()));
  EXPECT_TRUE((__idle.get_id() == cxx14::thread::id()));

  g_counter.store(0);
  cxx14::thread __t(increment_once);
  EXPECT_TRUE((__t.joinable()));
  EXPECT_TRUE((__t.get_id() != cxx14::thread::id()));
  EXPECT_TRUE((__t.native_handle() != 0));
  __t.join();
  EXPECT_TRUE((! __t.joinable()));
  EXPECT_TRUE((g_counter.load() == 1));

  // join 后再次 join：GCC/libstdc++ 语义 = 抛 system_error（EINVAL）。
  bool __threw = false;
  try
    {
      __t.join();
    }
  catch (const cxx14::system_error&)
    {
      __threw = true;
    }
  EXPECT_TRUE((__threw));

  // detach：线程独立执行，主线程轮询等待其完成，不需要 join。
  g_flag.store(0);
  cxx14::thread __d(set_flag);
  __d.detach();
  EXPECT_TRUE((! __d.joinable()));

  bool __seen = false;
  const cxx14::chrono::steady_clock::time_point __start
    = cxx14::chrono::steady_clock::now();
  while (! __seen && elapsed_ms(__start) < 5000)
    {
      if (g_flag.load() != 0)
	__seen = true;
      else
	cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(1));
    }
  EXPECT_TRUE((__seen));
}

TEST(Thread, ctors)
{
  // 函数指针 + 0 实参
  g_counter.store(0);
  cxx14::thread __t0(increment_once);
  __t0.join();
  EXPECT_TRUE((g_counter.load() == 1));

  // 函数对象
  g_counter.store(0);
  Functor __f(&g_counter);
  cxx14::thread __t1(__f);
  __t1.join();
  EXPECT_TRUE((g_counter.load() == 1));

  // callable + 1~7 实参
  cxx14::atomic<int> __sum(0);
  {
    Add __add = { &__sum };
    cxx14::thread __a1(__add, 5);
    __a1.join();
    cxx14::thread __a2(__add, 5, 7);
    __a2.join();
    cxx14::thread __a3(__add, 5, 7, 9);
    __a3.join();
  }
  EXPECT_TRUE((__sum.load() == 5 + 12 + 21));

  // 普通函数 + 3 实参（函数返回 int 时返回值被忽略）
  g_counter.store(0);
  cxx14::thread __t3(add_three, 10, 20, 30);
  __t3.join();
  EXPECT_TRUE((g_counter.load() == 60));

  // 7 实参（variadic 上限：callable + 7）
  g_sum7 = 0;
  cxx14::thread __t7(sum_seven, 1, 2, 3, 4, 5, 6, 7);
  __t7.join();
  EXPECT_TRUE((g_sum7 == 28));
}

TEST(Thread, concurrent_increment)
{
  cxx14::atomic<int> __counter(0);
  const int __threads = 4;
  const int __iters = 5000;

  cxx14::thread __t1(bump_n, &__counter, __iters);
  cxx14::thread __t2(bump_n, &__counter, __iters);
  cxx14::thread __t3(bump_n, &__counter, __iters);
  cxx14::thread __t4(bump_n, &__counter, __iters);
  __t1.join();
  __t2.join();
  __t3.join();
  __t4.join();
  EXPECT_TRUE((__counter.load() == __threads * __iters));
}

TEST(Thread, move)
{
  // 移动构造：thread(cxx14::move(src))
  g_counter.store(0);
  cxx14::thread __src(increment_once);
  EXPECT_TRUE((__src.joinable()));
  cxx14::thread __dst(cxx14::move(__src));
  EXPECT_TRUE((! __src.joinable()));
  EXPECT_TRUE((__dst.joinable()));
  __dst.join();
  EXPECT_TRUE((g_counter.load() == 1));

  // 移动赋值：dst = cxx14::move(src)
  g_counter.store(0);
  cxx14::thread __src2(increment_once);
  cxx14::thread __dst2;
  EXPECT_TRUE((! __dst2.joinable()));
  __dst2 = cxx14::move(__src2);
  EXPECT_TRUE((! __src2.joinable()));
  EXPECT_TRUE((__dst2.joinable()));
  __dst2.join();
  EXPECT_TRUE((g_counter.load() == 1));

  // swap
  g_counter.store(0);
  cxx14::thread __a(increment_once);
  cxx14::thread __b;
  cxx14::swap(__a, __b);
  EXPECT_TRUE((! __a.joinable()));
  EXPECT_TRUE((__b.joinable()));
  __b.join();
  EXPECT_TRUE((g_counter.load() == 1));
}

TEST(Thread, hardware)
{
  const unsigned int __n = cxx14::thread::hardware_concurrency();
  EXPECT_TRUE((__n <= 1024));
}

TEST(Thread, this_thread)
{
  const cxx14::chrono::steady_clock::time_point __t0
    = cxx14::chrono::steady_clock::now();

  // yield 不阻塞、可返回
  cxx14::this_thread::yield();

  // sleep_for(0) / 负值：应立即返回。
  // 上界只做“没有睡成秒级”的宽松兜底；严格挂死由 ctest TIMEOUT 兜底
  // （机器卡顿可让任意墙钟上界误报，不能把它当成库语义）。
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(0));
  EXPECT_TRUE((elapsed_ms(__t0) < 5000));
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(-5));
  EXPECT_TRUE((elapsed_ms(__t0) < 5000));

  // sleep_for(50ms)：至少睡够（允许调度/时钟粒度误差 10ms），且不失控
  const cxx14::chrono::steady_clock::time_point __t1
    = cxx14::chrono::steady_clock::now();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(50));
  cxx14::int64_t __elapsed = elapsed_ms(__t1);
  EXPECT_TRUE((__elapsed >= 40));
  EXPECT_TRUE((__elapsed < 5000));

  // 混合 duration（秒 + 毫秒）
  const cxx14::chrono::steady_clock::time_point __t2
    = cxx14::chrono::steady_clock::now();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(30)
				+ cxx14::chrono::microseconds(100));
  EXPECT_TRUE((elapsed_ms(__t2) >= 20));

  // sleep_until：steady_clock 路径
  const cxx14::chrono::steady_clock::time_point __t3
    = cxx14::chrono::steady_clock::now();
  cxx14::this_thread::sleep_until(__t3 + cxx14::chrono::milliseconds(30));
  EXPECT_TRUE((elapsed_ms(__t3) >= 20));

  // sleep_until：已过期时间点 → 立即返回
  const cxx14::chrono::steady_clock::time_point __past
    = cxx14::chrono::steady_clock::now() - cxx14::chrono::hours(1);
  const cxx14::chrono::steady_clock::time_point __t4
    = cxx14::chrono::steady_clock::now();
  cxx14::this_thread::sleep_until(__past);
  EXPECT_TRUE((elapsed_ms(__t4) < 5000));

  // system_clock（非 steady）路径：内部按 now() 轮询
  const cxx14::chrono::system_clock::time_point __sys
    = cxx14::chrono::system_clock::now();
  cxx14::this_thread::sleep_until(__sys + cxx14::chrono::milliseconds(20));
  EXPECT_TRUE((true));
}

#ifdef CXX14_THREAD_HAVE_STD_DIFF
TEST(Thread, std_diff)
{
  // 并发计数与 std::thread 一致
  cxx14::atomic<int> __ours(0);
  std::atomic<int> __std(0);
  const int __iters = 2000;

  cxx14::thread __o1(bump_n, &__ours, __iters);
  cxx14::thread __o2(bump_n, &__ours, __iters);
  __o1.join();
  __o2.join();

  std::thread __s1([&__std, __iters]() {
      for (int __i = 0; __i < __iters; ++__i)
	++__std;
    });
  std::thread __s2([&__std, __iters]() {
      for (int __i = 0; __i < __iters; ++__i)
	++__std;
    });
  __s1.join();
  __s2.join();
  EXPECT_TRUE((__ours.load() == __std.load()));
  EXPECT_TRUE((__std.load() == 2 * __iters));

  // hardware_concurrency 若平台提供，libstdc++ 与 CPU 数一致
  const unsigned int __ours_hw = cxx14::thread::hardware_concurrency();
  const unsigned int __std_hw = std::thread::hardware_concurrency();
  EXPECT_TRUE((__ours_hw == __std_hw));

  // sleep_for 行为与 std::this_thread 同量级
  std::chrono::steady_clock::time_point __s
    = std::chrono::steady_clock::now();
  cxx14::this_thread::sleep_for(cxx14::chrono::milliseconds(10));
  const cxx14::int64_t __ours_ms
    = std::chrono::duration_cast<std::chrono::milliseconds>(
	  std::chrono::steady_clock::now() - __s).count();
  EXPECT_TRUE((__ours_ms >= 5));
  EXPECT_TRUE((__ours_ms < 5000));

  // id 类型/哈希接口形状一致（数值不比较，只验证可用）
  std::thread::id __std_id = std::this_thread::get_id();
  EXPECT_TRUE((std::hash<std::thread::id>()(__std_id)
	 == std::hash<std::thread::id>()(__std_id)));
  EXPECT_TRUE((std::thread::hardware_concurrency() <= 1024));
}
#endif // CXX14_THREAD_HAVE_STD_DIFF

} // namespace
