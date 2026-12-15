# cstddef 模块 API 对照表（1.0.6）

> 模块：`cstddef` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `cstddef` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**6 行 = A 6 / B 0 / C 0 / D 0**，其中 C++98 可直接使用（inherited）**4** 行、C++14 delta **2** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **6 差异行**；`docs/test-contract/cxx14.md`（#18/#19 公共基础头契约） 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面为单头 `cstddef.hpp`（46 行，**0 可执行行**）：`cxx14::size_t`/`ptrdiff_t`（`using ::std::…`，与宿主同一类型）、
`cxx14::max_align_t`（`using detail::max_align_t`）、宿主 `NULL`/`offsetof` 宏透传。该头同时被 iterator/container/bitset/
smart_ptr 等模块间接 include（target.csv `modules` 列可见 `cstddef; iterator; container; bitset`）。
参考 GCC 6.4 C++14 `<cstddef>` 的 7 行多来自 clang 内建 C 头与宿主 `<cstddef>` 抽取。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/cstddef.hpp` | 46 | 尺寸/对齐类型公开面（46 行，仅 include + using 转发） |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [cstddef] 18.2 / C11 7.19（`max_align_t`） | — |
| reference 面（GCC 6.4 C++14） | 7 行 | `api-surface/reference.csv` 中 `module=cstddef` 的公开条目 |
| target 面（本库） | 3 行 | `api-surface/target.csv` 中 `module=cstddef` 的公开条目 |
| 差异行（A/B/C/D 全集） | 6 行 | `diff/differences.csv`；本模块 6 = A+B+C+D（见 §2） |
| 模块归属 | `cstddef; iterator; container; bitset`（基础类型被多模块公开面引用） | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| reference_only | 4 |
| kind_mismatch | 2 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 6 | 6 | 1.0.5 未变（无升级行） |
| B | 0 | 0 | 1.0.5 未变（无升级行） |
| C | 0 | 0 | 1.0.5 未变（无升级行） |
| D | 0 | 0 | 1.0.5 未变（无升级行） |
| **合计** | 6 | 6 | A+B+C+D = 本模块 6 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 4 | 2 | 6 |
| B | 0 | 0 | 0 |
| C | 0 | 0 | 0 |
| D | 0 | 0 | 0 |
| **合计** | 4 | 2 | 6 |

1.0.5 B 行处置（`b-actions/core.csv`）：

> 本模块 1.0.3 分类中**无 B 行**，`b-actions/core.csv` 中没有本模块处置行；A/C/D 分类保持 1.0.3 冻结值。

> A/B/C/D 仍是「本库 target 公开面 vs GCC 6.4 C++14 reference 公开面」的**完整差异分类**，不是“需实现清单”：
> A = 语义等价（含纯表示/抽取/转发差异与已提供）；B = 有可复现边界的近似（C++98 语言/平台/载体限制）；
> C = C++98 不可诚实模拟、显式不提供；D = 废弃/C++17+/SD-6 宏/超标准扩展等政策不提供。

## 3. 按接口组的 A/B/C/D 分类表

> 一行一个接口组（`classification/core.csv` 的 `group` 列）；行数是**差异行**计数，与契约 §1 的「接口族」口径不同（见 §6）。
> A/B/C/D 为 **1.0.5 值**（已含 10 行 B→A 中属于本模块的升级）；`diff_type` 是该组行的差异类型分布。
> 本模块无 B 行；C/D 组由负向用例锁定“真的没有”。

| 接口组 | 行数 | diff_type | A/B/C/D | 标准条款 | 目标状态 | 边界 / 处置 / 证据 | 证据（ref → target） | 契约锚点 |
|---|---|---|---|---|---|---|---|---|
| `cstddef-host-macro` | 2 | reference_only×2 | A×2 | [cstddef] 18.2 / C99 7.17 | A2 已提供·语义等价 | 宿主 C 标准宏透传：cxx14/cstddef.hpp 直接 include 宿主 <cstddef>，NULL/offsetof 与 <cstddef> 一致全局可用；reference 行来自 C 头，属抽取口径重复 | `host:__stddef_null.h:21`（reference-only） | `docs/test-contract/cxx14.md` §1 |
| `cstddef-max-align` | 2 | reference_only×2 | A×2 | [cstddef] 18.2 / C11 7.19 | A2 已提供·语义等价 | cxx14::max_align_t 已等价提供（using detail::max_align_t，实参对齐不小于 C++11 std::max_align_t）；reference 的 C 头 struct/typedef 行是同一实体的全局命名空间重复抽取… | `host:__stddef_max_align_t.h:19`（reference-only） | `docs/test-contract/cxx14.md` §1 |
| `cstddef-represent` | 2 | kind_mismatch×2 | A×2 | [cstddef] 18.2 | A2 已提供·语义等价 | 同一实体（cxx14::size_t/ptrdiff_t = using ::std::…）的表示差异：C 头为 typedef、本库为 using 转发，类型同一；契约 cxx14.md #19 判 A | `host:__stddef_ptrdiff_t.h:18` → `cstddef.hpp:38` | `docs/test-contract/cxx14.md` §1 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 6 行中 inherited **4** 行、delta **2** 行。

| 接口组 | inherited | delta | 代表 inherited 接口（完整清单见 cxx98-inherited.csv） |
|---|---|---|---|
| `cstddef-host-macro` | 2 | 0 | `NULL`、`offsetof` |
| `cstddef-represent` | 2 | 0 | `ptrdiff_t`、`size_t` |

> 上表只列 `inherited>0` 的接口组（delta 列是该组内 delta 行数）；本模块其余 delta 行见 §3 分组表。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现 | 0 | 公开头自 1.0.3 起即为 `include + using` 转发（0 可执行行） | `include/cxx14/cstddef.hpp` |
| 1.0.5 B→A | 0 | 6 行分类自始为 A | `classification/core.csv` cstddef 组 |

## 5. 与 GCC 6.4 公开面差异摘要

reference **7** 行 / target **3** 行 / diff **6** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 4 | 4 | 0 | 0 | 0 |
| kind_mismatch | 2 | 2 | 0 | 0 | 0 |

**差异要点（与 GCC 6.4 `<cstddef>` 对比）**

- reference 7 行多数来自 **clang 内建 C 头**（`__stddef_*.h`）与宿主 `<cstddef>`；target 只有 3 行
  `cxx14::size_t` / `ptrdiff_t` / `max_align_t`，其中 `size_t`/`ptrdiff_t` 与宿主**同一类型**（using 转发）。
- `kind_mismatch` 2 行 = C 头 `typedef` vs 本库 `using` 的表示差异（A）；reference_only 4 行 = `NULL`/`offsetof`
  宿主宏透传 2 行 + `max_align_t` 的 C struct/typedef 同实体重复抽取 2 行（A）。
- **平台边界**：`max_align_t` 对齐取“任何受支持标量的最大对齐”（GNU/Clang 用 `__attribute__((aligned))`，
  i386/x86_64/arm64 实测 16；MSVC x86/x64 为 8，与 MSVC `std::max_align_t` 一致）。该数值差异在契约
  `cxx14.md` #19 记为 **B 平台备注**，不改变本表 6 行的 A 判定。
- 不提供：`nullptr_t`（C++98 无 nullptr 关键字，虚假模拟不做；C 类，见 `cxx14.md` #20）、`byte`（C++17）。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `cxx14.md` #18/#19 公共基础头契约 | #19：A（`size_t`/`ptrdiff_t`/`max_align_t`/`offsetof`） | 无 B 组（平台对齐数值为 B 备注） | `tests/unit/cxx14/cstddef_test.cpp`：4 TEST + host-first/lib-first 顺序变体 | `tests/negative/cxx14/`（nullptr_t/byte 域） |

**契约口径说明**：`cstandard` 域无独立契约文件，公共基础头契约在 `docs/test-contract/cxx14.md` #18/#19（伞头模块）；
与分类 CSV 的 6 行差异对应关系：`size_t`/`ptrdiff_t` 2 行 → #19 A；`NULL`/`offsetof` 2 行 → #19 宏透传；
`max_align_t` 2 行 → #19 A + 平台对齐 B 备注。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module cstddef --gate`。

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

> 口径自检：本模块 6 = A 6 + B 0 + C 0 + D 0；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [公共基础头契约（#19）](../../test-contract/cxx14.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/cxx14/`](../../../tests/unit/cxx14/)、[`tests/negative/cxx14/`](../../../tests/negative/cxx14/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
