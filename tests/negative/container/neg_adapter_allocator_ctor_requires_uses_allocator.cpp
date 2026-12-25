#include <cstddef>
#include <new>

#include <cxx14/container/container.hpp>

template <typename T>
class ForeignAlloc
{
public:
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef ForeignAlloc<U> other;
  };

  ForeignAlloc() { }
  template <typename U>
  ForeignAlloc(const ForeignAlloc<U>&) { }

  pointer allocate(size_type n, const void* = 0)
  {
    return static_cast<pointer>(::operator new(n * sizeof(T)));
  }
  void deallocate(pointer p, size_type)
  {
    ::operator delete(static_cast<void*>(p));
  }
  size_type max_size() const
  {
    return static_cast<size_type>(-1) / sizeof(T);
  }
};

int main()
{
  ForeignAlloc<int> foreign;
  cxx14::queue<int> q(foreign);
  (void)q;
  return 0;
}
