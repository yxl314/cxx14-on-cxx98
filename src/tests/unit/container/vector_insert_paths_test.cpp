// ===========================================================================
// src/tests/unit/container/vector_insert_paths_test.cpp
//
// D10 收敛回归：vector 的两条插入入口共用「扩容-搬移-回滚」helper 后，
// 行为保持不变：
//   * _M_insert_aux       insert(pos, const value_type&)      —— 拷贝入口
//   * _M_insert_aux_arg   emplace(pos, args...) / tag 形参     —— 定长实参入口
//
// 覆盖：
//   * 原地路径（容量充足）与扩容路径（_M_realloc_insert）的元素顺序；
//   * 扩容路径异常注入：构造新元素抛出 / 搬移旧元素抛出 —— 强保证，原容器
//     逐字不变、无泄漏；
//   * 原地路径异常注入：搬运末尾成功、拷贝实参抛出（拷贝入口）/ 搬移赋值
//     抛出（实参入口）—— 基本保证，无泄漏、容器仍可继续插入；
//   * 仅 tag 可移动元素的扩容边界（push_back/emplace_back 走 move_if_noexcept）。
//
// 编译（C++98，与 CMake 测试目标同口径）：
//   g++ -std=c++98 -Wall -Wextra -I src/include <本文件>
// ===========================================================================

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/container/container.hpp>

namespace vec_insert_paths
{

struct boom
{
};

// 计数 + 异常注入元素：live 统计存活对象，copies/assigns 统计拷贝构造与
// 拷贝赋值；arm_copy/arm_assign 相对布防“从当前计数起第 N 次抛异常”。
struct counted
{
  static long live;
  static long copies;
  static long assigns;
  static long arm_copy_base;   // 0 = 未布防；否则 copies 到达 base+offset 时抛
  static long arm_copy_offset;
  static long arm_assign_base;
  static long arm_assign_offset;

  int v;

  counted() : v(0) { ++live; }
  explicit counted(int __v) : v(__v) { ++live; }

  counted(const counted &__o) : v(__o.v)
  {
    ++copies;
    if (arm_copy_base > 0 && copies == arm_copy_base + arm_copy_offset)
      throw boom();
    ++live;
  }

  counted &operator=(const counted &__o)
  {
    ++assigns;
    if (arm_assign_base > 0 && assigns == arm_assign_base + arm_assign_offset)
      throw boom();
    v = __o.v;
    return *this;
  }

  ~counted() { --live; }

  // 相对布防：从“当前计数”起第 __nth 次拷贝构造/拷贝赋值抛异常。
  static void
  arm_copy(long __nth)
  {
    arm_copy_base = copies;
    arm_copy_offset = __nth;
  }

  static void
  arm_assign(long __nth)
  {
    arm_assign_base = assigns;
    arm_assign_offset = __nth;
  }

  static void
  disarm()
  {
    arm_copy_base = 0;
    arm_copy_offset = 0;
    arm_assign_base = 0;
    arm_assign_offset = 0;
  }

  static void
  reset()
  {
    live = 0;
    copies = 0;
    assigns = 0;
    disarm();
  }
};

long counted::live = 0;
long counted::copies = 0;
long counted::assigns = 0;
long counted::arm_copy_base = 0;
long counted::arm_copy_offset = 0;
long counted::arm_assign_base = 0;
long counted::arm_assign_offset = 0;

// 可拷贝 + tag 移动构造：让 emplace 的定长实参入口在两条路径上都可实例化
// （原地路径的 __assign_arg 需要可访问的拷贝赋值）。
struct tagged
{
  static long live;
  static long assigns;
  static long arm_assign_base;
  static long arm_assign_offset;

  int v;

  tagged() : v(0) { ++live; }
  explicit tagged(int __v) : v(__v) { ++live; }
  tagged(const tagged &__o) : v(__o.v) { ++live; }
  tagged(const cxx14::tag<tagged> &__o) : v(__o.get().v) { ++live; }

  tagged &operator=(const tagged &__o)
  {
    ++assigns;
    if (arm_assign_base > 0 && assigns == arm_assign_base + arm_assign_offset)
      throw boom();
    v = __o.v;
    return *this;
  }

  ~tagged() { --live; }

  static void
  arm_assign(long __nth)
  {
    arm_assign_base = assigns;
    arm_assign_offset = __nth;
  }

  static void
  reset()
  {
    live = 0;
    assigns = 0;
    arm_assign_base = 0;
    arm_assign_offset = 0;
  }
};

long tagged::live = 0;
long tagged::assigns = 0;
long tagged::arm_assign_base = 0;
long tagged::arm_assign_offset = 0;

// 仅 tag 可移动元素：没有可访问的拷贝构造/拷贝赋值，扩容只能走
// move_if_noexcept 的 tag 形态。
struct moved_only
{
  static long live;

  int v;

  explicit moved_only(int __v) : v(__v) { ++live; }
  moved_only(const cxx14::tag<moved_only> &__o) : v(__o.get().v) { ++live; }
  ~moved_only() { --live; }

private:
  moved_only(const moved_only &);
  moved_only &operator=(const moved_only &);
};

long moved_only::live = 0;

// ---------------------------------------------------------------------------
// 1) 拷贝入口：原地路径 + 扩容路径的元素顺序
// ---------------------------------------------------------------------------
TEST(VectorInsertPaths, copy_insert_order_both_paths)
{
  counted::reset();

  cxx14::vector<counted> v;
  v.reserve(8);
  for (int i = 0; i < 5; ++i)
    v.push_back(counted(i));
  EXPECT_TRUE(v.capacity() >= 8);
  v.insert(v.begin() + 2, counted(99)); // 容量充足：原地腾位路径
  EXPECT_TRUE(v.size() == 6);
  EXPECT_TRUE(v[0].v == 0 && v[1].v == 1 && v[2].v == 99 && v[3].v == 2 &&
              v[4].v == 3 && v[5].v == 4);
  EXPECT_TRUE(counted::live == 6);

  cxx14::vector<counted> w; // 不 reserve：size == capacity，插入必扩容
  for (int i = 0; i < 4; ++i)
    w.push_back(counted(i));
  EXPECT_TRUE(w.size() == w.capacity());
  w.insert(w.begin(), counted(99)); // _M_realloc_insert
  EXPECT_TRUE(w.size() == 5);
  EXPECT_TRUE(w[0].v == 99 && w[1].v == 0 && w[2].v == 1 && w[3].v == 2 &&
              w[4].v == 3);
  EXPECT_TRUE(counted::live == 11);

  v.clear();
  w.clear();
  EXPECT_TRUE(counted::live == 0);
}

// ---------------------------------------------------------------------------
// 2) 扩容路径异常注入：强保证（原容器逐字不变、无泄漏）
// ---------------------------------------------------------------------------
TEST(VectorInsertPaths, realloc_rollback_is_strong)
{
  counted::reset();
  cxx14::vector<counted> v;
  for (int i = 0; i < 4; ++i)
    v.push_back(counted(i));
  EXPECT_TRUE(v.size() == 4 && v.size() == v.capacity());

  // 情形 A：构造新元素时抛出（第 1 次拷贝）→ 回滚新块
  counted::arm_copy(1);
  bool threw = false;
  try
    {
      v.insert(v.begin(), counted(99));
    }
  catch (const boom &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(v.size() == 4);
  for (int i = 0; i < 4; ++i)
    EXPECT_TRUE(v[i].v == i);
  EXPECT_TRUE(counted::live == 4);

  // 情形 B：搬移后半段旧元素时抛出（第 3 次拷贝）→ 回滚已搬移元素与新块
  counted::disarm();
  counted::arm_copy(3);
  threw = false;
  try
    {
      v.insert(v.begin(), counted(99));
    }
  catch (const boom &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(v.size() == 4);
  for (int i = 0; i < 4; ++i)
    EXPECT_TRUE(v[i].v == i);
  EXPECT_TRUE(counted::live == 4);

  // 解除注入后仍正常
  counted::disarm();
  v.insert(v.begin(), counted(99));
  EXPECT_TRUE(v.size() == 5 && v[0].v == 99 && v[4].v == 3);
  v.clear();
  EXPECT_TRUE(counted::live == 0);
}

// ---------------------------------------------------------------------------
// 3) 原地路径异常注入（拷贝入口）：基本保证（无泄漏、容器仍可用）
// ---------------------------------------------------------------------------
TEST(VectorInsertPaths, inplace_exception_no_leak_and_reuse)
{
  counted::reset();
  cxx14::vector<counted> v;
  v.reserve(16);
  for (int i = 0; i < 5; ++i)
    v.push_back(counted(i));
  const std::size_t cap = v.capacity();

  // 第 1 次拷贝：把末尾元素搬到 finish（成功）；
  // 第 2 次拷贝：__x_copy 构造（抛出）→ 容器保持基本保证。
  counted::arm_copy(2);
  bool threw = false;
  try
    {
      v.insert(v.begin(), counted(42));
    }
  catch (const boom &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(v.capacity() == cap); // 未发生扩容
  EXPECT_TRUE(counted::live == static_cast<long>(v.size())); // 无泄漏

  // 失败后容器仍可继续插入，原有元素顺序保持
  counted::disarm();
  v.insert(v.begin(), counted(7));
  EXPECT_TRUE(v[0].v == 7);
  for (std::size_t i = 1; i <= 5 && i < v.size(); ++i)
    EXPECT_TRUE(v[i].v == static_cast<int>(i - 1));
  EXPECT_TRUE(counted::live == static_cast<long>(v.size()));

  v.clear();
  EXPECT_TRUE(counted::live == 0);
}

// ---------------------------------------------------------------------------
// 4) 定长实参入口（emplace）：扩容路径顺序 + 异常回滚
// ---------------------------------------------------------------------------
TEST(VectorInsertPaths, arg_path_realloc_order_and_rollback)
{
  counted::reset();
  cxx14::vector<counted> v;
  for (int i = 0; i < 4; ++i)
    v.push_back(counted(i));
  EXPECT_TRUE(v.size() == v.capacity());

  counted::arm_copy(2); // 新元素拷贝(1) 之后的搬移阶段抛出
  bool threw = false;
  try
    {
      v.emplace(v.begin(), 7);
    }
  catch (const boom &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(v.size() == 4);
  for (int i = 0; i < 4; ++i)
    EXPECT_TRUE(v[i].v == i);
  EXPECT_TRUE(counted::live == 4);

  counted::disarm();
  cxx14::vector<counted>::iterator it = v.emplace(v.begin(), 7);
  EXPECT_TRUE(v.size() == 5 && it == v.begin());
  EXPECT_TRUE(v[0].v == 7 && v[1].v == 0 && v[4].v == 3);
  v.clear();
  EXPECT_TRUE(counted::live == 0);
}

// ---------------------------------------------------------------------------
// 5) 定长实参入口：原地路径 + 搬移赋值异常注入（基本保证）
// ---------------------------------------------------------------------------
TEST(VectorInsertPaths, arg_path_inplace_and_assign_throw)
{
  tagged::reset();
  cxx14::vector<tagged> v;
  for (int i = 0; i < 4; ++i)
    v.push_back(tagged(i));
  EXPECT_TRUE(v.size() == v.capacity());

  cxx14::vector<tagged>::iterator it = v.emplace(v.begin(), 7); // 扩容路径
  EXPECT_TRUE(it == v.begin());
  EXPECT_TRUE(v.size() == 5 && v[0].v == 7 && v[4].v == 3);
  EXPECT_TRUE(v.capacity() > v.size());

  it = v.emplace(v.begin() + 2, 9); // 容量充足：原地路径 + __assign_arg
  EXPECT_TRUE(it == v.begin() + 2);
  EXPECT_TRUE(v.size() == 6);
  EXPECT_TRUE(v[0].v == 7 && v[1].v == 0 && v[2].v == 9 && v[3].v == 1 &&
              v[4].v == 2 && v[5].v == 3);
  EXPECT_TRUE(tagged::live == 6);

  // 原地路径搬移（copy_backward 的拷贝赋值）抛出：基本保证、无泄漏
  tagged::arm_assign(1);
  bool threw = false;
  try
    {
      v.emplace(v.begin(), 5);
    }
  catch (const boom &)
    {
      threw = true;
    }
  EXPECT_TRUE(threw);
  EXPECT_TRUE(tagged::live == static_cast<long>(v.size()));

  tagged::arm_assign_base = 0;
  v.emplace(v.begin(), 6); // 失败后容器仍可用
  EXPECT_TRUE(v[0].v == 6);
  EXPECT_TRUE(tagged::live == static_cast<long>(v.size()));
  v.clear();
  EXPECT_TRUE(tagged::live == 0);
}

// ---------------------------------------------------------------------------
// 6) 仅 tag 可移动元素的扩容边界
// ---------------------------------------------------------------------------
TEST(VectorInsertPaths, move_only_growth_boundary)
{
  moved_only::live = 0;
  cxx14::vector<moved_only> v;
  for (int i = 0; i < 20; ++i) // 多次扩容：全部走 tag 移动
    {
      moved_only t(i);
      v.push_back(cxx14::move(t));
    }
  EXPECT_TRUE(v.size() == 20);
  for (int i = 0; i < 20; ++i)
    EXPECT_TRUE(v[static_cast<std::size_t>(i)].v == i);

  v.emplace_back(21);
  EXPECT_TRUE(v.size() == 21 && v[20].v == 21);
  EXPECT_TRUE(moved_only::live == 21);

  v.clear();
  EXPECT_TRUE(moved_only::live == 0);
}

} // namespace vec_insert_paths
