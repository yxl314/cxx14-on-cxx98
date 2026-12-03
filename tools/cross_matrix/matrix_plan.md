# 全设备有效矩阵执行清单（task-26 可直接执行）

> 基线：`main = 6e1ffd3`（P28 预检已合入）。来源：`tools/cross_matrix/preflight.md` / `/tmp/platform-team/matrix-preflight.md`。
> 机器可读清单：`tools/cross_matrix/matrix_plan.json`（含每个组合的**完整可执行命令**）；校验器：`tools/cross_matrix/validate_matrix_plan.py`（`python3 tools/cross_matrix/validate_matrix_plan.py`，dry-run，不构建/不跑测试）。

## 0. 数字自洽

| 项 | 数量 | 说明 |
|---|---|---|
| 理论组合 | **112** | 7 设备 × {gcc,clang} × {64,32} × {Debug,O1,O2,O3} = 7×2×2×4 |
| 排除组合 | **20** | 见 §5（win11 clang32×4；macOS clang32×4+gcc32×4；honor gcc32×4+clang32×4） |
| **有效组合** | **92** | 112 − 20；其中 CMake 路径 60、run_group.py 等价路径 32 |
| MSVC 单列 | **2** | Win11 MSVC 19.51 x64/x86 独立 harness，**不混入 92**（见 §6） |

## 1. 设备 / 工具链 / 构建方式

| 设备 | OS | arch | 核数 | gcc | clang | 构建方式 | 构建器 | 源码/构建根 | 锁文件 |
|---|---|---|---|---|---|---|---|---|---|
| ubuntu26 | Ubuntu 26.04.1 LTS | x86_64 | 8 | gcc 15.2.0 | clang 22.1.2 | CMake/Ninja | /usr/bin/cmake / ninja | `/home/wpx/cxx14-matrix` | `/tmp/cxx14-matrix-ubuntu26.lock` |
| ubuntu22 | Ubuntu 22.04.5 LTS | x86_64 | 4 | gcc 11.4.0 | clang 14.0.0 | CMake/Ninja | cmake / ninja | `/tmp/cxx14-matrix` | `/tmp/cxx14-matrix-ubuntu22.lock` |
| ubuntu16 | Ubuntu 16.04.7 LTS | x86_64 | 4 | gcc 5.4.0 | clang 3.8.0 | run_group.py | - | `/tmp/cxx14-matrix` | `/tmp/cxx14-matrix-ubuntu16.lock` |
| centos6 | CentOS 6.10 | x86_64 | 4 | gcc 4.4.7 | clang 3.4.2 | run_group.py | - | `/tmp/cxx14-matrix` | `/tmp/cxx14-matrix-centos6.lock` |
| win11 | Windows 11 专业版 10.0.26300 (MSYS2) | x86_64 | 20 | MinGW gcc 16.2.0 (ucrt64) | MinGW clang 23.1.5 (ucrt64) | CMake/Ninja | /ucrt64/bin/cmake.exe / ninja | `/c/Users/wpx/cxx14-matrix` | `/tmp/cxx14-matrix-win11.lock` |
| macos | macOS 15.7.7 (Darwin 24.6.0) | x86_64 | 8 | GNU gcc 14.4.0 | Apple clang 17.0.0 | CMake/Unix Makefiles | /usr/local/bin/cmake | `/Users/wpx/cxx14-matrix` | `/tmp/cxx14-matrix-macos.lock` |
| honor | Ubuntu 24.04.5 LTS (PRoot aarch64) | aarch64 | 2 | gcc 13.3.0 | clang 18.1.3 | CMake/Ninja | cmake / ninja | `/tmp/cxx14-matrix` | `/tmp/cxx14-matrix-honor.lock` |

> honor：aarch64 工具链仅 64 位；策略只允许 2 核（构建 -j2、测试 -j1）；/tmp 构建，不写仓库。
> ubuntu26：`/tmp` 仅 ~2.6G，源码/构建/结果放 `/home/wpx/cxx14-matrix`。macOS：`PATH=/usr/local/bin:$PATH`（cmake 在 /usr/local/bin）、`-G "Unix Makefiles"`。win11：MSYS2 bash，`PATH=/ucrt64/bin:/mingw32/bin:/usr/bin:/bin`。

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

> 每行即一个有效组合；`方法` 列对应 §4 的命令模板编号；完整命令见 `matrix_plan.json` 的 `combos[*].commands`。

### 3.1 ubuntu26（16 组合，模板 §4.1）

| id | 编译器（版本） | 位宽 | 优化档 | 方法 | 构建目录 | 测试命令（模板） |
|---|---|---|---|---|---|---|
| `ubuntu26-gcc-64-Debug` | gcc 15.2.0 | 64 | Debug | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-gcc-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-gcc-64-O1` | gcc 15.2.0 | 64 | O1 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-gcc-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-gcc-64-O2` | gcc 15.2.0 | 64 | O2 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-gcc-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-gcc-64-O3` | gcc 15.2.0 | 64 | O3 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-gcc-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-gcc-32-Debug` | gcc 15.2.0 | 32 | Debug | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-gcc-32-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-gcc-32-O1` | gcc 15.2.0 | 32 | O1 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-gcc-32-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-gcc-32-O2` | gcc 15.2.0 | 32 | O2 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-gcc-32-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-gcc-32-O3` | gcc 15.2.0 | 32 | O3 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-gcc-32-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-clang-64-Debug` | clang 22.1.2 | 64 | Debug | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-clang-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-clang-64-O1` | clang 22.1.2 | 64 | O1 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-clang-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-clang-64-O2` | clang 22.1.2 | 64 | O2 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-clang-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-clang-64-O3` | clang 22.1.2 | 64 | O3 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-clang-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-clang-32-Debug` | clang 22.1.2 | 32 | Debug | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-clang-32-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-clang-32-O1` | clang 22.1.2 | 32 | O1 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-clang-32-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-clang-32-O2` | clang 22.1.2 | 32 | O2 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-clang-32-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu26-clang-32-O3` | clang 22.1.2 | 32 | O3 | cmake | `/home/wpx/cxx14-matrix/build/ubuntu26-clang-32-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |

### 3.2 ubuntu22（16 组合，模板 §4.1）

| id | 编译器（版本） | 位宽 | 优化档 | 方法 | 构建目录 | 测试命令（模板） |
|---|---|---|---|---|---|---|
| `ubuntu22-gcc-64-Debug` | gcc 11.4.0 | 64 | Debug | cmake | `/tmp/cxx14-matrix/build/ubuntu22-gcc-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-gcc-64-O1` | gcc 11.4.0 | 64 | O1 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-gcc-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-gcc-64-O2` | gcc 11.4.0 | 64 | O2 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-gcc-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-gcc-64-O3` | gcc 11.4.0 | 64 | O3 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-gcc-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-gcc-32-Debug` | gcc 11.4.0 | 32 | Debug | cmake | `/tmp/cxx14-matrix/build/ubuntu22-gcc-32-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-gcc-32-O1` | gcc 11.4.0 | 32 | O1 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-gcc-32-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-gcc-32-O2` | gcc 11.4.0 | 32 | O2 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-gcc-32-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-gcc-32-O3` | gcc 11.4.0 | 32 | O3 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-gcc-32-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-clang-64-Debug` | clang 14.0.0 | 64 | Debug | cmake | `/tmp/cxx14-matrix/build/ubuntu22-clang-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-clang-64-O1` | clang 14.0.0 | 64 | O1 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-clang-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-clang-64-O2` | clang 14.0.0 | 64 | O2 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-clang-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-clang-64-O3` | clang 14.0.0 | 64 | O3 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-clang-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-clang-32-Debug` | clang 14.0.0 | 32 | Debug | cmake | `/tmp/cxx14-matrix/build/ubuntu22-clang-32-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-clang-32-O1` | clang 14.0.0 | 32 | O1 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-clang-32-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-clang-32-O2` | clang 14.0.0 | 32 | O2 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-clang-32-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `ubuntu22-clang-32-O3` | clang 14.0.0 | 32 | O3 | cmake | `/tmp/cxx14-matrix/build/ubuntu22-clang-32-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |

### 3.3 ubuntu16（16 组合，模板 §4.5）

| id | 编译器（版本） | 位宽 | 优化档 | 方法 | 构建目录 | 测试命令（模板） |
|---|---|---|---|---|---|---|
| `ubuntu16-gcc-64-Debug` | gcc 5.4.0 | 64 | Debug | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-gcc-64-Debug` | `run_group.py --cxx /usr/bin/g++ --extra-flags '-O0 -g' --jobs 1` |
| `ubuntu16-gcc-64-O1` | gcc 5.4.0 | 64 | O1 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-gcc-64-O1` | `run_group.py --cxx /usr/bin/g++ --extra-flags '-O1' --jobs 1` |
| `ubuntu16-gcc-64-O2` | gcc 5.4.0 | 64 | O2 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-gcc-64-O2` | `run_group.py --cxx /usr/bin/g++ --extra-flags '-O2' --jobs 1` |
| `ubuntu16-gcc-64-O3` | gcc 5.4.0 | 64 | O3 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-gcc-64-O3` | `run_group.py --cxx /usr/bin/g++ --extra-flags '-O3' --jobs 1` |
| `ubuntu16-gcc-32-Debug` | gcc 5.4.0 | 32 | Debug | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-gcc-32-Debug` | `run_group.py --cxx /usr/bin/g++ --extra-flags '-m32 -O0 -g' --jobs 1` |
| `ubuntu16-gcc-32-O1` | gcc 5.4.0 | 32 | O1 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-gcc-32-O1` | `run_group.py --cxx /usr/bin/g++ --extra-flags '-m32 -O1' --jobs 1` |
| `ubuntu16-gcc-32-O2` | gcc 5.4.0 | 32 | O2 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-gcc-32-O2` | `run_group.py --cxx /usr/bin/g++ --extra-flags '-m32 -O2' --jobs 1` |
| `ubuntu16-gcc-32-O3` | gcc 5.4.0 | 32 | O3 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-gcc-32-O3` | `run_group.py --cxx /usr/bin/g++ --extra-flags '-m32 -O3' --jobs 1` |
| `ubuntu16-clang-64-Debug` | clang 3.8.0 | 64 | Debug | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-clang-64-Debug` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-O0 -g' --jobs 1` |
| `ubuntu16-clang-64-O1` | clang 3.8.0 | 64 | O1 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-clang-64-O1` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-O1' --jobs 1` |
| `ubuntu16-clang-64-O2` | clang 3.8.0 | 64 | O2 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-clang-64-O2` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-O2' --jobs 1` |
| `ubuntu16-clang-64-O3` | clang 3.8.0 | 64 | O3 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-clang-64-O3` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-O3' --jobs 1` |
| `ubuntu16-clang-32-Debug` | clang 3.8.0 | 32 | Debug | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-clang-32-Debug` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-m32 -O0 -g' --jobs 1` |
| `ubuntu16-clang-32-O1` | clang 3.8.0 | 32 | O1 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-clang-32-O1` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-m32 -O1' --jobs 1` |
| `ubuntu16-clang-32-O2` | clang 3.8.0 | 32 | O2 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-clang-32-O2` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-m32 -O2' --jobs 1` |
| `ubuntu16-clang-32-O3` | clang 3.8.0 | 32 | O3 | run_group.py | `/tmp/cxx14-matrix/build/ubuntu16-clang-32-O3` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-m32 -O3' --jobs 1` |

### 3.4 centos6（16 组合，模板 §4.5）

| id | 编译器（版本） | 位宽 | 优化档 | 方法 | 构建目录 | 测试命令（模板） |
|---|---|---|---|---|---|---|
| `centos6-gcc-64-Debug` | gcc 4.4.7 | 64 | Debug | run_group.py | `/tmp/cxx14-matrix/build/centos6-gcc-64-Debug` | `run_group.py --cxx /usr/lib64/ccache/g++ --extra-flags '-O0 -g' --jobs 1` |
| `centos6-gcc-64-O1` | gcc 4.4.7 | 64 | O1 | run_group.py | `/tmp/cxx14-matrix/build/centos6-gcc-64-O1` | `run_group.py --cxx /usr/lib64/ccache/g++ --extra-flags '-O1' --jobs 1` |
| `centos6-gcc-64-O2` | gcc 4.4.7 | 64 | O2 | run_group.py | `/tmp/cxx14-matrix/build/centos6-gcc-64-O2` | `run_group.py --cxx /usr/lib64/ccache/g++ --extra-flags '-O2' --jobs 1` |
| `centos6-gcc-64-O3` | gcc 4.4.7 | 64 | O3 | run_group.py | `/tmp/cxx14-matrix/build/centos6-gcc-64-O3` | `run_group.py --cxx /usr/lib64/ccache/g++ --extra-flags '-O3' --jobs 1` |
| `centos6-gcc-32-Debug` | gcc 4.4.7 | 32 | Debug | run_group.py | `/tmp/cxx14-matrix/build/centos6-gcc-32-Debug` | `run_group.py --cxx /usr/lib64/ccache/g++ --extra-flags '-m32 -O0 -g' --jobs 1` |
| `centos6-gcc-32-O1` | gcc 4.4.7 | 32 | O1 | run_group.py | `/tmp/cxx14-matrix/build/centos6-gcc-32-O1` | `run_group.py --cxx /usr/lib64/ccache/g++ --extra-flags '-m32 -O1' --jobs 1` |
| `centos6-gcc-32-O2` | gcc 4.4.7 | 32 | O2 | run_group.py | `/tmp/cxx14-matrix/build/centos6-gcc-32-O2` | `run_group.py --cxx /usr/lib64/ccache/g++ --extra-flags '-m32 -O2' --jobs 1` |
| `centos6-gcc-32-O3` | gcc 4.4.7 | 32 | O3 | run_group.py | `/tmp/cxx14-matrix/build/centos6-gcc-32-O3` | `run_group.py --cxx /usr/lib64/ccache/g++ --extra-flags '-m32 -O3' --jobs 1` |
| `centos6-clang-64-Debug` | clang 3.4.2 | 64 | Debug | run_group.py | `/tmp/cxx14-matrix/build/centos6-clang-64-Debug` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-O0 -g' --jobs 1` |
| `centos6-clang-64-O1` | clang 3.4.2 | 64 | O1 | run_group.py | `/tmp/cxx14-matrix/build/centos6-clang-64-O1` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-O1' --jobs 1` |
| `centos6-clang-64-O2` | clang 3.4.2 | 64 | O2 | run_group.py | `/tmp/cxx14-matrix/build/centos6-clang-64-O2` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-O2' --jobs 1` |
| `centos6-clang-64-O3` | clang 3.4.2 | 64 | O3 | run_group.py | `/tmp/cxx14-matrix/build/centos6-clang-64-O3` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-O3' --jobs 1` |
| `centos6-clang-32-Debug` | clang 3.4.2 | 32 | Debug | run_group.py | `/tmp/cxx14-matrix/build/centos6-clang-32-Debug` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-m32 -O0 -g' --jobs 1` |
| `centos6-clang-32-O1` | clang 3.4.2 | 32 | O1 | run_group.py | `/tmp/cxx14-matrix/build/centos6-clang-32-O1` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-m32 -O1' --jobs 1` |
| `centos6-clang-32-O2` | clang 3.4.2 | 32 | O2 | run_group.py | `/tmp/cxx14-matrix/build/centos6-clang-32-O2` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-m32 -O2' --jobs 1` |
| `centos6-clang-32-O3` | clang 3.4.2 | 32 | O3 | run_group.py | `/tmp/cxx14-matrix/build/centos6-clang-32-O3` | `run_group.py --cxx /usr/bin/clang++ --extra-flags '-m32 -O3' --jobs 1` |

### 3.5 win11（12 组合，模板 §4.3）

| id | 编译器（版本） | 位宽 | 优化档 | 方法 | 构建目录 | 测试命令（模板） |
|---|---|---|---|---|---|---|
| `win11-gcc-64-Debug` | MinGW gcc 16.2.0 (ucrt64) | 64 | Debug | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-gcc-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-gcc-64-O1` | MinGW gcc 16.2.0 (ucrt64) | 64 | O1 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-gcc-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-gcc-64-O2` | MinGW gcc 16.2.0 (ucrt64) | 64 | O2 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-gcc-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-gcc-64-O3` | MinGW gcc 16.2.0 (ucrt64) | 64 | O3 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-gcc-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-gcc-32-Debug` | MinGW gcc 16.2.0 (ucrt64) | 32 | Debug | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-gcc-32-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-gcc-32-O1` | MinGW gcc 16.2.0 (ucrt64) | 32 | O1 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-gcc-32-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-gcc-32-O2` | MinGW gcc 16.2.0 (ucrt64) | 32 | O2 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-gcc-32-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-gcc-32-O3` | MinGW gcc 16.2.0 (ucrt64) | 32 | O3 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-gcc-32-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-clang-64-Debug` | MinGW clang 23.1.5 (ucrt64) | 64 | Debug | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-clang-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-clang-64-O1` | MinGW clang 23.1.5 (ucrt64) | 64 | O1 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-clang-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-clang-64-O2` | MinGW clang 23.1.5 (ucrt64) | 64 | O2 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-clang-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `win11-clang-64-O3` | MinGW clang 23.1.5 (ucrt64) | 64 | O3 | cmake | `/c/Users/wpx/cxx14-matrix/build/win11-clang-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |

### 3.6 macos（8 组合，模板 §4.2）

| id | 编译器（版本） | 位宽 | 优化档 | 方法 | 构建目录 | 测试命令（模板） |
|---|---|---|---|---|---|---|
| `macos-gcc-64-Debug` | GNU gcc 14.4.0 | 64 | Debug | cmake | `/Users/wpx/cxx14-matrix/build/macos-gcc-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `macos-gcc-64-O1` | GNU gcc 14.4.0 | 64 | O1 | cmake | `/Users/wpx/cxx14-matrix/build/macos-gcc-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `macos-gcc-64-O2` | GNU gcc 14.4.0 | 64 | O2 | cmake | `/Users/wpx/cxx14-matrix/build/macos-gcc-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `macos-gcc-64-O3` | GNU gcc 14.4.0 | 64 | O3 | cmake | `/Users/wpx/cxx14-matrix/build/macos-gcc-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `macos-clang-64-Debug` | Apple clang 17.0.0 | 64 | Debug | cmake | `/Users/wpx/cxx14-matrix/build/macos-clang-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `macos-clang-64-O1` | Apple clang 17.0.0 | 64 | O1 | cmake | `/Users/wpx/cxx14-matrix/build/macos-clang-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `macos-clang-64-O2` | Apple clang 17.0.0 | 64 | O2 | cmake | `/Users/wpx/cxx14-matrix/build/macos-clang-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `macos-clang-64-O3` | Apple clang 17.0.0 | 64 | O3 | cmake | `/Users/wpx/cxx14-matrix/build/macos-clang-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |

### 3.7 honor（8 组合，模板 §4.4）

| id | 编译器（版本） | 位宽 | 优化档 | 方法 | 构建目录 | 测试命令（模板） |
|---|---|---|---|---|---|---|
| `honor-gcc-64-Debug` | gcc 13.3.0 | 64 | Debug | cmake | `/tmp/cxx14-matrix/build/honor-gcc-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `honor-gcc-64-O1` | gcc 13.3.0 | 64 | O1 | cmake | `/tmp/cxx14-matrix/build/honor-gcc-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `honor-gcc-64-O2` | gcc 13.3.0 | 64 | O2 | cmake | `/tmp/cxx14-matrix/build/honor-gcc-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `honor-gcc-64-O3` | gcc 13.3.0 | 64 | O3 | cmake | `/tmp/cxx14-matrix/build/honor-gcc-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `honor-clang-64-Debug` | clang 18.1.3 | 64 | Debug | cmake | `/tmp/cxx14-matrix/build/honor-clang-64-Debug` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `honor-clang-64-O1` | clang 18.1.3 | 64 | O1 | cmake | `/tmp/cxx14-matrix/build/honor-clang-64-O1` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `honor-clang-64-O2` | clang 18.1.3 | 64 | O2 | cmake | `/tmp/cxx14-matrix/build/honor-clang-64-O2` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |
| `honor-clang-64-O3` | clang 18.1.3 | 64 | O3 | cmake | `/tmp/cxx14-matrix/build/honor-clang-64-O3` | `cd $BUILD && ctest -j1 --output-on-failure --timeout 300` |

## 4. 命令模板（按设备/构建方式）

> 所有命令均为 task-26 可直接执行形态：先 `export REPO=<本地 main worktree 根目录>`（`matrix_plan.json` 的 `commands` 以 `$REPO` 引用源码/工具；`env_required` 列出所需变量）；`$HONOR_SSH` = 与仓库 origin `core.sshCommand` 一致的 honor 密码登录命令（不在此硬编码密码）。
> 每个组合执行前先取锁（§7），并记录开始/结束时间。

### 4.1 CMake/Ninja —— ubuntu26 / ubuntu22（各 16 组合，共 32）

```bash
# 1) 同步源码（以 ubuntu22 为例；ubuntu26 为本地直接 rsync 到 /home/wpx/cxx14-matrix）
ssh ubuntu22 'rm -rf /tmp/cxx14-matrix/src && mkdir -p /tmp/cxx14-matrix/src'
scp -r <repo>/src/. ubuntu22:/tmp/cxx14-matrix/src/
# 2) 每个组合（变量值见 matrix_plan.json）
BUILD=/tmp/cxx14-matrix/build/<combo-id>; RESULT=/tmp/cxx14-matrix/result/<combo-id>; mkdir -p $RESULT
cmake -S /tmp/cxx14-matrix/src -B $BUILD -G Ninja \
  -DCMAKE_CXX_COMPILER=<g++|clang++ 绝对路径> -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DCMAKE_BUILD_TYPE=<Debug|Release> [-DCMAKE_CXX_FLAGS_RELEASE=-O<1|2|3>] \
  [-DCMAKE_CXX_FLAGS=-m32 -DCMAKE_EXE_LINKER_FLAGS=-m32]
cmake --build $BUILD -j <host.jobs>
cd $BUILD && ctest -j1 --output-on-failure --timeout 300 2>&1 | tee $RESULT/ctest.log
cp $BUILD/compile_commands.json $RESULT/ 2>/dev/null
grep -E 'tests passed|tests failed' $RESULT/ctest.log > $RESULT/summary.txt
```

### 4.2 CMake/Unix Makefiles —— macOS（8 组合：gcc64/clang64 × 4 档）

```bash
export PATH=/usr/local/bin:$PATH   # cmake 4.5.1 在 /usr/local/bin
ssh macos 'rm -rf /Users/wpx/cxx14-matrix/src && mkdir -p /Users/wpx/cxx14-matrix/src'
scp -r <repo>/src/. macos:/Users/wpx/cxx14-matrix/src/
cmake -S /Users/wpx/cxx14-matrix/src -B $BUILD -G 'Unix Makefiles' \
  -DCMAKE_CXX_COMPILER=<Apple clang /usr/bin/clang++ | /usr/local/bin/g++-14> -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DCMAKE_BUILD_TYPE=<Debug|Release> [-DCMAKE_CXX_FLAGS_RELEASE=-O<1|2|3>]
cmake --build $BUILD -j 8
cd $BUILD && ctest -j1 --output-on-failure --timeout 300 2>&1 | tee $RESULT/ctest.log
```

### 4.3 CMake/Ninja —— win11 MinGW（12 组合：gcc64/gcc32/clang64 × 4 档）

```bash
# MSYS2 bash 内执行（ssh win11 后调用 D:\Program Files\msys2\usr\bin\bash.exe -lc）
export PATH=/ucrt64/bin:/mingw32/bin:/usr/bin:/bin
cmake -S /c/Users/wpx/cxx14-matrix/src -B $BUILD -G Ninja \
  -DCMAKE_CXX_COMPILER=<ucrt64 g++.exe | mingw32 g++.exe | ucrt64 clang++.exe> -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DCMAKE_BUILD_TYPE=<Debug|Release> [-DCMAKE_CXX_FLAGS_RELEASE=-O<1|2|3>] \
  [-DCMAKE_CXX_FLAGS=-m32  # gcc32 组合由 mingw32 工具链天然 32 位，一般不需要]
cmake --build $BUILD -j 16
cd $BUILD && ctest -j1 --output-on-failure --timeout 300 2>&1 | tee $RESULT/ctest.log
```

### 4.4 CMake/Ninja —— honor aarch64（8 组合：gcc64/clang64 × 4 档）

```bash
$HONOR_SSH 'rm -rf /tmp/cxx14-matrix/src && mkdir -p /tmp/cxx14-matrix/src'
scp -r <repo>/src/. honor@192.168.5.30:/tmp/cxx14-matrix/src/   # 使用与 $HONOR_SSH 同源的 scp 封装
cmake -S /tmp/cxx14-matrix/src -B $BUILD -G Ninja -DCMAKE_CXX_COMPILER=<g++|clang++> -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DCMAKE_BUILD_TYPE=<Debug|Release> [-DCMAKE_CXX_FLAGS_RELEASE=-O<1|2|3>]
cmake --build $BUILD -j 2      # honor 策略：构建 -j2
cd $BUILD && ctest -j1 --output-on-failure --timeout 300 2>&1 | tee $RESULT/ctest.log   # 测试 -j1
```

### 4.5 run_group.py 等价路径 —— ubuntu16 / centos6（各 16，共 32；无 CMake）

```bash
# ubuntu16: python3 = /usr/bin/python3；centos6: python3 = /usr/local/bin/python3.11
ssh ubuntu16 'rm -rf /tmp/cxx14-matrix/src && mkdir -p /tmp/cxx14-matrix/src'
scp -r <repo>/src/. ubuntu16:/tmp/cxx14-matrix/src/
# 每个组合：
cd /tmp/cxx14-matrix/src && python3 tools/cross_matrix/run_group.py --repo /tmp/cxx14-matrix/src \
  --cxx <g++|clang++> --label <combo-id> \
  --extra-flags '<-m32 >-O0 -g|-O1|-O2|-O3'   --jobs 1 \
  --out /tmp/cxx14-matrix/result/<combo-id>/out --json /tmp/cxx14-matrix/result/<combo-id>/result.json \
  2>&1 | tee /tmp/cxx14-matrix/result/<combo-id>/run.log
# 注：run_group.py 的 BASE_FLAGS 固定含 -O2，追加的 -O0/-g/-O1/-O3 在命令行后出现即覆盖；
#     Debug 档实际为 -O0 -g；报告记录真实命令行（matrix_plan.json 已写 extra-flags）。
```

## 5. 排除清单（20，客观不存在，不补造/不算失败）

| id | 设备 | 编译器（版本） | 位宽 | 优化档 | 排除原因 |
|---|---|---|---|---|---|
| `win11-clang-32-Debug` | win11 | MinGW clang 23.1.5 (ucrt64) | 32 | Debug | 32 位 clang 不存在：mingw32 无 clang++，ucrt64 clang++ 无 32 位目标库（-m32 失败 cannot find -lstdc++） |
| `win11-clang-32-O1` | win11 | MinGW clang 23.1.5 (ucrt64) | 32 | O1 | 32 位 clang 不存在：mingw32 无 clang++，ucrt64 clang++ 无 32 位目标库（-m32 失败 cannot find -lstdc++） |
| `win11-clang-32-O2` | win11 | MinGW clang 23.1.5 (ucrt64) | 32 | O2 | 32 位 clang 不存在：mingw32 无 clang++，ucrt64 clang++ 无 32 位目标库（-m32 失败 cannot find -lstdc++） |
| `win11-clang-32-O3` | win11 | MinGW clang 23.1.5 (ucrt64) | 32 | O3 | 32 位 clang 不存在：mingw32 无 clang++，ucrt64 clang++ 无 32 位目标库（-m32 失败 cannot find -lstdc++） |
| `macos-gcc-32-Debug` | macos | GNU gcc 14.4.0 | 32 | Debug | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| `macos-gcc-32-O1` | macos | GNU gcc 14.4.0 | 32 | O1 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| `macos-gcc-32-O2` | macos | GNU gcc 14.4.0 | 32 | O2 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| `macos-gcc-32-O3` | macos | GNU gcc 14.4.0 | 32 | O3 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| `macos-clang-32-Debug` | macos | Apple clang 17.0.0 | 32 | Debug | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| `macos-clang-32-O1` | macos | Apple clang 17.0.0 | 32 | O1 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| `macos-clang-32-O2` | macos | Apple clang 17.0.0 | 32 | O2 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| `macos-clang-32-O3` | macos | Apple clang 17.0.0 | 32 | O3 | macOS 15 SDK 无 i386 slice（i386 deprecated），无 32 位目标/运行库（-m32 链接失败） |
| `honor-gcc-32-Debug` | honor | gcc 13.3.0 | 32 | Debug | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| `honor-gcc-32-O1` | honor | gcc 13.3.0 | 32 | O1 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| `honor-gcc-32-O2` | honor | gcc 13.3.0 | 32 | O2 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| `honor-gcc-32-O3` | honor | gcc 13.3.0 | 32 | O3 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| `honor-clang-32-Debug` | honor | clang 18.1.3 | 32 | Debug | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| `honor-clang-32-O1` | honor | clang 18.1.3 | 32 | O1 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| `honor-clang-32-O2` | honor | clang 18.1.3 | 32 | O2 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |
| `honor-clang-32-O3` | honor | clang 18.1.3 | 32 | O3 | aarch64 无 -m32：g++ unrecognized option '-m32'；clang++ 缺 32 位 ARM crt（crtendS.o/crtn.o） |

## 6. Win11 MSVC 19.51 x64/x86（单列 2 组合，独立 harness，不混入 92）

| id | arch | harness | 命令 |
|---|---|---|---|
| `win11-msvc-x64` | x64 | tools/msvc/run_matrix.sh（82 用例，单一构建选项，无 4 优化档） | `cd "$REPO" && tools/msvc/run_matrix.sh --arch x64 --out tools/msvc/out/task26-x64` |
| `win11-msvc-x86` | x86 | tools/msvc/run_matrix.sh（82 用例，单一构建选项，无 4 优化档） | `cd "$REPO" && tools/msvc/run_matrix.sh --arch x86 --out tools/msvc/out/task26-x86` |

## 7. 串行与锁规则（task-26 强制）

1. **每台机器同一时间只跑一个组合**：执行前 `exec 9>/tmp/cxx14-matrix-<host>.lock; flock -w 0 9 || exit 3`（win11 用 MSYS2 `flock`；若不可用退化为 `mkdir <lock>.d` 原子锁）。
2. **构建**：一次只构建一个组合；honor `-j2`，其它设备按 §1 核数（写进 JSON `hosts.<host>.jobs`）。
3. **测试**：一律 `ctest -j1`（一个测试进程）；run_group.py `--jobs 1`。
4. **证据**：每组合记录锁获取日志、`date +%s` 开始/结束时间、`ctest.log`/`run.log`、`summary.txt`、`compile_commands.json` 到 `<host.base>/result/<combo-id>/`。
5. 不同机器可并行；同一机器禁止并发组合/并发测试。
6. 矩阵执行前先跑 `python3 tools/cross_matrix/validate_matrix_plan.py` 自检（92/20/2 与命令模板完整性）。

## 8. dry-run 校验

```bash
python3 tools/cross_matrix/validate_matrix_plan.py           # 校验 92/20/2、id 唯一、字段/命令完整
python3 tools/cross_matrix/validate_matrix_plan.py --print  # 额外打印每个方法的一条完整示例命令（不执行）
```
