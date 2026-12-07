#include <cxx14/memory/memory.hpp>
#include <cstdio>

template <typename T>
struct FancyPtr
{
  T* p;
  typedef T element_type;
  typedef short difference_type;
  template <typename U> struct rebind { typedef FancyPtr<U> other; };
  FancyPtr() : p(0) { }
  explicit FancyPtr(T* q) : p(q) { }
  template <typename U> FancyPtr(const FancyPtr<U>& o) : p(o.p) { }
};

static int g_hint_calls = 0;
static const void* g_hint_seen = 0;

template <typename T>
struct HintFancyAlloc
{
  typedef T value_type;
  typedef FancyPtr<T> pointer;
  typedef FancyPtr<const T> const_pointer;
  typedef FancyPtr<void> void_pointer;
  typedef FancyPtr<const void> const_void_pointer;
  typedef short difference_type;
  pointer allocate(std::size_t n)
  { return pointer(static_cast<T*>(::operator new(n * sizeof(T)))); }
  pointer allocate(std::size_t n, const_void_pointer h)
  { ++g_hint_calls; g_hint_seen = h.p; return pointer(static_cast<T*>(::operator new(n * sizeof(T)))); }
  void deallocate(pointer p, std::size_t) { ::operator delete(p.p); }
};

int main()
{
  int fails = 0;
  // 1) fancy const_void_pointer hint 转发（3 参 allocate 探测）
  {
    typedef cxx14::allocator_traits<HintFancyAlloc<int> > Tr;
    HintFancyAlloc<int> a;
    const int sentinel = 0;
    Tr::const_void_pointer hint(&sentinel);
    g_hint_calls = 0; g_hint_seen = 0;
    Tr::pointer p = Tr::allocate(a, 2, hint);
    if (g_hint_calls != 1 || g_hint_seen != &sentinel) { ++fails; std::printf("FAIL fancy hint forward\n"); }
    Tr::deallocate(a, p, 2);
  }
  // 2) pointer_traits<const int*>::pointer_to
  {
    int x = 3;
    const int cx = x;
    const int* p = cxx14::pointer_traits<const int*>::pointer_to(cx);
    if (p != &cx) { ++fails; std::printf("FAIL pointer_traits<const int*>\n"); }
  }
  // 3) addressof 数组（返回数组指针）
  {
    int arr[3] = { 1, 2, 3 };
    int (*pa)[3] = cxx14::addressof(arr);
    if (pa != &arr || (*pa)[1] != 2) { ++fails; std::printf("FAIL addressof array\n"); }
  }
  std::printf("SUMMARY misc2 failures=%d\n", fails);
  return fails ? 1 : 0;
}
