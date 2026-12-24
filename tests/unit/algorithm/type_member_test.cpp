// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm 单元测试：1.1.10 属性轮 —— 类型/成员/模板属性（C++98 模式）
//
// 覆盖（docs/验证/1.1.10/algorithm.md）：
//   * 内部缓冲类 cxx14::_Temporary_buffer 的 C++98 可观察类型/成员属性：
//     类型成员（value_type/pointer/iterator/size_type）、三 protected 成员、
//     非多态/非抽象/非平凡/非空/大小与运行期构造析构（标准布局/不可拷贝/
//     不可移动等精确 trait 值由 tests/cxx14/algorithm 锁定：C++98 旧编译器
//     无精确内建；类级 final 由 C++14 TU 锁定）；
//   * 运行期形状与 GCC 6.4 语义：requested_size 为区间长度、size 为实际分配
//     元素数、end-begin==size、缓冲以首元素构造并搬回、输入不被修改、空区间
//     零分配；第二实例化 `_Temporary_buffer<long*, long>`；
//   * 公开函数模板的显式模板实参与重载决议（sort/min/max/accumulate/
//     transform/find/count/minmax）：比较器/操作/谓词为函数对象或函数指针；
//   * 内部辅助 `__lg` 的 int/long 重载与模板兜底（非公开 API，契约 §7 B 行）；
//   * 模板默认实参：公开算法/数值函数模板无默认模板实参（由契约 §7/§15 文档
//     化；本 TU 以显式给出全部模板实参的调用验证不会缺省依赖）。
// 只经公开聚合头与标准库；不写平台/编译器/标准条件分支（B 类边界见 §15）。

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/type_traits/type_traits.hpp>

namespace {

typedef cxx14::_Temporary_buffer<int*, int> IntBuffer;
typedef cxx14::_Temporary_buffer<long*, long> LongBuffer;

// 派生探针：读取 protected 数据成员（不改变库的访问控制）。
class BufferProbe : public IntBuffer {
 public:
  BufferProbe(int* first, int* last) : IntBuffer(first, last) {}

  std::ptrdiff_t original_len() const { return _M_original_len; }
  std::ptrdiff_t len() const { return _M_len; }
  int* buffer() const { return _M_buffer; }
};

struct Descending {
  bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

struct Square {
  int operator()(int value) const { return value * value; }
};

struct LessFunctor {
  bool operator()(int lhs, int rhs) const { return lhs < rhs; }
};

bool less_function(int lhs, int rhs) { return lhs < rhs; }

}  // namespace

TEST(AlgorithmTypeMembers, TemporaryBufferTypeMembersAndTraitsInCxx98Mode)
{
  EXPECT_TRUE((cxx14::is_same<IntBuffer::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntBuffer::pointer, int*>::value));
  EXPECT_TRUE((cxx14::is_same<IntBuffer::iterator, IntBuffer::pointer>::value));
  EXPECT_TRUE((cxx14::is_same<IntBuffer::size_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<LongBuffer::value_type, long>::value));
  EXPECT_TRUE((cxx14::is_same<LongBuffer::pointer, long*>::value));
  EXPECT_TRUE(
      (cxx14::is_same<LongBuffer::size_type, std::ptrdiff_t>::value));

  // 精确 trait 矩阵（standard_layout、copy/move constructible/assignable、
  // 双参/单参 is_constructible）由 C++14 档锁定：
  // tests/cxx14/algorithm/algorithm_cxx14_type_member_test.cpp（std 对拍）。
  // C++98 旧编译器（GCC 4.4 / Clang 3.4）仅以 __is_pod 近似 layout/trivial、
  // 无精确构造/赋值内建（对不可拷贝类乐观判真），故此处只断言旧编译器可
  // 保证的 non-polymorphic/non-abstract/非平凡/非空/大小与运行期构造析构。
  EXPECT_FALSE((cxx14::is_polymorphic<IntBuffer>::value));
  EXPECT_FALSE((cxx14::is_abstract<IntBuffer>::value));
  EXPECT_FALSE((cxx14::is_trivial<IntBuffer>::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<IntBuffer>::value));
  EXPECT_FALSE((cxx14::is_trivially_destructible<IntBuffer>::value));
  EXPECT_FALSE((cxx14::is_default_constructible<IntBuffer>::value));
  EXPECT_FALSE((cxx14::is_empty<IntBuffer>::value));
  EXPECT_FALSE((cxx14::is_constructible<IntBuffer, int*>::value));
  EXPECT_EQ(sizeof(IntBuffer), sizeof(std::ptrdiff_t) + 2 * sizeof(int*));
  EXPECT_EQ(sizeof(IntBuffer::value_type), sizeof(int));
  EXPECT_EQ(sizeof(IntBuffer::pointer), sizeof(int*));
  EXPECT_EQ(sizeof(IntBuffer::size_type), sizeof(std::ptrdiff_t));

  // 运行期构造/析构/布局行为（旧编译器 C++98 可观察语义）：区间构造后缓冲
  // 以首元素填充、输入不变，离开作用域由析构释放。
  {
    int runtime_data[4] = {7, 7, 7, 7};
    IntBuffer runtime_buffer(runtime_data, runtime_data + 4);
    EXPECT_EQ(runtime_buffer.requested_size(),
              static_cast<std::ptrdiff_t>(4));
    EXPECT_LE(runtime_buffer.size(), runtime_buffer.requested_size());
    EXPECT_GE(runtime_buffer.size(), static_cast<std::ptrdiff_t>(0));
    if (runtime_buffer.begin() != 0)
      {
        for (int* p = runtime_buffer.begin(); p != runtime_buffer.end(); ++p)
          EXPECT_EQ(*p, 7);
      }
    for (int i = 0; i < 4; ++i)
      EXPECT_EQ(runtime_data[i], 7);
  }
}

TEST(AlgorithmTypeMembers, TemporaryBufferProtectedMembersAndRuntimeShape)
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

  // const 限定成员：size()/requested_size()（begin()/end() 非 const 由 C++14 TU 锁定）。
  const IntBuffer& cbuf = buf;
  EXPECT_EQ(cbuf.requested_size(), static_cast<std::ptrdiff_t>(6));
  EXPECT_EQ(cbuf.size(), buf.len());

  // 空区间：零分配、零元素、指针为空。
  int empty_data[1] = {5};
  BufferProbe empty(empty_data, empty_data);
  EXPECT_EQ(empty.requested_size(), static_cast<std::ptrdiff_t>(0));
  EXPECT_EQ(empty.original_len(), static_cast<std::ptrdiff_t>(0));
  EXPECT_EQ(empty.size(), static_cast<std::ptrdiff_t>(0));
  EXPECT_EQ(empty.begin(), static_cast<int*>(0));
  EXPECT_EQ(empty.end(), static_cast<int*>(0));
  EXPECT_EQ(empty.buffer(), static_cast<int*>(0));

  // 单元素区间：缓冲区元素等于首元素，输入保持不变。
  BufferProbe one(empty_data, empty_data + 1);
  EXPECT_EQ(one.requested_size(), static_cast<std::ptrdiff_t>(1));
  EXPECT_LE(one.size(), one.requested_size());
  if (one.begin() != 0) {
    EXPECT_EQ(one.end() - one.begin(), one.size());
    EXPECT_EQ(*one.begin(), 5);
  }
  EXPECT_EQ(empty_data[0], 5);

  // 第二实例化（long 元素）：类型成员随 _Tp 变化。
  long long_data[3] = {4L, 4L, 4L};
  LongBuffer long_buffer(long_data, long_data + 3);
  EXPECT_EQ(long_buffer.requested_size(), static_cast<std::ptrdiff_t>(3));
  EXPECT_LE(long_buffer.size(), long_buffer.requested_size());
  if (long_buffer.begin() != 0) {
    EXPECT_EQ(long_buffer.end() - long_buffer.begin(), long_buffer.size());
    for (long* p = long_buffer.begin(); p != long_buffer.end(); ++p) {
      EXPECT_EQ(*p, 4L);
    }
  }
  for (int i = 0; i < 3; ++i) {
    EXPECT_EQ(long_data[i], 4L);
  }
}

TEST(AlgorithmTypeMembers, ExplicitTemplateArgumentsUseDeducedAndNamedParameters)
{
  // sort：默认比较、函数对象比较器、函数指针比较器（显式模板实参）。
  // CONTRACT: algorithm:55
  int ascending[5] = {5, 3, 4, 1, 2};
  cxx14::sort<int*>(ascending, ascending + 5);
  EXPECT_EQ(ascending[0], 1);
  EXPECT_EQ(ascending[4], 5);

  int descending[5] = {5, 3, 4, 1, 2};
  cxx14::sort<int*, Descending>(descending, descending + 5, Descending());
  EXPECT_EQ(descending[0], 5);
  EXPECT_EQ(descending[4], 1);

  int with_fp[5] = {5, 3, 4, 1, 2};
  cxx14::sort<int*, bool (*)(int, int)>(with_fp, with_fp + 5,
                                        &less_function);
  EXPECT_EQ(with_fp[0], 1);
  EXPECT_EQ(with_fp[4], 5);
  EXPECT_TRUE(cxx14::is_sorted(with_fp, with_fp + 5));

  // CONTRACT: algorithm:56
  int stable_values[4] = {2, 1, 2, 1};
  cxx14::stable_sort<int*>(stable_values, stable_values + 4);
  EXPECT_EQ(stable_values[0], 1);
  EXPECT_EQ(stable_values[1], 1);
  EXPECT_EQ(stable_values[2], 2);
  EXPECT_EQ(stable_values[3], 2);

  // CONTRACT: algorithm:42
  int reversed[4] = {1, 2, 3, 4};
  cxx14::reverse<int*>(reversed, reversed + 4);
  EXPECT_EQ(reversed[0], 4);
  EXPECT_EQ(reversed[3], 1);

  // min/max：显式 T 名 + 引用身份；函数对象重载。
  // CONTRACT: algorithm:79
  // CONTRACT: algorithm:80
  // CONTRACT: algorithm:84
  int low = 7;
  int high = 9;
  EXPECT_EQ(&cxx14::min<int>(low, high), &low);
  EXPECT_EQ(&cxx14::max<int>(low, high), &high);
  EXPECT_EQ(&cxx14::min(low, high, Descending()), &high);
  EXPECT_EQ(&cxx14::max(low, high, Descending()), &low);
  cxx14::pair<const int&, const int&> extrema =
      cxx14::minmax(low, high, LessFunctor());
  EXPECT_EQ(&extrema.first, &low);
  EXPECT_EQ(&extrema.second, &high);

  // find/count：显式全部模板实参（_InputIterator, _Tp）。
  // CONTRACT: algorithm:5
  // CONTRACT: algorithm:11
  int values[5] = {5, 3, 4, 1, 2};
  EXPECT_EQ((cxx14::find<int*, int>(values, values + 5, 4)), values + 2);
  EXPECT_EQ((cxx14::count<int*, int>(values, values + 5, 2)),
            static_cast<std::ptrdiff_t>(1));

  // accumulate/transform：显式输入/输出/操作类型。
  // CONTRACT: algorithm:88
  // CONTRACT: algorithm:28
  int numbers[4] = {1, 2, 3, 4};
  EXPECT_EQ((cxx14::accumulate<int*, int>(numbers, numbers + 4, 10)), 20);
  int squares[4] = {0, 0, 0, 0};
  EXPECT_EQ((cxx14::transform<int*, int*, Square>(numbers, numbers + 4, squares,
                                                  Square())),
            squares + 4);
  EXPECT_EQ(squares[0], 1);
  EXPECT_EQ(squares[3], 16);

  // 函数对象/函数指针经默认推导（不写显式模板实参）。
  int deduced[4] = {4, 1, 3, 2};
  cxx14::sort(deduced, deduced + 4, Descending());
  EXPECT_EQ(deduced[0], 4);
  EXPECT_EQ(deduced[3], 1);
  int deduced_fp[4] = {4, 1, 3, 2};
  cxx14::sort(deduced_fp, deduced_fp + 4, &less_function);
  EXPECT_EQ(deduced_fp[0], 1);
  EXPECT_EQ(deduced_fp[3], 4);
}

TEST(AlgorithmTypeMembers, InternalLgOverloadsAndTemplateFallback)
{
  // 非公开辅助（契约 §7 B 行）：int/long 走内建快速路径；unsigned long 等
  // 其他整数类型精确匹配模板兜底，语义为向下取整 log2（同 GCC 6.4 long long 重载）。
  EXPECT_EQ(cxx14::__lg(1), 0);
  EXPECT_EQ(cxx14::__lg(16), 4);
  EXPECT_EQ(cxx14::__lg(17), 4);
  EXPECT_EQ(cxx14::__lg(static_cast<long>(1)), 0);
  EXPECT_EQ(cxx14::__lg(static_cast<long>(1024)), 10);
  EXPECT_EQ(cxx14::__lg(static_cast<unsigned long>(1)), 0);
  EXPECT_EQ(cxx14::__lg(static_cast<unsigned long>(16)), 4);
  EXPECT_EQ(cxx14::__lg(static_cast<unsigned long>(17)), 4);
  EXPECT_EQ(cxx14::__lg(static_cast<unsigned short>(255)), 7);
  EXPECT_EQ(cxx14::__lg(static_cast<unsigned char>(2)), 1);
}
