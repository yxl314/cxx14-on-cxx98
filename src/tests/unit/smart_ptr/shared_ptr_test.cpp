// ===========================================================================
// src/tests/unit/smart_ptr/shared_ptr_test.cpp
//
// cxx14::shared_ptr / weak_ptr（纯 C++98 改造版）自测 TU。
//
// 覆盖：
//   * 默认构造 / 裸指针构造 / 删除器构造 / 分配器构造；
//   * 拷贝构造、拷贝赋值、tag 移动构造、tag 移动赋值、reset、swap；
//   * use_count / unique；
//   * weak_ptr 的 lock / expired / use_count / 从 weak 构造 shared 抛
//   bad_weak_ptr；
//   * 循环引用（用 weak 打断）、enable_shared_from_this、aliasing 构造；
//   * static/dynamic/const_pointer_cast、get_deleter；
//   * make_shared（0~8 元参数）、allocate_shared（0~8 元 + 自定义 C++98
//   分配器）；
//   * owner_before / owner_less；
//   * shared_ptr_atomic 的原子自由函数；
//   * unique_ptr 的 4 处互操作模板（用主分支真实的 unique_ptr.hpp 验证）；
//   * 4 线程并发拷贝/析构，计数不漂移、析构恰好一次。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/unit/smart_ptr/shared_ptr_test.cpp -o /tmp/spt &&
//           /tmp/spt
// ===========================================================================

#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include <pthread.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <sstream>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

// ---------------------------------------------------------------------------
// 测试用类型
// ---------------------------------------------------------------------------
struct Counted
{
  static int constructed;
  static int destroyed;

  int v;

  explicit Counted(int __x = 0) : v(__x) { ++constructed; }
  Counted(const Counted &__o) : v(__o.v) { ++constructed; }
  ~Counted() { ++destroyed; }

  static int
  alive()
  {
    return constructed - destroyed;
  }
};

int Counted::constructed = 0;
int Counted::destroyed = 0;

// 有状态删除器（get_deleter 的类型必须完整、可比较 typeid）。
struct Del
{
  int *count;

  explicit Del(int *__c = 0) : count(__c) {}

  template <typename _U>
  void
  operator()(_U *__p) const
  {
    if (count != 0)
      ++*count;
    delete __p;
  }
};

// make_shared 多参数用。
struct Three
{
  int a;
  int b;
  int c;

  Three(int __a, int __b, int __c) : a(__a), b(__b), c(__c) {}
};

// 5~8 元构造目标：验证 make_shared/allocate_shared 的 4->8 元补齐
// （对应 GCC 6.4 的变参 make_shared；C++98 里是 0~8 元固定重载）。
struct Multi
{
  int sum;

  Multi(int __a1, int __a2, int __a3, int __a4, int __a5)
    : sum(__a1 + __a2 + __a3 + __a4 + __a5)
  {
  }
  Multi(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6)
    : sum(__a1 + __a2 + __a3 + __a4 + __a5 + __a6)
  {
  }
  Multi(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6, int __a7)
    : sum(__a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7)
  {
  }
  Multi(int __a1,
        int __a2,
        int __a3,
        int __a4,
        int __a5,
        int __a6,
        int __a7,
        int __a8)
    : sum(__a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8)
  {
  }
};

// 继承体系 + 虚析构（dynamic_pointer_cast 需要多态类型）。
struct Base
{
  int b;
  Base() : b(0) {}
  virtual ~Base() {}
};

struct Derived : Base
{
  int d;
  Derived() : d(0) {}
};

// enable_shared_from_this。
struct Self : cxx14::enable_shared_from_this<Self>
{
  int v;
  Self() : v(0) {}
};

// aliasing 构造用。
struct PairLike
{
  int first;
  int second;
  PairLike() : first(0), second(0) {}
};

// 循环引用用。
struct Node
{
  cxx14::shared_ptr<Node> next;
  cxx14::weak_ptr<Node> weak_next;
  int id;
  explicit Node(int __i) : id(__i) {}
};

// ---------------------------------------------------------------------------
// 自定义 C++98 分配器（验证 allocate_shared 的 rebind/allocate/deallocate
// 路径）
// ---------------------------------------------------------------------------
// 注意：shared_ptr 会把分配器 rebind 成“控制块类型”，不同 rebind 实例是不同
// 类型，故计数放在非模板的全局变量里，才能跨 rebind 统计。
static int g_alloc_count = 0;
static int g_dealloc_count = 0;

template <typename _Tp>
struct CountingAlloc
{
  typedef _Tp value_type;

  template <typename _Up>
  struct rebind
  {
    typedef CountingAlloc<_Up> other;
  };

  CountingAlloc() {}

  template <typename _Up>
  CountingAlloc(const CountingAlloc<_Up> &)
  {
  }

  _Tp *
  allocate(std::size_t __n)
  {
    ++g_alloc_count;
    return static_cast<_Tp *>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(_Tp *__p, std::size_t)
  {
    ++g_dealloc_count;
    ::operator delete(__p);
  }
};

// ---------------------------------------------------------------------------
// 1. 构造 / 引用计数 / 拷贝 / 移动 / reset / swap
// ---------------------------------------------------------------------------
TEST(SharedPtr, basic)
{
  cxx14::shared_ptr<int> empty;
  EXPECT_TRUE(empty.get() == 0);
  EXPECT_TRUE(empty.use_count() == 0);
  EXPECT_TRUE(!empty);
  EXPECT_TRUE(empty.use_count() != 1); // 原 EXPECT_TRUE(empty.unique() == false) 的等价改写

  cxx14::shared_ptr<int> p(new int(42));
  EXPECT_TRUE(p.get() != 0);
  EXPECT_TRUE(*p == 42);
  EXPECT_TRUE(p.use_count() == 1);
  EXPECT_TRUE(p.use_count() == 1);
  EXPECT_TRUE(!!p);

  // 拷贝构造 / 拷贝赋值 / 自赋值。
  cxx14::shared_ptr<int> q(p);
  EXPECT_TRUE(q.get() == p.get());
  EXPECT_TRUE(p.use_count() == 2);
  EXPECT_TRUE(p.use_count() != 1);

  cxx14::shared_ptr<int> r;
  r = p;
  EXPECT_TRUE(r.get() == p.get());
  EXPECT_TRUE(p.use_count() == 3);

  {
    cxx14::shared_ptr<int> &same = p;
    p = same; // self-assignment must not corrupt refcount
  }
  EXPECT_TRUE(p.use_count() == 3);

  r.reset();
  EXPECT_TRUE(r.get() == 0);
  EXPECT_TRUE(p.use_count() == 2);

  // tag 移动构造。
  cxx14::shared_ptr<int> moved(cxx14::move(q));
  EXPECT_TRUE(moved.get() != 0);
  EXPECT_TRUE(q.get() == 0);
  EXPECT_TRUE(q.use_count() == 0);
  EXPECT_TRUE(moved.use_count() == 2);

  // tag 移动赋值。
  cxx14::shared_ptr<int> moved2;
  moved2 = cxx14::move(moved);
  EXPECT_TRUE(moved.get() == 0);
  EXPECT_TRUE(moved2.get() == p.get());
  EXPECT_TRUE(moved2.use_count() == 2);

  // 成员 swap / 自由 swap。
  cxx14::shared_ptr<int> s1(new int(1));
  cxx14::shared_ptr<int> s2(new int(2));
  s1.swap(s2);
  EXPECT_TRUE(*s1 == 2 && *s2 == 1);
  swap(s1, s2);
  EXPECT_TRUE(*s1 == 1 && *s2 == 2);

  // reset 的三种形态。
  s1.reset(new int(3));
  EXPECT_TRUE(*s1 == 3 && s1.use_count() == 1);

  int del_count = 0;
  s1.reset(new int(4), Del(&del_count));
  EXPECT_TRUE(*s1 == 4);
  EXPECT_TRUE(del_count == 0);
  s1.reset();
  EXPECT_TRUE(del_count == 1);
  EXPECT_TRUE(s1.use_count() == 0);

  // shared_ptr<void>。
  cxx14::shared_ptr<void> pv(new int(7));
  EXPECT_TRUE(pv.get() != 0);
  EXPECT_TRUE(pv.use_count() == 1);
}

// ---------------------------------------------------------------------------
// 2. weak_ptr：lock / expired / use_count / bad_weak_ptr
// ---------------------------------------------------------------------------
TEST(SharedPtr, weak)
{
  cxx14::weak_ptr<int> we;
  EXPECT_TRUE(we.expired());
  EXPECT_TRUE(we.use_count() == 0);
  EXPECT_TRUE(we.lock().get() == 0);

  cxx14::shared_ptr<int> p(new int(5));
  cxx14::weak_ptr<int> w(p);
  EXPECT_TRUE(!w.expired());
  EXPECT_TRUE(w.use_count() == 1);

  {
    cxx14::shared_ptr<int> l = w.lock();
    EXPECT_TRUE(l.get() == p.get());
    EXPECT_TRUE(*l == 5);
    EXPECT_TRUE(p.use_count() == 2);
  }
  EXPECT_TRUE(p.use_count() == 1);

  // 从 weak 构造 shared：正常路径。
  cxx14::shared_ptr<int> from_weak(w);
  EXPECT_TRUE(from_weak.get() == p.get());
  EXPECT_TRUE(p.use_count() == 2);

  // 从 expired weak 构造 shared：必须抛 bad_weak_ptr。
  cxx14::weak_ptr<int> w2;
  {
    cxx14::shared_ptr<int> tmp(new int(9));
    w2 = tmp;
  }
  EXPECT_TRUE(w2.expired());
  bool threw = false;
  try
    {
      cxx14::shared_ptr<int> bad(w2);
      (void)bad;
    }
  catch (const cxx14::bad_weak_ptr &__e)
    {
      threw = true;
      EXPECT_TRUE(std::strcmp(__e.what(), "bad_weak_ptr") == 0);
    }
  EXPECT_TRUE(threw);

  // weak 的 tag 移动。
  cxx14::weak_ptr<int> w3(cxx14::move(w));
  EXPECT_TRUE(w.expired());
  EXPECT_TRUE(w.lock().get() == 0);
  EXPECT_TRUE(w3.lock().get() == p.get());

  // weak 的拷贝/赋值/swap/reset。
  cxx14::weak_ptr<int> w4(w3);
  EXPECT_TRUE(w4.use_count() == w3.use_count());
  w4.reset();
  EXPECT_TRUE(w4.expired());
  cxx14::weak_ptr<int> w5;
  w5 = p;
  EXPECT_TRUE(w5.lock().get() == p.get());
  w3.swap(w5);
  EXPECT_TRUE(w3.lock().get() == p.get());
  swap(w3, w5);
  EXPECT_TRUE(w5.lock().get() == p.get());
}

// ---------------------------------------------------------------------------
// 3. 循环引用 / enable_shared_from_this / aliasing
// ---------------------------------------------------------------------------
TEST(SharedPtr, cycle_and_esft)
{
  // 用 weak 打断循环：销毁后节点析构。
  cxx14::shared_ptr<Node> a(new Node(1));
  cxx14::shared_ptr<Node> b(new Node(2));
  a->next = b;      // a 持有 b 一个强引用
  b->weak_next = a; // b 只弱引用 a
  EXPECT_TRUE(a.use_count() == 1);
  EXPECT_TRUE(b.use_count() == 2);
  EXPECT_TRUE(!b->weak_next.expired());

  a.reset();
  EXPECT_TRUE(b->weak_next.expired());
  // a.reset() 析构 a 时会连带析构 a->next（一个指向 b 的 shared_ptr），
  // 所以 b 的强引用只剩外部那一个。
  EXPECT_TRUE(b.use_count() == 1);
  b.reset();

  // enable_shared_from_this：裸指针构造 + make_shared 构造两条路径。
  cxx14::shared_ptr<Self> sp(new Self);
  sp->v = 11;
  cxx14::shared_ptr<Self> sf = sp->shared_from_this();
  EXPECT_TRUE(sf.get() == sp.get());
  EXPECT_TRUE(sp.use_count() == 2);

  const cxx14::shared_ptr<Self> &csp = sp;
  cxx14::shared_ptr<const Self> csf = csp->shared_from_this();
  EXPECT_TRUE(csf.get() == sp.get());
  EXPECT_TRUE(sp.use_count() == 3);

  cxx14::shared_ptr<Self> sms = cxx14::make_shared<Self>();
  sms->v = 13;
  EXPECT_TRUE(sms->shared_from_this().get() == sms.get());

  // aliasing 构造：指向对象成员，但与父 shared_ptr 共享控制块。
  cxx14::shared_ptr<PairLike> pp(new PairLike);
  pp->first = 21;
  pp->second = 22;
  cxx14::shared_ptr<int> pfirst(pp, &pp->first);
  EXPECT_TRUE(pfirst.get() == &pp->first);
  EXPECT_TRUE(*pfirst == 21);
  EXPECT_TRUE(pp.use_count() == 2);
  EXPECT_TRUE(pfirst.use_count() == 2);
  // aliasing 出来的指针不参与 delete：pp 释放后 pfirst 才失效。
  pfirst.reset();
  EXPECT_TRUE(pp.use_count() == 1);
}

// ---------------------------------------------------------------------------
// 4. 转型 / get_deleter / 删除器
// ---------------------------------------------------------------------------
TEST(SharedPtr, casts_and_deleters)
{
  cxx14::shared_ptr<Derived> pd(new Derived);
  pd->d = 31;
  pd->b = 32;

  cxx14::shared_ptr<Base> pb(pd); // 隐式转换构造
  EXPECT_TRUE(pb.get() == static_cast<Base *>(pd.get()));
  EXPECT_TRUE(pd.use_count() == 2);

  cxx14::shared_ptr<Base> ps = cxx14::static_pointer_cast<Base>(pd);
  EXPECT_TRUE(ps.get() == static_cast<Base *>(pd.get()));

  cxx14::shared_ptr<Derived> pdc = cxx14::dynamic_pointer_cast<Derived>(pb);
  EXPECT_TRUE(pdc.get() == pd.get());
  EXPECT_TRUE(pd.use_count() == 4);

  cxx14::shared_ptr<Derived> pbad
    = cxx14::dynamic_pointer_cast<Derived>(cxx14::shared_ptr<Base>(new Base));
  EXPECT_TRUE(pbad.get() == 0);

  cxx14::shared_ptr<const int> pci(new int(33));
  cxx14::shared_ptr<int> pi = cxx14::const_pointer_cast<int>(pci);
  EXPECT_TRUE(*pi == 33);
  EXPECT_TRUE(pi.use_count() == 2);

  // 跨类型比较 / owner_before（GCC 用 common_type<_Tp1*, _Tp2*> 支持）。
  EXPECT_TRUE(pd.owner_before(pb) == pb.owner_before(pd));
  EXPECT_TRUE(pd == pb);
  EXPECT_TRUE(!(pd != pb));
  EXPECT_TRUE(pb <= pd && pd <= pb);
  cxx14::shared_ptr<Derived> pd_other(new Derived);
  EXPECT_TRUE((pb < pd_other) == !(pd_other < pb));
  EXPECT_TRUE(pb != pd_other);

  // 跨类型 tag 移动：shared_ptr<Derived> -> shared_ptr<Base>。
  cxx14::shared_ptr<Derived> md(new Derived);
  md->d = 41;
  cxx14::shared_ptr<Base> mb(cxx14::move(md));
  EXPECT_TRUE(md.get() == 0);
  EXPECT_TRUE(mb.get() != 0);
  EXPECT_TRUE(static_cast<Derived *>(mb.get())->d == 41);
  cxx14::shared_ptr<Derived> md2(new Derived);
  md2->d = 42;
  cxx14::shared_ptr<Base> mb2;
  mb2 = cxx14::move(md2);
  EXPECT_TRUE(md2.get() == 0);
  EXPECT_TRUE(static_cast<Derived *>(mb2.get())->d == 42);

  // 跨类型拷贝（派生 -> 基类）与 const 化。
  cxx14::shared_ptr<Derived> md3(new Derived);
  cxx14::shared_ptr<Base> mb3(md3);
  cxx14::shared_ptr<const Base> mcb(mb3);
  EXPECT_TRUE(mcb.get() == mb3.get());
  EXPECT_TRUE(mb3.use_count() == 3);

  // weak_ptr 跨类型 tag 移动。
  cxx14::weak_ptr<Derived> wd = md3;
  cxx14::weak_ptr<Base> wb(cxx14::move(wd));
  EXPECT_TRUE(wd.expired());
  EXPECT_TRUE(wb.lock().get() == mb3.get());

  // shared_ptr<void> 转换。
  cxx14::shared_ptr<Derived> md4(new Derived);
  cxx14::shared_ptr<void> pv = md4;
  EXPECT_TRUE(pv.get() == md4.get());
  EXPECT_TRUE(md4.use_count() == 2);
  cxx14::shared_ptr<Derived> md5 = cxx14::static_pointer_cast<Derived>(
    cxx14::static_pointer_cast<void>(md4));
  EXPECT_TRUE(md5.get() == md4.get());

  // 带删除器构造 + get_deleter。
  int del_count = 0;
  {
    cxx14::shared_ptr<int> p(new int(34), Del(&del_count));
    EXPECT_TRUE(*p == 34);
    Del *d = cxx14::get_deleter<Del>(p);
    EXPECT_TRUE(d != 0);
    EXPECT_TRUE(d == cxx14::get_deleter<Del>(p));
    EXPECT_TRUE(d->count == &del_count);
    EXPECT_TRUE(del_count == 0);
  }
  EXPECT_TRUE(del_count == 1);

  // 无删除器的控制块：get_deleter 返回 0。
  cxx14::shared_ptr<int> plain(new int(35));
  EXPECT_TRUE(cxx14::get_deleter<Del>(plain) == 0);

  // 分配器 + 删除器三参数构造 / 三参数 reset。
  CountingAlloc<int> alloc;
  int del_count2 = 0;
  int allocs_before_del = g_alloc_count;
  int deallocs_before_del = g_dealloc_count;
  {
    cxx14::shared_ptr<int> pa(new int(36), Del(&del_count2), alloc);
    EXPECT_TRUE(*pa == 36);
    EXPECT_TRUE(pa.use_count() == 1);
    EXPECT_TRUE(g_alloc_count == allocs_before_del + 1);
    pa.reset(new int(37), Del(&del_count2), alloc);
    EXPECT_TRUE(*pa == 37);
    EXPECT_TRUE(g_alloc_count == allocs_before_del + 2);
  }
  EXPECT_TRUE(del_count2 == 2);
  EXPECT_TRUE(g_dealloc_count == deallocs_before_del + 2);
}

// ---------------------------------------------------------------------------
// 5. make_shared / allocate_shared
// ---------------------------------------------------------------------------
TEST(SharedPtr, make_shared)
{
  cxx14::shared_ptr<int> p0 = cxx14::make_shared<int>();
  EXPECT_TRUE(p0.get() != 0);
  EXPECT_TRUE(*p0 == 0);
  EXPECT_TRUE(p0.use_count() == 1);

  cxx14::shared_ptr<int> p1 = cxx14::make_shared<int>(41);
  EXPECT_TRUE(*p1 == 41);

  cxx14::shared_ptr<Three> p2 = cxx14::make_shared<Three>(1, 2, 3);
  EXPECT_TRUE(p2->a == 1 && p2->b == 2 && p2->c == 3);

  cxx14::shared_ptr<Three> p3 = cxx14::make_shared<Three>(4, 5, 6);
  EXPECT_TRUE(p3->a == 4 && p3->b == 5 && p3->c == 6);
  EXPECT_TRUE(p3.use_count() == 1);

  // 5~8 元（本库新增档）：make_shared 与 GCC 6.4 变参版同形，逐档验证。
  {
    cxx14::shared_ptr<Multi> m5 = cxx14::make_shared<Multi>(1, 2, 3, 4, 5);
    EXPECT_TRUE(m5->sum == 15);
    EXPECT_TRUE(m5.use_count() == 1);
    cxx14::shared_ptr<Multi> m6 = cxx14::make_shared<Multi>(1, 2, 3, 4, 5, 6);
    EXPECT_TRUE(m6->sum == 21);
    cxx14::shared_ptr<Multi> m7
      = cxx14::make_shared<Multi>(1, 2, 3, 4, 5, 6, 7);
    EXPECT_TRUE(m7->sum == 28);
    cxx14::shared_ptr<Multi> m8
      = cxx14::make_shared<Multi>(1, 2, 3, 4, 5, 6, 7, 8);
    EXPECT_TRUE(m8->sum == 36);
    EXPECT_TRUE(m8.use_count() == 1);
  }

  // 5~8 元 + allocate_shared（走 allocator_traits::construct 的 5~8 元钩子，
  // 分配/释放各恰好一次）。
  {
    CountingAlloc<Multi> m_alloc;
    int allocs_before = g_alloc_count;
    int deallocs_before = g_dealloc_count;
    {
      cxx14::shared_ptr<Multi> a5
        = cxx14::allocate_shared<Multi>(m_alloc, 1, 2, 3, 4, 5);
      EXPECT_TRUE(a5->sum == 15);
      cxx14::shared_ptr<Multi> a8
        = cxx14::allocate_shared<Multi>(m_alloc, 1, 2, 3, 4, 5, 6, 7, 8);
      EXPECT_TRUE(a8->sum == 36);
      EXPECT_TRUE(a8.use_count() == 1);
      EXPECT_TRUE(g_alloc_count == allocs_before + 2);
      EXPECT_TRUE(g_dealloc_count == deallocs_before);
    }
    EXPECT_TRUE(g_dealloc_count == deallocs_before + 2);
  }

  // const 元素类型（make_shared<const T>）。
  cxx14::shared_ptr<const int> pc = cxx14::make_shared<const int>(43);
  EXPECT_TRUE(*pc == 43);

  // 自定义 C++98 分配器。
  CountingAlloc<Three> alloc;
  int allocs_before = g_alloc_count;
  int deallocs_before = g_dealloc_count;
  {
    cxx14::shared_ptr<Three> pa = cxx14::allocate_shared<Three>(alloc, 7, 8, 9);
    EXPECT_TRUE(pa->a == 7 && pa->b == 8 && pa->c == 9);
    EXPECT_TRUE(pa.use_count() == 1);
    EXPECT_TRUE(g_alloc_count == allocs_before + 1);
    EXPECT_TRUE(g_dealloc_count == deallocs_before);
  }
  EXPECT_TRUE(g_dealloc_count == deallocs_before + 1);
}

// ---------------------------------------------------------------------------
// 6. owner_before / owner_less / 比较
// ---------------------------------------------------------------------------
TEST(SharedPtr, owner)
{
  cxx14::shared_ptr<int> a(new int(1));
  cxx14::shared_ptr<int> b = a;
  cxx14::weak_ptr<int> wa = a;

  EXPECT_TRUE(!a.owner_before(b));
  EXPECT_TRUE(!b.owner_before(a));
  EXPECT_TRUE(!a.owner_before(wa));
  EXPECT_TRUE(!wa.owner_before(a));

  cxx14::shared_ptr<int> c(new int(2));
  EXPECT_TRUE(a.owner_before(c) != c.owner_before(a));

  cxx14::owner_less<cxx14::shared_ptr<int> > less;
  EXPECT_TRUE(!less(a, b));
  EXPECT_TRUE(less(a, c) == a.owner_before(c));

  // 相等/大小比较（同一类型）。
  EXPECT_TRUE(a == b);
  EXPECT_TRUE(!(a != b));
  EXPECT_TRUE(a != c);
  EXPECT_TRUE(a <= b && a >= b);
  EXPECT_TRUE(!(a < b) && !(b < a));
  EXPECT_TRUE((a < c) == !(c < a));
  EXPECT_TRUE(a != c);
}

// ---------------------------------------------------------------------------
// 7. shared_ptr_atomic 自由函数
// ---------------------------------------------------------------------------
TEST(SharedPtr, atomic)
{
  cxx14::shared_ptr<int> p(new int(51));

  EXPECT_TRUE(cxx14::atomic_is_lock_free(&p) == false);

  cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&p);
  EXPECT_TRUE(loaded.get() == p.get());
  EXPECT_TRUE(p.use_count() == 2);

  cxx14::shared_ptr<int> stored(new int(52));
  cxx14::atomic_store(&p, stored);
  EXPECT_TRUE(p.get() == stored.get());
  EXPECT_TRUE(!cxx14::atomic_is_lock_free(&p));

  cxx14::shared_ptr<int> old
    = cxx14::atomic_exchange(&p, cxx14::shared_ptr<int>(new int(53)));
  EXPECT_TRUE(*old == 52);
  EXPECT_TRUE(*p == 53);

  // CAS 成功。
  cxx14::shared_ptr<int> expected = p;
  cxx14::shared_ptr<int> desired(new int(54));
  bool ok = cxx14::atomic_compare_exchange_strong(&p, &expected, desired);
  EXPECT_TRUE(ok);
  EXPECT_TRUE(*p == 54);
  EXPECT_TRUE(p.get() == desired.get());

  // CAS 失败：p 不变，expected 被更新为 p 的当前值。
  cxx14::shared_ptr<int> expected2(new int(99));
  cxx14::shared_ptr<int> desired2(new int(55));
  ok = cxx14::atomic_compare_exchange_strong(&p, &expected2, desired2);
  EXPECT_TRUE(!ok);
  EXPECT_TRUE(*p == 54);
  EXPECT_TRUE(expected2.get() == p.get());

  // weak 版本（失败路径）。
  cxx14::shared_ptr<int> expected3(new int(97));
  cxx14::shared_ptr<int> desired3(new int(56));
  ok = cxx14::atomic_compare_exchange_weak(&p, &expected3, desired3);
  EXPECT_TRUE(!ok);
  EXPECT_TRUE(expected3.get() == p.get());
  EXPECT_TRUE(*p == 54);
}

// ---------------------------------------------------------------------------
// 8. unique_ptr 互操作（4 处模板实例化）
// ---------------------------------------------------------------------------
TEST(SharedPtr, unique_interop)
{
  int del_count = 0;

  // (1) 构造 shared_ptr 自 unique_ptr（tag 入口）。
  cxx14::unique_ptr<int, Del> u1(new int(61), Del(&del_count));
  cxx14::shared_ptr<int> s1(cxx14::move(u1));
  EXPECT_TRUE(u1.get() == 0);
  EXPECT_TRUE(*s1 == 61);
  EXPECT_TRUE(s1.use_count() == 1);
  EXPECT_TRUE(del_count == 0);

  // (2) 赋值 shared_ptr = unique_ptr。
  cxx14::unique_ptr<int, Del> u2(new int(62), Del(&del_count));
  cxx14::shared_ptr<int> s2;
  s2 = cxx14::move(u2);
  EXPECT_TRUE(u2.get() == 0);
  EXPECT_TRUE(*s2 == 62);
  EXPECT_TRUE(del_count == 0);

  s1.reset();
  EXPECT_TRUE(del_count == 1);
  s2.reset();
  EXPECT_TRUE(del_count == 2);

  // (3)/(4) 是 __shared_count / __shared_ptr 里的 tag 构造入口，已由上面两条
  // 语句覆盖；再验证派生到基类的转换构造（模板转换移动）。
  cxx14::unique_ptr<Derived, Del> u3(new Derived, Del(&del_count));
  cxx14::shared_ptr<Base> sb(cxx14::move(u3));
  EXPECT_TRUE(u3.get() == 0);
  EXPECT_TRUE(sb.get() != 0);
  sb.reset();
  EXPECT_TRUE(del_count == 3);
}

// ---------------------------------------------------------------------------
// 9. 4 线程并发拷贝 / weak lock / 析构
// ---------------------------------------------------------------------------
struct ThreadArg
{
  cxx14::shared_ptr<Counted> *p;
  int iters;
  int errors;
};

static void *
thread_worker(void *__arg)
{
  ThreadArg *a = static_cast<ThreadArg *>(__arg);
  for (int i = 0; i < a->iters; ++i)
    {
      cxx14::shared_ptr<Counted> local = *a->p; // 拷贝构造
      cxx14::shared_ptr<Counted> local2;
      local2 = local;                           // 拷贝赋值
      cxx14::shared_ptr<Counted> local3(local); // 拷贝构造
      cxx14::weak_ptr<Counted> w(local);
      cxx14::shared_ptr<Counted> from_weak = w.lock();
      if (from_weak.get() != a->p->get())
        ++a->errors;
      if (local.use_count() < 4)
        ++a->errors;
    }
  return 0;
}

TEST(SharedPtr, threads)
{
  Counted::constructed = 0;
  Counted::destroyed = 0;

  cxx14::shared_ptr<Counted> p(new Counted(71));
  EXPECT_TRUE(Counted::alive() == 1);

  enum
  {
    THREADS = 4,
    ITERS = 2000
  };
  pthread_t tids[THREADS];
  ThreadArg args[THREADS];

  for (int i = 0; i < THREADS; ++i)
    {
      args[i].p = &p;
      args[i].iters = ITERS;
      args[i].errors = 0;
      int rc = pthread_create(&tids[i], 0, thread_worker, &args[i]);
      EXPECT_TRUE(rc == 0);
    }

  for (int i = 0; i < THREADS; ++i)
    {
      pthread_join(tids[i], 0);
      EXPECT_TRUE(args[i].errors == 0);
    }

  EXPECT_TRUE(p.use_count() == 1);
  EXPECT_TRUE(Counted::alive() == 1);
  EXPECT_TRUE(Counted::constructed == 1);

  p.reset();
  EXPECT_TRUE(Counted::alive() == 0);
  EXPECT_TRUE(Counted::destroyed == 1);
}

/* shared_ptr I/O（[util.smartptr.shared.io]）：operator<< 输出存储指针，
 * 与直接流输出 get() 的宿主格式一致。覆盖变异 smart_ptr-019（实现体内
 * 误改成 <<=，一旦实例化即编译失败 → 变异变为无效）。 */
TEST(SharedPtr, OstreamPrintsStoredPointer)
{
	int *__raw = new int(7);
	cxx14::shared_ptr<int> __p(__raw);
	std::ostringstream __want;
	__want << __p.get();
	std::ostringstream __got;
	__got << __p;
	EXPECT_EQ(__want.str(), __got.str());

	cxx14::shared_ptr<int> __null_ptr;
	std::ostringstream __want_null;
	__want_null << __null_ptr.get();
	std::ostringstream __got_null;
	__got_null << __null_ptr;
	EXPECT_EQ(__want_null.str(), __got_null.str());
}
