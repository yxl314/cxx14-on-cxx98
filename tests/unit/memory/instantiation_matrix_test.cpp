/* ===========================================================================
 * memory 实例化矩阵（v8.3.1）。
 *
 * 矩阵维度：
 *   类型：整型 / 枚举 / 指针 / 用户类 / void 特化（allocator<void>）
 *   分配器：cxx14::allocator / 最小分配器 / 有状态分配器
 *   设施：allocator_traits 五件套 + pointer_traits + addressof（用户重载 &
 *        与否）+ uninitialized_copy/copy_n/fill/fill_n + destroy/destroy_n
 *   异常路径：拷贝构造/默认构造中途抛异常时，已构造对象必须被销毁（无泄漏）
 * =========================================================================== */

#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>
#include <stdexcept>

namespace
{

enum Color { cxx14_mem_red = 1, cxx14_mem_blue = 2 };

struct Widget
{
  int v;
  Widget() : v(0) { }
  explicit Widget(int x) : v(x) { }
};

struct OverloadedAddr
{
  int v;
  OverloadedAddr() : v(0) { }
  OverloadedAddr* operator&() { return 0; }
  const OverloadedAddr* operator&() const { return 0; }
};

template <typename T>
struct MinimalAlloc
{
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
    typedef MinimalAlloc<U> other;
  };
  MinimalAlloc() { }
  template <typename U>
  MinimalAlloc(const MinimalAlloc<U>&) { }
  pointer allocate(size_type n, const void* = 0)
  { return static_cast<pointer>(::operator new(n * sizeof(T))); }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  void construct(pointer p, const_reference v) { new (static_cast<void*>(p)) T(v); }
  void destroy(pointer p) { p->~T(); }
  size_type max_size() const { return size_type(-1) / sizeof(T); }
  pointer address(reference r) const { return &r; }
  const_pointer address(const_reference r) const { return &r; }
};

template <typename T>
struct StatefulAlloc
{
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef T& reference;
  typedef const T& const_reference;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  int id;
  template <typename U>
  struct rebind
  {
    typedef StatefulAlloc<U> other;
  };
  StatefulAlloc() : id(0) { }
  explicit StatefulAlloc(int i) : id(i) { }
  template <typename U>
  StatefulAlloc(const StatefulAlloc<U>& o) : id(o.id) { }
  pointer allocate(size_type n, const void* = 0)
  { return static_cast<pointer>(::operator new(n * sizeof(T))); }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  void construct(pointer p, const_reference v) { new (static_cast<void*>(p)) T(v); }
  void destroy(pointer p) { p->~T(); }
  size_type max_size() const { return size_type(-1) / sizeof(T); }
  pointer address(reference r) const { return &r; }
  const_pointer address(const_reference r) const { return &r; }
};

/* 构造/拷贝/析构计数 + 第 N 次构造抛异常 */
struct Tracked
{
  static int attempts;
  static int constructed;
  static int destroyed;
  static int throw_at;
  int v;
  Tracked() : v(0)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw std::bad_alloc();
    ++constructed;
  }
  explicit Tracked(int x) : v(x)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw std::bad_alloc();
    ++constructed;
  }
  Tracked(const Tracked& o) : v(o.v)
  {
    ++attempts;
    if (throw_at != 0 && attempts == throw_at)
      throw std::bad_alloc();
    ++constructed;
  }
  Tracked& operator=(const Tracked& o) { v = o.v; return *this; }
  ~Tracked() { ++destroyed; }
  static void reset(int ta)
  {
    attempts = 0;
    constructed = 0;
    destroyed = 0;
    throw_at = ta;
  }
};
int Tracked::attempts = 0;
int Tracked::constructed = 0;
int Tracked::destroyed = 0;
int Tracked::throw_at = 0;

#define CXX14_MATRIX_CAT_(a, b) a##b
#define CXX14_MATRIX_CAT(a, b) CXX14_MATRIX_CAT_(a, b)
#define CXX14_MATRIX_SAME(A, B) \
  typedef char CXX14_MATRIX_CAT(cxx14_mmatrix_same_, __LINE__)[ \
      (cxx14::is_same<A, B>::value) ? 1 : -1]
#define CXX14_MATRIX_CHECK(Cond) \
  typedef char CXX14_MATRIX_CAT(cxx14_mmatrix_check_, __LINE__)[(Cond) ? 1 : -1]

typedef cxx14::allocator<int> AllocInt;
typedef cxx14::allocator<Color> AllocColor;
typedef cxx14::allocator<Widget> AllocWidget;
typedef cxx14::allocator<void> AllocVoid;
typedef cxx14::allocator<Widget*> AllocWidgetPtr;
typedef cxx14::allocator_traits<AllocInt> TraitsInt;
typedef cxx14::allocator_traits<MinimalAlloc<Widget> > TraitsMin;
typedef cxx14::allocator_traits<StatefulAlloc<int> > TraitsStateful;

CXX14_MATRIX_SAME(AllocInt::value_type, int);
CXX14_MATRIX_SAME(AllocInt::pointer, int*);
CXX14_MATRIX_SAME(TraitsInt::value_type, int);
CXX14_MATRIX_SAME(TraitsInt::pointer, int*);
CXX14_MATRIX_SAME(TraitsInt::const_pointer, const int*);
CXX14_MATRIX_SAME(TraitsInt::size_type, std::size_t);
CXX14_MATRIX_SAME(TraitsMin::value_type, Widget);
CXX14_MATRIX_SAME(TraitsStateful::value_type, int);
CXX14_MATRIX_SAME(AllocVoid::pointer, void*); // allocator<void> 特化
CXX14_MATRIX_CHECK(sizeof(cxx14::pointer_traits<int*>::element_type) == sizeof(int));
CXX14_MATRIX_SAME(::cxx14::pointer_traits<Widget*>::element_type, Widget);
CXX14_MATRIX_SAME(::cxx14::pointer_traits<int*>::difference_type,
                  std::ptrdiff_t);

} // namespace

TEST(MemoryInstantiationMatrix, AllocatorAcrossTypesAndTraits)
{
  AllocInt ai;
  int* p = ai.allocate(3);
  ai.construct(p, 7);
  EXPECT_EQ(7, *p);
  ai.destroy(p);
  ai.deallocate(p, 3);

  AllocColor ac;
  Color* cp = ac.allocate(1);
  ac.construct(cp, cxx14_mem_blue);
  EXPECT_EQ(cxx14_mem_blue, *cp);
  ac.destroy(cp);
  ac.deallocate(cp, 1);

  AllocWidget aw;
  Widget* wp = aw.allocate(1);
  aw.construct(wp, Widget(5));
  EXPECT_EQ(5, wp->v);
  aw.destroy(wp);
  aw.deallocate(wp, 1);

  MinimalAlloc<Widget> ma;
  Widget* mp = ma.allocate(1);
  ma.construct(mp, Widget(6));
  EXPECT_EQ(6, mp->v);
  ma.destroy(mp);
  ma.deallocate(mp, 1);

  StatefulAlloc<int> sa(42);
  int* sp = sa.allocate(2);
  sa.construct(sp, 8);
  EXPECT_EQ(8, sp[0]);
  EXPECT_EQ(42, sa.id);
  sa.destroy(sp);
  sa.deallocate(sp, 2);
}

TEST(MemoryInstantiationMatrix, AddressOfPointerTraitsAndAlign)
{
  int x = 3;
  int* px = cxx14::addressof(x);
  EXPECT_EQ(&x, px);
  const int cx = 4;
  const int* pcx = cxx14::addressof(cx);
  EXPECT_EQ(&cx, pcx);

  OverloadedAddr oa;
  OverloadedAddr* real = cxx14::addressof(oa);
  EXPECT_TRUE(real != 0); // 用户 operator& 恒返回 0，addressof 必须绕过
  real->v = 9;
  EXPECT_EQ(9, oa.v);

  Widget w;
  Widget* wp = cxx14::addressof(w);
  EXPECT_EQ(&w, wp);

  // align：按 alignment 向上调整指针并扣减 space（C++14 std::align 语义）
  char storage[32];
  void* base = storage + 1;
  std::size_t space = sizeof(storage) - 1;
  void* aligned = cxx14::align(8, 3, base, space);
  EXPECT_TRUE(aligned != 0);
  EXPECT_EQ(std::size_t(0), reinterpret_cast<std::size_t>(aligned) % 8);
  EXPECT_TRUE(space >= 3);
}

TEST(MemoryInstantiationMatrix, UninitializedCopyFillDestroy)
{
  int src[4] = {1, 2, 3, 4};
  MinimalAlloc<int> a;
  int* raw = a.allocate(4);
  int* end = cxx14::uninitialized_copy(src, src + 4, raw);
  EXPECT_EQ(4, (int)(end - raw));
  EXPECT_EQ(3, raw[2]);
  cxx14::destroy(raw, end);
  a.deallocate(raw, 4);

  Widget ws[2];
  ws[0] = Widget(1);
  ws[1] = Widget(2);
  AllocWidget aw;
  Widget* wraw = aw.allocate(2);
  Widget* wend = cxx14::uninitialized_copy(ws, ws + 2, wraw);
  EXPECT_EQ(2, wend - wraw);
  EXPECT_EQ(2, wraw[1].v);
  cxx14::destroy(wraw, wend);
  aw.deallocate(wraw, 2);

  int raw2[3] = {0, 0, 0};
  cxx14::uninitialized_fill(raw2, raw2 + 3, 9);
  EXPECT_EQ(9, raw2[0]);
  cxx14::destroy(raw2, raw2 + 3);

  int raw3[2] = {0, 0};
  cxx14::uninitialized_fill_n(raw3, 2, 5);
  EXPECT_EQ(5, raw3[1]);
  cxx14::destroy_n(raw3, 2);

  int src2[2] = {7, 8};
  int raw4[2] = {0, 0};
  cxx14::uninitialized_copy_n(src2, 2, raw4);
  EXPECT_EQ(8, raw4[1]);
  cxx14::destroy(raw4, raw4 + 2);
}

TEST(MemoryInstantiationMatrix, UninitializedCopyExceptionCleanup)
{
  Tracked src[3];
  src[0] = Tracked(1);
  src[1] = Tracked(2);
  src[2] = Tracked(3);
  const int src_live = Tracked::constructed - Tracked::destroyed;

  Tracked::reset(3); // 第 3 次构造（第 3 个拷贝）抛异常
  MinimalAlloc<Tracked> ta;
  Tracked* raw = ta.allocate(3);
  bool threw = false;
  try
  {
    cxx14::uninitialized_copy(src, src + 3, raw);
  }
  catch (const std::bad_alloc&)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  EXPECT_EQ(Tracked::constructed, Tracked::destroyed); // 已构造的全部销毁
  EXPECT_EQ(0, Tracked::constructed - Tracked::destroyed);
  ta.deallocate(raw, 3);
  (void)src_live;
}

TEST(MemoryInstantiationMatrix, UninitializedFillExceptionCleanup)
{
  Tracked::reset(2); // 第 2 个默认构造抛异常
  MinimalAlloc<Tracked> ta;
  Tracked* raw = ta.allocate(3);
  bool threw = false;
  try
  {
    cxx14::uninitialized_fill(raw, raw + 3, Tracked(1));
  }
  catch (const std::bad_alloc&)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  EXPECT_EQ(Tracked::constructed, Tracked::destroyed);
  ta.deallocate(raw, 3);
}
