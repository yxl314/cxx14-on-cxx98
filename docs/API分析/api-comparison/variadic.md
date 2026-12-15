# `variadic` —— 1.0.6 API 对照表（A/B/C/D，扩展模块）

> 1.0.6「每模块 API 对照表」· 模块 `variadic`（**本库扩展模块**）· 基线 1.0.5（分支 `feat/106-docs-meta`）。
> **数字口径**：1.0.5 冻结口径 **A 1482 / B 1570 / C 297 / D 652 = 4001 行**（本模块无 1.0.5 升级行）。
> **输入**：分类 [`classification/meta-extensions.csv`](../api-surface/classification/meta-extensions.csv)、1.0.5 处置 [`b-actions/meta-extensions.csv`](../api-surface/b-actions/meta-extensions.csv) / [`.md`](../api-surface/b-actions/meta-extensions.md) §8.3、差量 [`diff/differences.csv`](../api-surface/diff/differences.csv) / [summary](../api-surface/diff/summary.md)、目标面 [`target/variadic.md`](../api-surface/target/variadic.md)、契约 [`../../test-contract/variadic.md`](../../test-contract/variadic.md)、1.0.5 口径报告 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)。

## 1. 范围与公开头

| 项 | 内容 |
|---|---|
| 模块 / 公开头 | `variadic`；2 个公开头：聚合头 [`variadic.hpp`](../../../include/cxx14/variadic/variadic.hpp)（477 行）+ 模块内细头 [`typelist.hpp`](../../../include/cxx14/variadic/typelist.hpp)（405 行），合计 882 行；聚合头 `<cxx14/variadic/variadic.hpp>` |
| 标准对应 | **无直接标准头**。本模块是 C++98 下对 **[temp.variadic] 14.5.3**（实参类型序列）+ **[meta] 20.15**（`tuple_size`/`tuple_element` 语义参照）的 scoped 模拟；为容器 `emplace` 族、`tuple`、`function`/`bind`、`make_shared` 等提供统一变参入口 |
| 本库扩展名 | `variadic::construct<T, TL>`（`apply`/`in_place`/`value_type`/`typelist_type`/`arity`/`param1..paramN`）、`typelist` 与算法（`contains`/`index_of`/`concat`/`push_back`/`push_front`/`null_type`）、`tuple_size`/`tuple_element`（typelist 上的 std 同名 trait 实例化）、宏 `CXX14_TYPELIST*`/`CXX14_PP_NARG*`、内部 `variadic::detail` |
| 参考面 | GCC 6.4 无 `variadic` 模块；参考面用 `<tuple>` 的 `tuple_size/tuple_element`（std 语义参照）与语言级变参模板（本库不可表达） |
| 测试 / 负向 | `tests/unit/variadic/`（9 TU / 39 TEST）、`tests/negative/variadic/`（7 条）；历史缺陷 VARIADIC-001（宏"加括号 workaround"承诺不成立）已固化 |
| 1.0.5 计数 | **A 0 / B 0 / C 0 / D 159 = 159**；C++98 inherited 0 / C++14 delta 159（全部为本库扩展面） |

## 2. A/B/C/D 对照表（1.0.5 口径，共 159 行，全部 target_only）

### 2.1 A —— 语义等价（0 行）

按 lead 1.0.3 硬性要求（`classification/meta-extensions.md` §2.3 规则 9）：**超标准 API（本库扩展名/内部名）不得作为本库应提供的 A/B 公开面**。`variadic` 是纯扩展模块，其契约中标注 A 的能力分级（如 `tuple_size`/`tuple_element`/`construct::apply` 与 C++14 语义等价）只作**语义说明**，不进入差异行 A 口径。故 A = 0。

### 2.2 B —— 可复现边界（0 行）

同理，`variadic` 的 B 能力分级（0~8 元、`const A&` 转发、tag 透传、宏依赖 C99 等）保留在契约 `#16`–`#31` 作为**扩展模块内部能力边界**，不进入差异行 B 口径。故 B = 0。

### 2.3 C —— C++98 不可诚实模拟、显式不提供（0 差异行）

`differences.csv` 中本模块无 C 行：不可表达面（变参模板语法/参数包展开/引用折叠/完美转发、裸逗号宏实参的"加括号 workaround"）在参考面没有对应声明，不产生差异行。这些承诺以**契约 C 行 + 负向用例**登记：

| 契约族 | 不提供理由 | 负向/证据 |
|---|---|---|
| 可变参数模板语法 / 参数包展开 / 引用折叠 / 完美转发 | C++98 语言不可表达；本模块用显式类型表 + 固定元数特化替代（[temp.variadic] 14.5.3） | `variadic.md #33`；`tests/negative/variadic/`（7 条中含语法负向） |
| `CXX14_TYPELIST(std::pair<int,int>)` / `((std::pair<int,int>))` 裸模板逗号 | 预处理固有限制（VARIADIC-001）：宏实参含裸逗号必须 typedef 中转 | `variadic.md #32`；`unit/variadic/variadic_macro_test.cpp` |

### 2.4 D —— 扩展政策 / 内部名（159 行）

| 子类 | 行数 | 标准条款 | 目标状态 | 边界/内容 |
|---|---:|---|---|---|
| D-扩展政策 | 82 | 无（[temp.variadic] 14.5.3 的 C++98 编码；std 无 `variadic` 模块） | 保留 + 单列 extension，不计 std C++14 兼容面 | `variadic::construct`：`apply`/`in_place` 0~8 元、`value_type`/`typelist_type`/`arity`/`param1..paramN` |
| D-扩展政策 | 42 | 无（本库 scoped 承诺；std 无对应类型表算法） | 同上 | typelist 算法：`contains` 7+3、`index_of` 7+3+3、`concat` 3+2、`push_back` 3+2、`push_front` 3+2、`typelist`/`null_type`/`head`/`tail` 4 |
| D-扩展政策 | 17 | 无（本库扩展便利宏） | 保留 + 宏白名单登记（`cxx14.md §7 B-6`） | 扩展宏 `CXX14_TYPELIST_1..8`/`CXX14_TYPELIST(...)`/`CXX14_TYPELIST_9..16`（诊断）/`CXX14_PP_NARG*` |
| D-扩展政策 | 17 | [meta] 20.15（参照）—— std 同名 trait 在扩展类型表上的实例化 | 语义等价但属超标准适用面 → D | typelist 上的 `tuple_size`（8）/`tuple_element`（9） |
| D-内部名 | 1 | 无（内部设施） | 不提供（内部实现，建议后续 detail 化） | `variadic::detail` |
| **D 小计** | **159** | — | 全部「保留源码 + 单列扩展」 | — |

### 2.5 计数闭合（1.0.5 口径）

| 类 | 行数 | diff_type 构成 | 1.0.3→1.0.5 |
|---|---:|---|---|
| A | 0 | — | 不变 |
| B | 0 | — | 不变 |
| C | 0 | — | 不变 |
| D | 159 | target_only 159 | 不变 |
| **合计** | **159** | target_only 159 | — |

## 3. C++98 inherited vs C++14 delta

| 类 | C++98 inherited | C++14 delta | 行数 | 说明 |
|---|---:|---:|---:|---|
| A | 0 | 0 | 0 | 扩展面不计 A |
| B | 0 | 0 | 0 | 扩展面不计 B |
| C | 0 | 0 | 0 | 不可表达面无差异行 |
| D | 0 | 159 | 159 | 全部为本库扩展公开面（4 类：construct/typelist 算法/宏/trait 实例化 + 1 内部名） |
| **合计** | **0** | **159** | **159** | — |

- `variadic` **没有 C++98 inherited 行**：它是为「C++98 消费 C++11 变参语义」而新增的扩展模块；C++98 可直接使用面是各消费模块（container/tuple/functional/smart_ptr）的固定元数接口，不在本模块差异行口径内。
- 扩展模块政策（`classification/meta-extensions.md` §8.1/§8.3）：**159 行全部记 D-扩展政策**；`tuple_size`/`tuple_element` 虽语义等价（契约 `#3`–`#6` 记 A 能力），但属超标准适用面 → D；`construct`（契约 `#16` 记 B 能力）→ D；宏 → D + 白名单。**不得计入 std C++14 兼容面。**

## 4. 扩展模块政策说明

- **模块定位**：`variadic` 是「显式类型表 + 固定元数特化 + 预处理器展开」三者组合，为全库提供统一变参入口；类型表本身**无元数上限**（递归模板，受编译器模板深度限制），`construct` 的**调用元数上限 8**（与全库变参 API 统一，兼容说明 §5.4），9 元起编译失败（诚实不可用，不静默截断）。
- **公开名 vs 内部名**：`construct`/`typelist`/算法/宏为公开扩展名（D-扩展政策）；`variadic::detail` 1 行为内部名（D-内部名）。
- **与其它扩展模块**：`construct` 的 `tag<X>` 元素透传依赖 `move` 的 `tag<T>`（契约 `#27`）；`version` 不参与；`detail` 提供预处理计数宏基础设施（`CXX14_PP_NARG*` 在 `detail/platform/support/variadic_pp.hpp`，公开便利层在 `variadic`）。`type_traits`/容器/tuple 的 0~8 元定长政策与本模块同源。
- **version 纪律**：扩展政策由 `tools/config/api_inventory.json` 的 `extension_modules`/`internal_prefixes` 固化；本模块 159 行 D 不得计入 std 兼容面统计；`--strict-extra` 需允许该清单（`meta-extensions.md` §8.1）。

## 5. GCC 6.4 差异摘要

| 指标 | 值 |
|---|---:|
| GCC 6.4 reference 行数 | 0（参考面无 `variadic` 模块） |
| target 行数 | 161（差量引擎按实体配对后：159 行 target_only + 2 行 `tuple_element::type` 与 `std::tuple_element`（utility 模块）配成 module_mismatch） |
| matched 声明对 | 0 |
| 差异行（本模块口径） | **159**（全部 target_only，`differences.csv` module=variadic） |

- **差异性质**：159 行全部为「本库扩展面 vs GCC6.4 无对应模块」的构造性差异；与 GCC 6.4 的语义参照通过 `std::tuple_size`/`std::tuple_element`（typelist 实例化，17 行）与语言级变参语义（构造 0~8 元）进行，而非逐声明 diff。
- **2 行跨模块配对**：`cxx14::tuple_element::type` 的 2 个 target 声明与参考面 `std::tuple_element`（utility 模块）配对为 module_mismatch（target_module=variadic），记入 utility 模块的 2 行；不影响本模块 D-扩展政策结论。
- **与 GCC 6.4 的可观察差异**：本模块提供的类型表/构造语义是 C++98 编码，不承诺参数包/引用折叠/完美转发的语言级行为；裸逗号宏实参限制（VARIADIC-001）为预处理固有限制。

## 6. 契约/测试锚点与两套账换算

- **契约计数**（`../../test-contract/variadic.md`）：§1 共 34 行 = A 10 / B 22 / C 2 / D 0。差异行 159 = 契约 34 行的逐声明展开 + 扩展宏/trait 实例化目标面；注意**契约字母≠差异字母**：契约 A/B 是「扩展模块内部能力分级」，差异行 A/B 一律为 0、全部落 D-扩展政策（见 §2.1/§2.2）。
- **关键锚点**：`#3`–`#6` `tuple_size`/`tuple_element`（A 能力 → D 政策）、`#7`–`#15` typelist 算法（B 能力 → D 政策）、`#16` `construct` 主模板（0~8 元上限）、`#17`–`#25` `construct::apply`/`in_place`/转发、`#28`–`#31` 宏族、`#32`/`#33` C 类不提供、`#34` `detail::reverse` 文档-实现偏差。
- **测试/负向**：`tests/unit/variadic/`（9 TU/39 TEST）、`tests/negative/variadic/`（7 条）；探针见 `b-actions/probes/`（宏/元数上限）；契约对账 `python3 tools/check_contract_refs.py --repo . --module variadic`。
- **1.0.5 证据**：`b-actions/meta-extensions.md` §8.3（159 行/全 D 政策）。

## 7. 复现

```bash
cd docs/API分析/api-surface
python3 - <<'PY'
import csv
rows=[r for r in csv.DictReader(open('classification/meta-extensions.csv')) if r['module']=='variadic']
print('variadic =', {c: sum(r['class']==c for r in rows) for c in 'ABCD'}, '总', len(rows))
PY
# 期望输出：variadic = {'A': 0, 'B': 0, 'C': 0, 'D': 159} 总 159
```

> 本篇为 1.0.5 口径的模块切片；全库校验：A1482 + B1570 + C297 + D652 = 4001。1.0.6 文档任务不改源码、不改分类 CSV。
