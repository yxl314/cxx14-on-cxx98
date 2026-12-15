# `cxx14`（伞头）—— 1.0.6 API 对照表（A/B/C/D 索引与全库总表）

> 1.0.6「每模块 API 对照表」· 模块 `cxx14`（**伞头/特殊模块**）· 基线 1.0.5（分支 `feat/106-docs-meta`）。
> **数字口径**：1.0.5 冻结口径 **A 1482 / B 1570 / C 297 / D 652 = 4001 行**（本模块在 `reference.csv`/`target.csv` 中无独立模块行，差异面由 17 模块 + 2 基础头汇总；本篇另给伞头契约 20 行口径）。
> **输入**：契约 [`../../test-contract/cxx14.md`](../../test-contract/cxx14.md)、伞头 [`../../../include/cxx14/cxx14.hpp`](../../../include/cxx14/cxx14.hpp)、版本头 [`../../../include/cxx14/version.hpp`](../../../include/cxx14/version.hpp)、分类 [`classification/`](../api-surface/classification/) 四份 CSV、1.0.5 口径报告 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)、差量 [`diff/summary.md`](../api-surface/diff/summary.md)、[`README.md`](../README.md)。

## 1. 范围与公开头

| 项 | 内容 |
|---|---|
| 模块 / 入口 | `cxx14` 伞头 [`include/cxx14/cxx14.hpp`](../../../include/cxx14/cxx14.hpp)（46 行）——本库**唯一推荐入口**，也是「两层公开面」的上层 |
| 顶层公开头（4 个） | `cxx14.hpp`（46 行伞头）、`version.hpp`（45 行版本入口）、`cstdint.hpp`（94 行定宽整型）、`cstddef.hpp`（46 行尺寸/对齐类型） |
| 聚合的模块头 | 17 个模块聚合头：`algorithm atomic bitset chrono concurrency container error functional iterator memory move smart_ptr tuple typeindex type_traits utility variadic` + 2 个公开基础头 `cstdint.hpp`/`cstddef.hpp` |
| 标准依据 | 无单个标准条款（伞头本身不引入语义）；契约来源 = README「公开面契约」（单头自足/任意顺序/两层公开面）+ 伞头宏纪律注释（`cxx14.hpp:11-15`）+ `docs/cxx14兼容说明.md`（header-only + 版本 TU） |
| 测试 / 负向 | `tests/unit/cxx14/`（7 主 TU + 25 辅助 TU / 24 TEST）、`tests/regression/cxx14/`（3 TU）、`tests/negative/cxx14/`（6 条）、`tests/cxx14/`（8 TU 标准模式对拍）；多 TU include 顺序测试 `umbrella_order_test*.cpp` |
| 计数口径 | **伞头无独立差异行**（`diff/summary.md` 无 module=cxx14 行）；本篇 §2.1 为**伞头契约 20 行**口径，§2.2 为**全库 4001 行汇总**（各模块文档口径） |

## 2. A/B/C/D 对照表

### 2.1 伞头契约口径（20 行 = A 12 / B 2 / C 3 / D 3）

| # | 契约项（`cxx14.md §1`） | 类 | 目标状态 | 边界 / 证据 |
|---:|---|---|---|---|
| 1 | `#include <cxx14/cxx14.hpp>` 聚合导出 17 模块 + 2 基础头代表性公开名 | A | 已提供 | 伞头不重导出 detail 名、不导出 C++17 名；`unit/cxx14/umbrella_export_test.cpp` |
| 2 | 17 个模块聚合头**单头自足** | A | 已提供 | 每模块聚合头单独 include 可用；`unit/cxx14/selfsuff_test.cpp` |
| 3 | 任意 **include 顺序**（含重复、伞头在中间、memory↔smart_ptr 互含） | A | 已提供 | 18 个入口两两有序/全序正反/重复 include；`unit/cxx14/umbrella_order_test.cpp` |
| 4 | 用户预定义关键字宏在伞头 include 后**原样保留** | A（MSVC 侧 D 注记） | 已提供（GNU/Clang） | `push_macro/pop_macro` 窗口恢复（BUG-CXX14-002 回归）；MSVC `<xkeycheck.h>` 为平台边界 |
| 5 | 历史 ext_shim shim 宏恢复 | C | 不提供 | 历史兼容层已整体删除，无恢复语义（`CXX14_BEGIN/END_NAMESPACE_VERSION` 等 shim 不再存在） |
| 6 | 宿主宏环境不改变（`_GLIBCXX_*`/`__GTHREAD_*`/`__gnu_cxx*`） | A | 已提供 | BUG-CXX14-001 回归；不改写/删除宿主宏 |
| 7 | 库宏残留面（`-dM` 分类白名单） | B | 边界已登记 | g++ 15 `-std=c++98` 实测 486 = 104+74+141+112+55；`CXX14_DETAIL_*` 等白名单登记 |
| 8 | `version.hpp`：`cxx14::smart_ptr_module_version()` + 编译期版本宏 | A | 已提供 | 函数只声明在头、实现 `src/libs.cpp` 唯一 TU；宏见 [`version.md`](version.md) |
| 9 | 伞头不依赖 detail（公开面纯净） | A | 已提供 | 只 include 公开头；`unit/cxx14/umbrella_export_test.cpp` |
| 10 | 顶层不 alias GCC 容器内部名 | A | 已提供 | `_Rb_tree`/`_Hashtable` 不得出现在 cxx14 顶层；负向 `neg_detail_name_not_exported.cpp` |
| 11 | C++17 名字不导出 | D | 不提供 | `optional/any/variant/string_view/filesystem/apply` 不存在；负向 `neg_cxx17_names_not_exported.cpp`/`neg_apply_not_provided.cpp` |
| 12 | `initializer_list` 不提供 | C | 不提供 | C++98 无 initializer_list 语义；负向 `neg_initializer_list_not_provided.cpp` |
| 13 | GNU 专有 `__gnu_cxx::new_allocator` 不导出 | D | 不提供 | 公开分配器为 `cxx14::allocator`；负向 `neg_gnu_namespace_not_exported.cpp` |
| 14 | 模块聚合头不越界聚合其它模块 | A | 已提供 | 本模块公开名必须由本模块聚合头（含依赖链）提供；负向 `neg_module_head_cross_export.cpp` |
| 15 | F8 ext_shim 双重包含防护 | D | 不适用 | 随历史兼容层删除，伞头不再有 ext_shim 诊断 |
| 16 | 多 TU 一致性（不同 include 顺序） | A | 已提供 | 多 TU 链接后 `sizeof`/`typeid`/hash/version/算法结果一致；`umbrella_order_test_*.cpp` |
| 17 | MSVC 平台边界 | B | 边界已登记 | 关键字宏哨兵不可建立；只承诺可编译 + 聚合导出可用 + 无运行差异 |
| 18 | `<cxx14/cstdint.hpp>` 定宽整型公开面 | A | 已提供 | C++11 [cstdint.syn]；`cxx14::int8_t…uint64_t`、`INT8_C…UINTMAX_C` |
| 19 | `<cxx14/cstddef.hpp>` 尺寸/对齐类型公开面 | A | 已提供 | C++11 [cstddef.syn]；`cxx14::size_t/ptrdiff_t/max_align_t/offsetof` |
| 20 | `cxx14::nullptr_t` 不提供 | C | 不提供 | C++98 无 `nullptr` 关键字，伪造类型是虚假模拟 |

### 2.2 全库 A/B/C/D 汇总（1.0.5 口径，4001 行）

| 分组 | A | B | C | D | 合计 | 1.0.5 变化 |
|---|---:|---:|---:|---:|---:|---|
| core（algorithm/container/iterator/memory/tuple/utility/cstddef/cstdint/typeindex） | 701 | 847 | 98 | 79 | 1725 | A +5 / B −5（algorithm min/max 4、memory default_delete 1） |
| runtime（atomic/chrono/concurrency/error/smart_ptr） | 439 | 502 | 134 | 127 | 1202 | A +1 / B −1（error is_error_condition_enum） |
| meta-extensions（type_traits/functional/move/variadic/detail/version） | 326 | 219 | 65 | 446 | 1056 | 不变 |
| bitset | 16 | 2 | 0 | 0 | 18 | A +4 / B −4（hash 4 行） |
| **全库** | **1482** | **1570** | **297** | **652** | **4001** | **A +10 / B −10（1.0.3→1.0.5）** |

### 2.3 21 模块 × 类（1.0.5 口径；各模块细节见 `api-comparison/<module>.md`）

| 模块 | A | B | C | D | 合计 | 文档 |
|---|---:|---:|---:|---:|---:|---|
| algorithm | 116 | 5 | 6 | 5 | 132 | `algorithm.md`（core 组） |
| atomic | 106 | 98 | 97 | 72 | 373 | `atomic.md`（runtime 组） |
| bitset | 16 | 2 | 0 | 0 | 18 | [`bitset.md`](bitset.md) |
| chrono | 84 | 14 | 14 | 2 | 114 | `chrono.md` |
| concurrency | 114 | 233 | 8 | 11 | 366 | `concurrency.md` |
| container | 264 | 631 | 57 | 25 | 977 | `container.md` |
| cstddef | 6 | 0 | 0 | 0 | 6 | `cstddef.md` |
| cstdint | 85 | 0 | 0 | 0 | 85 | `cstdint.md` |
| detail | 0 | 0 | 0 | 68 | 68 | [`detail.md`](detail.md) |
| error | 91 | 86 | 3 | 12 | 192 | `error.md` |
| functional | 200 | 130 | 40 | 65 | 435 | [`functional.md`](functional.md) |
| iterator | 72 | 3 | 2 | 12 | 89 | `iterator.md` |
| memory | 100 | 1 | 2 | 25 | 128 | `memory.md` |
| move | 3 | 12 | 0 | 121 | 136 | [`move.md`](move.md) |
| smart_ptr | 44 | 71 | 12 | 30 | 157 | `smart_ptr.md` |
| tuple | 28 | 193 | 30 | 2 | 253 | `tuple.md` |
| type_traits | 123 | 77 | 25 | 26 | 251 | [`type_traits.md`](type_traits.md) |
| typeindex | 9 | 0 | 0 | 0 | 9 | `typeindex.md` |
| utility | 21 | 14 | 1 | 10 | 46 | `utility.md` |
| variadic | 0 | 0 | 0 | 159 | 159 | [`variadic.md`](variadic.md) |
| version | 0 | 0 | 0 | 7 | 7 | [`version.md`](version.md) |
| **合计** | **1482** | **1570** | **297** | **652** | **4001** | — |

> 注：上表 21 行与 1.0.3 冻结分类（`classification-summary.md` §3.3）逐行一致；1.0.5 仅 algorithm/memory/error/bitset 四个模块因 10 行升级而变化（见 §2.2）。core/runtime 组模块文档由同批任务产出，链接在总索引 `api-comparison/README.md`（task-8 维护）。

## 3. C++98 inherited vs C++14 delta（全库视角）

| 分组 | inherited | delta | 合计 |
|---|---:|---:|---:|
| 全库（`classification/cxx98-inherited.csv` 4001 行） | **522** | **3479** | 4001 |
| 其中 meta/特殊组（type_traits 0 / functional 92 / bitset 12 / move 0 / variadic 0 / version 0 / detail 0；共 1056 + 18 = 1074 行） | 104 | 970 | 1074 |

- `cxx14` 伞头本身无 inherited/delta 行（无独立声明）；其继承/增量含义由被聚合模块承担：**522 行 inherited = C++98 已有、可直接 using/转发，不需重复实现**；**3479 行 delta = C++11/14 新增/变更，由本库以 C++98 载体模拟或政策不提供**（见 [`classification-cxx98-baseline.md`](../api-surface/classification-cxx98-baseline.md)）。
- 伞头层面「C++98 可直接使用」：只 include 伞头即可使用 17 模块 + 2 基础头的全部公开名；header-only（无编译产物），运行时仅 `src/libs.cpp` 唯一 TU 的版本函数。

## 4. 扩展模块政策说明（伞头/宏纪律）

| 扩展模块 | 伞头中的位置 | 政策 |
|---|---|---|
| `move` | `#include <cxx14/move/move.hpp>`（`tag<T>`/`rvalue<T>` 载体层） | 公开扩展模块，D-扩展政策单列；伞头只导出 std 同名可观察语义（A3/B12），不导出 `move_detail` |
| `variadic` | `#include <cxx14/variadic/variadic.hpp>` | 公开扩展模块，159 行全 D-扩展政策；伞头不额外导出宏别名 |
| `version` | **第一个 include**（`cxx14.hpp:16`），保证 `#if CXX14_VERSION >= …` 可用 | 扩展配置面，7 行 D；版本宏是「单一事实源」（CMake/install 从 `version.hpp` 抽取包版本） |
| `detail` | **不 include**（`cxx14.hpp` 只 include 公开头；`detail/` 由模块内部自包含） | 内部层，不承诺兼容；伞头/聚合头不得泄漏 `detail/` 路径（契约 #9） |
| 宏纪律 | `cxx14.hpp:11-15` | 跨头内部宏统一 `CXX14_DETAIL_*`（不承诺）；为文档化公开能力宏：`CXX14_HAS_*`/`CXX14_ATOMIC_*`/`ATOMIC_*`/`CXX14_TYPELIST*`/`CXX14_STATIC_ASSERT*`；仅本头内展开的宏在头末尾 `#undef` |

- **两层公开面**：上层 = 伞头（唯一推荐入口）；下层 = 17 个模块聚合头（各自自足）；`detail/` 与细头不承诺兼容（`tools/check_layout.py` 机器校验）。
- **扩展/内部统计纪律**：报告统计排除 `extension_modules`（move/variadic/version）与 `source_file ∈ include/cxx14/detail/` 的宏行；`--strict-extra` 需同时允许 D-内部名/D-扩展政策/D-宏白名单，否则永远红（`classification/meta-extensions.md` §8.1）。
- **版本发布纪律**：版本号 bump 后必须重跑差量引擎刷新 `target.csv`/`differences.csv`（version 行否则陈旧）；1.0.6 为文档版本，发布时同步三元组/STRING/CHANGELOG 与 tag `1.0.6`（`docs/1.0.6计划书.md` §1）。

## 5. GCC 6.4 差异摘要

| 指标 | 值 |
|---|---:|
| GCC 6.4 reference / target 行数（全库） | 3973 / 4376 |
| matched 声明对（全库） | 1705 |
| 差异行（全库） | **4001**（reference_only 1330 / target_only 1733 / signature_mismatch 876 / kind_mismatch 55 / module_mismatch 7） |
| 伞头自身差异行 | **0**（无 module=cxx14 行） |

- **伞头差异面 = 被聚合模块差异面的并集**：4001 行按模块分布见 [`diff/summary.md`](../api-surface/diff/summary.md)；伞头层面没有独立声明，因此不产生独立差异。
- **7 行 module_mismatch 中与本模块相关的命名空间归属**：`functional` 4 行（`std::binary_function` ↔ smart_ptr 的 `cxx14::binary_function`）、`utility` 2 行（`std::tuple_element` ↔ variadic）、`type_traits` 1 行（`std::common_type::type` ↔ chrono）；均为跨模块同实体配对，不改变任何 A/B/C/D 判定。
- **GCC 6.4 宏环境差异**：伞头 include 后宏残留面按 `-dM` 分类白名单管理（契约 #7）；GCC 6.4 主机会命中 `CXX14_COMPILER_GNU`/host libstdc++ 异常后端分支，属平台适配而非公开面扩张。
- **伞头的 C++14 参考意义**：GCC 6.4 没有「伞头」概念，等价能力是逐个标准头 include；本库用单入口 + 单头自足验证 C++14 可用性（契约 #1/#2/#3/#14）。

## 6. 契约/测试锚点与两套账换算

- **契约计数**（`../../test-contract/cxx14.md`）：§1 共 20 行 = A 12 / B 2 / C 3 / D 3（#4 为 A（MSVC 侧 D 注记），计入 A）。**伞头契约行 ≠ 全库差异行**：前者是伞头自身的聚合/宏/版本/基础头承诺，后者是各模块对 GCC6.4 的逐声明差量；两者通过 §2.2/§2.3 汇总表衔接。
- **测试/负向**：`tests/unit/cxx14/`（7 主 TU + 25 辅助 TU / 24 TEST）、`tests/regression/cxx14/`（3 TU）、`tests/negative/cxx14/`（6 条：detail 名/C++17 名/initializer_list/apply/GNU 名/越界聚合）、`tests/cxx14/`（8 TU 标准模式对拍）；契约对账 `python3 tools/check_contract_refs.py --repo . --module cxx14`。
- **门禁**：`test_purity.py`（宏/条件编译）、`platform_guard.py`（R5 身份宏/owner zone）、`layer_guard.py`（分层）、`check_layout.py`（两层公开面）、`check_test_includes.py`（测试只 include 公开头）、`api_inventory_guard`/`fake_green_guard`/`install_export_guard`（下游 find_package 真编译/运行）。

## 7. 复现

```bash
cd docs/API分析/api-surface
# 1) 全库类计数（期望 1482/1570/297/652=4001）
python3 - <<'PY'
import csv
from collections import Counter
tot=Counter()
for f in ['classification/core.csv','classification/runtime.csv','classification/meta-extensions.csv','classification/bitset.csv']:
    for r in csv.DictReader(open(f)): tot[r['class']]+=1
print(dict(tot), '总', sum(tot.values()))
PY
# 2) 伞头契约行计数（期望 A12/B2/C3/D3=20）
grep -c '^| [0-9]* |' ../../../docs/test-contract/cxx14.md
grep -n '^| [0-9]* | .* | \(A\|B\|C\|D\)' ../../../docs/test-contract/cxx14.md | head
```

> 本篇为 1.0.5 口径的伞头/全库切片；各模块细节以 `api-comparison/<module>.md` 为准。1.0.6 文档任务不改源码、不改分类 CSV。
