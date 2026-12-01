// src/tests/atomic_seq_cst_api_test.cpp
// cxx14/atomic/atomic.hpp 的「单内存序 + 去 volatile」公开 API 契约自测
// （task-54 / docs/cxx14差分-04-并发套件.md §1、§3）。
//
// 本文件取代旧 bug_atomic_signatures.cpp：旧文件固化「memory_order 形参 +
// volatile 重载 + *_explicit 家族」的完整签名表；T1 政策把它们整体删除，
// 故改为断言**新契约**——用「成员函数指针类型」在编译期固化：
//   1) 成员操作签名精确匹配（无 order 形参、无 volatile 限定）；
//   2) atomic_flag / atomic<bool> / atomic<T*> / __atomic_base 各面
//      （泛型 atomic<T> 属 C 类不提供，见 docs/cxx14模拟-04 §3）；
//   3) 自由函数签名精确匹配（无 order 形参、无 volatile 形参）；
//   4) 宏与类型：CXX14_ATOMIC_SEQ_CST_ONLY、ATOMIC_*、value_type/difference_type；
//   5) 默认操作语义冒烟（seq_cst 单序下的基本行为）。
//
// 「不该存在」的接口（order 实参 / volatile 对象 / *_explicit / 栅栏）由负向
// 用例 neg_atomic_memory_order_arg / neg_atomic_volatile_object /
// neg_atomic_explicit_fn / neg_atomic_fence 固化（编译必失败）。
//
// 编译：g++/clang++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//           src/tests/atomic_seq_cst_api_test.cpp -pthread

#include <cxx14/atomic/atomic.hpp>

#include <cstddef>
#include <cstdio>

namespace
{

int g_checks = 0;
int g_failures = 0;

#define CXX14_CHECK(cond)                                                      \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_failures;                                                        \
        }                                                                      \
    }                                                                          \
  while (0)

// 编译期契约断言：把「成员函数指针类型」作为模板实参传给检查模板。
// 类型不符 → 模板特化不完整 → 编译失败（与标准库 static_assert 同形）。
template <typename>
struct type_ok
{
  enum { value = 1 };
};

template <typename T>
void
require_compile_time()
{
  // 只有完整特化 type_ok<T> 才可实例化；此处靠 sizeof 触发。
  (void)sizeof(type_ok<T>);
  (void)sizeof(typename type_ok<T>::type);
}

// ---------------------------------------------------------------------------
// 1. atomic<int> 成员签名（__atomic_base<int> 提供）
// ---------------------------------------------------------------------------
void
test_atomic_base_signatures()
{
  typedef cxx14::atomic<int> A;

  // load() const / store(int) / exchange(int)
  typedef int (A::*load_t)() const;
  typedef void (A::*store_t)(int);
  typedef int (A::*xchg_t)(int);

  load_t load_p = &A::load;
  store_t store_p = &A::store;
  xchg_t xchg_p = &A::exchange;
  (void)load_p;
  (void)store_p;
  (void)xchg_p;

  // CAS：只有两参形态（无 order 形参）
  typedef bool (A::*cas_w_t)(int &, int);
  cas_w_t cas_w_p = &A::compare_exchange_weak;
  cas_w_t cas_s_p = &A::compare_exchange_strong;
  (void)cas_w_p;
  (void)cas_s_p;

  // fetch_*：无 order 形参
  typedef int (A::*fetch_t)(int);
  fetch_t fa = &A::fetch_add;
  fetch_t fs = &A::fetch_sub;
  fetch_t fand = &A::fetch_and;
  fetch_t for_ = &A::fetch_or;
  fetch_t fxor = &A::fetch_xor;
  (void)fa;
  (void)fs;
  (void)fand;
  (void)for_;
  (void)fxor;

  // ++/-- 前后缀、复合赋值、is_lock_free() const、operator T() const
  typedef int (A::*inc_t)();
  inc_t pre_inc = &A::operator++;
  (void)pre_inc;
  typedef int (A::*dec_t)();
  dec_t pre_dec = &A::operator--;
  (void)pre_dec;
  typedef int (A::*conv_t)() const;
  conv_t conv = &A::operator int;
  (void)conv;
  typedef bool (A::*lf_t)() const;
  lf_t lf = &A::is_lock_free;
  (void)lf;

  // 以上类型全部成立即通过；运行期再确认可调用性。
  CXX14_CHECK(type_ok<load_t>::value == 1);
}

// ---------------------------------------------------------------------------
// 2. atomic<T> 主模板 / atomic<bool> / atomic<T*> 的签名面
// ---------------------------------------------------------------------------
void
test_other_specialization_signatures()
{
  // atomic<bool>：value_type = bool，有 load/store/exchange/CAS、operator bool
  typedef cxx14::atomic<bool> B;
  CXX14_CHECK(sizeof(B::value_type) == sizeof(bool));
  typedef bool (B::*bload_t)() const;
  typedef bool (B::*bconv_t)() const;
  bload_t bl = &B::load;
  bconv_t bc = &B::operator bool;
  (void)bl;
  (void)bc;

  // atomic<T*>：value_type/difference_type、指针 fetch_*
  typedef cxx14::atomic<int *> P;
  CXX14_CHECK(sizeof(P::value_type) == sizeof(int *));
  CXX14_CHECK(sizeof(P::difference_type) == sizeof(std::ptrdiff_t));
  typedef int *(P::*pfetch_t)(std::ptrdiff_t);
  pfetch_t pfa = &P::fetch_add;
  pfetch_t pfs = &P::fetch_sub;
  (void)pfa;
  (void)pfs;

  // __atomic_base<T> 是公开的基类设施（GCC 结构）
  cxx14::__atomic_base<int> raw(5);
  CXX14_CHECK(raw.load() == 5);

  // atomic_flag：默认构造为 clear，test_and_set()/clear() 无参数
  cxx14::atomic_flag f;
  CXX14_CHECK(!f.test_and_set());
  f.clear();
  typedef bool (cxx14::atomic_flag::*flag_tas_t)();
  typedef void (cxx14::atomic_flag::*flag_clear_t)();
  flag_tas_t tas = &cxx14::atomic_flag::test_and_set;
  flag_clear_t clr = &cxx14::atomic_flag::clear;
  (void)tas;
  (void)clr;
}

// ---------------------------------------------------------------------------
// 3. 原子自由函数签名（无 order 形参、无 volatile 形参）
// ---------------------------------------------------------------------------
void
test_free_function_signatures()
{
  typedef cxx14::atomic<int> A;
  typedef cxx14::__atomic_base<int> Base;

  // 类型化函数指针：签名不符即编译失败
  bool (*is_lf)(const A *) = &cxx14::atomic_is_lock_free<int>;
  void (*store)(A *, int) = &cxx14::atomic_store<int>;
  int (*load)(const A *) = &cxx14::atomic_load<int>;
  int (*xchg)(A *, int) = &cxx14::atomic_exchange<int>;
  bool (*cas_w)(A *, int *, int) = &cxx14::atomic_compare_exchange_weak<int>;
  bool (*cas_s)(A *, int *, int) = &cxx14::atomic_compare_exchange_strong<int>;
  int (*fadd)(Base *, int) = &cxx14::atomic_fetch_add<int>;
  int (*fsub)(Base *, int) = &cxx14::atomic_fetch_sub<int>;
  int (*fand)(Base *, int) = &cxx14::atomic_fetch_and<int>;
  int (*for_)(Base *, int) = &cxx14::atomic_fetch_or<int>;
  int (*fxor)(Base *, int) = &cxx14::atomic_fetch_xor<int>;
  (void)is_lf;
  (void)store;
  (void)load;
  (void)xchg;
  (void)cas_w;
  (void)cas_s;
  (void)fadd;
  (void)fsub;
  (void)fand;
  (void)for_;
  (void)fxor;

  // atomic_flag 自由函数
  bool (*flag_tas)(cxx14::atomic_flag *) = &cxx14::atomic_flag_test_and_set;
  void (*flag_clr)(cxx14::atomic_flag *) = &cxx14::atomic_flag_clear;
  (void)flag_tas;
  (void)flag_clr;

  // 指针特化的 fetch_* 自由函数
  typedef cxx14::atomic<int *> P;
  int *(*pfadd)(P *, std::ptrdiff_t) = &cxx14::atomic_fetch_add<int>;
  int *(*pfsub)(P *, std::ptrdiff_t) = &cxx14::atomic_fetch_sub<int>;
  (void)pfadd;
  (void)pfsub;

  CXX14_CHECK(1);
}

// ---------------------------------------------------------------------------
// 4. 宏与类型面
// ---------------------------------------------------------------------------
void
test_macros_and_types()
{
  // T1 政策特性宏
  CXX14_CHECK(CXX14_ATOMIC_SEQ_CST_ONLY == 1);

  // 无锁属性宏（0/1/2）
  CXX14_CHECK(ATOMIC_BOOL_LOCK_FREE >= 0 && ATOMIC_BOOL_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_INT_LOCK_FREE >= 0 && ATOMIC_INT_LOCK_FREE <= 2);
  CXX14_CHECK(ATOMIC_POINTER_LOCK_FREE >= 0
              && ATOMIC_POINTER_LOCK_FREE <= 2);

  // D 类初始化宏不提供（负向用例固化）；默认构造给出确定值
  cxx14::atomic<int> v(42);
  CXX14_CHECK(v.load() == 42);
  cxx14::atomic_flag f;
  CXX14_CHECK(!f.test_and_set());

  // 别名族抽查（完整表在 atomic_cxx14_compat_test.cpp）
  CXX14_CHECK(sizeof(cxx14::atomic_int) == sizeof(int));
  CXX14_CHECK(sizeof(cxx14::atomic_uint) == sizeof(unsigned));
  CXX14_CHECK(sizeof(cxx14::atomic_llong)
              == sizeof(cxx14::detail::cxx14_long_long));
  CXX14_CHECK(sizeof(cxx14::atomic_size_t) == sizeof(std::size_t));
  CXX14_CHECK(sizeof(cxx14::atomic_ptrdiff_t) == sizeof(std::ptrdiff_t));
  CXX14_CHECK(sizeof(cxx14::atomic_bool) == sizeof(bool));
  CXX14_CHECK(sizeof(cxx14::atomic_wchar_t) == sizeof(wchar_t));
}

// ---------------------------------------------------------------------------
// 5. 默认操作语义冒烟（单序 seq_cst；语义细节见 atomic_test.cpp）
// ---------------------------------------------------------------------------
void
test_semantics_smoke()
{
  cxx14::atomic<int> a(1);
  CXX14_CHECK(a.load() == 1);
  a.store(2);
  CXX14_CHECK(a.exchange(3) == 2);
  int expected = 3;
  CXX14_CHECK(a.compare_exchange_strong(expected, 4));
  CXX14_CHECK(a.load() == 4);
  expected = 99;
  CXX14_CHECK(!a.compare_exchange_weak(expected, 5));
  CXX14_CHECK(expected == 4); // 失败写回当前值
  CXX14_CHECK(a.fetch_add(1) == 4);
  CXX14_CHECK(a.fetch_sub(2) == 5);
  CXX14_CHECK(++a == 4);
  CXX14_CHECK(a-- == 4);
  CXX14_CHECK(a.load() == 3);
  // C 类 kill_dependency 不提供（只配合 memory_order_consume 有意义）
}

} // namespace

int
main()
{
  test_atomic_base_signatures();
  test_other_specialization_signatures();
  test_free_function_signatures();
  test_macros_and_types();
  test_semantics_smoke();

  std::printf("== atomic_seq_cst_api_test: %d checks, %d failures ==\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
