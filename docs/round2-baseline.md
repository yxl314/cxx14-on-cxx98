# Round-2 冻结基线（2026-12-07）

> 本文件定义第二轮 Bug 狩猎的**冻结基线**。狩猎必须以本基线为准；基线之外的改动若发生，需 lead 重新冻结。
>
> **重要说明**：基线冻结时远端 mesh（192.168.3.19 / 192.168.220.x）因网络拓扑变更不可达，
> 因此部分矩阵格标注为「未确认（网络中断）」。这些格不影响基线代码内容（commit 已定），
> 但影响"五机全绿"的最终结论，恢复后需补验。

## 1. 基线 commit

| 项 | 值 |
|---|---|
| 仓库 | `/home/honor/桌面/code/wt-r5/base` |
| 分支 | `main` |
| **基线 HEAD** | **`8ed1021`**（代码与测试基线）；`3988d74` 仅文档/计数更新，不改变代码与测试 |
| 相对 `origin/main` | 46 个提交，**未推送** |

> 狩猎任务按工作区当前文件（= `3988d74` 内容）执行；两者代码一致，仅文档差异。

## 2. 测试与用例基线

| 项 | 数量 |
|---|---|
| 公开模块测试 TU（`cxx14_public`） | **279**（275 基线 + 4 个 R2 回归测试：deque ADL / make_shared 隐式转换 / tuple 嵌套引用 swap / pair 嵌套引用 swap） |
| Phase 2 集成测试（`cxx14_integration`） | **11** |
| 默认合计 | **290** |
| infra 门禁（`CXX14_ENABLE_INFRA_TESTS=ON`） | **45** |
| legacy 语料（composite/cross） | 22 |
| 负向用例（必须编译失败） | 238 |
| 公开模块数 | 17 + 伞头（18 个公开映射） |

## 3. 本地验收（构建机 ubuntu26，网络中断前完成）

| 配置 | 结果 |
|---|---|
| g++ 15.2 **Release** | **335/335 PASS**，0 warning / 0 error（286 公开+集成 + 45 infra + 4 R2 回归） |
| g++ 15.2 **Debug (-O0)** | **335/335 PASS**，0 warning / 0 error |
| clang++ 22.1 **Release** | **335/335 PASS**，0 warning / 0 error |
| infra 45/45 | PASS |
| 静态门禁 | `check_layout` / `check_test_includes` / `test_purity` / `test_scope_matrix` 全 PASS |

## 4. 六机矩阵（Round-4 R4 最终验收，冻结 `ac0080c`）

> R4 口径：**六机 92 组主矩阵 = Linux 4 机 ×16 + macOS clang64×4 + win11 24**，单组 **279 TU**（275 基线 + 4 R2 回归）；
> win11 另跑 phase2 11×24。全部在**同一冻结 commit `ac0080c`** 上实测（详报 `reports/MATRIX-FINAL-R4-REPORT.md`，交付 honor `R2-REPORTS-2026-12-07/`）。

| 机器 | 组数 | 组结果 | PASS | FAIL | SKIP-ENV | 备注 |
|---|---|---|---|---|---|---|
| ubuntu26（本机） | 16/16 | ✅ | 4,464 | **0** | **0** | gcc15.2 / clang22.1，x64+m32 |
| ubuntu22 | 16/16 | ✅ | 4,464 | **0** | **0** | gcc11.4 / clang14（首次纳入正式矩阵） |
| ubuntu16 | 16/16 | ✅ | 4,464 | **0** | **0** | gcc5.4 / clang3.8 |
| centos6 | 16/16 | ✅ | 4,464 | **0** | **0** | gcc4.4.7 / clang3.4.2（32 位 stdref 环境已修复，36/36 stdref 编译通过） |
| macos | 4/4 | ✅ | 1,116 | **0** | **0** | Apple clang 17；无 gcc/无 i386 SDK = 平台不适用（有效组 clang64×4） |
| win11 | 24/24 | ✅ | 6,664 | **0** | **32** | MinGW 16 组 279/0/0；MSVC 8 组 275/0/4（4×8=32 条 FORCE_SYNC 平台排除，MSVC 无 `__sync_*`） |
| **主矩阵合计** | **92/92** | ✅ | **25,636** | **0** | **32** | - |
| win11 phase2 | 24/24 | ✅ | 264 | **0** | **0** | 11 TU/组 |

**与 R3 的差异/闭环**：
- R3（64 组 Linux + win11 部分）→ R4 补齐 **ubuntu22**、**macOS**、**win11 全部 24 组 + phase2**；
  centos7 不再在本轮六机清单（本机 mesh 无该别名）。
- R3 遗留 `ubuntu26-gcc32-O2`（/tmp tmpfs 配额）→ R4 以 `TMPDIR=$HOME/tmp` 真跑 279/0/0 闭环。
- win11 WIN-F7（MSVC FORCE_LOCK 宏与 `is_lock_free()` 不一致）→ `0cb8805` 修复，R3 基线 270/1/4 → R4 **275/0/4**（FAIL=0）。
- 旧编译器 warnings 均为测试 TU/历史基线告警（非库头），不计 FAIL；库头在主配置 0 warning。

## 5. 平台与工具链事实

| 项 | 值 |
|---|---|
| centos6 | CentOS 6.10，gcc 4.4.7 / clang 3.4.2，devtoolset-9 + 自建 32 位 libstdc++（GLIBC ≤2.6） |
| centos7 | CentOS 7.9，gcc 4.8.5 / clang 3.4.2，devtoolset-9 + 自建 32 位 libstdc++ |
| ubuntu16 | Ubuntu 16.04，gcc 5.4.0 / clang 3.8.0 |
| ubuntu26 | 构建机，gcc 15.2 / clang 21.1 |
| win11 | Windows 11，MSVC 14.52（VS18）/ MSYS2 gcc 16.2 / clang 23.1 |
| 矩阵驱动 | `tools/cross_matrix/run_matrix_r3.sh`（已入树 `8ed1021`）；运行器 `tools/cross_matrix/run_group.py`（含 oracle/stdref/链接 flags 补丁，`a180a5e`） |
| 32 位组 stdref | `--stdref-cxx=/usr/local/bin/g++-9`（centos6/7） |
| 已知坑 | 构建机 `/tmp` 是 3.7G tmpfs，跑矩阵前必须清理或 `TMPDIR=$HOME/tmp`；win11 的 clang32 用 `--target=i686-w64-mingw32 --sysroot=C:/msys64/mingw32` |

## 6. 冻结后允许的改动

- **狩猎阶段禁止修改产品源码与既有测试**（只读，实验代码放 /tmp 或远端工作目录）
- 仅在修复阶段（裁决后）允许按台账修改

## 7. 待补验清单（2026-12-07 已全部闭环）

1. ~~`ubuntu26-gcc32-O2` 重跑确认~~ → R4 实测 279/0/0（TMPDIR=$HOME/tmp）。
2. ~~win11 round-3 补齐~~ → R4 24/24 主矩阵 + phase2 24/24 全绿（MinGW 279/0/0；MSVC 275/0/4 平台 SKIP）。
3. ~~矩阵汇总表补齐~~ → `reports/MATRIX-FINAL-R4-REPORT.md`（六机 92 组 + phase2）。
4. ~~19 个狩猎任务~~ → task-4..22 全部完成，裁决见 `docs/round2-bug-ledger.md`；4 条 P1/P2 + 1 条阻断项已修复并入 `ac0080c`。
