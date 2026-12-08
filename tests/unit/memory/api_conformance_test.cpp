/* ===========================================================================
 * memory 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸 / task-67）
 *
 * 把 docs/test-contract/memory.md §1 的每条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」。标记格式：
 *   // CONFORMANCE-ROW: memory:<行号>
 * 标记块内至少一个 CXX14_CONFORMANCE_* 宏（门禁硬性要求），且 TEST 真实调用。
 *
 * 说明：本模块公开头（memory.hpp/allocator.hpp）为纯 include/using 转发
 * （0 可执行行），实体在 detail/ 子目录；探针用顶层公开名锁定承诺面。
 * =========================================================================== */

#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

#include "api_probe/conformance.hpp"

namespace
{

typedef cxx14::allocator<int> AllocInt;
typedef cxx14::allocator<long> AllocLong;
typedef cxx14::allocator<void> AllocVoid;
typedef cxx14::new_allocator<int> NewAllocInt;
typedef cxx14::allocator_traits<AllocInt> TraitsInt;
typedef cxx14::pointer_traits<int*> PtrTraitsInt;

struct CtorInt
{
  int v;
  explicit CtorInt(int __v) : v(__v) { }
  CtorInt(int __v, int __w) : v(__v + __w) { }
  CtorInt(int __v, int __w, int __x) : v(__v + __w + __x) { }
};

struct UsesAlloc
{
  typedef cxx14::allocator<int> allocator_type;
};

} // namespace

// ---------------------------------------------------------------------------
// 1. allocator<T> 嵌套类型 + rebind<U>::other
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R1_AllocatorMemberTypesAndRebind)
{
  // CONFORMANCE-ROW: memory:1
  CXX14_CONFORMANCE_SAME(AllocInt::value_type, int);
  CXX14_CONFORMANCE_SAME(AllocInt::pointer, int*);
  CXX14_CONFORMANCE_SAME(AllocInt::const_pointer, const int*);
  CXX14_CONFORMANCE_SAME(AllocInt::reference, int&);
  CXX14_CONFORMANCE_SAME(AllocInt::const_reference, const int&);
  CXX14_CONFORMANCE_SAME(AllocInt::size_type, std::size_t);
  CXX14_CONFORMANCE_SAME(AllocInt::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(AllocInt::rebind<long>::other, cxx14::allocator<long>);
  CXX14_CONFORMANCE_TYPE(AllocInt);
  AllocInt a;
  (void)a;
}

// ---------------------------------------------------------------------------
// 2. allocator 构造：默认/拷贝/跨 value_type/析构
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R2_AllocatorConstructors)
{
  // CONFORMANCE-ROW: memory:2
  AllocInt d;
  AllocInt c(d);
  AllocLong al;
  AllocInt x(al);
  CXX14_CONFORMANCE_CTOR(AllocInt, (d));
  CXX14_CONFORMANCE_TYPE(AllocInt);
  (void)c; (void)x;
}

// ---------------------------------------------------------------------------
// 3. allocator::address(reference / const_reference)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R3_AllocatorAddressMembers)
{
  // CONFORMANCE-ROW: memory:3
  CXX14_CONFORMANCE_MEMBER(AllocInt, int*, address, (int&) const);
  CXX14_CONFORMANCE_MEMBER(AllocInt, const int*, address, (const int&) const);
  AllocInt a;
  int v = 7;
  int* p = a.address(v);
  const int* cp = a.address(static_cast<const int&>(v));
  EXPECT_EQ(p, &v);
  EXPECT_EQ(cp, &v);
}

// ---------------------------------------------------------------------------
// 4. allocator::allocate(n) / deallocate(p, n)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R4_AllocateDeallocate)
{
  // CONFORMANCE-ROW: memory:4
  typedef int* (AllocInt::*allocate_t)(std::size_t, const void*);
  typedef void (AllocInt::*deallocate_t)(int*, std::size_t);
  allocate_t alloc_p = &AllocInt::allocate;
  deallocate_t dealloc_p = &AllocInt::deallocate;
  (void)alloc_p; (void)dealloc_p;
  CXX14_CONFORMANCE_TYPE(AllocInt);
  AllocInt a;
  int* p = a.allocate(3);
  ASSERT_TRUE(p != 0);
  a.deallocate(p, 3);
}

// ---------------------------------------------------------------------------
// 5. allocator::max_size()
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R5_MaxSize)
{
  // CONFORMANCE-ROW: memory:5
  CXX14_CONFORMANCE_MEMBER(AllocInt, std::size_t, max_size, () const);
  AllocInt a;
  std::size_t n = a.max_size();
  EXPECT_GT(n, static_cast<std::size_t>(0));
}

// ---------------------------------------------------------------------------
// 6. allocator::construct(p, const T&) / destroy(p)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R6_AllocatorConstructDestroyMembers)
{
  // CONFORMANCE-ROW: memory:6
  CXX14_CONFORMANCE_MEMBER(AllocInt, void, construct, (int*, const int&));
  CXX14_CONFORMANCE_MEMBER(AllocInt, void, destroy, (int*));
  AllocInt a;
  void* raw = ::operator new(sizeof(int));
  int* p = static_cast<int*>(raw);
  a.construct(p, 42);
  EXPECT_EQ(42, *p);
  a.destroy(p);
  ::operator delete(raw);
}

// ---------------------------------------------------------------------------
// 7. allocator 比较（同/跨 value_type）
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R7_AllocatorComparison)
{
  // CONFORMANCE-ROW: memory:7
  AllocInt a1;
  AllocInt a2;
  AllocLong l;
  bool same = (a1 == a2);
  bool diff = (a1 != a2);
  bool cross = (a1 == l);
  EXPECT_TRUE(same);
  EXPECT_FALSE(diff);
  EXPECT_TRUE(cross);
  CXX14_CONFORMANCE_TYPE(AllocInt);
}

// ---------------------------------------------------------------------------
// 8. propagate_on_container_move_assignment / is_always_equal 成员
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R8_PropagateAndAlwaysEqual)
{
  // CONFORMANCE-ROW: memory:8
  CXX14_CONFORMANCE_SAME(AllocInt::propagate_on_container_move_assignment,
                          cxx14::true_type);
  CXX14_CONFORMANCE_SAME(AllocInt::is_always_equal, cxx14::true_type);
  CXX14_CONFORMANCE_SAME(TraitsInt::propagate_on_container_move_assignment,
                          cxx14::true_type);
  CXX14_CONFORMANCE_TYPE(AllocInt);
}

// ---------------------------------------------------------------------------
// 9. allocator<void> 类型（无 allocate 成员）
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R9_VoidAllocatorTypes)
{
  // CONFORMANCE-ROW: memory:9
  CXX14_CONFORMANCE_SAME(AllocVoid::value_type, void);
  CXX14_CONFORMANCE_SAME(AllocVoid::pointer, void*);
  CXX14_CONFORMANCE_SAME(AllocVoid::const_pointer, const void*);
  CXX14_CONFORMANCE_SAME(AllocVoid::rebind<long>::other, cxx14::allocator<long>);
  CXX14_CONFORMANCE_SAME(AllocVoid::propagate_on_container_move_assignment,
                          cxx14::true_type);
  CXX14_CONFORMANCE_SAME(AllocVoid::is_always_equal, cxx14::true_type);
  CXX14_CONFORMANCE_TYPE(AllocVoid);
}

// ---------------------------------------------------------------------------
// 10. new_allocator<T> 全成员
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R10_NewAllocator)
{
  // CONFORMANCE-ROW: memory:10
  CXX14_CONFORMANCE_SAME(NewAllocInt::value_type, int);
  CXX14_CONFORMANCE_SAME(NewAllocInt::pointer, int*);
  CXX14_CONFORMANCE_SAME(NewAllocInt::size_type, std::size_t);
  CXX14_CONFORMANCE_SAME(NewAllocInt::rebind<long>::other,
                          cxx14::new_allocator<long>);
  CXX14_CONFORMANCE_MEMBER(NewAllocInt, int*, allocate, (std::size_t, const void*));
  CXX14_CONFORMANCE_MEMBER(NewAllocInt, void, deallocate, (int*, std::size_t));
  CXX14_CONFORMANCE_MEMBER(NewAllocInt, std::size_t, max_size, () const);
  CXX14_CONFORMANCE_MEMBER(NewAllocInt, int*, address, (int&) const);
  CXX14_CONFORMANCE_MEMBER(NewAllocInt, void, construct, (int*, const int&));
  CXX14_CONFORMANCE_MEMBER(NewAllocInt, void, destroy, (int*));
  CXX14_CONFORMANCE_SAME(NewAllocInt::propagate_on_container_move_assignment,
                          cxx14::true_type);
  NewAllocInt na;
  int* p = na.allocate(2);
  na.construct(p, 9);
  EXPECT_EQ(9, *p);
  na.destroy(p);
  na.deallocate(p, 2);
}

// ---------------------------------------------------------------------------
// 11. allocator_traits<A>::allocator_type / value_type
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R11_TraitsTypes)
{
  // CONFORMANCE-ROW: memory:11
  CXX14_CONFORMANCE_SAME(TraitsInt::allocator_type, AllocInt);
  CXX14_CONFORMANCE_SAME(TraitsInt::value_type, int);
  CXX14_CONFORMANCE_SAME(TraitsInt::pointer, int*);
  CXX14_CONFORMANCE_SAME(TraitsInt::const_pointer, const int*);
  CXX14_CONFORMANCE_SAME(TraitsInt::void_pointer, void*);
  CXX14_CONFORMANCE_SAME(TraitsInt::const_void_pointer, const void*);
  CXX14_CONFORMANCE_SAME(TraitsInt::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(TraitsInt::size_type, std::size_t);
  CXX14_CONFORMANCE_TYPE(TraitsInt);
}

// ---------------------------------------------------------------------------
// 12. allocator_traits 传播 traits（pocca/pocma/pocs）
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R12_TraitsPropagateTypes)
{
  // CONFORMANCE-ROW: memory:12
  CXX14_CONFORMANCE_SAME(TraitsInt::propagate_on_container_copy_assignment,
                          cxx14::false_type);
  CXX14_CONFORMANCE_SAME(TraitsInt::propagate_on_container_move_assignment,
                          cxx14::true_type);
  CXX14_CONFORMANCE_SAME(TraitsInt::propagate_on_container_swap,
                          cxx14::false_type);
  CXX14_CONFORMANCE_TYPE(TraitsInt);
}

// ---------------------------------------------------------------------------
// 13. allocator_traits 传播 traits 覆写（自定义成员透传）
// ---------------------------------------------------------------------------
namespace
{
struct PoccaAlloc
{
  typedef int value_type;
  typedef int* pointer;
  typedef cxx14::true_type propagate_on_container_copy_assignment;
  typedef cxx14::true_type propagate_on_container_swap;
  int* allocate(std::size_t __n) { return static_cast<int*>(::operator new(__n * sizeof(int))); }
  void deallocate(int* __p, std::size_t) { ::operator delete(__p); }
};
} // namespace

TEST(ApiConformanceMemory, R13_TraitsPropagateOverrides)
{
  // CONFORMANCE-ROW: memory:13
  CXX14_CONFORMANCE_SAME(cxx14::allocator_traits<PoccaAlloc>::
                             propagate_on_container_copy_assignment,
                         cxx14::true_type);
  CXX14_CONFORMANCE_SAME(cxx14::allocator_traits<PoccaAlloc>::
                             propagate_on_container_swap,
                         cxx14::true_type);
  CXX14_CONFORMANCE_TYPE(cxx14::allocator_traits<PoccaAlloc>);
}

// ---------------------------------------------------------------------------
// 14. allocator_traits<A>::is_always_equal
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R14_TraitsIsAlwaysEqual)
{
  // CONFORMANCE-ROW: memory:14
  CXX14_CONFORMANCE_SAME(TraitsInt::is_always_equal, cxx14::true_type);
  CXX14_CONFORMANCE_TYPE(TraitsInt);
}

// ---------------------------------------------------------------------------
// 15. allocator_traits<A>::rebind_traits<U>
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R15_TraitsRebindTraits)
{
  // CONFORMANCE-ROW: memory:15
  typedef TraitsInt::rebind_traits<long> Rebound;
  CXX14_CONFORMANCE_SAME(Rebound::allocator_type, cxx14::allocator<long>);
  CXX14_CONFORMANCE_SAME(Rebound::value_type, long);
  CXX14_CONFORMANCE_TYPE(Rebound);
}

// ---------------------------------------------------------------------------
// 16. allocator_traits<A>::allocate(a, n) / deallocate(a, p, n)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R16_TraitsAllocateDeallocate)
{
  // CONFORMANCE-ROW: memory:16
  typedef TraitsInt::pointer (*alloc_t)(AllocInt&, std::size_t);
  typedef void (*dealloc_t)(AllocInt&, TraitsInt::pointer, std::size_t);
  alloc_t ap = &TraitsInt::allocate;
  dealloc_t dp = &TraitsInt::deallocate;
  (void)ap; (void)dp;
  CXX14_CONFORMANCE_TYPE(TraitsInt);
  AllocInt a;
  int* p = TraitsInt::allocate(a, 2);
  TraitsInt::deallocate(a, p, 2);
}

// ---------------------------------------------------------------------------
// 17. allocator_traits<A>::allocate(a, n, hint)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R17_TraitsAllocateHint)
{
  // CONFORMANCE-ROW: memory:17
  typedef TraitsInt::pointer (*alloc_hint_t)(AllocInt&, std::size_t,
                                             TraitsInt::const_void_pointer);
  alloc_hint_t hp = &TraitsInt::allocate;
  (void)hp;
  CXX14_CONFORMANCE_TYPE(TraitsInt);
  AllocInt a;
  int* p = TraitsInt::allocate(a, 2, static_cast<const void*>(0));
  TraitsInt::deallocate(a, p, 2);
}

// ---------------------------------------------------------------------------
// 19. allocator_traits<A>::max_size(a)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R19_TraitsMaxSize)
{
  // CONFORMANCE-ROW: memory:19
  typedef std::size_t (*max_size_t)(const AllocInt&);
  max_size_t mp = &TraitsInt::max_size;
  (void)mp;
  CXX14_CONFORMANCE_TYPE(TraitsInt);
  AllocInt a;
  EXPECT_GT(TraitsInt::max_size(a), static_cast<std::size_t>(0));
}

// ---------------------------------------------------------------------------
// 20. allocator_traits<A>::select_on_container_copy_construction(a)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R20_TraitsSelectOnCopy)
{
  // CONFORMANCE-ROW: memory:20
  typedef AllocInt (*select_t)(const AllocInt&);
  select_t sp = &TraitsInt::select_on_container_copy_construction;
  (void)sp;
  CXX14_CONFORMANCE_TYPE(TraitsInt);
  AllocInt a;
  AllocInt b = TraitsInt::select_on_container_copy_construction(a);
  (void)b;
}

// ---------------------------------------------------------------------------
// 21. allocator_traits<A>::construct(a, p, args.../destroy(a, p)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R21_TraitsConstructDestroyArities)
{
  // CONFORMANCE-ROW: memory:21
  CXX14_CONFORMANCE_TYPE(TraitsInt);
  typedef void (*c0_t)(AllocInt&, int*);
  typedef void (*c1_t)(AllocInt&, CtorInt*, const int&);
  typedef void (*c2_t)(AllocInt&, CtorInt*, const int&, const int&);
  typedef void (*c3_t)(AllocInt&, CtorInt*, const int&, const int&, const int&);
  typedef void (*d_t)(AllocInt&, CtorInt*);
  c0_t c0 = &TraitsInt::construct<int>;
  c1_t c1 = &TraitsInt::construct<CtorInt, int>;
  c2_t c2 = &TraitsInt::construct<CtorInt, int, int>;
  c3_t c3 = &TraitsInt::construct<CtorInt, int, int, int>;
  d_t dp = &TraitsInt::destroy<CtorInt>;
  (void)c0; (void)c1; (void)c2; (void)c3; (void)dp;
  AllocInt a;
  CtorInt* p = static_cast<CtorInt*>(::operator new(sizeof(CtorInt)));
  TraitsInt::construct(a, p, 5);
  EXPECT_EQ(5, p->v);
  TraitsInt::destroy(a, p);
  ::operator delete(p);
}

// ---------------------------------------------------------------------------
// 22. allocator_traits<A>::rebind_traits<U> 结果可用（rebind 语义）
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R22_TraitsRebindUsable)
{
  // CONFORMANCE-ROW: memory:22
  typedef TraitsInt::rebind_traits<long> Rebound;
  CXX14_CONFORMANCE_SAME(Rebound::value_type, long);
  Rebound::allocator_type ra;            // 非依上下文：C++98 不得用 typename
  Rebound::pointer p = Rebound::allocate(ra, 1);
  Rebound::deallocate(ra, p, 1);
  CXX14_CONFORMANCE_TYPE(Rebound);
}

// ---------------------------------------------------------------------------
// 23. cxx14::__alloc_rebind<A,U>::type
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R23_PublicRebindAlias)
{
  // CONFORMANCE-ROW: memory:23
  typedef cxx14::__alloc_rebind<AllocInt, long>::type ReboundLong;
  CXX14_CONFORMANCE_SAME(ReboundLong, cxx14::allocator<long>);
  CXX14_CONFORMANCE_TYPE(ReboundLong);
}

// ---------------------------------------------------------------------------
// 24. cxx14::__alloc_traits<A> / __alloc_rebind_traits<A,U>
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R24_PublicTraitsAliases)
{
  // CONFORMANCE-ROW: memory:24
  CXX14_CONFORMANCE_SAME(cxx14::__alloc_traits<AllocInt>::value_type, int);
  typedef cxx14::__alloc_rebind_traits<AllocInt, long> RebindTraitsLong;
  CXX14_CONFORMANCE_SAME(RebindTraitsLong::value_type, long);
  CXX14_CONFORMANCE_TYPE(cxx14::__alloc_traits<AllocInt>);
}

// ---------------------------------------------------------------------------
// 25. pointer_traits<P> 全成员（花式指针 + 内建指针）
// ---------------------------------------------------------------------------
namespace
{
struct FancyPtr
{
  int* raw;
  typedef int element_type;
  typedef std::ptrdiff_t difference_type;
  template<class U> struct rebind { typedef FancyPtr other; };
  static FancyPtr pointer_to(int& __r) { FancyPtr p; p.raw = &__r; return p; }
};
} // namespace

TEST(ApiConformanceMemory, R25_PointerTraitsMembers)
{
  // CONFORMANCE-ROW: memory:25
  typedef cxx14::pointer_traits<FancyPtr> FP;
  CXX14_CONFORMANCE_SAME(FP::pointer, FancyPtr);
  CXX14_CONFORMANCE_SAME(FP::element_type, int);
  CXX14_CONFORMANCE_SAME(FP::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(FP::rebind<long>::other, FancyPtr);
  int v = 3;
  FancyPtr p = FP::pointer_to(v);
  EXPECT_EQ(&v, p.raw);
  CXX14_CONFORMANCE_TYPE(FP);
}

// ---------------------------------------------------------------------------
// 26. pointer_traits<T*> 偏特化
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R26_PointerTraitsBuiltin)
{
  // CONFORMANCE-ROW: memory:26
  CXX14_CONFORMANCE_SAME(PtrTraitsInt::pointer, int*);
  CXX14_CONFORMANCE_SAME(PtrTraitsInt::element_type, int);
  CXX14_CONFORMANCE_SAME(PtrTraitsInt::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(PtrTraitsInt::rebind<long>::other, long*);
  int v = 4;
  int* p = PtrTraitsInt::pointer_to(v);
  EXPECT_EQ(&v, p);
  CXX14_CONFORMANCE_TYPE(PtrTraitsInt);
}

// ---------------------------------------------------------------------------
// 27. pointer_traits<const T*> / cv 组合
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R27_PointerTraitsConst)
{
  // CONFORMANCE-ROW: memory:27
  typedef cxx14::pointer_traits<const int*> CP;
  CXX14_CONFORMANCE_SAME(CP::pointer, const int*);
  CXX14_CONFORMANCE_SAME(CP::element_type, const int);
  CXX14_CONFORMANCE_SAME(CP::difference_type, std::ptrdiff_t);
  CXX14_CONFORMANCE_SAME(CP::rebind<long>::other, long*);
  CXX14_CONFORMANCE_TYPE(CP);
}

// ---------------------------------------------------------------------------
// 28. pointer_traits 无 element_type 模板指针的 C++98 边界（K3）
// ---------------------------------------------------------------------------
namespace
{
template<class T, class U = int>
struct TemplatePtr
{
  T* p;
};
} // namespace

TEST(ApiConformanceMemory, R28_PointerTraitsTemplateBoundary)
{
  // CONFORMANCE-ROW: memory:28
  typedef cxx14::pointer_traits<TemplatePtr<int> > TP;
  CXX14_CONFORMANCE_TYPE(TP);
  CXX14_CONFORMANCE_SAME(TP::pointer, TemplatePtr<int>);
  /* K3：element_type 不是首模板实参 int，仍须是可实例化类型（内部占位）。 */
  TP::element_type* ep = 0;
  (void)ep;
}

// ---------------------------------------------------------------------------
// 29. cxx14::__ptr_rebind<P,T>::type
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R29_PtrRebindAlias)
{
  // CONFORMANCE-ROW: memory:29
  typedef cxx14::__ptr_rebind<int*, long>::type PtrRebindLong;
  typedef cxx14::__ptr_rebind<FancyPtr, long>::type FancyRebindLong;
  CXX14_CONFORMANCE_SAME(PtrRebindLong, long*);
  CXX14_CONFORMANCE_TYPE(FancyRebindLong);
}

// ---------------------------------------------------------------------------
// 30. cxx14::align(alignment, size, void*&, size_t&)
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R30_Align)
{
  // CONFORMANCE-ROW: memory:30
  typedef void* (*align_t)(std::size_t, std::size_t, void*&, std::size_t&);
  align_t ap = &cxx14::align;
  (void)ap;
  CXX14_CONFORMANCE_TYPE(std::size_t);
  void* buf = ::operator new(64);
  void* ptr = buf;
  std::size_t space = 64;
  void* r = cxx14::align(8, 8, ptr, space);
  EXPECT_EQ(r, ptr);
  ::operator delete(buf);
}

// ---------------------------------------------------------------------------
// 31. cxx14::addressof(T&)
// ---------------------------------------------------------------------------
namespace
{
struct EvilAddress
{
  int v;
  EvilAddress* operator&() { return 0; }
};
} // namespace

TEST(ApiConformanceMemory, R31_Addressof)
{
  // CONFORMANCE-ROW: memory:31
  typedef EvilAddress* (*addr_t)(EvilAddress&);
  addr_t ap = &cxx14::addressof;
  (void)ap;
  CXX14_CONFORMANCE_TYPE(EvilAddress);
  EvilAddress e;
  e.v = 1;
  EvilAddress* p = cxx14::addressof(e);
  EXPECT_TRUE(p != 0);
  EXPECT_EQ(1, p->v);
}

// ---------------------------------------------------------------------------
// 32. uninitialized_copy
// ---------------------------------------------------------------------------
namespace
{
struct Counted
{
  static int ctor;
  static int dtor;
  int v;
  Counted() : v(0) { ++ctor; }
  Counted(int __v) : v(__v) { ++ctor; }
  Counted(const Counted& __r) : v(__r.v) { ++ctor; }
  ~Counted() { ++dtor; }
};
int Counted::ctor = 0;
int Counted::dtor = 0;
} // namespace

TEST(ApiConformanceMemory, R32_UninitializedCopy)
{
  // CONFORMANCE-ROW: memory:32
  typedef Counted* (*copy_t)(const Counted*, const Counted*, Counted*);
  copy_t cp = &cxx14::uninitialized_copy<const Counted*, Counted*>;
  (void)cp;
  CXX14_CONFORMANCE_TYPE(std::size_t);
  Counted src[3];
  src[0].v = 1; src[1].v = 2; src[2].v = 3;
  Counted* dst = static_cast<Counted*>(::operator new(sizeof(Counted) * 3));
  Counted* end = cxx14::uninitialized_copy(src, src + 3, dst);
  EXPECT_EQ(dst + 3, end);
  EXPECT_EQ(2, dst[1].v);
  cxx14::destroy(dst, dst + 3);
  ::operator delete(dst);
}

// ---------------------------------------------------------------------------
// 33. uninitialized_copy_n
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R33_UninitializedCopyN)
{
  // CONFORMANCE-ROW: memory:33
  typedef Counted* (*copy_n_t)(const Counted*, std::size_t, Counted*);
  copy_n_t cp = &cxx14::uninitialized_copy_n<const Counted*, std::size_t,
                                              Counted*>;
  (void)cp;
  CXX14_CONFORMANCE_TYPE(std::size_t);
  Counted src[2];
  src[0].v = 7; src[1].v = 8;
  Counted* dst = static_cast<Counted*>(::operator new(sizeof(Counted) * 2));
  Counted* end = cxx14::uninitialized_copy_n(src, 2, dst);
  EXPECT_EQ(dst + 2, end);
  EXPECT_EQ(8, dst[1].v);
  cxx14::destroy(dst, dst + 2);
  ::operator delete(dst);
}

// ---------------------------------------------------------------------------
// 34. uninitialized_fill
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R34_UninitializedFill)
{
  // CONFORMANCE-ROW: memory:34
  typedef void (*fill_t)(Counted*, Counted*, const Counted&);
  fill_t fp = &cxx14::uninitialized_fill<Counted*, Counted>;
  (void)fp;
  CXX14_CONFORMANCE_TYPE(std::size_t);
  Counted v(9);
  Counted* dst = static_cast<Counted*>(::operator new(sizeof(Counted) * 2));
  cxx14::uninitialized_fill(dst, dst + 2, v);
  EXPECT_EQ(9, dst[0].v);
  EXPECT_EQ(9, dst[1].v);
  cxx14::destroy(dst, dst + 2);
  ::operator delete(dst);
}

// ---------------------------------------------------------------------------
// 35. uninitialized_fill_n
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R35_UninitializedFillN)
{
  // CONFORMANCE-ROW: memory:35
  typedef Counted* (*fill_n_t)(Counted*, std::size_t, const Counted&);
  fill_n_t fp = &cxx14::uninitialized_fill_n<Counted*, std::size_t, Counted>;
  (void)fp;
  CXX14_CONFORMANCE_TYPE(std::size_t);
  Counted v(11);
  Counted* dst = static_cast<Counted*>(::operator new(sizeof(Counted) * 3));
  Counted* end = cxx14::uninitialized_fill_n(dst, 3, v);
  EXPECT_EQ(dst + 3, end);
  EXPECT_EQ(11, dst[2].v);
  cxx14::destroy(dst, dst + 3);
  ::operator delete(dst);
}

// ---------------------------------------------------------------------------
// 36. uninitialized_default_n
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R36_UninitializedDefaultN)
{
  // CONFORMANCE-ROW: memory:36
  typedef Counted* (*def_n_t)(Counted*, std::size_t);
  def_n_t dp = &cxx14::uninitialized_default_n<Counted*, std::size_t>;
  (void)dp;
  CXX14_CONFORMANCE_TYPE(std::size_t);
  Counted* dst = static_cast<Counted*>(::operator new(sizeof(Counted) * 2));
  Counted* end = cxx14::uninitialized_default_n(dst, 2);
  EXPECT_EQ(dst + 2, end);
  cxx14::destroy(dst, dst + 2);
  ::operator delete(dst);
}

// ---------------------------------------------------------------------------
// 37. destroy / destroy_n
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R37_DestroyRangeAndN)
{
  // CONFORMANCE-ROW: memory:37
  typedef void (*destroy_t)(Counted*, Counted*);
  typedef Counted* (*destroy_n_t)(Counted*, std::size_t);
  destroy_t dp = &cxx14::destroy<Counted*>;
  destroy_n_t dnp = &cxx14::destroy_n<Counted*, std::size_t>;
  (void)dp; (void)dnp;
  CXX14_CONFORMANCE_TYPE(std::size_t);
  CXX14_CONFORMANCE_TYPE(std::size_t);
  Counted* dst = static_cast<Counted*>(::operator new(sizeof(Counted) * 2));
  cxx14::uninitialized_default_n(dst, 2);
  Counted* end = cxx14::destroy_n(dst, 2);
  EXPECT_EQ(dst + 2, end);
  ::operator delete(dst);
}

// ---------------------------------------------------------------------------
// 38. uses_allocator<T, Alloc>
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R38_UsesAllocator)
{
  // CONFORMANCE-ROW: memory:38
  typedef cxx14::uses_allocator<UsesAlloc, AllocInt> UsesAllocTrue;
  typedef cxx14::uses_allocator<int, AllocInt> UsesAllocFalse;
  /* 语义行：traits 是派生 integral_constant 的类（非 true_type 别名），
     类型层面锁定 value_type 与可实例化，值在下方断言。 */
  CXX14_CONFORMANCE_SAME(UsesAllocTrue::value_type, bool);
  CXX14_CONFORMANCE_SAME(UsesAllocFalse::value_type, bool);
  CXX14_CONFORMANCE_TYPE(UsesAllocTrue);
  EXPECT_TRUE((cxx14::uses_allocator<UsesAlloc, AllocInt>::value));
  EXPECT_FALSE((cxx14::uses_allocator<int, AllocInt>::value));
}

// ---------------------------------------------------------------------------
// 39. allocator_arg_t / allocator_arg
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R39_AllocatorArgTag)
{
  // CONFORMANCE-ROW: memory:39
  CXX14_CONFORMANCE_TYPE(cxx14::allocator_arg_t);
  CXX14_CONFORMANCE_TYPE(cxx14::allocator_arg_t);
  const cxx14::allocator_arg_t& tag = cxx14::allocator_arg;
  (void)tag;

}

// ---------------------------------------------------------------------------
// 40. cxx14::memory:: 命名空间别名
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R40_MemoryNamespaceAliases)
{
  // CONFORMANCE-ROW: memory:40
  CXX14_CONFORMANCE_SAME(cxx14::memory::allocator<int>, cxx14::allocator<int>);
  CXX14_CONFORMANCE_SAME(cxx14::memory::new_allocator<int>,
                          cxx14::new_allocator<int>);
  typedef cxx14::memory::allocator_traits<cxx14::memory::allocator<int> >
      MemTraitsAlias;
  typedef cxx14::memory::uses_allocator<int, cxx14::allocator<int> >
      MemUsesAlias;
  typedef cxx14::memory::__alloc_rebind<cxx14::allocator<int>, long>::type
      MemRebindLong;
  CXX14_CONFORMANCE_SAME(MemTraitsAlias,
                          cxx14::allocator_traits<cxx14::allocator<int> >);
  typedef cxx14::uses_allocator<int, cxx14::allocator<int> > UsesIntAlloc;
  CXX14_CONFORMANCE_SAME(MemUsesAlias, UsesIntAlloc);
  CXX14_CONFORMANCE_TYPE(cxx14::memory::allocator_arg_t);
  CXX14_CONFORMANCE_TYPE(MemRebindLong);
}

// ---------------------------------------------------------------------------
// 41. default_delete / make_unique 经 memory.hpp 可达
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R41_DefaultDeleteAndMakeUniqueReachable)
{
  // CONFORMANCE-ROW: memory:41
  CXX14_CONFORMANCE_TYPE(cxx14::default_delete<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::default_delete<int[]>);
  CXX14_CONFORMANCE_TYPE(cxx14::unique_ptr<int>);
  cxx14::unique_ptr<int> u(cxx14::make_unique<int>(12));
  EXPECT_EQ(12, *u);
}

// ---------------------------------------------------------------------------
// 42. 聚合头自足性
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R42_AggregationHeaderWorks)
{
  // CONFORMANCE-ROW: memory:42
  CXX14_CONFORMANCE_TYPE(AllocInt);
  CXX14_CONFORMANCE_TYPE(TraitsInt);
  CXX14_CONFORMANCE_TYPE(PtrTraitsInt);
  AllocInt a;
  int* p = a.allocate(1);
  a.deallocate(p, 1);
}

// ---------------------------------------------------------------------------
// 44. 被禁止/无效用法（约束）：allocator<void>::allocate 不存在等
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R44_ConstraintsPositiveSide)
{
  // CONFORMANCE-ROW: memory:44
  /* 约束行的正向侧：合法的 traits/rebind 面可用；被禁止面由负向用例锁定。 */
  typedef cxx14::__alloc_rebind<AllocInt, long>::type ConstraintRebound;
  CXX14_CONFORMANCE_TYPE(cxx14::allocator_traits<AllocInt>);
  CXX14_CONFORMANCE_SAME(ConstraintRebound, cxx14::allocator<long>);
  CXX14_CONFORMANCE_SAME(AllocVoid::rebind<int>::other, cxx14::allocator<int>);
}

// ---------------------------------------------------------------------------
// 45. pointer_safety / get_pointer_safety / declare_* / undeclare_*
// ---------------------------------------------------------------------------
TEST(ApiConformanceMemory, R45_PointerSafety)
{
  // CONFORMANCE-ROW: memory:45
  CXX14_CONFORMANCE_TYPE(cxx14::pointer_safety);
  cxx14::pointer_safety ps = cxx14::get_pointer_safety();
  EXPECT_TRUE(ps == cxx14::pointer_safety::relaxed);
  int obj = 0;
  cxx14::declare_reachable(&obj);
  int* back = cxx14::undeclare_reachable(&obj);
  EXPECT_EQ(&obj, back);
  char buf[4] = { 0, 0, 0, 0 };
  cxx14::declare_no_pointers(buf, sizeof(buf));
  cxx14::undeclare_no_pointers(buf, sizeof(buf));
}
