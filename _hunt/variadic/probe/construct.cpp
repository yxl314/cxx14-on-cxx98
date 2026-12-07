// construct.cpp —— variadic::construct / in_place 运行时差分
// 参考侧（-std=c++14 -DREF_SIDE）：C++14 变参模板 + new T(args...)；
// 被测侧（-std=c++98 -I include）：cxx14::variadic::construct<T, typelist>。
#include <cstdio>
#include <cstddef>
#include <new>

#ifdef REF_SIDE
#include <tuple>
#include <utility>
namespace NS = std;
#define MOVE(x) std::move(x)
#define APPLY0(T) (new T())
#define APPLY1(T, a1) (new T(a1))
#define APPLY1T(T, A1, a1) (new T(a1))
#define APPLY2(T, a1, a2) (new T(a1, a2))
#define APPLY3(T, a1, a2, a3) (new T(a1, a2, a3))
#define APPLY4(T, a1, a2, a3, a4) (new T(a1, a2, a3, a4))
#define APPLY5(T, a1, a2, a3, a4, a5) (new T(a1, a2, a3, a4, a5))
#define APPLY6(T, a1, a2, a3, a4, a5, a6) (new T(a1, a2, a3, a4, a5, a6))
#define APPLY7(T, a1, a2, a3, a4, a5, a6, a7) (new T(a1, a2, a3, a4, a5, a6, a7))
#define APPLY8(T, a1, a2, a3, a4, a5, a6, a7, a8) \
  (new T(a1, a2, a3, a4, a5, a6, a7, a8))
#define IN_PLACE0(T, p) (::new (p) T())
#define IN_PLACE1(T, p, a1) (::new (p) T(a1))
#define IN_PLACE2(T, p, a1, a2) (::new (p) T(a1, a2))
#define IN_PLACE3(T, p, a1, a2, a3) (::new (p) T(a1, a2, a3))
#define IN_PLACE4(T, p, a1, a2, a3, a4) (::new (p) T(a1, a2, a3, a4))
#define IN_PLACE5(T, p, a1, a2, a3, a4, a5) (::new (p) T(a1, a2, a3, a4, a5))
#define IN_PLACE6(T, p, a1, a2, a3, a4, a5, a6) \
  (::new (p) T(a1, a2, a3, a4, a5, a6))
#define IN_PLACE7(T, p, a1, a2, a3, a4, a5, a6, a7) \
  (::new (p) T(a1, a2, a3, a4, a5, a6, a7))
#define IN_PLACE8(T, p, a1, a2, a3, a4, a5, a6, a7, a8) \
  (::new (p) T(a1, a2, a3, a4, a5, a6, a7, a8))
#else
#include <cxx14/cxx14.hpp>
namespace NS = cxx14;
#define MOVE(x) cxx14::move(x)
#define APPLY0(T) (NS::variadic::construct<T, NS::null_type>::apply())
#define APPLY1(T, a1)                                                          \
  (NS::variadic::construct<T, CXX14_TYPELIST_1(int)>::apply(a1))
#define APPLY1T(T, A1, a1)                                                     \
  (NS::variadic::construct<T, CXX14_TYPELIST_1(A1)>::apply(a1))
#define APPLY2(T, a1, a2)                                                      \
  (NS::variadic::construct<T, CXX14_TYPELIST_2(int, int)>::apply(a1, a2))
#define APPLY3(T, a1, a2, a3)                                                  \
  (NS::variadic::construct<T, CXX14_TYPELIST_3(int, int, int)>::apply(a1, a2,  \
                                                                       a3))
#define APPLY4(T, a1, a2, a3, a4)                                              \
  (NS::variadic::construct<T, CXX14_TYPELIST_4(int, int, int, int)>::apply(    \
      a1, a2, a3, a4))
#define APPLY5(T, a1, a2, a3, a4, a5)                                          \
  (NS::variadic::construct<T, CXX14_TYPELIST_5(int, int, int, int, int)>::    \
      apply(a1, a2, a3, a4, a5))
#define APPLY6(T, a1, a2, a3, a4, a5, a6)                                      \
  (NS::variadic::construct<T, CXX14_TYPELIST_6(int, int, int, int, int, int)> \
       ::apply(a1, a2, a3, a4, a5, a6))
#define APPLY7(T, a1, a2, a3, a4, a5, a6, a7)                                  \
  (NS::variadic::construct<                                                    \
      T, CXX14_TYPELIST_7(int, int, int, int, int, int, int)>::apply(          \
      a1, a2, a3, a4, a5, a6, a7))
#define APPLY8(T, a1, a2, a3, a4, a5, a6, a7, a8)                              \
  (NS::variadic::construct<                                                    \
      T, CXX14_TYPELIST_8(int, int, int, int, int, int, int, int)>::apply(     \
      a1, a2, a3, a4, a5, a6, a7, a8))
#define IN_PLACE0(T, p) (NS::variadic::construct<T, NS::null_type>::in_place(p))
#define IN_PLACE1(T, p, a1)                                                   \
  (NS::variadic::construct<T, CXX14_TYPELIST_1(int)>::in_place(p, a1))
#define IN_PLACE2(T, p, a1, a2)                                                \
  (NS::variadic::construct<T, CXX14_TYPELIST_2(int, int)>::in_place(p, a1, a2))
#define IN_PLACE3(T, p, a1, a2, a3)                                           \
  (NS::variadic::construct<T, CXX14_TYPELIST_3(int, int, int)>::in_place(     \
      p, a1, a2, a3))
#define IN_PLACE4(T, p, a1, a2, a3, a4)                                       \
  (NS::variadic::construct<T, CXX14_TYPELIST_4(int, int, int, int)>::in_place( \
      p, a1, a2, a3, a4))
#define IN_PLACE5(T, p, a1, a2, a3, a4, a5)                                   \
  (NS::variadic::construct<T, CXX14_TYPELIST_5(int, int, int, int, int)>::     \
      in_place(p, a1, a2, a3, a4, a5))
#define IN_PLACE6(T, p, a1, a2, a3, a4, a5, a6)                               \
  (NS::variadic::construct<                                                    \
      T, CXX14_TYPELIST_6(int, int, int, int, int, int)>::in_place(            \
      p, a1, a2, a3, a4, a5, a6))
#define IN_PLACE7(T, p, a1, a2, a3, a4, a5, a6, a7)                           \
  (NS::variadic::construct<                                                    \
      T, CXX14_TYPELIST_7(int, int, int, int, int, int, int)>::in_place(       \
      p, a1, a2, a3, a4, a5, a6, a7))
#define IN_PLACE8(T, p, a1, a2, a3, a4, a5, a6, a7, a8)                       \
  (NS::variadic::construct<                                                    \
      T, CXX14_TYPELIST_8(int, int, int, int, int, int, int, int)>::in_place(  \
      p, a1, a2, a3, a4, a5, a6, a7, a8))
#endif

static int g_fail = 0;
static void chk(const char *__tag, bool __ok)
{
  if (!__ok) ++g_fail;
  printf("%-46s %s\n", __tag, __ok ? "OK" : "FAIL");
}
static void out(const char *__tag, long __a, long __b)
{
  printf("%-46s a=%ld b=%ld\n", __tag, __a, __b);
}

struct Target
{
  static int calls;
  int arity;
  int sum;
  Target() : arity(0), sum(0) { ++calls; }
  explicit Target(int a1) : arity(1), sum(a1) { ++calls; }
  Target(int a1, int a2) : arity(2), sum(a1 + a2) { ++calls; }
  Target(int a1, int a2, int a3) : arity(3), sum(a1 + a2 + a3) { ++calls; }
  Target(int a1, int a2, int a3, int a4)
      : arity(4), sum(a1 + a2 + a3 + a4) { ++calls; }
  Target(int a1, int a2, int a3, int a4, int a5)
      : arity(5), sum(a1 + a2 + a3 + a4 + a5) { ++calls; }
  Target(int a1, int a2, int a3, int a4, int a5, int a6)
      : arity(6), sum(a1 + a2 + a3 + a4 + a5 + a6) { ++calls; }
  Target(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
      : arity(7), sum(a1 + a2 + a3 + a4 + a5 + a6 + a7) { ++calls; }
  Target(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
      : arity(8), sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8) { ++calls; }
};
int Target::calls = 0;

struct RefTarget
{
  int &r;
  RefTarget(int &__r) : r(__r) {}
};
struct ConstTarget
{
  int v;
  ConstTarget(const int &__v) : v(__v) {}
};
struct ArrayTarget
{
  char c;
  ArrayTarget(const char (&__a)[3]) : c(__a[0]) {}
};
struct FuncTarget
{
  int v;
  FuncTarget(int (*__f)()) : v(__f()) {}
};
struct MemPtrTarget
{
  int Target::*p;
  MemPtrTarget(int Target::*__p) : p(__p) {}
};
struct MoveTarget
{
  int v;
  explicit MoveTarget(int __x) : v(__x) {}
#ifdef REF_SIDE
  MoveTarget(MoveTarget &&__o) : v(__o.v) { __o.v = -1; }
#else
  MoveTarget(const NS::tag<MoveTarget> &__t)
      : v(__t.get().v)
  {
    __t.get().v = -1;
  }
#endif
};

static int func0() { return 42; }

union Storage
{
  char bytes[sizeof(Target)];
  void *p;
  long l;
  double d;
};

int main()
{
  // 0~8 元 apply
  {
    const int base = Target::calls;
    Target *p0 = APPLY0(Target);
    Target *p1 = APPLY1(Target, 1);
    Target *p2 = APPLY2(Target, 1, 2);
    Target *p3 = APPLY3(Target, 1, 2, 3);
    Target *p4 = APPLY4(Target, 1, 2, 3, 4);
    Target *p5 = APPLY5(Target, 1, 2, 3, 4, 5);
    Target *p6 = APPLY6(Target, 1, 2, 3, 4, 5, 6);
    Target *p7 = APPLY7(Target, 1, 2, 3, 4, 5, 6, 7);
    Target *p8 = APPLY8(Target, 1, 2, 3, 4, 5, 6, 7, 8);
    out("apply0", p0->arity, p0->sum);
    out("apply1", p1->arity, p1->sum);
    out("apply2", p2->arity, p2->sum);
    out("apply3", p3->arity, p3->sum);
    out("apply4", p4->arity, p4->sum);
    out("apply5", p5->arity, p5->sum);
    out("apply6", p6->arity, p6->sum);
    out("apply7", p7->arity, p7->sum);
    out("apply8", p8->arity, p8->sum);
    out("apply-calls", Target::calls - base, 0);
    delete p0;
    delete p1;
    delete p2;
    delete p3;
    delete p4;
    delete p5;
    delete p6;
    delete p7;
    delete p8;
  }
  // 0/4/8 元 in_place（placement new 地址与字段）
  {
    Storage store;
    Target *q0 = IN_PLACE0(Target, &store);
    chk("in_place0-addr", static_cast<void *>(q0) == static_cast<void *>(&store));
    out("in_place0", q0->arity, q0->sum);
    q0->~Target();
    Target *q4 = IN_PLACE4(Target, &store, 1, 2, 3, 4);
    chk("in_place4-addr", static_cast<void *>(q4) == static_cast<void *>(&store));
    out("in_place4", q4->arity, q4->sum);
    q4->~Target();
    Target *q8 = IN_PLACE8(Target, &store, 1, 2, 3, 4, 5, 6, 7, 8);
    chk("in_place8-addr", static_cast<void *>(q8) == static_cast<void *>(&store));
    out("in_place8", q8->arity, q8->sum);
    q8->~Target();
  }
  // 引用元素：写穿原对象
  {
    int x = 5;
#ifdef REF_SIDE
    RefTarget *r = new RefTarget(x);
#else
    RefTarget *r = NS::variadic::construct<
        RefTarget, NS::typelist<int &, NS::null_type> >::apply(x);
#endif
    r->r = 9;
    out("ref-element", x, 0);
    delete r;
  }
  // const 元素
  {
    const int c = 7;
#ifdef REF_SIDE
    ConstTarget *p = new ConstTarget(c);
#else
    ConstTarget *p = NS::variadic::construct<
        ConstTarget, NS::typelist<const int &, NS::null_type> >::apply(c);
#endif
    out("const-element", p->v, 0);
    delete p;
  }
  // 数组元素
  {
    char a[3] = {'z', 'y', 0};
#ifdef REF_SIDE
    ArrayTarget *p = new ArrayTarget(a);
#else
    ArrayTarget *p = NS::variadic::construct<
        ArrayTarget, NS::typelist<char[3], NS::null_type> >::apply(a);
#endif
    out("array-element", p->c, 0);
    delete p;
  }
  // 函数类型元素（按函数左值引用传递）
  {
#ifdef REF_SIDE
    FuncTarget *p = new FuncTarget(func0);
#else
    FuncTarget *p = NS::variadic::construct<
        FuncTarget, NS::typelist<int(), NS::null_type> >::apply(func0);
#endif
    out("function-element", p->v, 0);
    delete p;
  }
  // 成员指针元素
  {
    int Target::*mp = &Target::sum;
#ifdef REF_SIDE
    MemPtrTarget *p = new MemPtrTarget(mp);
#else
    MemPtrTarget *p = NS::variadic::construct<
        MemPtrTarget, NS::typelist<int Target::*, NS::null_type> >::apply(mp);
#endif
    chk("member-pointer", p->p == mp);
    delete p;
  }
  // tag 移动载体：源被搬空（契约 -1）
  {
    MoveTarget x(11);
    MoveTarget *p = APPLY1T(MoveTarget, MoveTarget, MOVE(x));
    out("tag-move", p->v, x.v);
    delete p;
  }
  // in_place 对齐：超对齐类型（long double）的存储必须满足 alignof
  {
    union LDStore
    {
      char bytes[sizeof(long double)];
      long double ld;
    };
    LDStore s;
    typedef long double LD;
    LD *p = ::new (static_cast<void *>(&s)) LD(1.5L);
    chk("in_place-alignment",
        reinterpret_cast<std::size_t>(p) % __alignof__(LD) == 0);
    p->~LD();
  }
  printf("SUMMARY fail=%d\n", g_fail);
  return g_fail ? 1 : 0;
}
