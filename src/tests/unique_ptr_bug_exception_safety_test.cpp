// ===========================================================================
// src/tests/unique_ptr_bug_exception_safety_test.cpp
//
// 缺陷回归：unique_ptr 移动族的异常安全。
//
// 缺陷（修复前）：
//   GCC 6.4 的移动构造/转换移动构造是 `noexcept`（先 release() 再构造 tuple）。
//   C++98 没有 noexcept，原实现照搬“先 release 后构造拷贝删除器”的顺序：
//   若删除器拷贝（或删除器转换）抛出，源 unique_ptr 已被 release、指针既不在
//   源里也没进入目标，**指针泄漏且调用方无法取回**。
//
// 修复：改为「先用空指针 + 拷贝删除器构造存储，再搬运指针并置空源」。
//   删除器拷贝/转换抛出时源对象尚未被改动（强异常安全）；搬运指针的步骤
//   只含指针拷贝，抛出也不会丢失所有权（先赋值目标、后置空源）。
//
// 本 TU 覆盖：
//   * 单对象/数组移动构造中删除器拷贝抛出 → 源保持原指针，无泄漏；
//   * 转换移动构造中删除器转换抛出 → 源保持原指针；
//   * 移动赋值中删除器赋值抛出 → 目标已接管新指针（不泄漏、不双 free）；
//   * (pointer, const D&) 构造中删除器拷贝抛出 → 库不删除指针（所有权仍在
//     调用方），调用方释放后计数配平；
//   * reset 的删除器抛出 → 新指针已由 unique_ptr 持有，后续析构不泄漏/不双
//   free；
//   * make_unique 元素构造抛出 → new 表达式回收内存、已构造元素被析构。
//
// 编译（C++98，三端 0 警告）：
//   g++ -std=c++98 -Wall -Wextra -pedantic -Werror -I src/include <本文件>
// ===========================================================================

#include <cstddef>
#include <cstdio>
#include <cstdlib>

#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace uptest_exc
{

int g_failures = 0;

void
check_impl(bool __cond, const char *__expr, const char *__file, int __line)
{
  if (!__cond)
    {
      std::printf("FAIL %s:%d: %s\n", __file, __line, __expr);
      ++g_failures;
    }
}

#define CHECK(cond) check_impl((cond), #cond, __FILE__, __LINE__)

/* ─────────────────────────── 计数对象 ─────────────────────────── */

struct Obj
{
  static int live;  // 存活对象数（构造 +，删除 -）
  static int n_new; // operator new 次数
  static int n_del; // operator delete 次数
  static int n_newarr;
  static int n_delarr;
  static int throw_at; // 第几个构造抛异常（0 = 不抛）
  static int n_ctor;

  int v;

  Obj() : v(0)
  {
    maybe_throw();
    ++live;
  }
  explicit Obj(int __v) : v(__v)
  {
    maybe_throw();
    ++live;
  }
  ~Obj() { --live; }

  static void
  maybe_throw()
  {
    ++n_ctor;
    if (throw_at > 0 && n_ctor == throw_at)
      throw 17;
  }

  static void *
  operator new(std::size_t __n) throw()
  {
    ++n_new;
    return std::malloc(__n ? __n : 1);
  }
  static void
  operator delete(void *__p) throw()
  {
    if (__p)
      {
        ++n_del;
        std::free(__p);
      }
  }
  static void *
  operator new[](std::size_t __n) throw()
  {
    ++n_newarr;
    return std::malloc(__n ? __n : 1);
  }
  static void
  operator delete[](void *__p) throw()
  {
    if (__p)
      {
        ++n_delarr;
        std::free(__p);
      }
  }
};

int Obj::live = 0;
int Obj::n_new = 0;
int Obj::n_del = 0;
int Obj::n_newarr = 0;
int Obj::n_delarr = 0;
int Obj::throw_at = 0;
int Obj::n_ctor = 0;

struct ThrowCopyDel
{
  static int throw_on; // 第几次拷贝抛（0 = 不抛）
  static int copies;

  int tag;

  ThrowCopyDel() : tag(0) {}
  ThrowCopyDel(const ThrowCopyDel &__o) : tag(__o.tag)
  {
    ++copies;
    if (throw_on > 0 && copies >= throw_on)
      throw 18;
  }
  void
  operator()(Obj *__p) const
  {
    delete __p;
  }
};

int ThrowCopyDel::throw_on = 0;
int ThrowCopyDel::copies = 0;

struct ArrThrowCopyDel
{
  static int throw_on;
  static int copies;

  int tag;

  ArrThrowCopyDel() : tag(0) {}
  ArrThrowCopyDel(const ArrThrowCopyDel &__o) : tag(__o.tag)
  {
    ++copies;
    if (throw_on > 0 && copies >= throw_on)
      throw 19;
  }
  void
  operator()(Obj *__p) const
  {
    delete[] __p;
  }
};

int ArrThrowCopyDel::throw_on = 0;
int ArrThrowCopyDel::copies = 0;

// 有抛出能力的删除器拷贝赋值（用于移动赋值异常安全）。
struct ThrowAssignDel
{
  static int throw_on;
  static int assigns;

  int tag;

  ThrowAssignDel() : tag(0) {}
  explicit ThrowAssignDel(int __t) : tag(__t) {}
  ThrowAssignDel(const ThrowAssignDel &__o) : tag(__o.tag) {}

  ThrowAssignDel &
  operator=(const ThrowAssignDel &__o)
  {
    ++assigns;
    if (throw_on > 0 && assigns >= throw_on)
      throw 20;
    tag = __o.tag;
    return *this;
  }

  void
  operator()(Obj *__p) const
  {
    delete __p;
  }
};

int ThrowAssignDel::throw_on = 0;
int ThrowAssignDel::assigns = 0;

// 删除器转换：DrvDel -> BaseDel，转换构造可抛。
struct BaseObj
{
  virtual ~BaseObj() {}
  int v;
  BaseObj() : v(0) {}
};
struct DrvObj : BaseObj
{
  DrvObj() { v = 9; }
};

struct DrvDel
{
  DrvDel() {}
  DrvDel(const DrvDel &) {}
  template <typename _Tp>
  void
  operator()(_Tp *__p) const
  {
    delete __p;
  }
};

struct BaseDel
{
  static int throw_on;
  static int convs;

  BaseDel() {}
  BaseDel(const BaseDel &) {}
  BaseDel(const DrvDel &)
  {
    ++convs;
    if (throw_on > 0 && convs >= throw_on)
      throw 21;
  }
  void
  operator()(BaseObj *__p) const
  {
    delete __p;
  }
};

int BaseDel::throw_on = 0;
int BaseDel::convs = 0;

void
reset_counters()
{
  Obj::live = 0;
  Obj::n_new = Obj::n_del = Obj::n_newarr = Obj::n_delarr = 0;
  Obj::throw_at = 0;
  Obj::n_ctor = 0;
  ThrowCopyDel::throw_on = 0;
  ThrowCopyDel::copies = 0;
  ArrThrowCopyDel::throw_on = 0;
  ArrThrowCopyDel::copies = 0;
  ThrowAssignDel::throw_on = 0;
  ThrowAssignDel::assigns = 0;
  BaseDel::throw_on = 0;
  BaseDel::convs = 0;
}

/* ─────────────────────────── 测试段 ─────────────────────────── */

// 单对象移动构造：删除器拷贝抛异常 → 源仍持有原指针，无泄漏
void
test_move_ctor_deleter_throws()
{
  reset_counters();
  {
    cxx14::unique_ptr<Obj, ThrowCopyDel> a(new Obj(1), ThrowCopyDel());
    Obj *raw = a.get();
    ThrowCopyDel::throw_on = ThrowCopyDel::copies + 1;
    bool caught = false;
    try
      {
        cxx14::unique_ptr<Obj, ThrowCopyDel> b(cxx14::move(a));
        (void)b;
      }
    catch (...)
      {
        caught = true;
      }
    ThrowCopyDel::throw_on = 0;
    CHECK(caught);
    CHECK(a.get() == raw); // 强异常安全：源未被改动
  }
  CHECK(Obj::live == 0);
  CHECK(Obj::n_new == Obj::n_del);
}

// 数组移动构造：同上
void
test_array_move_ctor_deleter_throws()
{
  reset_counters();
  {
    cxx14::unique_ptr<Obj[], ArrThrowCopyDel> a(new Obj[2], ArrThrowCopyDel());
    Obj *raw = a.get();
    ArrThrowCopyDel::throw_on = ArrThrowCopyDel::copies + 1;
    bool caught = false;
    try
      {
        cxx14::unique_ptr<Obj[], ArrThrowCopyDel> b(cxx14::move(a));
        (void)b;
      }
    catch (...)
      {
        caught = true;
      }
    ArrThrowCopyDel::throw_on = 0;
    CHECK(caught);
    CHECK(a.get() == raw);
  }
  CHECK(Obj::live == 0);
  CHECK(Obj::n_newarr == Obj::n_delarr);
}

// 转换移动构造：删除器转换抛异常 → 源仍持有原指针
void
test_converting_move_ctor_throws()
{
  reset_counters();
  {
    cxx14::unique_ptr<DrvObj, DrvDel> d(new DrvObj, DrvDel());
    DrvObj *raw = d.get();
    BaseDel::throw_on = 1;
    bool caught = false;
    try
      {
        cxx14::unique_ptr<BaseObj, BaseDel> b(cxx14::move(d));
        (void)b;
      }
    catch (...)
      {
        caught = true;
      }
    BaseDel::throw_on = 0;
    CHECK(caught);
    CHECK(d.get() == raw);
  }
  CHECK(BaseDel::convs == 1);
}

// 移动赋值：删除器赋值抛异常 → 目标已接管新指针（不泄漏、不双 free）
void
test_move_assign_deleter_throws()
{
  reset_counters();
  {
    ThrowAssignDel d1(1);
    ThrowAssignDel d2(2);
    cxx14::unique_ptr<Obj, ThrowAssignDel> a(new Obj(1), d1);
    cxx14::unique_ptr<Obj, ThrowAssignDel> b(new Obj(2), d2);
    ThrowAssignDel::throw_on = ThrowAssignDel::assigns + 1;
    bool caught = false;
    try
      {
        b = cxx14::move(a);
      }
    catch (...)
      {
        caught = true;
      }
    ThrowAssignDel::throw_on = 0;
    CHECK(caught);
    CHECK(b.get() != 0); // 新指针已归目标所有
    CHECK(a.get() == 0); // 源已交出
  }
  CHECK(Obj::live == 0);
  CHECK(Obj::n_new == Obj::n_del);
}

// (pointer, const D&) 构造：删除器拷贝抛异常 → 库不删除指针（文档化语义：
// 所有权仍归调用方），调用方释放后计数配平、无双 free。
void
test_value_ctor_deleter_throws()
{
  reset_counters();
  Obj *raw = new Obj(3);
  ThrowCopyDel::throw_on = 1;
  bool caught = false;
  try
    {
      cxx14::unique_ptr<Obj, ThrowCopyDel> p(raw, ThrowCopyDel());
      (void)p;
    }
  catch (...)
    {
      caught = true;
    }
  ThrowCopyDel::throw_on = 0;
  CHECK(caught);
  CHECK(Obj::live == 1); // 库未删除
  delete raw;            // 调用方负责
  CHECK(Obj::live == 0);
  CHECK(Obj::n_new == Obj::n_del);
}

// reset 中删除器抛异常：新指针已归 unique_ptr 持有，后续析构不泄漏/不双 free
struct ThrowingResetDel
{
  static int throw_after;
  void
  operator()(Obj *__p) const
  {
    delete __p;
    if (throw_after-- > 0)
      throw 22;
  }
};

int ThrowingResetDel::throw_after = 0;

void
test_reset_deleter_throws()
{
  reset_counters();
  {
    cxx14::unique_ptr<Obj, ThrowingResetDel> p(new Obj(1));
    ThrowingResetDel::throw_after = 1;
    bool caught = false;
    try
      {
        p.reset(new Obj(2));
      }
    catch (...)
      {
        caught = true;
      }
    ThrowingResetDel::throw_after = 0;
    CHECK(caught);
    CHECK(p.get() != 0); // reset 先接管新指针，再删旧值
  }
  CHECK(Obj::live == 0);
  CHECK(Obj::n_new == Obj::n_del);
}

// make_unique：元素构造抛异常 → new 表达式回收内存、已构造元素被析构
void
test_make_unique_throws()
{
  reset_counters();
  Obj::throw_at = 1;
  Obj::n_ctor = 0;
  bool caught = false;
  try
    {
      cxx14::unique_ptr<Obj> p(cxx14::make_unique<Obj>(5));
      (void)p;
    }
  catch (...)
    {
      caught = true;
    }
  Obj::throw_at = 0;
  CHECK(caught);
  CHECK(Obj::live == 0);
  CHECK(Obj::n_new == Obj::n_del);

  reset_counters();
  Obj::throw_at = 3; // 第 3 个元素构造抛（前 2 个已构造）
  Obj::n_ctor = 0;
  caught = false;
  try
    {
      cxx14::unique_ptr<Obj[]> p(cxx14::make_unique<Obj[]>(5));
      (void)p;
    }
  catch (...)
    {
      caught = true;
    }
  Obj::throw_at = 0;
  CHECK(caught);
  CHECK(Obj::live == 0); // 已构造的 2 个元素被析构
  CHECK(Obj::n_newarr == Obj::n_delarr);
}

} // namespace uptest_exc

int
main()
{
  uptest_exc::test_move_ctor_deleter_throws();
  uptest_exc::test_array_move_ctor_deleter_throws();
  uptest_exc::test_converting_move_ctor_throws();
  uptest_exc::test_move_assign_deleter_throws();
  uptest_exc::test_value_ctor_deleter_throws();
  uptest_exc::test_reset_deleter_throws();
  uptest_exc::test_make_unique_throws();

  if (uptest_exc::g_failures == 0)
    {
      std::printf("unique_ptr_bug_exception_safety_test: all checks passed\n");
      return 0;
    }
  std::printf("unique_ptr_bug_exception_safety_test: %d failure(s)\n",
              uptest_exc::g_failures);
  return 1;
}
