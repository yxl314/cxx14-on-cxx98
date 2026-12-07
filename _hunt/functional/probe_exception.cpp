// ===========================================================================
// probe_exception.cpp —— functional 异常安全 / 分配失败注入探针
//
// 两种模式（cxx14 C++98 / std C++14）输出“不变量”结果（而非分配次数），
// 便于 diff；同时由 ASan/LSan 检查泄漏（-fsanitize=address）。
//   g++ -std=c++98 -DCXX14_MODE -Iinclude probe_exception.cpp -o p14
//   g++ -std=c++14 probe_exception.cpp -o pstd
// ===========================================================================
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <new>
#include <exception>

#ifdef CXX14_MODE
# include <cxx14/cxx14.hpp>
namespace cf = cxx14;
#else
# include <functional>
namespace cf = std;
#endif

// ---- 全局分配注入 ----
static long g_alloc = 0;
static long g_freed = 0;
static long g_throw_at = 0;   // 0 = 不抛；>0 = 第 N 次分配抛 bad_alloc

void *operator new(std::size_t n)
{
  ++g_alloc;
  if (g_throw_at > 0 && g_alloc == g_throw_at) throw std::bad_alloc();
  void *p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  return p;
}
void operator delete(void *p) throw()
{
  if (p) { ++g_freed; std::free(p); }
}
void *operator new[](std::size_t n)
{
  ++g_alloc;
  if (g_throw_at > 0 && g_alloc == g_throw_at) throw std::bad_alloc();
  void *p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  return p;
}
void operator delete[](void *p) throw()
{
  if (p) { ++g_freed; std::free(p); }
}

static int g_out = 0;
static void out(const char *n, long v)
{
  ++g_out;
  std::printf("%03d %s=%ld\n", g_out, n, v);
}

// ---- 计数可调用体（拷贝/析构平衡） ----
struct counted
{
  static int &ctor() { static int v = 0; return v; }
  static int &dtor() { static int v = 0; return v; }
  static void reset() { ctor() = dtor() = 0; }
  int v;
  counted() : v(1) { ++ctor(); }
  explicit counted(int x) : v(x) { ++ctor(); }
  counted(const counted &o) : v(o.v) { ++ctor(); }
  ~counted() { ++dtor(); }
  int operator()(int x) const { return v + x; }
};

// ---- 拷贝即抛 ----
struct copy_throws
{
  typedef int result_type;
  static int &copies() { static int v = 0; return v; }
  static void reset() { copies() = 0; }
  int v;
  explicit copy_throws(int x) : v(x) {}
  copy_throws(const copy_throws &o) : v(o.v)
  {
    ++copies();
    if (copies() >= 1) throw std::bad_alloc();
  }
  int operator()(int x) const { return v + x; }
};

struct f1
{
  typedef int result_type;
  int operator()(int x) const { return x + 1; }
};

int main()
{
  // ---------- 基线：构造/拷贝/赋值/销毁的分配-释放平衡 ----------
  {
    counted::reset();
    long a0 = g_alloc, f0 = g_freed;
    {
      cf::function<int(int)> f(counted(7));
      cf::function<int(int)> g(f);
      out("base.call", f(1) + g(2));
    }
    out("base.ctor_dtor_balanced", counted::ctor() == counted::dtor());
    out("base.alloc_freed_balanced", (g_alloc - a0) == (g_freed - f0));
  }

  // ---------- 赋值强异常安全：临时分配失败时原值不变 ----------
  {
    cf::function<int(int)> f((f1()));
    out("assign.before", f(1));
    long saved = g_alloc;
    int caught = 0;
    for (long n = 1; n <= 2; ++n)
      {
        g_alloc = saved;
        g_throw_at = saved + n;
        try { f = counted(3); }
        catch (const std::bad_alloc &) { caught = 1; }
        g_throw_at = 0;
      }
    out("assign.throw_caught", caught);
    out("assign.strong_after", f(1));
    out("assign.still_bool", (long)(bool)f);
  }

  // ---------- 拷贝构造分配失败：对象不构造、计数平衡 ----------
  {
    cf::function<int(int)> src((f1()));
    counted::reset();
    long saved = g_alloc;
    g_throw_at = saved + 1;
    int caught = 0;
    try
      {
        cf::function<int(int)> dst(src);
        (void)dst;
      }
    catch (const std::bad_alloc &) { caught = 1; }
    g_throw_at = 0;
    out("copy.throw_caught", caught);
    out("copy.ctor_dtor_balanced", counted::ctor() == counted::dtor());
  }

  // ---------- functor 拷贝抛 bad_alloc：构造失败无泄漏 ----------
  {
    copy_throws::reset();
    long saved = g_alloc, fsaved = g_freed;
    g_throw_at = 0;
    int caught = 0;
    try
      {
        cf::function<int(int)> f(copy_throws(5));
        (void)f;
      }
    catch (const std::bad_alloc &) { caught = 1; }
    out("copyfunctor.throw_caught", caught);
    out("copyfunctor.alloc_freed_balanced", (g_alloc - saved) == (g_freed - fsaved));
  }

  // ---------- 赋值 functor 拷贝抛：原值不变 ----------
  {
    cf::function<int(int)> f((f1()));
    copy_throws::reset();
    int caught = 0;
    try { f = copy_throws(9); } catch (const std::bad_alloc &) { caught = 1; }
    out("copyfunctor.assign_caught", caught);
    out("copyfunctor.assign_strong", f(1));
  }

  // ---------- 空 function 调用抛 bad_function_call（不分配） ----------
  {
    cf::function<int()> e;
    long a0 = g_alloc;
    int caught = 0;
    try { (void)e(); } catch (const cf::bad_function_call &) { caught = 1; }
    out("empty.throws", caught);
    out("empty.no_alloc", g_alloc == a0);
  }

  // ---------- swap 不分配、不抛 ----------
  {
    cf::function<int(int)> a((f1()));
    cf::function<int(int)> b(counted(2));
    long a0 = g_alloc;
    a.swap(b);
    out("swap.no_alloc", g_alloc == a0);
    out("swap.calls", a(0) + b(0));
  }

  // ---------- bind：functor 拷贝抛 -> 构造失败无泄漏 ----------
  {
    copy_throws::reset();
    long saved = g_alloc, fsaved = g_freed;
    int caught = 0;
    try
      {
        cf::function<int(int)> f = cf::bind(copy_throws(4), cf::placeholders::_1);
        (void)f;
      }
    catch (const std::bad_alloc &) { caught = 1; }
    out("bind.throw_caught", caught);
    out("bind.alloc_freed_balanced", (g_alloc - saved) == (g_freed - fsaved));
  }

  out("done", 1);
  return 0;
}
