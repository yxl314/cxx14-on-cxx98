#include <cxx14/memory/memory.hpp>

template <typename T, int Bucket>
struct NonTypeAlloc
{
  typedef T value_type;
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
};

typedef cxx14::allocator_traits<NonTypeAlloc<int, 3> >::rebind_traits<char>
    bad_rebind;
bad_rebind bad_instance;
