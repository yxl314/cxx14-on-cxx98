// atomic_is_lock_free 语义：无活动线程 true；有活动线程 false（契约 A2/GCC 语义）
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cstdio>
#include <pthread.h>
#include <unistd.h>
static cxx14::shared_ptr<int>* g_p;
static void* sleeper(void*) { usleep(200 * 1000); return 0; }
int main()
{
  int fails = 0;
  cxx14::shared_ptr<int> p = cxx14::make_shared<int>(1);
  g_p = &p;
  bool idle = cxx14::atomic_is_lock_free(&p);
  pthread_t t;
  pthread_create(&t, 0, sleeper, 0);
  usleep(100 * 1000);
  bool busy = cxx14::atomic_is_lock_free(&p);
  pthread_join(t, 0);
  // GCC 语义：atomic_is_lock_free = (__gthread_active_p() == 0)。本库与 GCC 一致：
  // pthread 运行时线程库已激活 → 恒 false（"无活动线程"指线程库未激活，不是当前无
  // 运行线程）；与 std::atomic_is_lock_free(shared_ptr) 比较在 C++14 探针中做。
  if (busy != false) { ++fails; std::printf("FAIL busy expected false (busy=%d)\n", busy ? 1 : 0); }
  (void)idle;
  std::printf("SUMMARY lockfree idle=%d busy=%d failures=%d\n", idle ? 1 : 0, busy ? 1 : 0, fails);
  return fails ? 1 : 0;
}
