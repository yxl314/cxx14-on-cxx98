#include <cxx14/cxx14.hpp>
int main(){
  cxx14::memory_order_relaxed; // 期望存在（C++11 atomic 弱序枚举）
  (void)cxx14::atomic_thread_fence;
  cxx14::bad_alloc e; (void)e;
  cxx14::hash<int> h; (void)h;
  return 0; }
