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
| 公开模块测试 TU（`cxx14_public`） | **275** |
| Phase 2 集成测试（`cxx14_integration`） | **11** |
| 默认合计 | **286** |
| infra 门禁（`CXX14_ENABLE_INFRA_TESTS=ON`） | **45** |
| legacy 语料（composite/cross） | 22 |
| 负向用例（必须编译失败） | 238 |
| 公开模块数 | 17 + 伞头（18 个公开映射） |

## 3. 本地验收（构建机 ubuntu26，网络中断前完成）

| 配置 | 结果 |
|---|---|
| g++ 15.2 **Release** | **286/286 PASS**，0 warning / 0 error |
| g++ 15.2 **Debug (-O0)** | **286/286 PASS**，0 warning / 0 error |
| clang++ 21.1 **Release** | **286/286 PASS**，0 warning / 0 error |
| infra 45/45 | PASS |
| 静态门禁 | `check_layout` / `check_test_includes` / `test_purity` / `test_scope_matrix` 全 PASS |

## 4. 五机矩阵（Round-3，树 `8ed1021`）

| 机器 | 组数 | 用例格 | FAIL | SKIP-ENV | 状态 |
|---|---|---|---|---|---|
| centos6 | 16/16 | 4,400 | **0** | **0** | ✅ 已确认 |
| centos7 | 16/16 | 4,400 | **0** | **0** | ✅ 已确认 |
| ubuntu16 | 16/16 | 4,400 | **0** | **0** | ✅ 已确认 |
| ubuntu26 | 15/16 全绿 + 1 环境失败 | 4,399 + 1 | **0（语义）** | 0 | ⚠️ `ubuntu26-gcc32-O2` 为 **/tmp tmpfs 配额**（编译期写临时文件失败，fail.log 原文 `error writing to /tmp/cc*.s: 超出磁盘配额`），**非语义失败**；清理后重跑因网络中断未取回 → **未确认** |
| win11 | 6/24 已确认全绿 + 4 组结果未取回 + 14 组未跑 | 1,650（已确认部分） | **0（已确认部分）** | 32（平台排除，R2 确认口径） | ⚠️ round-3 中途两次网络中断：已确认 `gcc64×4 + gcc32-Debug/O1` 共 6 组 275/0/0；`gcc32-O2/O3`、`clang64-Debug/O1` 远端 JSON 存在但未取回；其余 14 组无结果证据；phase2 0/24。**未确认** |

**Linux 四机汇总（R3）**：64 组中 **63 组实测 275/275 PASS、FAIL=0、SKIP=0**；1 组（`ubuntu26-gcc32-O2`）为环境性 BUILD-FAIL，待重跑。
**win11 汇总（R3）**：已确认 6 组 **1,650/1,650 PASS、FAIL=0、SKIP=0**；4 组远端 JSON 未取回；14 组未跑；phase2 未执行——均标「未确认（网络中断）」，恢复命令见 `MATRIX-WIN11-REPORT.md` §9（`--tasks` 断点续跑 + `--phase2` + 汇总脚本，约 45–60 分钟可补齐）。
**证据**：本地镜像 `/home/honor/桌面/code/MATRIX-LINUX-RESULTS-R3/`（64 个 JSON + `_summary/r3_group_matrix.tsv` + `r3_skip_env.tsv` 仅表头 + `r2_r3_skip_disposition.tsv` 600 行）；报告 `MATRIX-LINUX-REPORT.md` PART C。

**32 位 std C++14 参考侧 SKIP-ENV 已全部消除**（原 600 条）：
- centos6/7：本机构建 GCC 9.3.0 32 位 `libgcc`+`libstdc++` 并补入 devtoolset-9 `9/32`（`tools/cross_matrix/build_gcc9_m32.sh`）
- ubuntu16：参考侧 3 个资产按标准回退（`fix/r2-skip`，`9f0e96b`）
- ubuntu26：天然支持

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

## 7. 待补验清单（网络恢复后）

1. `ubuntu26-gcc32-O2` 重跑确认 275/0/0（清理 /tmp 或 `TMPDIR=$HOME/tmp`）
2. win11 round-3：取回 4 组已完成 JSON + 补跑 14 组 + phase2 11×24（复用已同步的 `C:\cxx14-matrix\runs\round3-286` 树与工具，约 45–60 分钟）
3. 五机矩阵汇总表补齐后，把本文档 §4 的「未确认」改为实测结论
4. 19 个狩猎任务（task-14..32）：基线已冻结，可派发
