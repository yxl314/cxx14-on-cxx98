// ===========================================================================
// src/tests/unit/smart_ptr/shared_ptr_bug_nullptr_deleter_test.cpp
//
// 【缺陷回归 BUG-SMARTPTR-003】shared_ptr<X>(nullptr_t, Deleter) 与
// (nullptr_t, Deleter, Alloc) 编译期硬错误（该接受却拒绝）。
//
// 复现（修复前）：
//   cxx14::shared_ptr<X> p(0, Del(&c));                     // 2 参
//   cxx14::shared_ptr<X> q(0, Del(&c), cxx14::allocator<X>()); // 3 参
//   → no match for call to '(Del) (cxx14::_Sp_nullptr_t*&)'
//     （shared_ptr_base.hpp:1009 / :632）；
//   探针对照：probe/smart_ptr/p03_nullptr_deleter0.cpp、
//             probe/smart_ptr/x82_nullptr_deleter3.cpp、
//             probe/smart_ptr/fix_003_sp_nullptr_deleter.cpp
//
// 根因：cxx14 的 nullptr_t 是 _Sp_nullptr_t*（不是 std::nullptr_t），把 __p
// 直接交给控制块时 _Ptr 被推导为 _Sp_nullptr_t*，删除器按错误指针类型实例化。
// 修复：两个 nullptr_t + Deleter 构造函数改以 static_cast<element_type*>(0)
// 建控制块，可观察语义与 std 一致（get()==0、use_count()==1、析构调用
// d(element_type*(0))）。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/unit/smart_ptr/shared_ptr_bug_nullptr_deleter_test.cpp
// ===========================================================================

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace
{

struct X
{
  int v;
  X() : v(0) {}
};

struct Del
{
  int *calls;
  int *seen;

  explicit Del(int *__c) : calls(__c), seen(0) {}

  void
  operator()(X *__p) const
  {
    if (__p == 0)
      ++*calls;
    *seen = (__p == 0) ? 1 : 0;
  }
};

std::size_t g_alloc_calls = 0;
std::size_t g_dealloc_calls = 0;

// 极简 C++98 分配器：只统计控制块分配/释放，验证 3 参构造确实走分配器。
template <typename _Tp>
struct CountingAlloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename _Up>
  struct rebind
  {
    typedef CountingAlloc<_Up> other;
  };

  CountingAlloc() {}
  template <typename _Up>
  CountingAlloc(const CountingAlloc<_Up> &)
  {
  }

  pointer
  allocate(size_type __n, const void * = 0)
  {
    ++g_alloc_calls;
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    ++g_dealloc_calls;
    ::operator delete(__p);
  }
};

} // namespace

// 两参：shared_ptr<X>(nullptr_t, Deleter)。析构调用 d(nullptr) 恰好一次。
TEST(SharedPtrBugNullptrDeleter, two_argument_nullptr_with_deleter)
{
  int calls = 0;
  int seen_null = 0;
  {
    Del d(&calls);
    d.seen = &seen_null;
    cxx14::shared_ptr<X> p(0, d);
    EXPECT_TRUE(p.get() == 0);
    EXPECT_EQ(1, (int)p.use_count());
  }
  EXPECT_EQ(1, calls);
  EXPECT_EQ(1, seen_null);
}

// 空 shared_ptr 的 use_count 为 0（与 nullptr+删除器 的 1 语义对照）。
TEST(SharedPtrBugNullptrDeleter, empty_shared_ptr_use_count)
{
  cxx14::shared_ptr<X> e;
  EXPECT_TRUE(e.get() == 0);
  EXPECT_EQ(0, (int)e.use_count());
}

// 三参：shared_ptr<X>(nullptr_t, Deleter, Alloc)，控制块走传入分配器。
TEST(SharedPtrBugNullptrDeleter, three_argument_nullptr_with_deleter_and_alloc)
{
  int calls = 0;
  int seen_null = 0;
  g_alloc_calls = 0;
  g_dealloc_calls = 0;
  {
    Del d(&calls);
    d.seen = &seen_null;
    cxx14::shared_ptr<X> p(0, d, CountingAlloc<X>());
    EXPECT_TRUE(p.get() == 0);
    EXPECT_EQ(1, (int)p.use_count());
    EXPECT_EQ(1u, g_alloc_calls);
  }
  EXPECT_EQ(1, calls);
  EXPECT_EQ(1, seen_null);
  EXPECT_EQ(1u, g_alloc_calls);
  EXPECT_EQ(1u, g_dealloc_calls);
}

// 原生路径对照：shared_ptr<X>(static_cast<X*>(0), Deleter) 语义一致。
TEST(SharedPtrBugNullptrDeleter, raw_null_pointer_with_deleter)
{
  int calls = 0;
  int seen_null = 0;
  {
    Del d(&calls);
    d.seen = &seen_null;
    cxx14::shared_ptr<X> p(static_cast<X *>(0), d);
    EXPECT_TRUE(p.get() == 0);
    EXPECT_EQ(1, (int)p.use_count());
  }
  EXPECT_EQ(1, calls);
  EXPECT_EQ(1, seen_null);
}

// reset 形式：空指针 + 删除器 替换现有对象，旧对象正常释放、新删除器被调用。
TEST(SharedPtrBugNullptrDeleter, reset_with_null_pointer_and_deleter)
{
  int calls = 0;
  int seen_null = 0;
  {
    cxx14::shared_ptr<X> p(new X);
    EXPECT_TRUE(p.get() != 0);
    Del d(&calls);
    d.seen = &seen_null;
    p.reset(static_cast<X *>(0), d);
    EXPECT_TRUE(p.get() == 0);
    EXPECT_EQ(1, (int)p.use_count());
    EXPECT_EQ(0, calls);
  }
  EXPECT_EQ(1, calls);
  EXPECT_EQ(1, seen_null);
}
