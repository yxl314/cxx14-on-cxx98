/* ===========================================================================
 * src/tests/unit/smart_ptr/oracle/shared_ptr_oracle_cases.hpp
 *
 * 双标准 oracle 差分（shared_ptr 组）共享用例表。
 * 两侧分别定义 `namespace ct = std;` / `namespace ct = cxx14;`，只经 `ct::`。
 * 断言对象：shared_ptr 的构造/计数/重置/make_shared/allocate_shared/数组删除/
 * 转换与比较/get_deleter/别名构造/unique_ptr 互操作（[util.smartptr.shared]）。
 * =========================================================================== */
#ifndef CXX14_TESTS_SMART_PTR_SHARED_PTR_ORACLE_CASES_HPP
#define CXX14_TESTS_SMART_PTR_SHARED_PTR_ORACLE_CASES_HPP 1

/* task-163（ODR 卫生）：**用例函数**改 static inline（TU 内链接）。两侧 TU 以不同
 * 侧别名（cxx14/std、ct:: 等）实例化同一头 → 用例函数同名不同体，全局 inline
 * 违反 ODR 且判定受链接顺序/内联影响（tuple_core 同模式）。**本文件内的共享
 * 计数/辅助设施保持 inline**（同名同体、函数内 static 跨 TU 共用是设计语义），
 * 不在此列；避免把「共用计数」误改成每 TU 一份。*/

/* ---------------------------------------------------------------------------
 * 数组删除用例（array_delete）的可移植性（task-140）：
 *   本用例只需 C++11 的 `shared_ptr<T>(T*, D)` 形态（deleter 里 `delete[]`），
 *   所有 C++14 参考侧实现（libstdc++ 4.4+/libc++/MSVC STL）都提供；**不再**依赖
 *   C++17 的 shared_ptr<T[]> 数组特化。
 *   历史：本表曾按宿主 `__GLIBCXX__ >= 20170101` 在头内 `#if` 增删该行——在
 *   单编译器构建里两侧一致，但 centos6 el6_ci 是混合编译器口径（被测 TU 用
 *   g++4.4 旧宿主、stdref 用现代 g++ 新宿主）→ 两个 TU 得到不同宏值、用例表
 *   长/行值分裂，oracle 比对必然 FAIL（task-140 定性为 D 类 oracle 表分裂）。
 *   修法：表行恒存在，两侧各自求值；宿主无 C++11 deleter 形态的兼容层属于
 *   契约外，不进入本表。
 * --------------------------------------------------------------------------- */
struct SP_SHARED_ORACLE_CASE
{
  const char *name;
  int value;
};

extern "C" const SP_SHARED_ORACLE_CASE *sp_shared_oracle_std_cases(void);
extern "C" int sp_shared_oracle_std_count(void);

inline int &sh_oracle_alive() { static int v = 0; return v; }
inline int &sh_oracle_dtor() { static int v = 0; return v; }
inline int &sh_oracle_del_calls() { static int v = 0; return v; }
inline void sh_oracle_reset()
{
  sh_oracle_alive() = 0;
  sh_oracle_dtor() = 0;
  sh_oracle_del_calls() = 0;
}

struct SH_ORACLE_TRACKED
{
  int v;
  explicit SH_ORACLE_TRACKED(int __x = 0) : v(__x) { ++sh_oracle_alive(); }
  SH_ORACLE_TRACKED(const SH_ORACLE_TRACKED &__o) : v(__o.v)
  {
    ++sh_oracle_alive();
  }
  ~SH_ORACLE_TRACKED()
  {
    --sh_oracle_alive();
    ++sh_oracle_dtor();
  }
};

struct SH_ORACLE_DEL
{
  int tag;
  SH_ORACLE_DEL() : tag(11) {}
  void operator()(int *__p) const
  {
    ++sh_oracle_del_calls();
    delete __p;
  }
};

struct SH_ORACLE_NULL_DEL
{
  void operator()(int *__p) const
  {
    ++sh_oracle_del_calls();
    delete __p; // delete null 合法
  }
};

/* 数组删除：C++17 的 shared_ptr<T[]> 在 C++14 参考侧（libc++）不可用，
 * 本用例改用 C++11 兼容的 shared_ptr<T> + 自定义 delete[] deleter 覆盖
 * 同一语义（控制块调 delete[]、逐元素析构）。cxx14 对 shared_ptr<T[]> 的
 * 支持由 shared_ptr_bug_array_delete_test.cpp 单独覆盖。 */
struct SH_ORACLE_ARRAY_DEL
{
  void operator()(SH_ORACLE_TRACKED *__p) const
  {
    ++sh_oracle_del_calls();
    delete [] __p;
  }
};

struct SH_ORACLE_BASE
{
  int b;
  SH_ORACLE_BASE() : b(3) {}
  virtual ~SH_ORACLE_BASE() {}
};

struct SH_ORACLE_DERIVED : SH_ORACLE_BASE
{
  int d;
  SH_ORACLE_DERIVED() : d(4) {}
};

/* task-184（ODR 卫生）：本头被两侧 TU include，ct 分别别名 cxx14/std。
 * 若 struct 同名同基类名，则两侧是"同名类型不同定义"（基类不同）→ ODR 违规
 * （-flto -Wodr 实证）。按侧改名隔离：stdref TU 定义 SH_ORACLE_USE_STD 后看到
 * *_STD，cxx14 侧看到 *_CXX14；两侧仅通过 TU 内 typedef 别名 SH_ORACLE_ESFT
 * 引用（typedef 无链接属性，不构成 ODR 实体）。*/
#ifdef SH_ORACLE_USE_STD
struct SH_ORACLE_ESFT_STD : ct::enable_shared_from_this<SH_ORACLE_ESFT_STD>
{
  int v;
  SH_ORACLE_ESFT_STD() : v(9) {}
};
typedef SH_ORACLE_ESFT_STD SH_ORACLE_ESFT;
#else
struct SH_ORACLE_ESFT_CXX14 : ct::enable_shared_from_this<SH_ORACLE_ESFT_CXX14>
{
  int v;
  SH_ORACLE_ESFT_CXX14() : v(9) {}
};
typedef SH_ORACLE_ESFT_CXX14 SH_ORACLE_ESFT;
#endif

struct SH_ORACLE_MULTI
{
  int sum;
  SH_ORACLE_MULTI(int a, int b, int c, int d, int e, int f, int g, int h)
  : sum(a + b + c + d + e + f + g + h) {}
};

static inline int sh_case_default()
{
  ct::shared_ptr<int> __p;
  return ((__p.get() == 0) && (__p.use_count() == 0)) ? 1 : 0;
}

static inline int sh_case_raw_value()
{
  ct::shared_ptr<int> __p(new int(7));
  if (__p.get() == 0 || *__p != 7)
    return -1;
  return (int)__p.use_count();
}

static inline int sh_case_copy_count()
{
  ct::shared_ptr<int> __a(new int(1));
  ct::shared_ptr<int> __b(__a);
  ct::shared_ptr<int> __c(__a);
  if (__a.use_count() != 3 || __b.use_count() != 3 || __c.use_count() != 3)
    return -1;
  return 1;
}

static inline int sh_case_reset_dtor()
{
  sh_oracle_reset();
  {
    ct::shared_ptr<SH_ORACLE_TRACKED> __p(new SH_ORACLE_TRACKED(2));
    __p.reset(new SH_ORACLE_TRACKED(3));
    if (sh_oracle_dtor() != 1)
      return -1;
  }
  return sh_oracle_dtor();
}

static inline int sh_case_make_shared()
{
  ct::shared_ptr<SH_ORACLE_TRACKED> __p
      = ct::make_shared<SH_ORACLE_TRACKED>(31);
  if (__p->v != 31)
    return -1;
  return (int)__p.use_count();
}

static inline int sh_case_make_shared_arity8()
{
  ct::shared_ptr<SH_ORACLE_MULTI> __p
      = ct::make_shared<SH_ORACLE_MULTI>(1, 2, 3, 4, 5, 6, 7, 8);
  return __p->sum;
}

static inline int sh_case_allocate_shared()
{
  ct::shared_ptr<SH_ORACLE_MULTI> __p
      = ct::allocate_shared<SH_ORACLE_MULTI>(std::allocator<SH_ORACLE_MULTI>(),
                                            1, 2, 3, 4, 5, 6, 7, 8);
  return __p->sum;
}

static inline int sh_case_array_delete()
{
  sh_oracle_reset();
  {
    ct::shared_ptr<SH_ORACLE_TRACKED> __a(new SH_ORACLE_TRACKED[3],
                                         SH_ORACLE_ARRAY_DEL());
    if (__a.use_count() != 1)
      return -1;
  }
  return sh_oracle_dtor();
}

static inline int sh_case_casts()
{
  ct::shared_ptr<SH_ORACLE_DERIVED> __d(new SH_ORACLE_DERIVED());
  ct::shared_ptr<SH_ORACLE_BASE> __b
      = ct::static_pointer_cast<SH_ORACLE_BASE>(__d);
  if (__b.get() != static_cast<SH_ORACLE_BASE *>(__d.get()))
    return -1;
  ct::shared_ptr<const SH_ORACLE_BASE> __cb(__b);
  ct::shared_ptr<SH_ORACLE_BASE> __nb
      = ct::const_pointer_cast<SH_ORACLE_BASE>(__cb);
  if (__nb.get() != __b.get())
    return -2;
  ct::shared_ptr<SH_ORACLE_DERIVED> __dd
      = ct::dynamic_pointer_cast<SH_ORACLE_DERIVED>(__b);
  if (__dd.get() != __d.get())
    return -3;
  ct::shared_ptr<SH_ORACLE_BASE> __plain(new SH_ORACLE_BASE());
  ct::shared_ptr<SH_ORACLE_DERIVED> __fail
      = ct::dynamic_pointer_cast<SH_ORACLE_DERIVED>(__plain);
  if (__fail.get() != 0)
    return -4;
  return 1;
}

static inline int sh_case_compare()
{
  ct::shared_ptr<int> __a(new int(1));
  ct::shared_ptr<int> __b(__a);
  ct::shared_ptr<int> __n;
  ct::shared_ptr<int> __c(new int(2));
  int __v = 0;
  if (__a == __b)
    __v += 1;
  if (__a != __c)
    __v += 2;
  if (__n == 0)
    __v += 4;
  if (__a != 0)
    __v += 8;
  if ((__a < __c) || (__c < __a))
    __v += 16;
  if (__a <= __b && __a >= __b)
    __v += 32;
  return __v;
}

static inline int sh_case_get_deleter()
{
  sh_oracle_reset();
  {
    ct::shared_ptr<int> __p(new int(1), SH_ORACLE_DEL());
    SH_ORACLE_DEL *__d = ct::get_deleter<SH_ORACLE_DEL>(__p);
    if (__d == 0)
      return -1;
    if (__d->tag != 11)
      return -2;
    if (ct::get_deleter<SH_ORACLE_NULL_DEL>(__p) != 0)
      return -3;
  }
  return sh_oracle_del_calls();
}

static inline int sh_case_null_pointer_with_deleter()
{
  sh_oracle_reset();
  {
    ct::shared_ptr<int> __p(static_cast<int *>(0), SH_ORACLE_NULL_DEL());
    if (__p.get() != 0)
      return -1;
    if (__p.use_count() != 1)
      return -2;
  }
  return sh_oracle_del_calls();
}

static inline int sh_case_alias()
{
  ct::shared_ptr<SH_ORACLE_DERIVED> __d(new SH_ORACLE_DERIVED());
  ct::shared_ptr<int> __alias(__d, &__d->d);
  if (__alias.get() != &__d->d)
    return -1;
  if (__alias.use_count() != 2)
    return -2;
  return *__alias;
}

static inline int sh_case_from_unique()
{
  ct::unique_ptr<int> __u(new int(17));
  ct::shared_ptr<int> __p(ct::move(__u));
  if (__p.get() == 0 || *__p != 17 || __u.get() != 0)
    return -1;
  return (int)__p.use_count();
}

static inline int sh_case_esft()
{
  ct::shared_ptr<SH_ORACLE_ESFT> __p = ct::make_shared<SH_ORACLE_ESFT>();
  ct::shared_ptr<SH_ORACLE_ESFT> __self = __p->shared_from_this();
  if (__self.get() != __p.get())
    return -1;
  return (int)__p.use_count();
}

static inline int sh_case_swap()
{
  ct::shared_ptr<int> __a(new int(1));
  ct::shared_ptr<int> __b(new int(2));
  __a.swap(__b);
  return (*__a == 2 && *__b == 1) ? 1 : 0;
}

static inline int sh_case_owner_less()
{
  ct::shared_ptr<int> __a(new int(1));
  ct::shared_ptr<int> __b(__a);
  ct::shared_ptr<int> __c(new int(2));
  int __v = 0;
  if (!__a.owner_before(__b) && !__b.owner_before(__a))
    __v += 1;
  if (__a.owner_before(__c) != __c.owner_before(__a))
    __v += 2;
  ct::owner_less<ct::shared_ptr<int> > __less;
  if (!__less(__a, __b) && !__less(__b, __a))
    __v += 4;
  return __v;
}


#define SP_SHARED_ORACLE_CASE_LIST(X)                       \
  X(default_ctor, sh_case_default())                        \
  X(raw_value, sh_case_raw_value())                         \
  X(copy_count, sh_case_copy_count())                       \
  X(reset_dtor, sh_case_reset_dtor())                       \
  X(make_shared, sh_case_make_shared())                     \
  X(make_shared_arity8, sh_case_make_shared_arity8())       \
  X(allocate_shared, sh_case_allocate_shared())             \
  X(array_delete, sh_case_array_delete())                    \
  X(casts, sh_case_casts())                                 \
  X(compare, sh_case_compare())                             \
  X(get_deleter, sh_case_get_deleter())                     \
  X(null_pointer_with_deleter, sh_case_null_pointer_with_deleter()) \
  X(alias, sh_case_alias())                                 \
  X(from_unique, sh_case_from_unique())                     \
  X(esft, sh_case_esft())                                   \
  X(swap, sh_case_swap())                                   \
  X(owner_less, sh_case_owner_less())

#endif /* CXX14_TESTS_SMART_PTR_SHARED_PTR_ORACLE_CASES_HPP */
