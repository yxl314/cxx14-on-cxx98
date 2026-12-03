# Ubuntu 22.04 最终矩阵执行报告（16 组）

> **结论：Ubuntu22 16/16 组真实执行并 PASS，每组 86/86 用例，0 失败，0 排除，EXIT=0。**
> 源码实测基线为 `2937b68`；本报告的汇总/EXIT 使用 `0902fa2` 的 B5 工具修复做
> `--summarize-only` 重建（只改工具层，未重跑测试、未改库/测试）。

- 日期：2026-12-03
- 设备：`ubuntu22`（192.168.253.128，SSH 可达）
  - OS：Ubuntu 22.04.5 LTS，kernel `6.8.0-136-generic`，x86_64，4 核
  - g++ `11.4.0`，clang++ `14.0.0`，Python `3.10.12`
- 工作树：`/home/wpx/桌面/tmp/platform-team/m61`，分支 `platform/m61`
  - 矩阵源码基线：`2937b68`（B4 原子兼容包装修复；含此前 `2eb7075`/`e88ce45`/`b1ba0cd`/`e5ae0ac`）
  - 最终 worktree HEAD：`0902fa2`（仅 B5 矩阵汇总工具修复；用 `--summarize-only` 重建 summary/EXIT）
- 结果目录：`/home/wpx/桌面/tmp/final-matrix/ubuntu22`
- 执行器：`tools/cross_matrix/drive_matrix.sh`，远端 `run_group.py` 单进程、`--jobs 1`
- 测试范围：task-27 的 18 个公开模块目录（`src/tests/{unit,integration}/<module>/*_test.cpp`），
  本次发现 **86** 个测试 TU；16 组 = 2 编译器（g++/clang++）× 2 位宽（64/32，32 位用 `-m32`）×
  4 优化档（Debug/O1/O2/O3）。

## 1. 执行命令与 EXIT 口径

```bash
# 1) dry-run：核对 16 组、0 排除、0 未列
cd /home/wpx/桌面/tmp/platform-team/m61
tools/cross_matrix/drive_matrix.sh --only ubuntu22 \
  --results /home/wpx/桌面/tmp/final-matrix/ubuntu22 \
  --jobs 1 --dry-run
# → 理论 16，组表有效 16，P28 排除 0，组表未列 0

# 2) 真实执行（源码基线 2937b68；串行）
tools/cross_matrix/drive_matrix.sh --only ubuntu22 \
  --results /home/wpx/桌面/tmp/final-matrix/ubuntu22 --jobs 1
# 远端 05:16:38Z LAUNCH，05:42:56Z HOST-DONE combos=16 fail=0
# 远端 host rc=0；本地 driver 因 B5 summary 分隔符工具 bug 返回 EXIT=1（summary 全 MISSING）

# 3) 不重跑测试，仅重建 summary/EXIT（B5 工具修复）
cd /home/wpx/桌面/tmp/platform-team/m61
git reset --hard 0902fa2
tools/cross_matrix/drive_matrix.sh --only ubuntu22 \
  --results /home/wpx/桌面/tmp/final-matrix/ubuntu22 --summarize-only
# → summary 16 行全 PASS；rc=0，结果目录 EXIT=0
```

- **真实矩阵远端 host rc=0**：`HOST-DONE host=ubuntu22 combos=16 fail=0`，
  16 条 `GROUP-END ... rc=0`；`summary.tsv` 16 行 `PASS`。
- **本地 driver 的 EXIT=1 是工具层假失败**：`2937b68` 的 B5 汇总器分隔符 bug
  导致复制的 JSON 路径无法匹配、summary 全 `MISSING`；不是测试失败、不是跳过。
- `0902fa2` 的 `--summarize-only` 只从已有 16 个 JSON 重建 summary/EXIT，
  **未重新编译或运行任何测试**；重建后 `EXIT=0`。
- 结果目录同时保留 `EXIT`（0）、`EXIT.real-run`（记录真实 driver 1/远端 host 0 的原因）、
  `dry-run.log`、`summarize-only.log`、`serial.log`、`ubuntu22.log`、`summary.tsv`。

## 2. 16 组真实结果

| # | 工具链 | 位宽 | 优化档 | pass | fail | total | warnings | elapsed(s) | status |
|---|---|---|---:|---:|---:|---:|---:|---:|---|
| 1 | gcc 11.4 | 64 | Debug | 86 | 0 | 86 | 173 | 77.2 | PASS |
| 2 | gcc 11.4 | 64 | O1 | 86 | 0 | 86 | 181 | 82.9 | PASS |
| 3 | gcc 11.4 | 64 | O2 | 86 | 0 | 86 | 173 | 119.4 | PASS |
| 4 | gcc 11.4 | 64 | O3 | 86 | 0 | 86 | 173 | 124.2 | PASS |
| 5 | clang 14.0 | 64 | Debug | 86 | 0 | 86 | 0 | 78.0 | PASS |
| 6 | clang 14.0 | 64 | O1 | 86 | 0 | 86 | 0 | 104.2 | PASS |
| 7 | clang 14.0 | 64 | O2 | 86 | 0 | 86 | 0 | 118.7 | PASS |
| 8 | clang 14.0 | 64 | O3 | 86 | 0 | 86 | 0 | 112.2 | PASS |
| 9 | gcc 11.4 | 32 | Debug | 86 | 0 | 86 | 173 | 81.2 | PASS |
| 10 | gcc 11.4 | 32 | O1 | 86 | 0 | 86 | 181 | 95.5 | PASS |
| 11 | gcc 11.4 | 32 | O2 | 86 | 0 | 86 | 173 | 120.5 | PASS |
| 12 | gcc 11.4 | 32 | O3 | 86 | 0 | 86 | 174 | 116.6 | PASS |
| 13 | clang 14.0 | 32 | Debug | 86 | 0 | 86 | 0 | 78.5 | PASS |
| 14 | clang 14.0 | 32 | O1 | 86 | 0 | 86 | 0 | 91.5 | PASS |
| 15 | clang 14.0 | 32 | O2 | 86 | 0 | 86 | 0 | 87.3 | PASS |
| 16 | clang 14.0 | 32 | O3 | 86 | 0 | 86 | 0 | 89.2 | PASS |

- 合计 **1376/1376** 次用例执行通过；`fail=0`，无 RUN-FAIL/BUILD-FAIL。
- gcc 组的 warnings 是 C++98 `-pedantic` 下既有 `long long` 等告警（173–181），
  clang 组为 0；警告不是失败，也没有按警告白名单过滤。
- `clang32`/`gcc32` 使用 `-m32`；32 位多库与运行环境已具备（前置验证见
  [`docs/evidence/final_matrix_preflight.md`](evidence/final_matrix_preflight.md)）。

## 3. 串行、机器锁与排除证据

- `serial.log`：
  - `[2026-12-03T05:16:38Z] host=ubuntu22 LAUNCH remote ...`
  - `[2026-12-03T05:42:56Z] host=ubuntu22 DONE remote rc=0`
- `ubuntu22.log`：
  - `LOCK-WAIT host=ubuntu22 lock=/home/wpx/cxx14-p7-matrix.ubuntu22.lock timeout=21600s`
  - `LOCK-ACQUIRED host=ubuntu22 ... mode=flock pid=610315`
  - 16 组 `GROUP-START` → `GROUP-END` 按时间严格串行，无重叠；末尾 `HOST-DONE host=ubuntu22 combos=16 fail=0`
- 同一台 ubuntu22 机器只使用一个 `run_groups.sh` 和一个 `flock`；`drive_matrix.sh --jobs 1`，
  `run_group.py` 逐测试单进程执行，无同机并发。
- `exclusions.tsv` 只有表头（0 项）；`plan/ubuntu22.tsv` 16 行；无 allowlist/baseline/waiver/skip 参数或文件。
- 本轮结果目录中没有 SKIP/MISSING 行（B5 重建后 summary 16/16 PASS；重建前 MISSING 是工具 bug，见 §1）。

## 4. 失败分类与作废轮次

最终 16 组无失败。但最终矩阵过程中真实暴露并修复了以下库/工具缺陷；旧轮结果**仅作废并存档**，
不作为任何通过证据：

| 缺陷 | 分类 | 处理 | 作废证据保留位置 |
|---|---|---|---|
| `unique_ptr` fancy pointer 与 nullptr 比较使用 `!p`（`compare_ops.hpp eq_null_ptr`），无 bool 转换 → BUILD-FAIL | 真实库 bug | 修复 `2eb7075`；旧轮重建 | `/home/wpx/桌面/tmp/final-matrix-invalidated/ubuntu22` |
| 32 位宽 `atomic<long long>` 的 `AtomicSyncWide` 撕裂 `g_torn!=0` | 真实库 bug | 中间修复 `e88ce45` 不足，继续修复；最终 `2937b68` 全 PASS | `.../ubuntu22-round2`、`.../ubuntu22-round3`、`.../ubuntu22-round4`、`.../ubuntu22-round5` |
| MinGW32 `__cxa_throw` 原型（thiscall）ABI 缺口 | 真实平台 ABI bug | 修复 `b1ba0cd`；随最终 main 进入 Ubuntu22 复跑 | `.../ubuntu22-round3`、`.../ubuntu22-round4` |
| 原子兼容包装未统一走选中后端 | 真实库 bug | 修复 `e5ae0ac`/最终 `2937b68` | `.../ubuntu22-round4`、`.../ubuntu22-round5` |
| B5 矩阵 summary 分隔符 bug（本地复制 JSON 后 summary 全 MISSING，driver 假 EXIT=1） | 工具 bug，非库/测试 | 修复 `0902fa2`，`--summarize-only` 重建 | 当前结果目录 `EXIT.real-run` + `summarize-only.log` |

> 作废轮次目录在 `/home/wpx/桌面/tmp/final-matrix-invalidated/` 下，保留原始真实失败日志；
> 任何轮次的 PASS/FAIL 都不能代替当前最终 16 组结果。

## 5. 证据文件

结果目录：`/home/wpx/桌面/tmp/final-matrix/ubuntu22`

| 文件/目录 | 内容 |
|---|---|
| `summary.tsv` | 16 组 PASS 的汇总（pass/fail/total/warnings/elapsed/status） |
| `EXIT` | `0`（最终 summarize-only 的 driver 退出码） |
| `EXIT.real-run` | 记录真实 run driver=1 / 远端 host=0 / B5 工具假失败原因 |
| `serial.log` | LAUNCH/DONE UTC 时间戳 |
| `ubuntu22.log` | LOCK-WAIT/ACQUIRED、16 组 GROUP-START/END、HOST-DONE 串行证据 |
| `ubuntu22/` | 16 个 `ubuntu22-*.json` + `.log` + `.fail.log`，逐组真实 pass/fail 与耗时 |
| `plan/ubuntu22.tsv` | 16 组执行计划 |
| `exclusions.tsv` | 0 项排除 |
| `dry-run.log` | dry-run 16 组核对输出 |
| `summarize-only.log` | B5 `--summarize-only` 重建输出（rc=0） |

## 6. 复现

```bash
# 完整实跑（新工作树，主基线按实际矩阵源码提交）
tools/cross_matrix/drive_matrix.sh --only ubuntu22 \
  --results /home/wpx/桌面/tmp/final-matrix/ubuntu22 --jobs 1

# 仅对已有 JSON 重建 summary/EXIT（不跑测试）
tools/cross_matrix/drive_matrix.sh --only ubuntu22 \
  --results /home/wpx/桌面/tmp/final-matrix/ubuntu22 --summarize-only
```

## 7. 验收口径

- Ubuntu22：**16/16 真实执行 PASS，86/86 用例/组，fail=0，EXIT=0**。
- 组表有效 16、排除 0、未列 0；无 allowlist/baseline/waiver/skip。
- 同机严格串行（flock + 单进程 + `--jobs 1`），无同机并发。
- 本报告不修改库/测试代码；最终 worktree 的库/测试基线为 `2937b68`，`0902fa2` 只承载汇总工具修复。
