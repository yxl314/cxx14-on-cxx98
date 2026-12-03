// ===========================================================================
// src/tests/unit/variadic/variadic_tag_test.cpp
//
// 契约簇：construct 与移动载体 tag<X> 的交互（B 类边界，见 variadic.hpp §4）：
//   * 类型表元素写 cxx14::tag<X> 时，construct 以 const tag<X>& 接收并原样
//     透传（不解读、不拷贝被标记对象）；
//   * 调用点用 cxx14::move(x) 显式产生 tag（explicit 构造，不会隐式标记）；
//   * 目标类型构造函数 `T(const cxx14::tag<X>&)` 自行 get() 消费；
//   * 地址一致性：目标 ctor 内 &t.get() == &原对象（零拷贝透传）。
// 本 TU 需要真实 tag 定义，包含伞头 <cxx14/cxx14.hpp>（允许入口）。
// ===========================================================================

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "variadic_test_util.hpp"
#include "variadic_tag_util.hpp"

namespace
{

// 目标：从 const tag<tag_source>& 取回原对象并记录地址（零拷贝消费）。
struct address_consumer
{
  vtest::tag_source *addr;
  int value;
  explicit address_consumer(const ::cxx14::tag<vtest::tag_source> &t)
      : addr(&t.get()), value(t.get().v)
  {
  }
};

// 目标：消费 tag 后把原对象置空（模拟移动语义职责在目标类型侧）。
struct steal_consumer
{
  int v;
  explicit steal_consumer(const ::cxx14::tag<vtest::tag_source> &t)
      : v(t.get().v)
  {
    t.get().v = -1;
  }
};

} // namespace

TEST(VariadicTag, ForwardedWithoutCopy)
{
  vtest::tag_source __src(42);
  typedef ::cxx14::typelist< ::cxx14::tag<vtest::tag_source> > tl;
  address_consumer *__p = ::cxx14::variadic::construct<address_consumer,
                                                       tl>::apply(
      ::cxx14::move(__src));
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(&__src, __p->addr); // tag 透传：目标看到的正是原对象
  EXPECT_EQ(42, __p->value);
  EXPECT_EQ(42, __src.v); // tag 本身不搬空；搬空由目标 ctor 决定
  delete __p;
}

TEST(VariadicTag, TargetConsumesTag)
{
  vtest::tag_source __src(7);
  typedef ::cxx14::typelist< ::cxx14::tag<vtest::tag_source> > tl;
  steal_consumer *__p =
      ::cxx14::variadic::construct<steal_consumer, tl>::apply(
          ::cxx14::move(__src));
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(7, __p->v);
  EXPECT_EQ(-1, __src.v); // 目标类型负责置空（移动职责在 T 侧）
  delete __p;
}

TEST(VariadicTag, ExplicitMoveRequired)
{
  // move() 对非平凡类型返回 tag<X>（C++98 以 tag 承载）；tag 构造 explicit，
  // 必须显式写 move(x) 才能得到 tag 实参。
  vtest::tag_source __src(3);
  ::cxx14::tag<vtest::tag_source> __t = ::cxx14::move(__src);
  EXPECT_EQ(&__src, &__t.get());

  typedef ::cxx14::typelist< ::cxx14::tag<vtest::tag_source> > tl;
  address_consumer *__p = ::cxx14::variadic::construct<address_consumer,
                                                       tl>::apply(__t);
  ASSERT_TRUE(__p != 0);
  EXPECT_EQ(&__src, __p->addr);
  delete __p;
}
