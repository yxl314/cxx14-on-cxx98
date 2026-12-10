// vector_deque_tag_assign_trait_test.cpp —— tag 赋值检测 trait + 中段 insert 回归
//
// 背景：tag 赋值检测 trait 若用 sizeof 比较 true_type/false_type 会恒真（两者
// sizeof 均为 1），false 分支成死代码；于是「explicit tag 构造 + 无 tag 赋值」
// 的类型中段 insert 走 `__dst = tag<T>` → 硬编译失败（std C++14 等价程序合法）。
//
// 覆盖：trait 矩阵 Plain/NoTagCtor/WithTagAssign/unique_ptr（vector 与 deque）；
// explicit tag ctor + copy assign 的中段 insert；unique_ptr 中段 insert 仍
// move-aware；有 tag 赋值走 true 分支；copy-only Plain 走拷贝路径。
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

// 主场景：explicit tag 构造 + 普通拷贝赋值、无 tag 赋值（false 分支）。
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

// 覆盖补强：容量已预留时的**就地** insert（不触发扩容），
// 走 __vector_assign_arg 赋值分派（trait 三分支的真实执行入口）。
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
