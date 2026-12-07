// memory 模块 oracle 组 1（allocator_traits 契约）—— 被测侧（C++98 / cxx14）。
//
// 同一张用例表分别用 std（C++14，oracle/memory_alloc_traits_stdref.cpp）与
// cxx14（本 TU，C++98）求值，运行期逐项比对；这样 C++98 交付口径下的缺陷
// 不会被 C++14 语义掩盖。已知差异（K1/K2）单独双向核对。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>

#include "memory_alloc_traits_cases.hpp"

/* C++98 载体：花式指针的 rebind 约定为 rebind<U>::other（见
 * detail/memory/pointer_traits.hpp 头注释），与 std C++14 的 alias-template
 * 形式不同；两侧各自定义等价指针类型，用例只比较布尔回退结果。 */
struct Cxx14FancyPtr
{
  typedef int element_type;
  typedef short difference_type;
  int *raw;
  template <typename U>
  struct rebind
  {
    typedef Cxx14FancyPtr other;
  };
  static Cxx14FancyPtr pointer_to(element_type &r)
  {
    Cxx14FancyPtr p;
    p.raw = &r;
    return p;
  }
};

template <typename T>
struct Cxx14FancyAlloc
{
  typedef T value_type;
  typedef Cxx14FancyPtr pointer;
  Cxx14FancyAlloc() {}
  Cxx14FancyPtr allocate(std::size_t n)
  {
    Cxx14FancyPtr p;
    p.raw = static_cast<int *>(::operator new(n * sizeof(T)));
    return p;
  }
  void deallocate(Cxx14FancyPtr p, std::size_t) { ::operator delete(p.raw); }
  std::size_t max_size() const { return 17; }
};

#if defined(_MSC_VER)
# define MEM_ORACLE_LOCAL_ALIGNOF(t) __alignof(t)
#else
# define MEM_ORACLE_LOCAL_ALIGNOF(t) __alignof__(t)
#endif

namespace
{

#define MEM_CASE(name, expr) { #name, (int)(expr) },
static const MEM_ORACLE_CASE kLocalCases[] = {
    MEM_CASE(fancy_pointer,
             (cxx14::is_same<cxx14::allocator_traits<Cxx14FancyAlloc<int> >::pointer, Cxx14FancyPtr>::value))
    MEM_CASE(fancy_const_pointer,
             (cxx14::is_same<cxx14::allocator_traits<Cxx14FancyAlloc<int> >::const_pointer, Cxx14FancyPtr>::value))
    MEM_CASE(fancy_void_pointer,
             (cxx14::is_same<cxx14::allocator_traits<Cxx14FancyAlloc<int> >::void_pointer, Cxx14FancyPtr>::value))
    MEM_CASE(fancy_const_void_pointer,
             (cxx14::is_same<cxx14::allocator_traits<Cxx14FancyAlloc<int> >::const_void_pointer, Cxx14FancyPtr>::value))
    MEM_CASE(fancy_difference_type,
             (cxx14::is_same<cxx14::allocator_traits<Cxx14FancyAlloc<int> >::difference_type, short>::value))
    MEM_CASE(fancy_size_type,
             (cxx14::is_same<cxx14::allocator_traits<Cxx14FancyAlloc<int> >::size_type, unsigned short>::value))
    MEM_CASE(alloc_value_type,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::value_type, int>::value))
    MEM_CASE(alloc_pointer,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::pointer, int *>::value))
    MEM_CASE(alloc_const_pointer,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::const_pointer, const int *>::value))
    MEM_CASE(alloc_void_pointer,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::void_pointer, void *>::value))
    MEM_CASE(alloc_const_void_pointer,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::const_void_pointer, const void *>::value))
    MEM_CASE(alloc_difference_type,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::difference_type, std::ptrdiff_t>::value))
    MEM_CASE(alloc_size_type,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::size_type, std::size_t>::value))
    MEM_CASE(alloc_pocca_value,
             (cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_copy_assignment::value))
    MEM_CASE(alloc_pocma_value,
             (cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_move_assignment::value))
    MEM_CASE(alloc_pocs_value,
             (cxx14::allocator_traits<cxx14::allocator<int> >::propagate_on_container_swap::value))
    MEM_CASE(alloc_is_always_equal,
             (cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal::value))
    MEM_CASE(alloc_member_pocma,
             (cxx14::allocator<int>::propagate_on_container_move_assignment::value))
    MEM_CASE(alloc_member_is_always_equal, (cxx14::allocator<int>::is_always_equal::value))
    MEM_CASE(alloc_void_value_type,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<void> >::value_type, void>::value))
    MEM_CASE(alloc_void_pointer_type,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<void> >::pointer, void *>::value))
    MEM_CASE(rebind_traits_value_type,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::rebind_traits<char>::value_type, char>::value))
    MEM_CASE(rebind_traits_pointer,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::rebind_traits<char>::pointer, char *>::value))
    MEM_CASE(rebind_traits_allocator_type,
             (cxx14::is_same<cxx14::allocator_traits<cxx14::allocator<int> >::rebind_traits<char>::allocator_type, cxx14::allocator<char> >::value))
    MEM_CASE(minimal_pointer,
             (cxx14::is_same<cxx14::allocator_traits<MemMinimalAlloc<int> >::pointer, int *>::value))
    MEM_CASE(minimal_const_pointer,
             (cxx14::is_same<cxx14::allocator_traits<MemMinimalAlloc<int> >::const_pointer, const int *>::value))
    MEM_CASE(minimal_void_pointer,
             (cxx14::is_same<cxx14::allocator_traits<MemMinimalAlloc<int> >::void_pointer, void *>::value))
    MEM_CASE(minimal_const_void_pointer,
             (cxx14::is_same<cxx14::allocator_traits<MemMinimalAlloc<int> >::const_void_pointer, const void *>::value))
    MEM_CASE(minimal_difference_type,
             (cxx14::is_same<cxx14::allocator_traits<MemMinimalAlloc<int> >::difference_type, std::ptrdiff_t>::value))
    MEM_CASE(minimal_size_type,
             (cxx14::is_same<cxx14::allocator_traits<MemMinimalAlloc<int> >::size_type, std::size_t>::value))
    MEM_CASE(minimal_pocca,
             (cxx14::allocator_traits<MemMinimalAlloc<int> >::propagate_on_container_copy_assignment::value))
    MEM_CASE(minimal_pocma,
             (cxx14::allocator_traits<MemMinimalAlloc<int> >::propagate_on_container_move_assignment::value))
    MEM_CASE(minimal_pocs,
             (cxx14::allocator_traits<MemMinimalAlloc<int> >::propagate_on_container_swap::value))
    MEM_CASE(minimal_is_always_equal,
             (cxx14::allocator_traits<MemMinimalAlloc<int> >::is_always_equal::value))
    MEM_CASE(minimal_max_size_fallback,
             (cxx14::allocator_traits<MemMinimalAlloc<int> >::max_size(MemMinimalAlloc<int>())
              == (std::numeric_limits<std::size_t>::max)() / sizeof(int)))
    MEM_CASE(diffonly_size_type,
             (cxx14::is_same<cxx14::allocator_traits<MemDiffOnlyAlloc<int> >::size_type, unsigned short>::value))
    MEM_CASE(nonempty_is_always_equal,
             (cxx14::allocator_traits<MemNonEmptyAlloc>::is_always_equal::value))
    MEM_CASE(nomax_max_size_fallback,
             (cxx14::allocator_traits<MemNoMaxAlloc>::max_size(MemNoMaxAlloc())
              == (std::numeric_limits<std::size_t>::max)() / sizeof(int)))
    MEM_CASE(note_a_single_template,
             (cxx14::is_same<cxx14::allocator_traits<MemMinimalAlloc<int> >::rebind_traits<char>::allocator_type,
                             MemMinimalAlloc<char> >::value))
    MEM_CASE(note_a_tagged_template,
             (cxx14::is_same<cxx14::allocator_traits<MemTaggedAlloc<int, long> >::rebind_traits<char>::allocator_type,
                             MemTaggedAlloc<char, long> >::value))
    MEM_CASE(rebind_tracker_nested,
             (cxx14::is_same<cxx14::allocator_traits<MemTrackerAlloc<int> >::rebind_traits<char>::allocator_type,
                             MemTrackerAlloc<char, MemMinimalAlloc<char> > >::value))
    MEM_CASE(rebind_nontype_nested,
             (cxx14::is_same<cxx14::allocator_traits<MemNonTypeRebindAlloc<int, 3> >::rebind_traits<char>::allocator_type,
                             MemNonTypeRebindAlloc<char, 3> >::value))
    MEM_CASE(rebind_traits_max_size_member,
             (cxx14::allocator_traits<MemTaggedAlloc<int, long> >::max_size(
                  MemTaggedAlloc<int, long>())
              == 9))
};
#undef MEM_CASE

const int kLocalCount = (int)(sizeof(kLocalCases) / sizeof(kLocalCases[0]));

} // namespace

TEST(MemoryAllocTraitsOracle, MatchesStdOracle)
{
  const MEM_ORACLE_CASE *std_cases = mem_oracle_std_cases();
  const int std_count = mem_oracle_std_count();
  ASSERT_TRUE(std_cases != 0);
  ASSERT_EQ(std_count, kLocalCount) << "两侧用例数不一致";
  for (int i = 0; i < std_count; ++i)
  {
    EXPECT_STREQ(kLocalCases[i].name, std_cases[i].name) << "case #" << i;
    EXPECT_EQ(kLocalCases[i].value, std_cases[i].value)
        << "case " << kLocalCases[i].name;
  }
}

/* 已知差异 K1（双向核对）：std 侧 = PTRDIFF_MAX/sizeof（GCC15 已应用
 * LWG3190）；cxx14 侧 = GCC 6.4 参考实现的 SIZE_MAX/sizeof。差异消失或扩散
 * 都会让本用例失败。 */
TEST(MemoryAllocTraitsOracle, KnownDiffAllocMaxSizeDivisor)
{
  const std::size_t cxx14_value = cxx14::allocator<int>().max_size();
  EXPECT_TRUE(cxx14_value
              == static_cast<std::size_t>(-1) / sizeof(int));
  /* 差异存在性取决于宿主 stdlib 是否已应用 LWG3190：libstdc++ GCC15 应用
   * （std=PTRDIFF_MAX/sizeof → 与本库 GCC 6.4 参考实现不同）；libc++/老
   * libstdc++ 未应用（std 也是 SIZE_MAX/sizeof → 本平台无跨方言差异）。
   * 两种宿主都合法，测试按宿主事实双向断言。 */
  if (mem_oracle_std_known_alloc_max_size_uses_ptrdiff())
  {
    EXPECT_TRUE(cxx14_value
                != static_cast<std::size_t>(
                       (std::numeric_limits<std::ptrdiff_t>::max)())
                       / sizeof(int));
  }
  else
  {
    EXPECT_EQ(0, mem_oracle_std_known_alloc_max_size_uses_ptrdiff());
  }
}

/* 已知差异 K3：无 element_type 成员的类模板指针，std 侧 element_type 取到
 * 首模板实参 int；C++98 侧探测不到（B 类边界，差异双向锁定）。 */
TEST(MemoryAllocTraitsOracle, KnownDiffTemplatePointerElementType)
{
  EXPECT_EQ(1, mem_oracle_std_known_template_pointer_element_type());
  EXPECT_FALSE((cxx14::is_same<
                cxx14::pointer_traits<MemTmplPtr<int> >::element_type,
                int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<MemTmplPtr<int> >::difference_type,
               std::ptrdiff_t>::value));
}

/* 已知差异 K2：over-aligned max_size 扣减（BUG-MEMORY-001 修复口径，
 * cxx14 扩展；std C++14 无扣减）。 */
TEST(MemoryAllocTraitsOracle, KnownDiffOverAlignedMaxSize)
{
  const std::size_t align = MEM_ORACLE_LOCAL_ALIGNOF(MemAligned64);
  const std::size_t expected =
      (static_cast<std::size_t>(-1) - align - sizeof(void *))
      / sizeof(MemAligned64);
  EXPECT_TRUE(cxx14::allocator<MemAligned64>().max_size() == expected);
  /* 差异存在性依赖宿主 stdlib 是否应用 LWG3190（同 K1）：libc++/老 libstdc++
   * 未应用时 std 侧也无 PTRDIFF 扣减口径 → 本平台无跨方言差异。 */
  if (mem_oracle_std_known_overaligned_max_size_uses_ptrdiff())
  {
    EXPECT_TRUE(cxx14::allocator<MemAligned64>().max_size()
                != static_cast<std::size_t>(
                       (std::numeric_limits<std::ptrdiff_t>::max)())
                       / sizeof(MemAligned64));
  }
  else
  {
    EXPECT_EQ(0, mem_oracle_std_known_overaligned_max_size_uses_ptrdiff());
  }
}
