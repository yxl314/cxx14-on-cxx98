// ===========================================================================
// src/tests/unit/smart_ptr/shared_ptr_bug_array_delete_test.cpp
//
// 【缺陷回归 BUG-SMARTPTR-001】shared_ptr<T[]> 从裸数组指针构造时用
// delete 而非 delete[] 释放 → bad-free / 堆破坏，且只析构首元素。
//
// 复现（修复前）：
//   cxx14::shared_ptr<C[]> p(new C[3]);  // 控制块 _Sp_counted_ptr
//   p.reset();                           // _M_dispose -> delete（单对象）
//   → free(): invalid pointer / rc=134；ASan:
//     alloc-dealloc-mismatch (operator new [] vs operator delete)；
//     g++ 另报 -Wmismatched-new-delete（违背 0 告警口径）。
//   探针对照：probe/smart_ptr/p70_sp_array_shared.cpp、
//   probe/smart_ptr/fix_001_sp_array_delete.cpp。
//
// 根因：C++98 移植版为支持 shared_ptr<T[]> 数组形态，把 __shared_ptr /
// __weak_ptr 的 element_type 从 GCC 6.4 的 _Tp 改为
// remove_extent<_Tp>::type（shared_ptr<T[]> 因此可从 T* 构造），但控制块仍是
// 单对象 _Sp_counted_ptr（_M_dispose 走 delete）。判定采用**方案 B**
// （数组感知控制块，而不是恢复 element_type 的编译期拒绝）：恢复会回归
// 已注册真实用例 src/tests/gcc/fail_lib_repros/shared_from_unique_array.cpp
// 与 shared_ptr<T[]> 的数组语义（GCC 6.4 testsuite 的失败库缺陷）。
// 修复：数组形态的裸指针构造改走 _Sp_counted_deleter + __sp_array_delete
// （delete[]），与 GCC 6.4 之后的 libstdc++ 上游实现一致；单对象路径保持
// delete 不变。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/unit/smart_ptr/shared_ptr_bug_array_delete_test.cpp
// ===========================================================================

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
