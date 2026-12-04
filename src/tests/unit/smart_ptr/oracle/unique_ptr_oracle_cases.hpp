/* ===========================================================================
 * src/tests/unit/smart_ptr/oracle/unique_ptr_oracle_cases.hpp
 *
 * 双标准 oracle 差分（unique_ptr 组）共享用例表。
 * 两侧在 include 前各自定义 `namespace ct = std;` / `namespace ct = cxx14;`，
 * 用例实现只经 `ct::`。纯 C++98 语法（C++14 参考侧同样可编译）。
 *
 * 断言对象：unique_ptr 的构造/移动/释放/数组/删除器/比较等 [unique.ptr] 语义。
 * =========================================================================== */
#ifndef CXX14_TESTS_SMART_PTR_UNIQUE_PTR_ORACLE_CASES_HPP
#define CXX14_TESTS_SMART_PTR_UNIQUE_PTR_ORACLE_CASES_HPP 1

/* task-163（ODR 卫生）：**用例函数**改 static inline（TU 内链接）。两侧 TU 以不同
 * 侧别名（cxx14/std、ct:: 等）实例化同一头 → 用例函数同名不同体，全局 inline
 * 违反 ODR 且判定受链接顺序/内联影响（tuple_core 同模式）。**本文件内的共享
 * 计数/辅助设施保持 inline**（同名同体、函数内 static 跨 TU 共用是设计语义），
 * 不在此列；避免把「共用计数」误改成每 TU 一份。*/

struct SP_UNIQUE_ORACLE_CASE
{
  const char *name;
  int value;
};

extern "C" const SP_UNIQUE_ORACLE_CASE *sp_unique_oracle_std_cases(void);
extern "C" int sp_unique_oracle_std_count(void);

/* ---- 用例共享的计数设施（函数内静态，避免多 TU 重复定义） ---- */
inline int &up_oracle_alive() { static int v = 0; return v; }
inline int &up_oracle_dtor() { static int v = 0; return v; }
inline int &up_oracle_del_calls() { static int v = 0; return v; }
inline void up_oracle_reset()
{
  up_oracle_alive() = 0;
  up_oracle_dtor() = 0;
  up_oracle_del_calls() = 0;
}

struct UP_ORACLE_TRACKED
{
  int v;
  explicit UP_ORACLE_TRACKED(int __x = 0) : v(__x) { ++up_oracle_alive(); }
  UP_ORACLE_TRACKED(const UP_ORACLE_TRACKED &__o) : v(__o.v)
  {
    ++up_oracle_alive();
  }
  ~UP_ORACLE_TRACKED()
  {
    --up_oracle_alive();
    ++up_oracle_dtor();
  }
};

struct UP_ORACLE_DEL
{
  void operator()(int *__p) const
  {
    ++up_oracle_del_calls();
    delete __p;
  }
};

struct UP_ORACLE_BASE
{
  int b;
  UP_ORACLE_BASE() : b(3) {}
  virtual ~UP_ORACLE_BASE() {}
};

struct UP_ORACLE_DERIVED : UP_ORACLE_BASE
{
  int d;
  UP_ORACLE_DERIVED() : d(4) {}
};

/* ---- 用例实现：返回 int，两侧逐项比对 ---- */
static inline int up_case_default()
{
  ct::unique_ptr<int> __p;
  return (__p.get() == 0 && !__p) ? 1 : 0;
}

static inline int up_case_raw_value()
{
  ct::unique_ptr<int> __p(new int(7));
  return *__p;
}

static inline int up_case_ptr_observers()
{
  int __v = 0;
  {
    ct::unique_ptr<int> __p(new int(5));
    if (__p.get() != 0)
      __v += 1;
    if (*__p == 5)
      __v += 2;
    if (__p.operator->() == __p.get())
      __v += 4;
  }
  return __v;
}

static inline int up_case_custom_deleter()
{
  up_oracle_reset();
  {
    ct::unique_ptr<int, UP_ORACLE_DEL> __p(new int(1), UP_ORACLE_DEL());
    if (*__p != 1)
      return -1;
  }
  return up_oracle_del_calls();
}

static inline int up_case_release()
{
  ct::unique_ptr<int> __p(new int(7));
  int *__raw = __p.release();
  int __v = 0;
  if (__raw != 0 && *__raw == 7)
    __v += 1;
  if (__p.get() == 0)
    __v += 2;
  delete __raw;
  return __v;
}

static inline int up_case_reset()
{
  up_oracle_reset();
  {
    ct::unique_ptr<UP_ORACLE_TRACKED> __p(new UP_ORACLE_TRACKED(2));
    __p.reset(new UP_ORACLE_TRACKED(3));
    if (__p->v == 3 && up_oracle_dtor() == 1)
      return 1;
  }
  return 0;
}

static inline int up_case_move()
{
  ct::unique_ptr<int> __a(new int(42));
  ct::unique_ptr<int> __b(ct::move(__a));
  if (__a.get() != 0)
    return -1;
  if (__b.get() == 0 || *__b != 42)
    return -2;
  ct::unique_ptr<int> __c;
  __c = ct::move(__b);
  return (__b.get() == 0 && __c.get() != 0 && *__c == 42) ? 1 : 0;
}

static inline int up_case_swap()
{
  ct::unique_ptr<int> __a(new int(1));
  ct::unique_ptr<int> __b(new int(2));
  __a.swap(__b);
  return (*__a == 2 && *__b == 1) ? 1 : 0;
}

static inline int up_case_compare()
{
  ct::unique_ptr<int> __a(new int(1));
  ct::unique_ptr<int> __b(new int(1));
  ct::unique_ptr<int> __n;
  int __v = 0;
  if (__a == __a)
    __v += 1;
  if (__a != __b)
    __v += 2;
  if (__n == 0)
    __v += 4;
  if (__a != 0)
    __v += 8;
  if ((__a < __b) || (__b < __a))
    __v += 16;
  return __v;
}

static inline int up_case_convert_move()
{
  ct::unique_ptr<UP_ORACLE_DERIVED> __d(new UP_ORACLE_DERIVED());
  ct::unique_ptr<UP_ORACLE_BASE> __b(ct::move(__d));
  if (__d.get() != 0 || __b.get() == 0)
    return -1;
  return __b->b + static_cast<UP_ORACLE_BASE *>(__b.get())->b;
}

static inline int up_case_array_value()
{
  ct::unique_ptr<int[]> __a(new int[3]);
  __a[0] = 5;
  __a[1] = 6;
  __a[2] = 7;
  return __a[0] + __a[1] + __a[2];
}

static inline int up_case_array_dtor()
{
  up_oracle_reset();
  {
    ct::unique_ptr<UP_ORACLE_TRACKED[]> __a(new UP_ORACLE_TRACKED[3]);
    if (up_oracle_alive() != 3)
      return -1;
  }
  return up_oracle_dtor();
}

static inline int up_case_array_move()
{
  ct::unique_ptr<int[]> __a(new int[2]);
  __a[0] = 8;
  __a[1] = 9;
  ct::unique_ptr<int[]> __b(ct::move(__a));
  if (__a.get() != 0)
    return -1;
  return __b[0] + __b[1];
}

static inline int up_case_make_unique()
{
  ct::unique_ptr<int> __p(ct::make_unique<int>(21));
  return *__p;
}

static inline int up_case_make_unique_array()
{
  ct::unique_ptr<int[]> __a(ct::make_unique<int[]>(4));
  __a[3] = 12;
  return __a[3] + __a[0];
}

static inline int up_case_get_deleter()
{
  up_oracle_reset();
  {
    ct::unique_ptr<int, UP_ORACLE_DEL> __p(new int(1), UP_ORACLE_DEL());
    const UP_ORACLE_DEL &__d = __p.get_deleter();
    (void)__d;
  }
  return up_oracle_del_calls();
}

#define SP_UNIQUE_ORACLE_CASE_LIST(X)                 \
  X(default_ctor, up_case_default())                  \
  X(raw_value, up_case_raw_value())                   \
  X(ptr_observers, up_case_ptr_observers())           \
  X(custom_deleter, up_case_custom_deleter())         \
  X(release, up_case_release())                       \
  X(reset, up_case_reset())                           \
  X(move, up_case_move())                             \
  X(swap, up_case_swap())                             \
  X(compare, up_case_compare())                       \
  X(convert_move, up_case_convert_move())             \
  X(array_value, up_case_array_value())               \
  X(array_dtor, up_case_array_dtor())                 \
  X(array_move, up_case_array_move())                 \
  X(make_unique, up_case_make_unique())               \
  X(make_unique_array, up_case_make_unique_array())   \
  X(get_deleter, up_case_get_deleter())

#endif /* CXX14_TESTS_SMART_PTR_UNIQUE_PTR_ORACLE_CASES_HPP */
