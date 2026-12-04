/* ===========================================================================
 * src/tests/unit/smart_ptr/oracle/weak_ptr_oracle_cases.hpp
 *
 * 双标准 oracle 差分（weak_ptr / owner_less / enable_shared_from_this /
 * shared_ptr 原子自由函数组）共享用例表。
 * 两侧分别定义 `namespace ct = std;` / `namespace ct = cxx14;`，只经 `ct::`。
 * 断言对象：[util.smartptr.weak] 过期/锁定/计数、[util.smartptr.ownerless]、
 * [util.smartptr.enab]、[util.smartptr.shared.atomic]。
 * =========================================================================== */
#ifndef CXX14_TESTS_SMART_PTR_WEAK_PTR_ORACLE_CASES_HPP
#define CXX14_TESTS_SMART_PTR_WEAK_PTR_ORACLE_CASES_HPP 1

/* task-163（ODR 卫生）：**用例函数**改 static inline（TU 内链接）。两侧 TU 以不同
 * 侧别名（cxx14/std、ct:: 等）实例化同一头 → 用例函数同名不同体，全局 inline
 * 违反 ODR 且判定受链接顺序/内联影响（tuple_core 同模式）。**本文件内的共享
 * 计数/辅助设施保持 inline**（同名同体、函数内 static 跨 TU 共用是设计语义），
 * 不在此列；避免把「共用计数」误改成每 TU 一份。*/

struct SP_WEAK_ORACLE_CASE
{
  const char *name;
  int value;
};

extern "C" const SP_WEAK_ORACLE_CASE *sp_weak_oracle_std_cases(void);
extern "C" int sp_weak_oracle_std_count(void);

inline int &wk_oracle_dtor() { static int v = 0; return v; }
inline void wk_oracle_reset() { wk_oracle_dtor() = 0; }

struct WK_ORACLE_TRACKED
{
  int v;
  explicit WK_ORACLE_TRACKED(int __x = 0) : v(__x) {}
  ~WK_ORACLE_TRACKED() { ++wk_oracle_dtor(); }
};

/* task-184（ODR 卫生）：同 shared_ptr_oracle_cases.hpp —— 两侧 ct 别名不同，
 * 同名 struct 不同基类定义违反 ODR。按 WK_ORACLE_USE_STD 按侧改名隔离，
 * 两侧只用 TU 内 typedef 别名 WK_ORACLE_ESFT 引用。*/
#ifdef WK_ORACLE_USE_STD
struct WK_ORACLE_ESFT_STD : ct::enable_shared_from_this<WK_ORACLE_ESFT_STD>
{
  int v;
  WK_ORACLE_ESFT_STD() : v(8) {}
};
typedef WK_ORACLE_ESFT_STD WK_ORACLE_ESFT;
#else
struct WK_ORACLE_ESFT_CXX14 : ct::enable_shared_from_this<WK_ORACLE_ESFT_CXX14>
{
  int v;
  WK_ORACLE_ESFT_CXX14() : v(8) {}
};
typedef WK_ORACLE_ESFT_CXX14 WK_ORACLE_ESFT;
#endif

static inline int wk_case_default()
{
  ct::weak_ptr<int> __w;
  int __v = 0;
  if (__w.expired())
    __v += 1;
  if (__w.use_count() == 0)
    __v += 2;
  if (__w.lock().get() == 0)
    __v += 4;
  return __v;
}

static inline int wk_case_from_shared()
{
  ct::shared_ptr<WK_ORACLE_TRACKED> __sp(new WK_ORACLE_TRACKED(3));
  ct::weak_ptr<WK_ORACLE_TRACKED> __w(__sp);
  int __v = 0;
  if (!__w.expired())
    __v += 1;
  if (__w.use_count() == 1)
    __v += 2;
  ct::shared_ptr<WK_ORACLE_TRACKED> __locked = __w.lock();
  if (__locked.get() == __sp.get())
    __v += 4;
  if (__sp.use_count() == 2)
    __v += 8;
  return __v;
}

static inline int wk_case_expire()
{
  wk_oracle_reset();
  ct::weak_ptr<WK_ORACLE_TRACKED> __w;
  {
    ct::shared_ptr<WK_ORACLE_TRACKED> __sp(new WK_ORACLE_TRACKED(4));
    __w = __sp;
    if (__w.expired())
      return -1;
  }
  int __v = 0;
  if (__w.expired())
    __v += 1;
  if (__w.use_count() == 0)
    __v += 2;
  if (__w.lock().get() == 0)
    __v += 4;
  if (wk_oracle_dtor() == 1)
    __v += 8;
  return __v;
}

static inline int wk_case_copy_and_assign()
{
  ct::shared_ptr<int> __sp(new int(5));
  ct::weak_ptr<int> __w1(__sp);
  ct::weak_ptr<int> __w2(__w1);
  ct::weak_ptr<int> __w3;
  __w3 = __sp;
  ct::weak_ptr<int> __w4;
  __w4 = __w2;
  int __v = 0;
  if (__w1.use_count() == 1)
    __v += 1;
  if (__w2.use_count() == 1)
    __v += 2;
  if (__w3.use_count() == 1)
    __v += 4;
  if (__w4.use_count() == 1)
    __v += 8;
  return __v;
}

static inline int wk_case_reset_and_swap()
{
  ct::shared_ptr<int> __sp(new int(6));
  ct::weak_ptr<int> __w(__sp);
  ct::weak_ptr<int> __e;
  __w.swap(__e);
  int __v = 0;
  if (__w.expired())
    __v += 1;
  if (!__e.expired())
    __v += 2;
  __e.reset();
  if (__e.expired())
    __v += 4;
  return __v;
}

static inline int wk_case_bad_weak()
{
  ct::weak_ptr<int> __w;
  bool __threw = false;
  try
    {
      ct::shared_ptr<int> __sp(__w);
    }
  catch (const ct::bad_weak_ptr &)
    {
      __threw = true;
    }
  return __threw ? 1 : 0;
}

static inline int wk_case_shared_from_weak()
{
  ct::shared_ptr<WK_ORACLE_ESFT> __sp = ct::make_shared<WK_ORACLE_ESFT>();
  ct::weak_ptr<WK_ORACLE_ESFT> __w(__sp);
  ct::shared_ptr<WK_ORACLE_ESFT> __sp2(__w); // 非 nothrow 构造：+1
  if (__sp2.get() != __sp.get())
    return -1;
  return (int)__sp.use_count();
}

static inline int wk_case_enable_shared_from_this()
{
  ct::shared_ptr<WK_ORACLE_ESFT> __sp = ct::make_shared<WK_ORACLE_ESFT>();
  ct::shared_ptr<WK_ORACLE_ESFT> __self = __sp->shared_from_this();
  const WK_ORACLE_ESFT &__cref = *__sp;
  ct::shared_ptr<const WK_ORACLE_ESFT> __cself = __cref.shared_from_this();
  int __v = 0;
  if (__self.get() == __sp.get())
    __v += 1;
  if (__cself.get() == __sp.get())
    __v += 2;
  if (__sp.use_count() == 3)
    __v += 4;
  return __v;
}

static inline int wk_case_owner_before()
{
  ct::shared_ptr<int> __a(new int(1));
  ct::shared_ptr<int> __b(__a);
  ct::shared_ptr<int> __c(new int(2));
  ct::weak_ptr<int> __wa(__a);
  ct::weak_ptr<int> __wb(__b);
  ct::weak_ptr<int> __wc(__c);
  int __v = 0;
  if (!__wa.owner_before(__wb) && !__wb.owner_before(__wa))
    __v += 1;
  if (__wa.owner_before(__wc) != __wc.owner_before(__wa))
    __v += 2;
  ct::owner_less<ct::weak_ptr<int> > __less;
  if (!__less(__wa, __wb) && !__less(__wb, __wa))
    __v += 4;
  return __v;
}

static inline int wk_case_atomic_ops()
{
  ct::shared_ptr<int> __p(new int(1));
  ct::shared_ptr<int> __loaded = ct::atomic_load(&__p);
  int __v = 0;
  if (__loaded.get() == __p.get())
    __v += 1;
  if (__p.use_count() == 2)
    __v += 2;
  ct::shared_ptr<int> __next(new int(2));
  ct::atomic_store(&__p, __next);
  if (__p.get() == __next.get())
    __v += 4;
  ct::shared_ptr<int> __old = ct::atomic_exchange(&__p, __next);
  if (__old.get() == __next.get())
    __v += 8;
  ct::shared_ptr<int> __expected(__p);
  ct::shared_ptr<int> __desired(new int(3));
  if (ct::atomic_compare_exchange_strong(&__p, &__expected, __desired))
    __v += 16;
  if (__p.get() == __desired.get())
    __v += 32;
  ct::shared_ptr<int> __wrong(new int(4));
  ct::shared_ptr<int> __exp2(__wrong);
  if (!ct::atomic_compare_exchange_strong(&__p, &__exp2, __desired))
    __v += 64;
  return __v;
}

#define SP_WEAK_ORACLE_CASE_LIST(X)                      \
  X(default_ctor, wk_case_default())                     \
  X(from_shared, wk_case_from_shared())                  \
  X(expire, wk_case_expire())                            \
  X(copy_and_assign, wk_case_copy_and_assign())          \
  X(reset_and_swap, wk_case_reset_and_swap())            \
  X(bad_weak, wk_case_bad_weak())                        \
  X(shared_from_weak, wk_case_shared_from_weak())        \
  X(enable_shared_from_this, wk_case_enable_shared_from_this()) \
  X(owner_before, wk_case_owner_before())                \
  X(atomic_ops, wk_case_atomic_ops())

#endif /* CXX14_TESTS_SMART_PTR_WEAK_PTR_ORACLE_CASES_HPP */
