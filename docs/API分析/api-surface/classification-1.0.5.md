# 1.0.5 API 差异分类口径（A/B/C/D = 1482/1570/297/652）

> 任务：task-7「1.0.5 B 整合、测试与门禁」· 分支 `feat/105-b-integration`（基线 `main@b68beabf`，已包含 1.0.4 A 实现与 task-26/27/28 三组 1.0.5 B 处置 commit `490d41a5`/`b610841e`/`df737b38` 的合并结果）。
> 输入：1.0.3 **冻结**分类 CSV（`classification/{core,runtime,meta-extensions,bitset}.csv`，本任务**未改动**）、三组 1.0.5 B 处置 `b-actions/{core,runtime,meta-extensions}.csv` 与组摘要 `b-actions/*.md`、`classification-summary.md`、`docs/test-contract/`。
> 产物：本文件（1.0.5 总口径与 10 行升级依据）+ `b-actions/closure.md`（1580 行处置闭合校验）。1.0.3 的完整口径历史保留在 §1、§7 与 `classification-summary.md`（本次仅追加附录 C，历史正文未改）。
> 计数全部由本任务从冻结 CSV + b-actions 独立复算（复算方法见 §6 与 `b-actions/closure.md`）。

## 0. 结论速览

| 项 | 1.0.3（冻结） | 1.0.5（本轮） | 变化 |
|---|---:|---:|---:|
| **A 语义等价** | 1472 | **1482** | **+10（原 B 行升级）** |
| **B 可复现边界** | 1580 | **1570** | **−10** |
| **C 不可诚实模拟/不提供** | 297 | **297** | 0 |
| **D 废弃/政策不提供** | 652 | **652** | 0 |
| **合计（完整公开面差异）** | 4001 | **4001** | 0（口径不变） |
| B 处置闭合 | — | **1580 = upgrade-A 10 + keep-B 1570** | 逐行闭合 PASS |
| 1.0.4 A 实现 | 102（65 C++98 inherited + 37 C++14 delta） | 102（未改） | 0 |
| 1.0.5 新增源码 | — | 仅 `error/system_error.hpp` +12 行（trait 双特化，见 §2.3(c)） | 其余为契约/测试/文档 |
| 不冒充 A | — | **1570 行保留 B**；复核后明确**不升级**候选（chrono `%=` 2 行等） | 见 §2.5 |

- **口径不变**：A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的完整 4001 行差异分类；1.0.5 只把 10 条经复核**语义等价**的原 B 行改判 A，其余 1570 条 B 行的可复现边界继续登记，不删除、不合并、不改 1.0.3 CSV。
- **10 行升级不是新实现**：其中 9 行是 1.0.3 分类自身的「族级归并/抽取 artifact/模块归属/标准不规定的表示差异」残余（1.0.3 各行 reason 已写明语义等价），1 行（error trait）由 1.0.5 补 12 行特化实现后达到可观察等价；均无「近似语义冒充 A」。

---

## 1. 口径定义与 1.0.3 完整历史（保留）

### 1.1 A/B/C/D 定义（沿用 1.0.3 计划书、分组 MD 与 `classification-audit.md`）

| 类 | 定义 | 1.0.5 动作 |
|---|---|---|
| **A** | 语义等价（含已提供、纯表示/拼写/抽取差异、1.0.4 缺面已实现） | 已等价 → 无动作；1.0.4 A=102 已实现；1.0.5 仅复核 10 行升级 |
| **B** | 有可复现边界的近似（C++98 语言/宿主平台/实现载体限制） | 逐行处置：保留 B（含 fix 证据缺口）或经复核升级 A；**不得把近似写成 A** |
| **C** | C++98 不可诚实模拟、显式不提供 | 1.0.3 已定，1.0.5 不改 |
| **D** | 废弃/C++17+/SD-6 宏/内部名/扩展政策、不提供 | 1.0.3 已定，1.0.5 不改 |

> 关键语义：A 允许「表示差异」（如哈希具体数值、noexcept 未表达按项目文档化异常保证、命名空间前缀拼写），但要求**可观察语义/签名约束等价**；B 要求边界可复现（测试/负向/探针）并在契约登记；两者不得互相冒充。

### 1.2 1.0.3 分组口径（冻结，未改动）

| 分组 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| core（algorithm/container/iterator/memory/tuple/utility/cstddef/cstdint/typeindex） | 696 | 852 | 98 | 79 | 1725 |
| runtime（atomic/chrono/concurrency/error/smart_ptr） | 438 | 503 | 134 | 127 | 1202 |
| meta-extensions（type_traits/functional/move/variadic/detail/version） | 326 | 219 | 65 | 446 | 1056 |
| bitset | 12 | 6 | 0 | 0 | 18 |
| **合计** | **1472** | **1580** | **297** | **652** | **4001** |

### 1.3 冻结指纹（本任务未改动；校验用 sha256[:16]）

| 文件 | sha256[:16] |
|---|---|
| `classification/core.csv` | `e48b51cfe6852df5` |
| `classification/runtime.csv` | `de507e789eba75f5` |
| `classification/meta-extensions.csv` | `2d2bd3e799fc1f69` |
| `classification/bitset.csv` | `58b6bbfcb9cde206` |

> 该四个指纹与 `classification-summary.md` §1.2 记录一致，证明 1.0.5 未触碰 1.0.3 冻结分类。1.0.5 的处置只存在于 `b-actions/*.csv`（三组组内产物，见 §6）。

### 1.4 1.0.3 的 B 行分模块分布（1580）

| 分组 | 模块 × B 行 | 小计 |
|---|---|---:|
| core | container 631、tuple 193、utility 14、algorithm 9、iterator 3、memory 2 | 852 |
| runtime | concurrency 233、atomic 98、error 87、smart_ptr 71、chrono 14 | 503 |
| meta | functional 130、type_traits 77、move 12 | 219 |
| bitset | bitset 6 | 6 |
| **合计** | — | **1580** |

### 1.5 1.0.3 的 A 实现历史（102，1.0.5 未改）

- 102 = **65 行 C++98 inherited/forwarding**（error 模块 std 异常层级/辅助名，用 `using` 转发、不重复实现，标注「C++98 inherited forwarding」）+ **37 行 C++14 delta**（container 23 allocator-extended 构造/uses_allocator、concurrency 12 allocator-aware、functional `std::bit_not` 2 行实质实现）。
- 1.0.5 未新增 A 实现；10 行升级不含任何源码语义改动（除 §3.1 的 trait 补特化，属 1.0.5 对 B 行的等价修复）。

---

## 2. 1.0.5 处置结果

### 2.1 分组处置表（1580 = upgrade-A 10 + keep-B 1570）

| 分组 | B 行（1.0.3） | upgrade-A | keep-B | 其中 `fix`（仍 B） | B 行（1.0.5） |
|---|---:|---:|---:|---:|---:|
| core | 852 | 5 | 847 | 37 | 847 |
| runtime | 503 | 1 | 502 | 0 | 502 |
| meta + bitset | 225 | 4 | 221 | 0 | 221 |
| **合计** | **1580** | **10** | **1570** | **37** | **1570** |

- `fix` = 1.0.5 修复「边界证据缺口」（补负向/边界测试、订正契约），**分类仍为 B**，故计入 keep-B；core 37 = container-transparent 36（透明异构查找补不可转换异构键证据）+ algorithm-shuffle 1（补临时引擎负向）。
- 三组处置明细见：`b-actions/core.csv`（852 行：upgrade-A 5 / fix 37 / keep-B 810）、`b-actions/runtime.csv`（503 行：upgrade-A 1 / keep-B 502）、`b-actions/meta-extensions.csv`（225 行：upgrade-A 4 / keep-B 221）。

### 2.2 upgrade-A 10 行清单（逐行定位）

| # | 分组 | 1.0.3 定位 | module | diff_type / kind | qualname（对象） | 1.0.5 | 升级依据（摘要） |
|---:|---|---|---|---|---|---|---|
| 1 | core | `classification/core.csv` 第 7 行（数据行 6） | algorithm | reference_only / function_template | `std::max`（两值 + Compare） | **A** | 两值形态返回 `const T&`、比较顺序与 C++14 std 一致；1.0.3 的 B 只来自同族 initializer_list 形态（另属 C），本行是抽取 artifact |
| 2 | core | 第 8 行（数据行 7） | algorithm | reference_only / function_template | `std::max`（两值） | **A** | 同上 |
| 3 | core | 第 9 行（数据行 8） | algorithm | reference_only / function_template | `std::min`（两值 + Compare） | **A** | 同上（实现 `include/cxx14/detail/container/algorithm.hpp:372-397`） |
| 4 | core | 第 10 行（数据行 9） | algorithm | reference_only / function_template | `std::min`（两值） | **A** | 同上 |
| 5 | core | 第 1323 行（数据行 1322） | memory | target_only / using_declaration | `cxx14::default_delete` | **A** | 唯一实体 owner=smart_ptr（`detail::memory::default_delete`，runtime.csv 同实体 9 行判 A）；memory.hpp 仅同实体 using 转发，原 B 只反映模块归属/可达性登记 |
| 6 | runtime | `classification/runtime.csv` 数据行 1126 | error | signature_mismatch / struct | `std::is_error_condition_enum` | **A** | 1.0.5 在 `<errc::_enum>` 之外补 `<errc>` 特化：`is_error_condition_enum<errc>=true`、`is_error_code_enum<errc>=false` 与 GCC 6.4 可观察值一致；errc 类型层模拟由 `error-errc-类型` 族保留 B |
| 7 | meta/bitset | `classification/bitset.csv` 数据行 1 | bitset | signature_mismatch / class_partial_specialization | `std::hash`（`hash<bitset<N>>`） | **A** | [unord.hash] 不规定具体哈希数值：只要相等对象同值、程序期内稳定；FNV-1a 与 libstdc++ `_Hash_bytes` 数值不同属**表示差异**（与 typeindex hash 的 A 口径一致）；noexcept 按项目 A 口径文档化 |
| 8 | meta/bitset | 数据行 16 | bitset | signature_mismatch / member_function | `std::hash::operator()`（`hash<bitset<0>>`） | **A** | `hash<bitset<0>>` 恒 0，语义一致；noexcept/命名空间为表示差异，同上 |
| 9 | meta/bitset | 数据行 17 | bitset | signature_mismatch / member_function | `std::hash::operator()`（`hash<bitset<N>>`） | **A** | 同上（相等→同值、跨构造历史/位宽已测） |
| 10 | meta/bitset | 数据行 18 | bitset | signature_mismatch / struct | `std::hash`（`hash<bitset<0>>`） | **A** | 同上；`hash<bitset<0>>` 恒 0 已测 |

### 2.3 升级依据展开（按 4 个族）

**（a）algorithm `min`/`max` 两值 4 行（#1–#4）**
- 1.0.3 行 reason 原文已写明：「min/max 两值形态被契约 #79/#80 族级判 B（B 边界仅来自 initializer_list 形态不提供，见另一组 C 行；**两值行本身语义与 std 等价**）」。
- 实现：`include/cxx14/detail/container/algorithm.hpp:372-397`（两值/谓词版 `(min)`/`(max)`，均返回 `const _Tp&`）；经公开聚合头 `include/cxx14/algorithm/algorithm.hpp` 可达。
- 契约：`docs/test-contract/algorithm.md` §1 #79/#80 **B→A**（§0 计数 A 89 / B 4）；§9 写明 initializer_list 形态另属 C。
- 测试：`tests/unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MinTwoValueReferenceSemantics)/(MaxTwoValueReferenceSemantics)`（返回引用身份、相等时返回第一实参、谓词版）；`tests/unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxTernaryAndReferenceArms)`。
- 结论：**A**（非同族 `minmax` 两值——其返回 `pair<T,T>` 按值、C++98 pair 不能持引用，仍保留 **B** 2 行）。

**（b）memory `cxx14::default_delete` 1 行（#5）**
- 唯一实体在 smart_ptr：`include/cxx14/smart_ptr/detail/default_delete.hpp`；`include/cxx14/memory/memory.hpp:31,44` 仅 `using detail::memory::default_delete;` 同实体转发。
- 同实体在 `classification/runtime.csv` 的 9 行 `std::default_delete` 均为 **A**（smart_ptr 模块）。
- 契约：`docs/test-contract/memory.md` §1 #41 拆为 **A（default_delete）/ B（make_unique）**；`docs/test-contract/smart_ptr.md` U15 提供删除器测试锚点。
- 测试：`tests/unit/memory/memory_smoke_test.cpp:TEST(MemorySmoke, DefaultDeleteAndMakeUniqueReachable)`；`tests/unit/smart_ptr/unique_ptr_array_test.cpp:TEST(UniquePtrArray, default_delete_single_and_array)`。
- 结论：**A**（原 B 只反映模块归属/可达性口径，非语义近似）。

**（c）error `is_error_condition_enum` 1 行（#6）**
- 1.0.5 实现：`include/cxx14/error/system_error.hpp` +12 行，新增 `template <> struct is_error_condition_enum<errc> : public true_type`（原有 `<errc::_enum>` 特化保留，双特化）。
- 依据：GCC 6.4 只特化 `is_error_condition_enum<errc>`；本库 `errc` 是 `struct errc { enum _enum{...} }` 模拟，故双特化同时满足「libstdc++ trait 可观察值」与「`error_condition ec = errc::x;` 可用」。
- 契约：`docs/test-contract/error.md` #18 与 §11（1.0.5 B 处置）登记；`error.coverage-exceptions` 锚点重映射 `system_error.hpp:503 → :515`（插入 12 行导致行号漂移，规范化 sha 不变 `c2b7df6201fd`，已人工复核重新登记）。
- 测试：`tests/unit/error/error_code_condition_test.cpp:TEST(ErrorCode, TraitsAndCustomEnumConversion)`（断言 `<errc>`/`<errc::_enum>` 为 true、`is_error_code_enum<errc>` 为 false，且自定义枚举特化驱动转换构造）。
- 结论：**A**（trait 可观察值等价；`errc` 仍是 struct 模拟，类型层由 `error-errc-类型` 1 行保留 B）。

**（d）bitset `hash<bitset<N>>` / `hash<bitset<0>>` 4 行（#7–#10）**
- 1.0.3 行 reason 已写明「可移植语义仅 equal→same 与 `hash<bitset<0>>==0`；具体哈希值标准不规定且与 libstdc++ 实测不同；noexcept 未表达」。
- 依据：[unord.hash] 不规定哈希数值；本库 A 口径已把「noexcept 未表达」与「哈希载体数值不同」视为表示差异（1.0.3 typeindex `std::hash::operator()` 2 行即以同口径判 A）。
- 契约：`docs/test-contract/bitset.md` #52 **B→A**（§0 计数 A 51 / B 4）；明确 equal→same、`bitset<0>` 恒 0、不承诺具体数值。
- 测试：`tests/unit/bitset/bitset_hash_test.cpp:TEST(BitsetHash, HashOfBitset)`、`TEST(BitsetHash, HashEqualityAcrossConstructionHistories)`（跨构造历史/位宽 5/65/128、同对象重复求值稳定、`bitset<0>` 恒 0）；探针 `b-actions/probes/p_bitset_uint64.cpp`（LP64 + `-m32` ILP32）。
- 结论：**A**（表示差异，非语义近似）。

### 2.4 keep-B 1570 行的边界构成（不升级）

| 族/边界（代表性） | 行数（约） | 可复现边界 |
|---|---:|---|
| container emplace 0~8 元定长 | 499 | C++98 无变参模板；9 元起硬错（负向） |
| tuple 元数/源数/tag 载体/creation/get/swap 等 8 组 | 193 | 0~8 元定长；`forward_as_tuple` 仅左值；右值 get 用 tag 载体 |
| container tag-rvalue（移动入口） | 90+ | 无右值引用 → `cxx14::tag<T>` 载体 |
| concurrency arity / tag 移动 / enum 模拟 | 131+71+23 | 0~8 元；tag 载体；`enum class` → struct+enum 模拟 |
| error errc 枚举值/类型模拟 | 78+1 | `enum class errc` → `struct errc { enum _enum }`；类型层模拟 |
| atomic 公开基类/宏白名单/兼容设施 | 43+37+18 | `CXX14_ATOMIC_BASE` / `CXX14_ATOMIC_*` 后端宏；非标准公开设施 |
| smart_ptr 工厂 arity / tag 移动 / 安全 bool | 36+31+4 | 0~8 元；tag 载体；成员函数指针安全 bool |
| type_traits 变参/内建近似（B01–B36） | 77 | 0~8 元定长；无 `__is_*` 内建时保守近似 |
| functional placeholders/bind/function 定长 | 130 | 0~8 元；`_1.._29` 内部链接/调用元数上限 |
| move 返回形态/tag 入口 | 12 | 无右值引用/noexcept 运算符 |
| chronology 能力宏/ratio/mod-assign | 14 | `CXX14_CHRONO_*` 宏；alias template 身份；函数模板默认实参 |
| 其它（iterator tag、container transparent、memory make_unique、utility 载体等） | 余量 | 见 `b-actions/*.md` 逐组表 |

> 上述 1570 行全部在 `b-actions/*.csv` 有逐行 disposition（keep-B 或 fix），边界+证据+契约锚点见三份组摘要；`fix` 37 行只修证据缺口，**仍为 B**。

### 2.5 复核后明确「不升级 A」的候选（防止冒充 A 的反例）

| 候选 | 行数 | 复核结论 |
|---|---:|---|
| chrono `duration::operator%=(rep/duration)`（`row_id=1178/1179`） | 2 | **不升级**：GCC 6.4 依赖 C++11 函数模板默认实参做 SFINAE 软失败，C++98 禁止；若改成 `template<typename _Rep2>` 会引入新的可观察差异（`duration<int> d; d %= 3.7` 由「转 int」变「无匹配」）；若用策略基类会改变公开基类/ABI。保留 B + 负向 `tests/negative/chrono/neg_duration_mod_float_rep.cpp` 锁定 |
| container `container-transparent` 36 行 | 36 | **fix 而非升级**：透明异构查找语义可用，但原证据用可隐式转换的 `long` 不能证明 `is_transparent` 真实启用；1.0.5 补不可转换异构键 `TaggedKey` 用例后才算证据充分。诊断面依赖编译器成员模板能力，保留 B |
| functional placeholders `_1.._29` 29 行 | 29 | **不升级**：已提供，但 C++98 定长 bind 调用上限 8 使 `_9.._29` 仅 trait 可判；namespace-scope const 对象为内部链接（std 为外部链接单实体）；三因素叠加保留 B |
| bitset `to_ullong`/64 位构造 2 行 | 2 | **不升级**：C++98 无 `unsigned long long` 词法，target 以 `detail::uint64_t` 为载体，与参考**不同型**（`is_same<uint64_t,unsigned long long>=0`），值语义同但载体类型可观察 → B |
| 其余 keep-B | — | 均为 C++98 语言限制（变参/右值引用/alias template/noexcept/内建探测）或平台后端差异，逐组见 `b-actions/*.md` |

> 以上反例说明 1.0.5 的 A 升级判定是「能用测试/标准条款证明等价才升」，不存在「近似冒充 A」；所有保留 B 行仍按 `docs/test-contract/` 有可复现边界与负向/边界测试锚点。

---

## 3. 代码/契约/测试落地（B 组 commit 已合并）

### 3.1 三组 B 处置 commit（`main@b68beabf` 历史内）

| commit | 内容 | 规模 |
|---|---|---|
| `490d41a5` feat(api): 1.0.5 B core | b-actions/core.csv+md、6 契约 §9/§1、2 负向+1 单元测试 TU | 14 文件，+1287/−17 |
| `b610841e` feat(api): 1.0.5 B runtime | b-actions/runtime.csv+md、5 runtime 契约、error 契约与覆盖率例外锚点、`system_error.hpp` +12、6 负向+4 单元 TU 增量 | 20 文件，+1043/−1 |
| `df737b38` feat(api): 1.0.5 B meta | b-actions/meta-extensions.csv+md、probes、4 契约、bitset 契约、2 负向+bitset hash 补测 | 24 文件，+991/−17 |

- **源码改动仅** `include/cxx14/error/system_error.hpp` +12 行（§2.3(c) 的 trait 双特化）；core/meta 组源码改动 **0**（B 边界是既有实现形态，1.0.5 只做边界可复现化/证据固化）。1.0.4 A 的公开头/实现语义未改。

### 3.2 契约更新

| 契约 | 1.0.5 更新 |
|---|---|
| `docs/test-contract/algorithm.md` | 新增 §9；#79/#80 B→A；§0 计数同步 |
| `docs/test-contract/container-sequences.md` / `container-associative.md` | 新增 §9：emplace/tag/透明查找边界与负向锚点 |
| `docs/test-contract/iterator.md` / `memory.md` / `tuple.md` / `utility.md` | 新增 §9；memory #41 拆 A（default_delete）/B（make_unique） |
| `docs/test-contract/atomic.md` / `chrono.md` / `concurrency.md` / `error.md` / `smart_ptr.md` | 追加 1.0.5 B 类处置节；error #18/§11 同步 trait 升级 |
| `docs/test-contract/bitset.md` | #52 B→A；§0 计数 A 51 / B 4 |
| `docs/test-contract/type_traits.md` / `functional.md` / `move.md` | 追加 1.0.5 B 边界与契约标签校正 |

### 3.3 新增/补强测试（三组）

- **core**：单元 `tests/unit/container/assoc_transparent_lookup_test.cpp`（`TEST(AssocTransparent, HeterogeneousLookupWithoutConversion)` + `assoc_support_types.hpp`）；负向 `neg_algorithm_shuffle_temporary_engine.cpp`、`neg_sequence_deque_emplace_9_args.cpp`、`neg_assoc_map_emplace_9_args.cpp`。
- **runtime**：负向 6 条（async/call_once/packaged_task/thread/make_shared/make_unique 的 9 元或 9 元签名上限）；单元增量 `atomic_compatibility_test.cpp`、`chrono/duration_test.cpp`、`chrono/ratio_test.cpp`、`concurrency/future_test.cpp`、`error/error_code_condition_test.cpp`（共 4 个边界 TEST + 2 处既有用例补强）。
- **meta**：`tests/unit/bitset/bitset_hash_test.cpp` 新增 `TEST(BitsetHash, HashEqualityAcrossConstructionHistories)`；负向 `neg_functional_function_nine_arguments.cpp`、`neg_functional_refwrap_nine_args.cpp`；探针 `b-actions/probes/*`（type_traits/functional/move/bitset 边界，含 `-m32` 输出）。

### 3.4 浏览器/门禁实测

本轮在 1.0.5 代码（`main@b68beabf`）上实测 PASS：tools pytest 1309、工具覆盖率 100%、tools_audit 0 例外、全量 ctest **255/255**（含 coverage_gate 17 模块 100%、install_export_guard、api_inventory_guard 等）。证据与命令见 `docs/1.0.5报告.md` §4。

---

## 4. 处置闭合校验（1580/1580）

| 检查 | 结果 |
|---|---|
| 1.0.3 B 行总数 | 1580（core 852 + runtime 503 + meta 219 + bitset 6） |
| b-actions 行数 | 1580（core 852 + runtime 503 + meta 225 含 bitset 6） |
| 每行有非空 disposition | 是（0 空值、0 未知标签；标签归一化见 `b-actions/closure.md` §2） |
| 行级映射（b-actions → 1.0.3 CSV） | 1580/1580，`module`/`diff_type`/`kind`/`qualname` 全字段一致 |
| 重复/遗漏 | 重复 0；未映射 B 0 |
| 处置归一化 | 升级 A 10 / 保留 B 1570（含 fix 37） |
| 闭合等式 | 1580 = 10 + 1570 ✔；A/B/C/D = 1482 + 1570 + 297 + 652 = 4001 ✔ |

映射约定与可复现校验脚本见 `b-actions/closure.md`（core 用文件行号、runtime 用数据行号、meta 用 `row_id`、bitset 用 `bitset-N`）。

---

## 5. 门禁（摘要；证据见 `docs/1.0.5报告.md`）

| 门禁 | 结果 |
|---|---|
| tools pytest + 覆盖率 | **1309 passed；TOTAL 7894 statements / 2938 branches = 100.00%** |
| tools_audit（`--profile tests --gate`） | PASS：PMD-lite 0 违规、CPD 0 重复块、例外 0 |
| 契约/平台/层/布局/纯净度/包含 | 全 PASS（契约 23 项 FAIL 0；平台 10 项；层 158 头 0 违规；测试包含 830 条 0 细粒度） |
| 全量 ctest（`build/104-ci`，Debug+coverage+infra） | **255/255 PASS，0 failed** |
| 公开接口覆盖率门禁 | **PASS：17 模块 line/branch 100%（14484/14484、2599/2599）**；memory 聚合头 0 可执行行已登记 |
| install_export_guard | PASS：41 项检查，`find_package(cxx14 1.0.5)` 下游真编译/真运行 |
| api_inventory_guard / fake_green_guard | PASS |

---

## 6. 复算方法（可复现）

1. 以 `classification/{core,runtime,meta-extensions,bitset}.csv` 中 `class=B` 行为唯一全集（1580）。
2. 读取 `b-actions/{core,runtime,meta-extensions}.csv`，按 §4 映射约定换算到 1.0.3 数据行；断言 `class=B`、四字段（module/diff_type/kind/qualname）一致、行号唯一。
3. 对未知/空 disposition 报错；按 `b-actions/closure.md` §2 的归一化表统计（upgrade-A / keep-B；`fix` 计 keep-B）。
4. 断言：行数 1580、映射 1580、重复 0、遗漏 0、upgrade-A 10、keep-B 1570。
5. 1.0.5 类值 = 1.0.3 类值 + 10 行 B→A；C/D 不变，合计 4001 不变。

> 本任务复算结果：**PASS**（脚本输出见 `b-actions/closure.md` §3；`RESULT: PASS`）。

## 7. 与 1.0.3 历史口径的关系

- **不覆写 1.0.3**：1.0.3 的 A/B/C/D=1472/1580/297/652、分模块/分组计数、4001 闭合、audit PASS 历史仍以 `classification-summary.md`（正文）+ 四份冻结 CSV 为准；本文件与 summary 附录 C 只是**追加** 1.0.5 处置口径。
- **可追溯**：每一条 1.0.5 类值变化都可由 `b-actions/*.csv` 行级反查（1.0.3 行定位 + reason/evidence）；1.0.3 冻结 CSV 未被修改（sha256 见 §1.3）。
- **口径不变**：C 297 / D 652 未动；A 的 1482 = 1.0.3 A 1472 + 10 行升级；B 的 1570 = 1580 − 10。
