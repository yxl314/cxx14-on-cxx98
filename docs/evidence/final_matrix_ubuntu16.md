# 最终矩阵 Ubuntu 16.04（16/16 PASS）

- 基线：`main = 2937b68`（修复：原子兼容包装改为选中后端直连）
- 工作树：`/home/wpx/桌面/tmp/platform-team/m62`（分支 `platform/m62`）
- 执行环境：Ubuntu 16.04 远程机（`ssh ubuntu16`，gcc 5.4.0 / clang 3.8.0，`python3 = 3.5.2`）
- 范围：Ubuntu16 全 16 组（gcc64/gcc32/clang64/clang32 × Debug/O1/O2/O3），
  每台机器串行、`--jobs 1`，仅公开模块运行时用例。
- CentOS6 已从本任务拆出（task-131 并行执行）；本报告不包含 CentOS6 结论。

## 1. 命令与结果目录

```bash
cd /home/wpx/桌面/tmp/platform-team/m62
MATRIX_WORK=/home/wpx/桌面/tmp/cxx14-matrix-work \
  bash tools/cross_matrix/drive_matrix.sh --only ubuntu16 \
  --results /home/wpx/桌面/tmp/matrix-runs/task62-ubuntu16-2937b68 --jobs 1

# 发布到任务要求的桌面结果目录（不使用 /tmp）
cp -a /home/wpx/桌面/tmp/matrix-runs/task62-ubuntu16-2937b68/ubuntu16/. \
  /home/wpx/桌面/tmp/final-matrix/ubuntu16/
```

- 结果：**16/16 组 PASS，0 失败，0 排除（exclusions.tsv 为空）**
- 每组 `pass=86 fail=0 total=86`（公开模块测试 86 个 TU）
- 老编译器告警：**记录但不判失败** ——
  gcc 组每组 173 warnings（`long long`/匿名可变参数宏等 C++98 扩展告警）；
  clang 组每组 5 warnings（`-Wconstant-logical-operand` 等历史告警）。
- 串行证据：`ubuntu16.log` 内 `LOCK-ACQUIRED/LOCK-RELEASE` 与 16 组
  `GROUP-START/GROUP-END` UTC 时间戳；`HOST-DONE host=ubuntu16 combos=16 fail=0`。
- 未使用 `/tmp`：stage/lock/结果全部在 `/home/wpx/桌面/tmp/`。

## 2. 16 组真实结果

| label | opt | pass | fail | total | warnings | elapsed(s) | status |
|---|---|---|---:|---:|---:|---:|---|
| gcc64 | Debug | 86 | 0 | 86 | 173 | 47.6 | PASS |
| gcc64 | O1 | 86 | 0 | 86 | 173 | 56.4 | PASS |
| gcc64 | O2 | 86 | 0 | 86 | 173 | 84.3 | PASS |
| gcc64 | O3 | 86 | 0 | 86 | 173 | 84.7 | PASS |
| clang64 | Debug | 86 | 0 | 86 | 5 | 64.3 | PASS |
| clang64 | O1 | 86 | 0 | 86 | 5 | 71.1 | PASS |
| clang64 | O2 | 86 | 0 | 86 | 5 | 84.9 | PASS |
| clang64 | O3 | 86 | 0 | 86 | 5 | 86.0 | PASS |
| gcc32 | Debug | 86 | 0 | 86 | 173 | 60.4 | PASS |
| gcc32 | O1 | 86 | 0 | 86 | 173 | 73.7 | PASS |
| gcc32 | O2 | 86 | 0 | 86 | 173 | 93.7 | PASS |
| gcc32 | O3 | 86 | 0 | 86 | 173 | 87.8 | PASS |
| clang32 | Debug | 86 | 0 | 86 | 5 | 59.0 | PASS |
| clang32 | O1 | 86 | 0 | 86 | 5 | 71.3 | PASS |
| clang32 | O2 | 86 | 0 | 86 | 5 | 86.4 | PASS |
| clang32 | O3 | 86 | 0 | 86 | 5 | 88.3 | PASS |

逐组原始证据（桌面，不提交）：
`/home/wpx/桌面/tmp/final-matrix/ubuntu16/`
—— `ubuntu16-<label>-<opt>.json/.log/.fail.log`、`summary.tsv`、`serial.log`、
`ubuntu16.log`、`exclusions.tsv`、`driver.stdout.log`。

## 3. 汇总器 quirk（如实记录，不影响 16/16 事实）

- `drive_matrix.sh` 本次对每台机器的结果采集正常（16 个 JSON 均落盘），但其
  `summary.tsv` 生成阶段把全部组合标成 `MISSING`（JSON 实际存在，
  `HOST-DONE ... fail=0`），导致 driver 退出码 `rc=1`。
- 本报告以逐组 JSON + `ubuntu16.log` 的 `HOST-DONE` 为权威证据，并按这 16 个
  JSON 重建了 `summary.tsv`（16 行全 PASS）；未改动库或测试，也未用该 quirk
  作为放行。汇总器路径判定问题建议另开工具修复任务。

## 4. 历史无效轮次

修复前轮次保存在（不删除、不作为通过证据）：
`/home/wpx/桌面/tmp/final-matrix-invalidated/ubuntu16-round2/`、
`.../ubuntu16-round3/`、`.../ubuntu16-round4/`、`.../ubuntu16-round5/`。
