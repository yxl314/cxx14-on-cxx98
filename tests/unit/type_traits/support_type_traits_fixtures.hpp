// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#ifndef CXX14_TESTS_TYPE_TRAITS_SUPPORT_FIXTURES_HPP
#define CXX14_TESTS_TYPE_TRAITS_SUPPORT_FIXTURES_HPP 1

#include <cstddef>

namespace ttfix
{

template <bool B>
struct static_require;

template <>
struct static_require<true>
{
  enum { ok = 1 };
};

template <bool B>
void static_check()
{
  (void)sizeof(static_require<B>);
}

struct Empty
{
};

struct NonEmpty
{
  int value;
};

union EmptyUnion
{
};

enum Color
{
  COLOR_RED = 1,
  COLOR_GREEN = 2
};

enum BigEnum
{
  BIG_VALUE = 0x7fffffff
};

struct WithDefaultCtor
{
  WithDefaultCtor() {}
};

struct WithIntCtor
{
  WithIntCtor(int) {}
};

struct ExplicitIntCtor
{
  explicit ExplicitIntCtor(int) {}
};

struct NoDefaultCtor
{
  NoDefaultCtor(int) {}
};

struct UserCopyCtor
{
  UserCopyCtor() {}
  UserCopyCtor(const UserCopyCtor&) {}
};

struct UserCopyAssign
{
  UserCopyAssign() {}
  UserCopyAssign& operator=(const UserCopyAssign&) { return *this; }
};

struct UserDtor
{
  ~UserDtor() {}
};

class Poly
{
public:
  virtual ~Poly() {}
};

class Abstract
{
public:
  virtual void run() = 0;
  virtual ~Abstract() {}
};

class VirtualDtor
{
public:
  virtual ~VirtualDtor() {}
};

class NonVirtualDtor
{
public:
  ~NonVirtualDtor() {}
};

struct Base
{
};

struct Derived : Base
{
};

class PrivateBase
{
private:
  PrivateBase(const PrivateBase&);
public:
  PrivateBase() {}
};

class PrivateDerived : public PrivateBase
{
public:
  PrivateDerived() {}
};

class InaccessibleBase
{
public:
  InaccessibleBase() {}
};

class InaccessibleDerived : private InaccessibleBase
{
public:
  InaccessibleDerived() {}
};

class NoCopy
{
public:
  NoCopy() {}
private:
  NoCopy(const NoCopy&);
};

struct ImplicitIntCtor
{
  ImplicitIntCtor(int) {}
};

struct ExplicitIntCtorForConv
{
  explicit ExplicitIntCtorForConv(int) {}
};

struct ConstMember
{
  ConstMember() : c(0) {}
  const int c;
};

struct RefMember
{
  explicit RefMember(int& r) : ref(r) {}
  int& ref;
};

struct MemberHolder
{
  int data;
  void method() {}
  int const_method() const { return 0; }
};

const int* integral_constant_odr_address_tu1();

}

#endif
