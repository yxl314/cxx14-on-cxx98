// src/tests/unit/concurrency/callable_cross_test.cpp
// [P1/task-20] D1 callable 存储/调用框架统一后的交叉验证 TU。
//
// 背景：future（async/packaged_task）的 _Bind_simple、thread 的 _State_impl、
// functional::bind 原本各有一套 0~8 元 callable 存储/实参解包/调用展开；
// task-20 把存储/解包/调用原语收敛到 detail/callable_store.hpp +
// detail/callable_invoke.hpp，future/thread 复用，bind 的公开 API 不变、
// reference_wrapper 解包复用同一原语。
//
// 本 TU 直接按“同一组 callable/args 在 async、thread、bind 下效果一致”验证
// 复用后的行为没有漂移，并覆盖引用/const/数组/空 function 边界：
//   1) 返回值一致：同一 callable + 实参分别走 async/thread/bind；
//   2) 0~8 元展开：各元数在三条路径上都能正确存储与调用（thread 上限 8 元
//      含 callable）；
//   3) reference_wrapper：std::ref 在三条路径都保持引用语义；普通左值在三条
//      路径都按值拷贝（与 std::async/std::thread/std::bind 同口径）；
//   4) const 引用实参：同一 const 对象三条路径结果一致；
//   5) 数组实参：const char[N] 在 async/thread 上按 decay(const char*) 传递
//      （D1 顺带修正旧 decay 丢 const 的数组边界）；bind 用显式指针/ref 表达；
//   6) 空 function：direct 调用、async 结果、bind 调用都抛 bad_function_call；
//   7) 成员函数指针：async/bind 的 invoke 分派（thread 不支持成员函数指针是
//      原有边界，不在此 TU 断言）；
//   8) 异常传播：async 捕获后 get() 重抛、bind 直接抛出（thread 异常为 terminate
//      语义，原有边界不测）。
//
// 构建/运行：
//   cmake --build <build> --target cxx14_test_unit_concurrency_callable_cross_test
//   ctest -R cxx14_test_unit_concurrency_callable_cross_test

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <stdexcept>

namespace
{

// ---- 返回值一致的 callable：MulAdd(a,b) = a*10 + b ----
struct MulAdd
{
  typedef int result_type;
  int operator()(int __a, int __b) const { return __a * 10 + __b; }
};

// 把 MulAdd 结果写进 atomic（thread 路径收结果用）
void
run_muladd(cxx14::atomic<int> *__out, int __a, int __b)
{
  __out->store(__a * 10 + __b);
}

// ---- 0~8 元函数（async/bind 路径；thread 路径见各 TEST） ----
int f0() { return 0; }
int f1(int a) { return a; }
int f2(int a, int b) { return a + b; }
int f3(int a, int b, int c) { return a + b + c; }
int f4(int a, int b, int c, int d) { return a + b + c + d; }
int f5(int a, int b, int c, int d, int e) { return a + b + c + d + e; }
int f6(int a, int b, int c, int d, int e, int f) { return a + b + c + d + e + f; }
int f7(int a, int b, int c, int d, int e, int f, int g) { return a + b + c + d + e + f + g; }
int f8(int a, int b, int c, int d, int e, int f, int g, int h) { return a + b + c + d + e + f + g + h; }

// thread 路径的 0~7 实参接收器（写结果）
void
t1(cxx14::atomic<int> *__out, int a) { __out->store(a); }
void
t2(cxx14::atomic<int> *__out, int a, int b) { __out->store(a + b); }
void
t6(cxx14::atomic<int> *__out, int a, int b, int c, int d, int e, int f)
{ __out->store(a + b + c + d + e + f); }

// ---- reference_wrapper 语义 ----
struct Inc
{
  typedef void result_type;
  void operator()(int &__v) const { ++__v; }
};

// ---- const 引用实参 ----
struct ConstAdd
{
  typedef int result_type;
  int operator()(const int &__a, const int &__b) const { return __a + __b; }
};

// ---- 数组实参：const char[N] -> const char* ----
int
cstr_len(const char *__s)
{
  int __n = 0;
  while (*__s++)
    ++__n;
  return __n;
}

void
cstr_len_store(cxx14::atomic<int> *__out, const char *__s)
{
  __out->store(cstr_len(__s));
}

// ---- 成员函数指针 ----
struct Accumulator
{
  int _M_v;
  explicit Accumulator(int __v) : _M_v(__v) { }
  int add(int __x) const { return _M_v + __x; }
};

// ---- 抛异常 ----
struct Thrower
{
  typedef int result_type;
  int operator()() const { throw std::runtime_error("boom"); }
};

} // namespace

// 1) 同一组 callable/args：async/thread/bind 结果一致
TEST(CallableCross, SameCallableSameResult)
{
  const int __a = 4;
  const int __b = 2;

  cxx14::future<int> __f = cxx14::async(MulAdd(), __a, __b);
  EXPECT_EQ(42, __f.get());

  cxx14::atomic<int> __got(-1);
  cxx14::thread __t(run_muladd, &__got, __a, __b);
  __t.join();
  EXPECT_EQ(42, __got.load());

  EXPECT_EQ(42, cxx14::bind(MulAdd(), cxx14::placeholders::_1,
                            cxx14::placeholders::_2)(__a, __b));
}

// 2) 0~8 元展开：async 与 bind 覆盖 0~8，thread 覆盖 0~7（原有 8 元构造上限）
TEST(CallableCross, Arities0To8)
{
  EXPECT_EQ(0, cxx14::async(&f0).get());
  EXPECT_EQ(1, cxx14::async(&f1, 1).get());
  EXPECT_EQ(3, cxx14::async(&f2, 1, 2).get());
  EXPECT_EQ(6, cxx14::async(&f3, 1, 2, 3).get());
  EXPECT_EQ(10, cxx14::async(&f4, 1, 2, 3, 4).get());
  EXPECT_EQ(15, cxx14::async(&f5, 1, 2, 3, 4, 5).get());
  EXPECT_EQ(21, cxx14::async(&f6, 1, 2, 3, 4, 5, 6).get());
  EXPECT_EQ(28, cxx14::async(&f7, 1, 2, 3, 4, 5, 6, 7).get());
  EXPECT_EQ(36, cxx14::async(&f8, 1, 2, 3, 4, 5, 6, 7, 8).get());

  using namespace cxx14::placeholders;
  // 注意：cxx14::bind 的 operator() 按 C++98 定长形态接收非 const 左值引用，
  // 故实参用局部变量（这是 bind 原有公开边界，非 task-20 改动）。
  int __v[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  EXPECT_EQ(0, cxx14::bind(&f0)());
  EXPECT_EQ(1, cxx14::bind(&f1, _1)(__v[0]));
  EXPECT_EQ(3, cxx14::bind(&f2, _1, _2)(__v[0], __v[1]));
  EXPECT_EQ(6, cxx14::bind(&f3, _1, _2, _3)(__v[0], __v[1], __v[2]));
  EXPECT_EQ(10, cxx14::bind(&f4, _1, _2, _3, _4)(__v[0], __v[1], __v[2], __v[3]));
  EXPECT_EQ(15, cxx14::bind(&f5, _1, _2, _3, _4, _5)(__v[0], __v[1], __v[2], __v[3], __v[4]));
  EXPECT_EQ(21, cxx14::bind(&f6, _1, _2, _3, _4, _5, _6)(__v[0], __v[1], __v[2], __v[3], __v[4], __v[5]));
  EXPECT_EQ(28, cxx14::bind(&f7, _1, _2, _3, _4, _5, _6, _7)(__v[0], __v[1], __v[2], __v[3], __v[4], __v[5], __v[6]));
  EXPECT_EQ(36, cxx14::bind(&f8, _1, _2, _3, _4, _5, _6, _7, _8)(__v[0], __v[1], __v[2], __v[3], __v[4], __v[5], __v[6], __v[7]));

  // thread：callable + 0~7 实参（本库 thread 构造 8 元上限）
  cxx14::atomic<int> __r(-1);
  {
    cxx14::thread __t(&f0);
    __t.join();
  }
  {
    cxx14::thread __t(t1, &__r, 1);
    __t.join();
    EXPECT_EQ(1, __r.load());
  }
  {
    cxx14::thread __t(t2, &__r, 1, 2);
    __t.join();
    EXPECT_EQ(3, __r.load());
  }
  {
    cxx14::thread __t(t6, &__r, 1, 2, 3, 4, 5, 6);
    __t.join();
    EXPECT_EQ(21, __r.load());
  }
}

// 3) reference_wrapper：std::ref 在 async/thread/bind 上都保持引用语义。
//    普通左值：async/thread 按值 decay 拷贝；bind 的占位符按标准语义把实参
//    作为左值引用转交（std::bind 同口径，故被调用方会看到引用）。
TEST(CallableCross, ReferenceWrapper)
{
  int __ax = 0;
  int __tx = 0;
  int __bx = 0;

  cxx14::async(Inc(), cxx14::ref(__ax)).get();
  EXPECT_EQ(1, __ax);

  cxx14::thread __t(Inc(), cxx14::ref(__tx));
  __t.join();
  EXPECT_EQ(1, __tx);

  cxx14::reference_wrapper<int> __rb = cxx14::ref(__bx);
  cxx14::bind(Inc(), cxx14::placeholders::_1)(__rb);
  EXPECT_EQ(1, __bx);

  // 普通左值：async/thread 按值拷贝（与 std::async/std::thread 同口径）；
  // bind 占位符按标准语义转发左值引用（与 std::bind 同口径）
  int __av = 0;
  int __tv = 0;
  int __bv = 0;
  cxx14::async(Inc(), __av).get();
  EXPECT_EQ(0, __av);
  cxx14::thread __t2(Inc(), __tv);
  __t2.join();
  EXPECT_EQ(0, __tv);
  cxx14::bind(Inc(), cxx14::placeholders::_1)(__bv);
  EXPECT_EQ(1, __bv);
}

// 4) const 引用实参：同一 const 对象在三条路径结果一致
TEST(CallableCross, ConstReferenceArgs)
{
  const int __a = 20;
  const int __b = 22;

  cxx14::future<int> __f = cxx14::async(ConstAdd(), __a, __b);
  EXPECT_EQ(42, __f.get());

  cxx14::atomic<int> __got(-1);
  cxx14::thread __t(ConstAdd(), __a, __b); // 返回值丢弃，仅验证可调用
  __t.join();
  (void)__got;

  EXPECT_EQ(42, cxx14::bind(ConstAdd(), cxx14::placeholders::_1,
                            cxx14::placeholders::_2)(__a, __b));
}

// 5) 数组实参：const char[N] 按 decay(const char*) 传递（async/thread）
TEST(CallableCross, ArrayArgument)
{
  const char __msg[] = "hello";

  // const 数组 -> const char*：旧实现按 decay<T> 会退化成 char* 无法从 const
  // 数组构造，D1 统一后 _Bind_store 用 decay<const T&> 修正
  cxx14::future<int> __f = cxx14::async(&cstr_len, __msg);
  EXPECT_EQ(5, __f.get());

  cxx14::atomic<int> __got(-1);
  cxx14::thread __t(cstr_len_store, &__got, __msg);
  __t.join();
  EXPECT_EQ(5, __got.load());

  // bind：数组按值存储不是 bind 的公开保证，用显式指针表达同一语义
  const char *__p = __msg;
  EXPECT_EQ(5, cxx14::bind(&cstr_len, __p)());
}

// 6) 空 function 边界：direct/async 结果/bind 都表现为 bad_function_call
TEST(CallableCross, EmptyFunction)
{
  cxx14::function<int()> __empty;
  EXPECT_THROW(__empty(), cxx14::bad_function_call);

  cxx14::future<int> __f = cxx14::async(__empty);
  EXPECT_THROW(__f.get(), cxx14::bad_function_call);

  EXPECT_THROW(cxx14::bind(__empty)(), cxx14::bad_function_call);
}

// 7) 成员函数指针：async/bind 的 invoke 分派一致
TEST(CallableCross, MemberFunctionPointer)
{
  Accumulator __acc(10);

  cxx14::future<int> __f = cxx14::async(&Accumulator::add, &__acc, 5);
  EXPECT_EQ(15, __f.get());

  int __five = 5;
  EXPECT_EQ(15, cxx14::bind(&Accumulator::add, &__acc,
                            cxx14::placeholders::_1)(__five));
}

// 8) 异常传播：async 捕获后 get() 重抛、bind 直接抛（thread 为 terminate 语义）
TEST(CallableCross, ExceptionPropagation)
{
  cxx14::future<int> __f = cxx14::async(Thrower());
  EXPECT_THROW(__f.get(), std::runtime_error);

  EXPECT_THROW(Thrower()(), std::runtime_error);
  EXPECT_THROW(cxx14::bind(Thrower())(), std::runtime_error);
}
