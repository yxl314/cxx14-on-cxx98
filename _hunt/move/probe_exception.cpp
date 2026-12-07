// ===========================================================================
// probe_exception.cpp —— move 模块异常安全 / 对齐 / 泄漏注入探针（cxx14 侧）
//
//   g++ -std=c++98 -DCXX14_MODE -Iinclude probe_exception.cpp -o p && ./p
// 另用 -fsanitize=address,undefined 构建复跑（泄漏/对齐/UBSan 报告）。
// 输出不变量 name=value（1=成立），便于与 ASan 输出一起记录。
// ===========================================================================
#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <new>

#include <cxx14/move/move.hpp>

namespace mv = cxx14;

// ---- 全局分配计数（泄漏检测；ASan 下同样生效）----
static long g_alloc = 0;
static long g_freed = 0;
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

// ---------------------------------------------------------------------------
// 1) 窃取抛异常：tag 移动构造抛
// ---------------------------------------------------------------------------
struct StealBoom
{
  static int &live() { static int v = 0; return v; }
  int v;
  explicit StealBoom(int x) : v(x) { ++live(); }
  StealBoom(const StealBoom &o) : v(o.v) { ++live(); }
  StealBoom &operator=(const StealBoom &o) { v = o.v; return *this; }
  ~StealBoom() { --live(); }
#ifdef CXX14_MODE
  StealBoom(const mv::tag<StealBoom> &o) : v(o.get().v)
  {
    if (o.get().v == 99) throw 3;
    o.get().v = -1;
    ++live();
  }
#endif

  StealBoom &operator=(const mv::tag<StealBoom> &o)
  {
    if (o.get().v == 99) throw 4;
    v = o.get().v;
    o.get().v = -1;
    return *this;
  }
};

// ---------------------------------------------------------------------------
// 2) destroy 违约：析构抛（契约外场景，验证载体兜底不二次析构/不泄漏）
// ---------------------------------------------------------------------------
struct DestroyBoom
{
  static int &dtors() { static int v = 0; return v; }
  static bool &armed() { static bool v = false; return v; }
  int v;
  explicit DestroyBoom(int x) : v(x) {}
  DestroyBoom(const DestroyBoom &o) : v(o.v) {}
  DestroyBoom &operator=(const DestroyBoom &o) { v = o.v; return *this; }
  ~DestroyBoom()
  {
    ++dtors();
    if (armed()) { armed() = false; throw 7; }
  }
#ifdef CXX14_MODE
  DestroyBoom(const mv::tag<DestroyBoom> &o) : v(o.get().v) { o.get().v = -1; }
  DestroyBoom &operator=(const mv::tag<DestroyBoom> &o) { v = o.get().v; o.get().v = -1; return *this; }
#endif
};

namespace cxx14
{
// destroy 违约注入：transfer/release 路径
template <>
struct move_traits<DestroyBoom> : move_traits_base<DestroyBoom>
{
  static int &trait_dtors() { static int v = 0; return v; }
  static void destroy(DestroyBoom *p)
  {
    ++trait_dtors();
    if (DestroyBoom::armed()) { DestroyBoom::armed() = false; throw 7; }
    (void)p;
  }
};
} // namespace cxx14

// ---------------------------------------------------------------------------
// 3) 对齐压力：16 字节对齐类型
// ---------------------------------------------------------------------------
struct align16
{
  long double x;
  int tag;
  explicit align16(int t) : x(1.5), tag(t) {}
  align16(const align16 &o) : x(o.x), tag(o.tag) {}
  align16 &operator=(const align16 &o) { x = o.x; tag = o.tag; return *this; }
#ifdef CXX14_MODE
  align16(const mv::tag<align16> &o) : x(o.get().x), tag(o.get().tag) { o.get().tag = -1; }
  align16 &operator=(const mv::tag<align16> &o) { x = o.get().x; tag = o.get().tag; o.get().tag = -1; return *this; }
#endif
};

// ---------------------------------------------------------------------------
// 4) 用户重载 operator&（载体内部必须用真实地址）
// ---------------------------------------------------------------------------
struct ProxyObj
{
  int v;
  explicit ProxyObj(int x) : v(x) {}
  ProxyObj *operator&() { return (ProxyObj *)0; }
  ProxyObj(const ProxyObj &o) : v(o.v) {}
  ProxyObj &operator=(const ProxyObj &o) { v = o.v; return *this; }
#ifdef CXX14_MODE
  ProxyObj(const mv::tag<ProxyObj> &o) : v(o.get().v) { o.get().v = -1; }
  ProxyObj &operator=(const mv::tag<ProxyObj> &o) { v = o.get().v; o.get().v = -1; return *this; }
#endif
};

// ---------------------------------------------------------------------------
// 5) swap 抛异常：tag 移动构造抛
// ---------------------------------------------------------------------------
struct SwapBoom
{
  static int &live() { static int v = 0; return v; }
  int v;
  explicit SwapBoom(int x) : v(x) { ++live(); }
  SwapBoom(const SwapBoom &o) : v(o.v) { ++live(); }
  SwapBoom &operator=(const SwapBoom &o) { v = o.v; return *this; }
  ~SwapBoom() { --live(); }
#ifdef CXX14_MODE
  SwapBoom(const mv::tag<SwapBoom> &o) : v(o.get().v)
  {
    if (o.get().v == 2) throw 5;
    o.get().v = -1;
    ++live();
  }
  SwapBoom &operator=(const mv::tag<SwapBoom> &o)
  {
    if (o.get().v == 2) throw 5;
    v = o.get().v;
    o.get().v = -1;
    return *this;
  }
#endif
};

int main()
{
  // ---------- rvalue 载体：窃取抛（堆壳回收 / 无泄漏）----------
  {
    g_alloc = g_freed = 0;
    StealBoom::live() = 0;
    int caught = 0;
    try
      {
        StealBoom *heap = new StealBoom(99);
        mv::rvalue<StealBoom> r(heap); // steal 抛 -> 回收 heap 后重抛
        (void)r;
      }
    catch (int) { caught = 1; }
    out("rvalue.steal_throw_pointer_caught", caught);
    out("rvalue.steal_throw_pointer_live_balanced", StealBoom::live() == 0);
    out("rvalue.steal_throw_pointer_alloc_balanced", g_alloc == g_freed);
  }
  {
    StealBoom::live() = 0;
    StealBoom src(99);
    int caught = 0;
    try
      {
        mv::rvalue<StealBoom> r(src); // 左值入口 steal 抛
        (void)r;
      }
    catch (int) { caught = 1; }
    out("rvalue.steal_throw_lvalue_caught", caught);
    out("rvalue.steal_throw_lvalue_source_live", StealBoom::live() >= 1);
    out("rvalue.steal_throw_lvalue_source_value", src.v);
  }
  {
    // 转移（复制即转移）steal 抛：源载体保持 live、无泄漏
    StealBoom::live() = 0;
    long alloc0 = g_alloc, freed0 = g_freed;
    StealBoom src(5);
    mv::rvalue<StealBoom> a(src); // a 持有 5
    (void)a;
    out("rvalue.transfer_setup_live", StealBoom::live() >= 1);
    out("rvalue.transfer_setup_alloc_balanced", (g_alloc - alloc0) == (g_freed - freed0));
  }

  // ---------- rvalue 载体：~rvalue / transfer 对 destroy 违约兜底 ----------
  {
    // ~rvalue 遇 destroy 违约：吞下、只 destroy 一次（不二次析构）
    cxx14::move_traits<DestroyBoom>::trait_dtors() = 0;
    DestroyBoom::armed() = false;
    {
      DestroyBoom d(1);
      mv::rvalue<DestroyBoom> r2(d);
      DestroyBoom::armed() = true; // r2 析构时 trait destroy 抛 -> 吞下
    }
    out("rvalue.destroy_violation_single_destroy",
        cxx14::move_traits<DestroyBoom>::trait_dtors() == 1);
  }

  // ---------- 对齐：16 字节对齐类型经载体转移/消费 ----------
  {
    align16 a(11);
    mv::rvalue<align16> r(mv::move(a));
    align16 b(r);
    out("rvalue.aligned16_value", b.tag);
    out("rvalue.aligned16_addr_aligned", ((std::size_t)(void *)&b.x % 16) == 0);
  }

  // ---------- 重载 operator&：载体/标记必须使用真实地址 ----------
  {
    ProxyObj p(21);
    mv::rvalue<ProxyObj> r(mv::move(p));
    out("rvalue.proxy_addr_source_moved", p.v);
    out("rvalue.proxy_addr_value", r.get().v);
    ProxyObj q(r);
    out("rvalue.proxy_addr_transfer", q.v);
  }

  // ---------- make_rvalue_copy 分配失败/拷贝抛：无泄漏 ----------
  {
    g_alloc = g_freed = 0;
    StealBoom src(7);
    {
      mv::rvalue<StealBoom> r = mv::make_rvalue_copy(src);
      out("rvalue.make_copy_value", r.get().v);
      out("rvalue.make_copy_source_intact", src.v);
    }
    out("rvalue.make_copy_alloc_balanced", g_alloc == g_freed);
  }

  // ---------- swap 抛异常：无双重析构/无泄漏（基本保证）----------
  {
    SwapBoom::live() = 0;
    int caught = 0;
    {
      SwapBoom a(1), b(2);
      try { mv::swap(a, b); } catch (int) { caught = 1; }
    }
    out("swap.throw_caught", caught);
    out("swap.throw_live_balanced", SwapBoom::live() == 0);
  }

  // ---------- exchange tag 入口窃取抛：对象不丢、无泄漏 ----------
  {
    // exchange tag 入口：新值 tag 指向 99 时赋值抛 -> 旧值载体已交付、对象不丢
    StealBoom::live() = 0;
    long alloc0 = g_alloc, freed0 = g_freed;
    int caught = 0;
    {
      StealBoom a(1), b(99);
      try
        {
          mv::rvalue<StealBoom> old = mv::exchange(a, mv::move(b));
          (void)old;
        }
      catch (int) { caught = 1; }
      out("exchange_tag.throw_caught", caught);
      out("exchange_tag.a_value_after", a.v);
    }
    out("exchange_tag.live_balanced", StealBoom::live() == 0);
    out("exchange_tag.alloc_balanced", (g_alloc - alloc0) == (g_freed - freed0));
  }

  out("done", 1);
  return 0;
}
