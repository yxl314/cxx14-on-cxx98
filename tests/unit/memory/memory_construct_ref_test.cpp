// memory 模块：allocator_traits::construct 的引用保真回归（HUNT-MEMORY-REF-001）
// 以及 make_shared / allocate_shared 的 1 元非 const 左值引用转发。
//
// 背景（task-32 狩猎 P2，task-33 修复）：
//   C++14 [allocator.traits.members]/5 的 construct 按完美转发把实参交给目标
//   构造函数；C++98 载体若统一用 `const _A1&` 形参，非 const 左值引用会被剥掉，
//   目标构造函数形参为 `T(int&)` / `T(volatile int&)` 时编译失败（std::
//   allocator_traits 正常）。同根因使 make_shared<T>(x) / allocate_shared<T>(a,x)
//   对这类 T 编译失败。
//
// 修复口径：
//   * allocator_traits::construct 1~8 元：增加 `_A1&...` 保引用重载（A 类真修）；
//   * make_shared / allocate_shared 的 **1 元**裸非 const 左值：经 _Ref_arg
//     解包机制转发（与 ref/cref 同一机制）；2~8 元为 C++98 载体边界（B 类，
//     见 docs/test-contract/memory.md #21 与 smart_ptr 契约）。
#include <cxx14/memory/memory.hpp>

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <gtest/gtest.h>

#include <cstring>
#include <string>

namespace
{

// 目标构造函数只接受非 const 左值引用：const& 载体无法绑定。
struct TakesIntRef
{
  explicit TakesIntRef(int& __v) : r(__v) { }
  int& r;
};

struct TakesVolatileIntRef
{
  explicit TakesVolatileIntRef(volatile int& __v) : r(__v) { }
  volatile int& r;
};

struct TakesTwoIntRefs
{
  TakesTwoIntRefs(int& __a, int& __b) : a(__a), b(__b) { }
  int& a;
  int& b;
};

struct TakesMixedRefs
{
  TakesMixedRefs(int& __a, const int& __b) : a(__a), b(__b) { }
  int& a;
  const int& b;
};

struct TakesConstRef
{
  explicit TakesConstRef(const int& __v) : v(__v) { }
  int v;
};

} // namespace

// ---------------------------------------------------------------------------
// allocator_traits::construct 保引用（1/2 元、volatile、混合 const）
// ---------------------------------------------------------------------------
TEST(MemoryConstructRef, TraitsPreservesNonConstLvalueRef)
{
  int x = 7;
  cxx14::allocator<TakesIntRef> a;
  TakesIntRef* p = a.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<TakesIntRef> >::construct(a, p, x);
  EXPECT_EQ(&x, &p->r);
  cxx14::allocator_traits<cxx14::allocator<TakesIntRef> >::destroy(a, p);
  a.deallocate(p, 1);
}

TEST(MemoryConstructRef, TraitsPreservesVolatileLvalueRef)
{
  volatile int vx = 9;
  cxx14::allocator<TakesVolatileIntRef> a;
  TakesVolatileIntRef* p = a.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<TakesVolatileIntRef> >::construct(
      a, p, vx);
  EXPECT_TRUE(&vx == &p->r);
  cxx14::allocator_traits<cxx14::allocator<TakesVolatileIntRef> >::destroy(
      a, p);
  a.deallocate(p, 1);
}

TEST(MemoryConstructRef, TraitsPreservesTwoLvalueRefs)
{
  int x = 1;
  int y = 2;
  cxx14::allocator<TakesTwoIntRefs> a;
  TakesTwoIntRefs* p = a.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<TakesTwoIntRefs> >::construct(
      a, p, x, y);
  EXPECT_EQ(&x, &p->a);
  EXPECT_EQ(&y, &p->b);
  cxx14::allocator_traits<cxx14::allocator<TakesTwoIntRefs> >::destroy(a, p);
  a.deallocate(p, 1);
}

TEST(MemoryConstructRef, TraitsPreservesMixedRefAndConstRef)
{
  int x = 3;
  const int cy = 4;
  cxx14::allocator<TakesMixedRefs> a;
  TakesMixedRefs* p = a.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<TakesMixedRefs> >::construct(
      a, p, x, cy);
  EXPECT_EQ(&x, &p->a);
  EXPECT_EQ(&cy, &p->b);
  cxx14::allocator_traits<cxx14::allocator<TakesMixedRefs> >::destroy(a, p);
  a.deallocate(p, 1);
}

TEST(MemoryConstructRef, TraitsConstRefStillBindsConstRefCtor)
{
  int x = 5;
  cxx14::allocator<TakesConstRef> a;
  TakesConstRef* p = a.allocate(1);
  cxx14::allocator_traits<cxx14::allocator<TakesConstRef> >::construct(a, p, x);
  EXPECT_EQ(5, p->v);
  cxx14::allocator_traits<cxx14::allocator<TakesConstRef> >::destroy(a, p);
  a.deallocate(p, 1);
}

// ---------------------------------------------------------------------------
// make_shared / allocate_shared 1 元非 const 左值引用转发
// ---------------------------------------------------------------------------
TEST(MemoryConstructRef, MakeSharedForwardsNonConstLvalueRef)
{
  int x = 7;
  cxx14::shared_ptr<TakesIntRef> sp = cxx14::make_shared<TakesIntRef>(x);
  EXPECT_EQ(&x, &sp->r);
  x = 8; // 引用语义：改原对象可见
  EXPECT_EQ(8, sp->r);
}

TEST(MemoryConstructRef, MakeSharedForwardsVolatileLvalueRef)
{
  volatile int vx = 9;
  cxx14::shared_ptr<TakesVolatileIntRef> sp =
      cxx14::make_shared<TakesVolatileIntRef>(vx);
  EXPECT_TRUE(&vx == &sp->r);
}

TEST(MemoryConstructRef, AllocateSharedForwardsNonConstLvalueRef)
{
  int x = 11;
  cxx14::allocator<TakesIntRef> a;
  cxx14::shared_ptr<TakesIntRef> sp =
      cxx14::allocate_shared<TakesIntRef>(a, x);
  EXPECT_EQ(&x, &sp->r);
}

TEST(MemoryConstructRef, AllocateSharedForwardsVolatileLvalueRef)
{
  volatile int vx = 12;
  cxx14::allocator<TakesVolatileIntRef> a;
  cxx14::shared_ptr<TakesVolatileIntRef> sp =
      cxx14::allocate_shared<TakesVolatileIntRef>(a, vx);
  EXPECT_TRUE(&vx == &sp->r);
}

// ref()/cref() 既有解包路径回归（修复不得破坏 wrapper 左值/右值入口）
TEST(MemoryConstructRef, FactoryReferenceWrapperPathStillWorks)
{
  int x = 21;
  cxx14::shared_ptr<TakesIntRef> sp =
      cxx14::make_shared<TakesIntRef>(cxx14::ref(x));
  EXPECT_EQ(&x, &sp->r);
  cxx14::shared_ptr<TakesConstRef> cp =
      cxx14::make_shared<TakesConstRef>(cxx14::cref(x));
  EXPECT_EQ(21, cp->v);
}

// 常规单参工厂路径回归（值/const 左值/右值/字符串）
TEST(MemoryConstructRef, FactoryOrdinaryPathsStillWork)
{
  std::string s("hello");
  cxx14::shared_ptr<std::string> a = cxx14::make_shared<std::string>(s);
  cxx14::shared_ptr<std::string> b = cxx14::make_shared<std::string>(s.c_str());
  cxx14::shared_ptr<std::string> c =
      cxx14::make_shared<std::string>(std::string("tmp"));
  const std::string cs("cstr");
  cxx14::shared_ptr<std::string> d = cxx14::make_shared<std::string>(cs);
  EXPECT_EQ("hello", *a);
  EXPECT_EQ("hello", *b);
  EXPECT_EQ("tmp", *c);
  EXPECT_EQ("cstr", *d);

  cxx14::shared_ptr<int> pi = cxx14::make_shared<int>(42);
  EXPECT_EQ(42, *pi);
  cxx14::shared_ptr<int> pv = cxx14::make_shared<int>(0);
  EXPECT_EQ(0, *pv);
}
