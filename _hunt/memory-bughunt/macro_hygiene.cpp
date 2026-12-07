// 宏卫生：重复包含 + 与宿主 <memory> 混用；平台宏（CXX14_ALIGNAS 等）是公开 API 不算泄漏。
#include <cxx14/memory/memory.hpp>
#include <memory>
#include <cxx14/memory/memory.hpp>
#ifdef CXX14_MEMORY_INTERNAL_LEAK_TEST
#error "internal macro leaked"
#endif
int main()
{
  cxx14::allocator<int> a;
  int* p = a.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<int> >::destroy(a, p);
  a.deallocate(p, 1);
  return 0;
}
