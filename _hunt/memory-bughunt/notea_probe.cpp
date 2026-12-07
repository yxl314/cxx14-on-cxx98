// Note A rebind + __alloc_rebind 公开别名 + 2/3 类型形参兜底
#include <cxx14/memory/memory.hpp>
#include <cstdio>

template <typename T, typename A1>
struct TwoParamAlloc
{
  typedef T value_type;
  TwoParamAlloc() { }
  template <typename U> TwoParamAlloc(const TwoParamAlloc<U, A1>&) { }
  T* allocate(std::size_t n) { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
};

template <typename T, typename A1, typename A2>
struct ThreeParamAlloc
{
  typedef T value_type;
  T* allocate(std::size_t n) { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
};

struct NestedRebindAlloc
{
  typedef int value_type;
  template <typename U> struct rebind { typedef NestedRebindAlloc other; };
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};

int main()
{
  int fails = 0;
  // Note A：2 类型形参 → 只替换首参
  {
    typedef cxx14::__alloc_rebind<TwoParamAlloc<int, long>, char>::type R;
    if (!cxx14::is_same<R, TwoParamAlloc<char, long> >::value) { ++fails; std::printf("FAIL NoteA two-param\n"); }
    typedef cxx14::allocator_traits<TwoParamAlloc<int, long> >::rebind_traits<char> RT;
    if (!cxx14::is_same<RT::value_type, char>::value) { ++fails; std::printf("FAIL rebind_traits two-param\n"); }
  }
  // Note A：3 类型形参
  {
    typedef cxx14::__alloc_rebind<ThreeParamAlloc<int, long, short>, char>::type R;
    if (!cxx14::is_same<R, ThreeParamAlloc<char, long, short> >::value) { ++fails; std::printf("FAIL NoteA three-param\n"); }
  }
  // 嵌套 rebind 优先（即使类模板只有 1 参）→ 用 rebind::other
  {
    typedef cxx14::__alloc_rebind<NestedRebindAlloc, long>::type R;
    if (!cxx14::is_same<R, NestedRebindAlloc>::value) { ++fails; std::printf("FAIL nested rebind preferred\n"); }
  }
  std::printf("SUMMARY notea failures=%d\n", fails);
  return fails ? 1 : 0;
}
