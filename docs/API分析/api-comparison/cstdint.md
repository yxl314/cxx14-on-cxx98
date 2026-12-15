# cstdint 模块 API 对照表（1.0.6）

> 模块：`cstdint` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `cstdint` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**85 行 = A 85 / B 0 / C 0 / D 0**，其中 C++98 可直接使用（inherited）**85** 行、C++14 delta **0** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **85 差异行**；`docs/test-contract/cxx14.md`（#18 公共基础头契约） 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面为单头 `cstdint.hpp`（94 行，**0 可执行行**）：28 个定宽类型别名（`cxx14::int8_t`…`uintmax_t`，统一
`using detail::…`，与宿主 `<stdint.h>` typedef 同型）与 57 个 MIN/MAX/常量构造/宽字符 limits 宏（契约 `cxx14.md` #18
记 55 个定宽整型域宏，分类 CSV 多出 `WINT_MIN`/`WINT_MAX` 2 行宿主宏；全部由宿主 `<stdint.h>` 透传）。
该头同时被 atomic/chrono/ratio 等模块 include（target.csv `modules` 列 `cstdint; atomic` / `cstdint; chrono`）。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/cstdint.hpp` | 94 | 定宽整型公开面（94 行，仅 include + using 转发 + 宏门控） |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [cstdint] 18.4 / C99 7.18（C++11 [cstdint.syn] 同名同形） | — |
| reference 面（GCC 6.4 C++14） | 113 行 | `api-surface/reference.csv` 中 `module=cstdint` 的公开条目 |
| target 面（本库） | 28 行 | `api-surface/target.csv` 中 `module=cstdint` 的公开条目 |
| 差异行（A/B/C/D 全集） | 85 行 | `diff/differences.csv`；本模块 85 = A+B+C+D（见 §2） |
| 模块归属 | `cstdint; atomic` / `cstdint; chrono`（定宽类型被多模块公开面引用） | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| reference_only | 85 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 85 | 85 | 1.0.5 未变（无升级行） |
| B | 0 | 0 | 1.0.5 未变（无升级行） |
| C | 0 | 0 | 1.0.5 未变（无升级行） |
| D | 0 | 0 | 1.0.5 未变（无升级行） |
| **合计** | 85 | 85 | A+B+C+D = 本模块 85 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 85 | 0 | 85 |
| B | 0 | 0 | 0 |
| C | 0 | 0 | 0 |
| D | 0 | 0 | 0 |
| **合计** | 85 | 0 | 85 |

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
| `cstdint-host-macro` | 57 | reference_only×57 | A×57 | [cstdint] 18.4 / C99 7.18 | A57 已提供·语义等价 | 宿主 <stdint.h> 宏透传（detail/platform/compiler/stdint_limits.hpp 以宿主为单一事实源，#ifndef 兜底… | `host:stdint.h:244`（reference-only） | `docs/test-contract/cxx14.md` §1 |
| `cstdint-host-type` | 28 | reference_only×28 | A×28 | [cstdint] 18.4 | A28 已提供·语义等价 | 同一宿主 typedef：28 个定宽/least/fast/ptr/max 类型统一 cxx14:: 别名（using detail::…），并与宿主 <stdint.h> 全局 typedef 同型；reference 行来自 C 头，属抽取口径重复 | `host:stdint-intn.h:25`（reference-only） | `docs/test-contract/cxx14.md` §1 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 85 行中 inherited **85** 行、delta **0** 行。

| 接口组 | inherited | delta | 代表 inherited 接口（完整清单见 cxx98-inherited.csv） |
|---|---|---|---|
| `cstdint-host-macro` | 57 | 0 | `INT16_C`、`INT16_MAX`、`INT16_MIN`、`INT32_C` 等 |
| `cstdint-host-type` | 28 | 0 | `int16_t`、`int32_t`、`int64_t`、`int8_t` 等 |

> 上表只列 `inherited>0` 的接口组（delta 列是该组内 delta 行数）；本模块其余 delta 行见 §3 分组表。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现 | 0 | 公开头为 `include + using` 转发（0 可执行行） | `include/cxx14/cstdint.hpp` |
| 1.0.5 B→A | 0 | 85 行分类自始为 A（28 类型 + 57 宏） | `classification/core.csv` cstdint 组 |

## 5. 与 GCC 6.4 公开面差异摘要

reference **113** 行 / target **28** 行 / diff **85** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 85 | 85 | 0 | 0 | 0 |

**差异要点（与 GCC 6.4 `<cstdint>` 对比）**

- reference 113 行 = 28 类型 + 85 行宏/宿主全局 typedef 抽取；target 28 行 = `cxx14::` 下 28 个定宽类型别名
  （`using detail::…`），与宿主 `<stdint.h>` typedef **同型**（`int_fast16/32_t` 与 `std::int_fast16/32_t` 同型由
  源码保证，B13-AUDIT-01）。
- `reference_only` 85 行 = 57 个 MIN/MAX/常量构造宏 + 28 个宿主全局 typedef 行（C 头抽取重复）；宏无法命名空间化，
  由 `include/cxx14/cstdint.hpp` include 宿主 `<stdint.h>` 后**全局透传**（`#ifndef` 兜底，旧 glibc 的
  `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 门控由 detail 头临时定义/恢复）。
- 平台边界：64 位类型不写 `long long` 拼写（取宿主 typedef，`-pedantic-errors -Werror` 无 `-Wlong-long`）；
  `-m32`/ILP32 与极老平台（无 C99 `<stdint.h>`）不满足支持面属结构性限制。
- 不提供：`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX`（C 类，非定宽整型域，见 `cxx14.md` #18）。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `cxx14.md` #18/#19 公共基础头契约 | #18：A（28 类型 + MIN/MAX/常量构造宏） | 无 B 组（宿主宏门控/平台为 B 备注） | `tests/unit/cxx14/cstdint_test.cpp`：5 TEST + host-first/lib-first 顺序变体 + `umbrella_export_test.cpp` | `tests/negative/cxx14/`（WCHAR/SIG_ATOMIC 域） |

**契约口径说明**：公共基础头契约在 `docs/test-contract/cxx14.md` #18（伞头模块）；与分类 CSV 的 85 行差异对应：
57 宏 → #18 宏族 A（宿主透传；其中 `WINT_MIN/MAX` 2 行为宿主宽字符 limits 宏，契约 #18 的 55 个只列定宽整型域宏）；
28 类型 → #18 A（与宿主同型）。不提供 WCHAR/SIG_ATOMIC 域（C 类）在 #18 登记。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module cstdint --gate`。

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

> 口径自检：本模块 85 = A 85 + B 0 + C 0 + D 0；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [公共基础头契约（#18）](../../test-contract/cxx14.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/cxx14/`](../../../tests/unit/cxx14/)、[`tests/negative/cxx14/`](../../../tests/negative/cxx14/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
