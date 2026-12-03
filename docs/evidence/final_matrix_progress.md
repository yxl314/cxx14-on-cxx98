# 最终矩阵 interim 进度（task-26）

> 快照时间：**2026-12-03T14:54+08:00**（Win11 clang32 已补验完成；`honor4d` 仍在进行中，完成前不写整体 PASS）。
> 结论：**已完成 88 组真实 PASS（每组 86/86，含 Win11 clang32 4 组）+ MSVC 独立 2 组 172/172；
> 仅待补 honor 8 组（进行中）。** 未完成项一律标注“进行中/待补”，不写整体 PASS。
> 证据根：`/home/wpx/桌面/tmp/final-matrix/`。本文件随矩阵收尾更新。

## 1. 总览

| 设备 | 有效/目标 | 已完成 | 结果 | EXIT | summary 路径 | JSON 路径 | 串行/日志 | 状态 |
|---|---:|---:|---|---|---|---|---|---|
| ubuntu26 | 16 | 16 | 16/16 PASS（每组 86/86） | `0` | `final-matrix/ubuntu26/summary.tsv` | `final-matrix/ubuntu26/ubuntu26/*.json`（16 个） | `final-matrix/ubuntu26/{serial.log,ubuntu26.log,plan/ubuntu26.tsv}` | ✅ 已完成 |
| ubuntu22 | 16 | 16 | 16/16 PASS（每组 86/86） | `0` | `final-matrix/ubuntu22/summary.tsv` | `final-matrix/ubuntu22/ubuntu22/*.json`（16） | `final-matrix/ubuntu22/{serial.log,plan/}` | ✅ 已完成 |
| ubuntu16 | 16 | 16 | 16/16 PASS（每组 86/86） | `0`（`ubuntu16/EXIT`） | `final-matrix/ubuntu16/summary.tsv` | `final-matrix/ubuntu16/ubuntu16/*.json`（16） | `final-matrix/ubuntu16/{serial.log,driver.stdout.log}` | ✅ 已完成 |
| centos6 | 16 | 16 | 16/16 PASS（每组 86/86） | `0` | `final-matrix/centos6/summary.tsv` | `final-matrix/centos6/centos6/*.json`（16） | `final-matrix/centos6/{serial.log,centos6.log,plan/centos6.tsv}` | ✅ 已完成 |
| macos | 8 | 8 | 8/8 PASS（每组 86/86） | `0`（`macos/EXIT`） | `final-matrix/macos/summary.tsv` | `final-matrix/macos/macos/*.json`（8） | `final-matrix/macos/{serial.log,macos.log}` | ✅ 已完成 |
| win11-mingw | 16（MinGW 12 + clang32 4） | 16 | 16/16 PASS（每组 86/86；MinGW 12 + clang32 4） | `0` | `final-matrix/win11-mingw/summary.tsv`；clang32 见 `final-matrix/win11-clang32/summary.tsv` | `win11-mingw/win11/*.json`（12）；`win11-clang32/out/*.json`（4） | `win11-mingw/{serial.log,win11.log}`；`win11-clang32/clang32.console.log` | ✅ 已完成 |
| win11-msvc | 2（x64/x86） | 2 | **172/172 PASS**（native 152 + win32-emulation 20 单列） | `0` | `final-matrix/win11-msvc/summary` | `final-matrix/win11-msvc/{run_results.txt,build_results.txt}` | `final-matrix/win11-msvc/{run_matrix.log,run_meta.txt}` | ✅ 已完成（独立 harness） |
| honor | 8 | 1 | **进行中**：`honor-gcc64-Debug` 已 PASS 86/86（`06:44:16Z`），`gcc64-O1` 运行中；目录中 summary/EXIT 为重启前遗留占位，不作结果 | 未生成（`EXIT=1` 遗迹） | 未生成 | 未生成 | `final-matrix/honor/{serial.log,honor.log,plan/honor.tsv}` | 🟡 进行中（不写整体 PASS） |
| win11-clang32 | 4 | 4 | **4/4 全 PASS（每组 86/86）** | `0` | `final-matrix/win11-clang32/summary.tsv` | `final-matrix/win11-clang32/out/*.json`（4） | `final-matrix/win11-clang32/{clang32.console.log,run_meta.txt}` | ✅ 已完成（commit `322377a`） |

- 已完成矩阵合计：**88 组 × 86 = 7568 次真实用例执行，全 PASS（0 fail）**；
  pass 行数核对：Ubuntu16/22/26、CentOS6 各 16×86=1376；macOS 8×86=688；Win11 MinGW 12×86=1032；
  Win11 clang32 4×86=344。
- 每组 JSON 均 `fail=0 total=86`；旧编译器告警按口径记录不判失败（CentOS6 clang 245 条/组等）。
- 排除清单：macOS 32 位 8 + honor 32 位 8 = **16 组**（客观不存在；不计入通过）；
  Win11 clang32 4 组已补验通过（86/86 ×4，EXIT=0，commit `322377a`），从排除清单移除；有效目标 96。

## 2. 已完成设备明细（真实数字，来自 summary.tsv / per-group JSON）

### 2.1 Ubuntu26 / Ubuntu22 / Ubuntu16

| 设备 | gcc64 | clang64 | gcc32 | clang32 |
|---|---|---|---|---|
| ubuntu26 | 4 档全 PASS（86/86） | 4 档全 PASS | 4 档全 PASS | 4 档全 PASS |
| ubuntu22 | 4 档全 PASS（86/86） | 4 档全 PASS | 4 档全 PASS | 4 档全 PASS |
| ubuntu16 | 4 档全 PASS（86/86） | 4 档全 PASS | 4 档全 PASS | 4 档全 PASS |

### 2.2 CentOS6（gcc 4.4.7 / clang 3.4.2）

- 16/16 组 PASS（gcc64/clang64/gcc32/clang32 × Debug/O1/O2/O3，每组 86/86）；
- 原始 driver 曾因 B5 工具 bug 汇总 `MISSING` 而 rc=1；修复后用 `--summarize-only` 重建
  （`final-matrix/centos6/summarize-only.log`，未重跑测试），`EXIT=0`。

### 2.3 macOS

- 8/8 组 PASS：clang64 ×4、gnu-gcc14-64 ×4；每组 86/86；`EXIT=0`（原 driver rc=1 为 B5，已重建）。

### 2.4 Win11 MinGW

- 12/12 组 PASS：mingw-gcc64 ×4、mingw-gcc32 ×4、mingw-clang64 ×4；每组 86/86；`EXIT=0`。
- 原 rc=1 为 B5 汇总 bug；`win11-mingw.summarize.log` 记录重建（未重跑测试）。

### 2.5 Win11 MSVC（独立单列，不混入 84）

- x64：tests=86，compile/link/run 全 PASS（native 76 + win32-emulation 10）；
- x86：tests=86，compile/link/run 全 PASS（native 76 + win32-emulation 10）；
- 合计 **172/172 PASS**，`run_timeout=0`、`compile_fail=0`、`link_fail=0`；
  `public_matrix_pass=152`（native only，emulation 单列不计入）。
- 结果树：`final-matrix/win11-msvc/{summary,run_results.txt,build_results.txt,win32_emulation.txt,EXIT}`；
  `run_meta.txt`：`commit=feeb948`（基于 `0902fa2`，库代码同 `2937b68`）。

## 3. 进行中（不写 PASS）

### 3.1 honor（8 组，R7，库基线 `36fe541`）

- 组合：gcc64 + clang64 × {Debug,O1,O2,O3}；32 位 8 组客观排除。
- 干净重启（honor4d）：`2026-12-03T14:31:15+08:00`（`[06:31:15Z] LAUNCH`），新 remote root
  `cxx14-matrix-work-j4`；`[06:31:16Z] HOST-START` → `LOCK-ACQUIRED(mode=flock)` →
  `GROUP-START honor-gcc64-Debug`；旧重叠尝试归档 `final-matrix-invalidated/honor-{overlap,cwd,sshfail}-*`。
- 快照（14:54+08:00）：`honor-gcc64-Debug` **已真实 PASS 86/86**（`06:44:16Z`，777.2s），当前
  `honor-gcc64-O1` 运行中；已完成 1/8 组，剩余 7 组。目录中 `summary.tsv` 全 MISSING、`EXIT=1`
  为**重启前遗留占位**；整体尚未完成，不写 PASS；结束后用 `--summarize-only` 重建 summary/EXIT。
- 工具：`04707b3`（受控并发 4 编译线程；测试仍串行）。
- 证据：`final-matrix/honor/{honor.log,serial.log,plan/honor.tsv,exclusions.tsv}`。

### 3.2 Win11 clang32 补验（已完成，R7，commit `322377a`）

- 组合：clang32 × {Debug,O1,O2,O3}；**4 组全部 PASS 86/86，EXIT=0**（`06:43:43Z`–`06:51:25Z`，串行）。
- 工具链：clang 23.1.5 编译/汇编（`--target=i686-w64-mingw32` + mingw32 sysroot），`/mingw32/bin/g++.exe` 负责链接；
  链接显式 `-m32`、剥 `-B C:/msys2/mingw32/lib`、编译侧去 GCC 16.2 intrinsic 头目录；运行前 `PATH` 加 `/mingw32/bin`。
  wrapper：`/home/wpx/桌面/tmp/cxx14-clang32-stage/{wrap.c,run_clang32.sh}`。
- 失败历史保留：首轮 EH 未启用 `51/86`、次轮 wrapper 剥 `--target` 导致 `0/86`，最终轮才 PASS；`out/*.log`/`run_meta.txt` 留档。
- 证据：`final-matrix/win11-clang32/{summary.tsv,EXIT,clang32.console.log,out/*.json}`；
  报告 `docs/final_matrix_win11_clang32.md`（`platform/m132`，`322377a`，待合入 main）。

## 4. 证据完整性与处置说明

1. **B5 工具 bug（非库 bug）**：R6 各设备真实 86/86、`GROUP-END rc=0`，但 summary 全 MISSING、
   driver 假失败 rc=1；修复 `8fc87b7`+`0902fa2` 后用 `--summarize-only` 重建 summary/EXIT，
   **未重跑测试**。原始 rc=1 证据保留：`ubuntu16.EXIT`、`ubuntu22/EXIT.real-run`、
   `ubuntu26/EXIT.summary-bug` 等。
2. **Ubuntu16/macOS 证据补齐**：`final-matrix/{ubuntu16,macos}/SUMMARIZE-ONLY.md` 记录原因、
   命令与 rc=0；`EXIT=0` 由重建写入（未重跑测试）。
3. **轮次**：R1–R5 作废（B1–B4 证据），R6 为已完成 x86/x64 结果的有效基线（库 `2937b68`；
   B6 只影响 AArch64、hash 对比非 AArch64 输出一致，故无需重跑）；R7 为 honor 从 `36fe541` 重跑；
   Win11 clang32 为同轮补验。详见 `final-matrix/ROUNDS-INVALIDATION.md`。
4. **Bug 台账**：库 bug B1/B2/B3/B4/B6 + 工具 bug B5（非库 bug），修复 commit 与证据见最终报告 §6。
5. **零容忍**：无 allowlist/baseline/waiver/skip；未执行/未通过项均不写成通过。

## 5. 收尾待补（阻断最终完成的项）

1. honor 8 组完成：需 `summary.tsv`（全部 PASS）+ `EXIT=0` + `serial.log`/`honor.log` 完整时间戳；
2. 回填最终报告（`docs/底层穿透与重复造轮子收敛报告.md`）§1.2/§2/§3/§4 与总数字（honor 完成后）；
3. 最终 main（当前 `04707b3` 或收尾 commit）静态门禁复跑由 task-26 执行（`run_all.py` + `--selftest` +
   Windows `api_guard` wrapper），记录真实输出；待 main 冻结后进行。
4. Win11 报告 `docs/final_matrix_win11{,_clang32}.md`（`1e5ecf3`/`322377a`）待合入 main。
