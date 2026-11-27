// 压力测试：refcount_ops（shared_ptr 控制块依赖）的并发语义。
//
// 不变式：weak_ptr::lock 的 add_ref_lock 与“最后一个强引用释放”竞争时，
// 计数一旦到达 0 就不得再被复活；成功 add_ref_lock 期间计数必然 > 0。
// 多轮随机交错（release 线程 × N 个 lock 线程）验证，TSAN 下减少轮数。
#include <cxx14/atomic/atomic.hpp>
#include <cstdio>
#include <pthread.h>

namespace
{
#if defined(__SANITIZE_THREAD__)
const int kRounds = 400;
const int kIters = 3000;
#else
const int kRounds = 3000;
const int kIters = 20000;
#endif

typedef cxx14::detail::refcount_ops<int> ops;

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

int g_count
  = 1; // refcount_ops 直接操作裸计数（与 libstdc++ _M_use_count 同形）
cxx14::atomic<int> g_done(0);
cxx14::atomic<int> g_bad(0);

void *
releaser(void *)
{
  // 唯一的强引用释放者：计数到 0 时置 done
  if (ops::decrement_and_test(&g_count))
    g_done.store(1, cxx14::memory_order_seq_cst);
  return 0;
}

void *
locker(void *)
{
  for (int i = 0; i < kIters; ++i)
    {
      if (ops::add_ref_lock(&g_count))
        {
          // 拿到强引用：计数此刻必然 > 0；随后释放
          ops::decrement_and_test(&g_count);
        }
      else
        {
          // 计数为 0：此后不得再复活（done 置位后计数只减不加）
          if (g_done.load(cxx14::memory_order_seq_cst) != 0)
            {
              if (ops::add_ref_lock(&g_count))
                g_bad.store(1);
            }
          break;
        }
    }
  return 0;
}
} // namespace

int
main()
{
  int lockers = 3;
  for (int round = 0; round < kRounds; ++round)
    {
      g_count = 1;
      g_done.store(0);
      pthread_t r;
      pthread_t l[8];
      pthread_create(&r, 0, &releaser, 0);
      for (int i = 0; i < lockers; ++i)
        pthread_create(&l[i], 0, &locker, 0);
      for (int i = 0; i < lockers; ++i)
        pthread_join(l[i], 0);
      pthread_join(r, 0);
      // 结束后计数必须为 0（若有 locker 仍持有引用，则上一行 join 已归还）
      int final_count
        = g_count; // pthread_join 建立 happens-before，plain read 安全
      if (final_count != 0)
        {
          std::printf("FAIL round=%d final_count=%d\n", round, final_count);
          ++g_fails;
          break;
        }
      if (g_bad.load() != 0)
        {
          std::printf("FAIL round=%d resurrection\n", round);
          ++g_fails;
          break;
        }
    }
  CHECK(g_fails == 0);
  std::printf("== stress_atomic_refcount: rounds=%d checks=%d failures=%d ==\n",
              kRounds,
              g_checks,
              g_fails);
  return g_fails ? 1 : 0;
}
