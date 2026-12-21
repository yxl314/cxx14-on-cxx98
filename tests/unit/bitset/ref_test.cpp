// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// bitset 单元测试：1.1.2 属性轮 —— ref 限定 / 左右值调用 / 代理（reference）边界。
//
// 覆盖（docs/验证/1.1.2/bitset.md）：
//   * bitset 左值对象：变异成员返回 `bitset&`（链式）、复合赋值链；
//   * 右值 bitset 对象：观察者/变异成员调用（C++14 bitset 成员无 ref-qualifier，
//     右值可调用；cxx14 与 std 一致）；
//   * `operator[]` 返回 `reference` **按值**代理：prvalue 代理的链式赋值/flip、
//     代理常量引用绑定（prvalue 生命期延长）、代理之间赋值、右值 bitset 的代理；
//   * const 左值/const 右值视角：`operator[]` 返回 bool、观察者可用；
//   * 拷贝/赋值/流输出/hash 的左右值绑定；字符串源值类别；N=0 右值调用。
//
// 否定形态（const 对象写、const 代理写/flip、volatile bitset、右值流提取）与
// C++14 档右值引用绑定（reference&&、std::move）不在 C++98 测试面内，由桌面 tmp
// 探针锁定（§6）。
//
// 只经公开聚合头；无平台/编译器分支；纯 C++98。
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/container/container.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <sstream>
#include <string>

#include "unit/bitset/support_bitset_types.hpp"

// CONTRACT: bitset:21
// CONTRACT: bitset:23
// CONTRACT: bitset:25
// CONTRACT: bitset:38
// CONTRACT: bitset:39
// CONTRACT: bitset:40
// CONTRACT: bitset:41
// CONTRACT: bitset:42
TEST(BitsetRef, LvalueMutatorChainsAndReturnRefs)
{
  cxx14::bitset<8> bits;

  /* 无参/带位形态返回 *this 引用，可链式调用 */
  cxx14::bitset<8>& same = bits.set();
  EXPECT_EQ(&bits, &same);
  bits.reset();
  EXPECT_TRUE(bits.none());
  bits.set(1).set(3);
  EXPECT_TRUE(bits.test(1));
  EXPECT_TRUE(bits.test(3));
  bits.reset(1).flip(2);
  EXPECT_FALSE(bits.test(1));
  EXPECT_TRUE(bits.test(2));

  /* 复合赋值返回 *this 引用 */
  cxx14::bitset<8> operand(bstest::u64_t(0x0FUL));
  cxx14::bitset<8>& and_ref = (bits = operand);
  EXPECT_EQ(&bits, &and_ref);
  bits &= cxx14::bitset<8>(bstest::u64_t(0x03UL));
  EXPECT_EQ(0x03UL, bits.to_ulong());
  bits |= cxx14::bitset<8>(bstest::u64_t(0x0CUL));
  EXPECT_EQ(0x0FUL, bits.to_ulong());
  bits ^= cxx14::bitset<8>(bstest::u64_t(0x05UL));
  EXPECT_EQ(0x0AUL, bits.to_ulong());
  bits <<= 1;
  EXPECT_EQ(0x14UL, bits.to_ulong());
  bits >>= 2;
  EXPECT_EQ(0x05UL, bits.to_ulong());
}

// CONTRACT: bitset:8
// CONTRACT: bitset:9
// CONTRACT: bitset:13
// CONTRACT: bitset:27
// CONTRACT: bitset:28
// CONTRACT: bitset:29
// CONTRACT: bitset:36
// CONTRACT: bitset:48
// CONTRACT: bitset:49
TEST(BitsetRef, RvalueObjectObserverAndMutatorCalls)
{
  /* 右值 bitset 的观察者（成员无 ref-qualifier → 右值可调用） */
  EXPECT_EQ(8u, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).size());
  EXPECT_EQ(4u, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).count());
  EXPECT_EQ(0xA5UL, cxx14::bitset<8>(bstest::u64_t(0xA5UL)).to_ulong());
  EXPECT_EQ(bstest::text("10100101"),
            cxx14::bitset<8>(bstest::u64_t(0xA5UL)).to_string());
  EXPECT_FALSE(cxx14::bitset<8>(bstest::u64_t(0x0FUL)).all());
  EXPECT_TRUE(cxx14::bitset<8>(bstest::u64_t(0x00UL)).none());
  EXPECT_TRUE(cxx14::bitset<8>(bstest::u64_t(0x01UL)).any());
  EXPECT_TRUE(cxx14::bitset<8>(bstest::u64_t(0x01UL))[0]);
  EXPECT_FALSE(cxx14::bitset<8>(bstest::u64_t(0x01UL)).test(1));

  /* 右值 bitset 的变异成员：返回 *this 引用，仅在完整表达式内使用 */
  EXPECT_EQ(0xF0UL, cxx14::bitset<8>(bstest::u64_t(0x0FUL)).flip().to_ulong());
  EXPECT_EQ(0xFFUL, cxx14::bitset<8>(bstest::u64_t(0x00UL)).set().to_ulong());
  EXPECT_EQ(0x00UL, cxx14::bitset<8>(bstest::u64_t(0xFFUL)).reset().to_ulong());
  EXPECT_EQ(0x8FUL,
            cxx14::bitset<8>(bstest::u64_t(0x0FUL)).set(7).to_ulong());
  EXPECT_EQ(0xF0UL, (~cxx14::bitset<8>(bstest::u64_t(0x0FUL))).to_ulong());
  EXPECT_EQ(0x02UL,
            (cxx14::bitset<8>(bstest::u64_t(0x01UL)) << 1).to_ulong());
  EXPECT_EQ(0x01UL,
            (cxx14::bitset<8>(bstest::u64_t(0x02UL)) >> 1).to_ulong());
}

// CONTRACT: bitset:14
// CONTRACT: bitset:16
// CONTRACT: bitset:20
TEST(BitsetRef, SubscriptProxyPrvalueAndChain)
{
  cxx14::bitset<8> bits;

  /* operator[] 返回 reference 按值（prvalue）；operator= 返回 reference& 支持链式 */
  (bits[0] = true) = false;
  EXPECT_FALSE(bits.test(0));
  bits[0] = bits[1] = true;
  EXPECT_TRUE(bits.test(0));
  EXPECT_TRUE(bits.test(1));

  /* prvalue 代理的 flip() 链：flip 返回 reference&，二次翻转回到原值 */
  (bits[2].flip()).flip();
  EXPECT_FALSE(bits.test(2));
  bits[3].flip();
  EXPECT_TRUE(bits.test(3));

  /* 代理的逻辑非与 bool 转换：bit0/bit1 为 1、bit4 为 0 */
  EXPECT_FALSE(~bits[0]);
  EXPECT_TRUE(~bits[4]);
  EXPECT_TRUE(!(~bits[0]));
  EXPECT_TRUE(static_cast<bool>(bits[1]));
}

// CONTRACT: bitset:19
TEST(BitsetRef, ProxyConstReferenceLifetime)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  /* const 引用绑定到 prvalue 代理：生命期延长到作用域结束，可重复读取 */
  const cxx14::bitset<8>::reference& proxy_ref = bits[1];
  EXPECT_TRUE(static_cast<bool>(proxy_ref));
  EXPECT_FALSE(~proxy_ref);
  bits.reset(1);
  EXPECT_FALSE(static_cast<bool>(proxy_ref));

  /* 代理按值拷贝（复制位值视图，不共享目标） */
  bits.set(1);
  const cxx14::bitset<8>::reference copied = bits[1];
  EXPECT_TRUE(static_cast<bool>(copied));
}

// CONTRACT: bitset:17
TEST(BitsetRef, ProxyAssignFromProxy)
{
  cxx14::bitset<8> bits;
  bits.set(1);

  /* 代理之间赋值：拷贝位值，不重绑定；源位变化不影响目标 */
  bits[5] = bits[1];
  EXPECT_TRUE(bits.test(5));
  bits.reset(1);
  EXPECT_TRUE(bits.test(5));
  bits[6] = bits[7];
  EXPECT_FALSE(bits.test(6));
}

// CONTRACT: bitset:14
// CONTRACT: bitset:19
TEST(BitsetRef, ProxyFromRvalueBitset)
{
  /* 右值 bitset 的 operator[] 返回 reference 代理（仅完整表达式内使用） */
  EXPECT_TRUE(static_cast<bool>(cxx14::bitset<8>(bstest::u64_t(0x02UL))[1]));
  EXPECT_FALSE(static_cast<bool>(cxx14::bitset<8>(bstest::u64_t(0x02UL))[0]));

  /* 右值 bitset 的代理值赋给左值 bitset 的代理 */
  cxx14::bitset<8> target;
  target[4] = cxx14::bitset<8>(bstest::u64_t(0x01UL))[0];
  EXPECT_TRUE(target.test(4));
}

// CONTRACT: bitset:15
// CONTRACT: bitset:8
// CONTRACT: bitset:10
// CONTRACT: bitset:11
// CONTRACT: bitset:12
TEST(BitsetRef, ConstObjectAndConstTemporaryObservers)
{
  cxx14::bitset<8> bits(bstest::u64_t(0xA5UL));
  const cxx14::bitset<8>& view = bits;

  /* const 左值视角：operator[] 返回 bool，观察者可用 */
  EXPECT_TRUE(view[0]);
  EXPECT_FALSE(view[1]);
  EXPECT_TRUE(view[0] == bits.test(0));
  EXPECT_EQ(4u, view.count());
  EXPECT_EQ(0xA5UL, view.to_ulong());
  EXPECT_EQ(bstest::text("10100101"), view.to_string());

  /* const 右值/临时对象视角 */
  const cxx14::bitset<8> frozen(bstest::u64_t(0x0FUL));
  EXPECT_TRUE(frozen[0]);
  EXPECT_EQ(0x0FUL, frozen.to_ulong());
  EXPECT_EQ(4u, frozen.count());
  const cxx14::bitset<8> empty;
  EXPECT_TRUE(empty.none());
  EXPECT_EQ(bstest::text("00000000"), empty.to_string());
}

// CONTRACT: bitset:1
// CONTRACT: bitset:2
// CONTRACT: bitset:43
// CONTRACT: bitset:44
TEST(BitsetRef, CopyAssignAndCompareRvalue)
{
  /* 从右值临时拷贝构造/赋值 */
  cxx14::bitset<8> copied(cxx14::bitset<8>(bstest::u64_t(0x5AUL)));
  EXPECT_EQ(0x5AUL, copied.to_ulong());

  cxx14::bitset<8> assigned;
  assigned = cxx14::bitset<8>(bstest::u64_t(0xA5UL));
  EXPECT_EQ(0xA5UL, assigned.to_ulong());

  /* 比较运算符接受左值/右值混合 */
  EXPECT_TRUE(cxx14::bitset<8>(bstest::u64_t(0xA5UL)) == assigned);
  EXPECT_FALSE(copied == assigned);
  EXPECT_TRUE(copied != assigned);
}

// CONTRACT: bitset:51
// CONTRACT: bitset:52
TEST(BitsetRef, StreamAndHashRvalue)
{
  std::ostringstream out;
  out << cxx14::bitset<8>(bstest::u64_t(0x0FUL));
  EXPECT_EQ(bstest::text("00001111"), out.str());

  cxx14::hash< cxx14::bitset<8> > hasher;
  const cxx14::hash< cxx14::bitset<8> > const_hasher = cxx14::hash< cxx14::bitset<8> >();
  EXPECT_EQ(hasher(cxx14::bitset<8>(bstest::u64_t(0x0FUL))),
            const_hasher(cxx14::bitset<8>(bstest::u64_t(0x0FUL))));
  EXPECT_EQ(hasher(cxx14::bitset<8>(bstest::u64_t(0x0FUL))),
            hasher(cxx14::bitset<8>(bstest::u64_t(0x0FUL))));
}

// CONTRACT: bitset:4
// CONTRACT: bitset:5
// CONTRACT: bitset:7
TEST(BitsetRef, StringSourceValueCategories)
{
  bstest::string text("10101010");
  const bstest::string const_text("11110000");

  const cxx14::bitset<8> from_lvalue(text);
  const cxx14::bitset<8> from_const_lvalue(const_text);
  const cxx14::bitset<8> from_rvalue(bstest::text("11001100"));
  EXPECT_EQ(0xAAUL, from_lvalue.to_ulong());
  EXPECT_EQ(0xF0UL, from_const_lvalue.to_ulong());
  EXPECT_EQ(0xCCUL, from_rvalue.to_ulong());

  const cxx14::bitset<8> from_pointer("1010");
  EXPECT_EQ(0x0AUL, from_pointer.to_ulong());
}

// CONTRACT: bitset:1
// CONTRACT: bitset:27
TEST(BitsetRef, ZeroWidthRvalueCalls)
{
  EXPECT_EQ(0u, cxx14::bitset<0>().size());
  EXPECT_EQ(0u, cxx14::bitset<0>().count());
  EXPECT_TRUE(cxx14::bitset<0>().all());
  EXPECT_FALSE(cxx14::bitset<0>().any());
  EXPECT_TRUE(cxx14::bitset<0>().none());
  EXPECT_EQ(0UL, cxx14::bitset<0>().to_ulong());
  EXPECT_TRUE(cxx14::bitset<0>().to_string().empty());
  EXPECT_EQ(0u, cxx14::bitset<0>().flip().to_ulong());
  EXPECT_EQ(0u, cxx14::bitset<0>().set().to_ulong());
  EXPECT_EQ(0u, cxx14::bitset<0>().reset().to_ulong());
}
