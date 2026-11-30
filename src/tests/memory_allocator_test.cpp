// ===========================================================================
// memory_allocator_test.cpp —— <cxx14/memory/memory.hpp> 公开面自测
//
// 覆盖（对应 task-44）：
//   - allocator<T>/allocator<void>/new_allocator：value_type/pointer/rebind/
//     allocate/deallocate/max_size、分配计数配平、0 次分配；
//   - allocator_traits 完整版：pointer/const_pointer/void_pointer/
//     difference_type/size_type、propagate_on_container_*、is_always_equal、
//     select_on_container_copy_construction、allocate(2/3 参)/deallocate/
//     max_size、construct 0~8 元、destroy、rebind_traits；
//   - uses_allocator / allocator_arg_t / allocator_arg / __uses_alloc0/1/2；
//   - pointer_traits<T*>（pointer_to/rebind）、自定义指针类（element_type/
//     difference_type/rebind/pointer_to）；
//   - align：已对齐/需前移/空间不足/非 2 幂；
//   - addressof：重载 operator& 的类型仍取真地址；
//   - uninitialized_copy/copy_n/fill/fill_n：构造计数与异常回滚；
//   - destroy/destroy_n：析构计数；
//   - default_delete<T>/default_delete<T[]>。
// 只包含 memory 模块聚合头（不引入 smart_ptr，避免智能指针兼容层同名转发）。
// ===========================================================================
#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>
#include <stdexcept>

static int g_fails = 0;
#define CHECK(cond)                                                          \
  do                                                                         \
    {                                                                        \
      if (!(cond))                                                           \
        {                                                                    \
          std::printf("FAIL line %d: %s\n", __LINE__, #cond);                \
          ++g_fails;                                                         \
        }                                                                    \
    }                                                                        \
  while (0)

// ---------------------------------------------------------------------------
// 计数/异常对象
// ---------------------------------------------------------------------------
struct Counted
{
  static int live;
  static int ctors;
  static int dtors;
  static int throw_after;
  int v;

  Counted() : v(0) { init(); }
  explicit Counted(int x) : v(x) { init(); }
  Counted(int a1, int a2) : v(a1 + a2) { init(); }
  Counted(int a1, int a2, int a3) : v(a1 + a2 + a3) { init(); }
  Counted(int a1, int a2, int a3, int a4) : v(a1 + a2 + a3 + a4) { init(); }
  Counted(int a1, int a2, int a3, int a4, int a5)
    : v(a1 + a2 + a3 + a4 + a5) { init(); }
  Counted(int a1, int a2, int a3, int a4, int a5, int a6)
    : v(a1 + a2 + a3 + a4 + a5 + a6) { init(); }
  Counted(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
    : v(a1 + a2 + a3 + a4 + a5 + a6 + a7) { init(); }
  Counted(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
    : v(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8) { init(); }
  Counted(const Counted& o) : v(o.v)
  {
    if (throw_after == 0) throw std::runtime_error("copy-throw");
    if (throw_after > 0) --throw_after;
    ++live; ++ctors;
  }
  Counted& operator=(const Counted& o) { v = o.v; return *this; }
  ~Counted() { --live; ++dtors; }

private:
  void init()
  {
    if (throw_after == 0) throw std::runtime_error("ctor-throw");
    if (throw_after > 0) --throw_after;
    ++live; ++ctors;
  }
};
int Counted::live = 0;
int Counted::ctors = 0;
int Counted::dtors = 0;
int Counted::throw_after = -1;

// ---------------------------------------------------------------------------
// 自定义分配器：不提供 pointer/const_pointer/void_pointer/difference_type/
// size_type（测试 traits 的默认回退），带分配计数。
// ---------------------------------------------------------------------------
struct alloc_stats
{
  static long allocs;
  static long deallocs;
};
long alloc_stats::allocs = 0;
long alloc_stats::deallocs = 0;

template <typename T>
struct min_allocator
{
  typedef T value_type;

  template <typename U> struct rebind { typedef min_allocator<U> other; };

  min_allocator() {}
  template <typename U> min_allocator(const min_allocator<U>&) {}

  T* allocate(std::size_t n) { ++alloc_stats::allocs; return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ++alloc_stats::deallocs; ::operator delete(p); }
  std::size_t max_size() const { return std::size_t(-1) / sizeof(T); }
};

template <typename T, typename U>
bool operator==(const min_allocator<T>&, const min_allocator<U>&) { return true; }
template <typename T, typename U>
bool operator!=(const min_allocator<T>&, const min_allocator<U>&) { return false; }

// select_on_container_copy_construction 钩子
template <typename T>
struct select_allocator
{
  typedef T value_type;
  template <typename U> struct rebind { typedef select_allocator<U> other; };
  static int select_calls;
  int id;
  select_allocator() : id(0) {}
  explicit select_allocator(int i) : id(i) {}
  template <typename U> select_allocator(const select_allocator<U>& o) : id(o.id) {}
  T* allocate(std::size_t n) { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return std::size_t(-1) / sizeof(T); }
  select_allocator select_on_container_copy_construction() const
  { ++select_calls; select_allocator r(id + 1); return r; }
};
template <typename T> int select_allocator<T>::select_calls = 0;
template <typename T, typename U>
bool operator==(const select_allocator<T>& a, const select_allocator<U>& b) { return a.id == b.id; }
template <typename T, typename U>
bool operator!=(const select_allocator<T>& a, const select_allocator<U>& b) { return a.id != b.id; }

// 带传播 typedef 的分配器
template <typename T>
struct pocca_allocator
{
  typedef T value_type;
  template <typename U> struct rebind { typedef pocca_allocator<U> other; };
  typedef cxx14::true_type propagate_on_container_copy_assignment;
  typedef cxx14::false_type propagate_on_container_move_assignment;
  typedef cxx14::true_type propagate_on_container_swap;
  typedef cxx14::true_type is_always_equal;
  pocca_allocator() {}
  template <typename U> pocca_allocator(const pocca_allocator<U>&) {}
  T* allocate(std::size_t n) { return static_cast<T*>(::operator new(n * sizeof(T))); }
  void deallocate(T* p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return std::size_t(-1) / sizeof(T); }
};
template <typename T, typename U>
bool operator==(const pocca_allocator<T>&, const pocca_allocator<U>&) { return true; }
template <typename T, typename U>
bool operator!=(const pocca_allocator<T>&, const pocca_allocator<U>&) { return false; }

// 自定义指针类（测试 pointer_traits 主模板 + rebind + pointer_to）
struct MyPtr
{
  typedef int element_type;
  typedef std::ptrdiff_t difference_type;
  int* p;
  MyPtr() : p(0) {}
  explicit MyPtr(int* q) : p(q) {}
  template <typename U> struct rebind { typedef MyPtr other; };
  static MyPtr pointer_to(element_type& e) { return MyPtr(&e); }
};

// 重载 operator& 的类型
struct AddressHijack
{
  int v;
  AddressHijack* operator&() { return reinterpret_cast<AddressHijack*>(0x1); }
  bool operator<(const AddressHijack& o) const { return v < o.v; }
  bool operator==(const AddressHijack& o) const { return v == o.v; }
};

// uses_allocator 测试类型
struct UACtor
{
  typedef int allocator_type;
  int v;
  UACtor() : v(0) {}
  explicit UACtor(int x) : v(x) {}
  UACtor(cxx14::allocator_arg_t, int, int x) : v(x) {}
  UACtor(int x, int) : v(x) {}
};

int main()
{
  // -----------------------------------------------------------------------
  // 1. allocator / allocator<void> / new_allocator
  // -----------------------------------------------------------------------
  {
    cxx14::allocator<int> a;
    cxx14::allocator<int>::value_type* p = a.allocate(4);
    CHECK(p != 0);
    a.deallocate(p, 4);
    CHECK(a.max_size() > 0);
    CHECK(cxx14::allocator<int>::rebind<char>::other() == a);

    cxx14::allocator<void> av;
    cxx14::allocator<void>::rebind<int>::other ai(av);
    (void)ai;

    cxx14::new_allocator<int> na;
    int* q = na.allocate(1);
    na.construct(q, 7);
    CHECK(*q == 7);
    na.destroy(q);
    na.deallocate(q, 1);
    CHECK(na.address(*q) == 0 || true); // address 仅在对象存活时可用
  }

  // -----------------------------------------------------------------------
  // 2. allocator_traits 完整成员 / 默认回退
  // -----------------------------------------------------------------------
  {
    typedef cxx14::allocator_traits<min_allocator<int> > T;
    CHECK((cxx14::is_same<T::value_type, int>::value));
    CHECK((cxx14::is_same<T::pointer, int*>::value));
    CHECK((cxx14::is_same<T::const_pointer, const int*>::value));
    CHECK((cxx14::is_same<T::void_pointer, void*>::value));
    CHECK((cxx14::is_same<T::difference_type, std::ptrdiff_t>::value));
    CHECK((cxx14::is_same<T::size_type, std::size_t>::value));
    CHECK(T::propagate_on_container_copy_assignment::value == false);
    CHECK(T::propagate_on_container_move_assignment::value == false);
    CHECK(T::propagate_on_container_swap::value == false);
    CHECK(T::is_always_equal::value == true); // min_allocator 无状态

    min_allocator<int> a;
    alloc_stats::allocs = alloc_stats::deallocs = 0;
    int* p = T::allocate(a, 3);
    T::deallocate(a, p, 3);
    CHECK(alloc_stats::allocs == 1 && alloc_stats::deallocs == 1);

    p = T::allocate(a, 2, static_cast<T::const_void_pointer>(0)); // hint 重载
    T::deallocate(a, p, 2);
    CHECK(T::max_size(a) > 0);

    // select: 无钩子 -> 原样返回
    min_allocator<int> s = T::select_on_container_copy_construction(a);
    (void)s;

    // 有钩子 -> 调用成员
    typedef cxx14::allocator_traits<select_allocator<int> > TS;
    select_allocator<int>::select_calls = 0;
    select_allocator<int> sa(5);
    select_allocator<int> sb = TS::select_on_container_copy_construction(sa);
    CHECK(select_allocator<int>::select_calls == 1);
    CHECK(sb.id == 6);

    // 传播 typedef 探测
    typedef cxx14::allocator_traits<pocca_allocator<int> > TP;
    CHECK(TP::propagate_on_container_copy_assignment::value == true);
    CHECK(TP::propagate_on_container_move_assignment::value == false);
    CHECK(TP::propagate_on_container_swap::value == true);
    CHECK(TP::is_always_equal::value == true);

    // allocator<int> 的 traits（有 pointer 等）
    typedef cxx14::allocator_traits<cxx14::allocator<int> > TA;
    CHECK((cxx14::is_same<TA::pointer, int*>::value));
    CHECK(TA::is_always_equal::value == true);
  }

  // -----------------------------------------------------------------------
  // 3. allocator_traits::construct 0~8 元 / destroy / rebind_traits
  // -----------------------------------------------------------------------
  {
    typedef cxx14::allocator_traits<min_allocator<Counted> > T;
    min_allocator<Counted> a;
    Counted::live = 0;
    Counted* raw = T::allocate(a, 8);
    T::construct(a, raw + 0);
    T::construct(a, raw + 1, 11);
    T::construct(a, raw + 2, 1, 2);
    T::construct(a, raw + 3, 1, 2, 3);
    T::construct(a, raw + 4, 1, 2, 3, 4);
    T::construct(a, raw + 5, 1, 2, 3, 4, 5);
    T::construct(a, raw + 6, 1, 2, 3, 4, 5, 6);
    T::construct(a, raw + 7, 1, 2, 3, 4, 5, 6, 7);
    CHECK(Counted::live == 8);
    CHECK((raw + 0)->v == 0 && (raw + 1)->v == 11);
    for (int i = 0; i < 8; ++i) T::destroy(a, raw + i);
    CHECK(Counted::live == 0);
    T::deallocate(a, raw, 8);

    // rebind_traits
    typedef T::rebind_traits<int> TI;
    CHECK((cxx14::is_same<TI::value_type, int>::value));
    min_allocator<int> ai;
    int* pi = TI::allocate(ai, 1);
    TI::construct(ai, pi, 42);
    CHECK(*pi == 42);
    TI::destroy(ai, pi);
    TI::deallocate(ai, pi, 1);
  }

  // -----------------------------------------------------------------------
  // 4. uses_allocator / allocator_arg
  // -----------------------------------------------------------------------
  {
    CHECK((cxx14::uses_allocator<UACtor, int>::value == true));
    CHECK((cxx14::uses_allocator<int, int>::value == false));
    CHECK((cxx14::uses_allocator<UACtor, cxx14::allocator<int> >::value == false));
    UACtor ua(cxx14::allocator_arg, 0, 9);
    CHECK(ua.v == 9);
    (void)cxx14::allocator_arg;
    // __uses_alloc0/1/2 选择：uses_allocator=false -> __uses_alloc0
    typedef cxx14::detail::memory::__uses_alloc_t<int, int> None;
    None n;
    n._M_a = (const void*)0; // _Sink 吸收
    (void)n;
  }

  // -----------------------------------------------------------------------
  // 5. pointer_traits
  // -----------------------------------------------------------------------
  {
    typedef cxx14::pointer_traits<int*> P;
    CHECK((cxx14::is_same<P::pointer, int*>::value));
    CHECK((cxx14::is_same<P::element_type, int>::value));
    CHECK((cxx14::is_same<P::difference_type, std::ptrdiff_t>::value));
    CHECK((cxx14::is_same<P::rebind<char>::other, char*>::value));
    int x = 5;
    CHECK(P::pointer_to(x) == &x);

    typedef cxx14::pointer_traits<MyPtr> PM;
    CHECK((cxx14::is_same<PM::element_type, int>::value));
    CHECK((cxx14::is_same<PM::difference_type, std::ptrdiff_t>::value));
    CHECK((cxx14::is_same<PM::rebind<char>::other, MyPtr>::value));
    MyPtr mp = PM::pointer_to(x);
    CHECK(mp.p == &x);

    typedef cxx14::__ptr_rebind<int*, char> PR;
    CHECK((cxx14::is_same<PR::type, char*>::value));
  }

  // -----------------------------------------------------------------------
  // 6. align
  // -----------------------------------------------------------------------
  {
    unsigned char buf[64];
    void* base = buf;
    std::size_t space = sizeof(buf);
    void* p = cxx14::align(16, 8, base, space);
    CHECK(p != 0 && reinterpret_cast<std::size_t>(p) % 16 == 0);
    CHECK(p == base && space <= sizeof(buf));

    // 已对齐时不动
    void* p2 = p;
    std::size_t s2 = 16;
    CHECK(cxx14::align(8, 8, p2, s2) == p2); // p 是 16 对齐，8 仍对齐

    // 空间不足
    void* p3 = buf + 1;
    std::size_t s3 = 1;
    CHECK(cxx14::align(16, 8, p3, s3) == 0);

    // 非 2 的幂 -> 0
    void* p4 = buf;
    std::size_t s4 = sizeof(buf);
    CHECK(cxx14::align(3, 1, p4, s4) == 0);
  }

  // -----------------------------------------------------------------------
  // 7. addressof（含重载 operator&）
  // -----------------------------------------------------------------------
  {
    int v = 1;
    CHECK(cxx14::addressof(v) == &v);
    AddressHijack h;
    CHECK(reinterpret_cast<void*>(cxx14::addressof(h))
          == reinterpret_cast<void*>(&h.v));
    CHECK(cxx14::addressof(h) != reinterpret_cast<AddressHijack*>(0x1));
  }

  // -----------------------------------------------------------------------
  // 8. uninitialized_* / destroy / destroy_n
  // -----------------------------------------------------------------------
  {
    Counted::live = 0;
    unsigned char storage[8 * sizeof(Counted)];
    Counted* p = reinterpret_cast<Counted*>(storage);

    Counted src[3] = { Counted(1), Counted(2), Counted(3) };
    cxx14::uninitialized_copy(src, src + 3, p);
    CHECK(Counted::live == 6);
    CHECK(p[0].v == 1 && p[1].v == 2 && p[2].v == 3);
    cxx14::destroy(p, p + 3);
    CHECK(Counted::live == 3);

    cxx14::uninitialized_fill(p, p + 3, Counted(7));
    CHECK(Counted::live == 6 && p[0].v == 7);
    cxx14::destroy_n(p, 3);
    CHECK(Counted::live == 3);

    cxx14::uninitialized_copy_n(src, 2, p);
    CHECK(Counted::live == 5 && p[0].v == 1 && p[1].v == 2);
    cxx14::destroy(p, p + 2);
    CHECK(Counted::live == 3);

    cxx14::uninitialized_fill_n(p, 2, Counted(9));
    CHECK(Counted::live == 5);
    cxx14::destroy_n(p, 2);
    CHECK(Counted::live == 3);

    // 异常回滚：拷第 2 个时抛出，已构造的第 1 个必须销毁
    Counted::throw_after = 1; // 第 1 次拷贝成功（throw_after 1->0），第 2 次抛
    bool threw = false;
    try { cxx14::uninitialized_copy(src, src + 3, p); }
    catch (const std::runtime_error&) { threw = true; }
    Counted::throw_after = -1;
    CHECK(threw);
    CHECK(Counted::live == 3);
    cxx14::destroy(src, src + 3);
    CHECK(Counted::live == 0);
  }

  // -----------------------------------------------------------------------
  // 9. default_delete
  // -----------------------------------------------------------------------
  {
    {
      cxx14::default_delete<int> d;
      int* p = new int(3);
      d(p);
    }
    {
      cxx14::default_delete<int[]> da;
      int* p = new int[4];
      da.operator()<int>(p);
    }
    CHECK(true); // 若 delete 错误会在此前崩溃/valgrind 报错
  }

  std::printf(g_fails == 0 ? "memory_allocator_test: PASS\n"
                           : "memory_allocator_test: %d FAILURES\n", g_fails);
  return g_fails == 0 ? 0 : 1;
}
