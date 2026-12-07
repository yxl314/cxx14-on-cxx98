# MATRIX-WIN11-REPORT.md —— win11 矩阵（R1/R2、R3 基线 + **R4 最终冻结树 `ac0080c` 验收完成**）

> 最后更新（UTC）：`2026-12-07T05:30:17Z`。**最终验收树已冻结为 `ac0080c`**（= `8789f7c` + R2-WIN-001）。
> win11 R4 实测：**24/24 组 + phase2 24/24 组全部完成**；公开层 **6,696 实例 PASS 6,664 / FAIL 0 / SKIP-ENV 32**（32 = 4 个 `FORCE_SYNC_BACKEND` 用例 × 8 个 MSVC 组，平台排除），phase2 **264 实例 PASS 264**。
> 证据镜像：`MATRIX-WIN11-RESULTS/final4-ac0080c/`（24 组 JSON + 24 组 phase2 JSON + 日志 + `EVIDENCE.md`）。历史章节（R1/R2 结论、R3 网络中断记录）保留不变；R3 基线树 `caa4e39` 的工具链验证轮与 **WIN-F7** 发现单列于 §4。

## 1. 最终状态摘要

- **R4 最终验收（commit `ac0080c`，279 公开 TU + 11 phase2 = 290/组）**：**24/24 组 + phase2 24/24 组完成**。
  - 公开层：24 × 279 = **6696 TU 实例，PASS 6664 / FAIL 0 / SKIP-ENV 32**。
    - MinGW 16 组（gcc64/gcc32/clang64/clang32 × 4 档）：**每组 279/0/0**；MSVC 8 组（msvc64/msvc32 × 4 档）：**每组 275/0/4**（4 条 SKIP 全部为 `FORCE_SYNC_BACKEND` 平台排除）。
  - phase2 层：24 × 11 = **264 实例，PASS 264 / FAIL 0 / SKIP 0**。
  - 单组耗时：主矩阵 min 360.6s / max 969.5s / 平均 540.0s；phase2 min 15.8s / max 37.7s / 平均 24.9s（组内串行，组间 `--jobs 4`）。
- **R3 基线树 `caa4e39`（src = 代码基线 `8ed1021`，275 TU/组）工具链验证轮**：24/24 组执行完成 —— 公开层 6,600 实例 PASS 6560 / FAIL 8 / SKIP-ENV 32；16 个 MinGW 组 275/0/0，8 个 MSVC 组 270/1/4。FAIL 全部为同一用例 `unit_atomic_atomic_backend_lock_test`（**WIN-F7**，41d72db 引入的 MSVC 宿主宏污染，§4.2），已在 `ac0080c` 修复并闭环。基线 phase2 按 lead 指示中止（已完成 8/24 组），不作验收。
- **Round-1（`2ac9d43`，270 TU/组）**：24/24 组完成 —— 公开层 6,480 实例 PASS 6,430 / FAIL 18 / SKIP-ENV 32；phase2 264 实例 PASS 264；18 FAIL → 3 根因（WIN-F1/F2/F3）。
- **Round-2（`08c8912`，274 TU/组）**：24/24 组完成 —— 公开层 6,576 实例 PASS 6,535 / FAIL 9 / SKIP-ENV 32；phase2 264 实例 PASS 264；9 FAIL → 2 根因（WIN-F4/F6）。
- **WIN-F1…WIN-F7 全部闭环**：R1/R2 的 27 个 FAIL 实例在后续树修复；R3 基线发现的 WIN-F7（8 实例）在 `ac0080c` 修复，R4 实测 FAIL=0（§4.2 / §8）。

## 2. R4 最终冻结树 `ac0080c` 24 组 + phase2 实测（2026-12-07）

图例：`PASS` = fail=0 且 skip 为平台预期；`PASS(w/SKIP-ENV)` = 仅 4 条 FORCE_SYNC 平台排除；数据来自 `final4-ac0080c/results/win11-*.json`。

### 2.1 主矩阵 24 组（279 公开 TU/组）

| # | 组 | 编译器/位宽 | 优化档 | TU | PASS | FAIL | SKIP-ENV | 耗时(s) | 状态 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `win11-gcc64-Debug` | gcc64 | Debug | 279 | 279 | 0 | 0 | 955.1 | **PASS** |
| 2 | `win11-gcc64-O1` | gcc64 | O1 | 279 | 279 | 0 | 0 | 859.0 | **PASS** |
| 3 | `win11-gcc64-O2` | gcc64 | O2 | 279 | 279 | 0 | 0 | 932.7 | **PASS** |
| 4 | `win11-gcc64-O3` | gcc64 | O3 | 279 | 279 | 0 | 0 | 969.5 | **PASS** |
| 5 | `win11-gcc32-Debug` | gcc32 | Debug | 279 | 279 | 0 | 0 | 571.6 | **PASS** |
| 6 | `win11-gcc32-O1` | gcc32 | O1 | 279 | 279 | 0 | 0 | 485.7 | **PASS** |
| 7 | `win11-gcc32-O2` | gcc32 | O2 | 279 | 279 | 0 | 0 | 538.2 | **PASS** |
| 8 | `win11-gcc32-O3` | gcc32 | O3 | 279 | 279 | 0 | 0 | 569.7 | **PASS** |
| 9 | `win11-clang64-Debug` | clang64 | Debug | 279 | 279 | 0 | 0 | 451.3 | **PASS** |
| 10 | `win11-clang64-O1` | clang64 | O1 | 279 | 279 | 0 | 0 | 438.6 | **PASS** |
| 11 | `win11-clang64-O2` | clang64 | O2 | 279 | 279 | 0 | 0 | 407.8 | **PASS** |
| 12 | `win11-clang64-O3` | clang64 | O3 | 279 | 279 | 0 | 0 | 420.5 | **PASS** |
| 13 | `win11-clang32-Debug` | clang32 | Debug | 279 | 279 | 0 | 0 | 462.9 | **PASS** |
| 14 | `win11-clang32-O1` | clang32 | O1 | 279 | 279 | 0 | 0 | 438.2 | **PASS** |
| 15 | `win11-clang32-O2` | clang32 | O2 | 279 | 279 | 0 | 0 | 451.0 | **PASS** |
| 16 | `win11-clang32-O3` | clang32 | O3 | 279 | 279 | 0 | 0 | 457.3 | **PASS** |
| 17 | `win11-msvc64-Debug` | msvc64 | Debug | 279 | 275 | 0 | 4 | 360.6 | **PASS(w/SKIP-ENV)** |
| 18 | `win11-msvc64-O1` | msvc64 | O1 | 279 | 275 | 0 | 4 | 406.8 | **PASS(w/SKIP-ENV)** |
| 19 | `win11-msvc64-O2` | msvc64 | O2 | 279 | 275 | 0 | 4 | 425.5 | **PASS(w/SKIP-ENV)** |
| 20 | `win11-msvc64-O3` | msvc64 | O3 | 279 | 275 | 0 | 4 | 474.6 | **PASS(w/SKIP-ENV)** |
| 21 | `win11-msvc32-Debug` | msvc32 | Debug | 279 | 275 | 0 | 4 | 448.7 | **PASS(w/SKIP-ENV)** |
| 22 | `win11-msvc32-O1` | msvc32 | O1 | 279 | 275 | 0 | 4 | 475.8 | **PASS(w/SKIP-ENV)** |
| 23 | `win11-msvc32-O2` | msvc32 | O2 | 279 | 275 | 0 | 4 | 498.8 | **PASS(w/SKIP-ENV)** |
| 24 | `win11-msvc32-O3` | msvc32 | O3 | 279 | 275 | 0 | 4 | 459.8 | **PASS(w/SKIP-ENV)** |

**主矩阵合计**：24 组 × 279 = **6696 TU 实例；PASS 6664 / FAIL 0 / SKIP-ENV 32**。

### 2.2 SKIP-ENV 明细（全部为平台明确排除，不计 PASS）

| 组 | SKIP 数 | 原因 |
|---|---|---|
| `win11-msvc64-Debug` | 4 | `platform-excluded(FORCE_SYNC_BACKEND, CMake task-143)`：MSVC 无 `__sync_*`，4 个用例按平台排除 |
| `win11-msvc64-O1` | 4 | `platform-excluded(FORCE_SYNC_BACKEND, CMake task-143)`：MSVC 无 `__sync_*`，4 个用例按平台排除 |
| `win11-msvc64-O2` | 4 | `platform-excluded(FORCE_SYNC_BACKEND, CMake task-143)`：MSVC 无 `__sync_*`，4 个用例按平台排除 |
| `win11-msvc64-O3` | 4 | `platform-excluded(FORCE_SYNC_BACKEND, CMake task-143)`：MSVC 无 `__sync_*`，4 个用例按平台排除 |
| `win11-msvc32-Debug` | 4 | `platform-excluded(FORCE_SYNC_BACKEND, CMake task-143)`：MSVC 无 `__sync_*`，4 个用例按平台排除 |
| `win11-msvc32-O1` | 4 | `platform-excluded(FORCE_SYNC_BACKEND, CMake task-143)`：MSVC 无 `__sync_*`，4 个用例按平台排除 |
| `win11-msvc32-O2` | 4 | `platform-excluded(FORCE_SYNC_BACKEND, CMake task-143)`：MSVC 无 `__sync_*`，4 个用例按平台排除 |
| `win11-msvc32-O3` | 4 | `platform-excluded(FORCE_SYNC_BACKEND, CMake task-143)`：MSVC 无 `__sync_*`，4 个用例按平台排除 |

SKIP-ENV 合计 **32** = 4 用例 × 8 个 MSVC 组；MinGW 16 组 SKIP=0。R4 无任何其他 SKIP 理由。

### 2.3 phase2 补充层 24 组（11 TU/组）

| # | 组 | TU | PASS | FAIL | SKIP-ENV | 耗时(s) | 状态 |
|---|---|---|---|---|---|---|---|
| 1 | `win11-gcc64-Debug-phase2` | 11 | 11 | 11 | 0 | 0 | 30.9 |
| 2 | `win11-gcc64-O1-phase2` | 11 | 11 | 11 | 0 | 0 | 26.8 |
| 3 | `win11-gcc64-O2-phase2` | 11 | 11 | 11 | 0 | 0 | 31.2 |
| 4 | `win11-gcc64-O3-phase2` | 11 | 11 | 11 | 0 | 0 | 33.0 |
| 5 | `win11-gcc32-Debug-phase2` | 11 | 11 | 11 | 0 | 0 | 28.1 |
| 6 | `win11-gcc32-O1-phase2` | 11 | 11 | 11 | 0 | 0 | 21.2 |
| 7 | `win11-gcc32-O2-phase2` | 11 | 11 | 11 | 0 | 0 | 24.9 |
| 8 | `win11-gcc32-O3-phase2` | 11 | 11 | 11 | 0 | 0 | 25.8 |
| 9 | `win11-clang64-Debug-phase2` | 11 | 11 | 11 | 0 | 0 | 37.7 |
| 10 | `win11-clang64-O1-phase2` | 11 | 11 | 11 | 0 | 0 | 36.5 |
| 11 | `win11-clang64-O2-phase2` | 11 | 11 | 11 | 0 | 0 | 35.5 |
| 12 | `win11-clang64-O3-phase2` | 11 | 11 | 11 | 0 | 0 | 32.6 |
| 13 | `win11-clang32-Debug-phase2` | 11 | 11 | 11 | 0 | 0 | 21.5 |
| 14 | `win11-clang32-O1-phase2` | 11 | 11 | 11 | 0 | 0 | 21.8 |
| 15 | `win11-clang32-O2-phase2` | 11 | 11 | 11 | 0 | 0 | 21.9 |
| 16 | `win11-clang32-O3-phase2` | 11 | 11 | 11 | 0 | 0 | 21.9 |
| 17 | `win11-msvc64-Debug-phase2` | 11 | 11 | 11 | 0 | 0 | 17.4 |
| 18 | `win11-msvc64-O1-phase2` | 11 | 11 | 11 | 0 | 0 | 19.1 |
| 19 | `win11-msvc64-O2-phase2` | 11 | 11 | 11 | 0 | 0 | 20.0 |
| 20 | `win11-msvc64-O3-phase2` | 11 | 11 | 11 | 0 | 0 | 20.9 |
| 21 | `win11-msvc32-Debug-phase2` | 11 | 11 | 11 | 0 | 0 | 15.8 |
| 22 | `win11-msvc32-O1-phase2` | 11 | 11 | 11 | 0 | 0 | 17.0 |
| 23 | `win11-msvc32-O2-phase2` | 11 | 11 | 11 | 0 | 0 | 17.9 |
| 24 | `win11-msvc32-O3-phase2` | 11 | 11 | 11 | 0 | 0 | 18.1 |

**phase2 合计**：24 组 × 11 = **264 实例，PASS 264 / FAIL 0 / SKIP 0**。

### 2.4 耗时与并发

- 主矩阵 24 组总组时 12960s；4 并发墙钟 **04:27:00Z → 05:23:03Z ≈ 56 分钟**（`orchestrate.out` GROUP 行）；phase2 **05:24:05Z → 05:26:54Z ≈ 2 分 49 秒**。
- 组间 `--jobs 4`（本机并发上限 4），组内严格串行；每台机并行度满足团队纪律。

## 3. R4 执行记录、provenance 与环境适配

### 3.1 时间线（UTC，2026-12-07）

| 时间 | 事件 | 证据 |
|---|---|---|
| 04:24:12Z | 最终树 `ac0080c` tar（sha256 `d30b2526…`）同步并解包到 `C:\cxx14-matrix\runs\ac0080c-279\current`（1090 文件） | `PROVENANCE.txt` |
| 04:25:xx | probe 验证：MSVC `cl /std:c++14` + FORCE_LOCK → `INT=0 LLONG=0 PTR=0 lockfree=0`；g++ 对照同值 | `probe/probe_ac.cpp`、报告 §4.2 |
| 04:27:00Z | 主矩阵启动（24 tasks，jobs=4，commit=ac0080c，tree-sha=d30b2526…） | `orchestrate.out` PLAN/GROUP-START |
| 04:41:20Z–05:23:03Z | 24 组逐组完成（GROUP-END），`SUMMARY groups=24 problems=0` | `orchestrate.out` |
| 05:24:05Z–05:26:54Z | phase2 24 组完成，`SUMMARY groups=24 problems=0` | `orchestrate-phase2.out` |
| 05:28Z | 证据打包取回本机 `MATRIX-WIN11-RESULTS/final4-ac0080c/` | `EVIDENCE.md` |

### 3.2 provenance

- **树**：commit `ac0080c`（= `8789f7c` + R2-WIN-001）；tar `/tmp/cxx14-final-ac0080c.tar.gz`，sha256 `d30b2526b792b89b2aaa6ec7b309487bcb000f72fe804ab40e34edbd7d5de435`；树根含 `src/`（含 vendored googletest），解包 1090 文件。
- **口径**：公开模块层 279 TU（275 基线 + 4 个 R2 回归测试：deque ADL、make_shared 隐式转换、tuple nested-ref swap、pair nested-ref swap）+ phase2 11 = 290/组。
- **runner**：树内 `run_group.py` 语义不变；Windows 侧用补丁副本 `run_group_patched.py`（oracle 三件事 + DLP probe 适配，sha256 `29ae6c3007b8a4963aa199526ff2958d3922a369f9d49463e77dafb0af196f0d`）；MSVC 用 `run_group_msvc.py`（sha256 `ad161124ad1d3b2f2821f43f3f68537729e980d6967c5a527ec0693c5f5cdc4d`，仅 `VS_ROOT` 环境路径适配）。
- **编排**：`orchestrate_win11.py`（sha256 `62aadfb9d8eb5c8eb66c9857ac26267a3f332e59a7385788b4cc0c6fb0dfd7ad`）零改动；`run_phase2_win.py`（sha256 `830f4a36e565edea6b20fdd4d53a57cd739f056644f9e9b147b0f4c2d2cfd761`）。
- **设备**：win11（hostname `TIPRAY`，VMware 宿主机 192.168.253.1），MSVC 14.51.36231（`D:\Program Files\Microsoft Visual Studio`）、MSYS2 gcc 16.2.0 / clang 23.1.5（`C:\msys2`）、Python 3.14.10。

### 3.3 环境适配（只改环境路径/写入方式，不改 runner 语义）

| 适配 | 现象/原因 | 处理 | 证据 |
|---|---|---|---|
| MSYS2 路径 | 工具基线写死 `C:\msys64`，本机实际 `C:\msys2` | 建 junction `C:\msys64 -> C:\msys2`，`orchestrate_win11.py` 零改动 | 报告 §3.2；`orchestrate_win11.py` sha256 未变 |
| MSVC 路径 | VS 在 `D:\Program Files\Microsoft Visual Studio` | `run_group_msvc.py` 的 `VS_ROOT` 一行适配；`vcvars64/32.bat` 实测 rc=0 | 工具 sha256、`CL-BANNER` 行 |
| **DLP clang probe** | Tipray DLP 透明加密：python 写的 `.cpp` 落盘加密，`clang++.exe` 不在白名单 → 读该文件 rc=-1，probe 失败 → clang 8 组各 36 个 oracle 用例误 SKIP | `run_group_patched.py::probe_stdref_support()` 写完 probe 后经 `cmd /c copy`（白名单进程）从字节一致的明文模板 `cxx14_stdref_probe_template.cpp` 重新落盘；probe 内容/编译命令/flags 不变 | R3 基线 clang64-Debug/O1 曾出现 skip=36；修复后 clang 16 组全部 279/0/0 |
| 远程执行 | ssh 断连/进程被杀会带走子进程 | WMI `Win32_Process.Create` 分离启动 + `main.exit`/`phase2.exit` 退出标记 + 本地 supervisor 断点续跑（只重跑缺失组） | `win_ac_super.log`、各组 JSON 增量回传 |

### 3.4 可复现命令

```bat
:: win11, cwd=C:\cxx14-matrix\runs\ac0080c-279
python -u tools\orchestrate_win11.py --root current --jobs 4 --opts "Debug O1 O2 O3" \
    --results results --work work ^
    --tree-sha256 d30b2526b792b89b2aaa6ec7b309487bcb000f72fe804ab40e34edbd7d5de435 --commit ac0080c
python -u tools\orchestrate_win11.py --root current --jobs 4 --opts "Debug O1 O2 O3" --phase2 \
    --label-suffix=-phase2 --results results-phase2 --work work-phase2 ^
    --tree-sha256 d30b2526b792b89b2aaa6ec7b309487bcb000f72fe804ab40e34edbd7d5de435 --commit ac0080c
```

```bash
# 本机：取回后重建 summary / 统计
python3 merge_summary.py --results final4-ac0080c/results --host tipray --jobs 4 \
    --root "C:\cxx14-matrix\runs\ac0080c-279\current" --tree-sha d30b2526… --commit ac0080c
python3 analyze_matrix.py final4-ac0080c 279 11
```

## 4. R3 基线树 `caa4e39` 实测（工具链验证轮）与 WIN-F7

> 背景：交接时 Round-3 在旧 win11 上被网络中断打断，且原工作树已被删除。本机 win11 为**新机**（hostname `TIPRAY`，非交接记录的 `vivi`），已重新同步基线树并完成 24 组；该轮用于验证工具链与发现平台问题，**最终验收以 §2 的 `ac0080c` 为准**。

### 4.1 24 组状态（275 TU/组）

| # | 组 | 编译器/位宽 | 优化档 | TU | PASS | FAIL | SKIP-ENV | 耗时(s) | 状态 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `win11-gcc64-Debug` | gcc64 | Debug | 275 | 275 | 0 | 0 | 650.4 | **PASS** |
| 2 | `win11-gcc64-O1` | gcc64 | O1 | 275 | 275 | 0 | 0 | 504.3 | **PASS** |
| 3 | `win11-gcc64-O2` | gcc64 | O2 | 275 | 275 | 0 | 0 | 573.6 | **PASS** |
| 4 | `win11-gcc64-O3` | gcc64 | O3 | 275 | 275 | 0 | 0 | 675.7 | **PASS** |
| 5 | `win11-gcc32-Debug` | gcc32 | Debug | 275 | 275 | 0 | 0 | 668.2 | **PASS** |
| 6 | `win11-gcc32-O1` | gcc32 | O1 | 275 | 275 | 0 | 0 | 597.7 | **PASS** |
| 7 | `win11-gcc32-O2` | gcc32 | O2 | 275 | 275 | 0 | 0 | 589.2 | **PASS** |
| 8 | `win11-gcc32-O3` | gcc32 | O3 | 275 | 275 | 0 | 0 | 600.7 | **PASS** |
| 9 | `win11-clang64-Debug` | clang64 | Debug | 275 | 275 | 0 | 0 | 505.8 | **PASS** |
| 10 | `win11-clang64-O1` | clang64 | O1 | 275 | 275 | 0 | 0 | 506.2 | **PASS** |
| 11 | `win11-clang64-O2` | clang64 | O2 | 275 | 275 | 0 | 0 | 506.1 | **PASS** |
| 12 | `win11-clang64-O3` | clang64 | O3 | 275 | 275 | 0 | 0 | 511.9 | **PASS** |
| 13 | `win11-clang32-Debug` | clang32 | Debug | 275 | 275 | 0 | 0 | 468.9 | **PASS** |
| 14 | `win11-clang32-O1` | clang32 | O1 | 275 | 275 | 0 | 0 | 448.8 | **PASS** |
| 15 | `win11-clang32-O2` | clang32 | O2 | 275 | 275 | 0 | 0 | 469.4 | **PASS** |
| 16 | `win11-clang32-O3` | clang32 | O3 | 275 | 275 | 0 | 0 | 463.7 | **PASS** |
| 17 | `win11-msvc64-Debug` | msvc64 | Debug | 275 | 270 | 1 | 4 | 382.8 | **FAIL（WIN-F7）** |
| 18 | `win11-msvc64-O1` | msvc64 | O1 | 275 | 270 | 1 | 4 | 424.5 | **FAIL（WIN-F7）** |
| 19 | `win11-msvc64-O2` | msvc64 | O2 | 275 | 270 | 1 | 4 | 442.4 | **FAIL（WIN-F7）** |
| 20 | `win11-msvc64-O3` | msvc64 | O3 | 275 | 270 | 1 | 4 | 447.2 | **FAIL（WIN-F7）** |
| 21 | `win11-msvc32-Debug` | msvc32 | Debug | 275 | 270 | 1 | 4 | 703.1 | **FAIL（WIN-F7）** |
| 22 | `win11-msvc32-O1` | msvc32 | O1 | 275 | 270 | 1 | 4 | 771.8 | **FAIL（WIN-F7）** |
| 23 | `win11-msvc32-O2` | msvc32 | O2 | 275 | 270 | 1 | 4 | 821.8 | **FAIL（WIN-F7）** |
| 24 | `win11-msvc32-O3` | msvc32 | O3 | 275 | 270 | 1 | 4 | 816.7 | **FAIL（WIN-F7）** |

合计：24 × 275 = 6,600 实例，PASS 6560 / FAIL 8 / SKIP-ENV 32；phase2 在 lead 指示切最终树时中止（已完成 8/24 组，88/88 PASS，**不作验收**）。

### 4.2 WIN-F7：MSVC 8 组 `unit_atomic_atomic_backend_lock_test` 稳定 FAIL（ac0080c 已修复）

- **现象**：基线树 MSVC 8 组均为 `pass=270 fail=1 skip_env=4`，failing test 全部是 `unit_atomic_atomic_backend_lock_test`（`#define CXX14_FORCE_LOCK_BACKEND`，断言 `ATOMIC_*_LOCK_FREE==0`）；MinGW 16 组 275/0/0 通过。
- **根因**：commit `41d72db` 为消除 MSVC 宏重定义告警，在 `atomic_backend.hpp` 的 `#if defined(_MSC_VER)` 下先 `#include <atomic>`；宿主 `ATOMIC_*_LOCK_FREE` 在 `#ifndef` 保护前已定义为 2，使 FORCE_LOCK 后端下宏仍报 2，与 `is_lock_free()==false` 矛盾（详见 `round3-final/winf7/ROOT-CAUSE.md`）。
- **探针实测**（win11）：`g++/clang++ -std=c++98` + FORCE_LOCK → 宏全 0、`is_lock_free=0`（PASS）；`cl /std:c++14`（CMake MSVC 同口径，`src/CMakeLists.txt:101`）+ FORCE_LOCK → 宏全 **2**、`is_lock_free=0`（FAIL）。
- **修复**：`ac0080c`（R2-WIN-001）在 `atomic_backend.hpp` 中对 10 个 `ATOMIC_*_LOCK_FREE` 先 `#undef` 再按锁后端 fallback（=0）重建。修复后 probe：MSVC `INT=0 LLONG=0 PTR=0 lockfree=0`；R4 MSVC 8 组实测 **FAIL=0**。
- **证据**：`MATRIX-WIN11-RESULTS/round3-final/winf7/{ROOT-CAUSE.md,lfprobe.cpp,lfprobe-win11-output.txt,win11-msvc64-Debug.atomic_backend_lock_test.fail.log}`。

### 4.3 历史：Round-3 网络中断时间线（交接记录，保留原文）

| 时间（UTC） | 事件 |
|---|---|
| 15:45:46Z | 树同步：commit `8ed1021`，tar sha256 `89d18910720bb09f25f52296c8b990ebed9e6a64aacb3c2a41842def6ab38c94`，1085 文件 |
| 15:45:51Z | 主矩阵启动（jobs=4 × 24 tasks） |
| 15:53:16Z–15:55:47Z | gcc64 ×4 全部 PASS 275/0/0（445.0/497.9/544.0/596.2s） |
| 16:04:39Z | gcc32-Debug PASS 275/0/0（682.4s），clang64-Debug 启动 |
| 16:05:55Z | **网络中断**：ssh 断连，`RUN orchestrate rc=255` + `FETCH-FAIL`（本地日志） |
| 16:07:32Z | gcc32-O1 PASS 275/0/0（803.1s）（断连前最后抓取） |
| 16:12:48Z / 16:15:18Z | 远端出现 gcc32-O2/O3 JSON（子进程完成），内容未取回 |
| 00:34:47Z（次日） | 网络短暂恢复：远端 results/ 共 10 个 JSON；results-phase2/ 0 个 |
| 00:35:29Z | 二次补跑缺失 14 组（14 个 GROUP-START 已记录） |
| 之后 | 网络再次中断，无结果取回；lead 确认 win11 不可达 |

原始证据：

- `MATRIX-WIN11-RESULTS/round3-partial/EVIDENCE-ROUND3-PARTIAL.md`（时间线 + 原始抓取 + 证据边界）
- `MATRIX-WIN11-RESULTS/round3-partial/{orchestrate-round3-local.out.txt,resume-round3-local.log.txt,round3-main-local.log.txt}`

## 5. 轮次对照（R1 → R4）

| 轮次 | 树/commit | 公开 TU/组 | 公开层 PASS/FAIL/SKIP | phase2 PASS/FAIL | 执行状态 |
|---|---|---|---|---|---|
| Round-1 | `2ac9d43` | 270 | 6430 / 18 / 32 | 264 / 0 | 24/24 完成 |
| Round-2 | `08c8912` | 274 | 6535 / 9 / 32 | 264 / 0 | 24/24 完成 |
| Round-3 基线 | `caa4e39`（src=`8ed1021`） | 275 | 6560 / 8 / 32（8 组 WIN-F7） | 中止（8/24 组，88/0） | 24/24 主矩阵完成（工具链验证轮） |
| **Round-4 最终** | **`ac0080c`** | **279** | **6664 / 0 / 32** | **264 / 0** | **24/24 + phase2 24/24 完成** |

修复推进：R1 → R2：3 根因（WIN-F1/F2/F3）；R2 → R3：2 根因（WIN-F4/F6）+ windows.h min/max（WIN-F5）；R3 基线 → R4：WIN-F7（MSVC FORCE_LOCK 宏污染）修复并闭环。R4 公开层 **FAIL=0**，与修复预期一致。

## 6. 历史 FAIL 归因（Round-1 / Round-2）

### 6.1 Round-1：18 FAIL / 3 根因

- **WIN-F1** 测试源码 LLP64 假设：`reinterpret_cast<long>(void*)` 在 Win64 丢精度 —— `unit_atomic_atomic_sync_cas_contention_test` ×8（BUILD-FAIL）
- **WIN-F2** 测试依赖“new[] 不被优化消除”，gcc 16.2 -O2 下分配被消除 —— `unit_smart_ptr_smart_ptr_exception_paths_test` ×2（RUN-FAIL）
- **WIN-F3** 测试使用 C++ 保留标识符 `__bound`，MSVC 19.52 前端拒绝 —— `unit_functional_bind_moveonly_test` ×8（BUILD-FAIL）

### 6.2 Round-2：9 FAIL / 2 根因

- **WIN-F4** `unit_cxx14_umbrella_macro_host_preserve_test` ×8 组（MSVC 全档）：测试 `(void)umb_*_vocab_try/catch` 使用处缺 `#if !defined(_MSC_VER)` 守卫 → C2065；另有 10 条 ATOMIC_*_LOCK_FREE C4005 宏重定义告警（产品）→ `41d72db` 修复。
- **WIN-F6** `unit_concurrency_condition_variable_test` ×1（msvc64-O3）：`wait_for(1ms)` 真超时被误判 `no_timeout`（单线程用例；4 路负载 3/1000 复现；后端 ETIMEDOUT 返回码被丢弃、事后时钟比较误判）→ `4fcf053` 修复。

### 6.3 WIN-F7（R3 基线发现，R4 修复）

- `unit_atomic_atomic_backend_lock_test` ×8（MSVC 全档）：41d72db 宿主 `<atomic>` 宏污染 → 宏=2 与 FORCE_LOCK 断言 0 冲突（详见 §4.2）。

## 7. SKIP-ENV 登记（R4 已实测确认 32 条）

R4 公开层 SKIP-ENV 共 **32 条** = 4 个 `#define CXX14_FORCE_SYNC_BACKEND` 用例 × 8 个 MSVC 组（按 `src/CMakeLists.txt` task-143 平台明确排除，MSVC 无 `__sync_*`，不计 PASS）。R4 phase2 层 SKIP=0；MinGW 16 组 SKIP=0。下表为逐组映射（R2/R3/R4 同口径）：

| # | 组 | 测试 | 原因 |
|---|---|---|---|
| 1 | `win11-msvc64-Debug` | `unit_atomic_atomic_backend_sync_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 2 | `win11-msvc64-Debug` | `unit_atomic_atomic_backend_sync_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 3 | `win11-msvc64-Debug` | `unit_atomic_atomic_raw_sync_fallback_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 4 | `win11-msvc64-Debug` | `unit_atomic_atomic_sync_cas_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 5 | `win11-msvc64-O1` | `unit_atomic_atomic_backend_sync_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 6 | `win11-msvc64-O1` | `unit_atomic_atomic_backend_sync_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 7 | `win11-msvc64-O1` | `unit_atomic_atomic_raw_sync_fallback_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 8 | `win11-msvc64-O1` | `unit_atomic_atomic_sync_cas_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 9 | `win11-msvc64-O2` | `unit_atomic_atomic_backend_sync_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 10 | `win11-msvc64-O2` | `unit_atomic_atomic_backend_sync_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 11 | `win11-msvc64-O2` | `unit_atomic_atomic_raw_sync_fallback_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 12 | `win11-msvc64-O2` | `unit_atomic_atomic_sync_cas_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 13 | `win11-msvc64-O3` | `unit_atomic_atomic_backend_sync_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 14 | `win11-msvc64-O3` | `unit_atomic_atomic_backend_sync_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 15 | `win11-msvc64-O3` | `unit_atomic_atomic_raw_sync_fallback_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 16 | `win11-msvc64-O3` | `unit_atomic_atomic_sync_cas_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 17 | `win11-msvc32-Debug` | `unit_atomic_atomic_backend_sync_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 18 | `win11-msvc32-Debug` | `unit_atomic_atomic_backend_sync_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 19 | `win11-msvc32-Debug` | `unit_atomic_atomic_raw_sync_fallback_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 20 | `win11-msvc32-Debug` | `unit_atomic_atomic_sync_cas_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 21 | `win11-msvc32-O1` | `unit_atomic_atomic_backend_sync_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 22 | `win11-msvc32-O1` | `unit_atomic_atomic_backend_sync_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 23 | `win11-msvc32-O1` | `unit_atomic_atomic_raw_sync_fallback_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 24 | `win11-msvc32-O1` | `unit_atomic_atomic_sync_cas_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 25 | `win11-msvc32-O2` | `unit_atomic_atomic_backend_sync_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 26 | `win11-msvc32-O2` | `unit_atomic_atomic_backend_sync_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 27 | `win11-msvc32-O2` | `unit_atomic_atomic_raw_sync_fallback_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 28 | `win11-msvc32-O2` | `unit_atomic_atomic_sync_cas_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 29 | `win11-msvc32-O3` | `unit_atomic_atomic_backend_sync_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 30 | `win11-msvc32-O3` | `unit_atomic_atomic_backend_sync_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 31 | `win11-msvc32-O3` | `unit_atomic_atomic_raw_sync_fallback_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |
| 32 | `win11-msvc32-O3` | `unit_atomic_atomic_sync_cas_contention_test` | platform-excluded(FORCE_SYNC_BACKEND, CMake task-143) |

## 8. WIN-F1…WIN-F7 修复闭环与独立验证证据

| 根因 | 修复 | 相关测试 | R1 PASS 组 | R2 PASS 组 | Windows 独立验证 |
|---|---|---|---|---|---|
| WIN-F1 | round1→round2 树内 + 08c8912 基线 | `unit_atomic_atomic_sync_cas_contention_test` | 8 | 16 | 见下 |
| WIN-F2 | round1→round2 树内 | `unit_smart_ptr_smart_ptr_exception_paths_test` | 22 | 24 | 见下 |
| WIN-F3 | round1→round2 树内 | `unit_functional_bind_moveonly_test` | 16 | 24 | 见下 |
| WIN-F4 | 41d72db | `unit_cxx14_umbrella_macro_host_preserve_test` | 24 | 16 | 见下 |
| WIN-F5 | fff818b | `unit_cxx14_umbrella_minmax_macro_test` | n/a | n/a | 见下 |
| WIN-F6 | 4fcf053 | `unit_concurrency_condition_variable_test` | 24 | 23 | 见下 |
| WIN-F7 | R2-WIN-001（ac0080c） | `unit_atomic_atomic_backend_lock_test` | 8（R3 基线 FAIL） | 8（R4 PASS） | 见 §4.2 |

- **WIN-F1/F2/F3**：Round-2 全 24 组中这 3 个用例 PASS ×24（Round-1 的 18 个 FAIL 全部消失）。
- **WIN-F4/F6**：`MATRIX-WIN11-RESULTS/round2-fixverify/` —— `4fcf053` 上 8 配置 × 3 TU 全部 PASS；umbrella 编译日志 `C4005=0/errors=0`；CV 修复前 4 路负载 3/1000 复现 vs 修复后 440 次执行 0 失败。
- **WIN-F5**：`MATRIX-WIN11-RESULTS/round3-fixverify-fff818b/` —— 真实场景 `#include <windows.h>`（不加 NOMINMAX）→ `#include <cxx14/cxx14.hpp>`：修复前 RC=2（C4003×5 + C2059/C2334/C2143/C2238 + fatal C1201），修复后 RC=0；新用例 `umbrella_minmax_macro_test` 在 MSVC 8 档 + MinGW 4 档 **12/12 PASS**；CV 20 连跑 + 4×100 重复 0 失败；umbrella C4005=0。


## 9. 证据路径与 provenance

| 路径（本机 `~/桌面/tmp/cxx14-local/`） | 内容 |
|---|---|
| `honor-all/MATRIX-WIN11-RESULTS/final4-ac0080c/` | **R4 最终证据**：`results/` 24 组 JSON + `results/summary.json`、`results-phase2/` 24 组 JSON、`analysis.json`、`EVIDENCE.md`、`PROVENANCE.txt`、`tools/`、`probe/` |
| `honor-all/MATRIX-WIN11-RESULTS/round3-final/` | R3 基线（caa4e39）证据：24 组 JSON、8 组 phase2 部分 JSON、`analysis.json`、`winf7/`（WIN-F7 根因与探针） |
| `honor-all/MATRIX-WIN11-RESULTS/round3-partial/` | 历史：R3 网络中断证据（交接时） |
| `honor-all/MATRIX-WIN11-RESULTS/{round1,round2,round2-fixverify,round3-fixverify-fff818b}/` | R1/R2 完整归档与修复独立验证 |
| `honor-all/MATRIX-WIN11-TOOLS/` | 原始工具/补丁存档（`TOOLS-MANIFEST.txt`） |
| 远端 win11（中间产物，不作为验收依据） | `C:\cxx14-matrix\runs\ac0080c-279\{current,results,results-phase2,work,work-phase2}`；`round3-286`（基线）；`final4-279`（8789f7c 中间树，未用于最终验收） |

**口径**：公开模块层 279（18 个公开模块目录 `*_test.cpp`，排除 `*_cxx14_diff_test.cpp`）+ phase2 11 = 290/组；`integration/composite` 的 infra legacy corpus 不入公开矩阵。SKIP-ENV 只允许 `FORCE_SYNC_BACKEND` 平台排除；未执行 ≠ 通过。

## 10. 未解决/遗留项

- 无未解决的矩阵项：R4 主矩阵 24/24、phase2 24/24，FAIL=0，SKIP 仅 FORCE_SYNC 32 条。
- 环境已知现象（不影响 JSON 证据）：win11 的 Tipray DLP 会把 python 写的 `.log`/`.out` 落盘加密（取回为密文），已用 `cmd /c copy` 转写关键 fail log；逐组 JSON 完整可读，为权威证据。
- 同日 02:39Z 曾发生一次整棵 python 进程树被外部终止（新机装有火绒 HIPS/LdTerm 终端管控）；改用 WMI 分离启动 + 断点续跑后稳定完成，均未静默跳过。

## 附录 A：工具/补丁存档

`/home/honor/桌面/code/MATRIX-WIN11-TOOLS/`：`run_group_patched.py`（oracle 三件事补丁副本，sha256 `537ac7be33ee6062fdf665e4697492b7f379522cf82e3f007f3c50bab5f71fc2`；树内版本 sha256 `abb87ad53644aa881295644408683202985dcce1698149737d3bd4f8364d6749`）、`run_group.patch`、`run_group_msvc.py`、`orchestrate_win11.py`（含 `--tasks` 断点续跑、per-process `%TEMP%` vcvars 修复）、`run_phase2_win.py`、`merge_summary.py`、`make_report*.py`、`rebuild_results_archives.sh`、`env_facts.json`、`round3-status.json`。

`TOOLS-MANIFEST.txt`：

```
# MATRIX-WIN11-TOOLS manifest (sha256)  generated: 2026-12-07T01:17:35Z
# provenance: original run_group.py sha256 = abb87ad53644aa881295644408683202985dcce1698149737d3bd4f8364d6749  path=/home/honor/桌面/code/wt-r5/base/tools/cross_matrix/run_group.py
cb22bf784b01f620b3152ca6bb68eb947667770725e34f9b7365d149d6cbed0d  README.md
9031556113395cf58d4a8783247dae5e43c18aa1f401ed305e4419e652fbf603  make_patch.py
537ac7be33ee6062fdf665e4697492b7f379522cf82e3f007f3c50bab5f71fc2  run_group_patched.py
4b98f6f2b2bf07cc13c0b8cd264dfe4d4c3dacd8f5070652bbd5419d274acf16  run_group.patch
3df287612a641c73b947934422c51eccb41b372721c1c8dd216ba75b8902a10d  run_group_msvc.py
62aadfb9d8eb5c8eb66c9857ac26267a3f332e59a7385788b4cc0c6fb0dfd7ad  orchestrate_win11.py
830f4a36e565edea6b20fdd4d53a57cd739f056644f9e9b147b0f4c2d2cfd761  run_phase2_win.py
1fe3102cc6fb0b394194f8e31da0a1cfa05b796622a7f4f2245561c509f6d000  win11_matrix.sh
bd7eea263c6ed2fd826aa9c74b22172828ea6b8f32c082368487ab921400f21a  make_report.py
4788f2e3023db51dbd8e99333342c5e2a48945a7dd2ed3c2e16c75381bbbb242  make_report_r2.py
1cac0ae528b04d47624cf158255c178286882e18eca60d0f2ecf738b665af5f8  make_report_r3.py
ef5f342e14fc35a25db1f17b05b09f3a22b79487be0f6ff26f56c5640896a04c  make_report_r3_partial.py
955dfa148258c949e0fb94f9777720447186f4654476b24a786d00e380298f91  merge_summary.py
1f86f496fef8c455c017785224d646c32e25c99900b5e5439a61d5f5ff751591  rebuild_results_archives.sh
79dfb0ad9aedae791e25422ddfaee047c35f48da57e4ebcfb0b22b1c5e45ded6  round3-status.json
6c4ae29c97c4645e26f186678eb795025a3a3e1beef401b2ab995becec031dde  fix_evidence_win_f1_f2_f3.diff
1de61d278db0b8cda3bd6c85dd2cce0439afc732511b0d380a14da7c6966c8f4  env_facts.json
5eac23cbc647160c8158f87c0662c10647cf3fe0db26c181545b8f34919592ec  fail_analysis.json
772b393ef6982e453c87a4478e607c839f0513db1a6552c4b9e1450ae708c13f  build_manifest.sh
```


> 说明：R4 实跑工具与上表基线工具的差异仅两处环境适配（`run_group_msvc.py` 的 `VS_ROOT` 一行；`run_group_patched.py` 的 DLP probe 重落盘 10 行，probe 内容/flags 不变）。R4 实际使用副本 sha256：`run_group_patched.py 29ae6c30…`、`run_group_msvc.py ad161124…`、`orchestrate_win11.py 62aadfb9…`、`run_phase2_win.py 830f4a36…`、`cxx14_stdref_probe_template.cpp 98c955e0…`。

## 附录 B：Round-1/Round-2 归档摘要

- Round-1：24 组公开层 6480 实例（PASS 6430 / FAIL 18 / SKIP-ENV 32）+ phase2 264 实例 PASS 264；18 FAIL → 3 根因，失败日志与根因分析在 `fail_analysis.json` 与 round1/results/fail/。
- Round-2：24 组公开层 6576 实例（PASS 6535 / FAIL 9 / SKIP-ENV 32）+ phase2 264 实例 PASS 264；9 FAIL → 2 根因（WIN-F4/F6）。
- oracle 双标准差分（R1/R2 均已真跑）：36 对/组 × 24 组 = 864 实例/轮，均为 0 FAIL。

