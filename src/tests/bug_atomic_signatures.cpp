// 回归测试：公开接口签名完整性（编译期）。
//
// 用“成员函数指针 / 自由函数指针 + 精确函数类型”逐项核对 C++14 <atomic>
// 每个可见函数的 volatile 与非 volatile 重载、参数与返回类型是否齐全；
// 任何重载缺失或签名漂移都会让本 TU 编译失败。
#include <cxx14/atomic/atomic.hpp>
#include <cstddef>

int
main()
{
  typedef cxx14::atomic<int> A;
  typedef int (A::*load_cv_t)(cxx14::memory_order) const volatile;
  typedef int (A::*load_c_t)(cxx14::memory_order) const;
  typedef void (A::*store_v_t)(int, cxx14::memory_order) volatile;
  typedef void (A::*store_t)(int, cxx14::memory_order);
  typedef int (A::*xchg_v_t)(int, cxx14::memory_order) volatile;
  typedef int (A::*xchg_t)(int, cxx14::memory_order);
  typedef bool (A::*cas3_v_t)(int &, int, cxx14::memory_order) volatile;
  typedef bool (A::*cas3_t)(int &, int, cxx14::memory_order);
  typedef bool (A::*cas4_v_t)(
    int &, int, cxx14::memory_order, cxx14::memory_order) volatile;
  typedef bool (A::*cas4_t)(
    int &, int, cxx14::memory_order, cxx14::memory_order);
  typedef int (A::*assign_v_t)(int) volatile;
  typedef int (A::*assign_t)(int);
  typedef int (A::*conv_cv_t)() const volatile;
  typedef int (A::*conv_c_t)() const;
  typedef bool (A::*lockfree_cv_t)() const volatile;
  typedef bool (A::*lockfree_c_t)() const;
  typedef int (A::*inc_v_t)() volatile;
  typedef int (A::*inc_t)();
  typedef int (A::*dec_v_t)() volatile;
  typedef int (A::*dec_t)();
  typedef int (A::*postinc_v_t)(int) volatile;
  typedef int (A::*compound_v_t)(int) volatile;
  typedef int (A::*compound_t)(int);

  load_cv_t a1 = &A::load;
  load_c_t a2 = &A::load;
  store_v_t a3 = &A::store;
  store_t a4 = &A::store;
  xchg_v_t a5 = &A::exchange;
  xchg_t a6 = &A::exchange;
  cas3_v_t a7 = &A::compare_exchange_weak;
  cas3_t a8 = &A::compare_exchange_weak;
  cas4_v_t a9 = &A::compare_exchange_weak;
  cas4_t a10 = &A::compare_exchange_weak;
  cas3_v_t a11 = &A::compare_exchange_strong;
  cas3_t a12 = &A::compare_exchange_strong;
  cas4_v_t a13 = &A::compare_exchange_strong;
  cas4_t a14 = &A::compare_exchange_strong;
  assign_v_t a15 = &A::operator=;
  assign_t a16 = &A::operator=;
  conv_cv_t a17 = &A::operator int;
  conv_c_t a18 = &A::operator int;
  lockfree_cv_t a19 = &A::is_lock_free;
  lockfree_c_t a20 = &A::is_lock_free;
  inc_v_t a21 = &A::operator++;
  inc_t a22 = &A::operator++;
  dec_v_t a23 = &A::operator--;
  dec_t a24 = &A::operator--;
  postinc_v_t a25 = &A::operator++;
  compound_v_t a26 = &A::operator+=;
  compound_t a27 = &A::operator+=;
  compound_v_t a28 = &A::operator-=;
  compound_v_t a29 = &A::operator&=;
  compound_v_t a30 = &A::operator|=;
  compound_v_t a31 = &A::operator^=;

  A a(1);
  // fetch_*：C++14 标准（含 GCC 6.4 原文）里是**非模板**成员函数，旧自研版做成
  // 成员模板、本测试曾用显式模板实参调用。task-40 按 GCC 源重做后 fetch_* 与标准
  // 签名一致（真实 std 也不接受显式模板实参），故这里去掉 `<int>`；覆盖点不变
  // （仍然逐项编译 5 个 fetch_* × 2 套 cv 重载）。
  a.fetch_add(1);
  a.fetch_sub(1);
  a.fetch_and(1);
  a.fetch_or(1);
  a.fetch_xor(1);
  volatile A *va = &a;
  va->fetch_add(1);
  va->fetch_sub(1);
  va->fetch_and(1);
  va->fetch_or(1);
  va->fetch_xor(1);

  // 指针特化
  typedef cxx14::atomic<int *> P;
  typedef int *(P::*pload_cv_t)(cxx14::memory_order) const volatile;
  typedef int *(P::*pload_c_t)(cxx14::memory_order) const;
  typedef void (P::*pstore_v_t)(int *, cxx14::memory_order) volatile;
  typedef int *(P::*pxchg_v_t)(int *, cxx14::memory_order) volatile;
  typedef bool (P::*pcas3_v_t)(int *&, int *, cxx14::memory_order) volatile;
  typedef bool (P::*pcas4_v_t)(
    int *&, int *, cxx14::memory_order, cxx14::memory_order) volatile;
  typedef bool (P::*pcas3_t)(int *&, int *, cxx14::memory_order);
  typedef int *(P::*pfetch_v_t)(std::ptrdiff_t, cxx14::memory_order) volatile;
  typedef int *(P::*pfetch_t)(std::ptrdiff_t, cxx14::memory_order);
  typedef int *(P::*pop_v_t)() volatile;
  typedef int *(P::*pop_t)();
  typedef int *(P::*pcompound_v_t)(std::ptrdiff_t) volatile;
  typedef int *(P::*pcompound_t)(std::ptrdiff_t);
  typedef int *(P::*pconv_cv_t)() const volatile;
  typedef int *(P::*passign_v_t)(int *) volatile;
  typedef bool (P::*plockfree_cv_t)() const volatile;

  pload_cv_t p1 = &P::load;
  pload_c_t p2 = &P::load;
  pstore_v_t p3 = &P::store;
  pxchg_v_t p4 = &P::exchange;
  pcas3_v_t p5 = &P::compare_exchange_weak;
  pcas3_t p6 = &P::compare_exchange_weak;
  pcas4_v_t p7 = &P::compare_exchange_weak;
  pcas3_v_t p8 = &P::compare_exchange_strong;
  pfetch_v_t p9 = &P::fetch_add;
  pfetch_t p10 = &P::fetch_add;
  pfetch_v_t p11 = &P::fetch_sub;
  pfetch_t p12 = &P::fetch_sub;
  pop_v_t p13 = &P::operator++;
  pop_t p14 = &P::operator++;
  pop_v_t p15 = &P::operator--;
  pcompound_v_t p16 = &P::operator+=;
  pcompound_t p17 = &P::operator+=;
  pcompound_v_t p18 = &P::operator-=;
  pconv_cv_t p19 = &P::operator int *;
  passign_v_t p20 = &P::operator=;
  plockfree_cv_t p21 = &P::is_lock_free;

  // atomic_flag
  typedef cxx14::atomic_flag F;
  typedef bool (F::*flag_v_t)(cxx14::memory_order) volatile;
  typedef bool (F::*flag_t)(cxx14::memory_order);
  typedef void (F::*clear_v_t)(cxx14::memory_order) volatile;
  typedef void (F::*clear_t)(cxx14::memory_order);
  flag_v_t f1 = &F::test_and_set;
  flag_t f2 = &F::test_and_set;
  clear_v_t f3 = &F::clear;
  clear_t f4 = &F::clear;

  // 自由函数：非/volatile 两套
  typedef bool (*ilf_nv)(const cxx14::atomic<int> *);
  typedef bool (*ilf_v)(const volatile cxx14::atomic<int> *);
  typedef void (*init_nv)(cxx14::atomic<int> *, int);
  typedef void (*init_v)(volatile cxx14::atomic<int> *, int);
  typedef void (*store_nv)(cxx14::atomic<int> *, int);
  typedef void (*store_v)(volatile cxx14::atomic<int> *, int);
  typedef void (*storex_nv)(cxx14::atomic<int> *, int, cxx14::memory_order);
  typedef void (*storex_v)(
    volatile cxx14::atomic<int> *, int, cxx14::memory_order);
  typedef int (*load_nv)(const cxx14::atomic<int> *);
  typedef int (*load_v)(const volatile cxx14::atomic<int> *);
  typedef int (*loadx_nv)(const cxx14::atomic<int> *, cxx14::memory_order);
  typedef int (*loadx_v)(const volatile cxx14::atomic<int> *,
                         cxx14::memory_order);
  typedef int (*xchg_nv)(cxx14::atomic<int> *, int);
  typedef int (*xchg_v)(volatile cxx14::atomic<int> *, int);
  typedef int (*xchgx_nv)(cxx14::atomic<int> *, int, cxx14::memory_order);
  typedef int (*xchgx_v)(
    volatile cxx14::atomic<int> *, int, cxx14::memory_order);
  typedef bool (*cas_nv)(cxx14::atomic<int> *, int *, int);
  typedef bool (*cas_v)(volatile cxx14::atomic<int> *, int *, int);
  typedef bool (*casx_nv)(
    cxx14::atomic<int> *, int *, int, cxx14::memory_order, cxx14::memory_order);
  typedef bool (*casx_v)(volatile cxx14::atomic<int> *,
                         int *,
                         int,
                         cxx14::memory_order,
                         cxx14::memory_order);
  // 整型 fetch_* 的自由函数：C++14 标准签名是 atomic<T>*/T；GCC 6.4 原文的
  // 实现签名是 __atomic_base<_ITp>*/_ITp（atomic<T> 继承自它，调用方仍可直接传
  // atomic<T>*，接口无损失）。task-40 按 GCC 源重做后，这里按 GCC 源签名核对；
  // 旧自研版的 atomic<T>* 形参属实现细节，不再保留额外重载。
  typedef int (*fa_nv)(cxx14::__atomic_base<int> *, int);
  typedef int (*fa_v)(volatile cxx14::__atomic_base<int> *, int);
  typedef int (*fax_nv)(cxx14::__atomic_base<int> *, int, cxx14::memory_order);
  typedef int (*fax_v)(volatile cxx14::__atomic_base<int> *,
                       int,
                       cxx14::memory_order);
  typedef bool (*ff_v)(volatile cxx14::atomic_flag *);
  typedef bool (*ffx_v)(volatile cxx14::atomic_flag *, cxx14::memory_order);
  typedef void (*fc_v)(volatile cxx14::atomic_flag *);
  typedef void (*fcx_v)(volatile cxx14::atomic_flag *, cxx14::memory_order);
  typedef void (*fence_t)(cxx14::memory_order);
  typedef int (*kill_t)(int);
  typedef int *(*pfa_nv)(cxx14::atomic<int *> *, std::ptrdiff_t);
  typedef int *(*pfa_v)(volatile cxx14::atomic<int *> *, std::ptrdiff_t);

  ilf_nv fn1 = &cxx14::atomic_is_lock_free<int>;
  ilf_v fn2 = &cxx14::atomic_is_lock_free<int>;
  init_nv fn3 = &cxx14::atomic_init<int>;
  init_v fn4 = &cxx14::atomic_init<int>;
  store_nv fn5 = &cxx14::atomic_store<int>;
  store_v fn6 = &cxx14::atomic_store<int>;
  storex_nv fn7 = &cxx14::atomic_store_explicit<int>;
  storex_v fn8 = &cxx14::atomic_store_explicit<int>;
  load_nv fn9 = &cxx14::atomic_load<int>;
  load_v fn10 = &cxx14::atomic_load<int>;
  loadx_nv fn11 = &cxx14::atomic_load_explicit<int>;
  loadx_v fn12 = &cxx14::atomic_load_explicit<int>;
  xchg_nv fn13 = &cxx14::atomic_exchange<int>;
  xchg_v fn14 = &cxx14::atomic_exchange<int>;
  xchgx_nv fn15 = &cxx14::atomic_exchange_explicit<int>;
  xchgx_v fn16 = &cxx14::atomic_exchange_explicit<int>;
  cas_nv fn17 = &cxx14::atomic_compare_exchange_weak<int>;
  cas_v fn18 = &cxx14::atomic_compare_exchange_weak<int>;
  casx_nv fn19 = &cxx14::atomic_compare_exchange_weak_explicit<int>;
  casx_v fn20 = &cxx14::atomic_compare_exchange_weak_explicit<int>;
  cas_nv fn21 = &cxx14::atomic_compare_exchange_strong<int>;
  cas_v fn22 = &cxx14::atomic_compare_exchange_strong<int>;
  casx_nv fn23 = &cxx14::atomic_compare_exchange_strong_explicit<int>;
  casx_v fn24 = &cxx14::atomic_compare_exchange_strong_explicit<int>;
  fa_nv fn25 = &cxx14::atomic_fetch_add<int>;
  fa_v fn26 = &cxx14::atomic_fetch_add<int>;
  fax_nv fn27 = &cxx14::atomic_fetch_add_explicit<int>;
  fax_v fn28 = &cxx14::atomic_fetch_add_explicit<int>;
  fa_nv fn29 = &cxx14::atomic_fetch_sub<int>;
  fa_v fn30 = &cxx14::atomic_fetch_sub<int>;
  fa_nv fn31 = &cxx14::atomic_fetch_and<int>;
  fa_v fn32 = &cxx14::atomic_fetch_and<int>;
  fa_nv fn33 = &cxx14::atomic_fetch_or<int>;
  fa_v fn34 = &cxx14::atomic_fetch_or<int>;
  fa_nv fn35 = &cxx14::atomic_fetch_xor<int>;
  fa_v fn36 = &cxx14::atomic_fetch_xor<int>;
  ff_v fn37 = &cxx14::atomic_flag_test_and_set;
  ffx_v fn38 = &cxx14::atomic_flag_test_and_set_explicit;
  fc_v fn39 = &cxx14::atomic_flag_clear;
  fcx_v fn40 = &cxx14::atomic_flag_clear_explicit;
  fence_t fn41 = &cxx14::atomic_thread_fence;
  fence_t fn42 = &cxx14::atomic_signal_fence;
  kill_t fn43 = &cxx14::kill_dependency<int>;
  // 指针 fetch_*：GCC 6.4 的模板形参是元素类型（_ITp*），故显式实参写 <int>。
  pfa_nv fn44 = &cxx14::atomic_fetch_add<int>;
  pfa_v fn45 = &cxx14::atomic_fetch_add<int>;
  pfa_nv fn46 = &cxx14::atomic_fetch_sub<int>;

  // 类型别名/内嵌类型
  typedef A::value_type av;
  typedef P::value_type pv;
  typedef P::difference_type pd;
  typedef cxx14::atomic<bool>::value_type bv;
  int check
    = (int)sizeof(av) + (int)sizeof(pv) + (int)sizeof(pd) + (int)sizeof(bv);
  (void)fn1;
  (void)fn2;
  (void)fn3;
  (void)fn4;
  (void)fn5;
  (void)fn6;
  (void)fn7;
  (void)fn8;
  (void)fn9;
  (void)fn10;
  (void)fn11;
  (void)fn12;
  (void)fn13;
  (void)fn14;
  (void)fn15;
  (void)fn16;
  (void)fn17;
  (void)fn18;
  (void)fn19;
  (void)fn20;
  (void)fn21;
  (void)fn22;
  (void)fn23;
  (void)fn24;
  (void)fn25;
  (void)fn26;
  (void)fn27;
  (void)fn28;
  (void)fn29;
  (void)fn30;
  (void)fn31;
  (void)fn32;
  (void)fn33;
  (void)fn34;
  (void)fn35;
  (void)fn36;
  (void)fn37;
  (void)fn38;
  (void)fn39;
  (void)fn40;
  (void)fn41;
  (void)fn42;
  (void)fn43;
  (void)fn44;
  (void)fn45;
  (void)fn46;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)a7;
  (void)a8;
  (void)a9;
  (void)a10;
  (void)a11;
  (void)a12;
  (void)a13;
  (void)a14;
  (void)a15;
  (void)a16;
  (void)a17;
  (void)a18;
  (void)a19;
  (void)a20;
  (void)a21;
  (void)a22;
  (void)a23;
  (void)a24;
  (void)a25;
  (void)a26;
  (void)a27;
  (void)a28;
  (void)a29;
  (void)a30;
  (void)a31;
  (void)p1;
  (void)p2;
  (void)p3;
  (void)p4;
  (void)p5;
  (void)p6;
  (void)p7;
  (void)p8;
  (void)p9;
  (void)p10;
  (void)p11;
  (void)p12;
  (void)p13;
  (void)p14;
  (void)p15;
  (void)p16;
  (void)p17;
  (void)p18;
  (void)p19;
  (void)p20;
  (void)p21;
  (void)f1;
  (void)f2;
  (void)f3;
  (void)f4;
  (void)check;
  return 0;
}
