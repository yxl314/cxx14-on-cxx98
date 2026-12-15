# `move` —— 1.0.6 API 对照表（A/B/C/D，扩展模块）

> 1.0.6「每模块 API 对照表」· 模块 `move`（**本库扩展模块**）· 基线 1.0.5（分支 `feat/106-docs-meta`）。
> **数字口径**：1.0.5 冻结口径 **A 1482 / B 1570 / C 297 / D 652 = 4001 行**（本模块无 1.0.5 升级行）。
> **输入**：分类 [`classification/meta-extensions.csv`](../api-surface/classification/meta-extensions.csv)、1.0.5 处置 [`b-actions/meta-extensions.csv`](../api-surface/b-actions/meta-extensions.csv) / [`.md`](../api-surface/b-actions/meta-extensions.md) §4/§8.2、差量 [`diff/differences.csv`](../api-surface/diff/differences.csv)、目标面 [`target/move.md`](../api-surface/target/move.md)、契约 [`../../test-contract/move.md`](../../test-contract/move.md)、1.0.5 口径报告 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)。

## 1. 范围与公开头

| 项 | 内容 |
|---|---|
| 模块 / 公开头 | `move`；唯一公开头 [`include/cxx14/move/move.hpp`](../../../include/cxx14/move/move.hpp)（1254 行；契约概览记 1022 行，以契约文件为维护口径）；聚合头 `<cxx14/move/move.hpp>` |
| 标准对应 | **无直接标准头**。以 `[utility.arg.requirements]`（MoveConstructible/MoveAssignable/Swappable）、`[utility.swap]`、`[utility.exchange]`、`[forward]`、`[utility.move]` 的**可观察语义**为基准，用 `tag<T>`/`rvalue<T>` 载体复刻 C++14 移动调用点形状 |
| 本库扩展名 | `tag<T>`、`rvalue<T>`、`move_traits<T>`/`move_traits_base<T>`、`is_tag/is_rvalue`、`make_rvalue`、`fwd`/`forward` 扩展入口、`move_detail::*`（内部实现） |
| 参考面 | GCC 6.4 无 `move` 模块（`std::move`/`forward`/`swap`/`exchange` 在 `<utility>`）；本模块按语义对照，参考/目标面 CSV 中 `move` 全部为 target_only |
| 测试 / 负向 | `tests/unit/move/`（8 TU / 70 TEST）、`tests/negative/move/`（12 条）；历史缺陷 4 条回归（commit `8977cff`） |
| 1.0.5 计数 | **A 3 / B 12 / C 0 / D 121 = 136**；C++98 inherited 0 / C++14 delta 136（全部为本库扩展面） |

## 2. A/B/C/D 对照表（1.0.5 口径，共 136 行，全部 target_only）

### 2.1 A —— 语义等价（3 行）

| 族 | 行数 | 标准条款（可观察语义） | 目标状态 | 边界 | 证据 / 契约锚点 |
|---|---:|---|---|---|---|
| `move()` 平凡类型（move 即拷贝，返回独立副本、源不变） | 1 | [utility.arg.requirements]/C++14 `std::move` 可观察语义 | 已提供等价 | C++98 无 `T&&` 返回形态；平凡类型可观察结果一致（判据 `is_trivial`…） | `move.md #10`；`unit/move/move_entries_test.cpp` |
| `swap` 类/联合类型 + 数组版（三档 move 感知交换/递归） | 2 | [utility.swap]/[swappable.requirements] | 已提供等价 | 无右值引用：三档 tag 移动构造/赋值分派；数组递归到最内层；union 按 class 处理（BUG-MOVE-002 回归） | `move.md #20`–`#21`；`unit/move/swap_test.cpp` |
| **A 小计** | **3** | — | 无源码动作 | 3 行为 std 同名可观察语义等价，**计入 std C++14 兼容面** | `classification/meta-extensions.md` §8.2 |

### 2.2 B —— 可复现边界（12 行 / 9 条族级边界，1.0.5 全部保留 B、无升级）

| # | 边界组（标准条款） | 行数 | 目标状态 | 可复现边界（C++98） | 契约锚点 / 证据 |
|---:|---|---:|---|---|---|
| 1 | `move(T(&)[N])` 数组四 cv 形态 | 4 | 保留 B | `std::move` 返回 `T(&&)[N]`；C++98 返回 `T(&)[N]`（no-op 引用，元素可写穿透） | `move.md #14`；`unit/move/move_entries_test.cpp:TEST(MoveEntries, ArraysAreNoOpsInAllCvForms)` |
| 2 | `exchange(T&, const T&)` 拷贝入口 | 1 | 保留 B | 无法按值返回 move-only：copy 入口按值返回旧值要求可访问拷贝构造；自交换保护 | `#22`；`exchange_forward_test.cpp` |
| 3 | `exchange(T&, const tag<T>&)` tag 入口 | 1 | 保留 B | 旧值就地搬进 `rvalue<T>` 载体（零拷贝，支持 move-only）；无 tag 赋值类型回退拷贝赋值且源保持原值（std 为 moved-from） | `#23`；`exchange_forward_test.cpp` |
| 4 | `move(const T&)`/`move(volatile T&)` 左值降级 | 2 | 保留 B | std 返回 `const T&&`/`volatile T&&`；C++98 返回 `const T&`/`volatile T&`（消费走拷贝/不可正常消费） | `#15`/`#16`；`move_entries_test.cpp` |
| 5 | `fwd`/`forward` 单跳转发 | 1 | 保留 B | 无引用折叠/完美转发：tag→tag、rvalue→tag、裸左值→`const P&` 单跳；完整形态为 C（`#26`） | `#19`；`exchange_forward_test.cpp` |
| 6 | `move(T&)` 非平凡资源左值 → `tag<T>` | 1 | 保留 B | 打标记不窃取，消费点 `T(const tag<T>&)` 才转移（探针实测源未被搬） | `#11`（A（B）→B）；`move_entries_test.cpp` |
| 7 | `move(函数左值)` → 函数引用 | 1 | 保留 B | std 返回 `Fn&&`；C++98 返回 `Fn&`（函数无可搬状态，避免 `tag<Fn>` 二义） | `#17`；`move_entries_test.cpp:TEST(MoveEntries, FunctionLvalueIsNoOp)` |
| 8 | `move_if_noexcept` 申报制 | 1 | 保留 B | 无 `noexcept` 运算符/可拷贝性探测：以公开 `move_traits<T>::nothrow_move` 人工申报代替；违约 tag 移动乐观 | `#18`；`move_if_noexcept_test.cpp` |
| **B 小计** | — | **12** | 全部「语义目标一致、返回形态/交付载体有边界」 | 不可升级 A | `b-actions/meta-extensions.md` §4、§10 |

### 2.3 C —— C++98 不可诚实模拟、显式不提供（0 行差异行 / 5 条契约 C 行）

`differences.csv` 中本模块 **无 C 行**：不可表达面在参考面没有对应声明，不产生差异行。这些承诺以**契约 C 行 + 负向用例**登记：

| 契约项 | 标准条款 | 目标状态 | 边界 / 负向证据 |
|---|---|---|---|
| `rvalue<T&>`（引用载体） | 本库载体契约（C++14 无此形态） | 不提供 | 持有式载体要求对象类型（`T&` 无法就地对齐存储）；引用用 `tag<T&>` 表达；负向 `neg_*`（实例化即编译失败） |
| `move(裸临时量/字面量)` | [utility.arg.requirements]/C++98 语言边界 | 不提供 | C++98 `T&` 无法绑定右值、无 `T&&` 入口；临时对象用 `rvalue<T>` 载体或直接构造 |
| `forward<T>` 任意类型完美转发 | [forward]（C++14 完整形态） | 不提供 | 无引用折叠，无法表达任意 cv/引用组合；只提供 `#19` 单跳受限入口 |
| 标量/指针泛型 `swap` | [utility.swap] | 不提供 | 避免与 `std::swap` 二义；类/联合/数组版由 A 行提供（负向 `neg_swap_scalar_rejected.cpp`） |
| `swap` const/volatile 对象 | [swappable.requirements] | 不提供（标准约束） | const/volatile 对象不可交换，不参与重载（负向 `neg_swap_const_rejected.cpp`） |

### 2.4 D —— 废弃 / 内部名 / 扩展政策（121 行）

| 子类 | 行数 | 标准条款 | 目标状态 | 边界/内容 | 处置 |
|---|---:|---|---|---|---|
| D-内部名 | 92 | 无（本库扩展模块内部实现；C++ 标准无对应） | 不提供（内部实现，不承诺兼容） | `move_detail::*`（swap/steal/exchange/tag 探针等） | 保留源码；建议后续迁 `detail::move`（跨容器/智能指针/tuple/utility，独立任务） |
| D-扩展政策 | 29 | 无（本库扩展公开名；std 对应名为 `std::move`/`forward` 等，已按 A/B 口径单列） | **保留 + 单列 extension，不计 std C++14 兼容面** | `tag<T>` 4、`rvalue<T>` 9、`move_traits` 5、`fwd` 3、`forward` 扩展入口 2、`is_tag/is_rvalue` 2、幂等扩展入口 2、载体工厂 2 | `classification/meta-extensions.md` §8.2；`tools/config/api_inventory.json` `extension_modules` |
| **D 小计** | **121** | — | 政策项，不删除 | — | — |

### 2.5 计数闭合（1.0.5 口径）

| 类 | 行数 | diff_type 构成 | 1.0.3→1.0.5 |
|---|---:|---|---|
| A | 3 | target_only 3 | 不变 |
| B | 12 | target_only 12 | 不变（12 行保留 B） |
| C | 0 | — | 不变 |
| D | 121 | target_only 121 | 不变 |
| **合计** | **136** | target_only 136 | — |

## 3. C++98 inherited vs C++14 delta

| 类 | C++98 inherited | C++14 delta | 行数 | 说明 |
|---|---:|---:|---:|---|
| A | 0 | 3 | 3 | `std::move`/`swap` 的 C++11 可观察语义；本库以 C++98 载体实现，参考 C++98 面无可直接转发实体 |
| B | 0 | 12 | 12 | 载体/返回形态边界全部对应 C++11 移动语义 |
| C | 0 | 0 | 0 | 不可表达面无差异行 |
| D | 0 | 121 | 121 | 全部为本库扩展公开面（扩展名 + 内部实现） |
| **合计** | **0** | **136** | **136** | — |

- `move` **没有 C++98 inherited 行**：它本身是为「C++98 模拟 C++14 移动语义」而新增的扩展模块；C++98 可直接使用面由容器/智能指针/tuple 等模块的 `tag<T>` 消费点承担，不在本模块的差异行口径内。
- 扩展模块政策（`classification/meta-extensions.md` §8.1/§8.2）：**公开扩展模块**，std 同名 A 3 行计入兼容面，B 12 行按边界登记，D 121 行（含 `move_detail`）单列 extension；不得把 D 扩展面计入 std C++14 兼容面。

## 4. 扩展模块政策说明

- **模块定位**：`move` 是本库的「移动语义载体层」——`tag<T>` 只打标记不窃取、`rvalue<T>` 持有式载体（就地对齐存储/堆壳/单次消费）、`move_traits<T>` 定制点（默认 steal/destroy/move_to_heap）；所有容器/智能指针/tuple/utility 的「移动」都经此路径。
- **公开名 vs 内部名**：`tag/rvalue/move_traits/is_tag/is_rvalue/make_rvalue/fwd` 为**公开扩展名**（D-扩展政策，保留且单列）；`move_detail::*` 92 行为**内部实现**（D-内部名），任何版本可改，消费者不得直接使用。
- **与其它扩展模块**：`variadic` 的 `tag<X>` 元素透传（契约 `#27`）依赖本模块载体；`version` 不参与；`detail` 提供平台宏与 ABI 原语，本模块不使用标准版本分支（纯 C++98）。
- **version 纪律**：扩展模块政策文本由 `tools/config/api_inventory.json` 的 `extension_modules`/`extension_class`/`internal_prefixes` 固化，报告统计必须排除本模块 D 行；`--strict-extra` 需同时允许本清单，否则永久红（`meta-extensions.md` §8.1）。

## 5. GCC 6.4 差异摘要

| 指标 | 值 |
|---|---:|
| GCC 6.4 reference 行数 | 0（参考面无 `move` 模块） |
| target 行数 | 136 |
| matched 声明对 | 0 |
| 差异行（本模块） | **136**（全部 target_only） |

- **差异性质**：136 行全部为「本库扩展面 vs GCC6.4 无对应模块」的构造性差异，不是缺面也不是移植缺陷。与 GCC 6.4 的**语义对照**通过 `std::move`/`std::move_if_noexcept`/`std::forward`/`std::swap`/`std::exchange` 的可观察行为进行（A 3 行 / B 12 行），而不是逐声明 diff。
- 与参考实现的**可观察差异**集中在：返回类型形态（`tag<T>`/左值引用 vs `T&&`）、移动后源状态（tag 移动构造/赋值源变空，std 未指定）、`exchange` 旧值交付形态（载体）、`move_if_noexcept` 判定来源（人工申报 `nothrow_move` 而非 `noexcept`）。
- **与 GCC 6.4 编译器/标准库的 ABI**：本模块不引入 ABI（header-only，无虚函数/无导出符号）；载体布局属实现细节。

## 6. 契约/测试锚点与两套账换算

- **契约计数**（`../../test-contract/move.md`）：§1 共 35 行 = A 20 / B 10 / C 5 / D 0（1.0.5 复核 `#11/#22/#23` 由「A（B）」明确为 B）。差异行 136 = 契约 35 行的逐声明展开 + 扩展名/内部实现目标面（`tag`/`rvalue`/`move_traits`/`move_detail` 逐声明）。
- **关键锚点**：`#10` 平凡 move、`#11` tag 载体、`#14`–`#17` 数组/const/volatile/函数左值、`#18` move_if_noexcept、`#19` forward 单跳、`#20`–`#21` swap、`#22`–`#23` exchange 两入口、`#24`–`#26` C 类（不提供）。
- **测试/负向**：`tests/unit/move/`（8 TU/70 TEST）、`tests/negative/move/`（12 条）；历史缺陷回归 4 条（`tag<T>` 重载 `operator&` 劫持、union swap、`rvalue<T>` destroy 违约泄漏、`tag<T&>` 引用归一，commit `8977cff`）；探针 `b-actions/probes/p_move_boundaries.cpp`；契约对账 `python3 tools/check_contract_refs.py --repo . --module move`。
- **1.0.5 证据**：`b-actions/meta-extensions.md` §4（12 行 / 8 组边界）+ §6（探针实测摘要）。

## 7. 复现

```bash
cd docs/API分析/api-surface
python3 - <<'PY'
import csv
rows=list(csv.DictReader(open('classification/meta-extensions.csv')))
mv=[r for r in rows if r['module']=='move']
print('move 1.0.3 =', {c: sum(r['class']==c for r in mv) for c in 'ABCD'}, '总', len(mv))
acts=list(csv.DictReader(open('b-actions/meta-extensions.csv')))
print('b-actions move 行 =', sum(r['module']=='move' for r in acts))
PY
# 期望输出：move 1.0.3 = {'A': 3, 'B': 12, 'C': 0, 'D': 121} 总 136；b-actions move 行 = 12
```

> 本篇为 1.0.5 口径的模块切片；全库校验：A1482 + B1570 + C297 + D652 = 4001。1.0.6 文档任务不改源码、不改分类 CSV。
