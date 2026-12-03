# Ubuntu26 最终矩阵执行报告（16 组）

- 日期：2026-12-03
- 库/测试基线：`main = 2937b68`（最终库/测试代码；修复 32 位原子兼容包装）
- 汇总工具基线：`main = 0902fa2`（仅 `tools/cross_matrix` 的 summary 分隔符修复；库/测试未变）
- 工作树：`/home/wpx/桌面/tmp/platform-team/m60`（分支 `platform/m60`，执行前 reset 到 `2937b68`；summary 重建时 reset 到 `0902fa2`）
- 执行机：Ubuntu 26.04.1 LTS，x86_64，8 核；g++ 15.2.0 / clang++ 22.1.2；Python 3.14.4
- 范围：**task-27 公开模块测试**，`run_group.py` 的 `PUBLIC_TEST_DIRS` 18 个公开模块；不含 detail/composite/numeric/smoke 等
- 结果：**16/16 组真实 PASS**，每组 `pass=86 fail=0 total=86`；总计 **1376/1376 用例 PASS**
- honor：按 lead 指示已拆到 task-130，本任务**未启动 honor**，不提供 honor 通过证据

## 1. 执行命令与串行口径

```bash
# 真实执行（本机 ubuntu26；一机一组、单进程、--jobs 1）
CXX14_MATRIX_WORK=/home/wpx/桌面/tmp/cxx14-matrix-work-m60-r6 \
TMPDIR=/home/wpx/桌面/tmp/gcc-tmp-m60-r6 \
tools/cross_matrix/drive_matrix.sh --only ubuntu26 \
  --results /home/wpx/桌面/tmp/final-matrix/ubuntu26 --jobs 1
```

- 组表：gcc64 / clang64 / gcc32 / clang32 × Debug/O1/O2/O3 = **16 组**；
- 机器锁：`/home/wpx/桌面/tmp/cxx14-matrix-work-m60-r6/locks/ubuntu26.lock`，
  `LOCK-ACQUIRED mode=flock pid=649978`；组间 `GROUP-START/GROUP-END` 串行；
- `run_group.py` 单进程编译并逐用例运行，无同机并发；
- 结果目录：`/home/wpx/桌面/tmp/final-matrix/ubuntu26`（桌面持久路径，未使用 `/tmp` 作为结果/构建目录；编译器内部临时文件设 `TMPDIR` 到桌面）。
- 实际每组 86 个运行时测试，与当前公开 C++98 测试发现数一致。

## 2. 结果（summary.tsv 真实值）

| 组 | Debug | O1 | O2 | O3 |
|---|---:|---:|---:|---:|
| gcc64 | 86/86 | 86/86 | 86/86 | 86/86 |
| clang64 | 86/86 | 86/86 | 86/86 | 86/86 |
| gcc32 | 86/86 | 86/86 | 86/86 | 86/86 |
| clang32 | 86/86 | 86/86 | 86/86 | 86/86 |

- 16 行 `summary.tsv` 全部 `status=PASS`，`fail=0`，无 MISSING；
- 2 组 (gcc64-O1、gcc32-O1) 有 **8 条测试源码告警**
  `-Wmismatched-new-delete`（`unique_ptr_bug_exception_safety_test.cpp` 的 test-only 告警），
  不是库告警，也不影响 PASS；
- `HOST-DONE host=ubuntu26 combos=16 fail=0`。

## 3. 汇总工具 bug 与 summary 重建

本次测试全部真实执行完成（`HOST-DONE combos=16 fail=0`），但旧 summary 工具使用 `|`
分隔读取 TAB plan，导致 16 行全部误报 `MISSING`，driver 原退出码为 **1**。
该原始退出码已保留为 `EXIT.summary-bug`，不会隐藏。

按 lead 指示，仅把工作树 reset 到 `0902fa2`（仅 tools 修复，库/测试与 2937b68 相同）后执行
**--summarize-only**（不重跑测试）：

```bash
git reset --hard 0902fa2
tools/cross_matrix/drive_matrix.sh --only ubuntu26 \
  --results /home/wpx/桌面/tmp/final-matrix/ubuntu26 --summarize-only
# rc=0
```

重建后 `summary.tsv` 16 行全部真实数字/`PASS`；最终 `EXIT=0`。
证据：`EXIT`（0）、`EXIT.summary-bug`（原始 1）、`EXIT.summarize-only.rc`（0）。

## 4. 归档的作废轮次（保留，不用于通过证据）

最终结果目录之外的历史轮次均保留在：

- `/home/wpx/桌面/tmp/final-matrix-invalidated/ubuntu26`（首轮，b074bb7 fancy pointer 空比较 bug）；
- `.../ubuntu26-round2`（2eb7075，32 位原子撕裂复现轮）；
- `.../ubuntu26-round3`（e88ce45 后轮次，因后续 ABI 修复未完成）；
- `.../ubuntu26-round4`（b1ba0cd，32 位原子撕裂仍复现轮）；
- `.../ubuntu26-round5`（e5ae0ac 后轮次，因 2937b68 原子兼容包装修复未完成）。

这些目录作为失败/中断证据保留，**不是**通过结果；最终仅 `final-matrix/ubuntu26` 的
`2937b68` 库/测试 + `0902fa2` summary 工具结果计入通过。

## 5. 证据路径

- 结果目录：`/home/wpx/桌面/tmp/final-matrix/ubuntu26/`
  - `summary.tsv`、`serial.log`、`exclusions.tsv`、`plan/ubuntu26.tsv`
  - `ubuntu26.log`（锁/组串行/`HOST-DONE`）、`ubuntu26.console.log`
  - 每组合 `ubuntu26/ubuntu26-<组>-<opt>.json` / `.log`；
  - `EXIT=0`、`EXIT.summary-bug=1`、`EXIT.summarize-only.rc=0`、`run_meta.txt`
- 本仓库归档证据：
  - [`docs/evidence/final_matrix_ubuntu26_summary.tsv`](evidence/final_matrix_ubuntu26_summary.tsv)
  - [`docs/evidence/final_matrix_ubuntu26_serial.log`](evidence/final_matrix_ubuntu26_serial.log)
  - [`docs/evidence/final_matrix_ubuntu26_run_meta.txt`](evidence/final_matrix_ubuntu26_run_meta.txt)
  - [`docs/evidence/final_matrix_ubuntu26_exit.txt`](evidence/final_matrix_ubuntu26_exit.txt)

## 6. 边界

- 本报告只覆盖 Ubuntu26 本机 16 组；其它设备与 honor（task-130）不在本任务范围；
- 只跑 task-27 公开模块运行时测试，未跑 detail 测试、negative/layout/module/std_deps 等本机门禁（由其它任务负责）；
- 未修改库/测试；无 allowlist/baseline/skip/waiver；未伪造排除或通过。
