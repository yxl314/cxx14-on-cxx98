// memory 模块：pointer_traits（[pointer.traits] 20.6.3，GCC 6.4 bits/ptr_traits.h
// C++14 分支）与公开便利别名 __ptr_rebind。
//
// 覆盖的历史缺陷回归：BUG-MEMORY-002 的指针侧（回退类型必须经
// pointer_traits 派生：const_pointer/void_pointer/difference_type 等由
// allocator_traits 使用，见 memory_allocator_traits_test.cpp）。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

// 花式指针：提供 element_type/difference_type/rebind/pointer_to 全套
struct FancyPtr
{
  typedef int  element_type;
  typedef short difference_type;
  int *raw;

  template <typename U>
  struct rebind
  {
    typedef FancyPtr other; // 本测试只关心 rebind<U>::other 名字可达
  };

  static FancyPtr pointer_to(element_type &r)
  {
    FancyPtr p;
    p.raw = &r;
    return p;
  }
};

// 只提供 element_type 的指针类：difference_type 回退到 ptrdiff_t
struct ElemOnlyPtr
{
  typedef long element_type;
  long *raw;
};

// 类模板指针但无 element_type 成员：C++98 无法对任意 Template<T,Args...>
// 偏特化，故 element_type 探测不到 —— 这是头注释/差分文档登记的 B 类边界。
template <typename T>
struct TmplPtr
{
  T *raw;
};

// 重载 operator& 的类型：addressof 必须绕过它（pointer_traits<T*>::pointer_to
// 的语义是 addressof）。
struct Hijack
{
  int value;
  Hijack *operator&() { return 0; }
  const Hijack *operator&() const { return 0; }
};

} // namespace

TEST(MemoryPointerTraits, BuiltinPointerSpecialization)
{
  typedef cxx14::pointer_traits<int *> PT;
  EXPECT_TRUE((cxx14::is_same<PT::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<PT::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<PT::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<PT::rebind<const int>::other,
                              const int *>::value));
  EXPECT_TRUE((cxx14::is_same<PT::rebind<void>::other, void *>::value));

  int x = 5;
  int *p = PT::pointer_to(x);
  EXPECT_TRUE(p == &x);
  EXPECT_TRUE(*p == 5);

  const int cx = 6;
  const int *cp = cxx14::pointer_traits<const int *>::pointer_to(cx);
  EXPECT_TRUE(cp == &cx);
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const int *>::element_type,
                              const int>::value));
}

TEST(MemoryPointerTraits, CVQualifiedPointers)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<volatile int *>::element_type,
                              volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
                  cxx14::pointer_traits<const volatile int *>::element_type,
                  const volatile int>::value));
  volatile int v = 3;
  volatile int *vp = cxx14::pointer_traits<volatile int *>::pointer_to(v);
  EXPECT_TRUE(vp == &v);
}

TEST(MemoryPointerTraits, FancyPointerMembers)
{
  typedef cxx14::pointer_traits<FancyPtr> PT;
  EXPECT_TRUE((cxx14::is_same<PT::pointer, FancyPtr>::value));
  EXPECT_TRUE((cxx14::is_same<PT::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<PT::difference_type, short>::value));
  EXPECT_TRUE((cxx14::is_same<PT::rebind<char>::other, FancyPtr>::value));

  int x = 9;
  FancyPtr p = PT::pointer_to(x);
  EXPECT_TRUE(p.raw == &x);
  EXPECT_TRUE(*p.raw == 9);
}

TEST(MemoryPointerTraits, DifferenceTypeFallbackIsPtrdiff)
{
  typedef cxx14::pointer_traits<ElemOnlyPtr> PT;
  EXPECT_TRUE((cxx14::is_same<PT::element_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<PT::difference_type, std::ptrdiff_t>::value));
}

TEST(MemoryPointerTraits, TemplatePointerElementTypeBoundary)
{
  // B 类边界（文档化）：无 element_type 成员的类模板指针，C++98 不自动取
  // 首模板实参 → element_type 不是 T（std 侧是 T，已登记已知差异）。
  typedef cxx14::pointer_traits<TmplPtr<int> > PT;
  EXPECT_FALSE((cxx14::is_same<PT::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<PT::difference_type, std::ptrdiff_t>::value));
}

TEST(MemoryPointerTraits, PointerToBypassesOverloadedAddressOperator)
{
  Hijack arr[2];
  Hijack *real_first = arr; // 数组退化，不经过重载 operator&
  Hijack *p = cxx14::pointer_traits<Hijack *>::pointer_to(arr[0]);
  EXPECT_TRUE(p == real_first);
  EXPECT_TRUE(p != 0);      // 若走了 operator& 会得到空指针
  const Hijack carr[1] = {};
  const Hijack *cp = cxx14::pointer_traits<const Hijack *>::pointer_to(carr[0]);
  EXPECT_TRUE(cp == carr);
}

TEST(MemoryPointerTraits, PtrRebindAlias)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::__ptr_rebind<int *, char>::type,
                              char *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::__ptr_rebind<FancyPtr, unsigned>::type,
                              FancyPtr>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::__ptr_rebind<const int *, void>::type,
                              void *>::value));
}
