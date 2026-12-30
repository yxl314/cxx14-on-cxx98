// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/functional/functional.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <utility>

namespace
{

namespace cxx14_std_mode_selfcheck
{
constexpr decltype(auto) selfcheck_ref(int& value)
{
  return (value);
}
constexpr bool selfcheck()
{
  int local = 0;
  return &selfcheck_ref(local) == &local;
}
}

template <typename A, typename B>
struct same_type : ::std::false_type
{
};

template <typename A>
struct same_type<A, A> : ::std::true_type
{
};

template <typename T, typename = void>
struct has_type : ::std::false_type
{
};

template <typename T>
struct has_type<T, decltype(void(sizeof(typename T::type)))>
    : ::std::true_type
{
};

template <typename T, typename = void>
struct has_result_type : ::std::false_type
{
};

template <typename T>
struct has_result_type<T, decltype(void(sizeof(typename T::result_type)))>
    : ::std::true_type
{
};

struct IntUnary
{
  typedef int result_type;
  int operator()(int value) const { return value + 1; }
};

struct RefUnary
{
  typedef int& result_type;
  mutable int value;
  RefUnary() : value(0) {}
  int& operator()(int delta) const
  {
    value += delta;
    return value;
  }
};

struct Nullary
{
  typedef int result_type;
  int operator()() const { return 7; }
};

struct Binary
{
  typedef int result_type;
  int operator()(int a, int b) const { return a * 10 + b; }
};

struct EightF
{
  typedef int result_type;
  int operator()(int a, int b, int c, int d, int e, int f, int g, int h) const
  {
    return a + b + c + d + e + f + g + h;
  }
};

struct NoResultType
{
  int* calls;
  explicit NoResultType(int* c) : calls(c) {}
  int operator()(int value) const
  {
    ++*calls;
    return value * 2;
  }
};

struct C
{
  int value;
  C() : value(0) {}
  explicit C(int v) : value(v) {}
  int f(int x) { return x + value; }
  int f7(int a, int b, int c, int d, int e, int f, int g)
  {
    return a + b + c + d + e + f + g + value;
  }
  int& rf() { return value; }
  const int& crf() const { return value; }
  void vf() { value += 1; }
};

int free_fn(int value) { return value + 10; }

struct Proxy
{
  bool value;
  operator bool() const { return value; }
};

Proxy operator<(const Proxy& lhs, const Proxy& rhs)
{
  return Proxy{!lhs.value && rhs.value};
}

Proxy operator==(const Proxy& lhs, const Proxy& rhs)
{
  return Proxy{lhs.value == rhs.value};
}

Proxy operator!(const Proxy& operand) { return Proxy{!operand.value}; }

typedef int (C::*c_pmf_t)(int);
typedef int C::*c_pmd_t;
typedef int (*fp_t)(int);
}

TEST(FunctionalCxx14ReturnType, ReferenceWrapperReturnTypes)
{
  int x = 5;
  cxx14::reference_wrapper<int> r = cxx14::ref(x);
  EXPECT_EQ(&x, &r.get());
  r.get() = 7;
  EXPECT_EQ(7, x);
  EXPECT_EQ(&x, &static_cast<int&>(r));

  const int cx = 9;
  EXPECT_EQ(&cx, &cxx14::cref(cx).get());
  EXPECT_EQ(&cx, &static_cast<const int&>(cxx14::cref(cx)));

  RefUnary ru;
  cxx14::reference_wrapper<RefUnary> rr = cxx14::ref(ru);
  EXPECT_EQ(&ru.value, &rr(3));
  EXPECT_EQ(3, ru.value);
  EXPECT_EQ(&ru.value, &rr(4));
  EXPECT_EQ(7, ru.value);
  EXPECT_EQ(&ru.value, &cxx14::cref(ru)(4));
  EXPECT_EQ(11, ru.value);

  IntUnary iu;
  EXPECT_EQ(iu(4), cxx14::ref(iu)(4));
  EXPECT_EQ(iu(5), cxx14::cref(iu)(5));

  Nullary nu;
  EXPECT_EQ(7, cxx14::ref(nu)());
  EXPECT_EQ(7, cxx14::cref(nu)());

  EightF eight;
  EXPECT_EQ(36, cxx14::ref(eight)(1, 2, 3, 4, 5, 6, 7, 8));
  EXPECT_EQ(36, cxx14::cref(eight)(1, 2, 3, 4, 5, 6, 7, 8));

  EXPECT_EQ(&x, &cxx14::ref(x).get());
  const int cy = 11;
  EXPECT_EQ(&cy, &cxx14::cref(cy).get());
}

TEST(FunctionalCxx14ReturnType, MemFnReturnTypesMatchStd)
{
  C c(10);
  int arg = 5;
  EXPECT_EQ(c.f(arg), cxx14::mem_fn(&C::f)(c, arg));
  EXPECT_EQ(c.f(arg), cxx14::mem_fn(&C::f)(&c, arg));
  EXPECT_EQ(c.f(arg), cxx14::mem_fn(&C::f)(cxx14::ref(c), arg));
  EXPECT_EQ(c.f(arg), std::mem_fn(&C::f)(c, arg));
  EXPECT_EQ(c.f(arg), std::mem_fn(&C::f)(&c, arg));
  // 2.0.0 v23（u16 gcc5.4 make -k 面第三签名）：libstdc++ 5.x 的 _Mem_fn 对
  // reference_wrapper 对象实参存在歧义重载集（call of ... is ambiguous，
  // 本行 202:58 一手），GCC 6 起修复——宿主 std 实现缺陷时代面。本行为
  // 宿主 std 对拍线（上方 cxx14::mem_fn(ref) 对拍线不动），gcc<6 摘除对拍、
  // 不损本库承诺面。
#if !(defined(__GNUC__) && !defined(__clang__) && \
      (__GNUC__ * 100 + __GNUC_MINOR__) < 600)
  EXPECT_EQ(c.f(arg), std::mem_fn(&C::f)(std::ref(c), arg));
#endif

const C& cc = c;
EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::rf)(c));
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::crf)(cc));
  EXPECT_EQ(&c.value, &cxx14::mem_fn(&C::crf)(c));
  c.value = 10;
  cxx14::mem_fn(&C::vf)(c);
  EXPECT_EQ(11, c.value);
  EXPECT_EQ(c.f7(1, 2, 3, 4, 5, 6, 7),
            cxx14::mem_fn(&C::f7)(c, 1, 2, 3, 4, 5, 6, 7));
}

TEST(FunctionalCxx14ReturnType, InvokeReturnTypesMatchStdSemantics)
{
  C c(10);
  int arg = 5;
  EXPECT_EQ(c.f(arg), cxx14::invoke(&C::f, c, arg));
  EXPECT_EQ(c.f(arg), cxx14::invoke(&C::f, &c, arg));
  EXPECT_EQ(c.f(arg), cxx14::invoke(&C::f, cxx14::ref(c), arg));

  EXPECT_EQ(&c.value, &cxx14::invoke(&C::rf, c));
  const C& cc = c;
  EXPECT_EQ(&c.value, &cxx14::invoke(&C::crf, cc));
  c.value = 10;
  cxx14::invoke(&C::vf, c);
  EXPECT_EQ(11, c.value);

IntUnary iu;
  EXPECT_EQ(iu(arg), cxx14::invoke(iu, arg));
  EXPECT_EQ(iu(arg), cxx14::invoke(IntUnary(), arg));
  EXPECT_EQ(arg + 10, cxx14::invoke(&free_fn, arg));

  int l1 = 1;
  int l2 = 2;
  int l3 = 3;
  int l4 = 4;
  int l5 = 5;
  int l6 = 6;
  int l7 = 7;
  int l8 = 8;
  EightF eight;
  EXPECT_EQ(36, cxx14::invoke(eight, l1, l2, l3, l4, l5, l6, l7, l8));

  int calls = 0;
  NoResultType nrt(&calls);
  cxx14::invoke(nrt, arg);
  EXPECT_EQ(1, calls);
  nrt(arg);
  EXPECT_EQ(2, calls);

  EXPECT_EQ(c.f7(l1, l2, l3, l4, l5, l6, l7),
            cxx14::invoke(&C::f7, c, l1, l2, l3, l4, l5, l6, l7));
}

TEST(FunctionalCxx14ReturnType, BindReturnTypesMatchStd)
{
  int arg = 5;
  EXPECT_EQ(6, cxx14::bind(IntUnary(), cxx14::placeholders::_1)(arg));
  EXPECT_EQ(6, std::bind(IntUnary(), std::placeholders::_1)(arg));

  int a = 3;
  int b = 4;
  EXPECT_EQ(34, cxx14::bind(Binary(), cxx14::placeholders::_1,
                           cxx14::placeholders::_2)(a, b));
  EXPECT_EQ(34, std::bind(Binary(), std::placeholders::_1,
                         std::placeholders::_2)(a, b));

  C c(10);
  EXPECT_EQ(c.f(arg),
            cxx14::bind(&C::f, cxx14::ref(c), cxx14::placeholders::_1)(arg));
  EXPECT_EQ(c.f(arg),
            std::bind(&C::f, std::ref(c), std::placeholders::_1)(arg));
EXPECT_EQ(&c.value, &cxx14::bind(&C::rf, cxx14::ref(c))());
  EXPECT_EQ(&c.value, &cxx14::bind(&C::crf, cxx14::cref(c))());
}

TEST(FunctionalCxx14ReturnType, WeakResultAndExtensionBoundaries)
{
  int calls = 0;
  NoResultType nrt(&calls);
  cxx14::reference_wrapper<NoResultType> cxx_rw = cxx14::ref(nrt);
  cxx_rw(3);
  EXPECT_EQ(1, calls);
  EXPECT_EQ(6, std::ref(nrt)(3));
  EXPECT_EQ(2, calls);

  int arg = 4;
  cxx14::invoke(nrt, arg);
  EXPECT_EQ(3, calls);
  EXPECT_EQ(8, nrt(4));
  EXPECT_EQ(4, calls);

}

TEST(FunctionalCxx14ReturnType, TransparentProxyReturnBoundary)
{
  Proxy p{true};
  Proxy q{false};
  EXPECT_FALSE(cxx14::less<void>()(p, q));
  EXPECT_FALSE(static_cast<bool>(std::less<void>()(p, q)));
  EXPECT_TRUE(cxx14::less<void>()(q, p));
  EXPECT_TRUE(static_cast<bool>(std::less<void>()(q, p)));

  EXPECT_TRUE(cxx14::equal_to<void>()(p, Proxy{true}));
  EXPECT_TRUE(static_cast<bool>(std::equal_to<void>()(p, Proxy{true})));
  EXPECT_FALSE(cxx14::equal_to<void>()(p, q));
  EXPECT_FALSE(static_cast<bool>(std::equal_to<void>()(p, q)));

  EXPECT_FALSE(cxx14::logical_not<void>()(p));
  EXPECT_FALSE(static_cast<bool>(std::logical_not<void>()(p)));
  EXPECT_TRUE(cxx14::logical_not<void>()(q));
  EXPECT_TRUE(static_cast<bool>(std::logical_not<void>()(q)));

}
