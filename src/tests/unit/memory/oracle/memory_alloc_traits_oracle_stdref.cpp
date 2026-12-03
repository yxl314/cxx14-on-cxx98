/* ===========================================================================
 * memory 模块 oracle 组 1 —— **std:: 参考侧（C++14 编译）**。
 *
 * 与 memory_alloc_traits_oracle_test.cpp 配对；与 .hpp 用例表逐项比对。
 * 参考侧只 include 标准库头与本 oracle 目录资产，禁止 include <cxx14/...>。
 * =========================================================================== */
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>

#include "memory_alloc_traits_cases.hpp"

namespace
{

/* std C++14 的花式指针 rebind 约定是 **alias template**
 * （[pointer.traits.types]：rebind<U> = typename Ptr::template rebind<U>），
 * 与 C++98 载体的 rebind<U>::other 不同；两侧各自定义等价指针类型，
 * 用例只比较“回退类型是否等于本侧花式指针”的布尔值。 */
struct StdFancyPtr
{
  typedef int element_type;
  typedef short difference_type;
  int *raw;
  template <typename U>
  using rebind = StdFancyPtr;
  static StdFancyPtr pointer_to(element_type &r)
  {
    StdFancyPtr p;
    p.raw = &r;
    return p;
  }
};

template <typename T>
struct StdFancyAlloc
{
  typedef T value_type;
  typedef StdFancyPtr pointer;
  StdFancyAlloc() {}
  StdFancyPtr allocate(std::size_t n)
  {
    StdFancyPtr p;
    p.raw = static_cast<int *>(::operator new(n * sizeof(T)));
    return p;
  }
  void deallocate(StdFancyPtr p, std::size_t) { ::operator delete(p.raw); }
  std::size_t max_size() const { return 17; }
};

#define MEM_CASE(name, expr) { #name, (int)(expr) },
static const MEM_ORACLE_CASE kCases[] = {
    MEM_CASE(fancy_pointer,
             (std::is_same<std::allocator_traits<StdFancyAlloc<int> >::pointer, StdFancyPtr>::value))
    MEM_CASE(fancy_const_pointer,
             (std::is_same<std::allocator_traits<StdFancyAlloc<int> >::const_pointer, StdFancyPtr>::value))
    MEM_CASE(fancy_void_pointer,
             (std::is_same<std::allocator_traits<StdFancyAlloc<int> >::void_pointer, StdFancyPtr>::value))
    MEM_CASE(fancy_const_void_pointer,
             (std::is_same<std::allocator_traits<StdFancyAlloc<int> >::const_void_pointer, StdFancyPtr>::value))
    MEM_CASE(fancy_difference_type,
             (std::is_same<std::allocator_traits<StdFancyAlloc<int> >::difference_type, short>::value))
    MEM_CASE(fancy_size_type,
             (std::is_same<std::allocator_traits<StdFancyAlloc<int> >::size_type, unsigned short>::value))
    MEM_CASE(alloc_value_type,
             (std::is_same<std::allocator_traits<std::allocator<int> >::value_type, int>::value))
    MEM_CASE(alloc_pointer,
             (std::is_same<std::allocator_traits<std::allocator<int> >::pointer, int *>::value))
    MEM_CASE(alloc_const_pointer,
             (std::is_same<std::allocator_traits<std::allocator<int> >::const_pointer, const int *>::value))
    MEM_CASE(alloc_void_pointer,
             (std::is_same<std::allocator_traits<std::allocator<int> >::void_pointer, void *>::value))
    MEM_CASE(alloc_const_void_pointer,
             (std::is_same<std::allocator_traits<std::allocator<int> >::const_void_pointer, const void *>::value))
    MEM_CASE(alloc_difference_type,
             (std::is_same<std::allocator_traits<std::allocator<int> >::difference_type, std::ptrdiff_t>::value))
    MEM_CASE(alloc_size_type,
             (std::is_same<std::allocator_traits<std::allocator<int> >::size_type, std::size_t>::value))
    MEM_CASE(alloc_pocca_value,
             (std::allocator_traits<std::allocator<int> >::propagate_on_container_copy_assignment::value))
    MEM_CASE(alloc_pocma_value,
             (std::allocator_traits<std::allocator<int> >::propagate_on_container_move_assignment::value))
    MEM_CASE(alloc_pocs_value,
             (std::allocator_traits<std::allocator<int> >::propagate_on_container_swap::value))
    MEM_CASE(alloc_is_always_equal,
             (std::allocator_traits<std::allocator<int> >::is_always_equal::value))
    MEM_CASE(alloc_member_pocma,
             (std::allocator<int>::propagate_on_container_move_assignment::value))
    MEM_CASE(alloc_member_is_always_equal, (std::allocator<int>::is_always_equal::value))
    MEM_CASE(alloc_void_value_type,
             (std::is_same<std::allocator_traits<std::allocator<void> >::value_type, void>::value))
    MEM_CASE(alloc_void_pointer_type,
             (std::is_same<std::allocator_traits<std::allocator<void> >::pointer, void *>::value))
    MEM_CASE(rebind_traits_value_type,
             (std::is_same<std::allocator_traits<std::allocator<int> >::rebind_traits<char>::value_type, char>::value))
    MEM_CASE(rebind_traits_pointer,
             (std::is_same<std::allocator_traits<std::allocator<int> >::rebind_traits<char>::pointer, char *>::value))
    MEM_CASE(rebind_traits_allocator_type,
             (std::is_same<std::allocator_traits<std::allocator<int> >::rebind_traits<char>::allocator_type, std::allocator<char> >::value))
    MEM_CASE(minimal_pointer,
             (std::is_same<std::allocator_traits<MemMinimalAlloc<int> >::pointer, int *>::value))
    MEM_CASE(minimal_const_pointer,
             (std::is_same<std::allocator_traits<MemMinimalAlloc<int> >::const_pointer, const int *>::value))
    MEM_CASE(minimal_void_pointer,
             (std::is_same<std::allocator_traits<MemMinimalAlloc<int> >::void_pointer, void *>::value))
    MEM_CASE(minimal_const_void_pointer,
             (std::is_same<std::allocator_traits<MemMinimalAlloc<int> >::const_void_pointer, const void *>::value))
    MEM_CASE(minimal_difference_type,
             (std::is_same<std::allocator_traits<MemMinimalAlloc<int> >::difference_type, std::ptrdiff_t>::value))
    MEM_CASE(minimal_size_type,
             (std::is_same<std::allocator_traits<MemMinimalAlloc<int> >::size_type, std::size_t>::value))
    MEM_CASE(minimal_pocca,
             (std::allocator_traits<MemMinimalAlloc<int> >::propagate_on_container_copy_assignment::value))
    MEM_CASE(minimal_pocma,
             (std::allocator_traits<MemMinimalAlloc<int> >::propagate_on_container_move_assignment::value))
    MEM_CASE(minimal_pocs,
             (std::allocator_traits<MemMinimalAlloc<int> >::propagate_on_container_swap::value))
    MEM_CASE(minimal_is_always_equal,
             (std::allocator_traits<MemMinimalAlloc<int> >::is_always_equal::value))
    MEM_CASE(minimal_max_size_fallback,
             (std::allocator_traits<MemMinimalAlloc<int> >::max_size(MemMinimalAlloc<int>())
              == (std::numeric_limits<std::size_t>::max)() / sizeof(int)))
    MEM_CASE(diffonly_size_type,
             (std::is_same<std::allocator_traits<MemDiffOnlyAlloc<int> >::size_type, unsigned short>::value))
    MEM_CASE(nonempty_is_always_equal,
             (std::allocator_traits<MemNonEmptyAlloc>::is_always_equal::value))
    MEM_CASE(nomax_max_size_fallback,
             (std::allocator_traits<MemNoMaxAlloc>::max_size(MemNoMaxAlloc())
              == (std::numeric_limits<std::size_t>::max)() / sizeof(int)))
    MEM_CASE(note_a_single_template,
             (std::is_same<std::allocator_traits<MemMinimalAlloc<int> >::rebind_alloc<char>,
                           MemMinimalAlloc<char> >::value))
    MEM_CASE(note_a_tagged_template,
             (std::is_same<std::allocator_traits<MemTaggedAlloc<int, long> >::rebind_alloc<char>,
                           MemTaggedAlloc<char, long> >::value))
    MEM_CASE(rebind_tracker_nested,
             (std::is_same<std::allocator_traits<MemTrackerAlloc<int> >::rebind_alloc<char>,
                           MemTrackerAlloc<char, MemMinimalAlloc<char> > >::value))
    MEM_CASE(rebind_nontype_nested,
             (std::is_same<std::allocator_traits<MemNonTypeRebindAlloc<int, 3> >::rebind_alloc<char>,
                           MemNonTypeRebindAlloc<char, 3> >::value))
    MEM_CASE(rebind_traits_max_size_member,
             (std::allocator_traits<MemTaggedAlloc<int, long> >::max_size(
                  MemTaggedAlloc<int, long>())
              == 9))
};
#undef MEM_CASE

const int kCaseCount = (int)(sizeof(kCases) / sizeof(kCases[0]));

} // namespace

extern "C" const MEM_ORACLE_CASE *mem_oracle_std_cases(void)
{
  return kCases;
}

extern "C" int mem_oracle_std_count(void)
{
  return kCaseCount;
}

extern "C" int mem_oracle_std_known_alloc_max_size_uses_ptrdiff(void)
{
  // K1：GCC 15 已按 LWG3190 把 allocator<T>::max_size 改为 PTRDIFF_MAX/sizeof
  return std::allocator<int>().max_size()
                 == static_cast<std::size_t>(
                        (std::numeric_limits<std::ptrdiff_t>::max)())
                        / sizeof(int)
             ? 1
             : 0;
}

extern "C" int mem_oracle_std_known_template_pointer_element_type(void)
{
  return std::is_same<
             std::pointer_traits<MemTmplPtr<int> >::element_type, int>::value
             ? 1
             : 0;
}

extern "C" int mem_oracle_std_known_overaligned_max_size_uses_ptrdiff(void)
{
  // K2：std C++14 无 over-aligned 分配扣减，max_size 仍是 PTRDIFF_MAX/sizeof
  return std::allocator<MemAligned64>().max_size()
                 == static_cast<std::size_t>(
                        (std::numeric_limits<std::ptrdiff_t>::max)())
                        / sizeof(MemAligned64)
             ? 1
             : 0;
}
