# 全设备工具链预检（历史快照，非当前基线）

> **CMake 版本说明（后续更新）**：本快照中“仓库要求 CMake ≥3.16”是历史事实；工程
> CMake 最低要求现已降至 **2.8.12**，并在 CentOS6（cmake 2.8.12.2）与 Ubuntu16（3.5.1）
> 上完成 configure/build 验证。历史矩阵执行仍以 `run_group.py` 为准，本快照数据保留原样。

> **历史预检快照（非当前基线，不得作为当前通过/矩阵依据）**：本预检是 `main = 8812e31` 时点的历史记录，
> 未跑库测试、未跑全量、未改库代码；**92+2 组矩阵尚未按当前基线重跑**。预检结论只说明当时工具链可用性，
> 不是库/矩阵通过，不作为豁免；当前 main 处于零容忍整改期，**门禁在违规清零前应 FAIL**，执行前必须按
> 当前基线重新预检。统一历史口径见 `docs/历史文档索引.md`（已归档删除，`git log -- docs/历史文档索引.md` 可追溯）。

> **零容忍口径**：矩阵编排器不提供任何阶段跳过开关（历史阶段跳过参数已删除，
> 传入即未知参数退出 2）；**排除≠放行、未执行≠通过**。下表“排除”只表示该组合
> 客观不存在/预检不可用，不生成 PASS 证据，也不得作为当前验收依据。

> 目的：为 task-26 最终矩阵（7 设备 × {gcc,clang} × {64,32} × {Debug,O1,O2,O3}，理论 16/设备）提前确认组合可用性。
> 本预检**不跑库测试、不跑全量、不改 include**；每台设备仅版本查询 + 最小 `int main(){return 0;}` 编译/运行，honor 限定轻量命令（2 核策略，串行）。

## 1. 设备与环境（真实采集）

| 设备 | OS / 内核 | 架构 | CPU 核数 | 内存 | /tmp 可用 (矩阵建议工作盘) | 工具链（gcc / clang） | cmake / ninja / python3 | clang-query |
|---|---|---|---|---|---|---|---|---|
| ubuntu26（本机） | Ubuntu 26.04.1 LTS / 7.0.0-31 | x86_64 | 8（Ultra 7 265K） | 7376 MB | 2.6 G（tmpfs 3.7G；**建议构建放 /home，85G 可用**） | gcc 15.2.0 / clang 22.1.2（另有 g++-9 9.5.0、g++-4.4 4.4.7） | 4.2.3 / 1.13.2 / 3.14.4 | 有（22.1.2） |
| ubuntu22 | Ubuntu 22.04.5 LTS / 6.8.0-136 | x86_64 | 4 | 3868 MB | 27 G | gcc 11.4.0 / clang 14.0.0（另有 g++-9 9.5.0） | 3.22.1 / 1.10.1 / 3.10.12 | 无 |
| ubuntu16 | Ubuntu 16.04.7 LTS / 4.15.0-142 | x86_64 | 4 | 3921 MB | 93 G | gcc 5.4.0 / clang 3.8.0 | **3.5.1** / **无 ninja** / 3.5.2 | 有（3.8.0） |
| centos6 | CentOS 6.10 / 2.6.32-754 | x86_64 | 4 | 3816 MB | / 41 G 可用（/home 27 G） | gcc 4.4.7（ccache）/ clang 3.4.2（另有 g++-9 9.1.1） | **无 cmake** / 1.7.2 / 3.4.10（另有 python3.11） | 无 |
| win11 | Windows 11 专业版 10.0.26300 | x86_64 | 20 逻辑核 | 32105 MB | C: 339 G 可用（MSYS2 tmp 在 C:） | MSVC cl 19.51.36260（x64/x86）；MinGW ucrt64 g++ 16.2.0、ucrt64 clang++ 23.1.5、mingw32 g++ 16.2.0、**mingw32 clang++ 不存在** | 4.5.1 / 1.13.2 / 3.14.10 | 无 |
| macos | macOS 15.7.7（Darwin 24.6.0） | x86_64 | 8 | 8192 MB | 91 Gi | Apple clang 17.0.0 / GNU g++-14 14.4.0（SDK 15.5） | 4.5.1（**在 /usr/local/bin，非交互 PATH 需显式加**）/ **无 ninja，用 Unix Makefiles** / 3.9.6 | 无 |
| honor | Ubuntu 24.04.5 LTS（PRoot-Distro，aarch64，SoC SM8850） | **aarch64** | 8 硬件核，**策略只允许 2 核** | 15440 MB | 233 G（PRoot/F2FS，构建放 /tmp，勿写仓库） | gcc 13.3.0 / clang 18.1.3 | 3.28.3 / 1.11.1 / 3.12.3 | 无 |

采集命令（统一）：`uname -srm; /etc/os-release; nproc; /proc/meminfo; df -h /tmp /; <cxx> --version; cmake/ninja/python3 --version; command -v clang-query`；win11 另用 `powershell OSVersion/Processor`，honor 经 `sshpass -p 123 ssh … honor@192.168.5.30`（与仓库 origin 的 core.sshCommand 一致）。

## 2. 逐设备 64/32 位与优化模式（最小 `int main` 编译+运行，真实结果）

统一口径：`<cxx> [-m32] {-O0|-O1|-O2|-O3} -std=c++98 pf_main.cpp -o … -pthread` 后运行（mac clang++ 加 `-lc++abi`；MinGW 用对应 arch 工具链）。
Windows MSVC 另测：`cl /std:c++14 /EHsc /Od|/O1|/O2|/O3`，x64/x86 全部编译+运行 OK（/O3 被 cl 接受）。

| 设备 | gcc 64 | gcc 32 | clang 64 | clang 32 | 优化模式 |
|---|---|---|---|---|---|
| ubuntu26 | ✅ 全 4 档 | ✅ | ✅ | ✅ | Debug/O1/O2/O3 全部 OK |
| ubuntu22 | ✅ | ✅ | ✅ | ✅ | 全部 OK |
| ubuntu16 | ✅ | ✅ | ✅ | ✅ | 全部 OK |
| centos6 | ✅ | ✅ | ✅ | ✅ | 全部 OK（gcc4.4.7/clang3.4.2 实测） |
| win11 | ✅ MinGW ucrt64 g++ | ✅ MinGW mingw32 g++ | ✅ MinGW ucrt64 clang++ | ❌ **不存在 32 位 clang**（mingw32 无 clang++；ucrt64 clang++ `-m32` 失败：`cannot find -lstdc++`） | MinGW 3 组全 4 档 OK；MSVC 两 arch 全 OK |
| macos | ✅ g++-14 | ❌ **无 32 位目标/运行库**：`-m32` 链接失败（SDK 无 i386 slice：`missing required architecture i386`；i386 deprecated）；g++-14 `-m32`：汇编器 `instruction requires: Not 64-bit mode` | ✅ Apple clang 17 | ❌ 同上（i386 SDK 缺失） | 64 位全 4 档 OK |
| honor | ✅ 原生 aarch64 | ❌ `g++: unrecognized command-line option '-m32'` | ✅ 原生 aarch64 | ❌ 无 32 位 ARM 运行库：`ld: 找不到 crtendS.o / crtn.o` | 64 位全 4 档 OK |

补充：`-print-multi-lib` 与真实运行证据已采集（ubuntu26 gcc 含 32/mx32；centos6 gcc 含 32；honor g++ 仅 `.;;`、clang++ 仅 `.;@m64;`；macOS 二进制均为 `Mach-O 64-bit executable x86_64`）。

## 3. clang-query / compile_commands（api_guard 前提）

| 设备 | compile_commands 可用性 | clang-query |
|---|---|---|
| ubuntu26 | ✅ 实测：cmake 4.2.3 + Ninja + `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` 生成 `compile_commands.json` | ✅ 22.1.2 |
| ubuntu22 | ✅ 实测 OK（cmake 3.22.1 + Ninja） | ❌ |
| ubuntu16 | ❌ **repo 要求 CMake ≥3.16**；系统 cmake 3.5.1 实测报错 `CMake 3.16 or higher is required. You are running version 3.5.1`；无 alt/pip cmake | 有 clang-query 但无 compile_commands |
| centos6 | ❌ 无 cmake（P7 口径用 `tools/el6_ci.py` / run_group.py 直编） | ❌ |
| win11 | ✅ 预期可用：cmake 4.5.1 + ninja 1.13.2（需 `PATH=/ucrt64/bin:…`；预检的 configure 探测因 PATH 未加而未完成，按版本判定可用，task-26 需实测） | ❌ |
| macos | ✅ 实测 OK（cmake 4.5.1 + Unix Makefiles；需 `/usr/local/bin/cmake`） | ❌ |
| honor | ✅ 实测 OK（cmake 3.28.3 + Ninja） | ❌ |

结论：api_guard 可在 **ubuntu26（唯一同时具备 clang-query + compile_commands）** 运行；其它设备只能跑 platform_guard/layout/module 等纯 Python 门禁。

## 4. 构建方式约束（task-26 必须注意）

- **CMake 路径可用**（cmake≥3.16 且能 configure 仓库）：ubuntu26、ubuntu22、win11、macos、honor。
- **CMake 路径不可用**：**ubuntu16**（系统 cmake 3.5.1 < repo 最低 3.16，实测拒绝；无备选 cmake）、**centos6**（无 cmake）。
  - 这两台建议沿用 P7 已验证的 `tools/cross_matrix/run_group.py`（gtest 直编 + 运行，无 configure），组合仍算有效，但报告需注明“构建方式=run_group.py（与 CMake 等价的门禁口径不同）”。
  - 若 task-26 严格要求每个组合都有 CMake configure+build，则这 32 个组合（ubuntu16/centos6 各 16）需先升级/安装 cmake，否则应剔除并在排除清单注明原因；建议按“设备构建方式表”处理而非剔除。
- macOS：无 ninja → `-G "Unix Makefiles"`；cmake 在 `/usr/local/bin`，非交互 ssh 需显式 PATH。
- win11：MinGW/CMake 工具需 `PATH=/ucrt64/bin:/mingw32/bin:/usr/bin:/bin`（drive_matrix 已如此）；MSVC 需 `vcvarsall.bat x64/x86`。
- honor：PRoot aarch64，构建/临时文件放 `/tmp`；按策略**构建 -j2、测试 -j1**，且不得在 honor 写仓库（仅 /tmp 工作区）。

## 5. 理论 / 排除 / 有效组合数（历史口径；排除=客观不存在，不是放行，更不是通过）

- **理论组合**：7 设备 × {gcc,clang} × {64,32} × {Debug,O1,O2,O3} = **112**。
- **排除**（客观不存在，B1 口径，不补造/不算失败）：
  | 设备 | 排除 | 数量 | 原因 |
  |---|---|---|---|
  | win11 | clang32 × 4 档 | 4 | mingw32 无 clang++；ucrt64 clang++ 无 32 位目标库（`-m32` 失败） |
  | macos | clang32 × 4 + gcc32 × 4 | 8 | macOS 15 SDK 无 i386 slice、i386 已 deprecated；g++-14 无 32 位目标 |
  | honor | gcc32 × 4 + clang32 × 4 | 8 | aarch64 无 -m32；clang 缺 32 位 ARM crt（crtendS.o/crtn.o） |
  | **合计** | | **20** | |
- **有效组合**：112 − 20 = **92**。
  - 按构建方式：CMake configure+build **60**（ubuntu26 16 + ubuntu22 16 + win11 12 + macos 8 + honor 8）；run_group.py 等价 **32**（ubuntu16 16 + centos6 16，见 §4）。
- **额外（不计入 112）**：Win11 **MSVC 19.51 x64/x86 独立 harness 2 组合**（`tools/msvc/run_matrix.sh`，每 arch 82 个运行时用例，单一构建选项，无 4 优化档）；若要纳入总口径：理论 114 / 有效 94，建议单列“MSVC harness”。

## 6. 未完成/风险（如实记录）

1. win11 `compile_commands.json` 的 configure 实测因预检 PATH 未加 `/ucrt64/bin` 未完成（cmake/ninja 版本已确认），task-26 首次构建时需验证。
2. ubuntu16/centos6 若要求 CMake 矩阵需先装 cmake≥3.16（当前不可用，见 §4）。
3. honor 属 aarch64 PRoot 环境：只验证了原生 64 位工具链；Android/PRoot 下 ctest/进程/文件系统行为与常规 Linux 有差异，task-26 矩阵时需重点观察（已被允许作为设备）。
4. ubuntu26 的 `/tmp` 仅 2.6G 可用（tmpfs），矩阵构建请放 `/home`（85G）避免磁盘不足。
