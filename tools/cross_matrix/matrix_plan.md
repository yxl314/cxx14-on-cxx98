# 全设备有效矩阵执行清单（历史计划快照，非当前基线）

> **历史计划快照（非当前基线，不得作为矩阵通过依据）**：本清单是 `main = 7f1853b` 时点的历史执行计划；
> **92+2 组矩阵尚未按当前基线重跑**，文中组合数/工具链/排除项仅作历史证据。排除 20 组是客观不存在的组合，
> **不是放行**；有效 92 组 ≠ 已执行 ≠ 已通过。当前 main 处于零容忍整改期（白名单/allowlist/跳过/已知差异
> 口径全部拆除），**门禁在违规清零前应 FAIL**；历史 PASS/矩阵结论不得作为当前验收依据。
> 执行前必须按当前基线重新预检、重跑门禁与矩阵。统一历史口径见
> `docs/历史文档索引.md`（已归档删除，`git log -- docs/历史文档索引.md` 可追溯）。
>
> **零容忍口径**：编排器不提供阶段跳过开关（历史阶段跳过参数已删除，传入即
> 未知参数退出 2）；**排除≠放行、未执行≠通过**。下表“排除”只说明组合客观
> 不存在/预检不可用，不产生 PASS 证据，不得计入验收通过。

> 基线：`main = 7f1853b`（P41 修复与 P44/P49/P53 工具/计数更新后；本清单按当时执行器同步，历史计划）。
> 执行器：`tools/cross_matrix/drive_matrix.sh` 在目标机统一用 `run_group.py` 逐组**单进程编译 + 串行运行**；**不使用 CMake/ctest**（老系统无 CMake；新系统同口径）。
> 校验器：`python3 tools/cross_matrix/validate_matrix_plan.py`（dry-run，不构建/不跑测试）。

## 0. 数字自洽

| 项 | 数量 | 说明 |
|---|---|---|
| 理论组合 | **112** | 7 设备 × {gcc,clang} × {64,32} × {Debug,O1,O2,O3} = 7×2×2×4 |
| 排除组合 | **20** | win11 clang32×4；macOS clang32×4 + gcc32×4；honor gcc32×4 + clang32×4 |
| **有效组合** | **92** | 112 − 20；全部走 `run_group.py`（无 CMake/ctest 两套路径） |
| MSVC 单列 | **2** | Win11 MSVC 19.51 x64/x86 独立 harness，**不混入 92** |

## 1. 设备 / 工具链 / 执行方式

| 设备 | OS | arch | 核数 | gcc | clang | 执行方式 | python | 源码/构建根 | 锁文件 |
|---|---|---|---|---|---|---|---|---|---|
| ubuntu26 | Ubuntu 26.04.1 LTS | x86_64 | 8 | gcc 15.2.0 | clang 22.1.2 | run_group.py（drive 同步 + 机器锁） | `python3` | `$REPO` | `/tmp/cxx14-matrix-ubuntu26.lock` |
| ubuntu22 | Ubuntu 22.04.5 LTS | x86_64 | 4 | gcc 11.4.0 | clang 14.0.0 | run_group.py（drive 同步 + 机器锁） | `python3` | `/home/wpx/cxx14-p7-matrix` | `/tmp/cxx14-matrix-ubuntu22.lock` |
| ubuntu16 | Ubuntu 16.04.7 LTS | x86_64 | 4 | gcc 5.4.0 | clang 3.8.0 | run_group.py（drive 同步 + 机器锁） | `python3` | `/home/wpx/cxx14-p7-matrix` | `/tmp/cxx14-matrix-ubuntu16.lock` |
| centos6 | CentOS 6.10 | x86_64 | 4 | gcc 4.4.7 | clang 3.4.2 | run_group.py（drive 同步 + 机器锁） | `/usr/local/bin/python3.11` | `/home/wpx/cxx14-p7-matrix` | `/tmp/cxx14-matrix-centos6.lock` |
| win11 | Windows 11 专业版 10.0.26300 (MSYS2) | x86_64 | 20 | MinGW gcc 16.2.0 (ucrt64) | MinGW clang 23.1.5 (ucrt64) | run_group.py（drive 同步 + 机器锁） | `/ucrt64/bin/python3` | `/c/Users/wpx/p7-matrix` | `/tmp/cxx14-matrix-win11.lock` |
| macos | macOS 15.7.7 (Darwin 24.6.0) | x86_64 | 8 | GNU gcc 14.4.0 | Apple clang 17.0.0 | run_group.py（drive 同步 + 机器锁） | `python3` | `/Users/wpx/cxx14-p7-matrix` | `/tmp/cxx14-matrix-macos.lock` |
| honor | Ubuntu 24.04.5 LTS (PRoot aarch64) | aarch64 | 2 | gcc 13.3.0 | clang 18.1.3 | run_group.py（drive 同步 + 机器锁） | `$HONOR_PY` | `/tmp/cxx14-p7-matrix` | `/tmp/cxx14-matrix-honor.lock` |

> 每台机器同一时间只跑一个组合；机器锁 `flock -w ${CXX14_MATRIX_LOCK_TIMEOUT:-21600}`（默认 6h，超时 exit 75）。
> honor：aarch64 仅 64 位，只允许 2 核（drive 导出 `CMAKE_BUILD_PARALLEL_LEVEL=2`/`MAKEFLAGS=-j2` 策略，run_group 自身串行）。

## 2. 有效组合总览（92）

| 设备 | gcc64 | gcc32 | clang64 | clang32 | 小计 |
|---|---|---|---|---|---|
| ubuntu26 | 4 | 4 | 4 | 4 | **16** |
| ubuntu22 | 4 | 4 | 4 | 4 | **16** |
| ubuntu16 | 4 | 4 | 4 | 4 | **16** |
| centos6 | 4 | 4 | 4 | 4 | **16** |
| win11 | 4 | 4 | 4 | 0 | **12** |
| macos | 4 | 0 | 4 | 0 | **8** |
| honor | 4 | 0 | 4 | 0 | **8** |
| **合计** | | | | | **92** |

## 3. 逐组合清单（92）

> 每行即一个有效组合；`executor tag` 是 drive_matrix.sh 生成的 `--label`（`<host>-<组>-<opt>`）；完整命令见 `matrix_plan.json` 的 `combos[*].commands`，统一模板见 §4.1。

### ubuntu26（16 组合）

| id | 编译器（版本） | 位宽 | 优化档 | executor tag（--label） | run_group 关键参数 |
|---|---|---|---|---|---|
| `ubuntu26-gcc-64-Debug` | gcc 15.2.0 | 64 | Debug | `ubuntu26-gcc64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu26-gcc-64-O1` | gcc 15.2.0 | 64 | O1 | `ubuntu26-gcc64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu26-gcc-64-O2` | gcc 15.2.0 | 64 | O2 | `ubuntu26-gcc64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu26-gcc-64-O3` | gcc 15.2.0 | 64 | O3 | `ubuntu26-gcc64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu26-gcc-32-Debug` | gcc 15.2.0 | 32 | Debug | `ubuntu26-gcc32-Debug` | `--opt Debug --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu26-gcc-32-O1` | gcc 15.2.0 | 32 | O1 | `ubuntu26-gcc32-O1` | `--opt O1 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu26-gcc-32-O2` | gcc 15.2.0 | 32 | O2 | `ubuntu26-gcc32-O2` | `--opt O2 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu26-gcc-32-O3` | gcc 15.2.0 | 32 | O3 | `ubuntu26-gcc32-O3` | `--opt O3 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu26-clang-64-Debug` | clang 22.1.2 | 64 | Debug | `ubuntu26-clang64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu26-clang-64-O1` | clang 22.1.2 | 64 | O1 | `ubuntu26-clang64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu26-clang-64-O2` | clang 22.1.2 | 64 | O2 | `ubuntu26-clang64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu26-clang-64-O3` | clang 22.1.2 | 64 | O3 | `ubuntu26-clang64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu26-clang-32-Debug` | clang 22.1.2 | 32 | Debug | `ubuntu26-clang32-Debug` | `--opt Debug --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu26-clang-32-O1` | clang 22.1.2 | 32 | O1 | `ubuntu26-clang32-O1` | `--opt O1 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu26-clang-32-O2` | clang 22.1.2 | 32 | O2 | `ubuntu26-clang32-O2` | `--opt O2 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu26-clang-32-O3` | clang 22.1.2 | 32 | O3 | `ubuntu26-clang32-O3` | `--opt O3 --extra-flags "-m32" --link-flags "" --jobs 1` |

### ubuntu22（16 组合）

| id | 编译器（版本） | 位宽 | 优化档 | executor tag（--label） | run_group 关键参数 |
|---|---|---|---|---|---|
| `ubuntu22-gcc-64-Debug` | gcc 11.4.0 | 64 | Debug | `ubuntu22-gcc64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu22-gcc-64-O1` | gcc 11.4.0 | 64 | O1 | `ubuntu22-gcc64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu22-gcc-64-O2` | gcc 11.4.0 | 64 | O2 | `ubuntu22-gcc64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu22-gcc-64-O3` | gcc 11.4.0 | 64 | O3 | `ubuntu22-gcc64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu22-gcc-32-Debug` | gcc 11.4.0 | 32 | Debug | `ubuntu22-gcc32-Debug` | `--opt Debug --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu22-gcc-32-O1` | gcc 11.4.0 | 32 | O1 | `ubuntu22-gcc32-O1` | `--opt O1 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu22-gcc-32-O2` | gcc 11.4.0 | 32 | O2 | `ubuntu22-gcc32-O2` | `--opt O2 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu22-gcc-32-O3` | gcc 11.4.0 | 32 | O3 | `ubuntu22-gcc32-O3` | `--opt O3 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu22-clang-64-Debug` | clang 14.0.0 | 64 | Debug | `ubuntu22-clang64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu22-clang-64-O1` | clang 14.0.0 | 64 | O1 | `ubuntu22-clang64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu22-clang-64-O2` | clang 14.0.0 | 64 | O2 | `ubuntu22-clang64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu22-clang-64-O3` | clang 14.0.0 | 64 | O3 | `ubuntu22-clang64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu22-clang-32-Debug` | clang 14.0.0 | 32 | Debug | `ubuntu22-clang32-Debug` | `--opt Debug --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu22-clang-32-O1` | clang 14.0.0 | 32 | O1 | `ubuntu22-clang32-O1` | `--opt O1 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu22-clang-32-O2` | clang 14.0.0 | 32 | O2 | `ubuntu22-clang32-O2` | `--opt O2 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu22-clang-32-O3` | clang 14.0.0 | 32 | O3 | `ubuntu22-clang32-O3` | `--opt O3 --extra-flags "-m32" --link-flags "" --jobs 1` |

### ubuntu16（16 组合）

| id | 编译器（版本） | 位宽 | 优化档 | executor tag（--label） | run_group 关键参数 |
|---|---|---|---|---|---|
| `ubuntu16-gcc-64-Debug` | gcc 5.4.0 | 64 | Debug | `ubuntu16-gcc64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu16-gcc-64-O1` | gcc 5.4.0 | 64 | O1 | `ubuntu16-gcc64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu16-gcc-64-O2` | gcc 5.4.0 | 64 | O2 | `ubuntu16-gcc64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu16-gcc-64-O3` | gcc 5.4.0 | 64 | O3 | `ubuntu16-gcc64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu16-gcc-32-Debug` | gcc 5.4.0 | 32 | Debug | `ubuntu16-gcc32-Debug` | `--opt Debug --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu16-gcc-32-O1` | gcc 5.4.0 | 32 | O1 | `ubuntu16-gcc32-O1` | `--opt O1 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu16-gcc-32-O2` | gcc 5.4.0 | 32 | O2 | `ubuntu16-gcc32-O2` | `--opt O2 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu16-gcc-32-O3` | gcc 5.4.0 | 32 | O3 | `ubuntu16-gcc32-O3` | `--opt O3 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu16-clang-64-Debug` | clang 3.8.0 | 64 | Debug | `ubuntu16-clang64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu16-clang-64-O1` | clang 3.8.0 | 64 | O1 | `ubuntu16-clang64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu16-clang-64-O2` | clang 3.8.0 | 64 | O2 | `ubuntu16-clang64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu16-clang-64-O3` | clang 3.8.0 | 64 | O3 | `ubuntu16-clang64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `ubuntu16-clang-32-Debug` | clang 3.8.0 | 32 | Debug | `ubuntu16-clang32-Debug` | `--opt Debug --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu16-clang-32-O1` | clang 3.8.0 | 32 | O1 | `ubuntu16-clang32-O1` | `--opt O1 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu16-clang-32-O2` | clang 3.8.0 | 32 | O2 | `ubuntu16-clang32-O2` | `--opt O2 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `ubuntu16-clang-32-O3` | clang 3.8.0 | 32 | O3 | `ubuntu16-clang32-O3` | `--opt O3 --extra-flags "-m32" --link-flags "" --jobs 1` |

### centos6（16 组合）

| id | 编译器（版本） | 位宽 | 优化档 | executor tag（--label） | run_group 关键参数 |
|---|---|---|---|---|---|
| `centos6-gcc-64-Debug` | gcc 4.4.7 | 64 | Debug | `centos6-gcc64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `centos6-gcc-64-O1` | gcc 4.4.7 | 64 | O1 | `centos6-gcc64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `centos6-gcc-64-O2` | gcc 4.4.7 | 64 | O2 | `centos6-gcc64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `centos6-gcc-64-O3` | gcc 4.4.7 | 64 | O3 | `centos6-gcc64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `centos6-gcc-32-Debug` | gcc 4.4.7 | 32 | Debug | `centos6-gcc32-Debug` | `--opt Debug --extra-flags "-m32" --link-flags "" --jobs 1` |
| `centos6-gcc-32-O1` | gcc 4.4.7 | 32 | O1 | `centos6-gcc32-O1` | `--opt O1 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `centos6-gcc-32-O2` | gcc 4.4.7 | 32 | O2 | `centos6-gcc32-O2` | `--opt O2 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `centos6-gcc-32-O3` | gcc 4.4.7 | 32 | O3 | `centos6-gcc32-O3` | `--opt O3 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `centos6-clang-64-Debug` | clang 3.4.2 | 64 | Debug | `centos6-clang64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `centos6-clang-64-O1` | clang 3.4.2 | 64 | O1 | `centos6-clang64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `centos6-clang-64-O2` | clang 3.4.2 | 64 | O2 | `centos6-clang64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `centos6-clang-64-O3` | clang 3.4.2 | 64 | O3 | `centos6-clang64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `centos6-clang-32-Debug` | clang 3.4.2 | 32 | Debug | `centos6-clang32-Debug` | `--opt Debug --extra-flags "-m32" --link-flags "" --jobs 1` |
| `centos6-clang-32-O1` | clang 3.4.2 | 32 | O1 | `centos6-clang32-O1` | `--opt O1 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `centos6-clang-32-O2` | clang 3.4.2 | 32 | O2 | `centos6-clang32-O2` | `--opt O2 --extra-flags "-m32" --link-flags "" --jobs 1` |
| `centos6-clang-32-O3` | clang 3.4.2 | 32 | O3 | `centos6-clang32-O3` | `--opt O3 --extra-flags "-m32" --link-flags "" --jobs 1` |

### win11（12 组合）

| id | 编译器（版本） | 位宽 | 优化档 | executor tag（--label） | run_group 关键参数 |
|---|---|---|---|---|---|
| `win11-gcc-64-Debug` | MinGW gcc 16.2.0 (ucrt64) | 64 | Debug | `win11-mingw-gcc64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `win11-gcc-64-O1` | MinGW gcc 16.2.0 (ucrt64) | 64 | O1 | `win11-mingw-gcc64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `win11-gcc-64-O2` | MinGW gcc 16.2.0 (ucrt64) | 64 | O2 | `win11-mingw-gcc64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `win11-gcc-64-O3` | MinGW gcc 16.2.0 (ucrt64) | 64 | O3 | `win11-mingw-gcc64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `win11-gcc-32-Debug` | MinGW gcc 16.2.0 (ucrt64) | 32 | Debug | `win11-mingw-gcc32-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `win11-gcc-32-O1` | MinGW gcc 16.2.0 (ucrt64) | 32 | O1 | `win11-mingw-gcc32-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `win11-gcc-32-O2` | MinGW gcc 16.2.0 (ucrt64) | 32 | O2 | `win11-mingw-gcc32-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `win11-gcc-32-O3` | MinGW gcc 16.2.0 (ucrt64) | 32 | O3 | `win11-mingw-gcc32-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `win11-clang-64-Debug` | MinGW clang 23.1.5 (ucrt64) | 64 | Debug | `win11-mingw-clang64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `win11-clang-64-O1` | MinGW clang 23.1.5 (ucrt64) | 64 | O1 | `win11-mingw-clang64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `win11-clang-64-O2` | MinGW clang 23.1.5 (ucrt64) | 64 | O2 | `win11-mingw-clang64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `win11-clang-64-O3` | MinGW clang 23.1.5 (ucrt64) | 64 | O3 | `win11-mingw-clang64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |

### macos（8 组合）

| id | 编译器（版本） | 位宽 | 优化档 | executor tag（--label） | run_group 关键参数 |
|---|---|---|---|---|---|
| `macos-gcc-64-Debug` | GNU gcc 14.4.0 | 64 | Debug | `macos-gnu-gcc14-64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `macos-gcc-64-O1` | GNU gcc 14.4.0 | 64 | O1 | `macos-gnu-gcc14-64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `macos-gcc-64-O2` | GNU gcc 14.4.0 | 64 | O2 | `macos-gnu-gcc14-64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `macos-gcc-64-O3` | GNU gcc 14.4.0 | 64 | O3 | `macos-gnu-gcc14-64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `macos-clang-64-Debug` | Apple clang 17.0.0 | 64 | Debug | `macos-clang64-Debug` | `--opt Debug --extra-flags "" --link-flags "-lc++abi" --jobs 1` |
| `macos-clang-64-O1` | Apple clang 17.0.0 | 64 | O1 | `macos-clang64-O1` | `--opt O1 --extra-flags "" --link-flags "-lc++abi" --jobs 1` |
| `macos-clang-64-O2` | Apple clang 17.0.0 | 64 | O2 | `macos-clang64-O2` | `--opt O2 --extra-flags "" --link-flags "-lc++abi" --jobs 1` |
| `macos-clang-64-O3` | Apple clang 17.0.0 | 64 | O3 | `macos-clang64-O3` | `--opt O3 --extra-flags "" --link-flags "-lc++abi" --jobs 1` |

### honor（8 组合）

| id | 编译器（版本） | 位宽 | 优化档 | executor tag（--label） | run_group 关键参数 |
|---|---|---|---|---|---|
| `honor-gcc-64-Debug` | gcc 13.3.0 | 64 | Debug | `honor-gcc64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `honor-gcc-64-O1` | gcc 13.3.0 | 64 | O1 | `honor-gcc64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `honor-gcc-64-O2` | gcc 13.3.0 | 64 | O2 | `honor-gcc64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `honor-gcc-64-O3` | gcc 13.3.0 | 64 | O3 | `honor-gcc64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |
| `honor-clang-64-Debug` | clang 18.1.3 | 64 | Debug | `honor-clang64-Debug` | `--opt Debug --extra-flags "" --link-flags "" --jobs 1` |
| `honor-clang-64-O1` | clang 18.1.3 | 64 | O1 | `honor-clang64-O1` | `--opt O1 --extra-flags "" --link-flags "" --jobs 1` |
| `honor-clang-64-O2` | clang 18.1.3 | 64 | O2 | `honor-clang64-O2` | `--opt O2 --extra-flags "" --link-flags "" --jobs 1` |
| `honor-clang-64-O3` | clang 18.1.3 | 64 | O3 | `honor-clang64-O3` | `--opt O3 --extra-flags "" --link-flags "" --jobs 1` |

## 4. 命令模板

> 与 `drive_matrix.sh` 生成的目标机脚本一致；`$REPO`/`$RESULTS`/`$HONOR_SSH`/`$HONOR_SCP` 见 `env_required`。

### 4.1 统一 run_group.py 模板（92 组；每组合一次）

```bash
# 以 ubuntu22-gcc64-Debug 为例（变量见 matrix_plan.json）
LOCK=/tmp/cxx14-matrix-ubuntu22.lock; exec 9>"$LOCK"; \
  flock -w ${CXX14_MATRIX_LOCK_TIMEOUT:-21600} 9 || { echo LOCK-TIMEOUT; exit 75; }
cd /home/wpx/cxx14-p7-matrix && python3 tools/cross_matrix/run_group.py \
  --repo /home/wpx/cxx14-p7-matrix --cxx g++ --label ubuntu22-gcc64-Debug \
  --opt Debug --extra-flags "" --link-flags "" --jobs 1 \
  --out /tmp/cxx14-grp-ubuntu22-gcc64-Debug \
  --json /home/wpx/cxx14-p7-matrix/out/ubuntu22-gcc64-Debug.json \
  --fail-log /home/wpx/cxx14-p7-matrix/out/ubuntu22-gcc64-Debug.fail.log \
  2>&1 | tee /home/wpx/cxx14-p7-matrix/out/ubuntu22-gcc64-Debug.log
grep -E 'RESULT pass=' /home/wpx/cxx14-p7-matrix/out/ubuntu22-gcc64-Debug.log \
  > /home/wpx/cxx14-p7-matrix/out/ubuntu22-gcc64-Debug.summary.txt
```

### 4.2 主机 / 组映射（与 drive_matrix.sh 的 host_groups() 一致）

| 设备 | style | ssh/scp | 源码根 | python | 组 label（cxx；extra_flags；link_flags） |
|---|---|---|---|---|---|
| ubuntu26 | local | 本地 | `$REPO` | `python3` | clang32(clang++; -m32; -); clang64(clang++; -; -); gcc32(g++; -m32; -); gcc64(g++; -; -) |
| ubuntu22 | remote | ? | `/home/wpx/cxx14-p7-matrix` | `python3` | clang32(clang++; -m32; -); clang64(clang++; -; -); gcc32(g++; -m32; -); gcc64(g++; -; -) |
| ubuntu16 | remote | ? | `/home/wpx/cxx14-p7-matrix` | `python3` | clang32(clang++; -m32; -); clang64(clang++; -; -); gcc32(g++; -m32; -); gcc64(g++; -; -) |
| centos6 | remote | ? | `/home/wpx/cxx14-p7-matrix` | `/usr/local/bin/python3.11` | clang32(clang++; -m32; -); clang64(clang++; -; -); gcc32(g++; -m32; -); gcc64(g++; -; -) |
| win11 | win | ? | `/c/Users/wpx/p7-matrix` | `/ucrt64/bin/python3` | mingw-clang64(/ucrt64/bin/clang++.exe; -; -); mingw-gcc32(/mingw32/bin/g++.exe; -; -); mingw-gcc64(/ucrt64/bin/g++.exe; -; -) |
| macos | remote | ? | `/Users/wpx/cxx14-p7-matrix` | `python3` | clang64(/usr/bin/clang++; -; -lc++abi); gnu-gcc14-64(/usr/local/bin/g++-14; -; -) |
| honor | remote | ? | `/tmp/cxx14-p7-matrix` | `$HONOR_PY` | clang64(clang++; -; -); gcc64(g++; -; -)（aarch64 仅 64 位；gcc32/clang32 属 P28 排除 8 组） |

### 4.3 源码同步（drive 统一 stage；每机一次）

```bash
tar czf /tmp/cxx14-matrix-src.tgz -C $REPO --exclude='third_party/gcc-6.4' \
  include tests third_party src tools/cross_matrix/run_group.py
# 远端（以 ubuntu22 为例；macOS/honor/win11 同构；win11 经 msys2 bash.exe）
ssh ubuntu22 "rm -rf '/home/wpx/cxx14-p7-matrix' && mkdir -p '/home/wpx/cxx14-p7-matrix'"
scp /tmp/cxx14-matrix-src.tgz ubuntu22:/home/wpx/cxx14-p7-matrix/src.tgz
ssh ubuntu22 "cd '/home/wpx/cxx14-p7-matrix' && tar xzf src.tgz && rm -f src.tgz"
```

### 4.4 MSVC 19.51（单列 2 组合，独立 harness）

```bash
cd $REPO && tools/msvc/run_matrix.sh --arch x64 --out tools/msvc/out/task26-x64
cd $REPO && tools/msvc/run_matrix.sh --arch x86 --out tools/msvc/out/task26-x86
# 参数最小验证：tools/msvc/run_matrix.sh --arch x64 --dry-run
```

## 5. 排除清单（20，客观不存在，不补造/不算失败；排除≠放行、未执行≠通过）

> 这 20 组不在 `drive_matrix.sh` 组表内（aarch64/win clang32/mac 32 位），因此 `--exclude` 不适用；本清单的 `excluded` 是排除口径权威来源，dry-run 以“组表未列 20”报出。

| 设备 | 编译器 | 位宽 | 优化档 | 排除原因 |
|---|---|---|---|---|
| win11 | clang | 32 | Debug | 32 位 clang 不存在：mingw32 无 clang++，ucrt64 clang++ 无 32 位目标库（-m32 失败 cannot find -lstdc++） |
| win11 | clang | 32 | O1 | 32 位 clang 不存在：mingw32 无 clang++，ucrt64 clang++ 无 32 位目标库（-m32 失败 cannot find -lstdc++） |
| win11 | clang | 32 | O2 | 32 位 clang 不存在：mingw32 无 clang++，ucrt64 clang++ 无 32 位目标库（-m32 失败 cannot find -lstdc++） |
| win11 | clang | 32 | O3 | 32 位 clang 不存在：mingw32 无 clang++，ucrt64 clang++ 无 32 位目标库（-m32 失败 cannot find -lstdc++） |
| macos | gcc | 32 | Debug | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| macos | gcc | 32 | O1 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| macos | gcc | 32 | O2 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| macos | gcc | 32 | O3 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| macos | clang | 32 | Debug | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| macos | clang | 32 | O1 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| macos | clang | 32 | O2 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| macos | clang | 32 | O3 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| honor | gcc | 32 | Debug | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| honor | gcc | 32 | O1 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| honor | gcc | 32 | O2 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| honor | gcc | 32 | O3 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| honor | clang | 32 | Debug | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| honor | clang | 32 | O1 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| honor | clang | 32 | O2 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| honor | clang | 32 | O3 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |

## 6. Win11 MSVC 19.51 x64/x86（单列 2 组合，不混入 92）

| id | arch | harness | 命令 |
|---|---|---|---|
| `win11-msvc-x64` | x64 | tools/msvc/run_matrix.sh（单一构建选项，无 4 优化档；用例数以 run_matrix.sh 实际注册为准） | `cd $REPO && tools/msvc/run_matrix.sh --arch x64 --out tools/msvc/out/task26-x64` |
| `win11-msvc-x86` | x86 | tools/msvc/run_matrix.sh（单一构建选项，无 4 优化档；用例数以 run_matrix.sh 实际注册为准） | `cd $REPO && tools/msvc/run_matrix.sh --arch x86 --out tools/msvc/out/task26-x86` |

## 7. 串行与锁规则（task-26 强制）

1. **每台机器同一时间只跑一个矩阵组合**：`/tmp/cxx14-matrix-<host>.lock`，`flock -w ${CXX14_MATRIX_LOCK_TIMEOUT:-21600}`（默认 21600 s；超时 exit 75；无 flock 退化为 `mkdir <lock>.d`）。
2. **组合内单进程串行**：`run_group.py` 顺序编译依赖后逐 TU 编译、逐用例运行；`--jobs` 是兼容参数（drive 默认 1，>1 也不会并发）；**不使用 ctest -jN**。
3. **honor 2 核**：drive 导出 `CMAKE_BUILD_PARALLEL_LEVEL=2`/`MAKEFLAGS=-j2` 作为策略口径；run_group 自身不并行；其它设备不并发组合。
4. **证据**：每组合 `<host>/<executor_tag>.json/.log/.fail.log`；串行证据在 `serial.log` 与 `<host>.log` 的 LOCK-WAIT/LOCK-ACQUIRED/GROUP-START/GROUP-END UTC 时间戳；汇总 `summary.tsv`、排除 `exclusions.tsv`。
5. 不同机器可并行；同一机器禁止并发组合。

## 8. dry-run 校验

```bash
python3 tools/cross_matrix/validate_matrix_plan.py           # 92/20/2 + 命令模板/执行器参数一致性
python3 tools/cross_matrix/validate_matrix_plan.py --print  # 额外打印示例命令（不执行）
tools/cross_matrix/drive_matrix.sh --dry-run --results /tmp/matrix-plan   # 打印各机组合与脚本，不执行
tools/cross_matrix/run_group.py --repo . --cxx g++ --opt Debug --dry-run  # 只打印单组命令
tools/msvc/run_matrix.sh --arch x64 --dry-run               # 只打印 MSVC 计划
```
