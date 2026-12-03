// ===========================================================================
// src/tests/unit/move/move_bug_fix_regression_test.cpp
// 回归：move 模块修复批次（BUG-MOVE-001/002/003/005 + COMPOSITE-004）
//
// 修复前缺陷：
//   * BUG-MOVE-001 / COMPOSITE-004（P1）：tag<T> 用裸 &v 取地址 → 用户类型合法
//     重载一元 operator&（COM/CComPtr 风格）时 move/swap/exchange 搬错对象、
//     自交换保护误判，甚至空指针段错误；且被 vector 扩容（move_if_noexcept →
//     tag）与 move_iterator/copy 内部路径放大到「用户从未写 cxx14::move」的
//     普通代码。修复：tag 取地址统一走 cxx14::addressof。
//   * BUG-MOVE-002（P2）：swap 的 enable_if 用 __is_class，union 漏判 →
//     cxx14::swap(union&) 硬错误（std::swap 可用）。修复：改用 is_class_or_union。
//   * BUG-MOVE-003（P2）：rvalue<T> 复制构造在源载体 destroy 违约抛异常时异常
//     从构造函数逸出 → 本载体已窃取的对象永不析构（泄漏）。修复：与 ~rvalue
//     同策略吞下来源载体的 destroy 违约异常。
//   * BUG-MOVE-005（交叉线索）：tag<T&> 因“引用的引用 / 指向引用的指针”不可
//     实例化（utility 层 pair<T&,U> 的 tag 版 get 返回 tag<T&>）。修复：tag 用
//     move_detail::tag_value 把引用 T 归一化为被引用类型。
//
// 覆盖：显式 move/swap/exchange 三入口 + 载体 release + vector 扩容 +
//       move_iterator/copy + null/const-only operator& 变体 + union swap +
//       destroy 违约两路径 + 引用 tag（int&/const int&/类&）。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <cstddef>

namespace
{

// ---------------------------------------------------------------------------
// 重载 operator& 的三种合法形态（代理句柄常见写法）
// ---------------------------------------------------------------------------

// (a) operator& 返回“代理对象”地址（COM/CComPtr 风格）
struct AddrProxy
{
  int v;
  static AddrProxy* decoy;

  explicit AddrProxy(int x) : v(x) { }
  AddrProxy(const AddrProxy& o) : v(o.v) { }
  AddrProxy& operator=(const AddrProxy& o)
  {
    v = o.v;
    return *this;
  }
  AddrProxy(const cxx14::tag<AddrProxy>& t) : v(t.get().v) { t.get().v = -1; }
  AddrProxy& operator=(const cxx14::tag<AddrProxy>& t)
  {
    if (this != &t.get())
      {
        v = t.get().v;
        t.get().v = -1;
      }
    return *this;
  }
  AddrProxy* operator&() { return decoy; }
  const AddrProxy* operator&() const { return decoy; }
};

AddrProxy* AddrProxy::decoy = 0;

// (b) operator& 返回空指针（修复前 tag 消费直接段错误）
struct AddrNull
{
  int v;

  explicit AddrNull(int x) : v(x) { }
  AddrNull(const AddrNull& o) : v(o.v) { }
  AddrNull& operator=(const AddrNull& o)
  {
    v = o.v;
    return *this;
  }
  AddrNull(const cxx14::tag<AddrNull>& t) : v(t.get().v) { t.get().v = -1; }
  AddrNull& operator=(const cxx14::tag<AddrNull>& t)
  {
    if (this != &t.get())
      {
        v = t.get().v;
        t.get().v = -1;
      }
    return *this;
  }
  AddrNull* operator&() { return 0; }
  const AddrNull* operator&() const { return 0; }
};

// (c) 只有 const 版 operator&（const 正确风格；修复前 move 直接编译失败）
struct AddrConst
{
  int v;

  explicit AddrConst(int x) : v(x) { }
  AddrConst(const AddrConst& o) : v(o.v) { }
  AddrConst& operator=(const AddrConst& o)
  {
    v = o.v;
    return *this;
  }
  AddrConst(const cxx14::tag<AddrConst>& t) : v(t.get().v) { t.get().v = -1; }
  AddrConst* operator&() { return 0; }
  const AddrConst* operator&() const { return this; }
};

// ---------------------------------------------------------------------------
// destroy 违约抛异常的类型（BUG-MOVE-003 回归）
// LeakD 的 live 计数在用自定义 destroy 释放资源的分支里手动维护。
// ---------------------------------------------------------------------------
struct LeakD
{
  static long live;
  static int destroy_calls;
  static int throw_at;  // >0：第 throw_at 次 destroy 违约抛（资源已释放后抛）

  int* p;

  explicit LeakD(int x) : p(new int(x)) { ++live; }
  LeakD(const LeakD& o) : p(o.p ? new int(*o.p) : 0) { ++live; }
  LeakD& operator=(const LeakD& o)
  {
    if (this != &o)
      {
        int* q = o.p ? new int(*o.p) : 0;
        delete p;
        p = q;
      }
    return *this;
  }
  LeakD(const cxx14::tag<LeakD>& o) : p(o.get().p)
  {
    o.get().p = 0;
    ++live;
  }
  LeakD& operator=(const cxx14::tag<LeakD>& o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }
  ~LeakD()
  {
    delete p;
    --live;
  }
};

long LeakD::live = 0;
int LeakD::destroy_calls = 0;
int LeakD::throw_at = 0;

// ---------------------------------------------------------------------------
// 简单值类型（引用 tag 回归用）
// ---------------------------------------------------------------------------
struct RefBuf
{
  int v;
  explicit RefBuf(int x) : v(x) { }
};

} // namespace

namespace cxx14
{

// 显式定制点：destroy 可以在“释放资源后”违约抛异常（模拟析构违约），
// 其余转移操作走默认语义的手写等价物。
template <>
struct move_traits<LeakD>
{
  static void steal_from(LeakD* dst, LeakD& src)
  {
    ::new (static_cast<void*>(dst)) LeakD(src);
    delete src.p;
    src.p = 0;
  }
  static void destroy(LeakD* p)
  {
    ++LeakD::destroy_calls;
    if (LeakD::throw_at > 0 && LeakD::destroy_calls == LeakD::throw_at)
      {
        // 模拟“资源已释放的析构过程中抛”：不再调用 ~LeakD。
        delete p->p;
        p->p = 0;
        --LeakD::live;
        throw 9;
      }
    p->~LeakD();
  }
  static LeakD* move_to_heap(LeakD& src) { return new LeakD(src); }
  enum { nothrow_move = 0 };
};

} // namespace cxx14

// ---------------------------------------------------------------------------
// 1) BUG-MOVE-001：operator& 重载后 tag 仍取真实地址（显式 move/swap/exchange）
// ---------------------------------------------------------------------------
TEST(MoveFixRegression, operator_address_is_bypassed)
{
  AddrProxy decoy_obj(999);
  AddrProxy::decoy = cxx14::addressof(decoy_obj);

  // tag 地址就是对象真实地址
  {
    AddrProxy x(1);
    cxx14::tag<AddrProxy> t = cxx14::move(x);
    EXPECT_EQ(cxx14::addressof(x), cxx14::addressof(t.get()));
    AddrProxy y(t);
    EXPECT_EQ(1, y.v);
    EXPECT_EQ(-1, x.v);
    EXPECT_EQ(999, decoy_obj.v);
  }

  // swap：两个不同对象不得被误判为自交换
  {
    AddrProxy a(2), b(3);
    cxx14::swap(a, b);
    EXPECT_EQ(3, a.v);
    EXPECT_EQ(2, b.v);
    EXPECT_EQ(999, decoy_obj.v);
  }

  // exchange copy 入口：new_value 与 obj 不同，不得跳过赋值
  {
    AddrProxy c(4), d(5);
    AddrProxy old = cxx14::exchange(c, d);
    EXPECT_EQ(4, old.v);
    EXPECT_EQ(5, c.v);
    EXPECT_EQ(5, d.v);
  }

  // exchange tag 入口 + 载体 release
  {
    AddrProxy e(6), f(7);
    cxx14::rvalue<AddrProxy> oldc = cxx14::exchange(e, cxx14::move(f));
    EXPECT_EQ(6, oldc.get().v);
    EXPECT_EQ(7, e.v);
    EXPECT_EQ(-1, f.v);
    AddrProxy* raw = oldc.release();
    ASSERT_TRUE(raw != 0);
    EXPECT_EQ(6, raw->v);
    delete raw;
  }

  EXPECT_EQ(999, decoy_obj.v);
  AddrProxy::decoy = 0;
}

// ---------------------------------------------------------------------------
// 2) BUG-MOVE-001：operator& 返回空指针不崩溃；const-only operator& 可编译
// ---------------------------------------------------------------------------
TEST(MoveFixRegression, operator_address_null_and_const_only)
{
  {
    AddrNull x(1);
    AddrNull y(cxx14::move(x));
    EXPECT_EQ(1, y.v);
    EXPECT_EQ(-1, x.v);

    AddrNull a(2), b(3);
    cxx14::swap(a, b);
    EXPECT_EQ(3, a.v);
    EXPECT_EQ(2, b.v);

    AddrNull c(4), d(5);
    AddrNull old = cxx14::exchange(c, d);
    EXPECT_EQ(4, old.v);
    EXPECT_EQ(5, c.v);
  }
  {
    AddrConst x(6);
    AddrConst y(cxx14::move(x));
    EXPECT_EQ(6, y.v);
    EXPECT_EQ(-1, x.v);

    AddrConst a(7), b(8);
    cxx14::swap(a, b);
    EXPECT_EQ(8, a.v);
    EXPECT_EQ(7, b.v);
  }
}

// ---------------------------------------------------------------------------
// 3) COMPOSITE-004：普通 vector::push_back（用户未写 cxx14::move）扩容 +
//    move_iterator/copy 算法路径（根因同一 tag 取地址）
// ---------------------------------------------------------------------------
TEST(MoveFixRegression, composite_vector_growth_and_move_iterator)
{
  AddrProxy decoy_obj(999);
  AddrProxy::decoy = cxx14::addressof(decoy_obj);

  // (a) 仅 vector 扩容：2→4 触发内部 move_if_noexcept → tag
  {
    cxx14::vector<AddrProxy> v;
    v.push_back(AddrProxy(1));
    v.push_back(AddrProxy(2));
    v.push_back(AddrProxy(3));
    ASSERT_EQ(3u, v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(2, v[1].v);
    EXPECT_EQ(3, v[2].v);
    EXPECT_EQ(999, decoy_obj.v);
  }

  // (b) 空 operator& 变体：扩容不得段错误
  {
    cxx14::vector<AddrNull> v;
    v.push_back(AddrNull(1));
    v.push_back(AddrNull(2));
    v.push_back(AddrNull(3));
    ASSERT_EQ(3u, v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(2, v[1].v);
    EXPECT_EQ(3, v[2].v);
  }

  // (c) move_iterator + copy：目标拿到值、源被搬空、代理对象不被触碰
  {
    cxx14::vector<AddrProxy> src;
    src.reserve(8);
    src.push_back(AddrProxy(1));
    src.push_back(AddrProxy(2));
    src.push_back(AddrProxy(3));

    cxx14::vector<AddrProxy> dst;
    dst.reserve(8);
    cxx14::copy(cxx14::make_move_iterator(src.begin()),
                cxx14::make_move_iterator(src.end()),
                cxx14::back_inserter(dst));
    ASSERT_EQ(3u, dst.size());
    EXPECT_EQ(1, dst[0].v);
    EXPECT_EQ(2, dst[1].v);
    EXPECT_EQ(3, dst[2].v);
    EXPECT_EQ(-1, src[0].v);
    EXPECT_EQ(-1, src[1].v);
    EXPECT_EQ(-1, src[2].v);
    EXPECT_EQ(999, decoy_obj.v);
  }

  AddrProxy::decoy = 0;
}

// ---------------------------------------------------------------------------
// 4) BUG-MOVE-002：union 的 swap（std::swap 对可拷贝 union 可用）
// ---------------------------------------------------------------------------
namespace
{
union Uni
{
  int i;
  float f;
};
} // namespace

TEST(MoveFixRegression, union_swap)
{
  Uni a, b;
  a.i = 1;
  b.i = 2;
  cxx14::swap(a, b);
  EXPECT_EQ(2, a.i);
  EXPECT_EQ(1, b.i);

  cxx14::swap(a, a);  // 自交换
  EXPECT_EQ(2, a.i);

  Uni ua[2], ub[2];
  ua[0].i = 3;
  ua[1].i = 4;
  ub[0].i = 5;
  ub[1].i = 6;
  cxx14::swap(ua, ub);  // union 数组一直可用（数组重载 → 逐元素拷贝交换）
  EXPECT_EQ(5, ua[0].i);
  EXPECT_EQ(6, ua[1].i);
  EXPECT_EQ(3, ub[0].i);
  EXPECT_EQ(4, ub[1].i);
}

// ---------------------------------------------------------------------------
// 5) BUG-MOVE-003：载体复制构造/赋值中源载体 destroy 违约不得泄漏
// ---------------------------------------------------------------------------
TEST(MoveFixRegression, copy_ctor_destroy_violation_no_leak)
{
  LeakD::live = 0;
  LeakD::destroy_calls = 0;
  LeakD::throw_at = 0;
  {
    cxx14::rvalue<LeakD> a(new LeakD(1));
    EXPECT_EQ(1, LeakD::live);

    // 第 1 次 destroy = 复制构造里源载体 a 的 _M_reset（违约抛）
    LeakD::throw_at = 1;
    bool caught = false;
    try
      {
        cxx14::rvalue<LeakD> b(a);
        EXPECT_TRUE(b.empty() == false);
        EXPECT_EQ(1, b.get().p ? *b.get().p : -1);
      }
    catch (int)
      {
        caught = true;
      }
    LeakD::throw_at = 0;
    EXPECT_FALSE(caught) << "源 destroy 违约应与 ~rvalue 同策略吞下";
    EXPECT_TRUE(a.empty());
    EXPECT_EQ(0, LeakD::live) << "复制构造不得泄漏已窃取对象";
  }
  EXPECT_EQ(0, LeakD::live);
}

TEST(MoveFixRegression, copy_assign_destroy_violation_no_leak)
{
  LeakD::live = 0;
  LeakD::destroy_calls = 0;
  LeakD::throw_at = 0;
  {
    cxx14::rvalue<LeakD> a(new LeakD(2));
    cxx14::rvalue<LeakD> b(new LeakD(3));
    EXPECT_EQ(2, LeakD::live);

    // 第 1 次 destroy = 目标自身旧值（正常）；第 2 次 = 源载体 b 的 _M_reset（违约抛）
    LeakD::throw_at = 2;
    bool caught = false;
    try
      {
        a = b;
      }
    catch (int)
      {
        caught = true;
      }
    LeakD::throw_at = 0;
    EXPECT_FALSE(caught) << "源 destroy 违约应与 ~rvalue 同策略吞下";
    EXPECT_TRUE(b.empty());
    ASSERT_FALSE(a.empty());
    EXPECT_EQ(3, a.get().p ? *a.get().p : -1);
  }
  EXPECT_EQ(0, LeakD::live);
}

TEST(MoveFixRegression, carrier_lifecycle_normal)
{
  LeakD::live = 0;
  LeakD::destroy_calls = 0;
  LeakD::throw_at = 0;
  {
    cxx14::rvalue<LeakD> a(new LeakD(4));
    cxx14::rvalue<LeakD> b(a);  // 正常复制即转移
    EXPECT_TRUE(a.empty());
    EXPECT_EQ(1, LeakD::live);
    LeakD* raw = b.release();
    ASSERT_TRUE(raw != 0);
    EXPECT_EQ(4, raw->p ? *raw->p : -1);
    delete raw;
  }
  EXPECT_EQ(0, LeakD::live);
}

// ---------------------------------------------------------------------------
// 6) BUG-MOVE-005：tag<T&> 引用类型可实例化，get() 返回同一引用
// ---------------------------------------------------------------------------
TEST(MoveFixRegression, reference_tag)
{
  int i = 5;
  cxx14::tag<int&> ti(i);
  ti.get() = 7;
  EXPECT_EQ(7, i);
  int& r = ti.get();
  r = 8;
  EXPECT_EQ(8, i);

  const int ci = 11;
  cxx14::tag<const int&> tci(ci);
  EXPECT_EQ(11, tci.get());

  RefBuf buf(13);
  cxx14::tag<RefBuf&> tb(buf);
  EXPECT_EQ(cxx14::addressof(buf), cxx14::addressof(tb.get()));
  tb.get().v = 14;
  EXPECT_EQ(14, buf.v);

  // 非引用形态行为不变
  cxx14::tag<RefBuf> tn(buf);
  tn.get().v = 15;
  EXPECT_EQ(15, buf.v);
}
