# 1.0.3 API 差异分类整合（A/B/C/D 闭合、动作清单与冲突裁决）

> 任务：task-3「1.0.3 A/B/C/D 差异分类：整合与冲突裁决」；task-17「分类摘要 F5 明细一致性修正」· 分支 `feat/103-class-summary`（基线 `main@9e39589b`）。
> 输入：`diff/differences.csv`（4001 数据行）、`diff/summary.md`、`classification/{core,runtime,meta-extensions,bitset}.csv|.md`、`classification-audit.md`、`extra-audit.md`、`docs/test-contract/`。
> 产物：仅本文件 `classification-summary.md`；**未改动**任何分类 CSV/MD、源码、测试、契约。分类 CSV 由 task-9/10/11/15 产出、经 task-12 复核修正（见 §11），本文件是只读整合。
> A/B/C/D 口径沿用 `docs/1.0.3计划书.md`、各分组 MD 与 `classification-audit.md`：A=语义等价（含已提供/表示差异/1.0.4 缺面实现）；B=有可复现边界近似；C=C++98 不可诚实模拟、显式不提供；D=废弃/C++17+/内部名/扩展政策、不提供。
> **修正状态（2026-12-15）**：原分类经独立复核 **FAIL**（`classification-audit.md` §11.1）→ 修正 13 行类字母 + 6 行文本（commit `c4d7c493`）→ 修正后复审 **PASS**（同文件 §14，commit `9e39589b`）。本文件已按修正后四份 CSV（指纹见 §1.2）重算**全部明细**，原复审 §14.5 列出的 F5-a…F5-m 文档不一致**全部清零**（§11.4）；修正前 FAIL/复审历史完整保留在 §11。
> 本文所有计数均从修正后 CSV 重新计算。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| 差异行/分类行闭合 | **4001 / 4001，多重集精确相等，缺失 0、重复 0、未分类 0、类值域异常 0 → PASS**（与复审 §14.2 一致） |
| A/B/C/D 总数（自行复算） | **A 1472 / B 1580 / C 297 / D 652**（合计 4001）；与修正后期望 **完全一致** |
| 分组类合计 | core 696/852/98/79（1725）、runtime 438/503/134/127（1202）、meta 326/219/65/446（1056）、bitset 12/6/0/0（18） |
| A 中真正需 1.0.4 实现 | **102 行**（core 23、runtime 77、meta 2、bitset 0）；其余 **1370 行**为已等价/表示差异/抽取 artifact，无代码动作 |
| B 的 1.0.5 动作 | **1580 行边界登记+复核**（无强制新实现）；可升级候选 2 项 3 行（见 §5.2） |
| C / D 政策清单 | C 297 行（不提供+负向用例）；D 652 行（废弃/内部名/C++17/扩展政策） |
| target_only（1733）构成 | A 235 / **B 1063 / D 435** / C 0；需剔除/改名/迁移的可执行项与 `extra-audit.md` 41 行动作清单基本对齐（差异 8 项，§7.3–7.4） |
| A/B 行中的 C++17+ 设施 | **违反 0 行**（A/B 3052 行）；6 类疑似项逐一排除/归 C/D（§9） |
| 需 lead 裁决 | **23 项**（跨组不一致 5、契约冲突 13、C++17/口径 3〔含 noexcept 消费档〕、extra-audit/工具 2；§8） |
| 复核/文档一致性 | 分类复审 **PASS**（§14.6）；F5 文档明细 **剩余不一致数 = 0**（§11.4） |

---

## 1. 输入、方法与环境

### 1.1 输入

| 文件 | 规模 | 用途 |
|---|---:|---|
| `diff/differences.csv` | 4001 数据行（4002 行含表头） | 唯一真值：本库 target vs GCC 6.4 C++14 reference 的全部非 matched 差异行 |
| `diff/summary.md` | 21 模块 × 6 diff_type | 模块/差异类型对账基准 |
| `classification/core.csv` | 1725 行 | 9 模块（algorithm/container/iterator/memory/tuple/utility/cstddef/cstdint/typeindex） |
| `classification/runtime.csv` | 1202 行 | 5 模块（atomic/chrono/concurrency/error/smart_ptr），已含修正 F2/F3 |
| `classification/meta-extensions.csv` | 1056 行 | 6 模块（type_traits/functional/move/variadic/detail/version），已含修正 F1/F3 |
| `classification/bitset.csv` | 18 行 | bitset 补充 |
| `classification-audit.md` | 586 行 | task-12 独立复核（§11.1 FAIL / §6 修正清单）与 task-16 修正后复审（§14 PASS / §14.5 F5） |
| `extra-audit.md` | 613 行名路径口径 | target-only 多余面候选/处置 |
| `docs/test-contract/*.md` | 19 份契约 | A/B/C/D 判定与边界登记对照 |

### 1.2 输入指纹（sha256[:16]，与复审 §14.1 完全一致）

| 文件 | sha256[:16] |
|---|---|
| `diff/differences.csv` | `10b52abfc3cae722` |
| `classification/core.csv` | `e48b51cfe6852df5` |
| `classification/runtime.csv` | `de507e789eba75f5` |
| `classification/meta-extensions.csv` | `2d2bd3e799fc1f69` |
| `classification/bitset.csv` | `58b6bbfcb9cde206` |

### 1.3 校验方法（可复现）

1. **逐行多重集核对**：以差异行键 base5 = `(diff_type, module, kind, qualname, reference_declaration, target_declaration)` 为键，对 `differences.csv` 过滤到分组模块后的行集 与 该组分类 CSV 的行集做 `Counter` 多重集比较；要求 `missing=0 && extra=0`（双向）。
2. **行级精化匹配**：复用复审 §1.2 的独立键：meta 用 `row_id`（= differences.csv 中 meta 6 模块子序列 1-based 行号）；core/runtime/bitset 用 `ref_source`/`tgt_source` 的 `file:line` 消歧，组内二分图匹配；复审实测 4001/4001 全部匹配、`fail=0`。
3. **维度双向对账**：按 `(module, diff_type)`、`module`、`diff_type` 分别比较两侧计数；按 `class ∈ {A,B,C,D}` 与 `class=''`/未知值检查类值域。
4. **闭合等式**：每组 `A+B+C+D == 该组差异行`；全库 `Σ组 == 4001`。
5. **独立 C++17+ 扫描**：对 3052 条 A/B 行的 `qualname`/`reference_declaration`/`target_declaration`/`standard_ref` 做已知 C++17/20/23 名称与语言设施正则扫描；命中项人工判定“真设施 / 注释词 / C++14 扩展残留 / DR 回溯”。
6. **交叉核对**：与 `diff/summary.md`、`classification-audit.md` §14、`extra-audit.md`、`docs/test-contract` 相关条目逐一比对；差异进入 §8 裁决清单。

> 复现命令见附录 A；校验脚本为一次性脚本（纪律：只写本文件，脚本不入库）。

---

## 2. 闭合校验（硬性结论）

### 2.1 总闭合表

| 分组 | 覆盖模块数 | 分类 CSV 行 | differences 应覆盖行 | 缺失 | 重复/多余 | 未分类（class 空/未知） | class∉ABCD | A+B+C+D | 闭合 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|:---:|
| core | 9 | 1725 | 1725 | 0 | 0 | 0 | 0 | 696+852+98+79=1725 | **PASS** |
| runtime | 5 | 1202 | 1202 | 0 | 0 | 0 | 0 | 438+503+134+127=1202 | **PASS** |
| meta-extensions | 6 | 1056 | 1056 | 0 | 0 | 0 | 0 | 326+219+65+446=1056 | **PASS** |
| bitset | 1 | 18 | 18 | 0 | 0 | 0 | 0 | 12+6+0+0=18 | **PASS** |
| **合计** | **21** | **4001** | **4001** | **0** | **0** | **0** | **0** | **1472+1580+297+652=4001** | **PASS** |

- 四组模块集合 = {algorithm, atomic, bitset, chrono, concurrency, container, cstddef, cstdint, detail, error, functional, iterator, memory, move, smart_ptr, tuple, type_traits, typeindex, utility, variadic, version}，**两两无交集、并集等于 differences.csv 的 21 个 module**，无“无主模块”、无“越界模块”。
- 逐行多重集键（含 reference/target 声明原文）双向相等：core 1725/1725、runtime 1202/1202、meta 1056/1056、bitset 18/18，`missing=0、extra=0`；行级精化键 4001/4001（复审 §14.2）。
- 类值域仅出现 A/B/C/D；四组 `class` 计数与修正后分组 MD 附录及复审 §14.2 一致。

### 2.2 模块 × 差异类型双向对账

下表“差异行”= differences.csv 过滤结果，“分类行”= 分类 CSV 的 module 计数。**21/21 行全部相等**，且每个 `(module, diff_type)` 组合的计数也逐项相等（`missing=0, extra=0`；复审 §14.2 核查 105/105 格一致）。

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

- differences.csv 本身存在 **75 个重复 base5 键 / 253 行额外重复**（同一 `(diff_type,module,kind,qualname,ref_decl,tgt_decl)` 在参考头不同行号出现，如 `std::atomic::atomic` 的 `= delete` 声明出现在 15 个特化行）。分类 CSV 的重复键 **完全镜像**差异行：core 19 键/19 行、runtime 27 键/122 行、meta 29 键/112 行、bitset 0，合计 253 行，与差异行重复计数一致 → 不是人为重复。
- **base5 精确键下的混合类组仅 3 组**（runtime）：`std::atomic::operator=`（17 行 A/C、17 行 D/C）与 `std::atomic::operator=` using_declaration（2 行 A/C）。差异不在声明文本，而在 `ref_line`（750/769/775 → `atomic<char16_t/char32_t>` 显式特化 → C）；复审 §1.2 行级二分图确认这 3 组行号归属正确。
- 若按 `(diff_type,module,kind,qualname)` 归并（base4，不比较声明），混合类重复组为 **97 组**（A/B 48、A/C 16、B/C 10、A/B/C 7、A/D 6、C/D 5、A/C/D 1、B/D 2、A/B/D 2；复审 §2.5）。经行级精化键核对，均为**不同重载/不同差异行**（如 `std::min` 两值 B 与 initializer_list C、`std::get` 左值 A 与右值 tag B），不是同一行双标。

### 2.5 缺失 / 重复 / 未分类清单

**无。** 明确列出如下（结论为空集）：

| 检查项 | 结果 |
|---|---|
| differences 有、四组分类无（缺失） | 0 行 |
| 分类 CSV 有、differences 无（多余/伪造） | 0 行 |
| 同一差异行被两次以上分类（除镜像重复键外） | 0 行 |
| class 为空 / 非 A/B/C/D / 大小写异形 | 0 行 |
| 模块越界（分类行 module 不在分组范围） | 0 行 |
| 分组模块遗漏（differences 中存在但四组都不覆盖） | 0 个模块 |

---

## 3. 全局 A/B/C/D 统计（修正后）

### 3.1 总数与修正前后对照

| 项 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| core（CSV 复算） | 696 | 852 | 98 | 79 | 1725 |
| runtime（CSV 复算） | 438 | 503 | 134 | 127 | 1202 |
| meta-extensions（CSV 复算） | 326 | 219 | 65 | 446 | 1056 |
| bitset（CSV 复算） | 12 | 6 | 0 | 0 | 18 |
| **全库（本文件复算，修正后）** | **1472** | **1580** | **297** | **652** | **4001** |
| 期望值（lead/复审 §14.2） | 1472 | 1580 | 297 | 652 | 4001 |
| 差值 | 0 | 0 | 0 | 0 | 0 |

**与修正前（原 FAIL 版）对照**：

| 版本 | A | B | C | D | 合计 | 说明 |
|---|---:|---:|---:|---:|---:|---|
| 修正前（原分类，`c4d7c493^`） | 1472 | 1581 | 309 | 639 | 4001 | task-12 复核 **FAIL**（F1/F2/F3，见 §11） |
| 修正后（`c4d7c493` 起） | 1472 | 1580 | 297 | 652 | 4001 | 13 行类字母修正：F2 1 行 B→D、F3 12 行 C→D；A 类不变（F1 2 行由“已提供 A”改口径为“A-impl”，见 §4.2） |

**解释**：修正前后 A 总数均为 1472，但 A 的**构成**变化：实现项由 100 → 102（meta `std::bit_not` 2 行改为 1.0.4 实现），无动作项由 1372 → 1370；B −1、C −12、D +13 全部来自复核修正，非重新分类。以上均为从 CSV 逐行计数所得，可复现。

### 3.2 分组 × 类

| 分组 | A | B | C | D | 合计 | A 占比 |
|---|---:|---:|---:|---:|---:|---:|
| core | 696 | 852 | 98 | 79 | 1725 | 40.3% |
| runtime | 438 | 503 | 134 | 127 | 1202 | 36.4% |
| meta-extensions | 326 | 219 | 65 | 446 | 1056 | 30.9% |
| bitset | 12 | 6 | 0 | 0 | 18 | 66.7% |
| **合计** | **1472** | **1580** | **297** | **652** | **4001** | **36.8%** |

### 3.3 模块 × 类（21 模块，全部与差异行数相等）

| 模块 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| algorithm | 112 | 9 | 6 | 5 | 132 |
| atomic | 106 | 98 | 97 | 72 | 373 |
| bitset | 12 | 6 | 0 | 0 | 18 |
| chrono | 84 | 14 | 14 | 2 | 114 |
| concurrency | 114 | 233 | 8 | 11 | 366 |
| container | 264 | 631 | 57 | 25 | 977 |
| cstddef | 6 | 0 | 0 | 0 | 6 |
| cstdint | 85 | 0 | 0 | 0 | 85 |
| detail | 0 | 0 | 0 | 68 | 68 |
| error | 90 | 87 | 3 | 12 | 192 |
| functional | 200 | 130 | 40 | 65 | 435 |
| iterator | 72 | 3 | 2 | 12 | 89 |
| memory | 99 | 2 | 2 | 25 | 128 |
| move | 3 | 12 | 0 | 121 | 136 |
| smart_ptr | 44 | 71 | 12 | 30 | 157 |
| tuple | 28 | 193 | 30 | 2 | 253 |
| type_traits | 123 | 77 | 25 | 26 | 251 |
| typeindex | 9 | 0 | 0 | 0 | 9 |
| utility | 21 | 14 | 1 | 10 | 46 |
| variadic | 0 | 0 | 0 | 159 | 159 |
| version | 0 | 0 | 0 | 7 | 7 |
| **合计** | **1472** | **1580** | **297** | **652** | **4001** |

（相对修正前变化：concurrency B 234→233、C 9→8、D 9→11；error C 9→3、D 6→12；functional C 41→40、D 64→65；type_traits C 29→25、D 22→26；其余模块不变。）

### 3.4 差异类型 × 类

| diff_type | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| reference_only | 634 | 249 | 242 | 205 | 1330 |
| target_only | 235 | 1063 | 0 | 435 | 1733 |
| signature_mismatch | 575 | 240 | 53 | 8 | 876 |
| kind_mismatch | 25 | 28 | 2 | 0 | 55 |
| module_mismatch | 3 | 0 | 0 | 4 | 7 |
| **合计** | **1472** | **1580** | **297** | **652** | **4001** |

关键读数：
- **reference_only 中 C 242 行**（参考面有、本库不提供）是 C 类主体；**target_only 中 B 1063 行**（定长展开/tag 载体等保留边界）是 B 类主体；**target_only 中 D 435 行**是“多余面/内部名/扩展政策”主体。
- A 在 signature_mismatch（575）与 reference_only（634）中最多，绝大多数是表示差异/抽取 artifact，而非缺面（§4.3）。

---

## 4. A 类整合：已等价 vs 1.0.4 实现

### 4.1 A 构成（按组）

| 分组 | A 合计 | 其中 1.0.4 实现 | 已等价/表示差异/抽取 artifact（无代码动作） | 无动作 A 的模块分布 |
|---|---:|---:|---:|---|
| core | 696 | **23** | **673** | algorithm 112、container 241、iterator 72、memory 99、tuple 28、utility 21、cstddef 6、cstdint 85、typeindex 9 |
| runtime | 438 | **77** | **361** | atomic 106、chrono 84、concurrency 102、error 25、smart_ptr 44 |
| meta-extensions | 326 | **2** | **324** | type_traits 123、functional 198、move 3 |
| bitset | 12 | **0** | **12** | bitset 12（全部 `_GLIBCXX_NOEXCEPT/_GLIBCXX_CONSTEXPR` 宏表示差异） |
| **合计** | **1472** | **102** | **1370** | — |

复算方法：`A 行 − action 明确含“1.0.4”实现语义的行`；core 的 23 行 = 22 行 `reference_only` + 1 行 `kind_mismatch`（该行 action 写“实现 allocator 扩展构造”未带 1.0.4 字样，已人工计入）；meta 的 2 行为 `std::bit_not` / `std::bit_not::operator()`（F1 修正后口径，见 §11.1）。**A 无动作 = 1370 = core 673 + runtime 361 + meta 324 + bitset 12**；**A 实现 = 102 = core 23 + runtime 77 + meta 2 + bitset 0**。

### 4.2 真正需要 1.0.4 实现的 A 项（102 行，6 批）

| 批 | 分组/模块 | 行数 | 内容 | 差异类型 | 生效条件 |
|---|---|---:|---|---|---|
| A-1 | core / container | **19** | 容器 allocator-extended 构造：`unordered_map/unordered_multimap/unordered_set/unordered_multiset` 各 2 行（`(n,const Alloc&)`、`(n,const hasher&,const Alloc&)`）共 8；`map/multimap(InputIt,InputIt,const Alloc&)` 2；`priority_queue` 3；`queue` 3；`stack` 3 | reference_only | **无条件**（C++11 标准设施，C++98 可等价实现；复审 §4.1 编译探针确认无匹配重载） |
| A-2 | core / container | **3** | `uses_allocator<queue/stack/priority_queue>` 偏特化 | reference_only | **无条件**（复审探针：当前 `uses_allocator<queue<int>,allocator<int>>::value == 0`） |
| A-3 | core / container | **1** | `priority_queue(const Alloc&)` kind 错位（配对 artifact 同时暴露真实 alloc 构造缺面） | kind_mismatch | **无条件**（与 A-1 同批） |
| A-4 | runtime / error | **65** | std 异常层级/辅助类型 alias：`bad_alloc/bad_cast/bad_typeid/logic_error/runtime_error` 全族、`type_info`、`nothrow_t/nothrow`、`new_handler/set_new_handler`（CSV 实测 kind：class 13、构造 24、析构 13、成员函数 11、函数 1、struct 1、type_alias 1、variable 1） | reference_only | **条件**：需 lead 裁定“`<new>/<stdexcept>/<typeinfo>` 是否属 error 模块承诺面”；判否则整批转 **D 政策项** |
| A-5 | runtime / concurrency | **12** | `promise<T>/<T&>/<void>` 的 `promise(allocator_arg_t,const Alloc&[, promise&&])` 6 行 + `packaged_task<R(Args...)>` allocator 构造 4 行 + `uses_allocator<promise/packaged_task>` 2 行 | reference_only | **条件**：契约未登记；若 lead 判超出口径则整批降 **B** 并登记边界 |
| A-6 | meta / functional | **2** | `std::bit_not<T>`（非透明形态）类模板 1 行 + `std::bit_not<T>::operator()` 1 行：前者分类原写“已提供”但源码 `grep bit_not include/` **0 命中**、`cxx14::bit_not<int>` 编译失败 → 改判 **A-impl** | reference_only | **无条件**（C++14 标准设施，C++98 可等价实现；复审 §14.3 独立探针确认缺面） |
| **合计** | — | **102** | — | — | 无条件 **25**（core 23 + meta 2）；条件 **77**（runtime） |

要点：
- **core 23 行与 core.md 一致**（19 + 3 + 1）；**runtime 77 行与 runtime.md 一致**（error 65 + concurrency 12）；**meta 2 行为 F1 修正新增**（bit_not）；bitset 0。
- **必做 A 实现 = 25 行（core 23 + meta 2）**；**可做 A 实现 = 77 行（runtime，A-4/A-5 均待 lead 裁决模块边界/口径）**。若 lead 将 A-4 判 D、A-5 判 B，则 A 实现收缩为 25 行（核心+meta），需同步 task-5 范围说明。
- 以上 102 行均为 **C++11/C++14 标准设施**（allocator-aware construction、`uses_allocator`、std 异常层级、`bit_not`），不是 C++17+；C++98 可诚实实现性已由分组 MD 与复审 §4.1/§14.3 的编译探针论证。
- 契约缺口：core G1/G2（container 契约未覆盖 allocator-extended 构造与适配器 `uses_allocator`）；runtime A-4/A-5 契约未登记；meta `bit_not` 需在 functional 契约补 A 行/探针（复审 F5-1 注记：CSV 中 bit_not 的 evidence 仍引用旧探针文件，1.0.4 实现时应改为“grep 0 命中、待实现”并补 `bit_not<int>` 探针；该注记属 CSV 文本，不在本任务改动范围）。

### 4.3 A 中“已等价/表示差异/抽取 artifact”（1370 行，无代码动作）

| 分组 | 行数 | 主要形态（来自分组 CSV 的 reason/action 归并） |
|---|---:|---|
| core | 673 | ① target 已等价提供、reference 抽取未展开（`using` 宿主实体、detail 实现、继承 typedef、数组版 `swap`、`uint_least*` 等）；② C++98 表示差异（`= delete`→私有、`noexcept`/`constexpr`/`inline`、继承/using、SFINAE 拼写、形参命名）；③ `std::valarray` 等由宿主头 include 链带入的参考行；④ 定长展开载体但语义等价的行（与 B 的“边界”区分） |
| runtime | 361 | atomic 106（拷贝封印 `= delete`、`noexcept`/形参拼写、DR 定宽别名 8、target-only 8）；chrono 84（`ratio::num/den` 类外定义 18、`is_steady`、duration 默认成员、`common_type` 3~8 元展开 25）；concurrency 102（拷贝封印、标准成员/reference 漏采、`future::swap` 等）；error 25（`exception`/`bad_exception` using、`error_category` 封印、reference 漏采）；smart_ptr 44（`default_delete` 转发、转换构造、`get_deleter` 拼写、`owner_before`） |
| meta-extensions | 324 | type_traits 123（偏特化/`::type`/类外定义/`swap`/`uint_least*` 表示差异）；functional 198（`hash` 35、函数对象、`function` 构造/`target*`、`ref/cref`、`placeholders` 等；不含 bit_not 2 行 A-impl）；move 3（平凡 `move`/`swap`） |
| bitset | 12 | 12 行全部为 `_GLIBCXX_NOEXCEPT/_GLIBCXX_CONSTEXPR` 宏在 C++98 档展开为空、diff 工具未归一的表示 artifact；`hash` 4 行另计 B |
| **合计** | **1370** | 均**不改源码**；其中相当比例应通过修抽取/配对工具消除 |

**与 1.0.4 的关系**：这 1370 行**不得**进入 1.0.4 实现清单。分组 MD 已量化其中的工具口径问题（task-1 范围，非本库缺面）：
- core：T1 同签名 `noexcept` 未归一 168 行、T2 模板形参命名 80 行、T3 输入迭代器约束 15 行、T4 同名重载配对错位 33 行、T5 参考面内部符号 19 行 → 约 **296 行** false mismatch/错配（覆盖 A/B/C/D 多类，不只 A）；
- meta：`using` 类模板/内部链接 const/宏值漏采导致约 **130 行** reference_only 误报（hash 35、函数对象 60、placeholders 29 等）；`move`/`variadic`/`version` 扩展面应单列扩展；
- bitset：12 行 A 若工具按语言档展开宏将转 matched；
- runtime：reference 漏采（`exception_ptr`、`uses_allocator`、`future::swap`、`owner_before`、`atomic` 定宽别名等）已在分组 MD 标注。

---

## 5. B 类整合：1.0.5 动作清单

### 5.1 分布（1580 行）

| 分组 | B 行 | 模块分布 |
|---|---:|---|
| core | 852 | container 631、tuple 193、utility 14、algorithm 9、iterator 3、memory 2 |
| runtime | 503 | concurrency 233、atomic 98、error 87、smart_ptr 71、chrono 14 |
| meta-extensions | 219 | functional 130、type_traits 77、move 12 |
| bitset | 6 | bitset 6（3 组：构造载体、`to_ullong` 载体、`hash` 设施） |
| **合计** | **1580** | — |

（runtime/concurrency 由 234 → 233：F2 将 `cxx14::detail` 内部命名空间 B→D，见 §11.2。）

### 5.2 B 族与 1.0.5 动作

| 分组 | 代表族（行数） | 边界（1.0.5 必须写清/测试） | 动作 |
|---|---|---|---|
| core / container | emplace 499、tag 右值载体 90、透明查找 36、kind 混合 tag 6 | 0~8 元上限、9 元起硬错；实参混临时量整组退 `const&`；`cxx14::move` 载体；运行期 allocator 相等性分派（不等时源容器状态与 std 不同）；SFINAE 透明比较器 | 保留 + 边界登记/测试（无新实现） |
| core / tuple | arity 75、tuple_cat 55、creation 27、pair rvalue 12、tag move 17、get rvalue 2、其余 4 | 0~8 元上限；tuple_cat 源数 ≤2、总元数 ≤8；`forward_as_tuple` 仅左值且元素为 `tuple<T&>`；右值 get 的 tag 形态 | 同上 |
| core / algorithm | minmax-value 6、move-tag 2、shuffle 1 | `minmax` 两值按值 `pair<T,T>`；shuffle 引擎 `gen(n)`；tag 移动 | 同上 |
| core / utility · iterator · memory | utility 14（exchange/forward/get-tag/整数序列载体）、iterator 3、memory 2 | tag/rvalue 载体；`integer_sequence` 惰性区间编码；`default_delete/make_unique` 聚合头可达性 | 同上 |
| runtime / concurrency | 变参→0~8 元 165、tag 移动/枚举模拟/安全 bool 62、其他 6 | 9 元起不提供；C++98 无右值引用（须 `cxx14::move`、异常规范差异）；`enum class`→`struct+_enum` 可隐式转整型；安全 bool 转换 | 同上 |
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

## 6. C / D 整合（修正后）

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
| runtime | concurrency | 8 | 线程退出钩子族（`set_value_at_thread_exit`/`set_exception_at_thread_exit`/`make_ready_at_thread_exit`，C++98 无线程退出钩子） |
| runtime | error | 3 | `get_terminate` 1 + `get_new_handler` 1（C++98 宿主无查询接口）+ `type_info::hash_code` 1（宿主无该成员） |
| runtime | smart_ptr | 12 | shared_ptr 原子 `_explicit`/memory_order 形态 10 + `unique_ptr(nullptr_t)` 2 |
| meta | functional | 40 | 透明算术/位运算函数对象 30（需 `decltype`）+ `hash<char16_t/char32_t>` 4 + `function` 与 `nullptr_t` 6 |
| meta | type_traits | 25 | `_t` 别名模板 23 + `is_final` 1 + `is_null_pointer` 1（C++14 feature-test 宏 4 行已按 F3 转 D） |
| **合计** | — | **297** | 全部“显式不提供”，多数已有负向用例 |

**修正说明（F3）**：12 行由 C→D（`std::operator<<(thread::id)` 1、`std::bad_array_new_length` 4、`std::hash<error_code>` 2、`__cpp_lib_*` feature-test 宏 5）——它们“C++98 可实现/宏不定义但政策不提供”，不满足 C 的“语言不可诚实模拟”硬口径，见 §11.2。

**C 类负向用例缺口（建议 1.0.5 补，剩余 2 行）**：`get_new_handler` 1、`type_info::hash_code` 1；`bad_array_new_length` 4 行已转 D 政策，不再需要 C 负向用例；`unique_ptr(nullptr_t)` 2 行为语言边界，建议以“0/NULL 构造可用 + marker 二义”注释固化。

### 6.2 D 类（652 行，废弃/内部名/C++17+/政策不提供）

| 分组 | 行数 | 子类与代表项 |
|---|---:|---|
| core | 79 | SD-6 宏 10；C++17 `is_always_equal` 4；参考面内部符号 17（容器 `_Rb_tree`/`_Deque_iterator`/friend 14、iterator friend 1、memory extern template 2）；内部名泄漏 4；废弃/移除 18（`std::iterator` 6、`raw_storage_iterator` 8、`random_shuffle` 2、临时缓冲 2）；超标准扩展名 26（`cxx14::memory::` 8、`cxx14::container::` 4、B6 3、`seq_at`/intseq 载体 7、`_Bit_reference` swap 3、`priority_queue::value_compare` 1） |
| runtime | 127 | atomic 72（volatile 原子访问 52、`atomic_init` 宏 3、`atomic_flag(bool)` 1、C++17 `value_type/difference_type` 5、target-only 内部误暴露 11）；chrono 2（`numeric_limits` 注入 1、`__cpp_lib_chrono_udls` 1）；concurrency 11（`native_*` 7、`execute_native_thread_routine` 1、feature 宏 1、**`std::operator<<(thread::id)` 1（F3 新增）**、**`cxx14::detail` 内部命名空间 1（F2 新增）**）；error 12（`uncaught_exception`/`unexpected` 族 5、`cxx14::string` 1、**`bad_array_new_length` 4 + `std::hash<error_code>` 2（F3 新增政策 D）**）；smart_ptr 30（`auto_ptr` 族 21 + 互操作 3 + feature 宏 1 + 内部误暴露 5） |
| meta | 446 | D-废弃 66（functional 58 + type_traits 8）；D-宏白名单/特性测试宏 75（detail 68 + type_traits 公开能力宏 2 + **F3 新增 `__cpp_lib_*` 5**）；D-内部名/内部契约 110（type_traits 12 + functional 5 + move `move_detail` 92 + variadic::detail 1）；D-扩展政策 195（functional 1 + move 29 + variadic 158 + version 7）→ 66+75+110+195=446 |
| bitset | 0 | — |
| **合计** | **652** | 相对修正前 +13（F2 1 行 B→D + F3 12 行 C→D） |

**D 中的 1.0.4 附带清理动作**（不是 A 实现）：
- target_only D 共 **435 行**；其中 action 明确标注 1.0.4 可执行 **26 行**（与修正前一致）：atomic 11（`atomic_pointer_ops` 10 + `CXX14_ATOMIC_FLAG_DATA_TYPE` 1）、concurrency 8（`native_*` 7 + `execute_native_thread_routine` 1）、smart_ptr 5（`nullptr_t` 1 待裁决 + `unique_ptr_detail` 2 + `cxx14::get` 2）、chrono 1（`numeric_limits`）、error 1（`string`）。
- 另有 core 4 行（`container_adaptor_detail` 1、`iterator_detail` 1、静态断言 typedef 2）建议迁移或降可见性；meta type_traits 内部探针 10 + `aligned_union::size_value` 1、functional `is_reference_wrapper` 2、`functional_contract` 2 属“后续重构/标注 internal”；move `move_detail` 92 行建议独立任务（跨模块引用面大）；concurrency `cxx14::detail`（F2）与 `container_adaptor_detail` 等内部命名空间口径已统一为 D。
- `move`/`variadic`/`version` 扩展模块 355 行 target-only D **保留源码但单列扩展**（不计 std C++14 兼容面）；detail 68 宏保留白名单，不删除。

---

## 7. target_only 与 extra-audit 对齐

### 7.1 口径差异（先解释数字）

| 口径 | 行数 | 说明 |
|---|---:|---|
| differences.csv `target_only` | 1733 | 按“差异行”逐行（同一名字的变参展开会产生多行） |
| 分类 target_only（修正后） | 1733 = **A 235 / B 1063 / D 435 / C 0** | 与上一致 |
| extra-audit 名字路径差集 | 613 行 / 423 名字 | 去掉模板实参/命名空间前缀后按“名字路径”归并，故远小于 1733 |
| extra-audit 需动作 | 41 行 | ADD 2 + LEAK 37（可执行迁移）+ TEST 2（保留待论证）；另有 5 项待裁决 |
| extra-audit 保留类 | 486 EXT + 84 NA | 扩展/宏/契约设施 + reference 漏采；不删除 |

### 7.2 分类 target_only 的类构成（修正后）

| 分组 | target_only | A | B | D | C |
|---|---:|---:|---:|---:|---:|
| core | 701 | 74 | 600 | 27 | 0 |
| runtime | 403 | 44 | **327** | **32** | 0 |
| meta-extensions | 629 | 117 | 136 | 376 | 0 |
| bitset | 0 | 0 | 0 | 0 | 0 |
| **合计** | **1733** | **235** | **1063** | **435** | **0** |

（runtime 变化 +1 D/−1 B：F2 `cxx14::detail` B→D。分模块可复现：core A 74 = container 22 + iterator 48 + memory 3 + utility 1；runtime A 44 = atomic 8 + chrono 25 + concurrency 4 + error 2 + smart_ptr 5；meta A 117 = functional 86 + move 3 + type_traits 28。）

target_only D 435 的模块构成：core 27（container 7、iterator 4、memory 8、tuple 1、utility 7）；runtime 32（atomic 16、chrono 1、concurrency 9、error 1、smart_ptr 5）；meta 376（functional 7、move 121、type_traits 14、variadic 159、detail 68、version 7）。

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
| L12 `cxx14::detail` 命名空间（1） | 保留（正常内部命名） | **D 1**（内部命名空间不属公开面，与 F2 修正一致） | ✓（修正后口径统一） |
| L13 `namespace variadic` 前向声明（1） | 保留（正常） | D 1（保留+注释，政策 D） | 标签不同、无动作 |
| T1 `functional_contract`（2） | 保留待论证/移 detail+同步测试 | D 2（保留待论证，政策 D） | 标签不同、无动作 |
| EXT：container 5（`cxx14::container` + `allocator/less/new_allocator`）、memory 8、iterator 3、utility 7 | 保留+单独政策（不计 std 面） | **D 政策（不计 std 面）** 共 23 行 | **口径不同**：audit 记 EXT 保留，分类记 D 不提供/不承诺；均不删源码，需契约统一（container 的 `value_compare` 另见 C19） |
| EXT：move 117、variadic 144、version 7、detail/atomic/chrono/type_traits 宏 | 保留（扩展/宏白名单） | move 121、variadic 159、detail 68、version 7 等 D 政策 | **标签不同**（D-扩展/D-宏白名单 vs EXT），均保留 |
| NA：`owner_before`（2）等 reference 漏采 | 非多余面 | A（已等价，reference 漏采） | ✓（结论一致） |
| **分类新增/与 audit 判定不同** | — | `cxx14::get`（2）D 内部 helper（audit 未列）；atomic `value_type/difference_type`（5）D vs audit NA；`priority_queue::value_compare`（1）D vs audit NA | **audit 需补/复核**（§7.4、§8 C19/C20） |

**对齐结论**：
1. extra-audit 的 **ADD 2 + 可执行 LEAK 37 + TEST 2** 与分类的“删除/迁移/降可见性”主体一一对应（约 39 行），**无遗漏删除候选**。
2. 口径差异集中在三类：① **扩展/内部契约名**（container 5 + memory 8 + iterator 3 + utility 7 = 23 行）audit 记 EXT“保留”，分类记 D“不提供/不承诺”；② **`nullptr_t`**（audit 保留待论证 vs 分类待 lead 改名/删除）；③ **`move_detail`/宏/detail 模块**（EXT/白名单 vs D-内部名/宏白名单），标签不同、动作都保留。
3. 分类与 audit 的 8 项差异见 §7.4，需 extra-audit owner 在 1.0.3 复核中确认。

### 7.4 与 extra-audit 的差异/缺口清单（8 项）

| # | 条目 | extra-audit | 分类（修正后） | 建议 |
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

编号 C1–C23；“涉及行”均为修正后 CSV 实测行数；证据指向分组 MD/契约/audit 的具体章节。**本节判定不因 F5 文档修正而变化**（F5 只是把明细数字对齐到已复审 PASS 的分类）。

### 8.1 跨组不一致 / A-B 双标注（5 项）

| # | 冲突 | 涉及行 | 两侧证据 | 建议 |
|---|---|---:|---|---|
| C1 | **`std::hash` 族 A/B/C/D 四口径**：functional A 35 / C 4；container A 2；smart_ptr A 3；typeindex A 2；bitset B 4；error C 1 / D 2（`hash<error_code>` 2 行 F3 转 D、`type_info::hash_code` 仍 C） | 53（A42/B4/C5/D2） | 分类 CSV；bitset.md §9.3（hash 值未规定→B）、functional.md（已提供→A）、error.md（宿主无实体→C；policy→D） | lead 统一“hash 专业化”政策：建议“已提供且只承诺 equal→same/hash<0>=0 者 A；`noexcept` 未表达不单独降 B；宿主无实体→C/D 分政策”；同步 bitset 契约 #52 |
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
| C17 | detail 宏：契约 `cxx14.md` §1#7/§7 B-8 宏残留登记为 **B**，分类 detail 68 行 **D-宏白名单**（另 feature-test 宏 19 行全 D） | 70（+19 宏政策） | meta.md §10-X5；audit §14.3 | 拆 `macro_whitelist`（门禁 B）与 `extension/internal`（公开面 D）两个属性，契约说明双属性 |
| C18 | `functional_contract`/`is_reference_wrapper`/`invoke`/result_of：契约 functional #27 B、#53 B；extra-audit EXT/TEST；分类 D | 6+ | meta.md §10-X1/X9；extra-audit §4.3 | 统一“内部契约面/扩展”登记，不计 std 兼容面；源码保留 |
| C19 | `priority_queue::value_compare`：契约 container-assoc #29 **A（标准成员类型）**；分类 **D（C++14 无、libstdc++ SGI 扩展）**；extra-audit **NA（标准成员）** | 1 | 三方相反；GCC 6.4 `stl_queue.h` 无该 typedef、host GCC11 有 | lead 依标准条文裁决；若为 LWG DR/标准成员→A（并补负向/正向）；否则 D 扩展 |

### 8.3 C++17 口径与超标准边界（3 项）

| # | 冲突 | 涉及行 | 两侧证据 | 建议 |
|---|---|---:|---|---|
| C8 | **C++17 口径**：atomic `value_type/difference_type` 分类 **D 5** vs 契约 A10/A15 **A（兼容成员）** vs extra-audit NA；`is_always_equal` 分类 **D 6** vs 契约 memory #16 **B**；`__cpp_lib_*` 分类 **D 19 / C 0** | 30 | runtime.md §7-10/§10；core.md §9.1b R1；audit §14.4 | 统一 1.0.3 硬口径（C++17+ 只能 C/D）；修订契约 A10/A15→D、#16→D；`__cpp_lib_*` 不定义 |
| C22 | **LWG 2441 定宽原子别名 8 行判 A**：DR 回溯 C++11/14（cppreference since C++11；GCC 6.4 未实现） vs lead C++17 硬口径的边界 | 8 | runtime.md §10（明确列为“唯一需说明的边界”）、extra-audit NA、audit §14.4 | lead 确认“DR 非 C++17 新设施”→维持 A；若判 C++17 才能移植→改 D 政策 |
| C23 | **`noexcept` 可观察性口径（C++14 消费档）**：bitset 12 行 A 与 core/runtime/meta 约 264 行同型判例；若按“C++14 档 `noexcept(expr)` 可观察”严格口径，这批 A 全部变 B | 12 + ~264 | bitset.md §9.2 T1；各分组 A 的 noexcept 表示差异行 | lead 明确“C++98 基线、C++14 档 noexcept 不作为 A/B 判据”或反之；若严格化则需整体重跑分类，费用大，建议维持现口径并在报告标注 |

### 8.4 与 extra-audit / 工具口径（2 项）

| # | 冲突 | 涉及 | 证据 | 建议 |
|---|---|---|---|---|
| C20 | **extra-audit 与分类的 target-only 差异 8 项**（§7.4）：`cxx14::get` 2 未列、`nullptr_t` 动作强度、atomic `value_type`、`value_compare`、smart_ptr 5 行、move_detail 标签、detail 宏标签、LWG2441 结论 | 见 §7.4 | extra-audit §4/§5/§7；分类 CSV | extra-audit owner 在 1.0.3 复核时补 8 项交叉引用；1.0.4 的公开面收缩以“分类∪audit”为准，避免审计遗漏 |
| C21 | **工具归一/抽取 artifact 与重复键可验证性**：core T1–T5 约 296 行 false mismatch；meta ~130 行 reference_only 误报；differences 75 重复键/253 重复行；runtime 3 组重复键仅 `ref_line` 可区分（char16/32） | 296+130+253 | core.md §9.3；meta.md §4.3；audit §1.2；本文 §2.4 | task-1 修 `api_surface_diff.py`（noexcept 空白归一、模板形参归一、约束归一、配对策略、内部符号过滤）；抽取器补 `using` 类模板/内部链接 const/宏值；对账脚本键加 `ref_line`，并在 1.0.3 tag 前重跑 diff 以收敛数字 |

### 8.5 裁决优先级（建议）

| 优先级 | 项目 | 理由 |
|---|---|---|
| **P0（阻塞 1.0.4 范围/分类有效性）** | C4、C5、C14、C15、C8 | 决定 1.0.4 A 实现是 25（C14/C15 都收紧）、37（仅 C14 收紧）、90（仅 C15 收紧）还是 102（都保留）；决定 `nullptr_t` 改名还是修契约；C++17 口径决定 30 行类归属 |
| **P0（阻塞 1.0.5 与契约可信度）** | C6、C7、C9、C10、C11、C12、C13、C16、C17、C18、C19 | 契约与分类矛盾 13 项，1.0.5 的“边界登记”依赖这些措辞 |
| **P1（跨组一致性）** | C1、C2、C3、C23 | 同族设施口径统一；C23 若严格化会改 ~276 行，建议先定“noexcept 不作 A/B 判据” |
| **P1（审计闭合）** | C20、C21、C22 | extra-audit 补 8 项；工具修复后可重跑；LWG2441 需 lead 书面确认 |
| **P2（流程）** | 各分组 MD 的少量内部算术误差（runtime.md 正文（未同步附录）的 86/70 vs 模块 87/71 等；summary 已在本版修正） | 不影响 CSV 计数与闭合，但复核后需做正文/附录同步 |

---

## 9. 无超标准强制扫描（A/B 行不得含 C++17+）

### 9.1 方法与阈值

- 扫描对象：**3052 条 A/B 行**（A 1472 + B 1580；修正后 B −1）。
- 名称清单（C++17/20/23 已知公开名或语言设施关键词）：`optional, any, variant, string_view, filesystem, apply, invoke, not_fn, weak_from_this, shared_mutex, byte, as_const, launder, void_t, is_invocable(_r), invoke_result, is_aggregate, bool_constant, conjunction, disjunction, negation, is_always_equal, is_nothrow_swappable, is_swappable, gcd, lcm, clamp, hypot, scoped_lock, uncaught_exceptions, to_chars, from_chars, sample, reduce, transform_reduce, (exclusive|inclusive)_scan, for_each_n, atomic_ref, jthread, stop_token, source_location, format, span, ranges, endian, bit_cast, remove_cvref, is_bounded_array, is_unbounded_array, is_scoped_enum, unreachable, move_only_function, bind_front, contains, erase_if, starts_with, ends_with, polymorphic_allocator, memory_resource, char8_t, 结构化绑定/if constexpr/[[nodiscard]]` 等。
- 扫描域：`qualname`（真 API 名）+ `reference_declaration`/`target_declaration`（声明正文）+ `standard_ref`；另单独检查 `__cpp_lib_*` 宏与 `invoke`、`result_of`。
- 判定：命中后逐条人工排除“注释词/形参名/宿主宏/DR 回溯/C++14 扩展在参考头中的残留”。

### 9.2 结果

- **A/B 行中真实 C++17+ 公开设施：0 行**。
- `__cpp_lib_*` 宏 **19 行：D 19 / C 0 / A 0 / B 0**（“宏不定义 = 政策 D”口径已统一；F3 修正前为 D14/C5）。
- C++17 相关设施全部落 C/D：atomic `value_type/difference_type` D 5、`is_always_equal` D 6、`invoke`（C++17 名，扩展政策）D 1、`result_of`（C++11 已废弃）D 3+C 1、`__cpp_lib_*` D 19。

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

### 10.1 task-12/复审重点（当前状态）

1. **闭合复算**：已用 `ref_line` 增强键完成，4001/4001 PASS（audit §1.2/§14.2）；后续如再改 CSV 需重跑。
2. **分层抽样**：A 每组按模块/差异类型分层抽 ≥10%；1.0.4 的 102 行、B 的可升级 3 行、C 负向 2 行、D target-only 26 行 1.0.4 清理项为必查。
3. **C++17 扫描**：已独立复核 PASS（audit §14.4、本文 §9）；重点 S3/S5。
4. **冲突裁决消费**：§8 的 23 项逐项标注 lead 裁决结果后再冻结 1.0.3 分类；未裁决项在报告中显式保留“待裁决”，不得静默按分类执行。
5. **文档一致性**：F5-a…F5-m 已全部对齐（本版，§11.4）；剩余仅 F5-1（`std::bit_not` 行 evidence 文本）属 CSV 文本注记，建议 1.0.4 实现时同步修正。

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
- 分组 MD（runtime.md/meta-extensions.md）正文仍保留修正前数字，仅追加了“复核修正”附录；建议 1.0.3 tag 前把正文数字同步或显式标注“以附录为准”。

---

## 11. 复核修正历史与 F5 对齐记录（保留原 FAIL/复审引用）

### 11.1 原分类与 task-12 独立复核 FAIL

- 原分类（task-9/10/11/15）：A/B/C/D = **1472 / 1581 / 309 / 639** = 4001；A 实现 100（core 23 / runtime 77 / meta 0 / bitset 0）。
- task-12 独立复核（`classification-audit.md` §11.1）：覆盖闭合 **PASS**，但分类正确性 **FAIL（tag 不得打）**，列出 15 行须修正：
  - **F1（阻塞）**：`std::bit_not` 被标 A“已提供/无动作”，实际 `grep bit_not include/` 0 命中、编译失败；5 行涉及（row 4/92 由“已提供 A”改为 **A-impl**；row 53/140/176 明确“不声称已提供”，仍 C）。
  - **F2（一致性）**：concurrency `cxx14::detail` 内部命名空间 **B→D**（1 行）。
  - **F3（一致性）**：12 行 C→D（`std::operator<<(thread::id)` 1、`std::bad_array_new_length` 4、`std::hash<error_code>` 2、`__cpp_lib_*` 5），理由为“C++98 可实现但项目政策不提供/不定义宏”，不满足 C 的硬口径。

### 11.2 修正落地（commit `c4d7c493`，15 行）

- 类字母变化恰 13 行：F2 1 行 B→D + F3 12 行 C→D；其余 6 行仅 reason/action/evidence 文本更新（F1 5 行 + `__cpp_lib_result_of_sfinae` 1 行）。
- 修正后分类：**A 1472 / B 1580 / C 297 / D 652 = 4001**；A 实现 **102**（core 23 / runtime 77 / **meta 2** / bitset 0），A 无动作 **1370**。
- 提交说明：`runtime.csv`/`meta-extensions.csv` 同时由 CRLF 归一为 LF，`git diff` 显示整文件重写；行级解析确认内容变化仅 19 行（复审 §14.3）。

### 11.3 修正后复审（commit `9e39589b`，`classification-audit.md` §14）PASS + F5 遗留

- 复审 §14.6：覆盖闭合 PASS、修正落地 PASS、同类反例扫描 PASS、C++17+ PASS、计数 PASS（A1472/B1580/C297/D652；A 实现 102/无动作 1370）。
- 唯一未完成项：**F5 文档一致性**——`classification-summary.md` 当时只改了总计数，分组/分模块明细仍为修正前数字（§14.5 列 F5-a…F5-m），属 tag 前“重生成 summary”的残留。

### 11.4 task-17：F5-a…F5-m 逐项对齐（本版完成）

| F5 | 位置 | 修正前（陈旧） | 本版值（修正后） | 状态 |
|---|---|---|---|---|
| F5-a | §0 分组类合计 | runtime 438/504/141/119、meta 326/219/70/441 | runtime 438/503/134/127、meta 326/219/65/446 | ✅ |
| F5-b | §0/§3.4/§6.2 target_only 构成 | B1064 / D434 | B1063 / D435 | ✅ |
| F5-c | §2.1 组行 | 438+504+141+119=1202；326+219+70+441=1056 | 438+503+134+127=1202；326+219+65+446=1056 | ✅ |
| F5-d | §3.1/§3.2 | runtime 438/504/141/119 | runtime 438/503/134/127 | ✅ |
| F5-e | §3.3 模块表 | concurrency 114/234/9/9；error 90/87/9/6；functional 200/130/41/64；type_traits 123/77/29/22 | concurrency 114/233/8/11；error 90/87/3/12；functional 200/130/40/65；type_traits 123/77/25/26 | ✅ |
| F5-f | §3.4 | reference_only C254/D193；target_only B1064/D434 | C242/D205；B1063/D435 | ✅ |
| F5-g | §4.1/§4.3 | meta 326/0/326 | meta 326/2/324 | ✅ |
| F5-h | §5.1 | runtime B 504、concurrency 234 | runtime B 503、concurrency 233 | ✅ |
| F5-i | §6.1 表（行和 309） | concurrency C 9、error C 9、functional C 41、type_traits C 29 | 8 / 3 / 40 / 25，合计 **297** | ✅ |
| F5-j | §6.1 负向用例缺口 | 含已转 D 的 `bad_array_new_length` 4 | 缺口剩 `get_new_handler` 1 + `type_info::hash_code` 1 = **2** | ✅ |
| F5-k | §6.2 表（行和 639） | runtime D 119（concurrency 9、error 6）；meta D 441（functional 64、type_traits 22） | runtime D 127（concurrency 11、error 12）；meta D 446（functional 65、type_traits 26），合计 **652** | ✅ |
| F5-l | §7.3 L12 `cxx14::detail` | “未计 D（按正常内部名处理）” | **D 1**（内部命名空间不属公开面，与 F2 一致） | ✅ |
| F5-m | §8.1 C1 hash 族 error | error hash 族 C 3 | error C 1（`type_info::hash_code`）+ D 2（`hash<error_code>`） | ✅ |

**剩余不一致数：0**（F5-a…F5-m 全部清零）。唯一残留为 **F5-1**：`std::bit_not` row 4/92 的 `evidence` 文本仍引用旧探针（`probe_func3.cpp`，实际未覆盖 bit_not），属 CSV 证据文本注记；按任务边界（不改 CSV）保留并在 §4.2/§10.1 记录，建议 1.0.4 实现 bit_not 时修正。

### 11.5 对 1.0.4/1.0.5 输入的影响

- 1.0.4 A 实现输入：**102 行**（A-1~A-6），其中必做 25（core 23 + meta bit_not 2）、条件 77（runtime error 65 + concurrency 12）。
- 1.0.5 B 输入：**1580 行**（边界登记/复核），可升级候选 2 项 3 行。
- C/D 政策：C 297（不提供+负向）、D 652（废弃/内部名/C++17/扩展政策；含 1.0.4 附带清理 26 行）。
- 分类门禁：复审 §14.6 **PASS**，F5 已闭合；tag 前是否仍需处理 F5-1 的 evidence 文本由 lead 决定。

---

## 附录 A. 复现命令

```bash
cd /home/wpx/桌面/tmp/cxx14-worktrees/103-summary

# 1) 输入指纹（应与 §1.2 / 复审 §14.1 一致）
sha256sum docs/API分析/api-surface/diff/differences.csv \
          docs/API分析/api-surface/classification/{core,runtime,meta-extensions,bitset}.csv

# 2) 类计数（期望：A1472/B1580/C297/D652；分组见 §3.2）
python3 - <<'PY'
import csv, collections
base='docs/API分析/api-surface'
groups={'core':['algorithm','container','iterator','memory','tuple','utility','cstddef','cstdint','typeindex'],
        'runtime':['atomic','chrono','concurrency','error','smart_ptr'],
        'meta-extensions':['type_traits','functional','move','variadic','detail','version'],
        'bitset':['bitset']}
tot=collections.Counter()
for g in groups:
    rows=list(csv.DictReader(open(f'{base}/classification/{g}.csv',encoding='utf-8')))
    c=collections.Counter(r['class'] for r in rows); tot.update(c)
    print(g,len(rows),dict(c),'sum',sum(c.values()))
print('TOTAL',dict(tot),sum(tot.values()))
PY

# 3) 闭合多重集（缺失/多余应为 0）
python3 - <<'PY'
import csv, collections
base='docs/API分析/api-surface'
diff=list(csv.DictReader(open(base+'/diff/differences.csv',encoding='utf-8')))
groups={'core':['algorithm','container','iterator','memory','tuple','utility','cstddef','cstdint','typeindex'],
        'runtime':['atomic','chrono','concurrency','error','smart_ptr'],
        'meta-extensions':['type_traits','functional','move','variadic','detail','version'],
        'bitset':['bitset']}
def key(r):
    ref=r.get('ref_declaration', r.get('reference_declaration','')) or ''
    tgt=r.get('tgt_declaration', r.get('target_declaration','')) or ''
    return (r['diff_type'],r['module'],r['kind'],r['qualname'],ref,tgt)
for g,mods in groups.items():
    rows=list(csv.DictReader(open(f'{base}/classification/{g}.csv',encoding='utf-8')))
    exp=collections.Counter(key(r) for r in diff if r['module'] in mods)
    got=collections.Counter(key(r) for r in rows)
    print(g,'missing',sum((exp-got).values()),'extra',sum((got-exp).values()),'rows',len(rows))
PY

# 4) 1.0.4 A 实现项（期望 102；core 23 = 22+1 人工计）
python3 - <<'PY'
import csv, re
base='docs/API分析/api-surface'
n=0
for g in ['core','runtime','meta-extensions','bitset']:
    for r in csv.DictReader(open(f'{base}/classification/{g}.csv',encoding='utf-8')):
        if r['class']!='A': continue
        a=r.get('action','')
        if re.search(r'1\.0\.4',a) and not re.search(r'无需|无动作|保留',a):
            n+=1; print(g,r['module'],r['qualname'],'|',a[:50])
print('A-impl (action 语义) =',n,'；core 另 +1 kind_mismatch = 23；合计 102')
PY
```

## 附录 B. 术语与判定边界

| 术语 | 含义 |
|---|---|
| 已等价 A | target 已提供同语义实体/表示差异/抽取漏采；无源码动作 |
| 1.0.4 A | 缺面但 C++98 可诚实实现；必须补源码+契约+测试（含 F1 修正后的 `std::bit_not` 2 行） |
| B 边界 | 已提供但存在可观察差异（定长上限、tag 载体、enum/安全 bool 模拟、alias-template 类型身份、平台 ABI）；1.0.5 登记+测试 |
| C 不提供 | C++98 语言层不可诚实模拟（initializer_list 语法、alias template、变参解包、右值引用、`decltype`、`nullptr_t`、`char16_t`、UDL、线程退出钩子等）；负向用例锁定 |
| D 政策 | 废弃/移除、C++17+、SD-6 宏、内部名/内部契约、扩展模块/载体名、C++98 可实现但项目不提供；保留源码但不计 std C++14 兼容面，或删除/改名/移 detail |
| artifact | 因抽取/归一/配对口径产生的伪差异，不代表库实现差异；应修工具而非改源码 |
| F5 / F5-1 | 复审 §14.5 的文档一致性发现（本版已清零）与残留的 CSV evidence 文本注记（不在本任务范围） |

---

## 附录 C：1.0.5 B 处置后的口径（task-7，2026-12-15）

> 本附录为**追加**内容，不改变正文 §0–§11 的 1.0.3 历史口径与结论；1.0.3 冻结分类 CSV、`diff/differences.csv` 均未改动（sha256 见正文 §1.2）。
> 详见 `classification-1.0.5.md`（1.0.5 总口径 + 10 行升级依据）与 `b-actions/closure.md`（1580 行处置闭合校验）。

| 项 | 1.0.3（正文口径，冻结） | 1.0.5（B 处置后） | 变化 |
|---|---:|---:|---:|
| A 语义等价 | 1472 | **1482** | +10（原 B 行升级） |
| B 可复现边界 | 1580 | **1570** | −10 |
| C 不可模拟/不提供 | 297 | **297** | 0 |
| D 废弃/政策不提供 | 652 | **652** | 0 |
| 合计 | 4001 | **4001** | 0（口径不变） |

- **处置闭合**：1.0.3 B 1580 行在 `b-actions/{core,runtime,meta-extensions}.csv` 中逐行有 disposition；归一化后 **upgrade-A 10 / keep-B 1570**（core 5/847〔含 fix 37 仍 B〕、runtime 1/502、meta+bitset 4/221）。行级映射 1580/1580、重复 0、遗漏 0 → PASS（复算方法见 `b-actions/closure.md`）。
- **10 行升级**：algorithm `min`/`max` 两值 4、memory `cxx14::default_delete` 1、error `is_error_condition_enum` 1、bitset `hash<bitset>` 4；均为 1.0.3 reason 已注明语义等价/表示差异/模块归属，或 1.0.5 补等价实现（error trait +12 行）。同族 `minmax` 两值、bitset `to_ullong`/64 位构造等仍保留 B，未把近似并入 A。
- **1.0.4 A**：A 实现 102（65 C++98 inherited + 37 C++14 delta）未改；1.0.5 不新增 A 实现。
- **门禁**：tools pytest 1309、覆盖率 100%；全量 ctest 255/255；公开接口覆盖率 17 模块 100%；install/API/契约门禁 PASS（证据见 `docs/1.0.5报告.md`）。
- B 行边界、测试与契约锚点维持各组 `b-actions/*.md` 的登记；本附录不重述逐行明细。
