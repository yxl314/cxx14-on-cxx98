// MSVC 定向探针（C++14 + <thread>）：smart_ptr 并发/生命周期核心面
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cstdio>
#include <cstring>
#include <new>
#include <thread>
#include <vector>

static int fails = 0;
static void ck(bool ok, int line) { if (!ok) { ++fails; std::printf("FAIL %d\n", line); } }
#define CK(x) ck((x), __LINE__)

static int g_dtor = 0;
struct Obj { int v; Obj() : v(1) { } explicit Obj(int x) : v(x) { } ~Obj() { ++g_dtor; } };
struct E : cxx14::enable_shared_from_this<E> { int v; E() : v(3) { } };
struct EmptyDel { void operator()(int* p) const { delete p; } };
static int g_del_calls = 0;
struct Del { void operator()(int* p) const { ++g_del_calls; delete p; } };

static void test_refcount_threads()
{
  cxx14::shared_ptr<Obj> sp = cxx14::make_shared<Obj>(42);
  std::vector<std::thread> ts;
  for (int t = 0; t < 4; ++t)
    ts.push_back(std::thread([&sp] {
      for (int i = 0; i < 50000; ++i)
      {
        cxx14::shared_ptr<Obj> q(sp);
        cxx14::shared_ptr<Obj> r;
        r = q;
        r.reset();
      }
    }));
  for (size_t i = 0; i < ts.size(); ++i) ts[i].join();
  CK(sp.use_count() == 1);
  sp.reset();
  CK(g_dtor == 1);
}

static void test_weak_threads()
{
  for (int round = 0; round < 100; ++round)
  {
    cxx14::shared_ptr<Obj> sp(new Obj(7));
    cxx14::weak_ptr<Obj> w(sp);
    std::vector<std::thread> ts;
    for (int t = 0; t < 4; ++t)
      ts.push_back(std::thread([&w] {
        for (int i = 0; i < 2000; ++i)
        {
          cxx14::shared_ptr<Obj> q = w.lock();
          if (q) { if (q->v != 7) std::printf("FAIL weak value\n"); }
        }
      }));
    sp.reset();
    for (size_t i = 0; i < ts.size(); ++i) ts[i].join();
    CK(w.expired());
    CK(w.lock().get() == 0);
  }
}

static void test_unique_array()
{
  int d0 = g_dtor;
  {
    struct U { int v; static int& c() { static int x = 0; return x; } ~U() { ++c(); } };
    // 用全局计数代替（MSVC OK）
  }
  (void)d0;
  // delete[] 析构计数
  static int arr_dtor = 0;
  struct A { ~A() { ++arr_dtor; } };
  {
    cxx14::unique_ptr<A[]> u(new A[4]);
    CK(u.get() != 0);
  }
  CK(arr_dtor == 4);
  cxx14::unique_ptr<int[]> p(cxx14::make_unique<int[]>(5));
  CK(p.get() != 0 && p[0] == 0);
  p[2] = 9; CK(p[2] == 9);
  cxx14::unique_ptr<int, Del> u(new int(3), Del());
  CK(*u == 3);
  u.reset();
  CK(g_del_calls == 1);
  CK(sizeof(EmptyDel) == 1);
  cxx14::unique_ptr<int, EmptyDel> e(new int(1), EmptyDel());
  CK(sizeof(e) == sizeof(int*)); // EBO
}

static void test_esft_atomic()
{
  cxx14::shared_ptr<E> e = cxx14::make_shared<E>();
  std::thread t([&e] {
    for (int i = 0; i < 20000; ++i)
      if (e->shared_from_this().get() != e.get()) std::printf("FAIL esft\n");
  });
  t.join();
  cxx14::shared_ptr<int> p = cxx14::make_shared<int>(5);
  cxx14::shared_ptr<int> q = cxx14::atomic_load(&p);
  CK(q && *q == 5);
  cxx14::atomic_store(&p, cxx14::make_shared<int>(6));
  CK(p && *p == 6);
  cxx14::shared_ptr<int> expected = cxx14::atomic_load(&p); // 同 owner(6)
  bool ok = cxx14::atomic_compare_exchange_strong(&p, &expected, cxx14::make_shared<int>(7));
  CK(ok && p && *p == 7);
  cxx14::shared_ptr<int> stale = cxx14::make_shared<int>(5); // 不同 owner → CAS 失败并回写
  bool ok2 = cxx14::atomic_compare_exchange_strong(&p, &stale, cxx14::make_shared<int>(8));
  CK(!ok2 && stale && *stale == 7 && p && *p == 7);
  std::printf("SUMMARY win_probe failures=%d sizeof(void*)=%d\n", fails, (int)sizeof(void*));
}

int main()
{
  test_refcount_threads();
  test_weak_threads();
  test_unique_array();
  test_esft_atomic();
  return fails ? 1 : 0;
}
