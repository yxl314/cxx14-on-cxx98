// ===========================================================================
// src/tests/unit/smart_ptr/shared_ptr_bug_makeshared_implicit_conv_test.cpp
//
// 【缺陷回归】make_shared<T>(x)（x 可隐式转换为 T）曾走
// "先物化临时 T 再拷贝构造" 的路径，而 std::make_shared 是严格就地构造
// （0 次拷贝）。
//
// 根因（R2-SP-001，2026-12-07 Round-2 狩猎实证）：
//   detail/container/allocator.hpp 的 GCC 6.4 C++98 分支只提供
//   `construct(pointer, const _Tp&)`；allocator_traits 的 1 元钩子探测因此
//   判 true，_Sp_counted_ptr_inplace 走 `a.construct(p, arg)`。当 arg 类型
//   不是 T（例如 int）时，形参绑定先经 int→T 生成栈上临时对象，再把临时
//   拷贝进控制块；临时对象随即析构。
//   * 对持有裸资源且隐式浅拷贝的类型：临时析构释放资源 → 控制块内副本
//     悬空 → heap-use-after-free / double-free（ASan 可检出）；
//   * 对拷贝构造抛异常的类型：std 成功，本库抛异常（运行结果不同）。
//
// 修复：allocator 增加 1 元模板 construct（就地构造，C++14 std::allocator
// 语义）；2 元及以上走 variadic::construct 就地路径，不受影响。
//
// 本用例锁定（不依赖 sanitizer，普通构建可判定）：
//   1) 隐式转换实参路径 copy 次数 = 0；
//   2) 拷贝构造会抛异常的类型，make_shared 不抛；
//   3) 传 T / const T& 时仍是 1 次拷贝（与 std 一致）；
//   4) 2 元就地构造 0 次拷贝。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror -pthread
//           -I src/include src/tests/unit/smart_ptr/shared_ptr_bug_makeshared_implicit_conv_test.cpp -o /tmp/t
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace {

struct Counted {
  static int ctor_count;
  static int copy_count;
  static int dtor_count;

  int value;

  explicit Counted(int v) : value(v) { ++ctor_count; }
  Counted(const Counted& other) : value(other.value) { ++copy_count; }
  ~Counted() { ++dtor_count; }

  static void reset() { ctor_count = copy_count = dtor_count = 0; }
};

int Counted::ctor_count = 0;
int Counted::copy_count = 0;
int Counted::dtor_count = 0;

// 拷贝构造会抛异常的类型：std::make_shared<T>(int) 就地构造不会触发拷贝，
// 因此不抛；若实现走了"临时 + 拷贝"则会抛。
struct ThrowingCopy {
  explicit ThrowingCopy(int) { }
  ThrowingCopy(const ThrowingCopy&) { throw 42; }
};

struct TwoArg {
  static int ctor_count;
  static int copy_count;
  int value;

  TwoArg(int a, int b) : value(a + b) { ++ctor_count; }
  TwoArg(const TwoArg& other) : value(other.value) { ++copy_count; }
  static void reset() { ctor_count = copy_count = 0; }
};

int TwoArg::ctor_count = 0;
int TwoArg::copy_count = 0;

}  // namespace

// 隐式转换实参（int -> Counted）必须就地构造：0 次拷贝（与 std C++14 一致）。
TEST(SharedPtrBugMakeSharedImplicitConv, ImplicitConversionConstructsInPlace)
{
  Counted::reset();
  {
    cxx14::shared_ptr<Counted> p = cxx14::make_shared<Counted>(8);
    EXPECT_EQ(8, p->value);
    EXPECT_EQ(1, Counted::ctor_count);
    EXPECT_EQ(0, Counted::copy_count);
  }
  EXPECT_EQ(1, Counted::dtor_count);
}

// 拷贝构造会抛异常时，隐式转换路径不应触发拷贝（std 行为：不抛）。
TEST(SharedPtrBugMakeSharedImplicitConv, ImplicitConversionDoesNotCopy)
{
  EXPECT_NO_THROW({
    cxx14::shared_ptr<ThrowingCopy> p = cxx14::make_shared<ThrowingCopy>(3);
    EXPECT_TRUE(p.get() != 0);
  });
}

// 同一类型 T 的左值实参：std 也是 1 次拷贝，本库应保持一致。
TEST(SharedPtrBugMakeSharedImplicitConv, SameTypeLvalueCopiesOnce)
{
  Counted::reset();
  Counted src(5);
  ASSERT_EQ(1, Counted::ctor_count);
  {
    cxx14::shared_ptr<Counted> p = cxx14::make_shared<Counted>(src);
    EXPECT_EQ(5, p->value);
    EXPECT_EQ(1, Counted::copy_count);
  }
  EXPECT_EQ(1, Counted::copy_count);
}

// 2 元实参走 variadic::construct 就地路径：0 次拷贝。
TEST(SharedPtrBugMakeSharedImplicitConv, TwoArgConstructsInPlace)
{
  TwoArg::reset();
  cxx14::shared_ptr<TwoArg> p = cxx14::make_shared<TwoArg>(4, 5);
  EXPECT_EQ(9, p->value);
  EXPECT_EQ(1, TwoArg::ctor_count);
  EXPECT_EQ(0, TwoArg::copy_count);
}
