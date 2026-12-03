// memory 模块：未初始化存储算法契约
// （[uninitialized.copy] 20.6.12、[uninitialized.fill] 20.6.13；
//   destroy/destroy_n 为 C++17 std::destroy 的等价物，本库提前提供，见契约 B 类）。
//
// 关键契约：构造过程中抛异常时，必须销毁已构造的元素（[uninitialized.copy]/3
// 与 /5 的 “destroying the objects that were constructed”）；本文件用计数类型
// 逐条锁定该异常保证（历史逃逸点：memory.md 要求测 uninitialized_* 异常安全）。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <new>

namespace
{

struct TrackState
{
  static int attempts;    // 构造尝试次数（含抛异常那次）
  static int constructed; // 成功完成构造的对象数
  static int destroyed;   // 析构次数
  static int throw_at;    // 第几次构造尝试时抛异常（0 = 不抛）
  static void reset(int ta)
  {
    attempts = 0;
    constructed = 0;
    destroyed = 0;
    throw_at = ta;
  }
};
int TrackState::attempts = 0;
int TrackState::constructed = 0;
int TrackState::destroyed = 0;
int TrackState::throw_at = 0;

struct Tracked
{
  int value;
  Tracked() : value(0)
  {
    ++TrackState::attempts;
    if (TrackState::throw_at != 0 && TrackState::attempts == TrackState::throw_at)
      throw 42;
    ++TrackState::constructed;
  }
  explicit Tracked(int v) : value(v)
  {
    ++TrackState::attempts;
    if (TrackState::throw_at != 0 && TrackState::attempts == TrackState::throw_at)
      throw 42;
    ++TrackState::constructed;
  }
  Tracked(const Tracked &other) : value(other.value)
  {
    ++TrackState::attempts;
    if (TrackState::throw_at != 0 && TrackState::attempts == TrackState::throw_at)
      throw 42;
    ++TrackState::constructed;
  }
  ~Tracked()
  {
    ++TrackState::destroyed;
  }

private:
  Tracked &operator=(const Tracked &);
};

union RawTracked
{
  double force_align;
  char bytes[sizeof(Tracked) * 8];
};

union RawInt
{
  double force_align;
  char bytes[sizeof(int) * 8];
};

// 用未初始化算法填好的区域必须由调用方销毁；这里统一用 cxx14::destroy。
void release(const Tracked *first, const Tracked *last)
{
  cxx14::destroy(first, last);
}

TEST(MemoryUninitialized, CopyBasic)
{
  int src[3];
  src[0] = 1;
  src[1] = 2;
  src[2] = 3;
  RawInt raw;
  int *out = reinterpret_cast<int *>(raw.bytes);
  int *last = cxx14::uninitialized_copy(src, src + 3, out);
  EXPECT_TRUE(last == out + 3);
  EXPECT_TRUE(out[0] == 1 && out[1] == 2 && out[2] == 3);
  EXPECT_TRUE(src[0] == 1 && src[2] == 3); // 源不变
  cxx14::destroy(out, last);
}

TEST(MemoryUninitialized, CopyNBasic)
{
  int src[3];
  src[0] = 4;
  src[1] = 5;
  src[2] = 6;
  RawInt raw;
  int *out = reinterpret_cast<int *>(raw.bytes);
  int *last = cxx14::uninitialized_copy_n(src, 2, out);
  EXPECT_TRUE(last == out + 2);
  EXPECT_TRUE(out[0] == 4 && out[1] == 5);
  cxx14::destroy(out, last);
}

TEST(MemoryUninitialized, FillAndFillNBasic)
{
  RawInt raw;
  int *out = reinterpret_cast<int *>(raw.bytes);
  cxx14::uninitialized_fill(out, out + 3, 9);   // [uninitialized.fill] 返回 void
  EXPECT_TRUE(out[0] == 9 && out[1] == 9 && out[2] == 9);
  cxx14::destroy(out, out + 3);

  int *last2 = cxx14::uninitialized_fill_n(out, 4, 11);
  EXPECT_TRUE(last2 == out + 4);
  EXPECT_TRUE(out[0] == 11 && out[3] == 11);
  cxx14::destroy(out, last2);
}

TEST(MemoryUninitialized, EmptyRangesReturnResult)
{
  RawInt raw;
  int *out = reinterpret_cast<int *>(raw.bytes);
  EXPECT_TRUE(cxx14::uninitialized_copy(out, out, out) == out);
  EXPECT_TRUE(cxx14::uninitialized_copy_n(out, 0, out) == out);
  cxx14::uninitialized_fill(out, out, 1);   // 空区间无操作
  EXPECT_TRUE(cxx14::uninitialized_fill_n(out, 0, 1) == out);
}

// ---------------------------------------------------------------------------
// 异常安全：已构造元素必须被销毁（[uninitialized.copy]/3、/5）
// ---------------------------------------------------------------------------
TEST(MemoryUninitialized, CopyExceptionSafetyDestroysConstructed)
{
  TrackState::reset(0);
  Tracked src[5];
  TrackState::reset(3);   // src 构造完成后再设抛出点
  RawTracked raw;
  Tracked *out = reinterpret_cast<Tracked *>(raw.bytes);
  bool caught = false;
  try
  {
    cxx14::uninitialized_copy(src, src + 5, out);
  }
  catch (int)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  EXPECT_TRUE(TrackState::attempts == 3);   // 第 3 次构造尝试抛出
  EXPECT_TRUE(TrackState::constructed == 2);
  EXPECT_TRUE(TrackState::destroyed == 2);  // 已构造的 2 个被销毁、无泄漏
  TrackState::reset(0);
}

TEST(MemoryUninitialized, CopyNExceptionSafetyDestroysConstructed)
{
  TrackState::reset(0);
  Tracked src[4];
  TrackState::reset(2);
  RawTracked raw;
  Tracked *out = reinterpret_cast<Tracked *>(raw.bytes);
  bool caught = false;
  try
  {
    cxx14::uninitialized_copy_n(src, 4, out);
  }
  catch (int)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  EXPECT_TRUE(TrackState::attempts == 2);
  EXPECT_TRUE(TrackState::constructed == 1);
  EXPECT_TRUE(TrackState::destroyed == 1);
  TrackState::reset(0);
}

TEST(MemoryUninitialized, FillExceptionSafetyDestroysConstructed)
{
  TrackState::reset(2);
  RawTracked raw;
  Tracked *out = reinterpret_cast<Tracked *>(raw.bytes);
  Tracked proto(7);
  TrackState::reset(2);
  bool caught = false;
  try
  {
    cxx14::uninitialized_fill(out, out + 4, proto);
  }
  catch (int)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  EXPECT_TRUE(TrackState::attempts == 2);
  EXPECT_TRUE(TrackState::constructed == 1);
  EXPECT_TRUE(TrackState::destroyed == 1);
  TrackState::reset(0);
}

TEST(MemoryUninitialized, FillNExceptionSafetyDestroysConstructed)
{
  TrackState::reset(3);
  RawTracked raw;
  Tracked *out = reinterpret_cast<Tracked *>(raw.bytes);
  Tracked proto(8);
  TrackState::reset(3);
  bool caught = false;
  try
  {
    cxx14::uninitialized_fill_n(out, 5, proto);
  }
  catch (int)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  EXPECT_TRUE(TrackState::attempts == 3);
  EXPECT_TRUE(TrackState::constructed == 2);
  EXPECT_TRUE(TrackState::destroyed == 2);
  TrackState::reset(0);
}

TEST(MemoryUninitialized, DefaultNBasicAndExceptionSafety)
{
  TrackState::reset(0);
  RawTracked raw;
  Tracked *out = reinterpret_cast<Tracked *>(raw.bytes);
  Tracked *last = cxx14::uninitialized_default_n(out, 3);
  EXPECT_TRUE(last == out + 3);
  EXPECT_TRUE(TrackState::constructed == 3);
  release(out, last);
  EXPECT_TRUE(TrackState::destroyed == 3);

  TrackState::reset(2);
  bool caught = false;
  try
  {
    cxx14::uninitialized_default_n(out, 4);
  }
  catch (int)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
  EXPECT_TRUE(TrackState::attempts == 2);
  EXPECT_TRUE(TrackState::constructed == 1);
  EXPECT_TRUE(TrackState::destroyed == 1);
  TrackState::reset(0);
}

// ---------------------------------------------------------------------------
// destroy / destroy_n
// ---------------------------------------------------------------------------
TEST(MemoryUninitialized, DestroyRangeAndDestroyN)
{
  TrackState::reset(0);
  RawTracked raw;
  Tracked *out = reinterpret_cast<Tracked *>(raw.bytes);
  for (int i = 0; i < 4; ++i)
    ::new (static_cast<void *>(out + i)) Tracked(i);
  EXPECT_TRUE(TrackState::constructed == 4);

  cxx14::destroy(out, out + 2);
  EXPECT_TRUE(TrackState::destroyed == 2);

  Tracked *next = cxx14::destroy_n(out + 2, 2);
  EXPECT_TRUE(TrackState::destroyed == 4);
  EXPECT_TRUE(next == out + 4);
}

} // namespace
