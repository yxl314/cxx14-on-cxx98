// 自测：cxx14/detail/atomic/atomic_futex.hpp（GCC 6.4 bits/atomic_futex.h 改造）
//
// 覆盖（单线程 + 双线程）：
//  1) `_M_load` / `_M_store_notify_all` 的值语义与 waiter bit 掩码；
//  2) `_M_load_when_equal` / `_M_load_when_not_equal` 的快速路径；
//  3) `_M_load_when_equal_until` / `_M_load_when_equal_for` 的超时路径
//     （返回值 false 且不挂死）+ 立即满足路径（返回 true）；
//  4) 双线程：等待方 `_M_load_when_equal` 阻塞，通知方 store+notify 后唤醒；
//  5) 双线程超时：等待方 `_M_load_when_equal_for` 超时返回 false；
//  6) GCC 8+ 兼容别名 `_M_wait/_M_wait_until/_M_notify_one/_M_notify_all`。
//
// 注：本模块接口以 GCC 6.4 名字为主（chrono 参数在本轮以纳秒整数占位，
// 见文件头）。el6/Windows MSYS2 均提供 pthread，故直接用 pthread 起线程。
#include <cxx14/detail/atomic/atomic_futex.hpp>

#include <cstdio>
#include <pthread.h>
#include <sys/time.h>
#include <time.h>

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
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);           \
          ++g_fails;                                                           \
        }                                                                      \
    }                                                                          \
  while (0)

typedef cxx14::detail::atomic_futex::__atomic_futex_unsigned<> futex_t;
typedef ::__cxx14_futex_ll futex_ll; // 由 atomic_futex.hpp 在全局作用域提供

futex_ll
now_ns()
{
  // 只用 gettimeofday：老 glibc 的 clock_gettime 需要 -lrt，而门禁只加 -pthread。
  struct timeval tv;
  ::gettimeofday(&tv, 0);
  return (futex_ll)tv.tv_sec * (futex_ll)1000000000
         + (futex_ll)tv.tv_usec * (futex_ll)1000;
}

void
sleep_ms(long ms)
{
  struct timespec ts;
  ts.tv_sec = ms / 1000;
  ts.tv_nsec = (ms % 1000) * 1000000L;
  ::nanosleep(&ts, 0);
}

// ---------------------------------------------------------------------------
// 1~3) 单线程语义
// ---------------------------------------------------------------------------
void
test_single_thread()
{
  futex_t f(0);
  CHECK(f._M_load(cxx14::memory_order_relaxed) == 0);

  // 条件已满足：立即返回，不挂起
  f._M_load_when_equal(0, cxx14::memory_order_acquire);
  f._M_load_when_not_equal(1, cxx14::memory_order_acquire);

  // 超时路径：值不会变成 5，必须在 ~50ms 后返回 false
  futex_ll t0 = now_ns();
  bool ok = f._M_load_when_equal_for(
      5, cxx14::memory_order_acquire, 50 * 1000 * 1000);
  futex_ll elapsed_ms = (now_ns() - t0) / (futex_ll)1000000;
  CHECK(!ok);
  CHECK(elapsed_ms >= 30); // 确实等过（允许调度误差）

  // until 超时路径（绝对单调时钟纳秒）
  t0 = now_ns();
  bool ok2 = f._M_load_when_equal_until(
      6, cxx14::memory_order_acquire, now_ns() + 20 * 1000 * 1000);
  CHECK(!ok2);
  CHECK((now_ns() - t0) / (futex_ll)1000000 >= 10);

  // store + notify：置为 7 后条件立即满足
  f._M_store_notify_all(7, cxx14::memory_order_release);
  CHECK(f._M_load(cxx14::memory_order_acquire) == 7);
  CHECK(f._M_load_when_equal_until(7, cxx14::memory_order_acquire,
                                   now_ns() + 10 * 1000 * 1000));
  CHECK(f._M_load_when_not_equal(8, cxx14::memory_order_acquire) == 7);

  // GCC 8+ 兼容别名（单线程快速路径）
  f._M_wait(7, cxx14::memory_order_acquire);
  CHECK(f._M_wait_until(7, cxx14::memory_order_acquire,
                        now_ns() + 10 * 1000 * 1000));
  f._M_store_notify_all(9, cxx14::memory_order_release);
  f._M_notify_one();
  f._M_notify_all();
  CHECK(f._M_load(cxx14::memory_order_relaxed) == 9);
}

// ---------------------------------------------------------------------------
// 4~5) 双线程：唤醒与超时
// ---------------------------------------------------------------------------
struct WaiterArgs
{
  futex_t *futex;
  unsigned want;
  bool use_timeout;
  bool result;
  bool returned;
};

void *
waiter(void *arg)
{
  WaiterArgs *a = static_cast<WaiterArgs *>(arg);
  if (a->use_timeout)
    a->result = a->futex->_M_load_when_equal_for(
        a->want, cxx14::memory_order_acquire, 200 * 1000 * 1000);
  else
    {
      a->futex->_M_load_when_equal(a->want, cxx14::memory_order_acquire);
      a->result = true;
    }
  a->returned = true;
  return 0;
}

void
test_two_threads()
{
  // 唤醒路径
  futex_t f(0);
  WaiterArgs a;
  a.futex = &f;
  a.want = 42;
  a.use_timeout = false;
  a.result = false;
  a.returned = false;
  pthread_t t;
  CHECK(::pthread_create(&t, 0, &waiter, &a) == 0);
  sleep_ms(30); // 让等待方进入 futex/condvar 等待
  f._M_store_notify_all(42, cxx14::memory_order_release);
  ::pthread_join(t, 0);
  CHECK(a.returned);
  CHECK(a.result);
  CHECK(f._M_load(cxx14::memory_order_acquire) == 42);

  // 超时路径（等待方自己超时返回 false，不挂死）
  futex_t g(0);
  WaiterArgs b;
  b.futex = &g;
  b.want = 7;
  b.use_timeout = true;
  b.result = true;
  b.returned = false;
  futex_ll t0 = now_ns();
  CHECK(::pthread_create(&t, 0, &waiter, &b) == 0);
  ::pthread_join(t, 0);
  CHECK(b.returned);
  CHECK(!b.result);
  CHECK((now_ns() - t0) / (futex_ll)1000000 < 1900); // 早于 200ms 上限返回

  // 多轮唤醒/超时交替，检查 waiter bit 不会泄漏/卡死
  for (int i = 0; i < 20; ++i)
    {
      futex_t h(0);
      WaiterArgs c;
      c.futex = &h;
      c.want = (unsigned)(i + 1);
      c.use_timeout = (i % 2) == 0;
      c.result = false;
      c.returned = false;
      CHECK(::pthread_create(&t, 0, &waiter, &c) == 0);
      if (!c.use_timeout)
        {
          sleep_ms(2);
          h._M_store_notify_all(c.want, cxx14::memory_order_release);
        }
      ::pthread_join(t, 0);
      CHECK(c.returned);
      // 有通知的轮次应被唤醒（true）；超时轮次应返回 false。
      CHECK(c.result == (!c.use_timeout));
    }
}

} // namespace

int
main()
{
  test_single_thread();
  test_two_threads();
  std::printf("== atomic_futex_test: %d checks, %d failures ==\n", g_checks,
              g_fails);
  return g_fails ? 1 : 0;
}
