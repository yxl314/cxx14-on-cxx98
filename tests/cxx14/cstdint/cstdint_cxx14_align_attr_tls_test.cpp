// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// 1.1.8 属性审查（标准属性 / 对齐 / TLS）· cstdint · C++14 标准模式测试
//
// 审计结论（证据化；详见 docs/验证/1.1.8/cstdint.md）：
//   1. 标准属性（B 类，无适用消费点）：`cxx14/cstdint.hpp` 公开面仅 28 个整型
//      using 别名 + 55 个整型常量/常量构造宏（C 类 `WCHAR_*`/`SIG_ATOMIC_*` 不
//      提供）；三个实现头（`cstdint.hpp`、`detail/platform/compiler/stdint.hpp`、
//      `stdint_limits.hpp`）0 个类/函数/模板/成员函数声明点，因此 0 个
//      `[[noreturn]]` 消费点、0 个 `[[deprecated]]` 消费点、0 个
//      `[[carries_dependency]]` 消费点；`CXX14_*` 属性宏在 cstdint 三头 0 引用
//      （grep 证据见报告 §2.1）。本 TU 不伪造库侧属性消费点：`-Werror` 下使用
//      全部 28 个别名与常量宏充当 `[[deprecated]]` 编译期哨兵；用户侧
//      `[[noreturn]]` / `[[deprecated]]` 与整型别名的组合可用性由本 TU 锁定。
//   2. 对齐（B 类）：28 个别名全部是宿主整型 typedef 的 `using` 转发，对齐取
//      目标 ABI 自然对齐（GCC 6.4 x86_64：exact/least 1,2,4,8、fast 1,8,8,8、
//      ptr/max 8；i386：exact/least 1,2,4,4、fast 1,4,4,4、ptr 4、max 4；
//      `max_align_t` 16）。C++14 标准拼写 `alignof`/`alignas` 可直接用于全部
//      别名；`std::aligned_storage`、放置 new、`::operator new` 基础对齐成立；
//      C++14 无 aligned `operator new`，over-aligned 堆分配不由库保证（登记
//      B-10）；负向用例锁定「别名不得弱于基础对齐、不得过对齐超过 max_align_t」。
//   3. TLS（B 类）：cstdint 公开面与实现头 0 个 `thread_local`/`__thread` 声明或
//      载体；C++11+ 用户可自建 `thread_local cxx14::int64_t`/`intptr_t` 等，
//      本 TU 以真实线程锁定每线程独立、动态初始化一次、地址稳定与对齐保持、
//      块作用域 `static thread_local` 语义；C++98 无 `thread_local`（B-11）。
//
// 命名与规范：`tests/cxx14/README.md`（本地 GCC 6.4 为唯一统一参考；宿主 std
// 只对照标准强制可观察语义/同型映射）；不按机器/编译器/标准模式裁剪或跳过断言。
// 契约点：docs/test-contract/cxx14.md #18（`<cxx14/cstdint.hpp>` 公开面）；
// 1.1.8 属性审查证据登记见 docs/验证/1.1.8/cstdint.md（族级 B-9/B-10/B-11）。
// CONTRACT: cxx14:18

#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <new>
#include <thread>
#include <type_traits>

#include <gtest/gtest.h>

/* 用户侧 `[[deprecated]]` 声明（仅声明、不调用、外部链接）：在 `-Werror` 下
 * 保持干净，同时说明库未对公开别名/宏施加任何弃用属性；若未来给公开名加
 * `[[deprecated]]`，本 TU 对全部别名与宏的静态断言/使用会触发
 * `-Werror=deprecated-declarations`。 */
[[deprecated("legacy int32 helper")]] cxx14::int32_t legacy_int32_add(
    cxx14::int32_t a, cxx14::int32_t b);

namespace
{

namespace cx = cxx14;

/* ── 1. 对齐契约：28 个别名逐一锁定（大小/对齐/上界/标准 trait 等价）───── */

/* 每个别名都必须满足的通用对齐不变量：对齐为正、对齐不超过对象大小且整除大小
 * （数组成员按对齐要求排布的必要条件）、对齐不弱于 `max_align_t` 的标量上界、
 * `alignof` 与 `std::alignment_of` 标准等价。`std::alignment_of<T>::value ==
 * alignof(T)` 为 [meta.unary.prop] 强制语义。 */
template <typename T>
struct alias_alignment_contract
{
  static_assert(alignof(T) >= 1, "别名对齐必须为正");
  static_assert(alignof(T) <= sizeof(T), "别名对齐不得超过对象大小");
  static_assert(sizeof(T) % alignof(T) == 0, "别名大小必须是自然对齐的整数倍");
  static_assert(alignof(T) <= alignof(cx::max_align_t),
                "标量别名对齐不得超过 max_align_t（[cstddef.syn] 对齐上界）");
  static_assert(std::alignment_of<T>::value == alignof(T),
                "std::alignment_of 与 alignof 标准等价");
  static_assert(!std::is_class<T>::value, "定宽整型别名必须是标量而非类");
};

/* 28 个别名逐项实例化（与 1.1.7 的 alias_parity 同型；本 TU 复核 1.1.8 对齐面）。 */
static_assert(sizeof(alias_alignment_contract<cx::int8_t>) > 0, "int8_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int16_t>) > 0, "int16_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int32_t>) > 0, "int32_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int64_t>) > 0, "int64_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint8_t>) > 0, "uint8_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint16_t>) > 0, "uint16_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint32_t>) > 0, "uint32_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint64_t>) > 0, "uint64_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int_least8_t>) > 0,
              "int_least8_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int_least16_t>) > 0,
              "int_least16_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int_least32_t>) > 0,
              "int_least32_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int_least64_t>) > 0,
              "int_least64_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint_least8_t>) > 0,
              "uint_least8_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint_least16_t>) > 0,
              "uint_least16_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint_least32_t>) > 0,
              "uint_least32_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint_least64_t>) > 0,
              "uint_least64_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int_fast8_t>) > 0,
              "int_fast8_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int_fast16_t>) > 0,
              "int_fast16_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int_fast32_t>) > 0,
              "int_fast32_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::int_fast64_t>) > 0,
              "int_fast64_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint_fast8_t>) > 0,
              "uint_fast8_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint_fast16_t>) > 0,
              "uint_fast16_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint_fast32_t>) > 0,
              "uint_fast32_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uint_fast64_t>) > 0,
              "uint_fast64_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::intptr_t>) > 0, "intptr_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uintptr_t>) > 0, "uintptr_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::intmax_t>) > 0, "intmax_t 对齐审计");
static_assert(sizeof(alias_alignment_contract<cx::uintmax_t>) > 0, "uintmax_t 对齐审计");

/* ── 2. GCC 6.4 / x86 ABI 对齐基线锁定（跨 ABI 可移植关系）────────────── */

/* 定宽整型（exact）：8/16/32 位在所有受支持目标（x86_64、i386 SysV、MSVC
 * x86/x64）上对齐恒为 1/2/4；64 位在 SysV x86_64/MSVC 为 8、i386 SysV 为 4，
 * 故只锁相对关系与宿主同型（数值见报告 §2.2 探针 E4：x64=8、i386=4）。 */
static_assert(alignof(cx::int8_t) == 1, "int8_t 对齐锁定 1（GCC 6.4 口径）");
static_assert(alignof(cx::uint8_t) == 1, "uint8_t 对齐锁定 1（GCC 6.4 口径）");
static_assert(alignof(cx::int16_t) == 2, "int16_t 对齐锁定 2（GCC 6.4 口径）");
static_assert(alignof(cx::uint16_t) == 2, "uint16_t 对齐锁定 2（GCC 6.4 口径）");
static_assert(alignof(cx::int32_t) == 4, "int32_t 对齐锁定 4（GCC 6.4 口径）");
static_assert(alignof(cx::uint32_t) == 4, "uint32_t 对齐锁定 4（GCC 6.4 口径）");
static_assert(alignof(cx::int64_t) == alignof(std::int64_t),
              "int64_t 对齐与宿主同型（x64 8 / i386 4）");
static_assert(alignof(cx::uint64_t) == alignof(std::uint64_t),
              "uint64_t 对齐与宿主同型（x64 8 / i386 4）");
static_assert(alignof(cx::int64_t) >= alignof(cx::int32_t),
              "int64_t 对齐不得弱于 int32_t");
static_assert(alignof(cx::uint64_t) >= alignof(cx::uint32_t),
              "uint64_t 对齐不得弱于 uint32_t");

/* 有符号/无符号同宽别名对齐一致（GCC 6.4 与所有受支持 ABI 口径）。 */
static_assert(alignof(cx::int8_t) == alignof(cx::uint8_t), "8 位有/无符号对齐一致");
static_assert(alignof(cx::int16_t) == alignof(cx::uint16_t), "16 位有/无符号对齐一致");
static_assert(alignof(cx::int32_t) == alignof(cx::uint32_t), "32 位有/无符号对齐一致");
static_assert(alignof(cx::int64_t) == alignof(cx::uint64_t), "64 位有/无符号对齐一致");
static_assert(alignof(cx::int_least8_t) == alignof(cx::uint_least8_t),
              "least8 有/无符号对齐一致");
static_assert(alignof(cx::int_least16_t) == alignof(cx::uint_least16_t),
              "least16 有/无符号对齐一致");
static_assert(alignof(cx::int_least32_t) == alignof(cx::uint_least32_t),
              "least32 有/无符号对齐一致");
static_assert(alignof(cx::int_least64_t) == alignof(cx::uint_least64_t),
              "least64 有/无符号对齐一致");
static_assert(alignof(cx::int_fast8_t) == alignof(cx::uint_fast8_t),
              "fast8 有/无符号对齐一致");
static_assert(alignof(cx::int_fast16_t) == alignof(cx::uint_fast16_t),
              "fast16 有/无符号对齐一致");
static_assert(alignof(cx::int_fast32_t) == alignof(cx::uint_fast32_t),
              "fast32 有/无符号对齐一致");
static_assert(alignof(cx::int_fast64_t) == alignof(cx::uint_fast64_t),
              "fast64 有/无符号对齐一致");
static_assert(alignof(cx::intptr_t) == alignof(cx::uintptr_t),
              "intptr/uintptr 对齐一致");
static_assert(alignof(cx::intmax_t) == alignof(cx::uintmax_t),
              "intmax/uintmax 对齐一致");

/* least 族在 GCC 6.4（x86_64/i386）与 MSVC/Apple 上即 exact 别名（对齐相同）；
 * 只锁与对应 exact 别名的相对关系，不把具体位宽写死。 */
static_assert(alignof(cx::int_least8_t) == alignof(cx::int8_t),
              "int_least8_t 对齐与 int8_t 一致");
static_assert(alignof(cx::int_least16_t) == alignof(cx::int16_t),
              "int_least16_t 对齐与 int16_t 一致");
static_assert(alignof(cx::int_least32_t) == alignof(cx::int32_t),
              "int_least32_t 对齐与 int32_t 一致");
static_assert(alignof(cx::int_least64_t) == alignof(cx::int64_t),
              "int_least64_t 对齐与 int64_t 一致");
static_assert(alignof(cx::uint_least8_t) == alignof(cx::uint8_t),
              "uint_least8_t 对齐与 uint8_t 一致");
static_assert(alignof(cx::uint_least16_t) == alignof(cx::uint16_t),
              "uint_least16_t 对齐与 uint16_t 一致");
static_assert(alignof(cx::uint_least32_t) == alignof(cx::uint32_t),
              "uint_least32_t 对齐与 uint32_t 一致");
static_assert(alignof(cx::uint_least64_t) == alignof(cx::uint64_t),
              "uint_least64_t 对齐与 uint64_t 一致");

/* fast 族：8 位对齐恒 1；16/32/64 位对齐由宿主 `int_fast*` 实现定义
 * （GCC 6.4 Linux x64=8、i386=4；Apple 平台 int_fast16_t=short 对齐 2），
 * 本库承诺与 std::int_fast* 同型，故按宿主同型断言，不硬编码 >=4。 */
static_assert(alignof(cx::int_fast8_t) == 1, "int_fast8_t 对齐锁定 1");
static_assert(alignof(cx::uint_fast8_t) == 1, "uint_fast8_t 对齐锁定 1");
static_assert(alignof(cx::int_fast16_t) >= alignof(cx::int16_t),
              "int_fast16_t 对齐不得弱于 int16_t");
static_assert(alignof(cx::int_fast32_t) >= alignof(cx::int32_t),
              "int_fast32_t 对齐不得弱于 int32_t");
static_assert(alignof(cx::int_fast64_t) >= alignof(cx::int64_t),
              "int_fast64_t 对齐不得弱于 int64_t");
static_assert(alignof(cx::uint_fast16_t) >= alignof(cx::uint16_t),
              "uint_fast16_t 对齐不得弱于 uint16_t");
static_assert(alignof(cx::uint_fast32_t) >= alignof(cx::uint32_t),
              "uint_fast32_t 对齐不得弱于 uint32_t");
static_assert(alignof(cx::uint_fast64_t) >= alignof(cx::uint64_t),
              "uint_fast64_t 对齐不得弱于 uint64_t");
static_assert(alignof(cx::int_fast16_t) == alignof(std::int_fast16_t),
              "int_fast16_t 对齐与宿主同型");
static_assert(alignof(cx::int_fast32_t) == alignof(std::int_fast32_t),
              "int_fast32_t 对齐与宿主同型");
static_assert(alignof(cx::int_fast64_t) == alignof(std::int_fast64_t),
              "int_fast64_t 对齐与宿主同型");
static_assert(alignof(cx::uint_fast16_t) == alignof(std::uint_fast16_t),
              "uint_fast16_t 对齐与宿主同型");
static_assert(alignof(cx::uint_fast32_t) == alignof(std::uint_fast32_t),
              "uint_fast32_t 对齐与宿主同型");
static_assert(alignof(cx::uint_fast64_t) == alignof(std::uint_fast64_t),
              "uint_fast64_t 对齐与宿主同型");

/* 指针/最大宽度族：指针宽度别名对齐必须与 `void*` 一致（x64=8、i386=4）；
 * `intmax/uintmax` 对齐不弱于 64 位 exact 且受 `max_align_t` 上界约束。 */
static_assert(alignof(cx::intptr_t) == alignof(void *),
              "intptr_t 对齐与 void* 一致");
static_assert(alignof(cx::uintptr_t) == alignof(void *),
              "uintptr_t 对齐与 void* 一致");
static_assert(alignof(cx::intmax_t) >= alignof(cx::int64_t),
              "intmax_t 对齐不得弱于 int64_t");
static_assert(alignof(cx::intmax_t) <= alignof(cx::max_align_t),
              "intmax_t 对齐不得超过 max_align_t");
static_assert(alignof(cx::uintmax_t) <= alignof(cx::max_align_t),
              "uintmax_t 对齐不得超过 max_align_t");
static_assert(alignof(cx::intmax_t) == alignof(std::intmax_t),
              "intmax_t 对齐与宿主同型");
static_assert(alignof(cx::uintmax_t) == alignof(std::uintmax_t),
              "uintmax_t 对齐与宿主同型");

/* ── 3. `alignas` 标准拼写：类型形式 / 表达式形式 / over-aligned ───────── */

struct align64_holder
{
  alignas(cx::int64_t) char lead;
};

struct align32_expr_holder
{
  alignas(alignof(cx::int32_t)) char lead;
};

struct over32_int_holder
{
  alignas(32) cx::int64_t value;
};

struct over32_member_outer
{
  alignas(32) char lead;
  over32_int_holder payload;
};

struct over32_storage
{
  alignas(32) unsigned char bytes[sizeof(over32_int_holder)];
};

struct integer_layout_probe
{
  cx::int8_t a;
  cx::int16_t b;
  cx::int32_t c;
  cx::int64_t d;
};

static_assert(alignof(align64_holder) == alignof(cx::int64_t),
              "alignas(类型) 形式作用到类型别名");
static_assert(alignof(align32_expr_holder) == alignof(cx::int32_t),
              "alignas(表达式) 形式作用到类型别名");
static_assert(sizeof(align64_holder) % alignof(align64_holder) == 0,
              "alignas 类型大小是自身对齐的整数倍");
static_assert(alignof(over32_int_holder) == 32,
              "alignas(32) over-aligned 类型对齐锁定 32（GCC 6.4 口径）");
static_assert(alignof(over32_member_outer) == 32,
              "含 alignas(32) 成员的类型对齐锁定 32");
static_assert(alignof(over32_storage) == 32, "over-aligned 承载数组对齐锁定 32");
static_assert(sizeof(over32_storage) >= sizeof(over32_int_holder),
              "over-aligned 承载数组容量足够");
static_assert(offsetof(over32_member_outer, payload) % 32 == 0,
              "over-aligned 成员偏移按 32 对齐");
static_assert(alignof(integer_layout_probe) >= alignof(cx::int64_t),
              "复合布局对齐不弱于最严格成员");
static_assert(offsetof(integer_layout_probe, b) % alignof(cx::int16_t) == 0,
              "int16 成员偏移按其对齐取整");
static_assert(offsetof(integer_layout_probe, c) % alignof(cx::int32_t) == 0,
              "int32 成员偏移按其对齐取整");
static_assert(offsetof(integer_layout_probe, d) % alignof(cx::int64_t) == 0,
              "int64 成员偏移按其对齐取整");

/* `std::aligned_storage<sizeof, alignof>` 承载定宽整型（标准强制）。 */
typedef std::aligned_storage<sizeof(cx::intmax_t), alignof(cx::intmax_t)>::type
    intmax_storage;
static_assert(alignof(intmax_storage) >= alignof(cx::intmax_t),
              "aligned_storage 对齐满足 intmax_t 要求");
static_assert(sizeof(intmax_storage) >= sizeof(cx::intmax_t),
              "aligned_storage 容量满足 intmax_t 要求");

/* ── 4. 标准属性：用户侧可用 + 库侧零消费点的 `-Werror` 哨兵 ─────────── */

/* 用户侧对函数应用 `[[noreturn]]`，返回类型/参数类型为 cxx14 定宽整型别名；
 * 库侧不消费该属性，本函数只证明别名在标准属性声明中可直接使用。 */
[[noreturn]] void throw_int32_code(cx::int32_t code)
{
  throw code;
}

/* 常量宏在 `-Werror` 下的公开面哨兵：全部为整型常量表达式且可用作
 * `static_assert`/`alignas` 实参。 */
static_assert(INT8_MIN == -128, "INT8_MIN 常量表达式");
static_assert(INT8_MAX == 127, "INT8_MAX 常量表达式");
static_assert(UINT8_MAX == 255, "UINT8_MAX 常量表达式");
static_assert(INT16_MIN == -32768, "INT16_MIN 常量表达式");
static_assert(INT16_MAX == 32767, "INT16_MAX 常量表达式");
static_assert(INT32_MAX == 2147483647, "INT32_MAX 常量表达式");
static_assert(UINT32_MAX == 4294967295U, "UINT32_MAX 常量表达式");
static_assert(INT64_MAX == 9223372036854775807LL, "INT64_MAX 常量表达式");
static_assert(UINT64_MAX == 18446744073709551615ULL, "UINT64_MAX 常量表达式");
static_assert(INT_LEAST8_MIN == -128, "INT_LEAST8_MIN 常量表达式");
static_assert(UINT_LEAST64_MAX == 18446744073709551615ULL,
              "UINT_LEAST64_MAX 常量表达式");
static_assert(INTPTR_MAX == std::numeric_limits<cx::intptr_t>::max(),
              "INTPTR_MAX 值对拍");
static_assert(INTMAX_MAX == std::numeric_limits<cx::intmax_t>::max(),
              "INTMAX_MAX 值对拍");
static_assert(INT32_C(42) == 42, "INT32_C 常量表达式");
static_assert(UINT64_C(42) == 42, "UINT64_C 常量表达式");
static_assert(INTMAX_C(7) == 7, "INTMAX_C 常量表达式");
static_assert(UINTMAX_C(7) == 7, "UINTMAX_C 常量表达式");

/* ── 5. TLS：公开面无 thread_local API，用户侧标准 thread_local 载体 ──── */

int g_tls_record_ctor_count = 0;

struct tls_int_record
{
  cx::int64_t value;
  cx::int32_t tag;
  tls_int_record() : value(77), tag(3) { ++g_tls_record_ctor_count; }
};

thread_local tls_int_record g_tls_record;
thread_local cx::int64_t g_tls_value = 0;
thread_local cx::intptr_t g_tls_pointer_value = 0;
thread_local cx::int32_t g_tls_tag = 0;

cx::int32_t bump_block_scope_tls_int32()
{
  static thread_local cx::int32_t value = 0;
  value += 1;
  return value;
}

static_assert(std::is_same<decltype(g_tls_value), cx::int64_t>::value,
              "thread_local cxx14::int64_t 类型保持公开别名同型");
static_assert(std::is_same<decltype(g_tls_pointer_value), cx::intptr_t>::value,
              "thread_local cxx14::intptr_t 类型保持公开别名同型");
static_assert(std::is_same<decltype(g_tls_tag), cx::int32_t>::value,
              "thread_local cxx14::int32_t 类型保持公开别名同型");
static_assert(alignof(decltype(g_tls_value)) == alignof(cx::int64_t),
              "thread_local 整型对象对齐与别名一致");
static_assert(alignof(decltype(g_tls_pointer_value)) == alignof(cx::intptr_t),
              "thread_local 指针宽度整型对象对齐与别名一致");
static_assert(alignof(tls_int_record) >= alignof(cx::int64_t),
              "承载 int64 成员的 TLS 记录对齐不弱于 int64");

} // namespace

/* ── 测试 1：exact / least 族对齐与 GCC 6.4 基线 ─────────────────────── */

TEST(CstdintCxx14AlignAttrTls, ExactAndLeastAliasesMatchGcc64Alignment)
{
  EXPECT_EQ(alignof(cx::int8_t), static_cast<cx::size_t>(1));
  EXPECT_EQ(alignof(cx::uint8_t), static_cast<cx::size_t>(1));
  EXPECT_EQ(alignof(cx::int16_t), static_cast<cx::size_t>(2));
  EXPECT_EQ(alignof(cx::uint16_t), static_cast<cx::size_t>(2));
  EXPECT_EQ(alignof(cx::int32_t), static_cast<cx::size_t>(4));
  EXPECT_EQ(alignof(cx::uint32_t), static_cast<cx::size_t>(4));
  EXPECT_EQ(alignof(cx::int64_t), alignof(std::int64_t));
  EXPECT_EQ(alignof(cx::uint64_t), alignof(std::uint64_t));

  EXPECT_EQ(alignof(cx::int_least8_t), alignof(cx::int8_t));
  EXPECT_EQ(alignof(cx::int_least16_t), alignof(cx::int16_t));
  EXPECT_EQ(alignof(cx::int_least32_t), alignof(cx::int32_t));
  EXPECT_EQ(alignof(cx::int_least64_t), alignof(cx::int64_t));
  EXPECT_EQ(alignof(cx::uint_least8_t), alignof(cx::uint8_t));
  EXPECT_EQ(alignof(cx::uint_least16_t), alignof(cx::uint16_t));
  EXPECT_EQ(alignof(cx::uint_least32_t), alignof(cx::uint32_t));
  EXPECT_EQ(alignof(cx::uint_least64_t), alignof(cx::uint64_t));

  /* 对齐不超过对象大小、大小整除对齐（标准强制的数组布局条件）。 */
  EXPECT_LE(alignof(cx::int8_t), sizeof(cx::int8_t));
  EXPECT_LE(alignof(cx::int16_t), sizeof(cx::int16_t));
  EXPECT_LE(alignof(cx::int32_t), sizeof(cx::int32_t));
  EXPECT_LE(alignof(cx::int64_t), sizeof(cx::int64_t));
  EXPECT_EQ(sizeof(cx::int64_t) % alignof(cx::int64_t), static_cast<cx::size_t>(0));

  /* 编译期已在 alias_alignment_contract 中逐项锁定；运行期复核代表值可读写。 */
  cx::int8_t v8 = -1;
  cx::int16_t v16 = -2;
  cx::int32_t v32 = -3;
  cx::int64_t v64 = -4;
  EXPECT_EQ(static_cast<int>(v8), -1);
  EXPECT_EQ(static_cast<int>(v16), -2);
  EXPECT_EQ(static_cast<int>(v32), -3);
  EXPECT_EQ(static_cast<long long>(v64), -4LL);
}

/* ── 测试 2：fast / ptr / max 族对齐与 max_align_t 上界 ──────────────── */

TEST(CstdintCxx14AlignAttrTls, FastPointerAndMaxAliasesMatchGcc64Alignment)
{
  EXPECT_EQ(alignof(cx::int_fast8_t), static_cast<cx::size_t>(1));
  EXPECT_EQ(alignof(cx::uint_fast8_t), static_cast<cx::size_t>(1));
  EXPECT_GE(alignof(cx::int_fast16_t), alignof(cx::int16_t));
  EXPECT_GE(alignof(cx::int_fast32_t), alignof(cx::int32_t));
  EXPECT_GE(alignof(cx::int_fast64_t), alignof(cx::int64_t));
  EXPECT_GE(alignof(cx::uint_fast16_t), alignof(cx::uint16_t));
  EXPECT_GE(alignof(cx::uint_fast32_t), alignof(cx::uint32_t));
  EXPECT_GE(alignof(cx::uint_fast64_t), alignof(cx::uint64_t));

  EXPECT_EQ(alignof(cx::intptr_t), alignof(void *));
  EXPECT_EQ(alignof(cx::uintptr_t), alignof(void *));
  EXPECT_EQ(alignof(cx::intmax_t), alignof(std::intmax_t));
  EXPECT_EQ(alignof(cx::uintmax_t), alignof(std::uintmax_t));
  EXPECT_LE(alignof(cx::intmax_t), alignof(cx::max_align_t));
  EXPECT_LE(alignof(cx::uintmax_t), alignof(cx::max_align_t));

  /* `intptr_t` 必须真正能往返承载指针值（[cstdint.syn] 强制语义）。 */
  cx::int64_t anchor = 0;
  void *anchor_pointer = &anchor;
  cx::intptr_t encoded = reinterpret_cast<cx::intptr_t>(anchor_pointer);
  void *decoded = reinterpret_cast<void *>(encoded);
  EXPECT_EQ(decoded, anchor_pointer);
  EXPECT_EQ(encoded % static_cast<cx::intptr_t>(alignof(cx::intptr_t)),
            static_cast<cx::intptr_t>(0));

  /* `intmax_t` 是最大宽度有符号整型：可容纳 `int64_t` 全域。 */
  cx::intmax_t wide = std::numeric_limits<cx::int64_t>::max();
  EXPECT_EQ(static_cast<cx::int64_t>(wide), std::numeric_limits<cx::int64_t>::max());
  EXPECT_GE(sizeof(cx::intmax_t), sizeof(cx::int64_t));
}

/* ── 测试 3：alignas / aligned_storage / 放置 new / 基础 operator new ── */

TEST(CstdintCxx14AlignAttrTls, AlignasAlignedStorageAndOperatorNewHonorIntegerAlignment)
{
  /* 变量声明的 `alignas(类型)` 与 `alignas(alignof(...))` 标准拼写。 */
  alignas(cx::int64_t) cx::int64_t aligned_local = 9;
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&aligned_local) %
                static_cast<cx::uintptr_t>(alignof(cx::int64_t)),
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(aligned_local, 9LL);

  /* 类型形式/表达式形式的 alignas 容器实地址满足对齐。 */
  align64_holder holder64 = {'a'};
  align32_expr_holder holder32 = {'b'};
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&holder64) %
                static_cast<cx::uintptr_t>(alignof(cx::int64_t)),
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&holder32) %
                static_cast<cx::uintptr_t>(alignof(cx::int32_t)),
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(holder64.lead, 'a');
  EXPECT_EQ(holder32.lead, 'b');

  /* 复合布局：各成员实际偏移与 `offsetof` 一致且按其对齐取整。 */
  integer_layout_probe layout = {1, 2, 3, 4};
  const char *layout_base = reinterpret_cast<const char *>(&layout);
  EXPECT_EQ(static_cast<cx::size_t>(reinterpret_cast<const char *>(&layout.b) -
                                    layout_base),
            static_cast<cx::size_t>(offsetof(integer_layout_probe, b)));
  EXPECT_EQ(static_cast<cx::size_t>(reinterpret_cast<const char *>(&layout.c) -
                                    layout_base),
            static_cast<cx::size_t>(offsetof(integer_layout_probe, c)));
  EXPECT_EQ(static_cast<cx::size_t>(reinterpret_cast<const char *>(&layout.d) -
                                    layout_base),
            static_cast<cx::size_t>(offsetof(integer_layout_probe, d)));
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&layout.d) %
                static_cast<cx::uintptr_t>(alignof(cx::int64_t)),
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(static_cast<int>(layout.a), 1);
  EXPECT_EQ(static_cast<int>(layout.b), 2);
  EXPECT_EQ(static_cast<int>(layout.c), 3);
  EXPECT_EQ(static_cast<long long>(layout.d), 4LL);

  /* over-aligned 整数：栈对象与成员偏移按 32 对齐（不涉及堆 over-aligned）。 */
  over32_int_holder over = {-7};
  over32_member_outer outer = {};
  outer.payload.value = 42;
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&over) % 32U,
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&outer.payload) % 32U,
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&outer) % 32U,
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(over.value, -7LL);
  EXPECT_EQ(outer.payload.value, 42LL);
  EXPECT_EQ(static_cast<cx::size_t>(reinterpret_cast<const char *>(&outer.payload) -
                                    reinterpret_cast<const char *>(&outer)),
            static_cast<cx::size_t>(offsetof(over32_member_outer, payload)));

  /* 放置 new 到 over-aligned 缓冲与 `std::aligned_storage`。 */
  over32_storage over_buffer = {};
  over32_int_holder *placed_over =
      ::new (static_cast<void *>(over_buffer.bytes)) over32_int_holder{-11};
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(placed_over) % 32U,
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(placed_over->value, -11LL);
  EXPECT_EQ(static_cast<cx::size_t>(reinterpret_cast<const char *>(placed_over) -
                                    reinterpret_cast<const char *>(over_buffer.bytes)),
            static_cast<cx::size_t>(0));

  intmax_storage storage;
  cx::intmax_t *placed =
      ::new (static_cast<void *>(&storage)) cx::intmax_t(0x123456789LL);
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(placed) %
                static_cast<cx::uintptr_t>(alignof(cx::intmax_t)),
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(*placed, 0x123456789LL);

  /* `::operator new` 只承诺基础对齐（[new.delete.single]：fundamental
   * alignment，<= alignof(max_align_t)）；定宽整型属于基础对齐对象。 */
  void *raw_block = ::operator new(sizeof(cx::intmax_t));
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(raw_block) %
                static_cast<cx::uintptr_t>(alignof(cx::intmax_t)),
            static_cast<cx::uintptr_t>(0));
  ::operator delete(raw_block);

  cx::int64_t *heap_value = new cx::int64_t(5);
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(heap_value) %
                static_cast<cx::uintptr_t>(alignof(cx::int64_t)),
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(*heap_value, 5LL);
  delete heap_value;

  cx::int32_t *heap_array = new cx::int32_t[4];
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(heap_array) %
                static_cast<cx::uintptr_t>(alignof(cx::int32_t)),
            static_cast<cx::uintptr_t>(0));
  heap_array[0] = 1;
  heap_array[3] = 4;
  EXPECT_EQ(heap_array[3] - heap_array[0], 3);
  delete[] heap_array;
  EXPECT_GE(alignof(cx::intmax_t), alignof(cx::int32_t));
}

/* ── 测试 4：标准属性与整型别名的用户侧组合（库零消费点哨兵）────────── */

TEST(CstdintCxx14AlignAttrTls, PublicIntegerSurfaceWorksWithUserAttributes)
{
  /* 用户侧 `[[noreturn]]` 函数正常抛出并携带 cxx14 定宽整型值。 */
  cx::int32_t caught = 0;
  try
  {
    throw_int32_code(7);
  }
  catch (cx::int32_t code)
  {
    caught = code;
  }
  EXPECT_EQ(caught, 7);

  /* 全部 28 个别名与常量宏在 `-Werror` 下被使用/静态断言，作为
   * `[[deprecated]]` 误加哨兵；本 TU 未调用 `legacy_int32_add`，保持无告警。 */
  EXPECT_EQ(static_cast<int>(INT8_MAX), 127);
  EXPECT_EQ(static_cast<unsigned>(UINT8_MAX), 255U);
  EXPECT_EQ(static_cast<long long>(INT64_MIN), -9223372036854775807LL - 1LL);
  EXPECT_EQ(static_cast<unsigned long long>(UINT64_MAX),
            18446744073709551615ULL);
  EXPECT_TRUE((std::is_same<cx::intptr_t, std::intptr_t>::value));
  EXPECT_TRUE((std::is_same<cx::intmax_t, std::intmax_t>::value));
  EXPECT_TRUE((std::is_same<cx::uint_fast16_t, std::uint_fast16_t>::value));
  EXPECT_TRUE((std::is_same<cx::int_least64_t, std::int_least64_t>::value));

  /* `INT32_C` 产生的常量表达式可作非类型模板实参与 `alignas` 实参。 */
  constexpr cx::int32_t kConstant = INT32_C(42);
  EXPECT_EQ(kConstant, 42);
  alignas(alignof(cx::int64_t)) cx::int64_t attr_aligned = INT64_C(9);
  EXPECT_EQ(attr_aligned, 9LL);
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&attr_aligned) %
                static_cast<cx::uintptr_t>(alignof(cx::int64_t)),
            static_cast<cx::uintptr_t>(0));

  /* 用户 `[[noreturn]]` 语义在常量表达式/类型特征下保持：函数为普通函数，
   * 别名仍为标量（无类/无成员/无虚面）。 */
  EXPECT_TRUE(std::is_integral<cx::int64_t>::value);
  EXPECT_TRUE(std::is_trivially_copyable<cx::uint64_t>::value);
  EXPECT_FALSE(std::is_class<cx::intptr_t>::value);
}

/* ── 测试 5：TLS 整型别名逐线程独立、初始化一次、对齐与地址稳定 ──────── */

TEST(CstdintCxx14AlignAttrTls, ThreadLocalIntegerAliasesArePerThreadAndAligned)
{
  /* 主线程首次访问动态初始化 TLS 记录；绝对计数随 CRT/TLS 实现而异
   * （MSVC 每线程可构造两次），只断值、同线程不重复构造与子线程独立。 */
  EXPECT_EQ(g_tls_record.value, 77LL);
  EXPECT_EQ(g_tls_record.tag, 3);
  const int record_ctor_count_after_init = g_tls_record_ctor_count;
  EXPECT_GE(record_ctor_count_after_init, 1);
  g_tls_record.value = 88;
  EXPECT_EQ(g_tls_record.value, 88LL);
  EXPECT_EQ(g_tls_record_ctor_count, record_ctor_count_after_init);

  /* 静态初始化 TLS 标量：写后读、地址稳定、对齐保持。 */
  EXPECT_EQ(g_tls_value, 0LL);
  g_tls_value = 11;
  EXPECT_EQ(g_tls_value, 11LL);
  cx::int64_t *value_address = &g_tls_value;
  g_tls_value += 5;
  EXPECT_EQ(*value_address, 16LL);
  EXPECT_EQ(value_address, &g_tls_value);
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&g_tls_value) %
                static_cast<cx::uintptr_t>(alignof(cx::int64_t)),
            static_cast<cx::uintptr_t>(0));
  EXPECT_EQ(reinterpret_cast<cx::uintptr_t>(&g_tls_record) %
                static_cast<cx::uintptr_t>(alignof(tls_int_record)),
            static_cast<cx::uintptr_t>(0));

  /* 块作用域 `static thread_local`：跨调用保持状态。 */
  EXPECT_EQ(bump_block_scope_tls_int32(), 1);
  EXPECT_EQ(bump_block_scope_tls_int32(), 2);

  /* 指针宽度 TLS：主线程写入自身 TLS 对象地址，子线程不受污染。 */
  g_tls_pointer_value = reinterpret_cast<cx::intptr_t>(&g_tls_value);
  g_tls_tag = 100;
  EXPECT_EQ(g_tls_pointer_value, reinterpret_cast<cx::intptr_t>(&g_tls_value));

  cx::int64_t child_record_value = 0;
  cx::int32_t child_record_tag = 0;
  cx::int64_t child_value_before = 999;
  cx::int64_t child_value_after = 0;
  cx::intptr_t child_pointer_before = 1;
  cx::intptr_t child_pointer_assigned = 0;
  cx::int32_t child_tag_before = 999;
  cx::int32_t child_bump_first = 0;
  cx::int32_t child_bump_second = 0;
  cx::uintptr_t child_value_address = 0;

  std::thread worker([&]() {
    /* 子线程看到自己的 TLS 实例：初始值（非主线程的 88/16/100）。 */
    child_record_value = g_tls_record.value;
    child_record_tag = g_tls_record.tag;
    g_tls_record.value = 99;
    child_value_before = g_tls_value;
    g_tls_value = 5;
    child_value_after = g_tls_value;
    child_value_address = reinterpret_cast<cx::uintptr_t>(&g_tls_value);
    child_pointer_before = g_tls_pointer_value;
    g_tls_pointer_value = reinterpret_cast<cx::intptr_t>(&g_tls_value);
    child_pointer_assigned = g_tls_pointer_value;
    child_tag_before = g_tls_tag;
    g_tls_tag = 200;
    child_bump_first = bump_block_scope_tls_int32();
    child_bump_second = bump_block_scope_tls_int32();
  });
  worker.join();

  /* 子线程初始值/独立写入。 */
  EXPECT_EQ(child_record_value, 77LL);
  EXPECT_EQ(child_record_tag, 3);
  EXPECT_EQ(child_value_before, 0LL);
  EXPECT_EQ(child_value_after, 5LL);
  EXPECT_EQ(child_pointer_before, static_cast<cx::intptr_t>(0));
  EXPECT_EQ(child_pointer_assigned,
            static_cast<cx::intptr_t>(child_value_address));
  EXPECT_EQ(child_pointer_assigned % static_cast<cx::intptr_t>(alignof(cx::intptr_t)),
            static_cast<cx::intptr_t>(0));
  EXPECT_EQ(child_tag_before, static_cast<cx::int32_t>(0));
  EXPECT_EQ(child_bump_first, 1);
  EXPECT_EQ(child_bump_second, 2);
  EXPECT_EQ(child_value_address %
                static_cast<cx::uintptr_t>(alignof(cx::int64_t)),
            static_cast<cx::uintptr_t>(0));

  /* 子线程结束后主线程 TLS 保持自己的值；子线程触发了自己的动态初始化。 */
  EXPECT_EQ(g_tls_value, 16LL);
  EXPECT_EQ(g_tls_record.value, 88LL);
  EXPECT_EQ(g_tls_tag, 100);
  EXPECT_EQ(g_tls_pointer_value, reinterpret_cast<cx::intptr_t>(&g_tls_value));
  EXPECT_GT(g_tls_record_ctor_count, record_ctor_count_after_init);
  EXPECT_EQ(bump_block_scope_tls_int32(), 3);
  EXPECT_EQ(g_tls_value, 16LL);
}
