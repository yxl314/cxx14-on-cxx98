// ===========================================================================
// memory_allocator_odr_reverse_test.cpp —— allocator/allocator_traits 唯一性
// 回归（P18 / D2；包含顺序 B：先 <memory>，后伞头 <cxx14/cxx14.hpp>）
//
// 与 memory_allocator_odr_forward_test.cpp 成对：P18 前本顺序下 ext_shim 的
// 第二套定义因 _CXX14_MEMORY_ALLOCATOR_HPP 守卫被跳过，顶层/memory 恰好一致但
// 顺序 A 不一致；P18 统一实体后两种顺序都必须是同一类型。
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>  // 顺序 B：memory 先
#include <cxx14/cxx14.hpp>          // 伞头后

typedef cxx14::allocator<int>               top_alloc_t;
typedef cxx14::memory::allocator<int>       mem_alloc_t;
typedef cxx14::allocator_traits<top_alloc_t>    top_traits_t;
typedef cxx14::memory::allocator_traits<top_alloc_t> mem_traits_t;

CXX14_STATIC_ASSERT((cxx14::is_same<top_alloc_t, mem_alloc_t>::value),
                    p18_reverse_alloc_same);
CXX14_STATIC_ASSERT((cxx14::is_same<top_traits_t, mem_traits_t>::value),
                    p18_reverse_traits_same);

TEST(MemoryAllocatorOdr, reverse_order_same_entity)
{
  // 同一实体的分配/构造/销毁/释放（顶层名与 memory:: 名混用）
  {
    mem_alloc_t a;
    int *p = top_traits_t::allocate(a, 1);
    mem_traits_t::construct(a, p, 11);
    EXPECT_TRUE(*p == 11);
    mem_traits_t::destroy(a, p);
    top_traits_t::deallocate(a, p, 1);
  }

  // 伞头中的 allocate_shared 与先包含的 memory::allocator 共用实体
  {
    mem_alloc_t a;
    cxx14::shared_ptr<int> sp = cxx14::allocate_shared<int>(a, 13);
    EXPECT_TRUE(sp.get() != 0);
    EXPECT_TRUE(*sp == 13);
  }
}
