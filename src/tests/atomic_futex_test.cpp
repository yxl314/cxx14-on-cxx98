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
  bool ok = f._M_load_when_equal_for(
      5, 50 * 1000 * 1000);
  futex_ll elapsed_ms = (now_ns() - t0) / (futex_ll)1000000;
  CHECK(!ok);
  CHECK(elapsed_ms >= 30); // 确实等过（允许调度误差）

  // until 超时路径（绝对单调时钟纳秒）
  t0 = now_ns();
  bool ok2 = f._M_load_when_equal_until(
      6, now_ns() + 20 * 1000 * 1000);
  CHECK(!ok2);
  CHECK((now_ns() - t0) / (futex_ll)1000000 >= 10);

  // store + notify：置为 7 后条件立即满足
  f._M_store_notify_all(7);
  CHECK(f._M_load() == 7);
  CHECK(f._M_load_when_equal_until(7,
                                   now_ns() + 10 * 1000 * 1000));
  CHECK(f._M_load_when_not_equal(8) == 7);

  // GCC 8+ 兼容别名（单线程快速路径）
  f._M_wait(7);
  CHECK(f._M_wait_until(7,
                        now_ns() + 10 * 1000 * 1000));
  f._M_store_notify_all(9);
  f._M_notify_one();
  f._M_notify_all();
  CHECK(f._M_load() == 9);
}

// ---------------------------------------------------------------------------
// 4~5) 双线程：唤醒与超时
// ---------------------------------------------------------------------------
// 等待线程的同步全部由 pthread mutex/cond 完成（entered 握手），
// 不再用 sleep 猜“等待方已经进入等待”。
struct WaiterArgs
{
  futex_t *futex;
  unsigned want;
  bool use_timeout;
  bool result;
  bool returned;
  pthread_mutex_t mu;
  pthread_cond_t cv;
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
  ::pthread_mutex_init(&a->mu, 0);
  ::pthread_cond_init(&a->cv, 0);
}

void
waiter_wait_entered(WaiterArgs *a)
{
  ::pthread_mutex_lock(&a->mu);
  while (!a->entered)
    ::pthread_cond_wait(&a->cv, &a->mu);
  ::pthread_mutex_unlock(&a->mu);
}

void
waiter_destroy(WaiterArgs *a)
{
  ::pthread_cond_destroy(&a->cv);
  ::pthread_mutex_destroy(&a->mu);
}

void *
waiter(void *arg)
{
  WaiterArgs *a = static_cast<WaiterArgs *>(arg);
  ::pthread_mutex_lock(&a->mu);
  a->entered = 1;
  ::pthread_cond_signal(&a->cv);
  ::pthread_mutex_unlock(&a->mu);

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
  pthread_t t;
  CHECK(::pthread_create(&t, 0, &waiter, &a) == 0);
  waiter_wait_entered(&a); // 等待方已就绪（futex 置值后重查，不依赖 sleep）
  f._M_store_notify_all(42);
  ::pthread_join(t, 0);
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
  CHECK(::pthread_create(&t, 0, &waiter, &b) == 0);
  ::pthread_join(t, 0);
  waiter_destroy(&b);
  CHECK(b.returned);
  CHECK(!b.result);
  // 超时语义：wait_for 返回 false（已由 !b.result 覆盖）。
  // 下界只证明“确实等过”（时钟/调度只会让它更大，不会误报）；
  // 上界不做断言：等待时长包含线程被抢占/调度延迟，属于机器负载而非库语义，
  // 机器卡顿时 200ms 等待可以被测成数秒（honor arm64 实测）。挂死由
  // ctest 的 TIMEOUT 属性兜底（见 src/CMakeLists.txt）。
  CHECK((b.wait_end - b.wait_start) / (futex_ll)1000000 >= 100);

  // 多轮唤醒/超时交替，检查 waiter bit 不会泄漏/卡死
  for (int i = 0; i < 20; ++i)
    {
      futex_t h(0);
      WaiterArgs c;
      c.futex = &h;
      c.want = (unsigned)(i + 1);
      c.use_timeout = (i % 2) == 0;
      waiter_init(&c);
      CHECK(::pthread_create(&t, 0, &waiter, &c) == 0);
      if (!c.use_timeout)
        {
          waiter_wait_entered(&c);
          h._M_store_notify_all(c.want);
        }
      ::pthread_join(t, 0);
      waiter_destroy(&c);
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
