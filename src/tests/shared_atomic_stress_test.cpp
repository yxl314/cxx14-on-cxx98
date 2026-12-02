// ===========================================================================
// src/tests/shared_atomic_stress_test.cpp
//
// cxx14::shared_ptr / weak_ptr / shared_ptr_atomic 的并发对抗性自测：
//   * 多线程对同一个 shared_ptr 槽只用 cxx14::atomic_load/store/exchange/
//     compare_exchange 访问（shared_ptr_atomic 的自由函数 + _Sp_locker
//     自旋锁池）；
//   * 普通拷贝/赋值/reset 与原子操作混合，weak_ptr::lock 与 make_shared 竞争；
//   * enable_shared_from_this::shared_from_this 并发调用；
//   * 结束后验证：构造 == 析构（计数不漂移）、无人为泄漏、use_count 归零。
//
// 说明：本文件不依赖 TSAN，纯 ctest 可跑；TSAN 版见缺陷报告里的复现命令。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/shared_atomic_stress_test.cpp -o /tmp/t
// ===========================================================================

#include <cstdio>
#include <cstdlib>
#include <pthread.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

// 测试自身的共享计数用原子 fetch-add 保证线程安全（seq_cst）。GCC/Clang 用
// __sync_* 扩展；MSVC 没有该扩展，用 _InterlockedExchangeAdd（x86/x64 上带
// lock 前缀 = 全栅栏），语义同为 seq_cst fetch-add。
#if defined(_MSC_VER)
# include <intrin.h>
# define CXX14_STRESS_FETCH_ADD(p, v) \
    static_cast<long>(_InterlockedExchangeAdd(                         \
        reinterpret_cast<volatile long *>(p), static_cast<long>(v)))
#else
# define CXX14_STRESS_FETCH_ADD(p, v) __sync_fetch_and_add(p, v)
#endif

// ---------------------------------------------------------------------------
// 测试框架（线程安全失败计数）
// ---------------------------------------------------------------------------
static long g_checks = 0;
static long g_failures = 0;

static void
check_impl(bool __ok, const char *__what, int __line)
{
  CXX14_STRESS_FETCH_ADD(&g_checks, 1);
  if (!__ok)
    {
      CXX14_STRESS_FETCH_ADD(&g_failures, 1);
      std::printf("FAIL line %d: %s\n", __line, __what);
    }
}

#define CHECK(expr) check_impl((expr), #expr, __LINE__)

// ---------------------------------------------------------------------------
// 计数类型
// ---------------------------------------------------------------------------
static long g_ctor = 0;
static long g_dtor = 0;

struct Payload
{
  int v;
  explicit Payload(int __v) : v(__v) { CXX14_STRESS_FETCH_ADD(&g_ctor, 1); }
  ~Payload() { CXX14_STRESS_FETCH_ADD(&g_dtor, 1); }
};

struct Self : cxx14::enable_shared_from_this<Self>
{
  int v;
  Self() : v(5) { CXX14_STRESS_FETCH_ADD(&g_ctor, 1); }
  ~Self() { CXX14_STRESS_FETCH_ADD(&g_dtor, 1); }
};

// ---------------------------------------------------------------------------
// 起跑栅栏：所有线程就绪后一起开跑
// ---------------------------------------------------------------------------
static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cv = PTHREAD_COND_INITIALIZER;
static int g_ready = 0;
static int g_go = 0;
static int g_threads = 0;

static void
wait_all_ready()
{
  pthread_mutex_lock(&g_mu);
  ++g_ready;
  if (g_ready == g_threads)
    pthread_cond_broadcast(&g_cv);
  while (!g_go)
    pthread_cond_wait(&g_cv, &g_mu);
  pthread_mutex_unlock(&g_mu);
}

static void
release_all()
{
  pthread_mutex_lock(&g_mu);
  while (g_ready < g_threads)
    pthread_cond_wait(&g_cv, &g_mu);
  g_go = 1;
  pthread_cond_broadcast(&g_cv);
  pthread_mutex_unlock(&g_mu);
}

// ---------------------------------------------------------------------------
// 共享状态：g_slot 只允许通过 atomic_* 访问；g_weak 在开跑后只读拷贝。
// ---------------------------------------------------------------------------
static cxx14::shared_ptr<Payload> g_slot;
static cxx14::weak_ptr<Payload> g_weak;
static cxx14::shared_ptr<Self> g_self;

struct Worker
{
  int iters;
  int id;
};

static void *
slot_worker(void *__arg)
{
  Worker *w = static_cast<Worker *>(__arg);
  wait_all_ready();

  for (int i = 0; i < w->iters; ++i)
    {
      cxx14::shared_ptr<Payload> s = cxx14::atomic_load(&g_slot);
      CHECK(s.get() != 0);
      CHECK(s->v == 7);

      cxx14::shared_ptr<Payload> s2(s); // 普通拷贝：加引用
      cxx14::weak_ptr<Payload> wp(s2);  // weak 加引用
      cxx14::shared_ptr<Payload> locked = wp.lock();
      CHECK(locked.get() == s2.get());
      CHECK(locked->v == 7);

      cxx14::weak_ptr<Payload> w2(g_weak); // 跨线程 weak 拷贝
      CHECK(!w2.expired());

      if ((i & 15) == 0)
        {
          // CAS：成功/失败都合法；失败时 expected 必须被更新为当前值
          cxx14::shared_ptr<Payload> expected = s;
          cxx14::shared_ptr<Payload> desired = cxx14::make_shared<Payload>(7);
          bool ok = cxx14::atomic_compare_exchange_strong(
            &g_slot, &expected, desired);
          // 成功/失败都是合法结果；失败时 expected 已被原子函数更新为当时
          // 的当前值（这里不再回头读 g_slot，避免与其它线程的后续替换混淆）。
          CHECK(ok ? desired.get() != 0 : expected.get() != 0);
        }
      if ((i & 31) == 0)
        {
          cxx14::shared_ptr<Payload> old
            = cxx14::atomic_exchange(&g_slot, cxx14::make_shared<Payload>(7));
          CHECK(old.get() != 0);
        }
      if ((i & 63) == 0)
        {
          cxx14::shared_ptr<Payload> n = cxx14::make_shared<Payload>(7);
          cxx14::atomic_store(&g_slot, n);
        }
    }
  return 0;
}

static void *
esft_worker(void *__arg)
{
  Worker *w = static_cast<Worker *>(__arg);
  wait_all_ready();
  for (int i = 0; i < w->iters; ++i)
    {
      cxx14::shared_ptr<Self> s = g_self->shared_from_this();
      CHECK(s.get() == g_self.get());
      CHECK(s->v == 5);
    }
  return 0;
}

static int
run_phase(void *(*__fn)(void *), int __threads, int __iters, const char *__name)
{
  pthread_t tids[8];
  Worker workers[8];
  if (__threads < 1 || __threads > 8)
    return 1;

  g_ready = 0;
  g_go = 0;
  g_threads = __threads;
  for (int i = 0; i < __threads; ++i)
    {
      workers[i].iters = __iters;
      workers[i].id = i;
      if (pthread_create(&tids[i], 0, __fn, &workers[i]) != 0)
        {
          std::printf("pthread_create failed in %s\n", __name);
          return 1;
        }
    }
  release_all();
  for (int i = 0; i < __threads; ++i)
    pthread_join(tids[i], 0);
  return 0;
}

int
main()
{
  const int kThreads = 6;
  const int kIters = 30000;

  {
    cxx14::shared_ptr<Payload> init = cxx14::make_shared<Payload>(7);
    cxx14::shared_ptr<Self> self = cxx14::make_shared<Self>();
    g_slot = init;
    g_weak = init;
    g_self = self;
    self.reset();

    if (run_phase(slot_worker, kThreads, kIters, "slot") != 0)
      return 2;

    // 收尾：槽里只剩最后一个对象
    CHECK(g_slot.use_count() == 1);
    CHECK(!g_weak.expired());

    if (run_phase(esft_worker, 4, 20000, "esft") != 0)
      return 2;
    CHECK(g_self.use_count() == 1);

    g_weak.reset();
    g_slot.reset();
    g_self.reset();
  }

  CHECK(g_ctor == g_dtor);
  CHECK(g_slot.use_count() == 0);
  CHECK(g_weak.expired());

  std::printf("shared_atomic_stress_test: %ld checks, %ld failures, "
              "ctor=%ld dtor=%ld\n",
              g_checks,
              g_failures,
              g_ctor,
              g_dtor);
  return g_failures == 0 && g_ctor == g_dtor ? 0 : 1;
}
