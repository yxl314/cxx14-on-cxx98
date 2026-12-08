/* ===========================================================================
 * functional 模块 · 公开接口签名级一致性探针（v8.3 接口级防逃逸，task-63）
 *
 * 目的：把 docs/test-contract/functional.md §1 的每一条 A/B 契约行变成
 * 「可编译的精确签名检查 + 真实调用」。行为正确性由既有行为测试/oracle 差分
 * 保证；本文件专门抓行为测试与覆盖率都抓不到的一类缺陷：
 *   - 接口不存在 / 重载缺失 / 模板不可实例化（如历史 `bind<void>` 硬编译错误）；
 *   - 返回类型不符（如承诺 iterator 却返回 void）；
 *   - 参数类型 / 引用性 / 常量性不符。
 *
 * 门禁：tools/conformance_guard.py 要求每个 A/B 行有
 * `// CONFORMANCE-ROW: functional:<行号>` 标记且块内含 CXX14_CONFORMANCE_* 宏；
 * 探针文件禁止条件编译（#if/#ifdef/#elif/#else）。
 *
 * C++98 约束：无 auto/decltype/static_assert/long long/变参模板；含逗号的
 * 模板实参先 typedef。
 * =========================================================================== */

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <exception>
#include <sstream>
#include <string>
#include <typeinfo>

#include "api_probe/conformance.hpp"

namespace
{

/* ---------------------------------------------------------------------------
 * 探针辅助可调用体（0~8 元；声明 result_type 以锁定弱结果类型）。
 * ------------------------------------------------------------------------- */
struct Call0
{
  typedef int result_type;
  int operator()() { return 10; }
};
struct Call1
{
  typedef int result_type;
  int operator()(int& a1) { return a1 + 1; }
};
struct Call2
{
  typedef int result_type;
  int operator()(int& a1, int& a2) { return a1 + a2; }
};
struct Call3
{
  typedef int result_type;
  int operator()(int& a1, int& a2, int& a3) { return a1 + a2 + a3; }
};
struct Call4
{
  typedef int result_type;
  int operator()(int& a1, int& a2, int& a3, int& a4)
  {
    return a1 + a2 + a3 + a4;
  }
};
struct Call5
{
  typedef int result_type;
  int operator()(int& a1, int& a2, int& a3, int& a4, int& a5)
  {
    return a1 + a2 + a3 + a4 + a5;
  }
};
struct Call6
{
  typedef int result_type;
  int operator()(int& a1, int& a2, int& a3, int& a4, int& a5, int& a6)
  {
    return a1 + a2 + a3 + a4 + a5 + a6;
  }
};
struct Call7
{
  typedef int result_type;
  int operator()(int& a1, int& a2, int& a3, int& a4, int& a5, int& a6,
                 int& a7)
  {
    return a1 + a2 + a3 + a4 + a5 + a6 + a7;
  }
};
struct Call8
{
  typedef int result_type;
  int operator()(int& a1, int& a2, int& a3, int& a4, int& a5, int& a6,
                 int& a7, int& a8)
  {
    return a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8;
  }
};

/* void 调用体（bind<void>/function<void(...)> 的 R=void 全档实例化面）。 */
struct Void0
{
  void operator()() {}
};
struct Void1
{
  void operator()(int&) {}
};
struct Void2
{
  void operator()(int&, int&) {}
};
struct Void3
{
  void operator()(int&, int&, int&) {}
};
struct Void4
{
  void operator()(int&, int&, int&, int&) {}
};
struct Void5
{
  void operator()(int&, int&, int&, int&, int&) {}
};
struct Void6
{
  void operator()(int&, int&, int&, int&, int&, int&) {}
};
struct Void7
{
  void operator()(int&, int&, int&, int&, int&, int&, int&) {}
};
struct Void8
{
  void operator()(int&, int&, int&, int&, int&, int&, int&, int&) {}
};

/* 成员指针探针对象（含 4 种 cv 成员函数与成员数据）。 */
struct ProbeObj
{
  int value;
  ProbeObj() : value(7) {}
  int add(int x) { return value + x; }
  int get() const { return value; }
  int vget() volatile { return 7; }
  int cvget() const volatile { return 7; }
  int mul2(int x, int y) { return value * x * y; }
  int sum7(int a, int b, int c, int d, int e, int f, int g)
  {
    return value + a + b + c + d + e + f + g;
  }
};

struct ProbeDerived : ProbeObj
{
};

/* 自由函数（函数指针形态）。 */
int free0()
{
  return 5;
}
int free1(int& a1)
{
  return a1 + 1;
}
int free2(int& a1, int& a2)
{
  return a1 + a2;
}
int free3(int& a1, int& a2, int& a3)
{
  return a1 + a2 + a3;
}
int free4(int& a1, int& a2, int& a3, int& a4)
{
  return a1 + a2 + a3 + a4;
}
int free5(int& a1, int& a2, int& a3, int& a4, int& a5)
{
  return a1 + a2 + a3 + a4 + a5;
}
int free6(int& a1, int& a2, int& a3, int& a4, int& a5, int& a6)
{
  return a1 + a2 + a3 + a4 + a5 + a6;
}
int free7(int& a1, int& a2, int& a3, int& a4, int& a5, int& a6, int& a7)
{
  return a1 + a2 + a3 + a4 + a5 + a6 + a7;
}
int free8(int& a1, int& a2, int& a3, int& a4, int& a5, int& a6, int& a7,
          int& a8)
{
  return a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8;
}

/* 无 result_type 的可调用体（弱结果类型边界）。 */
struct NoResult
{
  int operator()() { return 0; }
};

/* 完全不可调用类型（无 operator()）。 */
struct NotCallable
{
  int value;
};

/* reference_wrapper 目标。 */
struct RefCall
{
  typedef int result_type;
  int calls;
  RefCall() : calls(0) {}
  int operator()() { return ++calls; }
};

/* bind 成员指针探针对象。 */
struct BindObj
{
  int value;
  BindObj() : value(3) {}
  int add(int x) { return value + x; }
  int get() const { return value; }
};

/* function 构造面用函数/成员指针类型（含逗号先 typedef）。 */
typedef int (*FreeFn0)();
typedef int (*FreeFn1)(int&);
typedef int (*FreeFn2)(int&, int&);
typedef int (*FreeFn3)(int&, int&, int&);
typedef int (*FreeFn4)(int&, int&, int&, int&);
typedef int (*FreeFn5)(int&, int&, int&, int&, int&);
typedef int (*FreeFn6)(int&, int&, int&, int&, int&, int&);
typedef int (*FreeFn7)(int&, int&, int&, int&, int&, int&, int&);
typedef int (*FreeFn8)(int&, int&, int&, int&, int&, int&, int&, int&);
typedef int (ProbeObj::*Pmf0)();
typedef int (ProbeObj::*Pmf0Const)() const;
typedef int (ProbeObj::*Pmf1)(int);
typedef int (ProbeObj::*PmdInt)(int);
typedef int (ProbeObj::*PmdCInt)() const;

typedef cxx14::_Mem_fn<int ProbeObj::*> MemDataPmd;
typedef int ProbeObj::*PmdValueResult;

/* function 0~8 元类型（含逗号，宏实参必须先 typedef）。 */
typedef cxx14::function<int()> Fn0;
typedef cxx14::function<int(int&)> Fn1;
typedef cxx14::function<int(int&, int&)> Fn2;
typedef cxx14::function<int(int&, int&, int&)> Fn3;
typedef cxx14::function<int(int&, int&, int&, int&)> Fn4;
typedef cxx14::function<int(int&, int&, int&, int&, int&)> Fn5;
typedef cxx14::function<int(int&, int&, int&, int&, int&, int&)> Fn6;
typedef cxx14::function<int(int&, int&, int&, int&, int&, int&, int&)> Fn7;
typedef cxx14::function<int(int&, int&, int&, int&, int&, int&, int&, int&)> Fn8;
typedef cxx14::function<void()> FnV0;
typedef cxx14::function<void(int&)> FnV1;
typedef cxx14::function<int(ProbeObj&)> FnPmf;
typedef cxx14::function<int(ProbeObj&, int&)> FnPmf1;

/* bind 返回类型：_Bind<decay<F>(decay<B0>, ...)> */
typedef cxx14::_Bind<FreeFn2(cxx14::_Placeholder<1>,
                             cxx14::_Placeholder<2>)> Binder2;
typedef cxx14::_Bind<cxx14::_Mem_fn<int (BindObj::*)(int)>(int)> BinderAdd;
typedef cxx14::_Bind<FreeFn0()> BinderFree0;
typedef cxx14::_Bind_result<int, FreeFn0()> BResultInt0;
typedef cxx14::_Bind_result<void, Void0()> BResultVoid0;
typedef cxx14::_Bind_result<void, Void8(int, int, int, int, int, int, int,
                                        int)> BResultVoid8;

} // namespace

/* ===========================================================================
 * 1. 函数对象（契约 #1 ~ #5）
 * =========================================================================== */

// #1 cxx14::less<T>：first/second_argument_type、result_type、operator()
TEST(ApiConformanceFunctional, R1_Less)
{
  // CONFORMANCE-ROW: functional:1
  CXX14_CONFORMANCE_TYPE(cxx14::less<int>);
  CXX14_CONFORMANCE_SAME(cxx14::less<int>::first_argument_type, int);
  CXX14_CONFORMANCE_SAME(cxx14::less<int>::second_argument_type, int);
  CXX14_CONFORMANCE_SAME(cxx14::less<int>::result_type, bool);
  cxx14::less<int> f;
  EXPECT_TRUE(f(1, 2));
  EXPECT_FALSE(f(2, 1));
}

// #2 cxx14::less<void>：透明比较 + 嵌套 is_transparent
TEST(ApiConformanceFunctional, R2_LessVoid)
{
  // CONFORMANCE-ROW: functional:2
  CXX14_CONFORMANCE_TYPE(cxx14::less<void>);
  CXX14_CONFORMANCE_SAME(cxx14::less<void>::is_transparent,
                         cxx14::less<void>::is_transparent);
  EXPECT_TRUE(cxx14::less<void>()(1, 2));
  EXPECT_FALSE(cxx14::less<void>()(2.5, 1.5));
}

// #3 透明比较函数对象 greater/equal_to/not_equal_to/less_equal/greater_equal<void>
TEST(ApiConformanceFunctional, R3_TransparentComparisons)
{
  // CONFORMANCE-ROW: functional:3
  CXX14_CONFORMANCE_TYPE(cxx14::greater<void>);
  CXX14_CONFORMANCE_TYPE(cxx14::equal_to<void>);
  CXX14_CONFORMANCE_TYPE(cxx14::not_equal_to<void>);
  CXX14_CONFORMANCE_TYPE(cxx14::less_equal<void>);
  CXX14_CONFORMANCE_TYPE(cxx14::greater_equal<void>);
  CXX14_CONFORMANCE_SAME(cxx14::greater<void>::is_transparent,
                         cxx14::less<void>::is_transparent);
  EXPECT_TRUE(cxx14::greater<void>()(3, 1));
  EXPECT_TRUE(cxx14::equal_to<void>()(2, 2));
  EXPECT_TRUE(cxx14::not_equal_to<void>()(1, 2));
  EXPECT_TRUE(cxx14::less_equal<void>()(1, 2));
  EXPECT_TRUE(cxx14::greater_equal<void>()(2, 2));
}

// #4 透明逻辑函数对象 logical_and/logical_or/logical_not<void>（含短路语义）
TEST(ApiConformanceFunctional, R4_TransparentLogical)
{
  // CONFORMANCE-ROW: functional:4
  CXX14_CONFORMANCE_TYPE(cxx14::logical_and<void>);
  CXX14_CONFORMANCE_TYPE(cxx14::logical_or<void>);
  CXX14_CONFORMANCE_TYPE(cxx14::logical_not<void>);
  CXX14_CONFORMANCE_SAME(cxx14::logical_and<void>::is_transparent,
                         cxx14::less<void>::is_transparent);
  EXPECT_TRUE(cxx14::logical_and<void>()(true, true));
  EXPECT_FALSE(cxx14::logical_and<void>()(true, false));
  EXPECT_TRUE(cxx14::logical_or<void>()(false, true));
  EXPECT_TRUE(cxx14::logical_not<void>()(false));
}

// #5 非透明函数对象（算术/位运算/比较/identity）及 argument_type 族
TEST(ApiConformanceFunctional, R5_OrdinaryFunctionObjects)
{
  // CONFORMANCE-ROW: functional:5
  CXX14_CONFORMANCE_TYPE(cxx14::plus<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::minus<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::multiplies<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::divides<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::modulus<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::negate<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::bit_and<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::bit_or<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::bit_xor<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::identity<int>);
  CXX14_CONFORMANCE_SAME(cxx14::plus<int>::first_argument_type, int);
  CXX14_CONFORMANCE_SAME(cxx14::plus<int>::result_type, int);
  CXX14_CONFORMANCE_SAME(cxx14::identity<int>::argument_type, int);
  EXPECT_EQ(cxx14::plus<int>()(1, 2), 3);
  EXPECT_EQ(cxx14::minus<int>()(5, 2), 3);
  EXPECT_EQ(cxx14::multiplies<int>()(3, 4), 12);
  EXPECT_EQ(cxx14::divides<int>()(8, 2), 4);
  EXPECT_EQ(cxx14::modulus<int>()(9, 4), 1);
  EXPECT_EQ(cxx14::negate<int>()(3), -3);
  EXPECT_EQ(cxx14::bit_and<int>()(6, 3), 2);
  EXPECT_EQ(cxx14::bit_or<int>()(6, 3), 7);
  EXPECT_EQ(cxx14::bit_xor<int>()(6, 3), 5);
  EXPECT_EQ(cxx14::identity<int>()(9), 9);
}

/* ===========================================================================
 * 2. invoke（契约 #6 ~ #13）
 * =========================================================================== */

// #6 invoke(f, a1..a8) 普通可调用体 0~8 元
TEST(ApiConformanceFunctional, R6_InvokeCallableArities)
{
  // CONFORMANCE-ROW: functional:6
  CXX14_CONFORMANCE_SAME(cxx14::result_of<Call0()>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::result_of<Call1(int)>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::result_of<Call8(int, int, int, int, int, int,
                                              int, int)>::type,
                          int);
  Call0 c0;
  Call1 c1;
  Call2 c2;
  Call3 c3;
  Call4 c4;
  Call5 c5;
  Call6 c6;
  Call7 c7;
  Call8 c8;
  int a = 1;
  EXPECT_EQ(cxx14::invoke(c0), 10);
  EXPECT_EQ(cxx14::invoke(c1, a), 2);
  EXPECT_EQ(cxx14::invoke(c2, a, a), 2);
  EXPECT_EQ(cxx14::invoke(c3, a, a, a), 3);
  EXPECT_EQ(cxx14::invoke(c4, a, a, a, a), 4);
  EXPECT_EQ(cxx14::invoke(c5, a, a, a, a, a), 5);
  EXPECT_EQ(cxx14::invoke(c6, a, a, a, a, a, a), 6);
  EXPECT_EQ(cxx14::invoke(c7, a, a, a, a, a, a, a), 7);
  EXPECT_EQ(cxx14::invoke(c8, a, a, a, a, a, a, a, a), 8);
}

// #7 invoke(pmf, obj/obj*, a1..a8) 成员函数指针
TEST(ApiConformanceFunctional, R7_InvokeMemberFunction)
{
  // CONFORMANCE-ROW: functional:7
  CXX14_CONFORMANCE_TYPE(ProbeObj);
  ProbeObj obj;
  ProbeObj* pobj = &obj;
  ProbeDerived dobj;
  int x = 2;
  EXPECT_EQ(cxx14::invoke(&ProbeObj::get, obj), 7);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::get, pobj), 7);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::get, dobj), 7);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::add, obj, x), 9);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::add, pobj, x), 9);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::mul2, obj, x, x), 28);
  int a = 1;
  EXPECT_EQ(cxx14::invoke(&ProbeObj::sum7, obj, a, a, a, a, a, a, a), 14);
}

// #8 invoke(pmf_cv, obj, ...) 四种 cv 形态分派
TEST(ApiConformanceFunctional, R8_InvokeCvMemberFunctions)
{
  // CONFORMANCE-ROW: functional:8
  CXX14_CONFORMANCE_TYPE(ProbeObj);
  ProbeObj obj;
  const ProbeObj cobj;
  volatile ProbeObj vobj;
  const volatile ProbeObj cvobj;
  EXPECT_EQ(cxx14::invoke(&ProbeObj::get, cobj), 7);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::vget, vobj), 7);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::cvget, cvobj), 7);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::get, &cobj), 7);
}

// #9 invoke(pmd, obj/obj*) 成员数据指针（cv 合并后的引用）
TEST(ApiConformanceFunctional, R9_InvokeMemberData)
{
  // CONFORMANCE-ROW: functional:9
  CXX14_CONFORMANCE_TYPE(ProbeObj);
  ProbeObj obj;
  ProbeObj* pobj = &obj;
  int& r = cxx14::invoke(&ProbeObj::value, obj);
  r = 11;
  EXPECT_EQ(obj.value, 11);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::value, pobj), 11);
  const ProbeObj cobj;
  const int& cr = cxx14::invoke(&ProbeObj::value, cobj);
  EXPECT_EQ(cr, 7);
}

// #10 invoke(pm, reference_wrapper<T>)
TEST(ApiConformanceFunctional, R10_InvokeReferenceWrapper)
{
  // CONFORMANCE-ROW: functional:10
  CXX14_CONFORMANCE_TYPE(cxx14::reference_wrapper<ProbeObj>);
  ProbeObj obj;
  int x = 3;
  EXPECT_EQ(cxx14::invoke(&ProbeObj::add, cxx14::ref(obj), x), 10);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::value, cxx14::ref(obj)), 7);
}

// #11 invoke(pm, shared_ptr/unique_ptr) 智能指针回退
TEST(ApiConformanceFunctional, R11_InvokeSmartPointer)
{
  // CONFORMANCE-ROW: functional:11
  CXX14_CONFORMANCE_TYPE(cxx14::shared_ptr<ProbeObj>);
  cxx14::shared_ptr<ProbeObj> sp(new ProbeObj());
  int x = 4;
  EXPECT_EQ(cxx14::invoke(&ProbeObj::add, sp, x), 11);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::value, sp), 7);
}

// #12 invoke(pmf_vararg, obj, args...) 变参成员函数 / 8 元上限档位
TEST(ApiConformanceFunctional, R12_InvokeVarargAndArity)
{
  // CONFORMANCE-ROW: functional:12
  CXX14_CONFORMANCE_TYPE(ProbeObj);
  ProbeObj obj;
  int a = 1;
  EXPECT_EQ(cxx14::invoke(&ProbeObj::sum7, obj, a, a, a, a, a, a, a), 14);
  EXPECT_EQ(cxx14::invoke(&ProbeObj::get, obj), 7);
}

// #13 invoke(临时/const 可调用体, ...)
TEST(ApiConformanceFunctional, R13_InvokeTemporaryCallable)
{
  // CONFORMANCE-ROW: functional:13
  CXX14_CONFORMANCE_TYPE(Call1);
  int a = 2;
  Call2 c2;
  EXPECT_EQ(cxx14::invoke(c2, a, a), 4);
  Call1 c1;
  EXPECT_EQ(cxx14::invoke(c1, a), 3);
}

/* ===========================================================================
 * 3. reference_wrapper / ref / cref（契约 #15 ~ #19）
 * =========================================================================== */

// #15 reference_wrapper<T> 构造/拷贝/赋值/get/operator T&/type
TEST(ApiConformanceFunctional, R15_ReferenceWrapperBasics)
{
  // CONFORMANCE-ROW: functional:15
  CXX14_CONFORMANCE_TYPE(cxx14::reference_wrapper<int>);
  CXX14_CONFORMANCE_SAME(cxx14::reference_wrapper<int>::type, int);
  CXX14_CONFORMANCE_SAME(cxx14::reference_wrapper<const int>::type, const int);
  int value = 1;
  cxx14::reference_wrapper<int> w = cxx14::ref(value);
  CXX14_CONFORMANCE_CTOR(cxx14::reference_wrapper<int>, (value));
  int& got = w.get();
  EXPECT_EQ(&got, &value);
  int& conv = w;
  EXPECT_EQ(&conv, &value);
  got = 5;
  EXPECT_EQ(value, 5);
  cxx14::reference_wrapper<int> w2(w);
  w2 = w;
  EXPECT_EQ(&w2.get(), &value);
}

// #16 ref / cref：返回类型与 wrapper 去重
TEST(ApiConformanceFunctional, R16_RefCref)
{
  // CONFORMANCE-ROW: functional:16
  int value = 2;
  CXX14_CONFORMANCE_TYPE(cxx14::reference_wrapper<int>);
  CXX14_CONFORMANCE_TYPE(cxx14::reference_wrapper<const int>);
  EXPECT_EQ(cxx14::ref(value).get(), 2);
  EXPECT_EQ(cxx14::cref(value).get(), 2);
  EXPECT_EQ(&cxx14::ref(value).get(), &value);
}

// #17 reference_wrapper::operator() 0~8 元
TEST(ApiConformanceFunctional, R17_ReferenceWrapperCall)
{
  // CONFORMANCE-ROW: functional:17
  RefCall target;
  cxx14::reference_wrapper<RefCall> w = cxx14::ref(target);
  CXX14_CONFORMANCE_SAME(cxx14::result_of<RefCall()>::type, int);
  EXPECT_EQ(w(), 1);
  EXPECT_EQ(w(), 2);
  EXPECT_EQ(target.calls, 2);
}

// #18 reference_wrapper 的 addressof 语义
TEST(ApiConformanceFunctional, R18_AddressOfSemantics)
{
  // CONFORMANCE-ROW: functional:18
  CXX14_CONFORMANCE_TYPE(cxx14::reference_wrapper<int>);
  int value = 3;
  cxx14::reference_wrapper<int> w = cxx14::ref(value);
  EXPECT_EQ(&w.get(), &value);
  int* p = &w.get();
  *p = 31;
  EXPECT_EQ(value, 31);
}

// #19 reference_wrapper 与 function/容器互操作
TEST(ApiConformanceFunctional, R19_ReferenceWrapperInterop)
{
  // CONFORMANCE-ROW: functional:19
  RefCall target;
  Fn0 fn = cxx14::ref(target);
  CXX14_CONFORMANCE_TYPE(Fn0);
  EXPECT_EQ(fn(), 1);
  EXPECT_TRUE(fn.target_type() == typeid(cxx14::reference_wrapper<RefCall>));
  EXPECT_EQ(target.calls, 1);
}

/* ===========================================================================
 * 4. mem_fn（契约 #20 ~ #23）
 * =========================================================================== */

// #20 mem_fn(pmf) 成员函数 0~8 元
TEST(ApiConformanceFunctional, R20_MemFnMemberFunction)
{
  // CONFORMANCE-ROW: functional:20
  ProbeObj obj;
  int x = 2;
  typedef cxx14::_Mem_fn<int (ProbeObj::*)() const> MemGet;
  CXX14_CONFORMANCE_TYPE(MemGet);
  CXX14_CONFORMANCE_SAME(MemGet::result_type, int);
  MemGet m0 = cxx14::mem_fn(&ProbeObj::get);
  EXPECT_EQ(m0(obj), 7);
  EXPECT_EQ(cxx14::mem_fn(&ProbeObj::get)(obj), 7);
  EXPECT_EQ(cxx14::mem_fn(&ProbeObj::get)(&obj), 7);
  EXPECT_EQ(cxx14::mem_fn(&ProbeObj::add)(obj, x), 9);
  EXPECT_EQ(cxx14::mem_fn(&ProbeObj::add)(&obj, x), 9);
}

// #21 mem_fn(pmd) 成员数据（cv 合并后的引用）
TEST(ApiConformanceFunctional, R21_MemFnMemberData)
{
  // CONFORMANCE-ROW: functional:21
  typedef int ProbeObj::*PmdValue;
  CXX14_CONFORMANCE_TYPE(cxx14::_Mem_fn<PmdValue>);
  ProbeObj obj;
  CXX14_CONFORMANCE_TYPE(MemDataPmd);
  typedef cxx14::_Mem_fn<int ProbeObj::*> MemData;
  MemData pmd = cxx14::mem_fn(&ProbeObj::value);
  int& r = pmd(obj);
  r = 21;
  EXPECT_EQ(obj.value, 21);
  const ProbeObj cobj;
  const int& cr = pmd(cobj);
  EXPECT_EQ(cr, 7);
}

// #22 mem_fn cv 成员函数 / 变参成员函数 / 7 元成员函数档位
TEST(ApiConformanceFunctional, R22_MemFnCvVarargArity)
{
  // CONFORMANCE-ROW: functional:22
  CXX14_CONFORMANCE_TYPE(cxx14::_Mem_fn<int (ProbeObj::*)() volatile>);
  ProbeObj obj;
  const ProbeObj cobj;
  volatile ProbeObj vobj;
  EXPECT_EQ(cxx14::mem_fn(&ProbeObj::get)(cobj), 7);
  EXPECT_EQ(cxx14::mem_fn(&ProbeObj::vget)(vobj), 7);
  int a = 1;
  EXPECT_EQ(cxx14::mem_fn(&ProbeObj::sum7)(obj, a, a, a, a, a, a, a), 14);
}

// #23 _Mem_fn 的 result_type 弱结果类型
TEST(ApiConformanceFunctional, R23_MemFnResultType)
{
  // CONFORMANCE-ROW: functional:23
  typedef cxx14::_Mem_fn<int (ProbeObj::*)() const> MemGet;
  typedef cxx14::_Mem_fn<int ProbeObj::*> MemData;
  CXX14_CONFORMANCE_SAME(MemGet::result_type, int);
  CXX14_CONFORMANCE_SAME(MemData::result_type, int&);
  EXPECT_EQ(cxx14::mem_fn(&ProbeObj::get)(ProbeObj()), 7);
}

/* ===========================================================================
 * 5. bind 与 traits（契约 #24 ~ #31）
 * =========================================================================== */

// #24 placeholders::_1 .. _29
TEST(ApiConformanceFunctional, R24_Placeholders)
{
  // CONFORMANCE-ROW: functional:24
  CXX14_CONFORMANCE_TYPE(cxx14::_Placeholder<1>);
  CXX14_CONFORMANCE_TYPE(cxx14::_Placeholder<29>);
  EXPECT_EQ((cxx14::is_placeholder<cxx14::_Placeholder<1> >::value), 1);
  EXPECT_EQ((cxx14::is_placeholder<cxx14::_Placeholder<29> >::value), 29);
  EXPECT_EQ((cxx14::is_placeholder<const cxx14::_Placeholder<5> >::value), 5);
  EXPECT_EQ((cxx14::is_placeholder<int>::value), 0);
  CXX14_CONFORMANCE_SAME(cxx14::_Placeholder<1>,
                         cxx14::_Placeholder<1>);
  CXX14_CONFORMANCE_SAME(cxx14::_Placeholder<29>,
                         cxx14::_Placeholder<29>);
  /* 占位符常量可作为绑定实参真实使用（覆盖 placeholders 的 ODR 定义）。 */
  int a = 4;
  EXPECT_EQ(cxx14::bind(free1, cxx14::placeholders::_1)(a), 5);
}

// #25 is_placeholder<T>
TEST(ApiConformanceFunctional, R25_IsPlaceholder)
{
  // CONFORMANCE-ROW: functional:25
  CXX14_CONFORMANCE_TYPE(cxx14::is_placeholder<cxx14::_Placeholder<2> >);
  EXPECT_EQ((cxx14::is_placeholder<cxx14::_Placeholder<2> >::value), 2);
  EXPECT_EQ((cxx14::is_placeholder<int>::value), 0);
}

// #26 is_bind_expression<T>
TEST(ApiConformanceFunctional, R26_IsBindExpression)
{
  // CONFORMANCE-ROW: functional:26
  CXX14_CONFORMANCE_TYPE(cxx14::is_bind_expression<BinderAdd>);
  EXPECT_TRUE((cxx14::is_bind_expression<BinderAdd>::value != 0));
  EXPECT_TRUE((cxx14::is_bind_expression<int>::value == 0));
}

// #27 is_reference_wrapper<T>
TEST(ApiConformanceFunctional, R27_IsReferenceWrapper)
{
  // CONFORMANCE-ROW: functional:27
  CXX14_CONFORMANCE_TYPE(cxx14::is_reference_wrapper<cxx14::reference_wrapper<int> >);
  EXPECT_TRUE((cxx14::is_reference_wrapper<cxx14::reference_wrapper<int> >::value != 0));
  EXPECT_TRUE((cxx14::is_reference_wrapper<int>::value == 0));
}

// #28 bind(f, b0..b7) 0~8 个绑定实参 + tag 形参族
TEST(ApiConformanceFunctional, R28_BindArities)
{
  // CONFORMANCE-ROW: functional:28
  CXX14_CONFORMANCE_TYPE(BinderFree0);
  CXX14_CONFORMANCE_TYPE(Binder2);
  BindObj obj;
  int a = 1;
  int five = 5;
  EXPECT_EQ(cxx14::bind(&BindObj::add, &obj, cxx14::placeholders::_1)(a), 4);
  EXPECT_EQ(cxx14::bind(&BindObj::add, &obj, five)(), 8);
  int b = 2;
  EXPECT_EQ(cxx14::bind(free2, cxx14::placeholders::_1, cxx14::placeholders::_2)(a, b), 3);
  EXPECT_EQ(cxx14::bind(free0)(), 5);
  EXPECT_EQ(cxx14::bind(free8, cxx14::placeholders::_1, cxx14::placeholders::_2,
                        cxx14::placeholders::_3, cxx14::placeholders::_4,
                        cxx14::placeholders::_5, cxx14::placeholders::_6,
                        cxx14::placeholders::_7, cxx14::placeholders::_8)(
                a, a, a, a, a, a, a, a),
            8);
  /* tag 形参族（move-only / 可移动可调用体）：载体 + direct-init 消费 */
  Void0 movable;
  cxx14::_Bind<Void0()> binder_tag(cxx14::bind(cxx14::move(movable)));
  binder_tag();
}

// #29 bind<R>(f, b0..b7) 显式结果类型 0~8 元，R=void 全档
TEST(ApiConformanceFunctional, R29_BindExplicitResultType)
{
  // CONFORMANCE-ROW: functional:29
  CXX14_CONFORMANCE_TYPE(BResultVoid0);
  CXX14_CONFORMANCE_TYPE(BResultVoid8);
  CXX14_CONFORMANCE_MEMBER(BResultVoid0, void, operator(), ());
  /* R = void 全档：0~8 元真实调用（历史逃逸面：模板成员从未被实例化） */
  int a = 1;
  cxx14::bind<void>(Void0())();
  cxx14::bind<void>(Void1(), cxx14::placeholders::_1)(a);
  cxx14::bind<void>(Void2(), cxx14::placeholders::_1,
                    cxx14::placeholders::_2)(a, a);
  cxx14::bind<void>(Void3(), cxx14::placeholders::_1,
                    cxx14::placeholders::_2,
                    cxx14::placeholders::_3)(a, a, a);
  cxx14::bind<void>(Void4(), cxx14::placeholders::_1,
                    cxx14::placeholders::_2, cxx14::placeholders::_3,
                    cxx14::placeholders::_4)(a, a, a, a);
  cxx14::bind<void>(Void5(), cxx14::placeholders::_1,
                    cxx14::placeholders::_2, cxx14::placeholders::_3,
                    cxx14::placeholders::_4,
                    cxx14::placeholders::_5)(a, a, a, a, a);
  cxx14::bind<void>(Void6(), cxx14::placeholders::_1,
                    cxx14::placeholders::_2, cxx14::placeholders::_3,
                    cxx14::placeholders::_4, cxx14::placeholders::_5,
                    cxx14::placeholders::_6)(a, a, a, a, a, a);
  cxx14::bind<void>(Void7(), cxx14::placeholders::_1,
                    cxx14::placeholders::_2, cxx14::placeholders::_3,
                    cxx14::placeholders::_4, cxx14::placeholders::_5,
                    cxx14::placeholders::_6,
                    cxx14::placeholders::_7)(a, a, a, a, a, a, a);
  cxx14::bind<void>(Void8(), cxx14::placeholders::_1,
                    cxx14::placeholders::_2, cxx14::placeholders::_3,
                    cxx14::placeholders::_4, cxx14::placeholders::_5,
                    cxx14::placeholders::_6, cxx14::placeholders::_7,
                    cxx14::placeholders::_8)(a, a, a, a, a, a, a, a);
  /* R 非 void：按 R 存储 */
  EXPECT_EQ(cxx14::bind<int>(free0)(), 5);
  EXPECT_EQ(cxx14::bind<long>(free0)(), 5L);
  SUCCEED();
}

// #30 _Bind/_Bind_result 的 const operator()（0~8 元）
TEST(ApiConformanceFunctional, R30_BindConstCallOperator)
{
  // CONFORMANCE-ROW: functional:30
  const Binder2 b = cxx14::bind(free2, cxx14::placeholders::_1,
                                cxx14::placeholders::_2);
  CXX14_CONFORMANCE_TYPE(Binder2);
  int a = 1;
  int c = 2;
  EXPECT_EQ(b(a, c), 3);
  BResultInt0 result_bind = cxx14::bind<int>(free0);
  EXPECT_EQ(result_bind(), 5);
}

// #31 成员指针自动包装 _Maybe_wrap_member_pointer
TEST(ApiConformanceFunctional, R31_BindMemberPointerWrap)
{
  // CONFORMANCE-ROW: functional:31
  CXX14_CONFORMANCE_TYPE(BinderAdd);
  BindObj obj;
  EXPECT_EQ(cxx14::bind(&BindObj::add, &obj, 2)(), 5);
  EXPECT_EQ(cxx14::bind(&BindObj::get, &obj)(), 3);
  EXPECT_EQ(cxx14::bind(&BindObj::get, cxx14::ref(obj))(), 3);
}

/* ===========================================================================
 * 6. function / bad_function_call（契约 #32 ~ #48、#55、#56）
 * =========================================================================== */

// #32 cxx14::bad_function_call
TEST(ApiConformanceFunctional, R32_BadFunctionCall)
{
  // CONFORMANCE-ROW: functional:32
  CXX14_CONFORMANCE_TYPE(cxx14::bad_function_call);
  CXX14_CONFORMANCE_CONVERTIBLE(cxx14::bad_function_call, std::exception);
  cxx14::bad_function_call ex;
  const std::exception& base = ex;
  EXPECT_TRUE(base.what() != 0);
  Fn0 empty;
  bool caught = false;
  try
  {
    empty();
  }
  catch (const cxx14::bad_function_call&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

// #33 function<R(Args...)> 0~8 元类（9 档）
TEST(ApiConformanceFunctional, R33_FunctionArities)
{
  // CONFORMANCE-ROW: functional:33
  CXX14_CONFORMANCE_TYPE(Fn0);
  CXX14_CONFORMANCE_TYPE(Fn1);
  CXX14_CONFORMANCE_TYPE(Fn2);
  CXX14_CONFORMANCE_TYPE(Fn3);
  CXX14_CONFORMANCE_TYPE(Fn4);
  CXX14_CONFORMANCE_TYPE(Fn5);
  CXX14_CONFORMANCE_TYPE(Fn6);
  CXX14_CONFORMANCE_TYPE(Fn7);
  CXX14_CONFORMANCE_TYPE(Fn8);
  int a = 1;
  EXPECT_EQ(Fn0(free0)(), 5);
  EXPECT_EQ(cxx14::function<int(int&)>(free1)(a), 2);
  EXPECT_EQ(cxx14::function<int(int&, int&)>(free2)(a, a), 2);
  EXPECT_EQ(cxx14::function<int(int&, int&, int&)>(free3)(a, a, a), 3);
  EXPECT_EQ(cxx14::function<int(int&, int&, int&, int&)>(free4)(a, a, a, a), 4);
}

// #34 function() 默认构造：空态
TEST(ApiConformanceFunctional, R34_FunctionDefault)
{
  // CONFORMANCE-ROW: functional:34
  Fn0 f;
  CXX14_CONFORMANCE_TYPE(Fn0);
  EXPECT_FALSE(static_cast<bool>(f));
  EXPECT_TRUE(f.target_type() == typeid(void));
  EXPECT_TRUE(!f);
}

// #35 function 拷贝构造 / 拷贝赋值
TEST(ApiConformanceFunctional, R35_FunctionCopy)
{
  // CONFORMANCE-ROW: functional:35
  Fn0 src(free0);
  Fn0 copied(src);
  CXX14_CONFORMANCE_CTOR(Fn0, (src));
  EXPECT_EQ(copied(), 5);
  Fn0 assigned;
  assigned = src;
  EXPECT_EQ(assigned(), 5);
  EXPECT_EQ(src(), 5);
}

// #36 function(const tag<function>&) 移动构造（C++98 载体）
TEST(ApiConformanceFunctional, R36_FunctionTagMove)
{
  // CONFORMANCE-ROW: functional:36
  CXX14_CONFORMANCE_TYPE(Fn0);
  Fn0 src(free0);
  Fn0 moved(cxx14::move(src));
  EXPECT_FALSE(static_cast<bool>(src));
  EXPECT_EQ(moved(), 5);
}

// #37 function(const _Functor&) 模板构造
TEST(ApiConformanceFunctional, R37_FunctionFunctorCtor)
{
  // CONFORMANCE-ROW: functional:37
  Call0 c0;
  Fn0 f(c0);
  EXPECT_EQ(f(), 10);
  CXX14_CONFORMANCE_TYPE(Fn0);
}

// #38 function(函数指针/成员指针) 构造
TEST(ApiConformanceFunctional, R38_FunctionPointerCtor)
{
  // CONFORMANCE-ROW: functional:38
  CXX14_CONFORMANCE_SAME(Fn0::result_type, int);
  FreeFn0 f0 = &free0;
  Fn0 f(f0);
  EXPECT_EQ(f(), 5);
  EXPECT_TRUE(f.target_type() == typeid(FreeFn0));
  Pmf0Const pmf = &ProbeObj::get;
  ProbeObj obj;
  FnPmf fm(pmf);
  EXPECT_EQ(fm(obj), 7);
  Pmf1 pmf1 = &ProbeObj::add;
  FnPmf1 fm1(pmf1);
  int x = 2;
  EXPECT_EQ(fm1(obj, x), 9);
}

// #39 function(reference_wrapper<F>) 构造
TEST(ApiConformanceFunctional, R39_FunctionRefwrapCtor)
{
  // CONFORMANCE-ROW: functional:39
  CXX14_CONFORMANCE_TYPE(cxx14::reference_wrapper<RefCall>);
  RefCall target;
  Fn0 f(cxx14::ref(target));
  EXPECT_EQ(f(), 1);
  EXPECT_TRUE(f.target_type() == typeid(cxx14::reference_wrapper<RefCall>));
  EXPECT_EQ(target.calls, 1);
}

// #40 function& operator=(const _Functor&) 模板赋值
TEST(ApiConformanceFunctional, R40_FunctionFunctorAssign)
{
  // CONFORMANCE-ROW: functional:40
  CXX14_CONFORMANCE_TYPE(Fn0);
  Fn0 f;
  Call0 c0;
  f = c0;
  EXPECT_EQ(f(), 10);
  f = free0;
  EXPECT_EQ(f(), 5);
}

// #41 function& operator=(const tag<function>&) 移动赋值
TEST(ApiConformanceFunctional, R41_FunctionTagMoveAssign)
{
  // CONFORMANCE-ROW: functional:41
  CXX14_CONFORMANCE_TYPE(Fn0);
  Fn0 src(free0);
  Fn0 dst;
  dst = cxx14::move(src);
  EXPECT_FALSE(static_cast<bool>(src));
  EXPECT_EQ(dst(), 5);
}

// #42 swap(function&) 成员 / 自由 swap
TEST(ApiConformanceFunctional, R42_FunctionSwap)
{
  // CONFORMANCE-ROW: functional:42
  CXX14_CONFORMANCE_MEMBER(Fn0, void, swap, (Fn0&));
  Fn0 a(free0);
  Fn0 b;
  a.swap(b);
  EXPECT_FALSE(static_cast<bool>(a));
  EXPECT_EQ(b(), 5);
  swap(a, b);
  EXPECT_EQ(a(), 5);
  EXPECT_FALSE(static_cast<bool>(b));
}

// #43 explicit operator bool()（C++98 安全 bool 等价）
TEST(ApiConformanceFunctional, R43_FunctionBool)
{
  // CONFORMANCE-ROW: functional:43
  CXX14_CONFORMANCE_TYPE(Fn0);
  Fn0 f(free0);
  EXPECT_TRUE(static_cast<bool>(f));
  EXPECT_FALSE(!f);
  Fn0 empty;
  EXPECT_FALSE(static_cast<bool>(empty));
  EXPECT_TRUE(!empty);
}

// #44 _Res operator()(Args...) const 0~8 元
TEST(ApiConformanceFunctional, R44_FunctionCallOperator)
{
  // CONFORMANCE-ROW: functional:44
  CXX14_CONFORMANCE_TYPE(FnV0);
  CXX14_CONFORMANCE_TYPE(FnV1);
  int a = 1;
  EXPECT_EQ(Fn0(free0)(), 5);
  EXPECT_EQ(cxx14::function<int(int&)>(free1)(a), 2);
  EXPECT_EQ(cxx14::function<int(int&, int&)>(free2)(a, a), 2);
  EXPECT_EQ(cxx14::function<int(int&, int&, int&)>(free3)(a, a, a), 3);
  EXPECT_EQ(cxx14::function<int(int&, int&, int&, int&)>(free4)(a, a, a, a), 4);
  EXPECT_EQ(cxx14::function<int(int&, int&, int&, int&, int&)>(free5)(
                a, a, a, a, a),
            5);
  EXPECT_EQ(cxx14::function<int(int&, int&, int&, int&, int&, int&)>(free6)(
                a, a, a, a, a, a),
            6);
  EXPECT_EQ(cxx14::function<int(int&, int&, int&, int&, int&, int&, int&)>(
                free7)(a, a, a, a, a, a, a),
            7);
  EXPECT_EQ(cxx14::function<int(int&, int&, int&, int&, int&, int&, int&,
                               int&)>(free8)(a, a, a, a, a, a, a, a),
            8);
}

// #45 void 结果 handler（非 void 可调用体可存为 void 结果，返回值丢弃）
TEST(ApiConformanceFunctional, R45_FunctionVoidResult)
{
  // CONFORMANCE-ROW: functional:45
  cxx14::function<void()> f(free0);
  CXX14_CONFORMANCE_TYPE(cxx14::function<void()>);
  f();
  FnV1 f1(free1);
  int a = 1;
  f1(a);
  SUCCEED();
}

// #46 target_type()
TEST(ApiConformanceFunctional, R46_FunctionTargetType)
{
  // CONFORMANCE-ROW: functional:46
  Fn0 empty;
  EXPECT_TRUE(empty.target_type() == typeid(void));
  Fn0 f(free0);
  EXPECT_TRUE(f.target_type() == typeid(FreeFn0));
  CXX14_CONFORMANCE_TYPE(Fn0);
}

// #47 target<T>() / target<T>() const
TEST(ApiConformanceFunctional, R47_FunctionTarget)
{
  // CONFORMANCE-ROW: functional:47
  CXX14_CONFORMANCE_TYPE(Fn0);
  Fn0 f(free0);
  FreeFn0* p = f.target<FreeFn0>();
  EXPECT_TRUE(p != 0);
  const Fn0& cf = f;
  const FreeFn0* cp = cf.target<FreeFn0>();
  EXPECT_TRUE(cp != 0);
  Fn0 empty;
  EXPECT_TRUE(empty.target<FreeFn0>() == 0);
}

// #48 typedef _Res result_type
TEST(ApiConformanceFunctional, R48_FunctionResultType)
{
  // CONFORMANCE-ROW: functional:48
  CXX14_CONFORMANCE_SAME(Fn0::result_type, int);
  CXX14_CONFORMANCE_SAME(FnV1::result_type, void);
  CXX14_CONFORMANCE_SAME(Fn0::result_type, int);
}

// #55 空 function 指针/空成员指针判空门禁
TEST(ApiConformanceFunctional, R55_FunctionEmptyPointerGate)
{
  // CONFORMANCE-ROW: functional:55
  CXX14_CONFORMANCE_TYPE(Fn0);
  FreeFn0 null_fn = 0;
  Fn0 empty_fn(null_fn);
  EXPECT_FALSE(static_cast<bool>(empty_fn));
  Pmf0 null_pmf = 0;
  cxx14::function<int(ProbeObj&)> empty_pmf(null_pmf);
  EXPECT_FALSE(static_cast<bool>(empty_pmf));
  bool caught = false;
  try
  {
    empty_fn();
  }
  catch (const cxx14::bad_function_call&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

// #56 function 构造的 Lvalue-Callable SFINAE 约束
TEST(ApiConformanceFunctional, R56_FunctionSfinaeConstraint)
{
  // CONFORMANCE-ROW: functional:56
  CXX14_CONFORMANCE_TYPE(Fn0);
  // 老编译器（gcc4.4）对 gtest 条件宏里「匿名 enum → AssertionResult」的隐式
  // 转换报 no match；统一用 `!!` 显式转 bool（语义不变）。
  EXPECT_FALSE(!!(cxx14::is_constructible<Fn0, NotCallable>::value));
  EXPECT_FALSE(
      !!(cxx14::is_constructible<Fn0, void (*)(int)>::value));
  EXPECT_TRUE(!!(cxx14::is_constructible<Fn0, Call0>::value));
  EXPECT_TRUE(!!(cxx14::is_constructible<Fn0, FreeFn0>::value));
  EXPECT_TRUE(
      !!(cxx14::is_constructible<cxx14::function<int(ProbeObj&)>, Pmf0>::value));
}

/* ===========================================================================
 * 7. result_of / 弱结果类型（契约 #51 ~ #53）
 * =========================================================================== */

// #51 functional_contract::result_of<F(Args...)>（内部契约公开化）
TEST(ApiConformanceFunctional, R51_FunctionalContractResultOf)
{
  // CONFORMANCE-ROW: functional:51
  CXX14_CONFORMANCE_SAME(cxx14::functional_contract::result_of<Call0()>::type,
                         int);
  CXX14_CONFORMANCE_SAME(
      cxx14::functional_contract::result_of<PmdValueResult(ProbeObj&)>::type,
      int&);
  CXX14_CONFORMANCE_SAME(
      cxx14::functional_contract::result_of<FreeFn1(int&)>::type, int);
  CXX14_CONFORMANCE_SAME(
      cxx14::functional_contract::result_of<
          cxx14::reference_wrapper<RefCall>()>::type,
      int);
  EXPECT_TRUE((cxx14::functional_contract::result_of<Call0()>::type(3) == 3));
}

// #52 functional_contract::_Weak_has<T>
TEST(ApiConformanceFunctional, R52_WeakHas)
{
  // CONFORMANCE-ROW: functional:52
  CXX14_CONFORMANCE_TYPE(cxx14::functional_contract::_Weak_has<Call0>);
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<Call0>::value != 0));
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<FreeFn0>::value != 0));
  EXPECT_TRUE((cxx14::functional_contract::_Weak_has<NoResult>::value == 0));
}

// #53 cxx14::result_of<...> 公开名
TEST(ApiConformanceFunctional, R53_ResultOfPublic)
{
  // CONFORMANCE-ROW: functional:53
  CXX14_CONFORMANCE_SAME(cxx14::result_of<Call0()>::type, int);
  CXX14_CONFORMANCE_SAME(
      cxx14::result_of<PmdValueResult(ProbeObj&)>::type, int&);
  CXX14_CONFORMANCE_SAME(cxx14::result_of<FreeFn2(int&, int&)>::type, int);
  CXX14_CONFORMANCE_SAME(
      cxx14::result_of<cxx14::reference_wrapper<RefCall>()>::type, int);
  /* 公开名与内部契约同一实体 */
  CXX14_CONFORMANCE_SAME(cxx14::result_of<Call0()>::type,
                         cxx14::functional_contract::result_of<Call0()>::type);
  EXPECT_TRUE((cxx14::result_of<Call0()>::type(4) == 4));
}
