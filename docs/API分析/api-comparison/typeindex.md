# typeindex 模块 API 对照表（1.0.6）

> 模块：`typeindex` · 基线：1.0.5（`main@b68beabf`）· 本文覆盖 `typeindex` 公开面 vs GCC 6.4 libstdc++ C++14 参考面。  
> 全局口径：4001 行差异 = **A 1482 / B 1570 / C 297 / D 652**（1.0.5 最终值）；core 组 1725 = **A 701 / B 847 / C 98 / D 79**。  
> 本模块：**9 行 = A 9 / B 0 / C 0 / D 0**，其中 C++98 可直接使用（inherited）**0** 行、C++14 delta **9** 行。  
> 输入：`classification/core.csv`（1.0.3 冻结，sha256[:16] `e48b51cfe6852df5`）→ `b-actions/core.csv`（1.0.5 处置：**upgrade-A 5 / fix 37 / keep-B 810**，core 852 行闭合）→ 本表；`classification/cxx98-inherited.csv`（inherited/delta）；`reference.csv` / `target.csv` / `diff/differences.csv`；`docs/test-contract/…`。  
> 契约口径：本模块分类 CSV **9 差异行**；`docs/test-contract/typeindex.md` 按**接口族**计数（两套口径不可直接相减，见 §6）。

## 1. 范围与公开头

公开面为单头 `typeindex.hpp`（102 行）：`type_index` 只持有 `const std::type_info*`，相等/序委托宿主 `type_info`，
`hash_code()` 统一为 `name()` 的 FNV-1a 字节哈希；类型面与 GCC 6.4 完全同形（14 vs 14），差异仅 9 行 `noexcept` 未表达。

| 公开头文件 | 行数 | 角色 |
|---|---|---|
| `include/cxx14/typeindex/typeindex.hpp` | 102 | `type_index` + `hash<type_index>` 薄封装（102 行） |

| 项 | 值 | 说明 |
|---|---:|---|
| 标准条款 | [type.index] 20.13、[type.index.hash] 20.13.6、[type.info] 18.5（宿主语义） | — |
| reference 面（GCC 6.4 C++14） | 14 行 | `api-surface/reference.csv` 中 `module=typeindex` 的公开条目 |
| target 面（本库） | 14 行 | `api-surface/target.csv` 中 `module=typeindex` 的公开条目 |
| 差异行（A/B/C/D 全集） | 9 行 | `diff/differences.csv`；本模块 9 = A+B+C+D（见 §2） |
| 模块归属 | `typeindex`（仅本模块） | — |

差异类型构成：

| diff_type | 行数 |
|---|---|
| signature_mismatch | 9 |

## 2. A/B/C/D 计数（1.0.5 口径）

| 类 | 1.0.3 (core.csv) | 1.0.5（本文口径） | 变化 |
|---|---|---|---|
| A | 9 | 9 | 1.0.5 未变（无升级行） |
| B | 0 | 0 | 1.0.5 未变（无升级行） |
| C | 0 | 0 | 1.0.5 未变（无升级行） |
| D | 0 | 0 | 1.0.5 未变（无升级行） |
| **合计** | 9 | 9 | A+B+C+D = 本模块 9 行；core 组 9 模块合计 1725 |

C++98 可直接使用（inherited）与 C++14 delta 的交叉分布：

| 类 | inherited（C++98 可直接使用） | delta（C++14 新增/变更） | 合计 |
|---|---|---|---|
| A | 0 | 9 | 9 |
| B | 0 | 0 | 0 |
| C | 0 | 0 | 0 |
| D | 0 | 0 | 0 |
| **合计** | 0 | 9 | 9 |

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
| `global-noexcept-artifact` | 9 | signature_mismatch×9 | A×9 | C++14 接口的 noexcept/constexpr 标注（C++98 不可表达） | A9 已提供·语义等价 | 仅 noexcept/constexpr/inline 等 C++98 不可表达限定符、或空白/命名空间前缀拼写差异：签名与运行期语义同一；noexcept 以文档化异常保证替代、constexpr 编译期求值承诺不在本库公开面（C 类，见各模块文档）… | `typeindex:103` → `typeindex/typeindex.hpp:96` | `docs/test-contract/typeindex.md` §1 |

## 4. C++98 可直接使用（inherited）vs C++14 delta

本模块 9 行中 inherited **0** 行、delta **9** 行。

> 本模块无 inherited 行：本模块 9 行全为 `noexcept` 表示差异（C++98 无异常规范语法），在 `cxx98-inherited.csv` 中统一标为 delta。

**A 实现 / 升级历史**

| 版本 | 行数 | 内容 | 证据 |
|---|---:|---|---|
| 1.0.4 A 实现 | 0 | 本模块无 A 实现行 | — |
| 1.0.5 B→A | 0 | 9 行 signature_mismatch 全为 noexcept 表示差异，自始判 A | `classification/core.csv` typeindex 组 |

## 5. 与 GCC 6.4 公开面差异摘要

reference **14** 行 / target **14** 行 / diff **9** 行（matched 对数不在差异表内）。

| diff_type | 行数 | A | B | C | D |
|---|---|---|---|---|---|
| signature_mismatch | 9 | 9 | 0 | 0 | 0 |

**差异要点（与 GCC 6.4 `<typeindex>` 对比）**

- 类型面 14 vs 14，**9 行 signature_mismatch 全部是 `noexcept` 未表达**（C++98 无该语法）：`type_index` 的
  `==/!=/</<=/>/>=/name/hash_code` 与 `hash<type_index>::operator()` 的差异只在异常规范拼写，运行期均不抛，
  按项目 A 口径以“文档化异常保证”替代。
- `hash_code()` 数值**不跨实现承诺**（本库为 `name()` 的 FNV-1a 字节哈希，BUG-TYPEINDEX-002 修复，避免混合标准
  TU 的 ODR/两套 hash）；标准硬性要求“相等 `type_index` 同值、同进程稳定”已满足。
- 宿主 `type_info` 委托一致（`==`/`<` 委托 `operator==`/`before`，`name()` 与 `typeid(T).name()` 一致）；跨 TU 一致性
  与内部链接类型身份边界见契约 B1/B2。

> 结论：本模块 A 行覆盖的接口与 GCC 6.4 C++14 公开面**语义等价**（含命名空间前缀、形参命名、`noexcept`/`constexpr` 未表达等表示差异与抽取 artifact）。

## 6. 契约、测试与门禁锚点

| 契约文件 | 接口族计数（§0） | §9 B 处置 | 测试目录 | 负向用例 |
|---|---|---|---|---|
| `typeindex.md` | 23 行 = A 16 / B 3 / C 2 / D 2 | 无 B 组（§1 B1-B3 为边界） | `tests/unit/typeindex/`：1 主 TU + 2 辅助 TU / 15 TEST | `tests/negative/typeindex/`：4 条 |

**契约口径说明**：契约 23 行是接口族（A 16 / B 3 / C 2 / D 2），分类 CSV 只有 9 行差异（全为 `noexcept` 表示
差异）。契约的 B1（内部链接类型跨 TU 身份）/B2（`hash_code` 数值不承诺）/B3（`-fno-rtti` 分档）与 C/D 行（`before()`、
`operator<<`、`raw_name()`、默认构造）都在契约与负向用例中登记，但**不属于 GCC 6.4 公开面差异**（C/D 为非标准扩展）。

> 全库门禁（1.0.5 实测，见 `docs/1.0.5报告.md` §5）：tools pytest **1309 passed**、工具覆盖率 **100.00%**、
> tools_audit **0 例外**、全量 ctest **255/255**、公开接口覆盖率 17 模块 **line/branch 100%**。
> 本模块覆盖率门禁口径见 `tools/coverage_report.py --module typeindex --gate`。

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

> 口径自检：本模块 9 = A 9 + B 0 + C 0 + D 0；core 组 9 模块合计 1725 = A 701 + B 847 + C 98 + D 79；全局 4001 = A 1482 + B 1570 + C 297 + D 652。

> 本文件由上述冻结输入生成；若后续版本改动代码/分类，必须同步重跑并更新计数，禁止只改数字不改正文。分类 CSV 为 1.0.3 冻结文件，1.0.5 处置只存在于 `b-actions/core.csv`。

## 8. 相关文档（相对链接）

- [契约（§1 / B1-B3 / C/D 负向）](../../test-contract/typeindex.md)
- 分类与 1.0.5 处置：[`classification/core.csv`](../api-surface/classification/core.csv)、[`b-actions/core.csv`](../api-surface/b-actions/core.csv)、[`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)
- 差量与口径：[`diff/differences.csv`](../api-surface/diff/differences.csv)、[`diff/summary.md`](../api-surface/diff/summary.md)、[`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)
- 测试目录：[`tests/unit/typeindex/`](../../../tests/unit/typeindex/)、[`tests/negative/typeindex/`](../../../tests/negative/typeindex/)
- 1.0.5 门禁与报告：[`docs/1.0.5报告.md`](../../1.0.5报告.md)；API 分析总索引：[`../README.md`](../README.md)
