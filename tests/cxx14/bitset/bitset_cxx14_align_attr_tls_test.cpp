// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.8 属性审查（标准属性 / 对齐 / TLS）· bitset · C++14 标准模式测试
//
// 审计结论（证据化；详见 docs/验证/1.1.8/bitset.md 与 docs/test-contract/bitset.md §1.2/§12）：
//   1. 标准属性（B2）：公开头 `include/cxx14/bitset/bitset.hpp` 1494 行对
//      `[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]` /
//      `CXX14_NORETURN` / `CXX14_DEPRECATED` / `CXX14_ALIGNAS` / `CXX14_ALIGNOF`
//      均 0 消费点：bitset 无 noreturn 声明点、无废弃接口、无 carries_dependency
//      消费点，不伪造可选设施；抛出助手 `using` 转发的 `detail::error::__throw_*`
//      的 `[[noreturn]]` 属错误层而非本模块。本 TU 以 -Werror 完整调用公开面，
//      若未来给公开 API 加 `[[deprecated]]` 或误加 `[[noreturn]]`，默认告警/
//      诊断会直接令编译失败（B2 的编译期哨兵）；同时验证 include 后用户侧
//      `[[noreturn]]` / `[[deprecated]]` / `alignas` / `alignof` / `thread_local`
//      标准拼写仍可正常使用（头内无关键字宏窗口）。
//   2. 对齐（B1）：bitset<N> 私有继承 `_Base_bitset<WORDS(N)>`，后者恰为
//      `unsigned long _M_w[_Nw]`（GCC 6.4 `third_party/gcc-6.4/include/c++/6/bitset:73-76`）；
//      `_Base_bitset<1>` 为单 `_WordT _M_w`（:374-375），`_Base_bitset<0>` 无数据
//      成员（:519-520）；`reference` 为 `_WordT* _M_wp; size_t _M_bpos;`（:802-803）；
//      `hash<bitset<N>>` 空继承 `__hash_base`（:1561-1568）。故 N≥1 时
//      `alignof(bitset<N>) == alignof(unsigned long)`，
//      `sizeof(bitset<N>) == ceil(N / (8*sizeof(unsigned long))) * sizeof(unsigned long)`，
//      `bitset<0>` 空类 1/1，`reference` 对齐=指针/大小=指针+size_t，`hash` 空类 1/1；
//      自然对齐 ≤ `alignof(std::max_align_t)` → 非 over-aligned，普通 `operator new`
//      即满足对齐。C++14 无 aligned new：over-aligned 堆分配不由库保证（B1）。
//      `alignas(32/64)` 容器与 `std::aligned_storage` 的栈/静态存储对齐由编译器
//      保证；over-aligned 临时缓冲/节点不在 bitset 公开面内。
//   3. TLS（B3）：公开头 `thread_local` / `__thread` 0 命中、模块无类静态/函数
//      静态/内部 TLS 载体（42 处 `static` 全为静态成员函数/静态常量，无静态数据
//      成员）；标准 [template.bitset] 无 TLS 公开 API → 无缺口需补、不新增公开
//      TLS API。C++11+ 用户可自建 `thread_local cxx14::bitset<N>`（本 TU 锁定每线程
//      独立实例、默认零初始化、带初值构造每线程恰好初始化一次、计数器隔离）；
//      C++98 无 `thread_local`（范围 §5 D，B3 登记）。
//
// 本文件只 include 公开聚合头、标准库与 gtest；不引用 CXX14_DETAIL_* 宏或
// cxx14::detail:: 命名空间（测试纯度 R14）。
// CONTRACT: bitset:B1
// CONTRACT: bitset:B2
// CONTRACT: bitset:B3

#include <cxx14/bitset/bitset.hpp>
#include <gtest/gtest.h>

#include <bitset>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>

namespace {

namespace cxx14_std_mode_selfcheck {
constexpr int sum_to_six() { return 1 + 2 + 3; }
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
} // namespace cxx14_std_mode_selfcheck

typedef ::cxx14::bitset<8> bitset8;
typedef ::cxx14::bitset<16> bitset16;
typedef ::cxx14::bitset<64> bitset64;
typedef ::cxx14::bitset<65> bitset65;
typedef ::cxx14::bitset<100> bitset100;

constexpr ::std::size_t kBitsPerWord = sizeof(unsigned long) * 8u;

// GCC 6.4 `_GLIBCXX_BITSET_WORDS(Nb)` 口径：`(Nb + bits_per_word - 1) / bits_per_word`。
constexpr ::std::size_t bitset_words(::std::size_t n) {
  return (n + kBitsPerWord - 1u) / kBitsPerWord;
}

// ---------------------------------------------------------------------------
// B1：GCC 6.4 布局/ABI 基线（静态断言；不经宿主 std 推导）
// ---------------------------------------------------------------------------

// N=0：`_Base_bitset<0>` 无数据成员 + bitset 无数据成员 → 空类。
static_assert(alignof(::cxx14::bitset<0>) == 1,
              "bitset<0> 空类对齐 1（GCC 6.4 _Base_bitset<0> 无成员）");
static_assert(sizeof(::cxx14::bitset<0>) == 1,
              "bitset<0> 空类大小 1（GCC 6.4 _Base_bitset<0> 无成员）");

// N≥1：自然对齐 == 存储字 unsigned long 对齐（GCC 6.4 _Base_bitset<_Nw>::_M_w）。
static_assert(alignof(::cxx14::bitset<1>) == alignof(unsigned long),
              "bitset<1> 对齐 == unsigned long 对齐");
static_assert(alignof(::cxx14::bitset<33>) == alignof(unsigned long),
              "bitset<33> 对齐 == unsigned long 对齐");
static_assert(alignof(bitset64) == alignof(unsigned long),
              "bitset<64> 对齐 == unsigned long 对齐");
static_assert(alignof(bitset65) == alignof(unsigned long),
              "bitset<65> 对齐 == unsigned long 对齐");
static_assert(alignof(bitset100) == alignof(unsigned long),
              "bitset<100> 对齐 == unsigned long 对齐");
static_assert(alignof(::cxx14::bitset<128>) == alignof(unsigned long),
              "bitset<128> 对齐 == unsigned long 对齐");

// 大小 = 字数 * 存储字大小（高位字不足一字的位在字内；不额外补齐字）。
static_assert(sizeof(::cxx14::bitset<1>) ==
                  bitset_words(1) * sizeof(unsigned long),
              "bitset<1> 大小 == 1 字");
static_assert(sizeof(::cxx14::bitset<32>) ==
                  bitset_words(32) * sizeof(unsigned long),
              "bitset<32> 大小 == 1 字（32 位字宽时恰满字）");
static_assert(sizeof(::cxx14::bitset<33>) ==
                  bitset_words(33) * sizeof(unsigned long),
              "bitset<33> 大小 == ceil(33/字宽) 字（LP64 1 字 / ILP32 2 字）");
static_assert(sizeof(bitset64) ==
                  bitset_words(64) * sizeof(unsigned long),
              "bitset<64> 大小 == ceil(64/字宽) 字");
static_assert(sizeof(bitset65) ==
                  bitset_words(65) * sizeof(unsigned long),
              "bitset<65> 大小 == ceil(65/字宽) 字");
static_assert(sizeof(bitset100) ==
                  bitset_words(100) * sizeof(unsigned long),
              "bitset<100> 大小 == ceil(100/字宽) 字");
static_assert(sizeof(::cxx14::bitset<128>) ==
                  bitset_words(128) * sizeof(unsigned long),
              "bitset<128> 大小 == ceil(128/字宽) 字");

// cv 限定与数组不改变对齐；alignment_of 与 alignof 标准拼写一致。
static_assert(alignof(const bitset64) == alignof(bitset64),
              "const 不改变对齐");
static_assert(alignof(volatile ::cxx14::bitset<33>) ==
                  alignof(::cxx14::bitset<33>),
              "volatile 不改变对齐");
static_assert(alignof(bitset64[4]) == alignof(bitset64),
              "数组对齐 == 元素对齐");
static_assert(::std::alignment_of<bitset64>::value == alignof(bitset64),
              "std::alignment_of 与 alignof 一致");

// 非 over-aligned：自然对齐不超过 max_align_t（普通 operator new 即保证）。
static_assert(alignof(bitset64) <= alignof(::std::max_align_t),
              "bitset<64> 非 over-aligned（<= max_align_t）");
static_assert(alignof(bitset65) <= alignof(::std::max_align_t),
              "bitset<65> 非 over-aligned（<= max_align_t）");

// 标准布局（GCC 6.4 同构：单继承 + 无额外成员；不用于 offsetof 内部成员的断言）。
static_assert(::std::is_standard_layout<::cxx14::bitset<0> >::value,
              "bitset<0> 标准布局");
static_assert(::std::is_standard_layout<bitset64>::value,
              "bitset<64> 标准布局");
static_assert(::std::is_standard_layout<bitset65>::value,
              "bitset<65> 标准布局");

// reference：`_WordT* _M_wp; size_t _M_bpos;`（GCC 6.4 :802-803）。
static_assert(alignof(::cxx14::bitset<64>::reference) ==
                  alignof(unsigned long *),
              "reference 对齐 == 指针对齐");
static_assert(sizeof(::cxx14::bitset<64>::reference) ==
                  sizeof(unsigned long *) + sizeof(::std::size_t),
              "reference 大小 == 指针 + size_t（GCC 6.4 成员布局）");
static_assert(alignof(::cxx14::bitset<0>::reference) ==
                  alignof(unsigned long *),
              "bitset<0>::reference 对齐 == 指针对齐");
static_assert(sizeof(::cxx14::bitset<0>::reference) ==
                  sizeof(unsigned long *) + sizeof(::std::size_t),
              "bitset<0>::reference 大小 == 指针 + size_t");
static_assert(alignof(bitset65::reference) == alignof(unsigned long *),
              "bitset<65>::reference 对齐 == 指针对齐");

// hash：空继承 `__hash_base`（只含 typedef），无数据成员 → 空类 1/1。
static_assert(alignof(::cxx14::hash<bitset64>) == 1,
              "hash<bitset<64>> 空类对齐 1");
static_assert(sizeof(::cxx14::hash<bitset64>) == 1,
              "hash<bitset<64>> 空类大小 1");
static_assert(alignof(::cxx14::hash<::cxx14::bitset<0> >) == 1,
              "hash<bitset<0>> 空类对齐 1");
static_assert(sizeof(::cxx14::hash<::cxx14::bitset<0> >) == 1,
              "hash<bitset<0>> 空类大小 1");

// 对齐容器：alignas 与 bitset 组合（用户侧标准拼写）。
struct alignas(32) aligned_holder32 {
  bitset64 value;
  char pad;
};

struct alignas(64) aligned_holder64 {
  bitset65 value[3];
};

static_assert(alignof(aligned_holder32) == 32, "alignas(32) 容器对齐 32");
static_assert(alignof(aligned_holder64) == 64, "alignas(64) 容器对齐 64");
static_assert(sizeof(aligned_holder64) >= 3 * sizeof(bitset65),
              "alignas(64) 容器容纳 3 个 bitset<65>");
static_assert(sizeof(aligned_holder64) % 64 == 0,
              "alignas(64) 容器大小按 64 对齐补齐");
static_assert(alignof(::std::aligned_storage<sizeof(bitset64),
                                             alignof(bitset64)>::type) >=
                  alignof(bitset64),
              "aligned_storage<sizeof,alignof> 至少与 bitset 同对齐");
static_assert(alignof(::std::aligned_storage<sizeof(bitset64), 64>::type) >= 64,
              "aligned_storage<sizeof,64> 对齐至少 64");

// 文件作用域静态存储的 alignas(64) 容器（运行时校验地址）。
alignas(64) bitset65 g_aligned_static_bitset;
alignas(32) aligned_holder32 g_aligned_static_holder;

// 用户侧标准属性解析（include bitset 之后；证明头内无关键字宏窗口）。
[[noreturn]] inline void user_noreturn_thrower() {
  throw ::std::runtime_error("bitset attribute sentinel");
}

} // namespace

// 仅声明不调用（外部链接，避免匿名命名空间下的未使用函数告警）：验证
// [[deprecated]] 属性位置与拼写仍被编译器正常接受，且不会因 bitset 头引入
// 的宏而失效；调用公开面时若有 API 被标 [[deprecated]]，-Werror 下的默认
// 告警会让本 TU 编译失败（B2 哨兵）。该声明本身不产生任何告警。
[[deprecated("user-side attribute must remain usable after bitset include")]]
int user_deprecated_declaration();

namespace {

// 每线程独立 TLS 载体（用户侧自建；库不提供 TLS 公开 API，B3）。
inline bitset65 &thread_local_bitset() {
  thread_local bitset65 value;
  return value;
}

// 带初值构造：每线程首次调用时按实参初始化一次，之后同线程调用保留首次值。
inline bitset8 &thread_local_initialized_bitset(unsigned value) {
  thread_local bitset8 instance(value);
  return instance;
}

inline int &thread_local_counter() {
  thread_local int value = 0;
  return value;
}

inline bool is_aligned_to(const void *pointer, ::std::size_t alignment) {
  return reinterpret_cast<::std::uintptr_t>(pointer) % alignment == 0;
}

} // namespace

// B1：布局/对齐矩阵 —— 锁定 GCC 6.4 源布局；宿主 std 仅作本机 ABI 旁证
// （标准不规定 bitset 布局，权威基准是 GCC 6.4 源，宿主 std 不构成基准）。
TEST(BitsetCxx14AlignAttrTls, LayoutAndAlignmentMatchGcc64Baseline) {
  // GCC 6.4 基线（静态断言已锁定；此处显式复核关键档位）。
  EXPECT_EQ(alignof(unsigned long), alignof(bitset64));
  EXPECT_EQ(alignof(unsigned long), alignof(bitset65));
  EXPECT_EQ(alignof(unsigned long), alignof(bitset100));
  EXPECT_EQ(std::size_t(1), alignof(::cxx14::bitset<0>));
  EXPECT_EQ(std::size_t(1), sizeof(::cxx14::bitset<0>));
  EXPECT_EQ(sizeof(unsigned long), sizeof(::cxx14::bitset<1>));
  EXPECT_EQ(bitset_words(33) * sizeof(unsigned long), sizeof(::cxx14::bitset<33>));
  EXPECT_EQ(bitset_words(64) * sizeof(unsigned long), sizeof(bitset64));
  EXPECT_EQ(bitset_words(65) * sizeof(unsigned long), sizeof(bitset65));
  EXPECT_EQ(bitset_words(100) * sizeof(unsigned long), sizeof(bitset100));
  EXPECT_EQ(bitset_words(128) * sizeof(unsigned long), sizeof(::cxx14::bitset<128>));

  // 本机 ABI 旁证：同一 ABI 下宿主 std::bitset 布局与 cxx14 一致（N≥1；
  // bitset<0> 的宿主布局不属标准强制语义，不做对拍）。
  EXPECT_EQ(alignof(::std::bitset<1>), alignof(::cxx14::bitset<1>));
  EXPECT_EQ(alignof(::std::bitset<33>), alignof(::cxx14::bitset<33>));
  EXPECT_EQ(alignof(::std::bitset<64>), alignof(bitset64));
  EXPECT_EQ(alignof(::std::bitset<65>), alignof(bitset65));
  EXPECT_EQ(alignof(::std::bitset<100>), alignof(bitset100));
  EXPECT_EQ(sizeof(::std::bitset<1>), sizeof(::cxx14::bitset<1>));
  EXPECT_EQ(sizeof(::std::bitset<33>), sizeof(::cxx14::bitset<33>));
  EXPECT_EQ(sizeof(::std::bitset<64>), sizeof(bitset64));
  EXPECT_EQ(sizeof(::std::bitset<65>), sizeof(bitset65));
  EXPECT_EQ(sizeof(::std::bitset<100>), sizeof(bitset100));

  // 非 over-aligned：自然对齐不超过 max_align_t，位语义不受对齐布局影响。
  EXPECT_LE(alignof(bitset64), alignof(::std::max_align_t));
  bitset65 value(0x0123456789ABCDEFULL);
  value.set(64);
  EXPECT_TRUE(value.test(0));
  EXPECT_TRUE(value.test(64));
  EXPECT_EQ(std::size_t(65), value.size());
}

// B1：reference 与 hash 的布局/空类特征（GCC 6.4 成员布局）。
TEST(BitsetCxx14AlignAttrTls, ReferenceAndHashLayoutFollowGcc64Baseline) {
  EXPECT_EQ(alignof(unsigned long *), alignof(bitset64::reference));
  EXPECT_EQ(sizeof(unsigned long *) + sizeof(::std::size_t),
            sizeof(bitset64::reference));
  EXPECT_EQ(alignof(unsigned long *), alignof(bitset65::reference));
  EXPECT_EQ(alignof(unsigned long *), alignof(::cxx14::bitset<0>::reference));

  EXPECT_EQ(std::size_t(1), alignof(::cxx14::hash<bitset64>));
  EXPECT_EQ(std::size_t(1), sizeof(::cxx14::hash<bitset64>));
  EXPECT_EQ(std::size_t(1), alignof(::cxx14::hash<::cxx14::bitset<0> >));
  EXPECT_EQ(std::size_t(1), sizeof(::cxx14::hash<::cxx14::bitset<0> >));

  // hash 无状态：同值对象同哈希，bitset<0> 恒 0；不比较具体数值（A #52 口径）。
  ::cxx14::hash<bitset8> hasher;
  bitset8 a(0x5Au);
  bitset8 b(0x5Au);
  EXPECT_EQ(hasher(a), hasher(b));
  EXPECT_EQ(hasher(bitset8(0x5Au)), hasher(a));
  ::cxx14::hash<::cxx14::bitset<0> > empty_hasher;
  EXPECT_EQ(std::size_t(0), empty_hasher(::cxx14::bitset<0>()));
}

// B1：alignas / aligned_storage / 普通 operator new 与 over-aligned 容器。
TEST(BitsetCxx14AlignAttrTls, AlignasAlignedStorageAndOperatorNewKeepAlignment) {
  // 栈上 alignas(32/64) 容器：编译器保证对齐。
  alignas(32) bitset64 stack_bitset32;
  alignas(64) bitset65 stack_bitset64;
  stack_bitset32.set(7);
  stack_bitset64.set(64);
  EXPECT_TRUE(is_aligned_to(&stack_bitset32, 32));
  EXPECT_TRUE(is_aligned_to(&stack_bitset64, 64));
  EXPECT_EQ(std::size_t(1), stack_bitset32.count());
  EXPECT_EQ(std::size_t(1), stack_bitset64.count());

  // 文件作用域静态存储 alignas 容器。
  g_aligned_static_bitset.set(1);
  g_aligned_static_holder.value.set(2);
  EXPECT_TRUE(is_aligned_to(&g_aligned_static_bitset, 64));
  EXPECT_TRUE(is_aligned_to(&g_aligned_static_holder, 32));
  EXPECT_EQ(std::size_t(1), g_aligned_static_bitset.count());
  EXPECT_EQ(std::size_t(1), g_aligned_static_holder.value.count());

  // 含 bitset 成员的 alignas 结构体与数组元素自然对齐。
  aligned_holder64 holder;
  holder.value[1].set(64);
  EXPECT_TRUE(is_aligned_to(&holder, 64));
  EXPECT_TRUE(is_aligned_to(&holder.value[0], alignof(bitset65)));
  EXPECT_TRUE(is_aligned_to(&holder.value[1], alignof(bitset65)));
  EXPECT_TRUE(is_aligned_to(&holder.value[2], alignof(bitset65)));
  EXPECT_EQ(std::size_t(1), holder.value[1].count());

  // aligned_storage：自然对齐与 64 对齐两档，放置 new 后位语义正常。
  ::std::aligned_storage<sizeof(bitset64), alignof(bitset64)>::type natural_storage;
  EXPECT_TRUE(is_aligned_to(&natural_storage, alignof(bitset64)));
  bitset64 *placed =
      new (&natural_storage) bitset64(0xF0F0F0F0F0F0F0F0ULL);
  EXPECT_EQ(std::size_t(32), placed->count());
  EXPECT_TRUE(placed->test(63));
  EXPECT_TRUE(placed->test(4));
  EXPECT_FALSE(placed->test(0));
  placed->~bitset64();

  ::std::aligned_storage<sizeof(bitset64), 64>::type over_aligned_storage;
  EXPECT_TRUE(is_aligned_to(&over_aligned_storage, 64));
  bitset64 *placed64 = new (&over_aligned_storage) bitset64(0x00000000000000FFULL);
  EXPECT_EQ(std::size_t(8), placed64->count());
  EXPECT_TRUE(placed64->test(7));
  EXPECT_FALSE(placed64->test(8));
  placed64->~bitset64();

  // 自然对齐 ≤ max_align_t → 普通 operator new / new 表达式满足对齐保证。
  void *raw = ::operator new(sizeof(bitset64));
  EXPECT_TRUE(is_aligned_to(raw, alignof(bitset64)));
  ::operator delete(raw);

  bitset64 *heap = new bitset64(0x123456789ABCDEF0ULL);
  EXPECT_TRUE(is_aligned_to(heap, alignof(bitset64)));
  EXPECT_EQ(std::size_t(32), heap->count());
  delete heap;

  bitset65 *heap65 = new bitset65(0xFFFFFFFFFFFFFFFFULL);
  EXPECT_TRUE(is_aligned_to(heap65, alignof(bitset65)));
  EXPECT_EQ(std::size_t(64), heap65->count());
  delete heap65;
}

// B2：标准属性零消费点哨兵 —— -Werror 下完整调用公开面；用户侧标准属性仍可用。
TEST(BitsetCxx14AlignAttrTls,
     PublicSurfaceIsFullyUsableWithoutStandardAttributeConsumption) {
  // 用户侧 [[noreturn]] 在 include bitset 后仍生效并遵循不返回语义。
  EXPECT_THROW(user_noreturn_thrower(), ::std::runtime_error);

  // 默认构造 / 值构造 / 字符串构造 / char* 构造（含 N=0 与多字边界）。
  bitset8 zero;
  EXPECT_TRUE(zero.none());
  EXPECT_EQ(std::size_t(8), zero.size());
  EXPECT_EQ(std::size_t(0), zero.count());
  bitset8 v(0xABu);
  EXPECT_EQ(std::string("10101011"), v.to_string());
  EXPECT_EQ(std::string("#_#_#_##"), v.to_string('_', '#'));
  bitset8 from_string(std::string("10101011"));
  EXPECT_EQ(v, from_string);
  bitset8 from_cstr("10101011");
  EXPECT_EQ(v, from_cstr);
  bitset65 wide(0x0123456789ABCDEFULL);
  wide.set(64);
  EXPECT_EQ(std::size_t(65), wide.size());

  // 位操作与代理。
  bitset16 r;
  r[0] = true;
  r[3] = 1;
  r.set(15);
  EXPECT_TRUE(r.test(0));
  EXPECT_TRUE(static_cast<bool>(r[3]));
  EXPECT_FALSE(static_cast<bool>(r[1]));
  r.flip(3);
  EXPECT_FALSE(r.test(3));
  r.set();
  EXPECT_TRUE(r.all());
  EXPECT_TRUE(r.any());
  EXPECT_FALSE(r.none());
  r.flip();
  EXPECT_TRUE(r.none());
  r.set();
  EXPECT_EQ(std::size_t(16), r.count());
  const bitset16 &cr = r;
  EXPECT_TRUE(static_cast<bool>(cr[0]));
  EXPECT_EQ(std::size_t(16), cr.count());

  // 运算符族与复合赋值。
  bitset8 x(0xF0u);
  bitset8 y(0x3Cu);
  EXPECT_EQ(bitset8(0x30u), x & y);
  EXPECT_EQ(bitset8(0xFCu), x | y);
  EXPECT_EQ(bitset8(0xCCu), x ^ y);
  EXPECT_EQ(bitset8(0x0Fu), ~x);
  EXPECT_EQ(bitset8(0xE0u), x << 1);
  EXPECT_EQ(bitset8(0x78u), x >> 1);
  EXPECT_TRUE(x != y);
  EXPECT_FALSE(x == y);
  bitset8 compound(0xF0u);
  compound &= y;
  EXPECT_EQ(bitset8(0x30u), compound);
  compound |= x;
  EXPECT_EQ(bitset8(0xF0u), compound);
  compound ^= y;
  EXPECT_EQ(bitset8(0xCCu), compound);
  compound = x;
  compound <<= 1;
  EXPECT_EQ(bitset8(0xE0u), compound);
  compound >>= 2;
  EXPECT_EQ(bitset8(0x38u), compound);

  // 转换、SGI 扩展、流 I/O 与 hash。
  bitset64 small(0x12345678ULL);
  EXPECT_EQ(0x12345678UL, small.to_ulong());
  bitset64 big(0x0123456789ABCDEFULL);
  EXPECT_EQ(0x0123456789ABCDEFULL, big.to_ullong());
  bitset65 full;
  full.set();
  EXPECT_THROW(full.to_ulong(), ::std::overflow_error);
  EXPECT_THROW(full.to_ullong(), ::std::overflow_error);

  bitset65 finder;
  finder.set(3);
  finder.set(64);
  EXPECT_EQ(std::size_t(3), finder._Find_first());
  EXPECT_EQ(std::size_t(64), finder._Find_next(3));
  EXPECT_EQ(std::size_t(65), finder._Find_next(64));

  ::std::ostringstream out;
  out << v;
  EXPECT_EQ(std::string("10101011"), out.str());
  ::std::istringstream in("10101011");
  bitset8 parsed;
  in >> parsed;
  EXPECT_EQ(v, parsed);

  ::cxx14::hash<bitset8> hasher;
  EXPECT_EQ(hasher(v), hasher(from_string));

  // 异常路径（越界/非法字符串/空指针）；异常类型与 GCC 6.4 一致。
  EXPECT_THROW(v.test(8), ::std::out_of_range);
  EXPECT_THROW(v.set(8), ::std::out_of_range);
  EXPECT_THROW(v.reset(8), ::std::out_of_range);
  EXPECT_THROW(v.flip(8), ::std::out_of_range);
  EXPECT_THROW(bitset8(std::string("102")), ::std::invalid_argument);
  EXPECT_THROW(bitset8(static_cast<const char *>(0)), ::std::logic_error);

  // N=0 全公开观察面（all 为 vacuous true；to_string 空串；_Find_first 0）。
  ::cxx14::bitset<0> empty;
  EXPECT_EQ(std::size_t(0), empty.size());
  EXPECT_EQ(std::size_t(0), empty.count());
  EXPECT_TRUE(empty.none());
  EXPECT_TRUE(empty.all());
  EXPECT_FALSE(empty.any());
  EXPECT_EQ(std::string(), empty.to_string());
  EXPECT_EQ(std::size_t(0), empty._Find_first());
  EXPECT_THROW(empty.test(0), ::std::out_of_range);

  // 用户侧 [[deprecated]] 声明本身在 -Werror 下不触发任何告警（仅解析验证；
  // 不使用该符号，取址/调用会按标准触发 deprecated 告警）。
}

// B3：thread_local 用户侧载体 —— 每线程独立、默认零初始化、带初值构造一次、
// 线程间互不串扰；主线程状态在子线程退出后保持不变。
TEST(BitsetCxx14AlignAttrTls, ThreadLocalBitsetInstancesArePerThreadAndIsolated) {
  bitset65 &main_tls = thread_local_bitset();
  EXPECT_TRUE(main_tls.none());
  main_tls.set(5);

  bitset8 &main_init = thread_local_initialized_bitset(0xABu);
  EXPECT_EQ(std::size_t(5), main_init.count());
  EXPECT_TRUE(main_init.test(0));
  EXPECT_TRUE(main_init.test(1));
  EXPECT_FALSE(main_init.test(2));
  EXPECT_TRUE(main_init.test(7));
  // 同线程再次调用不重新初始化（保留首次实参 0xAB）。
  bitset8 &main_init_again = thread_local_initialized_bitset(0x00u);
  EXPECT_EQ(std::size_t(5), main_init_again.count());
  EXPECT_TRUE(main_init_again.test(7));

  thread_local_counter() = 7;

  bool worker_a_ok = false;
  bool worker_b_ok = false;
  std::uintptr_t worker_a_addr = 0;
  std::uintptr_t worker_b_addr = 0;

  ::std::thread worker_a([&]() {
    bitset65 &tls = thread_local_bitset();
    worker_a_addr = reinterpret_cast<::std::uintptr_t>(&tls);
    bool saw_zero = tls.none();
    int counter_before = thread_local_counter();
    bitset8 &init = thread_local_initialized_bitset(0x0Fu);
    bool init_ok = (init.count() == 4) && init.test(0) && init.test(1) &&
                   init.test(2) && init.test(3) && !init.test(4);
    // 同线程第二次调用保留首次初值 0x0F（不因实参不同而重建）。
    bitset8 &init_again = thread_local_initialized_bitset(0xABu);
    init_ok = init_ok && (init_again.count() == 4) && !init_again.test(7);
    tls.set(1);
    thread_local_counter() = 11;
    // 线程内观察到默认零初始化 + 计数器 0 + 本线程自己的初值。
    worker_a_ok = saw_zero && (counter_before == 0) && init_ok &&
                  is_aligned_to(&tls, alignof(bitset65));
  });
  ::std::thread worker_b([&]() {
    bitset65 &tls = thread_local_bitset();
    worker_b_addr = reinterpret_cast<::std::uintptr_t>(&tls);
    bool saw_zero = tls.none();
    int counter_before = thread_local_counter();
    bitset8 &init = thread_local_initialized_bitset(0xABu);
    bool init_ok = (init.count() == 5) && init.test(0) && init.test(7);
    tls.set(2);
    thread_local_counter() = 22;
    worker_b_ok = saw_zero && (counter_before == 0) && init_ok &&
                  is_aligned_to(&tls, alignof(bitset65));
  });
  worker_a.join();
  worker_b.join();

  EXPECT_TRUE(worker_a_ok);
  EXPECT_TRUE(worker_b_ok);
  EXPECT_NE(reinterpret_cast<::std::uintptr_t>(&main_tls), worker_a_addr);
  EXPECT_NE(reinterpret_cast<::std::uintptr_t>(&main_tls), worker_b_addr);
  EXPECT_NE(worker_a_addr, worker_b_addr);

  // 主线程状态未被任何子线程改写。
  EXPECT_TRUE(main_tls.test(5));
  EXPECT_FALSE(main_tls.test(1));
  EXPECT_FALSE(main_tls.test(2));
  EXPECT_EQ(std::size_t(1), main_tls.count());
  EXPECT_EQ(7, thread_local_counter());
  EXPECT_EQ(std::size_t(5), thread_local_initialized_bitset(0x00u).count());
  EXPECT_TRUE(thread_local_initialized_bitset(0x00u).test(7));
}
