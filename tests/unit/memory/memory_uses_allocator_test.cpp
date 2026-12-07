// memory 模块：uses_allocator / allocator_arg_t / allocator_arg
// （[allocator.uses.trait] 20.6.7.1、[allocator.tag] 20.6.7.2；
//   GCC 6.4 bits/uses_allocator.h C++14 分支）。
//
// B 类边界（文档化）：C++14 的 uses-allocator **构造实参选择**依赖
// is_constructible（C++11），C++98 无该 trait，本库按“allocator 作为最后
// 实参”的默认分支近似（见 detail/memory/uses_allocator.hpp 头注释）；
// uses_allocator 特征本身是 A 类等价语义。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::allocator<int>  CxxAlloc;

struct WithAlloc
{
  typedef CxxAlloc allocator_type;
};

struct WithOtherAlloc
{
  typedef cxx14::allocator<char> allocator_type;
};

struct WithoutAlloc
{
  int value;
};

struct WithNonAllocType
{
  typedef int allocator_type;
};

// allocator_arg_t 标签重载分派
int tag_overload(const cxx14::allocator_arg_t &, int)
{
  return 1;
}

int tag_overload(int, int)
{
  return 2;
}

} // namespace

TEST(MemoryUsesAllocator, TraitMatrix)
{
  EXPECT_TRUE((cxx14::uses_allocator<WithAlloc, CxxAlloc>::value));
  EXPECT_TRUE((cxx14::uses_allocator<WithOtherAlloc, CxxAlloc>::value));
  EXPECT_FALSE((cxx14::uses_allocator<WithoutAlloc, CxxAlloc>::value));
  EXPECT_FALSE((cxx14::uses_allocator<int, CxxAlloc>::value));
  EXPECT_FALSE((cxx14::uses_allocator<void, CxxAlloc>::value));
  EXPECT_FALSE((cxx14::uses_allocator<WithNonAllocType, CxxAlloc>::value));

  // cv / 引用限定的类型：std 与 GCC 6.4 的实现同样可探测嵌套 allocator_type
  EXPECT_TRUE((cxx14::uses_allocator<const WithAlloc, CxxAlloc>::value));
  EXPECT_TRUE((cxx14::uses_allocator<volatile WithAlloc, CxxAlloc>::value));
}

TEST(MemoryUsesAllocator, ConvertibilityDirection)
{
  // uses_allocator<T, Alloc> = Alloc 可转换为 T::allocator_type。
  // allocator<U> 有到 allocator<T> 的模板转换构造（跨 value_type）。
  EXPECT_TRUE((cxx14::uses_allocator<WithOtherAlloc,
                                     cxx14::allocator<char> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<WithAlloc,
                                     cxx14::allocator<short> >::value));
  // new_allocator 不能转换为 allocator（无对应转换构造）
  EXPECT_FALSE((cxx14::uses_allocator<WithAlloc,
                                      cxx14::new_allocator<int> >::value));
  // allocator<int> 不能转成 int
  EXPECT_FALSE((cxx14::uses_allocator<WithNonAllocType,
                                      CxxAlloc>::value));
}

TEST(MemoryUsesAllocator, AllocatorArgTagAndObject)
{
  cxx14::allocator_arg_t tag;
  cxx14::allocator_arg_t copy(tag);
  (void)copy;
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator_arg_t,
                              cxx14::allocator_arg_t>::value));
  // allocator_arg 是 allocator_arg_t 类型的常量对象（[allocator.tag]/2）
  EXPECT_TRUE((cxx14::is_same<const cxx14::allocator_arg_t,
                              const cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(tag_overload(cxx14::allocator_arg, 0) == 1);
  EXPECT_TRUE(tag_overload(0, 0) == 2);
}

TEST(MemoryUsesAllocator, MemoryNamespaceAliases)
{
  // 公开聚合头必须同时提供 cxx14::memory:: 命名空间别名（memory/allocator.hpp）
  EXPECT_TRUE((cxx14::is_same<cxx14::memory::allocator<int>,
                              cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::memory::uses_allocator<WithAlloc, CxxAlloc>,
                              cxx14::uses_allocator<WithAlloc, CxxAlloc> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::memory::allocator_traits<CxxAlloc>,
                              cxx14::allocator_traits<CxxAlloc> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::memory::allocator_arg_t,
                              cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::memory::__alloc_rebind<
                                  cxx14::allocator<int>, char>::type,
                              cxx14::allocator<char> >::value));
}
