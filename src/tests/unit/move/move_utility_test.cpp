// ===========================================================================
// src/tests/move_utility_test.cpp —— C++14 移动语义能力对齐测试
// （move_if_noexcept / swap / exchange / fwd+forward / declval 复用）
//
// 覆盖：
//   * move_if_noexcept 两分支：move_traits<T>::nothrow_move 为真 -> tag<T>
//     （移动）；否则 -> const T&（拷贝回退）—— 含返回类型类别的重载探针验证；
//     nothrow_move 默认值由“有 tag 移动入口”自动判定，显式特化可覆盖
//     （本测试用 move_traits 特化把“移动可能抛”的类型降级为拷贝回退）；
//   * swap：可移动类（三次 tag 移动，零堆分配）、可拷贝类（三次拷贝交换）、
//     数组（类元素/标量元素）、自交换；
//   * exchange 两入口：copy 入口（旧值移动/拷贝取出 + 拷贝赋值），tag 入口
//     （旧值就地进载体、支持 move-only、自交换保护）；
//   * fwd / forward：tag/rvalue -> tag（保标记类别）、裸左值 -> const T&；
//     单跳工厂转发；
//   * declval：由 type_traits 模块提供（本模块不重复实现），伞头可见（编译期
//     可见性验证）。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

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
 * 详见 docs/cxx14兼容说明.md。 */
#if defined(__GNUC__) || defined(__clang__)
#define CXX14_TEST_ALLOC_NOINLINE __attribute__((noinline))
#else
#define CXX14_TEST_ALLOC_NOINLINE
#endif

namespace
{

int g_checks = 0;
int g_failures = 0;


// 堆分配计数：swap 的 tag 移动路径应零分配。
long g_allocs = 0;
long g_frees = 0;

// ---------------------------------------------------------------------------
// 测试资源
// ---------------------------------------------------------------------------

// 可移动（tag 移动构造/赋值）+ 可拷贝：move_if_noexcept 的“tag 分支”，
// swap 的“三次 tag 移动”路径。
struct Movable
{
  int *p;

  Movable() : p(new int(0)) {}
  explicit Movable(int v) : p(new int(v)) {}

  Movable(const Movable &o) : p(new int(*o.p)) {}

  Movable(const cxx14::tag<Movable> &o) : p(o.get().p) { o.get().p = 0; }

  Movable &
  operator=(const Movable &o)
  {
    if (this != &o)
      {
        int *np = new int(*o.p);
        delete p;
        p = np;
      }
    return *this;
  }

  Movable &
  operator=(const cxx14::tag<Movable> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }

  ~Movable() { delete p; }

  int
  value() const
  {
    return p ? *p : -1;
  }
};

// 可拷贝、无 tag 移动入口：move_if_noexcept 的“const T& 拷贝回退”分支，
// swap 的“三次拷贝交换”路径。
struct CopyOnly
{
  int v;
  explicit CopyOnly(int x) : v(x) {}
};

// 有 tag 移动入口（默认 nothrow_move 自动判定为 1），但显式特化
// move_traits::nothrow_move = 0 申报“移动可能抛”：move_if_noexcept 必须回退
// const T&（对应 C++14 is_nothrow_move_constructible 为假时的拷贝回退）。
struct ThrowingMovable
{
  int *p;

  explicit ThrowingMovable(int v) : p(new int(v)) {}
  ThrowingMovable(const ThrowingMovable &o) : p(new int(*o.p)) {}
  ThrowingMovable(const cxx14::tag<ThrowingMovable> &o) : p(o.get().p)
  {
    o.get().p = 0;
  }
  ThrowingMovable &
  operator=(const ThrowingMovable &o)
  {
    if (this != &o)
      {
        int *np = new int(*o.p);
        delete p;
        p = np;
      }
    return *this;
  }
  ThrowingMovable &
  operator=(const cxx14::tag<ThrowingMovable> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }
  ~ThrowingMovable() { delete p; }

  int
  value() const
  {
    return p ? *p : -1;
  }
};

// move-only（tag 双入口；拷贝私有）：exchange tag 入口、move_if_noexcept
// tag 分支。
struct MoveOnly
{
  int *p;

  explicit MoveOnly(int v) : p(new int(v)) {}

  MoveOnly(const cxx14::tag<MoveOnly> &o) : p(o.get().p) { o.get().p = 0; }

  MoveOnly &
  operator=(const cxx14::tag<MoveOnly> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }

  ~MoveOnly() { delete p; }

  int
  value() const
  {
    return p ? *p : -1;
  }

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};

// 类别探针：用重载决议在编译期验证 fwd/forward/move_if_noexcept 的返回类别。
int
move_if_ne_branch(const cxx14::tag<Movable> &)
{
  return 1;
}
int
move_if_ne_branch(const Movable &)
{
  return 2;
}

int
move_if_ne_branch_copy(const cxx14::tag<CopyOnly> &)
{
  return 1;
}
int
move_if_ne_branch_copy(const CopyOnly &)
{
  return 2;
}

int
fwd_kind(const cxx14::tag<Movable> &)
{
  return 1;
}
int
fwd_kind(const Movable &)
{
  return 2;
}

int
move_if_ne_branch_throwing(const cxx14::tag<ThrowingMovable> &)
{
  return 1;
}
int
move_if_ne_branch_throwing(const ThrowingMovable &)
{
  return 2;
}

// 单跳工厂转发：形参是 tag，经 fwd 保持“可移动标记”类别交给构造函数。
Movable
make_forwarded(const cxx14::tag<Movable> &src)
{
  return Movable(cxx14::fwd(src));
}

} // namespace

namespace cxx14
{

// 公开定制点：显式申报“移动可能抛”（nothrow_move = 0），其余转移协议直接
// 继承 move_traits_base。move_if_noexcept 必须据此回退 const T&（拷贝）。
template <>
struct move_traits<ThrowingMovable> : move_traits_base<ThrowingMovable>
{
  enum
  {
    nothrow_move = 0
  };
};

} // namespace cxx14

// 全局替换 new/delete：只计数，不做其它事。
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


TEST(MoveUtility, main_cases)
{

  // GoogleTest 框架在用例开始前已有常驻分配（UnitTest 单例等），不属于本用例的
  // 分配账；从 0 起算，保持迁移前“静态计数器从 0 开始”的原始语义。
  g_allocs = 0;
  g_frees = 0;

  // ---- 1) move_if_noexcept：tag 分支（有 tag 入口 -> 视为不抛的移动） ----
  {
    Movable a(11);
    EXPECT_TRUE(move_if_ne_branch(cxx14::move_if_noexcept(a)) == 1);
    EXPECT_TRUE(move_if_ne_branch(a)
          == 2); // 裸左值（非 move_if_noexcept 结果）走 const&
    cxx14::tag<Movable> t = cxx14::move_if_noexcept(a);
    EXPECT_TRUE(&t.get() == &a); // 只标记，尚未窃取
    EXPECT_TRUE(a.value() == 11);
    Movable b(t); // 消费：移动
    EXPECT_TRUE(b.value() == 11 && a.value() == -1);
  }

  // ---- 2) move_if_noexcept：拷贝回退分支（无 tag 入口 -> const T&） ------
  {
    CopyOnly c(12);
    EXPECT_TRUE(move_if_ne_branch_copy(cxx14::move_if_noexcept(c)) == 2);
    cxx14::tag<CopyOnly> ctag(c); // 显式构造标记：走 tag 重载
    EXPECT_TRUE(move_if_ne_branch_copy(ctag) == 1);
    EXPECT_TRUE(move_if_ne_branch_copy(c) == 2);
    const CopyOnly &cr = cxx14::move_if_noexcept(c);
    EXPECT_TRUE(&cr == &c);
    CopyOnly d(cxx14::move_if_noexcept(c)); // 消费：拷贝
    EXPECT_TRUE(d.v == 12 && c.v == 12);
  }

  // ---- 2b) move_if_noexcept：move_traits 显式定制（nothrow_move = 0） -----
  {
    // 默认值：有 tag 移动入口 -> 自动申报“不抛”；无 tag 入口 -> 0。
    EXPECT_TRUE(cxx14::move_traits<Movable>::nothrow_move == 1);
    EXPECT_TRUE(cxx14::move_traits<CopyOnly>::nothrow_move == 0);
    // 特化后：即使有 tag 入口，也按“移动可能抛”回退拷贝。
    EXPECT_TRUE(cxx14::move_traits<ThrowingMovable>::nothrow_move == 0);

    ThrowingMovable tm(13);
    EXPECT_TRUE(move_if_ne_branch_throwing(cxx14::move_if_noexcept(tm)) == 2);
    const ThrowingMovable &ctm = cxx14::move_if_noexcept(tm);
    EXPECT_TRUE(&ctm == &tm);                  // 只返回 const T&，不标记移动
    ThrowingMovable copy(cxx14::move_if_noexcept(tm)); // 消费：拷贝构造
    EXPECT_TRUE(copy.value() == 13 && tm.value() == 13);     // 源未被搬空

    // 定制点只影响“扩容回退”决策；显式 cxx14::move 仍走移动。
    cxx14::tag<ThrowingMovable> tg(cxx14::move(tm));
    EXPECT_TRUE(move_if_ne_branch_throwing(tg) == 1); // 类别探针：tag 重载可区分
    ThrowingMovable moved(tg);
    EXPECT_TRUE(moved.value() == 13 && tm.value() == -1);
  }

  // ---- 3) swap：可移动类型 -> 三次 tag 移动，零堆分配 --------------------
  {
    Movable a(21);
    Movable b(22);
    long allocs_before = g_allocs;
    cxx14::swap(a, b);
    EXPECT_TRUE(g_allocs == allocs_before); // 全程窃取，无新分配
    EXPECT_TRUE(a.value() == 22 && b.value() == 21);

    Movable &self = a;
    cxx14::swap(a, self); // 自交换：no-op
    EXPECT_TRUE(a.value() == 22);
  }

  // ---- 4) swap：可拷贝类型 -> 三次拷贝交换 -------------------------------
  {
    CopyOnly a(31);
    CopyOnly b(32);
    cxx14::swap(a, b);
    EXPECT_TRUE(a.v == 32 && b.v == 31);
  }

  // ---- 5) swap：数组（类元素走移动 / 标量元素走拷贝） --------------------
  {
    Movable arr1[2] = { Movable(41), Movable(42) };
    Movable arr2[2] = { Movable(43), Movable(44) };
    cxx14::swap(arr1, arr2);
    EXPECT_TRUE(arr1[0].value() == 43 && arr1[1].value() == 44);
    EXPECT_TRUE(arr2[0].value() == 41 && arr2[1].value() == 42);

    int ia[3] = { 1, 2, 3 };
    int ib[3] = { 4, 5, 6 };
    cxx14::swap(ia, ib);
    EXPECT_TRUE(ia[0] == 4 && ia[2] == 6 && ib[0] == 1 && ib[2] == 3);
  }

  // ---- 6) exchange：copy 入口（旧值移动/拷贝取出 + 拷贝赋值） ------------
  {
    CopyOnly a(51);
    CopyOnly b(52);
    CopyOnly old = cxx14::exchange(a, b);
    EXPECT_TRUE(a.v == 52 && old.v == 51 && b.v == 52);

    CopyOnly self(53);
    CopyOnly self_old = cxx14::exchange(self, self); // 自交换 copy 入口
    EXPECT_TRUE(self.v == 53 && self_old.v == 53);

    Movable m(54);
    Movable n(55);
    Movable mold = cxx14::exchange(m, n); // 有 tag 入口：旧值按移动取出
    EXPECT_TRUE(m.value() == 55 && n.value() == 55 && mold.value() == 54);
  }

  // ---- 7) exchange：tag 入口（旧值进载体，move-only 可用） ---------------
  {
    MoveOnly a(61);
    MoveOnly b(62);
    cxx14::rvalue<MoveOnly> old = cxx14::exchange(a, cxx14::move(b));
    EXPECT_TRUE(a.value() == 62);
    EXPECT_TRUE(b.value() == -1);
    EXPECT_TRUE(old.get().value() == 61);
    MoveOnly got(old); // 消费载体取回旧值
    EXPECT_TRUE(got.value() == 61 && old.get().value() == -1);

    // tag 入口自交换：旧值搬进载体、目标留空（不再赋值）
    MoveOnly z(63);
    MoveOnly &zref = z;
    cxx14::rvalue<MoveOnly> zold = cxx14::exchange(z, cxx14::move(zref));
    EXPECT_TRUE(z.value() == -1);
    MoveOnly zgot(zold);
    EXPECT_TRUE(zgot.value() == 63);
  }

  // ---- 8) fwd / forward：保类别（tag/rvalue -> tag；裸左值 -> const T&） --
  {
    Movable a(71);
    EXPECT_TRUE(fwd_kind(cxx14::fwd(cxx14::move(a))) == 1); // tag
    EXPECT_TRUE(fwd_kind(cxx14::fwd(a)) == 2);              // const Movable&
    EXPECT_TRUE(a.value() == 71);                           // 裸左值不窃取

    EXPECT_TRUE(fwd_kind(cxx14::forward<Movable>(cxx14::move(a))) == 1);
    EXPECT_TRUE(fwd_kind(cxx14::forward(a)) == 2);

    // 单跳工厂转发：tag -> fwd -> 构造函数
    Movable src(72);
    Movable dst_obj(make_forwarded(cxx14::move(src)));
    EXPECT_TRUE(dst_obj.value() == 72);
    EXPECT_TRUE(src.p == 0); // 已被窃取

    // rvalue 载体经 fwd 转成基类标记（转移仍推迟到消费点）
    cxx14::rvalue<Movable> carrier(new Movable(73));
    cxx14::tag<Movable> ct = cxx14::fwd(carrier);
    EXPECT_TRUE(&ct.get() == &carrier.get());
    Movable from_carrier(ct);
    EXPECT_TRUE(from_carrier.value() == 73 && carrier.get().value() == -1);
  }

  // ---- 9) declval：复用 type_traits 模块（本模块不重复实现） -------------
  // declval 只声明不定义，只能出现在未求值上下文；此处验证伞头可见性。
  {
    typedef char declval_visible
      [(sizeof(cxx14::declval<Movable>()) == sizeof(Movable)) ? 1 : -1];
    (void)sizeof(declval_visible);
    typedef char declval_ref_visible
      [(sizeof(cxx14::declval<const Movable &>()) == sizeof(Movable)) ? 1 : -1];
    (void)sizeof(declval_ref_visible);
    ++g_checks; // 纯编译期可见性检查（失败则编译不过）
  }

  // ---- 10) 泄漏总检查 ---------------------------------------------------
  EXPECT_TRUE(g_allocs == g_frees);

  EXPECT_EQ(g_failures, 0);

  std::printf(
    "move_utility_test: %d checks, 0 failures (allocs=%ld frees=%ld)\n",
    g_checks,
    g_allocs,
    g_frees);

}

