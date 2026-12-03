// ===========================================================================
// functional_bugfix_test.cpp —— functional 缺陷修复回归（task-34）
//
// 对 reports/functional.md 中定位的 12 个功能缺陷 + 复合缺陷 COMPOSITE-002
// 逐条固化为回归用例（细节见 reports/fix_functional.md）：
//   BUG-FUNCTIONAL-001 P1  void 结果 handler 缺失：返回值被丢弃的 function 构造；
//   BUG-FUNCTIONAL-002 P1  成员指针（函数/数据）与 reference_wrapper 的 handler
//                          缺失（含 target_type 语义）；
//   BUG-FUNCTIONAL-003 P1  空 function 调用应按标准抛 bad_function_call，
//                          而非存空函数指针后调用 NULL（SEGV）；
//   BUG-FUNCTIONAL-004 P1  function 形参按值（_Fn_arg）而非 A&，右值实参可用；
//   BUG-FUNCTIONAL-005 P2  临时 reference_wrapper 作为 mem_fn/invoke 对象；
//   BUG-FUNCTIONAL-006 P2  const 对象/const 指针访问成员数据应得 const R&；
//   BUG-FUNCTIONAL-007 P2  变参成员函数 R (C::*)(A..., ...) 的 invoke/mem_fn；
//   BUG-FUNCTIONAL-008 P2  bind() 绑定实参 decay（数组退化指针、函数退化指针）；
//   BUG-FUNCTIONAL-009 P2  bind(&C::m, _1) 的弱结果类型应为 R&（非 void）；
//   BUG-FUNCTIONAL-010 P2  bind 结果对象的 const operator()；
//   BUG-FUNCTIONAL-011 P2  bind<R>(f, ...)（TR1 显式结果类型重载）；
//   BUG-FUNCTIONAL-012 P2  _M_manager switch 缺 default（-fno-rtti + -Wswitch）；
//   BUG-COMPOSITE-002 P1   mem_fn/bind 对 shared_ptr 对象走 INVOKE 解引用。
// 说明：C++98 无 decltype/完美转发/auto，断言尽量不依赖内省；调用实参仍按
// 左值引用传递（invoke/mem_fn/bind 的 C++98 文档化边界），右值实参只用于
// 已验证的 function 调用（BUG-004）。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstdarg>
#include <cstring>
#include <typeinfo>

namespace ph = cxx14::placeholders;

namespace
{

// ---------------------------------------------------------------------------
// 基础类型与工具
// ---------------------------------------------------------------------------
struct Widget
{
  int v;
  Widget() : v(0) {}
  explicit Widget(int x) : v(x) {}
  int get() const { return v; }
  int add(int d) { v += d; return v; }
  int sum(int n, ...)
  {
    va_list ap;
    va_start(ap, n);
    int s = 0;
    for (int i = 0; i < n; ++i)
      s += va_arg(ap, int);
    va_end(ap);
    return s;
  }
};

static int inc1(int x) { return x + 1; }
static int add2(int a, int b) { return a + b; }
static int sub2(int a, int b) { return a - b; }
static int char_len(const char* s) { return (int)std::strlen(s); }

// 返回 int 的 0 元可调用体：用于 function<void()>（BUG-001）。
struct Ret0
{
  typedef int result_type;
  int operator()() const { return 7; }
};

// 返回 int 的 1 元可调用体：用于 function<void(int)>（BUG-001）。
struct Ret1
{
  typedef int result_type;
  int operator()(int x) const { return x * 2; }
};

// 返回 int 的 8 元可调用体：用于 function<void(8 元)>（BUG-001）。
struct Ret8
{
  typedef int result_type;
  int operator()(int x1, int, int, int, int, int, int, int) const { return x1; }
};

// R2：mem_fn 右值/临时量实参回归用的类型。
struct R2Node
{
  int v;
  explicit R2Node(int x) : v(x) {}
  int getc() const { return v; }
  int addc(int d) const { return v + d; }
  void bump(int d) { v += d; }
  void incr(int& r) { v += r; ++r; }
  int sum(int n, ...)
  {
    va_list ap;
    va_start(ap, n);
    int s = 0;
    for (int i = 0; i < n; ++i)
      s += va_arg(ap, int);
    va_end(ap);
    return s;
  }
};

// 无 result_type 的函数对象：经 std::ref 构造 function 不应依赖它（BUG-002）。
struct NoResult
{
  int operator()(int x) const { return x + 1; }
};

// 返回引用类型判别：实参为 int& 时选 int& 版本（返回 0），
// 为 const int& 时选 const 版本（返回 1）。用于 BUG-006。
int pick_ref(int&) { return 0; }
int pick_ref(const int&) { return 1; }

// 以 const 绑定对象调用（C++98 无法书写 bind 结果类型，用模板承接）：
// 若 _Bind 缺 const operator()，实例化即编译失败（BUG-010）。
template <typename _Bind>
int call_const0(const _Bind& b)
{
  return b();
}

template <typename _Bind, typename _A1>
int call_const1(const _Bind& b, _A1& a1)
{
  return b(a1);
}

template <typename _Bind, typename _A1, typename _A2>
int call_const2(const _Bind& b, _A1& a1, _A2& a2)
{
  return b(a1, a2);
}

} // namespace

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-001（P1）：void 结果 handler —— 返回值可丢弃
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, VoidResultHandler)
{
  // 有 result_type、返回 int 的 0 元函数对象 -> function<void()>
  cxx14::function<void()> f0 = Ret0();
  EXPECT_TRUE(!!f0);
  f0();

  // 返回 int 的函数指针 -> function<void(int)>
  cxx14::function<void(int)> f1 = &inc1;
  EXPECT_TRUE(!!f1);
  f1(3);

  // function<void(int)> 存储返回非 void 的可调用体
  Ret1 r1;
  cxx14::function<void(int)> f2 = r1;
  f2(4);

  // function<int()> -> function<void()>（标准允许，返回值丢弃）
  cxx14::function<int()> inner = Ret0();
  cxx14::function<void()> f3 = inner;
  EXPECT_TRUE(!!f3);
  f3();

  // void 结果 8 元档位
  Ret8 r8;
  cxx14::function<void(int, int, int, int, int, int, int, int)> f8 = r8;
  int a = 1;
  f8(a, a, a, a, a, a, a, a);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-002（P1）：成员函数/成员数据指针、reference_wrapper handler
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, MemberPointerAndReferenceWrapperHandlers)
{
  Widget w(10);

  // 成员数据指针：function<R(对象)>
  cxx14::function<int(Widget&)> fm = &Widget::v;
  EXPECT_EQ(fm(w), 10);

  // 成员数据指针返回引用：可写回对象
  cxx14::function<int&(Widget&)> fmr = &Widget::v;
  fmr(w) = 42;
  EXPECT_EQ(w.v, 42);

  // 成员函数指针：非 const / const / 带实参
  cxx14::function<int(Widget&, int)> ff = &Widget::add;
  EXPECT_EQ(ff(w, 5), 47);
  cxx14::function<int(const Widget&)> fc = &Widget::get;
  EXPECT_EQ(fc(w), 47);

  // target_type()/target() 与 std 一致：目标类型报告成员指针本身
  EXPECT_TRUE(fm.target_type() == typeid(int Widget::*));
  EXPECT_TRUE(fm.target<int Widget::*>() != 0);
  EXPECT_TRUE(ff.target_type() == typeid(int (Widget::*)(int)));

  // reference_wrapper：被包裹对象即使没有 result_type 也应能构造并调用
  NoResult nr;
  cxx14::function<int(int)> fr = cxx14::ref(nr);
  EXPECT_EQ(fr(5), 6);

  // 经 ref 绑定后原对象可见副作用（引用语义，不是拷贝）
  Widget w2(1);
  cxx14::reference_wrapper<Widget> wr = cxx14::ref(w2);
  cxx14::function<int(int)> fadd = cxx14::bind(&Widget::add, wr, ph::_1);
  int d = 4;
  EXPECT_EQ(fadd(d), 5);
  EXPECT_EQ(w2.v, 5);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-003（P1）：空 function 调用 -> bad_function_call（不 SEGV）
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, EmptyFunctionThrowsBadFunctionCall)
{
  // 默认构造
  cxx14::function<int(int)> f;
  EXPECT_FALSE(!!f);
  EXPECT_THROW(f(1), cxx14::bad_function_call);

  // 空函数指针构造：应为空（不是存空指针后调用 NULL）
  int (*null_fn)(int) = 0;
  cxx14::function<long(int)> f2 = null_fn;
  EXPECT_FALSE(!!f2);
  int a = 1;
  EXPECT_THROW(f2(a), cxx14::bad_function_call);

  // 空成员函数指针同理
  int (Widget::*null_mf)(int) = 0;
  cxx14::function<int(Widget&, int)> f3 = null_mf;
  EXPECT_FALSE(!!f3);
  Widget w(1);
  EXPECT_THROW(f3(w, 2), cxx14::bad_function_call);

  // 赋值空指针清空原有目标
  cxx14::function<int(int)> f4 = &inc1;
  EXPECT_TRUE(!!f4);
  f4 = null_fn;
  EXPECT_FALSE(!!f4);
  EXPECT_THROW(f4(1), cxx14::bad_function_call);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-004（P1）：function 形参按值，右值实参可用
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, FunctionArgumentsByValue)
{
  cxx14::function<int(int)> f = &inc1;
  EXPECT_EQ(f(1), 2);      // 字面量（右值）实参
  EXPECT_EQ(f(2 + 3), 6);  // 表达式（右值）实参

  int v = 5;
  EXPECT_EQ(f(v), 6);      // 左值实参

  cxx14::function<int(int, int)> g = &add2;
  EXPECT_EQ(g(3, 4), 7);   // 多个右值
  int a = 5;
  int b = 6;
  EXPECT_EQ(g(a, b), 11);  // 多个左值

  cxx14::function<long(const char*)> h = &char_len;
  EXPECT_EQ(h("hello"), 5);

  cxx14::function<int(int)> fi = Ret1();
  EXPECT_EQ(fi(9), 18);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-005（P2）：临时 reference_wrapper 作为对象
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, TemporaryReferenceWrapperObject)
{
  Widget w(3);

  // mem_fn 成员函数 / 成员数据 + 临时 wrapper
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(cxx14::ref(w)), 3);
  EXPECT_EQ(cxx14::mem_fn(&Widget::v)(cxx14::ref(w)), 3);

  // invoke 临时 wrapper（成员函数 / 成员数据）
  EXPECT_EQ(cxx14::invoke(&Widget::get, cxx14::ref(w)), 3);
  int& mv = cxx14::invoke(&Widget::v, cxx14::ref(w));
  EXPECT_EQ(mv, 3);

  // bind + 临时 wrapper 作为绑定实参
  int d = 2;
  cxx14::function<int(int)> f =
      cxx14::bind(&Widget::add, cxx14::ref(w), ph::_1);
  EXPECT_EQ(f(d), 5);
  EXPECT_EQ(w.v, 5);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-006（P2）：const 对象/const 指针访问成员数据 -> const R&
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, ConstObjectMemberData)
{
  Widget w(8);
  const Widget& cw = w;
  const Widget* pcw = &w;

  // 返回类型为 const int&（const 引用只能绑定 const 版本重载）
  EXPECT_EQ(pick_ref(cxx14::invoke(&Widget::v, cw)), 1);
  EXPECT_EQ(pick_ref(cxx14::invoke(&Widget::v, pcw)), 1);

  // 非 const 对象仍是 int&
  EXPECT_EQ(pick_ref(cxx14::invoke(&Widget::v, w)), 0);
  EXPECT_EQ(pick_ref(cxx14::invoke(&Widget::v, &w)), 0);

  // mem_fn 数据分支同样 const 感知
  EXPECT_EQ(pick_ref(cxx14::mem_fn(&Widget::v)(cw)), 1);
  EXPECT_EQ(pick_ref(cxx14::mem_fn(&Widget::v)(pcw)), 1);
  EXPECT_EQ(pick_ref(cxx14::mem_fn(&Widget::v)(w)), 0);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-007（P2）：变参成员函数
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, VarargMemberFunction)
{
  Widget w(0);
  int a = 3;
  int b = 4;
  int n = 2;

  EXPECT_EQ(cxx14::mem_fn(&Widget::sum)(w, n, a, b), 7);
  EXPECT_EQ(cxx14::invoke(&Widget::sum, w, n, a, b), 7);

  // 变参成员函数经 bind 绑定（目标 = mem_fn 结果）
  cxx14::function<int(int, int)> fs =
      cxx14::bind(cxx14::mem_fn(&Widget::sum), &w, 2, ph::_1, ph::_2);
  int x = 5;
  int y = 6;
  EXPECT_EQ(fs(x, y), 11);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-008（P2）：bind 绑定实参 decay
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, BindBoundArgumentDecay)
{
  // 字符串字面量（const char[N]）decay 为 const char* 再按值存
  EXPECT_EQ(cxx14::bind(&char_len, "hello")(), 5);

  // 函数名 decay 为函数指针
  EXPECT_EQ(cxx14::bind(&add2, 1, 2)(), 3);

  // 指针绑定后存入 function 拷贝仍有效
  cxx14::function<int()> f = cxx14::bind(&char_len, "abcdef");
  EXPECT_EQ(f(), 6);
  cxx14::function<int()> g = f;
  EXPECT_EQ(g(), 6);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-009（P2）：bind(&C::m, _1) 的弱结果类型为 R&
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, BindMemberDataResultType)
{
  Widget w(1);

  // 占位符绑成员数据：返回 int&，可写回对象
  int& r = cxx14::bind(&Widget::v, ph::_1)(w);
  EXPECT_EQ(r, 1);
  r = 99;
  EXPECT_EQ(w.v, 99);

  // 绑定结果放入 function<int&(Widget&)> 也应可用
  cxx14::function<int&(Widget&)> f = cxx14::bind(&Widget::v, ph::_1);
  f(w) = 123;
  EXPECT_EQ(w.v, 123);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-010（P2）：bind 结果对象的 const operator()
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, ConstBindObjectCallable)
{
  Widget w(10);
  int d = 5;

  // 无占位符
  EXPECT_EQ(call_const0(cxx14::bind(&add2, 1, 2)), 3);

  // 带占位符：const 对象调用时实参仍转发给目标
  EXPECT_EQ(call_const1(cxx14::bind(&inc1, ph::_1), d), 6);
  EXPECT_EQ(call_const2(cxx14::bind(&sub2, ph::_1, ph::_2), d, d), 0);

  // 成员函数 + const 绑定对象
  int r = call_const0(cxx14::bind(&Widget::add, &w, d));
  EXPECT_EQ(r, 15);
  EXPECT_EQ(w.v, 15);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-011（P2）：bind<R>(f, ...) 显式结果类型重载
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, BindResultOverload)
{
  int a = 3;
  EXPECT_EQ(cxx14::bind<int>(&add2, ph::_1, 2)(a), 5);

  // 显式结果类型：目标返回类型可转换为 R
  EXPECT_EQ(cxx14::bind<long>(&add2, ph::_1, 2)(a), 5L);

  // 与成员函数指针组合
  Widget w(1);
  int d = 4;
  EXPECT_EQ(cxx14::bind<int>(&Widget::add, &w, ph::_1)(d), 5);
}

// ---------------------------------------------------------------------------
// BUG-COMPOSITE-002（P1）：mem_fn/bind 支持 shared_ptr 对象（INVOKE 解引用）
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, SharedPtrObjectInvoke)
{
  cxx14::shared_ptr<Widget> pw(new Widget(10));

  // mem_fn：成员函数 / 成员数据
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(pw), 10);
  int d = 5;
  EXPECT_EQ(cxx14::mem_fn(&Widget::add)(pw, d), 15);
  EXPECT_EQ(cxx14::mem_fn(&Widget::v)(pw), 15);

  // invoke 直接调用
  EXPECT_EQ(cxx14::invoke(&Widget::get, pw), 15);

  // bind 绑定 shared_ptr 对象
  cxx14::function<int()> f = cxx14::bind(&Widget::get, pw);
  EXPECT_EQ(f(), 15);
  cxx14::function<int(int)> g = cxx14::bind(&Widget::add, pw, ph::_1);
  int e = 1;
  EXPECT_EQ(g(e), 16);

  // shared_ptr 指向 const 对象：const 成员函数可调用
  cxx14::shared_ptr<const Widget> cpw(new Widget(30));
  EXPECT_EQ(cxx14::mem_fn(&Widget::get)(cpw), 30);
}

// ---------------------------------------------------------------------------
// BUG-FUNCTIONAL-012（P2）：_Function_base::_Base_manager::_M_manager 的
// switch 必须覆盖全部 _Manager_operation（-fno-rtti 下 __get_type_info 分支
// 被编译掉时不得触发 -Wswitch）；本用例在常规构建下验证拷贝/析构/交换路径，
// -fno-rtti 编译门禁由编译矩阵覆盖。
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, FunctionManagerOperations)
{
  Widget w(2);
  cxx14::function<int(Widget&)> f = &Widget::v;
  cxx14::function<int(Widget&)> g = f; // __clone_functor 路径
  EXPECT_TRUE(!!g);
  EXPECT_EQ(g(w), 2);
  f = &Widget::get;                    // __destroy_functor + __clone_functor
  Widget w2(3);
  EXPECT_EQ(f(w2), 3);

  f = &Widget::v;                      // 成员数据指针目标
  EXPECT_EQ(f(w), 2);
}

// ---------------------------------------------------------------------------
// R2（复合验证残留）：mem_fn 的右值/临时量实参
// C++14 std::mem_fn 的 operator() 用转发引用接收实参，右值/临时量合法；
// 修复前 cxx14 只有 `_A&` 形参（`mem_fn(&C::m)(sp, 5)`、`mem_fn(&C::add)(C(), 2)`
// 硬错）。修复：补 `const _A&` 重载族；非 const 左值仍走 `_A&` 重载保持引用
// 语义；目标形参为非 const 左值引用时，右值/const 左值实参仍硬错（与 C++14 一致）。
// 已知 C++98 边界：非 const 成员函数作用于**临时对象**仍是硬错（std C++14 允许；
// C++98 无法在重载决议区分 const 左值与右值对象，若强行支持会误接受 const
// 对象修改，见 reports/fix-composite-residual-functional.md）。
// ---------------------------------------------------------------------------
TEST(FunctionalBugfix, MemFnRvalueArguments)
{
  // 临时对象 + 右值实参（const 成员函数）
  EXPECT_EQ(cxx14::mem_fn(&R2Node::addc)(R2Node(5), 2), 7);
  // 临时对象 + 左值实参（const 成员函数）
  int d = 3;
  EXPECT_EQ(cxx14::mem_fn(&R2Node::addc)(R2Node(5), d), 8);
  // 临时对象 + 成员数据
  EXPECT_EQ(cxx14::mem_fn(&R2Node::v)(R2Node(9)), 9);
  // 非 const 对象 + 右值实参
  {
    R2Node n(1);
    cxx14::mem_fn(&R2Node::bump)(n, 5);
    EXPECT_EQ(n.v, 6);
  }
  // 非 const 左值实参仍走 `_A&` 重载：引用语义不变（形参为 int& 时改的是调用方变量）
  {
    R2Node n(1);
    int r = 2;
    cxx14::mem_fn(&R2Node::incr)(n, r);
    EXPECT_EQ(n.v, 3);
    EXPECT_EQ(r, 3);
  }
  // 指针对象 + 右值实参
  {
    R2Node n(4);
    EXPECT_EQ(cxx14::mem_fn(&R2Node::addc)(&n, 2), 6);
  }
  // reference_wrapper + 右值实参（含临时 wrapper）
  {
    R2Node n(4);
    EXPECT_EQ(cxx14::mem_fn(&R2Node::addc)(cxx14::ref(n), 2), 6);
  }
  // const 左值对象 + const 左值实参（const 引用形参）
  {
    const R2Node n(10);
    const int cd = 2;
    EXPECT_EQ(cxx14::mem_fn(&R2Node::addc)(n, cd), 12);
  }
  // 变参成员函数 + 右值实参
  {
    R2Node n(0);
    EXPECT_EQ(cxx14::mem_fn(&R2Node::sum)(n, 2, 3, 4), 7);
  }
  // shared_ptr 对象 + 右值实参（c28 / rv09b V_C 场景）
  {
    cxx14::shared_ptr<R2Node> sp(new R2Node(1));
    cxx14::mem_fn(&R2Node::bump)(sp, 5);
    EXPECT_EQ(sp->v, 6);
  }
  // 临时对象经 bind 进入 function
  {
    cxx14::function<int()> f = cxx14::bind(cxx14::mem_fn(&R2Node::getc), R2Node(8));
    EXPECT_EQ(f(), 8);
  }
}
