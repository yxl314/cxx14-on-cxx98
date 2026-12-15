# utility 模块 API 对照表（1.0.6）

> 模块：`utility` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `utility` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**46 行 = A 21 / B 14 / C 1 / D 10**，其中 C++98 可直接使用（inherited）**0** 行、C++14 delta **46** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **46 差异行**；`docs/test-contract/utility.md` 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面 2 个头：`utility.hpp`（177 行）与 `index_sequence.hpp`（198 行）。`pair`/`make_pair`/比较运算的**定义**在
容器支撑层 `detail/container/pair.hpp`（detail，不进覆盖率分母），**公开入口**是 `utility.hpp`；
`move/forward/declval/swap/exchange` 的实现在 move/type_traits 模块，由本模块聚合头转出。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/utility/utility.hpp` | 177 | 配对/交换/转发/`exchange`/`declval`/`rel_ops`（177 行） |
| `include/cxx14/utility/index_sequence.hpp` | 198 | `integer_sequence`/`index_sequence`（198 行） |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [utility] 20.2（[utility.swap]/[utility.exchange]/[utility.forward]/[utility.move]/[utility.declval]）、[pairs] 20.3、[intseq] 20.5、[tuple.helper] | — |
| reference 面（GCC 6.4 C++14） | 42 行 | `api-surface/reference.csv` 中 `module=utility` 的公开条目 |
| target 面（本库） | 26 行 | `api-surface/target.csv` 中 `module=utility` 的公开条目 |
| 差异行（A/B/C/D 全集） | 46 行 | `diff/differences.csv`；本模块 46 = A+B+C+D（见 §2） |
| 模块归属 | `utility`（`addressof` 行由 memory 契约 #31 交叉覆盖）。 | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| reference_only | 22 |
| target_only | 8 |
| signature_mismatch | 9 |
| kind_mismatch | 5 |
| module_mismatch | 2 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 21 | 21 | 1.0.5 未变（无升级行） |
| B | 14 | 14 | 1.0.5 未变（无升级行） |
| C | 1 | 1 | 1.0.5 未变（无升级行） |
| D | 10 | 10 | 1.0.5 未变（无升级行） |
| **合计** | 46 | 46 | A+B+C+D = 本模块 46 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 0 | 21 | 21 |
| B | 0 | 14 | 14 |
| C | 0 | 1 | 1 |
| D | 0 | 10 | 10 |
| **合计** | 0 | 46 | 46 |

1.0.5 B 行处置（`b-actions/core.csv`）：

| 1.0.5 处置 | 行数 | 说明 |
|---|---|---|
| keep-B（保留可复现边界） | 14 | 1.0.5 B 处置 `keep-B`，逐行见 `b-actions/core.csv` |
| fix（修证据缺口，仍为 B） | 0 | 补负向/边界测试或订正契约，分类不变 |
| upgrade-A（复核后 B→A） | 0 | 语义等价可证，无源码语义改动 |

> A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的**完整差异分类**，不是“需实现清单”：
> A = 语义等价（含纯表示/抽取/转发差异与已提供）；B = 有可复现边界的近似（C++98 语言/平台/载体限制）；
> C = C++98 不可诚实模拟、显式不提供；D = 废弃/C++17+/SD-6 宏/超标准扩展等政策不提供。

## 3. 按接口组的 A/B/C/D 分类表

> 一行一个接口组（`classification/core.csv` 的 `group` 列）；行数是**差异行**计数，与契约 §1 的「接口族」口径不同（见 §6）。
> A/B/C/D 为 **1.0.5 值**（已含 10 行 B→A 中属于本模块的升级）；`diff_type` 是该组行的差异类型分布。
> B 组逐行处置与可复现边界见 `b-actions/core.csv` 与 `docs/test-contract/utility.md` §9；C/D 组由负向用例锁定“真的没有”。

| 接口组 | 行数 | diff_type | A/B/C/D | 标准条款 | 目标状态 | 边界 / 处置 / 证据 | 证据（ref → target） | 契约锚点 |
|---|---|---|---|---|---|---|---|---|
| `utility-extension-d` | 7 | target_only×7 | D×7 | [intseq] 20.5（C++98 载体）/[intseq] 20.5 | D7 不提供（废弃/C++17+/政策） | seq_at（及其成员 integral_constant_type/value_type/value）是 **C++98 实现载体名/超标准公开名**（C++14 std 无对应接口）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | `utility/index_sequence.hpp:186`（target-only） | `docs/test-contract/utility.md` §1 |
| `utility-get-a` | 6 | reference_only×5/signature_mismatch×1 | A×6 | [pair.astuple] 20.3.2 | A6 已提供·语义等价 | pair 左值/const get<I> 与 get<T> 形态由 target 等价提供（契约 #17/#18 A）；reference_only 属重载配对错位 | `utility:236`（reference-only） | `docs/test-contract/utility.md` §1 |
| `utility-tuple-protocol` | 6 | reference_only×6 | A×6 | [tuple.helper] 20.4.2.5 | A6 已提供·语义等价 | tuple_element/tuple_size 的 cv 偏特化/主模板：target 在 type_traits/variadic 模块提供等价 tuple 协议（含 cv/引用保留，tuple 契约 #12/#13 A）… | `utility:121`（reference-only） | `docs/test-contract/utility.md` §1 |
| `utility-intseq-carrier-b` | 5 | kind_mismatch×5 | B×5 | [intseq] 20.5 | B5 已提供·可复现边界 | `make_*`/`index_sequence*`：C++14 alias template → C++98 struct 载体（`type`/`__type`），越界/负长度硬错；类型语义等价、语法/成员载体不同。契约 #33-#37；证据 `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, BothAliasNames)/(Boundaries)`；负向 `index_sequence_out_of_range.cpp`、`make_integer_sequence_negative_length.cpp`、`make_integer_sequence_out_of_range.cpp`。 | `utility:299` → `utility/index_sequence.hpp:146` | `docs/test-contract/utility.md` §1；§9 |
| `utility-tuple-spec-pairing` | 5 | signature_mismatch×5 | A×5 | [pair.astuple]/[intseq] 20.3/20.5 | A5 已提供·语义等价 | tuple_element/tuple_size 偏特化：reference 为 pair/cv 特化，target 行是 _Index_range 编码特化（diff 配对错位）… | `utility:151` → `utility/index_sequence.hpp:129` | `docs/test-contract/utility.md` §1 |
| `utility-forward-b` | 4 | reference_only×4 | B×4 | [utility.move]/[utility.forward] 20.2.2/20.2.4 | B4 已提供·可复现边界 | `move`/`forward`/`move_if_noexcept`：C++14 右值引用/引用折叠 → C++98 `tag<T>`/`rvalue<T>` 载体与单跳转发；平凡类型 move 为拷贝，无 `noexcept` 申报。契约 #26-#28；证据 `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ReachabilityAndForms)`。 | `bits/move.h:76`（reference-only） | `docs/test-contract/utility.md` §1；§9 |
| `utility-ftm` | 3 | reference_only×3 | D×3 | SD-6 feature-test macro | D3 不提供（废弃/C++17+/政策） | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族 | `utility:249`（reference-only） | `docs/test-contract/utility.md` §1 |
| `utility-get-tag-b` | 3 | signature_mismatch×2/reference_only×1 | B×3 | [pair.astuple] 20.3.2 | B3 已提供·可复现边界 | pair 右值 `get(pair&&)` 以 `get(const tag<pair<...>>&)` 载体提供；左值/const 形态 A。契约 #19；证据 `unit/utility/get_test.cpp:TEST(UtilityGet, TagGetTrivialElement)/(TagGetNonTrivialElement)`。 | `utility:207`（reference-only） | `docs/test-contract/utility.md` §1；§9 |
| `utility-module-mismatch` | 2 | module_mismatch×2 | A×2 | [tuple.helper] 20.4.2.5 | A2 已提供·语义等价 | tuple_element::type 的模块归属/表示差异（reference 归 utility，target 实体在 variadic/type_traits 模块）：tuple 协议语义等价（契约 utility #16 A / tuple #13 A） | `utility:123` → `variadic/typelist.hpp:159` | `docs/test-contract/utility.md` §1 |
| `utility-addressof` | 1 | reference_only×1 | A×1 | [specialized.addressof] 20.6.5 | A1 已提供·语义等价 | addressof 由 cxx14::addressof 等价提供（detail/container/addressof.hpp 唯一实现，绕过重载 operator&）；C++98 语义一致（memory 契约 #31 A） | `bits/move.h:135`（reference-only） | `docs/test-contract/utility.md` §1 |
| `utility-alias-c` | 1 | reference_only×1 | C×1 | [tuple.helper] C++14 alias | C1 不提供（C++98 不可模拟） | tuple_element_t 是 C++14 alias template；C++98 无 alias template，不可诚实模拟 → 不提供（用 tuple_element<I,T>::type 替代；19-utility 文档 C 类） | `utility:130`（reference-only） | `docs/test-contract/utility.md` §1 |
| `utility-exchange-b` | 1 | reference_only×1 | B×1 | [utility.exchange] 20.2.3 | B1 已提供·可复现边界 | `exchange` 的 C++14 转发形态 `exchange(T&,U&&)` 以 tag/rvalue 载体两入口提供；值语义/自交换保护等价、语法不同。契约 #24/#25；证据 `unit/utility/exchange_test.cpp:TEST(UtilityExchange, ValueSemantics)/(TagCarrierMoveOnly)/(PairTagCarrier)`。 | `utility:254`（reference-only） | `docs/test-contract/utility.md` §1；§9 |
| `utility-intseq-b` | 1 | signature_mismatch×1 | B×1 | [intseq] 20.5 | B1 已提供·可复现边界 | `integer_sequence`：C++14 值包模板 + `constexpr size()` → C++98 惰性区间编码 struct + `static const size`（O(1) 实例化深度）；类型/长度语义等价、载体与 size 读取形态不同。契约 #32；证据 `unit/utility/index_sequence_test.cpp:TEST(UtilityIndexSequence, TypeContracts)`、`unit/utility/index_sequence_large_test.cpp`（16384 深度）。 | `utility:296` → `utility/index_sequence.hpp:138` | `docs/test-contract/utility.md` §1；§9 |
| `utility-pair-swap` | 1 | target_only×1 | A×1 | [utility.swap] 20.2.2 | A1 已提供·语义等价 | pair 的自由 swap 转发成员 swap，标准 [pair]/[utility.swap] 语义（契约 #14 A）；reference 无同名行属抽取归属差异 | `utility/utility.hpp:170`（target-only） | `docs/test-contract/utility.md` §1 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 46 行中 inherited **0** 行、delta **46** 行。

> 本模块无 inherited 行：本模块 46 行全部标注为 C++14 delta，见下方说明。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现 | 0 | 本模块无 A 实现行 | — |
| 1.0.5 B→A | 0 | 14 行 B 全部 keep-B | `b-actions/core.csv`（keep-B 14） |

> **全部 46 行标 delta 的原因**：`cxx98-inherited.csv` 与 GCC 6.4 的 **C++98 参考面**按签名比对，C++14 `<utility>` 的
> pair 转发构造/`integer_sequence`/`exchange` 等形态与 C++98 签名不同，故整模块记为 delta；这不等于“C++98 不可用”
> 的可用性判定（`pair`/`make_pair`/比较运算在 C++98 即可用，见 §3 的 `tuple-pair-a` 23 行 A）。

## 5. 与 GCC 6.4 公开面差异摘要

reference **42** 行 / target **26** 行 / diff **46** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 22 | 12 | 6 | 1 | 3 |
| target_only | 8 | 1 | 0 | 0 | 7 |
| signature_mismatch | 9 | 6 | 3 | 0 | 0 |
| kind_mismatch | 5 | 0 | 5 | 0 | 0 |
| module_mismatch | 2 | 2 | 0 | 0 | 0 |

**差异要点（与 GCC 6.4 `<utility>` 对比）**

- **target 面 26 vs reference 42**：参考面把 pair 的成员/构造/比较行归在 `<utility>`，本库 pair 的**定义**在
  `detail/container/pair.hpp`（detail，公开入口 `utility.hpp`），另有 move/type_traits 模块的转发入口，故抽取行更少。
- **等价面（A 21）**：pair 左值/const `get<I>`/`get<T>` 6 行、tuple 协议（`tuple_size/tuple_element` pair/cv 特化）6 行、
  特化配对 5 行、`tuple_element::type` 模块归属 2 行、`addressof` 1 行、pair 自由 `swap` 1 行。
- **不提供面**：`tuple_element_t`（C++14 alias template）1 行（C）；`seq_at` 等 C++98 实现载体名 7 行（D，超标准公开名
  待政策登记）、`__cpp_lib_*` 3 行（D）。
- **载体差异（B 14）**：`move/forward` 4 行、pair 右值 `get` 3 行、`integer_sequence` 载体 1+5 行、`exchange` 1 行。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。 B 14 行是 C++98 语言/载体限制下的**可复现近似**（边界与证据见 §3/§9），不得当 A 等价。 C 1 / D 10 行是**显式不提供**，均有负向用例锁定“真的没有”。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `utility.md` | 40 行 = A 18 / B 20 / C 1 / D 1 | 有（§9：14 行 B 分 5 组） | `tests/unit/utility/`：7 TU / 35 TEST | `tests/negative/utility/`：11 条 |

**契约口径说明**：契约 40 行是接口族（A 18 / B 20 / C 1 / D 1），分类 CSV 46 行是差异行。1.0.5 §9 把 14 行 B
按 5 组（forward/get-tag/intseq/intseq-carrier/exchange）登记边界；全部保留 B。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module utility --gate`。

## 7. 复现与维护

```bash
# 1) 公开面抽取（GCC 6.4 C++14 参考面 / 本库 target 面）
python3 tools/api_surface.py --repo . --surface reference --formats csv
python3 tools/api_surface.py --repo . --surface target --formats csv
# 2) 差量
python3 tools/api_surface_diff.py --repo .
# 3) C++98 可直接使用面标注（inherited / delta）
python3 tools/api_surface.py --repo . --classify-cxx98
```

> 口径自检：本模块 46 = A 21 + B 14 + C 1 + D 10；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [契约（§1 / §9）](../../test-contract/utility.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/utility/`](../../../tests/unit/utility/)、[`tests/negative/utility/`](../../../tests/negative/utility/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
