// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace {

typedef cxx14::_Temporary_buffer<int*, int> IntBuffer;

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

}
