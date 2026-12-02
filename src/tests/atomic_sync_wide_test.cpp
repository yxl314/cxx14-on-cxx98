// src/tests/atomic_sync_wide_test.cpp
// __sync_* 后端的宽类型（long long）并发 load/store 撕裂检测。
//
// 背景：__sync_* 没有原子的 load/store；如果在 32 位平台上用普通 8 字节
// 读写冒充，读线程可能观察到半个旧值 + 半个新值。本用例在
// -DCXX14_FORCE_SYNC_BACKEND 下验证：
//   * 32 位（sizeof(long long) > sizeof(void*)）的宽类型必须降级到锁池；
//   * is_lock_free() 必须与 selected_backend 一致；
//   * 并发 load/store 不能出现撕裂值。
// 64 位强制 sync 时宽类型仍可走 __sync_*（硬件 8 字节访问天然原子）。

#include <cxx14/atomic/atomic.hpp>

#include <cstdio>
#include <pthread.h>

namespace
{

int g_checks = 0;
int g_failures = 0;

#define CXX14_CHECK(cond)                                                      \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_failures;                                                        \
        }                                                                      \
    }                                                                          \
  while (0)

#if defined(__GNUC__) || defined(__clang__)
__extension__ typedef long long wide_int;
#else
typedef long long wide_int;
#endif

// 两个所有 32 位半字都不同的哨兵值；任何撕裂都会落在两者之外。
const wide_int kEven = (static_cast<wide_int>(0x11111111UL) << 32)
                       | static_cast<wide_int>(0x11111111UL);
const wide_int kOdd = (static_cast<wide_int>(0x22222222UL) << 32)
                      | static_cast<wide_int>(0x22222222UL);

cxx14::atomic<wide_int> g_value;
cxx14::atomic<int> g_start(0);
cxx14::atomic<int> g_stop(0);
cxx14::atomic<int> g_reader_started(0);
cxx14::atomic<long> g_reads(0);

int g_torn = 0;

void *
writer_thread(void *)
{
  while (!g_start.load())
    {
    }
  // 等读线程真正进入循环后再开始写，避免读线程 0 次读取导致测试空转。
  while (!g_reader_started.load())
    {
    }
  while (g_reads.load() == 0)
    {
    }
  for (long i = 0; i < 2000000L; ++i)
    g_value.store((i & 1) ? kOdd : kEven);
  g_stop.store(1);
  return 0;
}

void *
reader_thread(void *)
{
  while (!g_start.load())
    {
    }
  g_reader_started.store(1);
  long reads = 0;
  int torn = 0;
  while (!g_stop.load())
    {
      wide_int value = g_value.load();
      if (value != kEven && value != kOdd)
        ++torn;
      ++reads;
      g_reads.store(reads);
    }
  g_torn = torn;
  return 0;
}

} // namespace

int
main()
{
  g_value.store(kEven);

  pthread_t reader;
  pthread_t writer;
  if (pthread_create(&reader, 0, reader_thread, 0) != 0)
    {
      std::printf("pthread_create(reader) failed\n");
      return 2;
    }
  if (pthread_create(&writer, 0, writer_thread, 0) != 0)
    {
      std::printf("pthread_create(writer) failed\n");
      return 2;
    }

  g_start.store(1);
  pthread_join(writer, 0);
  pthread_join(reader, 0);

  CXX14_CHECK(g_reads.load() > 0);
  CXX14_CHECK(g_torn == 0);

#if CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_SYNC
  // sync 后端：is_lock_free 必须如实反映 selected_backend 是否降级到锁。
  const int backend
      = static_cast<int>(cxx14::detail::selected_backend<wide_int>::value);
  const bool backend_is_lock
      = (backend == cxx14::detail::atomic_backend_lock);
  CXX14_CHECK(g_value.is_lock_free() == !backend_is_lock);
#endif

#if defined(CXX14_FORCE_SYNC_BACKEND)
  // 32 位宽类型必须降级到锁池；64 位宽类型仍可走 __sync_*。
  const bool expected_lock = sizeof(wide_int) > sizeof(void *);
  const int forced_backend
      = static_cast<int>(cxx14::detail::selected_backend<wide_int>::value);
  CXX14_CHECK((forced_backend == cxx14::detail::atomic_backend_lock)
              == expected_lock);
#endif

  std::printf("atomic_sync_wide_test: %d checks, %d failures\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
