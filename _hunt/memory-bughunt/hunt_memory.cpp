// ===========================================================================
// _hunt/memory-bughunt/hunt_memory.cpp —— task-32 memory 模块 bug 狩猎 harness
//
// 目标：把 memory 模块（allocator/allocator_traits/pointer_traits/align/
// uses_allocator/pointer_safety/uninitialized_*/addressof）的语义与
// "独立模型 + 宿主 std（C++14 消费模式）" 做差分，并配合 ASan/UBSan、-m32、
// O3、编译器矩阵找越界/对齐/异常安全/字长问题。
//
// 说明：
//   * C++98 与 C++14 两种消费模式均可编译（std:: 参考侧只在 C++11+ 启用）；
//   * 不依赖 gtest；失败打印 "FAIL <line>: <what>"，最后 SUMMARY；
//   * 退出码 = 失败数（0 成功）。
// ===========================================================================
#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>

#if defined(_MSVC_LANG) && _MSVC_LANG >= 201103L
# define HUNT_HAS_CXX11 1
#elif defined(__cplusplus) && __cplusplus >= 201103L
# define HUNT_HAS_CXX11 1
#else
# define HUNT_HAS_CXX11 0
#endif

#if HUNT_HAS_CXX11
# include <memory>
# include <type_traits>
# include <utility>
#endif

#if defined(_MSC_VER)
# define HUNT_ALIGNAS(n) __declspec(align(n))
#else
# define HUNT_ALIGNAS(n) __attribute__((aligned(n)))
#endif

// ---------------------------------------------------------------------------
// 基础工具
// ---------------------------------------------------------------------------
static int g_fails = 0;
static void ck(bool ok, int line, const char* what)
{
  if (!ok) { ++g_fails; std::printf("FAIL %d: %s\n", line, what); }
}
#define CK(cond) ck((cond), __LINE__, #cond)

static unsigned long g_state = 0x9e3779b9UL;
static unsigned long xrand()
{
  g_state ^= (g_state << 13);
  g_state ^= (g_state >> 17);
  g_state ^= (g_state << 5);
  return g_state;
}
static unsigned long long xrand64()
{
  return (static_cast<unsigned long long>(xrand()) << 32)
         | static_cast<unsigned long long>(xrand());
}

typedef unsigned long long uptr_t; // 容纳 32/64 位指针的整数域

// ---------------------------------------------------------------------------
// 1. std::align 差分（C++98 用模型对照；C++11+ 用宿主 std::align 对照）
// ---------------------------------------------------------------------------
static void* model_align(std::size_t a, std::size_t size,
                         void*& ptr, std::size_t& space)
{
  if (a == 0 || (a & (a - 1)) != 0) { return 0; }
  const uptr_t p = reinterpret_cast<uptr_t>(ptr);
  const uptr_t aligned = (p + a - 1) & ~static_cast<uptr_t>(a - 1);
  if (aligned < p) { return 0; }
  const std::size_t diff = static_cast<std::size_t>(aligned - p);
  if (space < diff || space - diff < size) { return 0; }
  ptr = reinterpret_cast<void*>(static_cast<std::size_t>(aligned));
  space -= diff;
  return ptr;
}

static void test_align()
{
  static char buf[4096];
  // (a) 与宿主 std::align / 模型三方对照（真实缓冲区，合法指针）
  for (int it = 0; it < 20000; ++it)
  {
    const std::size_t a = static_cast<std::size_t>(1) << (xrand() % 8); // 1..128
    std::size_t off = xrand() % 1024;
    std::size_t space = xrand() % 1024;
    if (off + space > sizeof(buf)) { space = sizeof(buf) - off; }
    const std::size_t size = (space == 0) ? 0 : (xrand() % (space + 1));

    void* p1 = buf + off; std::size_t s1 = space;
    void* r1 = cxx14::align(a, size, p1, s1);
    void* p2 = buf + off; std::size_t s2 = space;
    void* r2 = model_align(a, size, p2, s2);
    CK(r1 == r2); CK(p1 == p2); CK(s1 == s2);
#if HUNT_HAS_CXX11
    void* p3 = buf + off; std::size_t s3 = space;
    void* r3 = std::align(a, size, p3, s3);
    CK(r1 == r3); CK(p1 == p3); CK(s1 == s3);
#endif
  }
  // (b) 精确边界：space - diff == size 应成功；再减 1 应失败
  for (std::size_t a = 1; a <= 128; a <<= 1)
  {
    void* base = buf + 3;
    const std::size_t align_off =
      (a - (reinterpret_cast<uptr_t>(base) & (a - 1))) & (a - 1);
    // 构造 space = diff + size 的成功用例
    {
      void* p = base; std::size_t s = align_off + 7;
      void* r = cxx14::align(a, 7, p, s);
      CK(r != 0); CK(s == 7);   // 只扣对齐开销，不扣 size
      CK((reinterpret_cast<uptr_t>(r) % a) == 0);
    }
    {
      void* p = base; std::size_t s = align_off + 6;
      void* r = cxx14::align(a, 7, p, s);
      CK(r == 0); CK(p == base); CK(s == align_off + 6);
    }
    // 已经对齐的指针：diff = 0，space 不变（成功）
    {
      void* p = reinterpret_cast<void*>(
          (reinterpret_cast<uptr_t>(base) + a - 1) & ~static_cast<uptr_t>(a - 1));
      std::size_t s = 4; void* before = p;
      void* r = cxx14::align(a, 4, p, s);
      CK(r == before); CK(p == before); CK(s == 4);
    }
    // size == 0：只要地址可对齐就成功（space 可等于 diff）
    {
      void* p = base; std::size_t s = align_off;
      void* r = cxx14::align(a, 0, p, s);
      CK(r != 0); CK(s == 0);
    }
  }
  // (c) 非 2 的幂 / 0：文档化返回 0 且不改参
  {
    void* p0 = buf + 5; std::size_t s0 = 100;
    void* p = p0; std::size_t s = s0;
    CK(cxx14::align(3, 1, p, s) == 0); CK(p == p0); CK(s == s0);
    CK(cxx14::align(0, 1, p, s) == 0); CK(p == p0); CK(s == s0);
  }
  // (d) 地址回绕防御：不崩溃、参数不变
  {
    void* p = reinterpret_cast<void*>(static_cast<std::size_t>(-8));
    std::size_t s = static_cast<std::size_t>(-1);
    void* r = cxx14::align(16, 1, p, s);
    CK(r == 0);
  }
}

// ---------------------------------------------------------------------------
// 2. allocator 分配 / 对齐 / max_size
//    （over-aligned 类型走 detail/container 的手工对齐路径，32 位重点：
//      i386 上 double 的 ABI 对齐 8 > alignof(long double)=4 → 也走该路径）
// ---------------------------------------------------------------------------
struct HUNT_ALIGNAS(2)  A2   { char c; };
struct HUNT_ALIGNAS(4)  A4   { char c; };
struct HUNT_ALIGNAS(8)  A8   { char c; };
struct HUNT_ALIGNAS(16) A16  { char c; };
struct HUNT_ALIGNAS(32) A32  { char c; };
struct HUNT_ALIGNAS(64) A64  { char c; };
struct HUNT_ALIGNAS(128) A128 { char c; };
struct HUNT_ALIGNAS(256) A256 { char c; };

template <typename T>
static void allocator_roundtrip(const char* name, std::size_t expected_align,
                                bool over_aligned_expected)
{
  cxx14::allocator<T> a;
  cxx14::allocator<T> b(a);
  (void)b;
  CK(CXX14_ALIGNOF(T) == expected_align);

  const std::size_t ns[] = { 0, 1, 2, 3, 7 };
  for (unsigned k = 0; k < sizeof(ns) / sizeof(ns[0]); ++k)
  {
    const std::size_t n = ns[k];
    T* p = a.allocate(n);
    if (p != 0)
    {
      CK((reinterpret_cast<uptr_t>(p) % expected_align) == 0);
      if (n != 0)
      {
        // 原始存储：按字节写满 n*sizeof(T)，ASan 会在越界时报告
        std::memset(static_cast<void*>(p), 0xAB, n * sizeof(T));
      }
    }
    a.deallocate(p, n);
  }
  // allocate 的独立实例（避免上面 memcpy 后残留）
  {
    T* p = a.allocate(3);
    CK(p != 0 && (reinterpret_cast<uptr_t>(p) % expected_align) == 0);
    a.construct(p, T());          // C++14 保留成员
    a.destroy(p);
    a.deallocate(p, 3);
  }
  // max_size：值为 0 不合法；over-aligned 必须保证 allocate(max_size()) 抛
  // bad_alloc（BUG-MEMORY-001 / 契约 K2），否则回绕成小缓冲区 → 堆越界。
  const std::size_t ms = a.max_size();
  CK(ms > 0);
  if (over_aligned_expected)
  {
    bool threw = false;
    try { (void)a.allocate(ms); }
    catch (const std::bad_alloc&) { threw = true; }
    catch (...) { threw = true; }
    CK(threw);
    // 上界公式：max_size() 必小于 SIZE_MAX/sizeof(T)（扣了头部）
    CK(ms < static_cast<std::size_t>(-1) / sizeof(T));
  }
  (void)name;
}

static void test_allocator()
{
  // 标量类型
  allocator_roundtrip<char>("char", 1, false);
  allocator_roundtrip<short>("short", 2, CXX14_ALIGNOF(short) > CXX14_ALIGNOF(long double));
  allocator_roundtrip<int>("int", 4, CXX14_ALIGNOF(int) > CXX14_ALIGNOF(long double));
  allocator_roundtrip<double>("double", CXX14_ALIGNOF(double),
                              CXX14_ALIGNOF(double) > CXX14_ALIGNOF(long double));
  allocator_roundtrip<long double>("long double", CXX14_ALIGNOF(long double), false);
  // 显式 over-aligned
  allocator_roundtrip<A2>("A2", 2, 2 > CXX14_ALIGNOF(long double));
  allocator_roundtrip<A4>("A4", 4, 4 > CXX14_ALIGNOF(long double));
  allocator_roundtrip<A8>("A8", 8, 8 > CXX14_ALIGNOF(long double));
  allocator_roundtrip<A16>("A16", 16, 16 > CXX14_ALIGNOF(long double));
  allocator_roundtrip<A32>("A32", 32, true);
  allocator_roundtrip<A64>("A64", 64, true);
  allocator_roundtrip<A128>("A128", 128, true);
  allocator_roundtrip<A256>("A256", 256, true);

  // 类型 / rebind / 交叉构造 / 相等性 / void 特化
  {
    cxx14::allocator<int> ai;
    cxx14::allocator<long> al(ai);
    (void)al;
    CK(ai == al);
    CK(!(ai != al));
    cxx14::allocator<int>::rebind<long>::other rl(ai);
    (void)rl;
  }
  // 32 位重点：double/long double 的 ABI 对齐与 over-aligned 路径
  {
    cxx14::allocator<double> ad;
    double* p = ad.allocate(3);
    CK((reinterpret_cast<uptr_t>(p) % CXX14_ALIGNOF(double)) == 0);
    ad.deallocate(p, 3);
  }
}

// ---------------------------------------------------------------------------
// 3. uninitialized_* / destroy 异常安全（构造抛异常时的配平）
// ---------------------------------------------------------------------------
static int g_ctor = 0;
static int g_dtor = 0;
static int g_throw_at = 0; // >0：第 g_throw_at 次构造抛出

struct Tracked
{
  int v;
  static void maybe_throw()
  {
    if (g_throw_at > 0 && g_ctor + 1 == g_throw_at) { throw 42; }
    ++g_ctor;
  }
  Tracked() { maybe_throw(); v = 0; }
  Tracked(int x) { maybe_throw(); v = x; }
  Tracked(const Tracked& o) { maybe_throw(); v = o.v; }
  ~Tracked() { ++g_dtor; }
};

static void reset_tracked(int throw_at)
{
  g_ctor = 0; g_dtor = 0; g_throw_at = throw_at;
}

static void test_uninitialized()
{
  const std::size_t cap = 8;
  Tracked* buf = static_cast<Tracked*>(std::malloc(cap * sizeof(Tracked)));
  CK(buf != 0);
  Tracked src[5];

  // uninitialized_copy：第 3 个抛 → 已构造 2 个、析构 2 个
  {
    reset_tracked(3);
    bool threw = false;
    try { cxx14::uninitialized_copy(src, src + 5, buf); }
    catch (int) { threw = true; }
    catch (...) { threw = true; }
    CK(threw); CK(g_ctor == 2); CK(g_dtor == 2);
  }
  // uninitialized_copy_n：第 2 个抛
  {
    reset_tracked(2);
    bool threw = false;
    try { cxx14::uninitialized_copy_n(src, 4, buf); }
    catch (int) { threw = true; }
    catch (...) { threw = true; }
    CK(threw); CK(g_ctor == 1); CK(g_dtor == 1);
  }
  // uninitialized_fill：第 2 个抛
  {
    reset_tracked(2);
    bool threw = false;
    try { cxx14::uninitialized_fill(buf, buf + 3, src[0]); }
    catch (int) { threw = true; }
    catch (...) { threw = true; }
    CK(threw); CK(g_ctor == 1); CK(g_dtor == 1);
  }
  // uninitialized_fill_n：第 3 个抛
  {
    reset_tracked(3);
    bool threw = false;
    try { cxx14::uninitialized_fill_n(buf, 4, src[0]); }
    catch (int) { threw = true; }
    catch (...) { threw = true; }
    CK(threw); CK(g_ctor == 2); CK(g_dtor == 2);
  }
  // uninitialized_default_n：第 2 个抛
  {
    reset_tracked(2);
    bool threw = false;
    try { cxx14::uninitialized_default_n(buf, 3); }
    catch (int) { threw = true; }
    catch (...) { threw = true; }
    CK(threw); CK(g_ctor == 1); CK(g_dtor == 1);
  }
  // 无异常路径：返回值 = first + n，构造/析构配平
  {
    reset_tracked(0);
    Tracked* e = cxx14::uninitialized_copy(src, src + 4, buf);
    CK(e == buf + 4); CK(g_ctor == 4); CK(g_dtor == 0);
    cxx14::destroy(buf, e);
    CK(g_dtor == 4);
  }
  {
    reset_tracked(0);
    CK(cxx14::uninitialized_copy(src, src, buf) == buf);
    cxx14::uninitialized_fill(buf, buf, src[0]);
    // 空区间不构造不析构
    CK(g_ctor == 0); CK(g_dtor == 0);
  }
  {
    reset_tracked(0);
    Tracked* e = cxx14::uninitialized_fill_n(buf, 0, src[0]);
    CK(e == buf); CK(g_ctor == 0);
    Tracked* e2 = cxx14::destroy_n(buf, 0);
    CK(e2 == buf);
  }
  // destroy/destroy_n 精确计数
  {
    reset_tracked(0);
    Tracked* e = cxx14::uninitialized_copy(src, src + 3, buf);
    CK(e == buf + 3);
    CK(g_dtor == 0);
    Tracked* e2 = cxx14::destroy_n(buf, 3);
    CK(e2 == buf + 3); CK(g_dtor == 3);
  }

  std::free(buf);
}

// ---------------------------------------------------------------------------
// 4. 自定义 allocator：traits 类型 / 回退 / 钩子 / hint 转发 / max_size 回退
// ---------------------------------------------------------------------------
struct MinimalAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};

struct NonEmptyAlloc
{
  typedef int value_type;
  int state;
  NonEmptyAlloc() : state(7) { }
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};

static int g_hook_construct = 0;
static int g_hook_destroy = 0;

struct HookAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
  void construct(int* p, const int& v) { ++g_hook_construct; ::new(static_cast<void*>(p)) int(v); }
  void destroy(int* p) { ++g_hook_destroy; typedef int _IntT; p->~_IntT(); }
};

static int g_hint_calls = 0;
static int g_nohint_calls = 0;

struct HintAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n)
  { ++g_nohint_calls; return static_cast<int*>(::operator new(n * sizeof(int))); }
  int* allocate(std::size_t n, const void*)
  { ++g_hint_calls; return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};

struct NoHintAlloc
{
  typedef int value_type;
  int* allocate(std::size_t n) { ++g_nohint_calls; return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};

static int g_select_calls = 0;

struct SelectAlloc
{
  typedef int value_type;
  int state;
  SelectAlloc() : state(1) { }
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
  SelectAlloc select_on_container_copy_construction() const
  { ++g_select_calls; SelectAlloc a; a.state = state + 1; return a; }
};

template <typename Tr, typename A>
static void traits_checks()
{
  // 公共类型
  CK(sizeof(typename Tr::value_type) == sizeof(int));
  // MinimalAlloc：pointer/size_type 等回退
  CK(sizeof(typename Tr::pointer) == sizeof(int*));
  CK(sizeof(typename Tr::const_pointer) == sizeof(const int*));
  CK(sizeof(typename Tr::void_pointer) == sizeof(void*));
  CK(sizeof(typename Tr::const_void_pointer) == sizeof(const void*));
  (void)0;
}

static void test_allocator_traits()
{
  // (a) 默认 allocator_traits 类型与传播 traits
  {
    typedef cxx14::allocator_traits<cxx14::allocator<int> > Tr;
    CK((cxx14::is_same<Tr::pointer, int*>::value));
    CK((cxx14::is_same<Tr::const_pointer, const int*>::value));
    CK((cxx14::is_same<Tr::void_pointer, void*>::value));
    CK((cxx14::is_same<Tr::size_type, std::size_t>::value));
    CK(Tr::propagate_on_container_move_assignment::value);
    CK(Tr::is_always_equal::value);
  }
  // (b) MinimalAlloc 回退：max_size / select / construct / destroy
  {
    typedef cxx14::allocator_traits<MinimalAlloc> Tr;
    MinimalAlloc a;
    CK(Tr::max_size(a) == (std::numeric_limits<std::size_t>::max)() / sizeof(int));
    MinimalAlloc b = Tr::select_on_container_copy_construction(a);
    (void)b;
    int* p = Tr::allocate(a, 2);
    Tr::construct(a, p, 5);
    CK(*p == 5);
    Tr::construct(a, p + 1);      // 0 元回退 → 值初始化 int=0
    CK(p[1] == 0);
    Tr::destroy(a, p);
    Tr::destroy(a, p + 1);
    Tr::deallocate(a, p, 2);
  }
  // (c) 钩子优先（LWG2070）
  {
    typedef cxx14::allocator_traits<HookAlloc> Tr;
    HookAlloc a;
    int* p = Tr::allocate(a, 1);
    g_hook_construct = 0; g_hook_destroy = 0;
    Tr::construct(a, p, 9);
    CK(g_hook_construct == 1);
    CK(*p == 9);
    Tr::destroy(a, p);
    CK(g_hook_destroy == 1);
    Tr::deallocate(a, p, 1);
  }
  // (d) hint 转发（BUG-MEMORY-003）
  {
    typedef cxx14::allocator_traits<HintAlloc> Tr;
    HintAlloc a; g_hint_calls = g_nohint_calls = 0;
    int* p = Tr::allocate(a, 1, static_cast<Tr::const_void_pointer>(0));
    CK(g_hint_calls == 1 && g_nohint_calls == 0);
    Tr::deallocate(a, p, 1);

    typedef cxx14::allocator_traits<NoHintAlloc> Tr2;
    NoHintAlloc b; g_hint_calls = g_nohint_calls = 0;
    p = Tr2::allocate(b, 1, static_cast<Tr2::const_void_pointer>(0));
    CK(g_hint_calls == 0 && g_nohint_calls == 1);
    Tr2::deallocate(b, p, 1);
  }
  // (e) select_on_container_copy_construction 钩子
  {
    typedef cxx14::allocator_traits<SelectAlloc> Tr;
    SelectAlloc a; g_select_calls = 0;
    SelectAlloc b = Tr::select_on_container_copy_construction(a);
    CK(g_select_calls == 1);
    CK(b.state == 2);
  }
  // (f) rebind_traits
  {
    typedef cxx14::allocator_traits<cxx14::allocator<int> >::rebind_traits<long> Tr;
    CK((cxx14::is_same<Tr::value_type, long>::value));
    CK((cxx14::is_same<Tr::pointer, long*>::value));
  }
  // (g) 传播 traits 覆写 / is_always_equal 回退
  {
    typedef cxx14::allocator_traits<NonEmptyAlloc> Tr;
    CK(!Tr::is_always_equal::value);       // 非空 → 回退 is_empty=false
    CK(!Tr::propagate_on_container_copy_assignment::value);
    CK(!Tr::propagate_on_container_swap::value);
  }
  // (h) 32 位：size_type 回退链（difference_type=short → unsigned short）
  {
    // 由契约 oracle 覆盖；这里只测默认分配器的 max_size 一致性
    cxx14::allocator<int> a;
    CK(a.max_size() == static_cast<std::size_t>(-1) / sizeof(int));
  }
}

// ---------------------------------------------------------------------------
// 5. pointer_traits / addressof
// ---------------------------------------------------------------------------
struct OvlAddr
{
  int x;
  OvlAddr* operator&() { return 0; }
  const OvlAddr* operator&() const { return 0; }
};

struct OvlPtr
{
  int* p;
  typedef int element_type;
  OvlPtr() : p(0) { }
  OvlPtr(int* q) : p(q) { }
  static OvlPtr pointer_to(int& r) { return OvlPtr(&r); }
};

// 花式指针（供 pointer_traits / allocator_traits / allocator 回退测试）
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
  template <typename U> static FancyPtr pointer_to(U& r) { return FancyPtr(&r); }
};

static void test_pointer_traits()
{
  // 内建指针
  {
    typedef cxx14::pointer_traits<int*> PT;
    CK((cxx14::is_same<PT::pointer, int*>::value));
    CK((cxx14::is_same<PT::element_type, int>::value));
    CK((cxx14::is_same<PT::difference_type, std::ptrdiff_t>::value));
    CK((cxx14::is_same<PT::rebind<long>::other, long*>::value));
    int x = 3;
    CK(PT::pointer_to(x) == &x);
    CK((cxx14::is_same<cxx14::__ptr_rebind<int*, long>::type, long*>::value));
  }
  // 重载 operator& 的对象：addressof/pointer_to 必须绕过
  {
    OvlAddr o;
    CK(cxx14::addressof(o) != 0);
    CK(cxx14::addressof(o) == reinterpret_cast<OvlAddr*>(&o.x));
    const OvlAddr co = o;
    CK(cxx14::addressof(co) != 0);
    CK((cxx14::pointer_traits<OvlAddr*>::pointer_to(o) == cxx14::addressof(o)));
  }
  // 花式指针：成员/回退/rebind/pointer_to
  {
    typedef cxx14::pointer_traits<FancyPtr<int> > PT;
    CK((cxx14::is_same<PT::pointer, FancyPtr<int> >::value));
    CK((cxx14::is_same<PT::element_type, int>::value));
    CK((cxx14::is_same<PT::difference_type, short>::value));
    CK((cxx14::is_same<PT::rebind<long>::other, FancyPtr<long> >::value));
    int x = 5;
    FancyPtr<int> fp = PT::pointer_to(x);
    CK(fp.p == &x);
    CK((cxx14::is_same<cxx14::__ptr_rebind<FancyPtr<int>, long>::type,
                       FancyPtr<long> >::value));
  }
  // 无 difference_type 的指针类 → 回退 ptrdiff_t
  {
    typedef cxx14::pointer_traits<OvlPtr> PT;
    CK((cxx14::is_same<PT::difference_type, std::ptrdiff_t>::value));
    int x = 1;
    CK(PT::pointer_to(x).p == &x);
  }
}

// ---------------------------------------------------------------------------
// 6. uses_allocator / allocator_arg / pointer_safety / allocator<void>
// ---------------------------------------------------------------------------
template <typename A> struct WithAllocT { typedef A allocator_type; };
template <typename A> struct WithoutAllocT { };

static void test_uses_allocator()
{
  CK((cxx14::uses_allocator<WithAllocT<cxx14::allocator<int> >,
                            cxx14::allocator<int> >::value));
  CK((cxx14::uses_allocator<WithAllocT<cxx14::allocator<int> >,
                            cxx14::allocator<long> >::value));
  CK((!cxx14::uses_allocator<WithAllocT<cxx14::allocator<int> >,
                             cxx14::new_allocator<int> >::value));
  CK((!cxx14::uses_allocator<WithoutAllocT<int>, cxx14::allocator<int> >::value));
#if HUNT_HAS_CXX11
  CK((cxx14::uses_allocator<WithAllocT<cxx14::allocator<int> >,
                            cxx14::allocator<int> >::value
       == std::uses_allocator<WithAllocT<std::allocator<int> >,
                              std::allocator<int> >::value));
#endif
  // allocator_arg_t：explicit 默认构造，可作标签
  {
    cxx14::allocator_arg_t tag;
    (void)tag;
    CK(sizeof(cxx14::allocator_arg) == 1);
  }
}

static void test_pointer_safety()
{
  CK(cxx14::get_pointer_safety() == cxx14::pointer_safety::relaxed);
  cxx14::pointer_safety ps = cxx14::get_pointer_safety();
  CK(ps == cxx14::pointer_safety::relaxed);
  CK(static_cast<int>(cxx14::pointer_safety::relaxed) == 0);
  CK(static_cast<int>(cxx14::pointer_safety::preferred) == 1);
  CK(static_cast<int>(cxx14::pointer_safety::strict) == 2);
  int obj = 0;
  CK(cxx14::undeclare_reachable(&obj) == &obj);
  cxx14::declare_reachable(&obj);
  cxx14::declare_no_pointers(reinterpret_cast<char*>(&obj), sizeof(obj));
  cxx14::undeclare_no_pointers(reinterpret_cast<char*>(&obj), sizeof(obj));
#if HUNT_HAS_CXX11 && defined(__GLIBCXX__)
  // libc++ 未提供 std::pointer_safety（C++23 弃用/实现可选），仅 libstdc++ 对照
  CK(static_cast<int>(cxx14::pointer_safety::relaxed)
     == static_cast<int>(std::pointer_safety::relaxed));
#endif
}

static void test_allocator_void()
{
  typedef cxx14::allocator<void> AV;
  CK((cxx14::is_same<AV::value_type, void>::value));
  CK((cxx14::is_same<AV::pointer, void*>::value));
  CK((cxx14::is_same<AV::const_pointer, const void*>::value));
  CK((cxx14::is_same<AV::rebind<int>::other, cxx14::allocator<int> >::value));
}

// ---------------------------------------------------------------------------
// 7. make_shared / allocate_shared：over-aligned 对齐与构造异常安全
// ---------------------------------------------------------------------------
static int g_shared_ctor_count = 0;
static int g_shared_dtor_count = 0;
static int g_shared_throw_at = 0;

struct SharedTracked
{
  static void maybe_throw()
  {
    if (g_shared_throw_at > 0 && g_shared_ctor_count + 1 == g_shared_throw_at)
    { throw 7; }
    ++g_shared_ctor_count;
  }
  SharedTracked() { maybe_throw(); }
  ~SharedTracked() { ++g_shared_dtor_count; }
};

static int g_count_allocs = 0;
static int g_count_deallocs = 0;

template <typename T>
struct CountingAllocT
{
  typedef T value_type;
  template <typename U> struct rebind { typedef CountingAllocT<U> other; };
  CountingAllocT() { }
  template <typename U> CountingAllocT(const CountingAllocT<U>&) { }
  T* allocate(std::size_t n)
  { ++g_count_allocs; return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t)
  { ++g_count_deallocs; ::operator delete(p); }
};
typedef CountingAllocT<SharedTracked> CountingAlloc;

static void test_make_shared()
{
  // over-aligned 对象：控制块按用户类型对齐就地放置
  {
    cxx14::shared_ptr<A64> p = cxx14::make_shared<A64>();
    CK(p.get() != 0);
    CK((reinterpret_cast<uptr_t>(p.get()) % 64) == 0);
    cxx14::shared_ptr<A256> q = cxx14::make_shared<A256>();
    CK(q.get() != 0);
    CK((reinterpret_cast<uptr_t>(q.get()) % 256) == 0);
  }
  // allocate_shared：用户分配器 + over-aligned
  {
    cxx14::shared_ptr<A64> p = cxx14::allocate_shared<A64>(
        cxx14::allocator<A64>(), A64());
    CK(p.get() != 0);
    CK((reinterpret_cast<uptr_t>(p.get()) % 64) == 0);
  }
  // 构造异常安全：分配器 alloc/dealloc 配平（无泄漏；ASan 兜底）
  {
    g_count_allocs = g_count_deallocs = 0;
    g_shared_ctor_count = 0; g_shared_dtor_count = 0;
    g_shared_throw_at = 1; // 第一次构造即抛
    bool threw = false;
    try
    {
      cxx14::shared_ptr<SharedTracked> sp =
          cxx14::allocate_shared<SharedTracked>(CountingAlloc());
      (void)sp;
    }
    catch (int) { threw = true; }
    catch (...) { threw = true; }
    CK(threw);
    CK(g_count_allocs == g_count_deallocs);
    CK(g_shared_ctor_count == 0);
  }
  // 正常路径：构造/析构配平
  {
    g_count_allocs = g_count_deallocs = 0;
    g_shared_ctor_count = 0; g_shared_dtor_count = 0;
    g_shared_throw_at = 0;
    {
      cxx14::shared_ptr<SharedTracked> sp =
          cxx14::allocate_shared<SharedTracked>(CountingAlloc());
      CK(g_shared_ctor_count == 1);
    }
    CK(g_shared_dtor_count == 1);
    CK(g_count_allocs == g_count_deallocs);
  }
  // make_shared（默认分配器）构造抛异常：ASan leak 检测 + 计数配平
  {
    g_shared_ctor_count = 0; g_shared_dtor_count = 0;
    g_shared_throw_at = 1; // 第一次构造即抛
    bool threw = false;
    try
    {
      cxx14::shared_ptr<SharedTracked> sp = cxx14::make_shared<SharedTracked>();
      (void)sp;
    }
    catch (int) { threw = true; }
    catch (...) { threw = true; }
    CK(threw);
    CK(g_shared_ctor_count == 0);
    g_shared_throw_at = 0;
  }
  // 多参数 make_shared 冒烟（0~2 元）
  {
    cxx14::shared_ptr<int> pi = cxx14::make_shared<int>(42);
    CK(pi.get() != 0 && *pi.get() == 42);
    cxx14::shared_ptr<int> pj = cxx14::make_shared<int>();
    CK(pj.get() != 0);
  }
}


// ---------------------------------------------------------------------------
// 8. new_allocator（GNU ext 公开化）与 allocator<void> traits
// ---------------------------------------------------------------------------
static void test_new_allocator()
{
  {
    cxx14::new_allocator<int> na;
    int* p = na.allocate(2);
    CK(p != 0);
    na.construct(p, 5);
    CK(p[0] == 5);
    na.destroy(p);
    na.deallocate(p, 2);
    CK(na.max_size() == static_cast<std::size_t>(-1) / sizeof(int));
  }
  {
    cxx14::new_allocator<A64> n64;
    A64* q = n64.allocate(2);
    CK(q != 0);
    CK((reinterpret_cast<uptr_t>(q) % 64) == 0);
    std::memset(static_cast<void*>(q), 0x5A, 2 * sizeof(A64));
    n64.deallocate(q, 2);
    CK(n64.max_size() < static_cast<std::size_t>(-1) / sizeof(A64));
  }
  // traits：new_allocator 无 is_always_equal 成员 → 回退 is_empty=true
  {
    typedef cxx14::allocator_traits<cxx14::new_allocator<int> > NT;
    CK(NT::is_always_equal::value);
    CK(NT::propagate_on_container_move_assignment::value);
    CK((!NT::propagate_on_container_copy_assignment::value));
    CK((!NT::propagate_on_container_swap::value));
    CK((cxx14::is_same<NT::size_type, std::size_t>::value));
  }
  // allocator<void> 的 traits
  {
    typedef cxx14::allocator_traits<cxx14::allocator<void> > VT;
    CK((cxx14::is_same<VT::value_type, void>::value));
    CK((cxx14::is_same<VT::pointer, void*>::value));
    CK((cxx14::is_same<VT::const_pointer, const void*>::value));
    CK((cxx14::is_same<VT::rebind_traits<int>::pointer, int*>::value));
  }
}

// ---------------------------------------------------------------------------
// 9. 花式指针 allocator：allocator_traits 回退类型 + 运行时分发
// ---------------------------------------------------------------------------
template <typename T>
struct FancyAlloc
{
  typedef T value_type;
  typedef FancyPtr<T> pointer;
  typedef FancyPtr<const T> const_pointer;
  typedef FancyPtr<void> void_pointer;
  typedef FancyPtr<const void> const_void_pointer;
  typedef short difference_type;
  FancyAlloc() { }
  template <typename U> FancyAlloc(const FancyAlloc<U>&) { }
  pointer allocate(std::size_t n)
  { return pointer(static_cast<T*>(::operator new(n * sizeof(T)))); }
  void deallocate(pointer p, std::size_t) { ::operator delete(p.p); }
};

static void test_fancy_allocator_traits()
{
  typedef cxx14::allocator_traits<FancyAlloc<int> > Tr;
  CK((cxx14::is_same<Tr::allocator_type, FancyAlloc<int> >::value));
  CK((cxx14::is_same<Tr::pointer, FancyPtr<int> >::value));
  CK((cxx14::is_same<Tr::const_pointer, FancyPtr<const int> >::value));
  CK((cxx14::is_same<Tr::void_pointer, FancyPtr<void> >::value));
  CK((cxx14::is_same<Tr::const_void_pointer, FancyPtr<const void> >::value));
  CK((cxx14::is_same<Tr::difference_type, short>::value));
  // size_type 缺失 → make_unsigned<difference_type> = unsigned short
  CK((cxx14::is_same<Tr::size_type, unsigned short>::value));
  CK((cxx14::is_same<Tr::rebind_traits<long>::pointer, FancyPtr<long> >::value));
  CK((cxx14::is_same<Tr::rebind_traits<long>::value_type, long>::value));

  FancyAlloc<int> a;
  FancyPtr<int> p = Tr::allocate(a, 3);
  CK(p.p != 0);
  Tr::construct(a, p.p, 11);
  CK(p.p[0] == 11);
  Tr::destroy(a, p.p);
  Tr::deallocate(a, p, 3);

  // max_size 回退：numeric_limits<size_type>::max()/sizeof(value_type)
  CK(Tr::max_size(a) ==
     static_cast<std::size_t>((std::numeric_limits<unsigned short>::max)() / sizeof(int)));
  // 空分配器 → is_always_equal=true；poc* false
  CK(Tr::is_always_equal::value);
  CK((!Tr::propagate_on_container_copy_assignment::value));
  CK((!Tr::propagate_on_container_move_assignment::value)); // 缺失回退 false
}

// ---------------------------------------------------------------------------
// 10. poc* 覆写 / Note A rebind / 0~3 元 construct 回退
// ---------------------------------------------------------------------------
struct PocAlloc
{
  typedef int value_type;
  typedef cxx14::true_type propagate_on_container_copy_assignment;
  typedef cxx14::false_type propagate_on_container_move_assignment;
  typedef cxx14::true_type propagate_on_container_swap;
  typedef cxx14::false_type is_always_equal;
  PocAlloc() { }
  int* allocate(std::size_t n) { return static_cast<int*>(::operator new(n * sizeof(int))); }
  void deallocate(int* p, std::size_t) { ::operator delete(p); }
};

template <typename T>
struct NoteAAlloc
{
  typedef T value_type;
  NoteAAlloc() { }
  template <typename U> NoteAAlloc(const NoteAAlloc<U>&) { }
  T* allocate(std::size_t n) { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
};

struct TwoArg
{
  int a; int b;
  TwoArg(int x, int y) : a(x), b(y) { }
};
struct ThreeArg
{
  int a; int b; int c;
  ThreeArg(int x, int y, int z) : a(x), b(y), c(z) { }
};

static void test_traits_misc()
{
  // poc* 覆写透传
  {
    typedef cxx14::allocator_traits<PocAlloc> Tr;
    CK(Tr::propagate_on_container_copy_assignment::value);
    CK((!Tr::propagate_on_container_move_assignment::value));
    CK(Tr::propagate_on_container_swap::value);
    CK((!Tr::is_always_equal::value));
  }
  // Note A rebind（无嵌套 rebind 的单参模板）
  {
    typedef cxx14::allocator_traits<NoteAAlloc<int> > Tr;
    CK((cxx14::is_same<Tr::rebind_traits<long>::value_type, long>::value));
    CK((cxx14::is_same<Tr::rebind_traits<long>::pointer, long*>::value));
  }
  // 0~3 元 construct 回退（无钩子分配器 → placement new 变参构造）
  {
    typedef cxx14::allocator_traits<MinimalAlloc> Tr;
    MinimalAlloc a;
    TwoArg* p2 = static_cast<TwoArg*>(::operator new(sizeof(TwoArg)));
    Tr::construct(a, p2, 3, 4);
    CK(p2->a == 3 && p2->b == 4);
    Tr::destroy(a, p2);
    ::operator delete(p2);

    ThreeArg* p3 = static_cast<ThreeArg*>(::operator new(sizeof(ThreeArg)));
    Tr::construct(a, p3, 5, 6, 7);
    CK(p3->a == 5 && p3->b == 6 && p3->c == 7);
    Tr::destroy(a, p3);
    ::operator delete(p3);
  }
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main()
{
  test_align();
  test_allocator();
  test_uninitialized();
  test_allocator_traits();
  test_pointer_traits();
  test_uses_allocator();
  test_pointer_safety();
  test_allocator_void();
  test_new_allocator();
  test_fancy_allocator_traits();
  test_traits_misc();
  test_make_shared();

  std::printf("SUMMARY memory failures=%d sizeof(void*)=%lu sizeof(ulong)=%lu "
              "alignof(long double)=%lu\n",
              g_fails,
              static_cast<unsigned long>(sizeof(void*)),
              static_cast<unsigned long>(sizeof(unsigned long)),
              static_cast<unsigned long>(CXX14_ALIGNOF(long double)));
  return g_fails == 0 ? 0 : 1;
}
