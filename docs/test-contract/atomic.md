# 契约文件 · atomic（测试重写 task-53）

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `atomic`（聚合头 `#include <cxx14/atomic/atomic.hpp>`） |
| 公开头文件 | `include/cxx14/atomic/atomic.hpp`（1 个，2,641 行；无 `detail/` 公开子目录；不计伞头）。文件内含**非标准内部/兼容设施**（`spinlock`/`CXX14_ATOMIC_LOCK_GUARD`/`atomic_contract`/`detail::refcount_ops`），单独登记在 §1.8，不冒充 C++14 公开面 |
| 标准依据 | C++14 **[atomics.types.generic]** 29.5、**[atomics.types.operations]** 29.6、**[atomics.flag]** 29.7、**[atomics.fences]** 29.8（本库 C 类不提供）、**[atomics.order]** 29.3（C 类）、**[atomics.lockfree]** 29.4；GCC 6.4 libstdc++ `<atomic>`/`bits/atomic_base.h` 的 C++14 分支语义；cppreference `std::atomic` C++14 页面 |
| 兼容性分类来源 | `docs/cxx14兼容说明.md`、`docs/cxx14差分-04-并发套件.md`（§0/§6 单序政策与后端矩阵）、`docs/cxx14模拟-04-并发套件.md` |
| 测试目录 | `tests/unit/atomic/`（14 个 gtest TU + `oracle/` 资产：1 组双标准差分 18 用例、三后端矩阵、竞争矩阵）、`tests/negative/atomic/`（14 条负向） |
| 负责任务 | task-53 / 基线 `feat/test-rewrite` `444c0f3`（move 合并后 tip） |
| 完成状态 | **已完成**（2026-12-03）：契约 52 行（A 29 / B 9 / C 9 / D 5；A 含 5 项非标准兼容设施，别名 36 个分 5 组列于 §1.5）；gtest **73 TEST / 550 断言**（宏展开后）全绿；oracle 双标准 **18/18 用例等值**；负向 **14/14 PASS**；覆盖率 **line 406/406 = 100%、branch（v1.3 arm 并集）127/127 = 100%、raw branch 146/352**，**例外登记 27 条**（全部 `CXX14_ALWAYS_INLINE` 声明行 gcov 伪影，逐条登记）；mutation **KILLED ×4**（断言级）；三后端矩阵 **8×3 TEST 全绿**、UBSan **0 UB**、TSan **0 race**、ASan **0 error/leak**；`test_purity`/`test_scope_matrix` PASS |
| 背景（为什么重写） | 旧测试 line 95.9% / branch 100.0% 仍逃逸 5 条缺陷（2×P1）：有符号 `++/--/+=/-=` 回绕 UB、`-m32` `ATOMIC_LLONG_LOCK_FREE` 与 `is_lock_free()` 矛盾、`__glibcxx_assert` 泄漏、sync 后端非原子 load/store、FORCE_LOCK 不接管指针/flag。**分支覆盖 ≠ 行为正确**：本重写补语义维度（回绕返回值、宏/运行期一致性、三后端同断言、`-m32`、UBSan/TSan） |

---

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界写明并测试）；C = C++14 标准要求但 C++98 无法诚实模拟（显式不提供，负向证明）；D = C++11/14 后废弃/移除（不提供，负向证明）。
> 异常保证：C++14 `std::atomic` 全部成员 `noexcept`；C++98 无 `noexcept` 语法，本库行为不抛异常（后端内建/内联，不依赖宿主 `std::atomic`）。
> 复杂度：全部操作 O(1)（无锁后端为单条 RMW；锁后端为一次自旋锁池临界区；`is_lock_free()` 编译期常量）。

### 1.1 类型与通用契约（[atomics.types.generic] 29.5）

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A1 | `template<> struct atomic<bool>`：`atomic() / atomic(bool) / ~atomic() / operator= / operator bool / is_lock_free / store / load / exchange / compare_exchange_weak / compare_exchange_strong / value_type=bool` | A | 29.5, 29.6.1–29.6.5 | bool 特化具备标准成员集；无 fetch/算术成员（标准如此） | 拷贝构造/赋值私有封印（标准要求不可拷贝）；默认构造零初始化见 B1 | `types_test:BasicLayout/value...`、`basic_ops:BoolSpecialization` | `[x]` |
| A2 | 整型特化（12 个，经 `CXX14_ATOMIC_BASE<T>`）：`atomic<char/signed char/unsigned char/short/unsigned short/int/unsigned int/long/unsigned long/长整型(2)/wchar_t>` | A | 29.5 表 145/146 | 每个整型特化完整可用；成员经基类继承 | 长整型用平台 `long long` 载体（`atomic_llong`/`atomic_ullong` 的 `value_type`）；C++98 无 `char16_t/char32_t` 见 C7 | `types_test:ThirtySixAliasesMapToExpectedSpecializations`、`basic_ops:IntegralTypesRoundtrip`、三后端 `BasicIntegralOps` | `[x]` |
| A3 | `void store(T) / T load() const / T exchange(T)` | A | 29.6.1/29.6.2/29.6.6 | store 后 load 必须可见；exchange 返回**旧值**并写入新值 | 单 seq_cst 强序（C1 类） | `basic_ops:IntegralTypesRoundtrip`、oracle `int_store_load/int_exchange`、三后端 `BasicIntegralOps` | `[x]` |
| A4 | `bool compare_exchange_weak(T& expected, T desired)` / `bool compare_exchange_strong(T& expected, T desired)` | A | 29.6.5 | 成功：写入 desired、expected 不变、返回 true；失败：**expected 回写当前值**、值不变、返回 false | weak 允许伪失败（本实现不主动制造伪失败，属合法实现选择） | `basic_ops:CompareExchangeIntegral/PointerAtomicCompareExchange`、oracle `int_cas_success/failure/free_functions`、三后端 `CasFailurePaths` | `[x]` |
| A5 | `T fetch_add(T) / T fetch_sub(T)` | A | 29.6.6 | 返回**旧值**；整型按二补回绕（见 A7） | — | `arithmetic:FetchOpsReturnOldValue`、oracle `int_fetch_ops` | `[x]` |
| A6 | `T fetch_and/fetch_or/fetch_xor(T)` | A | 29.6.6 | 返回旧值，按位运算写回 | — | `arithmetic:FetchOpsReturnOldValue`、oracle `int_fetch_ops` | `[x]` |
| A7 | `operator++() / operator++(int) / operator--() / operator--(int) / operator+= / operator-= / operator&= / operator\|= / operator^=` | A | 29.6.6 | 前缀/复合赋值返回**新值**，后缀返回**旧值**；有符号整型在 INT_MAX/INT_MIN/LONG_MAX/LONG_MIN/LLONG 边界按二补回绕、**使用返回值时也不得 UB**（BUG-atomic-001 回归）；无符号自然回绕 | 无 `operator*//%=`（标准整型原子无此成员） | `arithmetic:IntPrefixAndPostfixWrapWithoutUb/LongPrefixAndPostfixWrap/LongLongPrefixAndPostfixWrap/UnsignedWrap/CompoundAssignmentsReturnNewValue/BitwiseCompoundAssignments`、三后端 `WrapPrefixPostfixNoUb`、**UBSan 6 格表**（§6.2） | `[x]` |
| A8 | `T operator=(T)`（返回写入值）与 `operator T() const`（load 转换） | A | 29.6.1 | 赋值返回写入值；转换运算符返回当前值 | — | `types_test:AssignmentAndConversionOperators`、oracle `int_assign_and_conversion` | `[x]` |
| A9 | `bool is_lock_free() const` + 10 个 `ATOMIC_*_LOCK_FREE` 宏 | A | [atomics.lockfree] 29.4 | **宏=2 ⇒ is_lock_free()==true；宏=0 ⇒ false**（BUG-atomic-002 回归）；`atomic_is_lock_free(ptr)` 与成员一致；`-m32` 下 `atomic<long long>` 必须一致 | 后端相关取值见 B3/B4；宏值依平台（x86-64 全 2） | `types_test:LockFreeMacrosAreDefinedAndLegal/IsLockFreeConsistentWithMacros`、三后端 `LockFreeSemantics`、oracle `is_lock_free`、`-m32` 构建全矩阵 | `[x]` |
| A10 | 兼容成员 `value_type` / `difference_type` | A | 非 GCC 6.4 原文（C++17 才标准化，旧自研版已公开，下游依赖） | 整型特化：`value_type=difference_type=底座整型`；指针特化：`value_type=T*`、`difference_type=ptrdiff_t`；`atomic<bool>::value_type=bool` | 旧公开面兼容成员（头注释标注） | `types_test:ValueTypeAndDifferenceType` | `[x]` |
| A11 | 默认构造 `atomic()`（零初始化） | **B** | 29.6.1（C++14 默认构造不初始化，需 `atomic_init`/`ATOMIC_VAR_INIT`） | 本库默认构造**值初始化**：整型 0 / bool false / 指针空 / flag clear | **文档化差异**：比 C++14 更确定（不是缺陷）；D1/D2 因此不需要 | `types_test:DefaultConstructionGivesDeterministicValue` | `[x]` |
| A12 | `template<typename T> struct atomic;`（**泛型主模板**） | **C** | 29.5（标准对 trivially-copyable 任意 T 提供） | C++98 无法判定 trivially-copyable，泛化实现会破坏原子性保证 → 主模板**只声明不定义**；`atomic<X>` 对未特化 X 是不完整类型 | 可用类型仅 bool/整型/指针（A1/A2/A13） | 负向 `tests/negative/atomic/neg_generic_type_not_provided.cpp`、`tests/negative/atomic/neg_generic_long_double_not_provided.cpp` | `[x]` |

### 1.2 指针特化 `atomic<T*>`（[atomics.types.generic]）

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A13 | `atomic<T*>`：构造/`operator=`/`operator T*`/`is_lock_free`/`store/load/exchange`/`compare_exchange_weak/strong` | A | 29.5, 29.6 | 指针值原子读写与 CAS；expected 失败回写 | `void`/函数/不完整类型指针的**算术**被静态检查拒绝（C6） | `basic_ops:PointerAtomicLoadStoreExchange/PointerAtomicCompareExchange`、`pointer_test:*`、oracle `pointer_cas`、三后端 `PointerAtomicOps` | `[x]` |
| A14 | `T* fetch_add(ptrdiff_t) / T* fetch_sub(ptrdiff_t)`、`operator++/--`（前后缀）、`operator+=/-=` | A | 29.6.6 | **以元素为单位**（内部 ×`sizeof(T)`）：返回新/旧指针；指针算术语义与 `p + n` 一致 | `std::atomic<T*>` 的 `operator+/-` 不存在（标准也无），不提供 | `pointer_test:FetchAddSubUsesElementUnits/IncDecOperators/CompoundAssignments`、oracle `pointer_fetch_add_sub/pointer_incdec_compound`、三后端 `PointerAtomicOps`、竞争 TU | `[x]` |
| A15 | 指针特化 `value_type`/`difference_type` | A | 29.5 | `value_type=T*`；`difference_type=ptrdiff_t` | 同 A10 兼容成员说明 | `pointer_test:FetchAddSubUsesElementUnits`（sizeof 关系断言） | `[x]` |

### 1.3 `atomic_flag`（[atomics.flag] 29.7）

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A16 | `atomic_flag`：默认构造 / `bool test_and_set()` / `void clear()` | A（构造为 B） | 29.7 | `test_and_set` 返回**旧值**并把 flag 置位；`clear` 清零；同一 flag 多次 test_and_set 幂等 | **B2**：C++14 默认构造不初始化（必须 `ATOMIC_FLAG_INIT`），本库默认构造即 clear（文档化差异）；拷贝构造/赋值私有封印 | `flag_test:TestAndSetStateMachine/IndependentInstances/MutexProtocolSingleThread`、oracle `flag_ops`、三后端 `AtomicFlagOps`、竞争矩阵（flag 互斥） | `[x]` |

### 1.4 自由函数（[atomics.types.operations] 29.6 / [atomics.flag] 29.7）

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A17 | `bool atomic_flag_test_and_set(atomic_flag*)` / `void atomic_flag_clear(atomic_flag*)` | A | 29.7 | 转调成员，语义同 A16 | 非 `_explicit` 形态（单序政策，无 order 形参） | `flag_test:FreeFunctions`、oracle `flag_ops` | `[x]` |
| A18 | `bool atomic_is_lock_free(const atomic<T>*)` | A | 29.6.4 | 与成员 `is_lock_free()` 一致 | — | `types_test:IsLockFreeConsistentWithMacros`、oracle `is_lock_free` | `[x]` |
| A19 | `void atomic_store(atomic<T>*, T) / T atomic_load(const atomic<T>*) / T atomic_exchange(atomic<T>*, T)` | A | 29.6.1/2/6 | 转调成员 | 整型 `atomic_fetch_*` 的自由函数形参是 `CXX14_ATOMIC_BASE<_ITp>*`（见 A21 说明） | `basic_ops:FreeFunctionsOnIntegral`、oracle `int_free_load_store_exchange` | `[x]` |
| A20 | `bool atomic_compare_exchange_weak/strong(atomic<T>*, T* expected, T desired)` | A | 29.6.5 | expected 失败回写语义（A4） | — | `basic_ops:CompareExchangeIntegral`、oracle `int_cas_free_functions` | `[x]` |
| A21 | `T atomic_fetch_add/sub/and/or/xor(CXX14_ATOMIC_BASE<T>*, T)`（整型专用） | A | 29.6.6 | 返回旧值；形参接受 `atomic<整型>*`（派生到基类转换），也可直接作用于基类 | 非 GCC 原文形参（GCC 6.4 同形参），头注释标注"非 CXX14 标准面细节" | `arithmetic:FetchOpsReturnOldValue`（自由函数 5 连测） | `[x]` |
| A22 | `T* atomic_fetch_add/sub(atomic<T*>*, ptrdiff_t)` | A | 29.6.6 | 元素单位指针算术（A14） | — | `pointer_test:FetchAddSubUsesElementUnits`、三后端 `PointerAtomicOps` | `[x]` |

### 1.5 类型别名（[atomics.types.generic] 表 146；36 个 = 标准 37 个别名剔除 char16_t/char32_t 两个 C 类）

> 每个别名必须指向对应 `atomic<底座类型>` 的同一类型；`types_test:ThirtySixAliasesMapToExpectedSpecializations`
> 用"仅接受 `atomic<底座>*` 的重载"逐个编译期校验（映射错误 = 测试编译失败），并实例化读写。
> 负向证明 `atomic_char16_t` 不提供（C7）。

| 组 | 别名（共 36） | 类 | 测试 |
|---|---|---|---|
| bool + 字符 | `atomic_bool`、`atomic_char`、`atomic_schar`、`atomic_uchar`、`atomic_wchar_t` | A | 同上 |
| 短/整/长/长整 | `atomic_short`、`atomic_ushort`、`atomic_int`、`atomic_uint`、`atomic_long`、`atomic_ulong`、`atomic_llong`、`atomic_ullong` | A | 同上 |
| least | `atomic_int_least8/16/32/64_t`、`atomic_uint_least8/16/32/64_t`（8） | A | 同上 |
| fast | `atomic_int_fast8/16/32/64_t`、`atomic_uint_fast8/16/32/64_t`（8） | A | 同上 |
| 指针宽度/极值 | `atomic_intptr_t`、`atomic_uintptr_t`、`atomic_size_t`、`atomic_intmax_t`、`atomic_uintmax_t`、`atomic_ptrdiff_t`（6） | A | 同上 |

### 1.6 单一 seq_cst 强序模型（[atomics.order] 29.3 的 B 类收口）

| # | 接口/语义 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|
| A23 | 全部原子操作等价 `memory_order_seq_cst`（特性宏 `CXX14_ATOMIC_SEQ_CST_ONLY=1` 明示） | **B** | 29.3 | 提供**单一全序**：同线程顺序一致、跨线程发布-消费可见性、RMW 单序 | **近似边界**：没有 relaxed/acquire/release/acq_rel 的弱序表现（显式接口 C1–C2 不提供）；所有操作强于或等于 seq_cst 要求（合法） | `concurrency:ConcurrentFetchAdd/CasRetry/FlagSpinlock/SeqCstPublication`、oracle `seq_cst_single_thread_order`、TSan 0 race（§6.3） | `[x]` |
| A24 | 多线程安全性（数据竞争自由） | A | [intro.races] | 同一 atomic 对象并发 RMW/load/store 无数据竞争；seq_cst 发布-消费成立 | 并发测试用 mutex+condvar 确定性握手（禁止 sleep） | `concurrency:*`（pthread，4/8 线程）、`*_contention_test`（TSan 目标）、TSan 0 race | `[x]` |
| A25 | `atomic<bool>` 无 fetch/算术成员（标准如此） | A | 29.6.6 注 | 误用必须编译失败 | 同标准 | `basic_ops:BoolSpecialization`（成员集）+ 编译期约束由标准成员表保证 | `[x]` |
| A26 | `atomic<T*>` 指针算术要求完整对象类型 | A | 29.6.6 + [expr.add] | `atomic<void*>`/函数/不完整类型指针的 fetch_add 必须编译失败 | 同标准（本库用编译期静态检查拒绝） | 负向 `neg_void_pointer_arithmetic_rejected` | `[x]` |

### 1.7 B 类边界（已文档化，不判缺陷；逐条测试/登记）

| # | 契约点 | 类 | 边界说明（原因） | 测试/登记 |
|---|---|---|---|---|
| B1 | 默认构造值初始化（整型 0/bool false/指针空） | B | C++14 的 `atomic<T>` 默认构造不初始化；本库给确定值（更安全、但非标准语义）。见 A11 | `types_test:DefaultConstructionGivesDeterministicValue` |
| B2 | `atomic_flag` 默认构造即 clear | B | C++14 依赖 `ATOMIC_FLAG_INIT`；本库删除该宏（D3）后必须给出确定状态。见 A16 | `flag_test:TestAndSetStateMachine`、三后端 `AtomicFlagOps` |
| B3 | `is_lock_free()`/宏取值随**后端**变化 | B | LOCK 后端：全部宏=0、`is_lock_free()==false`（自旋锁池实现，如实反映）；默认 `__atomic_*` 后端：取编译器权威宏 + `__atomic_always_lock_free` 编译期判据（两者同源，A9 断言一致）；SYNC 后端：不宽于指针宽度恒 true（`__sync` RMW 无锁）；**SYNC 后端仅当目标支持 4 字节原子 RMW（`__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4`，486+）时可用**，否则整体降级 LOCK（见 B7） | 三后端 `LockFreeSemantics`、`-m32`/`-march=i386` 构建 |
| B4 | SYNC 后端宽于指针类型（`-m32` 的 8 字节整型）降级锁池 | B | `-m32` 上 `__sync_*` 对 8 字节类型不做原子 load/store（读会分两次 32 位），故降级锁池：`is_lock_free()==false`。**宏仍取编译器 `__GCC_ATOMIC_*_LOCK_FREE` 权威值（`-m32` 为 2）**，二者在"宏=2 但非 `__atomic` 代码路径"这一后端组合下不一致——**已知边界（task-53 新发现，登记 `test-found-bugs.md`（git 历史归档））**：仅 `-DCXX14_FORCE_SYNC_BACKEND` + `-m32` + 8 字节类型组合；默认后端（生产路径）无此矛盾（BUG-atomic-002 已修） | 报告 §6.4 `-m32` 矩阵证据；默认构建矩阵测试只按 B3 断言 |
| B5 | 公开头内非标准内部/兼容设施（§1.8） | B | 非 C++14 公开面（头注释明确），但被 `smart_ptr` 等下游依赖；行为级回归，不承诺标准语义 | `compat_facilities_test` |
| B6 | MSVC 后端（`_Interlocked*`）在 x86/x64 的 1/2/4/8 字节恒无锁 | B | 非 `__atomic_*` 编译器的替代后端；六机矩阵 MSVC 覆盖（本机 linux 不执行该分支，由平台门禁/Windows 机验收） | `std_deps_guard`/六机验收口径（本机不可执行分支，登记） |
| B7 | 无 486+ RMW 目标（`-march=i386` 等）的 SYNC 后端**降级锁池** | B | task-17（狩猎 P1-2 修复）：`__sync_*` 在无 `cmpxchg` 的 i386 上只能生成 libatomic 调用，而本库 header-only 不链接 libatomic → 链接失败。现由 `__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4` 判据把 **SYNC 后端整体降级 LOCK**：宏全 0、`is_lock_free()==false`、语义仍 seq_cst、**不产生任何 libatomic 引用**。有 486+ RMW 目标（el6 i686/x86_64/ARMv7+）行为不变；`CXX14_ATOMIC_SYNC_ACTIVE` 公开宏供消费方门控 | `default_backend:SyncDowngradesToLockWithoutLibatomic`（仅 i386 编译）、`-march=i386` 矩阵构建/链接通过 |
| B8 | `atomic<T>`/`atomic_flag` 的 **trivially destructible**（C++14 [atomics.types.generic] 要求） | A（修复项） | task-17（狩猎 P2-2 修复）：删除全部用户定义空析构（改隐式析构）→ 标准/非标准模式均 trivial；`std::is_trivially_destructible` 断言由 C++14 消费者与 `types_test` 的编译器内建编译期断言双覆盖。默认构造仍值初始化（B1，非平凡默认构造是 B1 的实现代价） | `types_test` 编译期断言（GCC/Clang 内建）、win11 `std::is_trivially_destructible` 矩阵 |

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
| D4 | `volatile` 原子操作（`volatile atomic<T>` 的成员调用） | D | C++20 弃用/移除 volatile 原子访问 | `tests/negative/atomic/neg_volatile_atomic_store_not_provided.cpp` |
| D5 | 拷贝构造 / 拷贝赋值 | D（标准要求不可拷贝） | [atomics.types.operations]：atomic 不可拷贝 | `tests/negative/atomic/neg_copy_constructor_private.cpp` |

---

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧（-std=c++14） | 被测侧 TU（-std=c++98） | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | A3/A4/A5/A6/A7/A8/A9/A13/A14/A16/A19/A20/A21/A22 的可观察等价语义 | `oracle/atomic_diff_cases.hpp`（`ATOMIC_DIFF_CASE_LIST`，**18 项**） | `oracle/atomic_diff_stdref.cpp`（只 include `<atomic>`+`<climits>`+ 用例表） | `atomic_diff_test.cpp`（include `<cxx14/atomic/atomic.hpp>` + 用例表） | **无值差异对拍项**；平台相关量 `is_lock_free` 的 aux 用 `ATOMIC_DIFF_AUX_DYNAMIC` 哨兵只做双侧对拍、不写死数值（理由见下） |

**用例**（18）：`int_store_load / int_exchange / int_assign_and_conversion / int_fetch_ops / int_prefix_postfix_wrap / int_compound_assign_wrap / int_cas_success / int_cas_failure / int_cas_free_functions / int_free_load_store_exchange / bool_ops / pointer_fetch_add_sub / pointer_incdec_compound / pointer_cas / flag_ops / wide_ll_fetch_and_wrap / is_lock_free / seq_cst_single_thread_order`。每项写死 `check`（返回值）与 `aux_check`（附加观测），两侧逐名/同值比对；表规模哨兵 ≥18 防截断。

**口径说明（为什么没有 known-diff 值表）**：
1. **默认构造零初始化**（B1）不进用例表：std 侧默认构造未初始化，用例全部显式构造初始化，两侧语义同一。
2. **`atomic_flag` 默认状态**（B2）不进用例表：两侧都先 `clear()` 再 test_and_set；`ATOMIC_FLAG_INIT` 是 D3（std 侧用默认构造 + clear 即合法）。
3. **`is_lock_free` 数值**按平台实现定义：契约要求"同机同平台两个实现取值一致（x86-64/arm64/32 位 cmpxchg8b 场景）"，用例做**双侧对拍**而非硬编码；若某平台宿主 std 与 cxx14 判定不同，测试会 FAIL（这正是要暴露的偏离），不允许静默白名单。
4. 弱序/`_explicit`/fence 接口为 C 类不提供，不进用例表（负向证明）。

---

## 3. 负向测试清单（14 条，全部 `NEG-EXPECT` 措辞无关 + `NEG-LINE`）

> 运行：`python3 tools/run_negative_tests.py --repo . --module atomic --cxx g++`
> 结果：**14/14 PASS**（全部编译失败且诊断命中措辞无关正则；无 detail include、无编译器文案绑定）。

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
| 12 | D4 volatile 原子操作不提供 | `neg_volatile_atomic_store_not_provided.cpp` | `no matching function/discards.*qualifier/no viable/cannot convert` | 编译失败 |
| 13 | D5 拷贝构造封印 | `neg_copy_constructor_private.cpp` | `private/within this context/no matching constructor/cannot convert` | 编译失败 |
| 14 | C8 指针算术要求完整类型 | `neg_void_pointer_arithmetic_rejected.cpp` | `incomplete type/invalid use of incomplete/void` | 编译失败 |

---

## 4. 覆盖率记录（公开接口口径，三套数字）

| 指标 | 例外登记前 | 例外登记后（gate 口径） |
|---|---|---|
| line | 96.30%（417/433） | **100.00%（406/406）** |
| branch（v1.3 arm 并集） | 42.47%（127/299） | **100.00%（127/127）** |
| raw branch（未归并，参考） | 146/352 | 146/352（分母口径见 §4.1） |
| 例外登记 | — | **27 条**（`.coverage-exceptions`），分布：分类 A 声明行 DA=0 **16 条** / 分类 B 声明行内联克隆分支臂 **11 条**；EH/cleanup landing-pad **0 条**（atomic 公开面无异常路径） |

命令与结果（实际输出摘要；backend=lcov 2.x，`~/.local/lcov` 本地解包）：

```bash
export PATH=$HOME/.local/lcov/usr/bin:$PATH
export PERL5LIB=$HOME/.local/lcov/usr/share/perl5:$HOME/.local/lcov/usr/lib/lcov:$HOME/.local/lcov/usr/lib/x86_64-linux-gnu/perl5/5.40
cmake -S . -B build-cov -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_COVERAGE=ON
cmake --build build-cov -j2   # 14 个 atomic TU + oracle 参考侧
for t in build-cov/cxx14_test_unit_atomic_*; do "$t"; done
python3 tools/coverage_report.py --repo . --build-dir build-cov --module atomic --gate
# 结果：
#   atomic         100.0%    406/406     100.0%    127/127
#   例外登记：docs/test-contract/atomic.coverage-exceptions（27 条，已从分母剔除）
#   覆盖率门禁 PASS：1 个模块 line/branch 均 100%
```

### 4.1 例外说明（27 条，全部同一类 gcov 工具链伪影）

`CXX14_ALWAYS_INLINE`（`__attribute__((always_inline))`）成员函数在 `-O0 --coverage` 下被内联后：
①函数**声明行**被 gcov 记为 0 执行（16 条，函数体行有真实计数，例如 `store` 体行 1575 执行 39,940 次、
`load` 体行 1583 执行 82,322 次、指针 `fetch_sub` 体行 1777 执行 315,204 次）；
②声明行上出现恒 0 的**内联克隆分支臂**（11 条，行本身有执行计数，如 `operator++` 行 1528 计数 13 / 体行 1529 计数 15）。
两类都只发生在 `CXX14_ALWAYS_INLINE` 的**函数声明行**，函数体/语义均有真实执行计数与断言覆盖；
**无普通条件分支、无 EH/cleanup 被登记**。逐条原因见 `atomic.coverage-exceptions`。

---

### 4.2 签名级接口探针与覆盖率复测（task-64，v8.3 接口级防逃逸）

`tests/unit/atomic/api_conformance_test.cpp`（GLOB 自动注册）覆盖 §1 全部 A 类接口行
A1–A11、A13–A31（A12 泛型主模板为 C 类，由负向用例 `neg_generic_type_not_provided.cpp` 锁定）：

- **30 个探针标记**（`// CONFORMANCE-ROW: atomic:<行号>`）；30 个 TEST；
  每块至少一个 `CXX14_CONFORMANCE_*` 宏；探针文件无条件编译、只测公开面（不测 `__sync`/`__atomic` 内建）。
- 覆盖要点：`atomic<bool>` 全成员 + 12 个整型特化逐个 `sizeof` 实例化（另 36 别名映射）；
  store/load/exchange、CAS weak/strong、fetch_*、++/--/复合赋值、`operator=`/`operator T`、
  is_lock_free + 10 个 `ATOMIC_*_LOCK_FREE` 宏、`value_type`/`difference_type`；
  `atomic<T*>` 成员与指针算术（含完整类型要求）；`atomic_flag` 与自由 flag 函数；
  自由 `atomic_is_lock_free/store/load/exchange/compare_exchange_*`；
  `CXX14_ATOMIC_BASE<T>*` 上的 fetch_*（本库文档化形态）、指针自由 fetch_*；
  `CXX14_ATOMIC_SEQ_CST_ONLY`；兼容设施 `spinlock`/`CXX14_ATOMIC_LOCK_GUARD`/
  `atomic_contract::*`/`detail::refcount_ops<T>`/`detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED`。
- **签名级反证**：用 C++98 SFINAE 成员检测锁定 `atomic<bool>` **没有** `fetch_add`
  而整型基类有（A25 标准面），不是靠注释声明。
- 门禁：`python3 tools/conformance_guard.py --repo . --module atomic --gate`
  → `PASS：契约行=44 探针标记=30`。

**覆盖率复测（当前头文件行号，task-64）**：同 §4 构建口径，模块目标 17/17 PASS，
并按契约「atomic 公开头被 smart_ptr 并发用例跨模块实例化」一并构建运行 smart_ptr 23/23 PASS
（`refcount_ops::add_ref_lock` 的 CAS 失败重试臂只在并发下可达，探针 A30b 用 pthread
双线程竞争确定性覆盖；`_review/atomic-probes.md` 有回归命令）：

```bash
cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF
cmake --build _cov -j4 --target <atomic 目标 + smart_ptr 目标>
ctest --test-dir _cov -L cxx14_module_atomic      # 17/17 PASS
ctest --test-dir _cov -L cxx14_module_smart_ptr   # 23/23 PASS
find _cov -name '*.gcda' -delete                  # 采集前清旧计数（本任务实际先清后跑）
python3 tools/coverage_report.py --build-dir _cov --module atomic         --exceptions docs/test-contract/atomic.coverage-exceptions-gaps --gate
# → line 418/418 = 100%、branch 127/127 = 100%（例外 29 条按当前行号迁移后）
```

**行号漂移与缺口登记**：当前 `atomic.hpp` 比基线 `577216a` 增长约 26 行，旧例外行号整体漂移
（-2/-1/+3 分段）；本任务实测未覆盖清单仅 gcov「签名行/内联克隆分支臂」伪影，逐条当前行号与
理由登记在 `_review/atomic-coverage-gaps.md`。lead 已在 `12ba7b8` 把 27 条例外迁移到源码行锚点
（迁移后例外文件不再包含 spinlock 平台行）。迁移后基线门禁为 line 419/420、branch 27/28，
残余恰为 spinlock 自旋等待行 347/348 与分支臂 0/0（见 §4.3，task-74 收口后 420/420、28/28）。

当前权威复核命令（lead 全量覆盖率构建，数据现成、无需重建）：

```bash
python3 tools/coverage_report.py --info _covfull/coverage.info --module atomic --gate --max-items 0
# → atomic 100.0% 420/420  100.0% 28/28
#   覆盖率门禁 PASS：1 个模块 line/branch 均 100%
```

**签名级先红后绿**：把整型基类 `fetch_add` 改名为 `fetch_add_x` 后，探针 TU 编译失败
（A5/A21/A22 成员与自由函数签名均锁定），还原后编译恢复通过；证据见
`_review/redgreen-atomic-signature.log` 与 `_review/atomic-probes.md`。

### 4.3 spinlock 自旋等待残余（347/348 + 分支臂 0/0）判定与收口（task-74）

**判定**：`atomic.hpp:347/348` 是 `spinlock::lock()` 的 `#else`（`__sync_*`）分支：

```text
#if CXX14_ATOMIC_USE_BUILTINS
    while (CXX14_ATOMIC_RAW_TEST_AND_SET(&_M_lock, __ATOMIC_ACQUIRE))   // 341
        CXX14_DETAIL_CPU_RELAX();                                       // 342
#elif CXX14_ATOMIC_USE_MSVC
    ...
#else
    while (CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(&_M_lock, 1))        // 347
        CXX14_DETAIL_CPU_RELAX();                                       // 348
#endif
```

- 该分支**只在构建方显式覆盖能力宏**（`CXX14_HAS_ATOMIC_BUILTINS=0`、`CXX14_HAS_SYNC_BUILTINS=1`，
  即无 `__atomic_*` 的旧编译器路径，如 centos6 g++4.4/clang3.4）时参与编译；
  默认 gcc/clang（有 builtins）编译的是 341/342。
- 347 的 while **体**（348）只在「锁已被另一线程占用」时执行：单线程 `lock/try_lock`
  只让条件判断一次（旧 `atomic_raw_sync_fallback_test` 对 347 有 3 次条件执行、348 为 0）。
  因此这是**真实争用可达**分支，不是结构性不可达，必须补争用测试而不是登记例外。

**收口**：新增 `tests/unit/atomic/atomic_spinlock_contention_test.cpp`（POSIX/`__sync_*` 平台门控，
与 `atomic_raw_sync_fallback_test` 同口径；MSVC 整 TU 为空且 CMake 按同名 `#define` 跳过注册）：

1. `SpinWaitTailExecutesUnderContention`：pthread 互斥量+条件变量做**无数据竞争的确定性握手**
   —— holder 线程先 `lock()` 并发布 `held`；main 等到 `held` 后发布 `main_locking` 再调用
   `lock()`（此刻 holder 仍持锁）；holder 观察到标志后忙等宽窗口（2,000,000 次循环）才 `unlock()`。
   main 因此**必然**至少自旋一次 → 348 与 347 的「继续自旋」臂执行。
2. `ContendedCounterMutualExclusion`：4 线程 × 20,000 次 `lock/unlock` 共享计数，
   断言 `counter == 80,000`（互斥正确性 + 自旋尾部多次执行）。

**证据**（`_covfull/coverage.info`，任务前 → 任务后）：

| 位置 | 前 | 后 |
|---|---|---|
| `DA:347`（while 条件） | 3 | **445,710** |
| `DA:348`（CPU_RELAX 自旋体） | 0 | **365,705** |
| `BRDA:347,0,0`（继续自旋臂） | 0 | **365,705** |
| gate | line 419/420、branch 27/28 FAIL | **line 420/420、branch 28/28 PASS** |

> 未改 `include/`：该残余是覆盖率采集对「真争用分支」的覆盖缺口，测试侧可确定性构造；
> 也无需平台例外登记（137/348 均真实执行）。

## 5. 先红后绿（mutation）证据

> 机制：`tools/test_mutation_smoke.py`（自动备份/还原；基线必须全绿；`MUTATION KILLED` = 测试断言失败）。
> 构建目录 `build`（Debug，GLOB 14 TU）；每条注入后重编译 + `ctest -L cxx14_module_atomic`。

| # | 契约簇 | 注入位置 | 注入内容 | 结果 | 被哪些测试杀死 |
|---|---|---|---|---|---|
| 1 | A5/A6/A7 有符号回绕（BUG-atomic-001 回归点） | `atomic.hpp:1529` | `replace: add_fetch(&_M_i, 1) → add_fetch(&_M_i, 2)` | **MUTATION KILLED（断言级）** | `arithmetic:IntPrefixAndPostfixWrapWithoutUb` 等算术断言 + 三后端 `WrapPrefixPostfixNoUb` |
| 2 | A9 `is_lock_free`/宏一致性（BUG-atomic-002 回归点） | `atomic.hpp:1567` | `replace: value != 0 → value == 0`（is_lock_free 取反） | **MUTATION KILLED（断言级）** | `types:IsLockFreeConsistentWithMacros`、`*_backend:LockFreeSemantics`、oracle `is_lock_free` |
| 3 | A14 指针元素单位 | `atomic.hpp:1679` | `replace: __d * sizeof(_PTp) → __d`（字节单位错误） | **MUTATION KILLED（断言级）** | `pointer:FetchAddSubUsesElementUnits/IncDecOperators`、三后端 `PointerAtomicOps`、oracle `pointer_fetch_add_sub` |
| 4 | A16 flag 返回值语义 | `atomic.hpp:1377` | `replace: return RAW_TEST_AND_SET(...) → return !RAW_TEST_AND_SET(...)` | **MUTATION KILLED（断言级）** | `flag:TestAndSetStateMachine/FreeFunctions`、三后端 `AtomicFlagOps`、oracle `flag_ops` |

> 全部 `restore: OK`（`git status` 无残留改动）。

---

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
  断言宏=0/is_lock_free()==false/无 libatomic 引用；`_matrix/local_baseline.sh` 已补
  `local-gcc15-o2-32-i386`、`local-gcc15-sync-64`、`local-gcc15-lock-64`、
  `local-gcc15-o2-32-sync` 四列。

---

## 7. 完成核对清单

- [x] 公开头每个公开名字在契约表有行：`atomic<T>` 泛型（C6）、bool/12 整型/指针特化（A1–A15）、`atomic_flag`（A16）、自由函数 8 类（A17–A22）、36 个别名（§1.5）、10 个锁宏（A9）、非标准兼容设施 5 项（§1.8）、C/D 类 13 项（§1.9）
- [x] A 类等价验证；B 类边界（B1–B6）已登记并测试/说明；C/D 类有 14 条负向用例
- [x] 每契约簇有 gtest 断言（73 TEST / 550 断言；无恒真、无运行时跳过、无 detail include）
- [x] oracle 双标准差分 18/18 两侧一致；已知差异/平台量口径写明
- [x] 覆盖率 `--module atomic --gate` **PASS**（line 406/406、branch 127/127、raw 146/352；27 条 always_inline 伪影例外逐条登记）
- [x] mutation **4/4 断言级 KILLED**（回绕/is_lock_free/指针单位/flag 返回值）
- [x] `ctest -L cxx14_module_atomic` 14/14 PASS；`test_purity`/`test_scope_matrix` PASS；0 告警（`-std=c++98 -Wall -Wextra -pedantic`）
- [x] 三后端矩阵、UBSan 6 格、TSan 0 race、ASan 0 error/leak、-m32 复核（报告 §6）
- [x] 未解决项/新发现缺陷登记：`test-rewrite-atomic.md`（git 历史归档）§6 + `test-found-bugs.md`（git 历史归档；B4 sync/-m32 宏-运行期不一致，边界登记；当前测试不判红）
