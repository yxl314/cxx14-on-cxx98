// ===========================================================================
// src/tests/unique_ptr_bug_fancy_pointer_test.cpp
//
// 缺陷回归：pointer 为“类类型花式指针”时 unique_ptr 无法使用。
//
// 缺陷（修复前）：
//   GCC 6.4 的空值判定写作 `if (__ptr != nullptr)`。C++98 侧 nullptr 是
//   cxx14::_Nullptr_obj 常量对象，只提供到“指针类型”的转换；当 pointer 是
//   类类型（花式指针，GCC 6.4 支持 `D::pointer` 为满足 NullablePointer 的类）
//   时，`__ptr != nullptr` 无可行 operator!= → 析构函数实例化即编译失败，
//   任何 unique_ptr<..., 类花式指针删除器> 都不可用。
//
// 修复：析构函数 / 数组 reset 的空值判定改用 `pointer()`（与主模板 reset、
//   安全布尔的既有写法一致）。对裸指针语义完全不变，对类类型 pointer 语义正确。
//   注：`u < 0` / `u > 0` 这类“与 nullptr 做关系比较”对类类型 pointer 仍不
//   支持（std::less 需要 pointer 自身与 nullptr 可比），属已知边界。
//
// 本 TU 覆盖：
//   * 类类型花式指针的构造、析构、operator* / operator->、get / release；
//   * reset(pointer) / reset() / swap / 移动构造 / 移动赋值；
//   * 花式指针的 == / != / < 与空值比较（u == 0 / 0 == u，经安全布尔）；
//   * element_type 非 int 的类花式指针；
//   * D::pointer 为裸 char* 的“花式指针”类型（GCC 6.4 requirements/
//     pointer_type[_array].cc 适配）：typedef 与默认可析构性。
//
// 编译（C++98，三端 0 警告）：
//   g++ -std=c++98 -Wall -Wextra -pedantic -Werror -I src/include <本文件>
// ===========================================================================

#include <cstddef>
#include <cstdio>

#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace uptest_fancy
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

/* ─────────────────── 类类型花式指针（NullablePointer 的 C++98 版）
 * ─────────────────── */

int g_deleter_calls = 0;

template <typename _Tp>
struct FancyPtrT
{
  _Tp *_M_p;

  FancyPtrT() : _M_p(0) {}
  explicit FancyPtrT(_Tp *__p) : _M_p(__p) {}

  _Tp &
  operator*() const
  {
    return *_M_p;
  }
  _Tp *
  operator->() const
  {
    return _M_p;
  }

  bool
  operator==(const FancyPtrT &__o) const
  {
    return _M_p == __o._M_p;
  }
  bool
  operator!=(const FancyPtrT &__o) const
  {
    return _M_p != __o._M_p;
  }
  bool
  operator<(const FancyPtrT &__o) const
  {
    return _M_p < __o._M_p;
  }
};

struct FancyDel
{
  typedef FancyPtrT<int> pointer;

  void
  operator()(pointer __p) const
  {
    ++g_deleter_calls;
    delete __p.operator->();
  }
};

struct FancyObj
{
  int v;
  FancyObj() : v(0) {}
  explicit FancyObj(int __v) : v(__v) {}
};

struct FancyObjDel
{
  typedef FancyPtrT<FancyObj> pointer;

  void
  operator()(pointer __p) const
  {
    ++g_deleter_calls;
    delete __p.operator->();
  }
};

// D::pointer 为裸指针的“花式指针”删除器（GCC 6.4 测试 pointer_type 的形态）。
struct RawCharDel
{
  typedef char *pointer;

  void
  operator()(pointer) const
  {
  }
};

struct VoidDel
{
  void
  operator()(void *) const
  {
  }
};

/* ─────────────────────────── 测试段 ─────────────────────────── */

void
test_fancy_pointer_lifecycle()
{
  g_deleter_calls = 0;
  {
    cxx14::unique_ptr<int, FancyDel> p(FancyDel::pointer(new int(7)));
    CHECK(p.get() != FancyDel::pointer());
    CHECK(*p == 7);

    // 移动构造：源置空、目标接管
    cxx14::unique_ptr<int, FancyDel> q(cxx14::move(p));
    CHECK(p.get() == FancyDel::pointer());
    CHECK(q.get() != FancyDel::pointer());
    CHECK(*q == 7);
    CHECK(g_deleter_calls == 0);

    // 移动赋值：旧对象被删除、新对象接管
    cxx14::unique_ptr<int, FancyDel> r(FancyDel::pointer(new int(9)));
    r = cxx14::move(q);
    CHECK(g_deleter_calls == 1); // r 原来的 int(9)
    CHECK(q.get() == FancyDel::pointer());
    CHECK(*r == 7);

    // swap：指针 + 删除器
    cxx14::unique_ptr<int, FancyDel> s(FancyDel::pointer(new int(11)));
    r.swap(s);
    CHECK(*r == 11);
    CHECK(*s == 7);
    CHECK(g_deleter_calls == 1);

    // release（不删）
    FancyDel::pointer raw = s.release();
    CHECK(raw != FancyDel::pointer());
    CHECK(s.get() == FancyDel::pointer());
    delete raw.operator->();
    CHECK(g_deleter_calls == 1);

    // reset(pointer) / reset()
    s.reset(FancyDel::pointer(new int(13)));
    CHECK(*s == 13);
    s.reset();
    CHECK(s.get() == FancyDel::pointer());
    CHECK(g_deleter_calls == 2); // 析构时删除 int(13)

    // 自由 swap（ADL）
    cxx14::unique_ptr<int, FancyDel> t(FancyDel::pointer(new int(17)));
    using std::swap;
    swap(t, r);
    CHECK(*r == 17);
    CHECK(*t == 11);
  }
  // r 持有 11、t 持有 17，其余为空 → 再删 2 次
  CHECK(g_deleter_calls == 4);
}

void
test_fancy_pointer_compare()
{
  g_deleter_calls = 0;
  {
    cxx14::unique_ptr<int, FancyDel> a(FancyDel::pointer(new int(1)));
    cxx14::unique_ptr<int, FancyDel> b(FancyDel::pointer(new int(2)));
    CHECK(a != b);
    CHECK(!(a == b));
    CHECK((a < b) || (b < a));
    CHECK(a <= b || b <= a);
    CHECK(!(a == 0));
    CHECK(a != 0);

    cxx14::unique_ptr<int, FancyDel> n;
    CHECK(n == 0);
    CHECK(0 == n);
    CHECK(!n);
    CHECK(n.get() == FancyDel::pointer()); // 与空花式指针比较
  }
  CHECK(g_deleter_calls == 2);
}

void
test_fancy_element()
{
  g_deleter_calls = 0;
  {
    cxx14::unique_ptr<FancyObj, FancyObjDel> p(
      FancyObjDel::pointer(new FancyObj(5)));
    CHECK(p->v == 5);
    CHECK((*p).v == 5);
    CHECK(p.get() != FancyObjDel::pointer());
  }
  CHECK(g_deleter_calls == 1);
}

// D::pointer 为裸 char*：typedef 检查、默认可析构、引用删除器
void
test_pointer_type()
{
  typedef cxx14::unique_ptr<int> up;
  typedef cxx14::unique_ptr<int, VoidDel> upA;
  typedef cxx14::unique_ptr<int, RawCharDel> upB;
  typedef cxx14::unique_ptr<int, VoidDel &> upAr;
  typedef cxx14::unique_ptr<int, RawCharDel &> upBr;

  CHECK((cxx14::is_same<up::pointer, int *>::value));
  CHECK((cxx14::is_same<upA::pointer, int *>::value));
  CHECK((cxx14::is_same<upB::pointer, char *>::value));
  CHECK((cxx14::is_same<upAr::pointer, int *>::value));
  CHECK((cxx14::is_same<upBr::pointer, char *>::value));

  upB b; // 指针 char*，空值可析构
  CHECK(b.get() == 0);
  VoidDel vd;
  upAr ar(0, vd); // 引用删除器 + 裸指针
  CHECK(ar.get() == 0);
}

void
test_pointer_type_array()
{
  typedef cxx14::unique_ptr<int[]> up;
  typedef cxx14::unique_ptr<int[], VoidDel> upA;
  typedef cxx14::unique_ptr<int[], RawCharDel> upB;
  typedef cxx14::unique_ptr<int[], VoidDel &> upAr;
  typedef cxx14::unique_ptr<int[], RawCharDel &> upBr;

  CHECK((cxx14::is_same<up::pointer, int *>::value));
  CHECK((cxx14::is_same<upA::pointer, int *>::value));
  CHECK((cxx14::is_same<upB::pointer, char *>::value));
  CHECK((cxx14::is_same<upAr::pointer, int *>::value));
  CHECK((cxx14::is_same<upBr::pointer, char *>::value));

  upB a; // 指针 char*，空值可析构
  CHECK(a.get() == 0);
  RawCharDel d;
  upBr b(static_cast<char *>(0), d); // 引用删除器 + 花式裸指针（空）
  CHECK(b.get() == 0);
  b.reset();
  CHECK(b.get() == 0);
}

} // namespace uptest_fancy

int
main()
{
  uptest_fancy::test_fancy_pointer_lifecycle();
  uptest_fancy::test_fancy_pointer_compare();
  uptest_fancy::test_fancy_element();
  uptest_fancy::test_pointer_type();
  uptest_fancy::test_pointer_type_array();

  if (uptest_fancy::g_failures == 0)
    {
      std::printf("unique_ptr_bug_fancy_pointer_test: all checks passed\n");
      return 0;
    }
  std::printf("unique_ptr_bug_fancy_pointer_test: %d failure(s)\n",
              uptest_fancy::g_failures);
  return 1;
}
