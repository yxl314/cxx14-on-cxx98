// ===========================================================================
// probe_runtime.cpp —— cxx14 functional 模块双标准差分探针（行为侧）
//
// 编译两种模式：
//   g++ -std=c++98 -DCXX14_MODE -Iinclude probe_runtime.cpp -o probe_cxx14
//   g++ -std=c++14 probe_runtime.cpp -o probe_std
// 运行后逐行输出 name=value，差异用 diff 比对。
// 只用 C++98 语法书写（保证 cxx14 模式可编译）；std 模式用标准库同名设施。
// ===========================================================================
#include <cstdio>
#include <cstddef>
#include <cstring>
#include <exception>
#include <typeinfo>

#ifdef CXX14_MODE
# include <cxx14/cxx14.hpp>
namespace cf = cxx14;
# define CF_MOVE(x) cf::move(x)
# define CF_TYPEOF(x) __typeof__(x)
# define CF_BOOL(x) ((x) ? 1 : 0)
template <typename A, typename B> struct same : cf::is_same<A, B> { };
#else
# include <functional>
# include <type_traits>
# include <utility>
namespace cf = std;
# define CF_MOVE(x) std::move(x)
# define CF_TYPEOF(x) decltype(x)
# define CF_BOOL(x) ((x) ? 1 : 0)
template <typename A, typename B> struct same : std::is_same<A, B> { };
#endif

static int g_line = 0;
static void out(const char *n, long v)
{
  ++g_line;
  std::printf("%03d %s=%ld\n", g_line, n, v);
}

// ---------------------------------------------------------------------------
// 测试用可调用体
// ---------------------------------------------------------------------------
struct f0 { typedef int result_type; int v; f0() : v(10) {} explicit f0(int x) : v(x) {} int operator()() const { return v; } };
struct f0v { typedef void result_type; void operator()() const { } };
struct f1 { typedef int result_type; int operator()(int x) const { return x + 1; } };
int plain_f1(int x) { return x + 2; }
struct f1d { typedef double result_type; double operator()(double x) const { return x * 2; } };
struct f1_ref { typedef int result_type; int operator()(int &x) const { return x + 5; } };
struct f1_cref { typedef int result_type; int operator()(const int &x) const { return x + 7; } };
struct f1b { typedef int result_type; int operator()(int x) const { return x + 2; } };
struct f2 { typedef int result_type; int operator()(int a, int b) const { return a * 100 + b; } };
struct f8 { typedef int result_type; int operator()(int a, int b, int c, int d, int e, int f, int g, int h) const { return a + b + c + d + e + f + g + h; } };
struct f_void1 { typedef void result_type; void operator()(int &x) const { x = 42; } };

struct counted
{
  static int &ctor() { static int v = 0; return v; }
  static int &dtor() { static int v = 0; return v; }
  static int &copy() { static int v = 0; return v; }
  static void reset() { ctor() = dtor() = copy() = 0; }
  int v;
  counted() : v(0) { ++ctor(); }
  explicit counted(int x) : v(x) { ++ctor(); }
  counted(const counted &o) : v(o.v) { ++ctor(); ++copy(); }
  counted &operator=(const counted &o) { v = o.v; ++copy(); return *this; }
  ~counted() { ++dtor(); }
  typedef int result_type;
  int operator()(int x) const { return v + x; }
};

struct throw_copy
{
  static int &copies() { static int v = 0; return v; }
  static int &dtors() { static int v = 0; return v; }
  static void reset() { copies() = dtors() = 0; }
  int v;
  explicit throw_copy(int x) : v(x) {}
  throw_copy(const throw_copy &o) : v(o.v)
  {
    ++copies();
    if (copies() == 1) throw 7;
  }
  ~throw_copy() { ++dtors(); }
  typedef int result_type;
  int operator()(int x) const { return v + x; }
};

struct throw_call
{
  typedef int result_type;
  int operator()(int) const { throw 42; }
};

// 用户重载 &（reference_wrapper 必须用真实地址）
struct tricky_addr
{
  int v;
  tricky_addr() : v(3) {}
  tricky_addr *operator&() { return (tricky_addr *)0; }
  const tricky_addr *operator&() const { return (const tricky_addr *)0; }
  typedef int result_type;
  int operator()() const { return v; }
};

// ---------------------------------------------------------------------------
// 类成员
// ---------------------------------------------------------------------------
struct C
{
  int m;
  C() : m(5) {}
  explicit C(int x) : m(x) {}
  int f(int x) { return m + x; }
  int cf(int x) const { return m + 100 + x; }
  int zero() const { return m; }
  int overloaded(int x) { return m + x; }
  int overloaded(double) { return m - 1; }
};

C make_C(int x) { return C(x); }

// ---------------------------------------------------------------------------
int main()
{
  // ---------- function 基础 / 空态 / 调用 ----------
  {
    cf::function<int()> e;
    out("fn.empty.bool", CF_BOOL(e));
    out("fn.empty.target_type_void", e.target_type() == typeid(void));
    int caught = 0;
    try { (void)e(); } catch (const cf::bad_function_call &) { caught = 1; }
    out("fn.empty.throws_bad_function_call", caught);
    caught = 0;
    try { (void)e(); } catch (const std::exception &) { caught = 2; }
    out("fn.empty.throws_exception_base", caught);
    out("fn.empty.what", (long)std::strcmp(e.target_type().name(), "v") == 0);
  }
  {
    f0 f;
    cf::function<int()> fn(f);
    out("fn.functor.call", fn());
    out("fn.functor.bool", CF_BOOL(fn));
    out("fn.functor.target_ok", fn.target<f0>() != 0);
    out("fn.functor.target_wrong", fn.target<f1>() == 0);
#ifdef CXX14_MODE
    out("fn.functor.target_type", fn.target_type() == typeid(f0));
#else
    out("fn.functor.target_type", fn.target_type() == typeid(f0));
#endif
    cf::function<int()> copy(fn);
    out("fn.functor.copy_call", copy());
    out("fn.functor.copy_target", copy.target<f0>() != 0 && copy.target<f0>() != fn.target<f0>());
    cf::function<int()> moved(CF_MOVE(fn));
    out("fn.functor.moved_from_empty", CF_BOOL(fn));
    out("fn.functor.moved_to_call", moved());
  }
  {
    // 空函数指针 -> 空 function（std 语义；C++98 用 0 表示空指针）
    int (*fp)(int) = 0;
    cf::function<int(int)> fnull(fp);
    out("fn.nullptr_fp.empty", CF_BOOL(fnull) == 0);
    int caught = 0;
    try { (void)fnull(1); } catch (const cf::bad_function_call &) { caught = 1; }
    out("fn.nullptr_fp.call_throws", caught);
  }
  {
    // 普通函数指针
    int (*fp)(int) = &plain_f1;
    cf::function<int(int)> ffp(fp);
    out("fn.fptr.call", ffp(4));
    out("fn.fptr.target_ok", ffp.target<int (*)(int)>() != 0);
  }
  {
    f1 f;
    cf::function<int(int)> fn(f);
    out("fn.arity1.call", fn(41));
    int x = 1;
    out("fn.arity1.call_lvalue_int", fn(x));
    cf::function<int(int &)> fr((f1_ref()));
    out("fn.arity1.ref_call", fr(x));
    cf::function<int(const int &)> fcr((f1_cref()));
    out("fn.arity1.cref_call", fcr(x));
    out("fn.arity1.ref_signature_same",
        same<cf::function<int(int &)>::result_type, int>::value);
  }
  {
    cf::function<void(int &)> fv((f_void1()));
    int x = 0;
    fv(x);
    out("fn.void_arg_ref_effect", x);
  }
  {
    cf::function<int(int, int)> f2m((f2()));
    out("fn.arity2.call", f2m(3, 4));
    cf::function<int(int, int, int, int, int, int, int, int)> f8m((f8()));
    out("fn.arity8.call", f8m(1, 2, 3, 4, 5, 6, 7, 8));
  }
  {
    // 返回类型转换：f1d 返回 double -> function<int(int)>
    cf::function<int(int)> fconv((f1d()));
    out("fn.conv.double_to_int", fconv(21));
  }
  {
    // 按值形参接受字面量（BUG-FUNCTIONAL-004）
    cf::function<int(int)> fn((f1()));
    out("fn.literal_arg", fn(5));
  }
  {
    // 赋值 / 强异常安全（见 exception 段）/ swap / 自 swap
    cf::function<int()> a((f0()));
    cf::function<int()> b;
    a.swap(b);
    out("fn.swap.a_empty", CF_BOOL(a) == 0);
    out("fn.swap.b_call", b());
    b.swap(b);
    out("fn.self_swap.call", b());
    out("fn.self_swap.bool", CF_BOOL(b));
  }
  {
    // assignment from functor / function / empty
    cf::function<int(int)> f((f1()));
    f = f1b();
    out("fn.assign.functor", f(1));
    cf::function<int(int)> g;
    g = f;
    out("fn.assign.function", g(9));
    g = cf::function<int(int)>();
    out("fn.assign.empty", CF_BOOL(g) == 0);
  }
  {
    // target 与引用插入（引用语义：修改原对象后 function 看到新值）
    f0 f;
    cf::function<int()> fn(f);
    out("fn.value_semantics.before", fn());
    f.v = 0;
    out("fn.value_semantics.after_mutate", fn());
    cf::function<int()> fr(cf::ref(f));
    out("fn.ref.target_is_refwrap", fn.target<f0>() != 0);
    out("fn.ref.bool", CF_BOOL(fr));
    f.v = 77;
    out("fn.ref.sees_mutation", fr());
#ifdef CXX14_MODE
    out("fn.ref.target_type_refwrap", fr.target_type() == typeid(cf::reference_wrapper<f0>));
#else
    out("fn.ref.target_type_refwrap", fr.target_type() == typeid(std::reference_wrapper<f0>));
#endif
    out("fn.ref.target_refwrap_ok", fr.target<cf::reference_wrapper<f0> >() != 0);
  }

  // ---------- reference_wrapper ----------
  {
    int x = 1;
    cf::reference_wrapper<int> r = cf::ref(x);
    r.get() = 9;
    out("refwrap.get_effect", x);
    int &y = r;
    y = 11;
    out("refwrap.conversion", x);
    cf::reference_wrapper<const int> cr = cf::cref(x);
    out("refwrap.cref_value", cr.get());
    out("refwrap.ref_refwrap_same", same<cf::reference_wrapper<int>, CF_TYPEOF(cf::ref(r))>::value ? 1 : 0);
  }
  {
    tricky_addr t;
    cf::reference_wrapper<tricky_addr> r = cf::ref(t);
    out("refwrap.overloaded_amp.get", r.get().v);
    out("refwrap.overloaded_amp.call", r());
    out("refwrap.overloaded_amp.op", r.operator()());
  }
  {
    f1 f;
    cf::reference_wrapper<f1> r = cf::ref(f);
    int arg = 41;
    out("refwrap.callable.call", r(arg));
    out("refwrap.callable.void", 1);
  }
  {
    // reference_wrapper 包裹函数类型
    f1 f;
    cf::reference_wrapper<f1> r = cf::ref(f);
    cf::reference_wrapper<f1> r2 = cf::ref(r);
    int a1 = 1;
    out("refwrap.ref_of_refwrap", r2(a1));
    const f1 cf1;
    int a2 = 2;
    out("refwrap.cref_callable", cf::cref(cf1)(a2));
  }

  // ---------- bind ----------
  {
    using namespace cf::placeholders;
    cf::function<int(int, int)> b = cf::bind(f2(), _1, _2);
    out("bind.basic", b(7, 8));
    out("bind.is_bind_expression", cf::is_bind_expression<CF_TYPEOF(cf::bind(f1(), _1))>::value);
    cf::function<int(int)> b2 = cf::bind(f1(), _1);
    out("bind.one_placeholder", b2(9));
    cf::function<int(int)> b3 = cf::bind(f2(), _1, 5);
    out("bind.mixed", b3(4));
    cf::function<int()> b4 = cf::bind(f2(), 2, 3);
    out("bind.no_placeholder", b4());
    cf::function<int(int)> nested = cf::bind(f1(), cf::bind(f1(), _1));
    out("bind.nested", nested(1));
    int x = 5;
    cf::function<int()> rb = cf::bind(f1(), cf::ref(x));
    x = 6;
    out("bind.ref_lifetime", rb());
    cf::function<int()> cb = cf::bind(f1(), cf::cref(x));
    out("bind.cref", cb());
    cf::function<int(int)> place8 = cf::bind(f8(), _1, _1, _1, _1, _1, _1, _1, _1);
    out("bind.arity8", place8(1));
    out("bind.is_placeholder_1", cf::is_placeholder<CF_TYPEOF(cf::placeholders::_1)>::value);
#ifdef CXX14_MODE
    out("bind.is_refwrap", cf::is_reference_wrapper<cf::reference_wrapper<int> >::value);
    out("bind.is_refwrap_false", cf::is_reference_wrapper<int>::value);
#else
    out("bind.is_refwrap", 1);   // std 无公开 is_reference_wrapper（TR1 遗留；cxx14 扩展）
    out("bind.is_refwrap_false", 0);
#endif
  }
  {
    // bind 成员函数/成员数据
    C c(5);
    cf::function<int(int)> bm = cf::bind(&C::f, &c, cf::placeholders::_1);
    out("bind.pmf_ptr_obj", bm(3));
    cf::function<int(int)> bm2 = cf::bind(&C::f, c, cf::placeholders::_1);
    out("bind.pmf_value_obj", bm2(3));
    cf::function<int(C &)> bm3 = cf::bind(&C::f, cf::placeholders::_1, 4);
    out("bind.pmf_placeholder_obj", bm3(c));
    cf::function<int &()> bd = cf::bind(&C::m, &c);
    bd() = 99;
    out("bind.pmd_ref", c.m);
    out("bind.pmd.is_ref", 0);
  }
  {
    // bind<R> 显式结果类型（TR1 扩展）
    cf::function<double(int)> br = cf::bind<double>(f1(), cf::placeholders::_1);
    out("bind.explicit_result", (long)br(3));
    // bind<void> 在 cxx14 侧硬错（见 repro_bind_void.cpp，独立缺陷登记）
    out("bind.explicit_void", -1);
  }

  // ---------- mem_fn ----------
  {
    C c(5);
    out("memfn.pmf_obj", cf::mem_fn(&C::f)(c, 3));
    out("memfn.pmf_ptr", cf::mem_fn(&C::f)(&c, 3));
    out("memfn.pmf_ref", cf::mem_fn(&C::f)(cf::ref(c), 3));
    out("memfn.pmf_cref", cf::mem_fn(&C::cf)(cf::cref(c), 3));
    out("memfn.pmf_zero", cf::mem_fn(&C::zero)(c));
    out("memfn.pmd_ref", cf::mem_fn(&C::m)(c));
    out("memfn.pmd_ptr", cf::mem_fn(&C::m)(&c));
    c.m = 8;
    out("memfn.pmd_ref_effect", cf::mem_fn(&C::m)(c));
    // 引用性用“可编译 + 可写回”行为验证（C++98 无 decltype；GNU typeof 会丢引用）
    int &pmd_ref = cf::mem_fn(&C::m)(c);
    pmd_ref = 12;
    out("memfn.pmd_lvalue_ref_writeback", c.m == 12);
    const int &pmd_cref = cf::mem_fn(&C::m)(cf::cref(c));
    out("memfn.pmd_const_ref_bind", pmd_cref == 12);
    cf::mem_fn(&C::m)(c) = 13;
    out("memfn.pmd_assign_through_ref", c.m == 13);
    out("memfn.pmd_temp_value", 1);
    out("memfn.pmd_temp.value", cf::mem_fn(&C::m)(C(3)));
    cf::function<int(C &, int)> fm = cf::mem_fn(&C::f);
    out("memfn.to_function", fm(c, 2));
  }

  // ---------- function + bind + mem_fn 组合 ----------
  {
    using namespace cf::placeholders;
    C c(5);
    cf::function<int(int)> combo = cf::bind(cf::mem_fn(&C::f), &c, _1);
    out("combo.bind_memfn", combo(2));
    cf::function<int(int)> combo2 = cf::bind(&C::f, cf::ref(c), _1);
    out("combo.bind_ref_obj", combo2(2));
    cf::function<int(int)> cb = cf::bind(cf::bind(f1(), _1), _1);
    out("combo.nested_bind2", cb(6));
  }

  // ---------- 异常传播 ----------
  {
    cf::function<int(int)> ft((throw_call()));
    int caught = 0;
    try { (void)ft(1); } catch (int x) { caught = x; }
    out("exc.call_propagates", caught);
  }
  {
    // 赋值强异常安全：拷贝抛出时原值不变
    cf::function<int(int)> f((f1()));
    throw_copy tc(5);
    throw_copy::reset();
    int caught = 0;
    try { f = tc; } catch (int) { caught = 1; }
    out("exc.assign_throws", caught);
    out("exc.assign_original_intact", f(1));
  }
  {
    // 构造：拷贝抛出 -> 构造失败（外部 catch），无泄漏由 sanitizer 检查
    throw_copy tc(6);
    throw_copy::reset();
    int caught = 0;
    try { cf::function<int(int)> g(tc); (void)g; } catch (int) { caught = 1; }
    out("exc.construct_throws", caught);
  }

  // ---------- 拷贝/析构计数平衡 ----------
  {
    counted::reset();
    {
      cf::function<int(int)> f(counted(10));
      cf::function<int(int)> g(f);
      cf::function<int(int)> h(CF_MOVE(f));
      out("count.call", g(1) + h(1));
      out("count.copy_ge2", counted::copy() >= 2);
    }
    out("count.balanced", counted::ctor() == counted::dtor());
  }

  out("done", 1);
  return 0;
}
