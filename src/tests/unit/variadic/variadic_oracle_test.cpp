// ===========================================================================
// src/tests/unit/variadic/variadic_oracle_test.cpp
//
// 双标准差分（oracle 组）：C++98 侧用 variadic::construct + 显式类型表，
// C++14 参考侧用真可变参数模板直接 `new T(args...)`/placement new；两侧对
// 同一构造语义编码相同观察量，逐项比较 → 全部 SAME。
//
// 覆盖：0/1/2/3/8 元构造值、混合类型 4 元、按值实参拷贝次数（1/2 元）、
// 引用写穿、数组绑定地址、函数类型绑定、in_place 就地构造、const 引用实参。
// 共 13 条用例。
// ===========================================================================

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "variadic_test_util.hpp"

// 被测侧（C++98 + cxx14）编码。
int vtest::variadic_target::ctor_calls = 0;
int vtest::counted::copies = 0;

namespace
{

typedef ::cxx14::null_type null_type;

int pack_target(const vtest::variadic_target *p)
{
  return p->arity * 1000 + p->sum;
}

int __add2(int a, int b) { return a + b; }

} // namespace

#define CXX14_ORACLE_DECL(Name)                \
  extern "C" int vstd_##Name();                 \
  extern "C" int vcxx_##Name()

CXX14_ORACLE_DECL(arity0);
CXX14_ORACLE_DECL(arity1);
CXX14_ORACLE_DECL(arity2);
CXX14_ORACLE_DECL(arity3);
CXX14_ORACLE_DECL(arity8);
CXX14_ORACLE_DECL(mixed4);
CXX14_ORACLE_DECL(copy_count_1);
CXX14_ORACLE_DECL(copy_count_2);
CXX14_ORACLE_DECL(ref_write_through);
CXX14_ORACLE_DECL(array_bind);
CXX14_ORACLE_DECL(function_bind);
CXX14_ORACLE_DECL(in_place);
CXX14_ORACLE_DECL(const_ref_holder);

#undef CXX14_ORACLE_DECL

// ---------------------------------------------------------------------------
// 被测侧编码（cxx14::variadic::construct）
// ---------------------------------------------------------------------------
extern "C" int vcxx_arity0()
{
  vtest::variadic_target *t =
      ::cxx14::variadic::construct<vtest::variadic_target, null_type>::apply();
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vcxx_arity1()
{
  typedef CXX14_TYPELIST(int) tl;
  vtest::variadic_target *t =
      ::cxx14::variadic::construct<vtest::variadic_target, tl>::apply(1);
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vcxx_arity2()
{
  typedef CXX14_TYPELIST(int, int) tl;
  vtest::variadic_target *t =
      ::cxx14::variadic::construct<vtest::variadic_target, tl>::apply(1, 2);
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vcxx_arity3()
{
  typedef CXX14_TYPELIST(int, int, int) tl;
  vtest::variadic_target *t =
      ::cxx14::variadic::construct<vtest::variadic_target, tl>::apply(1, 2, 3);
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vcxx_arity8()
{
  typedef CXX14_TYPELIST_8(int, int, int, int, int, int, int, int) tl;
  vtest::variadic_target *t = ::cxx14::variadic::construct<
      vtest::variadic_target, tl>::apply(1, 2, 3, 4, 5, 6, 7, 8);
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vcxx_mixed4()
{
  typedef CXX14_TYPELIST(int, char, const char *, bool) tl;
  vtest::mixed_target *t =
      ::cxx14::variadic::construct<vtest::mixed_target, tl>::apply(7, 'x', "hi",
                                                                   true);
  const int r = t->i * 100 + static_cast<int>(t->c) + (t->f ? 1 : 0) +
                static_cast<int>(t->s[0]);
  delete t;
  return r;
}

extern "C" int vcxx_copy_count_1()
{
  vtest::counted c(5);
  vtest::counted::copies = 0;
  typedef CXX14_TYPELIST(vtest::counted) tl;
  vtest::counted_holder *t =
      ::cxx14::variadic::construct<vtest::counted_holder, tl>::apply(c);
  const int r = vtest::counted::copies * 100 + t->value.v;
  delete t;
  return r;
}

extern "C" int vcxx_copy_count_2()
{
  vtest::counted c(5);
  int extra = 3;
  vtest::counted::copies = 0;
  typedef CXX14_TYPELIST(vtest::counted, int) tl;
  vtest::counted_holder *t =
      ::cxx14::variadic::construct<vtest::counted_holder, tl>::apply(c, extra);
  const int r = vtest::counted::copies * 100 + t->value.v;
  delete t;
  return r;
}

extern "C" int vcxx_ref_write_through()
{
  int x = 10;
  typedef ::cxx14::typelist<int &> tl;
  vtest::ref_writer *w =
      ::cxx14::variadic::construct<vtest::ref_writer, tl>::apply(x);
  w->bump();
  const int r = x;
  delete w;
  return r;
}

extern "C" int vcxx_array_bind()
{
  int arr[3] = {4, 5, 6};
  typedef ::cxx14::typelist<int[3]> tl;
  vtest::array_reader *t =
      ::cxx14::variadic::construct<vtest::array_reader, tl>::apply(arr);
  const int r = (t->addr == &arr[0] ? 1000 : 0) + t->sum() * 10 + t->first;
  delete t;
  return r;
}

extern "C" int vcxx_function_bind()
{
  typedef ::cxx14::typelist<int(int, int)> tl;
  vtest::fn_user *t =
      ::cxx14::variadic::construct<vtest::fn_user, tl>::apply(__add2);
  const int r = t->call(4, 5);
  delete t;
  return r;
}

extern "C" int vcxx_in_place()
{
  typedef CXX14_TYPELIST(int, int) tl;
  vtest::storage<vtest::variadic_target> store;
  vtest::variadic_target *t = ::cxx14::variadic::construct<
      vtest::variadic_target, tl>::in_place(&store, 2, 3);
  const int r = pack_target(t) + (static_cast<void *>(t) ==
                                          static_cast<void *>(&store)
                                      ? 100000
                                      : 0);
  t->~variadic_target();
  return r;
}

extern "C" int vcxx_const_ref_holder()
{
  const vtest::counted c(9);
  vtest::counted::copies = 0;
  typedef CXX14_TYPELIST(const vtest::counted) tl;
  vtest::counted_holder *t =
      ::cxx14::variadic::construct<vtest::counted_holder, tl>::apply(c);
  const int r = vtest::counted::copies * 100 + t->value.v;
  delete t;
  return r;
}

// ---------------------------------------------------------------------------
// 逐项比对
// ---------------------------------------------------------------------------
#define CXX14_ORACLE_CHECK(Name)                                          \
  do                                                                      \
    {                                                                     \
      EXPECT_EQ(vstd_##Name(), vcxx_##Name()) << "oracle diff: " #Name;   \
    }                                                                     \
  while (0)

TEST(VariadicOracle, SameAsCxx14VariadicTemplates)
{
  CXX14_ORACLE_CHECK(arity0);
  CXX14_ORACLE_CHECK(arity1);
  CXX14_ORACLE_CHECK(arity2);
  CXX14_ORACLE_CHECK(arity3);
  CXX14_ORACLE_CHECK(arity8);
  CXX14_ORACLE_CHECK(mixed4);
  CXX14_ORACLE_CHECK(copy_count_1);
  CXX14_ORACLE_CHECK(copy_count_2);
  CXX14_ORACLE_CHECK(ref_write_through);
  CXX14_ORACLE_CHECK(array_bind);
  CXX14_ORACLE_CHECK(function_bind);
  CXX14_ORACLE_CHECK(in_place);
  CXX14_ORACLE_CHECK(const_ref_holder);
}

#undef CXX14_ORACLE_CHECK
