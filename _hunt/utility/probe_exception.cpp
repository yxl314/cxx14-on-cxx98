// ===========================================================================
// probe_exception.cpp —— utility 异常安全 / 泄漏 / 引用成员 / 32 位注入探针
//   g++ -std=c++98 -DCXX14_MODE -Iinclude probe_exception.cpp -o p && ./p
//   另用 -fsanitize=address,undefined 复跑。
// ===========================================================================
#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <new>

#include <cxx14/utility/utility.hpp>
#include <cxx14/utility/index_sequence.hpp>

namespace mv = cxx14;

static long g_alloc = 0, g_freed = 0;
void *operator new(std::size_t n)
{
  ++g_alloc;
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
  void *p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  return p;
}
void operator delete[](void *p) throw()
{
  if (p) { ++g_freed; std::free(p); }
}

static int g = 0;
static void out(const char *n, long v) { ++g; std::printf("%03d %s=%ld\n", g, n, v); }

struct Boom
{
  static int &live() { static int v = 0; return v; }
  static bool &armed() { static bool v = false; return v; }
  int v;
  explicit Boom(int x) : v(x) { ++live(); }
  Boom(const Boom &o) : v(o.v)
  {
    if (armed()) throw 7;
    ++live();
  }
  Boom &operator=(const Boom &o)
  {
    if (armed()) throw 8;
    v = o.v;
    return *this;
  }
  ~Boom() { --live(); }
#ifdef CXX14_MODE
  Boom(const mv::tag<Boom> &o) : v(o.get().v) { if (armed()) throw 9; o.get().v = -1; ++live(); }
  Boom &operator=(const mv::tag<Boom> &o) { v = o.get().v; o.get().v = -1; return *this; }
#endif
  bool operator<(const Boom &o) const { return v < o.v; }
};

struct RefPair
{
  int a, b;
};

int main()
{
  // ---------- pair 拷贝构造抛：无泄漏 ----------
  {
    Boom::live() = 0;
    long a0 = g_alloc, f0 = g_freed;
    Boom::armed() = false;
    {
      mv::pair<Boom, int> src(Boom(1), 2);
      Boom::armed() = true;
      int caught = 0;
      try { mv::pair<Boom, int> dst(src); (void)dst; } catch (int) { caught = 1; }
      out("pair.copy_throw_caught", caught);
      Boom::armed() = false;
    }
    out("pair.copy_throw_live_balanced", Boom::live() == 0);
    out("pair.copy_throw_alloc_balanced", (g_alloc - a0) == (g_freed - f0));
  }
  // ---------- pair 赋值抛：基本保证（无泄漏/无双重析构）----------
  {
    Boom::live() = 0;
    long a0 = g_alloc, f0 = g_freed;
    {
      mv::pair<Boom, int> a(Boom(1), 2), b(Boom(3), 4);
      Boom::armed() = true;
      int caught = 0;
      try { a = b; } catch (int) { caught = 1; }
      Boom::armed() = false;
      out("pair.assign_throw_caught", caught);
    }
    out("pair.assign_throw_live_balanced", Boom::live() == 0);
    out("pair.assign_throw_alloc_balanced", (g_alloc - a0) == (g_freed - f0));
  }
  // ---------- pair swap 抛：基本保证 ----------
  {
    Boom::live() = 0;
    long a0 = g_alloc, f0 = g_freed;
    {
      mv::pair<Boom, int> a(Boom(1), 2), b(Boom(3), 4);
      Boom::armed() = true;
      int caught = 0;
      try { a.swap(b); } catch (int) { caught = 1; }
      Boom::armed() = false;
      out("pair.swap_throw_caught", caught);
    }
    out("pair.swap_throw_live_balanced", Boom::live() == 0);
    out("pair.swap_throw_alloc_balanced", (g_alloc - a0) == (g_freed - f0));
  }
  // ---------- make_pair 抛：无泄漏 ----------
  {
    Boom::live() = 0;
    long a0 = g_alloc, f0 = g_freed;
    {
      mv::pair<Boom, int> src(Boom(1), 2);
      Boom::armed() = true;
      int caught = 0;
      try { mv::pair<Boom, int> p = mv::make_pair(src.first, 9); (void)p; } catch (int) { caught = 1; }
      Boom::armed() = false;
      out("make_pair.throw_caught", caught);
    }
    out("make_pair.throw_live_balanced", Boom::live() == 0);
    out("make_pair.throw_alloc_balanced", (g_alloc - a0) == (g_freed - f0));
  }
  // ---------- exchange 抛：旧值已交付、对象不丢、无泄漏 ----------
  {
    Boom::live() = 0;
    long a0 = g_alloc, f0 = g_freed;
    {
      mv::pair<Boom, int> a(Boom(1), 2), b(Boom(3), 4);
      Boom::armed() = true;
      int caught = 0;
      try { mv::pair<Boom, int> old = mv::exchange(a, b); (void)old; } catch (int) { caught = 1; }
      Boom::armed() = false;
      out("exchange.throw_caught", caught);
    }
    out("exchange.throw_live_balanced", Boom::live() == 0);
    out("exchange.throw_alloc_balanced", (g_alloc - a0) == (g_freed - f0));
  }
  // ---------- 引用成员 pair：无所有权、无泄漏、写穿 ----------
  {
    long a0 = g_alloc, f0 = g_freed;
    {
      RefPair r1 = { 1, 2 }, r2 = { 3, 4 };
      mv::pair<int &, int &> p(r1.a, r1.b), q(r2.a, r2.b);
      p.swap(q);
      out("refpair.swap_write_through", r1.a * 1000 + r1.b * 100 + r2.a * 10 + r2.b);
      mv::pair<int &, int &> c(p);
      c.first = 9;
      out("refpair.copy_write_through", r2.a);
    }
    out("refpair.alloc_balanced", (g_alloc - a0) == (g_freed - f0));
  }
  // ---------- 32 位/序列：size_t 宽度与大 N ----------
  {
    out("platform.sizeof_size_t", (long)sizeof(::std::size_t));
    typedef mv::make_index_sequence<4096>::type S;
    out("intseq.large_size", (long)mv::tuple_size<S>::value);
    out("intseq.large_last", (long)mv::seq_at<S, 4095>::value);
    out("intseq.large_last_type", (long)mv::is_same<typename mv::tuple_element<4095, S>::type,
                                                    mv::integral_constant< ::std::size_t, 4095> >::value);
    out("intseq.char_seq", (long)mv::seq_at<mv::make_integer_sequence<char, 5>::type, 4>::value);
  }
  out("done", 1);
  return 0;
}
