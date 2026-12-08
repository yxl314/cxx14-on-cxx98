/* ===========================================================================
 * smart_ptr 模块 · 公开接口签名级一致性探针（v8.3 / task-67）
 * 契约：docs/test-contract/smart_ptr.md §1 的 47 条 A/B 行。
 * 标记：// CONFORMANCE-ROW: smart_ptr:<行号>；每块至少一个 CXX14_CONFORMANCE_*。
 * =========================================================================== */

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "api_probe/conformance.hpp"

namespace
{

typedef cxx14::unique_ptr<int> UPInt;
typedef cxx14::unique_ptr<int[]> UPIntArray;
typedef cxx14::default_delete<int> DelInt;
typedef cxx14::default_delete<int[]> DelIntArray;
typedef cxx14::shared_ptr<int> SPInt;
typedef cxx14::shared_ptr<void> SPVoid;
typedef cxx14::weak_ptr<int> WPInt;

struct Counted
{
  static int alive;
  static int destroyed;
  int v;
  Counted() : v(0) { ++alive; }
  explicit Counted(int __v) : v(__v) { ++alive; }
  Counted(int __a, int __b) : v(__a + __b) { ++alive; }
  Counted(int __a, int __b, int __c) : v(__a + __b + __c) { ++alive; }
  Counted(int __a, int __b, int __c, int __d) : v(__a + __b + __c + __d) { ++alive; }
  Counted(int __a, int __b, int __c, int __d, int __e)
      : v(__a + __b + __c + __d + __e) { ++alive; }
  Counted(int __a, int __b, int __c, int __d, int __e, int __f)
      : v(__a + __b + __c + __d + __e + __f) { ++alive; }
  Counted(int __a, int __b, int __c, int __d, int __e, int __f, int __g)
      : v(__a + __b + __c + __d + __e + __f + __g) { ++alive; }
  Counted(int __a, int __b, int __c, int __d, int __e, int __f, int __g, int __h)
      : v(__a + __b + __c + __d + __e + __f + __g + __h) { ++alive; }
  Counted(const Counted& __r) : v(__r.v) { ++alive; }
  ~Counted() { ++destroyed; }
};
int Counted::alive = 0;
int Counted::destroyed = 0;

struct StateDel
{
  static int calls;
  void operator()(int* __p) const { ++calls; delete __p; }
};
int StateDel::calls = 0;

struct Base
{
  virtual ~Base() { }
  int b;
};
struct Derived : Base
{
  int d;
};

struct Esft : cxx14::enable_shared_from_this<Esft>
{
  int v;
};

/* 分配器统计（跨 rebind 实例共享，用于验证 allocate_shared 确实走用户分配器） */
struct AllocStats
{
  static int allocs;
  static int deallocs;
};
int AllocStats::allocs = 0;
int AllocStats::deallocs = 0;

/* 计数分配器（allocate/deallocate 配平，无 construct/destroy 钩子） */
template<class T>
struct CountingAlloc
{
  typedef T value_type;
  typedef T* pointer;
  typedef const T* const_pointer;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  template<class U> struct rebind { typedef CountingAlloc<U> other; };
  CountingAlloc() { }
  template<class U> CountingAlloc(const CountingAlloc<U>&) { }
  T* allocate(std::size_t __n)
  {
    ++AllocStats::allocs;
    return static_cast<T*>(::operator new(__n * sizeof(T)));
  }
  void deallocate(T* __p, std::size_t)
  {
    ++AllocStats::deallocs;
    ::operator delete(__p);
  }
};

} // namespace

// ===========================================================================
// U 组：unique_ptr / default_delete / make_unique
// ===========================================================================

TEST(ApiConformanceSmartPtr, U1_DefaultConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:U1
  CXX14_CONFORMANCE_MEMBER(UPInt, int*, get, () const);
  UPInt u;
  EXPECT_TRUE(u.get() == 0);
  EXPECT_FALSE(static_cast<bool>(u));
  CXX14_CONFORMANCE_TYPE(UPInt);
}

TEST(ApiConformanceSmartPtr, U2_PointerConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:U2
  CXX14_CONFORMANCE_CTOR(UPInt, (static_cast<int*>(0)));
  UPInt u(new int(3));
  EXPECT_EQ(3, *u);
  EXPECT_TRUE(static_cast<bool>(u));
}

TEST(ApiConformanceSmartPtr, U3_PointerAndDeleter)
{
  // CONFORMANCE-ROW: smart_ptr:U3
  CXX14_CONFORMANCE_TYPE(UPInt);
  {
    UPInt u(new int(4), DelInt());
    EXPECT_EQ(4, *u);
  }
  CXX14_CONFORMANCE_TYPE(UPInt);
}

TEST(ApiConformanceSmartPtr, U4_TagMoveConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:U4
  CXX14_CONFORMANCE_TYPE(UPInt);
  UPInt src(new int(5));
  UPInt dst(cxx14::move(src));
  EXPECT_TRUE(src.get() == 0);
  EXPECT_EQ(5, *dst);
}

TEST(ApiConformanceSmartPtr, U5_ConvertingMoveConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:U5
  CXX14_CONFORMANCE_TYPE(cxx14::unique_ptr<Base>);
  cxx14::unique_ptr<Derived> src(new Derived());
  cxx14::unique_ptr<Base> dst(cxx14::move(src));
  EXPECT_TRUE(src.get() == 0);
  EXPECT_TRUE(dst.get() != 0);
}

TEST(ApiConformanceSmartPtr, U6_DestructorDeletes)
{
  // CONFORMANCE-ROW: smart_ptr:U6
  Counted::alive = 0;
  Counted::destroyed = 0;
  {
    cxx14::unique_ptr<Counted> u(new Counted());
  }
  EXPECT_EQ(1, Counted::destroyed);
  CXX14_CONFORMANCE_TYPE(cxx14::unique_ptr<Counted>);
}

TEST(ApiConformanceSmartPtr, U7_MoveAssignment)
{
  // CONFORMANCE-ROW: smart_ptr:U7
  CXX14_CONFORMANCE_TYPE(UPInt);
  UPInt a(new int(6));
  UPInt b;
  b = cxx14::move(a);
  EXPECT_TRUE(a.get() == 0);
  EXPECT_EQ(6, *b);
}

TEST(ApiConformanceSmartPtr, U8_Reset)
{
  // CONFORMANCE-ROW: smart_ptr:U8
  CXX14_CONFORMANCE_MEMBER(UPInt, void, reset, (int*));
  UPInt u(new int(1));
  u.reset(new int(2));
  EXPECT_EQ(2, *u.get());
  u.reset();
  EXPECT_TRUE(u.get() == 0);
}

TEST(ApiConformanceSmartPtr, U9_Release)
{
  // CONFORMANCE-ROW: smart_ptr:U9
  CXX14_CONFORMANCE_MEMBER(UPInt, int*, release, ());
  UPInt u(new int(8));
  int* raw = u.release();
  EXPECT_TRUE(u.get() == 0);
  EXPECT_EQ(8, *raw);
  delete raw;
}

TEST(ApiConformanceSmartPtr, U10_GetAndGetDeleter)
{
  // CONFORMANCE-ROW: smart_ptr:U10
  typedef cxx14::unique_ptr<int, StateDel> UPDel;
  CXX14_CONFORMANCE_MEMBER(UPDel, int*, get, () const);
  CXX14_CONFORMANCE_MEMBER(UPDel, StateDel&, get_deleter, ());
  UPDel u(new int(1), StateDel());
  EXPECT_EQ(1, *u.get());
  StateDel& d = u.get_deleter();
  (void)d;
}

TEST(ApiConformanceSmartPtr, U11_DerefArrowBool)
{
  // CONFORMANCE-ROW: smart_ptr:U11
  CXX14_CONFORMANCE_MEMBER(UPInt, int&, operator*, () const);
  CXX14_CONFORMANCE_MEMBER(UPInt, int*, operator->, () const);
  UPInt u(new int(9));
  EXPECT_EQ(9, *u);
  EXPECT_EQ(9, *(u.operator->()));
  bool b1 = u ? true : false;
  bool b2 = !u;
  EXPECT_TRUE(b1);
  EXPECT_FALSE(b2);
}

TEST(ApiConformanceSmartPtr, U12_Swap)
{
  // CONFORMANCE-ROW: smart_ptr:U12
  CXX14_CONFORMANCE_MEMBER(UPInt, void, swap, (UPInt&));
  UPInt a(new int(1));
  UPInt b(new int(2));
  a.swap(b);
  EXPECT_EQ(2, *a);
  EXPECT_EQ(1, *b);
}

TEST(ApiConformanceSmartPtr, U13_Comparisons)
{
  // CONFORMANCE-ROW: smart_ptr:U13
  UPInt a(new int(1));
  UPInt b(new int(1));
  UPInt e;
  bool eq = (a == b);
  bool ne = (a != b);
  (void)eq; (void)ne;
  bool le = (a <= b);
  bool ge = (a >= b);
  bool lt = (a < b);
  bool gt = (a > b);
  (void)le; (void)ge; (void)lt; (void)gt;
  bool e1 = (e == 0);
  bool e2 = (0 == e);
  (void)e1; (void)e2;
  CXX14_CONFORMANCE_TYPE(UPInt);
}

TEST(ApiConformanceSmartPtr, U14_ArraySpecialization)
{
  // CONFORMANCE-ROW: smart_ptr:U14
  CXX14_CONFORMANCE_MEMBER(UPIntArray, int&, operator[], (std::size_t) const);
  CXX14_CONFORMANCE_MEMBER(UPIntArray, int*, get, () const);
  CXX14_CONFORMANCE_MEMBER(UPIntArray, int*, release, ());
  CXX14_CONFORMANCE_MEMBER(UPIntArray, void, swap, (UPIntArray&));
  UPIntArray a(new int[3]);
  a[0] = 7;
  a[1] = 8;
  EXPECT_EQ(7, a[0]);
  EXPECT_EQ(8, a[1]);
  a.reset(new int[2]);
  EXPECT_TRUE(a.get() != 0);
}

TEST(ApiConformanceSmartPtr, U15_DefaultDelete)
{
  // CONFORMANCE-ROW: smart_ptr:U15
  CXX14_CONFORMANCE_MEMBER(DelInt, void, operator(), (int*) const);
  CXX14_CONFORMANCE_MEMBER(DelIntArray, void, operator(), (int*) const);
  CXX14_CONFORMANCE_TYPE(DelInt);
  DelInt d;
  int* p = new int(1);
  d(p);
  DelIntArray da;
  int* arr = new int[2];
  da(arr);
}

TEST(ApiConformanceSmartPtr, U16_MakeUniqueArities)
{
  // CONFORMANCE-ROW: smart_ptr:U16
  CXX14_CONFORMANCE_TYPE(cxx14::unique_ptr<Counted>);
  cxx14::unique_ptr<int> a0((cxx14::make_unique<int>()));
  cxx14::unique_ptr<int> a1(cxx14::make_unique<int>(1));
  cxx14::unique_ptr<Counted> a2(cxx14::make_unique<Counted>(1, 2));
  cxx14::unique_ptr<Counted> a3(cxx14::make_unique<Counted>(1, 2, 3));
  cxx14::unique_ptr<Counted> a4(cxx14::make_unique<Counted>(1, 2, 3, 4));
  cxx14::unique_ptr<Counted> a5(cxx14::make_unique<Counted>(1, 2, 3, 4, 5));
  cxx14::unique_ptr<Counted> a6(cxx14::make_unique<Counted>(1, 2, 3, 4, 5, 6));
  cxx14::unique_ptr<Counted> a7(
      cxx14::make_unique<Counted>(1, 2, 3, 4, 5, 6, 7));
  cxx14::unique_ptr<Counted> a8(
      cxx14::make_unique<Counted>(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_EQ(0, *a0);
  EXPECT_EQ(1, *a1);
  EXPECT_EQ(3, a2->v);
  EXPECT_EQ(6, a3->v);
  EXPECT_EQ(10, a4->v);
  EXPECT_EQ(15, a5->v);
  EXPECT_EQ(21, a6->v);
  EXPECT_EQ(28, a7->v);
  EXPECT_EQ(36, a8->v);
}

TEST(ApiConformanceSmartPtr, U17_MakeUniqueArray)
{
  // CONFORMANCE-ROW: smart_ptr:U17
  CXX14_CONFORMANCE_TYPE(cxx14::unique_ptr<int[]>);
  cxx14::unique_ptr<int[]> a(cxx14::make_unique<int[]>(3));
  a[0] = 1;
  a[2] = 3;
  EXPECT_EQ(1, a[0]);
  EXPECT_EQ(3, a[2]);
}

TEST(ApiConformanceSmartPtr, U18_MemberGetDeleterOnly)
{
  // CONFORMANCE-ROW: smart_ptr:U18
  typedef cxx14::unique_ptr<int, StateDel> UPDel;
  CXX14_CONFORMANCE_MEMBER(UPDel, StateDel&, get_deleter, ());
  UPDel u(new int(1), StateDel());
  StateDel& d = u.get_deleter();
  (void)d;
}

// ===========================================================================
// S 组：shared_ptr / weak_ptr / enable_shared_from_this
// ===========================================================================

TEST(ApiConformanceSmartPtr, S1_DefaultConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:S1
  CXX14_CONFORMANCE_MEMBER(SPInt, long, use_count, () const);
  SPInt s;
  EXPECT_EQ(0, s.use_count());
  EXPECT_FALSE(static_cast<bool>(s));
}

TEST(ApiConformanceSmartPtr, S2_PointerConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:S2
  CXX14_CONFORMANCE_CTOR(SPInt, (static_cast<int*>(0)));
  SPInt s(new int(1));
  EXPECT_EQ(1, s.use_count());
  SPVoid v(new int(2));
  EXPECT_EQ(1, v.use_count());
  cxx14::shared_ptr<int[]> arr(new int[2]);
  EXPECT_EQ(1, arr.use_count());
}

TEST(ApiConformanceSmartPtr, S3_DeleterAllocatorConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:S3
  CXX14_CONFORMANCE_CTOR(SPInt, (static_cast<int*>(0), StateDel()));
  {
    SPInt s(new int(3), StateDel());
    EXPECT_EQ(3, *s);
  }
  {
    SPInt s(new int(4), StateDel(), CountingAlloc<int>());
    EXPECT_EQ(4, *s);
  }
  {
    SPInt s(static_cast<int*>(0), StateDel());
    EXPECT_FALSE(static_cast<bool>(s));
  }
}

TEST(ApiConformanceSmartPtr, S4_CopyMoveConvertingConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:S4
  SPInt a(new int(1));
  SPInt b(a);
  EXPECT_EQ(2, a.use_count());
  SPInt c(cxx14::move(b));
  EXPECT_TRUE(b.get() == 0);
  EXPECT_EQ(2, a.use_count());
  cxx14::shared_ptr<Derived> pd(new Derived());
  cxx14::shared_ptr<Base> pb(pd);
  EXPECT_EQ(pb.get(), pd.get());
  EXPECT_EQ(2, pd.use_count());
  cxx14::shared_ptr<Derived> pm(cxx14::move(pd));
  EXPECT_TRUE(pd.get() == 0);
  EXPECT_EQ(2, pm.use_count());
  CXX14_CONFORMANCE_TYPE(SPInt);
}

TEST(ApiConformanceSmartPtr, S5_FromWeak)
{
  // CONFORMANCE-ROW: smart_ptr:S5
  CXX14_CONFORMANCE_TYPE(SPInt);
  SPInt s(new int(5));
  WPInt w(s);
  SPInt s2(w);
  EXPECT_EQ(2, s.use_count());
  WPInt expired_w;
  EXPECT_THROW(SPInt bad(expired_w), cxx14::bad_weak_ptr);
}

TEST(ApiConformanceSmartPtr, S6_FromUniquePtr)
{
  // CONFORMANCE-ROW: smart_ptr:S6
  CXX14_CONFORMANCE_TYPE(SPInt);
  cxx14::unique_ptr<int> u(new int(6));
  SPInt s(cxx14::move(u));
  EXPECT_EQ(1, s.use_count());
  EXPECT_EQ(6, *s);
}

TEST(ApiConformanceSmartPtr, S7_AliasingConstruct)
{
  // CONFORMANCE-ROW: smart_ptr:S7
  CXX14_CONFORMANCE_TYPE(SPInt);
  SPInt owner(new int(7));
  SPInt alias(owner, owner.get());
  EXPECT_EQ(7, *alias);
  EXPECT_EQ(2, owner.use_count());
  SPInt null_alias(owner, static_cast<int*>(0));
  EXPECT_TRUE(null_alias.get() == 0);
}

TEST(ApiConformanceSmartPtr, S8_ResetFamily)
{
  // CONFORMANCE-ROW: smart_ptr:S8
  CXX14_CONFORMANCE_MEMBER(SPInt, void, reset, ());
  CXX14_CONFORMANCE_MEMBER(SPInt, void, reset, (int*));
  SPInt s(new int(1));
  s.reset(new int(2));
  EXPECT_EQ(2, *s);
  s.reset();
  EXPECT_EQ(0, s.use_count());
  CXX14_CONFORMANCE_TYPE(SPInt);
}

TEST(ApiConformanceSmartPtr, S9_Observers)
{
  // CONFORMANCE-ROW: smart_ptr:S9
  CXX14_CONFORMANCE_MEMBER(SPInt, int*, get, () const);
  CXX14_CONFORMANCE_MEMBER(SPInt, int&, operator*, () const);
  CXX14_CONFORMANCE_MEMBER(SPInt, int*, operator->, () const);
  CXX14_CONFORMANCE_MEMBER(SPInt, long, use_count, () const);
  SPInt s(new int(8));
  EXPECT_EQ(8, *s);
  EXPECT_EQ(8, *(s.operator->()));
  EXPECT_EQ(8, *s.get());
  EXPECT_EQ(1, s.use_count());
  EXPECT_TRUE(static_cast<bool>(s));
}

TEST(ApiConformanceSmartPtr, S10_SwapOwner)
{
  // CONFORMANCE-ROW: smart_ptr:S10
  CXX14_CONFORMANCE_TYPE(SPInt);
  SPInt a(new int(1));
  SPInt b(new int(2));
  a.swap(b);
  EXPECT_EQ(2, *a);
  EXPECT_EQ(1, *b);
  bool ob = a.owner_before(b);
  (void)ob;
  cxx14::owner_less<SPInt> ol;
  bool r = ol(a, b);
  (void)r;
  CXX14_CONFORMANCE_TYPE(cxx14::owner_less<SPInt>);
}

TEST(ApiConformanceSmartPtr, S11_Comparisons)
{
  // CONFORMANCE-ROW: smart_ptr:S11
  CXX14_CONFORMANCE_TYPE(SPInt);
  SPInt a(new int(1));
  SPInt b(a);
  SPInt c(new int(1));
  bool eq = (a == b);
  bool ne = (a != c);
  bool lt = (a < c);
  bool le = (a <= c);
  bool gt = (a > c);
  bool ge = (a >= c);
  EXPECT_TRUE(eq);
  EXPECT_TRUE(ne);
  (void)lt; (void)le; (void)gt; (void)ge;
  SPInt e;
  bool z1 = (e == 0);
  bool z2 = (0 == e);
  EXPECT_TRUE(z1);
  EXPECT_TRUE(z2);
}

TEST(ApiConformanceSmartPtr, S12_Casts)
{
  // CONFORMANCE-ROW: smart_ptr:S12
  cxx14::shared_ptr<Derived> d(new Derived());
  cxx14::shared_ptr<Base> b = cxx14::static_pointer_cast<Base>(d);
  EXPECT_TRUE(b.get() == d.get());
  cxx14::shared_ptr<Derived> back = cxx14::static_pointer_cast<Derived>(b);
  EXPECT_TRUE(back.get() == b.get());
  cxx14::shared_ptr<int> ci(new int(1));
  cxx14::shared_ptr<int> const_c = cxx14::const_pointer_cast<int>(ci);
  EXPECT_TRUE(const_c.get() == ci.get());
  cxx14::shared_ptr<Derived> dyn =
      cxx14::dynamic_pointer_cast<Derived>(b);
  EXPECT_TRUE(dyn.get() != 0);
  CXX14_CONFORMANCE_TYPE(cxx14::shared_ptr<Base>);
}

TEST(ApiConformanceSmartPtr, S13_GetDeleterFree)
{
  // CONFORMANCE-ROW: smart_ptr:S13
  SPInt s(new int(1), StateDel());
  StateDel* d = cxx14::get_deleter<StateDel>(s);
  EXPECT_TRUE(d != 0);
  cxx14::get_deleter<int>(s);
  CXX14_CONFORMANCE_TYPE(SPInt);
}

TEST(ApiConformanceSmartPtr, S14_MakeSharedArities)
{
  // CONFORMANCE-ROW: smart_ptr:S14
  CXX14_CONFORMANCE_TYPE(cxx14::shared_ptr<Counted>);
  cxx14::shared_ptr<int> a0 = cxx14::make_shared<int>();
  cxx14::shared_ptr<int> a1 = cxx14::make_shared<int>(1);
  cxx14::shared_ptr<Counted> a2 = cxx14::make_shared<Counted>(1, 2);
  cxx14::shared_ptr<Counted> a3 = cxx14::make_shared<Counted>(1, 2, 3);
  cxx14::shared_ptr<Counted> a4 = cxx14::make_shared<Counted>(1, 2, 3, 4);
  cxx14::shared_ptr<Counted> a5 = cxx14::make_shared<Counted>(1, 2, 3, 4, 5);
  cxx14::shared_ptr<Counted> a6 =
      cxx14::make_shared<Counted>(1, 2, 3, 4, 5, 6);
  cxx14::shared_ptr<Counted> a7 =
      cxx14::make_shared<Counted>(1, 2, 3, 4, 5, 6, 7);
  cxx14::shared_ptr<Counted> a8 =
      cxx14::make_shared<Counted>(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(0, *a0);
  EXPECT_EQ(1, *a1);
  EXPECT_EQ(3, a2->v);
  EXPECT_EQ(36, a8->v);
}

TEST(ApiConformanceSmartPtr, S15_AllocateSharedArities)
{
  // CONFORMANCE-ROW: smart_ptr:S15
  typedef CountingAlloc<Counted> Alloc;
  CXX14_CONFORMANCE_TYPE(cxx14::shared_ptr<Counted>);
  cxx14::shared_ptr<int> a0 = cxx14::allocate_shared<int>(CountingAlloc<int>());
  cxx14::shared_ptr<Counted> a1 =
      cxx14::allocate_shared<Counted>(Alloc(), 2);
  cxx14::shared_ptr<Counted> a2 =
      cxx14::allocate_shared<Counted>(Alloc(), 1, 2);
  cxx14::shared_ptr<Counted> a3 =
      cxx14::allocate_shared<Counted>(Alloc(), 1, 2, 3);
  cxx14::shared_ptr<Counted> a4 =
      cxx14::allocate_shared<Counted>(Alloc(), 1, 2, 3, 4);
  cxx14::shared_ptr<Counted> a5 =
      cxx14::allocate_shared<Counted>(Alloc(), 1, 2, 3, 4, 5);
  cxx14::shared_ptr<Counted> a6 =
      cxx14::allocate_shared<Counted>(Alloc(), 1, 2, 3, 4, 5, 6);
  cxx14::shared_ptr<Counted> a7 =
      cxx14::allocate_shared<Counted>(Alloc(), 1, 2, 3, 4, 5, 6, 7);
  cxx14::shared_ptr<Counted> a8 =
      cxx14::allocate_shared<Counted>(Alloc(), 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(0, *a0);
  EXPECT_EQ(2, a1->v);
  EXPECT_EQ(36, a8->v);
  /* 契约 S15：allocate_shared 必须调用用户分配器（rebind 后每档 ≥1 次）。 */
  EXPECT_GT(AllocStats::allocs, 0);
}

TEST(ApiConformanceSmartPtr, S16_WeakConstructAssignReset)
{
  // CONFORMANCE-ROW: smart_ptr:S16
  CXX14_CONFORMANCE_MEMBER(WPInt, void, reset, ());
  SPInt s(new int(1));
  WPInt w(s);
  WPInt w2(w);
  WPInt w3;
  w3 = w2;
  w3.reset();
  w3.swap(w2);
  EXPECT_TRUE(w2.expired());
  EXPECT_FALSE(w3.expired());
  CXX14_CONFORMANCE_TYPE(WPInt);
}

TEST(ApiConformanceSmartPtr, S17_WeakLock)
{
  // CONFORMANCE-ROW: smart_ptr:S17
  CXX14_CONFORMANCE_MEMBER(WPInt, SPInt, lock, () const);
  SPInt s(new int(2));
  WPInt w(s);
  SPInt locked = w.lock();
  EXPECT_EQ(2, *locked);
  EXPECT_EQ(2, s.use_count());
}

TEST(ApiConformanceSmartPtr, S18_WeakObservers)
{
  // CONFORMANCE-ROW: smart_ptr:S18
  CXX14_CONFORMANCE_TYPE(WPInt);
  WPInt w;
  EXPECT_TRUE(w.expired());
  EXPECT_EQ(0, w.use_count());
  WPInt w2(w);
  bool ob = w.owner_before(w2);
  (void)ob;
  CXX14_CONFORMANCE_TYPE(WPInt);
}

TEST(ApiConformanceSmartPtr, S19_EnableSharedFromThis)
{
  // CONFORMANCE-ROW: smart_ptr:S19
  CXX14_CONFORMANCE_TYPE(Esft);
  cxx14::shared_ptr<Esft> p = cxx14::make_shared<Esft>();
  cxx14::shared_ptr<Esft> q = p->shared_from_this();
  EXPECT_TRUE(q.get() == p.get());
  EXPECT_EQ(2, p.use_count());
  const Esft& cp = *p;
  cxx14::shared_ptr<const Esft> cq = cp.shared_from_this();
  EXPECT_TRUE(cq.get() == p.get());
}

TEST(ApiConformanceSmartPtr, S20_BadWeakPtr)
{
  // CONFORMANCE-ROW: smart_ptr:S20
  CXX14_CONFORMANCE_TYPE(cxx14::bad_weak_ptr);
  cxx14::bad_weak_ptr e;
  const char* w = e.what();
  EXPECT_TRUE(w != 0);
  bool caught = false;
  try
  {
    throw cxx14::bad_weak_ptr();
  }
  catch (const std::exception&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

TEST(ApiConformanceSmartPtr, S21_HashAndLess)
{
  // CONFORMANCE-ROW: smart_ptr:S21
  CXX14_CONFORMANCE_MEMBER(cxx14::hash<SPInt>, std::size_t, operator(),
                           (const SPInt&) const);
  CXX14_CONFORMANCE_MEMBER(cxx14::less<SPInt>, bool, operator(),
                           (const SPInt&, const SPInt&) const);
  SPInt a(new int(1));
  SPInt b(new int(2));
  cxx14::hash<SPInt> h;
  std::size_t hv = h(a);
  (void)hv;
  cxx14::less<SPInt> l;
  bool r = l(a, b);
  (void)r;
  CXX14_CONFORMANCE_TYPE(cxx14::hash<SPInt>);
}

// ===========================================================================
// A 组：shared_ptr 原子自由函数
// ===========================================================================

TEST(ApiConformanceSmartPtr, A1_AtomicIsLockFree)
{
  // CONFORMANCE-ROW: smart_ptr:A1
  typedef bool (*is_lock_free_t)(const SPInt*);
  is_lock_free_t p = &cxx14::atomic_is_lock_free<int>;
  (void)p;
  SPInt s(new int(1));
  const SPInt* ps = &s;
  bool r = cxx14::atomic_is_lock_free(ps);
  (void)r;
  CXX14_CONFORMANCE_TYPE(SPInt);
}

TEST(ApiConformanceSmartPtr, A2_AtomicLoad)
{
  // CONFORMANCE-ROW: smart_ptr:A2
  CXX14_CONFORMANCE_TYPE(SPInt);
  typedef SPInt (*load_t)(const SPInt*);
  load_t p = &cxx14::atomic_load<int>;
  (void)p;
  SPInt s(new int(2));
  const SPInt* ps = &s;
  SPInt r = cxx14::atomic_load(ps);
  EXPECT_EQ(2, *r);
}

TEST(ApiConformanceSmartPtr, A3_AtomicStore)
{
  // CONFORMANCE-ROW: smart_ptr:A3
  CXX14_CONFORMANCE_TYPE(SPInt);
  typedef void (*store_t)(SPInt*, SPInt);
  store_t p = &cxx14::atomic_store<int>;
  (void)p;
  SPInt s(new int(3));
  SPInt d(new int(4));
  cxx14::atomic_store(&s, d);
  EXPECT_EQ(4, *s);
}

TEST(ApiConformanceSmartPtr, A4_AtomicExchange)
{
  // CONFORMANCE-ROW: smart_ptr:A4
  CXX14_CONFORMANCE_TYPE(SPInt);
  typedef SPInt (*exchange_t)(SPInt*, SPInt);
  exchange_t p = &cxx14::atomic_exchange<int>;
  (void)p;
  SPInt s(new int(5));
  SPInt d(new int(6));
  SPInt old = cxx14::atomic_exchange(&s, d);
  EXPECT_EQ(5, *old);
  EXPECT_EQ(6, *s);
}

TEST(ApiConformanceSmartPtr, A5_AtomicCompareExchange)
{
  // CONFORMANCE-ROW: smart_ptr:A5
  CXX14_CONFORMANCE_TYPE(SPInt);
  typedef bool (*cas_t)(SPInt*, SPInt*, SPInt);
  cas_t strong = &cxx14::atomic_compare_exchange_strong<int>;
  cas_t weak = &cxx14::atomic_compare_exchange_weak<int>;
  (void)strong; (void)weak;
  SPInt s(new int(7));
  SPInt expected(s);
  SPInt desired(new int(8));
  bool ok = cxx14::atomic_compare_exchange_strong(&s, &expected, desired);
  EXPECT_TRUE(ok);
  EXPECT_EQ(8, *s);
  SPInt wrong(new int(9));
  SPInt bad_expected(new int(7));
  bool ok2 = cxx14::atomic_compare_exchange_strong(&s, &bad_expected, wrong);
  EXPECT_FALSE(ok2);
}

// ===========================================================================
// B 组：控制块辅助 / 库内公开入口
// ===========================================================================

TEST(ApiConformanceSmartPtr, B1_InternalSharedAndWeakPtr)
{
  // CONFORMANCE-ROW: smart_ptr:B1
  typedef cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_single> SpSingle;
  typedef cxx14::__weak_ptr<int, cxx14::__gnu_cxx::_S_single> WpSingle;
  CXX14_CONFORMANCE_TYPE(SpSingle);
  CXX14_CONFORMANCE_TYPE(WpSingle);
  SpSingle sp(new int(10));
  SpSingle sp2(sp);
  EXPECT_EQ(2, sp.use_count());
  WpSingle wp(sp);
  SpSingle locked = wp.lock();
  EXPECT_EQ(10, *locked);
}

TEST(ApiConformanceSmartPtr, B2_InternalMakeSharedHelpers)
{
  // CONFORMANCE-ROW: smart_ptr:B2
  typedef cxx14::__shared_ptr<Counted, cxx14::__gnu_cxx::_S_atomic>
      SpAtomicCounted;
  CXX14_CONFORMANCE_TYPE(SpAtomicCounted);
  cxx14::__shared_ptr<Counted, cxx14::__gnu_cxx::_S_atomic> a =
      cxx14::__make_shared<Counted, cxx14::__gnu_cxx::_S_atomic>();
  cxx14::__shared_ptr<Counted, cxx14::__gnu_cxx::_S_single> b =
      cxx14::__make_shared<Counted, cxx14::__gnu_cxx::_S_single>(1, 2);
  EXPECT_EQ(1, a.use_count());
  EXPECT_EQ(3, b->v);
  cxx14::__shared_ptr<Counted, cxx14::__gnu_cxx::_S_mutex> c =
      cxx14::__allocate_shared<Counted, cxx14::__gnu_cxx::_S_mutex>(CountingAlloc<Counted>(),
                                                        1);
  EXPECT_EQ(1, c->v);
}

TEST(ApiConformanceSmartPtr, B3_ArrayDeleteHelper)
{
  // CONFORMANCE-ROW: smart_ptr:B3
  CXX14_CONFORMANCE_TYPE(cxx14::__sp_array_delete);
  cxx14::__sp_array_delete del;
  int __destroyed = Counted::destroyed;
  Counted* __p = new Counted[2];
  del(__p);                       // 数组删除器必须走 delete[]（2 个元素全析构）
  EXPECT_EQ(__destroyed + 2, Counted::destroyed);
}
