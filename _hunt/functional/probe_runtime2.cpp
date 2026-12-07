// ===========================================================================
// probe_runtime2.cpp —— functional 深水区双标准差分探针（第二轮）
//   编译/运行方式同 probe_runtime.cpp：
//     g++ -std=c++98 -DCXX14_MODE -Iinclude probe_runtime2.cpp -o p14 && ./p14
//     g++ -std=c++14 probe_runtime2.cpp -o pstd && ./pstd
//   输出 name=value 后 diff。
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
#else
# include <functional>
# include <type_traits>
# include <utility>
namespace cf = std;
# define CF_MOVE(x) std::move(x)
# define CF_TYPEOF(x) decltype(x)
#endif

static int g_out = 0;
static void out(const char *n, long v)
{
  ++g_out;
  std::printf("%03d %s=%ld\n", g_out, n, v);
}

// 类型存在性探测（C++98 兼容 SFINAE）
template <typename _Tp>
struct has_type
{
  typedef char yes_type;
  typedef char (&no_type)[2];
  template <typename _U> static yes_type _S_test(typename _U::type *);
  template <typename _U> static no_type _S_test(...);
  enum { value = sizeof(_S_test<_Tp>(0)) == sizeof(yes_type) };
};

// ---------------------------------------------------------------------------
struct C
{
  int m;
  C() : m(1) {}
  explicit C(int x) : m(x) {}
  int f(int x) { return m + x; }
  int cf(int x) const { return m + 100 + x; }
  int zero() { return m; }
  int zero_c() const { return m; }
  void vf() {}
};
struct D : C { };

struct f1
{
  typedef int result_type;
  int operator()(int x) const { return x + 1; }
};
struct f0
{
  typedef int result_type;
  int operator()() const { return 7; }
};
struct f_nores
{
  int operator()(int x) const { return x + 3; }
};
struct f_ref_ret
{
  typedef const int &result_type;
  const int &operator()() const { static const int v = 5; return v; }
};

int free_f(int x) { return x + 2; }
void free_v(int) { }

int &free_ref() { static int r = 3; return r; }

// ---------------------------------------------------------------------------
int main()
{
  // ---------- function：引用返回 / 转换构造 / target ----------
  {
    cf::function<int &(C &)> fm(cf::mem_fn(&C::m));
    C c(5);
    fm(c) = 42;
    out("fn2.pmd_memfn.writeback", c.m);
    cf::function<void(C &)> fvoid(cf::mem_fn(&C::m));
    fvoid(c);
    out("fn2.pmd_memfn_void", 1);
    cf::function<int(C &)> fval(cf::mem_fn(&C::m));
    out("fn2.pmd_memfn_value", fval(c));
  }
  {
    // function 之间的可转换构造 / 赋值（弱结果为 int -> double）
    cf::function<int(int)> fi = f1();
    cf::function<double(int)> fd(fi);
    out("fn2.fn_convert.call", (long)(fd(3) * 10));
    cf::function<void(int)> fv(fi);
    fv(1);
    out("fn2.fn_convert_void", 1);
  }
  {
    // target：函数名 decay 为函数指针后精确 target
    cf::function<int(int)> f(free_f);
    out("fn2.target.fptr_ok", f.target<int (*)(int)>() != 0);
    out("fn2.target.fn_type_null", f.target<int (int)>() == 0);
    out("fn2.target.call", f(1));
    cf::function<int(int)> g((f1()));
    out("fn2.target.functor_ok", g.target<f1>() != 0);
    const cf::function<int(int)> cg((f1()));
    out("fn2.target.const_ok", cg.target<f1>() != 0);
    out("fn2.target.const_ptr", (const void *)cg.target<f1>() == (const void *)0 ? 0 : 1);
  }
  {
    // 移动后空态 / target / 自赋值
    cf::function<int(int)> a((f1()));
    cf::function<int(int)> b(CF_MOVE(a));
    out("fn2.move.source_empty", (long)(bool)a);
    out("fn2.move.source_target_null", a.target<f1>() == 0);
    out("fn2.move.target_ok", b(1));
    a = a;
    out("fn2.self_copy_assign", (long)(bool)a);
    cf::function<int(int)> c((f1()));
    c = CF_MOVE(c);
    out("fn2.self_move_assign", c(2));
  }
  {
    // 空指针常量 / 空函数指针
    cf::function<int(int)> n((int (*)(int))0);
    out("fn2.null_fptr.empty", (long)(bool)n == 0);
    cf::function<int(int)> z = 0;
    out("fn2.null_zero.empty", (long)(bool)z == 0);
  }
  {
    // void 结果丢弃 / 引用参数的副作用
    cf::function<void(int)> fv((f1()));
    fv(1);
    out("fn2.void_discard", 1);
    cf::function<void(int &)> frv;
    int x = 0;
    (void)frv;
    (void)x;
    out("fn2.noop", 1);
  }

  // ---------- bind：深层/重排/引用返回 ----------
  {
    using namespace cf::placeholders;
    cf::function<int(int, int, int)> f = cf::bind(f1(), cf::bind(f1(), _3));
    out("bind2.nested_placeholder", f(1, 2, 3));
    cf::function<int(int, int, int)> g = cf::bind(f1(), _3);
    out("bind2.reorder", g(1, 2, 30));
    cf::function<int(int)> h = cf::bind(f1(), cf::bind(f1(), cf::bind(f1(), _1)));
    out("bind2.three_nested", h(4));
    C c(5);
    cf::function<int &(C &)> bd = cf::bind(&C::m, _1);
    bd(c) = 88;
    out("bind2.pmd_ref_write", c.m);
    cf::function<int(C &, int)> bpmf = cf::bind(&C::f, _1, _2);
    out("bind2.pmf_placeholder_obj", bpmf(c, 2));
    cf::function<int(C *, int)> bpmf2 = cf::bind(&C::cf, _1, _2);
    out("bind2.pmf_ptr_obj", bpmf2(&c, 2));
    const cf::function<int(int)> cbind = cf::bind(f1(), _1);
    out("bind2.const_bind_call", cbind(9));
    cf::function<int()> cref_ret = cf::bind(f1(), cf::cref(c.m));
    out("bind2.cref_member", cref_ret());
    cf::function<int(int)> fptr_bind = cf::bind(free_f, _1);
    out("bind2.free_fn", fptr_bind(5));
    cf::function<void(int)> vbind = cf::bind(free_v, _1);
    vbind(1);
    out("bind2.void_bound", 1);
    int arr[2] = { 3, 4 };
    cf::function<int()> bmem = cf::bind(f1(), arr[1]);
    out("bind2.value_capture_array_elem", bmem());
  }
  {
    // bind 结果对象直接调用（不转 function）
    int four = 4;
    int v = cf::bind(f1(), cf::placeholders::_1)(four);
    out("bind2.direct_call", v);
  }

  // ---------- mem_fn：cv/derived/8 元 ----------
  {
    C c(1);
    const C cc(2);
    volatile C vc;
    out("memfn2.pmd_ref", cf::mem_fn(&C::m)(c));
    out("memfn2.pmd_cref", cf::mem_fn(&C::m)(cc));
    out("memfn2.pmd_ptr", cf::mem_fn(&C::m)(&c));
    out("memfn2.pmd_ptr_const", cf::mem_fn(&C::m)(&cc));
    out("memfn2.pmd_refwrap", cf::mem_fn(&C::m)(cf::ref(c)));
    out("memfn2.pmd_refwrap_const", cf::mem_fn(&C::m)(cf::cref(c)));
    D d;
    d.m = 9;
    out("memfn2.pmd_derived", cf::mem_fn(&C::m)(d));
    int one = 1;
    out("memfn2.pmf_derived", cf::mem_fn(&C::f)(d, one));
    out("memfn2.pmf_ptr_derived", cf::mem_fn(&C::f)(&d, one));
    out("memfn2.pmf_wrapper", cf::mem_fn(&C::f)(cf::ref(d), one));
    out("memfn2.pmf_zero", cf::mem_fn(&C::zero)(c));
    out("memfn2.pmf_zero_const", cf::mem_fn(&C::zero_c)(cc));
    (void)vc;
  }

  // ---------- invoke：PMD cv 合并 / wrapper 形态 ----------
  {
    C c(4);
    const C cc(5);
    int one = 1;
    out("invoke2.pmd_obj", cf::invoke(&C::m, c));
    out("invoke2.pmd_const", cf::invoke(&C::m, cc));
    out("invoke2.pmd_ptr", cf::invoke(&C::m, &c));
    out("invoke2.pmd_ptr_const", cf::invoke(&C::m, &cc));
    out("invoke2.pmd_refwrap", cf::invoke(&C::m, cf::ref(c)));
    out("invoke2.pmd_crefwrap", cf::invoke(&C::m, cf::cref(c)));
    out("invoke2.pmf_obj", cf::invoke(&C::f, c, one));
    out("invoke2.pmf_ptr", cf::invoke(&C::f, &c, one));
    out("invoke2.pmf_refwrap", cf::invoke(&C::f, cf::ref(c), one));
    out("invoke2.pmf_cref_obj", cf::invoke(&C::cf, cc, one));
    int &r = cf::invoke(&C::m, c);
    r = 33;
    out("invoke2.pmd_ref_writeback", c.m);
    const int &cr = cf::invoke(&C::m, cc);
    out("invoke2.pmd_const_ref_bind", cr);
  }

  // ---------- reference_wrapper：函数类型 / cv / 嵌套 ----------
  {
    cf::reference_wrapper<int (int)> rf = cf::ref(free_f);
    out("refwrap2.fn_ref_call", rf(1));
    int r = 6;
    cf::reference_wrapper<int> rr = cf::ref(r);
    cf::reference_wrapper<int> r2 = cf::ref(rr);
    r2.get() = 8;
    out("refwrap2.ref_of_ref_get", r);
    cf::reference_wrapper<const int> cr = cf::cref(r);
    out("refwrap2.cref_get", cr.get());
    cf::reference_wrapper<int> copy = rr;
    copy = r2;
    out("refwrap2.copy_assign", copy.get());
    out("refwrap2.convert_to_ref", (int &)cr == (const int &)r ? 1 : 0);
  }

  // ---------- is_placeholder / is_bind_expression ----------
  {
    using namespace cf::placeholders;
    out("trait2.placeholders",
        (long)(cf::is_placeholder<CF_TYPEOF(_1)>::value + cf::is_placeholder<CF_TYPEOF(_2)>::value +
               cf::is_placeholder<CF_TYPEOF(_3)>::value + cf::is_placeholder<CF_TYPEOF(_4)>::value +
               cf::is_placeholder<CF_TYPEOF(_5)>::value + cf::is_placeholder<CF_TYPEOF(_6)>::value +
               cf::is_placeholder<CF_TYPEOF(_7)>::value + cf::is_placeholder<CF_TYPEOF(_8)>::value));
    out("trait2.placeholder_nonzero", cf::is_placeholder<int>::value);
    out("trait2.is_bind_expr", cf::is_bind_expression<CF_TYPEOF(cf::bind(f1(), _1))>::value);
    out("trait2.is_bind_expr_neg", cf::is_bind_expression<f1>::value);
  }

  // ---------- result_of 类型存在性（双向对拍，不做强弱结果类型承诺比较） ----------
  {
    typedef cf::result_of<f1(int)> r_functor;
    typedef cf::result_of<f_nores(int)> r_nores;
    typedef cf::result_of<int (int)> r_fn;
    typedef cf::result_of<int (*)(int)> r_fptr;
    typedef cf::result_of<int (C::*)(int)> r_pmf;
    typedef cf::result_of<int C::*> r_pmd;
    typedef cf::result_of<cf::reference_wrapper<f1>(int)> r_refwrap;
    out("resultof2.functor_has", has_type<r_functor>::value);
    out("resultof2.functor_value", has_type<r_functor>::value ? (long)sizeof(typename r_functor::type) : -1);
    out("resultof2.noresulttype_has", has_type<r_nores>::value);
    out("resultof2.fn_has", has_type<r_fn>::value);
    out("resultof2.fptr_has", has_type<r_fptr>::value);
    out("resultof2.pmf_has", has_type<r_pmf>::value);
    out("resultof2.pmd_has", has_type<r_pmd>::value);
    out("resultof2.refwrap_has", has_type<r_refwrap>::value);
  }

  // ---------- bad_function_call ----------
  {
    cf::function<int()> e;
    int caught = 0;
    try { (void)e(); }
    catch (const cf::bad_function_call &x)
      {
        caught = (std::strlen(x.what()) > 0) ? 2 : 1;
      }
    out("badcall.catch_and_what", caught);
    caught = 0;
    try { (void)e(); }
    catch (const std::exception &) { caught = 1; }
    out("badcall.catch_as_std_exception", caught);
  }

  out("done", 1);
  return 0;
}
