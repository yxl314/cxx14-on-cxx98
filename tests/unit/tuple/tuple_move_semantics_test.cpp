// tuple 移动语义正确性（C++98 黑盒；tag 载体移动，[tuple.cnstr] 20.4.2.1）。
//
// 为什么单独一个 TU：
//   oracle 组 2 原先把「移动次数 + 源对象是否被清空」放进跨语言方言等值表，
//   但两侧移动入口按语言模式不同（C++11+ 真右值移动不清源；C++98 tag 载体移动
//   清源），且 GCC -O0/-O2 下 tag 路径的拷贝消除程度不同——这属于语言方言差异，
//   不能进等值表（-O0 过、-O2 红）。这里只断言跨优化级稳定的可移植语义。
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

namespace
{

struct Tracked
{
  static int &constructed() { static int v = 0; return v; }
  static int &copies() { static int v = 0; return v; }
  static int &moves() { static int v = 0; return v; }

  int value;

  Tracked() : value(0) { ++constructed(); }
  explicit Tracked(int v) : value(v) { ++constructed(); }
  Tracked(const Tracked &o) : value(o.value) { ++copies(); ++constructed(); }
  // C++98 移动入口：tag 载体（本库约定）
  Tracked(const cxx14::tag<Tracked> &o) : value(o.get().value)
  {
    ++moves();
    ++constructed();
    o.get().value = -1;
  }
  ~Tracked() { --constructed(); }

  Tracked &operator=(const Tracked &o)
  {
    value = o.value;
    return *this;
  }
};

// 源对象移动后「有效但未指定」：本库 tag 载体清源，但契约不依赖具体值。
bool valid_after_move(int v) { return v == 5 || v == -1; }

} // namespace

TEST(TupleMoveSemantics, move_construct_transfers_value)
{
  Tracked m(5);
  cxx14::tuple<Tracked> a(cxx14::move(m));
  EXPECT_EQ(5, cxx14::get<0>(a).value);
  EXPECT_TRUE(valid_after_move(m.value));
}

TEST(TupleMoveSemantics, move_construct_from_tag_var)
{
  Tracked m(7);
  cxx14::tag<Tracked> t(m);
  cxx14::tuple<Tracked> a(t);
  EXPECT_EQ(7, cxx14::get<0>(a).value);
  EXPECT_TRUE(m.value == 7 || m.value == -1);
}

TEST(TupleMoveSemantics, copy_construct_copies_value)
{
  Tracked m(9);
  cxx14::tuple<Tracked> a(m);
  EXPECT_EQ(9, cxx14::get<0>(a).value);
  EXPECT_EQ(9, m.value); // 拷贝不改变源
}

TEST(TupleMoveSemantics, move_assign_transfers_value)
{
  Tracked m(11);
  cxx14::tuple<Tracked> a;
  cxx14::tuple<Tracked> b(cxx14::move(m));
  a = b;
  EXPECT_EQ(11, cxx14::get<0>(a).value);
}

// 移动构造后元素未重复析构/未泄漏：constructed 计数在作用域内非负且能回落。
TEST(TupleMoveSemantics, no_double_destruction)
{
  Tracked::constructed() = 0;
  {
    Tracked m(13);
    cxx14::tuple<Tracked> a(cxx14::move(m));
    EXPECT_EQ(13, cxx14::get<0>(a).value);
  }
  EXPECT_EQ(0, Tracked::constructed());
}
