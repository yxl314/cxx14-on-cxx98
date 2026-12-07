#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cstdio>
#include <sstream>
int main()
{
  cxx14::allocator<int> a;
  int* p = a.allocate(2);
  cxx14::allocator_traits<cxx14::allocator<int> >::construct(a, p, 1);
  cxx14::allocator_traits<cxx14::allocator<int> >::destroy(a, p);
  a.deallocate(p, 2);
  void* q = 0; std::size_t sp = 16;
  char buf[64];
  q = buf; sp = sizeof(buf);
  if (cxx14::align(8, 8, q, sp) == 0) { return 1; }
  int x = 0;
  if (cxx14::addressof(x) != &x) { return 2; }
  if (cxx14::get_pointer_safety() != cxx14::pointer_safety::relaxed) { return 3; }
  cxx14::shared_ptr<int> sp2 = cxx14::make_shared<int>(5);
  std::printf("hdr ok %d\n", *sp2.get());
  return *sp2.get() == 5 ? 0 : 4;
}
