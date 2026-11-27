// ===========================================================================
// src/tests/move_bug_carrier_lifecycle_test.cpp
// 回归：rvalue<T> 载体的生命周期 / 空态 / 异常路径（缺陷 #2、#3、#4）
//
// 缺陷（修复前）：
//   #2  rvalue<T>::release() 不检查 _M_live：已转移/已 release/由空指针构造
//       的载体再 release() 会解引用空指针（段错误）。
//   #3  rvalue<T>(T*) 传空指针时无条件 *__p 窃取：工厂用 rvalue<T>(0) 表示
//       “没有对象”会直接崩。
//   #4  _M_reset() 先 destroy 再置空：destroy 违约抛异常时载体仍标记“持有”，
//       后续析构会二次 destroy 同一对象；release() 在 destroy 抛异常时还会
//       泄漏刚搬回堆的副本。
//
// 本测试同时覆盖 move_traits 定制点契约：
//   * steal_from 抛异常（含“部分修改后抛”）：堆壳回收、源对象仍可析构、无泄漏；
//   * destroy 抛异常：~rvalue 吞下、载体置空、绝不二次 destroy；
//   * move_to_heap 抛异常：release 不动载体，可重试；
//   * release 里 destroy 抛异常：刚分配的堆副本被回收，无泄漏。
// ===========================================================================

#include <cxx14/move/move.hpp>

#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <new>

/* ── GCC 11+ -Wmismatched-new-delete 误报规避（只作用于本测试的统计脚手架）──
 *
 * 本测试替换全局 operator new/delete 统计分配/释放次数：new -> std::malloc、
 * delete -> std::free，配对正确。但 GCC 11 起被 -Wall 启用的
 * -Wmismatched-new-delete 在 -O2 内联后只把 new 一侧追到 std::malloc，却没有把
 * delete 一侧追到 std::free，于是在库头的 delete 处误报“释放函数与分配函数不
 * 匹配”（本机 g++15.2 实测 23 处，最小复现可 100% 复现）。这是编译器误报；
 * 给两侧 wrapper 标 noinline 让跨过程分析看不到 malloc/free 来源即可消除，
 * 计数与配对语义完全不变（与 move_optim_test.cpp 的 MOVE_OPT_NOINLINE 同法）。
 * 详见 docs/跨平台构建_现代编译器兼容.md。 */
#if defined(__GNUC__) || defined(__clang__)
#define CXX14_TEST_ALLOC_NOINLINE __attribute__((noinline))
#else
#define CXX14_TEST_ALLOC_NOINLINE
#endif

namespace
{

int g_checks = 0;
int g_failures = 0;

void
check_impl(bool ok, const char *expr, int line)
{
  ++g_checks;
  if (!ok)
    {
      ++g_failures;
      std::printf("FAIL: line %d: %s\n", line, expr);
    }
}

#define CHECK(expr) check_impl((expr), #expr, __LINE__)

long g_allocs = 0;
long g_frees = 0;

// ---------------------------------------------------------------------------
// 普通资源类型：可移动（tag 双入口）+ 可拷贝；所有操作都容忍“已搬空”。
// ---------------------------------------------------------------------------
struct Res
{
  static long live;

  int *p;

  Res() : p(new int(0)) { ++live; }
  explicit Res(int v) : p(new int(v)) { ++live; }
  Res(const Res &o) : p(o.p ? new int(*o.p) : 0) { ++live; }
  Res(const cxx14::tag<Res> &o) : p(o.get().p)
  {
    o.get().p = 0;
    ++live;
  }
  Res &
  operator=(const Res &o)
  {
    if (this != &o)
      {
        int *q = o.p ? new int(*o.p) : 0;
        delete p;
        p = q;
      }
    return *this;
  }
  Res &
  operator=(const cxx14::tag<Res> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }
  ~Res()
  {
    delete p;
    --live;
  }

  int
  value() const
  {
    return p ? *p : -1;
  }
};

long Res::live = 0;

// ---------------------------------------------------------------------------
// 定制转移协议类型：通过 move_traits<Custom> 特化注入异常行为。
// ---------------------------------------------------------------------------
struct Custom
{
  static long live;
  static int throw_steal;   // 1 = steal_from 抛（未修改源）
  static int partial_steal; // 1 = steal_from 先把源搬空再抛
  static int throw_destroy; // 1 = destroy 释放资源后抛
  static int throw_heap;    // 1 = move_to_heap 抛

  int *p;

  explicit Custom(int v) : p(new int(v)) { ++live; }
  Custom(const Custom &o) : p(o.p ? new int(*o.p) : 0) { ++live; }
  ~Custom()
  {
    delete p;
    --live;
  }

  // 供 move_traits<Custom> 调用的公开转移协议（不依赖 tag 构造）。
  static void
  do_steal(Custom *dst, Custom &src)
  {
    if (throw_steal)
      {
        throw 7;
      }
    if (partial_steal)
      {
        // 模拟“部分修改后抛”：源资源已被搬走（这里直接释放以保持账平衡），
        // 目标尚未构造完成。
        delete src.p;
        src.p = 0;
        throw 8;
      }
    ::new (static_cast<void *>(dst)) Custom(src.p ? *src.p : 0);
    delete src.p;
    src.p = 0;
  }

  static void
  do_destroy(Custom *p)
  {
    if (throw_destroy)
      {
        // 模拟“资源已释放的析构过程中抛异常”：对象未真正析构（不调用
        // ~Custom），但资源账已结清；载体已被库置空，不会二次 destroy。
        delete p->p;
        p->p = 0;
        --live;
        throw 9;
      }
    p->~Custom(); // 正常销毁（~Custom 负责 delete p / --live）
  }

  static Custom *
  do_heap(Custom &src)
  {
    if (throw_heap)
      {
        throw 10;
      }
    return new Custom(src.p ? *src.p : 0);
  }

  int
  value() const
  {
    return p ? *p : -1;
  }
};

long Custom::live = 0;
int Custom::throw_steal = 0;
int Custom::partial_steal = 0;
int Custom::throw_destroy = 0;
int Custom::throw_heap = 0;

} // namespace

namespace cxx14
{

template <>
struct move_traits<Custom>
{
  static void
  steal_from(Custom *dst, Custom &src)
  {
    Custom::do_steal(dst, src);
  }
  static void
  destroy(Custom *p)
  {
    Custom::do_destroy(p);
  }
  static Custom *
  move_to_heap(Custom &src)
  {
    return Custom::do_heap(src);
  }
};

} // namespace cxx14

CXX14_TEST_ALLOC_NOINLINE void *
operator new(std::size_t n) throw(std::bad_alloc)
{
  ++g_allocs;
  return std::malloc(n);
}

CXX14_TEST_ALLOC_NOINLINE void
operator delete(void *p) throw()
{
  if (p)
    {
      ++g_frees;
    }
  std::free(p);
}

int
main()
{
  // ---- 1) 空指针构造的载体：empty()，release() 安全返回 0（缺陷 #3/#2）--
  {
    cxx14::rvalue<Res> e(static_cast<Res *>(0));
    CHECK(e.empty());
    CHECK(e.release() == 0);
    CHECK(e.empty());
    cxx14::rvalue<Res> e2(e); // 从空载体复制 -> 仍空
    CHECK(e2.empty());
  }
  CHECK(Res::live == 0);

  // ---- 2) 正常 release：搬回堆 + 载体置空 + 调用方释放 -----------------
  {
    cxx14::rvalue<Res> r(new Res(1));
    CHECK(!r.empty());
    long live_before = Res::live;
    Res *raw = r.release();
    CHECK(r.empty());
    CHECK(raw != 0 && raw->value() == 1);
    CHECK(r.release() == 0); // 已空载体再 release -> 0
    delete raw;
    CHECK(Res::live == live_before - 1);
  }
  CHECK(Res::live == 0);

  // ---- 3) 复制即转移 / 赋值转移 / 自赋值 -------------------------------
  {
    cxx14::rvalue<Res> a(new Res(2));
    cxx14::rvalue<Res> b(a); // 转移：a 空
    CHECK(a.empty() && !b.empty() && b.get().value() == 2);

    cxx14::rvalue<Res> c(new Res(3));
    c = b; // 转移：c 旧值销毁，b 空
    CHECK(b.empty() && c.get().value() == 2);

    cxx14::rvalue<Res> &cref = c;
    c = cref; // 自赋值：无操作
    CHECK(!c.empty() && c.get().value() == 2);
  }
  CHECK(Res::live == 0);

  // ---- 4) 载体 swap：满/满、满/空、空/满 -------------------------------
  {
    cxx14::rvalue<Res> a(new Res(4));
    cxx14::rvalue<Res> b(new Res(5));
    cxx14::swap(a, b);
    CHECK(a.get().value() == 5 && b.get().value() == 4);

    cxx14::rvalue<Res> e(static_cast<Res *>(0));
    cxx14::swap(a, e); // 满/空：对象转到 e，a 变空
    CHECK(a.empty() && e.get().value() == 5);
    cxx14::swap(e, a); // 空/满换回：对象回到 a，e 变空
    CHECK(a.get().value() == 5 && e.empty());
  }
  CHECK(Res::live == 0);

  // ---- 5) 载体被 tag 借用消费后仍是“持有空壳”的合法载体 ----------------
  // 语义：Res take(r) 只借用 carrier 内的对象搬空它；carrier 仍负责析构
  // 这个 moved-from 空壳，所以 empty() 仍为 false；release() 交出的是空壳。
  {
    cxx14::rvalue<Res> r(new Res(6));
    Res take(r);
    CHECK(take.value() == 6);
    CHECK(!r.empty()); // 仍持有 moved-from 空壳
    CHECK(r.get().value() == -1);
    Res *raw = r.release(); // 交出空壳
    CHECK(raw != 0 && raw->value() == -1);
    CHECK(r.empty());
    delete raw;
  }
  CHECK(Res::live == 0);

  // ---- 6) tag 复制后两次消费：第二次得到 moved-from 值，无双删 ---------
  {
    Res src(7);
    cxx14::tag<Res> t = cxx14::move(src);
    Res first(t);
    Res second(t); // 源已被第一次消费搬空
    CHECK(first.value() == 7 && second.value() == -1);
  }
  CHECK(Res::live == 0);

  // ---- 7) steal_from 抛异常（未修改源）：堆壳回收、源不变 ---------------
  Custom::throw_steal = 1;
  {
    long live_before = Custom::live;
    Custom *shell = new Custom(8);
    try
      {
        cxx14::rvalue<Custom> r(shell);
        CHECK(false); // 不应到达
      }
    catch (int e)
      {
        CHECK(e == 7);
      }
    CHECK(Custom::live == live_before); // 堆壳已被回收
  }
  Custom::throw_steal = 0;
  CHECK(Custom::live == 0);

  // ---- 8) steal_from “部分修改后抛”：源仍可析构、不泄漏、不双删 ---------
  Custom::partial_steal = 1;
  {
    Custom src(9);
    try
      {
        cxx14::rvalue<Custom> r(src);
        CHECK(false);
      }
    catch (int e)
      {
        CHECK(e == 8);
      }
    CHECK(src.p == 0);        // 契约：源被搬空
    CHECK(Custom::live == 1); // 源对象仍活着，可正常析构
  }
  Custom::partial_steal = 0;
  CHECK(Custom::live == 0);

  // ---- 9) destroy 抛异常：~rvalue 吞下、载体置空、绝不二次 destroy ------
  Custom::throw_destroy = 1;
  {
    cxx14::rvalue<Custom> r(new Custom(10));
    CHECK(Custom::live == 1);
  } // 载体析构：destroy 释放资源后抛，异常被吞，live 只减一次
  CHECK(Custom::live == 0);
  Custom::throw_destroy = 0;

  // ---- 10) move_to_heap 抛异常：release 不动载体，可重试 ---------------
  Custom::throw_heap = 1;
  {
    cxx14::rvalue<Custom> r(new Custom(11));
    try
      {
        r.release();
        CHECK(false);
      }
    catch (int e)
      {
        CHECK(e == 10);
      }
    CHECK(!r.empty() && r.get().value() == 11); // 载体原封不动
    Custom::throw_heap = 0;
    Custom *raw = r.release(); // 重试成功
    CHECK(raw != 0 && raw->value() == 11 && r.empty());
    delete raw;
  }
  Custom::throw_heap = 0;
  CHECK(Custom::live == 0);

  // ---- 11) release 中 destroy 抛异常：堆副本被回收、无泄漏、无二次析构 --
  Custom::throw_destroy = 1;
  {
    cxx14::rvalue<Custom> r(new Custom(12));
    try
      {
        r.release();
        CHECK(false);
      }
    catch (int e)
      {
        CHECK(e == 9);
      }
    CHECK(r.empty());         // 已置空，不会再二次 destroy
    CHECK(Custom::live == 0); // 源资源已释放；堆副本也在 catch 里 delete
  }
  Custom::throw_destroy = 0;
  CHECK(Custom::live == 0);

  // ---- 12) 全部分配/释放配平 -------------------------------------------
  CHECK(g_allocs == g_frees);

  if (g_failures != 0)
    {
      std::printf("move_bug_carrier_lifecycle_test: %d/%d checks failed "
                  "(allocs=%ld frees=%ld)\n",
                  g_failures,
                  g_checks,
                  g_allocs,
                  g_frees);
      return 1;
    }

  std::printf("move_bug_carrier_lifecycle_test: %d checks, 0 failures "
              "(allocs=%ld frees=%ld)\n",
              g_checks,
              g_allocs,
              g_frees);
  return 0;
}
