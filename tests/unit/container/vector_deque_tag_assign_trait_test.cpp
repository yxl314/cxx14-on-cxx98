// ===========================================================================
// vector_deque_tag_assign_trait_test.cpp —— tag 赋值检测 trait + 中段 insert
// 回归（第三轮 A 类缺陷 A-CONTAINER-W2-002）
//
// 缺陷（基线 v6 79e493f）：vector.hpp:222 / deque.hpp:191 用
//   enum { value = sizeof(test<_Tp>(0)) == sizeof(cxx14::true_type) };
// 但 cxx14::true_type / false_type 的 sizeof 均为 1 → value 恒真，false 分支
// 死代码。导致「explicit tag 构造 + 无 tag 赋值」的类型中段 insert 走
// `__dst = tag<T>` → 硬编译失败（std C++14 等价程序合法）。
//
// 修复后覆盖：
//   * trait 矩阵：Plain=false / NoTagCtor=false / WithTagAssign=true /
//     unique_ptr=true（vector 与 deque 两处）；
//   * explicit tag ctor + copy assign（W）的 vector/deque 中段 insert 编译+运行；
//   * unique_ptr 中段 insert 仍 move-aware（不回归）；
//   * 有 tag 赋值的类型走 true 分支（值正确）；
//   * copy-only Plain 中段 insert 走拷贝路径。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

struct Plain
{
  int v;
  Plain() : v(0) { }
  explicit Plain(int x) : v(x) { }
  Plain(const Plain &o) : v(o.v) { }
  Plain &operator=(const Plain &o) { v = o.v; return *this; }
};

struct NoTagCtor
{
  int v;
  NoTagCtor() : v(0) { }
  explicit NoTagCtor(int x) : v(x) { }
  NoTagCtor(const NoTagCtor &o) : v(o.v) { }
  NoTagCtor &operator=(const NoTagCtor &o) { v = o.v; return *this; }
};

// 有 tag 赋值：应命中 trait 的 true 分支。
struct WithTagAssign
{
  int v;
  WithTagAssign() : v(0) { }
  explicit WithTagAssign(int x) : v(x) { }
  WithTagAssign(const WithTagAssign &o) : v(o.v) { }
  explicit WithTagAssign(const cxx14::tag<WithTagAssign> &o) : v(o.get().v)
  { o.get().v = -1; }
  WithTagAssign &operator=(const WithTagAssign &o) { v = o.v; return *this; }
  WithTagAssign &operator=(const cxx14::tag<WithTagAssign> &o)
  { v = o.get().v; o.get().v = -1; return *this; }
};

// A-002 主场景：explicit tag 构造 + 普通拷贝赋值、无 tag 赋值（false 分支）。
struct W
{
  int v;
  W() : v(0) { }
  explicit W(int x) : v(x) { }
  W(const W &o) : v(o.v) { }
  explicit W(const cxx14::tag<W> &o) : v(o.get().v) { o.get().v = -1; }
  W &operator=(const W &o) { v = o.v; return *this; }
};

} // namespace

TEST(VectorDequeTagAssignTrait, TraitMatrix)
{
  using cxx14::detail::container::__vector_has_tag_assign;
  using cxx14::__deque_detail::__has_tag_assign;

  EXPECT_EQ(0, (int)__vector_has_tag_assign<Plain>::value);
  EXPECT_EQ(0, (int)__vector_has_tag_assign<NoTagCtor>::value);
  EXPECT_EQ(1, (int)__vector_has_tag_assign<WithTagAssign>::value);
  EXPECT_EQ(1, (int)__vector_has_tag_assign<cxx14::unique_ptr<int> >::value);
  EXPECT_EQ(0, (int)__vector_has_tag_assign<W>::value)
      << "W 只有 tag 构造、无 tag 赋值 → false 分支（A-002 主场景）";

  EXPECT_EQ(0, (int)__has_tag_assign<Plain>::value);
  EXPECT_EQ(0, (int)__has_tag_assign<NoTagCtor>::value);
  EXPECT_EQ(1, (int)__has_tag_assign<WithTagAssign>::value);
  EXPECT_EQ(1, (int)__has_tag_assign<cxx14::unique_ptr<int> >::value);
  EXPECT_EQ(0, (int)__has_tag_assign<W>::value)
      << "W 只有 tag 构造、无 tag 赋值 → false 分支（A-002 主场景）";
}

TEST(VectorDequeTagAssignTrait, VectorMiddleInsertExplicitTagCtor)
{
  cxx14::vector<W> v;
  { W x(1); v.push_back(cxx14::move(x)); }
  { W x(2); v.push_back(cxx14::move(x)); }
  { W x(9); v.insert(v.begin() + 1, cxx14::move(x)); }

  ASSERT_EQ(std::size_t(3), v.size());
  EXPECT_EQ(1, v[0].v);
  EXPECT_EQ(9, v[1].v);
  EXPECT_EQ(2, v[2].v);
}

TEST(VectorDequeTagAssignTrait, DequeMiddleInsertExplicitTagCtor)
{
  cxx14::deque<W> d;
  { W x(1); d.push_back(cxx14::move(x)); }
  { W x(2); d.push_back(cxx14::move(x)); }
  { W x(9); d.insert(d.begin() + 1, cxx14::move(x)); }

  ASSERT_EQ(std::size_t(3), d.size());
  EXPECT_EQ(1, d[0].v);
  EXPECT_EQ(9, d[1].v);
  EXPECT_EQ(2, d[2].v);
}

TEST(VectorDequeTagAssignTrait, VectorMiddleInsertUniquePtrStillMoveAware)
{
  cxx14::vector<cxx14::unique_ptr<int> > v;
  { cxx14::unique_ptr<int> p(new int(1)); v.push_back(cxx14::move(p)); }
  { cxx14::unique_ptr<int> p(new int(2)); v.push_back(cxx14::move(p)); }
  { cxx14::unique_ptr<int> p(new int(9)); v.insert(v.begin() + 1, cxx14::move(p)); }

  ASSERT_EQ(std::size_t(3), v.size());
  ASSERT_TRUE(v[1].get() != 0);
  EXPECT_EQ(9, *v[1]);
  EXPECT_EQ(1, *v[0]);
  EXPECT_EQ(2, *v[2]);
}

TEST(VectorDequeTagAssignTrait, DequeMiddleInsertUniquePtrStillMoveAware)
{
  cxx14::deque<cxx14::unique_ptr<int> > d;
  { cxx14::unique_ptr<int> p(new int(1)); d.push_back(cxx14::move(p)); }
  { cxx14::unique_ptr<int> p(new int(2)); d.push_back(cxx14::move(p)); }
  { cxx14::unique_ptr<int> p(new int(9)); d.insert(d.begin() + 1, cxx14::move(p)); }

  ASSERT_EQ(std::size_t(3), d.size());
  ASSERT_TRUE(d[1].get() != 0);
  EXPECT_EQ(9, *d[1]);
  EXPECT_EQ(1, *d[0]);
  EXPECT_EQ(2, *d[2]);
}

TEST(VectorDequeTagAssignTrait, WithTagAssignUsesTrueBranch)
{
  cxx14::vector<WithTagAssign> v;
  { WithTagAssign x(1); v.push_back(cxx14::move(x)); }
  { WithTagAssign x(2); v.push_back(cxx14::move(x)); }
  { WithTagAssign x(9); v.insert(v.begin() + 1, cxx14::move(x)); }

  ASSERT_EQ(std::size_t(3), v.size());
  EXPECT_EQ(1, v[0].v);
  EXPECT_EQ(9, v[1].v);
  EXPECT_EQ(2, v[2].v);
}

TEST(VectorDequeTagAssignTrait, CopyOnlyMiddleInsertStillCopies)
{
  cxx14::vector<Plain> v;
  { Plain x(1); v.push_back(cxx14::move(x)); }
  { Plain x(2); v.push_back(cxx14::move(x)); }
  { Plain x(9); v.insert(v.begin() + 1, cxx14::move(x)); }

  ASSERT_EQ(std::size_t(3), v.size());
  EXPECT_EQ(1, v[0].v);
  EXPECT_EQ(9, v[1].v);
  EXPECT_EQ(2, v[2].v);
}

// ---------------------------------------------------------------------------
// A-CONTAINER-W2-002 覆盖补强：容量已预留时的**就地** insert（不触发扩容），
// 走 __vector_assign_arg 赋值分派（trait 三分支的真实执行入口）。此前用例
// 都触发扩容路径 _M_realloc_insert（uninitialized 构造），trait 赋值分支未被
// 覆盖（D10 门禁可见）。
// ---------------------------------------------------------------------------
TEST(VectorDequeTagAssignTrait, VectorInPlaceInsertAssignPath)
{
  // W：trait=false + has_tag_ctor=true -> __vector_assign_tag_impl2(true_type)
  {
    cxx14::vector<W> v;
    v.reserve(10);
    { W x(1); v.push_back(cxx14::move(x)); }
    { W x(2); v.push_back(cxx14::move(x)); }
    const std::size_t cap = v.capacity();
    { W x(9); v.insert(v.begin() + 1, cxx14::move(x)); }  // 预留容量：不扩容
    EXPECT_EQ(cap, v.capacity());
    ASSERT_EQ(std::size_t(3), v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(9, v[1].v);
    EXPECT_EQ(2, v[2].v);
  }

  // Plain：trait=false + has_tag_ctor=false -> __vector_assign_tag_impl2(false_type)
  {
    cxx14::vector<Plain> v;
    v.reserve(10);
    { Plain x(1); v.push_back(cxx14::move(x)); }
    { Plain x(2); v.push_back(cxx14::move(x)); }
    const std::size_t cap = v.capacity();
    { Plain x(9); v.insert(v.begin() + 1, cxx14::move(x)); }
    EXPECT_EQ(cap, v.capacity());
    ASSERT_EQ(std::size_t(3), v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(9, v[1].v);
    EXPECT_EQ(2, v[2].v);
  }

  // WithTagAssign：trait=true -> __vector_assign_tag_impl(true_type) 直接 tag 赋值
  {
    cxx14::vector<WithTagAssign> v;
    v.reserve(10);
    { WithTagAssign x(1); v.push_back(cxx14::move(x)); }
    { WithTagAssign x(2); v.push_back(cxx14::move(x)); }
    { WithTagAssign x(9); v.insert(v.begin() + 1, cxx14::move(x)); }
    ASSERT_EQ(std::size_t(3), v.size());
    EXPECT_EQ(1, v[0].v);
    EXPECT_EQ(9, v[1].v);
    EXPECT_EQ(2, v[2].v);
  }
}
