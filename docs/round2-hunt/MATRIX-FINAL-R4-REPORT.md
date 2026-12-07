# MATRIX-FINAL-R4-REPORT — 六机最终矩阵验收（Round-2 收口）

- 执行：lead + matrix-lin-a / matrix-lin-b / matrix-macos / win-matrix（2026-12-07 11:55–13:32 CST）
- **冻结 commit：`ac0080c2c70c280bfffc5c145b2c9ba440354e2f`**（feat/r2-integration，含 4 条 R2 P1/P2 修复 + 门禁修复）
- 最终主线：`r2-final-main`（= ac0080c + honor main `85ef02b` 文档合并 + 台账/文档同步；`git diff ac0080c..r2-final-main -- src` = 0）
- 树：工作树 tar `cxx14-final-ac0080c.tar.gz`，sha256 `d30b2526b792b89b2aaa6ec7b309487bcb000f72fe804ab40e34edbd7d5de435`（含 vendored googletest，排除 `.git` 与 `src/third_party/gcc-6.4`；解包 1090 文件）
- runner：`tools/cross_matrix/run_group_matrix.py`（R3 oracle 补丁版）sha256 `f85e089c6557d51376881f8661b4a26e35d04024ecffda7ee585362e9484dd5d`
- 单组 TU = **279** = 275 基线 + 4 个 R2 回归测试（deque ADL / make_shared 隐式转换 / tuple 嵌套引用 swap / pair 嵌套引用 swap）
- win11 适配（不改 runner 语义）：junction C:\msys64→C:\msys2、run_group_msvc VS_ROOT 适配、**DLP clang probe 用 cmd /c copy 从明文模板重落盘**（Tipray 透明加密）、WMI 分离启动+断点续跑。

## 1. 汇总（92 组主矩阵 + phase2）

| 机器 | 组数 | 每组 TU | 组结果 | PASS | FAIL | SKIP-ENV | 说明 |
|---|---|---|---|---|---|---|---|
| ubuntu26 | 16/16 | 279 | **全绿** | 4464 | 0 | 0 | 本机 Ubuntu 26.04 / gcc 15.2 / clang 22.1 |
| ubuntu22 | 16/16 | 279 | **全绿** | 4464 | 0 | 0 | Ubuntu 22.04 / gcc 11.4 / clang 14 |
| ubuntu16 | 16/16 | 279 | **全绿** | 4464 | 0 | 0 | Ubuntu 16.04 / gcc 5.4 / clang 3.8 |
| centos6 | 16/16 | 279 | **全绿** | 4464 | 0 | 0 | CentOS 6.10 / gcc 4.4.7 / clang 3.4.2（32 位 stdref 修复后真跑） |
| macos | 4/16 | 279 | **全绿** | 1116 | 0 | 0 | macOS 15.7.7 / Apple clang 17（clang64×4；无 gcc/无 i386 SDK = 平台不适用） |
| win11 | 24/16 | 279 | **全绿** | 6664 | 0 | 32 | Windows 11 / MinGW gcc16.2+clang23.1 / MSVC 14.51（MSVC 4 条 FORCE_SYNC 平台排除） |
| **合计** | **92** | - | **92/92 实测** | **25636** | **0** | **32** | - |

> SKIP-ENV 32 = win11 MSVC 8 组 × 4 条 `FORCE_SYNC` 平台排除（MSVC 无 `__sync_*` 内建，contract 已登记），非失败、非未执行。

### 1.1 win11 phase2（11 TU × 24 组）

| 组数 | TU/组 | TU 实例 | PASS | FAIL | SKIP |
|---|---|---|---|---|---|
| 24 | 11 | 264 | **264** | **0** | **0** |

## 2. 逐机组明细

### ubuntu26

| 组 | PASS | FAIL | SKIP | total | elapsed(s) | warnings | stdref |
|---|---|---|---|---|---|---|---|
| ubuntu26-clang32-Debug | 279 | 0 | 0 | 279 | 295.7 | 28 | clang++ |
| ubuntu26-clang32-O1 | 279 | 0 | 0 | 279 | 342.6 | 28 | clang++ |
| ubuntu26-clang32-O2 | 279 | 0 | 0 | 279 | 359.8 | 28 | clang++ |
| ubuntu26-clang32-O3 | 279 | 0 | 0 | 279 | 365.6 | 28 | clang++ |
| ubuntu26-clang64-Debug | 279 | 0 | 0 | 279 | 336.0 | 0 | clang++ |
| ubuntu26-clang64-O1 | 279 | 0 | 0 | 279 | 387.0 | 0 | clang++ |
| ubuntu26-clang64-O2 | 279 | 0 | 0 | 279 | 408.0 | 0 | clang++ |
| ubuntu26-clang64-O3 | 279 | 0 | 0 | 279 | 413.5 | 0 | clang++ |
| ubuntu26-gcc32-Debug | 279 | 0 | 0 | 279 | 315.4 | 2 | g++ |
| ubuntu26-gcc32-O1 | 279 | 0 | 0 | 279 | 357.8 | 36 | g++ |
| ubuntu26-gcc32-O2 | 279 | 0 | 0 | 279 | 446.6 | 26 | g++ |
| ubuntu26-gcc32-O3 | 279 | 0 | 0 | 279 | 473.2 | 2 | g++ |
| ubuntu26-gcc64-Debug | 279 | 0 | 0 | 279 | 353.2 | 0 | g++ |
| ubuntu26-gcc64-O1 | 279 | 0 | 0 | 279 | 376.4 | 34 | g++ |
| ubuntu26-gcc64-O2 | 279 | 0 | 0 | 279 | 448.6 | 24 | g++ |
| ubuntu26-gcc64-O3 | 279 | 0 | 0 | 279 | 478.0 | 0 | g++ |

### ubuntu22

| 组 | PASS | FAIL | SKIP | total | elapsed(s) | warnings | stdref |
|---|---|---|---|---|---|---|---|
| ubuntu22-clang32-Debug | 279 | 0 | 0 | 279 | 255.5 | 28 | clang++ |
| ubuntu22-clang32-O1 | 279 | 0 | 0 | 279 | 314.8 | 28 | clang++ |
| ubuntu22-clang32-O2 | 279 | 0 | 0 | 279 | 328.5 | 28 | clang++ |
| ubuntu22-clang32-O3 | 279 | 0 | 0 | 279 | 330.1 | 28 | clang++ |
| ubuntu22-clang64-Debug | 279 | 0 | 0 | 279 | 321.3 | 2 | clang++ |
| ubuntu22-clang64-O1 | 279 | 0 | 0 | 279 | 395.4 | 2 | clang++ |
| ubuntu22-clang64-O2 | 279 | 0 | 0 | 279 | 418.9 | 2 | clang++ |
| ubuntu22-clang64-O3 | 279 | 0 | 0 | 279 | 424.1 | 2 | clang++ |
| ubuntu22-gcc32-Debug | 279 | 0 | 0 | 279 | 336.9 | 27 | g++ |
| ubuntu22-gcc32-O1 | 279 | 0 | 0 | 279 | 362.9 | 50 | g++ |
| ubuntu22-gcc32-O2 | 279 | 0 | 0 | 279 | 433.9 | 52 | g++ |
| ubuntu22-gcc32-O3 | 279 | 0 | 0 | 279 | 462.3 | 58 | g++ |
| ubuntu22-gcc64-Debug | 279 | 0 | 0 | 279 | 418.4 | 17 | g++ |
| ubuntu22-gcc64-O1 | 279 | 0 | 0 | 279 | 418.6 | 40 | g++ |
| ubuntu22-gcc64-O2 | 279 | 0 | 0 | 279 | 471.5 | 42 | g++ |
| ubuntu22-gcc64-O3 | 279 | 0 | 0 | 279 | 489.1 | 48 | g++ |

### ubuntu16

| 组 | PASS | FAIL | SKIP | total | elapsed(s) | warnings | stdref |
|---|---|---|---|---|---|---|---|
| ubuntu16-clang32-Debug | 279 | 0 | 0 | 279 | 234.0 | 14 | clang++ |
| ubuntu16-clang32-O1 | 279 | 0 | 0 | 279 | 263.9 | 14 | clang++ |
| ubuntu16-clang32-O2 | 279 | 0 | 0 | 279 | 311.2 | 14 | clang++ |
| ubuntu16-clang32-O3 | 279 | 0 | 0 | 279 | 316.6 | 14 | clang++ |
| ubuntu16-clang64-Debug | 279 | 0 | 0 | 279 | 233.2 | 13 | clang++ |
| ubuntu16-clang64-O1 | 279 | 0 | 0 | 279 | 269.6 | 13 | clang++ |
| ubuntu16-clang64-O2 | 279 | 0 | 0 | 279 | 325.7 | 13 | clang++ |
| ubuntu16-clang64-O3 | 279 | 0 | 0 | 279 | 331.6 | 13 | clang++ |
| ubuntu16-gcc32-Debug | 279 | 0 | 0 | 279 | 203.8 | 27 | g++ |
| ubuntu16-gcc32-O1 | 279 | 0 | 0 | 279 | 217.4 | 27 | g++ |
| ubuntu16-gcc32-O2 | 279 | 0 | 0 | 279 | 261.8 | 27 | g++ |
| ubuntu16-gcc32-O3 | 279 | 0 | 0 | 279 | 270.0 | 27 | g++ |
| ubuntu16-gcc64-Debug | 279 | 0 | 0 | 279 | 251.3 | 17 | g++ |
| ubuntu16-gcc64-O1 | 279 | 0 | 0 | 279 | 258.6 | 17 | g++ |
| ubuntu16-gcc64-O2 | 279 | 0 | 0 | 279 | 311.8 | 17 | g++ |
| ubuntu16-gcc64-O3 | 279 | 0 | 0 | 279 | 328.2 | 17 | g++ |

### centos6

| 组 | PASS | FAIL | SKIP | total | elapsed(s) | warnings | stdref |
|---|---|---|---|---|---|---|---|
| centos6-clang32-Debug | 279 | 0 | 0 | 279 | 229.4 | 529 | /usr/local/bin/g++-9 |
| centos6-clang32-O1 | 279 | 0 | 0 | 279 | 240.3 | 529 | /usr/local/bin/g++-9 |
| centos6-clang32-O2 | 279 | 0 | 0 | 279 | 299.2 | 529 | /usr/local/bin/g++-9 |
| centos6-clang32-O3 | 279 | 0 | 0 | 279 | 304.6 | 529 | /usr/local/bin/g++-9 |
| centos6-clang64-Debug | 279 | 0 | 0 | 279 | 187.5 | 529 | /usr/local/bin/g++-9 |
| centos6-clang64-O1 | 279 | 0 | 0 | 279 | 200.1 | 529 | /usr/local/bin/g++-9 |
| centos6-clang64-O2 | 279 | 0 | 0 | 279 | 245.7 | 529 | /usr/local/bin/g++-9 |
| centos6-clang64-O3 | 279 | 0 | 0 | 279 | 249.0 | 529 | /usr/local/bin/g++-9 |
| centos6-gcc32-Debug | 279 | 0 | 0 | 279 | 105.2 | 0 | /usr/local/bin/g++-9 |
| centos6-gcc32-O1 | 279 | 0 | 0 | 279 | 116.2 | 0 | /usr/local/bin/g++-9 |
| centos6-gcc32-O2 | 279 | 0 | 0 | 279 | 138.0 | 0 | /usr/local/bin/g++-9 |
| centos6-gcc32-O3 | 279 | 0 | 0 | 279 | 167.6 | 0 | /usr/local/bin/g++-9 |
| centos6-gcc64-Debug | 279 | 0 | 0 | 279 | 74.7 | 0 | /usr/local/bin/g++-9 |
| centos6-gcc64-O1 | 279 | 0 | 0 | 279 | 60.9 | 0 | /usr/local/bin/g++-9 |
| centos6-gcc64-O2 | 279 | 0 | 0 | 279 | 62.5 | 0 | /usr/local/bin/g++-9 |
| centos6-gcc64-O3 | 279 | 0 | 0 | 279 | 62.6 | 0 | /usr/local/bin/g++-9 |

### macos

| 组 | PASS | FAIL | SKIP | total | elapsed(s) | warnings | stdref |
|---|---|---|---|---|---|---|---|
| macos-clang64-Debug | 279 | 0 | 0 | 279 | 532.1 | 3 | clang++ |
| macos-clang64-O1 | 279 | 0 | 0 | 279 | 477.5 | 3 | clang++ |
| macos-clang64-O2 | 279 | 0 | 0 | 279 | 385.4 | 3 | clang++ |
| macos-clang64-O3 | 279 | 0 | 0 | 279 | 427.5 | 3 | clang++ |

### win11

| 组 | PASS | FAIL | SKIP | total | elapsed(s) | warnings | stdref |
|---|---|---|---|---|---|---|---|
| win11-clang32-Debug | 279 | 0 | 0 | 279 | 462.9 | 21 |  |
| win11-clang32-O1 | 279 | 0 | 0 | 279 | 438.2 | 21 |  |
| win11-clang32-O2 | 279 | 0 | 0 | 279 | 451.0 | 21 |  |
| win11-clang32-O3 | 279 | 0 | 0 | 279 | 457.3 | 21 |  |
| win11-clang64-Debug | 279 | 0 | 0 | 279 | 451.3 | 21 |  |
| win11-clang64-O1 | 279 | 0 | 0 | 279 | 438.6 | 21 |  |
| win11-clang64-O2 | 279 | 0 | 0 | 279 | 407.8 | 21 |  |
| win11-clang64-O3 | 279 | 0 | 0 | 279 | 420.5 | 21 |  |
| win11-gcc32-Debug | 279 | 0 | 0 | 279 | 571.6 | 2 |  |
| win11-gcc32-O1 | 279 | 0 | 0 | 279 | 485.7 | 36 |  |
| win11-gcc32-O2 | 279 | 0 | 0 | 279 | 538.2 | 25 |  |
| win11-gcc32-O3 | 279 | 0 | 0 | 279 | 569.7 | 2 |  |
| win11-gcc64-Debug | 279 | 0 | 0 | 279 | 955.1 | 2 |  |
| win11-gcc64-O1 | 279 | 0 | 0 | 279 | 859.0 | 36 |  |
| win11-gcc64-O2 | 279 | 0 | 0 | 279 | 932.7 | 25 |  |
| win11-gcc64-O3 | 279 | 0 | 0 | 279 | 969.5 | 2 |  |
| win11-msvc32-Debug | 275 | 0 | 4 | 279 | 448.7 | 5 |  |
| win11-msvc32-O1 | 275 | 0 | 4 | 279 | 475.8 | 5 |  |
| win11-msvc32-O2 | 275 | 0 | 4 | 279 | 498.8 | 5 |  |
| win11-msvc32-O3 | 275 | 0 | 4 | 279 | 459.8 | 5 |  |
| win11-msvc64-Debug | 275 | 0 | 4 | 279 | 360.6 | 5 |  |
| win11-msvc64-O1 | 275 | 0 | 4 | 279 | 406.8 | 5 |  |
| win11-msvc64-O2 | 275 | 0 | 4 | 279 | 425.5 | 5 |  |
| win11-msvc64-O3 | 275 | 0 | 4 | 279 | 474.6 | 5 |  |

## 3. 与 Round-3（R3）的差异

- R3 口径：Linux 四机（centos6/centos7/ubuntu16/ubuntu26）64 组、275 TU；win11 R3 仅部分确认。
- R4 口径：**六机 92 组、279 TU**（ubuntu22/ubuntu26/ubuntu16/centos6 各 16 + macOS 4 + win11 24）+ win11 phase2 24×11。
- centos7 已不在本轮六机清单（本机 ssh 别名无 centos7；`docs/TEAM_CONSTITUTION.md` 六机为 ubuntu26/ubuntu22/ubuntu16/centos6/macos/win11）。
- R3 遗留项全部闭环：ubuntu26-gcc32-O2（/tmp tmpfs 配额）在 R4 以 TMPDIR=$HOME/tmp 真跑 279/0/0；win11 R3 未确认组 + phase2 在 R4 全量补齐；macOS 首次纳入正式矩阵（4/4）。
- win11 WIN-F7（MSVC 8 组 FORCE_LOCK 宏不一致）由 `0cb8805` 修复：R3 基线 270/1/4 → R4 275/0/4。

## 4. 环境限制与证据

| 项 | 登记 |
|---|---|
| macOS 无 i386 SDK / 无 gcc | 32 位组与 gcc 组不适用，macOS 有效组 = clang64×4；不计 skip/fail |
| win11 MSVC 无 `__sync_*` | FORCE_SYNC 4 条/组平台排除（8×4=32 SKIP-ENV） |
| centos6 32 位 C++14 参考编译器 | devtoolset-9 i686 libstdc++ 本机重构建（`/usr/local/bin/g++-9`），36/36 stdref 编译通过；见 `reports/CENTOS6-M32-REF-REPORT.md` |
| 本机 /tmp 3.7G tmpfs | 矩阵 scratch/TMPDIR 全部放 $HOME；ubuntu26 16 组全绿 |
| 旧编译器 warnings | 全部为测试 TU/老编译器历史基线告警（-Wself-assign-overloaded unknown pragma、-Wconstant-logical-operand 等），非库头、不计 FAIL；库头在 gcc15/clang22 主配置 0 warning |

证据目录：`~/桌面/tmp/cxx14-local/honor-all/MATRIX-FINAL-R4/{ubuntu26,ubuntu22,ubuntu16,centos6,macos}/`、
`~/桌面/tmp/cxx14-local/honor-all/MATRIX-WIN11-RESULTS/final4-ac0080c/{results,results-phase2,EVIDENCE.md,PROVENANCE.txt}`；
逐机报告：`MATRIX-FINAL-R4-LINUX-A.md` / `-LINUX-B.md` / `-MACOS.md` / `MATRIX-WIN11-REPORT.md`（R4 节）。

## 5. 结论

**六机验收通过**：冻结 `ac0080c` 上 92/92 组主矩阵实测完成，PASS 25636 / FAIL 0 / SKIP-ENV 32（全部为已登记平台排除）；
win11 phase2 264/264 PASS。与 R3 相比补齐了 ubuntu22、macOS 与 win11 全部组，并闭环全部遗留项。
