# iterator 模块 API 对照表（1.0.6）

> 模块：`iterator` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `iterator` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**89 行 = A 72 / B 3 / C 2 / D 12**，其中 C++98 可直接使用（inherited）**12** 行、C++14 delta **77** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **89 差异行**；`docs/test-contract/iterator.md` 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面为**单头模块**：`iterator.hpp`（2117 行）自足提供标签、traits、工具函数、预定义迭代器与 range access。
reference 面 210 行；target 面 247 行——target 显式声明迭代器/适配器的五件套成员类型与 C++14 `cbegin/cend` 等公开入口，
而 reference 中这些成员多经 `std::iterator` 基类/内部基类**继承**、抽取不到独立行（extra-audit §4.5 NA 37 行）。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/iterator/iterator.hpp` | 2117 | 单聚合头：标签/traits/工具/预定义迭代器/range access |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [iterator] 24.2 标签、24.4 工具（traits/distance/advance/next/prev）、24.5 预定义迭代器（reverse/insert/move/stream/streambuf）、24.6 流迭代器、24.7 range access | — |
| reference 面（GCC 6.4 C++14） | 210 行 | `api-surface/reference.csv` 中 `module=iterator` 的公开条目 |
| target 面（本库） | 247 行 | `api-surface/target.csv` 中 `module=iterator` 的公开条目 |
| 差异行（A/B/C/D 全集） | 89 行 | `diff/differences.csv`；本模块 89 = A+B+C+D（见 §2） |
| 模块归属 | `iterator`（仅本模块） | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| reference_only | 15 |
| target_only | 52 |
| signature_mismatch | 22 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 72 | 72 | 1.0.5 未变（无升级行） |
| B | 3 | 3 | 1.0.5 未变（无升级行） |
| C | 2 | 2 | 1.0.5 未变（无升级行） |
| D | 12 | 12 | 1.0.5 未变（无升级行） |
| **合计** | 89 | 89 | A+B+C+D = 本模块 89 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 5 | 67 | 72 |
| B | 0 | 3 | 3 |
| C | 0 | 2 | 2 |
| D | 7 | 5 | 12 |
| **合计** | 12 | 77 | 89 |

1.0.5 B 行处置（`b-actions/core.csv`）：

| 1.0.5 处置 | 行数 | 说明 |
|---|---|---|
| keep-B（保留可复现边界） | 3 | 1.0.5 B 处置 `keep-B`，逐行见 `b-actions/core.csv` |
| fix（修证据缺口，仍为 B） | 0 | 补负向/边界测试或订正契约，分类不变 |
| upgrade-A（复核后 B→A） | 0 | 语义等价可证，无源码语义改动 |

> A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的**完整差异分类**，不是“需实现清单”：
> A = 语义等价（含纯表示/抽取/转发差异与已提供）；B = 有可复现边界的近似（C++98 语言/平台/载体限制）；
> C = C++98 不可诚实模拟、显式不提供；D = 废弃/C++17+/SD-6 宏/超标准扩展等政策不提供。

## 3. 按接口组的 A/B/C/D 分类表

> 一行一个接口组（`classification/core.csv` 的 `group` 列）；行数是**差异行**计数，与契约 §1 的「接口族」口径不同（见 §6）。
> A/B/C/D 为 **1.0.5 值**（已含 10 行 B→A 中属于本模块的升级）；`diff_type` 是该组行的差异类型分布。
> B 组逐行处置与可复现边界见 `b-actions/core.csv` 与 `docs/test-contract/iterator.md` §9；C/D 组由负向用例锁定“真的没有”。

| 接口组 | 行数 | diff_type | A/B/C/D | 标准条款 | 目标状态 | 边界 / 处置 / 证据 | 证据（ref → target） | 契约锚点 |
|---|---|---|---|---|---|---|---|---|
| `iterator-typedefs` | 48 | target_only×48 | A×48 | [iterator.traits]/[iterator.range] 24.* | A48 已提供·语义等价 | 标准成员类型（迭代器/迭代器适配器的五件套）或 C++14 cbegin/cend 等公开入口；reference 经 std::iterator 基类/内部基类继承未展开成独立行（extra-audit §4.5 NA 37 行），属参考面漏采… | `iterator/iterator.hpp:1961`（target-only） | `docs/test-contract/iterator.md` §1 |
| `iterator-representation` | 18 | signature_mismatch×18 | A×18 | [iterator.range]/[iterator.traits] 24.* | A18 已提供·语义等价 | C++14 auto/decltype 返回类型与 class 基类（std::iterator 改直接声明）在 C++98 以显式返回类型/类型选择器表达；合法 range/适配器语义等价（契约 #12/#21/#28–#32） | `bits/streambuf_iterator.h:50` → `iterator/iterator.hpp:1526` | `docs/test-contract/iterator.md` §1 |
| `iterator-base-d` | 6 | reference_only×6 | D×6 | [iterator.tags]（C++17 deprecated） | D6 不提供（废弃/C++17+/政策） | std::iterator 基类：C++17 弃用、C++20 移除（[iterator.tags] 历史）；本库 D 类不提供，输入/输出迭代器五件套改为直接声明（iterator.hpp:1526/1661 注释） | `bits/stl_iterator_base_types.h:118`（reference-only） | `docs/test-contract/iterator.md` §1 |
| `iterator-extension-d` | 3 | target_only×3 | D×3 | [iterator.traits] 24.4.1（互操作扩展） | D3 不提供（废弃/C++17+/政策） | B6 tag/类别归一入口是**超标准公开扩展名**（非 std C++14 公开 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | `iterator/iterator.hpp:327`（target-only） | `docs/test-contract/iterator.md` §1 |
| `iterator-tag-carrier` | 3 | signature_mismatch×3 | B×3 | [insert.iterator] 24.5.2/24.5.4 | B3 已提供·可复现边界 | 插入迭代器 `operator=(value_type&&)` 以 `operator=(const tag<value_type>&)` 载体提供：语义等价、语法不同；宿主 std 容器不接受 `tag<T>` 载体（互操作边界）。契约 #18/#19/#20；证据 `unit/iterator/insert_iterators_test.cpp:TEST(InsertIterators, BackInserterWrites)/(FrontInserterWrites)/(InsertInserterWrites)`。 | `bits/stl_iterator.h:491` → `iterator/iterator.hpp:898` | `docs/test-contract/iterator.md` §1；§9 |
| `iterator-initlist` | 2 | reference_only×2 | C×2 | [iterator.range] 24.7（C++11） | C2 不提供（C++98 不可模拟） | initializer_list 的 range access 重载需花括号实参语法，C++98 不可书写/模拟 → 不提供（契约 #34） | `bits/range_access.h:198`（reference-only） | `docs/test-contract/iterator.md` §1 |
| `iterator-other-refonly` | 2 | reference_only×2 | A×2 | [iterator] 24.* | A2 已提供·语义等价 | reference_only 为宿主标准库实现细节/抽取表示差异，公开语义已由 target 等价提供 | `bits/streambuf_iterator.h:293`（reference-only） | `docs/test-contract/iterator.md` §1 |
| `iterator-standard-member` | 2 | reference_only×2 | A×2 | [istreambuf.iterator] 24.5.3 | A2 已提供·语义等价 | istreambuf_iterator 的 `=default` 拷贝构造/析构是标准隐式成员（C++98 隐式声明等价）；reference 只是实现拼写差异（契约 #26/#27 A） | `bits/streambuf_iterator.h:106`（reference-only） | `docs/test-contract/iterator.md` §1 |
| `global-noexcept-artifact` | 1 | signature_mismatch×1 | A×1 | C++14 接口的 noexcept/constexpr 标注（C++98 不可表达） | A1 已提供·语义等价 | 仅 noexcept/constexpr/inline 等 C++98 不可表达限定符、或空白/命名空间前缀拼写差异：签名与运行期语义同一；noexcept 以文档化异常保证替代、constexpr 编译期求值承诺不在本库公开面（C 类，见各模块文档）… | `bits/streambuf_iterator.h:275` → `iterator/iterator.hpp:1719` | `docs/test-contract/iterator.md` §1 |
| `iterator-ftm` | 1 | reference_only×1 | D×1 | SD-6 feature-test macro | D1 不提供（废弃/C++17+/政策） | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族 | `bits/stl_iterator.h:406`（reference-only） | `docs/test-contract/iterator.md` §1 |
| `iterator-internal-d` | 1 | reference_only×1 | D×1 | [istreambuf.iterator] 24.5.3 | D1 不提供（废弃/C++17+/政策） | istreambuf_iterator 的 friend copy/find 重载是 libstdc++ 内部优化特化（非标准公开 API/内部符号）；按 1.0.3 口径不当作本库应提供的公开面（通用算法语义等价可用） | `bits/streambuf_iterator.h:74`（reference-only） | `docs/test-contract/iterator.md` §1 |
| `iterator-leak` | 1 | target_only×1 | D×1 | 组织契约（detail 内部） | D1 不提供（废弃/C++17+/政策） | 内部实现命名空间 iterator_detail（range 探测/宿主 tag 归一内部设施）泄漏到公开面；政策：detail 为内部命名空间，应移入 detail::iterator 并保留 B6 公开归一入口不变 | `iterator/iterator.hpp:1771`（target-only） | `docs/test-contract/iterator.md` §1 |
| `iterator-valarray` | 1 | reference_only×1 | A×1 | [iterator.range] / <valarray> | A1 已提供·语义等价 | std::valarray 是宿主 <valarray> 的类型（GCC iterator/range 头 include 链带入），本库不重写 valarray 而提供其 begin/end/cbegin/cend/crbegin/crend 互操作（契约 #32 B 互操作） | `bits/range_access.h:102`（reference-only） | `docs/test-contract/iterator.md` §1 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 89 行中 inherited **12** 行、delta **77** 行。

| 接口组 | inherited | delta | 代表 inherited 接口（完整清单见 cxx98-inherited.csv） |
|---|---|---|---|
| `global-noexcept-artifact` | 1 | 0 | `std::ostreambuf_iterator::failed` |
| `iterator-base-d` | 6 | 0 | `std::iterator`、`std::iterator::difference_type`、`std::iterator::iterator_category`、`std::iterator::pointer` 等 |
| `iterator-internal-d` | 1 | 0 | `std::copy` |
| `iterator-other-refonly` | 2 | 0 | `std::copy`、`std::find` |
| `iterator-representation` | 2 | 16 | `std::istreambuf_iterator`、`std::ostreambuf_iterator` |

> 上表只列 `inherited>0` 的接口组（delta 列是该组内 delta 行数）；本模块其余 delta 行见 §3 分组表。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现 | 0 | 本模块无 A 实现行 | — |
| 1.0.5 B→A | 0 | 无升级；3 行 tag 载体保留 B | `b-actions/core.csv`（keep-B 3） |

## 5. 与 GCC 6.4 公开面差异摘要

reference **210** 行 / target **247** 行 / diff **89** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 15 | 5 | 0 | 2 | 8 |
| target_only | 52 | 48 | 0 | 0 | 4 |
| signature_mismatch | 22 | 19 | 3 | 0 | 0 |

**差异要点（与 GCC 6.4 `<iterator>` 对比）**

- **target 面略大**（247 vs 210）：target 显式声明迭代器/适配器的五件套成员类型与 C++14 `cbegin/cend` 等入口（48 行
  target_only），而 reference 经 `std::iterator` 基类/内部基类**继承**、抽取不到独立行（extra-audit §4.5 NA）。
- **不提供面**：`std::iterator` 基类 6 行（C++17 弃用/C++20 移除，D）；`initializer_list` range access 2 行（C）；
  B6 tag/类别归一入口 3 行（超标准扩展名，D）；`__cpp_lib_make_reverse_iterator` 1 行（D）；内部命名空间
  `iterator_detail` 泄漏 1 行（D）；istreambuf_iterator 内部 friend 重载 1 行（D）。
- **载体/表示差异**：`auto/decltype` 返回在 C++98 用显式返回类型表达 18 行（A）；插入迭代器 `operator=(value_type&&)`
  以 tag 载体提供 3 行（B）；`noexcept` 未表达 1 行（A）。
- 参考面 103 行来自 `bits/stl_iterator.h` 的内部实现分层；本库单公开头 `iterator.hpp` 自足。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。 B 3 行是 C++98 语言/载体限制下的**可复现近似**（边界与证据见 §3/§9），不得当 A 等价。 C 2 / D 12 行是**显式不提供**，均有负向用例锁定“真的没有”。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `iterator.md` | 40 行 = A 34 / B 3 / C 2 / D 1 | 有（§9：3 行 tag 载体） | `tests/unit/iterator/`：10 TU / 51 TEST，`tests/regression/iterator/`：2 TU | `tests/negative/iterator/`：7 条 |

**契约口径说明**：契约 40 行是接口族（A 34 / B 3 / C 2 / D 1），分类 CSV 89 行是差异行。1.0.5 §9 登记 3 行
`iterator-tag-carrier` 保留 B；1.0.5 无新增测试（既有插入迭代器用例已覆盖边界）。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module iterator --gate`。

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

> 口径自检：本模块 89 = A 72 + B 3 + C 2 + D 12；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [契约（§1 / §9）](../../test-contract/iterator.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/iterator/`](../../../tests/unit/iterator/)、[`tests/negative/iterator/`](../../../tests/negative/iterator/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
