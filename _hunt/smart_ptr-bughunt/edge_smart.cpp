// ===========================================================================
// _hunt/smart_ptr-bughunt/edge_smart.cpp —— smart_ptr 边界/语义定向探针（C++98）
// 重点：工厂 reference_wrapper 解包（v8.1 新特性）、shared_ptr 空指针/别名/
// 数组交互、unique_ptr 自移动/转换/EBO、hash/less/owner_less、异常回滚。
// ===========================================================================
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/functional/functional.hpp>

#include <cstdio>
#include <cstring>
#include <new>

static int g_fails = 0;
static void ck(bool ok, int line, const char* what)
{
  if (!ok) { ++g_fails; std::printf("FAIL %d: %s\n", line, what); }
}
#define CK(x) ck((x), __LINE__, #x)

// ---------------------------------------------------------------------------
// 工厂 reference_wrapper 解包
// ---------------------------------------------------------------------------
struct TakesMutableRef
{
  explicit TakesMutableRef(int& v) : seen(&v) { v += 10; }
  int* seen;
};
struct TakesConstRef
{
  explicit TakesConstRef(const int& v) : seen(&v) { }
  const int* seen;
};
struct Mixed3
{
  Mixed3(int& a, const int& b, int& c) : pa(&a), pb(&b), pc(&c) { }
  int* pa; const int* pb; int* pc;
};
struct Mixed8
{
  Mixed8(int& a0, const int& a1, int& a2, const int& a3,
         int& a4, const int& a5, int& a6, const int& a7)
      : p0(&a0), p1(&a1), p2(&a2), p3(&a3), p4(&a4), p5(&a5), p6(&a6), p7(&a7)
  { }
  int* p0; const int* p1; int* p2; const int* p3;
  int* p4; const int* p5; int* p6; const int* p7;
};
struct Movable
{
  int moved;
  Movable() : moved(0) { }
  Movable(cxx14::tag<Movable> t) : moved(1) { (void)t; }
};
struct ThrowAfterRef
{
  explicit ThrowAfterRef(int&) { throw 7; }
};

struct EmptyDel { void operator()(int*) const { } };
struct B1 { virtual ~B1() { } int b; };
struct D1 : B1 { int d; };
struct X1 : B1 { };
struct B2 { virtual ~B2() { } int b; };
struct D2 : B2 { int d; };
struct CE : cxx14::enable_shared_from_this<CE>
{
  int v;
  CE() : v(8) { }
  const CE* self() const { return this->shared_from_this().get(); }
};
static int g_arr_dtor = 0;
struct ArrA { ~ArrA() { ++g_arr_dtor; } };
struct SE : cxx14::enable_shared_from_this<SE> { };

static void test_factory_ref()
{
  // make_shared + ref：绑定原对象（可写）
  {
    int x = 5;
    cxx14::shared_ptr<TakesMutableRef> p = cxx14::make_shared<TakesMutableRef>(cxx14::ref(x));
    CK(p.get() != 0 && p->seen == &x && x == 15);
    CK(p.use_count() == 1);
  }
  // allocate_shared + ref
  {
    int x = 1;
    cxx14::shared_ptr<TakesMutableRef> p =
        cxx14::allocate_shared<TakesMutableRef>(cxx14::allocator<TakesMutableRef>(), cxx14::ref(x));
    CK(p.get() != 0 && p->seen == &x && x == 11);
  }
  // make_unique + ref
  {
    int x = 2;
    cxx14::unique_ptr<TakesMutableRef> p(cxx14::make_unique<TakesMutableRef>(cxx14::ref(x)));
    CK(p.get() != 0 && p->seen == &x && x == 12);
  }
  // cref：绑定 const 引用
  {
    int x = 3;
    cxx14::shared_ptr<TakesConstRef> p = cxx14::make_shared<TakesConstRef>(cxx14::cref(x));
    CK(p.get() != 0 && p->seen == &x);
    const int cx = 4;
    cxx14::shared_ptr<TakesConstRef> q = cxx14::make_shared<TakesConstRef>(cxx14::cref(cx));
    CK(q.get() != 0 && q->seen == &cx);
  }
  // 3 元混合 ref/cref/ref
  {
    int a = 1, c = 3;
    const int b = 2;
    cxx14::shared_ptr<Mixed3> p = cxx14::make_shared<Mixed3>(cxx14::ref(a), cxx14::cref(b), cxx14::ref(c));
    CK(p.get() != 0 && p->pa == &a && p->pb == &b && p->pc == &c);
  }
  // 8 元（5~8 宏生成档）全 ref/cref
  {
    int a0 = 0, a2 = 2, a4 = 4, a6 = 6;
    const int a1 = 1, a3 = 3, a5 = 5, a7 = 7;
    cxx14::shared_ptr<Mixed8> p = cxx14::make_shared<Mixed8>(
        cxx14::ref(a0), cxx14::cref(a1), cxx14::ref(a2), cxx14::cref(a3),
        cxx14::ref(a4), cxx14::cref(a5), cxx14::ref(a6), cxx14::cref(a7));
    CK(p.get() != 0 && p->p0 == &a0 && p->p1 == &a1 && p->p2 == &a2 && p->p3 == &a3
       && p->p4 == &a4 && p->p5 == &a5 && p->p6 == &a6 && p->p7 == &a7);
  }
  // tag 载体原样透传（移动载体不被当 ref 解包）
  {
    Movable src;
    cxx14::shared_ptr<Movable> p = cxx14::make_shared<Movable>(cxx14::move(src));
    CK(p.get() != 0 && p->moved == 1);
    cxx14::unique_ptr<Movable> u(cxx14::make_unique<Movable>(cxx14::move(src)));
    CK(u.get() != 0 && u->moved == 1);
  }
  // 构造抛异常：分配回滚（ASan leak 检测兜底）
  {
    int x = 0;
    bool threw = false;
    try { cxx14::shared_ptr<ThrowAfterRef> p = cxx14::make_shared<ThrowAfterRef>(cxx14::ref(x)); }
    catch (int) { threw = true; }
    catch (...) { threw = true; }
    CK(threw);
    bool threw2 = false;
    try { cxx14::unique_ptr<ThrowAfterRef> p(cxx14::make_unique<ThrowAfterRef>(cxx14::ref(x))); }
    catch (int) { threw2 = true; }
    catch (...) { threw2 = true; }
    CK(threw2);
  }
}

// ---------------------------------------------------------------------------
// shared_ptr 空指针 / 别名 / 数组交互 / casts / esft const
// ---------------------------------------------------------------------------
static int g_null_deleter = 0;
struct NullDel
{
  void operator()(int* p) const { ++g_null_deleter; delete p; }
};

static void test_shared_edges()
{
  // nullptr + 删除器：get()==0、use_count==1、析构时删除器被调用且参数为空
  {
    g_null_deleter = 0;
    {
      cxx14::shared_ptr<int> p(static_cast<int*>(0), NullDel());
      CK(p.get() == 0 && p.use_count() == 1);
      CK(!p);
    }
    CK(g_null_deleter == 1);
  }
  // 别名构造：不同指针、同控制块
  {
    cxx14::shared_ptr<int> owner(new int(5));
    cxx14::shared_ptr<int> alias(owner, static_cast<int*>(0));
    CK(alias.get() == 0 && owner.use_count() == 2);
    CK(owner.owner_before(alias) == false && alias.owner_before(owner) == false);
  }
  // casts：失败 dynamic 返回空且不改变源
  {
    cxx14::shared_ptr<B1> b(new X1());
    cxx14::shared_ptr<D1> d = cxx14::dynamic_pointer_cast<D1>(b);
    CK(d.get() == 0 && b.use_count() == 1);
    cxx14::shared_ptr<B1> b2(new D1());
    cxx14::shared_ptr<D1> d2 = cxx14::dynamic_pointer_cast<D1>(b2);
    CK(d2.get() != 0 && b2.use_count() == 2);
  }
  // const shared_from_this
  {
    cxx14::shared_ptr<CE> p = cxx14::make_shared<CE>();
    CK(p->self() == p.get());
  }
  // weak_ptr 从 shared_ptr 构造
  {
    cxx14::shared_ptr<int> sp(new int(1));
    cxx14::weak_ptr<int> w(sp);
    CK(w.expired() == false && sp.use_count() == 1);
    cxx14::shared_ptr<int> l = w.lock();
    CK(l.get() != 0 && *l == 1 && sp.use_count() == 2);
  }
  // owner_less shared/weak 混用
  {
    cxx14::shared_ptr<int> a(new int(1));
    cxx14::weak_ptr<int> wa(a);
    cxx14::owner_less<cxx14::shared_ptr<int> > less;
    CK(!less(a, a) && !less(a, wa) && !less(wa, a));
    cxx14::shared_ptr<int> b(new int(1));
    CK(less(a, b) || less(b, a));
  }
  // shared_ptr 接管 unique_ptr<T[]>：delete[] 语义
  {
    g_arr_dtor = 0;
    {
      cxx14::unique_ptr<ArrA[]> u(new ArrA[4]);
      cxx14::shared_ptr<ArrA> sp(cxx14::move(u));
      CK(sp.get() != 0 && u.get() == 0);
    }
    CK(g_arr_dtor == 4);
  }
  // hash：同一控制块同 get() → 相同
  {
    cxx14::shared_ptr<int> a(new int(1));
    cxx14::shared_ptr<int> b = a;
    cxx14::hash<cxx14::shared_ptr<int> > h;
    CK(h(a) == h(b));
  }
}

// ---------------------------------------------------------------------------
// unique_ptr 边界 / EBO / 转换 / get_deleter
// ---------------------------------------------------------------------------
static int g_conv_del = 0;
struct Tracked
{
  static int live;
  int v;
  Tracked() : v(0) { ++live; }
  ~Tracked() { --live; }
};
int Tracked::live = 0;
struct ConvDel
{
  void operator()(Tracked* p) const { ++g_conv_del; delete p; }
};

static void test_unique_edges()
{
  // EBO：空删除器仍为指针大小
  {
    CK(sizeof(cxx14::unique_ptr<int>) == sizeof(int*));
    CK(sizeof(cxx14::unique_ptr<int, EmptyDel>) == sizeof(int*));
    CK(sizeof(cxx14::unique_ptr<int[]>) == sizeof(int*));
    CK(sizeof(cxx14::shared_ptr<int>) == 2 * sizeof(void*));
    CK(sizeof(cxx14::weak_ptr<int>) == 2 * sizeof(void*));
  }
  // reset 同指针 / 二次 reset / release 后析构
  {
    Tracked::live = 0;
    Tracked* raw = new Tracked();
    {
      cxx14::unique_ptr<Tracked, ConvDel> u(raw, ConvDel());
      u.reset();                       // 删除一次
      CK(Tracked::live == 0);
      u.reset();                       // 空 reset 安全
      CK(u.get() == 0);
    }
    CK(g_conv_del == 1);
    CK(Tracked::live == 0);
  }
  // release 后手动 delete，不双删
  {
    Tracked* raw = new Tracked();
    {
      cxx14::unique_ptr<Tracked> u(raw);
      CK(u.release() == raw);
      CK(u.get() == 0);
    }
    delete raw;
    CK(Tracked::live == 0);
  }
  // 派生→基转换移动（删除器转换）
  {
    cxx14::unique_ptr<D2> d(new D2());
    cxx14::unique_ptr<B2> b(cxx14::move(d));
    CK(b.get() != 0 && d.get() == 0);
  }
  // get_deleter
  {
    cxx14::unique_ptr<Tracked, ConvDel> u(new Tracked(), ConvDel());
    CK(&u.get_deleter() != 0);
    const cxx14::unique_ptr<Tracked, ConvDel>& cu = u;
    CK(&cu.get_deleter() == &u.get_deleter());
  }
  // 自移动赋值（标准：有效但未指定；不得崩溃/泄漏）
  {
    Tracked::live = 0;
    {
      cxx14::unique_ptr<Tracked> u(new Tracked());
      cxx14::unique_ptr<Tracked>& ref = u;
      u = cxx14::move(ref);
      CK(Tracked::live <= 1);
    }
    CK(Tracked::live == 0);
  }
  // swap 自交换
  {
    cxx14::unique_ptr<int> u(new int(3));
    int* raw = u.get();
    u.swap(u);
    CK(u.get() == raw && *u == 3);
  }
}

// allocate_shared 分配失败：异常传播且无泄漏；bad_weak_ptr / shared_ptr<void> 转换
static int g_throw_alloc_calls = 0;
template <typename T>
struct ThrowAlloc
{
  typedef T value_type;
  ThrowAlloc() { }
  template <typename U> ThrowAlloc(const ThrowAlloc<U>&) { }
  template <typename U> struct rebind { typedef ThrowAlloc<U> other; };
  T* allocate(std::size_t) { ++g_throw_alloc_calls; throw std::bad_alloc(); }
  void deallocate(T*, std::size_t) { }
};

static void test_failure_paths()
{
  // 分配器 allocate 抛 bad_alloc：异常传播、无泄漏
  {
    g_throw_alloc_calls = 0;
    bool threw = false;
    try
    {
      cxx14::shared_ptr<int> p = cxx14::allocate_shared<int>(ThrowAlloc<int>(), 3);
      (void)p;
    }
    catch (const std::bad_alloc&) { threw = true; }
    catch (...) { threw = true; }
    CK(threw);
    CK(g_throw_alloc_calls >= 1);
  }
  // 未绑定 owner 的 shared_from_this → bad_weak_ptr
  {
    bool threw = false;
    try { SE s; cxx14::shared_ptr<SE> p = s.shared_from_this(); (void)p; }
    catch (const cxx14::bad_weak_ptr&) { threw = true; }
    catch (...) { threw = true; }
    CK(threw);
    cxx14::bad_weak_ptr e;
    CK(e.what() != 0 && std::strlen(e.what()) > 0);
  }
  // shared_ptr<void> 只能来自转换，不能来自裸 void*
  {
    cxx14::shared_ptr<int> p(new int(4));
    cxx14::shared_ptr<void> v = p;
    CK(v.get() == p.get() && p.use_count() == 2);
    cxx14::weak_ptr<void> wv = p;
    CK(!wv.expired());
  }
  // 过期 weak_ptr 构造 shared_ptr → bad_weak_ptr
  {
    cxx14::weak_ptr<int> w;
    {
      cxx14::shared_ptr<int> p(new int(1));
      w = p;
    }
    bool threw = false;
    try { cxx14::shared_ptr<int> q(w); (void)q; }
    catch (const cxx14::bad_weak_ptr&) { threw = true; }
    catch (...) { threw = true; }
    CK(threw);
  }
}

int main()
{
  test_factory_ref();
  test_shared_edges();
  test_unique_edges();
  test_failure_paths();
  std::printf("SUMMARY edge_smart failures=%d\n", g_fails);
  return g_fails ? 1 : 0;
}
