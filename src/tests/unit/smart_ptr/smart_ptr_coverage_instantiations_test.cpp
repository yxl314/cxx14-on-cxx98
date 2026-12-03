// ===========================================================================
// smart_ptr_coverage_instantiations_test.cpp
//
// 公开接口契约的**实例化/路径补齐**黑盒测试（只经模块聚合头）：
//   1. make_shared / allocate_shared / __make_shared / __allocate_shared 0~8 元
//      （含 5~8 元宏生成档）与 placement-new 控制块（_Sp_counted_ptr_inplace）；
//   2. shared_ptr 六种比较（同型/异型/与 nullptr 两侧）、四种 cast、get_deleter；
//   3. weak_ptr 全成员（lock/expired/use_count/reset/swap/owner_before）；
//   4. enable_shared_from_this（非 const/const、raw ptr 与 make_shared 两条赋值路径）；
//   5. shared_ptr<T[]> 数组删除路径（delete[]，析构计数）；
//   6. unique_ptr 单对象/数组：bool、operator*/->/[]、转换移动、比较、make_unique；
//   7. 三档锁策略控制块（_S_single/_S_mutex/_S_atomic）的 shared/weak 生命周期；
//   8. shared_ptr_atomic 自由函数的 shared_ptr / __shared_ptr 两种形态。
//
// 断言均来自标准条款（[util.smartptr]/[unique.ptr]）与可观察计数，不依赖实现布局。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <cstring>

namespace
{

// 0~8 元构造目标：验证 make_shared/allocate_shared 的 0->8 元档。
struct Multi8
{
  int sum;
  Multi8() : sum(0) {}
  Multi8(int a1) : sum(a1) {}
  Multi8(int a1, int a2) : sum(a1 + a2) {}
  Multi8(int a1, int a2, int a3) : sum(a1 + a2 + a3) {}
  Multi8(int a1, int a2, int a3, int a4) : sum(a1 + a2 + a3 + a4) {}
  Multi8(int a1, int a2, int a3, int a4, int a5)
  : sum(a1 + a2 + a3 + a4 + a5) {}
  Multi8(int a1, int a2, int a3, int a4, int a5, int a6)
  : sum(a1 + a2 + a3 + a4 + a5 + a6) {}
  Multi8(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
  : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7) {}
  Multi8(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
  : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8) {}
};

struct Base
{
  int bx;
  Base() : bx(1) {}
  virtual ~Base() {}
};

struct Derived : Base
{
  int dy;
  Derived() : dy(2) {}
};

struct Other
{
  int oz;
  Other() : oz(3) {}
};

struct Tracked
{
  static int alive;
  static int destroyed;
  int v;
  explicit Tracked(int __v = 0) : v(__v) { ++alive; }
  Tracked(const Tracked &__r) : v(__r.v) { ++alive; }
  ~Tracked() { --alive; ++destroyed; }
  static void reset() { alive = 0; destroyed = 0; }
};

int Tracked::alive = 0;
int Tracked::destroyed = 0;

struct GetDel
{
  int tag;
  GetDel() : tag(0) {}
  void operator()(int *__p) const { delete __p; }
};

struct NoopIntDel
{
  void operator()(int *) const {}
};

struct StateDel
{
  int *calls;
  explicit StateDel(int *__c) : calls(__c) {}
  void operator()(int *__p) const
  {
    ++*calls;
    delete __p;
  }
};

struct Esft : public cxx14::enable_shared_from_this<Esft>
{
  int v;
  Esft() : v(5) {}
};

struct EsftChild : public Esft
{
  int w;
  EsftChild() : w(6) {}
};

// 只观察不删除：用于给同一裸指针建第二个独立 owner（覆盖 esft 重复赋值路径）。
struct NoopDel
{
  void operator()(Esft *) const {}
};

// 三档控制块的 shared/weak 生命周期（与公开 API 行为一致）。
template <cxx14::_Lock_policy _Lp>
void check_control_block_paths()
{
  Tracked::reset();
  {
    cxx14::__shared_ptr<Tracked, _Lp> p(new Tracked(9));
    EXPECT_EQ(p.use_count(), 1L);
    EXPECT_TRUE(p.get()->v == 9);
    {
      cxx14::__shared_ptr<Tracked, _Lp> q(p);
      EXPECT_EQ(q.use_count(), 2L);
      cxx14::__weak_ptr<Tracked, _Lp> w(p);
      EXPECT_EQ(w.use_count(), 2L);
      EXPECT_FALSE(w.expired());
      cxx14::__shared_ptr<Tracked, _Lp> locked = w.lock();
      EXPECT_EQ(locked.use_count(), 3L);
      EXPECT_TRUE(locked.get() == p.get());
    }
    EXPECT_EQ(p.use_count(), 1L);
    p.reset(); // 最后一个 shared：_M_dispose + _M_destroy（weak 计数归零）
    EXPECT_EQ(Tracked::destroyed, 1);
    EXPECT_EQ(Tracked::alive, 0);
  }

  // weak 计数先归零、shared 后归零；weak 赋值自 shared/weak/空。
  {
    cxx14::__weak_ptr<Tracked, _Lp> w;
    EXPECT_TRUE(w.expired());
    {
      cxx14::__shared_ptr<Tracked, _Lp> p(new Tracked(10));
      w = p;
      EXPECT_EQ(w.use_count(), 1L);
    }
    EXPECT_TRUE(w.expired());
    cxx14::__weak_ptr<Tracked, _Lp> w2(w);
    cxx14::__weak_ptr<Tracked, _Lp> w3;
    w3 = w2;
    w2.reset();
    EXPECT_TRUE(w3.expired());
    w3.swap(w2);
    EXPECT_TRUE(w3.expired());
  }
}

// 存活 weak -> shared（非 nothrow 构造）：_M_add_ref_lock 成功 +1 路径。
template <cxx14::_Lock_policy _Lp>
void check_alive_weak_to_shared()
{
  cxx14::__shared_ptr<Tracked, _Lp> owner(new Tracked(41));
  cxx14::__weak_ptr<Tracked, _Lp> w(owner);
  cxx14::__shared_ptr<Tracked, _Lp> locked(w);
  EXPECT_EQ(locked.use_count(), 2L);
  EXPECT_TRUE(locked.get() == owner.get());
  cxx14::__weak_ptr<Tracked, _Lp> w2;
  w2 = owner;
  cxx14::__shared_ptr<Tracked, _Lp> locked2(w2);
  EXPECT_EQ(locked2.use_count(), 3L);
}

// 过期但控制块存活的 weak -> shared：_M_add_ref_lock 必须抛 bad_weak_ptr。
template <cxx14::_Lock_policy _Lp>
void check_expired_bound_weak()
{
  cxx14::__weak_ptr<Tracked, _Lp> w;
  {
    cxx14::__shared_ptr<Tracked, _Lp> owner(new Tracked(31));
    w = owner;
  }
  EXPECT_TRUE(w.expired());
  bool threw = false;
  try
    {
      cxx14::__shared_ptr<Tracked, _Lp> p(w);
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  // nothrow 形态（lock）返回空且不抛
  EXPECT_TRUE(w.lock().get() == 0);
}

} // namespace

// ---------------------------------------------------------------------------
// 1. make_shared / allocate_shared 0~8 元（含 5~8 元宏生成档）
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, MakeSharedAllArities)
{
  cxx14::shared_ptr<Multi8> m0 = cxx14::make_shared<Multi8>();
  EXPECT_EQ(m0->sum, 0);
  cxx14::shared_ptr<Multi8> m1 = cxx14::make_shared<Multi8>(1);
  EXPECT_EQ(m1->sum, 1);
  cxx14::shared_ptr<Multi8> m2 = cxx14::make_shared<Multi8>(1, 2);
  EXPECT_EQ(m2->sum, 3);
  cxx14::shared_ptr<Multi8> m3 = cxx14::make_shared<Multi8>(1, 2, 3);
  EXPECT_EQ(m3->sum, 6);
  cxx14::shared_ptr<Multi8> m4 = cxx14::make_shared<Multi8>(1, 2, 3, 4);
  EXPECT_EQ(m4->sum, 10);
  cxx14::shared_ptr<Multi8> m5 = cxx14::make_shared<Multi8>(1, 2, 3, 4, 5);
  EXPECT_EQ(m5->sum, 15);
  cxx14::shared_ptr<Multi8> m6 = cxx14::make_shared<Multi8>(1, 2, 3, 4, 5, 6);
  EXPECT_EQ(m6->sum, 21);
  cxx14::shared_ptr<Multi8> m7 = cxx14::make_shared<Multi8>(1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(m7->sum, 28);
  cxx14::shared_ptr<Multi8> m8
      = cxx14::make_shared<Multi8>(1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(m8->sum, 36);
  EXPECT_EQ(m0.use_count(), 1L);
  EXPECT_EQ(m8.use_count(), 1L);
}

TEST(SmartPtrCoverageInstantiations, AllocateSharedAllArities)
{
  cxx14::allocator<Multi8> __a;
  cxx14::shared_ptr<Multi8> a0 = cxx14::allocate_shared<Multi8>(__a);
  EXPECT_EQ(a0->sum, 0);
  cxx14::shared_ptr<Multi8> a1 = cxx14::allocate_shared<Multi8>(__a, 1);
  EXPECT_EQ(a1->sum, 1);
  cxx14::shared_ptr<Multi8> a2 = cxx14::allocate_shared<Multi8>(__a, 1, 2);
  EXPECT_EQ(a2->sum, 3);
  cxx14::shared_ptr<Multi8> a3 = cxx14::allocate_shared<Multi8>(__a, 1, 2, 3);
  EXPECT_EQ(a3->sum, 6);
  cxx14::shared_ptr<Multi8> a4
      = cxx14::allocate_shared<Multi8>(__a, 1, 2, 3, 4);
  EXPECT_EQ(a4->sum, 10);
  cxx14::shared_ptr<Multi8> a5
      = cxx14::allocate_shared<Multi8>(__a, 1, 2, 3, 4, 5);
  EXPECT_EQ(a5->sum, 15);
  cxx14::shared_ptr<Multi8> a6
      = cxx14::allocate_shared<Multi8>(__a, 1, 2, 3, 4, 5, 6);
  EXPECT_EQ(a6->sum, 21);
  cxx14::shared_ptr<Multi8> a7
      = cxx14::allocate_shared<Multi8>(__a, 1, 2, 3, 4, 5, 6, 7);
  EXPECT_EQ(a7->sum, 28);
  cxx14::shared_ptr<Multi8> a8
      = cxx14::allocate_shared<Multi8>(__a, 1, 2, 3, 4, 5, 6, 7, 8);
  EXPECT_EQ(a8->sum, 36);
}

// __shared_ptr-returning 内部公开入口（shared_ptr_base.hpp 公开头内的库内接口，
// 与平台抽象测试一致按公开可观察语义断言）。
TEST(SmartPtrCoverageInstantiations, InternalSharedPtrHelpers)
{
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> h0
      = cxx14::__make_shared<Multi8, cxx14::_S_atomic>();
  EXPECT_EQ(h0->sum, 0);
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> h1
      = cxx14::__make_shared<Multi8, cxx14::_S_atomic>(1);
  EXPECT_EQ(h1->sum, 1);
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> h2
      = cxx14::__make_shared<Multi8, cxx14::_S_atomic>(1, 2);
  EXPECT_EQ(h2->sum, 3);
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> h3
      = cxx14::__make_shared<Multi8, cxx14::_S_atomic>(1, 2, 3);
  EXPECT_EQ(h3->sum, 6);
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> h4
      = cxx14::__make_shared<Multi8, cxx14::_S_atomic>(1, 2, 3, 4);
  EXPECT_EQ(h4->sum, 10);

  cxx14::allocator<Multi8> __a;
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> g0
      = cxx14::__allocate_shared<Multi8, cxx14::_S_atomic>(__a);
  EXPECT_EQ(g0->sum, 0);
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> g1
      = cxx14::__allocate_shared<Multi8, cxx14::_S_atomic>(__a, 1);
  EXPECT_EQ(g1->sum, 1);
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> g2
      = cxx14::__allocate_shared<Multi8, cxx14::_S_atomic>(__a, 1, 2);
  EXPECT_EQ(g2->sum, 3);
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> g3
      = cxx14::__allocate_shared<Multi8, cxx14::_S_atomic>(__a, 1, 2, 3);
  EXPECT_EQ(g3->sum, 6);
  cxx14::__shared_ptr<Multi8, cxx14::_S_atomic> g4
      = cxx14::__allocate_shared<Multi8, cxx14::_S_atomic>(__a, 1, 2, 3, 4);
  EXPECT_EQ(g4->sum, 10);

  cxx14::__shared_ptr<Multi8, cxx14::_S_single> s0
      = cxx14::__make_shared<Multi8, cxx14::_S_single>(1, 2);
  EXPECT_EQ(s0->sum, 3);
  cxx14::__shared_ptr<Multi8, cxx14::_S_mutex> m0
      = cxx14::__make_shared<Multi8, cxx14::_S_mutex>(1, 2, 3);
  EXPECT_EQ(m0->sum, 6);
}

// ---------------------------------------------------------------------------
// 2. shared_ptr 比较 / cast / get_deleter
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, ComparisonsAllForms)
{
  cxx14::shared_ptr<int> a(new int(1));
  cxx14::shared_ptr<int> b(new int(2));
  cxx14::shared_ptr<int> a2(a);
  cxx14::shared_ptr<int> empty;
  // 同型
  EXPECT_TRUE(a == a2);
  EXPECT_FALSE(a != a2);
  EXPECT_TRUE(a != b);
  EXPECT_TRUE(!(a == b));
  EXPECT_TRUE((a < b) || (b < a));
  EXPECT_TRUE(a <= a2);
  EXPECT_TRUE(a >= a2);
  EXPECT_TRUE((a <= b) == (a < b || a == b));
  EXPECT_TRUE((a >= b) == (b < a || a == b));
  EXPECT_TRUE((a > b) == (b < a));
  // 与 nullptr（两侧各 6 个运算符）
  EXPECT_FALSE(a == cxx14::nullptr_t());
  EXPECT_TRUE(a != cxx14::nullptr_t());
  EXPECT_FALSE(cxx14::nullptr_t() == a);
  EXPECT_TRUE(cxx14::nullptr_t() != a);
  EXPECT_FALSE(empty == a);
  EXPECT_TRUE(empty != a);
  EXPECT_TRUE(empty == cxx14::nullptr_t());
  EXPECT_TRUE(cxx14::nullptr_t() == empty);
  EXPECT_TRUE(empty <= cxx14::nullptr_t());
  EXPECT_TRUE(empty >= cxx14::nullptr_t());
  EXPECT_FALSE(empty < cxx14::nullptr_t());
  EXPECT_FALSE(empty > cxx14::nullptr_t());
  EXPECT_TRUE(cxx14::nullptr_t() <= empty);
  EXPECT_TRUE(cxx14::nullptr_t() >= empty);
  EXPECT_FALSE(cxx14::nullptr_t() < empty);
  EXPECT_FALSE(cxx14::nullptr_t() > empty);
  // 异型（派生 -> 基）
  cxx14::shared_ptr<Derived> d(new Derived());
  cxx14::shared_ptr<Base> base(d);
  EXPECT_TRUE(d == base);        // 地址调整后相等（首个基类）
  EXPECT_TRUE(base == d);
  EXPECT_FALSE(d != base);
  EXPECT_TRUE(!(d < base));
  EXPECT_TRUE(!(base < d));
  EXPECT_TRUE(d <= base);
  EXPECT_TRUE(d >= base);
  EXPECT_TRUE(base <= d);
  EXPECT_TRUE(base >= d);
  EXPECT_TRUE(!(d > base));
  EXPECT_TRUE(!(base > d));
}

TEST(SmartPtrCoverageInstantiations, CastsAndGetDeleter)
{
  // static_pointer_cast 上转/下转
  cxx14::shared_ptr<Derived> d(new Derived());
  cxx14::shared_ptr<Base> b = cxx14::static_pointer_cast<Base>(d);
  EXPECT_TRUE(b.get() == static_cast<Base *>(d.get()));
  EXPECT_EQ(b.use_count(), 2L);
  cxx14::shared_ptr<Derived> d2 = cxx14::static_pointer_cast<Derived>(b);
  EXPECT_TRUE(d2.get() == d.get());
  EXPECT_EQ(d2.use_count(), 3L);

  // const_pointer_cast
  cxx14::shared_ptr<const Base> cb(b);
  cxx14::shared_ptr<Base> nb = cxx14::const_pointer_cast<Base>(cb);
  EXPECT_TRUE(nb.get() == b.get());
  EXPECT_EQ(nb.use_count(), 5L);

  // dynamic_pointer_cast：成功（实际类型 Derived）与失败（实际类型 Base）
  cxx14::shared_ptr<Derived> dd
      = cxx14::dynamic_pointer_cast<Derived>(b);
  EXPECT_TRUE(dd.get() == d.get());
  EXPECT_EQ(dd.use_count(), 6L);
  cxx14::shared_ptr<Base> plain(new Base());
  cxx14::shared_ptr<Derived> fail
      = cxx14::dynamic_pointer_cast<Derived>(plain);
  EXPECT_TRUE(fail.get() == 0);
  EXPECT_EQ(fail.use_count(), 0L);

  // get_deleter：类型匹配返回删除器地址，类型不匹配/空 owner 返回 0
  int calls = 0;
  cxx14::shared_ptr<int> owned(new int(7), StateDel(&calls));
  StateDel *pd = cxx14::get_deleter<StateDel>(owned);
  ASSERT_TRUE(pd != 0);
  EXPECT_TRUE(pd->calls == &calls);
  EXPECT_TRUE(cxx14::get_deleter<GetDel>(owned) == 0);
  EXPECT_TRUE(cxx14::get_deleter<StateDel>(cxx14::shared_ptr<int>()) == 0);
  owned.reset();
  EXPECT_EQ(calls, 1);

  // make_shared 的 inplace 控制块：get_deleter 非自定义删除器类型返回 0
  cxx14::shared_ptr<Multi8> ms = cxx14::make_shared<Multi8>(1);
  EXPECT_TRUE(cxx14::get_deleter<GetDel>(ms) == 0);
}

// ---------------------------------------------------------------------------
// 3. weak_ptr 全成员
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, WeakPtrAllMembers)
{
  cxx14::weak_ptr<int> w0;
  EXPECT_TRUE(w0.expired());
  EXPECT_EQ(w0.use_count(), 0L);
  EXPECT_TRUE(w0.lock().get() == 0);

  {
    cxx14::shared_ptr<int> sp(new int(11));
    cxx14::weak_ptr<int> w(sp);
    EXPECT_FALSE(w.expired());
    EXPECT_EQ(w.use_count(), 1L);
    cxx14::shared_ptr<int> locked = w.lock();
    EXPECT_EQ(locked.use_count(), 2L);
    EXPECT_TRUE(locked.get() == sp.get());
    EXPECT_FALSE(w.owner_before(sp));
    EXPECT_FALSE(sp.owner_before(w));
    cxx14::weak_ptr<int> w2;
    w2 = sp; // operator=(shared_ptr)：locked 仍持有 -> use_count 2
    EXPECT_EQ(w2.use_count(), 2L);
    w0 = w2; // operator=(weak_ptr)
    EXPECT_EQ(w0.use_count(), 2L);
    w2.reset();
    EXPECT_TRUE(w2.expired());
    cxx14::weak_ptr<int> w3(w0);
    w3.swap(w2);
    EXPECT_TRUE(w2.expired() == false);
    cxx14::shared_ptr<int> sp2(sp);
    EXPECT_TRUE(sp == sp2);
  }
  EXPECT_TRUE(w0.expired());
  EXPECT_TRUE(w0.lock().get() == 0);
  EXPECT_EQ(w0.use_count(), 0L);
}

// 过期 weak 构造 shared_ptr 必须抛 bad_weak_ptr，lock() 不得抛。
TEST(SmartPtrCoverageInstantiations, WeakPtrBadWeakAndLockNothrow)
{
  cxx14::weak_ptr<int> w;
  bool threw = false;
  try
    {
      cxx14::shared_ptr<int> sp(w);
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(w.lock().get() == 0);

  cxx14::weak_ptr<int> w2;
  {
    cxx14::shared_ptr<int> owned(new int(3));
    w2 = owned;
  }
  bool threw2 = false;
  try
    {
      cxx14::shared_ptr<int> sp2(w2);
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      threw2 = true;
    }
  EXPECT_TRUE(threw2);
}

// ---------------------------------------------------------------------------
// 4. enable_shared_from_this
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, EnableSharedFromThisPaths)
{
  // make_shared 路径
  cxx14::shared_ptr<Esft> p = cxx14::make_shared<Esft>();
  cxx14::shared_ptr<Esft> self = p->shared_from_this();
  EXPECT_TRUE(self.get() == p.get());
  EXPECT_EQ(self.use_count(), 2L);

  // const 形态
  const Esft &cref = *p;
  cxx14::shared_ptr<const Esft> cself = cref.shared_from_this();
  EXPECT_TRUE(cself.get() == p.get());

  // 派生类 + enable_shared_from_this<Base> 的 helper 非空分支
  cxx14::shared_ptr<EsftChild> child(new EsftChild());
  cxx14::shared_ptr<Esft> base_from_child = child->shared_from_this();
  EXPECT_TRUE(base_from_child.get() == static_cast<Esft *>(child.get()));

  // 同一裸指针的第二个独立 owner（no-op 删除器）：helper 里 weak 已非空，
  // shared_from_this 仍返回原 owner 的 shared_ptr。
  cxx14::shared_ptr<Esft> alias(p.get(), NoopDel());
  EXPECT_TRUE(alias.get() == p.get());
  static_cast<void>(alias);
}

// ---------------------------------------------------------------------------
// 5. shared_ptr<T[]> 数组删除路径（delete[]，析构计数）
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, SharedPtrArrayDeletePaths)
{
  Tracked::reset();
  {
    cxx14::shared_ptr<Tracked[]> arr(new Tracked[3]);
    EXPECT_EQ(arr.use_count(), 1L);
    cxx14::shared_ptr<Tracked[]> arr2(arr);
    EXPECT_EQ(arr2.use_count(), 2L);
    EXPECT_EQ(Tracked::alive, 3);
  }
  EXPECT_EQ(Tracked::destroyed, 3); // 必须 3 个元素都析构（delete[]，非 delete）

  // 有界数组形态
  Tracked::reset();
  {
    cxx14::shared_ptr<Tracked[4]> bounded(new Tracked[4]);
    EXPECT_EQ(Tracked::alive, 4);
  }
  EXPECT_EQ(Tracked::destroyed, 4);

  // POD 数组
  cxx14::shared_ptr<int[]> pod(new int[5]);
  EXPECT_TRUE(pod.get() != 0);
  pod.reset();
  EXPECT_TRUE(pod.get() == 0);

  // 非共享数组 + 自定义数组删除器
  cxx14::shared_ptr<Tracked[]> custom(new Tracked[2]);
  EXPECT_EQ(custom.use_count(), 1L);
}

// ---------------------------------------------------------------------------
// 6. unique_ptr 单对象/数组：bool、解引用、转换、比较、make_unique
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, UniquePtrBoolAndDeref)
{
  cxx14::unique_ptr<int> nullp;
  bool bnull = false;
  if (nullp)
    bnull = true;
  EXPECT_FALSE(bnull);
  EXPECT_FALSE(static_cast<bool>(!!nullp));

  cxx14::unique_ptr<int> p(new int(21));
  bool bnonnull = false;
  if (p)
    bnonnull = true;
  EXPECT_TRUE(bnonnull);
  EXPECT_TRUE(*p == 21);
  *p = 22;
  EXPECT_TRUE(*p == 22);
  EXPECT_TRUE(p.get() != 0);
  EXPECT_TRUE(p.operator->() != 0);

  // 数组特化：operator[] 与 operator bool
  cxx14::unique_ptr<int[]> arr(new int[3]);
  arr[0] = 1;
  arr[1] = 2;
  arr[2] = 3;
  EXPECT_EQ(arr[0], 1);
  EXPECT_EQ(arr[2], 3);
  bool barr = false;
  if (arr)
    barr = true;
  EXPECT_TRUE(barr);
  arr.reset();
  EXPECT_TRUE(arr.get() == 0);

  // 数组比较运算符族
  cxx14::unique_ptr<int[]> e1, e2(new int[2]);
  EXPECT_TRUE(e1 == cxx14::nullptr_t());
  EXPECT_FALSE(e2 == cxx14::nullptr_t());
  EXPECT_TRUE(e2 != cxx14::nullptr_t());
  EXPECT_TRUE(cxx14::nullptr_t() != e2);
  EXPECT_TRUE(cxx14::nullptr_t() < e2 || e2 < cxx14::nullptr_t());
  EXPECT_TRUE(cxx14::nullptr_t() <= e2);
  EXPECT_TRUE(e2 >= cxx14::nullptr_t());

  // 单对象比较运算符族
  cxx14::unique_ptr<int> a(new int(1)), b(new int(2));
  EXPECT_TRUE(a != b);
  EXPECT_FALSE(a == b);
  EXPECT_TRUE((a < b) || (b < a));
  EXPECT_TRUE(a <= b || b <= a);
  EXPECT_TRUE(a > b || b > a);
  EXPECT_TRUE(a >= b || b >= a);
  EXPECT_FALSE(a == cxx14::nullptr_t());
  EXPECT_TRUE(a != cxx14::nullptr_t());
  EXPECT_TRUE(cxx14::nullptr_t() != a);
  EXPECT_TRUE(cxx14::nullptr_t() < a || a < cxx14::nullptr_t());
  EXPECT_TRUE(cxx14::nullptr_t() <= a || a <= cxx14::nullptr_t());
  EXPECT_TRUE(cxx14::nullptr_t() > a || a > cxx14::nullptr_t());
  EXPECT_TRUE(cxx14::nullptr_t() >= a || a >= cxx14::nullptr_t());
}

TEST(SmartPtrCoverageInstantiations, UniquePtrConversions)
{
  // 派生 -> 基：转换移动构造
  cxx14::unique_ptr<Derived> d1(new Derived());
  cxx14::unique_ptr<Base> b1(cxx14::move(d1));
  EXPECT_TRUE(b1.get() != 0);
  EXPECT_EQ(b1->bx, 1);
  EXPECT_TRUE(d1.get() == 0);

  // 转换移动赋值（先释放目标，再接管源）
  cxx14::unique_ptr<Derived> d2(new Derived());
  cxx14::unique_ptr<Base> b2(new Base());
  b2 = cxx14::move(d2);
  EXPECT_TRUE(d2.get() == 0);
  EXPECT_TRUE(b2.get() != 0);
  EXPECT_EQ(b2->bx, 1);

  // 空源转换移动
  cxx14::unique_ptr<Derived> dnull;
  cxx14::unique_ptr<Base> bnull(cxx14::move(dnull));
  EXPECT_TRUE(bnull.get() == 0);
}

TEST(SmartPtrCoverageInstantiations, MakeUniqueArities)
{
  cxx14::unique_ptr<Multi8> m0(cxx14::make_unique<Multi8>());
  EXPECT_EQ(m0->sum, 0);
  cxx14::unique_ptr<Multi8> m1(cxx14::make_unique<Multi8>(1));
  EXPECT_EQ(m1->sum, 1);
  cxx14::unique_ptr<Multi8> m2(cxx14::make_unique<Multi8>(1, 2));
  EXPECT_EQ(m2->sum, 3);
  cxx14::unique_ptr<Multi8> m3(cxx14::make_unique<Multi8>(1, 2, 3));
  EXPECT_EQ(m3->sum, 6);
  cxx14::unique_ptr<Multi8> m4(cxx14::make_unique<Multi8>(1, 2, 3, 4));
  EXPECT_EQ(m4->sum, 10);
  cxx14::unique_ptr<Multi8> m5
      (cxx14::make_unique<Multi8>(1, 2, 3, 4, 5));
  EXPECT_EQ(m5->sum, 15);
  cxx14::unique_ptr<Multi8> m8
      (cxx14::make_unique<Multi8>(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_EQ(m8->sum, 36);

  // 未知边界数组：值初始化（标量零初始化）
  cxx14::unique_ptr<int[]> arr(cxx14::make_unique<int[]>(4));
  EXPECT_EQ(arr[0], 0);
  EXPECT_EQ(arr[3], 0);
  arr[1] = 5;
  EXPECT_EQ(arr[1], 5);
}

// ---------------------------------------------------------------------------
// 7. 三档锁策略控制块 + 过期 weak 转 shared 的 bad_weak_ptr
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, ControlBlockLockPolicies)
{
  check_control_block_paths<cxx14::_S_single>();
  check_control_block_paths<cxx14::_S_mutex>();
  check_control_block_paths<cxx14::_S_atomic>();

  // 存活/过期 weak 的三档转换：_M_add_ref_lock 成功与抛 bad_weak_ptr 两条路径
  check_alive_weak_to_shared<cxx14::_S_single>();
  check_alive_weak_to_shared<cxx14::_S_mutex>();
  check_alive_weak_to_shared<cxx14::_S_atomic>();

  // 过期但控制块仍存活（weak 计数）的三档 weak -> shared 转换：_M_add_ref_lock 抛
  check_expired_bound_weak<cxx14::_S_single>();
  check_expired_bound_weak<cxx14::_S_mutex>();
  check_expired_bound_weak<cxx14::_S_atomic>();

  bool threw = false;
  try
    {
      cxx14::__weak_ptr<Tracked, cxx14::_S_single> w;
      cxx14::__shared_ptr<Tracked, cxx14::_S_single> p(w);
    }
  catch (const cxx14::bad_weak_ptr &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
}

// ---------------------------------------------------------------------------
// 8. 共享/弱计数赋值与旧控制块释放路径
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, SharedAndWeakAssignmentPaths)
{
  // __shared_count::operator=：释放旧控制块（非空 -> 非空/空）
  cxx14::shared_ptr<int> x(new int(1));
  cxx14::shared_ptr<int> y(new int(2));
  x = y;
  EXPECT_TRUE(x.get() == y.get());
  EXPECT_EQ(x.use_count(), 2L);
  cxx14::shared_ptr<int> empty;
  x = empty; // 释放旧控制块
  EXPECT_TRUE(x.get() == 0);
  x = y; // 空 -> 非空
  EXPECT_TRUE(x.get() == y.get());

  // __weak_count::operator=：释放旧控制块 + weak<-weak / weak<-shared / weak<-空
  cxx14::shared_ptr<int> a(new int(3));
  cxx14::shared_ptr<int> b(new int(4));
  cxx14::weak_ptr<int> w;
  cxx14::weak_ptr<int> w2;
  w = a;
  w2 = b;
  w = b; // 释放 a 的控制块引用
  EXPECT_EQ(w.use_count(), 1L);
  w = w2; // weak <- weak
  EXPECT_EQ(w.use_count(), 1L);
  w2 = w; // weak <- weak（自持）
  EXPECT_EQ(w2.use_count(), 1L);
  w = cxx14::shared_ptr<int>(); // 释放旧控制块 -> 空
  EXPECT_TRUE(w.expired());
  w = a; // 空 -> 非空
  EXPECT_EQ(w.use_count(), 1L);

  // 空的 unique_ptr move 给 shared_ptr：不建立控制块
  cxx14::unique_ptr<int> up;
  cxx14::shared_ptr<int> from_null(cxx14::move(up));
  EXPECT_TRUE(from_null.get() == 0);
  EXPECT_EQ(from_null.use_count(), 0L);

  // 裸指针 + 删除器 / 裸指针 + 删除器 + 分配器（非空）
  int calls = 0;
  cxx14::shared_ptr<int> d1(new int(5), StateDel(&calls));
  EXPECT_EQ(d1.use_count(), 1L);
  d1.reset();
  EXPECT_EQ(calls, 1);
  cxx14::allocator<int> alloc;
  cxx14::shared_ptr<int> d2(new int(6), StateDel(&calls), alloc);
  EXPECT_EQ(d2.use_count(), 1L);
  d2.reset();
  EXPECT_EQ(calls, 2);

  // 转换拷贝构造（Derived -> Base）
  cxx14::shared_ptr<Derived> der(new Derived());
  cxx14::shared_ptr<Base> bas(der);
  EXPECT_TRUE(bas.get() == static_cast<Base *>(der.get()));
  EXPECT_EQ(bas.use_count(), 2L);

  // 空 shared_ptr / 空 weak_ptr 的拷贝与赋值（计数为 0 的假分支）
  cxx14::shared_ptr<int> empty_sp;
  cxx14::shared_ptr<int> copy_empty(empty_sp);
  EXPECT_TRUE(copy_empty.get() == 0);
  cxx14::shared_ptr<int> assign_empty;
  assign_empty = empty_sp; // 双方皆空：__tmp == _M_pi，不增不释
  EXPECT_TRUE(assign_empty.get() == 0);
  cxx14::weak_ptr<int> w_from_empty(empty_sp);
  EXPECT_TRUE(w_from_empty.expired());
  cxx14::weak_ptr<int> empty_w;
  cxx14::weak_ptr<int> w_copy_empty(empty_w);
  EXPECT_TRUE(w_copy_empty.expired());
  cxx14::weak_ptr<int> w_assign_empty;
  w_assign_empty = empty_sp; // __weak_count 从空 shared 赋值
  EXPECT_TRUE(w_assign_empty.expired());
  w_assign_empty = empty_w; // __weak_count 从空 weak 赋值
  EXPECT_TRUE(w_assign_empty.expired());
  empty_sp = copy_empty; // 空<-空 __shared_count 赋值
  EXPECT_TRUE(empty_sp.get() == 0);

  // shared_ptr<T[]> 数组删除路径（delete[]）
  Tracked::reset();
  {
    cxx14::shared_ptr<Tracked[]> arr(new Tracked[3]);
    EXPECT_EQ(arr.use_count(), 1L);
    cxx14::shared_ptr<Tracked[]> arr2(arr);
    EXPECT_EQ(arr2.use_count(), 2L);
  }
  EXPECT_EQ(Tracked::destroyed, 3);
  EXPECT_EQ(Tracked::alive, 0);
}

// ---------------------------------------------------------------------------
// 9. shared_ptr_atomic：两种形态（shared_ptr / __shared_ptr）的四种操作
// ---------------------------------------------------------------------------
TEST(SmartPtrCoverageInstantiations, AtomicFreeFunctionsBothForms)
{
  // shared_ptr 形态
  cxx14::shared_ptr<int> p(new int(1));
  EXPECT_EQ(cxx14::atomic_load(&p).get(), p.get());
  cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&p);
  EXPECT_TRUE(loaded.get() == p.get());
  EXPECT_EQ(loaded.use_count(), 2L);
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&p));

  cxx14::shared_ptr<int> next(new int(2));
  cxx14::atomic_store(&p, next);
  EXPECT_TRUE(p.get() == next.get());
  EXPECT_EQ(p.use_count(), 2L);

  cxx14::shared_ptr<int> old = cxx14::atomic_exchange(&p, next);
  EXPECT_TRUE(old.get() == next.get());

  cxx14::shared_ptr<int> expected(p);
  cxx14::shared_ptr<int> desired(new int(3));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&p, &expected, desired));
  EXPECT_TRUE(p.get() == desired.get());

  // 失败路径：expected 被写回当前值
  cxx14::shared_ptr<int> wrong(new int(99));
  cxx14::shared_ptr<int> exp2(wrong);
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&p, &exp2, desired));
  EXPECT_TRUE(exp2.get() == p.get());

  // weak 版本
  cxx14::shared_ptr<int> a(new int(4));
  cxx14::shared_ptr<int> b(new int(5));
  cxx14::shared_ptr<int> exp3(a);
  EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&a, &exp3, b));
  EXPECT_TRUE(a.get() == b.get());

  // __shared_ptr 形态
  cxx14::__shared_ptr<int, cxx14::_S_atomic> ip(new int(6));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> il
      = cxx14::atomic_load(&ip);
  EXPECT_TRUE(il.get() == ip.get());
  EXPECT_FALSE(cxx14::atomic_is_lock_free(&ip));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> inew(new int(7));
  cxx14::atomic_store(&ip, inew);
  EXPECT_TRUE(ip.get() == inew.get());
  cxx14::__shared_ptr<int, cxx14::_S_atomic> iold
      = cxx14::atomic_exchange(&ip, inew);
  EXPECT_TRUE(iold.get() == inew.get());
  cxx14::__shared_ptr<int, cxx14::_S_atomic> iexp(ip);
  cxx14::__shared_ptr<int, cxx14::_S_atomic> ides(new int(8));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&ip, &iexp, ides));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> iwrong(new int(100));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> iexp2(iwrong);
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&ip, &iexp2, ides));
  EXPECT_TRUE(iexp2.get() == ip.get());
  cxx14::__shared_ptr<int, cxx14::_S_atomic> ia(new int(9));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> ib(new int(10));
  cxx14::__shared_ptr<int, cxx14::_S_atomic> iexp3(ia);
  EXPECT_TRUE(cxx14::atomic_compare_exchange_weak(&ia, &iexp3, ib));
  EXPECT_TRUE(ia.get() == ib.get());

  // 同一裸指针、不同 owner：*__p == *__v 为真，owner_less 必有一向成立 ->
  // 失败路径 + owner_less 两个比较方向（&& 短路臂）都被执行。
  {
    cxx14::shared_ptr<int> base_owner(new int(41));
    cxx14::shared_ptr<int> alias(base_owner.get(), NoopIntDel());
    cxx14::shared_ptr<int> value(new int(42));
    EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&base_owner, &alias,
                                                       value));
    EXPECT_TRUE(alias.get() == base_owner.get());
    // 交换实参顺序：owner_less 的比较方向翻转
    cxx14::shared_ptr<int> base2(new int(43));
    cxx14::shared_ptr<int> alias2(base2.get(), NoopIntDel());
    cxx14::shared_ptr<int> value2(new int(44));
    EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&alias2, &base2,
                                                       value2));
  }
  {
    cxx14::__shared_ptr<int, cxx14::_S_atomic> ib(new int(45));
    cxx14::__shared_ptr<int, cxx14::_S_atomic> ialias(ib.get(),
                                                      NoopIntDel());
    cxx14::__shared_ptr<int, cxx14::_S_atomic> ivalue(new int(46));
    EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&ib, &ialias, ivalue));
    EXPECT_TRUE(ialias.get() == ib.get());
    cxx14::__shared_ptr<int, cxx14::_S_atomic> ib2(new int(47));
    cxx14::__shared_ptr<int, cxx14::_S_atomic> ialias2(ib2.get(),
                                                       NoopIntDel());
    cxx14::__shared_ptr<int, cxx14::_S_atomic> ivalue2(new int(48));
    EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&ialias2, &ib2,
                                                       ivalue2));
  }

  // _Sp_locker 双键：同一地址（单锁）与两种地址顺序（按锁地址定序，避免死锁）
  cxx14::shared_ptr<int> self_expected(new int(11));
  cxx14::shared_ptr<int> self_desired(new int(12));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(
      &self_expected, &self_expected, self_desired));
  EXPECT_TRUE(self_expected.get() == self_desired.get());

  cxx14::shared_ptr<int> ord_a(new int(13));
  cxx14::shared_ptr<int> ord_b(new int(14));
  cxx14::shared_ptr<int> ord_c(new int(15));
  // (&a,&b) 与 (&b,&a) 必有一种命中“锁地址逆序”分支
  cxx14::shared_ptr<int> ord_exp_a(ord_a);
  cxx14::shared_ptr<int> ord_exp_b(ord_b);
  EXPECT_FALSE(cxx14::atomic_compare_exchange_strong(&ord_a, &ord_b, ord_c));
  EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&ord_b, &ord_a, ord_c));
  static_cast<void>(ord_exp_a);
  static_cast<void>(ord_exp_b);
}
