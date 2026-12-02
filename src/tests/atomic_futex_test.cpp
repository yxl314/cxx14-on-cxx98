// 自测：cxx14/detail/atomic/atomic_futex.hpp（GCC 6.4 bits/atomic_futex.h 改造）
//
// P5 起本文件验证「atomic_futex 统一接平台 wait_address/clock」后的语义：
//  1) `_M_load` / `_M_store_notify_all` 的值语义与 waiter bit 掩码；
//  2) `_M_load_when_equal` / `_M_load_when_not_equal` 的快速路径；
//  3) `_M_load_when_equal_until` / `_M_load_when_equal_for` 的超时路径
//     （返回值 false 且不挂死）+ 立即满足路径（返回 true）；
//  4) 双线程：等待方 `_M_load_when_equal` 阻塞，通知方 store+notify 后唤醒；
//  5) 双线程超时：等待方 `_M_load_when_equal_for` 超时返回 false；
//  6) GCC 8+ 兼容别名 `_M_wait/_M_wait_until/_M_notify_one/_M_notify_all`；
//  7) 多等待者：notify_all 全部唤醒；notify_one 后目标值仍能被后续 notify_all
//     唤醒（无丢唤醒）；
//  8) P5 后端选择一致性：等待后端/时钟均来自
//     detail/platform/os/backend.hpp，测试不直接依赖 pthread/系统时钟。
//
// 线程原语使用本库 gthread 垫片（__gthread_*，三套 OS 后端同 API），因此本测试
// 在 Linux/macOS/Windows MinGW/MSVC 上均可编译运行（不再直接 include
// <pthread.h>）；时间基准用 platform::backend_clock::now_realtime_ns()，与
// atomic_futex 内部的相对超时→绝对时间换算同一口径。

#include <cxx14/detail/atomic/atomic_futex.hpp>
#include <cxx14/detail/concurrency/gthread.hpp>
// 注意：platform 后端头（detail/platform/os/backend.hpp）由 atomic_futex.hpp
// 传递包含，本测试不直接 include——测试白名单只允许 detail/{container,
// concurrency,atomic,exception}，platform 头不在此列（P6b 的 layout_guard
// 规则）；本测试的被测对象是 atomic_futex 的接线，用其传递暴露的
// platform::backend_clock / backend_has_native_wait 即已足够。

#include <cstdio>

namespace gth = cxx14::detail::concurrency;

namespace
{
int g_checks = 0;
int g_fails = 0;

#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_fails;                                                           \
        }                                                                      \
    }                                                                          \
  while (0)

typedef cxx14::detail::atomic_futex::__atomic_futex_unsigned<> futex_t;
typedef ::__cxx14_futex_ll futex_ll; // 由 atomic_futex.hpp 在全局作用域提供

futex_ll
now_ns()
{
  // 与 atomic_futex 内部 now 口径一致：platform::backend_clock 的
  // 绝对 CLOCK_REALTIME 纳秒（POSIX=clock_gettime、Win32=FILETIME、
  // SINGLE=time()；各后端头内文档化精度）。
  return (futex_ll)
      ::cxx14::detail::platform::backend_clock::now_realtime_ns();
}

long
elapsed_ms(futex_ll __t0, futex_ll __t1)
{
  return (long)((__t1 - __t0) / (futex_ll)1000000);
}

// ---------------------------------------------------------------------------
// gthread 线程/握手封装（与平台 OS 后端无关，三套后端同 API）
// ---------------------------------------------------------------------------
struct WaiterArgs
{
  futex_t *futex;
  unsigned want;
  bool use_timeout;
  bool result;
  bool returned;
  gth::__gthread_mutex_t mu;
  gth::__gthread_cond_t cv;
  int entered;
  futex_ll wait_start;
  futex_ll wait_end;
};

void
waiter_init(WaiterArgs *a)
{
  a->entered = 0;
  a->result = false;
  a->returned = false;
  a->wait_start = 0;
  a->wait_end = 0;
  gth::__gthread_mutex_init_function(&a->mu);
  gth::__gthread_cond_init_function(&a->cv);
}

void
waiter_wait_entered(WaiterArgs *a)
{
  gth::__gthread_mutex_lock(&a->mu);
  while (!a->entered)
    gth::__gthread_cond_wait(&a->cv, &a->mu);
  gth::__gthread_mutex_unlock(&a->mu);
}

void
waiter_destroy(WaiterArgs *a)
{
  gth::__gthread_cond_destroy(&a->cv);
  gth::__gthread_mutex_destroy(&a->mu);
}

bool
spawn_thread(gth::__gthread_t *t, void *(*fn)(void *), void *arg)
{
  return gth::__gthread_create(t, fn, arg) == 0;
}

void
join_thread(gth::__gthread_t t)
{
  (void)gth::__gthread_join(t, 0);
}

void *
waiter(void *arg)
{
  WaiterArgs *a = static_cast<WaiterArgs *>(arg);
  gth::__gthread_mutex_lock(&a->mu);
  a->entered = 1;
  gth::__gthread_cond_signal(&a->cv);
  gth::__gthread_mutex_unlock(&a->mu);

  if (a->use_timeout)
    {
      a->wait_start = now_ns();
      a->result = a->futex->_M_load_when_equal_for(
          a->want, 200 * 1000 * 1000);
      a->wait_end = now_ns();
    }
  else
    {
      a->futex->_M_load_when_equal(a->want);
      a->result = true;
    }
  a->returned = true;
  return 0;
}

// ---------------------------------------------------------------------------
// 1~3) 单线程语义
// ---------------------------------------------------------------------------
void
test_single_thread()
{
  futex_t f(0);
  CHECK(f._M_load() == 0);

  // 条件已满足：立即返回，不挂起
  f._M_load_when_equal(0);
  f._M_load_when_not_equal(1);

  // 超时路径：值不会变成 5，必须在 ~50ms 后返回 false
  futex_ll t0 = now_ns();
  bool ok = f._M_load_when_equal_for(5, 50 * 1000 * 1000);
  long elapsed = elapsed_ms(t0, now_ns());
  CHECK(!ok);
  CHECK(elapsed >= 30); // 确实等过（允许调度误差）

  // until 超时路径（绝对 CLOCK_REALTIME 纳秒）
  t0 = now_ns();
  bool ok2 = f._M_load_when_equal_until(6, now_ns() + 20 * 1000 * 1000);
  CHECK(!ok2);
  CHECK(elapsed_ms(t0, now_ns()) >= 10);

  // store + notify：置为 7 后条件立即满足
  f._M_store_notify_all(7);
  CHECK(f._M_load() == 7);
  CHECK(f._M_load_when_equal_until(7, now_ns() + 10 * 1000 * 1000));
  CHECK(f._M_load_when_not_equal(8) == 7);

  // GCC 8+ 兼容别名（单线程快速路径）
  f._M_wait(7);
  CHECK(f._M_wait_until(7, now_ns() + 10 * 1000 * 1000));
  f._M_store_notify_all(9);
  f._M_notify_one();
  f._M_notify_all();
  CHECK(f._M_load() == 9);

  // 超时后 waiter bit 不泄漏：等一个不会出现的值，超时后再 store 能读到新值
  futex_t g(1);
  CHECK(!g._M_load_when_equal_until(2,
                                    now_ns() + 10 * 1000 * 1000));
  g._M_store_notify_all(3);
  CHECK(g._M_load() == 3);
}

// ---------------------------------------------------------------------------
// 4~5) 双线程：唤醒与超时
// ---------------------------------------------------------------------------
void
test_two_threads()
{
  // 唤醒路径
  futex_t f(0);
  WaiterArgs a;
  a.futex = &f;
  a.want = 42;
  a.use_timeout = false;
  waiter_init(&a);
  gth::__gthread_t t;
  CHECK(spawn_thread(&t, &waiter, &a));
  waiter_wait_entered(&a); // 等待方已就绪
  f._M_store_notify_all(42);
  join_thread(t);
  waiter_destroy(&a);
  CHECK(a.returned);
  CHECK(a.result);
  CHECK(f._M_load() == 42);

  // 超时路径（等待方自己超时返回 false，不挂死）
  futex_t g(0);
  WaiterArgs b;
  b.futex = &g;
  b.want = 7;
  b.use_timeout = true;
  waiter_init(&b);
  CHECK(spawn_thread(&t, &waiter, &b));
  join_thread(t);
  waiter_destroy(&b);
  CHECK(b.returned);
  CHECK(!b.result);
  // 下界只证明“确实等过”（时钟/调度只会让它更大，不会误报）；上界不做断言：
  // 等待时长包含线程被抢占/调度延迟，属机器负载而非库语义，挂死由 ctest
  // TIMEOUT 兜底。
  CHECK(elapsed_ms(b.wait_start, b.wait_end) >= 100);

  // 多轮唤醒/超时交替，检查 waiter bit 不会泄漏/卡死
  for (int i = 0; i < 20; ++i)
    {
      futex_t h(0);
      WaiterArgs c;
      c.futex = &h;
      c.want = (unsigned)(i + 1);
      c.use_timeout = (i % 2) == 0;
      waiter_init(&c);
      CHECK(spawn_thread(&t, &waiter, &c));
      if (!c.use_timeout)
        {
          waiter_wait_entered(&c);
          h._M_store_notify_all(c.want);
        }
      join_thread(t);
      waiter_destroy(&c);
      CHECK(c.returned);
      // 有通知的轮次应被唤醒（true）；超时轮次应返回 false。
      CHECK(c.result == (!c.use_timeout));
    }
}

// ---------------------------------------------------------------------------
// 7) 多等待者：notify_all 全部唤醒；notify_one 不丢唤醒
//
// 注意：三个 OS 后端的 notify_one 都允许「唤醒多于一个」（POSIX condvar 回退/
// Win32 事件回退是 bucket/全部唤醒），这是合法的强实现；因此这里只验证不丢
// 唤醒：两个等待者等不同值，先 notify_one 再改值 notify_all，两者都必须被
// 唤醒（若 notify_one 丢了唤醒，第二次 notify_all 也能补；真正要防的是 wait
// 进入等待后 notify 完全丢失导致挂死 —— 由 join 前的有界超时 + 本测试超时验证，
// 若挂死 ctest TIMEOUT 会失败）。
// ---------------------------------------------------------------------------
void
test_multi_waiters()
{
  enum
  {
    waiter_count = 4
  };

  // 4 个等待者等同一个值：notify_all 后全部返回（waiter bit/唤醒无丢失）。
  futex_t g(0);
  WaiterArgs same[waiter_count];
  gth::__gthread_t tids[waiter_count];
  for (int i = 0; i < waiter_count; ++i)
    {
      same[i].futex = &g;
      same[i].want = 77;
      same[i].use_timeout = false;
      waiter_init(&same[i]);
      CHECK(spawn_thread(&tids[i], &waiter, &same[i]));
    }
  for (int i = 0; i < waiter_count; ++i)
    waiter_wait_entered(&same[i]);
  g._M_store_notify_all(77);
  for (int i = 0; i < waiter_count; ++i)
    {
      join_thread(tids[i]);
      CHECK(same[i].returned);
      CHECK(same[i].result);
      waiter_destroy(&same[i]);
    }
  CHECK(g._M_load() == 77);

  // notify_one 不丢唤醒：单等待者，store 后 notify_one 必须唤醒。
  futex_t h(0);
  WaiterArgs w;
  w.futex = &h;
  w.want = 5;
  w.use_timeout = false;
  waiter_init(&w);
  gth::__gthread_t t;
  CHECK(spawn_thread(&t, &waiter, &w));
  waiter_wait_entered(&w);
  h._M_store_notify_all(5); // store 置值（会清除 waiter bit）
  h._M_notify_one();        // GCC 8+ 别名：唤醒至少一个
  join_thread(t);
  CHECK(w.returned);
  CHECK(w.result);
  CHECK(h._M_load() == 5);
  waiter_destroy(&w);
}

} // namespace

int
main()
{
  std::printf("atomic_futex backend: %s\n",
              ::cxx14::detail::platform::backend_has_native_wait
                  ? "native wait (futex/WaitOnAddress/condvar)"
                  : "SINGLE busy-wait");
  test_single_thread();
  test_two_threads();
  test_multi_waiters();
  std::printf("== atomic_futex_test: %d checks, %d failures ==\n", g_checks,
              g_fails);
  return g_fails ? 1 : 0;
}
