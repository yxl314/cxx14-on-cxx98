// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr · 1.1.8 标准属性 / 对齐 / TLS 审查 C++14 对拍测试（task-199）。
//
// 输入只有公开聚合头 <cxx14/smart_ptr/smart_ptr.hpp> + 标准头 + gtest；不引用
// CXX14_* 宏、cxx14::detail::、平台/编译器/标准分支；不写宿主 std 实现定义
// 差异断言。每个 TEST 上方用 `// CONTRACT` 标明它锁定的契约行。
//
// 覆盖契约行：
//   U2/U3/U4/U10/U12/U18：unique_ptr 的 over-aligned 删除器就地存储、移动后
//       删除器地址仍满足 alignof(D)（含非空、空、final 删除器与 final 空删除器）；
//   S2/S3/S6/S8/S13：shared_ptr(ptr, deleter[, alloc]) 控制块中 over-aligned
//       删除器地址满足 alignof(D)（经 new_allocator over-aligned 分配分支）；
//       shared_ptr 从 unique_ptr（带 over-aligned 删除器）转移的一致路径；
//   S14/S15/S19：make_shared / allocate_shared 的 over-aligned 元素（64/128/256
//       对齐桶内）地址满足 alignof(T)；enable_shared_from_this 的 over-aligned
//       派生类经 make_shared / allocate_shared 均可用；
//   U16：make_unique 走 C++14 `::new`，不保证 over-aligned（B-1 边界，仅验值语义）；
//   S5/S16/S20 与 U2/U4/U7/U8/U16 等：`bad_weak_ptr` 的异常规范/多态性、weak_ptr
//       构造可抛、`what()`/`~bad_weak_ptr()` noexcept、`make_shared`/`make_unique`
//       /`shared_ptr(Y*)`/`reset(Y*)` 非 noexcept 的静态断言（GCC 6.4 口径）；
//   S14/S16/U1：用户侧标准 `thread_local` 承载公开 smart_ptr 对象时每线程实例
//       独立、线程退出时析构（实现无内部 TLS 载体，不伪造公开 TLS API）；
//   U*/S*/A*：`PublicSurfaceIsUsableWithoutAttributeConsumption` 在 `-Werror`
//       下完整调用公开面作为属性哨兵（公开面无 [[noreturn]]/[[deprecated]]/
//       [[carries_dependency]] 消费点 → B 类登记）。
//
// 参考：third_party/gcc-6.4/reference/bits/{unique_ptr,shared_ptr,shared_ptr_base,
// shared_ptr_atomic}.h；docs/验证/1.1.8/smart_ptr.md。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <exception>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

namespace
{

bool is_aligned(const void* p, std::size_t alignment)
{
  return reinterpret_cast<std::size_t>(p) % alignment == 0;
}

int g_deleted = 0;

// ---------------------------------------------------------------------------
// over-aligned 删除器 / 元素类型（对齐 32/64/128/256 属于 type_traits
// aligned_storage 的 1..256 桶内，C++14 严格档下均为合法 alignas 类型）。
// ---------------------------------------------------------------------------

struct Del64
{
  alignas(64) char pad[64];
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

// final 的非空 over-aligned 删除器：不可 EBO，只能就地存储。
struct Del64Final final
{
  alignas(64) char pad[64];
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

// final 的空 over-aligned 删除器：CXX14_DETAIL_IS_FINAL 关闭 EBO，走非 EBO
// 成员存储（对齐仍须满足 alignof(Del64EmptyFinal)）。
struct Del64EmptyFinal final
{
  alignas(64) char cxx14_align_pad_ = 0;
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

struct Del32
{
  alignas(32) char pad[32];
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

// 普通（非 over-aligned）删除器，供公开面哨兵使用。
struct CountDel
{
  void operator()(int* p) const
  {
    delete p;
    ++g_deleted;
  }
};

struct A64
{
  alignas(64) int value;
  explicit A64(int v) : value(v) { }
};

struct A128
{
  alignas(128) int value;
  explicit A128(int v) : value(v) { }
};

struct A256
{
  alignas(256) int value;
  explicit A256(int v) : value(v) { }
};

struct Esft64 : cxx14::enable_shared_from_this<Esft64>
{
  /* 显式前置填充到 64 边界，避免 MSVC /W4 C4324（基类后隐式填充）。 */
  char cxx14_pre_pad_[64 - sizeof(cxx14::enable_shared_from_this<Esft64>) % 64];
  alignas(64) int value;
  explicit Esft64(int v) : value(v) { }
};

struct Counter
{
  int value;
  explicit Counter(int v) : value(v) { }
};

// 观察线程退出时 thread_local shared_ptr 是否析构其对象。
struct ExitTracker
{
  int* alive;
  explicit ExitTracker(int* a) : alive(a) { ++*alive; }
  ~ExitTracker() { --*alive; }
};

struct Base
{
  virtual ~Base() { }
};

struct Derived : Base
{
  int value;
  Derived() : value(1) { }
};

// ---------------------------------------------------------------------------
// TLS：命名空间作用域 thread_local 公开 smart_ptr 对象 + 函数内 static
// thread_local 槽（每线程独立实例；线程退出时析构）。
// ---------------------------------------------------------------------------

thread_local cxx14::shared_ptr<Counter> g_tls_shared;
thread_local cxx14::weak_ptr<Counter> g_tls_weak;
thread_local cxx14::unique_ptr<int> g_tls_unique;
thread_local cxx14::shared_ptr<A64> g_tls_aligned;
thread_local cxx14::shared_ptr<ExitTracker> g_tls_exit;

cxx14::shared_ptr<int>& tls_slot()
{
  static thread_local cxx14::shared_ptr<int> slot;
  return slot;
}

} // namespace

// ---------------------------------------------------------------------------
// 对齐：unique_ptr 的 over-aligned 删除器（U2/U3/U4/U10/U12/U18）。
// 语义：unique_ptr 就地持有删除器（空/非空/非 final/final）；删除器对象地址
// 必须满足 alignof(D)（[basic.align]）。移动后目标仍满足对齐，源为空。
// CONTRACT: smart_ptr:U2
// CONTRACT: smart_ptr:U3
// CONTRACT: smart_ptr:U4
// CONTRACT: smart_ptr:U10
// CONTRACT: smart_ptr:U12
// CONTRACT: smart_ptr:U18
TEST(SmartPtrCxx14Align, UniquePtrOverAlignedDeleterStorage)
{
  g_deleted = 0;

  // 非空 over-aligned 删除器：就地存储，对象对齐 64。
  {
    typedef cxx14::unique_ptr<int, Del64> UpDel64;
    static_assert(alignof(UpDel64) >= alignof(Del64),
                  "unique_ptr stores its deleter in place, alignment must cover D");
    static_assert(sizeof(UpDel64) % alignof(Del64) == 0,
                  "sizeof of a type is a multiple of its alignment");
    UpDel64 up(new int(11), Del64());
    ASSERT_TRUE(up.get() != 0);
    EXPECT_EQ(*up, 11);
    EXPECT_TRUE(is_aligned(&up.get_deleter(), alignof(Del64)));
    EXPECT_TRUE(is_aligned(up.get(), alignof(int)));

    // tag 移动构造（U4）：删除器随对象转移，仍满足对齐。
    UpDel64 up2(cxx14::move(up));
    EXPECT_TRUE(up.get() == 0);
    EXPECT_EQ(*up2, 11);
    EXPECT_TRUE(is_aligned(&up2.get_deleter(), alignof(Del64)));

    // tag 移动赋值（U7/U12 路径）与 swap 后删除器仍对齐。
    UpDel64 up3(new int(12), Del64());
    up3 = cxx14::move(up2); // 原 12 被删（g_deleted=1）；up3 持 11，up2 空
    EXPECT_EQ(g_deleted, 1);
    EXPECT_TRUE(up2.get() == 0);
    EXPECT_EQ(*up3, 11);
    EXPECT_TRUE(is_aligned(&up3.get_deleter(), alignof(Del64)));
    up3.swap(up2); // up2 持 11，up3 空
    EXPECT_EQ(*up2, 11);
    EXPECT_TRUE(up3.get() == 0);
    EXPECT_TRUE(is_aligned(&up2.get_deleter(), alignof(Del64)));

    up2.reset(); // 删 11 → g_deleted=2
    EXPECT_EQ(g_deleted, 2);
    up3.reset(); // 空，无删除
    EXPECT_EQ(g_deleted, 2);
  }

  // final 非空 over-aligned 删除器（不可 EBO）。
  {
    typedef cxx14::unique_ptr<int, Del64Final> UpDel64Final;
    static_assert(alignof(UpDel64Final) >= alignof(Del64Final),
                  "unique_ptr must align a stored final deleter");
    UpDel64Final up(new int(21), Del64Final());
    ASSERT_TRUE(up.get() != 0);
    EXPECT_EQ(*up, 21);
    EXPECT_TRUE(is_aligned(&up.get_deleter(), alignof(Del64Final)));
    up.reset();
    EXPECT_EQ(g_deleted, 3);
  }

  // final 空 over-aligned 删除器：CXX14_DETAIL_IS_FINAL 关闭 EBO，非 EBO 成员
  // 存储必须满足 64 对齐。
  {
    typedef cxx14::unique_ptr<int, Del64EmptyFinal> UpDel64EmptyFinal;
    static_assert(alignof(UpDel64EmptyFinal) >= alignof(Del64EmptyFinal),
                  "unique_ptr must align a stored empty final over-aligned deleter");
    UpDel64EmptyFinal up(new int(31), Del64EmptyFinal());
    ASSERT_TRUE(up.get() != 0);
    EXPECT_EQ(*up, 31);
    EXPECT_TRUE(is_aligned(&up.get_deleter(), alignof(Del64EmptyFinal)));
    up.reset();
    EXPECT_EQ(g_deleted, 4);
  }

  // 32 对齐删除器：非 64 的桶内对齐同样保持。
  {
    typedef cxx14::unique_ptr<int, Del32> UpDel32;
    static_assert(alignof(UpDel32) >= alignof(Del32),
                  "unique_ptr must align a stored 32-byte-aligned deleter");
    UpDel32 up(new int(41), Del32());
    ASSERT_TRUE(up.get() != 0);
    EXPECT_EQ(*up, 41);
    EXPECT_TRUE(is_aligned(&up.get_deleter(), alignof(Del32)));
    up.reset();
    EXPECT_EQ(g_deleted, 5);
  }
}

// ---------------------------------------------------------------------------
// 对齐：shared_ptr 控制块内的 over-aligned 删除器（S2/S3/S6/S8/S13）。
// 语义：shared_ptr(ptr, deleter[, alloc]) 把删除器存入控制块；cxx14 的控制块
// 分配经 new_allocator 的 over-aligned 分支（`_Sp_alloc_rebind` → `allocator`），
// 因此 `get_deleter<D>(sp)` 返回的地址满足 alignof(D)。`shared_ptr(unique_ptr)`
// 转移路径同样成立。
// CONTRACT: smart_ptr:S2
// CONTRACT: smart_ptr:S3
// CONTRACT: smart_ptr:S6
// CONTRACT: smart_ptr:S8
// CONTRACT: smart_ptr:S13
TEST(SmartPtrCxx14Align, SharedPtrOverAlignedDeleterControlBlock)
{
  g_deleted = 0;

  // (ptr, deleter)：非空 over-aligned 删除器，控制块 64 对齐。
  {
    cxx14::shared_ptr<int> sp(new int(21), Del64());
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 21);
    EXPECT_EQ(sp.use_count(), 1L);
    Del64* d = cxx14::get_deleter<Del64>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64)));
    sp.reset();
    EXPECT_EQ(g_deleted, 1);
    EXPECT_EQ(sp.use_count(), 0L);
  }

  // (ptr, deleter)：final 非空 over-aligned 删除器（非 EBO 成员）。
  {
    cxx14::shared_ptr<int> sp(new int(22), Del64Final());
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 22);
    Del64Final* d = cxx14::get_deleter<Del64Final>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64Final)));
    sp.reset();
    EXPECT_EQ(g_deleted, 2);
  }

  // (ptr, deleter)：final 空 over-aligned 删除器（CXX14_DETAIL_IS_FINAL 路径）。
  {
    cxx14::shared_ptr<int> sp(new int(23), Del64EmptyFinal());
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 23);
    Del64EmptyFinal* d = cxx14::get_deleter<Del64EmptyFinal>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64EmptyFinal)));
    sp.reset();
    EXPECT_EQ(g_deleted, 3);
  }

  // (ptr, deleter, alloc)：带分配器的删除器构造路径，控制块仍 64 对齐。
  {
    cxx14::shared_ptr<int> sp(new int(24), Del64(), cxx14::allocator<int>());
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 24);
    Del64* d = cxx14::get_deleter<Del64>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64)));
    sp.reset();
    EXPECT_EQ(g_deleted, 4);
  }

  // (ptr, deleter) 32 对齐。
  {
    cxx14::shared_ptr<int> sp(new int(25), Del32());
    ASSERT_TRUE(sp.get() != 0);
    Del32* d = cxx14::get_deleter<Del32>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del32)));
    sp.reset();
    EXPECT_EQ(g_deleted, 5);
  }

  // S6：shared_ptr(unique_ptr<int, Del64>) 转移；删除器转移入控制块后仍对齐。
  {
    cxx14::unique_ptr<int, Del64> up(new int(26), Del64());
    cxx14::shared_ptr<int> sp(cxx14::move(up));
    EXPECT_TRUE(up.get() == 0);
    ASSERT_TRUE(sp.get() != 0);
    EXPECT_EQ(*sp, 26);
    EXPECT_EQ(sp.use_count(), 1L);
    Del64* d = cxx14::get_deleter<Del64>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(Del64)));
    sp.reset();
    EXPECT_EQ(g_deleted, 6);
  }

  // 非 over-aligned 删除器：控制块走普通分配，删除器地址满足 alignof(CountDel)。
  {
    cxx14::shared_ptr<int> sp(new int(27), CountDel());
    CountDel* d = cxx14::get_deleter<CountDel>(sp);
    ASSERT_TRUE(d != 0);
    EXPECT_TRUE(is_aligned(d, alignof(CountDel)));
    sp.reset();
    EXPECT_EQ(g_deleted, 7);
  }
}

// ---------------------------------------------------------------------------
// 对齐：make_shared / allocate_shared / enable_shared_from_this（S14/S15/S19）
// 与 make_unique 边界（U16）。
// 语义：C++14 对齐保证内的 over-aligned 类型（64/128/256，属 aligned_storage
// 1..256 桶）经工厂创建后对象地址满足 alignof(T)；`make_unique` 走 C++14
// `::new`（无 over-aligned operator new），不保证超 max_align 对齐（B-1 边界，
// 与 GCC 6.4/宿主 std 一致），只验值语义。
// CONTRACT: smart_ptr:S14
// CONTRACT: smart_ptr:S15
// CONTRACT: smart_ptr:S19
// CONTRACT: smart_ptr:U16
TEST(SmartPtrCxx14Align, FactoryAlignmentWithinAlignedStorageBuckets)
{
  // make_shared 64/128/256 对齐元素。
  {
    cxx14::shared_ptr<A64> p64(cxx14::make_shared<A64>(7));
    ASSERT_TRUE(p64.get() != 0);
    EXPECT_TRUE(is_aligned(p64.get(), alignof(A64)));
    EXPECT_EQ(p64->value, 7);
    EXPECT_EQ(p64.use_count(), 1L);

    cxx14::shared_ptr<A128> p128(cxx14::make_shared<A128>(8));
    ASSERT_TRUE(p128.get() != 0);
    EXPECT_TRUE(is_aligned(p128.get(), alignof(A128)));
    EXPECT_EQ(p128->value, 8);

    cxx14::shared_ptr<A256> p256(cxx14::make_shared<A256>(9));
    ASSERT_TRUE(p256.get() != 0);
    EXPECT_TRUE(is_aligned(p256.get(), alignof(A256)));
    EXPECT_EQ(p256->value, 9);
  }

  // allocate_shared 64/256 对齐元素（分配器路径）。
  {
    cxx14::shared_ptr<A64> a64(
        cxx14::allocate_shared<A64>(cxx14::allocator<A64>(), 17));
    ASSERT_TRUE(a64.get() != 0);
    EXPECT_TRUE(is_aligned(a64.get(), alignof(A64)));
    EXPECT_EQ(a64->value, 17);
    EXPECT_EQ(a64.use_count(), 1L);

    cxx14::shared_ptr<A128> a128(
        cxx14::allocate_shared<A128>(cxx14::allocator<A128>(), 18));
    ASSERT_TRUE(a128.get() != 0);
    EXPECT_TRUE(is_aligned(a128.get(), alignof(A128)));
    EXPECT_EQ(a128->value, 18);

    cxx14::shared_ptr<A256> a256(
        cxx14::allocate_shared<A256>(cxx14::allocator<A256>(), 19));
    ASSERT_TRUE(a256.get() != 0);
    EXPECT_TRUE(is_aligned(a256.get(), alignof(A256)));
    EXPECT_EQ(a256->value, 19);
  }

  // enable_shared_from_this 的 over-aligned 派生类：make_shared / allocate_shared。
  {
    cxx14::shared_ptr<Esft64> e(cxx14::make_shared<Esft64>(31));
    ASSERT_TRUE(e.get() != 0);
    EXPECT_TRUE(is_aligned(e.get(), alignof(Esft64)));
    EXPECT_EQ(e->value, 31);
    cxx14::shared_ptr<Esft64> e2(e->shared_from_this());
    EXPECT_EQ(e2.get(), e.get());
    EXPECT_EQ(e.use_count(), 2L);
    EXPECT_EQ(e2->value, 31);

    cxx14::shared_ptr<Esft64> ea(
        cxx14::allocate_shared<Esft64>(cxx14::allocator<Esft64>(), 33));
    ASSERT_TRUE(ea.get() != 0);
    EXPECT_TRUE(is_aligned(ea.get(), alignof(Esft64)));
    EXPECT_EQ(ea->value, 33);
    cxx14::shared_ptr<Esft64> ea2(ea->shared_from_this());
    EXPECT_EQ(ea2.get(), ea.get());
    EXPECT_EQ(ea.use_count(), 2L);
    EXPECT_EQ(ea2->value, 33);
  }

  // make_unique：C++14 `::new` 不保证超 max_align 对齐（B-1）；`make_unique<A64>`
  // 在严格档会触发 `-Waligned-new`（见报告 §6 探针），故本 TU 只对普通类型验证
  // 值语义与正常释放，不断言 over-aligned 地址（GCC 6.4/宿主 std 同）。
  {
    cxx14::unique_ptr<int> ui(cxx14::make_unique<int>(42));
    ASSERT_TRUE(ui.get() != 0);
    EXPECT_EQ(*ui, 42);

    cxx14::unique_ptr<int> u2(cxx14::make_unique<int>(43));
    ASSERT_TRUE(u2.get() != 0);
    EXPECT_EQ(*u2, 43);
  }
}

// ---------------------------------------------------------------------------
// 异常规范/多态性：bad_weak_ptr（S20）、weak 构造可抛（S5/S16）、工厂与
// 裸指针构造/重置非 noexcept（GCC 6.4 <memory> 口径）。
// CONTRACT: smart_ptr:S5
// CONTRACT: smart_ptr:S16
// CONTRACT: smart_ptr:S20
// CONTRACT: smart_ptr:U2
// CONTRACT: smart_ptr:U4
// CONTRACT: smart_ptr:U7
// CONTRACT: smart_ptr:U8
// CONTRACT: smart_ptr:U16
// CONTRACT: smart_ptr:S2
// CONTRACT: smart_ptr:S8
// CONTRACT: smart_ptr:S14
// CONTRACT: smart_ptr:S15
TEST(SmartPtrCxx14Attr, ExceptionSpecificationsMatchGCC64Reference)
{
  // S20：bad_weak_ptr 继承 std::exception、多态、what()/析构 noexcept。
  static_assert(std::is_base_of<std::exception, cxx14::bad_weak_ptr>::value,
                "bad_weak_ptr must derive from std::exception");
  static_assert(std::is_polymorphic<cxx14::bad_weak_ptr>::value,
                "bad_weak_ptr must be polymorphic");
  static_assert(noexcept(cxx14::bad_weak_ptr()),
                "bad_weak_ptr default ctor must be noexcept");
  static_assert(noexcept(std::declval<const cxx14::bad_weak_ptr&>().what()),
                "bad_weak_ptr::what() must be noexcept (GCC 6.4 shared_ptr_base.h)");
  static_assert(noexcept(std::declval<cxx14::bad_weak_ptr&>().~bad_weak_ptr()),
                "bad_weak_ptr destructor must be noexcept");

  // S5/S16：从过期 weak_ptr 构造 shared_ptr 会抛 bad_weak_ptr，故非 noexcept。
  static_assert(
      !noexcept(cxx14::shared_ptr<int>(
          std::declval<const cxx14::weak_ptr<int>&>())),
      "shared_ptr(const weak_ptr&) may throw bad_weak_ptr and must not be noexcept");
  static_assert(
      !noexcept(cxx14::shared_ptr<int>(std::declval<cxx14::weak_ptr<int> >())),
      "shared_ptr(weak_ptr&&) path may throw bad_weak_ptr");

  // 裸指针构造、reset(Y*)、工厂函数可能分配失败 → 非 noexcept。
  static_assert(!noexcept(cxx14::shared_ptr<int>(static_cast<int*>(0))),
                "shared_ptr(Y*) allocates a control block and must not be noexcept");
  static_assert(!noexcept(std::declval<cxx14::shared_ptr<int>&>()
                              .reset(static_cast<int*>(0))),
                "shared_ptr::reset(Y*) may allocate and must not be noexcept");
  static_assert(!noexcept(cxx14::make_shared<int>()),
                "make_shared may throw bad_alloc and must not be noexcept");
  static_assert(!noexcept(cxx14::make_unique<int>()),
                "make_unique may throw bad_alloc and must not be noexcept");
  static_assert(!noexcept(cxx14::allocate_shared<int>(
                    std::declval<cxx14::allocator<int>&>())),
                "allocate_shared may throw and must not be noexcept");

  // 不分配/不抛的观察与转移操作保持 noexcept。
  static_assert(noexcept(cxx14::shared_ptr<int>()),
                "shared_ptr() must be noexcept");
  static_assert(noexcept(cxx14::shared_ptr<int>(
                    std::declval<const cxx14::shared_ptr<int>&>())),
                "shared_ptr copy ctor must be noexcept");
  static_assert(noexcept(cxx14::shared_ptr<int>(
                    cxx14::move(std::declval<cxx14::shared_ptr<int>&>()))),
                "shared_ptr tag move ctor must be noexcept");
  static_assert(noexcept(cxx14::unique_ptr<int>()),
                "unique_ptr() must be noexcept");
  static_assert(noexcept(cxx14::unique_ptr<int>(
                    cxx14::move(std::declval<cxx14::unique_ptr<int>&>()))),
                "unique_ptr tag move ctor must be noexcept");
  static_assert(
      noexcept(std::declval<cxx14::unique_ptr<int>&>() =
                   cxx14::move(std::declval<cxx14::unique_ptr<int>&>())),
      "unique_ptr tag move assignment must be noexcept");
  static_assert(noexcept(std::declval<cxx14::unique_ptr<int>&>()
                             .reset(static_cast<int*>(0))),
                "unique_ptr::reset(pointer) is noexcept (GCC 6.4 unique_ptr.h:337)");
  static_assert(noexcept(std::declval<cxx14::unique_ptr<int>&>().reset()),
                "unique_ptr::reset() must be noexcept");
  static_assert(noexcept(std::declval<cxx14::unique_ptr<int>&>().release()),
                "unique_ptr::release() must be noexcept");
  static_assert(!noexcept(*std::declval<cxx14::unique_ptr<int>&>()),
                "unique_ptr::operator* is not noexcept (GCC 6.4 unique_ptr.h:286)");

  // 运行时：过期 weak_ptr 构造 shared_ptr 抛 bad_weak_ptr，可经 bad_weak_ptr 与
  // std::exception 两层捕获；what() 非空；经 std::exception& 多态派发。
  cxx14::weak_ptr<int> expired;
  EXPECT_TRUE(expired.expired());
  EXPECT_EQ(expired.use_count(), 0L);

  bool caught_bad_weak = false;
  std::string message;
  try
    {
      cxx14::shared_ptr<int> p(expired);
      (void)p;
    }
  catch (const cxx14::bad_weak_ptr& e)
    {
      caught_bad_weak = true;
      message = e.what();
    }
  catch (...)
    {
    }
  EXPECT_TRUE(caught_bad_weak);
  EXPECT_FALSE(message.empty());

  bool caught_by_std_exception = false;
  try
    {
      cxx14::shared_ptr<int> p(expired);
      (void)p;
    }
  catch (const std::exception& e)
    {
      caught_by_std_exception = true;
      EXPECT_FALSE(std::string(e.what()).empty());
    }
  EXPECT_TRUE(caught_by_std_exception);

  cxx14::bad_weak_ptr object;
  std::exception& base_ref = object;
  EXPECT_TRUE(dynamic_cast<cxx14::bad_weak_ptr*>(&base_ref) != 0);
  EXPECT_FALSE(std::string(base_ref.what()).empty());

  // S16：weak_ptr::lock() 过期返回空；未过期共享所有权。
  cxx14::shared_ptr<int> owner(cxx14::make_shared<int>(61));
  cxx14::weak_ptr<int> weak(owner);
  EXPECT_FALSE(weak.expired());
  cxx14::shared_ptr<int> locked(weak.lock());
  EXPECT_EQ(locked.get(), owner.get());
  EXPECT_EQ(owner.use_count(), 2L);
  cxx14::shared_ptr<int> from_weak(weak);
  EXPECT_EQ(from_weak.get(), owner.get());
  EXPECT_EQ(owner.use_count(), 3L);
  from_weak.reset();
  locked.reset();
  owner.reset();
  EXPECT_TRUE(weak.expired());
  cxx14::shared_ptr<int> none(weak.lock());
  EXPECT_TRUE(none.get() == 0);
}

// ---------------------------------------------------------------------------
// TLS：用户侧标准 thread_local 承载公开 smart_ptr 对象（无内部 TLS 载体，
// 不伪造公开 TLS API；B 类登记）。
// 语义：命名空间作用域/函数内 static thread_local 的 shared_ptr / weak_ptr /
// unique_ptr 每线程独立实例；工作线程初始为空、赋值为线程私有，退出时由
// thread_local 析构释放对象（shared_ptr 引用计数归零、对象析构执行）。
// CONTRACT: smart_ptr:U1
// CONTRACT: smart_ptr:S14
// CONTRACT: smart_ptr:S16
TEST(SmartPtrCxx14Tls, ThreadLocalSmartPtrObjectsArePerThreadAndDestroyedOnExit)
{
  // 主线程赋值。
  g_tls_shared = cxx14::shared_ptr<Counter>(cxx14::make_shared<Counter>(5));
  g_tls_weak = cxx14::weak_ptr<Counter>(g_tls_shared);
  g_tls_unique.reset(new int(6));
  g_tls_aligned = cxx14::shared_ptr<A64>(cxx14::make_shared<A64>(7));
  cxx14::shared_ptr<int>& main_slot = tls_slot();
  main_slot.reset(new int(41));

  ASSERT_TRUE(g_tls_shared.get() != 0);
  EXPECT_EQ(g_tls_shared->value, 5);
  EXPECT_EQ(g_tls_shared.use_count(), 1L);
  EXPECT_FALSE(g_tls_weak.expired());
  ASSERT_TRUE(g_tls_unique.get() != 0);
  EXPECT_EQ(*g_tls_unique, 6);
  ASSERT_TRUE(g_tls_aligned.get() != 0);
  EXPECT_EQ(g_tls_aligned->value, 7);
  EXPECT_TRUE(is_aligned(g_tls_aligned.get(), alignof(A64)));
  ASSERT_TRUE(main_slot.get() != 0);
  EXPECT_EQ(*main_slot, 41);

  int worker_alive = 0;
  cxx14::shared_ptr<int>* worker_slot_addr = 0;

  std::thread worker([&]() {
    // 工作线程初始：命名空间 thread_local 对象为空，互不串扰。
    EXPECT_EQ(g_tls_shared.use_count(), 0L);
    EXPECT_TRUE(g_tls_shared.get() == 0);
    EXPECT_TRUE(g_tls_weak.expired());
    EXPECT_EQ(g_tls_weak.use_count(), 0L);
    EXPECT_TRUE(g_tls_unique.get() == 0);
    EXPECT_TRUE(g_tls_aligned.get() == 0);

    // 函数内 static thread_local 槽：每线程独立实例。
    cxx14::shared_ptr<int>& wslot = tls_slot();
    worker_slot_addr = &wslot;
    EXPECT_TRUE(wslot.get() == 0);
    wslot.reset(new int(42));
    ASSERT_TRUE(wslot.get() != 0);
    EXPECT_EQ(*wslot, 42);
    EXPECT_EQ(wslot.use_count(), 1L);

    // 工作线程拥有独立的 thread_local smart_ptr 对象。
    g_tls_shared = cxx14::shared_ptr<Counter>(cxx14::make_shared<Counter>(15));
    g_tls_weak = cxx14::weak_ptr<Counter>(g_tls_shared);
    g_tls_unique.reset(new int(16));
    g_tls_aligned = cxx14::shared_ptr<A64>(cxx14::make_shared<A64>(17));
    ASSERT_TRUE(g_tls_shared.get() != 0);
    EXPECT_EQ(g_tls_shared->value, 15);
    EXPECT_EQ(g_tls_shared.use_count(), 1L);
    EXPECT_FALSE(g_tls_weak.expired());
    ASSERT_TRUE(g_tls_unique.get() != 0);
    EXPECT_EQ(*g_tls_unique, 16);
    ASSERT_TRUE(g_tls_aligned.get() != 0);
    EXPECT_EQ(g_tls_aligned->value, 17);
    EXPECT_TRUE(is_aligned(g_tls_aligned.get(), alignof(A64)));

    // 线程退出时 thread_local shared_ptr 析构 → 对象析构 → alive 归零。
    g_tls_exit = cxx14::shared_ptr<ExitTracker>(
        cxx14::make_shared<ExitTracker>(&worker_alive));
    EXPECT_EQ(worker_alive, 1);
  });
  worker.join();

  // 工作线程已退出：其 thread_local ExitTracker 对象已析构。
  EXPECT_EQ(worker_alive, 0);

  // 主线程实例不受工作线程影响，槽地址不同。
  ASSERT_TRUE(worker_slot_addr != 0);
  EXPECT_TRUE(static_cast<void*>(&main_slot) !=
              static_cast<void*>(worker_slot_addr));
  ASSERT_TRUE(main_slot.get() != 0);
  EXPECT_EQ(*main_slot, 41);
  ASSERT_TRUE(g_tls_shared.get() != 0);
  EXPECT_EQ(g_tls_shared->value, 5);
  EXPECT_EQ(g_tls_shared.use_count(), 1L);
  EXPECT_FALSE(g_tls_weak.expired());
  EXPECT_EQ(g_tls_weak.use_count(), 1L);
  ASSERT_TRUE(g_tls_unique.get() != 0);
  EXPECT_EQ(*g_tls_unique, 6);
  ASSERT_TRUE(g_tls_aligned.get() != 0);
  EXPECT_EQ(g_tls_aligned->value, 7);

  // 清理主线程 thread_local 对象（避免进程退出阶段悬挂栈指针）。
  g_tls_shared.reset();
  g_tls_weak.reset();
  g_tls_unique.reset();
  g_tls_aligned.reset();
  main_slot.reset();
  EXPECT_TRUE(g_tls_shared.get() == 0);
  EXPECT_TRUE(g_tls_unique.get() == 0);
}

// ---------------------------------------------------------------------------
// 属性哨兵：公开面完整调用（-Werror 下零诊断）。
// 语义：1.1.8 审计确认 smart_ptr 公开面无 [[noreturn]] / [[deprecated]] /
// [[carries_dependency]] 消费点（B 类登记；内部 `__throw_bad_weak_ptr` 使用
// CXX14_NORETURN=[[noreturn]]，见 shared_ptr_base.hpp 与报告 §6）；本用例在
// -Werror 下调用全部公开接口族作为属性哨兵，并锁定 public 类型可正常使用。
// CONTRACT: smart_ptr:U1
// CONTRACT: smart_ptr:U2
// CONTRACT: smart_ptr:U3
// CONTRACT: smart_ptr:U4
// CONTRACT: smart_ptr:U6
// CONTRACT: smart_ptr:U7
// CONTRACT: smart_ptr:U8
// CONTRACT: smart_ptr:U9
// CONTRACT: smart_ptr:U10
// CONTRACT: smart_ptr:U11
// CONTRACT: smart_ptr:U12
// CONTRACT: smart_ptr:U13
// CONTRACT: smart_ptr:U14
// CONTRACT: smart_ptr:U16
// CONTRACT: smart_ptr:U18
// CONTRACT: smart_ptr:S1
// CONTRACT: smart_ptr:S2
// CONTRACT: smart_ptr:S3
// CONTRACT: smart_ptr:S4
// CONTRACT: smart_ptr:S6
// CONTRACT: smart_ptr:S7
// CONTRACT: smart_ptr:S8
// CONTRACT: smart_ptr:S9
// CONTRACT: smart_ptr:S10
// CONTRACT: smart_ptr:S11
// CONTRACT: smart_ptr:S12
// CONTRACT: smart_ptr:S13
// CONTRACT: smart_ptr:S14
// CONTRACT: smart_ptr:S15
// CONTRACT: smart_ptr:S16
// CONTRACT: smart_ptr:S17
// CONTRACT: smart_ptr:S18
// CONTRACT: smart_ptr:S19
// CONTRACT: smart_ptr:S21
// CONTRACT: smart_ptr:A1
// CONTRACT: smart_ptr:A2
// CONTRACT: smart_ptr:A3
// CONTRACT: smart_ptr:A4
// CONTRACT: smart_ptr:A5
TEST(SmartPtrCxx14Attr, PublicSurfaceIsUsableWithoutAttributeConsumption)
{
  g_deleted = 0;

  // unique_ptr：默认/指针/删除器构造、tag 移动、观察、修改、比较、swap。
  {
    cxx14::unique_ptr<int> u0;
    EXPECT_TRUE(u0.get() == 0);
    cxx14::unique_ptr<int> u1(new int(1));
    ASSERT_TRUE(u1.get() != 0);
    EXPECT_EQ(*u1, 1);
    EXPECT_TRUE(u1.get() == u1.get());
    cxx14::unique_ptr<int> u2(cxx14::move(u1));
    EXPECT_TRUE(u1.get() == 0);
    EXPECT_EQ(*u2, 1);
    u2.reset(new int(2));
    EXPECT_EQ(*u2, 2);
    int* raw = u2.release();
    EXPECT_TRUE(u2.get() == 0);
    delete raw;
    u2.reset();
    EXPECT_TRUE(u2.get() == 0);

    // 带删除器的 unique_ptr：get_deleter 返回 CountDel&，可直接调用（先 release
    // 交出所有权，避免 reset 二次删除）。
    cxx14::unique_ptr<int, CountDel> ud(new int(3));
    ASSERT_TRUE(ud.get() != 0);
    EXPECT_EQ(*ud, 3);
    int* p3 = ud.release();
    EXPECT_TRUE(ud.get() == 0);
    ud.get_deleter()(p3);
    EXPECT_EQ(g_deleted, 1);

    // 成员 reset 使用存储的删除器释放当前对象。
    cxx14::unique_ptr<int, CountDel> ud2(new int(5));
    ud2.reset();
    EXPECT_EQ(g_deleted, 2);
    EXPECT_TRUE(ud2.get() == 0);

    cxx14::unique_ptr<int> a(new int(7));
    cxx14::unique_ptr<int> b(new int(8));
    a.swap(b);
    EXPECT_EQ(*a, 8);
    cxx14::swap(a, b);
    EXPECT_EQ(*a, 7);
    cxx14::unique_ptr<int>& a_ref = a;
    EXPECT_TRUE(a == a_ref);
    EXPECT_TRUE(a != b);
    EXPECT_TRUE(a != nullptr);
    EXPECT_TRUE(nullptr != a);
    EXPECT_TRUE(a < b || b < a || a == b);

    cxx14::unique_ptr<int[]> arr(new int[2]);
    arr[0] = 10;
    arr[1] = 11;
    EXPECT_EQ(arr[0], 10);
    EXPECT_EQ(arr[1], 11);
    arr.reset(new int[1]);
    EXPECT_TRUE(arr.get() != 0);

    cxx14::unique_ptr<int> made(cxx14::make_unique<int>(12));
    EXPECT_EQ(*made, 12);
    cxx14::unique_ptr<int[]> made_arr(cxx14::make_unique<int[]>(3));
    made_arr[2] = 13;
    EXPECT_EQ(made_arr[2], 13);
  }

  // shared_ptr：构造、复制、tag 移动、别名、重置、观察、比较、swap、转换、hash。
  {
    cxx14::shared_ptr<int> empty;
    EXPECT_TRUE(empty.get() == 0);
    EXPECT_EQ(empty.use_count(), 0L);

    cxx14::shared_ptr<int> s1(cxx14::make_shared<int>(21));
    cxx14::shared_ptr<int> s2(s1);
    EXPECT_EQ(s1.use_count(), 2L);
    EXPECT_EQ(*s2, 21);
    cxx14::shared_ptr<int> s3(cxx14::move(s2));
    EXPECT_TRUE(s2.get() == 0);
    EXPECT_EQ(s3.get(), s1.get());
    s3.swap(s1);
    EXPECT_EQ(*s3, 21);
    cxx14::swap(s1, s3);
    EXPECT_EQ(*s1, 21);
    s3.reset(); // 只留 s1 一个 owner
    EXPECT_EQ(s1.use_count(), 1L);

    // 别名构造（S7）：共享 owner，指向子对象。
    cxx14::shared_ptr<int> alias(s1, s1.get());
    EXPECT_EQ(alias.get(), s1.get());
    EXPECT_EQ(s1.use_count(), 2L);
    alias.reset();
    EXPECT_EQ(s1.use_count(), 1L);

    // 裸指针 + 删除器 + 分配器构造（S2/S3）。
    cxx14::shared_ptr<int> raw_sp(new int(22), CountDel());
    EXPECT_EQ(*raw_sp, 22);
    EXPECT_TRUE(cxx14::get_deleter<CountDel>(raw_sp) != 0);
    raw_sp.reset();
    EXPECT_EQ(g_deleted, 3);
    cxx14::shared_ptr<int> alloc_sp(
        new int(23), CountDel(), cxx14::allocator<int>());
    EXPECT_EQ(*alloc_sp, 23);
    alloc_sp.reset();
    EXPECT_EQ(g_deleted, 4);

    // 观察/比较/owner_before/owner_less/hash/less。
    cxx14::shared_ptr<int> other(cxx14::make_shared<int>(24));
    EXPECT_TRUE(s1 != other);
    cxx14::shared_ptr<int>& s1_ref = s1;
    EXPECT_TRUE(s1 == s1_ref);
    EXPECT_TRUE(s1 != nullptr);
    EXPECT_TRUE(s1.owner_before(other) || other.owner_before(s1));
    cxx14::owner_less<cxx14::shared_ptr<int> > ol;
    EXPECT_TRUE(ol(s1, other) || ol(other, s1));
    cxx14::less<cxx14::shared_ptr<int> > less_cmp;
    EXPECT_FALSE(less_cmp(s1, s1_ref));
    cxx14::hash<cxx14::shared_ptr<int> > hash_fn;
    cxx14::size_t h = hash_fn(s1);
    EXPECT_TRUE(h == hash_fn(s1));

    // 指针转换（S12）。
    cxx14::shared_ptr<Derived> d(cxx14::make_shared<Derived>());
    cxx14::shared_ptr<Base> b(cxx14::static_pointer_cast<Base>(d));
    EXPECT_EQ(b.get(), static_cast<Base*>(d.get()));
    cxx14::shared_ptr<Derived> d2(cxx14::dynamic_pointer_cast<Derived>(b));
    EXPECT_EQ(d2.get(), d.get());
    cxx14::shared_ptr<const int> ci(
        cxx14::const_pointer_cast<const int>(cxx14::shared_ptr<int>(
            cxx14::make_shared<int>(25))));
    EXPECT_EQ(*ci, 25);
  }

  // weak_ptr：构造、lock、expired、use_count、owner_before、reset、swap、hash。
  {
    cxx14::shared_ptr<int> owner(cxx14::make_shared<int>(31));
    cxx14::weak_ptr<int> w1(owner);
    cxx14::weak_ptr<int> w2(w1);
    EXPECT_EQ(w1.use_count(), 1L);
    EXPECT_FALSE(w1.expired());
    cxx14::shared_ptr<int> locked(w1.lock());
    EXPECT_EQ(locked.get(), owner.get());
    EXPECT_EQ(locked.use_count(), 2L);
    locked.reset();
    // 同一 owner 的 owner_before 互不为真（等价）；不同 owner 严格排序。
    EXPECT_FALSE(owner.owner_before(w2));
    EXPECT_FALSE(w2.owner_before(owner));
    cxx14::shared_ptr<int> other_owner(cxx14::make_shared<int>(32));
    cxx14::weak_ptr<int> w_other(other_owner);
    EXPECT_TRUE(owner.owner_before(w_other) || w_other.owner_before(owner));
    cxx14::owner_less<cxx14::weak_ptr<int> > wol;
    EXPECT_FALSE(wol(w1, w2));
    EXPECT_TRUE(wol(w1, w_other) || wol(w_other, w1));
    cxx14::weak_ptr<int> w3;
    w1.swap(w3);
    EXPECT_TRUE(w1.expired());
    EXPECT_FALSE(w3.expired());
    w3.reset();
    EXPECT_TRUE(w3.expired());
    owner.reset();
    EXPECT_TRUE(w3.expired());
    EXPECT_EQ(w3.use_count(), 0L);
  }

  // enable_shared_from_this（S19）与 bad_weak_ptr（S20）。
  {
    cxx14::shared_ptr<Esft64> e(cxx14::make_shared<Esft64>(41));
    cxx14::shared_ptr<Esft64> e2(e->shared_from_this());
    EXPECT_EQ(e2.get(), e.get());
    EXPECT_EQ(e.use_count(), 2L);
  }

  // 原子自由函数（A1-A5）。
  {
    cxx14::shared_ptr<int> sp(cxx14::make_shared<int>(51));
    cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&sp);
    EXPECT_EQ(*loaded, 51);
    cxx14::shared_ptr<int> desired(cxx14::make_shared<int>(52));
    cxx14::atomic_store(&sp, desired);
    EXPECT_EQ(*sp, 52);
    cxx14::shared_ptr<int> expected(sp);
    cxx14::shared_ptr<int> desired2(cxx14::make_shared<int>(53));
    EXPECT_TRUE(cxx14::atomic_compare_exchange_strong(&sp, &expected, desired2));
    EXPECT_EQ(*sp, 53);
    cxx14::shared_ptr<int> ex = cxx14::atomic_exchange(&sp, cxx14::shared_ptr<int>());
    EXPECT_EQ(*ex, 53);
    EXPECT_TRUE(sp.get() == 0);
    // 契约 A1：本实现以锁池串行化、恒非 lock-free；链接 pthread（典型测试矩阵）
    // 后 `__gthread_active_p()` 为真 → 返回 false（GCC 6.4 shared_ptr_atomic.h 同）。
    EXPECT_FALSE(cxx14::atomic_is_lock_free(&sp));
  }
}
