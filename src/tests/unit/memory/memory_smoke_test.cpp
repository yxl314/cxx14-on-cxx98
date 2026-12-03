// memory 模块聚合头可用性冒烟：只 include 公开聚合头，验证 allocator /
// allocator_traits / pointer_traits / addressof / align / uninitialized_* 可达。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

TEST(MemorySmoke, AggregationHeaderWorks)
{
  cxx14::allocator<int> a;
  int *p = a.allocate(1);
  ASSERT_TRUE(p != 0);
  a.construct(p, 7);
  EXPECT_TRUE(*p == 7);
  a.destroy(p);
  a.deallocate(p, 1);
  EXPECT_TRUE(cxx14::allocator_traits<cxx14::allocator<int> >::max_size(a) > 0);
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<int *>::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::value_type, int>::value));

  // 聚合头可达性：addressof / destroy / uninitialized_* / align /
  // default_delete / make_unique（后两者 owner=smart_ptr，本模块只验证可达）。
  int x = 1;
  EXPECT_TRUE(cxx14::addressof(x) == &x);
  cxx14::destroy(&x, &x + 1);

  union { double d; char c[64]; } buf;
  void *ptr = buf.c;
  std::size_t space = sizeof(buf.c);
  EXPECT_TRUE(cxx14::align(8, 1, ptr, space) != 0);

  cxx14::default_delete<int> del;
  int *heap = new int(3);
  del(heap); // 可达性 + 不崩溃（语义 owner=smart_ptr）

#if defined(_CXX14_UNIQUE_PTR_H)
  // make_unique owner=smart_ptr（memory.hpp 转发/提升）；这里只验证可达。
  cxx14::unique_ptr<int> up(cxx14::make_unique<int>(4));
  EXPECT_TRUE(*up == 4);
#endif
}
