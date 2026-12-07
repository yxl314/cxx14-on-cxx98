/* A-R4-CONCURRENCY-001：thread 丢弃返回值，不需要可调用体的结果类型。
 *
 * 标准依据：[thread.thread.class] 30.3.1 —— thread 构造等价于
 *   INVOKE(decay-copy(f), decay-copy(args)...)
 * 结果被丢弃，因此“非 void 返回且未提供 result_type 的普通类函数对象”
 * 必须与 std::thread 一样可用。修复前 _Bound_call::_M_invoke() 直接走
 * cxx14::invoke：invoke 的返回类型由 _Weak_result_type_or_void 决定，
 * 无 result_type 的非 void 函数对象按 void 处理 → invoke 函数体里
 * `return __f(...)` 在 void 返回函数中编译期硬错。
 * 修复后 thread 路径改走 _Invoke_discard：普通可调用体（函数对象/函数指针）
 * 直接调用并丢弃结果；成员函数/成员数据指针仍走 cxx14::invoke 的 INVOKE
 * 分派。本 TU 同时回归 thread 的 PMF/PMD INVOKE 形态（A-005/A-012 面）。
 * 注：cxx14::ref 包装“无 result_type 的非 void 函数对象”仍受 invoke/
 * reference_wrapper 弱结果类型边界约束（functional 契约 #13 B），不在本项
 * 修复范围。 */
#include <cxx14/concurrency/concurrency.hpp>

#include <gtest/gtest.h>

namespace
{

/* 非 void 返回、**故意不提供 result_type** 的普通 C++98 函数对象（0..7 元）。
 * 每次调用把副作用写进 sink 并返回 int；thread 只丢弃返回值。 */
struct IntResult0
{
  int *sink;
  explicit IntResult0(int *p) : sink(p) { }
  int operator()() const { return ++*sink; }
};

struct IntResult1
{
  int *sink;
  explicit IntResult1(int *p) : sink(p) { }
  int operator()(int a) const { return *sink += a; }
};

struct IntResult2
{
  int *sink;
  explicit IntResult2(int *p) : sink(p) { }
  int operator()(int a, int b) const { return *sink += a + b; }
};

struct IntResult3
{
  int *sink;
  explicit IntResult3(int *p) : sink(p) { }
  int operator()(int a, int b, int c) const { return *sink += a + b + c; }
};

struct IntResult4
{
  int *sink;
  explicit IntResult4(int *p) : sink(p) { }
  int operator()(int a, int b, int c, int d) const
  { return *sink += a + b + c + d; }
};

struct IntResult5
{
  int *sink;
  explicit IntResult5(int *p) : sink(p) { }
  int operator()(int a, int b, int c, int d, int e) const
  { return *sink += a + b + c + d + e; }
};

struct IntResult6
{
  int *sink;
  explicit IntResult6(int *p) : sink(p) { }
  int operator()(int a, int b, int c, int d, int e, int f) const
  { return *sink += a + b + c + d + e + f; }
};

struct IntResult7
{
  int *sink;
  explicit IntResult7(int *p) : sink(p) { }
  int operator()(int a, int b, int c, int d, int e, int f, int g) const
  { return *sink += a + b + c + d + e + f + g; }
};

/* 非 void 返回的自由函数（函数指针形态）。 */
int free_set(int *p, int v)
{
  *p = v;
  return v * 2;
}

/* PMF / PMD 回归载体。 */
struct MemberCarrier
{
  int value;
  int data;
  MemberCarrier() : value(0), data(42) { }
  int bump() { return ++value; }
  int add(int n) { value += n; return value; }
};

} // namespace

TEST(ThreadDiscardResult, NonVoidFunctorWithoutResultTypeZeroArg)
{
  int sink = 0;
  cxx14::thread t((IntResult0(&sink)));
  t.join();
  EXPECT_EQ(1, sink);
}

TEST(ThreadDiscardResult, NonVoidFunctorWithoutResultTypeOneArg)
{
  int sink = 0;
  cxx14::thread t((IntResult1(&sink)), 5);
  t.join();
  EXPECT_EQ(5, sink);
}

TEST(ThreadDiscardResult, NonVoidFunctorWithoutResultTypeTwoArgs)
{
  int sink = 0;
  cxx14::thread t((IntResult2(&sink)), 2, 3);
  t.join();
  EXPECT_EQ(5, sink);
}

TEST(ThreadDiscardResult, NonVoidFunctorWithoutResultTypeThreeArgs)
{
  int sink = 0;
  cxx14::thread t((IntResult3(&sink)), 1, 2, 3);
  t.join();
  EXPECT_EQ(6, sink);
}

TEST(ThreadDiscardResult, NonVoidFunctorWithoutResultTypeFourArgs)
{
  int sink = 0;
  cxx14::thread t((IntResult4(&sink)), 1, 2, 3, 4);
  t.join();
  EXPECT_EQ(10, sink);
}

TEST(ThreadDiscardResult, NonVoidFunctorWithoutResultTypeFiveArgs)
{
  int sink = 0;
  cxx14::thread t((IntResult5(&sink)), 1, 2, 3, 4, 5);
  t.join();
  EXPECT_EQ(15, sink);
}

TEST(ThreadDiscardResult, NonVoidFunctorWithoutResultTypeSixArgs)
{
  int sink = 0;
  cxx14::thread t((IntResult6(&sink)), 1, 2, 3, 4, 5, 6);
  t.join();
  EXPECT_EQ(21, sink);
}

TEST(ThreadDiscardResult, NonVoidFunctorWithoutResultTypeSevenArgs)
{
  int sink = 0;
  cxx14::thread t((IntResult7(&sink)), 1, 2, 3, 4, 5, 6, 7);
  t.join();
  EXPECT_EQ(28, sink);
}

/* 函数指针：非 void 返回同样只需丢弃（invoke 对函数指针本有返回类型，
 * 这里同时验证直接调用路径不依赖结果类型）。 */
TEST(ThreadDiscardResult, NonVoidFreeFunctionPointer)
{
  int out = 0;
  cxx14::thread t(free_set, &out, 9);
  t.join();
  EXPECT_EQ(9, out);
}

/* PMF 回归：非 void 返回的成员函数指针（thread 走 _Invoke_discard 的
 * is_member_pointer 分派 → cxx14::invoke）。 */
TEST(ThreadDiscardResult, NonVoidMemberFunctionPointer)
{
  MemberCarrier c;
  cxx14::thread t(&MemberCarrier::bump, &c);
  t.join();
  EXPECT_EQ(1, c.value);

  MemberCarrier c2;
  cxx14::thread t2(&MemberCarrier::add, &c2, 5);
  t2.join();
  EXPECT_EQ(5, c2.value);
}

/* PMD 回归：INVOKE(PMD, obj) 的结果（int&）被丢弃，thread 正常结束。 */
TEST(ThreadDiscardResult, MemberDataPointer)
{
  MemberCarrier c;
  cxx14::thread t(&MemberCarrier::data, &c);
  t.join();
  EXPECT_EQ(42, c.data);
}

/* void 返回、有 result_type 的既有形态不受影响（回归对照）。 */
namespace
{
struct VoidResultType
{
  typedef void result_type;
  int *out;
  explicit VoidResultType(int *p) : out(p) { }
  void operator()() const { *out = 11; }
};
} // namespace

TEST(ThreadDiscardResult, VoidFunctorWithResultTypeStillWorks)
{
  int out = 0;
  cxx14::thread t((VoidResultType(&out)));
  t.join();
  EXPECT_EQ(11, out);
}
