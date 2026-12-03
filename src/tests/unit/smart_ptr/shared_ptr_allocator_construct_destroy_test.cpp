// ===========================================================================
// shared_ptr_allocator_construct_destroy_test.cpp —— allocate_shared 的
// 分配器 construct/destroy 分派回归测试（LWG2070）
//
// 覆盖：
//   * 分配器提供成员 construct/destroy、且是私有构造/析构类型的 friend 时，
//     allocate_shared 必须走分配器成员（计数断言 = 1/1），否则该 TU 在
//     全局 placement new / 直接析构路径上无法编译；
//   * 分配器成员为“非模板成员”与“成员模板”两种形态；
//   * 没有成员钩子的普通分配器仍可工作（回退 placement new / 析构函数）。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/unit/smart_ptr/shared_ptr_allocator_construct_destroy_test.cpp
// ===========================================================================

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace
{

std::size_t g_hook_construct = 0;
std::size_t g_hook_destroy = 0;

std::size_t g_tpl_construct = 0;
std::size_t g_tpl_destroy = 0;

template <typename _Tp>
struct HookAlloc;

// 私有构造/析构：只有 HookAlloc 能访问。若 allocate_shared 未走分配器成员
// 钩子，此处会在编译期直接暴露（这正是 P39 发现的缺陷形态）。
class Hidden
{
  Hidden() : _M_value(42) {}
  ~Hidden() {}
  friend struct HookAlloc<Hidden>;

public:
  int
  value() const
  {
    return _M_value;
  }

private:
  int _M_value;
};

// 非模板成员 construct/destroy 的分配器（friend 访问 Hidden 私有构造/析构）。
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

  void
  construct(pointer __p)
  {
    ++g_hook_construct;
    ::new (static_cast<void *>(__p)) _Tp();
  }

  void
  destroy(pointer __p)
  {
    ++g_hook_destroy;
    __p->~_Tp();
  }
};

// 成员模板 construct/destroy 的分配器：验证 C++98 下的模板成员探测。
template <typename _Tp>
struct TemplateHookAlloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename _Up>
  struct rebind
  {
    typedef TemplateHookAlloc<_Up> other;
  };

  TemplateHookAlloc() {}
  template <typename _Up>
  TemplateHookAlloc(const TemplateHookAlloc<_Up> &)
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
    ++g_tpl_construct;
    ::new (static_cast<void *>(__p)) _Up();
  }

  template <typename _Up, typename _A1>
  void
  construct(_Up *__p, const _A1 &__a1)
  {
    ++g_tpl_construct;
    ::new (static_cast<void *>(__p)) _Up(__a1);
  }

  template <typename _Up>
  void
  destroy(_Up *__p)
  {
    ++g_tpl_destroy;
    __p->~_Up();
  }
};

// 无 construct/destroy 成员的普通分配器：回退路径仍须可用。
template <typename _Tp>
struct BareAlloc
{
  typedef _Tp value_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;

  template <typename _Up>
  struct rebind
  {
    typedef BareAlloc<_Up> other;
  };

  BareAlloc() {}
  template <typename _Up>
  BareAlloc(const BareAlloc<_Up> &)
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

TEST(SmartPtrAllocatorHooks, AllocateSharedUsesMemberConstructDestroy)
{
  g_hook_construct = 0;
  g_hook_destroy = 0;

  {
    HookAlloc<Hidden> a;
    cxx14::shared_ptr<Hidden> p = cxx14::allocate_shared<Hidden>(a);

    EXPECT_TRUE(p.get() != 0);
    EXPECT_EQ(42, p->value());
    EXPECT_EQ(1u, g_hook_construct);
    EXPECT_EQ(0u, g_hook_destroy);
  }

  // 最后一个引用释放：元素析构必须走分配器成员 destroy（friend 才能访问
  // Hidden 的私有析构）。
  EXPECT_EQ(1u, g_hook_destroy);
}

TEST(SmartPtrAllocatorHooks, TraitsUseTemplateMemberConstructDestroy)
{
  g_tpl_construct = 0;
  g_tpl_destroy = 0;

  typedef cxx14::allocator_traits<TemplateHookAlloc<int> > _Traits;
  TemplateHookAlloc<int> a;
  int *raw = a.allocate(2);

  _Traits::construct(a, raw);
  _Traits::construct(a, raw + 1, 7);

  EXPECT_EQ(2u, g_tpl_construct);
  EXPECT_EQ(0, *raw);
  EXPECT_EQ(7, *(raw + 1));

  _Traits::destroy(a, raw);
  _Traits::destroy(a, raw + 1);
  EXPECT_EQ(2u, g_tpl_destroy);

  a.deallocate(raw, 2);
}

TEST(SmartPtrAllocatorHooks, BareAllocatorFallsBackToPlacementNew)
{
  BareAlloc<int> a;

  cxx14::shared_ptr<int> p = cxx14::allocate_shared<int>(a, 7);
  EXPECT_TRUE(p.get() != 0);
  EXPECT_EQ(7, *p);

  cxx14::shared_ptr<int> q = cxx14::allocate_shared<int>(a);
  EXPECT_TRUE(q.get() != 0);
  EXPECT_EQ(0, *q);
}

} // namespace
