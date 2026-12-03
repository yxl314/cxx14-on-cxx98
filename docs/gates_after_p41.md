> **历史记录（白名单拆除后已失效）**：本文件中“白名单/基线/只减不增/预期重复登记”等
> 放行机制已在后续零容忍改造中全部拆除（`config/*_allowlist.json` 删除，guard 无放行
> 分支与豁免参数）。历史 PASS 数字不再代表当前验收状态；当前门禁以真实违规 FAIL 为准。

# P41 修复后门禁与 allocator 布局复核（task-52）

> **历史证据，非当前通过依据**：本报告记录 `main = 46657a5` 时点的门禁结果。当时 layer/api/cpd 通过依赖
> allowlist/白名单；按当前零容忍规则，这些白名单项全部是 **must_fix 缺陷**，当前门禁应 **FAIL**，
> 归零并删除 allowlist 机制后才恢复。下文 PASS 仅作历史证据，不得作为豁免依据。

- 复核基线：`main = 46657a5`（P41 已合入；P41 提交 `20bfe13 "修复：分配器构造和析构优先使用分配器自身实现，并补回归测试"`）；历史证据，非当前基线
- P41 前布局基线：`738f8a1`（即 `20bfe13^`，P41 之前的 main）
- 工作树：`/tmp/platform-team/p52`（分支 `platform/p52`，干净）；只验证，未改库语义
- 工具版本：g++ 15.2.0、clang-query 22.1.2、Python 3.14.4、PMD 7.28.0；均在最新 main 上实跑
- 证据目录：`/tmp/p52-evidence/`（下文每个门禁对应一个 `.log`）

## 1. 门禁与 selftest（真实 PASS/FAIL）

| # | 门禁 | 命令 | 真实结果 |
|---|---|---|---|
| 1 | platform_guard | `python3 src/tools/platform_guard.py --repo src --gate` | **PASS**（7 项，FAIL 0） |
| 2 | platform_guard selftest | `python3 src/tools/platform_guard.py --selftest --gate` | **PASS**（11 项，FAIL 0；合成违规全部被检出） |
| 3 | layout_guard | `python3 src/tools/check_layout.py --repo src` | **PASS**（L1–L7；132 头，两级公开面完整） |
| 4 | test_include_guard | `python3 src/tools/check_test_includes.py --repo src` | **PASS**（375 条 include，允许 18 头，细粒度/detail 违规 0，detail 测试目录 0） |
| 5 | layer_guard | `python3 src/tools/layer_guard.py --repo src --gate` | 历史 **PASS**（132 头，违规 2 在当时白名单）；**当前门禁应 FAIL 直到归零** |
| 6 | layer_guard selftest | `python3 src/tools/layer_guard.py --selftest --gate` | **PASS**（合成违规 3/3 检出，8/8） |
| 7 | api_guard | `python3 src/tools/api_guard.py --repo src` | 历史 **PASS**（当时门禁规则违规 0、白名单超限 0）；report 级规则现为 must_fix |
| 8 | api_guard selftest | `python3 src/tools/api_guard.py --repo src --selftest` | **PASS**（命中 4、允许 1，6/6） |
| 9 | cpd_guard --gate | `python3 src/tools/cpd_guard.py --repo src --gate` | 历史 **PASS**（当时白名单 10/10 组/7 entry）；**7 entry/10 组现为 must_fix，当前门禁应 FAIL 直到归零** |
| 10 | cpd_guard --selftest | `python3 src/tools/cpd_guard.py --repo src --selftest` | **PASS**（克隆组 5，排除 3，actionable 2；9/9） |
| 11 | cpd 定向（container/memory/smart_ptr） | 历史 `cpd_guard --repo src --dirs ... --gate` | 历史 **PASS**（当时白名单）；**白名单项现为 must_fix，当前门禁应 FAIL 直到归零** |

cpd 历史机器可读报告：`/tmp/p52-evidence/cpd-gate.json` → `params={min_tokens:100, ignore_identifiers:True, ignore_literals:True}`，`groups_total=785`、`actionable_total=10`、`excluded_total=775`、`allowlisted=10`、**`new_actionable=0`**、`new_actionable_baseline=0`（**历史证据；allowlisted=10 现按 must_fix 处理，不得当通过依据**）。

> 历史结论（P41 时点）：当时全部门禁 PASS（含白名单）；**按当前零容忍，layer/api/cpd 的白名单项均为 must_fix，当前门禁应 FAIL，归零后才恢复**。layout 公开面未变是历史事实。

## 2. allocator 公开类型布局 ABI 对照（P41 前 vs 当前）

方法：同一份 C++98 探针源码分别对两棵头树编译运行，逐行 diff sizeof/alignof（`g++ -std=c++98 -O0`，x86-64）。
- A 头树：`git archive 738f8a1 src/include` → `/tmp/p52-base/src/include`
- B 头树：当前 worktree `src/include`

探针：`/tmp/p52-layout-probe.cpp`；输出：`/tmp/p52-evidence/layout-base.txt`、`layout-current.txt`；
**`diff` 为空（`LAYOUT_IDENTICAL`）**。关键数值（A、B 完全一致）：

| 类型 | sizeof | alignof |
|---|---|---|
| `cxx14::allocator<char>` / `<int>` / `<double>` | 1 / 1 / 1 | 1 / 1 / 1 |
| `cxx14::allocator_traits<cxx14::allocator<int>>` | 1 | 1 |
| `cxx14::allocator_traits<cxx14::allocator<char>>` | 1 | 1 |
| `cxx14::allocator_traits<std::allocator<int>>` | 1 | 1 |
| `cxx14::shared_ptr<int>` / `<double>` | 16 / 16 | 8 / 8 |
| `cxx14::weak_ptr<int>` | 16 | 8 |
| `cxx14::unique_ptr<int>` | 8 | 8 |
| `_Sp_counted_base<_S_single>` / `<_S_mutex>` | 16 / 24 | 8 / 8 |
| `_Sp_counted_ptr_inplace<int, allocator<int>, _S_single>` | 24 | 8 |
| `_Sp_counted_ptr_inplace<double, allocator<double>, _S_single>` | 24 | 8 |
| `_Sp_counted_ptr_inplace<int, allocator<int>, _S_mutex>` | 24 | 8 |
| `_Sp_counted_ptr_inplace<int, allocator<int>, _S_atomic>` | 24 | 8 |

### allocate_shared 控制块布局（成员/基类/偏移级）

用 GCC 的类布局转储（`-fdump-lang-class`，同一探针、A/B 两棵头树）做成员级对照，脚本比对结果
（`/tmp/p52-evidence/class-layout-compare.log`）：

- 过滤后公共类：基线 165 个，当前 169 个；
- **165 个共有类布局完全一致**（size/align/base size/base align/基类偏移/`vptr` 槽位逐字相同）；
- 仅新增 **4 个无状态 helper 类**（P41 的探测/分派设施）：`__alloc_has_construct0`、`__alloc_has_destroy`、
  `__alloc_construct_dispatch0`、`__alloc_destroy_dispatch`，均 `size=1 align=1`、无数据成员、无 vptr；
- 现有 `_Sp_counted_ptr_inplace<...>`、`_Sp_counted_base<...>`、`shared_ptr/weak_ptr`、`allocator/allocator_traits`
  布局均未变化；控制块 vtable 槽位（7 项）与成员偏移不变。

> 结论：P41 只新增无状态模板 helper，未改变任何既有 allocator/traits/控制块/智能指针类型的布局或 ABI；
> `allocate_shared` 控制块布局与 P41 前一致。

## 3. 定向 container/memory/smart_ptr 行为回归（只跑既有测试，不增删）

构建 5 个既有目标并运行（`ctest -R 'layout_boundary|bug_align|memory_allocator_test|allocator_construct_destroy'`），
**5/5 PASS**（0.09s）：

| 测试 | 结果 |
|---|---|
| `cxx14_test_unit_smart_ptr_unique_ptr_layout_boundary_test`（既有布局测试，sizeof/偏移边界） | PASS |
| `cxx14_test_unit_smart_ptr_shared_ptr_bug_align_test`（over-aligned 控制块/对象对齐） | PASS |
| `cxx14_test_unit_memory_memory_allocator_test` | PASS |
| `cxx14_test_unit_smart_ptr_shared_ptr_allocator_construct_destroy_test`（P41 新增回归） | PASS |
| `cxx14_test_unit_container_container_allocator_construct_destroy_test`（P41 新增回归） | PASS |

日志：`/tmp/p52-evidence/targeted-tests.log`。

## 4. 范围与未做事项

- **未跑全量 ctest、未跑矩阵**；仅跑上述 5 个定向既有测试与门禁脚本。
- **未新增/删除测试**，未改库语义；`git status` 干净（本任务只新增本报告对应文档）。
- 当时无门禁失败，因此没有改 allowlist；**按当前零容忍，既有 allowlist 机制本身必须删除，历史“无须修补”不再是可接受口径**。
- P41 前→当前的头文件差异只有 `detail/container/allocator.hpp`、`detail/memory/allocator_traits.hpp`
  两文件（`git diff --stat 738f8a1..46657a5 -- src/include`）；其余为文档/快照 hash 同步，与 ABI 无关。

## 5. 明确风险/说明

1. ABI 对照是 **GCC 15.2 / x86-64 / `-std=c++98`** 单配置实测；MSVC/clang 的类布局未在本任务测量
   （P41 的 MSVC 分支只做语法/语义模拟，真机 MSVC 门禁仍待矩阵/工具链侧验证；P41 helper 无数据成员，
   预期不引入 ABI 差异，但未实测）。
2. 控制块成员偏移来自 GCC `-fdump-lang-class` 编译期转储，非运行时探针；与既有
   `unique_ptr_layout_boundary_test`（运行时/编译期边界）互补。
3. cpd 定向运行中 1 条白名单 entry 在扫描范围内 0 命中，属历史信息；**按当前零容忍，空/未命中白名单 entry 也要删除机制，不能视为通过依据**；全仓库 cpd 门禁仍 10/10 组命中（must_fix）。
4. 若后续再有 allocator 分派相关改动，应重跑本报告 §1/§2 命令；`--gate` 不得以 `cpd_allowlist.json` 作为通过基线——该文件是 must_fix 缺陷清单，归零后必须删除 allowlist 机制。
5. 白名单文件已全部删除；当前 cpd/layer/api 门禁真实 FAIL，必须修代码归零，不能登记豁免。
