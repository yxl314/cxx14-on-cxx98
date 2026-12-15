# 1.0.3 API 差异分类整合（A/B/C/D 闭合、动作清单与冲突裁决）

> 任务：task-3「1.0.3 A/B/C/D 差异分类：整合与冲突裁决」· 分支 `feat/103-class-summary`（基线 `main@495de00a`）。
> 输入：`diff/differences.csv`（4001 数据行）、`diff/summary.md`、`classification/{core,runtime,meta-extensions,bitset}.csv|.md`、`extra-audit.md`、`docs/test-contract/`。
> 产物：仅本文件 `classification-summary.md`；**未改动**任何分类 CSV/MD、源码、测试、契约。分类 CSV 由 task-9/10/11/15 产出，本文件是只读整合。
> 生成日期：2026-12-15。A/B/C/D 口径沿用 `docs/1.0.3计划书.md` 与各分组 MD：A=语义等价；B=有可复现边界近似；C=C++98 不可诚实模拟、显式不提供；D=废弃/C++17+/内部名/扩展政策、不提供。
> 本文所有计数均**从 CSV 重新计算**，不复用任何 MD 自称数字；与 root 预检、分组 MD、diff summary 的对照结果逐项列出。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| 差异行/分类行闭合 | **4001 / 4001，多重集精确相等，缺失 0、重复 0、未分类 0、类值域异常 0 → PASS** |
| A/B/C/D 总数（自行复算） | **A 1472 / B 1580 / C 297 / D 652**（合计 4001）；与 root 预检 A1472/B1580/C297/D652 **完全一致** |
| 分组类合计 | core 696/852/98/79（1725）、runtime 438/504/141/119（1202）、meta 326/219/70/441（1056）、bitset 12/6/0/0（18） |
| A 中真正需 1.0.4 实现 | **102 行**（core 23、runtime 77、meta 2、bitset 0）；其余 **1370 行**为已等价/表示差异/抽取 artifact，无代码动作 |
| B 的 1.0.5 动作 | **1580 行边界登记+复核**（无强制新实现）；可升级候选 2 项 3 行（见 §5.2） |
| C / D 政策清单 | C 297 行（不提供+负向用例）；D 652 行（废弃/内部名/C++17/扩展政策） |
| target_only（1733）构成 | A 235 / B 1064 / D 434 / C 0；需剔除/改名/迁移的可执行项与 `extra-audit.md` 41 行动作清单基本对齐（差异 8 项，§7.3–7.4） |
| A/B 行中的 C++17+ 设施 | **违反 0 行**；6 类疑似项逐一排除/归 C/D（§9） |
| 需 lead 裁决 | **23 项**（跨组不一致 5、契约冲突 13、C++17/口径 3〔含 noexcept 消费档〕、extra-audit/工具 2；§8） |

---

## 1. 输入、方法与环境

### 1.1 输入

| 文件 | 规模 | 用途 |
|---|---:|---|
| `diff/differences.csv` | 4001 数据行（4002 行含表头） | 唯一真值：本库 target vs GCC 6.4 C++14 reference 的全部非 matched 差异行 |
| `diff/summary.md` | 21 模块 × 6 diff_type | 模块/差异类型对账基准 |
| `classification/core.csv` | 1725 行 | 9 模块（algorithm/container/iterator/memory/tuple/utility/cstddef/cstdint/typeindex） |
| `classification/runtime.csv` | 1202 行 | 5 模块（atomic/chrono/concurrency/error/smart_ptr） |
| `classification/meta-extensions.csv` | 1056 行 | 6 模块（type_traits/functional/move/variadic/detail/version） |
| `classification/bitset.csv` | 18 行 | bitset 补充 |
| `extra-audit.md` | 613 行名路径口径 | target-only 多余面候选/处置 |
| `docs/test-contract/*.md` | 19 份契约 | A/B/C/D 判定与边界登记对照 |

### 1.2 校验方法（可复现）

1. **逐行多重集核对**：以差异行键 `(diff_type, module, kind, qualname, reference_declaration, target_declaration)` 为键，对
   `differences.csv` 过滤到分组模块后的行集 与 该组分类 CSV 的行集做 `Counter` 多重集比较；要求 `missing=0 && extra=0`。双向比较（差异→分类、分类→差异）同时成立。
2. **维度双向对账**：按 `(module, diff_type)`、`module`、`diff_type` 分别比较两侧计数；按 `class ∈ {A,B,C,D}` 与 `class=''`/未知值检查类值域。
3. **闭合等式**：每组 `A+B+C+D == 该组差异行`；全库 `Σ组 == 4001`。
4. **模块无交集检查**：四组模块集合必须两两不交且并集恰为 differences.csv 出现的 21 个模块。
5. **独立 C++17+ 扫描**：对 3053 条 A/B 行的 `qualname`/`reference_declaration`/`target_declaration`/`standard_ref` 做已知 C++17/20/23 名称与语言设施正则扫描；对命中项人工判定“真设施 / 注释词 / C++14 扩展残留 / DR 回溯”。
6. **交叉核对**：与 `diff/summary.md` 每模块计数、`extra-audit.md` 四项动作分类、`docs/test-contract` 相关契约行逐一比对，差异进入 §8 裁决清单。

> 复现命令见附录 A；校验脚本为一次性脚本（纪律：只写本文件，脚本不入库）。

---

## 2. 闭合校验（硬性结论）

### 2.1 总闭合表

| 分组 | 覆盖模块数 | 分类 CSV 行 | differences 应覆盖行 | 缺失 | 重复/多余 | 未分类（class 空/未知） | class∉ABCD | A+B+C+D | 闭合 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|:---:|
| core | 9 | 1725 | 1725 | 0 | 0 | 0 | 0 | 696+852+98+79=1725 | **PASS** |
| runtime | 5 | 1202 | 1202 | 0 | 0 | 0 | 0 | 438+504+141+119=1202 | **PASS** |
| meta-extensions | 6 | 1056 | 1056 | 0 | 0 | 0 | 0 | 326+219+70+441=1056 | **PASS** |
| bitset | 1 | 18 | 18 | 0 | 0 | 0 | 0 | 12+6+0+0=18 | **PASS** |
| **合计** | **21** | **4001** | **4001** | **0** | **0** | **0** | **0** | **1472+1580+297+652=4001** | **PASS** |

- 四组模块集合 = {algorithm, atomic, bitset, chrono, concurrency, container, cstddef, cstdint, detail, error, functional, iterator, memory, move, smart_ptr, tuple, type_traits, typeindex, utility, variadic, version}，**两两无交集、并集等于 differences.csv 的 21 个 module**，无“无主模块”、无“越界模块”（core 组 9 模块、runtime 5、meta 6、bitset 1）。
- 逐行多重集键（含 reference/target 声明原文）双向相等：core 1725/1725、runtime 1202/1202、meta 1056/1056、bitset 18/18，`missing=0、extra=0`。
- 类值域仅出现 A/B/C/D，四组 `class` 计数与各分组 MD 声明一致（core 696/852/98/79、runtime 438/504/141/119、meta 326/219/70/441、bitset 12/6/0/0）。

### 2.2 模块 × 差异类型双向对账

下表“差异行”= differences.csv 过滤结果，“分类行”= 分类 CSV 的 module 计数。**21/21 行全部相等**，且每个 `(module, diff_type)` 组合的计数也逐项相等（`missing=0, extra=0`）。

| module | 分组 | ref_only | target_only | signature_mismatch | kind_mismatch | module_mismatch | 差异行 | 分类行 | 对账 |
|---|---|---|---:|---:|---:|---:|---:|---:|:---:|
| algorithm | core | 47 | 0 | 85 | 0 | 0 | 132 | 132 | ✓ |
| container | core | 91 | 503 | 374 | 9 | 0 | 977 | 977 | ✓ |
| iterator | core | 15 | 52 | 22 | 0 | 0 | 89 | 89 | ✓ |
| memory | core | 107 | 13 | 0 | 8 | 0 | 128 | 128 | ✓ |
| tuple | core | 97 | 125 | 29 | 2 | 0 | 253 | 253 | ✓ |
| utility | core | 22 | 8 | 9 | 5 | 2 | 46 | 46 | ✓ |
| cstddef | core | 4 | 0 | 0 | 2 | 0 | 6 | 6 | ✓ |
| cstdint | core | 85 | 0 | 0 | 0 | 0 | 85 | 85 | ✓ |
| typeindex | core | 0 | 0 | 9 | 0 | 0 | 9 | 9 | ✓ |
| atomic | runtime | 201 | 122 | 50 | 0 | 0 | 373 | 373 | ✓ |
| chrono | runtime | 38 | 34 | 36 | 6 | 0 | 114 | 114 | ✓ |
| concurrency | runtime | 110 | 188 | 56 | 12 | 0 | 366 | 366 | ✓ |
| error | runtime | 167 | 7 | 12 | 6 | 0 | 192 | 192 | ✓ |
| smart_ptr | runtime | 53 | 52 | 51 | 1 | 0 | 157 | 157 | ✓ |
| type_traits | meta | 70 | 76 | 102 | 2 | 1 | 251 | 251 | ✓ |
| functional | meta | 223 | 183 | 23 | 2 | 4 | 435 | 435 | ✓ |
| move | meta | 0 | 136 | 0 | 0 | 0 | 136 | 136 | ✓ |
| variadic | meta | 0 | 159 | 0 | 0 | 0 | 159 | 159 | ✓ |
| detail | meta | 0 | 68 | 0 | 0 | 0 | 68 | 68 | ✓ |
| version | meta | 0 | 7 | 0 | 0 | 0 | 7 | 7 | ✓ |
| bitset | bitset | 0 | 0 | 18 | 0 | 0 | 18 | 18 | ✓ |
| **合计** | — | **1330** | **1733** | **876** | **55** | **7** | **4001** | **4001** | **✓** |

### 2.3 分组 × 差异类型对账

| 分组 | ref_only | target_only | signature_mismatch | kind_mismatch | module_mismatch | 合计 |
|---|---:|---:|---:|---:|---:|---:|
| core | 468 | 701 | 528 | 26 | 2 | 1725 |
| runtime | 569 | 403 | 205 | 25 | 0 | 1202 |
| meta-extensions | 293 | 629 | 125 | 4 | 5 | 1056 |
| bitset | 0 | 0 | 18 | 0 | 0 | 18 |
| **合计** | **1330** | **1733** | **876** | **55** | **7** | **4001** |

与 `diff/summary.md` 的模块表、类型表逐项一致。

### 2.4 重复键说明（不是“重复分类”，但影响逐行可验证性）

- differences.csv 本身存在 **75 个重复键 / 253 行额外重复**（同一 `(diff_type, module, kind, qualname, ref_decl, tgt_decl)` 在参考头不同行号出现，如 `std::atomic::atomic` 的 `= delete` 声明出现在 15 个特化行）。分类 CSV 的重复键 **完全镜像**差异行：core 19 键/19 行、runtime 27 键/122 行、meta 29 键/112 行、bitset 0，合计 253 行，与差异行重复计数一致 → 不是人为重复。
- **限制**：runtime 有 **3 组重复键出现混合类**（`std::atomic::operator=` 的 19+2 行 A/C、19+2 行 D/C、2 行 A/C）。经核对，差异不在声明文本，而在 `ref_line`（`char16_t`/`char32_t` 特化行 → C）；CSV 键不含行号，故自动对账只能证明多重集相等，不能证明具体行号的类归属。**建议 task-12 复核时以 `ref_source_file:ref_line` 加入对账键**（§10.2）。
- 除上述 3 组外，其余 4001 行无“同一行被赋两个类”的情况；全库 84 个 qualname 同时出现 A 与 B、156 个 qualname 出现多于一类，抽查均为**不同重载/不同差异行**（如 `std::get` 左值 A 与右值 tag 载体 B、`std::hash` 表示行 A 与 bitset 边界行 B），不是同一行双标；但同族设施跨组口径不统一的问题见 §8 C1–C3。

### 2.5 缺失 / 重复 / 未分类清单

**无。** 明确列出如下（任务要求“发现必须列出”，此处结论为空集）：

| 检查项 | 结果 |
|---|---|
| differences 有、四组分类无（缺失） | 0 行 |
| 分类 CSV 有、differences 无（多余/伪造） | 0 行 |
| 同一差异行被两次以上分类（除镜像重复键外） | 0 行 |
| class 为空 / 非 A/B/C/D / 大小写异形 | 0 行 |
| 模块越界（分类行 module 不在分组范围） | 0 行 |
| 分组模块遗漏（differences 中存在但四组都不覆盖） | 0 个模块 |

---

## 3. 全局 A/B/C/D 统计

### 3.1 总数与 root 预检对照

| 项 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| core（CSV 复算） | 696 | 852 | 98 | 79 | 1725 |
| runtime（CSV 复算） | 438 | 504 | 141 | 119 | 1202 |
| meta-extensions（CSV 复算） | 326 | 219 | 70 | 441 | 1056 |
| bitset（CSV 复算） | 12 | 6 | 0 | 0 | 18 |
| **全库（本文件复算）** | **1472** | **1580** | **297** | **652** | **4001** |
| root 预检 | 1472 | 1580 | 297 | 652 | 4001 |
| 差值 | 0 | 0 | 0 | 0 | 0 |

**解释**：root 预检值 = 四组 MD/CSV 声称值的和；本次不信任声称值，而是直接以四份分类 CSV 的 `class` 列逐行计数，并按 `(diff_type,module,kind,qualname,声明)` 与 differences.csv 做多重集闭合（§2），因此 1472/1580/297/652 是**可复现的独立复算结果**，不是转抄。四组 MD 的模块级计数也全部与 CSV 一致（§3.3），未发现任何分类 CSVM 与其 MD 的类合计矛盾。

### 3.2 分组 × 类 与 分组 × 差异类型

| 分组 | A | B | C | D | 合计 | A 占比 |
|---|---:|---:|---:|---:|---:|---:|
| core | 696 | 852 | 98 | 79 | 1725 | 40.3% |
| runtime | 438 | 504 | 141 | 119 | 1202 | 36.4% |
| meta-extensions | 326 | 219 | 70 | 441 | 1056 | 30.9% |
| bitset | 12 | 6 | 0 | 0 | 18 | 66.7% |
| **合计** | **1472** | **1580** | **297** | **652** | **4001** | **36.8%** |

### 3.3 模块 × 类（21 模块，全部与差异行数相等）

| 模块 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| algorithm | 112 | 9 | 6 | 5 | 132 |
| atomic | 106 | 98 | 97 | 72 | 373 |
| bitset | 12 | 6 | 0 | 0 | 18 |
| chrono | 84 | 14 | 14 | 2 | 114 |
| concurrency | 114 | 234 | 9 | 9 | 366 |
| container | 264 | 631 | 57 | 25 | 977 |
| cstddef | 6 | 0 | 0 | 0 | 6 |
| cstdint | 85 | 0 | 0 | 0 | 85 |
| detail | 0 | 0 | 0 | 68 | 68 |
| error | 90 | 87 | 9 | 6 | 192 |
| functional | 200 | 130 | 41 | 64 | 435 |
| iterator | 72 | 3 | 2 | 12 | 89 |
| memory | 99 | 2 | 2 | 25 | 128 |
| move | 3 | 12 | 0 | 121 | 136 |
| smart_ptr | 44 | 71 | 12 | 30 | 157 |
| tuple | 28 | 193 | 30 | 2 | 253 |
| type_traits | 123 | 77 | 29 | 22 | 251 |
| typeindex | 9 | 0 | 0 | 0 | 9 |
| utility | 21 | 14 | 1 | 10 | 46 |
| variadic | 0 | 0 | 0 | 159 | 159 |
| version | 0 | 0 | 0 | 7 | 7 |
| **合计** | **1472** | **1580** | **297** | **652** | **4001** |

### 3.4 差异类型 × 类

| diff_type | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| reference_only | 634 | 249 | 254 | 193 | 1330 |
| target_only | 235 | 1064 | 0 | 434 | 1733 |
| signature_mismatch | 575 | 240 | 53 | 8 | 876 |
| kind_mismatch | 25 | 28 | 2 | 0 | 55 |
| module_mismatch | 3 | 0 | 0 | 4 | 7 |
| **合计** | **1472** | **1580** | **297** | **652** | **4001** |

关键读数：
- **reference_only 中 C 254 行**（参考面有、本库不提供）是 C 类主体；**target_only 中 B 1064 行**（定长展开/tag 载体等保留边界）是 B 类主体；**target_only 中 D 434 行**是“多余面/内部名/扩展政策”主体。
- A 在 signature_mismatch（575）与 reference_only（634）中最多，绝大多数是表示差异/抽取 artifact，而非缺面（§4.3）。

---

## 4. A 类整合：已等价 vs 1.0.4 实现

### 4.1 A 构成（按组）

| 分组 | A 合计 | 其中 1.0.4 实现 | 已等价/表示差异/抽取 artifact（无代码动作） | 无动作 A 的模块分布 |
|---|---:|---:|---:|---|
| core | 696 | **23** | **673** | algorithm 112、container 241、iterator 72、memory 99、tuple 28、utility 21、cstddef 6、cstdint 85、typeindex 9 |
| runtime | 438 | **77** | **361** | atomic 106、chrono 84、concurrency 102、error 25、smart_ptr 44 |
| meta-extensions | 326 | **0** | **326** | type_traits 123、functional 200、move 3 |
| bitset | 12 | **0** | **12** | bitset 12（全部 `_GLIBCXX_NOEXCEPT/_GLIBCXX_CONSTEXPR` 宏表示差异） |
| **合计** | **1472** | **102** | **1370** | — |

复算方法：`A 行 − action 明确含“1.0.4”实现语义的行`；core 的 23 行 = 22 行 `reference_only` + 1 行 `kind_mismatch`（该行 action 写“实现 allocator 扩展构造”未带 1.0.4 字样，已人工计入）。

### 4.2 真正需要 1.0.4 实现的 A 项（102 行，6 批）

| 批 | 分组/模块 | 行数 | 内容 | 差异类型 | 生效条件 |
|---|---|---:|---|---|---|
| A-1 | core / container | **19** | 容器 allocator-extended 构造：`unordered_map/unordered_multimap/unordered_set/unordered_multiset` 各 2 行（`(n,const Alloc&)`、`(n,const hasher&,const Alloc&)`）共 8；`map/multimap(InputIt,InputIt,const Alloc&)` 2；`priority_queue` 3；`queue` 3；`stack` 3 | reference_only | **无条件**（C++11 标准设施，C++98 可等价实现；负向探测 P2/P3/P4 已确认无匹配重载） |
| A-2 | core / container | **3** | `uses_allocator<queue/stack/priority_queue>` 偏特化 | reference_only | **无条件**（探测 P6：当前 `uses_allocator<queue<int>,allocator<int>>::value == 0`） |
| A-3 | core / container | **1** | `priority_queue(const Alloc&)` kind 错位（配对 artifact 同时暴露真实 alloc 构造缺面） | kind_mismatch | **无条件**（与 A-1 同批） |
| A-4 | runtime / error | **65** | std 异常层级/辅助类型 alias：`bad_alloc/bad_cast/bad_typeid/logic_error/runtime_error` 全族、`type_info`、`nothrow_t/nothrow`、`new_handler/set_new_handler`（CSV 实测 kind：class 13、构造 24、析构 13、成员函数 11、函数 1、struct 1、type_alias 1、variable 1） | reference_only | **条件**：需 lead 裁定“`<new>/<stdexcept>/<typeinfo>` 是否属 error 模块承诺面”；判否则整批转 **D 政策项** |
| A-5 | runtime / concurrency | **12** | `promise<T>/<T&>/<void>` 的 `promise(allocator_arg_t,const Alloc&[, promise&&])` 6 行 + `packaged_task<R(Args...)>` allocator 构造 4 行 + `uses_allocator<promise/packaged_task>` 2 行 | reference_only | **条件**：契约未登记；若 lead 判超出口径则整批降 **B** 并登记边界 |
| **合计** | — | **102** | — | — | 无条件 23；条件 77；meta 2 |

要点：
- **core 23 行与 core.md 声明一致**（19 + 3 + 1）；**runtime 77 行与 runtime.md 声明一致**（error 65 + concurrency 12）；meta 0、bitset 0。
- 1.0.4 的**必做 A 实现 = 23 行（core）**；**可做 A 实现 = 77 行（runtime，两批均待 lead 裁决模块边界/口径）**。若 lead 将 A-4 判 D、A-5 判 B，则 1.0.4 A 实现收缩为 23 行，需同步 task-5 的范围说明。
- 以上 102 行全部是 **C++11/C++14 标准设施**（allocator-aware construction、`uses_allocator`、std 异常层级），不是 C++17+；其 C++98 可诚实实现性已由分组 MD 的编译探测/语义分析论证。
- 这些行的契约缺口：core G1/G2（`container` 契约未覆盖 allocator-extended 构造与适配器 `uses_allocator`）；runtime A-4/A-5 契约未登记（`error` 模块标准头范围、`concurrency` #17/#18 未列 allocator 构造）。1.0.4 实施时必须同步补契约行。

### 4.3 A 中“已等价/表示差异/抽取 artifact”（1370 行，无代码动作）

| 分组 | 行数 | 主要形态（来自分组 CSV 的 reason/action 归并） |
|---|---:|---|
| core | 673 | ① target 已等价提供、reference 抽取未展开（`using` 宿主实体、detail 实现、继承 typedef、数组版 `swap`、`uint_least*` 等）；② C++98 表示差异（`= delete`→私有、`noexcept`/`constexpr`/`inline`、继承/using、SFINAE 拼写、形参命名）；③ `std::valarray` 等由宿主头 include 链带入的参考行；④ 定长展开载体但语义等价的行（与 B 的“边界”区分） |
| runtime | 361 | atomic 106（拷贝封印 `= delete`、`noexcept`/形参拼写、DR 定宽别名 8、target-only 8）；chrono 84（`ratio::num/den` 类外定义 18、`is_steady`、duration 默认成员、`common_type` 3~8 元展开 25）；concurrency 102（拷贝封印、标准成员/reference 漏采、`future::swap` 等）；error 25（`exception`/`bad_exception` using、`error_category` 封印、reference 漏采）；smart_ptr 44（`default_delete` 转发、转换构造、`get_deleter` 拼写、`owner_before`） |
| meta-extensions | 326 | type_traits 123（偏特化/`::type`/类外定义/`swap`/`uint_least*` 表示差异）；functional 200（`hash` 35、函数对象 60、`function` 构造/`target*`、`ref/cref`、`placeholders` 等）；move 3（平凡 `move`/`swap`） |
| bitset | 12 | 12 行全部为 `_GLIBCXX_NOEXCEPT/_GLIBCXX_CONSTEXPR` 宏在 C++98 档展开为空、diff 工具未归一的表示 artifact；`hash` 4 行另计 B |
| **合计** | **1370** | 均**不改源码**；其中相当比例应通过修抽取/配对工具消除 |

**与 1.0.4 的关系**：这 1370 行**不得**进入 1.0.4 实现清单。分组 MD 已量化其中的工具口径问题（task-1 范围，非本库缺面）：
- core：T1 同签名 `noexcept` 未归一 168 行、T2 模板形参命名 80 行、T3 输入迭代器约束 15 行、T4 同名重载配对错位 33 行、T5 参考面内部符号 19 行 → 约 **296 行** false mismatch/错配（覆盖 A/B/C/D 多类，不只 A）；
- meta：`using` 类模板/内部链接 const/宏值漏采导致约 **130 行** reference_only 误报（hash 35、函数对象 60、placeholders 29 等）；`move`/`variadic`/`version` 扩展面 302 行应单列扩展；
- bitset：12 行 A 若工具按语言档展开宏将转 matched；
- runtime：reference 漏采（`exception_ptr`、`uses_allocator`、`future::swap`、`owner_before`、`atomic` 定宽别名等）已在分组 MD 标注。

---

## 5. B 类整合：1.0.5 动作清单

### 5.1 分布（1580 行）

| 分组 | B 行 | 模块分布 |
|---|---:|---|
| core | 852 | container 631、tuple 193、utility 14、algorithm 9、iterator 3、memory 2 |
| runtime | 504 | concurrency 234、atomic 98、error 87、smart_ptr 71、chrono 14 |
| meta-extensions | 219 | functional 130、type_traits 77、move 12 |
| bitset | 6 | bitset 6（3 组：构造载体、`to_ullong` 载体、`hash` 设施） |
| **合计** | **1580** | — |

### 5.2 B 族与 1.0.5 动作

| 分组 | 代表族（行数） | 边界（1.0.5 必须写清/测试） | 动作 |
|---|---|---|---|
| core / container | emplace 499、tag 右值载体 90、透明查找 36、kind 混合 tag 6 | 0~8 元上限、9 元起硬错；实参混临时量整组退 `const&`；`cxx14::move` 载体；运行期 allocator 相等性分派（不等时源容器状态与 std 不同）；SFINAE 透明比较器 | 保留 + 边界登记/测试（无新实现） |
| core / tuple | arity 75、tuple_cat 55、creation 27、pair rvalue 12、tag move 17、get rvalue 2、其余 4 | 0~8 元上限；tuple_cat 源数 ≤2、总元数 ≤8；`forward_as_tuple` 仅左值且元素为 `tuple<T&>`；右值 get 的 tag 形态 | 同上 |
| core / algorithm | minmax-value 6、move-tag 2、shuffle 1 | `minmax` 两值按值 `pair<T,T>`；shuffle 引擎 `gen(n)`；tag 移动 | 同上 |
| core / utility · iterator · memory | utility 14（exchange/forward/get-tag/整数序列载体）、iterator 3、memory 2 | tag/rvalue 载体；`integer_sequence` 惰性区间编码；`default_delete/make_unique` 聚合头可达性 | 同上 |
| runtime / concurrency | 变参→0~8 元 165、tag 移动/枚举模拟/安全 bool 62、其他 7 | 9 元起不提供；C++98 无右值引用（须 `cxx14::move`、异常规范差异）；`enum class`→`struct+_enum` 可隐式转整型；安全 bool 转换 | 同上 |
| runtime / atomic | 兼容设施/宏 98 | `CXX14_ATOMIC_BASE` 公开基类、`CXX14_ATOMIC_*` 宏白名单、`atomic_contract`、`spinlock`、`LOCK_GUARD` | 保留/契约登记；基类是否彻底 detail 化待 lead |
| runtime / error | errc 模拟 80、安全 bool/ABI 6（另有 1 行未归入该两族，见 §8.5 P2） | `struct errc { enum _enum }`：值等价、类型不可作 enum；`is_error_condition_enum<errc>` 与 std 不一致；`exception_ptr` 平台 ABI | 同上 + 可升级项 |
| runtime / smart_ptr | 工厂 arity/tag/安全 bool 71（runtime.md §3.1 子族和为 70，1 行未归族，见 §8.5 P2） | `make_shared/allocate_shared/make_unique` 2~8 元 `const&` 转发替代完美转发；tag 移动；安全 bool | 同上 |
| runtime / chrono | ratio alias-template 6、能力宏 8 | alias template 类型身份不可复现（`is_same<ratio_add<A,B>,ratio<...>>`）；`%=` 浮点 rep 从软失败变硬错误；能力宏非 std 名 | 同上 + 可升级项 |
| meta / functional | 定长 arity/tag 载体/安全 bool 130 | 0~8 元；tag 移动源变空；`operator bool` 隐式转换；`placeholders::_9.._29` 仅 trait 可判 | 同上 |
| meta / type_traits | 定长 arity/内建近似 77 | 0~8 元定长 + `detail::none` 哨兵；`constexpr` 缺口；`add_rvalue_reference` C++98 与左值同值；内建缺失时的近似判定 | 同上；契约需把定长上限改 B 或加 B 注记 |
| meta / move | tag/rvalue 载体 12 | 载体/交付形态近似；C++98 无右值引用 | 同上 |
| bitset | 3 组 6 行 | `bitset(uint64_t)` 载体、`to_ullong` 返回 `detail::uint64_t`、`hash<bitset>` 数值与 noexcept 边界 | 同上 |

### 5.3 可升级为 A 的候选（建议 1.0.5 复核，2 项 3 行）

| ID | 条目 | 行数 | 现状 → 目标 | 依据 |
|---|---|---:|---|---|
| B-UP1 | error `is_error_condition_enum` | 1 | trait 挂在 `errc::_enum` 上 → 同时特化 `errc` 与 `errc::_enum`，消除 `is_error_condition_enum<errc>` 与 std 的差异 | runtime.md §3.2 |
| B-UP2 | chrono `duration::operator%=(浮点 rep)` | 2 | 硬错误 → `enable_if` 哑形参/类内特化使浮点 rep 无重载（软失败），向契约 #51 的 B 边界收窄 | runtime.md §3.2 |

其余 B 行均为 C++98 语言边界（变参、右值引用、`explicit operator bool`、`enum class`、alias template、`decltype`），**不可升级**，1.0.5 以“边界可复现证据 + 负向用例”为主。

---

## 6. C / D 整合

### 6.1 C 类（297 行，C++98 不可诚实模拟 → 不提供）

| 分组 | 模块 | 行数 | 族与依据 |
|---|---|---:|---|
| core | container | 57 | initializer_list 构造/assign/operator=/insert 56 + array 右值 `get(array&&)` 1（C++98 无右值引用，target 未提供 tag 形态） |
| core | tuple | 30 | allocator-extended 构造 29（`uses_allocator`/tag）+ pair piecewise 1 |
| core | algorithm | 6 | `min/max/minmax(initializer_list)` |
| core | iterator | 2 | `rbegin/rend(initializer_list)` |
| core | memory | 2 | `allocator_traits::rebind_alloc`（C++14 alias template） |
| core | utility | 1 | `tuple_element_t`（alias template） |
| runtime | atomic | 97 | 单序政策下的显式/弱序家族：`memory_order` 枚举/typedef、`*_explicit` 与带 order 形参的成员/自由函数、fence/kill_dependency、char16/32 底座及其 signature 差异（细分见 runtime.md §4） |
| runtime | chrono | 14 | UDL/`chrono_literals`/`std::literals`（C++98 无 UDL 语法） |
| runtime | concurrency | 9 | `operator<<(ostream,thread::id)` 1 + 线程退出钩子 8 |
| runtime | error | 9 | `bad_array_new_length` 4 + `get_terminate/get_new_handler` 2 + `hash<error_code>`/`type_info::hash_code` 3 |
| runtime | smart_ptr | 12 | shared_ptr 原子 `_explicit`/memory_order 形态 10 + `unique_ptr(nullptr_t)` 2 |
| meta | functional | 41 | 透明算术/位运算函数对象 30（需 `decltype`）+ `hash<char16_t/char32_t>` 4 + `function` 与 `nullptr_t` 6 + feature-test 宏 1 |
| meta | type_traits | 29 | `_t` 别名模板 23 + `is_final` 1 + `is_null_pointer` 1 + feature-test 宏 4 |
| **合计** | — | **297** | 全部“显式不提供”，多数已有负向用例 |

**C 类负向用例缺口（建议 1.0.5 补，6 行）**：`bad_array_new_length` 4、`get_new_handler` 1、`type_info::hash_code` 1；另有 `unique_ptr(nullptr_t)` 2 行为语言边界，建议以“0/NULL 构造可用 + marker 二义”注释固化。

### 6.2 D 类（652 行，废弃/内部名/C++17+/扩展政策）

| 分组 | 行数 | 子类与代表项 |
|---|---:|---|
| core | 79 | SD-6 宏 10；C++17 `is_always_equal` 4；参考面内部符号 17（容器 `_Rb_tree`/`_Deque_iterator`/friend 14、iterator friend 1、memory extern template 2）；内部名泄漏 4；废弃/移除 18（`std::iterator` 6、`raw_storage_iterator` 8、`random_shuffle` 2、临时缓冲 2）；超标准扩展名 26（`cxx14::memory::` 8、`cxx14::container::` 4、B6 3、`seq_at`/intseq 载体 7、`_Bit_reference` swap 3、`priority_queue::value_compare` 1） |
| runtime | 119 | atomic 72（volatile 原子访问 52、`atomic_init` 宏 3、`atomic_flag(bool)` 1、C++17 `value_type/difference_type` 5、target-only 内部误暴露 11）；chrono 2（`numeric_limits` 注入 1、`__cpp_lib_chrono_udls` 1）；concurrency 9（`native_*` 7、`execute_native_thread_routine` 1、feature 宏 1）；error 6（`uncaught_exception`/`unexpected` 族 5、`cxx14::string` 1）；smart_ptr 30（`auto_ptr` 族 21 + 互操作 3 + feature 宏 1 + 内部误暴露 5） |
| meta | 441 | D-废弃 66（functional 58 + type_traits 8）；D-宏白名单 70（detail 68 + type_traits 2）；D-内部名/内部契约 110（type_traits 12 + functional 5 + move `move_detail` 92 + variadic::detail 1）；D-扩展政策 195（functional 1 + move 29 + variadic 158 + version 7） |
| bitset | 0 | — |
| **合计** | **652** | — |

**D 中的 1.0.4 附带清理动作**（不是 A 实现）：
- target_only D 共 434 行；其中 action 明确标注 1.0.4 可执行 **26 行**：atomic 11（`atomic_pointer_ops` 10 + `CXX14_ATOMIC_FLAG_DATA_TYPE` 1）、concurrency 8（`native_*` 7 + `execute_native_thread_routine` 1）、smart_ptr 5（`nullptr_t` 1 待裁决 + `unique_ptr_detail` 2 + `cxx14::get` 2）、chrono 1（`numeric_limits`）、error 1（`string`）。
- 另有 core 4 行（`container_adaptor_detail` 1、`iterator_detail` 1、静态断言 typedef 2）建议 1.0.3/1.0.4 迁移或降可见性；meta type_traits 内部探针 10 + `aligned_union::size_value` 1、functional `is_reference_wrapper` 2、`functional_contract` 2 属“后续重构/标注 internal”，move `move_detail` 92 行建议独立任务（跨模块引用面大）。
- `move`/`variadic`/`version` 扩展模块 355 行 target-only D **保留源码但单列扩展**（不计 std C++14 兼容面）；detail 68 宏保留白名单，不删除。

---

## 7. target_only 与 extra-audit 对齐

### 7.1 口径差异（先解释数字）

| 口径 | 行数 | 说明 |
|---|---:|---|
| differences.csv `target_only` | 1733 | 按“差异行”逐行（同一名字的变参展开会产生多行） |
| 分类 target_only | 1733 = **A 235 / B 1064 / D 434 / C 0** | 与上一致 |
| extra-audit 名字路径差集 | 613 行 / 423 名字 | 去掉模板实参/命名空间前缀后按“名字路径”归并，故远小于 1733 |
| extra-audit 需动作 | 41 行 | ADD 2 + LEAK 37（可执行迁移）+ TEST 2（保留待论证）；另有 5 项待裁决 |
| extra-audit 保留类 | 486 EXT + 84 NA | 扩展/宏/契约设施 + reference 漏采；不删除 |

### 7.2 分类 target_only 的类构成

| 分组 | target_only | A | B | D | C |
|---|---:|---:|---:|---:|---:|
| core | 701 | 74 | 600 | 27 | 0 |
| runtime | 403 | 44 | 328 | 31 | 0 |
| meta-extensions | 629 | 117 | 136 | 376 | 0 |
| bitset | 0 | 0 | 0 | 0 | 0 |
| **合计** | **1733** | **235** | **1064** | **434** | **0** |

（分模块 A/B/D 由 CSV 按 `diff_type=target_only` 过滤后的 `class` 直接计数；core A 74 = container 22 + iterator 48 + memory 3 + utility 1，runtime A 44 = atomic 8 + chrono 25 + concurrency 4 + error 2 + smart_ptr 5，meta A 117 = functional 86 + move 3 + type_traits 28，可逐项复现。）

### 7.3 剔除/迁移候选与 extra-audit 逐项对齐

| extra-audit 项 | audit 判定/动作 | 分类落点（行数） | 对齐 |
|---|---|---|---|
| A1 `cxx14::numeric_limits`（1） | 删除公开名 | D target_only 1（1.0.4 删除 using） | ✓ |
| A2 `cxx14::string`（1） | 删除公开名 | D target_only 1（1.0.4 删除 using+同步 future 签名/负向） | ✓ |
| L1 `CXX14_ATOMIC_FLAG_DATA_TYPE`（1） | 移 detail | D 1（1.0.4 移 detail::atomic） | ✓ |
| L2 `atomic_pointer_ops`（10） | 移 detail | D 10（1.0.4 移 detail::atomic） | ✓ |
| L3 `native_*`（7） | 删 using/移 detail | D 7（1.0.4 删 cxx14 层 using） | ✓ |
| L4 `execute_native_thread_routine`（1） | 移 detail/保持 static | D 1（1.0.4 移 detail） | ✓ |
| L5 `container_adaptor_detail`（1） | 移 detail | D 1（建议移 detail::container） | ✓ |
| L6 `unique_ptr_detail`+swap（2） | 移 detail | D 2（1.0.4 移 detail::smart_ptr） | ✓ |
| L7 `iterator_detail`（1） | 移 detail | D 1（建议移 detail::iterator） | ✓ |
| L8 type_traits 内部探针（10） | 移 detail | D 10（建议移 detail::type_traits） | ✓ |
| L9 `aligned_union::size_value`（1） | 降 private | D 1（建议降可见性） | ✓ |
| L10 `nullptr_t`（1） | 保留待论证（改名或修契约） | D 1（1.0.4 待 lead 裁决改名/降 detail） | **动作强度不同**（分类更倾向改名/删除），需 lead |
| L11 静态断言 typedef（2） | 改 private | D 2（改 private 段） | ✓ |
| L12 `cxx14::detail` 命名空间（1） | 保留（正常内部命名） | 未计 D（按正常内部名处理） | ✓（分类更宽） |
| L13 `namespace variadic` 前向声明（1） | 保留（正常） | D 1（保留+注释，政策 D） | 标签不同、无动作 |
| T1 `functional_contract`（2） | 保留待论证/移 detail+同步测试 | D 2（保留待论证，政策 D） | 标签不同、无动作 |
| EXT：container 5（`cxx14::container` + `allocator/less/new_allocator`）、memory 8、iterator 3、utility 7 | 保留+单独政策（不计 std 面） | **D 政策（不计 std 面）** 共 23 行 | **口径不同**：audit 记 EXT 保留，分类记 D 不提供/不承诺；均不删源码，需契约统一（container 的 `value_compare` 另见 C19） |
| EXT：move 117、variadic 144、version 7、detail/atomic/chrono/type_traits 宏 | 保留（扩展/宏白名单） | move 121、variadic 159、detail 68、version 7 等 D 政策 | **标签不同**（D-扩展/D-宏白名单 vs EXT），均保留 |
| NA：`owner_before`（2）等 reference 漏采 | 非多余面 | A（已等价，reference 漏采） | ✓（结论一致） |
| **分类新增/与 audit 判定不同** | — | `cxx14::get`（2）D 内部 helper（audit 未列）；atomic `value_type/difference_type`（5）D vs audit NA；`priority_queue::value_compare`（1）D vs audit NA | **audit 需补/复核**（§7.4、§8 C19/C20） |

**对齐结论**：
1. extra-audit 的 **ADD 2 + 可执行 LEAK 37 + TEST 2** 与分类的“删除/迁移/降可见性”主体一一对应（约 39 行），**无遗漏删除候选**。
2. 口径差异集中在三类：① **扩展/内部契约名**（container 5 + memory 8 + iterator 3 + utility 7 = 23 行）audit 记 EXT“保留”，分类记 D“不提供/不承诺”（都不删源码，但契约措辞不同）；② **`nullptr_t`**（audit 保留待论证 vs 分类待 lead 改名/删除）；③ **`move_detail`/宏/detail 模块**（EXT/白名单 vs D-内部名/宏白名单），标签不同、动作都保留。
3. 分类**新增** audit 未列/判定不同的 8 项（见 §7.4），需 extra-audit owner 在 1.0.3 复核中确认；反之 audit 的 NA 项（`atomic` 定宽别名、`owner_before`、`atomic::value_type` 等）与分类的 A/D 判定存在交叉（§8 C8/C20/C22）。

### 7.4 与 extra-audit 的差异/缺口清单（8 项）

| # | 条目 | extra-audit | 分类 | 建议 |
|---|---|---|---|---|
| 1 | `cxx14::get`（unique_ptr 内部 helper，2 行） | 未列入 LEAK（smart_ptr LEAK 仅 3 行） | D target_only，动作“移入 unique_ptr_detail/删除公开 get” | audit 补 2 行 LEAK 候选 |
| 2 | `cxx14::nullptr_t`（1 行） | “保留待论证”（H1/Q3），倾向改名+契约维持 C | D 政策，1.0.4 待 lead 裁决（改名/降 detail） | 统一为“待 lead 裁决”，勿在 1.0.4 静默改名 |
| 3 | `std::atomic<T>::value_type/difference_type`（5 行） | NA（“标准成员、reference 漏采”） | D（C++17 P0558R1 成员） | 见 C8；按 lead 口径重判 |
| 4 | `priority_queue::value_compare`（1 行） | NA（“标准成员”，host GCC11 有） | D（C++14 无该 typedef、GCC 6.4 无） | 见 C19；需标准条文裁决 |
| 5 | smart_ptr target-only 5 行（`nullptr_t`/`unique_ptr_detail`/`get`） | smart_ptr：EXT 3 + LEAK 3 + NA 2 | D 5（内部误暴露） | 分类更严；audit 复核 |
| 6 | `move_detail` 92 行 | move EXT 117（扩展名含内部实现） | D-内部名 92（建议后续移 detail） | 标签统一（扩展 vs 内部名）；不改源码 |
| 7 | detail/宏 68 行 | EXT 宏白名单（保留、标注 internal） | D-宏白名单（保留） | 标签统一；report 口径一致 |
| 8 | `atomic` 定宽别名 8 行（LWG 2441） | NA（DR 要求，非多余） | A（DR 回溯 C++11/14） | 结论一致（A/非多余），但需 lead 确认 DR 口径（C22） |

---

## 8. 冲突与需 lead 裁决项（23 项）

编号 C1–C23；“涉及行”均为 CSV 实测行数；证据指向分组 MD/契约/audit 的具体章节。

### 8.1 跨组不一致 / A-B 双标注（5 项）

| # | 冲突 | 涉及行 | 两侧证据 | 建议 |
|---|---|---:|---|---|
| C1 | **`std::hash` 族 A/B/C 三口径**：functional A 35 / C 4、container A 2、smart_ptr A 3、typeindex A 2；bitset B 4；error C 3 | 53（A42/B4/C7） | 分类 CSV；bitset.md §9.3（hash 值未规定→B）、functional.md（已提供→A）、error.md（C++98 宿主无实体→C） | lead 统一“hash 专业化”政策：建议“已提供且只承诺 equal→same/hash<0>=0 者 A；`noexcept` 未表达不单独降 B”或反之统一 B；同步 bitset 契约 #52 |
| C2 | **`std::common_type` 定长展开 A/B 不一致**：chrono A 27；type_traits A 1 / B 9 / C 1 | 38（A28/B9/C1） | runtime.md §2.2（C++14 递归定义，契约 #42–#44 A）vs meta-extensions.md §5.1 B36（0~8 元定长 B） | 统一：同一 `common_type` 3~8 元展开不可一处 A 一处 B；建议按“可观察边界”统一 B 或统一 A+边界注记 |
| C3 | **右值 `get` 口径 B vs C**：tuple get tag 2 B、utility pair get tag 3 B、container array `get(array&&)` 1 C | 6 | core.md §5/§6、契约 container-sequences #11（原判 A，分类改 C）、tuple/utility 契约 | 统一右值 get 政策：array 不提供 tag 形态 → C；tuple/pair 用 tag → B；在契约中写清“同族不同供给形态” |
| C4 | **allocator-aware 构造 A vs C**：container A 23（19 构造 + 3 uses_allocator + 1 kind）、concurrency A 12（promise/packaged_task + uses_allocator）；tuple allocator-extended 构造 C 29 | 64+ | core/runtime MD A 批 vs tuple MD C（“C++11 uses_allocator 构造不提供”） | lead 裁决 C++98 是否可诚实实现 tuple allocator-extended 构造：可→tuple 29 升 A 并进 1.0.4；不可→container/concurrency 也应降级；**A/C 不能同族并存** |
| C5 | **`nullptr_t` 三处口径**：functional C 6（function nullptr ctor/assign + 4 比较）、smart_ptr C 2（`unique_ptr(nullptr_t)`）、smart_ptr target-only D 1（`cxx14::nullptr_t` 公开 typedef）；契约 type_traits C24/functional #49/cstddef 均“C 类不提供” | 9 | 分类 CSV；extra-audit H1/Q3；契约；`tests/unit/smart_ptr/shared_ptr_test.cpp:59` 实际使用 | lead 裁决：改名 `detail::smart_ptr` marker（契约维持 C）或修订契约为 B；1.0.4 不得静默改名 |

### 8.2 与 `docs/test-contract` 冲突（13 项）

| # | 冲突 | 涉及行 | 契约判定 vs 分类 | 建议 |
|---|---|---:|---|---|
| C6 | `result_of` 是否公开：type_traits **D03 不提供** vs functional **#53 `cxx14::result_of` 公开（B）**；分类两侧均 D（`std::result_of` D3+`result_of_t` C1；`cxx14::result_of`/`functional_contract::result_of` D2） | 6 | 契约矛盾；分类统一 D | 按 lead 1.0.3 口径（C++17 已废弃不得 A/B）统一 D；修订 functional.md #53 措辞，保留实现的内部用途 |
| C7 | `ratio_add/subtract/multiply/divide` alias-template：契约 #4–#7 **A** vs 分类 **B** | 4 | 类型身份不可复现 | 契约改 B 并登记边界（与 C2 同批） |
| C9 | **move 契约自身 A/B 双标注/计数矛盾**：§0 行 14 “A23/B7/C5” vs §7 行 133 “A18/B12/C5”；#11/#22/#23 记 “A（B：载体）” 双字母 | 3 双标注 + 计数 | move.md 自相矛盾 | 单一字母（载体近似→B）+ 修正计数 |
| C10 | functional 定长 arity：契约 #17/#28/#33/#44 **A** vs 分类 **B** | ~30 | 0~8 元上限是边界 | 契约把这些行改 B 或在 A 行加“定长边界 B”注记（与 type_traits B01/B36 体例一致） |
| C11 | concurrency：tag 移动 ~37 契约 A→B；`future_status`/enum 模拟 15 A→B；`lock/try_lock` 0~8 元 12 A→B | ~64 | runtime.md §7-2/3/4 | 契约按 B 修订并保留负向/边界测试 |
| C12 | smart_ptr：`default_delete` 8 行契约 **B** → 分类 **A**；`get_deleter` 4 行契约 **B** → 分类 **A** | 12 | runtime.md §7-5/6 | 契约改 A + 保留 `get_deleter` 引用折叠拼写的 A 说明 |
| C13 | error `is_error_condition_enum` 契约 **A** → 分类 **B** | 1 | runtime.md §7-7；可修（B-UP1） | 1.0.5 修 trait 双特化后升 A，否则契约改 B |
| C14 | error std 异常层级 alias 65 行：分类 **A（待实现）**，契约未列（error 只承诺 `<exception>/<system_error>`） | 65 | runtime.md §7-8 | lead 裁定 `<new>/<stdexcept>/<typeinfo>` 是否属 17 模块承诺面；判否→D 政策项 |
| C15 | concurrency allocator-aware 构造 12 行：分类 **A（待实现）**，契约 #17/#18 未登记 | 12 | runtime.md §7-9 | lead 裁定范围内则 A 实现+补契约；否则降 B |
| C16 | **扩展/内部契约名分类 D vs 契约 B/A**：memory #10 `new_allocator`(B)、#40 `cxx14::memory::*`(B)；iterator #39/#40 B6(A)；utility #33–#37 载体(B)；container-assoc #29 `value_compare`(A)；cxx14.md §10 `container::`(内部契约面) | 23 | core.md §9.1b R2–R7；分类 D 政策 | 按 lead 1.0.3 口径统一为 D 政策（保留源码但“不计 std 兼容面”），契约同步修订；或反向放宽为扩展登记 |
| C17 | detail 宏：契约 `cxx14.md` §1#7/§7 B-8 宏残留登记为 **B**，分类 detail 68 行 **D-宏白名单** | 70 | meta.md §10-X5 | 拆 `macro_whitelist`（门禁 B）与 `extension/internal`（公开面 D）两个属性，契约说明双属性 |
| C18 | `functional_contract`/`is_reference_wrapper`/`invoke`/result_of：契约 functional #27 B、#53 B；extra-audit EXT/TEST；分类 D | 6+ | meta.md §10-X1/X9；extra-audit §4.3 | 统一“内部契约面/扩展”登记，不计 std 兼容面；源码保留 |
| C19 | `priority_queue::value_compare`：契约 container-assoc #29 **A（标准成员类型）**；分类 **D（C++14 无、libstdc++ SGI 扩展）**；extra-audit **NA（标准成员）** | 1 | 三方相反；GCC 6.4 `stl_queue.h` 无该 typedef、host GCC11 有 | lead 依标准条文裁决；若为 LWG DR/标准成员→A（并补负向/正向）；否则 D 扩展 |

### 8.3 C++17 口径与超标准边界（3 项）

| # | 冲突 | 涉及行 | 两侧证据 | 建议 |
|---|---|---:|---|---|
| C8 | **C++17 口径**：atomic `value_type/difference_type` 分类 **D 5** vs 契约 A10/A15 **A（兼容成员）** vs extra-audit NA；`is_always_equal` 分类 **D 6** vs 契约 memory #16 **B**；`__cpp_lib_*` 分类 D14/C5 | 30 | runtime.md §7-10/§10；core.md §9.1b R1；extra-audit §4.5 | 统一 1.0.3 硬口径（C++17+ 只能 C/D）；修订契约 A10/A15→D、#16→D；`__cpp_lib_*` 不定义 |
| C22 | **LWG 2441 定宽原子别名 8 行判 A**：DR 回溯 C++11/14（cppreference since C++11；GCC 6.4 未实现） vs lead C++17 硬口径的边界 | 8 | runtime.md §10（明确列为“唯一需说明的边界”）、extra-audit NA | lead 确认“DR 非 C++17 新设施”→维持 A；若判 C++17 才能移植→改 D 政策 |
| C23 | **`noexcept` 可观察性口径（C++14 消费档）**：bitset 12 行 A 与 core/runtime/meta 约 264 行同型判例；若按“C++14 档 `noexcept(expr)` 可观察”严格口径，这批 A 全部变 B | 12 + ~264 | bitset.md §9.2 T1；各分组 A 的 noexcept 表示差异行 | lead 明确“C++98 基线、C++14 档 noexcept 不作为 A/B 判据”或反之；若严格化则需整体重跑分类，费用大，建议维持现口径并在报告标注 |

### 8.4 与 extra-audit / 工具口径（2 项）

| # | 冲突 | 涉及 | 证据 | 建议 |
|---|---|---|---|---|
| C20 | **extra-audit 与分类的 target-only 差异 8 项**（§7.4）：`cxx14::get` 2 未列、`nullptr_t` 动作强度、atomic `value_type`、`value_compare`、smart_ptr 5 行、move_detail 标签、detail 宏标签、LWG2441 结论 | 见 §7.4 | extra-audit §4/§5/§7；分类 CSV | extra-audit owner 在 1.0.3 复核时补 8 项交叉引用；1.0.4 的公开面收缩以“分类∪audit”为准，避免审计遗漏 |
| C21 | **工具归一/抽取 artifact 与重复键可验证性**：core T1–T5 约 296 行 false mismatch；meta ~130 行 reference_only 误报；differences 75 重复键/253 重复行；runtime 3 组重复键仅 `ref_line` 可区分（char16/32） | 296+130+253 | core.md §9.3；meta.md §4.3；本文 §2.4 | task-1 修 `api_surface_diff.py`（noexcept 空白归一、模板形参归一、约束归一、配对策略、内部符号过滤）；抽取器补 `using` 类模板/内部链接 const/宏值；对账脚本键加 `ref_line`，并在 1.0.3 tag 前重跑 diff 以收敛数字 |

### 8.5 裁决优先级（建议）

| 优先级 | 项目 | 理由 |
|---|---|---|
| **P0（阻塞 1.0.4 范围/分类有效性）** | C4、C5、C14、C15、C8 | 决定 1.0.4 A 实现是 23（C14/C15 都收紧）、35（仅 C14 收紧）、88（仅 C15 收紧）还是 102（都保留）；决定 `nullptr_t` 改名还是修契约；C++17 口径决定 30 行类归属 |
| **P0（阻塞 1.0.5 与契约可信度）** | C6、C7、C9、C10、C11、C12、C13、C16、C17、C18、C19 | 契约与分类矛盾 13 项，1.0.5 的“边界登记”依赖这些措辞 |
| **P1（跨组一致性）** | C1、C2、C3、C23 | 同族设施口径统一；C23 若严格化会改 ~276 行，建议先定“noexcept 不作 A/B 判据” |
| **P1（审计闭合）** | C20、C21、C22 | extra-audit 补 8 项；工具修复后可重跑；LWG2441 需 lead 书面确认 |
| **P2（流程）** | 各分组 MD 的少量内部算术误差（runtime.md §3.1 error/smart_ptr 子族和 86/70 vs 模块 87/71；§2.3 error A kind 拆分和 66 vs 65） | 不影响 CSV 计数与闭合，但复核时需修正文档 |

---

## 9. 无超标准强制扫描（A/B 行不得含 C++17+）

### 9.1 方法与阈值

- 扫描对象：3053 条 A/B 行（A 1472 + B 1580）。
- 名称清单（C++17/20/23 已知公开名或语言设施关键词）：`optional, any, variant, string_view, filesystem, apply, invoke, not_fn, weak_from_this, shared_mutex, byte, as_const, launder, void_t, is_invocable(_r), invoke_result, is_aggregate, bool_constant, conjunction, disjunction, negation, is_always_equal, is_nothrow_swappable, is_swappable, gcd, lcm, clamp, hypot, scoped_lock, uncaught_exceptions, to_chars, from_chars, sample, reduce, transform_reduce, (exclusive|inclusive)_scan, for_each_n, atomic_ref, jthread, stop_token, source_location, format, span, ranges, endian, bit_cast, remove_cvref, is_bounded_array, is_unbounded_array, is_scoped_enum, unreachable, move_only_function, bind_front, contains, erase_if, starts_with, ends_with, polymorphic_allocator, memory_resource, char8_t, 结构化绑定/if constexpr/[[nodiscard]]` 等。
- 扫描域：`qualname`（真 API 名）+ `reference_declaration`/`target_declaration`（声明正文）+ `standard_ref`；另单独检查 `__cpp_lib_*` 宏与 `invoke`、`result_of`。
- 判定：命中后逐条人工排除“注释词/形参名/宿主宏/DR 回溯/C++14 扩展在参考头中的残留”。

### 9.2 结果

- **A/B 行中真实 C++17+ 公开设施：0 行**。
- `__cpp_lib_*` 宏 19 行：**A/B 0 行**；D 14 行、C 5 行（C 为“设施本身 C 不可提供，故不定义宏”）。
- C++17 相关设施全部落 C/D：atomic `value_type/difference_type` D 5、`is_always_equal` D 6、`invoke`（C++17 名，扩展政策）D 1、`result_of`（C++11 已废弃）D 3+C 1、`__cpp_lib_*` D 14/C 5。

### 9.3 疑似项清单（6 类，逐一排除）

| # | 命中现象 | 涉及行 | 判定 | 说明 |
|---|---|---:|---|---|
| S1 | `std::bitset::any` 命中 `any` | 1 A | **假阳性** | `bitset::any` 是 C++98 成员；`any`（C++17 `std::any`）不同名实体 |
| S2 | A 行声明文本含 `any/contains/reduce/byte` 等（不含 S1、S3 行） | 14 A | **假阳性（注释词）** | 命中均来自 GCC 6.4 头注释（“contains the contents”“reduce memory use”“not touched in any way”“byte”）或形参名，不是 API |
| S3 | A 行声明文本含 `is_always_equal`（`std::allocator/allocator_traits`/容器类模板行） | 7 A | **非违规（行判定对象不是该成员）** | GCC 6.4 头在 C++14 档即以扩展提供 `is_always_equal`；该成员自身有 6 条独立 reference_only 行判 **D**（C8）。A 行判的是类/默认模板实参的等价表示；建议 task-1 抽取 C++14 参考面时过滤 C++17-only 成员，避免长期污染。 |
| S4 | `atomic` target-only `value_type/difference_type` | 5 D | **合规（D）** | C++17 P0558R1；与契约 A10/A15、audit NA 冲突见 C8 |
| S5 | LWG 2441 定宽原子别名 8 行判 A | 8 A | **边界项，需 lead 确认** | DR 回溯 C++11/14（非 C++17 新设施），GCC 6.4 未实现→reference 无行；分类按 A/DR 处理（C22） |
| S6 | `invoke`（C++17 名） | 1 D | **合规（D-扩展政策）** | cxx14::invoke 作为扩展保留、不计 std 兼容面；另有 9 条 B 行的声明/条款文本含 INVOKE 语义字样（辅助名/注释），不是 `std::invoke` 公开名 |

**结论：PASS**——分类未把 C++17+ 设施当作 A/B 需实现项；22 行声明文本命中全部可解释为“注释词（S2）/C++14 参考头中的 C++17 扩展成员残留（S3，7 行）”，不是需实现的 A/B 设施。S5 为需 lead 书面确认的 DR 口径项，不改变 PASS 判定。

---

## 10. 复核建议（task-12 及后续）

### 10.1 task-12 独立复核重点

1. **闭合复算**：用 `ref_source_file:ref_line` 增强键重跑多重集核对（补上 §2.4 的 3 组 runtime 重复键可验证性），并确认 4001 行无双重计数。
2. **分层抽样**：A 每组按模块/差异类型分层抽 ≥10%（至少覆盖 1.0.4 的 102 行、B 的可升级候选 3 行、C 的负向用例 6 行、D 的 target-only 26 行 1.0.4 清理项）。
3. **C++17 扫描**：独立复核 §9 的 S1–S6，重点 S3/S5；确认 A/B 3020 余行声明文本无真实 C++17 名。
4. **冲突裁决消费**：§8 的 23 项逐项标注 lead 裁决结果后再冻结 1.0.3 分类；未裁决项在报告中显式保留“待裁决”，不得静默按分类执行。
5. **数字一致性**：修正各分组 MD 的少量内部算术误差（§8.5 P2），保证 tag 前的文档自洽。

### 10.2 工具/口径修复（task-1/抽取工具 owner，1.0.3 内建议）

| 项 | 内容 | 影响 |
|---|---|---|
| T1 | `_strip_noexcept` 删词后重压空白，`constexpr` 从 qualifiers 归一 | core 168 行同签名 false mismatch |
| T2 | 模板形参标识符按位置归一 | 80 行 |
| T3 | `_RequireInputIter`/`enable_if` 默认模板实参归一或白名单 | 15 行 |
| T4 | 同名重载配对按参数族分层，mismatch 行标注配对置信度 | 33 行错位 |
| T5 | reference 抽取过滤内部符号（`_Rb_tree`/friend/优化重载） | 19 行 |
| G1 | 抽取 `using detail::X::Y`（Y 为类模板）为公开实体 | meta functional 函数对象 60 行 |
| G2 | 抽取 detail 头中 namespace=cxx14 的 `hash` 主模板/特化 | 35 行 |
| G3 | 抽取内部链接 `const` 对象（placeholders） | 29 行（B） |
| G4 | 重复声明去重/USR 配对 `integral_constant::value` | 4 行 |
| G5/G6 | 跨模块同实体配对（数组 swap、uint_least*） | 4 行 |
| G7 | 公开实体的 member/base 展开（type_traits 偏特化/`::type`） | 24 行 |
| R1 | 对账键加入 `ref_line`；`--check` 门禁校验“分类多重集闭合” | 复核可验证性 |
| R2 | C++14 参考面抽取过滤 C++17-only 成员（`is_always_equal` 等） | 减少 S3 类污染 |

### 10.3 版本与文档

- version 元数据陈旧（target.csv 采到 1.0.1，源码 1.0.2）应在 1.0.3 发布 bump 后重跑 diff，否则 version 7 行分类无实际意义（meta.md §10-X7）。
- `_Bit_reference` 自由 swap、`deque` 迭代器专用 move 重载等“参考面内部符号”已判 D，不要求实现；报告口径需与 `api_inventory`/`api_guard` 的“扩展/内部”标记一致（extra-audit P1/P2/P3）。

---

## 附录 A. 复现命令

```bash
cd /home/wpx/桌面/tmp/cxx14-worktrees/103-summary

# 1) 输入规模与类计数（独立复算）
python3 - <<'PY'
import csv, collections
base='docs/API分析/api-surface'
diff=list(csv.DictReader(open(base+'/diff/differences.csv',encoding='utf-8')))
groups={'core':['algorithm','container','iterator','memory','tuple','utility','cstddef','cstdint','typeindex'],
        'runtime':['atomic','chrono','concurrency','error','smart_ptr'],
        'meta-extensions':['type_traits','functional','move','variadic','detail','version'],
        'bitset':['bitset']}
print('differences rows', len(diff))
for g, mods in groups.items():
    rows=list(csv.DictReader(open(f'{base}/classification/{g}.csv',encoding='utf-8')))
    c=collections.Counter(r['class'] for r in rows)
    print(g, len(rows), dict(c), 'sum', sum(c.values()))
PY

# 2) 逐行多重集闭合（缺失/多余，含声明原文）
python3 - <<'PY'
import csv, collections
base='docs/API分析/api-surface'
diff=list(csv.DictReader(open(base+'/diff/differences.csv',encoding='utf-8')))
groups={'core':['algorithm','container','iterator','memory','tuple','utility','cstddef','cstdint','typeindex'],
        'runtime':['atomic','chrono','concurrency','error','smart_ptr'],
        'meta-extensions':['type_traits','functional','move','variadic','detail','version'],
        'bitset':['bitset']}
def key(r):
    dk='ref_declaration' if 'ref_declaration' in r else 'reference_declaration'
    tk='tgt_declaration' if 'tgt_declaration' in r else 'target_declaration'
    return (r['diff_type'],r['module'],r['kind'],r['qualname'],r[dk],r[tk])
for g, mods in groups.items():
    rows=list(csv.DictReader(open(f'{base}/classification/{g}.csv',encoding='utf-8')))
    exp=collections.Counter(key(r) for r in diff if r['module'] in mods)
    got=collections.Counter(key(r) for r in rows)
    print(g, 'missing', sum((exp-got).values()), 'extra', sum((got-exp).values()), 'rows', len(rows))
PY

# 3) 模块/差异类型对账（应与 diff/summary.md 一致）
python3 - <<'PY'
import csv, collections
base='docs/API分析/api-surface'
diff=list(csv.DictReader(open(base+'/diff/differences.csv',encoding='utf-8')))
rows=[]
for g in ['core','runtime','meta-extensions','bitset']:
    rows += list(csv.DictReader(open(f'{base}/classification/{g}.csv',encoding='utf-8')))
print('module/diff_type 一致:', collections.Counter((r['module'],r['diff_type']) for r in diff)
      == collections.Counter((r['module'],r['diff_type']) for r in rows))
print('A/B/C/D:', dict(collections.Counter(r['class'] for r in rows)))
PY
```

## 附录 B. 术语与判定边界

| 术语 | 含义 |
|---|---|
| 已等价 A | target 已提供同语义实体/表示差异/抽取漏采；无源码动作 |
| 1.0.4 A | 缺面但 C++98 可诚实实现；必须补源码+契约+测试 |
| B 边界 | 已提供但存在可观察差异（定长上限、tag 载体、enum/安全 bool 模拟、alias-template 类型身份、平台 ABI）；1.0.5 登记+测试 |
| C 不提供 | C++98 语言层不可诚实模拟（initializer_list 语法、alias template、变参解包、右值引用、`decltype`、`nullptr_t`、`char16_t` 等）；负向用例锁定 |
| D 政策 | 废弃/移除、C++17+、SD-6 宏、内部名/内部契约、扩展模块/载体名——保留源码但不计 std C++14 兼容面，或删除/改名/移 detail |
| artifact | 因抽取/归一/配对口径产生的伪差异，不代表库实现差异；应修工具而非改源码 |
