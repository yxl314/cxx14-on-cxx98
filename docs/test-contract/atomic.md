# 契约文件 · atomic

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `atomic`（聚合头 `#include <cxx14/atomic/atomic.hpp>`） |
| 公开头文件 | `include/cxx14/atomic/atomic.hpp`（2781 行）；共 **1** 个公开头（排除 `detail/`；合计 2781 行） |
| 标准依据 | C++14 **[atomics.types.generic]** 29.5、**[atomics.types.operations]** 29.6、**[atomics.flag]** 29.7、**[atomics.fences]** 29.8（本库 C 类不提供）、**[atomics.order]** 29.3（C 类）、**[atomics.lockfree]** 29.4；GCC 6.4 libstdc++ `<atomic>`/`bits/atomic_base.h` 的 C++14 分支语义；cppreference `std::atomic` C++14 页面 |
| 兼容性分类来源 | `docs/cxx14兼容说明.md`、`docs/API分析/02-atomic.md`（单序政策与后端矩阵） |
| 测试目录 | `tests/unit/atomic/`（14 个 TU / 75 个 TEST）；`tests/cxx14/atomic/`（8 个 TU / 29 个 TEST，C++14 标准模式对拍；含 2-TU 声明/链接/ODR 目标 `atomic_cxx14_linkage_test.cpp` + `_tu2.cpp`）；`tests/negative/atomic/`（25 条负向用例；1.1.11 由 27 删 2 N3）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`） |
| 完成状态 | **1.1.10 当前快照**：§1 A/B/C/D 57 行（A 34 / B 11 / C 8 / D 4；含 §1.8 兼容设施 5 行 A27–A31，不含兼容 52 行 = A29/B11/C8/D4；1.1.8 增 B9–B11 共 3 行，1.1.9 增 A33 共 1 行，1.1.10 增 A34 共 1 行）＋ §1.11 1.1.9 B 类边界 2 行（B12–B13）＋ §1.13 1.1.10 B 类边界 1 行（B14），B 边界共 3 行不计入 §1 合计 = 逻辑 60 行；`tests/unit/atomic/` 14 个 TU / 75 TEST；`tests/cxx14/atomic/` 8 个 TU / 29 TEST（含 2-TU 链接目标）；负向 25 条（1.1.11 删 2 N3）；契约对账 `python3 tools/check_contract_refs.py --repo . --module atomic`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module atomic --gate` 输出为准 |
| 1.1.6 变更 | `A-ATOMIC-1.1.6-001`：14 个公开值构造（bool/指针/12 整型）+ 2 个公开兼容基类值构造 + 私有指针基类 `_M_type_size` 加 `CXX14_DETAIL_CONSTEXPR`；新增 `tests/cxx14/atomic/atomic_cxx14_constexpr_test.cpp`（2 TEST / 39 `static_assert`）；详见 `docs/验证/1.1.6/atomic.md` |
| 1.1.8 变更 | 标准属性 / 对齐 / TLS 只读审计：`include/cxx14/atomic/**` **未改**（1.1.6 MSVC x86 8 字节原子对齐/constexpr 修复保持）；标准属性零消费点（B10）、对齐 `_S_alignment`/over-aligned/operator new 边界（B11）、TLS 载体边界（B9）登记；新增 `tests/cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp`（6 TEST / 3 个 `CONTRACT:` 标记 B9–B11）与 2 条 C++14 负向（§3 #19–#20）；详见 `docs/验证/1.1.8/atomic.md` |
| 1.1.9 变更 | 声明与链接（跨 TU / ODR / 可见性）审计：**P0-1** `atomic.hpp` 的 `using namespace detail::atomic_builtin_shim;` 由 `cxx14` 顶层移入 `detail` 作用域（`!CXX14_HAS_ATOMIC_BUILTINS` 下 17 个内部 shim 名不再泄漏为 `cxx14::NAME`；头 2764→2769 行）；新增 2-TU 声明/链接/ODR 测试（`atomic_cxx14_linkage_test.cpp` + `_tu2.cpp` + 共享头，5 TEST / 53 字段地址表，且流水线与后端无关）与负向 #21；B12（shim 可见性，P0-1 修复锁定）、B13（全局 `__cxx14_futex_ll` 遗留，跨模块）登记；详见 `docs/验证/1.1.9/atomic.md` |
| 1.1.10 变更 | 类型 / 成员 / 模板属性审计：**P0-1** `atomic.hpp` 17 型（`atomic_flag`/`atomic<bool>`/12 整型/3 指针）及公开兼容基类 `CXX14_ATOMIC_BASE` 的拷贝构造/拷贝赋值（含 volatile 拷贝赋值）在 C++11+ 档由私有未定义改为 GCC 6.4 原形三连 `= delete`（`CXX14_DETAIL_ATOMIC_COPY_SEAL` 宏，17 处封印点；C++98 档保留私有未定义，负向 #12 继续锁定），`is_trivially_copyable` 由假恢复为真（头 2769→2781 行，+68/−56）；新增 `tests/cxx14/atomic/atomic_cxx14_type_attrs_test.cpp`（4 TEST）与 3 条 C++14 负向（§3 #22–#24，错误形态为 deleted）；B14（默认构造值初始化导致 `is_trivially_default_constructible`/`is_trivial`/`is_pod` 与 GCC 6.4 差；`atomic_flag` 非 literal，1.1.6 结论保持）登记；详见 `docs/验证/1.1.10/atomic.md` |
| 1.1.7 变更 | virtual / override / final 只读审计：`include/cxx14/atomic/**` **未改**（`atomic.hpp` 源码 0 处 `virtual`/`override`/`final`，无用户声明虚析构，无多态类，13 条公开非虚继承边；1.1.6 MSVC x86 constexpr 修复未回退）；新增 `tests/cxx14/atomic/atomic_cxx14_virtual_final_test.cpp`（3 TEST / 90 处 `static_assert`）、`tests/unit/atomic/atomic_virtual_final_test.cpp`（3 TEST，C++98）、负向 5 条（§3 #14–#18）；详见 `docs/验证/1.1.7/atomic.md` |
| 背景（为什么重写） | 旧测试分支覆盖≠行为正确（曾逃逸有符号 `++/--/+=/-=` 回绕 UB、`-m32` 宏与 `is_lock_free()` 不一致、sync 后端非原子 load/store 等缺陷）；本轮重写补语义维度（回绕返回值、宏/运行期一致性、三后端同断言、`-m32`、UBSan/TSan） |

**A/B/C/D 计数**：A 类 34 行、B 类 11 行、C 类 8 行、D 类 4 行（共 57 行；其中 §1.8 兼容设施 5 行 A27–A31 不计 C++14 面；不含兼容 52 行 = A29/B11/C8/D4；1.1.9 增 A33，1.1.10 增 A34）；另 §1.11 1.1.9 B 类边界 2 行（B12–B13）＋ §1.13 1.1.10 B 类边界 1 行（B14），均不计入 §1 合计；逻辑合计 60 行。

---

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界写明并测试）；C = C++14 标准要求但 C++98 无法诚实模拟（显式不提供，负向证明）；D = C++11/14 后废弃/移除（不提供，负向证明）。
> 异常保证：C++14 `std::atomic` 全部成员 `noexcept`；C++98 无 `noexcept` 语法，本库行为不抛异常（后端内建/内联，不依赖宿主 `std::atomic`）。
> 复杂度：全部操作 O(1)（无锁后端为单条 RMW；锁后端为一次自旋锁池临界区；`is_lock_free()` 编译期常量）。

### 1.1 类型与通用契约（[atomics.types.generic] 29.5）

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A1 | `template<> struct atomic<bool>`：`atomic() / atomic(bool) / ~atomic() / operator= / operator bool / is_lock_free / store / load / exchange / compare_exchange_weak / compare_exchange_strong / value_type=bool` | A | 29.5, 29.6.1–29.6.5 | bool 特化具备标准成员集；无 fetch/算术成员（标准如此） | 标准要求不可拷贝（C++14 档 `= delete`，C++98 档私有未定义；见 A34）；默认构造零初始化见 B1 | `unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, BoolSpecializationMemberSet)` | `[x]` |
| A2 | 整型特化（12 个，经 `CXX14_ATOMIC_BASE<T>`）：`atomic<char/signed char/unsigned char/short/unsigned short/int/unsigned int/long/unsigned long/长整型(2)/wchar_t>` | A | 29.5 表 145/146 | 每个整型特化完整可用；成员经基类继承 | 长整型用平台 `long long` 载体（`atomic_llong`/`atomic_ullong` 的 `value_type`）；C++98 无 `char16_t/char32_t` 见 C7 | `unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, IntegralSpecializationsRoundtrip)` | `[x]` |
| A3 | `void store(T) / T load() const / T exchange(T)` | A | 29.6.1/29.6.2/29.6.6 | store 后 load 必须可见；exchange 返回**旧值**并写入新值 | 单 seq_cst 强序（C1 类） | `unit/atomic/atomic_basic_ops_test.cpp:TEST(AtomicBasicOps, StoreLoadExchangeAreVisibleAndReturnOldValue)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, DurationAliasesFeedThreadSleep)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, AtomicCounterAcrossThreads)` | `[x]` |
| A4 | `bool compare_exchange_weak(T& expected, T desired)` / `bool compare_exchange_strong(T& expected, T desired)` | A | 29.6.5 | 成功：写入 desired、expected 不变、返回 true；失败：**expected 回写当前值**、值不变、返回 false | weak 允许伪失败（本实现不主动制造伪失败，属合法实现选择） | `unit/atomic/atomic_basic_ops_test.cpp:TEST(AtomicBasicOps, CompareExchangeWeakAndStrongSuccessAndFailure)` | `[x]` |
| A5 | `T fetch_add(T) / T fetch_sub(T)` | A | 29.6.6 | 返回**旧值**；整型按二补回绕（见 A7） | — | `unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, FetchOpsReturnOldValue)` | `[x]` |
| A6 | `T fetch_and/fetch_or/fetch_xor(T)` | A | 29.6.6 | 返回旧值，按位运算写回 | — | `unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, FetchOpsReturnOldValue)` | `[x]` |
| A7 | `operator++() / operator++(int) / operator--() / operator--(int) / operator+= / operator-= / operator&= / operator\|= / operator^=` | A | 29.6.6 | 前缀/复合赋值返回**新值**，后缀返回**旧值**；有符号整型在 INT_MAX/INT_MIN/LONG_MAX/LONG_MIN/LLONG 边界按二补回绕、**使用返回值时也不得 UB**（BUG-atomic-001 回归）；无符号自然回绕 | 无 `operator*//%=`（标准整型原子无此成员） | `unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, IntPrefixAndPostfixWrapWithoutUb)`；`unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, LongPrefixAndPostfixWrap)`；`unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, LongLongPrefixAndPostfixWrap)`；`unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, UnsignedWrap)`；`unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, CompoundAssignmentsReturnNewValue)`；`unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, BitwiseCompoundAssignments)` | `[x]` |
| A8 | `T operator=(T)`（返回写入值）与 `operator T() const`（load 转换） | A | 29.6.1 | 赋值返回写入值；转换运算符返回当前值 | — | `unit/atomic/atomic_basic_ops_test.cpp:TEST(AtomicBasicOps, AssignmentAndConversionOperators)` | `[x]` |
| A9 | `bool is_lock_free() const` + 10 个 `ATOMIC_*_LOCK_FREE` 宏 | A | [atomics.lockfree] 29.4 | **宏=2 ⇒ is_lock_free()==true；宏=0 ⇒ false**（BUG-atomic-002 回归）；`atomic_is_lock_free(ptr)` 与成员一致；`-m32` 下 `atomic<long long>` 必须一致 | 后端相关取值见 B3/B4；宏值依平台（x86-64 全 2） | `unit/atomic/atomic_lockfree_test.cpp:TEST(AtomicLockFree, MacrosAreLegalAndConsistentWithIsLockFree)` | `[x]` |
| A10 | 兼容成员 `value_type` / `difference_type` | A | 非 GCC 6.4 原文（C++17 才标准化，旧自研版已公开，下游依赖） | 整型特化：`value_type=difference_type=底座整型`；指针特化：`value_type=T*`、`difference_type=ptrdiff_t`；`atomic<bool>::value_type=bool` | 旧公开面兼容成员（头注释标注） | `unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, ValueTypeAndDifferenceType)` | `[x]` |
| A11 | 默认构造 `atomic()`（零初始化） | **B** | 29.6.1（C++14 默认构造不初始化，需 `atomic_init`/`ATOMIC_VAR_INIT`） | 本库默认构造**值初始化**：整型 0 / bool false / 指针空 / flag clear | **文档化差异**：比 C++14 更确定（不是缺陷）；D1/D2 因此不需要 | `unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, DefaultConstructionGivesDeterministicValue)` | `[x]` |
| A12 | `template<typename T> struct atomic;`（**泛型主模板**） | **C** | 29.5（标准对 trivially-copyable 任意 T 提供） | C++98 无法判定 trivially-copyable，泛化实现会破坏原子性保证 → 主模板**只声明不定义**；`atomic<X>` 对未特化 X 是不完整类型 | 可用类型仅 bool/整型/指针（A1/A2/A13） | 负向 `tests/negative/atomic/neg_generic_type_not_provided.cpp`、`tests/negative/atomic/neg_generic_long_double_not_provided.cpp` | `[x]` |

### 1.2 指针特化 `atomic<T*>`（[atomics.types.generic]）

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A13 | `atomic<T*>`：构造/`operator=`/`operator T*`/`is_lock_free`/`store/load/exchange`/`compare_exchange_weak/strong` | A | 29.5, 29.6 | 指针值原子读写与 CAS；expected 失败回写 | `void`/函数/不完整类型指针的**算术**被静态检查拒绝（C6） | `unit/atomic/atomic_pointer_test.cpp:TEST(AtomicPointer, LoadStoreExchangeAndCompareExchange)` | `[x]` |
| A14 | `T* fetch_add(ptrdiff_t) / T* fetch_sub(ptrdiff_t)`、`operator++/--`（前后缀）、`operator+=/-=` | A | 29.6.6 | **以元素为单位**（内部 ×`sizeof(T)`）：返回新/旧指针；指针算术语义与 `p + n` 一致 | `std::atomic<T*>` 的 `operator+/-` 不存在（标准也无），不提供 | `unit/atomic/atomic_pointer_test.cpp:TEST(AtomicPointer, FetchAddSubUsesElementUnits)`；`unit/atomic/atomic_pointer_test.cpp:TEST(AtomicPointer, IncrementDecrementAndCompoundAssignments)` | `[x]` |
| A15 | 指针特化 `value_type`/`difference_type` | A | 29.5 | `value_type=T*`；`difference_type=ptrdiff_t` | 同 A10 兼容成员说明 | `unit/atomic/atomic_pointer_test.cpp:TEST(AtomicPointer, ValueTypeAndDifferenceType)` | `[x]` |

### 1.3 `atomic_flag`（[atomics.flag] 29.7）

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A16 | `atomic_flag`：默认构造 / `bool test_and_set()` / `void clear()` | A（构造为 B） | 29.7 | `test_and_set` 返回**旧值**并把 flag 置位；`clear` 清零；同一 flag 多次 test_and_set 幂等 | **B2**：C++14 默认构造不初始化（必须 `ATOMIC_FLAG_INIT`），本库默认构造即 clear（文档化差异）；标准要求不可拷贝（C++14 档 `= delete`，C++98 档私有未定义；见 A34） | `unit/atomic/atomic_flag_test.cpp:TEST(AtomicFlag, DefaultConstructedFlagIsClearAndStateMachine)`；`unit/atomic/atomic_flag_test.cpp:TEST(AtomicFlag, IndependentInstances)`；`unit/atomic/atomic_flag_test.cpp:TEST(AtomicFlag, MutexProtocolSingleThread)` | `[x]` |

### 1.4 自由函数（[atomics.types.operations] 29.6 / [atomics.flag] 29.7）

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A17 | `bool atomic_flag_test_and_set(atomic_flag*)` / `void atomic_flag_clear(atomic_flag*)` | A | 29.7 | 转调成员，语义同 A16 | 非 `_explicit` 形态（单序政策，无 order 形参） | `unit/atomic/atomic_flag_test.cpp:TEST(AtomicFlag, FreeFunctions)` | `[x]` |
| A18 | `bool atomic_is_lock_free(const atomic<T>*)` | A | 29.6.4 | 与成员 `is_lock_free()` 一致 | — | `unit/atomic/atomic_lockfree_test.cpp:TEST(AtomicLockFree, AtomicIsLockFreeAgreesWithMember)` | `[x]` |
| A19 | `void atomic_store(atomic<T>*, T) / T atomic_load(const atomic<T>*) / T atomic_exchange(atomic<T>*, T)` | A | 29.6.1/2/6 | 转调成员 | 整型 `atomic_fetch_*` 的自由函数形参是 `CXX14_ATOMIC_BASE<_ITp>*`（见 A21 说明） | `unit/atomic/atomic_basic_ops_test.cpp:TEST(AtomicBasicOps, FreeStoreLoadExchangeOnIntegral)` | `[x]` |
| A20 | `bool atomic_compare_exchange_weak/strong(atomic<T>*, T* expected, T desired)` | A | 29.6.5 | expected 失败回写语义（A4） | — | `unit/atomic/atomic_basic_ops_test.cpp:TEST(AtomicBasicOps, FreeCompareExchangeWeakAndStrong)` | `[x]` |
| A21 | `T atomic_fetch_add/sub/and/or/xor(CXX14_ATOMIC_BASE<T>*, T)`（整型专用） | A | 29.6.6 | 返回旧值；形参接受 `atomic<整型>*`（派生到基类转换），也可直接作用于基类 | 非 GCC 原文形参（GCC 6.4 同形参），头注释标注"非 CXX14 标准面细节" | `unit/atomic/atomic_arithmetic_test.cpp:TEST(AtomicArithmetic, FreeFetchFunctionsReturnOldValue)` | `[x]` |
| A22 | `T* atomic_fetch_add/sub(atomic<T*>*, ptrdiff_t)` | A | 29.6.6 | 元素单位指针算术（A14） | — | `unit/atomic/atomic_pointer_test.cpp:TEST(AtomicPointer, FreeFetchAddSubUsesElementUnits)` | `[x]` |

### 1.5 类型别名（[atomics.types.generic] 表 146；**43 个** = 标准 45 个别名剔除 char16_t/char32_t 两个 C 类）

> 每个别名必须指向对应 `atomic<底座类型>` 的同一类型；`types_test:FortyThreeAliasesMapToExpectedSpecializations`
> 用"仅接受 `atomic<底座>*` 的重载"逐个编译期校验（映射错误 = 测试编译失败），并实例化读写。
> 负向证明 `atomic_char16_t` 不提供（C7）。

| 组 | 别名（共 43） | 类 | 测试 |
|---|---|---|---|
| bool + 字符 | `atomic_bool`、`atomic_char`、`atomic_schar`、`atomic_uchar`、`atomic_wchar_t` | A | 同上 |
| 短/整/长/长整 | `atomic_short`、`atomic_ushort`、`atomic_int`、`atomic_uint`、`atomic_long`、`atomic_ulong`、`atomic_llong`、`atomic_ullong` | A | 同上 |
| 精确宽度 | `atomic_int8/16/32/64_t`、`atomic_uint8/16/32/64_t`（8） | A | 同上 |
| least | `atomic_int_least8/16/32/64_t`、`atomic_uint_least8/16/32/64_t`（8） | A | 同上 |
| fast | `atomic_int_fast8/16/32/64_t`、`atomic_uint_fast8/16/32/64_t`（8） | A | 同上 |
| 指针宽度/极值 | `atomic_intptr_t`、`atomic_uintptr_t`、`atomic_size_t`、`atomic_intmax_t`、`atomic_uintmax_t`、`atomic_ptrdiff_t`（6） | A | 同上 |

### 1.6 单一 seq_cst 强序模型（[atomics.order] 29.3 的 B 类收口）

| # | 接口/语义 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A23 | 全部原子操作等价 `memory_order_seq_cst`（特性宏 `CXX14_ATOMIC_SEQ_CST_ONLY=1` 明示） | **B** | 29.3 | 提供**单一全序**：同线程顺序一致、跨线程发布-消费可见性、RMW 单序 | **近似边界**：没有 relaxed/acquire/release/acq_rel 的弱序表现（显式接口 C1–C2 不提供）；所有操作强于或等于 seq_cst 要求（合法） | `unit/atomic/atomic_concurrency_test.cpp:TEST(AtomicConcurrency, SingleThreadSequentialConsistency)`；`unit/atomic/atomic_concurrency_test.cpp:TEST(AtomicConcurrency, SeqCstPublicationVisibility)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, AtomicCounterAcrossThreads)` | `[x]` |
| A24 | 多线程安全性（数据竞争自由） | A | [intro.races] | 同一 atomic 对象并发 RMW/load/store 无数据竞争；seq_cst 发布-消费成立 | 并发测试用 mutex+condvar 确定性握手（禁止 sleep） | `unit/atomic/atomic_concurrency_test.cpp:TEST(AtomicConcurrency, ConcurrentFetchAddIsAtomic)`；`unit/atomic/atomic_concurrency_test.cpp:TEST(AtomicConcurrency, ConcurrentCompareExchangeNoLostUpdates)`；`unit/atomic/atomic_concurrency_test.cpp:TEST(AtomicConcurrency, AtomicFlagSpinlockMutualExclusion)`；`unit/atomic/atomic_concurrency_test.cpp:TEST(AtomicConcurrency, ConcurrentLoadStoreObservesWholeValues)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, AtomicCounterAcrossThreads)` | `[x]` |
| A25 | `atomic<bool>` 无 fetch/算术成员（标准如此） | A | 29.6.6 注 | 误用必须编译失败 | 同标准 | `unit/atomic/atomic_basic_ops_test.cpp:TEST(AtomicBasicOps, BoolSpecializationHasNoFetchOrArithmeticMembers)` | `[x]` |
| A26 | `atomic<T*>` 指针算术要求完整对象类型 | A | 29.6.6 + [expr.add] | `atomic<void*>`/函数/不完整类型指针的 fetch_add 必须编译失败 | 同标准（本库用编译期静态检查拒绝） | `unit/atomic/atomic_pointer_test.cpp:TEST(AtomicPointer, PointerArithmeticRequiresCompleteObjectType)` | `[x]` |
| A32 | `volatile`/`const volatile` 原子成员与非成员重载（`atomic<T>`、`atomic<bool>`、`atomic<T*>`、`atomic_flag` 及 `atomic_*` 自由函数） | A | [atomics.types.operations] | C++14 提供 volatile 重载（1.1.1 补齐，1.1.4 保持）；C++20 才废弃 | 去 cv 后委托同一 seq_cst 原子后端，与 GCC 6.4 可观察语义一致 | `unit/atomic/const_volatile_test.cpp` | `[x]` |

### 1.7 B 类边界（已文档化，不判缺陷；逐条测试/登记）

| # | 契约点 | 类 | 边界说明（原因） | 测试/登记 |
|---|---|---|---|---|
| B1 | 默认构造值初始化（整型 0/bool false/指针空） | B | C++14 的 `atomic<T>` 默认构造不初始化；本库给确定值（更安全、但非标准语义）。见 A11 | `unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, DefaultConstructionGivesDeterministicValue)` |
| B2 | `atomic_flag` 默认构造即 clear | B | C++14 依赖 `ATOMIC_FLAG_INIT`；本库删除该宏（D3）后必须给出确定状态。见 A16 | `unit/atomic/atomic_flag_test.cpp:TEST(AtomicFlag, DefaultConstructedFlagIsClearAndStateMachine)` |
| B3 | `is_lock_free()`/宏取值随**后端**变化 | B | LOCK 后端：全部宏=0、`is_lock_free()==false`（自旋锁池实现，如实反映）；默认 `__atomic_*` 后端：取编译器权威宏 + `__atomic_always_lock_free` 编译期判据（两者同源，A9 断言一致）；SYNC 后端：不宽于指针宽度恒 true（`__sync` RMW 无锁）；**SYNC 后端仅当目标支持 4 字节原子 RMW（`__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4`，486+）时可用**，否则整体降级 LOCK（见 B7） | `unit/atomic/atomic_lockfree_test.cpp:TEST(AtomicLockFree, MacrosAreLegalAndConsistentWithIsLockFree)` |
| B4 | SYNC 后端宽于指针类型（`-m32` 的 8 字节整型）降级锁池 | B | `-m32` 上 `__sync_*` 对 8 字节类型不做原子 load/store（读会分两次 32 位），故降级锁池：`is_lock_free()==false`。**宏仍取编译器 `__GCC_ATOMIC_*_LOCK_FREE` 权威值（`-m32` 为 2）**，二者在"宏=2 但非 `__atomic` 代码路径"这一后端组合下不一致——**已知边界（task-53 新发现，登记 `test-found-bugs.md`（git 历史归档））**：仅 `-DCXX14_FORCE_SYNC_BACKEND` + `-m32` + 8 字节类型组合；默认后端（生产路径）无此矛盾（BUG-atomic-002 已修） | —（B 边界；平台/后端组合，本轮重写无对应 TEST 标记，保留契约登记） |
| B5 | 公开头内非标准内部/兼容设施（§1.8） | B | 非 C++14 公开面（头注释明确），但被 `smart_ptr` 等下游依赖；行为级回归，不承诺标准语义 | `unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, SpinlockLockTryLockUnlock)`；`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, LockGuardLocksAndUnlocks)`；`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, SpinlockMutualExclusionProtocol)`；`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, AtomicRefAddAndLoadRelaxed)`；`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, AtomicRefFenceAndCompareExchange)` |
| B6 | MSVC 后端（`_Interlocked*`）在 x86/x64 的 1/2/4/8 字节恒无锁 | B | 非 `__atomic_*` 编译器的替代后端；六机矩阵 MSVC 覆盖（本机 linux 不执行该分支，由平台门禁/Windows 机验收） | —（B 边界；本机不可执行分支，保留契约登记） |
| B7 | 无 486+ RMW 目标（`-march=i386` 等）的 SYNC 后端**降级锁池** | B | task-17（狩猎 P1-2 修复）：`__sync_*` 在无 `cmpxchg` 的 i386 上只能生成 libatomic 调用，而本库 header-only 不链接 libatomic → 链接失败。现由 `__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4` 判据把 **SYNC 后端整体降级 LOCK**：宏全 0、`is_lock_free()==false`、语义仍 seq_cst、**不产生任何 libatomic 引用**。有 486+ RMW 目标（el6 i686/x86_64/ARMv7+）行为不变；`CXX14_ATOMIC_SYNC_ACTIVE` 公开宏供消费方门控；**default 后端在同类无 486+ RMW 目标（`-m32 -march=i386/i486`）的 8 字节原子行为（`R3-A-S3`，R3 `-m32` 狩猎补登）**：default 后端按 `__atomic_always_lock_free` 编译期判据对非恒定无锁类型**逐类型降级锁池**（`is_lock_free()==false`、语义仍 seq_cst 正确），**header-only 不产生任何 libatomic 引用**（`-m32` 编译/链接/运行均无需 `-latomic`）；`ATOMIC_LLONG_LOCK_FREE=1`（"sometimes"），不违反 A9（A9 只约束 0/2 与 `is_lock_free()` 的一致性）。对照 std：同目标无 `-latomic` **链接失败**，加 `-latomic` 后 `is_lock_free()==1`（上游实现口径，不作为 oracle） | —（B 边界；仅特定目标可复现，本轮重写无对应 TEST 标记，保留契约登记） |
| B8 | `atomic<T>`/`atomic_flag` 的 **trivially destructible**（C++14 [atomics.types.generic] 要求） | A（修复项） | task-17（狩猎 P2-2 修复）：删除全部用户定义空析构（改隐式析构）→ 标准/非标准模式均 trivial；`std::is_trivially_destructible` 断言由 C++14 消费者与 `types_test` 的编译器内建编译期断言双覆盖。默认构造仍值初始化（B1，非平凡默认构造是 B1 的实现代价） | `unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, TriviallyDestructible)` |
| B9 | TLS 载体边界 | B | 公开 API 无 `thread_local` 声明、模块内无 TLS 载体（`spinlock_pool` 为进程级 `static` 数组）；C++11+ 用户可自建 `thread_local cxx14::atomic<T>`（每线程独立状态、地址不同、TLS 地址仍满足原子自然对齐）；C++98 无 `thread_local`，标准无 TLS 公开接口 → 不新增公开 TLS API | `cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp:TEST(AtomicCxx14AttrAlignTls, ThreadLocalAtomicCarriesIndependentPerThreadState)`；`docs/验证/1.1.8/atomic.md` §2 |
| B10 | 标准属性零消费点（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`） | B | atomic 公开头 0 命中（grep 证据）；atomic 操作全为平凡返回/不抛（`noexcept` 映射），无 noreturn 声明点、无 deprecated 公开名、单序政策无 memory_order_consume/依赖顺序消费点；不伪造可选设施；T0 `attributes.hpp` 的 C++14 标准拼写映射（`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_NORETURN` → `alignas`/`alignof`/`[[noreturn]]`）由平台层消费，atomic 公开头/测试 0 引用内部宏；`-Werror` 完整调用公开面作编译期哨兵 | `cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp:TEST(AtomicCxx14AttrAlignTls, PublicSurfaceIsUsableWithoutStandardAttributeConsumption)`；`docs/验证/1.1.8/atomic.md` §2 |
| B11 | 对齐（`_S_alignment`/over-aligned/operator new） | B | 标准原子类型对齐按 GCC 6.4 `_S_alignment = max(sizeof(T), alignof(T))`：`atomic<T>` 对齐 == 底座/宿主 `std::atomic<T>`、`sizeof` == 底座尺寸；`atomic_llong` x86-64=8、i386 SysV 由 `CXX14_ATOMIC_BASE` 的 `alignas(sizeof(T)) _M_aligner` 抬到 8（普通 `long long` 对齐 4），`<= alignof(max_align_t)` 非 over-aligned；`alignas` 缓冲/`std::aligned_storage`/普通 `operator new` 满足对齐；`alignas(32/64)` 用户包装的原子成员保持原子对齐、栈/静态存储对齐由编译器保证；C++14 无 aligned-new / `operator new(size_t, align_val_t)`，over-aligned 堆分配不由库保证（标准/编译器边界，不伪造） | `cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp:TEST(AtomicCxx14AttrAlignTls, NaturalSizeAndAlignmentMatchStd)`、`...AtomicArraysMembersAndStaticStorageAreNaturallyAligned`、`...AlignasBuffersAlignedStorageAndOperatorNewSatisfyAlignment`、`...OverAlignedAtomicHoldersPreserveAtomicAlignment`；负向 `tests/negative/atomic/neg_atomic_not_overaligned.cpp`、`neg_atomic_alignment_not_weakened.cpp`；`docs/验证/1.1.8/atomic.md` §2 |

### 1.8 非标准内部/兼容设施（公开头内，非 C++14 面；行为级验证）

| # | 接口 | 类型 | 说明 | 测试 |
|---|---|---|---|---|
| A27 | `cxx14::spinlock`（`lock/try_lock/unlock`） | 兼容设施 | 自旋锁；被 `shared_ptr` 控制块与锁后端使用 | `compat_facilities:SpinlockLockTryLockUnlock/SpinlockMutualExclusionProtocol`、竞争矩阵 |
| A28 | `cxx14::CXX14_ATOMIC_LOCK_GUARD<Lock>` | 兼容设施 | 作用域锁（构造 lock/析构 unlock，不可拷贝） | `compat_facilities:LockGuardLocksAndUnlocks` |
| A29 | `cxx14::atomic_contract::atomic_ref_add / atomic_ref_exchange_add / atomic_ref_fence_acq_rel / atomic_ref_load_relaxed / atomic_ref_compare_exchange` | 兼容设施 | `shared_ptr` 引用计数原语（seq_cst 后端） | `compat_facilities:AtomicRefAddAndLoadRelaxed/AtomicRefFenceAndCompareExchange` |
| A30 | `cxx14::detail::refcount_ops<T>`（`load/load_relaxed/increment/decrement_and_test/add_ref_lock`） | 兼容设施（detail 命名空间） | 控制块计数语义；MSVC 冒烟测试覆盖，linux 由实现路径 | 契约仅登记（detail 命名空间不测，避免 promoted 为公开面） |
| A31 | `cxx14::detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED`（含 `atomic_contract` 转发） | 兼容设施 | 来自 `detail/atomic/atomic_futex.hpp`（detail 路径，不在覆盖率分母）；concurrency 模块使用 | 契约登记；具体语义归 concurrency 模块验收 |

### 1.9 C/D 类（显式不提供；负向用例证明"真的没有"）

| # | 接口 | 类 | 判定依据 | 负向用例（NEG-EXPECT 摘要） |
|---|---|---|---|---|
| C1 | `memory_order` 枚举与 `memory_order_relaxed/consume/acquire/release/acq_rel/seq_cst` 常量 | C | 单序政策：C++98 无 `memory_order`；本库 `CXX14_ATOMIC_SEQ_CST_ONLY=1`，不模拟弱序 | `tests/negative/atomic/neg_memory_order_not_provided.cpp`（`not declared/is not a member/...`） |
| C2 | 全部 `*_explicit` 家族（`atomic_load_explicit` 等 10+ 个）与带 order 形参的成员 | C | 单序政策下无 order 形参 | `tests/negative/atomic/neg_load_explicit_not_provided.cpp`、`tests/negative/atomic/neg_store_order_parameter_not_provided.cpp` |
| C3 | `atomic_thread_fence` | C | [atomics.fences] 29.8；无 order 模型 → 无独立栅栏公开接口（RMW 自身全栅栏） | `tests/negative/atomic/neg_thread_fence_not_provided.cpp` |
| C4 | `atomic_signal_fence` | C | 同上（signal fence 只对 signal handler 有意义） | `tests/negative/atomic/neg_signal_fence_not_provided.cpp` |
| C5 | `kill_dependency` | C | 只配合 `memory_order_consume`；consume 不提供 | `tests/negative/atomic/neg_kill_dependency_not_provided.cpp` |
| C6 | 泛型 `atomic<T>`（任意 trivially-copyable / long double / 用户类型） | C | C++98 无 trivially-copyable 判定；泛化会破坏原子性 | `tests/negative/atomic/neg_generic_type_not_provided.cpp`、`tests/negative/atomic/neg_generic_long_double_not_provided.cpp` |
| C7 | `atomic_char16_t` / `atomic_char32_t` 别名 | C | C++98 无 `char16_t/char32_t` 底座类型 | `tests/negative/atomic/neg_atomic_char16_alias_not_provided.cpp` |
| C8 | `atomic<T*>::fetch_add` 对 void/函数/不完整类型指针 | C（标准即非法） | 指针算术要求完整对象类型 | `tests/negative/atomic/neg_void_pointer_arithmetic_rejected.cpp` |
| D1 | `atomic_init` | D | C++20 移除；本库默认构造给出确定值 | `tests/negative/atomic/neg_atomic_init_not_provided.cpp` |
| D2 | `ATOMIC_VAR_INIT` | D | C++20 移除（头注释标注） | 与 D1 同族：`tests/negative/atomic/neg_atomic_init_not_provided.cpp` 覆盖（同一删除批次的初始化族） |
| D3 | `ATOMIC_FLAG_INIT` | D | C++20 移除；本库 flag 默认 clear（B2） | `tests/negative/atomic/neg_atomic_flag_init_not_provided.cpp` |
| D5 | 拷贝构造 / 拷贝赋值 | D（标准要求不可拷贝） | [atomics.types.operations]：atomic 不可拷贝 | `tests/negative/atomic/neg_copy_constructor_private.cpp`（C++98 档私有未定义错误形态；C++14 档 `= delete` 见 A34 与 §3 #22–#24） |

### 1.10 1.1.9 声明与链接（跨 TU / ODR；A33）

> 口径：`接口属性审查范围.md` §6、`docs/1.1.9计划书.md`；逐项证据见 `docs/验证/1.1.9/atomic.md`。

| # | 接口/语义 | 类 | 标准条款/依据 | 声明/链接要求 | 测试用例/证据 |
|---|---|---|---|---|---|
| A33 | 跨 TU 声明一致性与 ODR（2-TU） | A | [basic.def.odr]、[dcl.fct.spec] inline、模板弱符号 | 公开头内类模板/成员模板/内联函数/类模板静态成员均为 inline/弱定义，无强符号冲突；2 个 TU 各自取地址/成员指针/调用内联流水线：53 个地址字段（49 个函数/成员指针 + 4 个共享对象指针）逐项相等，流水线结果一致，共享对象（`shared_counter`/`shared_const`/`shared_target`/`shared_raw`）跨 TU 地址唯一且写入互见；公开头无匿名命名空间、`extern "C"`、`extern template`、显式实例化、`friend` 注入、命名空间级静态数据；`spinlock_pool<Tag>::locks_` 为类模板静态成员（类外定义，弱 COMDAT）；`nm` 无重复强符号 | `cxx14/atomic/atomic_cxx14_linkage_test.cpp:TEST(AtomicLinkageCxx14Test, AddressTableMatchesAcrossTranslationUnits)`、`...PipelineMatchesAcrossTranslationUnits`、`...SharedObjectAddressesAreIdenticalAcrossTranslationUnits`、`...CrossTranslationUnitWritesAreObservable`、`...FutexOperationsAcrossTranslationUnits`（共享头 `atomic_cxx14_linkage_shared.hpp` + 第二 TU `atomic_cxx14_linkage_test_tu2.cpp`）；`docs/验证/1.1.9/atomic.md` §2/§3 |

### 1.11 1.1.9 声明与链接 B 类边界（task-227）

> 逐条登记、不判缺陷；不计入 §1 的 57 行 A/B/C/D（逻辑合计 60 行）。表头含「契约点」，由 `check_contract_refs.py` 计为 B 边界行；公开面/可见性负向锁定见 §3 #21。

| # | 契约点 | 类 | 标准条款/依据 | 语义/边界 | 测试证据 |
|---|---|---|---|---|---|
| B12 | 公开头可见性：内部 shim 名不泄漏（P0-1 已修） | B | [basic.lookup]、命名空间作用域；公开面分类（§1.8 内部/兼容名不进入 `cxx14::`，1.0.3 收缩口径） | `detail::atomic_builtin_shim` 的 17 个内部 shim 名（`CXX14_ATOMIC_LOAD_N_SHIM`/`STORE_N`/`COMPARE_EXCHANGE_N` 等）仅应在 `detail` 作用域内按名可见；旧 `atomic.hpp:1044` 的 `using namespace detail::atomic_builtin_shim;` 位于 `cxx14` 顶层，`!CXX14_HAS_ATOMIC_BUILTINS`（MSVC 默认后端/无 `__atomic_*` 内建老编译器/显式 `-DCXX14_HAS_ATOMIC_BUILTINS=0`）下 17 名可经 `cxx14::NAME` 查到；1.1.9 将 using-directive 移入 `namespace detail`（`atomic.hpp:1047`；`detail` 闭合移到 `#endif` 后），默认与回退配置下 `cxx14::NAME` 均不可查。`cxx14::detail::atomic_builtin_shim::*` 仍属 detail 内部名，不承诺公开面（非 A 类标准语义等价项） | 负向 `tests/negative/atomic/neg_atomic_shim_names_not_leaked.cpp`（#21；默认与 `-DCXX14_HAS_ATOMIC_BUILTINS=0` 两配置、g++/clang++ 均按期望编译失败）；`docs/验证/1.1.9/atomic.md` §2/§3 |
| B13 | 全局作用域遗留 typedef `__cxx14_futex_ll`（跨模块兼容名） | B | 跨模块遗留（非 C++14 公开面）；`include/cxx14/detail/atomic/atomic_futex.hpp:63` | 该头在**全局作用域** `typedef ::cxx14::detail::atomic_futex_platform::futex_ll __cxx14_futex_ll;`（注释称既有测试引用，实测 `tests/`、`docs/` 0 命中），被 `include/cxx14/concurrency/future.hpp:728,749` 使用；`include/` 内唯一全局作用域声明（其余公开头/`detail/atomic` 无全局注入）；改需同批改 concurrency 写域，1.1.9 登记不改并报 lead | —（跨模块遗留登记；`docs/验证/1.1.9/atomic.md` §5/§8） |

### 1.12 1.1.10 类型 / 成员 / 模板属性（A34）

> 口径：`接口属性审查范围.md` §7、`docs/1.1.10计划书.md`；逐项证据见 `docs/验证/1.1.10/atomic.md`。

| # | 接口/语义 | 类 | 标准条款/依据 | 类型/成员/模板属性要求 | 测试用例/证据 |
|---|---|---|---|---|---|
| A34 | C++14 公开原子型不可拷贝：17 型（`atomic_flag` / `atomic<bool>` / 12 整型特化 / 3 指针特化）＋公开兼容基类 `CXX14_ATOMIC_BASE<T>` 的拷贝构造 / 拷贝赋值 / volatile 拷贝赋值 | A | [atomics.types.generic]/3、[atomics.flag]/3（deleted copy ctor/assign）；GCC 6.4 `atomic:66-68`（bool）、`:187-189`（泛型）、`:332-334`（`T*`）、`:521-523` 等（整型）、`bits/atomic_base.h:164-166`（flag）、`:251-253`/`:582-584`（`__atomic_base`）三连 `= delete` | C++11+ 档三连 `= delete`（`CXX14_DETAIL_ATOMIC_COPY_SEAL` 宏，17 处封印点）：`is_trivially_copyable`=true（修复前私有未定义致 17 型为 false）、`!is_copy_constructible`/`!is_copy_assignable`/`!is_move_constructible`/`!is_move_assignable`，错误形态为 deleted（#22–#24）；C++98 档保留私有未定义（#12 锁定）；不改变既有默认构造值初始化（B1/B2）与 `noexcept` 口径 | `cxx14/atomic/atomic_cxx14_type_attrs_test.cpp:TEST(AtomicCxx14TypeAttrs, DefaultValueInitAndClearBoundary)`、`...AtomicFlagDefaultAndLiteralBoundary`、`...NonCopyableValueAssignmentStillWorks`、`...CompatBaseDefaultValueInitBoundary`（4 TEST；17 型 trait 对拍矩阵 + 基类矩阵）；负向 `neg_cxx14_atomic_copy_ctor_deleted.cpp`、`neg_cxx14_atomic_copy_assign_deleted.cpp`、`neg_cxx14_atomic_flag_copy_ctor_deleted.cpp`；`docs/验证/1.1.10/atomic.md` §2/§3 |

### 1.13 1.1.10 类型 / 成员 / 模板属性 B 类边界（task-247）

> 逐条登记、不判缺陷；不计入 §1 的 57 行 A/B/C/D（逻辑合计 60 行）。表头含「契约点」，由 `check_contract_refs.py` 计为 B 边界行。

| # | 契约点 | 类 | 标准条款/依据 | 语义/边界 | 测试证据 |
|---|---|---|---|---|---|
| B14 | 默认构造值初始化导致 trivial/POD 与 `atomic_flag` literal 边界（1.1.6–1.1.9 结论保持） | B | B1/B2 既有口径；[atomics.types.generic]/3（`constexpr` 值构造）、[atomics.flag]/3（仅要求 standard-layout/trivial default ctor/deleted copy/trivial dtor，未要求 literal）；GCC 6.4 `atomic:165-189`（泛型 `_S_min_alignment`/`alignas`/值构造）、`bits/atomic_base.h:160-170`（flag；`:169` `constexpr atomic_flag(bool)` 扩展） | 17 型默认构造为用户提供的显式值初始化（A11/B1、A16/B2）：`is_trivially_default_constructible`/`is_trivial`/`is_pod`=false（GCC 6.4/宿主 std `= default` 平凡 → true）；`atomic_flag` 另因不提供 `constexpr atomic_flag(bool)`（D2/D3，ATOMIC_FLAG_INIT 载体）且默认构造非 constexpr → `is_literal_type`=false（GCC 6.4/宿主 std=true）；其余 16 型经 constexpr 值构造为 literal、与 std 一致；`is_aggregate`（C++17 探针）17 型均 0、与 GCC 6.4 同（C++14 无该 trait）；公开兼容基类 `CXX14_ATOMIC_BASE<T>` 显式值初始化非 trivial/POD | `cxx14/atomic/atomic_cxx14_type_attrs_test.cpp:TEST(...)`（`atomic_form_parity`/`atomic_literal_parity`/`atomic_base_parity` 静态断言 + `AtomicFlagDefaultAndLiteralBoundary`/`CompatBaseDefaultValueInitBoundary`）；`docs/验证/1.1.10/atomic.md` §2/§4 |

---

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/atomic/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module atomic`）。

## 3. 负向测试清单（全部 `NEG-EXPECT` 措辞无关 + `NEG-LINE`）

> 运行：`python3 tools/run_negative_tests.py --repo . --module atomic --cxx g++`
> 结果以脚本实测为准；当前 `tests/negative/atomic/` 含 25 个源文件（1.1.11 删 2 N3），下表登记主要契约点（既有 18 条 + 1.1.8 新增 #19–#20 + 1.1.9 新增 #21 + 1.1.10 新增 #22–#24；另 3 个既有兼容/访问控制负向文件见 §1.8/历史节）。

| # | 契约点 | 用例文件 | NEG-EXPECT（摘要） | 期望 |
|---|---|---|---|---|
| 1 | C6 泛型 atomic<T> 不提供（用户类型） | `neg_generic_type_not_provided.cpp` | `incomplete type/undefined template/invalid use of incomplete` | 编译失败 |
| 2 | C6 泛型 atomic<long double> 不提供 | `neg_generic_long_double_not_provided.cpp` | 同上 | 编译失败 |
| 3 | C1 memory_order 不提供 | `neg_memory_order_not_provided.cpp` | `not declared/is not a member/no member named/undeclared identifier` | 编译失败 |
| 4 | C2 `*_explicit` 不提供 | `neg_load_explicit_not_provided.cpp` | `not declared/no matching function/not a member/...` | 编译失败 |
| 5 | C2 原子操作无 order 形参 | `neg_store_order_parameter_not_provided.cpp` | `no matching function/no matching constructor/no viable/cannot convert` | 编译失败 |
| 6 | C3 thread_fence 不提供 | `neg_thread_fence_not_provided.cpp` | `not declared/not a member/no member named/...` | 编译失败 |
| 7 | C4 signal_fence 不提供 | `neg_signal_fence_not_provided.cpp` | 同上 | 编译失败 |
| 8 | C5 kill_dependency 不提供 | `neg_kill_dependency_not_provided.cpp` | 同上 | 编译失败 |
| 9 | C7 atomic_char16_t 不提供 | `neg_atomic_char16_alias_not_provided.cpp` | 同上 | 编译失败 |
| 10 | D3 ATOMIC_FLAG_INIT 不提供 | `neg_atomic_flag_init_not_provided.cpp` | `not declared/no member named/undeclared identifier/ATOMIC_FLAG_INIT` | 编译失败 |
| 11 | D1 atomic_init 不提供 | `neg_atomic_init_not_provided.cpp` | `not declared/not a member/no member named/...` | 编译失败 |
| 12 | D5 拷贝构造封印 | `neg_copy_constructor_private.cpp` | `private/within this context/no matching constructor/cannot convert` | 编译失败 |
| 13 | C8 指针算术要求完整类型 | `neg_void_pointer_arithmetic_rejected.cpp` | `incomplete type/invalid use of incomplete/void` | 编译失败 |
| 14 | 1.1.7 结构语义：`atomic<int>` 非多态（无虚函数/虚基类，`dynamic_cast<void*>` 拒绝） | `neg_atomic_int_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 15 | 1.1.7 结构语义：`atomic_flag` 非多态 | `neg_atomic_flag_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 16 | 1.1.7 结构语义：`CXX14_ATOMIC_BASE<int>` 非多态 | `neg_atomic_base_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 17 | 1.1.7 结构语义：`spinlock` 非多态（公开兼容设施，`~spinlock()` 非虚） | `neg_atomic_spinlock_not_polymorphic.cpp` | `not polymorphic` | 编译失败 |
| 18 | 1.1.7 `final` 语言语义：含 atomic 成员的 `final` 用户类不可派生（C++14 关键字语义，非库面） | `neg_atomic_final_holder_derivation.cpp` | `cannot derive from .final.\|is marked .final.` | 编译失败 |
| 19 | 1.1.8 对齐上界（B11）：标准原子类型自然对齐不越过 `max_align_t`（非 over-aligned） | `neg_atomic_not_overaligned.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 20 | 1.1.8 对齐下界/i386 ABI（B11）：`atomic<long long>` 对齐不弱于 GCC 6.4 `_S_alignment = max(sizeof, alignof)`（8） | `neg_atomic_alignment_not_weakened.cpp` | 同上 | 编译失败 |
| 21 | 1.1.9 公开面/可见性（B12，P0-1 修复锁定）：内部 shim 名 `CXX14_ATOMIC_LOAD_N_SHIM` 不得经 `cxx14::` 限定查到（默认配置与 `-DCXX14_HAS_ATOMIC_BUILTINS=0` 回退配置均拒） | `neg_atomic_shim_names_not_leaked.cpp` | `no member named\|is not a member\|has not been declared\|not declared\|does not name a type\|undeclared` | 编译失败（`NEG-STD: c++14`） |
| 22 | 1.1.10 不可拷贝（A34，P0-1 修复锁定）：`atomic<int>` 拷贝构造在 C++14 档为 deleted | `neg_cxx14_atomic_copy_ctor_deleted.cpp` | `use of deleted function\|call to deleted constructor\|attempt to use a deleted function` | 编译失败（`NEG-STD: c++14`） |
| 23 | 1.1.10 不可拷贝（A34，P0-1 修复锁定）：`atomic<int>` 拷贝赋值在 C++14 档为 deleted | `neg_cxx14_atomic_copy_assign_deleted.cpp` | `use of deleted function\|overload resolution selected deleted operator\|attempt to use a deleted function` | 编译失败（`NEG-STD: c++14`） |
| 24 | 1.1.10 不可拷贝（A34，P0-1 修复锁定）：`atomic_flag` 拷贝构造在 C++14 档为 deleted | `neg_cxx14_atomic_flag_copy_ctor_deleted.cpp` | `use of deleted function\|call to deleted constructor\|attempt to use a deleted function` | 编译失败（`NEG-STD: c++14`） |

---

## 4. 覆盖率记录（公开接口口径，三套数字）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module atomic --gate` 输出为准；本文件不固化新数字。

## 5. 先红后绿（mutation）证据

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 任务附加验证矩阵（三后端 / 回绕 / TSan / m32）

### 6.1 三后端一致性矩阵（同一组断言，三个 TU 各自编译）

| 后端 | 编译方式 | 矩阵 TEST | 结果 |
|---|---|---|---|
| 默认 `__atomic_*` | 不强制宏 | `AtomicDefaultBackend.*`（8） | PASS |
| `__sync_*` | `#define CXX14_FORCE_SYNC_BACKEND`（**仅 486+ RMW 目标**；无 cmpxchg 的 i386 上该 TU 按 B7 门控为空，不注册断言） | `AtomicSyncBackend.*`（8） | PASS |
| 自旋锁池 | `#define CXX14_FORCE_LOCK_BACKEND` | `AtomicLockBackend.*`（8） | PASS |

三 TU 期望值逐字相同（A3–A22 的基础操作/回绕/CAS/指针/flag/is_lock_free 语义），并额外拷问历史 BUG-atomic-005（FORCE_LOCK 不接管 `atomic<T*>`/`atomic_flag`）：**指针/flag 在强制后端的操作路径由独立 `LockFreeSemantics` 与指针/flag 用例锁定**。竞争 TU（`*_contention_test`，pthread 握手）覆盖 sync/lock 后端的 CAS 重试回边与自旋锁忙等路径。

### 6.2 UBSan 回绕 6 格表（`-fsanitize=undefined -fno-sanitize-recover=all`）

| 后端 | `++a`（前缀，使用返回值） | `a++`（后缀，使用返回值） | `--a` / `a--` | `+=` / `-=` 边界 |
|---|---|---|---|---|
| 默认 `__atomic_*` | **0 UB** | **0 UB** | **0 UB** | **0 UB** |
| `FORCE_SYNC_BACKEND` | **0 UB** | **0 UB** | **0 UB** | **0 UB** |
| `FORCE_LOCK_BACKEND` | **0 UB** | **0 UB** | **0 UB** | **0 UB** |

证据：`build-ub`（14 TU 全量 UBSan 构建）14/14 PASS、`grep "runtime error"` = 0；回绕用例在三个后端 TU 的 `WrapPrefixPostfixNoUb` + `arithmetic:IntPrefixAndPostfixWrapWithoutUb` 中**保留返回值**（历史缺陷只在 `int r = ++a;` 路径触发）。

### 6.3 TSan（并发/竞争）

`build-tsan`（`-fsanitize=thread -O1 -g`）构建全部 14 TU：并发计数、CAS 重试、flag 互斥临界区、seq_cst 发布-消费、sync/lock 后端竞争矩阵全部运行，**0 data race**（`WARNING: ThreadSanitizer` 计数 = 0）。

### 6.4 `-m32` 矩阵

- 默认后端：`is_lock_free` 与 `ATOMIC_LLONG_LOCK_FREE` 一致性（历史 BUG-atomic-002 的 -m32 场景）通过（`types:IsLockFreeConsistentWithMacros` 在 -m32 构建重跑）。
- 三后端矩阵在 `-m32` 下重跑：默认/sync/lock 均 PASS（sync 宽类型降级按 B4 登记）。
- **task-17 修复**：`-m32 -march=i386`（无 cmpxchg8b/486 RMW）此前 SYNC 后端链接失败
  （`__sync_fetch_and_add_4`/`__sync_val_compare_and_swap_4` 未定义）。现按 B7 降级锁池：
  `-march=i386` 构建/链接通过，`default_backend:SyncDowngradesToLockWithoutLibatomic`
  断言宏=0/is_lock_free()==false/无 libatomic 引用；`（已归档）` 已补
  `local-gcc15-o2-32-i386`、`local-gcc15-sync-64`、`local-gcc15-lock-64`、
  `local-gcc15-o2-32-sync` 四列。
- **default 后端无 486+ RMW 目标（`R3-A-S3`）**：`-m32 -march=i386/i486` 下 8 字节原子按
  `selected_backend` 逐类型降级锁池（`is_lock_free()==false`、`ATOMIC_LLONG_LOCK_FREE=1`），
  header-only 自足（无 libatomic 引用）；同目标宿主 std 无 `-latomic` 链接失败、
  加 `-latomic` 后 `is_lock_free()==1`（上游口径，不作 oracle）。R3 探针 p18：
  16 个编译点 / 8 个运行点全部 PASS。

---

## 7. 完成核对清单

- [x] 公开头每个公开名字在契约表有行：`atomic<T>` 泛型（C6）、bool/12 整型/指针特化（A1–A15）、`atomic_flag`（A16）、自由函数 8 类（A17–A22）、43 个别名（§1.5）、10 个锁宏（A9）、非标准兼容设施 5 项（§1.8）、C/D 类 13 项（§1.9）
- [x] A 类等价验证；B 类边界（B1–B11 + 1.1.9 §1.11 B12–B13 + 1.1.10 §1.13 B14）已登记并测试/说明；C/D 类与边界锁定有 27 条负向用例（1.1.7 新增 5 条见 §3 #14–#18；1.1.8 新增 2 条见 §3 #19–#20；1.1.9 新增 1 条见 §3 #21；1.1.10 新增 3 条见 §3 #22–#24）
- [x] 每契约簇有 gtest 断言（unit 75 TEST + cxx14 29 TEST，含 2-TU 链接 5 TEST；无恒真、无运行时跳过、无 detail include）
- [x] oracle 双标准差分 18/18 两侧一致；已知差异/平台量口径写明
- [x] 覆盖率 `--module atomic --gate` **PASS**（line 406/406、branch 127/127、raw 146/352；27 条 always_inline 伪影例外逐条登记）
- [x] mutation **4/4 断言级 KILLED**（回绕/is_lock_free/指针单位/flag 返回值）
- [x] `ctest -L cxx14_module_atomic` 全绿（历史 14/14；1.1.8：unit 14 + std14 5 = 19；1.1.9：unit 14 + std14 6 = 20；1.1.10 当前：unit 14 + std14 7 = 21，`ctest -R "cxx14_test_(cxx14_atomic|unit_atomic)"` 以实际输出为准）；`test_purity` PASS；0 告警（`-std=c++98 -Wall -Wextra -pedantic`）
- [x] 三后端矩阵、UBSan 6 格、TSan 0 race、ASan 0 error/leak、-m32 复核（报告 §6）
- [x] 未解决项/新发现缺陷登记：`test-rewrite-atomic.md`（git 历史归档）§6 + `test-found-bugs.md`（git 历史归档；B4 sync/-m32 宏-运行期不一致，边界登记；当前测试不判红）
- [x] 1.1.8 标准属性 / 对齐 / TLS 只读审计：P0=0（库头 0 改动）；B9–B11 登记；新 C++14 TU（6 TEST）+ 2 条 C++14 负向；详见文末「1.1.8 标准属性 / 对齐 / TLS 审查」与 `docs/验证/1.1.8/atomic.md`
- [x] 1.1.9 声明与链接（跨 TU / ODR / 可见性）审查：P0-1（shim 名泄漏）已修；P2：新增 2-TU 链接测试（5 TEST）+ 1 条 C++14 负向；B12–B13 登记；详见文末「1.1.9 声明与链接审查」与 `docs/验证/1.1.9/atomic.md`
- [x] 1.1.10 类型 / 成员 / 模板属性审查：P0-1（不可拷贝封印恢复 `= delete`）已修；P2：新增 C++14 类型属性测试（4 TEST）+ 3 条 C++14 负向；B14（默认构造值初始化 / `atomic_flag` literal 边界）登记；详见文末「1.1.10 类型 / 成员 / 模板属性审查」与 `docs/验证/1.1.10/atomic.md`

---

## 8. 1.0.3 公开面收缩（task-4）

- `CXX14_ATOMIC_FLAG_DATA_TYPE` 移入 `detail::atomic`（`CXX14_ATOMIC_FLAG_BASE::_M_i` 成员类型改限定拼写）；`atomic_pointer_ops` 移入 `detail::atomic`（`CXX14_ATOMIC_BASE<T*>` 内部限定引用）。
- **`CXX14_ATOMIC_BASE` / `CXX14_ATOMIC_FLAG_BASE` 本身按契约保留**（A2/A21/A28 等），源码拼写/ABI/布局不变；自由函数形参拼写不变。
- 负向锁定：`tests/negative/atomic/neg_atomic_flag_data_type_not_exported.cpp`、`neg_atomic_pointer_ops_not_exported.cpp`。
- 对账：`docs/API分析/api-surface/prune-report.md`。

## 9. 1.0.5 B 类处置（task-27，runtime 组）

> 输入：`docs/API分析/api-surface/classification/runtime.csv` 的 atomic **B 98 行**；逐行
> disposition 见 `docs/API分析/api-surface/b-actions/runtime.csv`（`family=atomic-*`），摘要见
> `b-actions/runtime.md` §2/§4.1。处置口径：**保留 B 502 行 / 升级 A 1 行**（全组）。

| 族 | 行数 | 处置 | 可复现边界（C++98 / platform） | 契约/测试锚点 |
|---|---:|---|---|---|
| 公开基类 `CXX14_ATOMIC_BASE<T>` / `CXX14_ATOMIC_FLAG_BASE` | 43 | 保留 B | GCC `std::__atomic_base` 对位；`atomic_fetch_*` 自由函数以基类形参拼写；**非标准公开兼容设施**（A2/A21/A28）。C++98 无 `<atomic>`；三后端（`__atomic_*`/`__sync_*`/锁池）与 MSVC `_Interlocked*` 提供同一公开基类名 | A2/A21/A28、B5；`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, PublicBaseClassIsObservable)` |
| 兼容设施 `spinlock` / `CXX14_ATOMIC_LOCK_GUARD` / `atomic_contract` | 18 | 保留 B | 头注释明确「非 C++14 公开面」；被 `smart_ptr` 等下游依赖；行为级回归、不承诺标准语义（A27–A31） | B5；`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, SpinlockLockTryLockUnlock)` 等 |
| 宏白名单 `CXX14_ATOMIC_*` | 37 | 保留 B | 后端/平台/策略宏（raw 内建映射、backend id、seq_cst 策略、`ATOMIC_*_LOCK_FREE`）；C++98 无 `std::atomic`，宏是后端选择唯一通道；值随编译器/后端/`-m32` 变化（B3/B4/B7） | A9/A21/A23；`unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, SeqCstOnlyFeatureMacro)`、`unit/atomic/atomic_lockfree_test.cpp:TEST(AtomicLockFree, MacrosAreLegalAndConsistentWithIsLockFree)` |

- 闭合：atomic B `98 = 43 + 18 + 37`。
- 1.0.5 未新增实现（原子语义 A 面已在 1.0.4 完成）；`CXX14_ATOMIC_BASE`/`FLAG_BASE` 是否彻底
  detail 化待 lead 裁决（`classification-summary.md` §7-13），本组按 B 保留。

## 1.0.7 A 类复审（runtime 组，task-33）

- 复审范围：`classification/runtime.csv` atomic 模块 A 行 106 条；逐条核对命名/用法/参数/返回/运行时效果/原子语义与 C++14 std 一致（C++98 forwarded/表示差异只核对转发与等价性）。
- 结论：106 条全部 **PASS**；未发现实现 bug。
- 对拍证据（探针 `/home/wpx/桌面/tmp/107a-probes/p_atomic.cpp`、`p_atomic2.cpp`，C++98 严格档编译运行）：
  - 构造/默认零初始化/`load`/`store`/`exchange`/CAS 成功与失败回写、`fetch_add/sub/and/or/xor` 返回旧值、`++/--`/复合赋值返回语义、`operator T()`/`operator=` 返回值、bool/指针特化；
  - 有符号整型 `INT_MAX/INT_MIN/LLONG_MAX` 回绕返回定义值、无符号回绕、`atomic<T*>` 元素单位算术（含负数/`const T*`）、`atomic_flag`/自由函数/`atomic_is_lock_free`、43 个别名映射与 8/64 位读写；
  - 拷贝封印：`atomic<int>`/`atomic_flag` 拷贝构造/拷贝赋值编译期拒绝（与 std `= delete` 同为拒绝）。
- 既有测试：`tests/unit/atomic/` 8 TU 全绿；负向 16 条全 PASS。

## 1.0.8 B 类收口（runtime 组，task-36）

> 输入：1.0.5 `b-actions/runtime.csv` atomic B 98 行（1.0.3 冻结 B 全量，无 1.0.7 降 B）；
> 逐行处置见 `docs/API分析/api-surface/b-review/runtime.csv`（runtime 组 516 行）与 `b-review/runtime.md`。

| 族 | 行数 | 1.0.8 处置 | 可复现边界 / 证据 |
|---|---:|---|---|
| `atomic-公开基类`（`CXX14_ATOMIC_BASE`/`CXX14_ATOMIC_FLAG_BASE`） | 43 | **保留 B** | 非标准公开实现基类（GCC `std::__atomic_base` 对位），`atomic_fetch_*` 自由函数以其为形参；C++98 无 `<atomic>`，后端宏/内建是唯一通道；测试 `unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, PublicBaseClassIsObservable)` |
| `atomic-宏白名单`（`CXX14_ATOMIC_*`） | 37 | **保留 B** | 后端/平台/策略宏，值随编译器/后端/`-m32` 变化；`unit/atomic/atomic_lockfree_test.cpp:TEST(AtomicLockFree, MacrosAreLegalAndConsistentWithIsLockFree)` |
| `atomic-兼容设施`（spinlock/LOCK_GUARD/atomic_contract） | 18 | **保留 B** | 头注释登记“非 C++14 公开面”，被 smart_ptr 等下游依赖；`unit/atomic/atomic_compatibility_test.cpp` 相应用例 |

- 闭合：atomic B = **98 = 0 升级 + 98 保留 B**；1.0.8 无 atomic 代码/测试改动（逐行复核无新 bug，边界可复现）。
- **不冒充 A**：以上均为非标准公开名/后端通道，不满足“与 reference 语义等价”，保留 B。

---

## 1.1.7 virtual / override / final 复核（worker-3，task-173）

> 范围：`include/cxx14/atomic/atomic.hpp`（2764 行）及 `detail/` 下 2 个转发头（`pre47_compat_include.hpp`、`traits_minimal_include.hpp`）；判定口径 `接口属性审查范围.md` §4、`docs/1.1.7计划书.md` atomic 行；逐项证据见 `docs/验证/1.1.7/atomic.md`。

- **P0 = 0（源码未改）**：`include/cxx14/atomic/**` 关键字/结构扫描：`virtual` 0 处（仅 `atomic.hpp:78` 注释提及 `__is_final`）、`override` 0 处、`final` 0 处、`CXX14_DETAIL_OVERRIDE/FINAL/IS_FINAL` 0 引用；用户声明析构仅 `~spinlock()`（`:184`，非虚）与 `~CXX14_ATOMIC_LOCK_GUARD()`（`:239`，非虚）；公开多态类/虚基类/虚析构 0。用户 `final` 类含 atomic 成员、`final` 派生等语言语义由 C++14 编译器天然保证（§3 #18、cxx14 测试）；`-Wsuggest-override` 探针 atomic-only TU 与聚合头 C++14 严格档均 0 告警，无遗漏 `override` 点。
- **结构事实（公开继承/组合）**：公开继承边 13 条，全部公有非虚：`atomic_flag : public CXX14_ATOMIC_FLAG_BASE`（`:1230`）；12 个整型特化 `atomic<T> : public CXX14_ATOMIC_BASE<T>`（`:1977`/`:2007`/`:2038`/`:2069`/`:2100`/`:2131`/`:2162`/`:2193`/`:2224`/`:2257`/`:2288`/`:2320`）。`atomic<bool>`（`:1733`，成员 `_M_base` `:1736`）与 `atomic<T*>`（`:1823`，成员 `_M_b` `:1827`）为**组合**（成员 `_M_base`/`_M_b`），`CXX14_ATOMIC_BASE<T*>` 偏特化（`:1531`）为独立可派生类；`spinlock`（`:180`）、`CXX14_ATOMIC_LOCK_GUARD`（`:235`）无基类。公开基类/兼容设施属既有 B 口径（§1.8/§9/§10，非 C++14 标准面），不判缺陷。
- **访问控制/异常规范**：拷贝/移动构造与赋值封印保持 private 未定义（`atomic_flag` `:1261` 起、`atomic<bool>` `:1812` 起、`atomic<T*>` `:1971` 起；整型特化同构）；公开基类 `value_type`/`difference_type`/值构造 public；无 `protected` 面；`noexcept` 映射为 `CXX14_DETAIL_NOEXCEPT`（1.1.5/1.1.6 已审，本轮未改）。1.1.6 MSVC x86 atomic constexpr 修复对应 `CXX14_DETAIL_CONSTEXPR` 标注保持原状。
- **trait 对拍（g++ 15.2.0 / clang++ 22.1.2，C++14）**：`atomic<int>/<bool>/<long long>/<int*>/atomic_flag`、`CXX14_ATOMIC_BASE<int>/<int*>`、`CXX14_ATOMIC_FLAG_BASE`、`spinlock`、`CXX14_ATOMIC_LOCK_GUARD<spinlock>` 全部 `is_polymorphic=0`、`has_virtual_destructor=0`、`is_abstract=0`、`is_final=0`；`std::atomic<int>/<bool>/<long long>/<int*>/std::atomic_flag` 同四项 `poly=0 / vdtor=0 / abstract=0 / final=0` 一致；`is_standard_layout`（aux evidence，不写入契约断言）：atomic 家族/基类/flag/spinlock=1、lock guard=0；`is_trivially_destructible`：atomic 家族/基类=1、spinlock/guard=0（用户析构）。
- **新增测试**：`tests/cxx14/atomic/atomic_cxx14_virtual_final_test.cpp`（495 行、3 TEST、90 处 `static_assert`、76 处 `EXPECT_*`/`ASSERT_*`；`std::` 对拍 + `__is_final`/`CXX14_DETAIL_IS_FINAL` 可见性 + `override`/`final` 组合）；`tests/unit/atomic/atomic_virtual_final_test.cpp`（252 行、3 TEST、76 处 `EXPECT_*`；C++98 结构语义 + 13 条继承边上转 + 用户派生 + 多态包装类虚析构/覆写派发）；负向 5 条（§3 #14–#18，4 条 `not polymorphic` + 1 条 final 派生拒绝；均 `NEG-STD: c++14`）。
- **验证**：g++ 15.2.0 / clang++ 22.1.2 严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude`：`tests/cxx14/atomic/` 4 TU **14/14 PASS**（constexpr 2 + noexcept 4 + traits 5 + virtual_final 3）；`tests/unit/atomic/` 14 TU **75/75 PASS**（C++98，两编译器）；负向 `run_negative_tests.py --module atomic --cxx g++/clang++ --gate` **21/21 PASS**（两编译器）；`git diff --check` rc=0。门禁：`test_purity.py --module atomic --gate` 16/16（R1–R16 全 0）；`check_contract_refs.py --module atomic` 5/5；`check_test_includes.py` PASS（1276 条 include、21 头、0 细粒度/detail）；`check_license_headers.py` total=990 bad=0；`layer_guard.py --gate` PASS（161 头、0 违规）；`platform_guard.py --gate` 10/10；`check_layout.py` PASS。未执行全量 `ctest`/`build-1.1.7`（遵守独立构建约束，由 lead 集成统一跑）。
- **B 类边界/残余风险**：① C++98/C++11 无 `override`/`final` 关键字与 `is_final` 公开 trait（既有 B 口径，`is_final` 为 C 类不提供；`CXX14_DETAIL_IS_FINAL` 在 GCC<4.7 回退 0，现代 g++/clang++ C++98 下 `__is_final` 对普通类恒 0），本模块无使用点；② `atomic<bool>`/`atomic<T*>` 组合而非继承属既有实现结构（非标准公开面不承诺基类关系），1.1.7 不改；③ `spinlock`/`CXX14_ATOMIC_LOCK_GUARD` 为非标准公开兼容设施（B5），其非虚析构/非多态为现状，不承诺标准语义；④ atomic 1.1.6 MSVC x86 constexpr 修复仅在仓库源码层保持，未在 MSVC/多机复测（由 lead 集成矩阵执行）；⑤ 未跑全量 `ctest`/覆盖率门禁。
- 报告：`docs/验证/1.1.7/atomic.md`（P0/P1/P2、真实证据、文件清单、残余风险）；1.1.6 历史报告 `docs/验证/1.1.6/atomic.md` 保留不回改。

---

## 1.1.8 标准属性 / 对齐 / TLS 审查（w118b-2，task-187）

> 范围：`include/cxx14/atomic/atomic.hpp`（2764 行）、`include/cxx14/atomic/detail/` 2 个转发头、`include/cxx14/detail/atomic/` 2 个支撑头；判定口径 `接口属性审查范围.md` §5、`docs/1.1.8计划书.md`；逐项证据见 `docs/验证/1.1.8/atomic.md`。

- **P0 = 0（库实现零改动）**：标准属性、对齐、TLS 三族在 atomic 公开面均无缺陷，`include/cxx14/atomic/**` 与 `include/cxx14/detail/atomic/**` 未改；1.1.6 MSVC x86 8 字节 load 修复（`detail/platform/compiler/msvc_atomic.hpp:24-25`，x86 8 字节 load 走 `_InterlockedCompareExchange64`）与 constexpr 修复保持原状、未回退。`P1 = 0 / P1-B = 0`；`P2 = 2`（新证据 TU + 2 条负向；契约/报告同步）。
- **标准属性（B10，零消费点）**：`atomic`/`detail/atomic` 中 `[[noreturn]]`、`[[deprecated`、`[[carries_dependency`、`CXX14_NORETURN`、`memory_order_consume`、`kill_dependency`（仅 `atomic.hpp:56` 注释）均 **0 命中**；单序 seq_cst 政策（C1 无 `memory_order`、C5 无 `kill_dependency`）下无依赖顺序/属性消费点，不伪造可选设施。平台映射 `include/cxx14/detail/platform/compiler/attributes.hpp`（T0/lead 写域，未改）在 C++14 档把 `CXX14_ALIGNAS→alignas`、`CXX14_ALIGNOF/CXX14_ALIGNOF_DIRECT→alignof`、`CXX14_NORETURN→[[noreturn]]`；C++98 档保留 `__attribute__`/`__alignof__` 扩展拼写（宏映射探针 4/4 输出确认）。诊断探针（`[[noreturn]]` 带 return、`[[deprecated]]` 调用）两编译器严格档均 rc=1 报对应 `-Werror` 诊断；`CXX14_NORETURN` 平台映射由 error/concurrency 消费、非本模块；新 TU TEST 6 以完整公开面 `-Werror` 调用作编译期哨兵。
- **对齐（B11，`_S_alignment`/over-aligned/`operator new`）**：
  - 源码消费点：`CXX14_ALIGNAS` 仅 `atomic.hpp:1284`（`struct CXX14_ALIGNAS(sizeof(__int_type)) _M_aligner { char _M_pad[sizeof(__int_type)]; };` + `_M_i`/`_M_align` union，C++14 档展开为 `alignas(sizeof(T))`）；`CXX14_ALIGNED_TYPE` 仅 `atomic.hpp:415-416`（`atomic_ops` 转发点重声明存储对齐，BUG-atomic-007；C++14 无 typedef 对齐标准拼写、保留 GNU 扩展）；`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT` 在 atomic 头 **0 使用**（不消费 `alignment_of` 分派）；裸 `alignas`/`alignof` 仅注释 `:1276-1283`。`atomic_flag` 无 `alignas`（同 GCC 6.4 `bits/atomic_base.h:152`）。
  - 基线公式：GCC 6.4 `bits/atomic_base.h:243-246` `_S_alignment = sizeof(_ITp) > alignof(_ITp) ? sizeof(_ITp) : alignof(_ITp)`；`atomic_llong` x64 8/8、i386 SysV 由 `_M_aligner` 从 ABI 自然对齐 4 抬到 8/8（避免 `-Watomic-alignment` 与跨核撕裂）；全家族 `sizeof/alignof` == 宿主 `std::atomic`、`<= alignof(max_align_t)` 非 over-aligned。
  - 探针（真实执行）：`probe_align` 8 变体（g++/clang++ × C++14/C++98 × x64/`-m32`）全编译+运行 rc=0、每份 20 断言 OK；i386 `atomic_llong size=8 align=8`、`atomic<long> 4/4`、`atomic<int*> 4/4`、`CXX14_ATOMIC_BASE<long long> 8/8`、`atomic_flag 1/1`。`probe_std_cmp` 4 变体（g++/clang++ × C++14 × x64/`-m32`）rc=0 全 `SAME`（i386 `atomic<long long> cxx14 8/8 == std 8/8`，`max(8,4)=8`）；MSVC 宿主 `std::atomic_flag` 为 4/4，本库按 GCC 6.4 基线保持 1/1，1.1.8 新 TU 只断言本库 flag 1/1、不跨宿主对拍 flag 尺寸。
  - 用户侧：新 TU 锁定 `alignas` 缓冲、`std::aligned_storage`、普通 `operator new` 分配自然对齐、`alignas(32/64)` 包装内原子成员保持原子对齐；C++14 无 aligned-new（`operator new(size_t, align_val_t)` 为 C++17），over-aligned 堆分配不由库保证、不伪造。
- **TLS（B9，载体边界）**：`atomic`/`detail/atomic` 中 `thread_local`/`__thread` **0 命中**；`spinlock_pool`（`atomic.hpp:266/277/281`）为进程级 `static locks_[]` 数组、非 TLS；`atomic_futex` 无 TLS 状态；C++14 `std::atomic` 无 TLS 公开 API，本库不新增公开 TLS API。用户侧 `thread_local cxx14::atomic<long long>` 每线程独立状态、地址不同、地址满足原子自然对齐（新 TU TEST 5，C++14 档）；C++98 无 `thread_local`（B9）。
- **测试与负向（P2-1）**：新增 `tests/cxx14/atomic/atomic_cxx14_attrs_align_tls_test.cpp`（477 行、6 TEST、14 处 `static_assert`、140 处 `EXPECT_*`、3 个 `CONTRACT:` 标记 B9–B11）；新增负向 2 条（§3 #19/#20）：`neg_atomic_not_overaligned.cpp`（上界 `alignof <= alignof(max_align_t)`，`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`，两编译器确定性失败）、`neg_atomic_alignment_not_weakened.cpp`（下界/i386 `alignof(atomic_llong) >= max(sizeof, alignof)`；不用 g++ 静默接受的 `alignas(1)` 弱对齐作负向）。
- **验证（本机真实执行；独立路径 `/tmp/w118b-2-atomic/`）**：g++ 15.2.0 / clang++ 22.1.2 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 直接编译运行 19 TU × 2 = **38/38 PASS**（每编译器 95 TEST = cxx14 20 + unit 75；旧 gtest 1.8.1 不支持 `--gtest_brief`，最终结果以无旗标运行并按 `[  PASSED  ]` 校验为准）；`run_negative_tests.py --module atomic --cxx g++/clang++` 均 **23/23 PASS**；独立 CMake/Ninja 构建 atomic 相关目标 rc=0、`ctest -R atomic --output-on-failure` **21/21 Passed**（cxx14_module_atomic 19 + smart_ptr/integration 交叉 2）；`check_contract_refs.py --module atomic` 5/5（A/B 接口契约行 26、B 边界行 16、契约标记 59/14 文件）；`test_purity.py --module atomic --gate` 16/16；`check_test_includes.py` PASS（1354 条 include、21 头、0 细粒度/detail）；`check_license_headers.py` total=1052 bad=0；`layer_guard.py --gate` PASS；`platform_guard.py --gate` 10/10 FAIL 0（含既存 R9 警告级提示；初次运行曾见 error 模块单点 FAIL、终检已 PASS，非本模块）；`check_layout.py` PASS；`git diff --check` rc=0。
- **未执行（留 lead 集成轮）**：全量 `ctest`/`build-1.1.8`；MSVC 多机矩阵（1.1.6 x86 8 字节 load 修复仅源码未改确认）；`-m32` 完整 gtest 套件（仅探针）；TSan/UBSan/ASan 复跑、覆盖率、mutation；GCC 6.4 实机（仅源码对照）。
- **B 边界 / 残余风险**：B9（TLS 载体/无公开 TLS API）、B10（标准属性零消费点）、B11（对齐：`CXX14_ALIGNED_TYPE` 保留 GNU 扩展、C++14 无 aligned-new、`atomic_flag` 无 `alignas`、`atomic<bool>/<T*>` 组合结构）均已在 §1.7 登记；`attributes.hpp` 标准拼写映射属 T0/lead 写域未改，若 lead 调整需重跑本模块探针/测试；残余风险低，新 TU 与 #19/#20 已锁定对齐上下界与公开面可用性。
- 报告：`docs/验证/1.1.8/atomic.md`（9 节：摘要、口径、三族明细、P0/P1/P2、契约同步、真实命令结果、跨模块风险、文件清单、结论）；1.1.6/1.1.7 历史报告保留不回改。

---

## 1.1.9 声明与链接（跨 TU / ODR / 可见性）审查（w118b-6，task-227）

> 范围：`include/cxx14/atomic/atomic.hpp`（2769 行）、`include/cxx14/detail/atomic/` 2 个支撑头（`atomic_futex.hpp` / `atomic_futex_platform.hpp`）、`tests/{unit,cxx14,negative}/atomic/`；口径 `接口属性审查范围.md` §6、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md`；逐项证据与命令输出见 `docs/验证/1.1.9/atomic.md`。

- **P0 = 1（已修）**：`atomic.hpp` 旧 `:1044` 的 `using namespace detail::atomic_builtin_shim;` 位于 `namespace detail` 关闭之后、`namespace cxx14` 顶层，且仅受 `#if !CXX14_HAS_ATOMIC_BUILTINS` 门控 → 在 `-DCXX14_HAS_ATOMIC_BUILTINS=0`（模拟 MSVC 默认后端/无 `__atomic_*` 内建老编译器/显式回退配置）下把 17 个内部 shim 名（`CXX14_ATOMIC_LOAD_N_SHIM`/`STORE_N`/`COMPARE_EXCHANGE_N`/`RAW_*` 等）泄漏为 `cxx14::NAME` 可查名（旧头副本探针：`cxx14::CXX14_ATOMIC_LOAD_N_SHIM` 可解析、rc=0；正常配置 rc=1）。**修复**：using-directive 移入 `namespace detail`（现 `atomic.hpp:1047`），`} // namespace detail` 移到 `#endif` 之后；审计 `detail` 7 个块与 82 处 raw 调用：76 处在 `detail` 内按未限定名消费 shim；`detail` 外 6 处全在 `class spinlock`（`:189–:219`）条件编译分支，走平台宏（`RAW_TEST_AND_SET`/`RAW_CLEAR`/`RAW_SYNC_*`）而非未限定 shim 名；`RAW_LOAD_N/STORE_N/COMPARE_EXCHANGE_N` 回退配置由 `atomic_raw.hpp` 宏显式限定 `::cxx14::detail::atomic_builtin_shim::*`。`atomic.hpp` 2764→2769 行；修后旧头副本泄漏探针两编译器均按期望编译失败。**锁定**：负向 `tests/negative/atomic/neg_atomic_shim_names_not_leaked.cpp`（§3 #21，`NEG-STD: c++14`，`NEG-LINE` 指向 `using cxx14::CXX14_ATOMIC_LOAD_N_SHIM;`），默认与回退两配置、g++/clang++ 均 `PASS`（按期望失败）；默认/回退全量负向均 **24/24 PASS**。
- **P1 = 0；B 类登记 2 项（§1.11）**：B12 = shim 可见性（上条 P0-1 的边界登记，`cxx14::detail::atomic_builtin_shim::*` 仍属 detail 内部名、不承诺公开面；负向锁定）；B13 = 全局作用域遗留 `typedef ... __cxx14_futex_ll;`（`include/cxx14/detail/atomic/atomic_futex.hpp:63`，`include/` 内唯一全局声明，注释称既有测试引用、实测 `tests/` 与 `docs/` 0 命中；被 `include/cxx14/concurrency/future.hpp:728,749` 消费；移除需同步 concurrency 写域，本轮登记不改并报 lead）。
- **声明/链接全景（无缺陷项）**：`atomic.hpp` 与 `detail/atomic` 无匿名命名空间、`extern "C"`、`extern template`、显式实例化、`friend` 注入、命名空间级 `static` 函数/变量；`spinlock_pool<Tag>::locks_` 为**类模板**静态成员（类外定义 `atomic.hpp:280-281`，弱 COMDAT 跨 TU 合并，非 ODR 违规）；命名空间作用域 `using` 声明（`detail::int_least*` 等、`using ::cxx14::detail::minimal::remove_cv`、12 处 `using __base_type::operator __integral_type`、尾部 `atomic_contract`/`atomic_futex` using）仅为名字引入、不产生实体；默认实参仅 futex 模板（既有 B/接口口径）；`atomic_contract`/`atomic_futex`/`CXX14_ATOMIC_LOCK_GUARD` 等尾部 inline 函数为弱定义；宏消费点 4 个（`ATOMIC_*_LOCK_FREE`、`CXX14_ATOMIC_*` 后端选择）均为既有接口，无新增无消费点宏。
- **P2 = 4（测试/证据/契约/报告）**：
  - 2-TU 声明/链接/ODR 目标：`tests/cxx14/atomic/atomic_cxx14_linkage_shared.hpp`（`AddressTable` 49 个函数/成员指针 + 4 个共享对象指针 = 53 字段；`run_pipeline` 期望 `15617601`、`tu2_*` 声明）、`atomic_cxx14_linkage_test.cpp`（5 TEST：地址表、流水线、共享对象地址唯一、跨 TU 写可见、futex 跨 TU）、`atomic_cxx14_linkage_test_tu2.cpp`；流水线去掉 `atomic_is_lock_free` 项加数使结果与后端无关（原 `15618317` 在 LOCK 后端差 716，已修）；5 个 TEST 均加 `// CONTRACT: atomic:A33` 标记。
  - `nm -C --defined-only` 探针（严格档 g++ 编译两 TU 对象）：主 TU `51` 个 `cxx14::` 弱符号 / **0 强符号**，第二 TU `50` 弱 / **0 强**；强符号仅测试函数与共享对象定义（`atomic_linkage_test::shared_{raw,const,target,counter,pointer}`、`main_addresses`/`tu2_*`）；两 TU 无重复强符号（公共强符号仅 `.LC0` 只读常量）。`CXX14_ATOMIC_LOCK_GUARD`/`spinlock_pool` 地址/成员函数指针 53 项逐项相等（`AddressTableMatchesAcrossTranslationUnits`）。
  - 新增负向 #21（见上）；契约：§0 计数（§1 A/B/C/D 56 行 = A33/B11/C8/D4，含兼容 5 行；§1.11 B 边界 2 行；逻辑 58 行）、§1.10 A33、§1.11 B12–B13、§3 #21、§7 清单、本 §16。
  - 报告：`docs/验证/1.1.9/atomic.md`（9 节）。
- **验证（真实执行，独立目录 `/home/wpx/桌面/tmp/cxx14-119-build-w118b6`；`flock` + `-j2`；1.1.9 基线 HEAD `966ce70c`）**：
  - g++ 15.2.0 / clang++ 22.1.2 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（gtest 1.8.1 头/静态库自建）：cxx14 **6 目标 / 25 TEST** 两编译器全 PASS（含 linkage 5/5）；unit（C++98）**14 TU / 75 TEST** 两编译器全 PASS。
  - 负向 `python3 tools/run_negative_tests.py --repo . --module atomic --cxx {g++,clang++} --jobs 2`：默认 **24/24 PASS**、回退 `--cxxflags=-DCXX14_HAS_ATOMIC_BUILTINS=0` **24/24 PASS**（两编译器各 2 轮）；#21 两配置两编译器均按期望失败。
  - 独立 CMake/Ninja（`-DBUILD_TESTING=ON`，`/home/wpx/桌面/tmp/cxx14-119-build-w118b6/cmake-atomic`）：build rc=0；`ctest -R "cxx14_test_(cxx14_atomic|unit_atomic)" --output-on-failure -j2` **20/20 Passed**（unit 14 + cxx14 6；`cxx14_module_atomic` 标签 20）。
  - 门禁：`check_contract_refs.py --repo . --module atomic` **5/5 PASS**（A/B 接口契约行 27 条、B 边界行 18 条、契约标记 73 个 / 15 文件）；`test_purity.py --module atomic --gate` **16/16 PASS**；`check_license_headers.py` total=1193 bad=0；`check_test_includes.py` PASS（1492 条 cxx14 include、0 细粒度/detail）；`platform_guard.py --gate` 10/10 FAIL 0（含既存 R9 警告级提示 2 处）；`layer_guard.py --gate` PASS（162 头/652 边/违规 0/悬空 0）；`check_layout.py` 仅 1 项既存违规 `src/libs.cpp <- <cxx14/functional/bind.hpp>`（lead 写域 `functional/bind.hpp`，非本模块改动）；`git diff --check` rc=0。
  - 三后端/回退矩阵（`-DCXX14_FORCE_SYNC_BACKEND`、`-DCXX14_FORCE_LOCK_BACKEND`/强制锁、`-DCXX14_HAS_ATOMIC_BUILTINS=0`）：本模块 cxx14 除 `constexpr` 用例（sync rc=139 段错误；lock/强制锁 1 PASS/1 FAIL，`is_lock_free()==false` 与 std 常量对拍期望不符）外全 PASS，unit 14/75 四配置全 PASS；该 `constexpr` 行为 1.1.8 即存在（旧头副本复跑同 rc），不属 1.1.9 回归；2-TU 链接 5 TEST 四配置两编译器全 PASS。
- **未执行（留 lead 集成轮）**：全量 `ctest`/`build-1.1.9`；MSVC/三机矩阵；GCC 6.4 实机（仅 `third_party/gcc-6.4/` 源码对照）；TSan/UBSan/ASan/覆盖率/mutation 复跑；`-m32` 2-TU 复跑（既有 `-m32` 探针见 1.1.6/1.1.8 报告）。
- **跨模块/接口风险**：B13 全局 `__cxx14_futex_ll` 需 lead 决定是否在 concurrency 轮次迁移（本模块只登记）；`functional/bind.hpp` 的 `check_layout` 既存项与 `platform_guard` R9 警告均非本模块；`attributes.hpp` 只读未动。1.1.6/1.1.7/1.1.8 结论保留不回退。

---

## 1.1.10 类型 / 成员 / 模板属性审查（w118b-6，task-247）

> 范围：`include/cxx14/atomic/atomic.hpp`（2781 行）、`include/cxx14/detail/atomic/` 2 个支撑头（`atomic_futex.hpp` / `atomic_futex_platform.hpp`，只读）、`tests/{unit,cxx14,negative}/atomic/`；口径 `接口属性审查范围.md` §7、`docs/1.1.10计划书.md`（类型、成员与模板属性；P0/P1/P2 定义）、`docs/铁面测试规范.md`；逐项证据与命令输出见 `docs/验证/1.1.10/atomic.md`。

- **P0 = 1（已修）**：17 型公开原子类型（`atomic_flag`、`atomic<bool>`、12 整型特化、3 指针特化）与公开兼容基类 `CXX14_ATOMIC_BASE<T>` 的拷贝构造 / 拷贝赋值 / volatile 拷贝赋值，在 C++14 档以**私有未定义**声明封印（GCC 6.4 对位为三连 `= delete`：`atomic:66-68`/`187-189`/`332-334`/`521-523` 等，`bits/atomic_base.h:164-166`/`251-253`/`582-584`）。私有未定义使 17 型 `is_trivially_copyable`=false（GCC 6.4/宿主 std=true），违反 C++14 [atomics.types.generic]/3、[atomics.flag]/3 的 "shall have deleted copy ctor / copy assignment" 语义。**修复**：新增 `CXX14_DETAIL_ATOMIC_COPY_SEAL(_Type)`（`atomic.hpp:97-106`；`#if CXX14_TT_CXX11` 展开三连 `= delete`，C++98 保留私有未定义）并在 17 处替换（`atomic_flag:1287`、`CXX14_ATOMIC_BASE` 两处 `:1544`/`:1745`、`atomic<bool>:1831`、整型/指针特化 `:1989`–`:2363`）；同步文件头与各特化处注释；`atomic.hpp` 2769→**2781 行**（+68/−56）。**锁定**：负向 #22–#24（C++14 错误形态须为 deleted，g++/clang++ 两编译器均按期望失败）；C++98 档私有未定义错误形态由既有 #12 继续锁定；`is_trivially_copyable`=true、`!is_copy_constructible/!is_copy_assignable/!is_move_constructible/!is_move_assignable` 由新 C++14 类型属性用例锁定。
- **P1 = 0；B 类登记 1 项（§1.13）**：B14 = 默认构造值初始化导致 trivial/POD 边界与 `atomic_flag` literal 边界（既有 B1/B2 与 1.1.6 结论保持；`is_trivially_default_constructible`/`is_trivial`/`is_pod`=false vs GCC 6.4/宿主 std=true；`atomic_flag` 因不提供 `constexpr atomic_flag(bool)` 扩展且默认构造非 constexpr → `is_literal_type`=false vs GCC 6.4/宿主 std=true；其余 16 型 literal 与 std 一致；`is_aggregate` 探针 17 型均 0 与 GCC 6.4 同）。**复判记录**：初版曾拟将 `atomic_flag()` 改 `CXX14_DETAIL_CONSTEXPR` 作为 P0-2 对齐 `is_literal_type`；复核 [atomics.flag]/3 未要求 literal（仅 standard-layout/trivial default ctor/deleted copy/trivial dtor），GCC 6.4 的 literal 来自公开扩展 `constexpr atomic_flag(bool)`，且 1.1.6 报告明确「C++14 不要求 `atomic_flag()` constexpr，保持不加」→ 撤回该改动，归 B14，不改 1.1.6 结论。
- **类型 / 成员 / 模板属性全景（无其他缺陷项）**：17 型 `is_standard_layout`=1、`is_trivially_destructible`=1、`is_empty`=0、`is_final`=0、`is_polymorphic`=0、`is_abstract`=0、`has_virtual_destructor`=0、尺寸/对齐（flag 1/1、bool 1/1、int 4/4、long long 8/8、T* 8/8、const int* 8/8）与 GCC 6.4/宿主 std 一致；`is_nothrow_default_constructible`=1、`is_nothrow_destructible`=1、`is_nothrow_copy_constructible`=0（不可拷贝）；`is_aggregate`（C++17 探针）均 0；`atomic_flag` 无值构造/`ATOMIC_FLAG_INIT`（D2/D3，既有）；公开兼容基类 `CXX14_ATOMIC_BASE<T>` 显式值初始化非 trivial/POD（B14）。公开头 0 变量模板、0 公开静态数据成员、0 `final`/虚成员；模板参数/默认实参/偏特化（整型/指针/`bool`/`atomic_flag`）为既有接口（§1.1–§1.4）；`spinlock`/`CXX14_ATOMIC_LOCK_GUARD`/`atomic_contract` 为非 C++14 公开兼容设施（A27–A31，不判 P0）；`atomic_futex` 模板默认实参 `0x80000000` 为既有 B 边界。C++98 档行为未变（`#if CXX14_TT_CXX11` 外原实现；新测试 4 TEST 在 C++98 下不实例该宏分支、既有 unit 14 TU/75 TEST 全过）。
- **P2 = 4（测试 / 契约 / 报告）**：
  - 新增 C++14 用例 `tests/cxx14/atomic/atomic_cxx14_type_attrs_test.cpp`（304 行，4 TEST，77 处 `static_assert`/25 处 `EXPECT_*`/`ASSERT_*`，`// CONTRACT: atomic:A34, atomic:B14`）：`DefaultValueInitAndClearBoundary`（17 型默认值初始化/清零、非平凡默认构造边界与 std 对拍、`atomic_flag` 非 literal 锁定）、`AtomicFlagDefaultAndLiteralBoundary`（flag 默认清零/状态机/与 std::atomic_flag 值语义对拍、literal 边界）、`NonCopyableValueAssignmentStillWorks`（不可拷贝/不可移动 trait 矩阵、`operator=` 值赋值与 `++` 返回值、基类赋值仍可用）、`CompatBaseDefaultValueInitBoundary`（`CXX14_ATOMIC_BASE<int>`/`<int*>` 值初始化语义与布局/非 trivial 边界）。
  - 新增 C++14 负向 3 条（§3 #22–#24）：`neg_cxx14_atomic_copy_ctor_deleted.cpp`、`neg_cxx14_atomic_copy_assign_deleted.cpp`、`neg_cxx14_atomic_flag_copy_ctor_deleted.cpp`；`NEG-STD: c++14` + `NEG-EXPECT` + `NEG-LINE`，两编译器均按期望编译失败（错误原因为 deleted）。
  - 契约：§0 计数（2781 行、8 TU/29 TEST、负向 27、1.1.10 快照 57 行 = A34/B11/C8/D4，不含兼容 52 行；B 边界 B12–B14 三行，逻辑 60 行）、1.1.10 变更行、§1.1 A1/A16/D5 边界注记、§1.12 A34、§1.13 B14、§3 #22–#24、§7、本 §1.1.10 节。
  - 报告：`docs/验证/1.1.10/atomic.md`（9 节 + 附录）。
- **验证（真实执行，本机独立构建 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b6-atomic`，`flock` + `-j2`；1.1.10 工作树 HEAD `c64f4bf7`）**：
  - g++ 15.2.0 / clang++ 22.1.2 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（gtest 1.8.1 头/静态库）：cxx14 **7 目标 / 8 TU / 29 TEST** PASS；unit（C++98）**14 TU / 75 TEST** PASS（42/42 PASS，0 告警）。
  - 负向 `python3 tools/run_negative_tests.py --repo . --module atomic --cxx {g++,clang++}`：**27/27 PASS**（两编译器），#22–#24 错误原因均为 deleted。
  - 独立 CMake/Ninja（`-G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`）：configure rc=0、build rc=0（49 步）；`ctest -R "cxx14_test_(cxx14_atomic|unit_atomic)" --output-on-failure -j2` **21/21 Passed**（unit 14 + cxx14 7；`cxx14_module_atomic` 标签 21，`cxx14_std14` 7）。
  - 门禁：`check_contract_refs.py --repo . --module atomic` **5/5 PASS**（A/B 接口契约行 28 条、B 边界行 19 条、标记 74 个 / 16 文件）；`test_purity.py --module atomic --gate` **16/16 PASS**（R1–R16 全 0）；`check_license_headers.py` total=1299 bad=0；`check_test_includes.py` PASS（1622 条 cxx14 include、0 细粒度/detail）；`platform_guard.py --gate` 10/10 FAIL 0；`layer_guard.py --gate` PASS（162 头/654 边/违规 0/悬空 0）；`check_layout.py` 仅 1 项既存违规 `src/libs.cpp <- <cxx14/functional/bind.hpp>`（非本模块改动）；`git diff --check` rc=0。
  - GCC 6.4 基准对照：`third_party/gcc-6.4/include/c++/6/atomic`（bool `:58-68`、泛型 `:165-189`、`T*` `:324-334`、整型 `:514-` 起）与 `include/c++/6/bits/atomic_base.h`（`atomic_flag :160-170`、`__atomic_base :238-253`、`__atomic_base<_PTp*> :565-584`）；以 `g++ -std=c++14 -nostdinc++ -isystem third_party/gcc-6.4/include/c++/6 -isystem third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6` 编译同一 trait 探针，与修后头逐字段对拍：仅 `triv`（17 型）、`tdc`（17 型）、`lit`（flag）差异（即 B14），其余 40+ 字段全一致。
- **未执行（留 lead 集成轮）**：全量 `ctest`/`build-1.1.10`；MSVC/三机矩阵；GCC 6.4 实机（仅 `third_party/gcc-6.4/` 源码对照与 `-nostdinc++` 探针）；三后端/回退矩阵全量复跑（1.1.9 既有矩阵结论保留，本轮未复跑）；TSan/UBSan/ASan/覆盖率/mutation 复跑；`-m32` 复跑。
- **跨模块/接口风险**：无新增跨模块依赖；未改 `include/cxx14/detail/platform/**`、其它模块头、`attributes.hpp`、CMake、`docs/验证/1.1.10/README.md`。1.1.6–1.1.9 结论（B1/B2/B8/B11–B13、A33、D2/D3 等）保持不回退；`atomic_futex` 模板默认实参（B 边界）与 `sync/lock` 后端 `constexpr` 既存行为（1.1.8 已登记）不在本模块修复范围。

## 20. 1.1.11 负向测试修订（lead 接续）

> 输入：`docs/1.1.11计划书.md` §2/§3、`接口属性审查范围.md` §8、1.1.10 基线 27 条。详细分类/依据/验证见 `docs/验证/1.1.11/atomic.md`。

- **结论**：27 条 → **25 条**；**N1 11 / N2 14 / N3 2 删**；N3 清零；库源码/正测/CMake 0 改动。
- **N3 删除 2 条**：`neg_atomic_flag_data_type_not_exported.cpp`（锁 `CXX14_ATOMIC_FLAG_DATA_TYPE` 不导出）、`neg_atomic_pointer_ops_not_exported.cpp`（锁 `atomic_pointer_ops` 不导出）——均为 1.0.3 公开面收缩政策项，非 C++14 要求；§1.8 公开面事实保留，取消负向锁定。
- **N2 14 条**：C++11/20 设施或 C++98 兼容面边界——`atomic_char16_alias`、`atomic_flag_init`、`atomic_init`、`atomic_shim_names_not_leaked`、`conversion_member_pointer_const_form`、`copy_constructor_private`、`generic_long_double`、`generic_type`、`kill_dependency`、`load_explicit`、`memory_order`、`signal_fence`、`store_order_parameter`、`thread_fence`；均写替代/边界。
- **N1 11 条**：对齐上/下界、非多态（base/atomic_int/atomic_flag/spinlock）、final 派生、C++14 拷贝删除 3 条、`void*` 算术拒绝；均补 C++14 依据。
- **验证**：`run_negative_tests.py --module atomic --cxx g++` **25/25 PASS**、clang++ **25/25 PASS**；`check_contract_refs.py --module atomic` 5/5 PASS；`test_purity.py --module atomic --gate` 16/16 PASS；`ctest -R atomic` **25/25 PASS**；`git diff --check` rc=0。
- **未执行**：独立三机（发布口径统一）；1.1.0–1.1.10 历史轮次；库/正测/CMake 零改动。
