// ===========================================================================
// deque_insert_fill_exception_test.cpp —— deque::insert(pos, count, value)
// 异常回滚的**元素析构**回归（第三轮 A 类 P1 缺陷 A-CONTAINER-W2-003）
//
// 缺陷（baseline v6 79e493f）：deque.hpp 的
// __uninitialized_move_fill / __uninitialized_fill_move 两个 helper 缺少
// try/catch + _Destroy 清理（GCC 6.4 bits/stl_uninitialized.h:418-461 均有），
// 当 insert 的填充/移动构造抛异常时，已构造的新元素永不析构 →
// deque::insert(begin()+1 / end()-1, count, value) 异常路径永久泄漏。
// _M_insert_aux 的 catch 只 _M_destroy_nodes（释放节点数组，不析构元素）。
//
// 修复后：填充抛出时销毁已移动构造元素；移动抛出时销毁已填充元素（强保证）。
//
// 覆盖：
//   * 前半分支（pos 靠前）insert(begin()+1, 3, v)，第 3 次拷贝抛 → 无泄漏；
//   * 后半分支（pos 靠后）insert(end()-1, 3, v)，第 4 次拷贝抛 → 无泄漏；
//   * 异常后容器内容不变（强保证）；
//   * 正常路径值/顺序正确；
//   * 容器析构后 alive == 0（ASan detect_leaks=1 / valgrind 验证同源）。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

struct Res
{
  static int alive;
  static int copies;
  static int throw_at;
  int *heap;

  explicit Res(int v = 0) : heap(new int(v)) { ++alive; }

  Res(const Res &o) : heap(new int(*o.heap))
  {
    if (throw_at > 0 && ++copies == throw_at)
      {
        delete heap;
        throw std::runtime_error("copy");
      }
    ++alive;
  }

  ~Res()
  {
    delete heap;
    --alive;
  }

  Res &operator=(const Res &o)
  {
    *heap = *o.heap;
    return *this;
  }

  int value() const { return *heap; }
};

int Res::alive = 0;
int Res::copies = 0;
int Res::throw_at = 0;

void reset_counters()
{
  Res::alive = 0;
  Res::copies = 0;
  Res::throw_at = 0;
}

} // namespace

TEST(DequeInsertFillException, FrontHalfNoLeakOnFillThrow)
{
  reset_counters();
  {
    cxx14::deque<Res> d;
    for (int i = 0; i < 4; ++i)
      d.push_back(Res(i + 1));
    Res::copies = 0;
    Res::throw_at = 3;                    // 第 3 次拷贝抛（含 __x_copy 在内）
    bool thrown = false;
    try
      {
        d.insert(d.begin() + 1, 3, Res(42));
      }
    catch (const std::runtime_error &)
      {
        thrown = true;
      }
    EXPECT_TRUE(thrown);
    EXPECT_EQ(std::size_t(4), d.size());  // 强保证：容器保持原状
    for (int i = 0; i < 4; ++i)
      EXPECT_EQ(i + 1, d[static_cast<std::size_t>(i)].value());
    EXPECT_EQ(4, Res::alive)              // 只保留原 4 个元素，无已构造新元素泄漏
        << "异常回滚后已构造元素必须全部析构（A-CONTAINER-W2-003）";
  }
  EXPECT_EQ(0, Res::alive)                // 容器析构后无残留
      << "deque 析构后仍有 Res 未析构 → 泄漏";
}

TEST(DequeInsertFillException, BackHalfNoLeakOnMoveThrow)
{
  reset_counters();
  {
    cxx14::deque<Res> d;
    for (int i = 0; i < 4; ++i)
      d.push_back(Res(i + 1));
    Res::copies = 0;
    Res::throw_at = 4;                    // 后半分支：第 4 次拷贝抛
    bool thrown = false;
    try
      {
        d.insert(d.end() - 1, 3, Res(42));
      }
    catch (const std::runtime_error &)
      {
        thrown = true;
      }
    EXPECT_TRUE(thrown);
    EXPECT_EQ(std::size_t(4), d.size());
    for (int i = 0; i < 4; ++i)
      EXPECT_EQ(i + 1, d[static_cast<std::size_t>(i)].value());
    EXPECT_EQ(4, Res::alive)
        << "异常回滚后已构造元素必须全部析构（A-CONTAINER-W2-003）";
  }
  EXPECT_EQ(0, Res::alive);
}

TEST(DequeInsertFillException, SuccessPathValues)
{
  reset_counters();
  {
    cxx14::deque<Res> d;
    for (int i = 0; i < 4; ++i)
      d.push_back(Res(i + 1));
    d.insert(d.begin() + 1, 3, Res(42));
    ASSERT_EQ(std::size_t(7), d.size());
    EXPECT_EQ(1, d[0].value());
    EXPECT_EQ(42, d[1].value());
    EXPECT_EQ(42, d[2].value());
    EXPECT_EQ(42, d[3].value());
    EXPECT_EQ(2, d[4].value());
    EXPECT_EQ(4, d[6].value());

    d.insert(d.end() - 1, 2, Res(7));
    ASSERT_EQ(std::size_t(9), d.size());
    EXPECT_EQ(7, d[7].value());
    EXPECT_EQ(4, d[8].value());
  }
  EXPECT_EQ(0, Res::alive);
}
