// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 回归用例：HUNT-R2-A-01 —— vector 单元素插入（有备容量、中间位置）的强
// 异常保证。修复前实现先扩容 size、再构造新值；新值（拷贝构造 / 载体移动
// 构造）抛异常后容器残留“末元素副本”幽灵元素，反复重试会持续累积，属静默
// 数据损坏（契约 container-sequences:36/37 承诺强异常保证）。
#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

// 可观察生命周期、拷贝构造按值抛异常的值类型（无 tag 入口）：
// move_if_noexcept 退化为拷贝，覆盖 insert(pos, const T&) 的 _M_insert_aux 路径。
class ThrowOnCopy
{
public:
  static int& live()
  {
    static int value = 0;
    return value;
  }
  static int& throw_at()
  {
    static int value = -1;
    return value;
  }
  static void reset()
  {
    live() = 0;
    throw_at() = -1;
  }

  explicit ThrowOnCopy(int value_) : _value(value_) { ++live(); }

  ThrowOnCopy(const ThrowOnCopy& other) : _value(other._value)
  {
    if (_value == throw_at())
      throw std::runtime_error("ThrowOnCopy copy");
    ++live();
  }

  ThrowOnCopy& operator=(const ThrowOnCopy& other)
  {
    _value = other._value;
    return *this;
  }

  ~ThrowOnCopy() { --live(); }

  int value() const { return _value; }

private:
  int _value;
};

// 载体（tag）移动构造按值抛异常、且没有 tag 移动赋值的值类型：
// 末尾赋值退化为 T(tag) 构造，覆盖 insert(pos, tag<T>) 的 _M_insert_aux_arg 路径。
class TagThrower
{
public:
  static int& live()
  {
    static int value = 0;
    return value;
  }
  static int& throw_at()
  {
    static int value = -1;
    return value;
  }
  static void reset()
  {
    live() = 0;
    throw_at() = -1;
  }

  explicit TagThrower(int value_) : _value(value_) { ++live(); }

  TagThrower(const TagThrower& other) : _value(other._value) { ++live(); }

  TagThrower(const cxx14::tag<TagThrower>& other) : _value(other.get()._value)
  {
    if (_value == throw_at())
      throw std::runtime_error("TagThrower tag constructor");
    other.get()._value = -1; // 真实转移的可观察痕迹
    ++live();
  }

  // 只有拷贝赋值，没有 `operator=(const tag<TagThrower>&)`。
  TagThrower& operator=(const TagThrower& other)
  {
    _value = other._value;
    return *this;
  }

  ~TagThrower() { --live(); }

  int value() const { return _value; }

private:
  int _value;
};

} // namespace

// REGRESSION: HUNT-R2-A-01
TEST(ContainerRegression, HuntR2A01VectorInsertCopyStrongGuarantee)
{
  ThrowOnCopy::reset();
  {
    typedef cxx14::vector<ThrowOnCopy> Vector;
    Vector values;
    values.reserve(8); // 有备容量 -> 走原地插入（非扩容）分支
    values.push_back(ThrowOnCopy(1));
    values.push_back(ThrowOnCopy(2));
    values.push_back(ThrowOnCopy(3));
    ASSERT_EQ(static_cast<std::size_t>(3), values.size());

    ThrowOnCopy bad(13);
    ThrowOnCopy::throw_at() = 13;
    bool threw = false;
    try
      {
        values.insert(values.begin() + 1, bad);
      }
    catch (const std::runtime_error&)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    // 修复前：size=4 [1 2 3 3] —— 末元素副本成为幽灵元素。
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
    EXPECT_EQ(1, values[0].value());
    EXPECT_EQ(2, values[1].value());
    EXPECT_EQ(3, values[2].value());
    EXPECT_EQ(4, ThrowOnCopy::live()); // 3 个元素 + bad，无幽灵元素

    // 重试安全：连续失败不得累积。
    for (int i = 0; i < 3; ++i)
      {
        bool again = false;
        try
          {
            values.insert(values.begin(), bad);
          }
        catch (const std::runtime_error&)
          {
            again = true;
          }
        EXPECT_TRUE(again);
        EXPECT_EQ(static_cast<std::size_t>(3), values.size());
      }
    EXPECT_EQ(4, ThrowOnCopy::live());

    // 末元素拷贝构造抛异常（不是新值）：同样无效果。
    ThrowOnCopy::throw_at() = 3;
    bool tail_threw = false;
    try
      {
        values.insert(values.begin() + 1, bad); // bad=13 的拷贝不抛
      }
    catch (const std::runtime_error&)
      {
        tail_threw = true;
      }
    EXPECT_TRUE(tail_threw);
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
    EXPECT_EQ(1, values[0].value());
    EXPECT_EQ(2, values[1].value());
    EXPECT_EQ(3, values[2].value());

    // 正常插入：内容与新元素位置与标准一致。
    ThrowOnCopy::throw_at() = -1;
    ThrowOnCopy good(7);
    Vector::iterator inserted = values.insert(values.begin() + 2, good);
    EXPECT_EQ(7, inserted->value());
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());
    EXPECT_EQ(1, values[0].value());
    EXPECT_EQ(2, values[1].value());
    EXPECT_EQ(7, values[2].value());
    EXPECT_EQ(3, values[3].value());
    EXPECT_EQ(6, ThrowOnCopy::live()); // 4 个元素 + bad + good
  }
  EXPECT_EQ(0, ThrowOnCopy::live()); // 无泄漏 / 无重复析构
}

// REGRESSION: HUNT-R2-A-01
TEST(ContainerRegression, HuntR2A01VectorInsertTagStrongGuarantee)
{
  TagThrower::reset();
  {
    typedef cxx14::vector<TagThrower> Vector;
    Vector values;
    values.reserve(16);
    values.push_back(TagThrower(10));
    values.push_back(TagThrower(20));
    ASSERT_EQ(static_cast<std::size_t>(2), values.size());

    TagThrower bad(13);
    TagThrower::throw_at() = 13;
    for (int i = 0; i < 3; ++i)
      {
        bool threw = false;
        try
          {
            values.insert(values.begin(), cxx14::move(bad));
          }
        catch (const std::runtime_error&)
          {
            threw = true;
          }
        EXPECT_TRUE(threw);
        // 修复前：size 3/4/5 逐次累积幽灵元素，且已有元素被搬移污染。
        EXPECT_EQ(static_cast<std::size_t>(2), values.size());
        EXPECT_EQ(10, values[0].value());
        EXPECT_EQ(20, values[1].value());
      }
    EXPECT_EQ(3, TagThrower::live()); // 2 个元素 + bad，无幽灵元素

    // 正常 tag 中间插入：原有元素顺序/值不变，新元素就位。
    TagThrower::throw_at() = -1;
    TagThrower good(7);
    Vector::iterator inserted = values.insert(values.begin() + 1,
                                               cxx14::move(good));
    EXPECT_EQ(7, inserted->value());
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
    EXPECT_EQ(10, values[0].value());
    EXPECT_EQ(7, values[1].value());
    EXPECT_EQ(20, values[2].value());
  }
  EXPECT_EQ(0, TagThrower::live()); // 无泄漏 / 无重复析构
}
