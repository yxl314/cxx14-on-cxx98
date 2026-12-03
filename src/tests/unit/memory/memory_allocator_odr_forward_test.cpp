// ===========================================================================
// memory_allocator_odr_forward_test.cpp —— allocator/allocator_traits 唯一性
// 回归（P18 / D2；包含顺序 A：先伞头 <cxx14/cxx14.hpp>，后 <memory>）
//
// 背景：P18 前 smart_ptr 的兼容层 <detail/ext_shim.hpp> 与
// detail/container/allocator.hpp 各自定义一套 cxx14::allocator /
// allocator_traits；本顺序下 cxx14::allocator 指向 ext_shim 版本、而
// cxx14::memory::allocator 指向容器版本，二者不是同一类型（ODR/ABI 风险）。
// P18 把唯一实体收口到 detail/container + detail/memory，ext_shim 只做 using。
//
// 本文件固化本顺序下的编译期断言；反向顺序见
// memory_allocator_odr_reverse_test.cpp（两文件必须同时通过）。
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>          // 顺序 A：伞头先
#include <cxx14/memory/memory.hpp>  // memory 后

typedef cxx14::allocator<int>               top_alloc_t;
typedef cxx14::memory::allocator<int>       mem_alloc_t;
typedef cxx14::allocator_traits<top_alloc_t>    top_traits_t;
typedef cxx14::memory::allocator_traits<top_alloc_t> mem_traits_t;

// 文档 6.2 的 static_assert 形式（C++98 下用库内 CXX14_STATIC_ASSERT）
CXX14_STATIC_ASSERT((cxx14::is_same<top_alloc_t, mem_alloc_t>::value),
                    p18_forward_alloc_same);
CXX14_STATIC_ASSERT((cxx14::is_same<top_traits_t, mem_traits_t>::value),
                    p18_forward_traits_same);

TEST(MemoryAllocatorOdr, forward_order_same_entity)
{
  // 顶层 allocator 与 memory::allocator 可互换使用（同一类型：分配/释放配平）
  {
    top_alloc_t a;
    int *p = a.allocate(1);
    a.construct(p, 41);
    EXPECT_TRUE(*p == 41);
    a.destroy(p);
    a.deallocate(p, 1);
  }

  // 顶层 allocator_traits 与 memory::allocator_traits 同一实体
  {
    mem_alloc_t a;
    int *p = top_traits_t::allocate(a, 1);
    top_traits_t::construct(a, p, 7);
    EXPECT_TRUE(*p == 7);
    EXPECT_TRUE(top_traits_t::max_size(a) > 0);
    mem_traits_t::destroy(a, p);
    mem_traits_t::deallocate(a, p, 1);
  }

  // 伞头引入的 smart_ptr 使用同一 allocator 实体做 allocate_shared
  {
    mem_alloc_t a;
    cxx14::shared_ptr<int> sp = cxx14::allocate_shared<int>(a, 9);
    EXPECT_TRUE(sp.get() != 0);
    EXPECT_TRUE(*sp == 9);
    EXPECT_TRUE(sp.use_count() == 1);
  }
}
