# 1.0.3 公开面剔除报告（task-4）

> 任务：task-4「按已审计的 1.0.3 结论剔除本库多余公开面并对齐 GCC6.4 C++14 公开面」。
> 分支 `feat/103-prune`，基线 `main@9e39589b`；工作目录 `/home/wpx/桌面/tmp/cxx14-worktrees/103-prune`。
> 输入：`extra-audit.md`（41 行动作清单）、`classification-summary.md` / `classification-audit.md`、`classification/{core,runtime,meta-extensions,bitset}.csv`、`docs/test-contract/`。
> 生成日期：2026-12-15。

## 1. 结论摘要

- **执行范围 = extra-audit 41 行中的 39 行**：A 类真多余 2 行 + LEAK 内部误暴露 37 行（含 `nullptr_t` 1 行）。`functional_contract` 2 行（T1）按审计结论保留待 1.0.4 重构，未在本版改动。
- **target 公开面行数：4376 → 4337（−39）**。按名字路径口径的 target-only：**613 行 / 423 名字 → 574 行 / 391 名字（−39 行 / −32 名字）**，与动作清单 39 行一一对应，无新增公开名（`+0`）。
- 剩余 574 行 target-only **全部是政策项/非候选**：扩展模块 486（move 117、variadic 144、version 7、宏白名单 115 等）、TEST 2（`functional_contract`）、正常内部命名 2（`cxx14::detail`、`variadic` 前向声明）、reference 漏采/表示差异 84。**没有可执行的删除/迁移项**。
- `CXX14_ATOMIC_BASE` / `CXX14_ATOMIC_FLAG_BASE` / `atomic_contract` / `spinlock` / `invoke` / iterator B6 归一入口等契约登记设施**保留源码拼写与 ABI**（按任务约束，不做 detail 化）。
- `move` / `variadic` / `version` 是 README 与契约登记的扩展模块，**未删除、未改名**；仅在本报告口径中与 std C++14 兼容面分列。
- 默认 ctest **237/237 PASS**；tools pytest **1264 passed**、覆盖率 **100%**、`tools_audit --gate` PASS；`api_inventory_gate` PASS（报告已刷新）；新增负向用例全部 PASS。

## 2. 剔除前后 target 公开面

### 2.1 复现方法

```bash
cd /home/wpx/桌面/tmp/cxx14-worktrees/103-prune
# 前基线：从 HEAD（9e39589b）导出 include/ + tools/ 到临时树后抽取
mkdir -p /home/wpx/桌面/tmp/prune-before-tree
git archive HEAD include tools | tar -x -C /home/wpx/桌面/tmp/prune-before-tree
python3 tools/api_surface.py --repo /home/wpx/桌面/tmp/prune-before-tree \
  --surface target --formats csv --out-dir /home/wpx/桌面/tmp/prune-before \
  --data-dir /home/wpx/桌面/tmp/prune-before/data
# 后基线（当前工作树）
python3 tools/api_surface.py --repo . --surface target --formats csv \
  --out-dir /home/wpx/桌面/tmp/prune-after --data-dir /home/wpx/桌面/tmp/prune-after/data
```

基线抽取结果与仓库内已冻结的 `docs/API分析/api-surface/target.csv` 一致（均 4376 行），因此下表的“前”可直接对账。**本任务不覆盖仓库内 target.csv/reference.csv/diff 冻结件**：它们是 task-1/task-3 的审计输入基线，classification/differences 的行号仍指向该基线；1.0.4 重新生成差量时一并刷新。

### 2.2 总量

| 指标 | 剔除前 | 剔除后 | 变化 |
|---|---:|---:|---:|
| target.csv 数据行 | 4376 | 4337 | **−39** |
| target-only（名字路径口径）行 | 613 | 574 | **−39** |
| target-only 名字数 | 423 | 391 | **−32** |

### 2.3 按模块（target-only 行数）

| 模块 | 前 | 后 | 本版剔除 |
|---|---:|---:|---:|
| atomic | 122 | 111 | −11（L1 1 + L2 10） |
| chrono | 9 | 8 | −1（A1） |
| concurrency | 20 | 12 | −8（L3 7 + L4 1） |
| container | 10 | 8 | −2（L5 1 + L11 array 1） |
| error | 7 | 6 | −1（A2） |
| iterator | 41 | 40 | −1（L7） |
| smart_ptr | 8 | 5 | −3（L6 2 + L10 1） |
| tuple | 1 | 0 | −1（L11 tuple 1） |
| type_traits | 24 | 13 | −11（L8 10 + L9 1） |
| 其余 7 模块 | 不变 | 不变 | 0 |
| **合计** | **613** | **574** | **−39** |

### 2.4 剔除后 target-only 构成（574 行）

| 类别 | 行数 | 处置 |
|---|---:|---|
| 扩展模块（move/variadic/version） | 268 | 保留；README/契约登记 |
| 宏白名单残留面（detail/atomic/chrono/type_traits 等） | 115 | 保留；`cxx14.md` §7 白名单 |
| 契约登记兼容设施（`CXX14_ATOMIC_BASE`、`atomic_contract`、`spinlock`、`container::*`、`memory::*`、`invoke`、B6 等） | 88 | 保留；契约登记 |
| C++98 表示模拟（safe-bool、struct+_enum、tag 赋值） | 15 | 保留；文档化 |
| TEST 待重构（`functional_contract`） | 2 | 保留；1.0.4 统一移 `detail::functional` 并同步测试 |
| 正常内部命名（`cxx14::detail`、`variadic` 前向声明） | 2 | 保留 |
| reference 清单漏采/表示差异（NA） | 84 | 不动作；工具口径修复项 |
| **合计** | **574** | 无可执行删除项 |

## 3. 变更清单（逐项）

### 3.1 删除/内化的公开名（39 行）

| extra-audit | 原公开名 | 处理 | 现位置/拼写 | 行数 | 负向/证据 |
|---|---|---|---|---:|---|
| A1 | `cxx14::numeric_limits` | 删除 using | `::std::numeric_limits`（内部限定） | 1 | `tests/negative/chrono/neg_numeric_limits_not_exported.cpp` |
| A2 | `cxx14::string` | 删除 using | `::std::string`（公开签名同类型） | 1 | `tests/negative/error/neg_string_not_exported.cpp` |
| L1 | `CXX14_ATOMIC_FLAG_DATA_TYPE` | 移 detail | `detail::atomic::CXX14_ATOMIC_FLAG_DATA_TYPE` | 1 | `tests/negative/atomic/neg_atomic_flag_data_type_not_exported.cpp` |
| L2 | `atomic_pointer_ops`（4 成员 ×2 特化 + 主模板/特化） | 移 detail | `detail::atomic::atomic_pointer_ops` | 10 | `tests/negative/atomic/neg_atomic_pointer_ops_not_exported.cpp` |
| L3 | `native_t/create/join/detach/self/yield/time_t` | 删除顶层 using | 仅 `detail::concurrency::native_*` | 7 | `tests/negative/concurrency/neg_native_names_not_exported.cpp` |
| L4 | `execute_native_thread_routine` | 移 detail | `detail::concurrency::execute_native_thread_routine`（仍 static） | 1 | `tests/negative/concurrency/neg_execute_native_thread_routine_not_exported.cpp` |
| L5 | `container_adaptor_detail` | 移 detail | `detail::container::adaptor` | 1 | `tests/negative/container/neg_container_adaptor_detail_not_exported.cpp` |
| L6 | `unique_ptr_detail` 命名空间 + `::swap` | 移 detail | `detail::smart_ptr` | 2 | `tests/negative/smart_ptr/neg_unique_ptr_detail_not_exported.cpp` |
| L7 | `iterator_detail` | 移 detail | `detail::iterator` | 1 | `tests/negative/iterator/neg_iterator_detail_not_exported.cpp` |
| L8 | type_traits 探针 5 类（含 10 行） | 移 detail | `detail::type_traits` | 10 | `tests/negative/type_traits/neg_constructible_probes_not_exported.cpp` |
| L9 | `aligned_union::size_value` | private + `_M_` 内部名 | `aligned_union::_M_size_value`（private） | 1 | `tests/negative/type_traits/neg_aligned_union_size_value_not_exported.cpp` |
| L10 | `cxx14::nullptr_t` | 移 detail（标记类型） | `detail::smart_ptr::nullptr_t`（`shared_ptr/unique_ptr` 语义不变） | 1 | `tests/negative/smart_ptr/neg_nullptr_t_not_exported.cpp` |
| L11 | `tuple_element` 静态断言 typedef（array/tuple 各 1） | private + `_` 前缀 | 不进入公开面 | 2 | 行号随源码变化、名字前缀 `_` 被抽取器过滤；API surface 复算为 0 行 |
| **合计** | | | | **39** | |

### 3.2 测试与契约同步

- 新增 13 条负向用例（上表证据列），均先红（发现公开名仍可编译）后绿（内化后编译失败且 NEG-EXPECT/NEG-LINE 命中）。
- `tests/unit/type_traits/aligned_test.cpp`：删除对非标准 `size_value` 的公开断言；尺寸语义改由 `sizeof(aligned_union<...>::type)` 覆盖（契约 B32 只登记 `type`/`alignment_value`）。
- `tests/unit/smart_ptr/shared_ptr_test.cpp`：空指针构造从 `(cxx14::nullptr_t)0` 改为公开可写的 `0`（语义不变）。
- `tests/negative/error/neg_error_category_copy.cpp`：`cxx14::string` → `::std::string`（该用例仍按 error_category 私有拷贝构造失败）。
- 契约更新：`cxx14.md` §9 中央记录；各模块契约追加“1.0.3 公开面收缩”小节（chrono/error/atomic/concurrency/iterator/container-sequences/smart_ptr/type_traits），负向清单同步新增条目。
- `docs/API分析/api-inventory-report.md` 已按新 target 面刷新（`api_diff --umbrella --report`），`api_inventory_gate` PASS。

## 4. 保留项与未决项

| 项 | 处置 | 依据 |
|---|---|---|
| `move`/`variadic`/`version` | **保留**（扩展模块，计数 268 行） | README、`docs/API分析/14-move.md`、`20-variadic.md`、契约 move/variadic；任务明确“不要整体删除” |
| `CXX14_ATOMIC_BASE<T>` / `CXX14_ATOMIC_FLAG_BASE` / `atomic_contract` / `spinlock` / `CXX14_ATOMIC_*` 宏 | **保留源码拼写/ABI** | 契约 `atomic.md` A2/A21/A27/A28/A29/A31；任务明确“不擅自改 ABI/源码拼写；影响对齐先报 lead”。本版无对齐变化 |
| `CXX14_ATOMIC_FLAG_DATA_TYPE` | 移 `detail::atomic`（只改私有成员类型拼写，布局/对齐不变） | extra-audit L1；`sizeof/alignof(atomic_flag)` 由既有测试覆盖 |
| `functional_contract`（T1，2 行） | **保留待 1.0.4** | extra-audit §4.3：非纯测试专用（`future.hpp` 使用），移 detail 需同步 3 个测试；本版不静默改名 |
| `cxx14::get(_Ref_tuple)`（classification D，2 行） | **保留待 1.0.4** | 不在 extra-audit 1.0.3 41 行清单内；classification-summary §7.4/§8 C20 要求 1.0.4 以“分类∪audit”为准，本版不扩大范围 |
| `is_reference_wrapper` | 保留 | audit H5：1.0.4 再评估 |
| `move_detail` | 保留 | audit Q5：跨模块大改，独立任务 |
| 宏残留面（含 detail/ 来源 68 行） | 保留 | audit H6/P2：口径标注与白名单门禁，不删除 |
| 仓库内 `target.csv`/`reference.csv`/`diff/`/`classification/` 冻结件 | 不刷新 | task-1/3 审计输入基线；classification 行号依赖旧差异表；1.0.4 重新生成 |
| `example/reports/cpp-sort/repros/r16_string_not_covered.cpp` | 已同步为“字符串路径直接使用宿主 `std::string`”；PORTING C5 行注明 1.0.3 删除 `cxx14::string` | 不参与构建/测试；仅历史审计复现资产 |

## 5. 验证证据

| 项 | 命令 | 结果 |
|---|---|---|
| 默认 CMake 配置 | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug` | 成功，g++ 15.2.0 |
| 构建 | `cmake --build build -j2` | 100%，0 error |
| 默认 ctest | `ctest --test-dir build -j2` | **237/237 PASS（0 failed）** |
| tools pytest | `python3 -m pytest tools/tests -q` | **1264 passed** |
| tools 覆盖率 | `... --cov=tools --cov-branch ... --cov-fail-under=100` | **100.00%（行/分支）** |
| tools 审计 | `python3 tools/tools_audit.py --repo . --gate` | **PASS**（0 例外/0 CPD） |
| 新负向用例 | `python3 tools/run_negative_tests.py --repo . --filter not_exported --jobs 2` | **15/15 PASS**（13 新 + 2 既有） |
| 单头/聚合编译探针 | g++/clang++ `-std=c++98 -Wall -Wextra -fsyntax-only` | 全部 0 warning / 0 error |
| API inventory 门禁 | `python3 tools/api_inventory_gate.py --repo . --out-dir build/api-inventory` | **API INVENTORY GATE PASS** |
| API surface 抽取 | `python3 tools/api_surface.py --repo . --surface target --formats csv` | 4376 → 4337 行；target-only 613 → 574 |

## 6. 剩余差异 / 风险

- 剩余 574 行 target-only 均已在 §2.4 归类，无可执行删除项；下一步是把“扩展模块/宏白名单/内部契约面”从 std 兼容面统计中单列（audit P1/P2），属工具口径工作。
- `cxx14::get` 2 行与 `functional_contract` 2 行是仅剩的“内部设施公开化”项，均需 1.0.4 同步测试/契约后处理，本版未静默改名。
- `docs/API分析/api-surface/target.csv`/`diff/` 与 `classification/` 仍是剔除前基线；1.0.4 开始前需用本报告 §2.1 命令重跑差量，避免继续引用旧行号。
- 本版仅改公开名可见性/拼写，未改任何 `shared_ptr/unique_ptr` 运行语义、容器/算法/原子行为或 ABI；默认 ctest 与新增负向用例为回归证据。
