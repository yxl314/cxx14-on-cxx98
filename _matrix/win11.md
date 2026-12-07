# win11（Windows + MSVC）矩阵环境与调用方式

> task-48 产出；实测时间 2026-12-07。主机 ssh 别名 `win11`（192.168.253.1）。

## 1. 工具链（实测）

| 组件 | 版本/路径 | 备注 |
|---|---|---|
| OS | Windows 11（ssh 默认 shell = cmd；`%USERPROFILE%` = `C:\Users\wpx`） | `ssh -F ~/.ssh/config win11 '<cmd>'` |
| MSVC | cl.exe **19.51.36260**（VS2022 17.14，x64/x86 工具链） | 安装在 `D:\Program Files\Microsoft Visual Studio`（**非默认路径 → 不能用 VS 生成器**） |
| CMake | **4.5.1**（`D:\Program Files\msys2\mingw64\bin\cmake.exe` 及 ucrt64） | Ninja 生成器 |
| Ninja | **1.13.2**（msys2 mingw64） | `cmake --build` 调 ninja |
| Python | **3.14.10** | infra/门禁脚本解释器 |
| 编译器驱动 | `vcvars64.bat` / `vcvars32.bat`（`D:\Program Files\Microsoft Visual Studio\VC\Auxiliary\Build\`） | 每次 ssh 调用内 `call ... >nul` 注入环境 |

## 2. 调用方式

```bash
# 单配置（脚本内部：git archive HEAD → ssh tar 解包 → vcvars → cmake -G Ninja → build -j 2 → ctest）
_matrix/run_win11.sh win11-<config>-<arch> <config> <arch>
#   config: Debug | O1 | O2 | O3   （O1/O2/O3 = Release + /O1//O2；MSVC 无 /O3）
#   arch  : x64 | Win32
# 结果：_matrix/results/win11-<config>-<arch>.txt；日志：_matrix/logs/win11-<label>.*.log
```

关键口径：
- **configure**：`cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl
  -DCMAKE_BUILD_TYPE=<config> -DCMAKE_CXX_FLAGS="<OPT>" -DCXX14_ENABLE_INFRA_TESTS=ON`
  （MSVC 全局口径 `/utf-8 /EHsc /std:c++14` 由顶层 `CMakeLists.txt` 统一追加；
  `/W4` 由 tests/CMakeLists 对测试目标追加）。
- **build**：`cmake --build build -j 2`（-j2 控负载）。
- **ctest**：`ctest --test-dir build -j 2 --output-on-failure --timeout 600`（全量：公开 280 + 集成 11 + infra 45）。
- **0 warning** 口径：`build.log` 中 `warning C` 计数 = 0。
- 已知 MSVC 平台 SKIP（`SKIP_RETURN_CODE 77`，可审计）在矩阵结果中单列；不静默放行。

## 3. 平台差异与已知事项（本机 vs Windows）

- Win32 架构下 `sizeof(void*)=4`、`unsigned long=4`（LLP64），测试按 32 位口径；
- MSVC `/O1//O2//Ox` 与 GCC/Clang 优化等级不同源，O3 映射 `/O2`（MSVC 无 /O3）；
- infra 门禁在 Windows 上的差异见 `_matrix/platform-guard-report.md`（task-55）与下文矩阵结果；
- 本任务不修改库/测试代码，仅记录失败项与归因（库缺陷另报 lead）。

## 4. 8 配置矩阵结果

冻结快照 `a4fd69b`，MSVC × {Debug,O1,O2,O3} × {x64,Win32} **8/8 全 PASS**：
全配置 build 0 warning C、`ctest 342/342 PASS`；明细表/失败归因/复跑见
[`win11-report.md`](win11-report.md)，逐配置结果 `_matrix/results/win11-*.txt`。
