// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits 单元测试共享辅助（纯 C++98）：夹具类型 + 编译期断言工具。
//
// 测试来源是 docs/test-contract/type_traits.md 的 A/B 契约行（唯一来源）。
// 本头只放与实现无关的观察对象：
//   * 夹具类型：class/union/enum、公开或私有特殊成员、多态/抽象类、数组/函数类型；
//   * ttfix::static_check<B>()：C++98 下的编译期断言（false 时 sizeof 不完整类型报错），
//     与运行期 EXPECT_* 双保险，保证「编译期 trait 断言可失败」；
//   * 跨 TU 的 integral_constant::value 取址声明（契约 A31 ODR 回归面）。
#ifndef CXX14_TESTS_TYPE_TRAITS_SUPPORT_FIXTURES_HPP
#define CXX14_TESTS_TYPE_TRAITS_SUPPORT_FIXTURES_HPP 1

#include <cstddef>

namespace ttfix
{

// C++98 编译期断言：static_require<false> 只声明不定义，sizeof 直接报错。
// 用法：ttfix::static_check<cxx14::is_integral<int>::value>();（模板实参，无宏）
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

// ── 类/联合/枚举类别夹具 ──────────────────────────────────────────────────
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

// ── 构造/赋值/析构能力夹具 ────────────────────────────────────────────────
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

// ── 多态 / 抽象 / 虚析构夹具（契约 A26、B28、B29）────────────────────────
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

// ── 关系夹具（契约 A28 is_base_of）────────────────────────────────────────
struct Base
{
};

struct Derived : Base
{
};

// 私有基类：std::is_base_of 忽略访问性（契约 A28 明确按标准语义）。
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

// 私有继承：目标为基类引用/指针时访问检查不参与 C++98 表达式 SFINAE
// （契约 §2.2 #3/#4 的访问风险形态）。is_base_of 按标准忽略访问性。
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

// 私有拷贝构造：is_convertible<NoCopy&, NoCopy> 的已知近似形态（§2.2 #1）。
class NoCopy
{
public:
  NoCopy() {}
private:
  NoCopy(const NoCopy&);
};

// ── is_convertible 夹具（契约 B30）────────────────────────────────────────
struct ImplicitIntCtor
{
  ImplicitIntCtor(int) {}
};

struct ExplicitIntCtorForConv
{
  explicit ExplicitIntCtorForConv(int) {}
};

// ── 含 const / 引用成员的类（契约 B13/B16 + §2.1 #2~#4 方言边界）─────────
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

// ── 成员指针夹具（契约 A13/A14/A15）───────────────────────────────────────
struct MemberHolder
{
  int data;
  void method() {}
  int const_method() const { return 0; }
};

// ── A31：integral_constant::value 的类外定义跨 TU 取址必须唯一 ─────────────
const int* integral_constant_odr_address_tu1();

} // namespace ttfix

#endif // CXX14_TESTS_TYPE_TRAITS_SUPPORT_FIXTURES_HPP
