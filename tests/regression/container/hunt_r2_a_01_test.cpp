// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/move/move.hpp>

#include <cstddef>
#include <stdexcept>

namespace
{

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
    other.get()._value = -1;
    ++live();
  }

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

}

TEST(ContainerRegression, HuntR2A01VectorInsertCopyStrongGuarantee)
{
  ThrowOnCopy::reset();
  {
    typedef cxx14::vector<ThrowOnCopy> Vector;
    Vector values;
    values.reserve(8);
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
    EXPECT_EQ(static_cast<std::size_t>(3), values.size());
    EXPECT_EQ(1, values[0].value());
    EXPECT_EQ(2, values[1].value());
    EXPECT_EQ(3, values[2].value());
    EXPECT_EQ(4, ThrowOnCopy::live());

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

    ThrowOnCopy::throw_at() = 3;
    bool tail_threw = false;
    try
      {
        values.insert(values.begin() + 1, bad);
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

    ThrowOnCopy::throw_at() = -1;
    ThrowOnCopy good(7);
    Vector::iterator inserted = values.insert(values.begin() + 2, good);
    EXPECT_EQ(7, inserted->value());
    EXPECT_EQ(static_cast<std::size_t>(4), values.size());
    EXPECT_EQ(1, values[0].value());
    EXPECT_EQ(2, values[1].value());
    EXPECT_EQ(7, values[2].value());
    EXPECT_EQ(3, values[3].value());
    EXPECT_EQ(6, ThrowOnCopy::live());
  }
  EXPECT_EQ(0, ThrowOnCopy::live());
}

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
        EXPECT_EQ(static_cast<std::size_t>(2), values.size());
        EXPECT_EQ(10, values[0].value());
        EXPECT_EQ(20, values[1].value());
      }
    EXPECT_EQ(3, TagThrower::live());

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
  EXPECT_EQ(0, TagThrower::live());
}
