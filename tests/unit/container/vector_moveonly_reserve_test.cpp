// ===========================================================================
// vector_moveonly_reserve_test.cpp —— vector reserve/shrink_to_fit 的
// move-aware 回归（第三轮 A 类缺陷 A-CONTAINER-W2-001）
//
// 缺陷（基线 v6 79e493f）：reserve 扩容走 _M_allocate_and_copy ->
// __uninitialized_copy_a（拷贝构造），对 move-only 元素（unique_ptr 等）
// 硬编译失败；C++14 [vector.capacity]/reserve 要求元素按 MoveInsertable
// 搬移。修复后：reserve 走 __uninitialized_move_if_noexcept_a（有 tag 移动
// 构造则移动，否则拷贝回退），shrink_to_fit 内部 reserve 同步修复。
//
// 覆盖：
//   * vector<unique_ptr<int>>：push×3 -> reserve(100) 值正确；
//     shrink_to_fit() 后值正确且容量收敛；
//   * 搬移计数：可 tag 移动类型 reserve/shrink 应 move（copy 计数=0）；
//   * copy-only 类型语义不回归：reserve 仍拷贝；
//   * reserve(n <= capacity) 不搬移。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstddef>

namespace
{

struct MoveCounted
{
  int value;
  static int copy_ctor;
  static int move_ctor;

  explicit MoveCounted(int v) : value(v) { }

  MoveCounted(const MoveCounted &o) : value(o.value) { ++copy_ctor; }

  MoveCounted(const cxx14::tag<MoveCounted> &o) : value(o.get().value)
  {
    o.get().value = -1; // 移动后源值未指定；置 -1 便于检测“是否真的搬移”
    ++move_ctor;
  }

  MoveCounted &operator=(const MoveCounted &o)
  {
    value = o.value;
    return *this;
  }

  MoveCounted &operator=(const cxx14::tag<MoveCounted> &o)
  {
    value = o.get().value;
    o.get().value = -1;
    return *this;
  }
};

int MoveCounted::copy_ctor = 0;
int MoveCounted::move_ctor = 0;

struct CopyOnly
{
  int value;
  static int copy_ctor;
  explicit CopyOnly(int v) : value(v) { }
  CopyOnly(const CopyOnly &o) : value(o.value) { ++copy_ctor; }
  CopyOnly &operator=(const CopyOnly &o) { value = o.value; return *this; }
};

int CopyOnly::copy_ctor = 0;

} // namespace

TEST(VectorMoveOnlyReserve, UniquePtrReserveAndShrink)
{
  cxx14::vector<cxx14::unique_ptr<int> > v;
  for (int i = 1; i <= 3; ++i)
  {
    cxx14::unique_ptr<int> p(new int(i));
    v.push_back(cxx14::move(p));
  }
  ASSERT_EQ(std::size_t(3), v.size());

  v.reserve(100);
  ASSERT_EQ(std::size_t(3), v.size());
  EXPECT_GE(v.capacity(), std::size_t(100));
  for (int i = 0; i < 3; ++i)
  {
    ASSERT_TRUE(v[static_cast<std::size_t>(i)].get() != 0);
    EXPECT_EQ(i + 1, *v[static_cast<std::size_t>(i)]);
  }

  v.shrink_to_fit();
  ASSERT_EQ(std::size_t(3), v.size());
  EXPECT_EQ(v.size(), v.capacity());
  for (int i = 0; i < 3; ++i)
  {
    ASSERT_TRUE(v[static_cast<std::size_t>(i)].get() != 0);
    EXPECT_EQ(i + 1, *v[static_cast<std::size_t>(i)]);
  }

  // reserve 收缩（n <= capacity）不搬移、不失效
  v.reserve(0);
  ASSERT_EQ(std::size_t(3), v.size());
  EXPECT_EQ(1, *v[0]);
}

TEST(VectorMoveOnlyReserve, ReserveMovesInsteadOfCopies)
{
  MoveCounted::copy_ctor = 0;
  MoveCounted::move_ctor = 0;

  cxx14::vector<MoveCounted> v;
  for (int i = 1; i <= 3; ++i)
  {
    MoveCounted c(i);
    v.push_back(cxx14::move(c));
  }
  ASSERT_EQ(std::size_t(3), v.size());

  MoveCounted::copy_ctor = 0;
  MoveCounted::move_ctor = 0;
  v.reserve(50);

  EXPECT_EQ(0, MoveCounted::copy_ctor)
      << "reserve 扩容对可移动元素必须走 move，不得拷贝";
  EXPECT_EQ(3, MoveCounted::move_ctor);
  for (int i = 0; i < 3; ++i)
    EXPECT_EQ(i + 1, v[static_cast<std::size_t>(i)].value);

  // shrink_to_fit 的搬移同样应 move（临时 vector 逐元素 tag 移入 + swap）
  MoveCounted::copy_ctor = 0;
  MoveCounted::move_ctor = 0;
  v.shrink_to_fit();
  EXPECT_EQ(0, MoveCounted::copy_ctor);
  EXPECT_EQ(3, MoveCounted::move_ctor);
  ASSERT_EQ(std::size_t(3), v.size());
  for (int i = 0; i < 3; ++i)
    EXPECT_EQ(i + 1, v[static_cast<std::size_t>(i)].value);
}

TEST(VectorMoveOnlyReserve, CopyOnlyTypeStillCopies)
{
  CopyOnly::copy_ctor = 0;

  cxx14::vector<CopyOnly> v;
  v.push_back(CopyOnly(1)); // 临时量绑定 const&：一次拷贝
  v.push_back(CopyOnly(2));
  ASSERT_EQ(std::size_t(2), v.size());
  for (std::size_t i = 0; i < v.size(); ++i)
    EXPECT_EQ(static_cast<int>(i) + 1, v[i].value);

  CopyOnly::copy_ctor = 0;
  v.reserve(40);

  EXPECT_EQ(2, CopyOnly::copy_ctor)
      << "无 tag 移动入口的 copy-only 类型，reserve 应保持拷贝语义";
  ASSERT_EQ(std::size_t(2), v.size());
  EXPECT_EQ(1, v[0].value);
  EXPECT_EQ(2, v[1].value);
}
