# atomic API 对照表（1.0.6）

> **口径**：本表按 **1.0.5 API 分类口径**展开（全局 A/B/C/D = **1482 / 1570 / 297 / 652 = 4001**），
> 逐模块给出本库 `cxx14` 公开面与 GCC 6.4 C++14 参考面的差量分类；本模块 **A 106 / B 98 / C 97 / D 72 = 373**
> （runtime 五模块合计 **A 439 / B 502 / C 134 / D 127 = 1202**，占 4001 的 30.0%）。
> 分类以 1.0.3 冻结 `classification/runtime.csv` 为唯一行集，1.0.5 仅把 `error is_error_condition_enum` 1 行 B→A（不在本模块），
> 故本模块 1.0.5 与 1.0.3 修正后计数一致（A 106 / B 98 / C 97 / D 72）。
> **本表不在 1.0.6 重新分类**；行数、边界、证据与契约锚点均从冻结差量表与 1.0.4/1.0.5 落地件回溯。
> 输入：[classification/runtime.csv](../api-surface/classification/runtime.csv)、[classification-1.0.5.md](../api-surface/classification-1.0.5.md)、
> [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)、[diff/differences.csv](../api-surface/diff/differences.csv)、
> [reference/atomic.md](../api-surface/reference/atomic.md)、[target/atomic.md](../api-surface/target/atomic.md)、[atomic 契约](../../test-contract/atomic.md)。

## 0. 模块范围与公开头

| 项 | 内容 |
|---|---|
| 模块 | `atomic` —— C++11 新增头，本库在 C++98 基线上以平台后端 + 单序（`seq_cst`）政策实现 |
| 公开头 | `include/cxx14/atomic/atomic.hpp`（**2199** 行，`wc -l` 实测；唯一公开头，不含 `detail/atomic/`）；聚合入口 `#include <cxx14/atomic/atomic.hpp>` |
| 目标公开面 | `atomic_flag`、`atomic<bool>`/12 个整型/指针特化、`atomic<T*>` 元素算术、非 `_explicit` 自由函数（`atomic_load/store/exchange/compare_exchange_*`、`atomic_flag_test_and_set/clear`、`atomic_is_lock_free`）、43 个 `atomic_*` 类型别名（含 LWG 2441 定宽别名）、`ATOMIC_*_LOCK_FREE` 宏、C++98 兼容设施（`CXX14_ATOMIC_BASE`/宏白名单/`spinlock`/`atomic_contract`） |
| 参考实现 | GCC 6.4 libstdc++ C++14：`third_party/gcc-6.4/include/c++/6/atomic`、`bits/atomic_base.h`（reference.csv 行数 356） |
| 标准条款 | C++14 **[atomics.types.generic]** 29.5、**[atomics.types.operations]** 29.6、**[atomics.flag]** 29.7、**[atomics.fences]** 29.8（C 类不提供）、**[atomics.order]** 29.3（C 类）、**[atomics.lockfree]** 29.4；LWG 2441（DR）；C++20 对 volatile 原子访问/`atomic_init` 族的移除；C++17 P0558R1（`value_type`/`difference_type`，D 类） |
| 差异行 | 本模块 373 行（reference_only 201 / target_only 122 / signature_mismatch 50） |
| 实现状态 | 1.0.4：**无 A 实现动作**（原子语义面 1.0.3 前已等价）；1.0.4 仅把 `atomic_pointer_ops`（10 行）与 `CXX14_ATOMIC_FLAG_DATA_TYPE`（1 行）移入 `detail::atomic`（[prune-report.md](../api-surface/prune-report.md) §3.1 L1/L2）。1.0.5：**无源码改动**，98 行 B 全部「保留 B」并补边界证据（[b-actions/runtime.md](../api-surface/b-actions/runtime.md) §4.1、契约 §9） |
| 契约 | [docs/test-contract/atomic.md](../../test-contract/atomic.md)（契约行 47：A 24 / B 9 / C 9 / D 5；**契约计数是接口契约行数，与本表差分行数不同口径**） |
| 测试 | `tests/unit/atomic/`（8 TU）、`tests/negative/atomic/`（16 条负向）、跨模块 `tests/integration/xintegration_chrono_atomic_test.cpp` / `chrono_thread_test.cpp` |

### 0.1 本模块统计与 1.0.5 口径对齐

| 指标 | 数值 | 说明 |
|---|---:|---|
| A 语义等价 | **106** | 全部「已等价 / 表示差异 / DR 定宽别名」，无待实现项 |
| B 可复现边界 | **98** | 公开基类 43 + 宏白名单 37 + 兼容设施 18；1.0.5 全部 keep-B |
| C 不可诚实模拟 | **97** | 弱序/显式家族/`char16_t`\|`char32_t`/fence/`memory_order` 枚举，显式不提供 |
| D 废弃/政策不提供 | **72** | volatile 原子访问 52 + 内部误暴露 11（1.0.4 已移 detail）+ C++17 成员 5 + 初始化宏族 3 + 实现细节 1 |
| 合计 | **373** | A+B+C+D = 106+98+97+72 = 373（严格闭合） |
| inherited / delta | **0 / 373** | `atomic` 是 C++11 新增头，GCC 6.4 `-std=c++98` 参考面**无任何对应设施**，全部为 C++14 delta |

## 1. A/B/C/D 分类表

> 列约定：「行数」= 差异行数；「数据行/差异行」= `classification/runtime.csv` 1-based 数据行 / `diff/differences.csv` 数据行；同族各行 `reason`/`action` 一致。
> A = 语义等价（允许 C++98 表示法差异）；B = 有可复现边界的近似；C = C++98 不可诚实模拟、显式不提供；D = 废弃/政策不提供。

### 1.1 A 类（106 行，语义等价）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| A1 标准原子公开面等价（构造/析构/拷贝封印/转换/操作成员） | 64 | 1–24,27,30–47,133,147,150–164,190,193–194,200 / 49–72,75,78–95,181,195,198–212,238,241–242,248 | C++14 [atomics.types.generic]/[atomics.types.operations] 29.5/29.6 | 已等价（无动作） | `= delete`→私有未定义声明、继承/`using`、`struct` 表示差异；不可拷贝、默认/整型/指针构造、析构、`load/store/exchange`/CAS 源级语义等价。证据：ref `atomic(const atomic&) = delete`（`atomic:66`）vs 目标私有声明；`atomic<int>` 由 `CXX14_ATOMIC_BASE<int>` 继承 | 契约 A1–A22；`unit/atomic/atomic_types_test.cpp`、`atomic_basic_ops_test.cpp`；负向 `neg_copy_constructor_private.cpp` |
| A2 同签名族仅差 `noexcept`/形参拼写 | 34 | 973–1006 / 3150–3183 | 同 A1；契约 A2/A21 | 已等价（无动作） | `noexcept`/`noexcept(...)`→`throw()`、`__atomic_base`→`CXX14_ATOMIC_BASE` 形参拼写；源级调用与语义等价（自由 fetch 函数接受 `atomic<整型>*` 派生转换） | 契约 A2/A21；`unit/atomic/atomic_basic_ops_test.cpp:TEST(AtomicBasicOps, StoreLoadExchangeAreVisibleAndReturnOldValue)`；`atomic_arithmetic_test.cpp` |
| A3 LWG 2441 定宽原子别名 | 8 | 677–684 / 1439–1446 | LWG 2441（DR，回溯 C++11/14）；29.5 表 146 | 已提供（DR 口径，保留） | `atomic_int8/16/32/64_t`、`atomic_uint8/16/32/64_t` 映射到对应 `atomic<定宽整型>`；GCC 6.4 未实现该 DR（reference 无行），故为 target-only | 契约 atomic §1.5；`unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, FortyThreeAliasesMapToExpectedSpecializations)` |

> A 类无「1.0.4 待实现」项：原子语义面在 1.0.3 前已等价；A3 的 8 行是「DR 要求、参考面未采」而非缺实现。

### 1.2 B 类（98 行，可复现边界；1.0.5 全部保留 B）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| B1 公开实现基类 `CXX14_ATOMIC_BASE<T>` / `CXX14_ATOMIC_FLAG_BASE` | 43 | 571,573,576–579,582–583,623–657 / 1333,1335,1338–1341,1344–1345,1385–1419 | 非标准兼容设施（GCC `std::__atomic_base` 对位）；契约 A2/A21/A28 | 保留 B | 公开基类 + `atomic_fetch_*` 自由函数以基类形参拼写；改变会破坏 `is_base_of`/布局观测与源码拼写；C++98 无 `<atomic>`；三后端（`__atomic_*`/`__sync_*`/锁池）与 MSVC `_Interlocked*` 提供同一公开基类名。证据：目标 `template<typename _PTp> struct CXX14_ATOMIC_BASE<_PTp*> {…}` | 契约 A2/A21/A28、B5；`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, PublicBaseClassIsObservable)` |
| B2 宏白名单 `CXX14_ATOMIC_*` | 37 | 586–622 / 1348–1384 | 本库实现宏（非标准名）；extra-audit §4.4.2 白名单 | 保留 B | 后端/平台/策略宏（raw 内建映射、`BACKEND_ID`、seq_cst 策略、`ATOMIC_*_LOCK_FREE`）；C++98 无 `std::atomic`，宏是后端选择唯一通道；值随编译器/后端/`-m32` 变化。证据：`#define CXX14_ATOMIC_BACKEND_ID CXX14_ATOMIC_BACKEND_ID_ATOMIC` | 契约 A9/A21/A23、B3/B4/B7；`unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, SeqCstOnlyFeatureMacro)`、`atomic_lockfree_test.cpp:TEST(AtomicLockFree, MacrosAreLegalAndConsistentWithIsLockFree)` |
| B3 非标准兼容设施 `spinlock` / `CXX14_ATOMIC_LOCK_GUARD` / `atomic_contract` | 18 | 570,574,580–581,584–585,666–670,685–691 / 1332,1336,1342–1343,1346–1347,1428–1432,1447–1453 | 非标准兼容设施；契约 §1.8；extra-audit §4.4.3 | 保留 B | 头注释明确非 C++14 公开面；被 `smart_ptr` 等下游依赖；行为级回归、不承诺标准语义；`CXX14_ATOMIC_FLAG_BASE` 彻底 detail 化仍需 lead/ABI 裁决（1.0.5 按 B 保留） | 契约 A27–A31、B5；`unit/atomic/atomic_compatibility_test.cpp:TEST(AtomicCompatibility, SpinlockLockTryLockUnlock)`、`...AtomicRefAddAndLoadRelaxed` |

> B 闭合：43 + 37 + 18 = 98。1.0.5 逐行 disposition 见 [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)（`family=atomic-*`，98 行全部「保留 B」）。

### 1.3 C 类（97 行，C++98 不可诚实模拟，显式不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| C1 成员/自由函数的 `memory_order` 形参（非 `_explicit`，含默认 `seq_cst`） | 38 | 63–64,107–132,137–140,185–189,192 / 111–112,155–180,185–188,233–237,240 | C++14 [atomics.types.operations] 29.6.1/29.6.5/29.6.6；契约 C2 | 不提供 | 单序政策（`CXX14_ATOMIC_SEQ_CST_ONLY=1`）：无 order 形参；提供 order 形参却忽略会造成语义谎报；无参调用路径由 A 类等价提供。证据：ref `compare_exchange_strong(_Tp&, _Tp, memory_order = seq_cst)` | 契约 C2；负向 `neg_load_explicit_not_provided.cpp`、`neg_store_order_parameter_not_provided.cpp` |
| C2 全部 `*_explicit` 家族 | 28 | 56–57,59–60,66–67,69–70,72–73,76–79,81–82,84–85,88–91,93–94,99–100,102–103 / 104–105,107–108,114–115,117–118,120–121,124–127,129–130,132–133,136–139,141–142,147–148,150–151 | C++14 [atomics.types.operations] 29.6；契约 C2 | 不提供 | `atomic_*_explicit` 自由函数与带 order 形参成员在单序下无意义；显式提供即承认弱序语义。证据：ref `atomic_flag_clear_explicit(atomic_flag*, memory_order)` | 契约 C2；负向 `neg_signal_fence_not_provided.cpp` 等 |
| C3 带 order 形参的成员签名错位（signature_mismatch） | 9 | 1007,1009,1011,1013–1015,1017,1019–1020 / 3184,3186,3188,3190–3192,3194,3196–3197 | 同 C1；契约 C2 | 不提供 | ref 成员带 `memory_order __m = memory_order_seq_cst`，目标同操作无 order 形参（无参路径已等价，见 A1/A2） | 契约 C2；负向 `neg_load_explicit_not_provided.cpp` |
| C4 `atomic<char16_t>`/`atomic<char32_t>` 底座（别名 + 转换 `using`） | 9 | 165–166,182–183,195–196,198–199,201 / 213–214,230–231,243–244,246–247,249 | C++14 [atomics.types.generic] 表 146；契约 C7 | 不提供 | C++98 无 `char16_t`/`char32_t` 底座类型，不用宏伪造标准类型名；`atomic_char16_t`/`atomic_char32_t` 别名及其转换不提供 | 契约 C7；负向 `neg_atomic_char16_alias_not_provided.cpp` |
| C5 `char16_t`/`char32_t` 特化配对错位 | 2 | 1021–1022 / 3198–3199 | 同 C4；契约 C7 | 不提供 | reference 的 `atomic<char16_t>` 特化与本库 `atomic<detail::cxx14_long_long>` 载体特化在配对时错位（C++98 无 `char16_t` 底座） | 契约 C7；负向同上 |
| C6 `memory_order` 枚举/枚举值/typedef | 8 | 48–54,197 / 96–102,245 | C++14 [atomics.order] 29.3 / [atomics.types.generic] 29.5；契约 C1 | 不提供 | C++98 无 scoped enum 且本库单 `seq_cst` 政策不模拟弱序家族；只提供枚举等于对弱序能力做等价声明 → 语义谎报 | 契约 C1；负向 `neg_memory_order_not_provided.cpp` |
| C7 栅栏 / `kill_dependency` | 3 | 61–62,104 / 109–110,152 | C++14 [atomics.fences] 29.8 / [atomics.order]；契约 C3–C5 | 不提供 | 栅栏只对弱序模型有意义；原子 RMW 自身即全序，无独立栅栏公开接口 | 契约 C3/C4/C5；负向 `neg_thread_fence_not_provided.cpp`、`neg_signal_fence_not_provided.cpp`、`neg_kill_dependency_not_provided.cpp` |

> C 闭合：38 + 28 + 9 + 9 + 2 + 8 + 3 = 97。

### 1.4 D 类（72 行，废弃/政策不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| D1 `volatile` 限定的原子成员/`volatile` 指针形参自由函数 | 47 | 26,28–29,55,58,65,68,71,74–75,80,83,86–87,92,96–98,101,134–136,141–146,148–149,167–181,184,191 / 74,76–77,103,106,113,116,119,122–123,128,131,134–135,140,144–146,149,182–184,189–194,196–197,215–229,232,239 | C++20 [atomics.types.operations] 废弃 volatile 原子访问；契约 D4 | 不提供 | C++20 已移除 volatile 原子访问；C++98 下 volatile 原子无语义收益且与「原子性由后端保证」冲突。证据：ref `operator bool() const volatile noexcept` | 契约 D4；负向 `neg_volatile_atomic_store_not_provided.cpp` |
| D2 `atomic_pointer_ops` 内部误暴露 | 10 | 572,575,658–665 / 1334,1337,1420–1427 | 政策：内部名不提供；extra-audit L2 | **1.0.4 已移入 `detail::atomic`**（公开名删除） | 仅 `CXX14_ATOMIC_BASE` 内部使用的指针算术分派 helper，非公开契约面；1.0.4 按 [prune-report.md](../api-surface/prune-report.md) §3.1 L2 内化，负向锁定「不再暴露」 | [prune-report.md](../api-surface/prune-report.md) L2；负向 `neg_atomic_pointer_ops_not_exported.cpp` |
| D3 `atomic<T>::value_type` / `difference_type`（C++17 成员） | 5 | 671–672,674–676 / 1433–1434,1436–1438 | C++17 P0558R1 新增；超出 C++14 口径 | 政策 D：不纳入 C++14 承诺面 | GCC 6.4 C++14 参考面无此成员（vendored `atomic`/`atomic_base.h` 均无）；本库保留仅为旧自研公开面兼容，**不得当作 C++14 标准面**；与契约 A10「兼容成员 A」判定冲突，交 task-8/lead 统一 | 契约 A10（A）待统一；`unit/atomic/atomic_types_test.cpp:TEST(AtomicTypes, ValueTypeAndDifferenceType)` |
| D4 `volatile` 限定的成员签名错位 | 5 | 1008,1010,1012,1016,1018 / 3185,3187,3189,3193,3195 | C++20 废弃 volatile 原子访问；契约 D4 | 不提供 | ref `compare_exchange_strong(_Tp&, _Tp, memory_order) volatile` vs 目标无 volatile 形态 | 契约 D4；负向 `neg_volatile_atomic_store_not_provided.cpp` |
| D5 `atomic_init` / `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` | 3 | 95,105–106 / 143,153–154 | C++20 移除（[atomics.types.operations]/[atomics.flag]）；契约 D1–D3 | 不提供 | 初始化宏族已被 C++20 移除；本库默认构造给出确定值（契约 B1/B2），不需要该宏族 | 契约 D1–D3；负向 `neg_atomic_init_not_provided.cpp`、`neg_atomic_flag_init_not_provided.cpp` |
| D6 `atomic_flag(bool)` 实现细节构造 | 1 | 25 / 73 | reference 实现细节；契约 B2/D3 | 不提供 | libstdc++ 的 `atomic_flag(bool)` 是 `ATOMIC_FLAG_INIT` 载体（标准无此公开构造）；删除该宏后本库默认构造即 clear | 契约 B2/D3；负向 `neg_atomic_flag_init_not_provided.cpp` |
| D7 `CXX14_ATOMIC_FLAG_DATA_TYPE` 内部 typedef | 1 | 673 / 1435 | 政策：内部 typedef 不提供；extra-audit L1 | **1.0.4 已移入 `detail::atomic`** | 仅 `CXX14_ATOMIC_FLAG_BASE` 成员使用；1.0.4 内化，布局/对齐不变 | [prune-report.md](../api-surface/prune-report.md) L1；负向 `neg_atomic_flag_data_type_not_exported.cpp` |

> D 闭合：47 + 10 + 5 + 5 + 3 + 1 + 1 = 72。其中 11 行（D2/D7）已由 1.0.4 的 `prune` 在**当前公开面**消除；本表按冻结差量表口径仍记为 D 行。

### 1.5 闭合校验

- 模块闭合：**106 + 98 + 97 + 72 = 373** = `diff/differences.csv` 中 `module=atomic` 差异行数（reference_only 201 + target_only 122 + signature_mismatch 50）。
- 1.0.5 处置闭合：B `98 = 保留 B 98 + 升级 A 0`；本模块无「近似冒充 A」。
- 复算片段（仓库根）：

```bash
python3 - <<'PY'
import csv,collections
rows=[r for r in csv.DictReader(open('docs/API分析/api-surface/classification/runtime.csv',encoding='utf-8')) if r['module']=='atomic']
print(collections.Counter(r['class'] for r in rows), sum(1 for r in rows))
PY
# 期望：Counter({'A': 106, 'D': 72, 'C': 97, 'B': 98}) 373（1.0.5 未改本模块类值）
```

## 2. GCC 6.4 差异摘要

| 指标 | reference（GCC 6.4 C++14） | target（本库 `cxx14`） | matched | reference_only | target_only | signature_mismatch | kind_mismatch |
|---|---:|---:|---:|---:|---:|---:|---:|
| atomic | 356 | 277 | 105 | 201 | 122 | 50 | 0 |

- **reference_only 201**：A 64（A1 标准原子面表示差异）+ C 86（C 97 行中 86 行为 reference_only，其余 11 行为 signature_mismatch）+ D 51（volatile 原子访问 D1 47 + 初始化宏 D5 3 + `atomic_flag(bool)` 1）。单序政策和 C++20 废弃项是两大来源。
- **target_only 122**：B 类兼容设施/宏（98 行）+ LWG 2441 定宽别名（A3 8 行）+ 1.0.4 已内化的内部误暴露（D2/D7 11 行）+ C++17 `value_type`/`difference_type`（D3 5 行）。
- **signature_mismatch 50**：`noexcept`/形参拼写（A2 34）+ 带 order 形参（C3 9）+ volatile 形参（D4 5）+ `char16/32` 特化（C5 2）；与 reference 同一重载组但签名规范化后不等。
- **GCC 6.4 参考面与标准的两处偏差**：(1) GCC 6.4 未实现 LWG 2441，故本库按 DR 提供的定宽别名在 reference 中无对应行（A3，属参考面未采而非目标多余）；(2) GCC 6.4 仍提供 C++20 才移除的 volatile 原子访问与初始化宏族，reference 采到而本库按废弃口径不提供（D1/D4/D5）。
- 参考面抽取无本模块漏采项（`error` 模块的 `exception_ptr`/`uses_allocator` 类漏采不涉及 atomic）。

## 3. C++98 inherited vs C++14 delta

| 类 | inherited | delta | 合计 | 说明 |
|---|---:|---:|---:|---|
| A | 0 | 106 | 106 | 原子设施为 C++11 新增，GCC 6.4 `-std=c++98` 参考面**无任何对应设施** |
| B | 0 | 98 | 98 | 兼容基类/宏/设施全部是本库 C++14 delta 载体 |
| C | 0 | 97 | 97 | 弱序家族无 C++98 对应物 |
| D | 0 | 72 | 72 | volatile/初始化宏/C++17 成员/C++98 无此名 |
| **合计** | **0** | **373** | **373** | 本模块 1.0.4 A 实现 = **0 行** |

- `atomic` 与 `cstdint`（85 inherited）、`error`（80 inherited）不同：它没有任何「C++98 宿主已直接提供、可用 using 转发」的设施。
- 故本模块**不能**用 `using ::std::atomic` 之类转发（C++98 宿主没有 `<atomic>`），全部公开面都是本库自身实现/宏后端 → 373/373 为 C++14 delta，1.0.4 的 A 实现清单（102 行）中本模块为 0 行。

## 4. 契约/测试锚点与待统一项

- **契约锚点**：[atomic 契约](../../test-contract/atomic.md) §1（A1–A22/B1–B9/C1–C9/D1–D5）、§3（16 条负向）、§8（1.0.3 公开面收缩：`CXX14_ATOMIC_FLAG_DATA_TYPE`/`atomic_pointer_ops` 移 detail，`CXX14_ATOMIC_BASE`/`FLAG_BASE` 保留）、§9（1.0.5 B 类处置）。
- **测试锚点**：`tests/unit/atomic/atomic_types_test.cpp`、`atomic_basic_ops_test.cpp`、`atomic_arithmetic_test.cpp`、`atomic_pointer_test.cpp`、`atomic_lockfree_test.cpp`、`atomic_compatibility_test.cpp`；负向 16 条（`tests/negative/atomic/`）；跨模块 `tests/integration/xintegration_chrono_atomic_test.cpp`。
- **待统一项（交 task-8/lead，本表不改契约）**：
  1. 契约 A10 把 `value_type`/`difference_type` 记 A（兼容成员），1.0.3 分类判 **D**（C++17 成员）——两处口径需统一（[classification/runtime.md](../api-surface/classification/runtime.md) §7-10）。
  2. `CXX14_ATOMIC_BASE`/`CXX14_ATOMIC_FLAG_BASE` 是否彻底 `detail` 化：会影响 `atomic_fetch_*` 形参拼写与 `is_base_of`/布局观测，1.0.5 按 B 保留（§7-13）。
  3. D2/D7 已由 1.0.4 `prune` 在源码面消除；若 1.0.7 重生成公开面差量，这 11 行应从 D 行集中消失（本表按冻结基线保留）。

## 5. 模块结论

- **语义面等价度高**：A 106 行覆盖 `atomic_flag`/整型/指针特化、`load/store/exchange`/CAS、指针元素算术与 43 个别名，全部为「已等价或表示差异」，1.0.4/1.0.5 无新增实现。
- **差异集中且政策清晰**：C 97 行全部来自单序政策（弱序/显式/order 形参/`memory_order`/fence/`char16|32`），D 72 行以 C++20 废弃的 volatile 原子访问（52）为主，两者均有负向用例锁定。
- **B 98 行是可复现的非标准兼容面**：公开基类 43、宏白名单 37、兼容设施 18；1.0.5 全部保留 B 并补边界测试/契约锚点，未把非标准设施计入 A。
- **GCC 6.4 校准点**：LWG 2441 DR 与 C++20 移除项造成 reference/target 单侧行，已在 §2 写明，不当作本库缺面或多面。
- **后续动作**：仅剩契约 A10 的 D 判定与公开基类 detail 化两项待 lead/task-8 统一，不涉及本模块语义修复。
