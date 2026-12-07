// D 类：C++23 allocator_traits::allocate_bytes/deallocate_bytes/
// allocate_object/construct_at/destroy_at 等新增成员不提供
// （C++14 的 allocator_traits 只有 allocate/deallocate/construct/destroy/
//  max_size/select_on_container_copy_construction。
// NEG-EXPECT: is not a member|has no member|no type named|no member named
#include <cxx14/memory/memory.hpp>

void case_allocate_bytes()
{
  cxx14::allocator<int> a;
  (void)cxx14::allocator_traits<cxx14::allocator<int> >::allocate_bytes(
      a, 4); // NEG-LINE
}
