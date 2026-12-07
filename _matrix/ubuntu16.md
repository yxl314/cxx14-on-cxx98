# ubuntu16 平台矩阵 · 工具链与环境探测（task-50）

> 主机：`ssh ubuntu16`（192.168.253.135，Ubuntu 16.04.7 LTS x86_64，内核 4.15.0-142-generic）
> 采集时间：2026-12-07（task-50）。本文件记录环境事实与可复跑入口；**16 配置矩阵结果与
> 失败归因见 `_matrix/ubuntu16-report.md`**。所有构建在**冻结源码快照**
> `_wt/u16-frozen`（main `bdc2741`，`git archive` 后远端构建）上执行，不受 main HEAD 滚动影响。

## 1. 工具链事实

| 项 | 值 | 说明 |
|---|---|---|
| OS / 内核 | Ubuntu 16.04.7 LTS / 4.15.0-142-generic x86_64 | 兼有 CMake 3.5 与 gcc 5.4 的老 LTS 基线 |
| gcc / g++ | **5.4.0**（`5.4.0-6ubuntu1~16.04.12`） | 默认 `/usr/bin/gcc`，矩阵所用 |
| clang / clang++ | **3.8.0**（`3.8.0-2ubuntu4`，RELEASE_380） | 默认 `/usr/bin/clang`，矩阵所用 |
| CMake | **3.5.1** | 3.x 旧版本：`run_matrix.sh` 走 old-cmake 路径（`cd build && cmake ..` + `make` + `ctest`） |
| GNU Make | 4.1 | 矩阵 `-j2` 可用 |
| Python | **3.5.2**（`python3`） | 门禁脚本要求 3.6+；`run_all` 中 Python 门禁按设计自动 SKIP（cfg.log/ctest 输出可审计） |
| 32 位 multilib | **已安装**：`gcc-multilib`、`g++-multilib`、`libc6-dev-i386 2.23-0ubuntu11.3` | `gcc/clang -m32` 实测编译并运行（`sizeof(void*)==4`），因此 32 位矩阵不标 N/A |

### 1.1 32 位支持判定（非 N/A）

实测两组命令均 rc=0 且程序运行成功（32 位 ABI）：

```bash
echo 'int main(){return 0;}' > /tmp/t32.c
gcc   -m32 /tmp/t32.c -o /tmp/t32  && /tmp/t32   # gcc5.4  -m32 OK
clang -m32 /tmp/t32.c -o /tmp/t32c && /tmp/t32c  # clang3.8 -m32 OK
```

gcc5.4 与 clang3.8 共用系统 libstdc++（`libstdc++-dev:i386` 由 `libc6-dev-i386` 依赖带入），C++ 32 位链接可用。

## 2. CMake 3.5 限制（与 runner 的适配）

- 支持 `cmake -S/-B`？**否**（3.13+ 才有）→ runner 走 `cd build && cmake <options> ..`。
- 支持 `ctest --test-dir`？**否**（3.20+ 才有）→ runner 在 build 目录内 `ctest -j2`。
- `cmake --build <dir>` 支持但矩阵统一走 `make -j2`（3.5 上等价）。
- 仓库根 `CMakeLists.txt` 兼容 3.5：configure 通过；`cmake ../src` 非本仓库入口（`src/` 是库源码子目录，正确旧入口为构建目录内 `cmake ..`）。
- C++ 标准由仓库自行注入 `-std=c++98`（见 cfg.log），CMake 3.5 无 `CXX_STANDARD` 传播差异。

## 3. 可复跑入口

在仓库根（main）执行；`CXX14_REPO` 指向冻结快照时结果落该快照的 `_matrix/results/`：

```bash
# 单配置
bash _matrix/run_matrix.sh ubuntu16 ubuntu16-gcc-O2-64 gcc g++ O2 64
bash _matrix/run_matrix.sh ubuntu16 ubuntu16-clang-Debug-32 clang clang++ Debug 32

# 全 16 配置（冻结快照版）
bash _wt/u16-frozen/_matrix/run_u16_all.sh
```

- 结果文件：`_matrix/results/ubuntu16-<cc>-<opt>-<arch>.txt`（16 个）。
- 失败/告警归因：`_matrix/ubuntu16-report.md`。

## 4. 备注

- 本机 Python 3.5 低于门禁要求 3.6：`run_all` 的 Python 门禁项按设计 SKIP（不降低严格性、不改脚本）；C++ 测试仍按 318/335 全量口径执行（SKIP 为 oracle 无 C++14 参考侧/工具条件，逐条审计见报告 §4）。
- gcc5.4 支持 `-std=c++14`，因此 oracle 参考侧大多可用，ubuntu16 实际注册用例数高于 el6（详见报告 §4）。
