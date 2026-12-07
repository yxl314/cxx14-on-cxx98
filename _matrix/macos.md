# macOS 平台矩阵 · 工具链与环境探测（task-52）

> 主机：`ssh macos`（192.168.253.131，macOS 15.7.7 / x86_64）。
> 采集时间：2026-12-07（task-52）。本文件记录环境事实；**4 配置矩阵结果与失败归因见
> `macos-report.md`**。所有构建均由 `_matrix/run_matrix.sh` 在**冻结源码快照**
> （main `970b023`，`git archive HEAD | ssh tar` 传输）上执行，不依赖远端工作树。

## 1. 硬件 / OS

| 项 | 值 | 说明 |
|---|---|---|
| 机器 | VMware20,1（Intel(R) Core(TM) Ultra 7 265K） | 虚拟化环境，非 Apple Silicon |
| 架构 | **x86_64**（`uname -m`） | 单架构；本机不是 arm64，故矩阵只覆盖 x86_64 原生 |
| CPU / 内存 | 8 vCPU / 8 GiB（8589934592） | 矩阵 `make -j2` + `ctest -j2` 可用 |
| 磁盘 | 128 GiB，可用约 83 GiB | 4 配置重复构建/传输充裕 |
| OS | macOS 15.7.7（Build 24G720） | 内核 Darwin 24.6.0 |

## 2. 工具链

| 项 | 值 | 说明 |
|---|---|---|
| C/C++ 编译器 | **Apple clang 17.0.0**（clang-1700.0.13.5） | 默认 `clang` / `clang++`；`gcc`/`g++` 为 AppleClang 符号链接（同 clang） |
| Target | `x86_64-apple-darwin24.6.0` | Thread model: posix；InstalledDir `/Library/Developer/CommandLineTools/usr/bin` |
| SDK | **MacOSX 15.5**，路径 `/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk` | `xcode-select -p` = `/Library/Developer/CommandLineTools`（仅 CLT，无完整 Xcode） |
| libc++ | 随 AppleClang 17 / SDK 15.5（`libc++.tbd` / `libc++.1.tbd` / `libc++abi.tbd` 在 SDK `usr/lib`） | macOS 默认标准库；与 Linux libstdc++ 的语义差异按 docs/cxx14兼容说明.md 口径 |
| CMake / CTest | 4.5.1 | ≥3.13 → runner 走 `cmake -S <src> -B build` + `cmake --build` + `ctest --test-dir` |
| GNU Make | 3.81 | **Ninja 未安装**（`command -v ninja` 为空），CMake 用 Unix Makefiles 生成器 |
| Python | **3.14.0** | ≥3.6，Python 门禁脚本真跑（非 SKIP） |
| openrsync | `openrsync: protocol version 29`（`rsync version 2.6.9 compatible`） | macOS 自带 rsync 替身；**本矩阵 runner 不使用 rsync**（源码用 `git archive | ssh tar` 传输），故无 `--delete/-a` 等 GNU 选项依赖；如后续脚本要 rsync 需避免 GNU-only 选项 |
| 其他 | `/usr/bin/tar`、`/usr/bin/git`、`/usr/bin/openssl` 均在 | 传输/校验链可用 |

## 3. 32 位判定：N/A（平台限制，非环境缺失）

- `clang++ -m32` 链接阶段即失败：链接器告警 `missing required architecture i386`（SDK 的
  `libc++.tbd` / `libSystem.tbd` 已无 i386 slice），无 32 位运行时；
- macOS 10.15 起已移除 32 位应用运行支持 → **本矩阵只覆盖 64 位**，32 位记为平台 N/A
  （与 docs/平台能力矩阵.md macOS “32 位 = D 环境限制” 一致），不是放行。

## 4. 可复跑入口

```bash
# 冻结快照（本报告基线 = latest main 970b023；worktree 可复用 _wt/macos-frozen）
git -C /home/wpx/桌面/tmp/main-project/cxx14-on-cxx98 worktree add --detach \
  /home/wpx/桌面/tmp/main-project/_wt/macos-frozen 970b023

cd /home/wpx/桌面/tmp/main-project/_wt/macos-frozen
for opt in Debug O1 O2 O3; do
  bash _matrix/run_matrix.sh macos "macos-$opt-64" clang clang++ "$opt" 64
done
# 结果：_matrix/results/macos-<opt>-64.txt；远端日志：macos:~/cxx14-matrix/macos-<opt>-64/{cfg,build,ctest}.log
```

## 5. 注意 / 边界

- macOS 单测运行开销大（进程启动 + libc++ 动态链接 + ASLR）；`ctest -j2` 是 runner 默认，
  单配置全量 343 项约需数十分钟，矩阵任务按“后台跑 + 逐配置收结果”执行。
- 本机为 Intel 虚拟化，不覆盖 arm64；Apple Silicon 原生矩阵属另一平台配置（如需要另行登记）。
- 无 gcc 真编译器（`gcc` 是 AppleClang 链接），因此“gcc 组”在 macOS 上不适用。
