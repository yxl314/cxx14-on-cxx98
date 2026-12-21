# 1.1.6 atomic 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | atomic（公开头 1 个 `include/cxx14/atomic/atomic.hpp`；支撑层 `include/cxx14/detail/atomic/` 2 个头只读审计；本轮改 `atomic.hpp`（2764 行，+32/−22），并新增 C++14 测试 TU 与本报告） |
| 任务 | `task-118`（owner worker-7，1.1.6 审查线程池） |
| 参考 | C++14 N4140 [atomics.types.generic]/[atomics.types.operations]/[atomics.flag]/[atomics.order]；GCC 6.4 `third_party/gcc-6.4/include/c++/6/atomic:70,191,336,525-772`、`bits/atomic_base.h:256,573-577,587`；libstdc++ 15（`g++ -std=c++14`）与 libc++ 21 源码对照；`docs/test-contract/atomic.md` §1（A1/A2/A13/A16/B1/B2/C1/C7/D1–D5） |
| 结论 | **P0 = 1**（A-ATOMIC-1.1.6-001，已修复并测试锁定）；P1-B 新增 B-1（C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空）；既有 B1/B2/B3/B4、D1–D5 边界延续（未改）；P2：新 TU、契约文档计数与 constexpr 条目滞后登记、本报告 |
| 测试 | 新增 `tests/cxx14/atomic/atomic_cxx14_constexpr_test.cpp`（1 TU / 2 TEST / 39 `static_assert`）；`tests/cxx14/atomic/` 合计 3 TU / 11 TEST；`tests/unit/atomic/` 13 TU / 72 TEST 未改动；`tests/negative/atomic/` 16 条未改动 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 2/2 PASS（两编译器，0 告警）；3 个 cxx14 TU 合并 11/11 PASS（两编译器）；既有 2 个 cxx14 TU 9/9 PASS（两编译器）；C++98 13 TU / 72 TEST 全 PASS；负向 16/16 PASS；106 项返回类型对拍 OK；constexpr 探针修复前后对照；契约/purity/include/license/layer/platform 门禁全 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（g++ 15.2.0 / clang++ 22.1.2，clang 默认使用 libstdc++ 15）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机编译运行；MSVC 与多机数据不在本轮 worker 范围。本轮结论只基于本机真实执行的命令；1.1.5 报告中的旧机/多平台数据不在本轮复测范围。独立构建/编译路径 `/tmp/cxx14-116-worker7/`，未触碰、未并发跑全量 `build-1.1.6`。

## 1. 审计口径与范围

- 审计对象：
  - 公开头 1 个：`include/cxx14/atomic/atomic.hpp`（修改前 2754 行、修改后 2764 行；C++98 移植体，含 `CXX14_ATOMIC_BASE<T>` 整型/指针兼容基类、`atomic<bool>`、`atomic<T*>`、12 个整型特化、43 个别名、自由函数、`atomic_futex`/`refcount_ops` 接入）。
  - 支撑层 2 个：`include/cxx14/detail/atomic/atomic_futex.hpp`（362 行）、`atomic_futex_platform.hpp`（68 行）；只读审计，本轮未改。
  - 后端/平台头（`include/cxx14/detail/platform/compiler/atomic_backend.hpp`、`atomic_raw.hpp`、`msvc_atomic.hpp`）属共享平台层（umbrella-version 写域），本轮只读引用、未改。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准要求 `constexpr`（或实现本可常量求值）却缺失/被静默去掉；标准无 `constexpr` 而实现多标；`auto`/尾置返回类型使公开返回类型与标准/GCC 6.4 不一致；返回类型被简化/改变但不影响 ABI 或语义。
  - **P1-B**：标准无 `constexpr` 或依赖标准档位/宿主扩展行为，需登记边界。
  - **P2**：文档（契约/报告）与测试缺口。
- 标准与参考实现基线：
  - **N4140 [atomics.types.generic]/3**：`atomic<T>` 的每个特化须有 `constexpr` 值构造（`constexpr atomic(T) noexcept`；整型特化 `constexpr atomic(_integral_) noexcept`；指针特化 `constexpr atomic(T*) noexcept`）。默认构造在 C++14 **不是** `constexpr`（`atomic() noexcept = default`；未初始化语义由 `atomic_init`/`ATOMIC_VAR_INIT` 承担，本库按 A11/D 契约改为值初始化，见 §4）。
  - **N4140 [atomics.flag]**：`atomic_flag()` 无 `constexpr` 值构造；初始化宏 `ATOMIC_FLAG_INIT` 与 `atomic_flag(bool)` 属本库 D 类边界（B1/D3），不构成本轮 constexpr P0。
  - **N4140 [atomics.types.operations]/[atomics.order]**：成员 `load/store/exchange/compare_exchange_*/fetch_*/operator++/--/+=/...` 与自由函数在 C++14 均非 `constexpr`；本库保持不加（无多标）。
  - **GCC 6.4**：`third_party/gcc-6.4/include/c++/6/atomic:70`（`atomic<bool>`）、`:191`（泛型主模板）、`:336`（`atomic<T*>`）、`:525,544,563,582,601,620,639,658,677,696,715,734,753,772`（14 个整型特化：本库 12 个 + 未提供的 `char16_t/char32_t`）值构造均为 `constexpr atomic(...) noexcept`；默认构造 `atomic() noexcept = default` 非 constexpr。`bits/atomic_base.h:256`（整型基类值构造）、`:587`（指针基类值构造）为 `constexpr`；`:573-574`/`:576-577` `__atomic_base<_PTp*>::_M_type_size` 为 `constexpr`（`const` 与 `const volatile` 两载，私有）。`atomic_flag(bool)` 为私有 `constexpr`（供 `ATOMIC_FLAG_INIT` 宏）。
  - **libstdc++ 15 / libc++ 21**：C++14 模式下 constexpr 面与 N4140 一致（仅值构造；默认构造非 constexpr；成员/自由函数非 constexpr；`std::atomic<T>::value_type` 等不变）。
- 属性族基线：1.1.6 共享平台宏 `CXX14_DETAIL_CONSTEXPR`（`include/cxx14/detail/platform/compiler/constexpr_spec.hpp`）：C++14+ 展开为 `constexpr`，C++98/C++11 档为空；`atomic.hpp` 原已 include `noexcept_spec.hpp`（间接带入 `constexpr_spec.hpp`），本轮显式补 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`（`atomic.hpp:35`）以表明直接消费，未改共享平台头。
- 修改前现状：`atomic.hpp` 全文 **0 处 `constexpr` 代码标注**（`grep -c constexpr` = 4，全部为 C++98 词汇映射注释，如 `:68`、`:85`、`:1551` 区域）；`CXX14_DETAIL_NOEXCEPT` 212 处（210 函数声明 + 2 映射注释，1.1.5 口径）保持不动；`auto`/`decltype`/尾置返回类型 0 处。

## 2. 规范清单与 API 矩阵

### 2.1 值构造（本轮 P0 面，`include/cxx14/atomic/atomic.hpp`，2764 行）

| 接口（修改后行号） | C++14 标准 / GCC 6.4 形式 | 修改前 | 修改后 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|
| `CXX14_ATOMIC_BASE<整型>(__int_type)`（`:1309`，内部基类） | GCC 6.4 `bits/atomic_base.h:256` `constexpr __atomic_base(__int_type) noexcept` | `inline ... : _M_i(__i) {}` | `CXX14_DETAIL_CONSTEXPR inline ... CXX14_DETAIL_NOEXCEPT : _M_i (__i) { }` | 无返回；支撑 12 整型特化 literal/常量求值 | **P0-1 已修** |
| `CXX14_ATOMIC_BASE<T*>(__pointer_type)`（`:1573`，内部基类） | GCC 6.4 `bits/atomic_base.h:587` `constexpr __atomic_base(__pointer_type) noexcept` | `inline ... : _M_p(__p) {}` | `CXX14_DETAIL_CONSTEXPR inline ... CXX14_DETAIL_NOEXCEPT : _M_p (__p) { }` | 无返回；支撑 `atomic<T*>` | **P0-1 已修** |
| `atomic<bool>(bool)`（`:1743`） | `constexpr atomic(bool) noexcept`（GCC 6.4 `atomic:70`） | `inline atomic(bool __i) CXX14_DETAIL_NOEXCEPT : _M_base(__i) {}` | `CXX14_DETAIL_CONSTEXPR inline atomic(bool __i) CXX14_DETAIL_NOEXCEPT : _M_base(__i) { }` | 无返回 | **P0-1 已修** |
| `atomic<T*>(__pointer_type)`（`:1833`） | `constexpr atomic(T*) noexcept`（GCC 6.4 `atomic:336`） | `inline atomic(__pointer_type __p) ... : _M_b(__p) {}` | `CXX14_DETAIL_CONSTEXPR inline ... : _M_b (__p) { }` | 无返回 | **P0-1 已修** |
| 12 个整型特化 `atomic(__integral_type)`（`:1984,2015,2046,2077,2108,2139,2170,2201,2232,2265,2297,2328`；`char/signed char/unsigned char/short/unsigned short/int/unsigned int/long/unsigned long/long long/unsigned long long/wchar_t`） | `constexpr atomic(_integral_) noexcept`（GCC 6.4 `atomic:525-772`，14 载含 char16/32） | `inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) {}` | `CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }` | 无返回 | **P0-1 已修** |
| 私有 `_M_type_size(ptrdiff_t) const`（`:1553-1554`，指针基类） | GCC 6.4 `bits/atomic_base.h:573-577` `constexpr`（`const` + `const volatile` 两载，私有） | `ptrdiff_t _M_type_size(ptrdiff_t __d) const { enum {...}; return __d * sizeof(_PTp); }` | `CXX14_DETAIL_CONSTEXPR ptrdiff_t _M_type_size(ptrdiff_t __d) const { enum {...}; return __d * sizeof(_PTp); }` | 返回 `ptrdiff_t`；仅内部使用 | **P0-1 已修（GCC 对齐）** |

- 说明：本库 `CXX14_ATOMIC_BASE<T*>::_M_type_size` 仅保留 `const` 单载（无 GCC 的 `const volatile` 重载）；volatile 指针成员与自由函数按 1.1.1 设计去 cv 后转调非 volatile 成员，`_M_type_size` 在非 volatile `this` 上调用，故无需新增 volatile 重载，保持既有形态。其函数体内局部 `enum` 用于 C++98 的静态断言（负向 `neg_void_pointer_arithmetic_rejected.cpp` 依赖），在 C++14 是合法的常量表达式扩展，故 `CXX14_DETAIL_CONSTEXPR` 在 C++14+ 可正常求值。
- 其余构造形态（`atomic<T>()` 默认构造、`atomic_flag()`；拷贝/move 私有封印或私有构造）在 C++14 **不要求** `constexpr`，保持不加，无多标：`atomic<bool>`/`atomic<T*>`/整型特化默认构造为 `: _M_i() { }`/`: _M_p() { }`/`: _M_base() { }`（值初始化，A11/B1 约定）；`atomic_flag()` 为 clear 语义（A16/B2 约定）；`CXX14_ATOMIC_BASE` 的拷贝/赋值私有封印保持不变。

### 2.2 其余 API 的 constexpr 面（保持非 constexpr，无多标）

| 接口家族（行号区间） | C++14 标准 / GCC 6.4 | 当前实现 | 结论 |
|---|---|---|---|
| `atomic_flag::test_and_set/clear` 及 volatile 重载（`:1249-1262`）、自由函数（`:1193-1214`） | 非 constexpr | 保持非 constexpr | 一致（不标） |
| `atomic<bool>` 成员（`:1725-1812`）：`load/store/exchange/CAS/is_lock_free/operator=`/转换 | 非 constexpr | 保持非 constexpr | 一致（不标） |
| `atomic<T>` 泛型主模板（`:1147`，仅声明） | 标准对 trivially-copyable 泛型有特化；本库 C 类只声明不定义（A12/C） | 未改动 | 既有 C 边界 |
| 整型基类/指针基类成员与算符（`:1267-1722`） | 非 constexpr | 保持非 constexpr（仅 `noexcept`） | 一致（不标） |
| `atomic<T*>` 成员与指针算术（`:1814-1965`） | 非 constexpr | 保持非 constexpr | 一致（不标） |
| 12 个整型特化成员/算符（`:1967-2338`） | 非 constexpr | 保持非 constexpr | 一致（不标） |
| 别名（`:2340-2424`）、自由函数（`:2426-2587`）、`detail::refcount_ops`/`atomic_ref_*`（`:2595+`）、`atomic_futex`/`atomic_contract` 接入 | 非 std 或非 constexpr | 保持原样 | 无 constexpr 要求 |
| `detail/atomic/atomic_futex.hpp`（362 行）、`atomic_futex_platform.hpp`（68 行） | 非 std 内部设施；GCC 6.4 `bits/atomic_futex.h` 无 constexpr | `grep constexpr`/`auto`/`decltype` 均 0 | 一致（不改） |
| `char16_t/char32_t` 特化与别名（C7）、`memory_order`/`_explicit`/`*_fence`/`kill_dependency`（C1/C2/C3/C4/C5）、D 类初始化族（D1–D5） | 标准有；本库契约 C/D 不提供 | 未改动；负向 16 条锁定 | 既有 C/D 边界 |

### 2.3 `auto` / 尾置返回类型 / 返回类型对拍

- 全文检索：`include/cxx14/atomic/atomic.hpp` 与 `include/cxx14/detail/atomic/*.hpp` 中 `\bauto\b`、`\bdecltype\b` **0 处**；无尾置返回类型（`grep` 命中的 `->` 均为 `const_cast<...*>(this)->member` 的成员访问，非返回类型声明）。公开返回类型均为显式声明（`T`/`bool`/`T*`/`void`/`ptrdiff_t`/`size_t` 等），无 `auto` 推导漂移。
- 返回类型对拍探针 `/tmp/cxx14-116-worker7/atomic_ret_probe.cpp`（不入库）：`SAME(label, cxxexpr, stdexpr)` 以 `decltype` + `std::is_same` 逐项比较 `cxx14::atomic` 与 `::std::atomic` 表达式类型，共 **106 条 `static_assert`**：
  - `atomic<int>`：`load/store/exchange/CAS weak/strong/fetch_add/sub/and/or/xor`、`++/--`（前后缀）、`+=/-=/&=/\|=/\^=`、`=`、`operator int`、`is_lock_free`，非 volatile 与 volatile 全档；
  - `atomic<bool>`：同套（含 `operator bool`、`operator=`、CAS/load/store/exchange、is_lock_free、volatile）；
  - `atomic<int*>`：`load/store/exchange/CAS`、`fetch_add/sub`、`++/--`、`+=/-=`、`=`、`operator int*`、`is_lock_free` 非 volatile 与 volatile；自由 `fetch_add/sub`、`load/store`；
  - `atomic_flag`：`test_and_set`/`clear`/自由函数（非 volatile 与 volatile）；
  - 自由函数 `atomic_load/store/exchange/compare_exchange_weak/strong/is_lock_free/fetch_*`（含 volatile 指针重载）；整型抽样 `char/unsigned char/short/long long/unsigned long long`。
  - 结果：g++ 15.2.0 与 clang++ 22.1.2 均编译通过（rc=0），**106/106 SAME**；未发现返回类型或 `noexcept`/volatile 形态漂移。
- 附带确认：`atomic<int> c = 7;` 这类拷贝初始化在 `std::atomic` 与本库均 ill-formed（拷贝构造被删除/私有封印），故测试对 non-explicit 的检验采用 `is_constructible<atomic<T>, T>` 与 `is_convertible<T, atomic<T>>` 两侧对拍（两侧均 `false`）+ 直接初始化/`static_cast` 运行期对拍（见 §5 注）。

## 3. P0 判定与修复

本轮共 **1 项 P0**，编号 `A-ATOMIC-1.1.6-001`（沿用 1.1.5 契约编号风格），已在 `include/cxx14/atomic/atomic.hpp` 修复并由新 TU 锁定。

### 3.1 P0-1 / A-ATOMIC-1.1.6-001：公开 atomic 特化的 `constexpr` 值构造整体缺失

- **缺陷**：修改前 `atomic.hpp` 全文无 `constexpr` 代码标注（仅 4 处注释），所有 14 个公开值构造（`atomic<bool>`、`atomic<T*>`、12 个整型特化）及 2 个公开兼容基类值构造均为普通 `inline` 构造。C++14 [atomics.types.generic]/3 明确要求"Specializations and instantiations of the atomic template shall have ... a `constexpr` value constructor"；GCC 6.4 对应行（`atomic:70/191/336/525-772`、`bits/atomic_base.h:256/587`）均为 `constexpr`。后果：`constexpr cxx14::atomic<int> a(42);` 等无法编译、类型不是 literal type，且与 `std::atomic` 对拍失败。
- **复现证据（修复前后对照，真实执行）**：
  - 修复前：`git show HEAD:include/cxx14/atomic/atomic.hpp` 复制到 `/tmp/cxx14-116-worker7/atomic_before/include/cxx14/atomic/atomic.hpp`（2754 行），以 `-I /tmp/.../atomic_before/include -Iinclude` 覆盖公开头编译 `/tmp/cxx14-116-worker7/atomic_constexpr_probe.cpp`：
    - g++ `-std=c++14`：`error: static assertion failed: cxx14 atomic<int> literal`（同理 `bool`、`int*`）；`error: the type 'const cxx14::atomic<int>' of 'constexpr' variable 'c_int' is not literal`（`c_bool`、`c_ptr` 同）；rc=1；
    - clang++ `-std=c++14`：`error: static assertion failed due to requirement 'std::is_literal_type<cxx14::atomic<int>>::value'`；`error: constexpr variable cannot have non-literal type 'const cxx14::atomic<int>'`；rc=1。
  - 修复后：同一探针（不加覆盖 include）g++/clang++ 编译 rc=0、运行 rc=0（`s_*` 与 `c_*` 的 `load()` 与期望一致）。
- **修复**：
  1. 公开值构造 14 处加 `CXX14_DETAIL_CONSTEXPR`（行号见 §2.1）：`atomic<bool>(bool)` `:1743`、`atomic<T*>(__pointer_type)` `:1833`、12 个整型特化 `:1984/2015/2046/2077/2108/2139/2170/2201/2232/2265/2297/2328`；
  2. 公开兼容基类值构造 2 处加 `CXX14_DETAIL_CONSTEXPR`：`CXX14_ATOMIC_BASE<整型>(__int_type)` `:1309`、`CXX14_ATOMIC_BASE<T*>(__pointer_type)` `:1573`——特化值构造以基类成员初始化，基类构造非 constexpr 会使特化仍非 literal type，故必须同步（与 GCC 6.4 基类 constexpr 一致）；
  3. 指针基类私有 `_M_type_size` 加 `CXX14_DETAIL_CONSTEXPR`（`:1553`），与 GCC 6.4 `atomic_base.h:573-577` 对齐；C++14 下局部 `enum` 静态断言保持可常量求值，C++98/C++11 宏为空，语义/布局/诊断面不变；
  4. 显式补 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`（`:35`）；文件头注释 `:68-69`/`:84-86` 由"`constexpr->inline`"改为"`constexpr->CXX14_DETAIL_CONSTEXPR`（C++14+ 落成 constexpr、C++98/C++11 展开为空）"，并逐处加 1.1.6 依据注释（N4140/GCC 行号）。
- **测试锁定**：新 TU §1/§2（`tests/cxx14/atomic/atomic_cxx14_constexpr_test.cpp`）：
  - 14 个公开特化（12 整型 + `atomic<bool>` + `atomic<int*>`/`atomic<const int*>`/`atomic<long*>`）+ 别名 `atomic_int`/`atomic_llong` 均声明 `constexpr` 对象并与 `constexpr std::atomic<...>` 对偶对象；`static_assert` 逐项断言 `is_literal_type`（16 条直接 + 5 条与 std 对拍）；
  - `static_assert((cxx14::atomic<int>(42), true), ...)` 等 3 条直接常量求值构造表达式；
  - 值构造 `noexcept` 3 条 + 与 std 对拍 5 条；`is_constructible` 3 条 + `is_convertible` 4 条对拍（合计 39 条 `static_assert`）；
  - 运行期 `AtomicCxx14Constexpr.ConstexprObjectsLoadExpectedValues` 对拍 `constexpr` 对象的 `load()` 值与 `std::atomic`/位表示（含 `bool`、`int*`、`const int*`、`long*`）；`ValueConstructionAgreesWithStdAtRuntime` 对拍直接初始化/`static_cast`/隐式转换与 `is_lock_free`。成员操作在 C++14 非 constexpr，本测试不对其做常量求值（未多标）。
- **未多标**：C++14 非 constexpr 的成员/自由函数/默认构造/`atomic_flag`/`_explicit` 系保持非 constexpr 或按既有 C/D 边界不提供；`__cxx14` 契约外接口（`atomic_futex` 等）未改动。

## 4. P1-B 登记

- **新增 B-1（C++11 属性档 constexpr 边界）**：`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 档为空、C++14+ 为 `constexpr`（1.1.6 共享平台约定，与 GCC 6.4 `_GLIBCXX14_CONSTEXPR` 同策略）。C++11 标准 [atomics.types.generic]/3 实际也要求 constexpr 值构造，但本库 1.1.6 统一在 C++14 档承诺；C++11 模式下的 constexpr 退化属属性档位边界（B 类），非本模块可修项；C++98 无 constexpr 语义。C++14 模式测试由 `tests/cxx14/` 注册，C++98 unit/负向继续覆盖 C++98 面。
- **既有 B 边界（1.1.5 延续，未改）**：
  - B1（1.1.5 编号；契约 D1–D4/D3）：D 类初始化族不提供（`atomic_flag(bool)`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT`、`atomic_init`）——负向 `neg_atomic_flag_init_not_provided.cpp`、`neg_atomic_init_not_provided.cpp` 等锁定；
  - B2：单一 `operator T() const volatile` 转换运算符（C++98 单转换函数规则）导致 `T (atomic<T>::*)() const` 成员指针形态不可取得——负向 `neg_conversion_member_pointer_const_form.cpp` 锁定；本轮未改（本库无 `operator T() const` 非 volatile 重载，故 `constexpr` 判别不受影响）；
  - B3/B4（1.1.5 契约）：`is_lock_free` 后端取值与 `ATOMIC_*_LOCK_FREE` 宏随平台（本机 x86-64 全 2）；A23 单一 seq_cst 强序、A23/B 类 memory_order 近似不变；
  - `atomic<T*>::compare_exchange_weak` 与指针基类 volatile weak 委托 strong（weak-as-strong，1.1.5 P2-1 已修，非 constexpr 面），保持。
- **标准未规定 / 契约选择**：`atomic_futex`、`refcount_ops`、`atomic_ref_*`、spinlock 与后端设施无 constexpr/auto 面（非 std API，GCC 6.4 同）；`atomic<T>` 泛型主模板 C 类只声明不定义（A12），故不对其 constexpr 值构造作承诺。

## 5. P2 与测试整改

- **新增** `tests/cxx14/atomic/atomic_cxx14_constexpr_test.cpp`（225 行，GLOB 自动注册，只经公开头 `<cxx14/atomic/atomic.hpp>`，含 39 条 `static_assert` + 2 个 TEST）：
  - 头部版权/SPDX 与 1.1.6 契约声明（`A-ATOMIC-1.1.6-001`、N4140 [atomics.types.generic]/3、C++11 档 B 边界）；纯 `static_assert` + gtest，无宏、无分支、无 `tests/support` 依赖、无 detail include；
  - §1 常量表达式：12 整型特化 + `bool` + 指针（`int*`/`const int*`/`long*`）+ `atomic_int`/`atomic_llong` 别名；`constexpr` 对象与 `constexpr std::atomic` 对偶；literal type 16 条直接 + 5 条对拍、constexpr 构造表达式 3 条、值构造 `noexcept` 3 条 + 与 std 对拍 5 条、`is_constructible` 3 条 + `is_convertible` 4 条对拍（共 39 条 `static_assert`）；
  - §2 运行期对拍：`AtomicCxx14Constexpr.ConstexprObjectsLoadExpectedValues`（constexpr 对象 load 值/位表示、`operator T` 结果）、`AtomicCxx14Constexpr.ValueConstructionAgreesWithStdAtRuntime`（直接初始化/`static_cast`/隐式转换语义与 `is_lock_free`）；
  - 自检式：所有常量表达式断言经 `static_assert` 真实求值，避免"声明了 constexpr 却未被常量求值"漏检。
- **既有测试未改、未弱化、未跳过**：
  - `tests/cxx14/atomic/atomic_cxx14_noexcept_test.cpp`（4 TEST / 155 条可执行 `static_assert`，源文件 156 处含 `:16` 注释，1.1.5）与 `atomic_cxx14_traits_test.cpp`（5 TEST / 139 条可执行 `static_assert`，源文件 141 处含 `:45`/`:65` 注释）原样通过（两编译器 9/9）；
  - `tests/unit/atomic/` 13 TU / 72 TEST 原样通过（C++98）；
  - `tests/negative/atomic/` 16 条原样通过（未改任何负向文件）。
- **注（non-explicit 检验口径）**：`atomic<int> c = 7;` 拷贝初始化因拷贝构造被删/私有封印，在 `std::atomic` 与本库均 ill-formed；`std::is_convertible<int, atomic<int>>` 两侧均为 `false`（C++14 拷贝初始化需要可访问拷贝构造）。故 non-explicit 性以 `is_constructible<atomic<T>, T>`（true）+ `is_convertible` 两侧一致 + 直接初始化/`static_cast` 运行期对拍表达；未改动头文件构造声明形态（本库值构造本就无 `explicit`，与 GCC 6.4 一致）。
- **P2 登记（契约文档滞后，已由 worker-7 task-124 同步）**：
  - `docs/test-contract/atomic.md` 原记 `:10` 公开头 2174 行、`:13`/`:15` `tests/unit/atomic/` 8 个 TU / 44 个 TEST、`:223` 44 TEST、`:227` `ctest -L cxx14_module_atomic 14/14 PASS`（旧口径），且未收录 `tests/cxx14/atomic/` 3 TU / 11 TEST 与 1.1.6 `constexpr` 值构造条目；现契约已同步为 2764 行、13 TU / 72 TEST、3 TU / 11 TEST、负向 16 条、契约 47 行（A 24 / B 9 / C 9 / D 5），`1.1.6 变更` 行登记 `A-ATOMIC-1.1.6-001`（`constexpr` 值构造），`check_contract_refs` PASS（A/B 26 行、标记 56 个/13 文件）；
  - 该文件不在本任务写域（`docs/验证/1.1.6/atomic.md` 之外），由 worker-7 task-124 契约同步落实；本报告仅登记，无遗留待办。
- **1.1.5 报告关系**：`docs/验证/1.1.5/atomic.md` 为 noexcept 族审计（P0=0；B1/B2；P2-1 指针基类 volatile weak 委托修复），与本轮 constexpr 面不重叠；其 §8 交接"后续若涉及 explicit/constexpr 或 memory_order 扩展，请先核对 B1/B2"——本轮 constexpr 已闭环，B1/B2 均未触碰；1.1.5 报告不回改。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认使用 libstdc++ 15）。独立构建/编译路径 `/tmp/cxx14-116-worker7/`（gtest 对象 `gtest-all.o`/`gtest_main.o` 为本 worker 独立产物）；未触碰、未并发跑全量 `build-1.1.6`。
- 修复前后 constexpr 探针（`/tmp/cxx14-116-worker7/atomic_constexpr_probe.cpp`）：
  - 前（HEAD 头副本 `/tmp/cxx14-116-worker7/atomic_before/include/cxx14/atomic/atomic.hpp`，2754 行）：`g++ -std=c++14 -I /tmp/.../atomic_before/include -Iinclude -fsyntax-only` → rc=1（`static assertion failed: cxx14 atomic<int> literal`、`... is not literal`）；clang++ 同 → rc=1（`static assertion failed due to requirement 'std::is_literal_type<...>'`、`constexpr variable cannot have non-literal type`）。
  - 后：`g++ -std=c++14 -Iinclude atomic_constexpr_probe.cpp -o ...` → 编译 rc=0、运行 rc=0；clang++ 同 → rc=0/rc=0。
- 新 TU（g++，0 告警）：`g++ -std=c++14 -O1 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include tests/cxx14/atomic/atomic_cxx14_constexpr_test.cpp /tmp/cxx14-116-worker7/gtest-all.o /tmp/cxx14-116-worker7/gtest_main.o -lpthread -o /tmp/cxx14-116-worker7/atomic_tests/g++_atomic_constexpr` → 运行 **2/2 PASS**（exit 0）。
- 新 TU（clang++，0 告警）：同命令换 `clang++` → **2/2 PASS**（exit 0）。
- `tests/cxx14/atomic/` 全量合并（3 TU / 11 TEST，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：g++ **11/11 PASS**、clang++ **11/11 PASS**（exit 0，均 0 告警）。
- 返回类型对拍探针 `/tmp/cxx14-116-worker7/atomic_ret_probe.cpp`：g++/clang++ `-std=c++14` 编译运行 → **106/106 SAME，0 失败**。
- 公共头独立编译：`/tmp/cxx14-116-worker7/atomic_all_headers.cpp`（仅 `#include <cxx14/atomic/atomic.hpp>`）g++ `-std=c++98/11/14/17/20` 与 clang++ `-std=c++98/11/14/17/20`，`-Wall -Wextra -Werror -pedantic-errors -fsyntax-only` → 全 **OK**（rc=0）。
- C++98 兼容回归（C++98 13 TU / 72 TEST，修改后）：`bash /tmp/cxx14-116-worker7/build_atomic_unit.sh`（`tests/unit/atomic/*.cpp`，`-std=c++98 -O1 -Wall -Wextra -Werror -pedantic-errors -Iinclude -I tests -isystem third_party/googletest/include` + gtest 对象 `-lpthread`）→ **13 TU / 72 TEST 全 PASS，FAIL=0**（日志 `/tmp/cxx14-116-worker7/atomic_unit/*.{build,run}.log`）。
- 既有 cxx14 两 TU（`atomic_cxx14_noexcept_test.cpp`、`atomic_cxx14_traits_test.cpp`）：g++/clang++ C++14 → 各 **9/9 PASS**（exit 0）。
- 负向门禁：`python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --module atomic --gate` → **16 项 PASS、FAIL 0**（exit 0；未改任何负向文件）。
- 仓库门禁（真实执行，rc=0）：
  - `python3 tools/test_purity.py --repo . --module atomic --gate` → 16 项、FAIL 0（R1..R16 违规均 0）；
  - `python3 tools/check_contract_refs.py --repo . --module atomic` → 5 项 PASS、FAIL 0（契约 1 个、A/B 行 26 条、B 边界 13 条、标记 56 个/13 文件）；
  - `python3 tools/check_test_includes.py --repo .` → PASS（1214 条 include、允许 21 头、0 条细粒度/detail；并发 worker 新增测试时总数会变动，以执行时输出为准）；
  - `python3 tools/check_license_headers.py --repo .` → `total=931 derived=68 self=863 bad=0`（并发 worker 增删文件时总数会变动，以执行时输出为准）；
  - `python3 tools/layer_guard.py --repo . --gate` → PASS（头文件 160、违规 0、悬空 0）；
  - `python3 tools/platform_guard.py --repo . --gate` → 10 项、FAIL 0。
- **未执行**：全量 `ctest`/全量 `build-1.1.6`（留给 lead 统一集成，避免与其它 worker 争用）；`tools/coverage_report.py`、`fake_green_guard.py`、`probe_std_deps.py`；MSVC/多机矩阵；GCC 6.4 实机编译（仅源码对照）；1.1.5 旧机数据复测；`--std=c++11` 运行态（仅 `-fsyntax-only` 独立头验证）。
- 变更文件：
  - `include/cxx14/atomic/atomic.hpp`（+32/−22，2764 行）；
  - 新增 `tests/cxx14/atomic/atomic_cxx14_constexpr_test.cpp`（225 行）；
  - 新增本报告 `docs/验证/1.1.6/atomic.md`。
  - 未改：`detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、`docs/test-contract/**`、`tests/negative/**`、`detail/atomic/**`、其它模块文件。

## 7. 跨模块、风险与交接

- **跨模块**：`include/cxx14/atomic/atomic.hpp` 的 `detail::refcount_ops` / `atomic_ref_*` 供 `future`/`shared_ptr`/`thread`/`smart_ptr` 使用，`detail/atomic/atomic_futex.hpp` 供 `future` 等待使用；本轮只加 constexpr 值构造与私有 `_M_type_size` constexpr，不改 ABI/布局/语义/异常规范（`CXX14_DETAIL_NOEXCEPT` 仍 212 处）。`constexpr_spec.hpp` 为 1.1.6 共享平台头，atomic 侧仅消费。
- **并发改动边界**：工作树中 `functional.hpp`、`pair.hpp` 等由其它 worker 并行修改；本任务只改 `include/cxx14/atomic/atomic.hpp` 与新增本模块测试/报告，未触碰其它模块文件、未改共享平台头。
- **合并注意**：
  1. 新 TU 依赖 `tests/CMakeLists.txt` 的 GLOB 自动注册；集成前重新 configure 即出现对应 `cxx14_test_cxx14_atomic_atomic_cxx14_constexpr_test` 目标（本轮未改 `tests/CMakeLists.txt`）；
  2. 契约文档计数/constexpr 条目滞后（§5 P2）已由 worker-7 task-124 同步 `docs/test-contract/atomic.md`（无遗留）；
  3. `CXX14_DETAIL_CONSTEXPR` 在 C++14+ 才展开为 `constexpr`：勿在 `tests/cxx14/` 之外（C++98 unit 档）断言 `constexpr`；C++11 档 constexpr 退化为 B-1，不视为缺陷；
  4. 勿给 C++14 非 constexpr 的成员/自由函数/默认构造补 `constexpr`；勿改 `atomic_flag` 默认构造/C 类边界；`_M_type_size` 的局部 `enum` 静态断言是负向用例依赖，不可删除；
  5. 若未来统一补 `operator T() const` 非 volatile 重载，需同步重新评估 B2 与 `constexpr`/成员指针矩阵（本轮未改）。
- **1.1.7 线索**：atomic 公开面 `constexpr`/`auto`/返回类型面已闭合（剩余 P0=0）；遗留为 B 类（C++11 档、B1/B2、A23 单序、lockfree 平台取值）与 P2（契约文档计数/constexpr 条目已同步、新 TU 登记）；`memory_order` 显式接口（C1/C2）与 `atomic_futex` 公开化若纳入后续版本，需按 1.1.5 B1/B2 与契约编号重新核对；`explicit` 问题本轮核查无差异（值构造非 explicit，与 GCC 6.4/标准一致）。

## 8. 整改历史

- 本轮（1.1.6）首次交付：
  - 审计 atomic 公开头 1 个（2764 行）+ 支撑层 2 个 + 后端头只读；确认修改前 0 处 constexpr 代码、0 处 auto/decltype/尾置返回、212 处 `CXX14_DETAIL_NOEXCEPT` 不变；返回类型 106 项对拍 SAME。
  - 修复 P0-1（A-ATOMIC-1.1.6-001）：14 个公开值构造 + 2 个基类值构造 + 私有 `_M_type_size` 加 `CXX14_DETAIL_CONSTEXPR`，显式 include `constexpr_spec.hpp`，更新文件头注释与逐处依据注释。
  - 新增 `tests/cxx14/atomic/atomic_cxx14_constexpr_test.cpp`（2 TEST / 39 `static_assert`）；C++11 档登记 B-1；契约文档计数与 constexpr 条目滞后原登记 P2，已由 worker-7 task-124 同步。
  - 上述编译、运行、探针、负向与门禁命令均在本机真实执行，结果见 §6。
