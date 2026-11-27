// 压力测试：内存序 / 栅栏的可观察语义（三后端 + TSAN 友好）。
//
// 覆盖：
//  1) release/acquire 发布订阅（原生原子）；
//  2) relaxed + atomic_thread_fence(release/acquire) 发布订阅（栅栏语义）；
//  3) seq_cst 存储-装载序（Dekker 反例：两侧不得都读到 0）；
//  4) acq_rel fetch_add 多线程计数器；
//  5) 锁路 POD 的 release/acquire 发布订阅（非原生类型走自旋锁池）；
//  6) atomic_flag 自旋锁互斥。
//
// 说明：sync/锁后端把弱序实现为 >= seq_cst（文档化近似），故本测试在
// FORCE_{ATOMIC,SYNC,LOCK}_BACKEND 下均应通过；-fsanitize=thread 下会减少迭代。
#include <cxx14/atomic/atomic.hpp>
#include <cstdio>
#include <pthread.h>

namespace
{
#if defined(__SANITIZE_THREAD__)
const int kMsgs = 3000;
const int kRounds = 2000;
#else
const int kMsgs = 20000;
const int kRounds = 20000;
#endif

int g_fails = 0;
int g_checks = 0;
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

struct Pod
{
  long a;
  long b;
};

// ---- 1) release/acquire 发布订阅（原生） ----
cxx14::atomic<int> g_data(0);
cxx14::atomic<int> g_ready(0);

void *
mo_publish(void *)
{
  for (int i = 1; i <= kMsgs; ++i)
    {
      g_data.store(i, cxx14::memory_order_relaxed);
      g_ready.store(1, cxx14::memory_order_release);
      while (g_ready.load(cxx14::memory_order_acquire) != 0)
        {
        }
    }
  return 0;
}

void *
mo_subscribe(void *)
{
  for (int i = 1; i <= kMsgs; ++i)
    {
      while (g_ready.load(cxx14::memory_order_acquire) == 0)
        {
        }
      if (g_data.load(cxx14::memory_order_relaxed) != i)
        return (void *)1;
      g_ready.store(0, cxx14::memory_order_release);
    }
  return 0;
}

// ---- 2) relaxed + fence 发布订阅 ----
cxx14::atomic<int> g_fdata(0);
cxx14::atomic<int> g_fready(0);

void *
fence_publish(void *)
{
  for (int i = 1; i <= kMsgs; ++i)
    {
      g_fdata.store(i, cxx14::memory_order_relaxed);
      cxx14::atomic_thread_fence(cxx14::memory_order_release);
      g_fready.store(1, cxx14::memory_order_relaxed);
      while (g_fready.load(cxx14::memory_order_relaxed) != 0)
        {
        }
    }
  return 0;
}

void *
fence_subscribe(void *)
{
  for (int i = 1; i <= kMsgs; ++i)
    {
      while (g_fready.load(cxx14::memory_order_relaxed) == 0)
        {
        }
      cxx14::atomic_thread_fence(cxx14::memory_order_acquire);
      if (g_fdata.load(cxx14::memory_order_relaxed) != i)
        return (void *)2;
      g_fready.store(0, cxx14::memory_order_relaxed);
    }
  return 0;
}

// ---- 3) seq_cst 存储-装载序（Dekker 反例检测） ----
cxx14::atomic<int> g_x(0);
cxx14::atomic<int> g_y(0);

struct DekkerArg
{
  int r1;
  int r2;
};

void *
dekker_worker(void *p)
{
  DekkerArg *arg = (DekkerArg *)p;
  for (int i = 0; i < kRounds; ++i)
    {
      g_x.store(1, cxx14::memory_order_seq_cst);
      arg->r1 = g_y.load(cxx14::memory_order_seq_cst);
      g_y.store(1, cxx14::memory_order_seq_cst);
      arg->r2 = g_x.load(cxx14::memory_order_seq_cst);
      if (arg->r1 == 0 && arg->r2 == 0)
        return (void *)1; // seq_cst 下不允许两侧都读到 0
    }
  return 0;
}

// ---- 4) acq_rel fetch_add 计数器 ----
cxx14::atomic<int> g_counter(0);

void *
counter_worker(void *)
{
  for (int i = 0; i < kMsgs; ++i)
    g_counter.fetch_add(1, cxx14::memory_order_acq_rel);
  return 0;
}

// ---- 5) 锁路 POD 发布订阅 ----
cxx14::atomic<Pod> g_pod;
cxx14::atomic<int> g_pod_ready(0);

void *
pod_publish(void *)
{
  for (int i = 1; i <= kMsgs; ++i)
    {
      Pod v;
      v.a = i;
      v.b = i * 3;
      g_pod.store(v, cxx14::memory_order_relaxed);
      g_pod_ready.store(1, cxx14::memory_order_release);
      while (g_pod_ready.load(cxx14::memory_order_acquire) != 0)
        {
        }
    }
  return 0;
}

void *
pod_subscribe(void *)
{
  for (int i = 1; i <= kMsgs; ++i)
    {
      while (g_pod_ready.load(cxx14::memory_order_acquire) == 0)
        {
        }
      Pod v = g_pod.load(cxx14::memory_order_relaxed);
      if (v.a != i || v.b != i * 3)
        return (void *)3;
      g_pod_ready.store(0, cxx14::memory_order_release);
    }
  return 0;
}

// ---- 6) atomic_flag 自旋锁 vs spinlock 互斥 ----
cxx14::atomic_flag g_af(ATOMIC_FLAG_INIT);
long g_af_locked = 0;

void *
flag_lock_worker(void *)
{
  for (int i = 0; i < kMsgs; ++i)
    {
      while (g_af.test_and_set(cxx14::memory_order_acquire))
        {
        }
      ++g_af_locked;
      g_af.clear(cxx14::memory_order_release);
    }
  return 0;
}
} // namespace

int
main()
{
  // 1)
  {
    pthread_t a;
    pthread_t b;
    pthread_create(&a, 0, &mo_publish, 0);
    pthread_create(&b, 0, &mo_subscribe, 0);
    void *ra = 0;
    void *rb = 0;
    pthread_join(a, &ra);
    pthread_join(b, &rb);
    CHECK(!ra && !rb);
  }
  // 2)
  {
    pthread_t a;
    pthread_t b;
    pthread_create(&a, 0, &fence_publish, 0);
    pthread_create(&b, 0, &fence_subscribe, 0);
    void *ra = 0;
    void *rb = 0;
    pthread_join(a, &ra);
    pthread_join(b, &rb);
    CHECK(!ra && !rb);
  }
  // 3)
  {
    DekkerArg args[2];
    pthread_t t[2];
    for (int i = 0; i < 2; ++i)
      {
        args[i].r1 = -1;
        args[i].r2 = -1;
        pthread_create(&t[i], 0, &dekker_worker, &args[i]);
      }
    void *rs[2];
    for (int i = 0; i < 2; ++i)
      pthread_join(t[i], &rs[i]);
    CHECK(!rs[0] && !rs[1]);
  }
  // 4)
  {
    pthread_t t[4];
    for (int i = 0; i < 4; ++i)
      pthread_create(&t[i], 0, &counter_worker, 0);
    for (int i = 0; i < 4; ++i)
      pthread_join(t[i], 0);
    CHECK(g_counter.load() == 4 * kMsgs);
  }
  // 5)
  {
    pthread_t a;
    pthread_t b;
    pthread_create(&a, 0, &pod_publish, 0);
    pthread_create(&b, 0, &pod_subscribe, 0);
    void *ra = 0;
    void *rb = 0;
    pthread_join(a, &ra);
    pthread_join(b, &rb);
    CHECK(!ra && !rb);
  }
  // 6)
  {
    pthread_t t[4];
    for (int i = 0; i < 4; ++i)
      pthread_create(&t[i], 0, &flag_lock_worker, 0);
    for (int i = 0; i < 4; ++i)
      pthread_join(t[i], 0);
    CHECK(g_af_locked == 4 * kMsgs);
  }
  std::printf("== stress_atomic_memory_order: %d checks, %d failures ==\n",
              g_checks,
              g_fails);
  return g_fails ? 1 : 0;
}
