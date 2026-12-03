# honor CMake 2.8.12+ 兼容提交同步与编译验证（task-135）

- 日期：2026-12-03
- 设备：honor `honor@192.168.5.30`（Ubuntu 24.04.5 LTS PRoot aarch64）
- 基线：`main = 874d1d3 构建：CMake 兼容 2.8.12 至现代版本`
  （库/测试仍为 B6 `36fe541` 系列；不涉及 task-130 已完成的 honor 矩阵结果）
- 目标 clone：`/home/honor/桌面/code/cxx14_on_cxx98`
- 结论：**项目根与 example 均 configure/build rc=0；目标 example 直接 g++/clang++
  `-O2` 编译运行 rc=0 且命中目标输出；未跑 ctest/测试；未改库语义。**

## 1. 前置确认

- honor 上无 `run_groups.sh` / `run_group.py` / 矩阵/cxx14 构建进程，task-130 矩阵已结束；
- m130 工作树 clean 后执行 `git reset --hard 874d1d3`，HEAD=`874d1d38733aac81a21c2fd1437ee955c934414f`；
- 目标 clone 操作前：
  - `HEAD = 1e2da92a32dbb150393b4bf35b3e066beb85e7eb`
  - `git status --porcelain` 为 0 行（干净，未覆盖任何未提交改动）
  - 其库源码缺少 B6；直接跑 example 会 SIGSEGV（task-134 已记录）

## 2. 同步内容与 hash

同步方式：在 m130 用 `git archive 874d1d3` 生成完整 tracked 树（保留目标 clone 的
`.git`，不执行 `git reset --hard`、不删除目标 .git 历史），scp 到 honor 桌面后
`tar -xf` 覆盖目标 clone。目标 clone 原本干净，故无未提交改动被覆盖。

- 同步包：`/home/wpx/桌面/tmp/task135/main-874.tar`（21 MB，sha256
  `c2990fad0c27d10def6ef94ef5f264687ba0267a86efd2b218f711237c1a5b11`）；
- 目标 clone 同步后由集成流程形成干净提交：
  `HEAD = 3987476fd8ea871843077df864762dfc92adfd5a`
  （wpx，2026-12-03；“文档：最终收敛报告与门禁复跑证据”；
  `git status --porcelain` 仍为 0 行；未 force reset）。
- 关键文件 sha256（honor 与 m130 874d1d3 逐项相同）：

| 文件 | sha256 |
|---|---|
| `CMakeLists.txt` | `80ae854a26fddb64b304f26a8883c2f877a5f1ad361091425ca4a51fba6e327a` |
| `src/CMakeLists.txt` | `bb5ed5cb294901ebeb50c55d866fd08a7b6c70deec1a6a16505f6b56b5feef33` |
| `example/CMakeLists.txt` | `bb88df66a376e3f3f7019cdf6c34d406edd22907ea7248bae544260961067c7f` |
| `example/main.cpp` | `b4aa4bab5b6664bb50bc824fcc835844ce12ad6c5ecc53f013b81d1d6a7cb0cb` |
| `cmake/cxx14_cmake_compat.cmake` | `75a79153e3c96af60ec08af86eb4a32177f31dbefbb382c421022d56260635ba` |
| `src/include/cxx14/detail/platform/abi/itanium.hpp`（B6） | `2db605f0833f8fa81f42c22c434f2786b6d66e70cd75876142f46699e4d02339` |

- 同步涉及 README/兼容说明等完整 tracked 树；目标 HEAD 由 1e2da92 前进到集成后的
  3987476（tree `da9f9edc13ade5ec3ba25000dc56d74b8d3c8612`），不推翻其历史。
- 由于目标 clone 远落后于 main（1e2da92，缺 B6/CMake 兼容），仅同步 6 个 CMake 文件
  无法让任务要求的“目标 example 直接 `-O2` 运行”通过；本次同步了 874d1d3 的完整
  tracked 树，未修改任何 example 源码。

## 3. 编译验证（honor 系统 CMake 3.28.3，现代分支）

全部构建目录在桌面持久路径，`TMPDIR=/home/honor/桌面/cxx14_task135/tmp`（未用 `/tmp`）；
日志/rc 在 `/home/honor/桌面/cxx14_task135/logs/`。**未运行 ctest / 未跑任何测试。**

### 3.1 项目 + 测试目标（仅编译）

```bash
cmake -S /home/honor/桌面/code/cxx14_on_cxx98 \
      -B /home/honor/桌面/cxx14_task135/build-root
# rc=0；公开模块 CTest：93 个；CMake 3.28.3
cmake --build /home/honor/桌面/cxx14_task135/build-root -j2
# rc=0；100% Built target
```

- `root.configure.rc=0`，`root.build.final.rc=0`；
- `build-root/Testing` 不存在（确认未运行 ctest）；
- 构建有既存 `types.hpp` C++98 `long long` 告警（`-Wlong-long`），无 error。

### 3.2 example 独立构建（仅编译）

```bash
cmake -S /home/honor/桌面/code/cxx14_on_cxx98/example \
      -B /home/honor/桌面/cxx14_task135/build-example
# rc=0
cmake --build /home/honor/桌面/cxx14_task135/build-example -j2
# rc=0；[100%] Built target cxx14_example
```

- `example.configure.rc=0`，`example.build.final.rc=0`；未 ctest、未跑测试。

### 3.3 目标 example 直接编译/运行（同步后 B6 库）

```bash
TARGET=/home/honor/桌面/code/cxx14_on_cxx98
g++ -std=c++98 -O2 -pthread -I "$TARGET/src/include" \
    "$TARGET"/example/*.cpp "$TARGET/src/src/libs.cpp" -o .../direct/cxx14_example_gcc
./cxx14_example_gcc
# build rc=0, run rc=0；命中“全部 5 个域示例运行完毕，退出码 0。”1 次

clang++ -std=c++98 -O2 -pthread -I "$TARGET/src/include" \
    "$TARGET"/example/*.cpp "$TARGET/src/src/libs.cpp" -latomic -o .../direct/cxx14_example_clang
./cxx14_example_clang
# build rc=0, run rc=0；同样命中目标输出 1 次
```

- 编译/运行 rc 文件：`direct.gcc.build.rc=0`、`direct.gcc.run.rc=0`、
  `direct.clang.build.rc=0`、`direct.clang.run.rc=0`；
- 额外运行 CMake example 产物：`example.cmake.run.rc=0`，目标输出 1 次
  （仅作构建产物可运行证据，不等于跑测试）。
- 目标 clone 的 B6 旧 SIGSEGV 已消失；此前 task-134 的失败来自 1e2da92 旧库，
  本次同步后已真实通过。

## 4. 结果汇总

| 项 | 结果 |
|---|---|
| CMake 版本 | 3.28.3（现代分支；>3.12，不走 2.8 老分支） |
| 项目根 configure | rc=0 |
| 项目根 build -j2 | rc=0，100% |
| example configure | rc=0 |
| example build -j2 | rc=0，100% |
| 目标 example g++ `-O2` build/run | rc=0 / rc=0，目标输出 1 次 |
| 目标 example clang++ `-O2 -latomic` build/run | rc=0 / rc=0，目标输出 1 次 |
| ctest / 库测试 | **未运行**（无 Testing 目录） |
| `/tmp` 使用 | 应用/构建均未使用；TMPDIR 指向桌面持久目录 |

## 5. 证据路径

```text
/home/honor/桌面/cxx14_task135/
├── logs/
│   ├── root.configure.rc / root.configure.verify.log
│   ├── root.build.final.rc / root.build.final.log
│   ├── example.configure.rc / example.configure.log
│   ├── example.build.final.rc / example.build.final.log
│   ├── direct.gcc.build.log / direct.gcc.run.log
│   ├── direct.clang.build.log / direct.clang.run.log
│   └── example.cmake.run.log
├── build-root/       # 项目+测试目标，仅编译
├── build-example/    # example 独立构建
├── direct/           # 直接编译产物 gcc/clang
└── tmp/              # TMPDIR，桌面持久盘
```

## 6. 边界

- 未运行 ctest、未跑任何库测试/负向测试/矩阵；未改库/测试/CMake 源码语义；
- 未改目标 clone 的 `.git` 历史（未 force reset；仅同步工作树文件）；
- 已完成的 task-130 honor 矩阵证据未改写，仍对应 `36fe541/2937b68` 库基线；
- 本任务无 allowlist/skip，所有 build rc 来自真实执行日志。
