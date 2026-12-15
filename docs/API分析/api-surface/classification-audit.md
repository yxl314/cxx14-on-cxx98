# 1.0.3 A/B/C/D 分类独立复核（task-12 / tag 前强制门禁）

> 任务：task-12「1.0.3 A/B/C/D 分类独立复核」· 分支 `feat/103-class-audit`（基于 `main@9ff401e2`）。
> 输入：`diff/differences.csv`（4001 数据行）、`diff/summary.md`、`classification/{core,runtime,meta-extensions,bitset}.csv`、`classification-summary.md`、`extra-audit.md`、`docs/test-contract/`、`include/`、`third_party/gcc-6.4/`。
> 产物：仅本文件；**未改动**任何分类 CSV/MD、源码、测试、契约（复核脚本与编译探针均在 worktree 外 `/home/wpx/桌面/tmp/` 临时执行，不入库）。
> 日期：2026-12-15。执行者：class-auditor（未参与 task-3/9/10/11 任何分类工作）。
> **独立性声明**：本复核不采信 `classification-summary.md`、各分组 MD、`extra-audit.md` 中的任何结论性数字或判定；所有计数均由 `differences.csv` 与四份分类 CSV 重新计算，所有 A「已提供」类主张均用源码检索或 `g++ -std=c++98` 编译探针独立验证。

---

## 0. 结论速览

| 项 | 结果 |
|---|---|
| **覆盖闭合**（4001 行多重集双向、模块×diff_type、类计数、重复键） | **PASS**（缺失 0 / 多余 0 / 未分类 0 / 未知类 0；A+B+C+D=4001；21 模块×5 diff_type 与 diff summary 逐项相等） |
| **A/B/C/D 分类正确性** | **FAIL**（1 类硬错误 2 行 + 3 行证据文本错误；1 行 B/D 错标；12 行 C/D 口径错标，合计 15 行 CSV 需修正） |
| **C++17+ 超标准扫描** | **PASS**（A/B 行中真实 C++17+ 设施 0 行；1 项 target 公开面观测见 §9.4，不改变判定） |
| **整体结论** | **FAIL — 1.0.3 tag 不得打**；须先修正 §6 的 15 行分类 CSV 并复审，其中 F1 会造成 1.0.4/1.0.5 范围输入失真，为阻塞项 |

> 未发现的问题（明确写出，便于对账）：闭合无缺失/重复/未分类；A「1.0.4 实现项 100 行」数量与批次成立且经编译探针确认确实缺面；C++17+ 未渗入 A/B；extra-audit 41 行动作项在分类中全部可定位。

---

## 1. 复核方法与独立键定义

### 1.1 输入指纹（sha256 前 16 位，保证可复现）

| 文件 | sha256[:16] |
|---|---|
| `diff/differences.csv` | `10b52abfc3cae722` |
| `classification/core.csv` | `e48b51cfe6852df5` |
| `classification/runtime.csv` | `7039051ffa8d0215` |
| `classification/meta-extensions.csv` | `1107ef1200f309db` |
| `classification/bitset.csv` | `58b6bbfcb9cde206` |
| `diff/summary.md` | `19dc4312e7e8585c` |
| `classification-summary.md` | `8963d46641c125d6` |
| `extra-audit.md` | `ccb44a4e3d46f9f9` |

### 1.2 独立键（不假设四份 CSV 列名一致）

四份分类 CSV 列名不同（core/runtime/bitset 为 `reference_declaration`/`target_declaration`；differences.csv 为 `ref_declaration`/`tgt_declaration`；meta 另有 `row_id`，core/runtime 另有 `ref_source`/`tgt_source`）。本复核定义的键：

- **基础键 base5** = `(diff_type, module, kind, qualname, reference_declaration, target_declaration)`（differences 侧同名字段改名后比较）。
- **精化键**：
  - `meta-extensions`：`row_id` 恰为「differences.csv 中 meta 6 模块子序列的 1-based 行号」（已逐行验证 1056/1056 完全对应），直接定位唯一 diff 行；
  - `core`/`runtime`/`bitset`：从 `ref_source`/`tgt_source`（形如 `path:line`）解析 `(file,line)`，要求与 differences 的 `ref_source_file:ref_line`/`tgt_source_file:tgt_line` 一致；
  - 双向**二分图匹配**：每条分类行必须匹配到一条**未被占用**的 diff 行（同一 base5 重复组内按行号消歧）。
- 结果：`core 1725/1725、runtime 1202/1202、meta 1056/1056、bitset 18/18` 全部匹配成功，`fail=0`，即每条 diff 行恰好被分类一次（无双重计数），分类行无凭空行。
- 该精化键解决了 `classification-summary.md §2.4` 指出的「runtime 3 组重复键仅 ref_line 可区分 char16/32」问题；复核确认这 3 组（`std::atomic::operator=` 17+17 行、`using_declaration` 2 行）的 C 行 ref_source 行号 750/769 正落在 `third_party/gcc-6.4/include/c++/6/atomic:744-775` 的 `atomic<char16_t>`/`atomic<char32_t>` 显式特化内，A/D 行落在其它整型特化，**行级归属正确**。

### 1.3 校验项

1. 逐行多重集双向核对（§2）；
2. 模块×diff_type、diff_type、module 三维计数与 `diff/summary.md` 逐项对照（§2.2）；
3. 类值域检查（只允许 A/B/C/D，不允许空/未知/大小写异形）；
4. 重复键统计与镜像检查（§2.4）；
5. A/B/C/D 判定复核（§4–§6）：A 100 实现项逐批编译探针；A「已提供」类主张按叶子符号检索 + 探针；B 边界理由、C 语言不可模拟理由、D 政策理由全文检查；发现的反例逐行给出；
6. 23 项冲突/裁决项复算（§7）；extra-audit 41 项动作交叉（§8）；
7. 独立 C++17+ 扫描（§9）；
8. 21 模块分层抽样（§10）。

---

## 2. 覆盖闭合计数（独立复算）

### 2.1 分组闭合表

| 分组 | 分类 CSV 行 | differences 应覆盖 | base5 缺失 | base5 多余 | 未分类/未知类 | A | B | C | D | 闭合 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---:|
| core | 1725 | 1725 | 0 | 0 | 0 | 696 | 852 | 98 | 79 | **PASS** |
| runtime | 1202 | 1202 | 0 | 0 | 0 | 438 | 504 | 141 | 119 | **PASS** |
| meta-extensions | 1056 | 1056 | 0 | 0 | 0 | 326 | 219 | 70 | 441 | **PASS** |
| bitset | 18 | 18 | 0 | 0 | 0 | 12 | 6 | 0 | 0 | **PASS** |
| **合计** | **4001** | **4001** | **0** | **0** | **0** | **1472** | **1581** | **309** | **639** | **PASS** |

- 行级二分图匹配：4001/4001 成功，无「同一 diff 行被两次分类」、无「分类行无对应 diff 行」。
- 四组模块集合两两不交、并集 = differences.csv 的全部 21 个 module；无越界模块、无无主模块。

### 2.2 模块 × diff_type（与 `diff/summary.md` 逐项相等）

对 21 个模块的 5 个 diff_type（`reference_only/target_only/signature_mismatch/kind_mismatch/module_mismatch`）逐格比较：**21×5 = 105 格全部相等**（缺失 0、多余 0）。合计：

| diff_type | reference_only | target_only | signature_mismatch | kind_mismatch | module_mismatch | 合计 |
|---|---:|---:|---:|---:|---:|---:|
| 行数 | 1330 | 1733 | 876 | 55 | 7 | **4001** |

与 `diff/summary.md` 行 10–19 完全一致；分类 CSV 侧按 (module, diff_type) 复算同样逐格相等（分组×差异类型：core 468/701/528/26/2、runtime 569/403/205/25/0、meta 293/629/125/4/5、bitset 0/0/18/0/0，与 `classification-summary.md §2.3` 声称值一致，且为独立复算所得）。

### 2.3 类分布（独立复算，非转抄）

| 维度 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| 全库 | **1472** | **1581** | **309** | **639** | **4001** |
| core | 696 | 852 | 98 | 79 | 1725 |
| runtime | 438 | 504 | 141 | 119 | 1202 |
| meta-extensions | 326 | 219 | 70 | 441 | 1056 |
| bitset | 12 | 6 | 0 | 0 | 18 |

diff_type × class（独立复算）：reference_only A634/B249/C254/D193；target_only A235/B1064/C0/D434；signature_mismatch A575/B240/C53/D8；kind_mismatch A25/B28/C2/D0；module_mismatch A3/B0/C0/D4。与 `classification-summary.md §3.4` 声称值一致。target_only 中 C=0、D=434 均复核成立。

### 2.4 模块 × 类（21 模块，独立复算）

| module | A | B | C | D | 合计 | | module | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|---|---|---:|---:|---:|---:|---:|
| algorithm | 112 | 9 | 6 | 5 | 132 | | memory | 99 | 2 | 2 | 25 | 128 |
| atomic | 106 | 98 | 97 | 72 | 373 | | move | 3 | 12 | 0 | 121 | 136 |
| bitset | 12 | 6 | 0 | 0 | 18 | | smart_ptr | 44 | 71 | 12 | 30 | 157 |
| chrono | 84 | 14 | 14 | 2 | 114 | | tuple | 28 | 193 | 30 | 2 | 253 |
| concurrency | 114 | 234 | 9 | 9 | 366 | | type_traits | 123 | 77 | 29 | 22 | 251 |
| container | 264 | 631 | 57 | 25 | 977 | | typeindex | 9 | 0 | 0 | 0 | 9 |
| cstddef | 6 | 0 | 0 | 0 | 6 | | utility | 21 | 14 | 1 | 10 | 46 |
| cstdint | 85 | 0 | 0 | 0 | 85 | | variadic | 0 | 0 | 0 | 159 | 159 |
| detail | 0 | 0 | 0 | 68 | 68 | | version | 0 | 0 | 0 | 7 | 7 |
| error | 90 | 87 | 9 | 6 | 192 | | **合计** | **1472** | **1581** | **309** | **639** | **4001** |

与 `classification-summary.md §3.3` 声称值逐模块一致（独立复算）。各模块行数均等于 differences.csv 中该模块行数。

### 2.5 重复键（与 summary 声称值核对）

- differences.csv：**75 个重复 base5 键 / 253 行额外重复**（重复组共 328 行）；按组：core 19 键/19 行、runtime 27 键/122 行、meta 29 键/112 行、bitset 0。分类 CSV 的重复结构与差异行**完全镜像**（同键同多重度，且经行号精化键一一对应）→ 不是人为重复。
- 同 base5 键内出现混合类的组：全库共 **97 组**（A/B 48、B/C 10、A/B/C 7、A/C 16、A/D 6、C/D 5 等）；其中 runtime 3 组为 `std::atomic::operator=` 的 char16/char32 特化行 C vs 其它整型 A/D（见 §1.2）；其余 94 组经审查均为**不同重载/不同差异行**（如 `std::min` 两值 B 与 initializer_list C、`std::get` 左值 A 与右值 tag B），非同一行双标。

**结论：闭合 PASS，无缺失/重复/未分类/未知类，A+B+C+D=4001，模块与 diff_type 网格精确对齐。**

---

## 3. A/B/C/D 分布复核

全库 A 1472 / B 1581 / C 309 / D 639 与 `classification-summary.md §3.1` 声称值一致，且本次为独立复算。但「分类正确性」存在 §6 错误，若按 §6 修正，全库分布变为（两种 F1 处置口径）：

| 口径 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| 现状 CSV | 1472 | 1581 | 309 | 639 | 4001 |
| 修正后（F1 判 D，推荐；F2/F3 同改） | 1470 | 1580 | 297 | 654 | 4001 |
| 修正后（F1 判 A-impl，其余同改） | 1472 | 1580 | 297 | 641 | 4001 |

---

## 4. A 类复核

### 4.1 「1.0.4 实现项 100 行」逐批验证（编译探针，确认「真需要实现」）

按分类 CSV 的 action 语义复算，A 实现项恰为 **100 行**：core/container 23、runtime/error 65、runtime/concurrency 12（meta 0、bitset 0；bitset 的 12 条 A 行 action 为「1.0.4 无需改」，不计入）。对每批独立写 `g++ -std=c++98 -I include -fsyntax-only` 探针：

| 批次 | 行数 | 探针内容（摘要） | 结果 |
|---|---:|---|---|
| container：allocator-extended 构造 | 19 | `unordered_map/set/multimap/multiset(n,alloc)`、`(n,hasher,alloc)`、`map/multimap(first,last,alloc)`、`queue/stack(pq)(alloc)`、`(seq,alloc)`、`(copy,alloc)` 逐一实例化 | **全部失败**（`no matching function for call`；候选列表显示无 alloc 形参重载）→ 确为缺面，需实现 |
| container：`uses_allocator<queue/stack/priority_queue>` | 3 | `uses_allocator<...,allocator<int>>::value` 静态断言 | **value=false** → 需实现 |
| container：priority_queue kind_mismatch | 1 | `priority_queue(alloc)` | 失败 → 需实现（同 A-1） |
| error：std 异常层级/辅助名 alias | 65 | `cxx14::bad_alloc / logic_error / runtime_error / bad_cast / bad_typeid / type_info / nothrow / new_handler / domain_error / out_of_range` 等 | **全部失败**（`bad_alloc is not a member of cxx14` 等）→ 确为缺面；但**是否属 error 模块承诺面**仍是 C14 待 lead 裁决项，分类已标注「条件」 |
| concurrency：promise/packaged_task allocator 构造 + uses_allocator | 12 | `promise(allocator_arg,alloc)`、`promise(allocator_arg,alloc,promise&&)`、`packaged_task(allocator_arg,alloc,fn)`、`uses_allocator<promise,...>` | **全部失败/ value=false**（`packaged_task` 基础构造可用，alloc 构造无匹配）→ 确为缺面；契约未登记（C15 待裁决） |

A-impl 行与 `classification-summary.md §4.2` 的 5 批（A-1 19 / A-2 3 / A-3 1 / A-4 65 / A-5 12）逐批吻合，**数量 100 成立**。C++98 可诚实实现性：container/adaptor 与 concurrency 条目均为**非变参固定签名**（SFINAE 约束可用默认函数实参表达），error 条目为宿主 C++98 `std` 已有实体的 `using` 别名；均不依赖 C++11 语言设施 → A 而非 C，判定成立（scope 条件见 C14/C15）。

### 4.2 A「已等价/无动作」主张抽验（重点：假「已提供」）

对 A 行中 `diff_type=reference_only` 且非实现项、namepath 不在 target.csv 的 **374 行**（272 个 (module,qualname)）做两类核验：

1. 叶子符号在 `include/**` 的独立检索：仅 3 个 qualname 完全零命中：`WINT_MAX`、`WINT_MIN`、`std::bit_not`；
   - `WINT_MAX/WINT_MIN`：宿主 `<stdint.h>` 宏经 `cxx14/cstdint.hpp` 透传；探针 `#include <cxx14/cstdint.hpp>` + `-std=c++98` 编译通过 → A「已提供」成立（target.csv 漏采）。
   - `std::bit_not`：**不成立 → 见 §6 F1（硬错误）**。
2. 其余 371 行抽查（atomic 析构/隐式成员、memory allocator_traits 成员、functional 函数对象、tuple/pair 基础形态、algorithm 公开形态、concurrency `= delete` 封印等）：reason 均为「reference 抽取口径/表示差异/隐式成员/宿主实体 using」且能在源码或宿主实体找到对应，A 成立；典型抽样见 §10。

A `target_only` 235 行中，namepath 不在 reference 的 76 行逐项复核：LWG 2441 定宽原子别名 8、`exception_ptr` 家族函数 2、`allocator_arg/allocator_arg_t` 2、`owner_before` 2、iterator 继承 typedef 37、function 显式析构 9、`add_lvalue_reference/remove_pointer::type` 10、`less` 三 typedef 3 等，均为标准/DR 要求或 reference 漏采，A 成立；无 C++17+ 设施被当作 A（详见 §9）。

A `signature_mismatch` 575 行抽样复核：mismatch_fields 含 return_type 的 98 行逐行审查，均为**模板形参命名**（`_FIter`↔`_ForwardIterator` 等）或 C++98 显式返回类型拼写，规范化后签名同一（如 `std::adjacent_find`、`std::for_each`、`std::merge`、`std::partition_copy`），A 成立；另有「输入迭代器约束以 SFINAE 近似表达」类 A 行（约 17 行）在 action 中自述「非法实参诊断不同属已登记边界」，措辞上接近 B 边界，建议契约补注（§6 F4-4，不改变类）。

---

## 5. B/C/D 复核

### 5.1 C 类（309 行）

全部 C 行的 reason/action 均含「语言不可模拟/不提供」类理由（initializer_list、alias template、变参、右值引用、decltype、nullptr_t、char16/32、UDL、线程退出钩子、原子单序政策等），逐模块统计成立。但「C 必须是 C++98 不可诚实模拟」这一硬口径有 **12 行不成立**（实为「本库政策不提供/不自定义冒充/不定义宏」）→ 见 §6 F3（C→D）。

C 类负向用例缺口（分类自称 6 行）与 summary 一致；C 中 target_only=0 复核成立。

### 5.2 B 类（1581 行）

- B 行中 1572 行 reason/action 明确写出可复现边界（定长 0~8 元上限、tag/rvalue 载体、`enum class`/安全 bool 模拟、alias-template 类型身份、平台 ABI、运行期 allocator 相等性等）；
- 9 行缺少边界表述：8 行为 chrono `CXX14_*` 能力宏（契约按「B 类宏白名单」登记，属宏门禁 B 与公开面 D 的双属性问题，C17 已登记）+ 1 行为 `cxx14::detail` 内部命名空间（**B/D 错标 → §6 F2**）；
- 51 行 reason/action 含「不提供/无法」：逐条审查均为**族级边界**（如 `min/max` 两值行 B 因同族 initializer_list 形态 C；关联容器透明查找 B 因 SFINAE 近似），不是「未提供却标 B」，但属「族级判 B」的保守口径，建议契约写明（§6 F4-2/F4-3）。

B 的 `target_only` 1064 行主体为定长展开载体（container 600、concurrency 328、functional 136 等），与「已提供近似形态」一致。

### 5.3 D 类（639 行）

- 638 行 reason/action 含废弃/移除/C++17+/内部名/宏/扩展政策关键词；唯一无关键词的 `cxx14::string` 为 extra-audit A2「删除 std 名注入」，D 正确；
- D 中 target_only 434 行；action 含 1.0.4 清理动作 **26 行**（atomic 11、concurrency 8、smart_ptr 5、chrono 1、error 1）复核与 summary 一致；
- D 内包含一批 **C++14 标准但 C++17 已废弃/移除** 的设施（`auto_ptr`、`std::iterator`、`raw_storage_iterator`、`random_shuffle`、`get_temporary_buffer`、`uncaught_exception`、`unary_negate/binary_negate/mem_fun/not1/not2` 等）：这是本库「C++17 移除即不模拟」的**政策选择**，符合 D 的「废弃/政策」定义，不算错误；但应在 1.0.3 报告中显式注明「C++14 参考面仍标准、本库按政策不提供」，避免被误读为标准缺口。

---

## 6. 错误 / 修正清单（逐条可执行）

> 编号 F = finding。严重度：**阻塞** = 影响分类结论/1.0.4 范围，须修正后复审；**一致性** = 类字母/口径错误，须同批修正但不改变实现计划；**注记** = 建议文档完善，不阻塞。
> 行号 `differences.csv:N` 为数据行号（不含表头），可直接定位；分类 CSV 定位：meta 用 row_id，其它用 (module, diff_type, kind, qualname)。

### 6.1 F1【阻塞】`std::bit_not` 被标 A「已提供/无动作」，实际完全未实现

| # | 分类行定位 | differences.csv | 当前 class | 建议 class | 证据/理由 |
|---|---|---|---:|---|---|
| F1-a | `meta-extensions` row_id **4**：functional / reference_only / class_template / `std::bit_not` | :748 | **A** | **D**（推荐；与 `binary_negate`/`unary_negate`/`not1` 等同为「C++14 已弃用、C++17 移除」的 D 政策一致）或 A-impl（若 lead 决定保留 C++14 弃用设施） | reason 称「经 `using detail::container::bit_not;` 公开（probe 实测 `cxx14::bit_not<int>` 可用）」**不实**：`include/` 全文无 `bit_not`（仅 `bit_and/bit_or/bit_xor`，`detail/container/functional.hpp:325-327`）；对 `#include <cxx14/functional/functional.hpp>` 的 `cxx14::bit_not<int>` 编译失败（`'bit_not' is not a member of 'cxx14'`）；所引 `probe_func3.cpp` 实际只测 `bit_and<int>`，未测 `bit_not` |
| F1-b | `meta-extensions` row_id **92**：functional / reference_only / member_function / `std::bit_not::operator()` | :836 | **A** | **D**（同上）或 A-impl | 同上：`bit_not` 不存在，其成员行不可能「已提供」 |
| F1-c | `meta-extensions` row_id **53**：`std::bit_not::operator()`（transparent 形态） | :797 | C（保留） | C（保留），**action 文本修正** | class C 判断正确（透明特化需 decltype），但 action「非透明 `bit_not<T>` 已提供（A 行）」为**虚假陈述**，须改为「非透明 `bit_not` 亦未提供，按 F1-a 处置」 |
| F1-d | `meta-extensions` row_id **140**：`std::bit_not`（`void` 特化） | :884 | C（保留） | C（保留），**action 文本修正** | 同上 |
| F1-e | `meta-extensions` row_id **176**：`std::bit_not::is_transparent` | :920 | C（保留） | C（保留），**action 文本修正** | 同上 |

影响：`classification-summary.md §4.3` 将 meta A 326 行整体描述为「已等价/表示差异」不成立（至少 2 行是对缺失设施的误判）；§4.2「A 实现项 = 100」在「F1 判 D」口径下不变（bit_not 转 D 政策），在「F1 判 A-impl」口径下变为 102（须同步 1.0.4 范围说明）。**当前 CSV 的「已提供」陈述失实，属阻塞项。**

### 6.2 F2【一致性】`cxx14::detail` 内部命名空间被标 B

| # | 分类行定位 | differences.csv | 当前 class | 建议 class | 证据/理由 |
|---|---|---|---:|---|---|
| F2 | `runtime`：concurrency / target_only / namespace / `cxx14::detail`（源 `include/cxx14/concurrency/future.hpp:3526`） | :1660 | **B** | **D**（内部名/政策，不计公开面） | 无 std 对应、无可观察边界，原因为「内部命名空间，保留不计公开面」，与 `container_adaptor_detail`/`unique_ptr_detail`/`iterator_detail` 同类却标 D 不一致（extra-audit L12 亦记「正常内部命名保留」）；`classification-summary.md §7.3` 称本行「未计 D」与 CSV 实际 B 矛盾 |

### 6.3 F3【一致性】12 行 C 类实为「政策不提供」，不满足「C++98 不可诚实模拟」

| # | 分类行定位（module / diff_type / kind / qualname） | differences.csv | 当前 | 建议 | 理由 |
|---|---|---|---:|---|---|
| F3-a | concurrency / reference_only / function_template / `std::operator<<`（`thread::id`） | :340 | C | **D** | reason 自述「C++98 **可写**但被项目口径排除」→ 政策排除，非语言不可模拟 |
| F3-b~e | error / reference_only / `std::bad_array_new_length`（class、constructor、destructor、`what`，4 行） | :579,:593,:623,:724 | C | **D**（或 A-impl，若 A-4 判定 `<new>` 在承诺面） | reason 为「本库不自定义冒充」= 政策；C++98 可用「派生自 `bad_alloc` 的类 + what()」诚实实现，并非不可模拟 |
| F3-f,g | error / reference_only / struct `std::hash`、member_function `std::hash::operator()`（`hash<error_code>` 特化，2 行） | :740,:730 | C | **D**（或 A-impl） | reason 为「本库 cxx14::hash 对 error_code 无特化（头注释口径）」= 政策；该特化可由本库自行实现 |
| F3-h~l | 5 条 `__cpp_lib_*` 特性宏（functional `__cpp_lib_transparent_operators`；type_traits `__cpp_lib_integral_constant_callable`、`__cpp_lib_is_final`、`__cpp_lib_is_null_pointer`、`__cpp_lib_transformation_trait_aliases`） | :833,:1263,:1264,:1265,:1267 | C | **D** | 宏「不定义」永远是政策（D）；同库其它 14 条 `__cpp_lib_*` 均判 D，本 5 条判 C 造成同族口径分裂，且 C 的「不可诚实模拟」不适用于宏 |

### 6.4 F4【注记，不阻塞】口径/一致性建议

| # | 内容 | 建议 |
|---|---|---|
| F4-1 | 8 行 chrono `CXX14_*` 能力宏判 B（B 行中仅此 8 行无边界表述） | 契约 `cxx14.md §7` 以「B 类宏白名单」登记，属 C17 的「宏门禁 B / 公开面 D」双属性；建议在报告中显式写双属性，避免 B 语义被误读 |
| F4-2 | algorithm `std::min/max` 两值形态 4 行判 B（B 边界来自同族 initializer_list 形态 C） | 两值行本身语义等价，属「族级判 B」保守口径；建议 action 说明「行自身等价，族级 B」 |
| F4-3 | tuple `uses_allocator<tuple>` + allocator-extended tuple 构造 29 行判 C，而 queue/stack/pq 同类 `uses_allocator` + 定长 alloc 构造 23 行判 A（C4） | 二者**可同时成立**：tuple 构造为变参形式（C++98 不可写），适配器/容器为固定签名（可写）。建议摘要不要表述为「A/C 不能同族并存」，改为「同族、不同签名形态→不同供给方式」，并在 tuple 契约注明变参理由 |
| F4-4 | 约 17 行 container A 行 action 自述「约束以 SFINAE 近似表达；非法实参诊断不同属边界」 | A 判定可按「合法实参语义等价」维持，但建议契约把「非法实参诊断差异」登记为已接受边界，避免与 B 口径混淆 |
| F4-5 | target 公开面 `cxx14::allocator`/`allocator_traits` 源码含 C++17 成员 typedef `is_always_equal`（详见 §9.4） | 分类 D 行 action 已写「现有实现若保留须按扩展单独登记」；建议 1.0.4 移入 detail 或正式登记扩展，并在抽取工具补 R2 过滤 |
| F4-6 | `classification-summary.md` 中 §7.3 L12（`cxx14::detail`）「未计 D」与 CSV 的 B 矛盾；§4.3 meta A 326 的「已等价」表述被 F1 打破 | F1/F2 修正后重生成 summary 的计数与表述（新计数见 §3） |
| F4-7 | C++14 标准但 C++17 废弃/移除设施（auto_ptr/iterator/raw_storage_iterator/random_shuffle 等）判 D | 政策成立；建议 1.0.3 报告注明「非标准缺口，按 C++17 移除政策不提供」，并在 D 政策清单单列 |

**F1+F2+F3 合计需修正 15 行**（F1 2 行改类 + F1 3 行 action 文本；F2 1 行；F3 12 行）。

---

## 7. 23 项冲突/裁决项复算（C1–C23）

独立按 CSV 过滤复算（不复用 summary 数字），结果：

| # | summary 声称 | 独立复算 | 判定 |
|---|---|---|---|
| C1 `std::hash` 族 A/B/C | 53 行（A42/B4/C7）；functional A35/C4、container A2、smart_ptr A3、typeindex A2、bitset B4、error C3 | 53 行 A42/B4/C7，逐模块完全一致 | **一致** |
| C2 `common_type` | 38（A28/B9/C1）；chrono A27、type_traits A1/B9/C1 | 38（A28/B9/C1），逐模块一致 | **一致** |
| C3 右值 `get` | 6（tuple B2、utility B3、container array C1） | tuple get B2、utility get B3、container get C1 | **一致** |
| C4 allocator-aware 构造 | 64+（container A23、concurrency A12、tuple C29） | container A23、concurrency A12、tuple C29（另 pair piecewise 1，tuple C 合计 30） | **一致**；理由见 F4-3 |
| C5 `nullptr_t` | 9（functional C6、smart_ptr C2、D1） | 三组 6+2+1 成立（另有 2 行非冲突性提及） | **一致** |
| C6 `result_of` | 6（D5+C1） | 6 行，D5/C1 | **一致** |
| C7 `ratio_*` alias | 4 行契约 A vs 分类 B | ratio 行 4 行全 B | **一致** |
| C8 C++17 口径 | atomic `value_type/difference_type` D5、`is_always_equal` D6、`__cpp_lib_*` D14/C5 | D5、D6（4 typedef + 2 宏）、19 宏（D14/C5） | **一致** |
| C9 move 契约内部矛盾 | move.md A23/B7/C5 vs A18/B12/C5；3 行双标注 | CSV move=A3/B12/C0/D121；文档矛盾无法从 CSV 复算 | **文档项**（owner 修 move.md） |
| C10 functional 定长 arity | 契约 A vs 分类 B，约 30 | functional 含定长/arity 措辞的 A 行 50、B 行 83；「约 30」为子集口径 | **近似一致**（doc 需量化） |
| C11 concurrency tag/enum/lock | ~37+15+12 | concurrency B 中 tag/移动措辞 71 行（含 enum/安全 bool 子族） | **近似一致**（口径依赖） |
| C12 smart_ptr default_delete/get_deleter | default_delete 8 行 A、get_deleter 4 行 A | default_delete A8（另 memory B1）；get_deleter A4 | **一致** |
| C13 `is_error_condition_enum` | 1 行 B | 1 行 B | **一致** |
| C14 error std 异常层级 | 65 行 A（条件） | 65 行 A，探针确认缺面，scope 待裁决 | **一致** |
| C15 concurrency allocator 构造 | 12 行 A（条件） | 12 行 A，探针确认缺面，契约未登记 | **一致** |
| C16 扩展/内部契约名 D | 23 行 | 按模式可复算 19–23 行（container 3、memory 7–8、iterator 3、utility 6–7），量级一致 | **近似一致** |
| C17 detail 宏 | 68 行 D | detail 68 行全 D | **一致** |
| C18 functional_contract 等 D | 6+ | functional_contract 2 + is_reference_wrapper 2 + invoke 1 + result_of 4 = 9 行 D/C 相关 | **近似一致** |
| C19 `priority_queue::value_compare` | 1 行 D | 1 行 D（container target_only） | **一致** |
| C20 extra-audit 差异 8 项 | cxx14::get 2、nullptr_t、value_type、value_compare、smart_ptr 5、move_detail、detail、LWG2441 | cxx14::get D2、nullptr_t D1、atomic value_type/difference_type D5、value_compare D1、smart_ptr target_only D5、move_detail D92、detail D68、LWG2441 A8 | **一致** |
| C21 工具口径/重复键 | core T1–T5 ~296、meta ~130、75 键/253 行 | 75 键/253 额外行精确复算；296/130 为工具统计（不在 CSV 可复算域） | **部分可复算项一致** |
| C22 LWG2441 | 8 行 A | 8 行 A | **一致** |
| C23 noexcept 口径 | bitset 12 + ~264 同型 | 明确「仅差 noexcept」措辞的 A 行 99（atomic 34、concurrency 23、smart_ptr 23、bitset 12、error 7）；含 noexcept 表示差异措辞的 A 行 171；summary「~264」为更宽口径 | **基本一致**（口径需书面化，P1） |

结论：23 项冲突均有对应数据支撑；C9/C10/C11/C16/C18/C23 为「口径/文档」项（summary 已自标），不构成 CSV 数据错误。

---

## 8. 与 `extra-audit.md` 41 行动作清单交叉核对

| extra-audit 项 | 应有动作/行数 | 分类 CSV 落点（独立检索） | 对齐 |
|---|---|---|---|
| ADD A1 `cxx14::numeric_limits` | 删除 1 | chrono target_only using `cxx14::numeric_limits` = **D 1** | ✓ |
| ADD A2 `cxx14::string` | 删除 1 | error target_only using `cxx14::string` = **D 1** | ✓ |
| LEAK L1 `CXX14_ATOMIC_FLAG_DATA_TYPE` | 移 detail 1 | atomic target_only type_alias = **D 1** | ✓ |
| LEAK L2 `atomic_pointer_ops` | 移 detail 10 | atomic target_only 10 行（1 class_tmpl+1 partial+8 member）= **D 10** | ✓ |
| LEAK L3 `native_*` | 删 using 7 | concurrency 7 行 using = **D 7** | ✓ |
| LEAK L4 `execute_native_thread_routine` | 移 detail 1 | concurrency function = **D 1** | ✓ |
| LEAK L5 `container_adaptor_detail` | 移 detail 1 | container namespace = **D 1** | ✓ |
| LEAK L6 `unique_ptr_detail`(+swap) | 移 detail 2 | smart_ptr namespace+function_template = **D 2** | ✓ |
| LEAK L7 `iterator_detail` | 移 detail 1 | iterator namespace = **D 1** | ✓ |
| LEAK L8 type_traits 内部探针 | 移 detail 10 | type_traits target_only 10 行 = **D 10** | ✓ |
| LEAK L9 `aligned_union::size_value` | 降 private 1 | type_traits variable = **D 1** | ✓ |
| LEAK L10 `cxx14::nullptr_t` | 保留待裁决 1 | smart_ptr target_only type_alias = **D 1**（待 lead 裁决） | ✓ |
| LEAK L11 静态断言 typedef | 改 private 2 | container/tuple 各 1 = **D 2** | ✓ |
| LEAK L12 `cxx14::detail` 命名空间 | 保留（正常内部名） | concurrency namespace = **B 1** | **✗ → F2** |
| LEAK L13 `namespace variadic` 前向声明 | 保留 1 | functional namespace = **D 1** | ✓（标签不同、无动作） |
| TEST T1 `functional_contract`(+result_of) | 保留待论证 2 | functional namespace + using = **D 2** | ✓ |
| 合计 | ADD2 + LEAK37 + TEST2 = 41 | 分类中逐项可定位；除 L12 外全部 D，与「删除/迁移/降可见性」对齐 | 40/41 对齐 |

补充：分类**新增** `cxx14::get` 2 行 D（extra-audit 未列 LEAK）、`atomic::value_type/difference_type` 5 行 D、`priority_queue::value_compare` 1 行 D，均已在 C20/§7.4 记录，属于「分类比 audit 更严」，不构成缺口。

---

## 9. C++17+ 超标准独立扫描

### 9.1 方法

- 扫描对象：全部 4001 分类行的 `qualname` + `reference_declaration` + `target_declaration` + `standard_ref` + reason/action 文本；以及 `target.csv` 的公开面 qualname/declaration、`include/` 源码关键名。
- 名称表：`optional, variant, any, string_view, filesystem, apply, invoke, not_fn, weak_from_this, invoke_result, is_invocable(_r), void_t, conjunction, disjunction, negation, bool_constant, is_aggregate, scoped_lock, byte, as_const, launder, gcd, lcm, clamp, char8_t, source_location, bit_cast, remove_cvref, is_bounded_array, is_unbounded_array, is_scoped_enum, move_only_function, bind_front, starts_with, ends_with, span, ranges, format, shared_mutex, atomic_ref, jthread, stop_token, to_chars, from_chars, sample, reduce, transform_reduce, inclusive_scan, exclusive_scan, for_each_n, insert_or_assign, try_emplace, is_always_equal, is_nothrow_swappable, is_swappable, __cpp_lib_*, `_t` 别名等`。
- 判定：qualname 命中逐条人工判；declaration 文本命中区分「参考侧 GCC 6.4 头文件正文/注释词」与「本库需实现项」。

### 9.2 A/B 行结果：真实 C++17+ 设施 **0 行**

- qualname 命中 4 类，全部为**子串假阳性**：`std::swap_ranges`（含 "ranges"）、`std::any_of`（含 "any"）、`std::errc::executable_format_error`（含 "format"）、`cxx14::atomic_contract::atomic_ref_*`（库内扩展名，非 `std::atomic_ref`）。
- declaration 文本命中 10 行 A（去重后 10 个唯一条目，均非行判定对象）：
  - 7 行为 `std::allocator`/`allocator_traits`/容器类模板（deque/map/vector）的**类级 A 行**，其 reference_declaration 正文含 GCC 6.4 头里的 `is_always_equal`（C++17 成员）——该 A 行判定的是类模板等价/默认模板实参，不是该成员；该成员自身 4 条 reference_only 行 + 2 条宏行均判 **D**；行 `mismatch_fields` 不含成员差异；
  - 另 4 行为 container 类模板 A 行（map/multimap/unordered_map/unordered_multimap，其中 map 与上条重叠），`mismatch_fields=template_params`，reference 类体正文含 C++17 `try_emplace/insert_or_assign`（GCC 6.4 头 `#if __cplusplus>201402L` 段及注释被抽取器原样采集）——非本行判定对象。
- 其余疑似项：`__cpp_lib_*` 19 行全部 D14/C5（不提供/不定义）；`invoke` 判 D（扩展政策）；`result_of` 判 D5+C1（C++17 废弃政策）；atomic `value_type/difference_type` 判 D5；`is_always_equal` 成员判 D6。

### 9.3 C/D 中的 C++17+ 记录：全部为「不提供」，无「应提供」项

`is_always_equal`（D6）、atomic `value_type/difference_type`（D5）、`__cpp_lib_*`（D14/C5）、`invoke`（D1）、`result_of/result_of_t`（D5/C1）、`C++17` 容器成员名（`insert_or_assign/try_emplace` 仅出现在参考侧正文，无分类行要求实现）。**符合「C/D 只能作为不提供记录」要求。**

### 9.4 target 公开面观测（不改变 PASS，登记为风险/后续动作）

- `target.csv` 公开面中 C++17-only 名：`cxx14::atomic::value_type/difference_type` 等 5 行——分类已判 D（政策不纳入 C++14 承诺面，建议后续移 detail），仍**实际公开**，属「D 政策 + 待清理」而非 A/B 违规。
- 源码层面 `cxx14::allocator`（= detail::container::allocator）**公开成员 typedef `is_always_equal`**（C++17 成员，用于 POCMA/POCSW C++98 模拟）；该成员未进入 target.csv（using 转发实体未展开），分类 D 行 action 已写「现有实现若保留须按扩展单独登记」→ 与 D 政策一致，但**未被 extra-audit/契约正式登记**，建议按 F4-5 处理。
- `cxx14::invoke`（C++17 名）为契约登记的公开扩展（extra-audit EXT/分类 D），不计 std C++14 兼容面；属「扩展政策」，不违反「不得作为 A/B/应提供面」。

**扫描结论：PASS。**

---

## 10. 21 模块分层抽样（覆盖全模块，非只看汇总）

抽样规则：每模块每类取 3 行（不足全取），自动检查「B 有边界表述 / C 有语言或政策理由 / D 有政策理由 / A（reference_only 且非实现项）叶子符号可在 include/ 找到」；另对重点行人工核。

| module | 行数 | A/B/C/D | C 理由 | D 政策 | B 边界 | A 存在性 | 异常 |
|---|---:|---|---:|---:|---:|---:|---|
| algorithm | 132 | 112/9/6/5 | 3/3 | 3/3 | 3/3 | 3/3 | — |
| atomic | 373 | 106/98/97/72 | 3/3 | 3/3 | 3/3 | 3/3 | 单序政策 C 有据 |
| bitset | 18 | 12/6/0/0 | — | — | 3/3 | — | 12 行 A 为 `_GLIBCXX_NOEXCEPT` 表示差异，探针/宏展开核对成立 |
| chrono | 114 | 84/14/14/2 | 3/3 | 2/2 | **0/3** | 3/3 | `CXX14_*` 能力宏 B（F4-1） |
| concurrency | 366 | 114/234/9/9 | 3/3 | 3/3 | 3/3 | 3/3 | `cxx14::detail` B（F2）；线程退出钩子 C 有据 |
| container | 977 | 264/631/57/25 | 3/3 | 3/3 | 3/3 | 2/2 | initializer_list C、tag/定长 B 有据；A-impl 23 行探针缺面 |
| cstddef | 6 | 6/0/0/0 | — | — | — | 3/3 | 全部 A 表示差异 |
| cstdint | 85 | 85/0/0/0 | — | — | — | 3/3 | `WINT_MAX/MIN` 宿主宏透传已探针验证；`INT*_MAX`/fast 族 A 成立 |
| detail | 68 | 0/0/0/68 | — | 3/3 | — | — | 全部宏白名单 D |
| error | 192 | 90/87/9/6 | 3/3 | 3/3 | 3/3 | 3/3 | F3 12 行中 6 行在此 |
| functional | 435 | 200/130/41/64 | 3/3 | 3/3 | 3/3 | **2/3** | **F1 bit_not**；函数对象/is_transparent/hash 探针已验证 |
| iterator | 89 | 72/3/2/12 | 2/2 | 3/3 | 3/3 | 3/3 | 继承 typedef、friend 内部符号 D/A 成立 |
| memory | 128 | 99/2/2/25 | 2/2 | 3/3 | 2/2 | 3/3 | allocator_traits/allocator A、extern template D 成立 |
| move | 136 | 3/12/0/121 | — | 3/3 | 3/3 | — | 扩展模块 D/载体 B 成立 |
| smart_ptr | 157 | 44/71/12/30 | 3/3 | 3/3 | 3/3 | 3/3 | auto_ptr D、tag 载体 B、allocator 跨模块 A 成立 |
| tuple | 253 | 28/193/30/2 | 3/3 | 2/2 | 3/3 | 3/3 | tuple allocator-extended C（F4-3）、定长展开 B 成立 |
| type_traits | 251 | 123/77/29/22 | 3/3 | 3/3 | 3/3 | 3/3 | `_t` 别名 C、内部探针 D、内建近似 B 成立 |
| typeindex | 9 | 9/0/0/0 | — | — | — | — | hash 表示差异 A |
| utility | 46 | 21/14/1/10 | 1/1 | 3/3 | 3/3 | 3/3 | 右值 get B vs array C（C3）成立；pair A 行见 F4-4 |
| variadic | 159 | 0/0/0/159 | — | 3/3 | — | — | 扩展模块 D 成立 |
| version | 7 | 0/0/0/7 | — | 3/3 | — | — | 版本宏 D 成立 |

人工重点复核并给出结论的代表项：`std::atomic::operator=` 重复键 char16/32（§1.2，正确）；`std::hash` 全族 53 行 C1（正确，A/B/C 分族理由成立）；`std::get` 左值/右值/tag（C3，正确）；tuple/pair 定长展开 A/B/C 分界（正确，除 F4-3 建议表述）；`std::min/max` 两值 B 与 initializer_list C（正确，族级 B 见 F4-2）；functional 函数对象/is_transparent（探针全部通过）；error 异常层级 65 行（探针确认缺面）；concurrency promise/packaged_task（探针确认缺面）；atomic 单序政策 C（理由成立）。

---

## 11. 结论与 tag 门禁

### 11.1 判定

- **覆盖闭合：PASS**——4001 行多重集双向精确、无缺失/重复/未分类/未知类、A+B+C+D=4001、21 模块×5 diff_type 与 diff summary 逐项一致、行级二分图 4001/4001。
- **分类正确性：FAIL**——15 行需修正：F1（2 行错类 + 3 行虚假 action 文本，**阻塞**）、F2（1 行 B→D）、F3（12 行 C→D）。其余 3986 行的 A/B/C/D 判定经全量规则检查 + 重点编译探针/源码检索，未发现错误。
- **C++17+ 扫描：PASS**——A/B 行真实 C++17+ 设施 0 行；C/D 中相关项均为「不提供」记录；target 公开面 1 项 `is_always_equal` 观测按 F4-5 登记，不构成 A/B 违规。
- **整体：FAIL → 1.0.3 tag 不得打。**

### 11.2 回退/修正项（tag 前必须完成）

| 优先级 | 修正项 | 责任方（建议） | 验收 |
|---|---|---|---|
| P0 | F1：`meta-extensions.csv` row_id 4、92 由 A 改 **D**（或 lead 决定改 A-impl 并同步 1.0.4 范围）；row_id 53/140/176 action 中删除「非透明 bit_not 已提供」表述 | class-meta（分类 owner）/ lead 裁决 | `cxx14::bit_not` 不存在的事实与 CSV 一致；meta A 计数相应变 324（D+2）或保持 326（A-impl） |
| P1 | F2：`runtime.csv` 中 concurrency `cxx14::detail` B→**D** | class-runtime | B 1580/D 640（与 F1 合并后见 §3） |
| P1 | F3：12 行 C→**D**（6.3 明细） | class-runtime（7 行 error/concurrency）+ class-meta（5 行宏） | C 297/D 654（与 F1/F2 合并后 §3 口径） |
| P1 | 修正后重跑闭合校验（缺失/多余=0、module×diff_type 不变、A+B+C+D=4001），并重生成 `classification-summary.md` 的 §3/§4/§7 计数与表述（F4-6） | class-summary / lead | 新计数与 CSV 一致 |
| P2 | F4-1/F4-2/F4-3/F4-4 文档口径完善；C9/C10/C11/C16/C18/C23 的 summary 口径书面化 | 各分组 owner | 文档自洽 |

> 若 lead 裁决「F1 判 A-impl、F3 维持现口径」：仍须修正 F1 的虚假「已提供」陈述（改为 1.0.4 实现项，A 实现清单 100→102）与 F1-c/d/e 文本，方可 PASS。**在 CSV 仍声称 `std::bit_not` 已提供的情况下，分类结论不可信，tag 不得打。**

---

## 12. 复现方法（不含一次性脚本入库）

```bash
cd <worktree>            # /home/wpx/桌面/tmp/cxx14-worktrees/103-audit
# 0) 输入规模
wc -l docs/API分析/api-surface/diff/differences.csv \
      docs/API分析/api-surface/classification/{core,runtime,meta-extensions,bitset}.csv
# 1) 多重集闭合 + 行级二分图（核心逻辑；完整一次性脚本在 /home/wpx/桌面/tmp/audit_*.py，不入库）
python3 - <<'PY'
import csv, re, collections
base='docs/API分析/api-surface'
diff=list(csv.DictReader(open(base+'/diff/differences.csv',encoding='utf-8')))
groups={'core':['algorithm','container','iterator','memory','tuple','utility','cstddef','cstdint','typeindex'],
        'runtime':['atomic','chrono','concurrency','error','smart_ptr'],
        'meta-extensions':['type_traits','functional','move','variadic','detail','version'],
        'bitset':['bitset']}
def dk(r): return (r['diff_type'],r['module'],r['kind'],r['qualname'],r['ref_declaration'],r['tgt_declaration'])
def ck(r): return (r['diff_type'],r['module'],r['kind'],r['qualname'],r['reference_declaration'],r['target_declaration'])
def sl(s):
    m=re.search(r'([^\s;]+):(\d+)\s*$',s.strip()) if s else None
    return (m.group(1),int(m.group(2))) if m else None
for g,mods in groups.items():
    rows=list(csv.DictReader(open(f'{base}/classification/{g}.csv',encoding='utf-8')))
    sub=[(i,r) for i,r in enumerate(diff) if r['module'] in mods]
    assert len(sub)==len(rows)
    by=collections.defaultdict(list)
    for i,r in sub: by[dk(r)].append(i)
    used=set(); fail=0
    if g=='meta-extensions':
        for r in rows:
            gi=sub[int(r['row_id'])-1][0]; used.add(gi)
            assert diff[gi]['qualname']==r['qualname'] and diff[gi]['ref_declaration']==r['reference_declaration']
    else:
        for r in rows:
            rl=sl(r.get('ref_source','')); tl=sl(r.get('tgt_source',''))
            cand=[i for i in by[ck(r)] if i not in used]
            good=[i for i in cand if (not rl or (diff[i]['ref_source_file'],int(diff[i]['ref_line']))==rl)
                                    and (not tl or (diff[i]['tgt_source_file'],int(diff[i]['tgt_line']))==tl)]
            if not good: fail+=1; continue
            used.add(good[0])
    print(g,'rows',len(rows),'matched',len(used),'fail',fail,
          'classes',dict(collections.Counter(r['class'] for r in rows)))
PY
# 2) 模块×diff_type 对账（应输出 True）
python3 - <<'PY'
import csv, collections
base='docs/API分析/api-surface'
diff=list(csv.DictReader(open(base+'/diff/differences.csv',encoding='utf-8')))
rows=[r for g in ['core','runtime','meta-extensions','bitset']
        for r in csv.DictReader(open(f'{base}/classification/{g}.csv',encoding='utf-8'))]
print('module/diff_type 完全相等:',
      collections.Counter((r['module'],r['diff_type']) for r in diff)==
      collections.Counter((r['module'],r['diff_type']) for r in rows))
print('A/B/C/D:',dict(collections.Counter(r['class'] for r in rows)))
PY
# 3) A 100 实现项缺面编译探针（示例：container / error / concurrency，均期望非 0 退出）
g++ -std=c++98 -I include -fsyntax-only /home/wpx/桌面/tmp/probes/c_um_n_a.cpp   # unordered_map(n,alloc) 无匹配
g++ -std=c++98 -I include -fsyntax-only /home/wpx/桌面/tmp/probes/c_pq_a.cpp      # priority_queue(alloc) 无匹配
g++ -std=c++98 -I include -fsyntax-only /home/wpx/桌面/tmp/probes/e_bad_alloc.cpp # cxx14::bad_alloc 不存在
g++ -std=c++98 -I include -fsyntax-only /home/wpx/桌面/tmp/probes/cc_promise_a.cpp # promise(allocator_arg,alloc) 无匹配
# 4) F1 反例：cxx14::bit_not 不存在（期望非 0 退出）
printf '#include <cxx14/functional/functional.hpp>\nint main(){cxx14::bit_not<int> f;(void)f;}\n' > /tmp/p_bit_not.cpp
g++ -std=c++98 -I include -fsyntax-only /tmp/p_bit_not.cpp   # error: 'bit_not' is not a member of 'cxx14'
grep -rn "bit_not" include/ src/ | head                     # 无库内定义
# 5) F2 行 / C++17 成员观测
grep -n "is_always_equal" include/cxx14/detail/container/allocator.hpp | head
```

---

## 13. 复核执行摘要

- 装载并比对：differences 4001 行、四组分类 4001 行、target 4376 行、reference 3973 行；行级二分图 4001/4001。
- 编译探针 60+ 次（container 20 组签名、error 10 组、concurrency 4 组、functional 3 组），全部 `-std=c++98 -I include`；结论见 §4.1/§6。
- 源码检索：`include/**` 156 文件、约 3.2 MB；对 374 个 A reference_only 行做叶子符号存在性检查。
- 发现并给出具体修正行：**15 行**（F1 5 行含 2 行错类；F2 1 行；F3 12 行）；另 7 项文档/口径注记（F4）。
- 最终判定：**FAIL（1.0.3 tag 不得打）**，修正后可按 §12 复跑闭合与抽查进行复审。

---

## 14. 复审（修正后，task-16 / 1.0.3 tag 门禁）

> 复审基线：`c4d7c493 docs(api): 1.0.3 修正分类复核 15 行`（工作分支 `feat/103-class-reaudit`，基于 main `c4d7c493`）；原审计 §11.1 判定 FAIL。本节为**修正后的独立复审**：全部计数由一次性脚本 `/home/wpx/桌面/tmp/reaudit_103.py` 从 4 份分类 CSV 与 `diff/differences.csv` 重算（**不转抄 `classification-summary.md` 的任何声称值**）；修正落地用 `git show HEAD~1` 旧版 CSV 做**行级多重集**比对；C++17+ 用独立名称表重扫；另跑 2 个编译探针。**本轮不修改任何分类 CSV/源码/契约，仅追加本文件。**

### 14.1 输入指纹（sha256[:16]，可复现）

| 文件 | sha256[:16] |
|---|---|
| `diff/differences.csv` | `10b52abfc3cae722` |
| `classification/core.csv` | `e48b51cfe6852df5` |
| `classification/runtime.csv` | `de507e789eba75f5` |
| `classification/meta-extensions.csv` | `2d2bd3e799fc1f69` |
| `classification/bitset.csv` | `58b6bbfcb9cde206` |
| `diff/summary.md` | `19dc4312e7e8585c` |
| `classification-summary.md` | `a3cd40330fbc385b` |

### 14.2 覆盖闭合复算（独立，4001/4001）

匹配键（独立实现，不假设四份 CSV 列名一致）：meta 用 `row_id`（= differences.csv 中 meta 6 模块子序列 1-based 行号）并额外核对 module/diff_type/kind/qualname 与 **reference/target 声明原文**；core/runtime 用 base5 键 `(diff_type,module,kind,qualname,ref_declaration,tgt_declaration)` + `ref_source`/`tgt_source` 的 `file:line` 精化后在组内做二分图匹配；bitset 用 base5（18 条签名差异键唯一）。

| 分组 | 分类 CSV 行 | diff 应覆盖 | 行级匹配 | 缺失 | 多余 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| core | 1725 | 1725 | 1725 | 0 | 0 | 696 | 852 | 98 | 79 | 1725 |
| runtime | 1202 | 1202 | 1202 | 0 | 0 | 438 | 503 | 134 | 127 | 1202 |
| meta-extensions | 1056 | 1056 | 1056 | 0 | 0 | 326 | 219 | 65 | 446 | 1056 |
| bitset | 18 | 18 | 18 | 0 | 0 | 12 | 6 | 0 | 0 | 18 |
| **合计** | **4001** | **4001** | **4001** | **0** | **0** | **1472** | **1580** | **297** | **652** | **4001** |

- 每条 diff 行**恰好匹配 1 条分类行**（missing=0 / extra=0，无双重计数、无凭空行）；无未分类/未知类；四组模块两两不交、并集 = differences.csv 的 21 个 module。
- **A+B+C+D = 4001**，与修正后期望 **A 1472 / B 1580 / C 297 / D 652 完全一致**（core 696/852/98/79、runtime 438/503/134/127、meta 326/219/65/446、bitset 12/6/0/0）。
- 模块×diff_type：**105/105 格**与 `diff/summary.md` 逐项相等（分类 CSV 侧与 differences.csv 侧同为该网格）；diff_type 合计 `reference_only 1330 / target_only 1733 / signature_mismatch 876 / kind_mismatch 55 / module_mismatch 7 = 4001`。
- diff_type×class（独立复算）：reference_only 634/249/242/205；target_only 235/1063/0/435；signature_mismatch 575/240/53/8；kind_mismatch 25/28/2/0；module_mismatch 3/0/0/4。
- A 实现项核对：action 明确 1.0.4 实现语义的 A 行 = **102**（core 23 = 22 container allocator 构造 + 1 `priority_queue` kind_mismatch；runtime 77 = error 65 + concurrency 12；meta 2 = `std::bit_not` row 4/92；bitset 0），A 无动作 = **1370**（bitset 12 行 action 为“1.0.4 无需改”，属无动作）。
- 注：原 §3 表“修正后（F1 判 A-impl，其余同改）= 1472/1580/297/**641**/4001”算术不闭合（合计 3990）；本轮复算正确值为 **D 652**（1472+1580+297+652=4001）。

### 14.3 修正落地核验（HEAD~1 → HEAD 逐行内容比对）

方法：`git show HEAD~1:.../classification/{meta-extensions,runtime}.csv` 与当前 CSV 做全行元组多重集比对（c4d7c493 未改 core/bitset）。结果：meta 1056↔1056、runtime 1202↔1202，**仅 19 行内容变化**（meta 11、runtime 8），其余 3982 行逐字段完全一致；其中类字母变化恰为 **13 行 = F3 12 行 + F2 1 行**，另有 6 行仅 reason/action/evidence 文本更新（F1 5 行 + `__cpp_lib_result_of_sfinae` 1 行）。

#### F1（A-impl 口径：row 4/92 保持 A，无“已提供”虚假表述）

| 行 | 位置（diff 文件行号） | class 前→后 | 修正后 reason/action 要点 | 判定 |
|---|---|---|---|---|
| meta row_id 4 `std::bit_not` | :748 | A→A | reason“C++14 标准 bit_not<T> 缺实现；1.0.4 A-impl”；action“1.0.4 实现 std::bit_not（非透明形态）” | **PASS** |
| meta row_id 92 `std::bit_not::operator()` | :836 | A→A | reason“缺实现；1.0.4 A-impl”；action“1.0.4 实现 std::bit_not<T>::operator()” | **PASS** |
| meta row_id 53 透明 `bit_not<void>::operator()` | :797 | C→C | “非透明 bit_not 按 1.0.4 A-impl 处理，**不声称已提供**” | **PASS** |
| meta row_id 140 `bit_not<void>` struct | :884 | C→C | 同上（action 已改） | **PASS** |
| meta row_id 176 `bit_not<bool>::is_transparent` | :920 | C→C | 同上（action 已改） | **PASS** |

- 独立事实核验：`grep -rn "bit_not" include/` = **0 命中**；`g++ -std=c++98 -I include -fsyntax-only` 探针 `cxx14::bit_not<int>` **编译失败**（`error: 'bit_not' is not a member of 'cxx14'`），对照 `cxx14::bit_and<int>` **通过** → “缺实现 / 1.0.4 实现”与源码一致；row 4/92 的 reason/action/evidence 已无“已提供/公开”肯定式表述（53/140/176 为“不声称已提供”否定式）。
- 残留表述（**F5-1，非阻塞**）：row 4/92 的 `evidence` 仍写 `basis=probe: ... probe_func3.cpp PASS; include/.../functional.hpp:325-345`，但该探针实测只测 `bit_and<int>/greater<void>/logical_and<void>`，该源码段只有 `bit_and/bit_or/bit_xor` 的 using，**不含 bit_not**。建议 1.0.4 实现 bit_not 时把 evidence 改为“include/ grep 0 命中；待实现”并补 bit_not 探针。

#### F2

| 行 | class 前→后 | reason/action | 一致性判定 |
|---|---|---|---|
| runtime / concurrency / target_only / `namespace cxx14::detail`（diff :1660） | **B→D** | “内部命名空间，不属公开面” / “D 政策：保留内部名，不计公开面” | 与 `cxx14::container_adaptor_detail`、`cxx14::iterator_detail`、`cxx14::unique_ptr_detail`、`cxx14::move_detail`、`cxx14::variadic::detail` 等内部 detail 命名空间**全部为 D** 一致；**PASS** |

#### F3（12 行 C→D 全部落地）

| 族 | 行数 | 位置（diff 文件行号） | class 前→后 |
|---|---:|---|---|
| `std::operator<<(ostream&, thread::id)` | 1 | :340 | C→**D** |
| `std::bad_array_new_length`（class/ctor/dtor/what） | 4 | :579、:593、:623、:724 | C→**D** |
| `std::hash<error_code>`（struct/operator()） | 2 | :730、:740 | C→**D** |
| `__cpp_lib_*`（functional `__cpp_lib_transparent_operators`；type_traits `__cpp_lib_integral_constant_callable`/`is_final`/`is_null_pointer`/`transformation_trait_aliases`） | 5 | :833；:1263、:1264、:1265、:1267 | C→**D** |

- **无同类反例**（独立扫描）：
  - 宏：全库 219 宏行现为 A59/B45/**D115、C=0**；`__cpp_lib_*` **19/19 全 D**（无 C/A/B）——“宏不定义 = 政策 D”口径已统一。
  - hash 族：剩余 C 的 hash 相关行均为语言不可模拟（`hash<char16_t/char32_t>` 4 行需 `char16_t` 语法；`type_info::hash_code` 1 行宿主无该成员；unordered 容器 initializer_list 相关 12 行），**无“可自行实现但政策不提供”的 hash C 行**。
  - error 剩余 C 3 行：`get_new_handler`/`get_terminate`（C++98 宿主无查询接口）、`type_info::hash_code`（宿主成员不存在），均非 policy-only；`bad_array_new_length` 4 行残留 C = 0。
  - concurrency 剩余 C 8 行：全部为线程退出钩子族（`*_at_thread_exit`，C++98 无退出钩子 = 语言不可模拟）；`std::operator<<` 残留 C = 0。
  - atomic 97 行 C 维持：理由为单序政策下“提供即语义谎报”（无法诚实提供弱序语义），属“不可诚实模拟”而非纯政策排除（原审计 §5.1 已确认该口径），不属 F3 同类。
- 提交卫生（不阻塞）：c4d7c493 把 `meta-extensions.csv`/`runtime.csv` 由 **CRLF 归一为 LF**（旧 1057/1203 个 CR → 新 0），`git diff` 因此显示整文件重写；行级解析确认内容变化仅上述 19 行，审阅时勿把行尾归一误读为大规模改动。

### 14.4 C++17+ 超标准独立扫描（A/B 行）

- 扫描对象：**3052 条 A/B 行**（A 1472 + B 1580）的 `qualname` + `reference_declaration` + `target_declaration` + `standard_ref`；另单独扫描 **target_only A/B 1298 行**。名称表覆盖 C++17/20/23 已知设施（optional/variant/any/string_view/filesystem/apply/invoke/not_fn/is_always_equal/try_emplace/insert_or_assign/contains/is_invocable/void_t/bool_constant/as_const/is_aggregate/is_swappable/atomic_ref/jthread/format/span/ranges 等）。
- 结果：**A/B 行真实 C++17+ 设施 = 0 行**。
  - qualname 精确名扫描唯一命中 `std::size_t`（core/cstddef A，C++98 名称，假阳性）；无任何 C++17-only qualname。
  - 声明文本 35 行命中，全部可解释为非判定对象/假阳性：① 14 行 container **类级 A 行**的 reference 正文含 GCC 6.4 头内 C++17 成员文本（`is_always_equal`/`try_emplace`/`insert_or_assign`/`contains`），`mismatch_fields` 为空、非该行判定对象；其中 `is_always_equal` 自身 4 行独立分类为 **D**，`try_emplace`/`insert_or_assign` 无独立“要求实现”行；② `std::make_unique`/`cxx14::make_unique` 为 **C++14** 设施（B）；③ 假阳性：`std::merge`/`list::merge`（C++98 成员）、`std::type_info` 注释词 “byte”、`cxx14::contains`（本库 variadic 扩展名，10 行全 D）。
  - A/B 行 `standard_ref` 含 “C++17/20/23”：**0 行**；target_only A/B 1298 行 qualname 无 C++17+ std 名。
- C/D 中的 C++17+ 记录**全部为不提供**：`__cpp_lib_*` 19 D、`is_always_equal` 4 D、atomic `value_type/difference_type` 5 D、`invoke` 1 D、`result_of` 族 4 D、`cxx14::contains` 10 D；无任何“应提供”项。
- 沿用 §9.4 公开面观测（不变，不改变 PASS）：`cxx14::allocator` 公开成员 typedef `is_always_equal`（`include/cxx14/detail/container/allocator.hpp:313/1410`，经 `include/cxx14/memory/allocator.hpp:36` 的 using 公开）未进入 target.csv，不构成 A/B 行违规；维持原 F4-5“D 政策 + 待清理/登记”跟进。
- 结论：**PASS**。

### 14.5 文档一致性核验（F5，非分类阻塞项）

`classification-summary.md` 仅把**总计数**更新为 1472/1580/297/652，分组/分模块明细表仍为修正前数值，导致同一文档内自相矛盾（例如 §3.1 合计已是 1472/1580/297/652，同表 runtime 仍写 438/**504/141/119**）。按独立复算列具体行：

| # | 位置 | 现文（陈旧） | 正确值 |
|---|---|---|---|
| F5-a | §0 L15 分组类合计 | runtime 438/504/141/119、meta 326/219/70/441 | runtime 438/503/134/127、meta 326/219/65/446 |
| F5-b | §0 L19、§3.4 L190/L197、§6.2 L326 target_only 构成 | B1064 / D434 | B1063 / D435 |
| F5-c | §2.1 L61–62 组行 | 438+504+141+119=1202；326+219+70+441=1056 | 438+503+134+127=1202；326+219+65+446=1056 |
| F5-d | §3.1 L139、§3.2 L153–154 | runtime 438/504/141/119 | runtime 438/503/134/127 |
| F5-e | §3.3 模块表 L166/L171/L172/L178 | concurrency 114/234/9/9；error 90/87/9/6；functional 200/130/41/64；type_traits 123/77/29/22 | concurrency 114/233/8/11；error 90/87/3/12；functional 200/130/40/65；type_traits 123/77/25/26 |
| F5-f | §3.4 L189/L197 | reference_only C254/D193；target_only B1064/D434 | C242/D205；B1063/D435 |
| F5-g | §4.1 L210、§4.3 L239 | meta 326/**0**/326；§4.3 meta 326 | meta 326/**2**/324；§4.3 meta 324 |
| F5-h | §5.1 L258 | runtime B 504、concurrency 234 | runtime B 503、concurrency 233 |
| F5-i | §6.1 表（runtime concurrency/error、meta functional/type_traits、合计行和） | 9/9/41/29，行和 309 | 8/3/40/25，行和 297 |
| F5-j | §6.1 “负向用例缺口 6 行（bad_array_new_length 4…）” | 仍含已转 D 的 bad_array_new_length 4 | 缺口剩 `get_new_handler` 1 + `type_info::hash_code` 1 = 2 |
| F5-k | §6.2 表 L320–321 | runtime D 119（concurrency 9、error 6）；meta D 441（functional 64、type_traits 22），行和 639 | runtime D 127（concurrency 11、error 12）；meta D 446（functional 65、type_traits 26），行和 652 |
| F5-l | §7.3 L373（L12 `cxx14::detail`） | “未计 D（按正常内部名处理）” | CSV 已 **D**（内部命名空间不属公开面），与 F2 一致 |
| F5-m | §8.1 C1 L409（hash 族 error C 3） | error hash 族 C 3 | `hash<error_code>` 2 行已转 D，hash 族 error 剩余 C 1（`type_info::hash_code`）+ D 2 |

- 影响与建议：F5 均为**文档计数/表述同步**，不涉及分类 CSV，故不改变 §14.6 的分类 PASS；但按原审计 §11.2 P1“修正后重跑闭合并重生成 summary §3/§4/§7”的验收口径，该项尚未完成。建议按分组 MD 的相同格式在 `classification-summary.md` 追加“复核修正（2026-12-15）”附录（列新总计与分组表）或按上表就地改正；纯文档操作，不需要改 CSV/源码。分组 MD（runtime.md/meta-extensions.md）已各自追加“复核修正”附录并给出正确总计（438/503/134/127、326/219/65/446），summary 缺少同类附录。

### 14.6 复审判定

| 门禁项 | 结果 |
|---|---|
| 覆盖闭合（4001 行、每行恰好一次、module×diff_type 105/105、A+B+C+D=4001） | **PASS** |
| 修正落地（F1/F2/F3 全部；类变化恰 13 行、文本变化 6 行、无其它内容改动） | **PASS** |
| 同类反例扫描（宏 C=0、`__cpp_lib_*` 全 D、hash/error/concurrency 剩余 C 均为语言不可模拟、内部 detail 命名空间全 D） | **PASS** |
| C++17+（A/B 3052 行真实超标准 0；target_only A/B 无 C++17 名；C/D 相关项全为不提供） | **PASS** |
| 计数（A 1472 / B 1580 / C 297 / D 652 = 4001；A 实现 102 / A 无动作 1370） | **PASS（与期望一致）** |
| 文档一致性（classification-summary.md 明细表同步） | **F5 未完成（非分类阻塞，建议 tag 前补附录）** |

**结论：1.0.3 分类复审 PASS → tag 分类门禁放行。** 分类数据本身已无阻塞项：F1 采用 A-impl 后 `std::bit_not` 2 行明确为 1.0.4 实现项（A 实现 102），不再存在“已提供”失实陈述；F2/F3 的 13 行类字母修正全部落地且无同类反例；A/B 行 C++17+ 为 0。唯一未完成项为 **F5（summary 明细表同步，纯文档）** 与 **F5-1（bit_not 行 evidence 表述）**：按原审计 §11.2 P1 的验收口径，F5 属 tag 前“重生成 summary”动作的残留，建议 tag 前补 summary 附录（或由 lead 明确接受随 tag 后文档修正）；除此之外分类门禁无阻塞，tag 可放行。
