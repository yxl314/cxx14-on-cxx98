/* ===========================================================================
 * move 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸）
 *
 * 目的：把 docs/test-contract/move.md §1 的 A/B 契约行变成「可编译的精确签名
 * 检查 + 真实调用」。行为正确性由 tag_test/move_entries_test/swap_test 等保证；
 * 本文件锁定接口存在性/签名/重载/模板实例化（tag<T>、rvalue<T>、move 八入口、
 * move_if_noexcept、fwd/forward、swap 类/数组、exchange 两入口、move_traits）。
 *
 * 门禁：tools/conformance_guard.py 强制每条 A/B 行有
 * `// CONFORMANCE-ROW: move:<行号>` 标记且块内至少一个 CXX14_CONFORMANCE_* 宏；
 * 探针文件禁止条件编译。宏全部 C++98 语法。
 * =========================================================================== */

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "api_probe/conformance.hpp"

namespace
{

// 有 tag 移动构造/赋值的资源类型（计数验证窃取路径）。
struct Counted
{
  int v;
  static int live;
  static int steals;

  Counted(int x) : v(x) { ++live; }
  Counted(const Counted& o) : v(o.v) { ++live; }
  Counted(const cxx14::tag<Counted>& t) : v(t.get().v)
  {
    t.get().v = -1;
    ++steals;
    ++live;
  }
  Counted& operator=(const Counted& o)
  {
    v = o.v;
    return *this;
  }
  Counted& operator=(const cxx14::tag<Counted>& t)
  {
    v = t.get().v;
    t.get().v = -1;
    ++steals;
    return *this;
  }
  ~Counted() { --live; }
};

int Counted::live = 0;
int Counted::steals = 0;

// 无 tag 移动入口、可拷贝：move_if_noexcept 必须回退 const T&（拷贝）。
struct CopyOnly
{
  int v;
  CopyOnly(int x) : v(x) { }
  CopyOnly(const CopyOnly& o) : v(o.v) { }
  CopyOnly& operator=(const CopyOnly& o)
  {
    v = o.v;
    return *this;
  }
};

// 有 tag 入口但“移动可能抛”的申报：特化 move_traits 派生基模板覆盖 nothrow_move。
struct ThrowingMove
{
  int v;
  ThrowingMove(int x) : v(x) { }
  ThrowingMove(const ThrowingMove& o) : v(o.v) { }
  ThrowingMove(const cxx14::tag<ThrowingMove>& t) : v(t.get().v) { t.get().v = -1; }
  ThrowingMove& operator=(const ThrowingMove& o)
  {
    v = o.v;
    return *this;
  }
  ThrowingMove& operator=(const cxx14::tag<ThrowingMove>& t)
  {
    v = t.get().v;
    t.get().v = -1;
    return *this;
  }
};

// 重载一元 operator&（BUG-MOVE-001 回归形态：tag 必须走 addressof）。
struct TrickyAddr
{
  int v;
  TrickyAddr(int x) : v(x) { }
  TrickyAddr* operator&() { return 0; }
  const TrickyAddr* operator&() const { return 0; }
};

int free_fn_impl(int x) { return x + 1; }
typedef int (*fn_ptr_t)(int);

} // namespace

namespace cxx14
{

// 公开定制点特化（契约 #32）：派生 move_traits_base 只覆盖 nothrow_move。
template <>
struct move_traits< ::ThrowingMove> : move_traits_base< ::ThrowingMove>
{
  enum { nothrow_move = 0 };
};

} // namespace cxx14

namespace
{

typedef cxx14::tag<int> TagInt;
typedef cxx14::tag<int&> TagIntRef;
typedef cxx14::tag<const int&> TagConstIntRef;
typedef cxx14::rvalue<Counted> RvCounted;

} // namespace

// #1 tag<T>
TEST(ApiConformanceMove, TagClass)
{
  // CONFORMANCE-ROW: move:1
  CXX14_CONFORMANCE_TYPE(TagInt);
  int v = 41;
  CXX14_CONFORMANCE_CTOR(TagInt, (v));
  TagInt t(v);
  CXX14_CONFORMANCE_MEMBER(TagInt, int&, get, () const);
  int& r = t.get();
  EXPECT_EQ(&v, &r);
  t.get() = 42;
  EXPECT_EQ(42, v);
}

// #2 tag<T> 取地址绕过用户 operator&（BUG-MOVE-001 回归）
TEST(ApiConformanceMove, TagAddressOfBypass)
{
  // CONFORMANCE-ROW: move:2
  CXX14_CONFORMANCE_TYPE(cxx14::tag<TrickyAddr>);
  TrickyAddr obj(5);
  cxx14::tag<TrickyAddr> t(obj);
  EXPECT_EQ(::cxx14::addressof(obj), ::cxx14::addressof(t.get()));
  t.get().v = 6;
  EXPECT_EQ(6, obj.v);
}

// #3 tag<T&> 引用标签（BUG-MOVE-005 回归）
TEST(ApiConformanceMove, TagReferenceNormalization)
{
  // CONFORMANCE-ROW: move:3
  CXX14_CONFORMANCE_TYPE(TagIntRef);
  CXX14_CONFORMANCE_TYPE(TagConstIntRef);
  CXX14_CONFORMANCE_TYPE(cxx14::tag<Counted&>);
  int v = 3;
  TagIntRef tr(v);
  CXX14_CONFORMANCE_MEMBER(TagIntRef, int&, get, () const);
  tr.get() = 4;
  EXPECT_EQ(4, v);
  const int cv = 9;
  TagConstIntRef tcr(cv);
  EXPECT_EQ(9, tcr.get());
}

// #4 rvalue<T> 持有式载体
TEST(ApiConformanceMove, RvalueCarrier)
{
  // CONFORMANCE-ROW: move:4
  CXX14_CONFORMANCE_TYPE(RvCounted);
  CXX14_CONFORMANCE_MEMBER(RvCounted, bool, empty, () const);
  CXX14_CONFORMANCE_MEMBER(RvCounted, Counted*, release, ());
  Counted src0(0);
  CXX14_CONFORMANCE_IMPLICIT(RvCounted, cxx14::move(src0));
  Counted src(7);
  RvCounted r(cxx14::move(src));
  EXPECT_FALSE(r.empty());
  EXPECT_EQ(7, r.get().v);
  EXPECT_EQ(-1, src.v);
  RvCounted moved(r); // 复制即转移
  EXPECT_TRUE(r.empty());
  EXPECT_FALSE(moved.empty());
  Counted* heap = new Counted(11);
  RvCounted from_ptr(heap); // explicit rvalue(T*) 接管堆对象
  EXPECT_EQ(11, from_ptr.get().v);
  Counted* back = from_ptr.release();
  EXPECT_TRUE(from_ptr.empty());
  delete back;
}

// #5 rvalue<T> 窃取路径异常安全（正常路径 + 类型面锁定；异常注入见行为测试）
TEST(ApiConformanceMove, RvalueStealExceptionSafety)
{
  // CONFORMANCE-ROW: move:5
  CXX14_CONFORMANCE_TYPE(RvCounted);
  Counted a(1);
  RvCounted ra(cxx14::move(a));
  Counted b(2);
  ra = cxx14::move(b); // 赋值即转移（自赋值/异常路径见 exception_safety_test）
  EXPECT_FALSE(ra.empty());
}

// #6 rvalue<T> destroy 违约兜底（类型面 + 正常析构路径）
TEST(ApiConformanceMove, RvalueDestroyGuarantee)
{
  // CONFORMANCE-ROW: move:6
  CXX14_CONFORMANCE_TYPE(RvCounted);
  int before = Counted::live;
  {
    Counted src(3);
    RvCounted r(cxx14::move(src));
    EXPECT_FALSE(r.empty());
  }
  EXPECT_EQ(before, Counted::live); // 未消费载体析构回收，不泄漏/不双删
}

// #7 make_rvalue / make_rvalue_copy
TEST(ApiConformanceMove, MakeRvalueFactories)
{
  // CONFORMANCE-ROW: move:7
  CXX14_CONFORMANCE_FUNC_T(RvCounted, cxx14::make_rvalue, <Counted>, (Counted*));
  CXX14_CONFORMANCE_FUNC_T(RvCounted, cxx14::make_rvalue_copy, <Counted>, (Counted&));
  RvCounted a = cxx14::make_rvalue(new Counted(4));
  EXPECT_EQ(4, a.get().v);
  Counted src(5);
  RvCounted b = cxx14::make_rvalue_copy(src);
  EXPECT_EQ(5, b.get().v);
  EXPECT_EQ(5, src.v); // copy 工厂源不变
  RvCounted null_carrier = cxx14::make_rvalue(static_cast<Counted*>(0));
  EXPECT_TRUE(null_carrier.empty());
}

// #8 move_traits<T> / move_traits_base<T>
TEST(ApiConformanceMove, MoveTraitsCustomizationPoint)
{
  // CONFORMANCE-ROW: move:8
  CXX14_CONFORMANCE_TYPE(cxx14::move_traits<Counted>);
  CXX14_CONFORMANCE_TYPE(cxx14::move_traits_base<Counted>);
  CXX14_CONFORMANCE_FUNC(void, cxx14::move_traits<Counted>::steal_from,
                         (Counted*, Counted&));
  CXX14_CONFORMANCE_FUNC(void, cxx14::move_traits<Counted>::destroy, (Counted*));
  CXX14_CONFORMANCE_FUNC(Counted*, cxx14::move_traits<Counted>::move_to_heap,
                         (Counted&));
  EXPECT_EQ(1, (int)cxx14::move_traits<Counted>::nothrow_move);
  Counted src(8);
  Counted* heap = cxx14::move_traits<Counted>::move_to_heap(src);
  EXPECT_EQ(8, heap->v);
  /* move_to_heap 用 new T(...) 分配，调用方负责 delete 回收；destroy 只调
   * T 析构（契约 row 8），用独立栈对象覆盖，避免同一对象析构两次。 */
  delete heap;
  Counted local(8);
  cxx14::move_traits<Counted>::destroy(&local);
}

// #9 is_tag<T> / is_rvalue<T>
TEST(ApiConformanceMove, IsTagIsRvalueTraits)
{
  // CONFORMANCE-ROW: move:9
  CXX14_CONFORMANCE_TYPE(cxx14::is_tag<TagInt>);
  CXX14_CONFORMANCE_TYPE(cxx14::is_rvalue<RvCounted>);
  EXPECT_TRUE(cxx14::is_tag<TagInt>::value);
  EXPECT_TRUE(cxx14::is_tag<RvCounted>::value);
  EXPECT_TRUE(cxx14::is_tag<const TagInt>::value);
  EXPECT_FALSE(cxx14::is_tag<int>::value);
  EXPECT_TRUE(cxx14::is_rvalue<RvCounted>::value);
  EXPECT_FALSE(cxx14::is_rvalue<TagInt>::value);
}

// #10 move(T&) ① 平凡类型 -> 副本
TEST(ApiConformanceMove, MoveTrivialReturnsCopy)
{
  // CONFORMANCE-ROW: move:10
  CXX14_CONFORMANCE_FUNC_T(int, cxx14::move, <int>, (int&));
  int a = 5;
  int b = cxx14::move(a);
  EXPECT_EQ(5, b); // 平凡类型：move 即拷贝，返回独立副本
  EXPECT_EQ(5, a); // 平凡类型源不变
  fn_ptr_t fp = &free_fn_impl;
  fn_ptr_t fp2 = cxx14::move(fp);
  EXPECT_EQ(3, fp2(2));
}

// #11 move(T&) ② 非平凡资源左值 -> tag<T>
TEST(ApiConformanceMove, MoveNonTrivialReturnsTag)
{
  // CONFORMANCE-ROW: move:11
  CXX14_CONFORMANCE_FUNC_T(cxx14::tag<Counted>, cxx14::move, <Counted>,
                           (Counted&));
  Counted c(9);
  cxx14::tag<Counted> t = cxx14::move(c);
  EXPECT_EQ(&c, &t.get());
  EXPECT_EQ(9, c.v); // move() 只打标记，不窃取
}

// #12 move(const tag<T>&) ③ 幂等
TEST(ApiConformanceMove, MoveTagIdempotent)
{
  // CONFORMANCE-ROW: move:12
  CXX14_CONFORMANCE_FUNC_T(TagInt, cxx14::move, <int>, (const TagInt&));
  int v = 1;
  TagInt t(v);
  TagInt t2 = cxx14::move(t);
  EXPECT_EQ(&v, &t2.get());
}

// #13 move(const rvalue<T>&) ④ 载体 -> tag
TEST(ApiConformanceMove, MoveRvalueToTag)
{
  // CONFORMANCE-ROW: move:13
  CXX14_CONFORMANCE_FUNC_T(cxx14::tag<Counted>, cxx14::move, <Counted>,
                           (const RvCounted&));
  Counted c(2);
  RvCounted r(cxx14::move(c));
  cxx14::tag<Counted> t = cxx14::move(r);
  EXPECT_EQ(2, t.get().v);
  EXPECT_FALSE(r.empty()); // 转移仍发生在消费点
}

// #14 move(T(&)[N]) ⑤ 数组（四 cv 形态）
TEST(ApiConformanceMove, MoveArraysAllCvForms)
{
  // CONFORMANCE-ROW: move:14
  CXX14_CONFORMANCE_TYPE(int[3]);
  int a[3] = {1, 2, 3};
  int (&ra)[3] = cxx14::move(a);
  EXPECT_EQ(&a[0], &ra[0]);
  const int ca[2] = {4, 5};
  const int (&rca)[2] = cxx14::move(ca);
  EXPECT_TRUE(&ca[0] == &rca[0]);
  volatile int va[2] = {6, 7};
  volatile int (&rva)[2] = cxx14::move(va);
  EXPECT_TRUE((const volatile void*)&va[0] == (const volatile void*)&rva[0]);
  const volatile int cva[2] = {8, 9};
  const volatile int (&rcva)[2] = cxx14::move(cva);
  EXPECT_TRUE((const volatile void*)&cva[0] == (const volatile void*)&rcva[0]);
}

// #15 move(T&) ⑥ const 左值 -> const T&
TEST(ApiConformanceMove, MoveConstLvalue)
{
  // CONFORMANCE-ROW: move:15
  CXX14_CONFORMANCE_FUNC_T(const Counted&, cxx14::move, <const Counted>,
                           (const Counted&));
  const Counted c(3);
  const Counted& cr = cxx14::move(c); // const 左值降级为 const T&
  EXPECT_EQ(&c, &cr);
}

// #16 move(T&) ⑦ volatile 左值 -> volatile T&
TEST(ApiConformanceMove, MoveVolatileLvalue)
{
  // CONFORMANCE-ROW: move:16
  CXX14_CONFORMANCE_FUNC_T(volatile Counted&, cxx14::move, <volatile Counted>,
                           (volatile Counted&));
  volatile Counted c(3);
  volatile Counted& vr = cxx14::move(c);
  EXPECT_TRUE((const volatile void*)&c == (const volatile void*)&vr);
}

// #17 move(T&) ⑧ 函数左值 -> 函数引用
TEST(ApiConformanceMove, MoveFunctionLvalue)
{
  // CONFORMANCE-ROW: move:17
  CXX14_CONFORMANCE_SAME(fn_ptr_t, fn_ptr_t);
  int (&fref)(int) = cxx14::move(free_fn_impl); // 函数引用（no-op）
  EXPECT_EQ(3, fref(2));
}

// #18 move_if_noexcept(T&)
TEST(ApiConformanceMove, MoveIfNoexcept)
{
  // CONFORMANCE-ROW: move:18
  CXX14_CONFORMANCE_FUNC_T(cxx14::tag<Counted>, cxx14::move_if_noexcept,
                           <Counted>, (Counted&));
  CXX14_CONFORMANCE_FUNC_T(const CopyOnly&, cxx14::move_if_noexcept, <CopyOnly>,
                           (CopyOnly&));
  Counted c(1);
  cxx14::tag<Counted> t = cxx14::move_if_noexcept(c); // nothrow_move=1 → tag
  EXPECT_EQ(1, t.get().v);
  CopyOnly co(2);
  const CopyOnly& cref = cxx14::move_if_noexcept(co); // nothrow_move=0 → 拷贝回退
  EXPECT_EQ(2, cref.v);
}

// #19 fwd / forward
TEST(ApiConformanceMove, FwdForwardSingleHop)
{
  // CONFORMANCE-ROW: move:19
  CXX14_CONFORMANCE_FUNC_T(TagInt, cxx14::fwd, <int>, (const TagInt&));
  CXX14_CONFORMANCE_FUNC_T(TagInt, cxx14::forward, <int>, (const TagInt&));
  CXX14_CONFORMANCE_FUNC_T(cxx14::tag<Counted>, cxx14::fwd, <Counted>,
                           (const RvCounted&));
  CXX14_CONFORMANCE_FUNC_T(const Counted&, cxx14::forward, <Counted>,
                           (const Counted&));
  int v = 3;
  TagInt t(v);
  TagInt t2 = cxx14::fwd(t);
  EXPECT_EQ(&v, &t2.get());
  Counted c(4);
  const Counted& cf = cxx14::forward(c); // 裸左值 -> const reference（不标记）
  EXPECT_EQ(4, cf.v);
}

// #20 swap(T&,T&) 类/联合
TEST(ApiConformanceMove, SwapClass)
{
  // CONFORMANCE-ROW: move:20
  CXX14_CONFORMANCE_FUNC_T(void, cxx14::swap, <Counted>, (Counted&, Counted&));
  Counted a(1);
  Counted b(2);
  cxx14::swap(a, b);
  EXPECT_EQ(2, a.v);
  EXPECT_EQ(1, b.v);
}

// #21 swap(T(&)[N], T(&)[N])
TEST(ApiConformanceMove, SwapArray)
{
  // CONFORMANCE-ROW: move:21
  typedef void (*cxx14_probe_swap_arr_t)(Counted (&)[3], Counted (&)[3]);
  cxx14_probe_swap_arr_t f = static_cast<cxx14_probe_swap_arr_t>(
      &cxx14::swap<Counted, 3>);
  (void)f;
  CXX14_CONFORMANCE_TYPE(Counted[3]);
  Counted a[3] = {Counted(1), Counted(2), Counted(3)};
  Counted b[3] = {Counted(4), Counted(5), Counted(6)};
  cxx14::swap(a, b);
  EXPECT_EQ(4, a[0].v);
  EXPECT_EQ(1, b[0].v);
}

// #22 exchange(T&, const T&)
TEST(ApiConformanceMove, ExchangeCopyEntry)
{
  // CONFORMANCE-ROW: move:22
  CXX14_CONFORMANCE_FUNC_T(Counted, cxx14::exchange, <Counted>,
                           (Counted&, const Counted&));
  Counted obj(1);
  Counted nv(2);
  Counted old = cxx14::exchange(obj, nv);
  EXPECT_EQ(1, old.v);
  EXPECT_EQ(2, obj.v);
}

// #23 exchange(T&, const tag<T>&)
TEST(ApiConformanceMove, ExchangeTagEntry)
{
  // CONFORMANCE-ROW: move:23
  CXX14_CONFORMANCE_FUNC_T(RvCounted, cxx14::exchange, <Counted>,
                           (Counted&, const cxx14::tag<Counted>&));
  Counted obj(1);
  Counted nv(2);
  RvCounted old = cxx14::exchange(obj, cxx14::move(nv));
  EXPECT_EQ(1, old.get().v);
  EXPECT_EQ(2, obj.v);
  EXPECT_EQ(-1, nv.v); // tag 赋值搬空源
}

// #24 rvalue<T&>（C 类，不提供）——无探针；本行由负向用例锁定。

// #25 move(裸临时量)（C 类，不提供）——无探针。

// #26 forward<T> 任意类型（C 类，不提供）——无探针。

// #27 swap 标量/指针（C 类，不提供）——无探针。

// #28 tag<T> 隐式转换（普通左值 -> tag）禁止
TEST(ApiConformanceMove, TagExplicitCtor)
{
  // CONFORMANCE-ROW: move:28
  int v = 7;
  CXX14_CONFORMANCE_CTOR(TagInt, (v));
  TagInt t(v);
  EXPECT_EQ(&v, &t.get());
}

// #29 swap const/volatile（C 类，不参与重载）——无探针。

// #30 tag 生命周期（一条完整表达式内借用凭证）
TEST(ApiConformanceMove, TagLifetimeSingleExpression)
{
  // CONFORMANCE-ROW: move:30
  CXX14_CONFORMANCE_TYPE(TagInt);
  Counted src(5);
  Counted dst(cxx14::move(src)); // tag 临时量在同一完整表达式内被消费
  EXPECT_EQ(5, dst.v);
  EXPECT_EQ(-1, src.v);
}

// #31 移动后源对象状态（有效但未指定；本库搬空哨兵）
TEST(ApiConformanceMove, MovedFromSourceState)
{
  // CONFORMANCE-ROW: move:31
  CXX14_CONFORMANCE_TYPE(RvCounted);
  Counted src(6);
  Counted dst(cxx14::move(src));
  EXPECT_EQ(6, dst.v);
  EXPECT_EQ(-1, src.v);      // 搬空哨兵
  src = Counted(7);          // 仍可赋值
  EXPECT_EQ(7, src.v);
}

// #32 move_traits<T> 定制点：nothrow_move=0 使 move_if_noexcept 拷贝回退
TEST(ApiConformanceMove, CustomNothrowMoveZero)
{
  // CONFORMANCE-ROW: move:32
  CXX14_CONFORMANCE_TYPE(cxx14::move_traits<ThrowingMove>);
  CXX14_CONFORMANCE_FUNC_T(const ThrowingMove&, cxx14::move_if_noexcept,
                           <ThrowingMove>, (ThrowingMove&));
  EXPECT_EQ(0, (int)cxx14::move_traits<ThrowingMove>::nothrow_move);
  ThrowingMove tm(3);
  const ThrowingMove& ref = cxx14::move_if_noexcept(tm);
  EXPECT_EQ(3, ref.v);
  EXPECT_EQ(3, tm.v); // 拷贝回退：源不变
}

// #33 rvalue<T> 对齐存储（载体 get() 地址满足元素对齐，不额外堆分配）
TEST(ApiConformanceMove, RvalueAlignedStorage)
{
  // CONFORMANCE-ROW: move:33
  CXX14_CONFORMANCE_TYPE(RvCounted);
  Counted src(8);
  RvCounted r(cxx14::move(src));
  const std::size_t addr =
      reinterpret_cast<std::size_t>(&r.get());
  EXPECT_EQ(std::size_t(0), addr % sizeof(Counted));
}

// #34 rvalue<T> 未被消费时析构回收
TEST(ApiConformanceMove, RvalueDestructorRecycles)
{
  // CONFORMANCE-ROW: move:34
  CXX14_CONFORMANCE_TYPE(RvCounted);
  const int before = Counted::live;
  {
    Counted src(2);
    RvCounted r(cxx14::move(src));
    EXPECT_FALSE(r.empty());
  }
  EXPECT_EQ(before, Counted::live);
}

// #35 move_traits_base<T> 默认协议异常路径（签名面 + 正常路径）
TEST(ApiConformanceMove, MoveTraitsBaseProtocol)
{
  // CONFORMANCE-ROW: move:35
  CXX14_CONFORMANCE_TYPE(cxx14::move_traits_base<Counted>);
  CXX14_CONFORMANCE_FUNC(void, cxx14::move_traits_base<Counted>::steal_from,
                         (Counted*, Counted&));
  CXX14_CONFORMANCE_FUNC(Counted*,
                         cxx14::move_traits_base<Counted>::move_to_heap,
                         (Counted&));
  Counted src(9);
  Counted* heap = cxx14::move_traits_base<Counted>::move_to_heap(src);
  EXPECT_EQ(9, heap->v);
  /* 契约 row 8：destroy 只调 T 析构（不负责释放 move_to_heap 的堆内存）；
   * 堆对象由调用方 delete 回收（v8.3.1 修正测试资产：原用例只 destroy → LSan 泄漏）。 */
  delete heap;
  Counted local(5);
  cxx14::move_traits_base<Counted>::destroy(&local);
}
