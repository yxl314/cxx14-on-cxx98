// MSVC 定向探针（memory 模块核心语义；与主 harness 同语义的紧凑版）
#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#if defined(_MSC_VER)
# define ALIGNAS(n) __declspec(align(n))
#else
# define ALIGNAS(n) __attribute__((aligned(n)))
#endif
struct ALIGNAS(64) A64 { char c; };
struct ALIGNAS(256) A256 { char c; };
static int fails = 0;
static void ck(bool ok, int line) { if (!ok) { ++fails; std::printf("FAIL %d\n", line); } }
#define CK(x) ck((x), __LINE__)
struct MinimalAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};
static int ctor_count = 0, dtor_count = 0, throw_at = 0;
struct Tracked
{
  int v;
  Tracked() { if (throw_at && ctor_count + 1 == throw_at) throw 1; ++ctor_count; v = 0; }
  Tracked(const Tracked& o) { if (throw_at && ctor_count + 1 == throw_at) throw 1; ++ctor_count; v = o.v; }
  ~Tracked() { ++dtor_count; }
};
int main()
{
  // allocator over-aligned
  {
    cxx14::allocator<A64> a;
    A64* p = a.allocate(3);
    CK(p != 0 && (reinterpret_cast<std::size_t>(p) % 64) == 0);
    std::memset((void*)p, 0x5A, 3 * sizeof(A64));
    a.deallocate(p, 3);
    cxx14::allocator<A256> b;
    A256* q = b.allocate(1);
    CK(q != 0 && (reinterpret_cast<std::size_t>(q) % 256) == 0);
    b.deallocate(q, 1);
    bool threw = false;
    try { (void)b.allocate(b.max_size()); } catch (...) { threw = true; }
    CK(threw);
  }
  // allocator_traits
  {
    typedef cxx14::allocator_traits<cxx14::allocator<int> > Tr;
    CK((cxx14::is_same<Tr::pointer, int*>::value));
    CK(Tr::is_always_equal::value);
    MinimalAlloc ma;
    typedef cxx14::allocator_traits<MinimalAlloc> MT;
    int* p = MT::allocate(ma, 2);
    MT::construct(ma, p, 9);
    CK(*p == 9);
    MT::destroy(ma, p);
    MT::deallocate(ma, p, 2);
  }
  // align / addressof / pointer_safety
  {
    char buf[128];
    void* p = buf; std::size_t s = sizeof(buf);
    void* r = cxx14::align(16, 8, p, s);
    CK(r != 0 && (reinterpret_cast<std::size_t>(r) % 16) == 0 && s == sizeof(buf) - (static_cast<char*>(r) - buf));
    int x = 0;
    CK(cxx14::addressof(x) == &x);
    CK(cxx14::get_pointer_safety() == cxx14::pointer_safety::relaxed);
    CK(cxx14::undeclare_reachable(&x) == &x);
  }
  // uninitialized_* 异常配平
  {
    Tracked* buf = static_cast<Tracked*>(std::malloc(8 * sizeof(Tracked)));
    Tracked src[4];
    ctor_count = dtor_count = 0; throw_at = 3;
    bool threw = false;
    try { cxx14::uninitialized_copy(src, src + 4, buf); } catch (...) { threw = true; }
    CK(threw && ctor_count == 2 && dtor_count == 2);
    throw_at = 0;
    std::free(buf);
  }
  // make_shared / allocate_shared over-aligned + 异常
  {
    cxx14::shared_ptr<A64> sp = cxx14::make_shared<A64>();
    CK(sp.get() != 0 && (reinterpret_cast<std::size_t>(sp.get()) % 64) == 0);
    cxx14::shared_ptr<A256> sq = cxx14::allocate_shared<A256>(cxx14::allocator<A256>());
    CK(sq.get() != 0 && (reinterpret_cast<std::size_t>(sq.get()) % 256) == 0);
    ctor_count = dtor_count = 0; throw_at = 1;
    bool threw = false;
    try { cxx14::shared_ptr<Tracked> s = cxx14::make_shared<Tracked>(); } catch (...) { threw = true; }
    CK(threw && ctor_count == 0);
  }
  std::printf("SUMMARY win_probe failures=%d sizeof(void*)=%d\n", fails, (int)sizeof(void*));
  return fails ? 1 : 0;
}
