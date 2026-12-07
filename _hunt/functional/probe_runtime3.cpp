// probe_runtime3.cpp —— 深水区第三轮：引用/volatile/refwrap-member/carrier 组合
#include <cstdio>
#include <cstddef>
#include <cstring>

#ifdef CXX14_MODE
# include <cxx14/cxx14.hpp>
namespace cf = cxx14;
# define CF_MOVE(x) cf::move(x)
#else
# include <functional>
# include <memory>
# include <utility>
namespace cf = std;
# define CF_MOVE(x) std::move(x)
#endif

static int g = 0;
static void out(const char *n, long v) { ++g; std::printf("%03d %s=%ld\n", g, n, v); }

struct C
{
  int m;
  C() : m(1) {}
  explicit C(int x) : m(x) {}
  int f(int x) { return m + x; }
  int cf(int x) const { return m + 100 + x; }
};
struct f1 { typedef int result_type; int operator()(int x) const { return x + 1; } };
struct f_nonconst { int operator()(int x) { return x + 5; } };

struct counter
{
  static int &c() { static int v = 0; return v; }
  static int &d() { static int v = 0; return v; }
  int v;
  counter() : v(2) { ++c(); }
  counter(const counter &o) : v(o.v) { ++c(); }
  ~counter() { ++d(); }
  typedef int result_type;
  int operator()(int x) const { return v + x; }
};

int main()
{
  // reference_wrapper 包成员指针 / 成员函数指针
  {
    C c(10);
    int C::*pm = &C::m;
    cf::function<int &(C &)> fp(cf::ref(pm));
    out("r3.refwrap_pmd.call", fp(c));
    fp(c) = 21;
    out("r3.refwrap_pmd.writeback", c.m);
    int (C::*pmf)(int) = &C::f;
    cf::function<int(C &, int)> fm(cf::ref(pmf));
    int a = 1;
    out("r3.refwrap_pmf.call", fm(c, a));
    int C::*pm2 = &C::m;
    cf::function<int &(C &)> fm2(cf::ref(pm2));
    out("r3.refwrap_pmd_inline.call", fm2(c));
  }
  // volatile PMD / mem_fn / invoke 写回
  {
    volatile C vc;
    volatile int &vr = cf::mem_fn(&C::m)(vc);
    vr = 31;
    out("r3.memfn_volatile_pmd.write", (long)vc.m);
    volatile int &vr2 = cf::invoke(&C::m, vc);
    vr2 = 32;
    out("r3.invoke_volatile_pmd.write", (long)vc.m);
    cf::function<volatile int &(volatile C &)> fv(cf::mem_fn(&C::m));
    fv(vc) = 33;
    out("r3.function_volatile_pmd.write", (long)vc.m);
  }
  // bind 包 reference_wrapper<PMD>
  {
    C c(7);
    int C::*pm = &C::m;
    cf::function<int &(C &)> b(cf::bind(cf::ref(pm), cf::placeholders::_1));
    int &r = b(c);
    out("r3.bind_refwrap_pmd.value", r);
    r = 44;
    out("r3.bind_refwrap_pmd.writeback", c.m);
  }
  // 0 构造的空态行为
  {
    cf::function<int()> f(0);
    out("r3.fn_zero.empty", (long)(bool)f == 0);
    int caught = 0;
    try { (void)f(); } catch (const cf::bad_function_call &) { caught = 1; }
    out("r3.fn_zero.call_throws", caught);
    int (*fp)() = 0;
    cf::function<int()> g(fp);
    out("r3.fn_nullfptr.empty", (long)(bool)g == 0);
  }
  // const 非 const operator() 对象
  {
    const f_nonconst cf_nc;
    cf::function<int(int)> fc(cf_nc);
    int a = 1;
    out("r3.const_nonconst_functor.call", fc(a));
  }
  // 拷贝压力：计数平衡
  {
    counter::c() = counter::d() = 0;
    {
      counter c0;
      cf::function<int(int)> f(c0);
      for (int i = 0; i < 200; ++i)
        {
          cf::function<int(int)> g(f);
          cf::function<int(int)> h;
          h = g;
          cf::function<int(int)> k(CF_MOVE(g));
          if (i % 50 == 0) out("r3.copy_stress.value", k(1));
          (void)h;
        }
    }
    out("r3.copy_stress.balanced", counter::c() == counter::d());
  }
  // swap / move 后空态与 target 一致性
  {
    cf::function<int(int)> a((f1()));
    cf::function<int(int)> b(CF_MOVE(a));
    out("r3.after_move.a_empty", (long)(bool)a == 0);
    out("r3.after_move.b_target", b.target<f1>() != 0);
    a = f_nonconst();
    out("r3.reassign_after_move.call", a(1));
    a.swap(b);
    out("r3.swap_after_move.call", a(1) + b(1));
  }
  out("done", 1);
  return 0;
}
