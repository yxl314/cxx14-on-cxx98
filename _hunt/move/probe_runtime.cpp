// ===========================================================================
// probe_runtime.cpp —— move 模块双标准差分探针（可观察行为）
//
//   g++ -std=c++98 -DCXX14_MODE -Iinclude probe_runtime.cpp -o p14 && ./p14
//   g++ -std=c++17 probe_runtime.cpp -o pstd && ./pstd
// 逐行输出 name=value 后 diff。两侧共享同一“可观察语义”定义，仅机制不同：
//   cxx14 侧：tag<T> 移动构造/赋值；std 侧：真实移动构造/赋值（noexcept）。
// ===========================================================================
#include <cstdio>
#include <cstddef>
#include <cstring>

#ifdef CXX14_MODE
# include <cxx14/move/move.hpp>
namespace mv = cxx14;
# define MOVE(x) mv::move(x)
# define EXCHANGE_MOVE(x) mv::move(x)
#else
# include <utility>
# include <type_traits>
namespace mv = std;
# define MOVE(x) std::move(x)
# define EXCHANGE_MOVE(x) std::move(x)
#endif

static int g = 0;
static void out(const char *n, long v) { ++g; std::printf("%03d %s=%ld\n", g, n, v); }
// cxx14 专属语义（tag/rvalue 载体）：只有 cxx14 侧输出，diff 时以 "X " 前缀过滤。
#ifdef CXX14_MODE
static int gx = 0;
static void xout(const char *n, long v) { ++gx; std::printf("X %s=%ld\n", n, v); }
#else
# define xout(n, v) ((void)0)
#endif

// ---------------------------------------------------------------------------
// 可观察语义统一：拷贝/移动计数 + 源标记
// ---------------------------------------------------------------------------
struct Counter
{
  static int &copies() { static int v = 0; return v; }
  static int &moves() { static int v = 0; return v; }
  static void reset() { copies() = moves() = 0; }
};

struct Widget
{
  int v;
  explicit Widget(int x) : v(x) {}
  Widget(const Widget &o) : v(o.v) { ++Counter::copies(); }
  Widget &operator=(const Widget &o)
  {
    v = o.v;
    ++Counter::copies();
    return *this;
  }
#ifdef CXX14_MODE
  Widget(const mv::tag<Widget> &o) : v(o.get().v)
  {
    o.get().v = -1;
    ++Counter::moves();
  }
  Widget &operator=(const mv::tag<Widget> &o)
  {
    v = o.get().v;
    o.get().v = -1;
    ++Counter::moves();
    return *this;
  }
#else
  Widget(Widget &&o) noexcept : v(o.v)
  {
    o.v = -1;
    ++Counter::moves();
  }
  Widget &operator=(Widget &&o) noexcept
  {
    v = o.v;
    o.v = -1;
    ++Counter::moves();
    return *this;
  }
#endif
};

// 只可拷贝（无移动入口）：std 侧同样没有移动构造/赋值。
struct CopyOnly
{
  int v;
  explicit CopyOnly(int x) : v(x) {}
  CopyOnly(const CopyOnly &o) : v(o.v) { ++Counter::copies(); }
  CopyOnly &operator=(const CopyOnly &o)
  {
    v = o.v;
    ++Counter::copies();
    return *this;
  }
};

// 只可移动（无可访问拷贝）：std 侧 = move-only；cxx14 侧 = tag 构造/赋值。
struct MoveOnly
{
  int v;
  explicit MoveOnly(int x) : v(x) {}
#ifdef CXX14_MODE
  MoveOnly(const mv::tag<MoveOnly> &o) : v(o.get().v) { o.get().v = -1; }
  MoveOnly &operator=(const mv::tag<MoveOnly> &o)
  {
    v = o.get().v;
    o.get().v = -1;
    return *this;
  }
#else
  MoveOnly(MoveOnly &&o) noexcept : v(o.v) { o.v = -1; }
  MoveOnly &operator=(MoveOnly &&o) noexcept
  {
    v = o.v;
    o.v = -1;
    return *this;
  }
#endif

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

// 有 tag 移动构造、但只有拷贝赋值（无 tag 赋值）：合法且 std::swap 可用。
struct MoveCtorCopyAssign
{
  int v;
  explicit MoveCtorCopyAssign(int x) : v(x) {}
  MoveCtorCopyAssign(const MoveCtorCopyAssign &o) : v(o.v) {}
  MoveCtorCopyAssign &operator=(const MoveCtorCopyAssign &o)
  {
    v = o.v;
    return *this;
  }
#ifdef CXX14_MODE
  MoveCtorCopyAssign(const mv::tag<MoveCtorCopyAssign> &o) : v(o.get().v)
  {
    o.get().v = -1;
  }
#else
  MoveCtorCopyAssign(MoveCtorCopyAssign &&o) noexcept : v(o.v) { o.v = -1; }
  // 移动赋值缺失：rvalue 经 const& 拷贝赋值（MoveAssignable 由拷贝赋值满足）
#endif
};

// 用户重载 operator&（真实地址绕过验证）
struct ProxyAddr
{
  int v;
  explicit ProxyAddr(int x) : v(x) {}
  ProxyAddr *operator&() { return (ProxyAddr *)0; }
  const ProxyAddr *operator&() const { return (const ProxyAddr *)0; }
  ProxyAddr &operator=(const ProxyAddr &o)
  {
    v = o.v;
    return *this;
  }
};

void swap_free(int &a, int &b)
{
  int t = a;
  a = b;
  b = t;
}

int main()
{
  // ---------- addressof：基础 / 重载 & / const / const volatile ----------
  {
    int x = 1;
    out("addr.of_int_is_real", mv::addressof(x) == &x);
    int *p = mv::addressof(x);
    *p = 7;
    out("addr.write_through", x);
    const int cx = 2;
    const int *cp = mv::addressof(cx);
    out("addr.const_ok", cp == &cx);
    volatile int vx = 3;
    volatile int *vp = mv::addressof(vx);
    out("addr.volatile_ok", vp == &vx);
    const volatile int cvx = 4;
    const volatile int *cvp = mv::addressof(cvx);
    out("addr.const_volatile_ok", cvp == &cvx);
    ProxyAddr pa(5);
    ProxyAddr *real = mv::addressof(pa);
    out("addr.overloaded_amp_is_real", real != (ProxyAddr *)0);
    real->v = 6;
    out("addr.overloaded_amp_write", pa.v);
  }
  {
    int arr[3] = { 1, 2, 3 };
    int (*pa)[3] = mv::addressof(arr);
    out("addr.array_ptr_ok", pa == &arr);
    (*pa)[1] = 9;
    out("addr.array_write", arr[1]);
  }

  // ---------- move：平凡类型副本 / 数组 no-op ----------
  {
    int x = 5;
    int y = MOVE(x);
    out("move.trivial_copy_value", y);
    out("move.trivial_source_intact", x);
    int a[2] = { 1, 2 };
#ifdef CXX14_MODE
    int (&ra)[2] = MOVE(a);
#else
    int (&&ra)[2] = std::move(a);
#endif
    out("move.array_noop_same", (const void *)&ra == (const void *)&a);
    ra[0] = 8;
    out("move.array_element_write", a[0]);
  }

#ifdef CXX14_MODE
  // ---------- tag 幂等 / 载体转 tag ----------
  {
    Widget w(10);
    mv::tag<Widget> t = MOVE(w);
    mv::tag<Widget> t2 = MOVE(t);
    xout("move.tag_idempotent", t2.get().v);
    xout("move.tag_does_not_steal", w.v);
    Widget w2(MOVE(w));
    xout("move.tag_consume_value", w2.v);
    xout("move.tag_consume_source_moved", w.v);
  }
  {
    Widget w(20);
    mv::rvalue<Widget> r(MOVE(w));
    xout("rvalue.live", (long)!r.empty());
    mv::tag<Widget> t = MOVE(r);
    xout("rvalue.to_tag_value", t.get().v);
    xout("rvalue.still_live_after_move_tag", (long)!r.empty());
    Widget w2(t);
    xout("rvalue.consume_value", w2.v);
    xout("rvalue.source_object_moved", w.v);
  }

#endif
  // ---------- swap：可移动类（0 拷贝 3 移动）----------
  {
    Counter::reset();
    Widget a(1), b(2);
    mv::swap(a, b);
    out("swap.movable.values", a.v * 10 + b.v);
    out("swap.movable.copies", Counter::copies());
    out("swap.movable.moves", Counter::moves());
  }
  // ---------- swap：只可拷贝类（3 拷贝 0 移动）----------
  {
    Counter::reset();
    CopyOnly a(3), b(4);
    mv::swap(a, b);
    out("swap.copyonly.values", a.v * 10 + b.v);
    out("swap.copyonly.copies", Counter::copies());
  }
  // ---------- swap：只可移动类 ----------
  {
    MoveOnly a(5), b(6);
    mv::swap(a, b);
    out("swap.moveonly.values", a.v * 10 + b.v);
  }
  // ---------- swap：自交换 no-op（含重载 & 代理）----------
  {
    Counter::reset();
    Widget a(7);
    mv::swap(a, a);
    out("swap.self.value", a.v);
    out("swap.self.ops", Counter::copies() + Counter::moves());
    ProxyAddr p(8);
    // 代理 operator& 返回空：自交换保护必须用真实地址
    mv::swap(p, p);
    out("swap.self_proxy.value", p.v);
  }
  // ---------- swap：数组（标量 / 类 / 多维）----------
  {
    int a[3] = { 1, 2, 3 }, b[3] = { 4, 5, 6 };
    mv::swap(a, b);
    out("swap.array_scalar", a[0] * 1000 + a[1] * 100 + a[2] * 10 + b[0]);
    Widget wa[2] = { Widget(1), Widget(2) };
    Widget wb[2] = { Widget(3), Widget(4) };
    mv::swap(wa, wb);
    out("swap.array_class", wa[0].v * 1000 + wa[1].v * 100 + wb[0].v * 10 + wb[1].v);
    int m1[2][2] = { { 1, 2 }, { 3, 4 } };
    int m2[2][2] = { { 5, 6 }, { 7, 8 } };
    mv::swap(m1, m2);
    out("swap.array_2d", m1[0][0] * 100000 + m1[1][1] * 1000 + m2[0][0] * 10 + m2[1][1]);
  }

  // ---------- exchange：拷贝入口（值 / 操作计数 / 自交换）----------
  {
    Counter::reset();
    Widget a(10), b(11);
    Widget old = mv::exchange(a, b);
    out("exchange.copy.values", old.v * 100 + a.v);
    out("exchange.copy.copies", Counter::copies());
    out("exchange.copy.moves", Counter::moves());
    Counter::reset();
    Widget c(12);
    Widget old2 = mv::exchange(c, c);
    out("exchange.copy.self_value", old2.v * 100 + c.v);
    out("exchange.copy.self_copies", Counter::copies());
  }
#ifdef CXX14_MODE
  // ---------- exchange：tag 入口（move-only / 值）----------
  {
    MoveOnly a(20), b(21);
    mv::rvalue<MoveOnly> old = mv::exchange(a, mv::move(b));
    xout("exchange.tag.value", old.get().v * 100 + a.v);
    xout("exchange.tag.source_moved", b.v);
    MoveOnly take(mv::tag<MoveOnly>(old.get()));
    xout("exchange.tag.consume", take.v);
  }

#endif
  // ---------- move_if_noexcept：移动分支 / 拷贝回退分支 ----------
  {
    Counter::reset();
    Widget w(30);
    Widget w2(mv::move_if_noexcept(w));
    out("minoe.movable.value", w2.v);
    out("minoe.movable.moves", Counter::moves());
    out("minoe.movable.copies", Counter::copies());
  }
  {
    Counter::reset();
    CopyOnly w(31);
    CopyOnly w2(mv::move_if_noexcept(w));
    out("minoe.copyonly.value", w2.v);
    out("minoe.copyonly.copies", Counter::copies());
    out("minoe.copyonly.moves", Counter::moves());
  }

  // ---------- fwd / forward：tag / rvalue / 普通左值 ----------
  {
#ifdef CXX14_MODE
    Widget w(40);
    mv::tag<Widget> t = mv::fwd(MOVE(w));
    Widget w2(t);
    xout("fwd.tag.value", w2.v);
    Widget w3(41);
    mv::rvalue<Widget> r(MOVE(w3));
    Widget w4(mv::fwd(r));
    xout("fwd.rvalue.value", w4.v);
#endif
    Widget w5(42);
#ifdef CXX14_MODE
    Widget w6(mv::fwd(w5));
    out("fwd.plain.value", w6.v);
#else
    Widget w6(std::forward<Widget &>(w5));
    out("fwd.plain.value", w6.v);
#endif
    out("fwd.plain.copy_ok", w5.v);
#ifdef CXX14_MODE
    Widget w7(43);
    Widget w8(mv::forward(MOVE(w7)));
    xout("forward.alias.value", w8.v);
#endif
  }

#ifdef CXX14_MODE
  // ---------- rvalue 载体：转移 / release / 空态 ----------
  {
    Widget w(50);
    mv::rvalue<Widget> r(MOVE(w));
    mv::rvalue<Widget> r2(r);
    xout("rvalue.transfer.target_live", (long)!r2.empty());
    xout("rvalue.transfer.source_empty", (long)r.empty());
    xout("rvalue.transfer.value", r2.get().v);
    Widget *heap = r2.release();
    xout("rvalue.release_ptr", heap != 0);
    xout("rvalue.release_empty", (long)r2.empty());
    xout("rvalue.release_value", heap->v);
    delete heap;
  }
  {
    mv::rvalue<Widget> empty((Widget *)0);
    xout("rvalue.null_empty", (long)empty.empty());
    xout("rvalue.null_release", (long)(empty.release() == 0));
  }
  {
    Widget w(51);
    mv::rvalue<Widget> a(MOVE(w));
    Widget w2(52);
    mv::rvalue<Widget> b(MOVE(w2));
    a = b;
    xout("rvalue.assign.value", a.get().v);
    xout("rvalue.assign.source_empty", (long)b.empty());
  }

#endif
#ifdef CXX14_MODE
  // ---------- is_tag / is_rvalue ----------
  {
    xout("trait.is_tag_tag", mv::is_tag<mv::tag<Widget> >::value);
    xout("trait.is_tag_rvalue", mv::is_tag<mv::rvalue<Widget> >::value);
    xout("trait.is_tag_plain", mv::is_tag<Widget>::value);
    xout("trait.is_tag_ref", mv::is_tag<mv::tag<Widget> &>::value);
    xout("trait.is_rvalue_rvalue", mv::is_rvalue<mv::rvalue<Widget> >::value);
    xout("trait.is_rvalue_tag", mv::is_rvalue<mv::tag<Widget> >::value);
#ifdef CXX14_MODE
    xout("trait.is_tag_const", mv::is_tag<const mv::tag<Widget> >::value);
    xout("trait.is_rvalue_const", mv::is_rvalue<const mv::rvalue<Widget> >::value);
#else
    xout("trait.is_tag_const", (long)mv::is_same<Widget, Widget>::value);
    xout("trait.is_rvalue_const", 1);
#endif
  }

#endif
  out("done", 1);
  return 0;
}
