#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/memory/memory.hpp>
int main()
{
  cxx14::shared_ptr<int> sp = cxx14::make_shared<int>(7);
  cxx14::allocator<int> a;
  int* p = a.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<int> >::construct(a, p, *sp.get());
  cxx14::allocator_traits<cxx14::allocator<int> >::destroy(a, p);
  a.deallocate(p, 1);
  return 0;
}
