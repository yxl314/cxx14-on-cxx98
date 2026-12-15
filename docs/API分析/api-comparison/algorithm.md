# algorithm 模块 API 对照表（1.0.6）

> 模块：`algorithm` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `algorithm` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**132 行 = A 116 / B 5 / C 6 / D 5**，其中 C++98 可直接使用（inherited）**98** 行、C++14 delta **34** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **132 差异行**；`docs/test-contract/algorithm.md` 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面为 2 个公开头：`algorithm.hpp`（2724 行，`<algorithm>` 全部算法）与 `numeric.hpp`（155 行，`<numeric>`）。
算法实体多数定义在 `detail/container/algorithm.hpp`（GCC `stl_algobase/stl_algo` 逐段改造），由公开聚合头 include 后以
`cxx14::` 提供；`api_surface.py` 只抽取公开头声明、不展开 detail 源，故 32 行实体记为 reference-only（抽取口径，非缺面）。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/algorithm/algorithm.hpp` | 2724 | 聚合头：`<algorithm>` 全部算法（含 detail/container/algorithm.hpp 展开） |
| `include/cxx14/algorithm/numeric.hpp` | 155 | `<numeric>` 面：`accumulate`/`iota` 等 |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [algorithms] 25.1–25.5（[alg.*] 各节）；[numeric.ops] 26.7 | — |
| reference 面（GCC 6.4 C++14） | 153 行 | `api-surface/reference.csv` 中 `module=algorithm` 的公开条目 |
| target 面（本库） | 106 行 | `api-surface/target.csv` 中 `module=algorithm` 的公开条目 |
| 差异行（A/B/C/D 全集） | 132 行 | `diff/differences.csv`；本模块 132 = A+B+C+D（见 §2） |
| 模块归属 | `algorithm`（仅本模块） | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| reference_only | 47 |
| signature_mismatch | 85 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 112 | 116 | +4：min/max 两值 4 行 1.0.5 B→A |
| B | 9 | 5 | −4：同上（另 shuffle/minmax 保留） |
| C | 6 | 6 | 不变 |
| D | 5 | 5 | 不变 |
| **合计** | 132 | 132 | A+B+C+D = 本模块 132 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 95 | 21 | 116 |
| B | 0 | 5 | 5 |
| C | 0 | 6 | 6 |
| D | 3 | 2 | 5 |
| **合计** | 98 | 34 | 132 |

1.0.5 B 行处置（`b-actions/core.csv`）：

| 1.0.5 处置 | 行数 | 说明 |
|---|---|---|
| keep-B（保留可复现边界） | 4 | 1.0.5 B 处置 `keep-B`，逐行见 `b-actions/core.csv` |
| fix（修证据缺口，仍为 B） | 1 | 补负向/边界测试或订正契约，分类不变 |
| upgrade-A（复核后 B→A） | 4 | 语义等价可证，无源码语义改动 |

> A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的**完整差异分类**，不是“需实现清单”：
> A = 语义等价（含纯表示/抽取/转发差异与已提供）；B = 有可复现边界的近似（C++98 语言/平台/载体限制）；
> C = C++98 不可诚实模拟、显式不提供；D = 废弃/C++17+/SD-6 宏/超标准扩展等政策不提供。

## 3. 按接口组的 A/B/C/D 分类表

> 一行一个接口组（`classification/core.csv` 的 `group` 列）；行数是**差异行**计数，与契约 §1 的「接口族」口径不同（见 §6）。
> A/B/C/D 为 **1.0.5 值**（已含 10 行 B→A 中属于本模块的升级）；`diff_type` 是该组行的差异类型分布。
> B 组逐行处置与可复现边界见 `b-actions/core.csv` 与 `docs/test-contract/algorithm.md` §9；C/D 组由负向用例锁定“真的没有”。

| 接口组 | 行数 | diff_type | A/B/C/D | 标准条款 | 目标状态 | 边界 / 处置 / 证据 | 证据（ref → target） | 契约锚点 |
|---|---|---|---|---|---|---|---|---|
| `algorithm-param-names` | 80 | signature_mismatch×80 | A×80 | [algorithms] 25.* | A80 已提供·语义等价 | 仅模板形参命名/返回类型拼写差异（_FIter/_IIter/_RAIter 等与语义等价名），规范化后签名同一；算法语义逐行移植（契约 algorithm 表 A 行） | `bits/algorithmfwd.h:615` → `algorithm/algorithm.hpp:616` | `docs/test-contract/algorithm.md` §1 |
| `algorithm-support-layer` | 32 | reference_only×32 | A×32 | [algorithms] 25.* | A32 已提供·语义等价 | 公开算法实体定义在 detail/container/algorithm.hpp（GCC stl_algobase/stl_algo 逐段改造），由 algorithm.hpp include 后 cxx14:: 下公开可用… | `bits/algorithmfwd.h:209`（reference-only） | `docs/test-contract/algorithm.md` §1 |
| `algorithm-initlist` | 6 | reference_only×4/signature_mismatch×2 | C×6 | [alg.min.max] 25.4.7（C++11） | C6 不提供（C++98 不可模拟） | initializer_list 重载需花括号实参语法，C++98 不可书写/模拟 → 不提供（契约 99） | `bits/stl_algo.h:3465`（reference-only） | `docs/test-contract/algorithm.md` §1 |
| `algorithm-minmax-value` | 6 | reference_only×6 | A×4/B×2 | [alg.min.max] 25.4.7 | A4 已提供·语义等价；B2 已提供·可复现边界 | 两值 `min`/`max` 返回 `const T&`、比较顺序与 C++14 std 一致 → 1.0.5 升 A 4 行；`minmax` 两值返回**按值** `pair<T,T>`（C++14 为 `pair<const T&,const T&>`，C++98 pair 不能持引用）保留 B 2 行。契约 #79/#80/#84；实现 `include/cxx14/detail/container/algorithm.hpp:372-397`。 | `bits/stl_algobase.h:265`（reference-only） | `docs/test-contract/algorithm.md` §1；§9 |
| `algorithm-move-tag` | 2 | signature_mismatch×2 | B×2 | [alg.move] 25.4.6 | B2 已提供·可复现边界 | tag 载体 `cxx14::move`：类元素须实现 tag 移动赋值，无 tag 移动的类类型经公开 move 入口编译失败（负向 `neg_algorithm_move_requires_tag.cpp`）。契约 #25/#26；`unit/algorithm/copy_move_fill_test.cpp:TEST(AlgorithmCopyMoveFill, MoveUsesTagCarrierForClassElements)`。 | `bits/stl_algobase.h:479` → `algorithm/algorithm.hpp:939` | `docs/test-contract/algorithm.md` §1；§9 |
| `algorithm-random-shuffle` | 2 | reference_only×2 | D×2 | [alg.random.shuffle]（C++14 deprecated / C++17 removed） | D2 不提供（废弃/C++17+/政策） | random_shuffle：C++14 起弃用、C++17 移除（[alg.random.shuffle]）；algorithm.hpp:1227-1228 明确 [D 类删除] 不实现不转发 | `bits/algorithmfwd.h:732`（reference-only） | `docs/test-contract/algorithm.md` §1 |
| `algorithm-tempbuf` | 2 | reference_only×2 | D×2 | [depr.temporary.buffer]（C++17 removed） | D2 不提供（废弃/C++17+/政策） | get_temporary_buffer/return_temporary_buffer：C++17 移除（[depr.temporary.buffer]）；本库 D 类不提供，仅保留 __ 前缀内部临时缓冲设施 | `bits/stl_tempbuf.h:85`（reference-only） | `docs/test-contract/algorithm.md` §1 |
| `algorithm-ftm` | 1 | reference_only×1 | D×1 | SD-6 feature-test macro | D1 不提供（废弃/C++17+/政策） | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族（政策：C++17 及以后排除） | `bits/stl_algobase.h:1089`（reference-only） | `docs/test-contract/algorithm.md` §1 |
| `algorithm-shuffle` | 1 | signature_mismatch×1 | B×1 | [alg.random.shuffle] 25.4.7 | B1 已提供·可复现边界 | fix（1.0.5 补证据）：引擎接口 = `gen(n)` 返回 `[0,n)`（URBG 的 C++98 载体，非 URBG）；非 const 左值引用形参不能绑定临时/const 引擎；1.0.5 新增负向 `neg_algorithm_shuffle_temporary_engine.cpp`。契约 #46。 | `bits/algorithmfwd.h:554` → `algorithm/algorithm.hpp:1234` | `docs/test-contract/algorithm.md` §1；§9 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 132 行中 inherited **98** 行、delta **34** 行。

| 接口组 | inherited | delta | 代表 inherited 接口（完整清单见 cxx98-inherited.csv） |
|---|---|---|---|
| `algorithm-minmax-value` | 4 | 2 | `std::max`、`std::min` 等 |
| `algorithm-param-names` | 62 | 18 | `std::adjacent_find`、`std::equal`、`std::find_end`、`std::find_first_of` 等 |
| `algorithm-random-shuffle` | 1 | 1 | `std::random_shuffle` |
| `algorithm-support-layer` | 29 | 3 | `std::binary_search`、`std::copy`、`std::copy_backward`、`std::count` 等 |
| `algorithm-tempbuf` | 2 | 0 | `std::get_temporary_buffer`、`std::return_temporary_buffer` |

> 上表只列 `inherited>0` 的接口组（delta 列是该组内 delta 行数）；本模块其余 delta 行见 §3 分组表。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现 | 0 | 本模块无新增 A 实现（算法本体 1.0.4 前已存在） | — |
| 1.0.5 B→A | 4 | `std::min`/`std::max` 两值（含/不含 Compare）4 行：返回 `const T&`、比较顺序与 C++14 一致；实现 `include/cxx14/detail/container/algorithm.hpp:372-397`，无源码改动 | `unit/algorithm/minmax_permutation_test.cpp:TEST(AlgorithmMinMaxPermutation, MinTwoValueReferenceSemantics)/(MaxTwoValueReferenceSemantics)`；`unit/algorithm/iterator_category_edges_test.cpp:TEST(AlgorithmIteratorEdges, MinMaxTernaryAndReferenceArms)` |

> `minmax` 两值 2 行不属于升级项：C++98 `pair` 不能持引用，返回按值 `pair<T,T>`，保留 B（见 §3）。

## 5. 与 GCC 6.4 公开面差异摘要

reference **153** 行 / target **106** 行 / diff **132** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 47 | 36 | 2 | 4 | 5 |
| signature_mismatch | 85 | 80 | 3 | 2 | 0 |

**差异要点（与 GCC 6.4 `<algorithm>`/`<numeric>` 对比）**

- **等价面**：A 116 行（1.0.3 为 112）中，80 行只是模板形参命名/返回拼写差异（`_FIter`/`_IIter` 等），32 行是“实体定义在
  `detail/container/algorithm.hpp`、公开聚合头 include 展开”造成的 reference-only 抽取 artifact——两者调用语义与 GCC 一致。
- **不提供面**：`initializer_list` 重载 6 行（C，需花括号实参语法）；`random_shuffle` 2 行（C++14 弃用/C++17 移除）、
  `get/return_temporary_buffer` 2 行（C++17 移除）、`__cpp_lib_*` 1 行（D）。
- **载体差异**：算法版 `move`/`move_backward` 用 `tag<T>` 载体（B）；`minmax` 两值按值返回 `pair<T,T>`（B）；
  `shuffle` 引擎 = `gen(n)` 而非 URBG（B）。
- GCC 参考面的 102 行转发声明摊在 `bits/algorithmfwd.h`，本库无“转发声明 + 实体定义”的分层，故 reference_only 偏多。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。 B 5 行是 C++98 语言/载体限制下的**可复现近似**（边界与证据见 §3/§9），不得当 A 等价。 C 6 / D 5 行是**显式不提供**，均有负向用例锁定“真的没有”。 1.0.5 只有本模块 4 行经复核 B→A（语义等价可证），不存在“近似冒充 A”。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `algorithm.md` | 102 行 = A 89 / B 4 / C 8 / D 1 | 有（§9：9 行 B 逐行处置） | `tests/unit/algorithm/`：18 TU / 212 TEST | `tests/negative/algorithm/`：11 条 |

**契约口径说明**：契约 102 行是**接口族**（例如 `find_end[,pred]` 两形态合并一行），分类 CSV 132 行是**差异行**
（每个重载/模板形态各一行），两者不可直接相减。1.0.5 更新：§9 新增 9 行 B 处置，`#79/#80` 由 B 改 A（§0 计数 A 89 / B 4）。

**1.0.5 证据增量**：新增负向 `tests/negative/algorithm/neg_algorithm_shuffle_temporary_engine.cpp`（锁定 shuffle 临时引擎
不可绑定）；`unit/algorithm/minmax_permutation_test.cpp` 锁定 min/max 两值返回引用身份（支持 B→A）。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module algorithm --gate`。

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

> 口径自检：本模块 132 = A 116 + B 5 + C 6 + D 5；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [契约（§1 接口族 / §9 B 处置）](../../test-contract/algorithm.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/algorithm/`](../../../tests/unit/algorithm/)、[`tests/negative/algorithm/`](../../../tests/negative/algorithm/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
