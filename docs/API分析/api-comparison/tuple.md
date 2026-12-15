# tuple 模块 API 对照表（1.0.6）

> 模块：`tuple` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `tuple` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**253 行 = A 28 / B 193 / C 30 / D 2**，其中 C++98 可直接使用（inherited）**11** 行、C++14 delta **242** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **253 差异行**；`docs/test-contract/tuple.md` 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面为单头模块：`tuple.hpp`（3313 行），逐段移植 GCC 6.4 `tuple` 头（`_Head_base`/`_Tuple_impl`/`tuple`/
`tuple<>`/pair 接口/`__tuple_compare`/`tuple_cat` 45 重载），变参模板全部展开为 **0~8 元定长**。
reference 面 134 行、target 面 162 行；target 更大来自定长展开产生的更多重载与 tag 载体入口。`pair` 的定义在
utility 支撑层（`detail/container/pair.hpp`），tuple 契约通过 utility/tuple 两个公开入口验证其可达性。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/tuple/tuple.hpp` | 3313 | 单聚合头：tuple/pair 辅助/tuple_cat/get/tuple_size/tuple_element/比较/swap |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [tuple] 20.4.2（构造/赋值/elem/helper/creation/rel/swap）；pair 相关 [pair] 20.3.2 的 tuple 接口；[tuple.apply] 20.4.2.9 为 C++17（D） | — |
| reference 面（GCC 6.4 C++14） | 134 行 | `api-surface/reference.csv` 中 `module=tuple` 的公开条目 |
| target 面（本库） | 162 行 | `api-surface/target.csv` 中 `module=tuple` 的公开条目 |
| 差异行（A/B/C/D 全集） | 253 行 | `diff/differences.csv`；本模块 253 = A+B+C+D（见 §2） |
| 模块归属 | `tuple`（仅本模块） | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| reference_only | 97 |
| target_only | 125 |
| signature_mismatch | 29 |
| kind_mismatch | 2 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 28 | 28 | 1.0.5 未变（无升级行） |
| B | 193 | 193 | 1.0.5 未变（无升级行） |
| C | 30 | 30 | 1.0.5 未变（无升级行） |
| D | 2 | 2 | 1.0.5 未变（无升级行） |
| **合计** | 253 | 253 | A+B+C+D = 本模块 253 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 11 | 17 | 28 |
| B | 0 | 193 | 193 |
| C | 0 | 30 | 30 |
| D | 0 | 2 | 2 |
| **合计** | 11 | 242 | 253 |

1.0.5 B 行处置（`b-actions/core.csv`）：

| 1.0.5 处置 | 行数 | 说明 |
|---|---|---|
| keep-B（保留可复现边界） | 193 | 1.0.5 B 处置 `keep-B`，逐行见 `b-actions/core.csv` |
| fix（修证据缺口，仍为 B） | 0 | 补负向/边界测试或订正契约，分类不变 |
| upgrade-A（复核后 B→A） | 0 | 语义等价可证，无源码语义改动 |

> A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的**完整差异分类**，不是“需实现清单”：
> A = 语义等价（含纯表示/抽取/转发差异与已提供）；B = 有可复现边界的近似（C++98 语言/平台/载体限制）；
> C = C++98 不可诚实模拟、显式不提供；D = 废弃/C++17+/SD-6 宏/超标准扩展等政策不提供。

## 3. 按接口组的 A/B/C/D 分类表

> 一行一个接口组（`classification/core.csv` 的 `group` 列）；行数是**差异行**计数，与契约 §1 的「接口族」口径不同（见 §6）。
> A/B/C/D 为 **1.0.5 值**（已含 10 行 B→A 中属于本模块的升级）；`diff_type` 是该组行的差异类型分布。
> B 组逐行处置与可复现边界见 `b-actions/core.csv` 与 `docs/test-contract/tuple.md` §9；C/D 组由负向用例锁定“真的没有”。

| 接口组 | 行数 | diff_type | A/B/C/D | 标准条款 | 目标状态 | 边界 / 处置 / 证据 | 证据（ref → target） | 契约锚点 |
|---|---|---|---|---|---|---|---|---|
| `tuple-arity-b` | 75 | target_only×46/reference_only×24/signature_mismatch×4/kind_mismatch×1 | B×75 | [tuple] 20.4.2/[tuple.rel] 20.4.2.7 | B75 已提供·可复现边界 | tuple 类/构造/赋值/swap/比较的 C++14 变参模板 → **0~8 元定长展开**：0~8 元内逐元素语义与标准一致，9+ 元硬错。契约 #2-#9/#33；证据 `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, DefaultAndElementwiseArities)/(ForwardingConstructorBoundary)`；负向 `neg_arity9_tuple.cpp`。 | `tuple:815` → `tuple/tuple.hpp:2182` | `docs/test-contract/tuple.md` §1；§9 |
| `tuple-cat-arity-b` | 55 | target_only×54/signature_mismatch×1 | B×55 | [tuple.creation] 20.4.2.4/8-10 | B55 已提供·可复现边界 | `tuple_cat`：C++14 变参模板 → 0~8 元单/双源 54 组合定长展开；**源数 ≤2、总元数 ≤8**，超出硬错；右值源无 tag 载体重载。契约 #18/#34；证据 `unit/tuple/tuple_cat_test.cpp:TEST(TupleCat, SingleSourceArities)/(NonEmptySourcePairs)`；负向 `neg_tuple_cat_three_sources.cpp`、`neg_tuple_cat_total_arity9.cpp`、`neg_tuple_cat_rvalue_source.cpp`。 | `tuple:1530` → `tuple/tuple.hpp:3299` | `docs/test-contract/tuple.md` §1；§9 |
| `tuple-alloc-ctor-c` | 29 | reference_only×29 | C×29 | [tuple.cnstr] C++11 uses_allocator / [allocator.uses]/[tuple.cnstr]… | C29 不提供（C++98 不可模拟） | uses_allocator<tuple<...>> 偏特化服务于 allocator-extended tuple 构造；C++11 uses_allocator 构造在 C++98 移植中明确不提供（contract tuple #30 C） | `tuple:1568`（reference-only） | `docs/test-contract/tuple.md` §1 |
| `tuple-creation-arity-b` | 27 | target_only×24/signature_mismatch×3 | B×27 | [tuple.creation] 20.4.2.4 | B27 已提供·可复现边界 | `make_tuple`/`tie`/`forward_as_tuple` 0~8 元；`forward_as_tuple` **仅左值**、返回 `tuple<T&>` 而非 C++14 `tuple<T&&>`，右值实参硬错。契约 #14/#15/#17/#33/#35；证据 `unit/tuple/tuple_make_tie_test.cpp:TEST(TupleMakeTie, MakeTupleArities)/(TieAritiesAndAssignment)/(ForwardAsTuple)`；负向 `neg_forward_as_tuple_rvalue.cpp`、`neg_make_tuple_arity9.cpp`。 | `tuple:1403` → `tuple/tuple.hpp:2559` | `docs/test-contract/tuple.md` §1；§9 |
| `tuple-pair-a` | 23 | reference_only×17/signature_mismatch×6 | A×23 | [pair] 20.3.2/[tuple.rel] 20.4.2.7 / [pair] 20.3.2 | A23 已提供·语义等价 | pair 类/成员类型/field 由 target 的 pair（::std::pair 复用 + C++98 载体）等价提供；reference 行为 C++14 形态的表示差异（contract utility #1-#8/#13-#16 A） | `bits/stl_pair.h:194`（reference-only） | `docs/test-contract/tuple.md` §1 |
| `tuple-tag-move-b` | 17 | reference_only×10/signature_mismatch×6/kind_mismatch×1 | B×17 | [tuple.cnstr] 20.4.2.1/12-19 | B17 已提供·可复现边界 | 移动/转发构造/赋值以 `cxx14::tag<tuple>` 载体提供：moved-from 源元素被搬空、引用元素须绑定原 referent；语义等价、语法不同。契约 #7/#8；证据 `unit/tuple/tuple_construct_test.cpp:TEST(TupleConstruct, TagMoveConstructors)/(ConvertingMoveConstructors)`；负向 `neg_reference_element_from_rvalue.cpp`。 | `tuple:822` → `tuple/tuple.hpp:2191` | `docs/test-contract/tuple.md` §1；§9 |
| `tuple-pair-rvalue-b` | 12 | reference_only×12 | B×12 | [pair] 20.3.2 / [pairs] 20.3.3/[pairs] 20.3.3 | B12 已提供·可复现边界 | pair 的 C++14 右值/转发入口以 tag 转发三段形态覆盖（不伪造 `T&&`）；`make_pair` 按值形参（move-only 走 tag）。契约 utility #9-#12/#21；证据 `unit/utility/pair_tag_test.cpp:TEST(UtilityPairTag, TagMoveCtorAndAssign)`、`unit/utility/make_pair_test.cpp`；负向 `neg_make_pair_move_only_rejected.cpp`。 | `bits/stl_pair.h:289`（reference-only） | `docs/test-contract/tuple.md` §1；§9 |
| `tuple-get-lvalue-a` | 4 | signature_mismatch×3/reference_only×1 | A×4 | [tuple.elem] 20.4.2.6 | A4 已提供·语义等价 | tuple get<I>/get<T> 左值/const 形态由 target 等价提供（变参→0~8 定长展开在固定索引下语义一致；契约 #10/#11 A） | `tuple:1264`（reference-only） | `docs/test-contract/tuple.md` §1 |
| `tuple-element-arity-b` | 2 | reference_only×1/signature_mismatch×1 | B×2 | [tuple.helper] 20.4.2.5/3-4 | B2 已提供·可复现边界 | `tuple_element` 变参偏特化 → 0~8 元定长特化：固定索引语义一致，9+ 元硬错。契约 #13/#33；证据 `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, TupleSizeAndElementTraits)`；负向 `neg_tuple_element_out_of_bounds.cpp`。 | `tuple:1235`（reference-only） | `docs/test-contract/tuple.md` §1；§9 |
| `tuple-get-rvalue-b` | 2 | signature_mismatch×2 | B×2 | [tuple.elem] 20.4.2.6 | B2 已提供·可复现边界 | 右值 `get`（`get<I>(tuple&&)`、`get<T>(tuple&&)`）以 `get(const tag<tuple>&)` 载体返回元素左值；`get<T>(tuple&&)` 形态不提供（用 `get<I>` + move 表达）。契约 #10/#37；证据 `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, GetByIndexLvalueConstAndTag)`；负向 `neg_get_type_on_tag_tuple_not_provided.cpp`。 | `tuple:1299` → `tuple/tuple.hpp:1631` | `docs/test-contract/tuple.md` §1；§9 |
| `tuple-swap-arity-b` | 2 | reference_only×1/signature_mismatch×1 | B×2 | [tuple.swap] 20.4.2.8 | B2 已提供·可复现边界 | tuple 自由 `swap` 的 C++14 变参形态 → 0~8 元定长；ADL/成员 swap 语义一致。契约 #20/#33；证据 `unit/tuple/tuple_swap_test.cpp:TEST(TupleSwap, FreeSwapArities)/(AdlCustomSwap)`。 | `tuple:1550`（reference-only） | `docs/test-contract/tuple.md` §1；§9 |
| `tuple-ftm` | 1 | reference_only×1 | D×1 | SD-6 feature-test macro | D1 不提供（废弃/C++17+/政策） | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族 | `tuple:1278`（reference-only） | `docs/test-contract/tuple.md` §1 |
| `tuple-leak` | 1 | target_only×1 | D×1 | 组织契约（公开面净化） | D1 不提供（废弃/C++17+/政策） | 静态断言诊断 typedef（名字含 __LINE__）作为类域 type_alias 泄漏到公开面；政策：仅编译期诊断名不应成为公开 API，应改 private/改用 detail 静态断言 helper | `tuple/tuple.hpp:1573`（target-only） | `docs/test-contract/tuple.md` §1 |
| `tuple-piecewise-c` | 1 | reference_only×1 | C×1 | [pair] 20.3.2 / [pairs] 20.3 | C1 不提供（C++98 不可模拟） | pair piecewise 构造（pair(piecewise_construct_t, tuple<..>, tuple<..>)）：C++98 无变参模板与 tuple 解包，不能诚实模拟 → 不提供（contract utility #23 C） | `bits/stl_pair.h:360`（reference-only） | `docs/test-contract/tuple.md` §1 |
| `tuple-representation` | 1 | signature_mismatch×1 | A×1 | [pair.piecewise] 20.3.2 | A1 已提供·语义等价 | piecewise_construct_t 构造：reference `explicit ... = default` vs target 显式空构造，语义等价（C++98 无 =default） | `bits/stl_pair.h:76` → `tuple/tuple.hpp:107` | `docs/test-contract/tuple.md` §1 |
| `tuple-size-arity-b` | 1 | signature_mismatch×1 | B×1 | [tuple.helper] 20.4.2.5/1-2 | B1 已提供·可复现边界 | `tuple_size` 变参偏特化 → 0~8 元定长特化：固定元数语义一致，9+ 元硬错。契约 #12/#33；证据 `unit/tuple/tuple_get_traits_test.cpp:TEST(TupleGet, TupleSizeAndElementTraits)`。 | `tuple:1242` → `tuple/tuple.hpp:1583` | `docs/test-contract/tuple.md` §1；§9 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 253 行中 inherited **11** 行、delta **242** 行。

| 接口组 | inherited | delta | 代表 inherited 接口（完整清单见 cxx98-inherited.csv） |
|---|---|---|---|
| `tuple-pair-a` | 11 | 12 | `std::pair`、`std::pair::first`、`std::pair::second`、`std::pair::first_type` 等 |

> 上表只列 `inherited>0` 的接口组（delta 列是该组内 delta 行数）；本模块其余 delta 行见 §3 分组表。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现 | 0 | 本模块无 A 实现行 | — |
| 1.0.5 B→A | 0 | 193 行 B 全部 keep-B（无低风险可升级项） | `b-actions/core.csv`（keep-B 193） |

## 5. 与 GCC 6.4 公开面差异摘要

reference **134** 行 / target **162** 行 / diff **253** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 97 | 18 | 48 | 30 | 1 |
| target_only | 125 | 0 | 124 | 0 | 1 |
| signature_mismatch | 29 | 10 | 19 | 0 | 0 |
| kind_mismatch | 2 | 0 | 2 | 0 | 0 |

**差异要点（与 GCC 6.4 `<tuple>` 对比）**

- **target 面较大**（162 vs 134）：变参模板被展开为 0~8 元定长（arity 75、cat 55、creation 27、element/size/swap 5，共 162 行 B），
  右值入口以 tag 载体重载，故 target 行更多；reference 的 `tuple_cat` 45 重载在本库为 54 个定长组合。
- **等价面（A 28）**：pair 类/成员/field/比较共 23 行（reference 行来自 `<utility>`/`bits/stl_pair.h`，本库 pair 由
  utility 提供、tuple 聚合头 include 展开）、`get<I>` 左值/const 4 行、`piecewise_construct_t` 表示 1 行。
- **不提供面**：`uses_allocator<tuple>` + allocator-extended tuple 构造 29 行（C，C++11 uses_allocator 构造不提供）、
  pair piecewise 构造 1 行（C，C++98 无变参解包）、`__cpp_lib_tuples_by_type` 1 行、诊断 typedef 泄漏 1 行（D）。
- **边界（B 193）**：0~8 元定长展开（arity 75、cat 55、creation 27、element/size/swap 5）、tag 移动 17、
  右值 get 2、pair 右值入口 12；9+ 元、>2 源 tuple_cat、右值 forward_as_tuple 均硬错并有负向用例。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。 B 193 行是 C++98 语言/载体限制下的**可复现近似**（边界与证据见 §3/§9），不得当 A 等价。 C 30 / D 2 行是**显式不提供**，均有负向用例锁定“真的没有”。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `tuple.md` | 42 行 = A 28 / B 11 / C 1 / D 2 | 有（§9：193 行 B 分 8 组） | `tests/unit/tuple/`：8 TU / 52 TEST | `tests/negative/tuple/`：21 条 |

**契约口径说明**：契约 42 行是接口族（A 28 / B 11 / C 1 / D 2），分类 CSV 253 行是差异行。1.0.5 §9 把 193 行 B
按 8 组（arity/cat/creation/tag-move/pair-rvalue/element/swap/get-rvalue/size）逐组补齐边界与负向锚点，**全部保留 B**，
无升级项。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module tuple --gate`。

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

> 口径自检：本模块 253 = A 28 + B 193 + C 30 + D 2；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [契约（§1 / §9）](../../test-contract/tuple.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/tuple/`](../../../tests/unit/tuple/)、[`tests/negative/tuple/`](../../../tests/negative/tuple/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
