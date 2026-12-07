// 复现 6：allocate_shared 未走 allocator 的
// construct/destroy，访问不到私有析构函数
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <memory>
#include <new>
template <typename T>
struct MyAlloc;
class Private
{
  Private() {}
  ~Private() {}
  friend struct MyAlloc<Private>;

public:
  int
  get() const
  {
    return 0;
  }
};
template <typename T>
struct MyAlloc : std::allocator<T>
{
  template <typename U>
  struct rebind
  {
    typedef MyAlloc<U> other;
  };
  MyAlloc() {}
  template <typename U>
  MyAlloc(const MyAlloc<U> &)
  {
  }
  void
  construct(T *p)
  {
    ::new ((void *)p) T();
  }
  void
  destroy(T *p)
  {
    p->~T();
  }
};
int
main()
{
  MyAlloc<Private> a;
  cxx14::shared_ptr<Private> p(cxx14::allocate_shared<Private>(a));
  return p->get();
}
