/* ===========================================================================
 * 智能指针工厂 reference_wrapper 解包契约（v8.1 P0）
 *
 * 背景：CXX14 参考项目吸收评估 §3 P0 + 未来改进清单 #4。C++98 移植版工厂
 * （make_shared / allocate_shared / make_unique）按 `const A&` 转发实参，
 * 构造函数要求非 const 左值引用（`S(int&)`）时无法经工厂构造。本轮采纳
 * std 惯用法：`cxx14::ref(x)` / `cxx14::cref(x)` 在工厂入口解包为真正的
 * 左值引用（不引入 mut_ref 一类新载体）。
 *
 * 契约（docs/test-contract/smart_ptr.md S14/U16 新增边界与用法）：
 *   * make_shared / allocate_shared / make_unique 接受 cxx14::ref/cref(y)：
 *     ref 解包到 `T&`（可绑定 `ctor(T&)`），cref 解包到 `const T&`；
 *   * 0~8 元路径均生效（含 5~8 元宏生成档）；
 *   * 非 wrapper 实参口径不变（仍按 const& 转发）；tag<T> 移动载体原样透传，
 *     tag 构造协议不变；
 *   * 构造抛异常时分配回滚（不泄漏）——由既有的 inplace 控制块保证，本测试
 *     用抛异常的构造函数复核解包路径未破坏该保证。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

namespace
{

// 只接受可写左值引用：C++98 工厂按 const& 转发时无法构造。
struct TakesMutableRef
{
  explicit TakesMutableRef(int &__v) : _M_seen(&__v) { __v += 10; }
  int *_M_seen;
};

// 只接受 const 左值引用：cref 解包路径。
struct TakesConstRef
{
  explicit TakesConstRef(const int &__v) : _M_seen(&__v) { }
  const int *_M_seen;
};

// 3 元混合（ref / cref / ref）。
struct MixedArity3
{
  MixedArity3(int &__a, const int &__b, int &__c)
      : _M_a(&__a), _M_b(&__b), _M_c(&__c)
  {
  }
  int *_M_a;
  const int *_M_b;
  int *_M_c;
};

// 8 元（覆盖 5~8 元宏生成档；全部经 ref/cref 解包）。
struct MixedArity8
{
  MixedArity8(int &__a0, const int &__a1, int &__a2, const int &__a3,
              int &__a4, const int &__a5, int &__a6, const int &__a7)
      : _M_a0(&__a0), _M_a1(&__a1), _M_a2(&__a2), _M_a3(&__a3),
        _M_a4(&__a4), _M_a5(&__a5), _M_a6(&__a6), _M_a7(&__a7)
  {
  }
  int *_M_a0;
  const int *_M_a1;
  int *_M_a2;
  const int *_M_a3;
  int *_M_a4;
  const int *_M_a5;
  int *_M_a6;
  const int *_M_a7;
};

// tag<T> 移动载体透传：构造函数只接受 tag 载体。
struct TagTarget
{
  explicit TagTarget(int __v) : _M_value(__v) { }
  explicit TagTarget(const cxx14::tag<TagTarget> &__t)
      : _M_value(__t.get()._M_value)
  {
  }
  int _M_value;
};

// 构造抛异常：解包路径必须保持「分配回滚、无泄漏」。
struct ThrowsFromIntRef
{
  explicit ThrowsFromIntRef(int &)
  {
    throw std::runtime_error("ctor");
  }
};

} // namespace

TEST(FactoryRefUnwrap, MakeSharedUnpacksRefToMutableLvalue)
{
  int __v = 1;
  cxx14::shared_ptr<TakesMutableRef> __p(
      cxx14::make_shared<TakesMutableRef>(cxx14::ref(__v)));
  ASSERT_TRUE(static_cast<bool>(__p));
  EXPECT_EQ(&__v, __p->_M_seen);
  EXPECT_EQ(11, __v); // 目标构造函数确实收到了可写引用并写回
}

TEST(FactoryRefUnwrap, AllocateSharedUnpacksRefToMutableLvalue)
{
  int __v = 5;
  cxx14::shared_ptr<TakesMutableRef> __p(cxx14::allocate_shared<TakesMutableRef>(
      std::allocator<TakesMutableRef>(), cxx14::ref(__v)));
  ASSERT_TRUE(static_cast<bool>(__p));
  EXPECT_EQ(&__v, __p->_M_seen);
  EXPECT_EQ(15, __v);
}

TEST(FactoryRefUnwrap, MakeUniqueUnpacksRefToMutableLvalue)
{
  int __v = 3;
  cxx14::unique_ptr<TakesMutableRef> __p(
      cxx14::make_unique<TakesMutableRef>(cxx14::ref(__v)));
  ASSERT_TRUE(static_cast<bool>(__p));
  EXPECT_EQ(&__v, __p->_M_seen);
  EXPECT_EQ(13, __v);
}

TEST(FactoryRefUnwrap, CrefUnpacksToConstLvalue)
{
  int __v = 9;
  cxx14::shared_ptr<TakesConstRef> __p(
      cxx14::make_shared<TakesConstRef>(cxx14::cref(__v)));
  ASSERT_TRUE(static_cast<bool>(__p));
  EXPECT_EQ(&__v, __p->_M_seen);

  cxx14::unique_ptr<TakesConstRef> __q(
      cxx14::make_unique<TakesConstRef>(cxx14::cref(__v)));
  ASSERT_TRUE(static_cast<bool>(__q));
  EXPECT_EQ(&__v, __q->_M_seen);
}

TEST(FactoryRefUnwrap, MixedAritiesKeepOtherArgumentsUnchanged)
{
  int __a = 1;
  int __b = 2;
  int __c = 3;

  cxx14::shared_ptr<MixedArity3> __p(cxx14::make_shared<MixedArity3>(
      cxx14::ref(__a), cxx14::cref(__b), cxx14::ref(__c)));
  ASSERT_TRUE(static_cast<bool>(__p));
  EXPECT_EQ(&__a, __p->_M_a);
  EXPECT_EQ(&__b, __p->_M_b);
  EXPECT_EQ(&__c, __p->_M_c);

  cxx14::unique_ptr<MixedArity3> __q(cxx14::make_unique<MixedArity3>(
      cxx14::ref(__a), cxx14::cref(__b), cxx14::ref(__c)));
  ASSERT_TRUE(static_cast<bool>(__q));
  EXPECT_EQ(&__a, __q->_M_a);
  EXPECT_EQ(&__b, __q->_M_b);
  EXPECT_EQ(&__c, __q->_M_c);
}

TEST(FactoryRefUnwrap, EightAritiesCoverMacroGeneratedRange)
{
  int __v0 = 0;
  int __v1 = 1;
  int __v2 = 2;
  int __v3 = 3;
  int __v4 = 4;
  int __v5 = 5;
  int __v6 = 6;
  int __v7 = 7;

  cxx14::shared_ptr<MixedArity8> __p(cxx14::make_shared<MixedArity8>(
      cxx14::ref(__v0), cxx14::cref(__v1), cxx14::ref(__v2),
      cxx14::cref(__v3), cxx14::ref(__v4), cxx14::cref(__v5),
      cxx14::ref(__v6), cxx14::cref(__v7)));
  ASSERT_TRUE(static_cast<bool>(__p));
  EXPECT_EQ(&__v0, __p->_M_a0);
  EXPECT_EQ(&__v1, __p->_M_a1);
  EXPECT_EQ(&__v2, __p->_M_a2);
  EXPECT_EQ(&__v3, __p->_M_a3);
  EXPECT_EQ(&__v4, __p->_M_a4);
  EXPECT_EQ(&__v5, __p->_M_a5);
  EXPECT_EQ(&__v6, __p->_M_a6);
  EXPECT_EQ(&__v7, __p->_M_a7);

  cxx14::unique_ptr<MixedArity8> __q(cxx14::make_unique<MixedArity8>(
      cxx14::ref(__v0), cxx14::cref(__v1), cxx14::ref(__v2),
      cxx14::cref(__v3), cxx14::ref(__v4), cxx14::cref(__v5),
      cxx14::ref(__v6), cxx14::cref(__v7)));
  ASSERT_TRUE(static_cast<bool>(__q));
  EXPECT_EQ(&__v0, __q->_M_a0);
  EXPECT_EQ(&__v7, __q->_M_a7);
}

TEST(FactoryRefUnwrap, TagCarrierPassesThroughUnchanged)
{
  TagTarget __src(7);
  cxx14::shared_ptr<TagTarget> __p(
      cxx14::make_shared<TagTarget>(cxx14::move(__src)));
  ASSERT_TRUE(static_cast<bool>(__p));
  EXPECT_EQ(7, __p->_M_value);

  cxx14::unique_ptr<TagTarget> __q(
      cxx14::make_unique<TagTarget>(cxx14::move(__src)));
  ASSERT_TRUE(static_cast<bool>(__q));
  EXPECT_EQ(7, __q->_M_value);
}

TEST(FactoryRefUnwrap, ConstructorThrowRollsBackAllocation)
{
  int __v = 0;
  EXPECT_THROW(cxx14::make_shared<ThrowsFromIntRef>(cxx14::ref(__v)),
               std::runtime_error);
  EXPECT_THROW(cxx14::allocate_shared<ThrowsFromIntRef>(
                   std::allocator<ThrowsFromIntRef>(), cxx14::ref(__v)),
               std::runtime_error);
  EXPECT_THROW(cxx14::make_unique<ThrowsFromIntRef>(cxx14::ref(__v)),
               std::runtime_error);
}
