// ===========================================================================
// src/tests/integration/composite/shared_atomic_stress_test.cpp
// 布局：GoogleTest 1.8.1（C++98）；原 main 场景包成一个 TEST，worker 线程内
// 的 EXPECT_TRUE 依赖 gtest 的线程安全断言记录。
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

#include <gtest/gtest.h>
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
// 断言：GoogleTest 1.8.1 在 pthread 平台上允许从工作线程记录断言（结果记录
// 内部加锁），因此 worker 线程里的 EXPECT_TRUE 与单线程用例语义一致。
// ---------------------------------------------------------------------------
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
      EXPECT_TRUE(s.get() != 0);
      EXPECT_TRUE(s->v == 7);

      cxx14::shared_ptr<Payload> s2(s); // 普通拷贝：加引用
      cxx14::weak_ptr<Payload> wp(s2);  // weak 加引用
      cxx14::shared_ptr<Payload> locked = wp.lock();
      EXPECT_TRUE(locked.get() == s2.get());
      EXPECT_TRUE(locked->v == 7);

      cxx14::weak_ptr<Payload> w2(g_weak); // 跨线程 weak 拷贝
      EXPECT_TRUE(!w2.expired());

      if ((i & 15) == 0)
        {
          // CAS：成功/失败都合法；失败时 expected 必须被更新为当前值
          cxx14::shared_ptr<Payload> expected = s;
          cxx14::shared_ptr<Payload> desired = cxx14::make_shared<Payload>(7);
          bool ok = cxx14::atomic_compare_exchange_strong(
            &g_slot, &expected, desired);
          // 成功/失败都是合法结果；失败时 expected 已被原子函数更新为当时
          // 的当前值（这里不再回头读 g_slot，避免与其它线程的后续替换混淆）。
          EXPECT_TRUE(ok ? desired.get() != 0 : expected.get() != 0);
        }
      if ((i & 31) == 0)
        {
          cxx14::shared_ptr<Payload> old
            = cxx14::atomic_exchange(&g_slot, cxx14::make_shared<Payload>(7));
          EXPECT_TRUE(old.get() != 0);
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
      EXPECT_TRUE(s.get() == g_self.get());
      EXPECT_TRUE(s->v == 5);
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


TEST(SharedAtomicStress, main_cases)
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

    ASSERT_EQ(run_phase(slot_worker, kThreads, kIters, "slot"), 0);

    // 收尾：槽里只剩最后一个对象
    EXPECT_TRUE(g_slot.use_count() == 1);
    EXPECT_TRUE(!g_weak.expired());

    ASSERT_EQ(run_phase(esft_worker, 4, 20000, "esft"), 0);
    EXPECT_TRUE(g_self.use_count() == 1);

    g_weak.reset();
    g_slot.reset();
    g_self.reset();
  }

  EXPECT_TRUE(g_ctor == g_dtor);
  EXPECT_TRUE(g_slot.use_count() == 0);
  EXPECT_TRUE(g_weak.expired());

  // 诊断信息：构造/析构配平（真正的判定由上面的 EXPECT_TRUE 承担）。
  std::printf("shared_atomic_stress_test: ctor=%ld dtor=%ld\n",
              g_ctor,
              g_dtor);
}

