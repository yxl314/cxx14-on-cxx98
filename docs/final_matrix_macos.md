# macOS 最终矩阵执行报告（8 组）

- 日期：2026-12-03
- 基线：`main = 2937b68`；工作树 `/home/wpx/桌面/tmp/platform-team/m66`，分支 `platform/m66`
- 执行机：macOS 15.7.7（Darwin 24.6.0，x86_64，8 核）经 `ssh macos`
- 范围：macOS 2 工具链（Apple clang 17 / GNU g++-14）× 64 位 × 4 优化档 = **8 组**；
  32 位在该机**客观不存在**（组表未列，不是 `UNSUPPORTED`，也不计入通过证据）
- 执行器：`tools/cross_matrix/drive_matrix.sh --only macos`（本报告另修复其汇总 TSV 解析 bug，
  见 §5），`run_group.py` 单进程串行
- 结果：**8/8 组真实执行且 PASS，0 用例失败**；每组 86 个公开模块用例，合计 **688 次用例执行**
- 历史：`1e2da92` 时点的 macOS 8/8 DEP-FAIL（`__weak` 宏冲突）报告已被本结果取代；该失败
  根因及后续 5 轮被作废运行均留有归档（§6），不进本报告的通过证据。

## 1. 执行命令与组表核对

```bash
# 1) 先核对组表（不联网、不执行；理论 16，组表有效 8，P28 排除 0，组表未列 8）
tools/cross_matrix/drive_matrix.sh --only macos --dry-run \
  --results /home/wpx/桌面/tmp/final-matrix/macos

# 2) 真实执行（一机一锁、机器内逐组串行、run_group 单进程、--jobs 1）
tools/cross_matrix/drive_matrix.sh --only macos --jobs 1 \
  --results /home/wpx/桌面/tmp/final-matrix/macos
```

- 工具链：`/usr/bin/clang++`（Apple clang 17，链接 `-lc++abi`，组表已带）、
  `/usr/local/bin/g++-14`（GCC 14.4.0）；`python3` 为系统 3.9.6。
- 组表：`plan/macos.tsv` 共 8 行（clang64/gnu-gcc14-64 × Debug/O1/O2/O3）；
  `exclusions.tsv` 0 项；未列 8 项 = 32 位结构性不存在。
- 串行保证：`serial.log` + `macos.log` 的 `LOCK-WAIT`/`LOCK-ACQUIRED`（macOS 无 flock，
  mkdir 原子锁）/`GROUP-START`/`GROUP-END`/`HOST-DONE` UTC 时间戳；8 组依次串行，同机无并发。
- SSH 稳定性：按要求执行最多 3 次重试包装（banner/连接超时类才重试，且保留失败尝试），
  本次 **attempt=1 一次成功、无需重试**；`ssh_retries.log` 已随结果归档。

## 2. 真实结果（`summary.tsv`）

| 组 | 优化档 | pass | fail | total | warnings | elapsed(s) | status |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- |
| macos-clang64 | Debug | 86 | 0 | 86 | 0 | 111.1 | **PASS** |
| macos-clang64 | O1 | 86 | 0 | 86 | 0 | 149.2 | **PASS** |
| macos-clang64 | O2 | 86 | 0 | 86 | 0 | 166.8 | **PASS** |
| macos-clang64 | O3 | 86 | 0 | 86 | 0 | 161.1 | **PASS** |
| macos-gnu-gcc14-64 | Debug | 86 | 0 | 86 | 173 | 137.7 | **PASS** |
| macos-gnu-gcc14-64 | O1 | 86 | 0 | 86 | 181 | 148.3 | **PASS** |
| macos-gnu-gcc14-64 | O2 | 86 | 0 | 86 | 173 | 174.2 | **PASS** |
| macos-gnu-gcc14-64 | O3 | 86 | 0 | 86 | 173 | 191.8 | **PASS** |

- 8/8 组 `rc=0`；每组 JSON `pass=86 fail=0 total=86`；`fail.log` 仅含组头（无失败用例）；
- clang 组 warnings=0；gcc 组 173~181 条为基线 `-Wlong-long` 等 pedantic 告警（非错误，
  与库代码本次改动无关）；
- 总墙钟：`05:15:12Z` LOCK-ACQUIRED → `05:35:56Z` DONE（约 20m44s），8 组串行。

## 3. 串行/锁证据（节选自 `macos.log` / `serial.log`）

```text
[2026-12-03T05:15:12Z] LOCK-WAIT   host=macos lock=/Users/wpx/cxx14-p7-matrix.macos.lock
[2026-12-03T05:15:12Z] LOCK-ACQUIRED host=macos mode=mkdir pid=19966
[2026-12-03T05:15:12Z] GROUP-START host=macos label=macos-clang64-Debug opt=Debug
[2026-12-03T05:17:03Z] GROUP-END   host=macos label=macos-clang64-Debug opt=Debug rc=0
[2026-12-03T05:19:32Z] GROUP-END   host=macos label=macos-clang64-O1  opt=O1  rc=0
[2026-12-03T05:22:19Z] GROUP-END   host=macos label=macos-clang64-O2  opt=O2  rc=0
[2026-12-03T05:25:01Z] GROUP-END   host=macos label=macos-clang64-O3  opt=O3  rc=0
[2026-12-03T05:27:18Z] GROUP-END   host=macos label=macos-gnu-gcc14-64-Debug rc=0
[2026-12-03T05:29:47Z] GROUP-END   host=macos label=macos-gnu-gcc14-64-O1    rc=0
[2026-12-03T05:32:41Z] GROUP-END   host=macos label=macos-gnu-gcc14-64-O2    rc=0
[2026-12-03T05:35:53Z] GROUP-END   host=macos label=macos-gnu-gcc14-64-O3    rc=0
[2026-12-03T05:35:53Z] HOST-DONE   host=macos combos=8 fail=0
[2026-12-03T05:35:53Z] LOCK-RELEASE host=macos lock=/Users/wpx/cxx14-p7-matrix.macos.lock.d
[2026-12-03T05:35:56Z] host=macos DONE remote rc=0          # serial.log
```

无同机并发：锁获取到释放期间只有一个 `run_groups.sh`，8 组首尾相接（下一组 START 时间 =
上一组 END 时间）。

## 4. 与历史失败/作废轮次的关系

- `main = 1e2da92` 的历史报告：8 组 DEP-FAIL，根因 `__weak` 与 Darwin 预定义宏冲突
  （已在 `a7ef49c` 修复）；本报告为该历史报告被取代后的**最终有效结果**。
- 期间后续真实缺陷（非执行器/机器问题）由库负责人修复后各轮重跑，均已作废并归档：
  `unique_ptr` fancy pointer 与 nullptr 比较（`2eb7075`）、MinGW32 `__cxa_throw` 原型
  （`b1ba0cd`）、32 位宽原子撕裂（`e88ce45`）、原子类成员操作统一后端（`e5ae0ac`）、
  B4 原子兼容包装直连（`2937b68`）。最终仅 `2937b68` 这一轮作为通过证据。
- 被作废各轮保留在 `/home/wpx/桌面/tmp/final-matrix-invalidated/macos*`
  （`macos`、`macos-round2`、`macos-round3`、`macos-round4`、`macos-round5`）；
  每轮含 README 说明，**不得引用为通过证据**。

## 5. 执行器工具 bug（已修复，不影响库/测试结论）

- 现象：`drive_matrix.sh` 的 `plan_combos` 以 **TSV**（`label<TAB>opt`）写计划，但汇总阶段
  曾用 `while IFS='|' read -r label opt` 读取（按 `|` 分隔）→ `label` 带 tab、`opt` 为空，
  JSON 路径拼错，`summary.tsv` 把真实全部 PASS 的组合误报为 `MISSING`。
- 官方修复：`main = 0902fa2`（`tools/cross_matrix`，新增 `--summarize-only`）；最终
  `summary.tsv` 已用该驱动 `--summarize-only` 重建为 8/8 PASS（rc=0）。本报告成文时本地
  曾以等价的 `IFS=$'\t'` 补丁完成本轮汇总，结论与官方重建一致。
  这是**执行器汇总 bug，不是库/测试失败**；修复前一轮 b1ba0cd 的 8 组 JSON 实际全为
  `pass=86 fail=0`（归档在 `macos-round4`），但因该 bug 未作为有效汇总，故仍重跑了
  `2937b68` 全量轮，本报告只采用本轮数据。

## 6. 边界与未执行项

- 只执行 macOS 本机 8 组；未跑其它设备，未跑 32 位（客观不存在）、未跑 Linux/MSVC 全矩阵。
- 每轮复核皆真实执行：无 SKIP / 无 exclude 放行 / 无 allowlist / 无 baseline；
  `exclusions.tsv` 0 项，组表未列 8 项是 32 位结构性不存在，不计入通过。
- 只覆盖公开模块运行时用例（86/组）这一层；完整门禁（negative/layout/module/std_deps 等）
  由本机 CTest 承担，不在本报告范围。

## 7. 证据路径与提交

- 驱动日志：`/home/wpx/桌面/tmp/final-matrix/macos/macos.log`
- 汇总：`/home/wpx/桌面/tmp/final-matrix/macos/summary.tsv`
- 逐组 JSON：`/home/wpx/桌面/tmp/final-matrix/macos/macos/*.json`
  （`host/label/opt/cxx/flags/link_flags/pass/fail/total/warnings/elapsed/serial/results`）
- 组计划/排除：`/home/wpx/桌面/tmp/final-matrix/macos/plan/macos.tsv`、`exclusions.tsv`
- 串行/锁：`/home/wpx/桌面/tmp/final-matrix/macos/serial.log`、`macos.log`、`macos.console.log`
- SSH 重试记录：`/home/wpx/桌面/tmp/final-matrix/macos/ssh_retries.log`
- 运行元信息：`/home/wpx/桌面/tmp/final-matrix/macos/run_meta.txt`
- 驱动汇总修复：`tools/cross_matrix/drive_matrix.sh`（`main = 0902fa2`，含 `--summarize-only`）
- 报告更新：`docs/final_matrix_macos.md`、`docs/历史文档索引.md`
