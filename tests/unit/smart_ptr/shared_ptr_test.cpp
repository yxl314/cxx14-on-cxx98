// smart_ptr 单元测试：shared_ptr<单对象/数组/void> 的构造、计数、复制/移动、别名、重置。
//
// 契约行：S1、S2、S4、S7、S8、S9。
// 只使用公开接口：<cxx14/smart_ptr/smart_ptr.hpp> 与 "unit/smart_ptr/support_smart_ptr_types.hpp"。
// 无平台/编译器分支；断言对象 = use_count/get()/析构计数/删除器调用。
#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/move/move.hpp>

#include "unit/smart_ptr/support_smart_ptr_types.hpp"

#include <cstdlib>
#include <new>

namespace
{

// 控制块分配失败注入：替换全局 operator new，只在测试显式升起标志的瞬间抛
// std::bad_alloc（其余时间转发 malloc），用于验证 shared_ptr(Y*) 的强保证
// 「构造抛 bad_alloc 时 delete p」（公开头声明文档化承诺）。
bool& allocation_failure_armed()
{
  static bool armed = false;
  return armed;
}


using smart_ptr_test_support::array_element;
using smart_ptr_test_support::del_stats;
using smart_ptr_test_support::int_deleter;
using smart_ptr_test_support::base;
using smart_ptr_test_support::derived;
using smart_ptr_test_support::tracked;

} // namespace

void* operator new(std::size_t size) throw(std::bad_alloc)
{
  if (allocation_failure_armed())
    {
      allocation_failure_armed() = false;
      throw std::bad_alloc();
    }
  void* memory = std::malloc(size == 0 ? 1 : size);
  if (memory == 0)
    throw std::bad_alloc();
  return memory;
}

void operator delete(void* pointer) throw()
{
  std::free(pointer);
}

// CONTRACT: smart_ptr:S1
// shared_ptr()：空、use_count()==0、get()==0、operator bool 为假。
TEST(SharedPtr, default_construct)
{
  cxx14::shared_ptr<int> empty;
  EXPECT_EQ(0L, empty.use_count());
  EXPECT_EQ(static_cast<int*>(0), empty.get());
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_FALSE(empty ? true : false);

  cxx14::shared_ptr<tracked> empty_tracked;
  EXPECT_EQ(0L, empty_tracked.use_count());
}

// CONTRACT: smart_ptr:S2
// 裸指针构造：新建控制块、use_count()==1、get() 返回所接管指针。
TEST(SharedPtr, raw_pointer_construct)
{
  cxx14::shared_ptr<int> p(new int(5));
  EXPECT_EQ(1L, p.use_count());
  ASSERT_NE(static_cast<int*>(0), p.get());
  EXPECT_EQ(5, *p);
  EXPECT_TRUE(static_cast<bool>(p));

  // nullptr_t 形态与默认构造等价（标准 [util.smartptr.shared.const]/8）。
  cxx14::shared_ptr<int> from_nullptr((cxx14::nullptr_t)0);
  EXPECT_EQ(0L, from_nullptr.use_count());
  EXPECT_EQ(static_cast<int*>(0), from_nullptr.get());
}

// CONTRACT: smart_ptr:S2
// T 可为 void：由 shared_ptr<T> 转换构造，共享同一控制块与计数。
TEST(SharedPtr, void_element_type_from_conversion)
{
  cxx14::shared_ptr<int> source(new int(9));
  cxx14::shared_ptr<void> as_void(source);
  EXPECT_EQ(source.get(), as_void.get());
  EXPECT_EQ(2L, source.use_count());
  EXPECT_EQ(2L, as_void.use_count());
  EXPECT_TRUE(static_cast<bool>(as_void));

  cxx14::shared_ptr<const void> as_const_void(source);
  EXPECT_EQ(source.get(), as_const_void.get());
  EXPECT_EQ(3L, source.use_count());

  as_void.reset();
  as_const_void.reset();
  EXPECT_EQ(1L, source.use_count());
  EXPECT_EQ(9, *source);
}

// CONTRACT: smart_ptr:S2
// shared_ptr<T[]>：裸数组指针由 delete[] 释放（BUG-SMARTPTR-001 回归）。
TEST(SharedPtr, array_element_type_uses_delete_array)
{
  array_element::reset();
  {
    cxx14::shared_ptr<array_element[]> p(new array_element[3]);
    EXPECT_EQ(3, array_element::count().live);
    p.get()[0].value = 11;
    EXPECT_EQ(11, p.get()[0].value);
    EXPECT_EQ(1L, p.use_count());
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(3, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());

  // 共享后再释放：最后一个 owner 触发 delete[]。
  array_element::reset();
  {
    cxx14::shared_ptr<array_element[]> first(new array_element[2]);
    {
      cxx14::shared_ptr<array_element[]> second(first);
      EXPECT_EQ(2L, first.use_count());
      EXPECT_EQ(2, array_element::count().live);
    }
    EXPECT_EQ(1L, first.use_count());
    EXPECT_EQ(2, array_element::count().live);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(2, array_element::count().dtor);
}

// CONTRACT: smart_ptr:S2
// shared_ptr<int[]> 的 int 数组：use_count 与 get() 正常，释放走 delete[]。
TEST(SharedPtr, int_array_pointer_construct)
{
  cxx14::shared_ptr<int[]> p(new int[4]);
  ASSERT_NE(static_cast<int*>(0), p.get());
  EXPECT_EQ(1L, p.use_count());
  p.get()[0] = 3;
  p.get()[3] = 4;
  EXPECT_EQ(3, p.get()[0]);
  EXPECT_EQ(4, p.get()[3]);
}

// CONTRACT: smart_ptr:S4
// 复制构造/复制赋值：共享计数 +1；最后一个引用释放对象。
TEST(SharedPtr, copy_construct_and_assign)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> first(new tracked(1));
    EXPECT_EQ(1L, first.use_count());

    cxx14::shared_ptr<tracked> second(first);
    EXPECT_EQ(2L, first.use_count());
    EXPECT_EQ(2L, second.use_count());
    EXPECT_EQ(first.get(), second.get());

    cxx14::shared_ptr<tracked> third;
    third = second;
    EXPECT_EQ(3L, first.use_count());
    EXPECT_EQ(first.get(), third.get());
    EXPECT_EQ(1, tracked::count().live);

    second.reset();
    EXPECT_EQ(2L, first.use_count());
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

// CONTRACT: smart_ptr:S4
// 移动构造/移动赋值（tag 载体）：目标接手控制块，源置空（use_count 归 0）。
TEST(SharedPtr, move_construct_and_assign)
{
  cxx14::shared_ptr<tracked> source(new tracked(2));
  tracked* const raw = source.get();

  cxx14::shared_ptr<tracked> moved(cxx14::move(source));
  EXPECT_EQ(0L, source.use_count());
  EXPECT_EQ(static_cast<tracked*>(0), source.get());
  EXPECT_EQ(raw, moved.get());
  EXPECT_EQ(1L, moved.use_count());

  cxx14::shared_ptr<tracked> target(new tracked(3));
  target = cxx14::move(moved);
  EXPECT_EQ(0L, moved.use_count());
  EXPECT_EQ(raw, target.get());
  EXPECT_EQ(1L, target.use_count());
  EXPECT_EQ(1, tracked::count().live);   // target 旧值在接管前被删除
  target.reset();
  EXPECT_EQ(0, tracked::count().live);
}

// CONTRACT: smart_ptr:S4
// 转换构造/转换赋值：派生 -> 基地址调整；共享同一控制块。
TEST(SharedPtr, converting_construct_and_assign)
{
  cxx14::shared_ptr<derived> source(new derived(6));
  derived* const raw_derived = source.get();
  base* const raw_base = raw_derived;

  cxx14::shared_ptr<base> as_base(source);
  EXPECT_EQ(raw_base, as_base.get());
  EXPECT_EQ(raw_derived, source.get());
  EXPECT_EQ(2L, source.use_count());
  EXPECT_EQ(6, as_base->base_value);
  EXPECT_EQ(2, as_base->kind());

  cxx14::shared_ptr<base> assigned;
  assigned = source;
  EXPECT_EQ(raw_base, assigned.get());
  EXPECT_EQ(3L, source.use_count());

  // 转换移动：tag 载体。
  cxx14::shared_ptr<base> moved(cxx14::move(source));
  EXPECT_EQ(0L, source.use_count());
  EXPECT_EQ(raw_base, moved.get());
}

// CONTRACT: smart_ptr:S6
// shared_ptr(unique_ptr&&)：接管 unique_ptr 的所有权与控制块；源置空、use_count()==1。
TEST(SharedPtr, unique_ptr_interop)
{
  tracked::reset();
  {
    cxx14::unique_ptr<tracked> up(new tracked(8));
    tracked* const raw = up.get();
    cxx14::shared_ptr<tracked> sp(cxx14::move(up));
    EXPECT_EQ(static_cast<tracked*>(0), up.get());
    EXPECT_EQ(raw, sp.get());
    EXPECT_EQ(1L, sp.use_count());
    EXPECT_EQ(8, sp->value);
    EXPECT_EQ(1, tracked::count().live);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());

  // 空 unique_ptr：构造空 shared_ptr、不新建控制块。
  cxx14::unique_ptr<tracked> empty_up;
  cxx14::shared_ptr<tracked> from_empty(cxx14::move(empty_up));
  EXPECT_EQ(static_cast<tracked*>(0), from_empty.get());
  EXPECT_EQ(0L, from_empty.use_count());
}

// CONTRACT: smart_ptr:S6
// shared_ptr(unique_ptr<T[]>&)：数组形态由 delete[] 删除器释放（源置空）。
TEST(SharedPtr, unique_ptr_array_interop)
{
  array_element::reset();
  {
    cxx14::unique_ptr<array_element[]> up(new array_element[3]);
    EXPECT_EQ(3, array_element::count().live);
    cxx14::shared_ptr<array_element[]> sp(cxx14::move(up));
    EXPECT_EQ(static_cast<array_element*>(0), up.get());
    EXPECT_EQ(1L, sp.use_count());
    EXPECT_EQ(3, array_element::count().live);
    sp.get()[0].value = 5;
    EXPECT_EQ(5, sp.get()[0].value);
  }
  EXPECT_EQ(0, array_element::count().live);
  EXPECT_EQ(3, array_element::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::array_balanced());
}

// CONTRACT: smart_ptr:S6
// shared_ptr(unique_ptr&&) 的引用删除器形态：删除器以 reference_wrapper 保留，
// 释放时调用原删除器对象。
TEST(SharedPtr, unique_ptr_reference_deleter_interop)
{
  del_stats stats;
  {
    int_deleter deleter(&stats);
    cxx14::unique_ptr<int, int_deleter&> up(new int(9), deleter);
    cxx14::shared_ptr<int> sp(cxx14::move(up));
    EXPECT_EQ(static_cast<int*>(0), up.get());
    EXPECT_EQ(1L, sp.use_count());
    EXPECT_EQ(9, *sp);
    EXPECT_EQ(0, stats.calls);
  }
  EXPECT_EQ(1, stats.calls);
  EXPECT_EQ(1, stats.nonnull_calls);
}

// CONTRACT: smart_ptr:S7
// 别名构造：get() 为别名指针，共享 owner 计数；空别名合法。
TEST(SharedPtr, aliasing_construct)
{
  cxx14::shared_ptr<tracked> owner(new tracked(17));
  tracked* const raw_owner = owner.get();
  const int* const raw_value = &owner->value;

  cxx14::shared_ptr<int> alias(owner, &owner->value);
  EXPECT_EQ(raw_value, alias.get());
  EXPECT_EQ(raw_owner, owner.get());
  EXPECT_EQ(2L, owner.use_count());
  EXPECT_EQ(2L, alias.use_count());
  EXPECT_EQ(17, *alias);

  // 空别名：get()==0 但共享 owner（use_count 相同）。
  cxx14::shared_ptr<int> empty_alias(owner, static_cast<int*>(0));
  EXPECT_EQ(static_cast<int*>(0), empty_alias.get());
  EXPECT_EQ(3L, empty_alias.use_count());
  EXPECT_FALSE(static_cast<bool>(empty_alias));

  empty_alias.reset();
  alias.reset();
  EXPECT_EQ(1L, owner.use_count());
  EXPECT_EQ(17, owner->value);
}

// CONTRACT: smart_ptr:S7
// 别名构造的 owner 生命周期：别名引用存活期间原对象不被释放。
TEST(SharedPtr, aliasing_keeps_owner_alive)
{
  tracked::reset();
  cxx14::shared_ptr<int> alias;
  {
    cxx14::shared_ptr<tracked> owner(new tracked(23));
    alias = cxx14::shared_ptr<int>(owner, &owner->value);
    EXPECT_EQ(23, *alias);
    EXPECT_EQ(2L, owner.use_count());
  }
  EXPECT_EQ(1, tracked::count().live);   // owner 已析构，但对象仍被别名持有
  EXPECT_EQ(23, *alias);
  alias.reset();
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
}

// CONTRACT: smart_ptr:S8
// reset()/reset(Y*)：释放当前（必要时删除）、换新控制块；计数归零时删除。
TEST(SharedPtr, reset_series)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> p(new tracked(1));
    EXPECT_EQ(1L, p.use_count());

    cxx14::shared_ptr<tracked> keep(p);
    p.reset();
    EXPECT_EQ(0L, p.use_count());
    EXPECT_EQ(1L, keep.use_count());       // 对象仍被 keep 持有
    EXPECT_EQ(1, tracked::count().live);

    p.reset(new tracked(2));
    EXPECT_EQ(1L, p.use_count());
    EXPECT_NE(keep.get(), p.get());
    EXPECT_EQ(2, tracked::count().live);

    p.reset();
    EXPECT_EQ(1, tracked::count().live);   // 只删除 p 的新对象，keep 仍持有第一个
    EXPECT_EQ(1L, keep.use_count());
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

// CONTRACT: smart_ptr:S8
// 析构：计数递减；最后一个 owner 删除对象。
TEST(SharedPtr, destructor_releases_last_owner)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> a(new tracked(1));
    cxx14::shared_ptr<tracked> b(a);
    EXPECT_EQ(1, tracked::count().live);
    EXPECT_EQ(2L, a.use_count());
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

// CONTRACT: smart_ptr:S9
// get()/operator bool/operator*/operator->/use_count()：观察器一致。
TEST(SharedPtr, observers)
{
  cxx14::shared_ptr<tracked> p(new tracked(29));
  ASSERT_NE(static_cast<tracked*>(0), p.get());
  EXPECT_EQ(29, p.get()->value);
  EXPECT_EQ(29, p->value);
  EXPECT_EQ(29, (*p).value);
  EXPECT_TRUE(static_cast<bool>(p));
  EXPECT_FALSE(!p);
  EXPECT_EQ(1L, p.use_count());

  cxx14::shared_ptr<tracked> copy(p);
  EXPECT_EQ(2L, p.use_count());
  copy.reset();
  EXPECT_EQ(1L, p.use_count());
}

// CONTRACT: smart_ptr:S2
// 控制块分配失败（std::bad_alloc）：shared_ptr(Y*) 必须 delete 所接管的裸指针后
// 再抛出（公开头文档化承诺）；对象析构计数可见。
TEST(SharedPtr, raw_pointer_construct_bad_alloc_releases_pointer)
{
  tracked::reset();
  tracked* raw = new tracked(1);
  EXPECT_EQ(1, tracked::count().live);

  allocation_failure_armed() = true;
  bool threw = false;
  try
    {
      cxx14::shared_ptr<tracked> p(raw);
      (void)p;
    }
  catch (const std::bad_alloc&)
    {
      threw = true;
    }
  allocation_failure_armed() = false;

  EXPECT_TRUE(threw);
  EXPECT_EQ(0, tracked::count().live);   // 失败路径 delete p
  EXPECT_EQ(1, tracked::count().dtor);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());

  // 标志复位后正常构造仍可用。
  cxx14::shared_ptr<tracked> good(new tracked(2));
  EXPECT_EQ(1L, good.use_count());
  EXPECT_EQ(2, good->value);
}

// CONTRACT: smart_ptr:S4
// 复制赋值到非空目标：旧值计数递减并释放，目标接手源的共享控制块。
TEST(SharedPtr, copy_assign_overwrites_existing_owner)
{
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> target(new tracked(1));
    cxx14::shared_ptr<tracked> source(new tracked(2));
    EXPECT_EQ(2, tracked::count().live);

    target = source;
    EXPECT_EQ(source.get(), target.get());
    EXPECT_EQ(2L, source.use_count());
    EXPECT_EQ(2L, target.use_count());
    EXPECT_EQ(1, tracked::count().live);   // 旧值已释放
    EXPECT_EQ(2, target->value);
  }
  EXPECT_EQ(0, tracked::count().live);
  EXPECT_TRUE(smart_ptr_test_support::tracked_balanced());
}

// CONTRACT: smart_ptr:S4
// 空 shared_ptr 的复制/赋值：控制块为空时计数路径不触碰、语义保持为空。
TEST(SharedPtr, empty_copy_and_assign)
{
  cxx14::shared_ptr<int> empty;
  cxx14::shared_ptr<int> copy(empty);
  EXPECT_EQ(0L, copy.use_count());
  EXPECT_EQ(static_cast<int*>(0), copy.get());

  cxx14::shared_ptr<int> assigned;
  assigned = empty;
  EXPECT_EQ(0L, assigned.use_count());

  // 非空目标赋空：旧值释放、目标回到空。
  tracked::reset();
  {
    cxx14::shared_ptr<tracked> target(new tracked(3));
    cxx14::shared_ptr<tracked> empty_tracked;
    target = empty_tracked;
    EXPECT_EQ(0L, target.use_count());
    EXPECT_EQ(0, tracked::count().live);
    EXPECT_EQ(1, tracked::count().dtor);
  }

  // 空 -> 空赋值（源与目标控制块都为空）。
  empty = assigned;
  EXPECT_EQ(0L, empty.use_count());
}
