// shared_ptr<T[]> 数组感知控制块回归：从裸数组指针构造的数组形态必须走 delete[]
// （单对象 delete 会 bad-free 且只析构首元素）；单对象路径保持 delete 不变。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace
{

int g_ctor = 0;
int g_dtor = 0;
int g_live = 0;

struct Elem
{
  int v;

  Elem() : v(0) { ++g_ctor; ++g_live; }
  explicit Elem(int __x) : v(__x) { ++g_ctor; ++g_live; }
  Elem(const Elem &__o) : v(__o.v) { ++g_ctor; ++g_live; }
  ~Elem() { ++g_dtor; --g_live; }

private:
  Elem &operator=(const Elem &);
};

void
reset_counters()
{
  g_ctor = 0;
  g_dtor = 0;
  g_live = 0;
}

struct ArrayDeleter
{
  int *calls;

  explicit ArrayDeleter(int *__c) : calls(__c) {}

  void
  operator()(Elem *__p) const
  {
    delete[] __p;
    ++*calls;
  }
};

} // namespace

// 无界数组：new Elem[3] 必须由 delete[] 释放（delete 只析构 1 个 + 堆破坏）。
TEST(SharedPtrBugArrayDelete, unbounded_array_from_raw_pointer)
{
  reset_counters();
  {
    cxx14::shared_ptr<Elem[]> p(new Elem[3]);
    EXPECT_TRUE(p.get() != 0);
    EXPECT_EQ(1, (int)p.use_count());
    EXPECT_EQ(3, g_live);
    p.reset();
    EXPECT_EQ(3, g_dtor);
    EXPECT_EQ(0, g_live);
  }
  EXPECT_EQ(3, g_dtor);
  EXPECT_EQ(0, g_live);
}

// 已知长度数组 shared_ptr<Elem[N]>：同样走 delete[]。
TEST(SharedPtrBugArrayDelete, bounded_array_from_raw_pointer)
{
  reset_counters();
  {
    cxx14::shared_ptr<Elem[4]> p(new Elem[4]);
    EXPECT_EQ(1, (int)p.use_count());
    EXPECT_EQ(4, g_live);
    EXPECT_EQ(0, g_dtor);
  }
  EXPECT_EQ(4, g_dtor);
  EXPECT_EQ(0, g_live);
}

// POD 数组：元素可写、可释放（ASan 下此用例可检出 offset/越界）。
TEST(SharedPtrBugArrayDelete, pod_array_from_raw_pointer)
{
  cxx14::shared_ptr<int[]> p(new int[8]);
  for (int i = 0; i < 8; ++i)
    p.get()[i] = i * i;
  EXPECT_EQ(0, p.get()[0]);
  EXPECT_EQ(49, p.get()[7]);
  p.reset();
  EXPECT_TRUE(p.get() == 0);
  EXPECT_EQ(0, (int)p.use_count());
}

// 拷贝共享同一数组控制块：use_count 正确，最后一次释放恰好 delete[] 一次。
TEST(SharedPtrBugArrayDelete, copy_shares_array_control_block)
{
  reset_counters();
  {
    cxx14::shared_ptr<Elem[]> p(new Elem[2]);
    cxx14::shared_ptr<Elem[]> q = p;
    EXPECT_EQ(2, (int)p.use_count());
    EXPECT_TRUE(p == q);
    {
      cxx14::weak_ptr<Elem[]> w = p;
      cxx14::shared_ptr<Elem[]> l = w.lock();
      EXPECT_EQ(3, (int)p.use_count());
      EXPECT_TRUE(l.get() == p.get());
    }
    EXPECT_EQ(2, (int)p.use_count());
  }
  EXPECT_EQ(2, g_dtor);
  EXPECT_EQ(0, g_live);
}

// 自定义删除器路径（unique_ptr<T[]> 迁移）：default_delete<T[]> 走 delete[]。
TEST(SharedPtrBugArrayDelete, unique_ptr_array_migration)
{
  reset_counters();
  {
    cxx14::unique_ptr<Elem[]> u(new Elem[3]);
    cxx14::shared_ptr<Elem[]> p(cxx14::move(u));
    EXPECT_TRUE(u.get() == 0);
    EXPECT_EQ(1, (int)p.use_count());
    EXPECT_EQ(3, g_live);
    p.reset();
  }
  EXPECT_EQ(3, g_dtor);
  EXPECT_EQ(0, g_live);
}

// 显式数组删除器 + 裸数组指针：删除器负责 delete[]（不得被单对象 delete 绕过）。
TEST(SharedPtrBugArrayDelete, raw_array_pointer_with_array_deleter)
{
  reset_counters();
  int calls = 0;
  {
    cxx14::shared_ptr<Elem[]> p(new Elem[3], ArrayDeleter(&calls));
    EXPECT_EQ(1, (int)p.use_count());
    EXPECT_EQ(3, g_live);
  }
  EXPECT_EQ(1, calls);
  EXPECT_EQ(3, g_dtor);
  EXPECT_EQ(0, g_live);
}
