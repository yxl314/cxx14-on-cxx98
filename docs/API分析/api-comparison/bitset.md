# `bitset` —— 1.0.6 API 对照表（A/B/C/D）

> 1.0.6「每模块 API 对照表」· 模块 `bitset` · 基线 1.0.5（分支 `feat/106-docs-meta`）。
> **数字口径**：1.0.5 冻结口径 **A 1482 / B 1570 / C 297 / D 652 = 4001 行**。本模块是 meta/特殊组内**唯一有 1.0.5 升级**的模块：4 行 `hash<bitset<N>>` 族 B→A，故本模块 A 12→**16**、B 6→**2**（合计 18 不变）。
> **输入**：分类 [`classification/bitset.csv`](../api-surface/classification/bitset.csv)、1.0.5 处置 [`b-actions/meta-extensions.csv`](../api-surface/b-actions/meta-extensions.csv) §5 / [`.md`](../api-surface/b-actions/meta-extensions.md)、差量 [`diff/differences.csv`](../api-surface/diff/differences.csv)、参考/目标面 [`reference/bitset.md`](../api-surface/reference/bitset.md) / [`target/bitset.md`](../api-surface/target/bitset.md)、契约 [`../../test-contract/bitset.md`](../../test-contract/bitset.md)、1.0.5 口径报告 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md) §2.2/§2.3(d)。

## 1. 范围与公开头

| 项 | 内容 |
|---|---|
| 模块 / 公开头 | `bitset`；唯一公开头 [`include/cxx14/bitset/bitset.hpp`](../../../include/cxx14/bitset/bitset.hpp)（1474 行）；聚合头 `<cxx14/bitset/bitset.hpp>` |
| 标准头 / 条款 | `<bitset>`：[template.bitset] 20.6（[bitset.cons]/[bitset.members]/[bitset.operators]/[bitset.reference]）、[unord.hash]（20.5.3，DR 1182 `hash<bitset<N>>`）；LWG 396/434/853（`to_string` 字符参数/重载族）、DR 693（`all`）、DR 11（`operator[]` 前置条件） |
| 参考面 | GCC 6.4 `<bitset>`（`third_party/gcc-6.4/include/c++/6/bitset`，`hash` 特化在 `bits/basic_string.h`/`bitset` 尾部） |
| 平台相关 | LP64（本机 x86_64）/ ILP32（`-m32`）/ LLP64（win11）三档实测：`unsigned long` 宽度不同，`to_ulong` 越界阈值随平台变化 |
| 测试 / 负向 | `tests/unit/bitset/`（6 TU / 54 TEST）、`tests/negative/bitset/`（3 条）；探针 `b-actions/probes/p_bitset_uint64.cpp`（LP64 + `-m32`） |
| 1.0.5 计数 | **A 16 / B 2 / C 0 / D 0 = 18**（1.0.3 冻结值 A 12 / B 6，1.0.5 升级 4 行） |

## 2. A/B/C/D 对照表（1.0.5 口径，共 18 行，全部 signature_mismatch）

### 2.1 A —— 语义等价（16 行）

| 族 | 行数 | 标准条款 | 目标状态 | 边界 | 证据 / 契约锚点 |
|---|---:|---|---|---|---|
| `_GLIBCXX_NOEXCEPT`/`_GLIBCXX_CONSTEXPR` 宏表示差异：`all`/`any`/`count`/`none`/`size`/`operator==`/`operator!=`/`operator<<`/`operator>>`/`operator~`/`reference::operator bool`/`reference::operator~` | 12 | [bitset.members]/[bitset.reference] 20.6 | 已提供等价 | C++98 档 `noexcept` 宏展开为空，diff 工具未归一 → 表示 artifact；`noexcept` 未表达按项目 A 口径（文档化不抛保证） | 契约 `#8`–`#19`、`#27`、`#43`–`#44`；`unit/bitset/bitset_construct_test.cpp` 等 |
| `hash<bitset<N>>` 偏特化 + `operator()`、`hash<bitset<0>>` 显式特化 + `operator()`（1.0.5 B→**A**） | 4 | [unord.hash] 20.5.3 / DR 1182 | 已提供等价 | 标准不规定具体哈希数值：只要相等对象同值、程序期内稳定；FNV-1a 与 libstdc++ `_Hash_bytes` 数值不同属表示差异；`hash<bitset<0>>==0`；`noexcept` 未表达 | 契约 `#52`（1.0.5 B→A）；`unit/bitset/bitset_hash_test.cpp:TEST(BitsetHash, HashOfBitset)`、`TEST(BitsetHash, HashEqualityAcrossConstructionHistories)` |

- 12 行宏表示差异 + 4 行 hash = 16 行，均无源码动作；1.0.3→1.0.5 的变化只在 hash 4 行（`b-actions` bitset-1/16/17/18 处置为「升级 A（语义等价，仅表示差异）」，见 `meta-extensions.md` §9 升级复核记录）。
- 可移植语义承诺（契约 `#52`）：**相等对象哈希同值、程序期内稳定**；不承诺具体哈希数值、不承诺与 libstdc++ 逐值一致。

### 2.2 B —— 可复现边界（2 行 / 2 组，1.0.5 保留 B、无升级）

| # | 边界组（标准条款） | 行数 | 目标状态 | 可复现边界（C++98/平台） | 契约锚点 / 证据 |
|---:|---|---:|---|---|---|
| 1 | `bitset(unsigned long long)` 构造（[bitset.cons] 20.6） | 1 | 保留 B | C++98 无 `unsigned long long` 词法：公开形参为 `detail::uint64_t`（64 位定宽），取低 N 位、N>64 高位清零；LP64/ILP32/LLP64 实测一致；**不可升 A**：形参类型拼写与 std 不同型（`is_same<uint64_t,unsigned long long>=0`） | `bitset.md #3`；`unit/bitset/bitset_construct_test.cpp`；探针 `p_bitset_uint64.cpp`（含 `-m32`） |
| 2 | `to_ullong()` 返回载体（[bitset.members] 20.6，C++11 新增） | 1 | 保留 B | 返回 `detail::uint64_t`（64 位定宽）；64 位值语义/`overflow_error` 保证同一；**不可升 A**：返回类型拼写/类型与 std 不同型 | `bitset.md #29`；`unit/bitset/bitset_convert_test.cpp:TEST(BitsetConvert, ToULLong)`；探针 `-m32` 往返 |

- 1.0.5 复核：原 B 6 行中 hash 4 行升级 A、`uint64` 载体 2 行**保留 B**（`b-actions/meta-extensions.md` §5、§10 P4）。负向 3 条锁定 explicit 构造等 A 类前置约束。

### 2.3 C —— C++98 不可诚实模拟、显式不提供（0 行）

C++14 `std::bitset` 的全部公开接口（含 C++11 新增的 `all()`、`to_ullong()`、`to_string` 重载族、`hash<bitset<N>>`）本移植版**全部提供**，不存在「不可诚实模拟的接口」，故 **C = 0**。负向用例改用于锁定 A 类前置约束（explicit 构造、越界 `to_ulong` 抛 `overflow_error` 等）。

### 2.4 D —— 废弃 / 内部名 / 扩展 / 宏白名单（0 行）

`bitset` 无 C++11 起被弃用的公开接口，公开面也不含扩展名；`hash` 实现载体 `container::_Hash_impl`/`__hash_base` 位于 `detail/container/`（内部实现，不计公开面），故 **D = 0**。

### 2.5 计数闭合（1.0.5 口径）

| 类 | 行数 | diff_type 构成 | 1.0.3 → 1.0.5 |
|---|---:|---|---|
| A | 16 | signature_mismatch 16 | +4（hash 4 行 B→A） |
| B | 2 | signature_mismatch 2 | −4 |
| C | 0 | — | 不变 |
| D | 0 | — | 不变 |
| **合计** | **18** | signature_mismatch 18 | 0 |

## 3. C++98 inherited vs C++14 delta

依据 [`classification/cxx98-inherited.csv`](../api-surface/classification/cxx98-inherited.csv)（按 1.0.3 冻结类值；1.0.5 升级行另注）：

| 类 | C++98 inherited | C++14 delta | 行数 | 说明 |
|---|---:|---:|---:|---|
| A（1.0.3 口径） | 12 | 0 | 12 | 12 行宏表示差异对应 C++98 已有成员（`all`/`size`/`operator==` 等），可直接 C++98 形态提供 |
| B（1.0.3 口径） | 0 | 6 | 6 | 全部 C++11 新增/变更（`unsigned long long` 构造、`to_ullong`、4 行 hash） |
| A（1.0.5 口径） | 12 | **4** | **16** | 4 行 hash 为 C++14 delta 新增进 A（标准不规定数值 → 表示差异） |
| B（1.0.5 口径） | 0 | **2** | **2** | `uint64_t` 载体 2 行保留 B |
| **合计（1.0.5）** | **12** | **6** | **18** | — |

- 结论：`bitset` 的 C++98 inherited 部分（12 行）是 C++98 已有成员在 C++14 参考面中的 `noexcept`/`constexpr` 宏差异；C++14 delta 部分（6 行）= 2 行 `uint64_t` 载体 + 4 行 hash。**C++98 可直接使用面** = 完整 `bitset<N>` 接口（构造/成员/位运算/流/`to_string`/`to_ulong`），无需按 delta 实现。

## 4. 扩展模块政策说明（与 bitset 的边界）

| 扩展模块 | 与 bitset 的关系 | 政策 |
|---|---|---|
| `move` | bitset 无移动语义例外（`bitset<N>` 平凡可拷贝，C++14 亦无移动成员）；不依赖 `tag<T>` | 不涉及 |
| `variadic` | 无变参构造；`to_string` 的 `CharT/Traits/Alloc` 为普通模板参数 | 不涉及；0~8 元政策不影响本模块 |
| `version` | 无直接依赖 | 不涉及 |
| `detail` | hash 载体 `__hash_base`/`_Hash_impl`（FNV-1a）位于 `detail/container/functional_hash.hpp`；`detail::uint64_t` 来自 `cstdint` 模块（定宽整型基础头） | 内部实现不承诺兼容；bitset 公开面只用 `detail::uint64_t` 作**类型载体**（已在 B 组登记为公开签名差异） |
| 公开扩展名 | 无（`bitset` 全部公开名均对应 std） | — |

## 5. GCC 6.4 差异摘要

| 指标 | 值 |
|---|---:|
| GCC 6.4 reference 行数 | 58 |
| target 行数 | 58 |
| matched 声明对 | 40 |
| 差异行（本模块） | **18**（全部 signature_mismatch） |

- **差异性质**：12 行是 `_GLIBCXX_NOEXCEPT`/`_GLIBCXX_CONSTEXPR` 宏在 C++98 档展开为空、差量工具未归一的**表示 artifact**（若工具按语言档展开宏，这 12 行应转 matched）；4 行是 `hash` 实现载体数值/`noexcept` 表示差异（1.0.5 判 A）；2 行是 `unsigned long long` 词法缺失导致的载体类型差异（B）。
- **参考面来源**：GCC 6.4 `bitset:1561`（hash 特化）、`bitset:866`（`unsigned long long` 构造）等，详见 `reference/bitset.md` 的 `source` 列。
- **无 module_mismatch / kind_mismatch**：58/58 行同模块配对，`std::bitset` 与 `cxx14::bitset` 逐行对应。

## 6. 契约/测试锚点与两套账换算

- **契约计数**（`../../test-contract/bitset.md`）：§1 共 55 行 = A 51 / B 4 / C 0 / D 0。差异行 18 = 契约 55 行的「与 GCC6.4 参考面不一致」子集（其余 37 行在 C++98 档/宏展开后与参考逐字一致 → matched）。
- **映射**：差异 12 行宏表示 ↔ 契约 A 行（`#8`–`#19` 等）；差异 4 行 hash ↔ 契约 `#52`（1.0.5 B→A）；差异 2 行 `uint64_t` 载体 ↔ 契约 `#3`、`#29`。
- **测试/负向**：`tests/unit/bitset/`（6 TU/54 TEST）、`tests/negative/bitset/`（3 条）；1.0.5 新增 `BitsetHash.HashEqualityAcrossConstructionHistories`（跨构造历史/位宽 0/5/65、重复求值稳定）；探针 `b-actions/probes/p_bitset_uint64.cpp` + `probe-output-m32.txt`；契约对账 `python3 tools/check_contract_refs.py --repo . --module bitset`。
- **历史缺陷回归**：BUG-BITSET-001（32 位平台 64 位高位静默丢弃）、BUG-BITSET-002（流提取误置 failbit）、BUG-BITSET-003（头内宏泄漏）均有回归用例。

## 7. 复现

```bash
cd docs/API分析/api-surface
python3 - <<'PY'
import csv
rows=list(csv.DictReader(open('classification/bitset.csv')))
print('1.0.3 =', {c: sum(r['class']==c for r in rows) for c in 'ABCD'}, '总', len(rows))
acts=list(csv.DictReader(open('b-actions/meta-extensions.csv')))
up=[r for r in acts if r['module']=='bitset' and r['class_1_0_5']=='A']
print('1.0.5 升级行 =', len(up))
PY
# 期望输出：1.0.3 = {'A': 12, 'B': 6, 'C': 0, 'D': 0} 总 18；1.0.5 升级行 = 4
```

> 本篇为 1.0.5 口径的模块切片；全库校验：A1482 + B1570 + C297 + D652 = 4001。1.0.6 文档任务不改源码、不改分类 CSV。
