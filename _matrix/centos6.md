# centos6 平台矩阵 · 工具链与环境探测（task-49）

> 主机：`ssh centos6`（192.168.253.130，el6 x86_64，4 vCPU / 3 GiB RAM / /home 可用约 16 GiB）
> 采集时间：2026-12-07（task-49；本版为 task-56A/57 修复后复跑）。本文件记录环境事实与
> 可复跑入口；**16 配置矩阵结果（16/16 PASS，含 clang 门禁转绿与告警口径）见
> `centos6-report.md`**。所有构建均由 `_matrix/run_matrix.sh` 在**冻结源码快照**
> （`git archive 234c5fa` + 本分支 `b9db8c4`，worktree `_wt/c6-frozen`）上执行，
> 不依赖远端工作树，也不受 main HEAD 滚动影响。

## 1. 工具链事实

| 项 | 值 | 说明 |
|---|---|---|
| OS / 内核 | el6 x86_64（2.6.32-754.35.1.el6.x86_64） | CentOS 6 时代基线 |
| gcc / g++ | **4.4.7**（`gcc -dumpversion` = 4.4.7） | 默认 `/usr/bin/gcc`，矩阵所用 |
| clang / clang++ | **3.4.2**（RELEASE_34/dot2-final，target x86_64-redhat-linux-gnu） | 默认 `/usr/bin/clang`，矩阵所用 |
| devtoolset | `devtoolset-9` 已安装（`scl -l` 可见） | 非默认；`scl enable devtoolset-9 -- gcc --version` 可切 gcc9，**不在本任务矩阵口径内** |
| CMake | **2.8.12.2** | 触发 `run_matrix.sh` 的 old-cmake 路径（`cmake ..` + `make` + `ctest`） |
| GNU Make | 3.81 | 旧 Make，无 jobserver 增强，矩阵 `-j2` 可用 |
| Python | **3.4.10**（`python3`）；系统 `python` = 2.6.6 | 门禁脚本要求 3.6+，见 §4 |
| 32 位 multilib | **已安装**：`glibc-devel-2.12-1.212.el6_10.3.i686`、`libstdc++-devel-4.4.7-23.el6.i686` | gcc/g++/clang/clang++ 的 `-m32` 均实测编译并运行（`sizeof(void*)==4`） |

### 1.1 32 位支持判定（非 N/A）

实测四组命令均 rc=0 且输出 `4`（32 位 ABI），故 **32 位矩阵不标 N/A**：
`gcc -m32`、`g++ -m32`、`clang -m32`、`clang++ -m32`（均在本机编译运行成功）。
clang3.4 与 gcc4.4.7 共用系统 libstdc++（32 位 `libstdc++-devel.i686` 存在），C++ 32 位链接可用。

## 2. CMake 2.8.12 语法限制（与 runner 的适配）

- 不支持 `cmake -S <src> -B <build>`（3.13+）→ runner 走 `cd build && cmake <options> ..` + `make -j2` + `ctest`。
- 不支持 `cmake --build <dir> --target` / `ctest --test-dir`（3.20+/3.20）→ runner 全部用 `cd build` 形式。
- 不支持 `target_compile_features` 等现代命令；仓库 `CMakeLists.txt` 已兼容（本轮 2.8.12 configure 通过，见 `centos6-report.md` §configure）。
- `cmake ../src` 旧入口：仓库入口在**根目录** `CMakeLists.txt`（`src/` 是库源码子目录，`src/CMakeLists.txt` 由根目录 `add_subdirectory` 引入），因此正确旧入口是构建目录内 `cmake ..`；`cmake ../src` 不是本仓库入口，未使用（任务描述中的 `../src` 为历史工程习惯，按仓库实际入口记录）。
- CMake 2.8.12 无 `CXX_STANDARD` 98 语义问题：仓库自行注入 `-std=c++98`（见各配置 cfg.log）。

## 3. 可复跑入口

```bash
# 单配置（在 main 仓库根目录执行；CXX14_REPO 默认即该仓库）
bash _matrix/run_matrix.sh centos6 centos6-gcc-O2-64 gcc g++ O2 64
bash _matrix/run_matrix.sh centos6 centos6-clang-Debug-32 clang clang++ Debug 32

# 完整 16 配置（gcc4.4.7 / clang3.4 × Debug,O1,O2,O3 × 64,32）
for cc in gcc clang; do for opt in Debug O1 O2 O3; do for arch in 64 32; do
  [ "$cc" = gcc ] && { CC=gcc; CXX=g++; } || { CC=clang; CXX=clang++; }
  bash _matrix/run_matrix.sh centos6 "centos6-$cc-$opt-$arch" "$CC" "$CXX" "$opt" "$arch"
done; done; done
```

结果文件：`_matrix/results/centos6-<cc>-<opt>-<arch>.txt`（单行 RESULT + 远端日志
`~/cxx14-matrix/centos6-<cc>-<opt>-<arch>/{cfg,build,ctest}.log`）。

## 4. Python 3.4 与门禁脚本

- 仓库门禁脚本（`tools/guards/run_all.py` 等）要求 **Python ≥3.6**；centos6 默认 `python3` 为
  3.4.10（`/usr/local/bin/python3.11` 存在，但 CMake 2.8 旧分支 `find_program(Python3_EXECUTABLE
  NAMES python3)` 取 PATH 首个 `python3`=3.4，故 configure 判定 3.4）。
- `tests/CMakeLists.txt` 用 `CXX14_PY_GUARDS_OK` 版本门控：Python <3.6 时把 23 项 Python
  门禁/自检注册为**明确的 SKIP**（cfg.log 打印 `SKIP Python 门禁（需 Python >= 3.6，当前 3.4）`，
  不是静默跳过）。`run_all` / `test_scope_matrix` / `negative_tests` 等不出现为 ctest 测试项。
- 本任务**不降低门禁严格性**：未修改任何门禁脚本；现代平台（Python 3.11+）按全量口径执行。
  centos6 以 **281/282 项**（342 全量 − 37 oracle SKIP − 23 Python 门禁 SKIP；gcc 另 −1
  `repro_void_neg`）作为可审计口径，明细见 `centos6-report.md` §3。
