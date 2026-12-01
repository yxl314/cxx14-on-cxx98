// 压力测试：单一 seq_cst 语义的可观察性（三后端 + TSAN 友好）。
//
// T1 单序政策（task-54）：原 stress_atomic_memory_order.cpp 改名而来。本库已
// 删除 memory_order 形参、*_explicit 与公开栅栏，所有原子操作固定 seq_cst；
// 故不再有 "relaxed+fence" 与 "acq_rel 计数" 等弱序用例（栅栏 API 已删，
// 弱序参数不存在），保留下列**默认 seq_cst** 可观察语义：
//  1) 发布订阅（原生原子，默认 seq_cst 提供更强保证）；
//  2) seq_cst 存储-装载序（Dekker 反例：两侧不得都读到 0）；
//  3) 多线程 fetch_add 计数器；
//  4) atomic_flag 自旋锁互斥。
//
// 泛型 atomic<T>（锁路 POD 发布订阅）属 C 类不提供（docs/cxx14模拟-04 §3），
// 故原 4) 用例随泛型主模板一并删除；可用的仅整型/指针/bool 特化。
//
// 说明：三后端（atomic/sync/lock）语义都固定 seq_cst（sync/lock 实现比标准
// 最低要求更强，文档化），故本测试在 FORCE_{ATOMIC,SYNC,LOCK}_BACKEND 下均应
// 通过；-fsanitize=thread 下会减少迭代。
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

// ---- 1) release/acquire 发布订阅（原生） ----
cxx14::atomic<int> g_data(0);
cxx14::atomic<int> g_ready(0);

void *
mo_publish(void *)
{
  for (int i = 1; i <= kMsgs; ++i)
    {
      g_data.store(i);
      g_ready.store(1);
      while (g_ready.load() != 0)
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
      while (g_ready.load() == 0)
        {
        }
      if (g_data.load() != i)
        return (void *)1;
      g_ready.store(0);
    }
  return 0;
}

// ---- 2) seq_cst 存储-装载序（Dekker 反例检测） ----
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
      g_x.store(1);
      arg->r1 = g_y.load();
      g_y.store(1);
      arg->r2 = g_x.load();
      if (arg->r1 == 0 && arg->r2 == 0)
        return (void *)1; // seq_cst 下不允许两侧都读到 0
    }
  return 0;
}

// ---- 3) 多线程 fetch_add 计数器 ----
cxx14::atomic<int> g_counter(0);

void *
counter_worker(void *)
{
  for (int i = 0; i < kMsgs; ++i)
    g_counter.fetch_add(1);
  return 0;
}

// ---- 4) atomic_flag 自旋锁互斥 ----
cxx14::atomic_flag g_af; // D 类 ATOMIC_FLAG_INIT 不提供；默认构造即 clear
long g_af_locked = 0;

void *
flag_lock_worker(void *)
{
  for (int i = 0; i < kMsgs; ++i)
    {
      while (g_af.test_and_set())
        {
        }
      ++g_af_locked;
      g_af.clear();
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
  // 3)
  {
    pthread_t t[4];
    for (int i = 0; i < 4; ++i)
      pthread_create(&t[i], 0, &counter_worker, 0);
    for (int i = 0; i < 4; ++i)
      pthread_join(t[i], 0);
    CHECK(g_counter.load() == 4 * kMsgs);
  }
  // 4)
  {
    pthread_t t[4];
    for (int i = 0; i < 4; ++i)
      pthread_create(&t[i], 0, &flag_lock_worker, 0);
    for (int i = 0; i < 4; ++i)
      pthread_join(t[i], 0);
    CHECK(g_af_locked == 4 * kMsgs);
  }
  std::printf("== stress_atomic_seq_cst: %d checks, %d failures ==\n",
              g_checks,
              g_fails);
  return g_fails ? 1 : 0;
}
