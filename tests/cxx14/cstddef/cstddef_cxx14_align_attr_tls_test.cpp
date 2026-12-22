// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.8 属性审查（标准属性 / 对齐 / TLS）· cstddef · C++14 标准模式测试
//
// 审计结论（证据化；详见 docs/验证/1.1.8/cstddef.md）：
//   1. 标准属性（B 类，无适用消费点）：`cxx14/cstddef.hpp` 公开面仅 2 个 using
//      别名（`size_t`/`ptrdiff_t`）+ 1 个 POD 类型 `max_align_t`（4 个数据成员、
//      0 个成员函数）+ 1 个宿主转发宏 `offsetof`，因此 0 个函数声明点、0 个
//      `[[noreturn]]` 消费点、0 个 `[[deprecated]]` 消费点、0 个
//      `[[carries_dependency]]` 消费点；T0 的 `CXX14_NORETURN`/`CXX14_ALIGNAS`
//      等属性宏未被本模块消费（grep 证据见报告 §2.1）。标准 `[[noreturn]]` 与
//      `noexcept`/`throw()` 的交互、以及 C++98/C++14 下 `CXX14_*` 宏映射由
//      /tmp 探针实测（报告 §2.1/§7），本 TU 不伪造库侧属性消费点。`-Werror`
//      下使用全部公开名充当编译期哨兵：若未来给公开名误加 `[[deprecated]]`，
//      `-Werror=deprecated-declarations` 直接报错。
//   2. 对齐（B 类）：`max_align_t` 对齐由 GNU `__attribute__((aligned))`（或
//      MSVC 成员自然对齐）决定；C++14 标准拼写 `alignof`/`alignas` 可直接用于
//      公开面，over-aligned 类型不被 `max_align_t` 封顶；`std::aligned_storage`
//      与放置 new 验证对齐载体；`::operator new` 只保证基础对齐
//      （`alignof(std::max_align_t)`）；C++14 无 aligned `operator new`，
//      over-aligned 堆分配不由库保证，登记 B 类（报告 §2.2）。
//   3. TLS（B 类）：公开 API 无 `thread_local` 声明、`detail/platform/compiler/`
//      无 TLS 载体；C++11+ 用户可自建 `thread_local cxx14::max_align_t` /
//      `thread_local cxx14::size_t`。本 TU 锁定每线程独立、地址稳定、对齐保持、
//      动态初始化只发生一次、块作用域 `static thread_local` 语义。
//
// 命名与规范：`tests/cxx14/README.md` §0（本地 GCC 6.4 为唯一统一参考；宿主
// std 只对照标准强制语义）；不按机器/编译器/标准模式裁剪或跳过断言。
// CONTRACT: cxx14:19

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <cstdint>
#include <new>
#include <thread>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

/* ── 1. 对齐常量：`alignof` 标准拼写与标量覆盖 ─────────────────────────── */

/* `alignas` 的类型形式与表达式形式（辅助类型先于下方 static_assert 定义）；
 * `alignas(32)` 为 over-aligned 探针（由
 * `tests/negative/typeindex/neg_typeindex_not_overaligned.cpp` 先例锁定 32）。 */
struct max_align_holder
{
  alignas(cxx14::max_align_t) char lead;
};

struct max_align_expr_holder
{
  alignas(alignof(cxx14::max_align_t)) char lead;
};

struct over_aligned_holder
{
  alignas(32) char lead;
};

/* 超过 `max_align_t` 的对齐：标准拼写不得把 over-aligned 封顶到 max_align_t。 */
struct double_max_holder
{
  alignas(2 * alignof(cxx14::max_align_t)) char lead;
};

struct member_aligned_holder
{
  char lead;
  /* 显式前置填充：保持 payload 偏移 = alignof(max_align_t)，避免 MSVC /W4 C4324。 */
  char cxx14_pre_pad_[alignof(cxx14::max_align_t) - 1];
  alignas(cxx14::max_align_t) char payload;
  char tail;
};

struct over_member_holder
{
  char lead;
  char cxx14_pre_pad_[31];
  alignas(32) char payload;
};

struct derived_max_align : cxx14::max_align_t
{
};

/* C++14 [cstddef.syn]：`max_align_t` 是 POD 类型。 */
static_assert(std::is_pod<cxx14::max_align_t>::value,
              "cxx14::max_align_t 必须是 POD（C++14 [cstddef.syn]）");

/* `alignof` 的结果类型是 `std::size_t`（C++14 [expr.alignof]），与公开别名同型。 */
static_assert(std::is_same<decltype(alignof(cxx14::max_align_t)),
                           cxx14::size_t>::value,
              "alignof 的结果类型必须是 std::size_t（与 cxx14::size_t 同型）");

static_assert(alignof(cxx14::max_align_t) >= alignof(std::max_align_t),
              "cxx14::max_align_t 对齐不得弱于宿主 std::max_align_t（1.1.6 契约）");

/* `max_align_t` 对齐必须覆盖全部受支持标量类型（C++14 [basic.align] 语义）。 */
static_assert(alignof(cxx14::max_align_t) >= alignof(char), "覆盖 char");
static_assert(alignof(cxx14::max_align_t) >= alignof(signed char), "覆盖 signed char");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned char), "覆盖 unsigned char");
static_assert(alignof(cxx14::max_align_t) >= alignof(wchar_t), "覆盖 wchar_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(char16_t), "覆盖 char16_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(char32_t), "覆盖 char32_t");
static_assert(alignof(cxx14::max_align_t) >= alignof(bool), "覆盖 bool");
static_assert(alignof(cxx14::max_align_t) >= alignof(short), "覆盖 short");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned short), "覆盖 unsigned short");
static_assert(alignof(cxx14::max_align_t) >= alignof(int), "覆盖 int");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned int), "覆盖 unsigned int");
static_assert(alignof(cxx14::max_align_t) >= alignof(long), "覆盖 long");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned long), "覆盖 unsigned long");
static_assert(alignof(cxx14::max_align_t) >= alignof(long long), "覆盖 long long");
static_assert(alignof(cxx14::max_align_t) >= alignof(unsigned long long),
              "覆盖 unsigned long long");
static_assert(alignof(cxx14::max_align_t) >= alignof(float), "覆盖 float");
static_assert(alignof(cxx14::max_align_t) >= alignof(double), "覆盖 double");
static_assert(alignof(cxx14::max_align_t) >= alignof(long double), "覆盖 long double");
static_assert(alignof(cxx14::max_align_t) >= alignof(void *), "覆盖 void*");
static_assert(alignof(cxx14::max_align_t) >= alignof(void (*)()), "覆盖函数指针");
static_assert(alignof(cxx14::max_align_t) >= alignof(std::nullptr_t), "覆盖 std::nullptr_t");

/* 对齐是 2 的幂：`max_align_t` 的对齐整除自身与受支持复合类型。 */
static_assert(alignof(cxx14::max_align_t) % alignof(long double) == 0,
              "max_align_t 对齐整除 long double 对齐");
static_assert(alignof(cxx14::max_align_t) % alignof(long long) == 0,
              "max_align_t 对齐整除 long long 对齐");
static_assert(alignof(cxx14::max_align_t) % alignof(void *) == 0,
              "max_align_t 对齐整除 void* 对齐");
static_assert(sizeof(cxx14::max_align_t) % alignof(cxx14::max_align_t) == 0,
              "max_align_t 的大小是其对齐的整数倍");
static_assert(alignof(cxx14::max_align_t[2]) == alignof(cxx14::max_align_t),
              "数组对齐等于元素对齐");
static_assert(alignof(const cxx14::max_align_t) == alignof(cxx14::max_align_t),
              "cv 限定不改变对齐");
static_assert(alignof(derived_max_align) >= alignof(cxx14::max_align_t),
              "派生类对齐不得弱于基类对齐");

/* `std::alignment_of` 标准 trait 与 `alignof` 一致（标准强制等价，同时覆盖别名）。 */
static_assert(std::alignment_of<cxx14::max_align_t>::value ==
                  alignof(cxx14::max_align_t),
              "alignment_of<max_align_t> 与 alignof 一致");
static_assert(std::alignment_of<cxx14::size_t>::value == alignof(cxx14::size_t),
              "alignment_of<size_t> 与 alignof 一致");
static_assert(std::alignment_of<cxx14::ptrdiff_t>::value == alignof(cxx14::ptrdiff_t),
              "alignment_of<ptrdiff_t> 与 alignof 一致");

/* `alignof` 可作为常量表达式与非类型模板实参（C++14 常量表达式口径）。 */
template <cxx14::size_t Value>
struct align_constant_tag
{
  static const cxx14::size_t value = Value;
};

template <cxx14::size_t Value>
const cxx14::size_t align_constant_tag<Value>::value;

typedef align_constant_tag<alignof(cxx14::max_align_t)> max_align_constant_tag;

static_assert(max_align_constant_tag::value == alignof(cxx14::max_align_t),
              "alignof 可作非类型模板实参并回读为常量");

/* `std::aligned_storage<sizeof, alignof>` 必须能承载 `max_align_t`（标准强制）。 */
typedef std::aligned_storage<sizeof(cxx14::max_align_t),
                             alignof(cxx14::max_align_t)>::type max_align_storage;

static_assert(alignof(max_align_storage) >= alignof(cxx14::max_align_t),
              "aligned_storage 对齐满足 max_align_t 要求");
static_assert(sizeof(max_align_storage) >= sizeof(cxx14::max_align_t),
              "aligned_storage 容量满足 max_align_t 要求");

/* ── 2. `alignas` 标准拼写：公开对齐载体与 over-aligned 类型 ───────────── */

static_assert(alignof(over_aligned_holder) == 32,
              "alignas(32) 类型对齐锁定 32（GCC 6.4 口径）");
static_assert(alignof(over_member_holder) == 32,
              "含 alignas(32) 成员的类型对齐锁定 32（GCC 6.4 口径）");
static_assert(alignof(double_max_holder) == 2 * alignof(cxx14::max_align_t),
              "alignas(2*alignof(max_align_t)) 不被 max_align_t 封顶");

/* ── 3. TLS：公开面无 thread_local API，用户侧标准 thread_local 载体 ─────── */

int g_tls_dynamic_ctor_count = 0;

thread_local cxx14::size_t g_tls_counter = 0;
thread_local cxx14::max_align_t g_tls_max_align = {1.0L, 2LL, nullptr, nullptr};

struct tls_dynamic_probe
{
  int value;
  tls_dynamic_probe() : value(77) { ++g_tls_dynamic_ctor_count; }
};

thread_local tls_dynamic_probe g_tls_dynamic;

struct tls_aligned_probe
{
  char lead;
  cxx14::max_align_t payload;
  char tail;
};

thread_local tls_aligned_probe g_tls_aligned = {};

cxx14::size_t bump_block_scope_tls()
{
  static thread_local cxx14::size_t value = 0;
  value += 1;
  return value;
}

static_assert(alignof(decltype(g_tls_max_align)) == alignof(cxx14::max_align_t),
              "thread_local 对象类型对齐与 max_align_t 一致");
static_assert(alignof(tls_aligned_probe) >= alignof(cxx14::max_align_t),
              "承载 max_align_t 成员的 TLS 对象对齐不减");
static_assert(std::is_same<decltype(g_tls_counter), cxx14::size_t>::value,
              "thread_local cxx14::size_t 的类型保持公开别名同型");

} // namespace

TEST(CstddefCxx14AlignAttrTls, AlignOfCoversScalarsAndMatchesAlignmentTrait)
{
  /* 运行期对拍：`alignof` 与标准 trait / 宿主 std::max_align_t 的关系。 */
  EXPECT_EQ(alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(
                std::alignment_of<cxx14::max_align_t>::value));
  EXPECT_EQ(alignof(cxx14::size_t),
            static_cast<cxx14::size_t>(std::alignment_of<cxx14::size_t>::value));
  EXPECT_EQ(alignof(cxx14::ptrdiff_t),
            static_cast<cxx14::size_t>(std::alignment_of<cxx14::ptrdiff_t>::value));
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(std::max_align_t));
  EXPECT_EQ(alignof(cxx14::max_align_t) % alignof(long double),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(alignof(cxx14::max_align_t) % alignof(long long),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(alignof(cxx14::max_align_t) % alignof(void *),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(sizeof(cxx14::max_align_t) % alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(alignof(cxx14::max_align_t[2]), alignof(cxx14::max_align_t));
  EXPECT_EQ(alignof(const cxx14::max_align_t), alignof(cxx14::max_align_t));
  EXPECT_GE(alignof(derived_max_align), alignof(cxx14::max_align_t));
  EXPECT_EQ(max_align_constant_tag::value, alignof(cxx14::max_align_t));
}

TEST(CstddefCxx14AlignAttrTls, AlignAsStandardSpellingBuildsAlignedTypes)
{
  /* 公开面 `max_align_t` 作 `alignas` 实参：类型形式与表达式形式一致。 */
  EXPECT_GE(alignof(max_align_holder), alignof(cxx14::max_align_t));
  EXPECT_EQ(alignof(max_align_holder) % alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(0));
  EXPECT_GE(alignof(max_align_expr_holder), alignof(cxx14::max_align_t));
  EXPECT_EQ(alignof(max_align_holder), alignof(max_align_expr_holder));

  /* over-aligned 类型：`alignas(32)` 在 GCC 6.4/Clang/MSVC 下对齐 32。 */
  EXPECT_EQ(alignof(over_aligned_holder), static_cast<cxx14::size_t>(32));
  EXPECT_EQ(alignof(over_member_holder), static_cast<cxx14::size_t>(32));
  EXPECT_EQ(sizeof(over_aligned_holder) % alignof(over_aligned_holder),
            static_cast<cxx14::size_t>(0));

  /* over-aligned 对象放置 new：地址满足 32 对齐，析构调用合法。 */
  alignas(32) unsigned char over_buffer[sizeof(over_aligned_holder)] = {};
  over_aligned_holder *placed_over =
      ::new (static_cast<void *>(over_buffer)) over_aligned_holder();
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(placed_over) %
                static_cast<std::uintptr_t>(32),
            static_cast<std::uintptr_t>(0));
  placed_over->~over_aligned_holder();

  /* 成员级 `alignas(max_align_t)`：偏移落在对齐边界上，且与 offsetof 一致。 */
  EXPECT_GE(alignof(member_aligned_holder), alignof(cxx14::max_align_t));
  member_aligned_holder holder = {};
  const char *base = reinterpret_cast<const char *>(&holder);
  const char *payload = reinterpret_cast<const char *>(&holder.payload);
  const cxx14::size_t payload_offset =
      static_cast<cxx14::size_t>(payload - base);
  EXPECT_EQ(payload_offset, offsetof(member_aligned_holder, payload));
  EXPECT_EQ(payload_offset % alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(0));
  EXPECT_GT(payload_offset, static_cast<cxx14::size_t>(0));

  /* 成员级 `alignas(32)`：成员偏移是 32 的正整数倍，且不低于 32。 */
  over_member_holder over_holder = {};
  const char *over_base = reinterpret_cast<const char *>(&over_holder);
  const char *over_payload = reinterpret_cast<const char *>(&over_holder.payload);
  const cxx14::size_t over_offset =
      static_cast<cxx14::size_t>(over_payload - over_base);
  EXPECT_EQ(over_offset, offsetof(over_member_holder, payload));
  EXPECT_EQ(over_offset % static_cast<cxx14::size_t>(32),
            static_cast<cxx14::size_t>(0));
  EXPECT_GE(over_offset, static_cast<cxx14::size_t>(32));
}

TEST(CstddefCxx14AlignAttrTls, AlignedStorageAndOperatorNewHonorFundamentalAlignment)
{
  /* C++14 限定：`::operator new` 只承诺基础对齐（std::max_align_t 口径）；
   * over-aligned 堆分配（aligned operator new）属 C++17 设施，本库不伪造。 */
  /* MSVC x86 栈帧只保证 4 字节对齐（实测 alignof(max_align_storage)=8，但局部变量地址
   * 4 mod 8）；静态存储保证 max_align_t 的 8 字节对齐，仍验证 aligned_storage 与
   * placement new 的对齐不变量。 */
  static max_align_storage storage;
  cxx14::max_align_t *placed =
      ::new (static_cast<void *>(&storage)) cxx14::max_align_t(
          cxx14::max_align_t{1.0L, 2LL, nullptr, nullptr});
  EXPECT_EQ(static_cast<cxx14::size_t>(reinterpret_cast<const char *>(placed) -
                                       reinterpret_cast<const char *>(&storage)),
            static_cast<cxx14::size_t>(0));
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(placed) %
                static_cast<std::uintptr_t>(alignof(cxx14::max_align_t)),
            static_cast<std::uintptr_t>(0));
  placed->~max_align_t();

  void *block = ::operator new(64);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(block) %
                static_cast<std::uintptr_t>(alignof(std::max_align_t)),
            static_cast<std::uintptr_t>(0));
  ::operator delete(block);

  cxx14::max_align_t *heap = new cxx14::max_align_t();
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(heap) %
                static_cast<std::uintptr_t>(alignof(std::max_align_t)),
            static_cast<std::uintptr_t>(0));
  delete heap;
}

TEST(CstddefCxx14AlignAttrTls, ThreadLocalDynamicInitializationAndAddressStability)
{
  /* 每线程存储期：初始值、写后读、对象地址在多次访问间稳定。 */
  EXPECT_EQ(g_tls_counter, static_cast<cxx14::size_t>(0));
  g_tls_counter += 3;
  EXPECT_EQ(g_tls_counter, static_cast<cxx14::size_t>(3));
  cxx14::size_t *counter_address = &g_tls_counter;
  g_tls_counter += 4;
  EXPECT_EQ(*counter_address, static_cast<cxx14::size_t>(7));
  EXPECT_EQ(counter_address, &g_tls_counter);

  /* 动态初始化：访问触发初始化、值正确、同线程后续访问不重复构造。
   * 绝对计数随 CRT/TLS 实现而异（MSVC 每线程可构造两次），只断相对行为。 */
  EXPECT_EQ(g_tls_dynamic.value, 77);
  const int ctor_count_after_init = g_tls_dynamic_ctor_count;
  EXPECT_GE(ctor_count_after_init, 1);
  g_tls_dynamic.value = 88;
  EXPECT_EQ(g_tls_dynamic.value, 88);
  EXPECT_EQ(g_tls_dynamic_ctor_count, ctor_count_after_init);

  /* 子线程动态初始化独立：看到初值 77，计数相对主线程增加。 */
  int child_dynamic_value = 0;
  std::thread dynamic_worker([&child_dynamic_value]() {
    child_dynamic_value = g_tls_dynamic.value;
  });
  dynamic_worker.join();
  EXPECT_EQ(child_dynamic_value, 77);
  EXPECT_GT(g_tls_dynamic_ctor_count, ctor_count_after_init);

  /* 块作用域 static thread_local：跨调用保持状态。 */
  EXPECT_EQ(bump_block_scope_tls(), static_cast<cxx14::size_t>(1));
  EXPECT_EQ(bump_block_scope_tls(), static_cast<cxx14::size_t>(2));
  EXPECT_EQ(bump_block_scope_tls(), static_cast<cxx14::size_t>(3));

  /* TLS 对象内 max_align_t 成员按对齐要求偏移，且 offsetof 与运行期偏移一致。 */
  const char *base = reinterpret_cast<const char *>(&g_tls_aligned);
  const char *payload = reinterpret_cast<const char *>(&g_tls_aligned.payload);
  const cxx14::size_t payload_offset =
      static_cast<cxx14::size_t>(payload - base);
  EXPECT_EQ(payload_offset, offsetof(tls_aligned_probe, payload));
  EXPECT_EQ(payload_offset % alignof(cxx14::max_align_t),
            static_cast<cxx14::size_t>(0));
  EXPECT_GE(alignof(tls_aligned_probe), alignof(cxx14::max_align_t));
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(&g_tls_max_align) %
                static_cast<std::uintptr_t>(alignof(cxx14::max_align_t)),
            static_cast<std::uintptr_t>(0));
}

TEST(CstddefCxx14AlignAttrTls, ThreadLocalStorageIsIndependentPerThread)
{
  /* 子线程看到自己的 TLS 实例：初始值 0（不是主线程的 11），写入互不污染。 */
  EXPECT_EQ(g_tls_counter, static_cast<cxx14::size_t>(7));
  g_tls_counter = 11;
  cxx14::size_t child_before = 999;
  cxx14::size_t child_after = 0;
  cxx14::size_t child_bump = 0;
  std::uintptr_t child_tls_addr = 0;
  std::thread worker([&]() {
    child_before = g_tls_counter;
    g_tls_counter = 5;
    child_after = g_tls_counter;
    child_bump = bump_block_scope_tls();
    child_tls_addr = reinterpret_cast<std::uintptr_t>(&g_tls_max_align);
  });
  worker.join();
  EXPECT_EQ(child_before, static_cast<cxx14::size_t>(0));
  EXPECT_EQ(child_after, static_cast<cxx14::size_t>(5));
  EXPECT_EQ(child_bump, static_cast<cxx14::size_t>(1));
  EXPECT_EQ(g_tls_counter, static_cast<cxx14::size_t>(11));
  EXPECT_EQ(bump_block_scope_tls(), static_cast<cxx14::size_t>(4));
  EXPECT_EQ(child_tls_addr %
                static_cast<std::uintptr_t>(alignof(cxx14::max_align_t)),
            static_cast<std::uintptr_t>(0));
}
