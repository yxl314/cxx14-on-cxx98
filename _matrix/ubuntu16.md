# ubuntu16 平台矩阵 · 工具链与环境探测（task-50）

> 主机：`ssh ubuntu16`（192.168.253.135，Ubuntu 16.04.7 LTS x86_64，内核 4.15.0-142-generic）
> 采集时间：2026-12-07（task-50）。本文件记录环境事实与可复跑入口；**16 配置矩阵结果、
> 失败归因与修复证据见 `_matrix/ubuntu16-report.md`**。所有构建在**冻结源码快照**上执行
> （`git archive` → 远端构建），不受 main HEAD 滚动影响。

## 1. 工具链事实

| 项 | 值 | 说明 |
|---|---|---|
| OS / 内核 | Ubuntu 16.04.7 LTS / 4.15.0-142-generic x86_64 | 老 LTS 基线（CMake 3.5 + gcc 5.4） |
| gcc / g++ | **5.4.0**（`5.4.0-6ubuntu1~16.04.12`） | 默认 `/usr/bin/gcc`，矩阵所用 |
| clang / clang++ | **3.8.0**（`3.8.0-2ubuntu4`，RELEASE_380） | 默认 `/usr/bin/clang`，矩阵所用 |
| CMake | **3.5.1** | 3.x 旧版本：`run_matrix.sh` 走 old-cmake 路径（`cd build && cmake ..` + `make` + `ctest`） |
| GNU Make | 4.1 | 矩阵 `-j2` 可用 |
| Python | **3.5.2**（`python3`） | 门禁脚本要求 3.6+；`run_all` 的 Python 门禁按设计自动 SKIP（cfg.log 可审计） |
| 32 位 multilib | **已安装**：`gcc-multilib`、`g++-multilib`、`libc6-dev-i386 2.23-0ubuntu11.3`；32 位 libatomic 在 `/usr/lib/gcc/x86_64-linux-gnu/5/32/` | `gcc/clang -m32` 实测编译并运行（`sizeof(void*)==4`），32 位矩阵不标 N/A |

### 1.1 32 位支持判定（非 N/A）

```bash
echo 'int main(){return 0;}' > /tmp/t32.c
gcc   -m32 /tmp/t32.c -o /tmp/t32  && /tmp/t32   # gcc5.4  -m32 OK
clang -m32 /tmp/t32.c -o /tmp/t32c && /tmp/t32c  # clang3.8 -m32 OK
```

## 2. CMake 3.5 限制与适配

- 不支持 `cmake -S/-B`（3.13+）→ runner 走 `cd build && cmake <options> ..`。
- 不支持 `ctest --test-dir`（3.20+）→ runner 在 build 目录内 `ctest -j2`。
- 仓库根 `CMakeLists.txt` 兼容 3.5：configure 通过；`cmake ../src` 非本仓库入口
  （`src/` 是库源码子目录，正确旧入口为构建目录内 `cmake ..`）。
- C++ 标准由仓库自行注入 `-std=c++98`（见 cfg.log），CMake 3.5 无 `CXX_STANDARD` 传播差异。
- task-50 在根 CMakeLists / tests/CMakeLists 增加两个**能力探测**（不按编译器名硬编码）：
  1) `C++14 std::atomic 参考侧 libatomic 探测`（oracle stdref 的 `is_lock_free` 等符号；
     不可内联才给 oracle 参考侧测试目标链接 libatomic，gcc 64/32 不加）；
  2) `#pragma clang diagnostic ignored "-Wself-assign-overloaded"` 能力探测
     （老 clang `__has_warning` 误报 → 仅测试 TU 关闭 `-Wunknown-pragmas`）。

## 3. 可复跑入口

```bash
# 单配置（main 根目录；CXX14_REPO 可指向冻结快照）
bash _matrix/run_matrix.sh ubuntu16 ubuntu16-gcc-O2-64 gcc g++ O2 64
bash _matrix/run_matrix.sh ubuntu16 ubuntu16-clang-Debug-32 clang clang++ Debug 32

# 受限环境（ssh_config 权限问题）可用可选 -F 配置：
CXX14_SSH_CONFIG=/path/to/ssh_config bash _matrix/run_matrix.sh ...

# 冻结快照内全 16 配置（本任务实测用）
bash _wt/u16-frozen/_matrix/run_gcc_final.sh
bash _wt/u16-frozen/_matrix/run_clang_final.sh
```

- 结果文件：`_matrix/results/ubuntu16-<cc>-<opt>-<arch>.txt`（16 个）。
- 失败/告警归因与修法：`_matrix/ubuntu16-report.md`。

## 4. 备注

- Python 3.5 < 门禁要求 3.6：`run_all` 的 Python 门禁项按设计 SKIP（不降低严格性、不改脚本）；
  ubuntu16 实际 C++ 用例注册数 gcc 319 / clang 320（差异与 SKIP 审计见报告 §4）。
- gcc5.4 与 clang3.8 均支持 `-std=c++14`，oracle 参考侧全部启用（无 oracle SKIP 行）。
