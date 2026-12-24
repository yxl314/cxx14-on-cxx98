// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · C++14 类型/成员属性（1.1.10 属性族审计：类型成员/特殊成员/访问控制）
//
// 口径：1.1.7 已将 cxx14::_Temporary_buffer 登记为「内部实现细节、非公开 API」，
// 但 stable_sort / stable_partition / inplace_merge 的缓冲语义由它承载。
// 本 TU 锁定其可观察类型/成员属性（形态对齐 GCC 6.4 bits/stl_tempbuf.h:122-187）：
//   * 类型成员 value_type/pointer/iterator/size_type 与三 protected 数据成员；
//   * 标准布局、非 trivial、非 trivially copyable、不可默认构造、不可拷贝/
//     移动、非 final、非空、非字面类型；用户提供构析，不可能是聚合；
//   * size()/requested_size() 为 const 成员，begin()/end() 保持非 const；
//   * 运行期：requested_size 为区间长度，0<=size<=requested_size，
//     end-begin==size，缓冲区元素以首元素拷贝构造填充（GCC 6.4 语义），
//     输入区间不被修改；空区间不分配。
// 只经公开聚合头与标准库，不写平台/编译器/标准条件分支。
// 覆盖契约行：algorithm:51/56/67（内部缓冲类为这些算法服务；1.1.7/1.1.10 仅
// 锁类型成员与访问属性，不新增公开 API 承诺）。

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace {

typedef cxx14::_Temporary_buffer<int*, int> IntBuffer;

// 派生探针：读取 protected 数据成员的类型与运行期值（不改变库的访问控制）。
class BufferProbe : public IntBuffer {
 public:
  BufferProbe(int* first, int* last) : IntBuffer(first, last) {}

  typedef decltype(_M_original_len) original_len_type;
  typedef decltype(_M_len) len_type;
  typedef decltype(_M_buffer) buffer_type;

  std::ptrdiff_t original_len() const { return _M_original_len; }
  std::ptrdiff_t len() const { return _M_len; }
  int* buffer() const { return _M_buffer; }
};

template <typename T>
auto has_const_begin_probe(int) -> decltype(std::declval<const T&>().begin(),
                                           std::true_type());
template <typename T>
std::false_type has_const_begin_probe(...);

template <typename T>
auto has_const_end_probe(int) -> decltype(std::declval<const T&>().end(),
                                         std::true_type());
template <typename T>
std::false_type has_const_end_probe(...);

// ---- 类型成员（stdio/compiler 无关的标准 trait，静态期锁定） ----
static_assert(std::is_same<IntBuffer::value_type, int>::value,
              "value_type 应为 _Tp");
static_assert(std::is_same<IntBuffer::pointer, int*>::value,
              "pointer 应为 value_type*");
static_assert(std::is_same<IntBuffer::iterator, IntBuffer::pointer>::value,
              "iterator 应为 pointer");
static_assert(std::is_same<IntBuffer::size_type, std::ptrdiff_t>::value,
              "size_type 应为 ptrdiff_t（同 GCC 6.4）");
static_assert(std::is_same<BufferProbe::original_len_type,
                           std::ptrdiff_t>::value,
              "_M_original_len 应为 size_type");
static_assert(std::is_same<BufferProbe::len_type, std::ptrdiff_t>::value,
              "_M_len 应为 size_type");
static_assert(std::is_same<BufferProbe::buffer_type, int*>::value,
              "_M_buffer 应为 pointer");

// ---- 类型属性：标准布局但非平凡；用户构析/私有拷贝阻止多类特殊成员 ----
static_assert(std::is_standard_layout<IntBuffer>::value,
              "三成员同类访问级、无虚函数/基类 → 标准布局");
static_assert(!std::is_trivial<IntBuffer>::value, "用户提供构造/析构 → 非平凡");
static_assert(!std::is_trivially_copyable<IntBuffer>::value,
              "用户提供析构与私有拷贝 → 非可平凡复制");
static_assert(!std::is_trivially_destructible<IntBuffer>::value,
              "用户提供析构 → 非平凡析构");
static_assert(!std::is_default_constructible<IntBuffer>::value,
              "仅 (first,last) 构造 → 不可默认构造");
static_assert(!std::is_copy_constructible<IntBuffer>::value,
              "私有拷贝构造声明（未定义）→ 不可拷贝构造");
static_assert(!std::is_copy_assignable<IntBuffer>::value,
              "私有拷贝赋值声明（未定义）→ 不可拷贝赋值");
static_assert(!std::is_move_constructible<IntBuffer>::value,
              "无移动构造且拷贝被禁 → 不可移动构造");
static_assert(!std::is_move_assignable<IntBuffer>::value,
              "无移动赋值且拷贝被禁 → 不可移动赋值");
static_assert(!std::is_final<IntBuffer>::value,
              "1.1.7/1.1.10：内部类未加 final（可派生探针）");
static_assert(!std::is_empty<IntBuffer>::value, "含三数据成员 → 非空类");
static_assert(!std::is_literal_type<IntBuffer>::value,
              "析构非 constexpr → 非字面类型");
static_assert(std::is_constructible<IntBuffer, int*, int*>::value,
              "(first,last) 构造可用");
static_assert(!std::is_constructible<IntBuffer, int*>::value,
              "不接受单迭代器/默认参数");
static_assert(std::is_nothrow_destructible<IntBuffer>::value,
              "析构隐式 noexcept（成员仅指针）");
static_assert(std::is_same<decltype(&IntBuffer::size),
                           std::ptrdiff_t (IntBuffer::*)() const>::value,
              "size() 为 const 成员函数");
static_assert(std::is_same<decltype(&IntBuffer::requested_size),
                           std::ptrdiff_t (IntBuffer::*)() const>::value,
              "requested_size() 为 const 成员函数");
static_assert(std::is_same<decltype(&IntBuffer::begin),
                           int* (IntBuffer::*)()>::value,
              "begin() 保持非 const（GCC 6.4 同）");
static_assert(std::is_same<decltype(&IntBuffer::end), int* (IntBuffer::*)()>::value,
              "end() 保持非 const（GCC 6.4 同）");
static_assert(!decltype(has_const_begin_probe<IntBuffer>(0))::value,
              "const _Temporary_buffer 上不得可调 begin()");
static_assert(!decltype(has_const_end_probe<IntBuffer>(0))::value,
              "const _Temporary_buffer 上不得可调 end()");
static_assert(sizeof(IntBuffer) == sizeof(std::ptrdiff_t) + 2 * sizeof(int*),
              "三成员无额外状态/虚表");
static_assert(alignof(IntBuffer) ==
                  (alignof(std::ptrdiff_t) > alignof(int*)
                       ? alignof(std::ptrdiff_t)
                       : alignof(int*)),
              "对齐由最严格成员决定");

TEST(AlgorithmCxx14TypeMembers, TemporaryBufferTypeMembersAndTraits)
{
  EXPECT_TRUE((std::is_same<IntBuffer::value_type, int>::value));
  EXPECT_TRUE((std::is_same<IntBuffer::pointer, int*>::value));
  EXPECT_TRUE((std::is_same<IntBuffer::iterator, int*>::value));
  EXPECT_TRUE((std::is_same<IntBuffer::size_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((std::is_same<BufferProbe::original_len_type,
                            std::ptrdiff_t>::value));
  EXPECT_TRUE((std::is_same<BufferProbe::len_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((std::is_same<BufferProbe::buffer_type, int*>::value));
  EXPECT_TRUE(std::is_standard_layout<IntBuffer>::value);
  EXPECT_FALSE(std::is_trivial<IntBuffer>::value);
  EXPECT_FALSE(std::is_trivially_copyable<IntBuffer>::value);
  EXPECT_FALSE(std::is_trivially_destructible<IntBuffer>::value);
  EXPECT_FALSE(std::is_default_constructible<IntBuffer>::value);
  EXPECT_FALSE(std::is_copy_constructible<IntBuffer>::value);
  EXPECT_FALSE(std::is_copy_assignable<IntBuffer>::value);
  EXPECT_FALSE(std::is_move_constructible<IntBuffer>::value);
  EXPECT_FALSE(std::is_move_assignable<IntBuffer>::value);
  EXPECT_FALSE(std::is_final<IntBuffer>::value);
  EXPECT_FALSE(std::is_empty<IntBuffer>::value);
  EXPECT_FALSE(std::is_literal_type<IntBuffer>::value);
  EXPECT_TRUE((std::is_constructible<IntBuffer, int*, int*>::value));
  EXPECT_FALSE((std::is_constructible<IntBuffer, int*>::value));
  EXPECT_TRUE(std::is_nothrow_destructible<IntBuffer>::value);
  EXPECT_EQ(sizeof(IntBuffer), sizeof(std::ptrdiff_t) + 2 * sizeof(int*));
}

TEST(AlgorithmCxx14TypeMembers, TemporaryBufferProtectedMembersAndRuntimeShape)
{
  int data[6] = {9, 9, 9, 9, 9, 9};
  BufferProbe buf(data, data + 6);
  EXPECT_EQ(buf.requested_size(), static_cast<std::ptrdiff_t>(6));
  EXPECT_EQ(buf.original_len(), static_cast<std::ptrdiff_t>(6));
  EXPECT_GE(buf.size(), static_cast<std::ptrdiff_t>(0));
  EXPECT_LE(buf.size(), buf.requested_size());
  EXPECT_EQ(buf.len(), buf.size());
  EXPECT_EQ(buf.buffer(), buf.begin());
  if (buf.begin() != 0) {
    EXPECT_EQ(buf.end() - buf.begin(), buf.size());
    for (int* p = buf.begin(); p != buf.end(); ++p) {
      EXPECT_EQ(*p, 9);
    }
  } else {
    EXPECT_EQ(buf.end(), buf.begin());
  }
  // 缓冲区以首元素构造并搬移回原位，输入区间内容不被修改（GCC 6.4 语义）。
  for (int i = 0; i < 6; ++i) {
    EXPECT_EQ(data[i], 9);
  }
}

TEST(AlgorithmCxx14TypeMembers, TemporaryBufferMemberFunctionsKeepCvQualification)
{
  int data[4] = {1, 2, 3, 4};
  BufferProbe buf(data, data + 4);
  const IntBuffer& cbuf = buf;
  EXPECT_EQ(cbuf.requested_size(), static_cast<std::ptrdiff_t>(4));
  EXPECT_EQ(cbuf.size(), buf.len());
  EXPECT_GE(cbuf.size(), static_cast<std::ptrdiff_t>(0));
  EXPECT_LE(cbuf.size(), static_cast<std::ptrdiff_t>(4));
  typedef std::ptrdiff_t (IntBuffer::*const_size_fn)() const;
  typedef int* (IntBuffer::*mutable_iter_fn)();
  const_size_fn size_fn = &IntBuffer::size;
  const_size_fn requested_fn = &IntBuffer::requested_size;
  mutable_iter_fn begin_fn = &IntBuffer::begin;
  mutable_iter_fn end_fn = &IntBuffer::end;
  EXPECT_EQ((buf.*size_fn)(), cbuf.size());
  EXPECT_EQ((buf.*requested_fn)(), cbuf.requested_size());
  EXPECT_EQ((buf.*begin_fn)(), buf.begin());
  EXPECT_EQ((buf.*end_fn)(), buf.end());
  if (buf.begin() != 0) {
    EXPECT_EQ(buf.end() - buf.begin(), buf.size());
    EXPECT_EQ(buf.begin(), buf.end() - buf.size());
  }
  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(data[i], i + 1);
  }
}

TEST(AlgorithmCxx14TypeMembers, TemporaryBufferEmptyAndSingleElement)
{
  int data[1] = {5};
  BufferProbe empty(data, data);
  EXPECT_EQ(empty.requested_size(), static_cast<std::ptrdiff_t>(0));
  EXPECT_EQ(empty.original_len(), static_cast<std::ptrdiff_t>(0));
  EXPECT_EQ(empty.size(), static_cast<std::ptrdiff_t>(0));
  EXPECT_EQ(empty.begin(), static_cast<int*>(0));
  EXPECT_EQ(empty.end(), static_cast<int*>(0));
  EXPECT_EQ(empty.buffer(), static_cast<int*>(0));
  EXPECT_EQ(data[0], 5);

  BufferProbe one(data, data + 1);
  EXPECT_EQ(one.requested_size(), static_cast<std::ptrdiff_t>(1));
  EXPECT_EQ(one.original_len(), static_cast<std::ptrdiff_t>(1));
  EXPECT_LE(one.size(), one.requested_size());
  if (one.begin() != 0) {
    EXPECT_EQ(one.end() - one.begin(), one.size());
    EXPECT_EQ(*one.begin(), 5);
  }
  EXPECT_EQ(data[0], 5);
}

}  // namespace
