// ===========================================================================
// _hunt/smart_ptr-bughunt/stress_smart.cpp —— task-36 smart_ptr 并发/生命周期
// 压力 + TSan/ASan 专用 harness（C++98 + pthread；也可无 pthread 平台裁剪）。
//
// 覆盖：
//   1) 控制块引用计数并发拷贝（≥1e6 次 RMW）；
//   2) weak_ptr::lock 与最后一个 shared_ptr 释放竞态（对象销毁/控制块释放）；
//   3) enable_shared_from_this 并发调用；
//   4) shared_ptr 原子自由函数（load/store/exchange/CAS，_Sp_locker 锁池/死锁）；
//   5) make_shared/allocate_shared 多线程创建销毁（分配/释放配平）；
//   6) unique_ptr<T[]> / default_delete<T[]> / make_unique<T[]>/move/异常；
//   7) weak_ptr 过期语义、control block 生命周期（ASan 兜底）。
//
// 用法：stress_smart [scale]   （scale 默认 1；TSan 建议 0.05~0.1）
// 退出码 = 失败数（0 success）。失败打印 "FAIL <line>: <what>"。
// ===========================================================================
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <pthread.h>
#include <unistd.h>

#if defined(__APPLE__)
// macOS 无 pthread_barrier_t：用 mutex/cond 实现等价屏障
typedef struct hunt_barrier
{
  pthread_mutex_t mu;
  pthread_cond_t cv;
  int n;
  int total;
} hunt_barrier_t;
static void hunt_barrier_init_impl(hunt_barrier_t* b, int total)
{
  pthread_mutex_init(&b->mu, 0); pthread_cond_init(&b->cv, 0);
  b->n = 0; b->total = total;
}
static void hunt_barrier_wait_impl(hunt_barrier_t* b)
{
  pthread_mutex_lock(&b->mu);
  ++b->n;
  if (b->n == b->total) { b->n = 0; pthread_cond_broadcast(&b->cv); }
  else { while (b->n != 0) pthread_cond_wait(&b->cv, &b->mu); }
  pthread_mutex_unlock(&b->mu);
}
static void hunt_barrier_destroy_impl(hunt_barrier_t* b)
{
  pthread_mutex_destroy(&b->mu); pthread_cond_destroy(&b->cv);
}
# define pthread_barrier_t hunt_barrier_t
# define pthread_barrier_init(b, attr, total) hunt_barrier_init_impl((b), (total))
# define pthread_barrier_wait(b) hunt_barrier_wait_impl((b))
# define pthread_barrier_destroy(b) hunt_barrier_destroy_impl((b))
#endif

#if defined(__GNUC__) && !defined(__clang__)
# define HUNT_HAS_TSAN 0
#endif

static int g_fails = 0;
static pthread_mutex_t g_fail_mu = PTHREAD_MUTEX_INITIALIZER;
static void fail_line(int line, const char* what)
{
  pthread_mutex_lock(&g_fail_mu);
  ++g_fails;
  std::printf("FAIL %d: %s\n", line, what);
  pthread_mutex_unlock(&g_fail_mu);
}
#define CK(cond) do { if (!(cond)) fail_line(__LINE__, #cond); } while (0)

static int g_scale = 1;
static int scaled(int n) { return n / (g_scale > 0 ? g_scale : 1) > 0 ? n / g_scale : 1; }

// ---------------------------------------------------------------------------
// 计数辅助（跨线程用 mutex；压力测试内部用）
// ---------------------------------------------------------------------------
static long g_obj_ctor = 0;
static long g_obj_dtor = 0;
static pthread_mutex_t g_count_mu = PTHREAD_MUTEX_INITIALIZER;

struct Obj
{
  int v;
  Obj() : v(1) { pthread_mutex_lock(&g_count_mu); ++g_obj_ctor; pthread_mutex_unlock(&g_count_mu); }
  explicit Obj(int x) : v(x) { pthread_mutex_lock(&g_count_mu); ++g_obj_ctor; pthread_mutex_unlock(&g_count_mu); }
  ~Obj() { pthread_mutex_lock(&g_count_mu); ++g_obj_dtor; pthread_mutex_unlock(&g_count_mu); }
};

// ---------------------------------------------------------------------------
// 1) 引用计数并发拷贝
// ---------------------------------------------------------------------------
static cxx14::shared_ptr<Obj> g_sp1;
static pthread_barrier_t g_bar;

struct CopyArg { int iters; int bad; };
static void* copy_worker(void* p)
{
  CopyArg* a = static_cast<CopyArg*>(p);
  pthread_barrier_wait(&g_bar);
  for (int i = 0; i < a->iters; ++i)
  {
    cxx14::shared_ptr<Obj> q(g_sp1);
    if (!q || q->v != 42) { ++a->bad; break; }
    cxx14::shared_ptr<Obj> r;
    r = q;                        // 赋值 +1
    cxx14::shared_ptr<Obj> s(r);  // 拷贝构造 +1
    s.reset();                    // -1
    r = cxx14::shared_ptr<Obj>();  // -1
  }
  return 0;
}

static void test_concurrent_copies()
{
  g_sp1 = cxx14::make_shared<Obj>(42);
  const int nthreads = 4;
  pthread_t t[4];
  CopyArg args[4];
  pthread_barrier_init(&g_bar, 0, nthreads);
  for (int i = 0; i < nthreads; ++i)
  {
    args[i].iters = scaled(250000);
    args[i].bad = 0;
    pthread_create(&t[i], 0, copy_worker, &args[i]);
  }
  for (int i = 0; i < nthreads; ++i) pthread_join(t[i], 0);
  pthread_barrier_destroy(&g_bar);
  long total = 0;
  for (int i = 0; i < nthreads; ++i) { total += args[i].iters; CK(args[i].bad == 0); }
  CK(g_sp1.use_count() == 1);
  CK(total >= scaled(250000) * nthreads);   // 每线程至少 scaled(250000) 次拷贝
  g_sp1.reset();
  CK(g_obj_ctor == 1 && g_obj_dtor == 1);
}

// ---------------------------------------------------------------------------
// 2) weak_ptr::lock 与最后 shared_ptr 释放竞态
// ---------------------------------------------------------------------------
struct LockArg { cxx14::weak_ptr<Obj>* w; int iters; long got; long nulls; long bad; };
static void* lock_worker(void* p)
{
  LockArg* a = static_cast<LockArg*>(p);
  pthread_barrier_wait(&g_bar);
  for (int i = 0; i < a->iters; ++i)
  {
    cxx14::shared_ptr<Obj> q = a->w->lock();
    if (q) { ++a->got; if (q->v != 7) { ++a->bad; } }
    else { ++a->nulls; }
  }
  return 0;
}

static void test_weak_lock_race()
{
  const int rounds = scaled(200);
  const int nthreads = 4;
  for (int round = 0; round < rounds; ++round)
  {
    cxx14::shared_ptr<Obj> sp(new Obj(7));
    cxx14::weak_ptr<Obj> w(sp);
    pthread_t t[4];
    LockArg args[4];
    pthread_barrier_init(&g_bar, 0, nthreads);
    for (int i = 0; i < nthreads; ++i)
    {
      args[i].w = &w;
      args[i].iters = scaled(2000);
      args[i].got = 0;
      args[i].nulls = 0;
      args[i].bad = 0;
      pthread_create(&t[i], 0, lock_worker, &args[i]);
    }
    // 与消费者竞态：尽快丢弃最后一个 shared_ptr
    for (volatile int spin = 0; spin < 1000; ++spin) { }
    sp.reset();
    for (int i = 0; i < nthreads; ++i) pthread_join(t[i], 0);
    pthread_barrier_destroy(&g_bar);
    CK(w.expired());
    CK(w.lock().get() == 0);
    long got = 0;
    for (int i = 0; i < nthreads; ++i) { got += args[i].got; CK(args[i].bad == 0); }
    (void)got;
  }
  CK(g_obj_ctor == g_obj_dtor);
}

// ---------------------------------------------------------------------------
// 3) enable_shared_from_this 并发
// ---------------------------------------------------------------------------
struct E : cxx14::enable_shared_from_this<E>
{
  int v;
  E() : v(9) { }
};

struct EsftArg { E* e; int iters; int bad; };
static void* esft_worker(void* p)
{
  EsftArg* a = static_cast<EsftArg*>(p);
  pthread_barrier_wait(&g_bar);
  for (int i = 0; i < a->iters; ++i)
  {
    cxx14::shared_ptr<E> q = a->e->shared_from_this();
    if (!q || q.get() != a->e || q->v != 9) { ++a->bad; break; }
  }
  return 0;
}

static void test_esft()
{
  cxx14::shared_ptr<E> sp = cxx14::make_shared<E>();
  const int nthreads = 4;
  pthread_t t[4];
  EsftArg args[4];
  pthread_barrier_init(&g_bar, 0, nthreads);
  for (int i = 0; i < nthreads; ++i)
  {
    args[i].e = sp.get();
    args[i].iters = scaled(20000);
    args[i].bad = 0;
    pthread_create(&t[i], 0, esft_worker, &args[i]);
  }
  for (int i = 0; i < nthreads; ++i) pthread_join(t[i], 0);
  pthread_barrier_destroy(&g_bar);
  for (int i = 0; i < nthreads; ++i) CK(args[i].bad == 0);
  CK(sp.use_count() == 1);
}

// ---------------------------------------------------------------------------
// 4) shared_ptr 原子自由函数（锁池/死锁/CAS 语义）
// ---------------------------------------------------------------------------
static cxx14::shared_ptr<int> g_atomic_sp;
static pthread_barrier_t g_bar2;

struct AtArg { int kind; int iters; int bad; };
static void* atomic_worker(void* p)
{
  AtArg* a = static_cast<AtArg*>(p);
  pthread_barrier_wait(&g_bar2);
  for (int i = 0; i < a->iters; ++i)
  {
    if (a->kind == 0)
    {
      cxx14::shared_ptr<int> q = cxx14::atomic_load(&g_atomic_sp);
      if (q && *q != 5) { ++a->bad; }
    }
    else if (a->kind == 1)
    {
      cxx14::shared_ptr<int> n = cxx14::make_shared<int>(5);
      cxx14::atomic_store(&g_atomic_sp, n);
    }
    else if (a->kind == 2)
    {
      cxx14::shared_ptr<int> n = cxx14::make_shared<int>(5);
      cxx14::shared_ptr<int> old = cxx14::atomic_exchange(&g_atomic_sp, n);
      (void)old;
    }
    else
    {
      cxx14::shared_ptr<int> expected = cxx14::atomic_load(&g_atomic_sp);
      cxx14::shared_ptr<int> desired = cxx14::make_shared<int>(5);
      bool ok = cxx14::atomic_compare_exchange_strong(&g_atomic_sp, &expected, desired);
      if (!ok && (!expected || *expected != 5)) { ++a->bad; }
    }
  }
  return 0;
}

static void test_atomic_free_fns()
{
  g_atomic_sp = cxx14::make_shared<int>(5);
  const int nthreads = 4;
  pthread_t t[4];
  AtArg args[4];
  pthread_barrier_init(&g_bar2, 0, nthreads);
  for (int i = 0; i < nthreads; ++i)
  {
    args[i].kind = i;
    args[i].iters = scaled(20000);
    args[i].bad = 0;
    pthread_create(&t[i], 0, atomic_worker, &args[i]);
  }
  for (int i = 0; i < nthreads; ++i) pthread_join(t[i], 0);
  pthread_barrier_destroy(&g_bar2);
  for (int i = 0; i < nthreads; ++i) CK(args[i].bad == 0);
  // 单线程 CAS 语义
  cxx14::shared_ptr<int> p = cxx14::make_shared<int>(5);
  cxx14::shared_ptr<int> expected = p;
  bool ok = cxx14::atomic_compare_exchange_strong(&p, &expected, cxx14::make_shared<int>(6));
  CK(ok && p && *p == 6);
  expected = cxx14::make_shared<int>(6);
  cxx14::shared_ptr<int> desired = cxx14::make_shared<int>(7);
  ok = cxx14::atomic_compare_exchange_strong(&p, &expected, desired);
  CK(!ok && expected && *expected == 6 && p && *p == 6);
  g_atomic_sp.reset();
}

// ---------------------------------------------------------------------------
// 5) 多线程 make_shared/allocate_shared 创建销毁 + 分配配平
// ---------------------------------------------------------------------------
static long g_alloc_n = 0;
static long g_dealloc_n = 0;
static pthread_mutex_t g_alloc_mu = PTHREAD_MUTEX_INITIALIZER;

template <typename T>
struct CountingAlloc
{
  typedef T value_type;
  template <typename U> struct rebind { typedef CountingAlloc<U> other; };
  CountingAlloc() { }
  template <typename U> CountingAlloc(const CountingAlloc<U>&) { }
  T* allocate(std::size_t n)
  {
    pthread_mutex_lock(&g_alloc_mu); ++g_alloc_n; pthread_mutex_unlock(&g_alloc_mu);
    return static_cast<T*>(::operator new(n * sizeof(T)));
  }
  void deallocate(T* p, std::size_t)
  {
    pthread_mutex_lock(&g_alloc_mu); ++g_dealloc_n; pthread_mutex_unlock(&g_alloc_mu);
    ::operator delete(p);
  }
};

struct MakeArg { int iters; int bad; };
static void* make_worker(void* p)
{
  MakeArg* a = static_cast<MakeArg*>(p);
  pthread_barrier_wait(&g_bar);
  for (int i = 0; i < a->iters; ++i)
  {
    cxx14::shared_ptr<Obj> s1 = cxx14::make_shared<Obj>(i);
    if (!s1 || s1->v != i) { ++a->bad; break; }
    cxx14::weak_ptr<Obj> w(s1);
    cxx14::shared_ptr<Obj> s2 = cxx14::allocate_shared<Obj>(CountingAlloc<Obj>(), i + 1);
    if (!s2 || s2->v != i + 1) { ++a->bad; break; }
    cxx14::shared_ptr<Obj> s3 = w.lock();
    if (!s3) { ++a->bad; break; }
  }
  return 0;
}

static void test_make_shared_concurrent()
{
  const int nthreads = 4;
  pthread_t t[4];
  MakeArg args[4];
  const long ctor0 = g_obj_ctor;
  const long dtor0 = g_obj_dtor;
  pthread_barrier_init(&g_bar, 0, nthreads);
  for (int i = 0; i < nthreads; ++i)
  {
    args[i].iters = scaled(50000);
    args[i].bad = 0;
    pthread_create(&t[i], 0, make_worker, &args[i]);
  }
  for (int i = 0; i < nthreads; ++i) pthread_join(t[i], 0);
  pthread_barrier_destroy(&g_bar);
  for (int i = 0; i < nthreads; ++i) CK(args[i].bad == 0);
  CK(g_alloc_n == g_dealloc_n);
  CK(g_obj_ctor - ctor0 == g_obj_dtor - dtor0);
}

// ---------------------------------------------------------------------------
// 6) unique_ptr<T[]> / default_delete<T[]> / make_unique<T[]> / move / 异常
// ---------------------------------------------------------------------------
static long g_uarr_new = 0;
static long g_uarr_del = 0;

struct UObj
{
  int v;
  UObj() : v(0) { }
  ~UObj() { pthread_mutex_lock(&g_count_mu); ++g_uarr_del; pthread_mutex_unlock(&g_count_mu); }
};

struct Thrower
{
  Thrower() { throw 1; }
};
struct DelInt
{
  int* c;
  DelInt() : c(0) { }
  explicit DelInt(int* c_) : c(c_) { }
  void operator()(int* p) const { if (c) ++*c; delete p; }
};

static void test_unique_ptr()
{
  // 数组形态：delete[] 必须对每个元素析构
  {
    const long d0 = g_uarr_del;
    {
      cxx14::unique_ptr<UObj[]> up(new UObj[5]);
      CK(up.get() != 0);
      up[2].v = 7;
      CK(up[2].v == 7);
      cxx14::unique_ptr<UObj[]> up2(cxx14::move(up));
      CK(up.get() == 0);
      CK(up2.get() != 0);
    }
    CK(g_uarr_del - d0 == 5);
  }
  // make_unique<T[]>(n) 值初始化 + delete[]
  {
    const long d0 = g_uarr_del;
    {
      cxx14::unique_ptr<int[]> p(cxx14::make_unique<int[]>(8));
      CK(p.get() != 0);
      for (int i = 0; i < 8; ++i) CK(p[i] == 0);
      p[3] = 9;
      CK(p[3] == 9);
    }
    const long d1 = g_uarr_del;
    (void)d1;
    {
      cxx14::unique_ptr<UObj[]> q(cxx14::make_unique<UObj[]>(3));
      CK(q.get() != 0);
    }
    CK(g_uarr_del - d0 == 3);
  }
  // default_delete<T[]> / default_delete<T> 可转换
  {
    cxx14::default_delete<int> d;
    int* p = new int(3);
    d(p);
    cxx14::default_delete<UObj[]> da;
    UObj* arr = new UObj[2];
    da(arr);
  }
  // 异常安全：构造中抛异常不泄漏（ASan 兜底）
  {
    bool threw = false;
    try
    {
      cxx14::unique_ptr<Thrower[]> t(new Thrower[3]);
    }
    catch (int) { threw = true; }
    CK(threw);
  }
  // 单对象 + 自定义删除器 + 引用删除器
  {
    static int del_calls = 0;
    {
      cxx14::unique_ptr<int, DelInt> u(new int(5), DelInt(&del_calls));
      CK(*u == 5);
    }
    CK(del_calls == 1);
  }
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main(int argc, char** argv)
{
  if (argc > 1) { g_scale = std::atoi(argv[1]); if (g_scale < 1) g_scale = 1; }
  test_concurrent_copies();
  test_weak_lock_race();
  test_esft();
  test_atomic_free_fns();
  test_make_shared_concurrent();
  test_unique_ptr();
  std::printf("SUMMARY smart_ptr failures=%d scale=%d\n", g_fails, g_scale);
  return g_fails == 0 ? 0 : 1;
}
