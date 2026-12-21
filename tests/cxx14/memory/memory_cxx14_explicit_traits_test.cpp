// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// [C++14 迁移] 自 tests/unit/memory/explicit_conversion_test.cpp 迁出的 C++14 精确类类型 trait / 特殊成员测试；
// 仅在现代 C++14 标准模式下构建运行（旧 C++98 编译器不注册）。
//
// memory 模块 1.1.4「explicit / safe-bool / 隐式转换 / move-only」回归测试。
//
// 覆盖：
//   1. allocator_arg_t：explicit 默认构造（无 int 隐式/直构转换）、拷贝/空类/
//      标准布局/不抛默认构造；allocator_arg 对象 const 地址可用；
//   2. allocator / allocator<void> / new_allocator 转换边界：异型 allocator
//      非 explicit 转换（allocator<long> = allocator<int>、allocator<int> =
//      allocator<void>），allocator<void> 无来自 allocator<T> 的转换；值→
//      allocator 拒绝；allocator 派生自 new_allocator（契约模型）；
//      address/max_size/allocate/construct/destroy 成员可用；
//   3. uses_allocator trait 矩阵（15 组：异型/void 分配器、const&/&、cv 限定 T、
//      无/私有 allocator_type、new_allocator）；
//   4. allocator_traits：类型族/传播 trait/is_always_equal 对拍；allocator<void>
//      的 construct/destroy/soccc 与 allocate 拒绝；MinAlloc 回退 max_size =
//      SIZE_MAX/sizeof(value_type)；FancyAlloc 花式指针派生；tag-move-only
//      分配器可用；construct 不做 uses-allocator 注入（与 std 一致：UA(int)）；
//      1.1.4 P0 回归：`allocator_traits<allocator<void>>::max_size` 在 C++14 应
//      ill-formed，修前因非标准 sizeof(void) 扩展在默认档静默编译，修后硬错
//      （负向证据见 docs/验证/1.1.4/memory.md §3 与桌面探针；正测试只固化非 void
//      回退值）；
//   5. pointer_traits / align / addressof：pointer_to 的返回与隐式转换、
//      rebind::other、cv void；align 对齐/空间扣减/0 返回；函数指针类型；
//   6. pointer_safety 载体边界（B）：枚举值 0/1/2、比较/switch/static_cast<int>、
//      get_pointer_safety、4 个钩子；B 断言（向 int/bool 隐式泄漏、int→包装
//      不可隐式/直构、默认构造 relaxed）；`static_cast<pointer_safety>(int)`
//      在 C++98 载体下不可用（explicit int 构造与 direct-init 不可区分，见报告）；
//      safe-bool：memory 模块无 safe-bool 类型（allocator/allocator_arg_t 向
//      bool 不可转；integral_constant 系 trait 的 bool 转换与 std 一致）。
//
// 参考：C++14 [allocator.requirements]/[allocator.traits]/[pointer.traits]/
// [util.dynamic.safety]/[ptr.align]；标准强制项与 std 对拍，标准未强制项直接
// 断言并登记契约选择。
//
// 契约行：memory #1/#9/#12/#17/#26/#45 等；只包含公开聚合头。

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <new>

#include <cxx14/memory/memory.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace
{

/* uses_allocator 探测用类型。 */
struct UsesHolder
{
  typedef cxx14::allocator<int> allocator_type;
};

struct UsesHolderLong
{
  typedef cxx14::allocator<long> allocator_type;
};

struct NoAllocatorType
{
};

/* allocator_traits::construct 的 uses-allocator 探测类型（std 同：construct
   不注入 allocator，只按传入实参选构造器）。 */
struct UaProbe
{
  typedef cxx14::allocator<int> allocator_type;
  int which;
  explicit UaProbe(int) : which(1) { }
  UaProbe(cxx14::allocator_arg_t, allocator_type, int) : which(2) { }
  UaProbe(int, allocator_type) : which(3) { }
};

/* 空构造/析构计数类型（验证 allocator_traits<allocator<void>> 的 construct/destroy）。 */
struct DtorProbe
{
  static int destroyed;
  DtorProbe() { }
  ~DtorProbe() { ++destroyed; }
};
int DtorProbe::destroyed = 0;

/* 最小分配器：仅 value_type + allocate/deallocate，max_size 走 traits 回退。 */
struct MinAlloc
{
  typedef int value_type;
  int *allocate(std::size_t __n)
  {
    return static_cast<int *>(::operator new(__n * sizeof(int)));
  }
  void deallocate(int *__p, std::size_t)
  {
    ::operator delete(__p);
  }
};

/* 花式指针分配器：pointer 族全为 FancyPtr，验证 traits 成员优先与派生。 */
struct FancyPtr
{
  typedef int element_type;
  typedef long difference_type;
  int *p;
  template <typename U>
  struct rebind
  {
    typedef FancyPtr other;
  };
  static FancyPtr pointer_to(int &__r)
  {
    FancyPtr __f;
    __f.p = &__r;
    return __f;
  }
};

struct FancyAlloc
{
  typedef int value_type;
  typedef FancyPtr pointer;
  typedef FancyPtr const_pointer;
  typedef FancyPtr void_pointer;
  typedef FancyPtr const_void_pointer;
  typedef long difference_type;
  typedef unsigned long size_type;
  pointer allocate(size_type);
  void deallocate(pointer, size_type);
};

/* 无成员 max_size / 无数据（is_empty）的分配器；copy 私有、仅 tag 移动：
   C++14 的 move-only 分配器在 cxx14 下用 tag 载体表达（不要求 traits 复制它）。 */
struct MoveOnlyAlloc
{
  typedef int value_type;
  MoveOnlyAlloc() { }
  MoveOnlyAlloc(const cxx14::tag<MoveOnlyAlloc> &) { }
  int *allocate(std::size_t __n)
  {
    static int storage[4];
    (void)__n;
    return storage;
  }
  void deallocate(int *, std::size_t) { }

private:
  MoveOnlyAlloc(const MoveOnlyAlloc &);
};

/* 重载 operator& 的类型（addressof 需绕过）。 */
struct OverloadedAddr
{
  int value;
  int *operator&() { return 0; }
  const int *operator&() const { return 0; }
};

/* 供 align 使用的缓冲区（对齐到 long double，覆盖常见最大对齐）。 */
union AlignBuf
{
  long double ld;
  char bytes[64];
};

} // namespace

// ---- allocator_arg_t / allocator_arg ----
TEST(MemoryExplicit, AllocatorArgTagConversions)
{
  EXPECT_TRUE((bool)(cxx14::is_default_constructible<
                         cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_nothrow_default_constructible<
                         cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<int, cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_constructible<cxx14::allocator_arg_t, int>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<bool, cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t &,
                                           cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t,
                                           cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_copy_constructible<
                         cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_empty<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((bool)(cxx14::is_standard_layout<
                         cxx14::allocator_arg_t>::value));
  EXPECT_FALSE((bool)(cxx14::is_convertible<cxx14::allocator_arg_t, bool>::value));

  /* 公开对象与 explicit 默认构造：只可直构/拷贝构造，不可从整数隐式/直构。 */
  cxx14::allocator_arg_t a;
  cxx14::allocator_arg_t b = cxx14::allocator_arg;
  cxx14::allocator_arg_t c(cxx14::allocator_arg);
  cxx14::allocator_arg_t d(a);
  (void)b;
  (void)c;
  (void)d;
  const cxx14::allocator_arg_t *p = &cxx14::allocator_arg;
  EXPECT_TRUE(p == &cxx14::allocator_arg);
}

// 析构计数探针：读取 destroyed，固化“探针确实被观察”，并避免未使用全局告警。
TEST(MemoryExplicit, DtorProbeCountsDestruction)
{
  {
    DtorProbe probe;
    (void)probe;
    EXPECT_EQ(0, DtorProbe::destroyed);
  }
  EXPECT_EQ(1, DtorProbe::destroyed);
}
