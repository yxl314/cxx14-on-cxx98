# 最终矩阵：CentOS6 16 组真实结果（task-131）

> **结论：CentOS6 16/16 组真实执行且全部 PASS（每组 86/86），无 allowlist/skip/排除。**
> 测试代码基线 `2937b68`（含 B1–B4 全部库修复）；汇总工具基线 `0902fa2`（B5 工具 bug 修复，仅重建 summary，未重跑测试）。
> 结果目录：`/home/wpx/桌面/tmp/final-matrix/centos6/`。

## 1. 执行信息

| 项 | 值 |
| --- | --- |
| 设备 | CentOS 6.10 x86_64（gcc 4.4.7 / clang 3.4.2 / python 3.11.18） |
| 测试代码基线 | `2937b68`（`src/` 快照；含 B1 fancy-pointer、B2 宽原子两处修复、B3 MinGW32、B4 atomicity 兼容包装） |
| 工具基线 | `0902fa2`（B5 汇总器修复 + `--summarize-only`） |
| 执行命令 | `tools/cross_matrix/drive_matrix.sh --only centos6 --results /home/wpx/桌面/tmp/final-matrix/centos6 --jobs 1` |
| 执行时间 | 2026-12-03T05:15:22Z → 05:36:12Z（约 20m50s） |
| 串行口径 | 单机机器锁 `flock` + `GROUP-START/END`；`--jobs 1`；同机单组合、单测试 |
| 结果 | **16/16 PASS**（每条 86/86，fail=0）；`EXIT=0`（经 summarize-only 重建） |

## 2. 逐组合结果（summary.tsv，真实 JSON 重建）

| label | Debug | O1 | O2 | O3 |
| --- | --- | --- | --- | --- |
| gcc64 | 86/86 PASS | 86/86 PASS | 86/86 PASS | 86/86 PASS |
| clang64 | 86/86 PASS | 86/86 PASS | 86/86 PASS | 86/86 PASS |
| gcc32 | 86/86 PASS | 86/86 PASS | 86/86 PASS | 86/86 PASS |
| clang32 | 86/86 PASS | 86/86 PASS | 86/86 PASS | 86/86 PASS |

- 旧编译器告警按口径**记录但不判失败**：clang 3.4.2 各组 245 条（匿名可变参数宏等旧编译器告警），gcc 4.4.7 各组 0 条；所有告警不影响编译/链接/运行 PASS。
- 16 个组合的 `GROUP-END ... rc=0` 全部在 `centos6.log`；`HOST-DONE host=centos6 combos=16 fail=0`；机器锁 `LOCK-WAIT/LOCK-ACQUIRED(mode=flock)/LOCK-RELEASE` 时间戳齐全（`2026-12-03T05:16:01Z`→`05:36:05Z`）。
- 排除清单为空（`exclusions.tsv` 只有表头；理论 16 = 组表有效 16，组表未列 0）。

## 3. B5 工具 bug（非库 bug；已由 main 修复，测试未重跑）

- 现象：本机首跑（工具 `2937b68`）16 组全部 `GROUP-END rc=0`、16 个 per-group JSON 均 `pass=86 fail=0`，但 `drive_matrix.sh` 的 summary 汇总全部 `MISSING`，驱动退出 1。
- 根因：`plan_combos()` 写 plan tsv 用 **TAB** 分隔，而汇总循环误用 `IFS='|'` 读取 → `label` 吞掉整行、`opt` 为空 → JSON 路径错 → 全 MISSING → `SUMMARY_FAIL=1`。属**工具 bug**，与库/测试无关。
- 修复：main `8fc87b7`（汇总 JSON 路径）＋ `0902fa2`（分隔符 `IFS=$'\t'`、flat/nested 路径回退、新增 `--summarize-only`）。
- 处置（按 lead 指示）：**不重跑 16 组测试**，用
  `tools/cross_matrix/drive_matrix.sh --only centos6 --results /home/wpx/桌面/tmp/final-matrix/centos6 --summarize-only`
  从既有真实 JSON 重建 summary（rc=0），并把结果目录 `EXIT` 写为 `0`；`summarize-only.log` 保留完整重建输出。
  原 run 的 `EXIT=1` 是 B5 假失败；测试结果本身有效（真实编译+运行，JSON 逐组 86/86）。

## 4. 与前面 bug 的关系

本轮（`2937b68`）是 B1–B4 全部修复后的重跑，结果同时验证了：

- **B4**（`atomicity.hpp` 无内建编译器 shim 名不匹配）：此前 CentOS6 的 gcc64/gcc32/clang32 共 12 组 DEP-FAIL；
  本轮这 12 组全部 86/86 PASS，B4 修复有效（`2937b68`）。
- B1/B2/B3 的修复在本轮所有组合中亦均通过（fancy-pointer、宽原子、MinGW32 不受影响）。
- 证据留存：B1–B4 失败现场在 `/home/wpx/桌面/tmp/final-matrix/bug-evidence-2026-12-03-*/`；
  作废轮次归档在 `/home/wpx/桌面/tmp/final-matrix-invalidated/`。

## 5. 附件（证据路径）

| 路径 | 内容 |
| --- | --- |
| `final-matrix/centos6/summary.tsv` | 16 组 PASS 汇总（真实 JSON 重建） |
| `final-matrix/centos6/centos6/*.json` | 16 个组合的逐用例 JSON（各 86/86） |
| `final-matrix/centos6/centos6/*.log` / `*.fail.log` | 各组完整日志；fail.log 均为 `(no failures)` |
| `final-matrix/centos6/centos6.log` | 机器锁/串行时间戳、GROUP-START/END、HOST-DONE |
| `final-matrix/centos6/serial.log` | LAUNCH/DONE（`remote rc=0`） |
| `final-matrix/centos6/EXIT` | `0`（summarize-only 重建后） |
| `final-matrix/centos6/run_meta.txt` | 测试基线 `2937b68`、工具基线 `0902fa2`、summarize-only 记录 |
| `final-matrix/centos6/plan/centos6.tsv` | 16 组计划（TAB 分隔） |
| `final-matrix/centos6/summarize-only.log` | B5 修复后 summary 重建过程（rc=0） |

## 6. 复现

```bash
# 测试矩阵（已在 2937b68 执行一次；结果有效，未重跑）
tools/cross_matrix/drive_matrix.sh --only centos6 \
    --results /home/wpx/桌面/tmp/final-matrix/centos6 --jobs 1

# B5 修复后仅重建 summary（不执行测试）
tools/cross_matrix/drive_matrix.sh --only centos6 \
    --results /home/wpx/桌面/tmp/final-matrix/centos6 --summarize-only
```

本报告只记录真实执行/重建结果；无跳过、无 allowlist、无排除项，未把任何失败写成通过。
