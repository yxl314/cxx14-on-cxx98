// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_UNIT_FUNCTIONAL_SUPPORT_FUNCTIONAL_FIXTURES_HPP
#define CXX14_TESTS_UNIT_FUNCTIONAL_SUPPORT_FUNCTIONAL_FIXTURES_HPP 1

#include <cstddef>
#include <string>

#include <cxx14/functional/functional.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace functional_test
{

struct Nullary
{
  typedef int result_type;
  int operator()() const { return 7; }
};

struct Unary
{
  typedef int result_type;
  int operator()(int __a1) const { return __a1 + 1; }
};

struct Binary
{
  typedef int result_type;
  int operator()(int __a1, int __a2) const { return __a1 * 10 + __a2; }
};

struct Ternary
{
  typedef int result_type;
  int operator()(int, int, int) const { return 3; }
};

struct Quaternary
{
  typedef int result_type;
  int operator()(int, int, int, int) const { return 4; }
};

struct Quinary
{
  typedef int result_type;
  int operator()(int, int, int, int, int) const { return 5; }
};

struct Senary
{
  typedef int result_type;
  int operator()(int, int, int, int, int, int) const { return 6; }
};

struct Septenary
{
  typedef int result_type;
  int operator()(int, int, int, int, int, int, int) const { return 7; }
};

struct Octonary
{
  typedef int result_type;
  int operator()(int, int, int, int, int, int, int, int) const { return 8; }
};

struct NoResultUnary
{
  int operator()(int __a1) const { return __a1 * 3; }
};

struct NoResultNullary
{
  int operator()() const { return 5; }
};


struct NoResultIncrement
{
  void operator()(int& __cxx14_value) const { ++__cxx14_value; }
};

struct NoResultCounter0
{
  int* calls;
  explicit NoResultCounter0(int* __calls) : calls(__calls) {}
  int operator()() const { ++*calls; return 1; }
};

struct NoResultCounter1
{
  int* calls;
  explicit NoResultCounter1(int* __calls) : calls(__calls) {}
  int operator()(int __a1) const { ++*calls; return __a1 + 1; }
};

struct NoResultCounter2
{
  int* calls;
  explicit NoResultCounter2(int* __calls) : calls(__calls) {}
  int operator()(int __a1, int __a2) const { ++*calls; return __a1 + __a2; }
};

struct NoResultCounter3
{
  int* calls;
  explicit NoResultCounter3(int* __calls) : calls(__calls) {}
  int operator()(int __a1, int __a2, int __a3) const
  {
    ++*calls;
    return __a1 + __a2 + __a3;
  }
};

struct NoResultCounter4
{
  int* calls;
  explicit NoResultCounter4(int* __calls) : calls(__calls) {}
  int operator()(int __a1, int __a2, int __a3, int __a4) const
  {
    ++*calls;
    return __a1 + __a2 + __a3 + __a4;
  }
};

struct NoResultCounter5
{
  int* calls;
  explicit NoResultCounter5(int* __calls) : calls(__calls) {}
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5) const
  {
    ++*calls;
    return __a1 + __a2 + __a3 + __a4 + __a5;
  }
};

struct NoResultCounter6
{
  int* calls;
  explicit NoResultCounter6(int* __calls) : calls(__calls) {}
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6) const
  {
    ++*calls;
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6;
  }
};

struct NoResultCounter7
{
  int* calls;
  explicit NoResultCounter7(int* __calls) : calls(__calls) {}
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7) const
  {
    ++*calls;
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7;
  }
};

struct NoResultCounter8
{
  int* calls;
  explicit NoResultCounter8(int* __calls) : calls(__calls) {}
  int operator()(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
                 int __a7, int __a8) const
  {
    ++*calls;
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8;
  }
};

struct InOutUnary
{
  typedef int result_type;
  int operator()(int& __a1) const
  {
    __a1 += 5;
    return __a1;
  }
};

struct MutableUnary
{
  typedef int result_type;
  int calls;
  MutableUnary() : calls(0) {}
  int operator()(int __a1) { ++calls; return __a1 + this->calls; }
};

inline int free_nullary() { return 11; }
inline int free_unary(int __a1) { return __a1 + 11; }
inline int free_binary(int __a1, int __a2) { return __a1 * 10 + __a2; }
inline int free_octonary(int, int, int, int, int, int, int, int) { return 88; }

inline int free_sum1(int __a1) { return __a1; }
inline int free_sum2(int __a1, int __a2) { return __a1 + __a2; }
inline int free_sum3(int __a1, int __a2, int __a3)
{
  return __a1 + __a2 + __a3;
}
inline int free_sum4(int __a1, int __a2, int __a3, int __a4)
{
  return __a1 + __a2 + __a3 + __a4;
}
inline int free_sum5(int __a1, int __a2, int __a3, int __a4, int __a5)
{
  return __a1 + __a2 + __a3 + __a4 + __a5;
}
inline int free_sum6(int __a1, int __a2, int __a3, int __a4, int __a5,
                     int __a6)
{
  return __a1 + __a2 + __a3 + __a4 + __a5 + __a6;
}
inline int free_sum7(int __a1, int __a2, int __a3, int __a4, int __a5,
                     int __a6, int __a7)
{
  return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7;
}
inline int free_sum8(int __a1, int __a2, int __a3, int __a4, int __a5,
                     int __a6, int __a7, int __a8)
{
  return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8;
}

inline int free_string_length(const std::string& __text)
{
  return static_cast<int>(__text.size());
}

struct Widget
{
  int value;
  mutable int touches;

  Widget() : value(0), touches(0) {}
  explicit Widget(int __cxx14_value) : value(__cxx14_value), touches(0) {}

  int add(int __x) { ++touches; value += __x; return value; }
  int add_const(int __x) const { return value + __x; }
  int add_volatile(int __x) volatile { return value + __x; }
  int add_cv(int __x) const volatile { return value + __x; }

  int read() { ++touches; return value; }
  int read_const() const { return value; }
  int read_volatile() volatile { return value; }
  int read_cv() const volatile { return value; }

  int sum2(int __a1, int __a2) const { return __a1 + __a2; }
  int sum3(int __a1, int __a2, int __a3) const { return __a1 + __a2 + __a3; }
  int sum4(int __a1, int __a2, int __a3, int __a4) const
  {
    return __a1 + __a2 + __a3 + __a4;
  }
  int sum5(int __a1, int __a2, int __a3, int __a4, int __a5) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5;
  }
  int sum6(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6;
  }
  int sum7(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
           int __a7) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7;
  }
  int sum8(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
           int __a7, int __a8) const
  {
    return __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7 + __a8;
  }

  int acc2(int __a1, int __a2)
  {
    value += __a1 + __a2;
    return value;
  }
  int acc3(int __a1, int __a2, int __a3)
  {
    value += __a1 + __a2 + __a3;
    return value;
  }
  int acc4(int __a1, int __a2, int __a3, int __a4)
  {
    value += __a1 + __a2 + __a3 + __a4;
    return value;
  }
  int acc5(int __a1, int __a2, int __a3, int __a4, int __a5)
  {
    value += __a1 + __a2 + __a3 + __a4 + __a5;
    return value;
  }
  int acc6(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6)
  {
    value += __a1 + __a2 + __a3 + __a4 + __a5 + __a6;
    return value;
  }
  int acc7(int __a1, int __a2, int __a3, int __a4, int __a5, int __a6,
           int __a7)
  {
    value += __a1 + __a2 + __a3 + __a4 + __a5 + __a6 + __a7;
    return value;
  }

  int vararg_add(int __a1, ...) const { return value + __a1; }
};

struct ConstData
{
  const int value;

  explicit ConstData(int __cxx14_value) : value(__cxx14_value) {}
};

struct ArrayHolder
{
  int slots[3];

  ArrayHolder()
  {
    slots[0] = 1;
    slots[1] = 2;
    slots[2] = 3;
  }
};

struct BaseWidget
{
  int base_value;

  BaseWidget() : base_value(0) {}
  int base_read() const { return base_value; }
};

struct DerivedWidget : BaseWidget
{
  int derived_value;

  DerivedWidget() : derived_value(0) {}
};

struct CopyCounting
{
  static int& copies()
  {
    static int __cxx14_value = 0;
    return __cxx14_value;
  }

  int value;

  explicit CopyCounting(int __cxx14_value) : value(__cxx14_value) {}
  CopyCounting(const CopyCounting& __other) : value(__other.value)
  {
    ++copies();
  }
  CopyCounting& operator=(const CopyCounting& __other)
  {
    this->value = __other.value;
    return *this;
  }

  typedef int result_type;
  int operator()() const { return this->value; }
  int operator()(int __a1) const { return this->value + __a1; }
};

inline int& bump_count()
{
  static int __cxx14_value = 0;
  return __cxx14_value;
}

inline int& bump_last_argument()
{
  static int __cxx14_value = -1;
  return __cxx14_value;
}

inline void free_bump() { ++bump_count(); }

inline void free_bump_int(int __cxx14_value)
{
  ++bump_count();
  bump_last_argument() = __cxx14_value;
}

struct ReferenceUnary
{
  typedef int result_type;
  int operator()(int& __cxx14_value) const
  {
    ++__cxx14_value;
    return __cxx14_value;
  }
};

inline int free_copy_value(const CopyCounting& __cxx14_value)
{
  return __cxx14_value.value;
}

struct test_exception
{
};

struct ThrowingCopy
{
  static bool& armed()
  {
    static bool __cxx14_value = false;
    return __cxx14_value;
  }

  int value;

  ThrowingCopy() : value(0) {}
  explicit ThrowingCopy(int __cxx14_value) : value(__cxx14_value) {}
  ThrowingCopy(const ThrowingCopy& __other) : value(__other.value)
  {
    if (armed())
      throw test_exception();
  }
  ThrowingCopy& operator=(const ThrowingCopy& __other)
  {
    this->value = __other.value;
    return *this;
  }

  typedef int result_type;
  int operator()() const { return this->value; }
};

struct ThrowingCall
{
  typedef int result_type;
  int operator()() const { throw test_exception(); }
};

struct MoveOnlyFunctor
{
  int weight;

  explicit MoveOnlyFunctor(int __weight) : weight(__weight) {}
  MoveOnlyFunctor(const cxx14::tag<MoveOnlyFunctor>& __other)
      : weight(__other.get().weight)
  {
    __other.get().weight = -1;
  }

  typedef int result_type;
  int operator()() const { return this->weight; }
  int operator()(int __a1) const { return this->weight + __a1; }

private:
  MoveOnlyFunctor(const MoveOnlyFunctor&);
  MoveOnlyFunctor& operator=(const MoveOnlyFunctor&);
};

struct OddAddress
{
  int value;

  OddAddress() : value(0) {}
  OddAddress* operator&() { return 0; }
  const OddAddress* operator&() const { return 0; }
};

struct BoolProbe
{
  int* calls;
  bool truth;

  BoolProbe(int* __calls, bool __truth) : calls(__calls), truth(__truth) {}

  operator bool() const
  {
    ++*calls;
    return truth;
  }
};

template <typename _Tp>
struct has_nested_type
{
private:
  template <typename _Up>
  static char __test(typename _Up::type*);

  template <typename _Up>
  static char (&__test(...))[2];

public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <typename _Tp>
struct has_is_transparent
{
private:
  template <typename _Up>
  static char __test(typename _Up::is_transparent*);

  template <typename _Up>
  static char (&__test(...))[2];

public:
  static const bool value = sizeof(__test<_Tp>(0)) == sizeof(char);
};

template <typename _Binder>
inline int call_const0(const _Binder& __binder)
{
  return __binder();
}

template <typename _Binder, typename _A1>
inline int call_const1(const _Binder& __binder, _A1& __a1)
{
  return __binder(__a1);
}

template <typename _Binder, typename _A1, typename _A2>
inline int call_const2(const _Binder& __binder, _A1& __a1, _A2& __a2)
{
  return __binder(__a1, __a2);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3>
inline int call_const3(const _Binder& __binder, _A1& __a1, _A2& __a2,
                       _A3& __a3)
{
  return __binder(__a1, __a2, __a3);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4>
inline int call_const4(const _Binder& __binder, _A1& __a1, _A2& __a2,
                       _A3& __a3, _A4& __a4)
{
  return __binder(__a1, __a2, __a3, __a4);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4, typename _A5>
inline int call_const5(const _Binder& __binder, _A1& __a1, _A2& __a2,
                       _A3& __a3, _A4& __a4, _A5& __a5)
{
  return __binder(__a1, __a2, __a3, __a4, __a5);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4, typename _A5, typename _A6>
inline int call_const6(const _Binder& __binder, _A1& __a1, _A2& __a2,
                       _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return __binder(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4, typename _A5, typename _A6, typename _A7>
inline int call_const7(const _Binder& __binder, _A1& __a1, _A2& __a2,
                       _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6,
                       _A7& __a7)
{
  return __binder(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Binder, typename _A1, typename _A2, typename _A3,
          typename _A4, typename _A5, typename _A6, typename _A7,
          typename _A8>
inline int call_const8(const _Binder& __binder, _A1& __a1, _A2& __a2,
                       _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6,
                       _A7& __a7, _A8& __a8)
{
  return __binder(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _Expected, typename _Actual>
struct same_type : public cxx14::is_same<_Expected, _Actual>
{
};

template <typename _Tp>
const bool has_nested_type<_Tp>::value;

template <typename _Tp>
const bool has_is_transparent<_Tp>::value;

}

#endif
