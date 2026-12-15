# `version` —— 1.0.6 API 对照表（A/B/C/D，扩展模块）

> 1.0.6「每模块 API 对照表」· 模块 `version`（**本库扩展配置面**）· 基线 1.0.5（分支 `feat/106-docs-meta`）。
> **数字口径**：1.0.5 冻结口径 **A 1482 / B 1570 / C 297 / D 652 = 4001 行**（本模块无 1.0.5 升级行）。
> **输入**：分类 [`classification/meta-extensions.csv`](../api-surface/classification/meta-extensions.csv)、目标面 [`target/version.md`](../api-surface/target/version.md)、契约 [`../../test-contract/cxx14.md`](../../test-contract/cxx14.md) §1 #8 / §7 B-8、1.0.5 口径报告 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)。

## 1. 范围与公开头

| 项 | 内容 |
|---|---|
| 模块 / 公开头 | `version`；[`include/cxx14/version.hpp`](../../../include/cxx14/version.hpp)（45 行）；由伞头 `<cxx14/cxx14.hpp>` 第一个 include（`cxx14.hpp:16`） |
| 标准对应 | **无 std 对应**：版本宏/版本串是本库扩展配置面（C++ 标准无版本元数据设施） |
| 公开面 | 7 个编译期宏：`CXX14_VERSION_MAJOR`、`CXX14_VERSION_MINOR`、`CXX14_VERSION_PATCH`、`CXX14_VERSION_ENCODE(major,minor,patch)`、`CXX14_VERSION`（编码整数）、`CXX14_VERSION_STRING`、`CXX14_VERSION_ATLEAST(major,minor,patch)`；另有 `cxx14::smart_ptr_module_version()` 函数（头内声明、`src/libs.cpp` 唯一 TU 实现），由契约 `cxx14.md #8` 与 `tests/unit/cxx14/umbrella_version_test.cpp` 验证，不在本模块 7 行宏差异内 |
| 单一事实源 | 版本三元组/STRING 只在 `version.hpp` 定义；CMake/install 从该头抽取三元组生成包版本（避免版本漂移） |
| 一致性锁定 | `tests/unit/cxx14/umbrella_version_test.cpp`（三元组 == 字符串展开 == 编码展开）、`tests/regression/cxx14/hunt_r1_c9_01_test.cpp` |
| 1.0.5 计数 | **A 0 / B 0 / C 0 / D 7 = 7**；C++98 inherited 0 / C++14 delta 7（全部为扩展配置面） |

## 2. A/B/C/D 对照表（1.0.5 口径，共 7 行，全部 target_only）

### 2.1 A —— 语义等价（0 行）

`version` 无 std 对应设施，不进入 A 口径（lead 硬性要求：超标准 API 不得记 A/B）。

### 2.2 B —— 可复现边界（0 行）

版本宏的**门禁白名单属性**（`cxx14.md §7 B-8` 把残留宏登记为 B 纪律边界）与**公开面归属**（本表 D-扩展政策）是同一对象的两个属性；差异行口径按公开面归属记 D（`classification/meta-extensions.md` §9、§10-X5），故差异行 B = 0。

### 2.3 C —— C++98 不可诚实模拟（0 行）

版本宏是 C++98 可实现的预处理设施（`#define` + `#if`），不存在「C++98 不可诚实模拟」项，故 C = 0。

### 2.4 D —— 扩展政策（7 行）

| 族 | 行数 | 标准条款 | 目标状态 | 边界/内容 | 契约锚点 |
|---|---:|---|---|---|---|
| D-扩展政策 | 7 | 无（本库版本配置宏；C++ 标准无版本元数据设施） | 保留 + 单列 extension，**不计 std C++14 兼容面**；发布任务同步三元组/STRING/CHANGELOG | `CXX14_VERSION_MAJOR/MINOR/PATCH`（1/0/5）、`CXX14_VERSION_ENCODE`、`CXX14_VERSION`（major*10000+minor*100+patch，单调可比）、`CXX14_VERSION_STRING`（`"1.0.5"`）、`CXX14_VERSION_ATLEAST` | `cxx14.md §1 #8`、§7 B-8；`version.hpp:19-35` |

- **元数据滞后（历史遗留，已随发布同步）**：`differences.csv`/`target.csv` 采到的是 **1.0.1 时点**的值（`CXX14_VERSION_PATCH`=1、`CXX14_VERSION_STRING`=`"1.0.1"`，见 [`target/version.md`](../api-surface/target/version.md)）；当前源码 `version.hpp` 为 **1.0.5**（PATCH=5、STRING=`"1.0.5"`）。宏**名单/形态**不变，故 7 行分类与计数不受影响；数值差异属快照时点差，不是缺口。
- **发布纪律**：版本号 bump 后须重跑差量引擎（`python3 tools/api_surface_diff.py --repo .`）刷新 `target.csv`/`differences.csv`，否则 version 行永远处于陈旧口径（`classification/meta-extensions.md` §8.4 X7）。1.0.6 为文档版本，本任务不改源码；1.0.6 发布时应把三元组/STRING/CHANGELOG 同步到 1.0.6。

### 2.5 计数闭合（1.0.5 口径）

| 类 | 行数 | diff_type 构成 | 1.0.3→1.0.5 |
|---|---:|---|---|
| A | 0 | — | 不变 |
| B | 0 | — | 不变 |
| C | 0 | — | 不变 |
| D | 7 | target_only 7 | 不变 |
| **合计** | **7** | target_only 7 | — |

## 3. C++98 inherited vs C++14 delta

| 类 | C++98 inherited | C++14 delta | 行数 | 说明 |
|---|---:|---:|---:|---|
| A | 0 | 0 | 0 | 无 std 对应 |
| B | 0 | 0 | 0 | 无 std 对应 |
| C | 0 | 0 | 0 | — |
| D | 0 | 7 | 7 | 全部为本库扩展配置面（无 C++98 参考面实体可 inherited） |
| **合计** | **0** | **7** | **7** | — |

- 版本宏的「C++98 可直接使用」形态就是其本身：`#define`/`#if CXX14_VERSION >= 10005` 在 C++98 档即可用，不存在「需按 C++14 delta 实现」的语义；inherited/delta 标注按参考面口径（C++98 参考面无此设施 → delta）。

## 4. 扩展模块政策说明

- **模块定位**：`version` 是扩展**配置面**（非语义面）：编译期三元组 + 编码整数 + 版本串 + `ATLEAST` 比较宏；伞头第一个 include，保证只 include 伞头即可在预处理阶段按版本分支。
- **公开名 vs 内部名**：7 个版本宏为公开扩展名（D-扩展政策，保留且单列）；无内部名泄漏；`CXX14_DETAIL_*` 前缀的内部宏不属于本模块。
- **与其它扩展模块**：`move`/`variadic`/`detail` 的公开面政策各自独立，version 不参与其命名空间；`cxx14` 伞头文档记录「4 个顶层公开头 = 伞头 + version + cstdint + cstddef」。
- **version 纪律**：扩展政策由 `tools/config/api_inventory.json` 的 `extension_modules` 固化；报告统计必须排除本模块 D 行；版本一致性由 `tests/unit/cxx14/umbrella_version_test.cpp` 锁定（三元组==字符串==编码），CMake/install 侧从 `version.hpp` 抽取包版本（单一事实源）。

## 5. GCC 6.4 差异摘要

| 指标 | 值 |
|---|---:|
| GCC 6.4 reference 行数 | 0（参考面无 version 模块） |
| target 行数 | 7 |
| matched 声明对 | 0 |
| 差异行（本模块） | **7**（全部 target_only） |

- **差异性质**：7 行全部为「本库扩展配置面 vs GCC6.4 无对应模块」的构造性差异；与 GCC 6.4 无逐声明可比对象，也不构成 std 兼容面缺口。
- **与 GCC/标准库版本设施的关系**：GCC 6.4 用 `__GLIBCXX__`/`__cplusplus` 等编译期宏；本库版本宏与之正交，不替代 `__cplusplus` 分支（标准版本分支只在 `type_traits_language.hpp`）。
- **快照差异**：`target.csv` 取的是 1.0.1 时点值（PATCH=1/"1.0.1"），当前源码为 1.0.5（PATCH=5/"1.0.5"）；1.0.6 发布 bump 后重跑差量即可同步。

## 6. 契约/测试锚点与两套账换算

- **契约归属**：`version` 在 `../../test-contract/cxx14.md` §1 #8 登记（编译期宏 + 运行时 `smart_ptr_module_version()`；契约计数并入 cxx14 伞头 20 行 = A12/B2/C3/D3，不单列模块契约）。
- **测试/回归**：`tests/unit/cxx14/umbrella_version_test.cpp`（`TEST(UmbrellaVersion, CompileTimeVersionMacrosAreConsistent)`、`TEST(UmbrellaVersion, RuntimeVersionFunctionReflectsCompileTimeVersion)`）、`tests/regression/cxx14/hunt_r1_c9_01_test.cpp`；版本函数调用在 `tests/unit/cxx14/umbrella_order_test*.cpp` 多 TU 中验证。
- **差异行与契约的换算**：差异 7 行 = target.csv 采到的 7 个宏声明；运行时函数不计入差异行（target.csv 本模块仅 7 行宏），由契约 #8 承担验证。

## 7. 复现

```bash
cd docs/API分析/api-surface
python3 - <<'PY'
import csv
rows=[r for r in csv.DictReader(open('classification/meta-extensions.csv')) if r['module']=='version']
print('version =', {c: sum(r['class']==c for r in rows) for c in 'ABCD'}, '总', len(rows))
print('宏名 =', [r['qualname'] for r in rows])
PY
grep -n 'CXX14_VERSION_\(MAJOR\|MINOR\|PATCH\|STRING\)\b' ../../../include/cxx14/version.hpp
# 期望输出：version = {'A': 0, 'B': 0, 'C': 0, 'D': 7} 总 7；当前源码三元组 1/0/5、STRING "1.0.5"
```

> 本篇为 1.0.5 口径的模块切片；全库校验：A1482 + B1570 + C297 + D652 = 4001。1.0.6 文档任务不改源码、不改分类 CSV。
