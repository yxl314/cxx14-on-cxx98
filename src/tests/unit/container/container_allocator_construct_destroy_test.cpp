// ===========================================================================
// container_allocator_construct_destroy_test.cpp —— 容器路径的分配器
// construct/destroy 分派回归测试（LWG2070）
//
// 覆盖：
//   * list 的元素构造/析构走 allocator_traits 分派：分配器提供成员模板
//     construct/destroy（friend 访问私有构造/析构）时按成员调用（计数断言），
//     这是“私有构造/析构 + friend 分配器”的容器侧回归点；
//   * 没有成员钩子的普通分配器仍可工作（回退 placement new / 析构函数）。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/unit/container/container_allocator_construct_destroy_test.cpp
// ===========================================================================

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/container/container.hpp>

namespace
{

std::size_t g_hook_construct = 0;
std::size_t g_hook_destroy = 0;

template <typename _Tp>
struct HookAlloc;

// 私有构造/析构：只有 HookAlloc 的任意重绑定特化能访问（list 的节点分配器
// 会重绑定到 _List_node<T>，因此 friend 必须授予整个模板）。
class Hidden
{
  Hidden() : _M_value(42) {}
  ~Hidden() {}
  template <typename _Up>
  friend struct HookAlloc;

public:
  int
  value() const
  {
    return _M_value;
  }

private:
  int _M_value;
};

// 成员模板 construct/destroy：节点分配器重绑定后仍能构造/析构元素。
template <typename _Tp>
struct HookAlloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename _Up>
  struct rebind
  {
    typedef HookAlloc<_Up> other;
  };

  HookAlloc() {}
  template <typename _Up>
  HookAlloc(const HookAlloc<_Up> &)
  {
  }

  pointer
  allocate(size_type __n, const void * = 0)
  {
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    ::operator delete(__p);
  }

  size_type
  max_size() const
  {
    return size_type(-1) / sizeof(_Tp);
  }

  template <typename _Up>
  void
  construct(_Up *__p)
  {
    ++g_hook_construct;
    ::new (static_cast<void *>(__p)) _Up();
  }

  template <typename _Up>
  void
  destroy(_Up *__p)
  {
    ++g_hook_destroy;
    __p->~_Up();
  }
};

// 无钩子的普通分配器。
template <typename _Tp>
struct PlainAlloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename _Up>
  struct rebind
  {
    typedef PlainAlloc<_Up> other;
  };

  PlainAlloc() {}
  template <typename _Up>
  PlainAlloc(const PlainAlloc<_Up> &)
  {
  }

  pointer
  allocate(size_type __n, const void * = 0)
  {
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }

  void
  deallocate(pointer __p, size_type)
  {
    ::operator delete(__p);
  }

  size_type
  max_size() const
  {
    return size_type(-1) / sizeof(_Tp);
  }
};

TEST(ContainerAllocatorHooks, ListUsesMemberConstructDestroy)
{
  g_hook_construct = 0;
  g_hook_destroy = 0;

  {
    cxx14::list<Hidden, HookAlloc<Hidden> > l;
    l.emplace_back();
    l.emplace_back();
    EXPECT_EQ(2u, l.size());
    EXPECT_EQ(2u, g_hook_construct);
    EXPECT_EQ(0u, g_hook_destroy);

    l.pop_back();
    EXPECT_EQ(1u, g_hook_destroy);

    l.clear();
    EXPECT_EQ(2u, g_hook_destroy);
    EXPECT_TRUE(l.empty());
  }

  // 离开作用域时 list 已为空，计数不再变化。
  EXPECT_EQ(2u, g_hook_construct);
  EXPECT_EQ(2u, g_hook_destroy);
}

TEST(ContainerAllocatorHooks, ListPlainAllocatorFallsBackToPlacementNew)
{
  cxx14::list<int, PlainAlloc<int> > l;
  l.push_back(3);
  l.push_back(4);

  EXPECT_EQ(2u, l.size());
  EXPECT_EQ(3, l.front());
  EXPECT_EQ(4, l.back());
}

} // namespace
