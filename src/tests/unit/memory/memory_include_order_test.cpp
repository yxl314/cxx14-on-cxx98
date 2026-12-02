// ===========================================================================
// memory_include_order_test.cpp —— <smart_ptr> 与 <memory> 公开面的头序守卫
//
// 背景（task-60 复核结论）：本库公开头存在两套 allocator / default_delete
// 定义源——
//   * src/include/cxx14/detail/ext_shim.hpp 为 shared_ptr/shared_ptr_base 提供
//     cxx14::allocator 与 __allocated_ptr 等兼容设施；
//   * src/include/cxx14/detail/container/allocator.hpp 与
//     src/include/cxx14/detail/memory/default_delete.hpp 为容器支撑层与公开
//     <memory> 面提供完整 allocator_traits / pointer_traits / default_delete。
//
// **唯一受支持的头序是先 <smart_ptr> 后 <memory>**（与伞头
// <cxx14/cxx14.hpp> 的 container → smart_ptr → memory 顺序一致）：此顺序下
// <memory> 对 default_delete / make_unique 走 using 转发（见
// detail/memory/default_delete.hpp 的 _CXX14_UNIQUE_PTR_H 分支），不会重复定义。
// 反过来「<memory> 先于 <smart_ptr>」会命中两套定义源的同名实体重复定义，
// 属历史遗留、**不受支持**（细节见 detail/memory/default_delete.hpp 头注释），
// 因此本守卫只固化受支持顺序。
//
// 覆盖：两个公开面共存 + allocator/allocator_traits/pointer_traits/
// uses_allocator/allocator_arg + unique_ptr/shared_ptr/weak_ptr/make_shared/
// make_unique/allocate_shared/default_delete 的基本 smoke。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/smart_ptr/smart_ptr.hpp>   // 受支持顺序：smart_ptr 先
#include <cxx14/memory/memory.hpp>         // memory 后（走 using 转发）

#include <cstddef>
#include <cstdio>
#include <cstring>

// ---------------------------------------------------------------------------
// 1) unique_ptr / default_delete / make_unique（smart_ptr 面）
// ---------------------------------------------------------------------------
struct Counted
{
  static int live;
  int v;
  Counted() : v(0) { ++live; }
  explicit Counted(int x) : v(x) { ++live; }
  Counted(int a, int b) : v(a + b) { ++live; }
  Counted(int a, int b, int c) : v(a + b + c) { ++live; }
  ~Counted() { --live; }
};
int Counted::live = 0;

// 计数删除器（文件作用域：C++98 不允许局部类型作模板实参）
struct Deleter
{
  int* calls;
  explicit Deleter(int* __c) : calls(__c) { }
  void operator()(Counted* __p) const { ++*calls; delete __p; }
};
static int g_calls = 0;

TEST(MemoryIncludeOrder, unique_ptr_surface)
{
  {
    cxx14::unique_ptr<Counted> p(new Counted(3));
    EXPECT_TRUE(p.get() != 0);
    EXPECT_TRUE(p->v == 3);
    EXPECT_TRUE(static_cast<bool>(p));
    EXPECT_TRUE(Counted::live == 1);
  }
  EXPECT_TRUE(Counted::live == 0);

  // 自定义删除器 + get_deleter（Deleter 定义在文件作用域，C++98 局部类型
  // 不能作模板实参）
  g_calls = 0;
  {
    cxx14::unique_ptr<Counted, Deleter> p(new Counted(1), Deleter(&g_calls));
    EXPECT_TRUE(p.get_deleter().calls == &g_calls);
  }
  EXPECT_TRUE(g_calls == 1);

  // make_unique（C++14，本库返回 cxx14::rvalue 载体，受支持的调用形态）
  {
    cxx14::unique_ptr<Counted> p(cxx14::make_unique<Counted>(4, 5));
    EXPECT_TRUE(p->v == 9);
  }
  EXPECT_TRUE(Counted::live == 0);

  // default_delete 直接使用 + 数组形态
  {
    cxx14::default_delete<Counted> d;
    Counted* raw = new Counted(7);
    d(raw);
    EXPECT_TRUE(Counted::live == 0);
  }
  {
    cxx14::default_delete<Counted[]> d;
    Counted* raw = new Counted[2];
    d(raw);
    EXPECT_TRUE(Counted::live == 0);
  }
}

// enable_shared_from_this 派生类（文件作用域：C++98 不允许局部类型作模板实参）
struct Obj : cxx14::enable_shared_from_this<Obj>
{
  int v;
  Obj() : v(1) { }
};

// uses_allocator 探测目标（同上）
struct UsesAlloc
{
  typedef void allocator_type;
};

// ---------------------------------------------------------------------------
// 2) shared_ptr / weak_ptr / make_shared / allocate_shared（smart_ptr 面）
// ---------------------------------------------------------------------------
TEST(MemoryIncludeOrder, shared_ptr_surface)
{
  {
    cxx14::shared_ptr<Counted> p(new Counted(2));
    cxx14::shared_ptr<Counted> q(p);
    EXPECT_TRUE(p.use_count() == 2);
    EXPECT_TRUE(p.get() == q.get());

    cxx14::weak_ptr<Counted> w(p);
    EXPECT_TRUE(!w.expired());
    EXPECT_TRUE(w.use_count() == 2);
    {
      cxx14::shared_ptr<Counted> locked = w.lock();
      EXPECT_TRUE(locked.get() == p.get());
      EXPECT_TRUE(p.use_count() == 3);
    }
    EXPECT_TRUE(p.use_count() == 2);

    p.reset();
    EXPECT_TRUE(p.use_count() == 0);
    EXPECT_TRUE(w.use_count() == 1);
    q.reset();
    EXPECT_TRUE(w.expired());
  }
  EXPECT_TRUE(Counted::live == 0);

  // make_shared / allocate_shared（0 元与变参）
  {
    cxx14::shared_ptr<Counted> p = cxx14::make_shared<Counted>(6, 7, 8);
    EXPECT_TRUE(p->v == 21);
    EXPECT_TRUE(p.use_count() == 1);
  }
  {
    cxx14::memory::allocator<Counted> a;
    cxx14::shared_ptr<Counted> p = cxx14::allocate_shared<Counted>(a, 9);
    EXPECT_TRUE(p->v == 9);
  }
  EXPECT_TRUE(Counted::live == 0);

  // enable_shared_from_this + owner_less
  {
    cxx14::shared_ptr<Obj> p(new Obj);
    cxx14::shared_ptr<Obj> q = p->shared_from_this();
    EXPECT_TRUE(q.get() == p.get());
    cxx14::owner_less<cxx14::shared_ptr<Obj> > less;
    EXPECT_TRUE(!less(p, q));
  }
}

// ---------------------------------------------------------------------------
// 3) <memory> 公开面：allocator / allocator_traits / pointer_traits /
//    uses_allocator / allocator_arg / uninitialized_copy_n
// ---------------------------------------------------------------------------
TEST(MemoryIncludeOrder, memory_surface)
{
  // 规范面（不受包含顺序影响）：cxx14::memory::allocator 是完整版
  // （构造/析构/分配 + 五件套 typedef）。注：受支持头序下顶层
  // cxx14::allocator 由 detail/ext_shim.hpp 的 shared_ptr 最小分配器占用，
  // 因此完整公开面按 memory/allocator.hpp 的约定走 cxx14::memory::*。
  {
    cxx14::memory::allocator<int> a;
    int* p = a.allocate(1);
    a.construct(p, 42);
    EXPECT_TRUE(*p == 42);
    a.destroy(p);
    a.deallocate(p, 1);
    EXPECT_TRUE(a.max_size() > 0);
  }

  // allocator_traits 完整版
  {
    typedef cxx14::memory::allocator_traits<cxx14::memory::allocator<int> > Traits;
    typedef Traits::pointer pointer;
    cxx14::memory::allocator<int> a;
    pointer p = Traits::allocate(a, 1);
    Traits::construct(a, p, 7);
    EXPECT_TRUE(*p == 7);
    EXPECT_TRUE(Traits::max_size(a) > 0);
    Traits::destroy(a, p);
    Traits::deallocate(a, p, 1);
    // 成员 typedef 齐备（A 类：纯模板，完整实现）
    EXPECT_TRUE(static_cast<bool>(cxx14::is_same<Traits::value_type, int>::value));
    EXPECT_TRUE(static_cast<bool>(cxx14::is_same<Traits::size_type, std::size_t>::value));
    EXPECT_TRUE(static_cast<bool>(cxx14::is_same<Traits::difference_type, std::ptrdiff_t>::value));
    EXPECT_TRUE((Traits::propagate_on_container_copy_assignment::value == false));
    EXPECT_TRUE((Traits::is_always_equal::value == true));
  }

  // pointer_traits
  {
    int x = 5;
    EXPECT_TRUE(cxx14::pointer_traits<int*>::pointer_to(x) == &x);
    EXPECT_TRUE(static_cast<bool>(cxx14::is_same<cxx14::pointer_traits<int*>::element_type, int>::value));
  }

  // uses_allocator / allocator_arg
  {
    EXPECT_TRUE((cxx14::memory::uses_allocator<int,
				     cxx14::memory::allocator<int> >::value == false));
    EXPECT_TRUE((cxx14::memory::uses_allocator<UsesAlloc,
					 cxx14::memory::allocator<int> >::value == false));
    // allocator_arg 是 C++11 的 tag 常量（C++14 接口面，A 类）
    const cxx14::memory::allocator_arg_t* tag = &cxx14::memory::allocator_arg;
    EXPECT_TRUE(tag != 0);
  }

  // uninitialized_copy_n（GCC bits/stl_uninitialized.h 的 C++11 新增）
  {
    int src[3] = {1, 2, 3};
    int dst[3] = {0, 0, 0};
    int* end = cxx14::uninitialized_copy_n(src, 3, dst);
    EXPECT_TRUE(end == dst + 3);
    EXPECT_TRUE(dst[0] == 1 && dst[1] == 2 && dst[2] == 3);
  }

  // addressof / align / destroy 面（<memory> 公开设施）
  {
    int y = 9;
    EXPECT_TRUE(cxx14::addressof(y) == &y);
  }
}
