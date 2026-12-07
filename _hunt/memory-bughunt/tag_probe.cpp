#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
struct MinimalAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};
struct Movable
{
  int moved;
  Movable() : moved(0) { }
  Movable(cxx14::tag<Movable> t) : moved(1) { (void)t; }
};
int main()
{
  typedef cxx14::allocator_traits<MinimalAlloc> Tr;
  MinimalAlloc a;
  Movable* p = static_cast<Movable*>(::operator new(sizeof(Movable)));
  Movable src;
  Tr::construct(a, p, cxx14::move(src));   // tag 载体透传
  bool ok = (p->moved == 1);
  Tr::destroy(a, p);
  ::operator delete(p);
  return ok ? 0 : 1;
}
