# 最终矩阵进度（task-26 最终）

> 快照时间：**2026-12-03T16:15+08:00**。**全部完成：有效矩阵 96/96 PASS（每组 86/86，共 8256 次用例执行）
> + Win11 MSVC 独立 2 组 172/172（native 152 + win32-emulation 20 单列）= 96 + 2 = 98。**
> 无进行中/待补项。原始结果目录在 `/home/wpx/桌面/tmp/final-matrix/`（可能被清理）；
> 关键 summary/EXIT/serial 副本已提交到 `docs/evidence/final_matrix_final_summaries/`。

## 1. 总览（全设备）

| 设备 | 有效组合 | 已完成 | 结果 | EXIT | summary | JSON | 串行证据 | 状态 |
|---|---:|---:|---|---|---|---|---|---|
| ubuntu26 | 16 | 16 | 16/16 PASS（每组 86/86） | `0` | `final-matrix/ubuntu26/summary.tsv` | `final-matrix/ubuntu26/ubuntu26/*.json`（16） | `final-matrix/ubuntu26/{serial.log,ubuntu26.log}` | ✅ |
| ubuntu22 | 16 | 16 | 16/16 PASS（每组 86/86） | `0` | `final-matrix/ubuntu22/summary.tsv` | `final-matrix/ubuntu22/ubuntu22/*.json`（16） | `final-matrix/ubuntu22/{serial.log,ubuntu22.log}` | ✅ |
| ubuntu16 | 16 | 16 | 16/16 PASS（每组 86/86） | `0` | `final-matrix/ubuntu16/summary.tsv` | `final-matrix/ubuntu16/ubuntu16/*.json`（16） | `final-matrix/ubuntu16/serial.log` | ✅ |
| centos6 | 16 | 16 | 16/16 PASS（每组 86/86） | `0` | `final-matrix/centos6/summary.tsv` | `final-matrix/centos6/centos6/*.json`（16） | `final-matrix/centos6/{serial.log,centos6.log}` | ✅ |
| macOS | 8 | 8 | 8/8 PASS（每组 86/86） | `0` | `final-matrix/macos/summary.tsv` | `final-matrix/macos/macos/*.json`（8） | `final-matrix/macos/{serial.log,macos.log}` | ✅ |
| Win11 MinGW | 16 | 16 | 16/16 PASS（MinGW 12 + clang32 4；每组 86/86） | `0` | `final-matrix/win11-mingw/summary.tsv`；`final-matrix/win11-clang32/summary.tsv` | `win11-mingw/win11/*.json`（12）；`win11-clang32/out/*.json`（4） | `win11-mingw/{serial.log,win11.log}`；`win11-clang32/clang32.console.log` | ✅ |
| Win11 MSVC | 2（x64/x86） | 2 | **172/172 PASS**（native 152 + win32-emulation 20 单列） | `0` | `final-matrix/win11-msvc/summary` | `win11-msvc/{run_results.txt,build_results.txt}` | `win11-msvc/{run_matrix.log,run_meta.txt}` | ✅（独立单列） |
| honor | 8 | 8 | **8/8 PASS，688/688 用例**（jobs=4 编译并发/测试串行；18m57s） | `0` | `final-matrix/honor/summary.tsv` | `final-matrix/honor/honor/*.json`（8） | `final-matrix/honor/{serial.log,honor.log}` | ✅ |
| **合计** | **96 + 2** | **96 + 2** | **96 组 ×86 全 PASS；MSVC 172/172** | 全 `0` | 见上 | 见上 | 见上 | ✅ |

## 2. 关键口径与数字

- 理论组合 112 = 有效 **96** + 排除 **16**（macOS 32 位 8 + honor 32 位 8）；
  Win11 clang32 已补验通过、正式移出排除清单；MSVC 独立 2 组单列、不混入 96。
- 最终合计 **96 + 2 = 98**；真实用例执行 **96 × 86 = 8256 次**，全部 PASS、0 fail。
- honor：8/8 组、688/688 用例、EXIT=0；**仅编译 TU 并发 4，链接/测试串行**；
  墙钟 `07:24:38Z → 07:43:35Z` = **18m57s**；B6（AArch64 sret）经 8 组全 PASS 验证。
- 每个矩阵组 86 个公开用例（native 76 + win32-emulation 10）；MSVC 每架构同为 86。
- B5 工具 bug 处置：各组真实 86/86 但旧驱动汇总全 MISSING/rc=1；修复后用
  `--summarize-only` 从真实 JSON 重建 summary/EXIT，**未重跑测试**；原始 rc=1 证据保留。
- 零容忍：无 allowlist/baseline/waiver/skip；排除项仅来自客观环境预检且不计入通过。

## 3. 门禁复跑（最终 main `4313179`）

- Linux：`python3 src/tools/guards/run_all.py --repo .` → **rc=1**；PASS 8 / FAIL 1，
  唯一 FAIL 为 `api_guard` 的 `win32_time_api` 在当前 POSIX 平台“未覆盖”（违规 0）——平台覆盖要求；
- Linux：`run_all.py --repo . --selftest` → **rc=0**；门禁自检 PASS 9 / FAIL 0；运行器负向自检 7/7；
- Windows 11：`tools/msvc/run_api_guard_windows.ps1` → **rc=0 / PASS**；规则 8、命中 0、违规 0、
  `uncovered=[]`；JSON `status=PASS`。
- 证据：`docs/evidence/final_gate_4313179.md` 与 `docs/evidence/final_gate_4313179/`（原始日志）。

## 4. 证据副本与清理说明

- 最终 summary/EXIT/serial/honor.log 副本：`docs/evidence/final_matrix_final_summaries/<host>/`；
- 最终报告：`docs/底层穿透与重复造轮子收敛报告.md`；
- 设备报告：`docs/final_matrix_*.md` 与 `docs/evidence/final_matrix_{ubuntu16,centos6}.md`；
- honor 报告：`docs/final_matrix_honor.md`、`docs/honor_{example_verify,shell_drift_fix}.md`；
- 原始结果目录 `/home/wpx/桌面/tmp/final-matrix/` 与作废轮次 `/home/wpx/桌面/tmp/final-matrix-invalidated/`
  可在收尾后清理；清理后以 docs 为准复核。
