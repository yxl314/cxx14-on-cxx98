// ===========================================================================
// src/tests/unit/functional/functional_reference_wrapper_test.cpp
//
// 契约簇：cxx14::reference_wrapper / ref / cref（[refwrap] 20.9.4）
// 标准依据：C++14 [refwrap]：reference_wrapper<T> 引用语义拷贝构造/赋值、
//   get()/operator T&、target_type 口径、ref/cref 的 wrapper 去重与 const 语义；
//   C++14 [func.require]：reference_wrapper 可调用时按 invoke 语义调用。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>

#include <cstring>
#include <typeinfo>

#include "functional_test_util.hpp"

namespace
{

// 重载 operator& 的类型：ref()/cref() 必须用 addressof 取真实地址
struct tricky_address
{
  int v;
  static tricky_address *decoy;
  static tricky_address *real;

  explicit tricky_address(int __x) : v(__x) {}

  tricky_address *operator&() { return decoy; }
  const tricky_address *operator&() const { return decoy; }
};

tricky_address *tricky_address::decoy = 0;
tricky_address *tricky_address::real = 0;

int refwrap_pick(int &) { return 0; }
int refwrap_pick(const int &) { return 1; }

} // namespace

// ---------------------------------------------------------------------------
// 引用语义 / get / operator T& / type
// ---------------------------------------------------------------------------
TEST(FunctionalReferenceWrapper, ReferenceSemantics)
{
  int __v = 5;
  cxx14::reference_wrapper<int> __r = cxx14::ref(__v);

  EXPECT_EQ(5, __r.get());
  EXPECT_TRUE(&__r.get() == &__v);
  EXPECT_TRUE((cxx14::is_same<cxx14::reference_wrapper<int>::type, int>::value));

  __r.get() = 7;
  EXPECT_EQ(7, __v);

  // operator T&：可隐式转换回引用
  int &__ref = __r;
  __ref = 8;
  EXPECT_EQ(8, __v);

  // 拷贝构造 / 拷贝赋值保持引用指向
  cxx14::reference_wrapper<int> __r2(__r);
  __r2.get() = 9;
  EXPECT_EQ(9, __v);
  cxx14::reference_wrapper<int> __r3 = cxx14::ref(__v);
  __r3 = __r2;
  __r3.get() = 10;
  EXPECT_EQ(10, __v);
}

TEST(FunctionalReferenceWrapper, AddressOfWithOverloadedOperator)
{
  tricky_address __t(42);
  tricky_address::decoy = reinterpret_cast<tricky_address *>(0x1);
  tricky_address::real = cxx14::addressof(__t);

  // SD-01 回归：断言必须用 cxx14::addressof，不能写 `&x == &y`——两侧都会调用
  // 重载 operator& 返回同一个 decoy，导致恒真（旧写法正是这么漏掉 const 档缺陷）。
  tricky_address *const __real_addr = cxx14::addressof(__t);

  // ref() 必须绕过重载 operator& 取真实地址（BUG-MOVE-001 同源）
  cxx14::reference_wrapper<tricky_address> __r = cxx14::ref(__t);
  EXPECT_TRUE(cxx14::addressof(__r.get()) == __real_addr);
  EXPECT_TRUE(cxx14::addressof(__r.get()) != tricky_address::decoy);
  EXPECT_EQ(42, __r.get().v);

  // cref 同理：SD-01 的 const 档曾用 `&__r` 取到 decoy（0x1），get()/解引用即 UB/段错误
  const tricky_address &__ct = __t;
  cxx14::reference_wrapper<const tricky_address> __cr = cxx14::cref(__ct);
  EXPECT_TRUE(cxx14::addressof(__cr.get()) == __real_addr);
  EXPECT_TRUE(cxx14::addressof(__cr.get()) != tricky_address::decoy);
  EXPECT_EQ(42, __cr.get().v);

  // cref(非 const 左值) 也走 const 档：同样必须取真实地址
  cxx14::reference_wrapper<const tricky_address> __cr2 = cxx14::cref(__t);
  EXPECT_TRUE(cxx14::addressof(__cr2.get()) == __real_addr);
  EXPECT_EQ(42, __cr2.get().v);
}

// ---------------------------------------------------------------------------
// ref / cref 的 wrapper 去重与 const 语义
// ---------------------------------------------------------------------------
TEST(FunctionalReferenceWrapper, RefCref)
{
  int __v = 1;
  cxx14::reference_wrapper<int> __r = cxx14::ref(__v);
  __r.get() = 2;
  EXPECT_EQ(2, __v);

  std::size_t __addr = (std::size_t)&__v;
  const int &__cv = __v;
  cxx14::reference_wrapper<const int> __cr = cxx14::cref(__cv);
  EXPECT_EQ(2, __cr.get());
  EXPECT_TRUE((cxx14::is_same<cxx14::reference_wrapper<const int>::type,
                              const int>::value));
  // cref 结果绑定到同一对象
  EXPECT_TRUE((std::size_t)&__cr.get() == __addr);

  // ref(reference_wrapper) 去重（不套两层 wrapper）
  cxx14::reference_wrapper<int> __r2 = cxx14::ref(__r);
  __r2.get() = 3;
  EXPECT_EQ(3, __v);
  EXPECT_TRUE((cxx14::is_same< // ref 返回同一 wrapper 类型
                   cxx14::reference_wrapper<int>,
                   cxx14::reference_wrapper<int> >::value));

  // cref(reference_wrapper) 转为 const wrapper，仍引用同一对象
  cxx14::reference_wrapper<const int> __cr2 = cxx14::cref(__r);
  EXPECT_EQ(3, __cr2.get());
  EXPECT_TRUE((std::size_t)&__cr2.get() == __addr);

  // const 对象的 cref 返回 const wrapper；ref 需要非 const 左值
  EXPECT_EQ(1, refwrap_pick(__cr.get()));
}

// ---------------------------------------------------------------------------
// reference_wrapper 可调用：0~8 元（按 invoke 语义）
// ---------------------------------------------------------------------------
TEST(FunctionalReferenceWrapper, CallableWrappers)
{
  // C++98 边界：reference_wrapper::operator() 的实参按左值引用接收，
  // 调用实参用具名左值（与 std 的转发引用不同，见契约 B 类边界）。
  int __a1 = 1, __a2 = 2, __a3 = 3, __a4 = 4, __a5 = 5, __a6 = 6, __a7 = 7,
      __a8 = 8;

  fntest::fun0 __f0;
  EXPECT_EQ(100, cxx14::ref(__f0)());

  fntest::fun1 __f1;
  EXPECT_EQ(2, cxx14::ref(__f1)(__a1));

  fntest::fun2 __f2;
  EXPECT_EQ(12, cxx14::ref(__f2)(__a1, __a2));

  fntest::fun3 __f3;
  EXPECT_EQ(123, cxx14::ref(__f3)(__a1, __a2, __a3));

  fntest::fun4 __f4;
  EXPECT_EQ(1234, cxx14::ref(__f4)(__a1, __a2, __a3, __a4));

  fntest::fun5 __f5;
  EXPECT_EQ(1 + 4 + 9 + 16 + 25, cxx14::ref(__f5)(__a1, __a2, __a3, __a4,
                                                  __a5));

  fntest::fun6 __f6;
  EXPECT_EQ(27, cxx14::ref(__f6)(__a1, __a2, __a3, __a4, __a5, __a6));

  fntest::fun7 __f7;
  EXPECT_EQ(35, cxx14::ref(__f7)(__a1, __a2, __a3, __a4, __a5, __a6, __a7));

  fntest::fun8 __f8;
  EXPECT_EQ(44, cxx14::ref(__f8)(__a1, __a2, __a3, __a4, __a5, __a6, __a7,
                                  __a8));

  // 函数指针包裹
  int (*__fp)(int, int) = &fntest::add2;
  int __x = 3, __y = 4;
  EXPECT_EQ(7, cxx14::ref(__fp)(__x, __y));

  // 引用语义：包装成员返回引用可写回原对象
  fntest::widget __w(1);
  cxx14::reference_wrapper<int> __mr(cxx14::ref(__w.m));
  EXPECT_EQ(0, refwrap_pick(cxx14::ref(__w.m).get()));
  __mr.get() = 5;
  EXPECT_EQ(5, __w.m);
}

// ---------------------------------------------------------------------------
// reference_wrapper 与 function / 容器互操作
// ---------------------------------------------------------------------------
TEST(FunctionalReferenceWrapper, FunctionAndContainerInterop)
{
  // function 保存 reference_wrapper：target_type 报告 wrapper（GCC 6.4 语义）
  fntest::fun1 __obj;
  cxx14::function<int(int)> __f(cxx14::ref(__obj));
  EXPECT_EQ(3, __f(2));
  EXPECT_TRUE(__f.target_type() ==
              typeid(cxx14::reference_wrapper<fntest::fun1>));

  // 容器元素为 reference_wrapper：修改容器元素即修改原对象（ref 语义）
  int __a = 1, __b = 2;
  cxx14::vector<cxx14::reference_wrapper<int> > __v;
  __v.push_back(cxx14::ref(__a));
  __v.push_back(cxx14::ref(__b));
  __v[0].get() = 10;
  __v[1].get() = 20;
  EXPECT_EQ(10, __a);
  EXPECT_EQ(20, __b);
  EXPECT_EQ(2u, __v.size());
}
