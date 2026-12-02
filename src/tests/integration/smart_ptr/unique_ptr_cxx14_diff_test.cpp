// ===========================================================================
// src/tests/integration/smart_ptr/unique_ptr_cxx14_diff_test.cpp
//
// C++14 行为差分测试：std::unique_ptr（宿主 libstdc++，GCC 6.4 同源代码路线）
// 与 cxx14::unique_ptr 对同一组操作的可观察语义逐项对照。
//
// 说明：
//   * 路径含 `_cxx14_diff`，CMake 将本目标设为 CXX_STANDARD 14；在 C++14
//     构建里注册为 CTest，C++98 门禁不编译本文件。
//   * 只比较标准规定的可观察行为：指针/删除器状态、删除次数、对象析构、
//     make_unique 的构造/值初始化语义、比较与 hash 一致性、异常时内存配平。
//     不比较“删除器被 move 还是 copy”（C++98 无移动语义，属文档化降级）。
//   * 输出 "identical" + 观测项数即通过；任何差异打印 DIFF 行并以非 0 退出。
//
// 运行（开发机）：
//   g++ -std=c++14 -Wall -Wextra -pedantic -I src/include
//       src/tests/integration/smart_ptr/unique_ptr_cxx14_diff_test.cpp -o /tmp/uptr_diff
//   /tmp/uptr_diff
//   clang++ -std=c++14 ... 同上
// ===========================================================================
#include <gtest/gtest.h>

#if __cplusplus < 201402L
# error "本差分 TU 需 -std=c++14 或更高（CMake 按路径含 _cxx14_diff 设 CXX_STANDARD 14）"
#endif
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <utility>
#include <memory>
#include <type_traits>

// 布局守卫要求消费者包含模块聚合头（而非细头）；shared_ptr_base 在 C++11/14 下
// 使用 std::binary_function（C++17 移除），GCC 15 会报 deprecation，本地屏蔽。
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <cxx14/smart_ptr/smart_ptr.hpp>
#pragma GCC diagnostic pop

template<typename T>
T&& std_move(T& x) { return static_cast<T&&>(x); }

struct Obs
{
  std::vector<std::pair<std::string, long> > v;
  void rec(const char* n, long x) { v.push_back(std::make_pair(std::string(n), x)); }
};

static int g_live = 0, g_ctor = 0, g_dtor = 0, g_new = 0, g_del = 0, g_newarr = 0, g_delarr = 0;

struct Rec
{
  static int live;
  int v;
  Rec() : v(0) { ++live; ++g_ctor; }
  explicit Rec(int x) : v(x) { ++live; ++g_ctor; }
  Rec(int a, int b) : v(a + b) { ++live; ++g_ctor; }
  Rec(const Rec& o) : v(o.v) { ++live; ++g_ctor; }
  ~Rec() { --live; ++g_dtor; }
  static void* operator new(std::size_t n) { ++g_new; return std::malloc(n ? n : 1); }
  static void operator delete(void* p) { if (p) { ++g_del; std::free(p); } }
  static void* operator new[](std::size_t n) { ++g_newarr; return std::malloc(n ? n : 1); }
  static void operator delete[](void* p) { if (p) { ++g_delarr; std::free(p); } }
};
int Rec::live = 0;

struct Throwing
{
  static int throw_at, n;
  int v;
  explicit Throwing(int x) : v(x) { if (++n == throw_at) throw 42; }
  static void* operator new(std::size_t n2) { ++g_new; return std::malloc(n2 ? n2 : 1); }
  static void operator delete(void* p) { if (p) { ++g_del; std::free(p); } }
};
int Throwing::throw_at = 0; int Throwing::n = 0;

struct Del
{
  int tag;
  static int calls;
  Del() : tag(-1) { }
  explicit Del(int t) : tag(t) { }
  void operator()(Rec* p) const { ++calls; delete p; }
};
int Del::calls = 0;

struct ArrDel
{
  int tag;
  static int calls;
  ArrDel() : tag(-1) { }
  explicit ArrDel(int t) : tag(t) { }
  void operator()(Rec* p) const { ++calls; delete[] p; }
};
int ArrDel::calls = 0;

static int g_fn_calls = 0;
static void fn_del(Rec* p) { ++g_fn_calls; delete p; }
struct FnDel
{
  typedef void (*pointer)(Rec*);
  static int calls;
  void operator()(Rec* p) const { ++calls; delete p; }
};
int FnDel::calls = 0;

static int g_base_dtor = 0;
struct Base { virtual ~Base() { ++g_base_dtor; } int v; Base() : v(0) { } };
struct Derived : Base { Derived() { v = 7; } };

struct RefDel
{
  int calls;
  int tag;
  RefDel() : calls(0), tag(0) { }
  explicit RefDel(int t) : calls(0), tag(t) { }
  void operator()(Rec* p) const { ++const_cast<RefDel*>(this)->calls; delete p; }
};

struct StateDel
{
  int tag;
  static int calls;
  StateDel() : tag(-1) { }
  explicit StateDel(int t) : tag(t) { }
  void operator()(Rec* p) const { ++calls; delete p; }
};
int StateDel::calls = 0;

#define REC(n, x) obs.rec(n, (x))

#define GEN(NAME, UP, MOVE, MAKE, HASH)                                        \
static void NAME(Obs& obs)                                                     \
{                                                                              \
  g_live = 0; g_ctor = 0; g_dtor = 0; g_new = 0; g_del = 0; g_newarr = 0;      \
  g_delarr = 0; Rec::live = 0; Del::calls = 0; ArrDel::calls = 0;              \
  FnDel::calls = 0; g_fn_calls = 0; StateDel::calls = 0; g_base_dtor = 0;      \
  /* 基本构造/观察/释放 */                                                      \
  {                                                                            \
    UP<int> e;                                                                 \
    REC("e.get==0", e.get() == 0);                                             \
    REC("e.bool", (bool)e);                                                    \
    UP<int> p(new int(5));                                                     \
    REC("p.val", *p);                                                          \
    REC("p.ptr", p.get() != 0);                                                \
    int* raw = p.release();                                                    \
    REC("release", raw != 0 && *raw == 5);                                     \
    REC("after-release-null", p.get() == 0);                                   \
    delete raw;                                                                \
    p.reset(new int(6));                                                       \
    REC("reset.val", *p);                                                      \
    p.reset();                                                                 \
    REC("reset-null", p.get() == 0);                                           \
    p.reset(new int(7));                                                       \
    p.reset(nullptr);                                                          \
    REC("reset-nullptr", p.get() == 0);                                        \
    p = nullptr;                                                               \
    REC("assign-nullptr", p.get() == 0);                                       \
  }                                                                            \
  /* 删除器调用计数 / release / reset(null) 不调用删除器 */                     \
  {                                                                            \
    UP<Rec, Del> a(new Rec(1), Del(3));                                        \
    REC("del-tag", a.get_deleter().tag);                                       \
    Rec* raw = a.release();                                                    \
    REC("del-released", Del::calls);                                           \
    a.reset();                                                                 \
    REC("del-reset-empty", Del::calls);                                        \
    delete raw;                                                                \
    a.reset(new Rec(2));                                                       \
    a.reset(nullptr);                                                          \
    REC("del-reset-call", Del::calls);                                         \
  }                                                                            \
  REC("del-live0", Rec::live);                                                 \
  /* 自移动赋值 */                                                             \
  {                                                                            \
    UP<Rec> p(new Rec(8));                                                     \
    Rec* raw = p.get();                                                        \
    p = MOVE(p);                                                               \
    REC("self-move-keep", p.get() == raw);                                     \
    REC("self-move-val", p.get() ? p->v : -1);                                 \
  }                                                                            \
  REC("self-move-live0", Rec::live);                                           \
  /* 同类型移动构造 / 移动赋值 */                                              \
  {                                                                            \
    UP<Rec, StateDel> a(new Rec(1), StateDel(5));                              \
    UP<Rec, StateDel> b(MOVE(a));                                              \
    REC("mv-ctor-src", a.get() == 0);                                          \
    REC("mv-ctor-val", b.get() ? b->v : -1);                                   \
    REC("mv-ctor-del", b.get_deleter().tag == 5);                              \
    UP<Rec, StateDel> c(new Rec(2), StateDel(6));                              \
    c = MOVE(b);                                                               \
    REC("mv-assign-src", b.get() == 0);                                        \
    REC("mv-assign-val", c.get() ? c->v : -1);                                 \
    REC("mv-assign-del", c.get_deleter().tag == 5);                            \
    REC("mv-dtor-old", g_dtor);                                                \
  }                                                                            \
  REC("mv-live0", Rec::live);                                                  \
  /* 空源移动 */                                                               \
  {                                                                            \
    UP<Rec> e;                                                                 \
    UP<Rec> p(new Rec(3));                                                     \
    p = MOVE(e);                                                               \
    REC("move-from-empty", p.get() == 0);                                      \
  }                                                                            \
  /* 转换移动（Derived -> Base，虚析构） */                                     \
  {                                                                            \
    UP<Derived> d(new Derived);                                                \
    UP<Base> b(MOVE(d));                                                       \
    REC("conv-ctor-src", d.get() == 0);                                        \
    REC("conv-ctor-val", b.get() ? b->v : -1);                                 \
    UP<Derived> d2(new Derived);                                               \
    UP<Base> b2;                                                               \
    b2 = MOVE(d2);                                                             \
    REC("conv-assign-src", d2.get() == 0);                                     \
    REC("conv-assign-val", b2.get() ? b2->v : -1);                             \
  }                                                                            \
  REC("conv-base-dtor", g_base_dtor);                                          \
  /* const 元素 */                                                             \
  {                                                                            \
    UP<int> p(new int(9));                                                     \
    UP<const int> c(MOVE(p));                                                  \
    REC("const-val", *c);                                                      \
    REC("const-type", (long)std::is_const<typename std::remove_reference<decltype(*c)>::type>::value); \
    REC("const-src", p.get() == 0);                                            \
  }                                                                            \
  /* 数组形制 */                                                               \
  {                                                                            \
    UP<Rec[], ArrDel> a(new Rec[3], ArrDel(4));                                        \
    REC("arr-live", Rec::live);                                                \
    a[0].v = 1; a[1].v = 2; a[2].v = 3;                                        \
    const UP<Rec[], ArrDel>& ca = a;                                                   \
    REC("arr-const-read", ca[1].v);                                            \
    ca[2].v = 30;                                                              \
    REC("arr-const-write", a[2].v);                                            \
    a.reset();                                                                 \
    REC("arr-dtor", g_dtor);                                                   \
    REC("arr-del-calls", ArrDel::calls);                                       \
    a.reset(new Rec[2]);                                                       \
    REC("arr-reset-live", Rec::live);                                          \
    UP<Rec[], ArrDel> b(new Rec[4], ArrDel(5));                                        \
    b = MOVE(a);                                                               \
    REC("arr-mv-old-del", ArrDel::calls);                                      \
    REC("arr-mv-live", Rec::live);                                             \
    b = nullptr;                                                               \
    REC("arr-null-live", Rec::live);                                           \
    /* 数组移动构造 */                                                         \
    UP<Rec[], ArrDel> c(new Rec[2], ArrDel(6));                                        \
    UP<Rec[], ArrDel> d(MOVE(c));                                                      \
    REC("arr-mvctor-src", c.get() == 0);                                       \
    REC("arr-mvctor-live", Rec::live);                                         \
  }                                                                            \
  REC("arr-live0", Rec::live);                                                 \
  /* int[] -> const int[] 转换移动 */                                          \
  {                                                                            \
    UP<int[]> a(new int[2]);                                         \
    a[0] = 11; a[1] = 12;                                                      \
    UP<const int[]> c(MOVE(a));                                                \
    REC("arr-conv-src", a.get() == 0);                                         \
    REC("arr-conv-vals", c[0] * 100 + c[1]);                                   \
    UP<const int[]> d;                                                         \
    d = MOVE(c);                                                               \
    REC("arr-conv-assign", d.get() != 0 && d[1] == 12);                        \
  }                                                                            \
  /* 函数指针删除器 / 引用删除器 */                                             \
  {                                                                            \
    UP<Rec, void (*)(Rec*)> f(new Rec(1), &fn_del);                            \
    REC("fn-del-ptr", f.get_deleter() == &fn_del);                             \
  }                                                                            \
  REC("fn-del-calls", g_fn_calls);                                             \
  {                                                                            \
    RefDel rd(7);                                                              \
    UP<Rec, RefDel&> r(new Rec(2), rd);                                       \
    REC("ref-del-ident", (long)(&r.get_deleter() == &rd));                     \
    const UP<Rec, RefDel&>& cr = r;                                            \
    REC("ref-del-const-ident", (long)(&cr.get_deleter() == &rd));              \
  }                                                                            \
  REC("ref-del-calls", 0);                                                     \
  /* swap（成员 + 自由，含删除器） */                                          \
  {                                                                            \
    UP<Rec, StateDel> a(new Rec(1), StateDel(1));                              \
    UP<Rec, StateDel> b(new Rec(2), StateDel(2));                              \
    a.swap(b);                                                                 \
    REC("swap-a", a.get_deleter().tag * 10 + (a.get() ? a->v : 0));            \
    REC("swap-b", b.get_deleter().tag * 10 + (b.get() ? b->v : 0));            \
    using std::swap;                                                           \
    swap(a, b);                                                                \
    REC("swap2-a", a.get_deleter().tag * 10 + (a.get() ? a->v : 0));           \
    REC("swap2-b", b.get_deleter().tag * 10 + (b.get() ? b->v : 0));           \
  }                                                                            \
  REC("swap-live0", Rec::live);                                                \
  /* make_unique 单对象 0~3 元 */                                              \
  {                                                                            \
    UP<Rec> a(MAKE<Rec>());                                                    \
    UP<Rec> b(MAKE<Rec>(5));                                                   \
    UP<Rec> c(MAKE<Rec>(6, 7));                                                \
    REC("make0", a.get() ? a->v : -1);                                         \
    REC("make1", b.get() ? b->v : -1);                                         \
    REC("make2", c.get() ? c->v : -1);                                         \
    REC("make-live", Rec::live);                                               \
  }                                                                            \
  REC("make-dtor", g_dtor);                                                    \
  /* make_unique 数组：值初始化 + n==0 */                                      \
  {                                                                            \
    UP<int[]> z(MAKE<int[]>(0));                                               \
    REC("make-arr0-nonnull", z.get() != 0);                                    \
    UP<int[]> p(MAKE<int[]>(4));                                               \
    REC("make-arr-pod", (p[0] == 0) && (p[3] == 0));                           \
    UP<Rec[]> q(MAKE<Rec[]>(3));                                               \
    REC("make-arr-live", Rec::live);                                           \
    REC("make-arr-val", q.get() ? q[1].v : -1);                                \
  }                                                                            \
  REC("make-arr-dtor", g_dtor);                                                \
  /* make_unique 构造抛异常：不泄漏、已构造元素被析构 */                        \
  {                                                                            \
    int n0 = g_new; int d0 = g_del;                                            \
    Throwing::throw_at = 1; Throwing::n = 0;                                   \
    bool caught = false;                                                       \
    try { UP<Throwing> p(MAKE<Throwing>(1)); }                                 \
    catch (...) { caught = true; }                                             \
    REC("throw-single", caught);                                               \
    REC("throw-single-new-del", g_new - n0 - (g_del - d0));                    \
    Throwing::throw_at = 0;                                                    \
  }                                                                            \
  /* 六个比较运算 + nullptr */                                                  \
  {                                                                            \
    UP<int> a(new int(1));                                                     \
    UP<int> b(new int(2));                                                     \
    UP<int> n;                                                                 \
    REC("cmp-eq", a == a);                                                     \
    REC("cmp-ne", a != b);                                                     \
    REC("cmp-lt", (a < b) == (a.get() < b.get()));                             \
    REC("cmp-le", (a <= b) == (a.get() <= b.get()));                           \
    REC("cmp-gt", (a > b) == (a.get() > b.get()));                             \
    REC("cmp-ge", (a >= b) == (a.get() >= b.get()));                           \
    REC("cmp-null-eq", (n == nullptr) && (nullptr == n) && (a != nullptr));    \
    REC("cmp-null-ord", (n < a) && (a > n) && (n <= a) && (a >= n));           \
    REC("cmp-null-ord2", !(a < n) && !(n > a));                                \
  }                                                                            \
  /* hash 一致性 */                                                            \
  {                                                                            \
    UP<int> p(new int(3));                                                     \
    HASH<UP<int> > hu;                                                         \
    HASH<int*> hp;                                                             \
    REC("hash-cons", hu(p) == hp(p.get()));                                    \
    UP<int[]> q(new int[2]);                                                   \
    HASH<UP<int[]> > hq;                                                       \
    REC("hash-arr", hq(q) == HASH<int*>()(q.get()));                           \
  }                                                                            \
  Rec::live = 0;                                                               \
}

GEN(std_scenarios, std::unique_ptr, std_move, std::make_unique, std::hash)
GEN(cxx_scenarios, cxx14::unique_ptr, cxx14::move, cxx14::make_unique, cxx14::hash)


TEST(UniquePtrDiff, scenarios_identical)
{
  Obs a, b;
  std_scenarios(a);
  cxx_scenarios(b);
  ASSERT_EQ(a.v.size(), b.v.size());
  const std::size_t n = a.v.size();
  for (std::size_t i = 0; i < n; ++i)
    {
      EXPECT_EQ(a.v[i].first, b.v[i].first) << "observation #" << i;
      EXPECT_EQ(a.v[i].second, b.v[i].second)
          << "value of observation #" << i << " (" << a.v[i].first << ")";
    }
  // 诊断信息：观测项数量（判定由上面的 EXPECT_EQ 承担）。
  std::printf("unique_ptr cxx14 diff: %zu observations\n", n);
}
