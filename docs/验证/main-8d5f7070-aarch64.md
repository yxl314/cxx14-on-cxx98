# main@8d5f7070 aarch64 严格档验证报告（GCC 5.4 × O0/O1/O2/O3）

> 报告日期：2026-12-16
> 验证对象：`cxx14_on_cxx98` **`main@8d5f7070`**（`test(type_traits): wchar_t make_signed 基线按平台条件化`；父提交 `774ad10b`，版本串 `1.0.8`）
> 验证 worktree：`feat/108-final-aarch64`（本地 worktree `108-final-aarch64`，基于 `main@8d5f7070`）
> 验证机器：`aarch64`（ssh 别名；Kylin V10 / aarch64 物理或虚拟桌面机）
> 远程工作目录：`/home/user/桌面/tmp-2026-12-16`（仓库 `cxx14-on-cxx98/`、构建 `build-O0..3/`、`tmp/`、`logs/`）
> **结论：PASS** —— 机器唯一可用编译器 **GCC 5.4.0** × **O0/O1/O2/O3** 四个严格档配置：configure/build/ctest 全部 rc=0，**每配置 247/247 测试全部 PASS**，**0 warning / 0 error / 0 failed / 0 skipped**。按任务硬性纪律，**未跑任何门禁**（门禁只在 ubuntu26 跑）。

## 1. 范围与纪律

| 项 | 口径 |
|---|---|
| 严格旗标 | `-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O{0,1,2,3}` |
| 构建类型 | `-DCMAKE_BUILD_TYPE=`（**显式空**，优化档只由显式旗标控制） |
| 编译器 | `-DCMAKE_C_COMPILER=/usr/bin/gcc -DCMAKE_CXX_COMPILER=/usr/bin/g++`（机器只有 GCC 5.4，无 clang） |
| 生成器 | Ninja（CMake 3.15.1；`/usr/local/bin/cmake`、`/usr/local/bin/ctest`、`/usr/bin/ninja` 1.5.1） |
| 每配置流程 | `cmake -S <repo> -B build-O<N> -G Ninja ...` → `cmake --build build-O<N> -j2` → `(cd build-O<N> && ctest -j2 --output-on-failure)` |
| 并行度 | 每配置 build/ctest 均为 **-j2**（≤2 核）；**四个配置严格串行**（O0 完成后才 O1，依此类推） |
| TMPDIR | `/home/user/桌面/tmp-2026-12-16/tmp`（未写系统目录） |
| 写入范围 | 仅 `/home/user/桌面/tmp-2026-12-16`；未改远端其它目录/环境配置/sshd/QEMU/系统包，未安装软件 |
| 仓库改动 | 本报告为唯一新增文件；验证期间未修改 `include/`、`src/`、`tests/`、`tools/`、契约等任何代码/测试/契约 |
| 门禁 | **未运行** INFRA/覆盖率/API/契约/平台/layer/install/tools 等任何门禁；配置未带 `CXX14_ENABLE_INFRA_TESTS` / `CXX14_ENABLE_COVERAGE`（详见 §6） |
| 判定 | configure/build/ctest 全 rc=0 且全量 PASS 才算 PASS；SKIP 不计 PASS（本轮 skip=0） |

## 2. 验证环境

| 项 | 值 |
|---|---|
| 主机名 | `user-220E-M` |
| 系统 | Kylin V10 (juniper)，`ID=kylin`（`ID_LIKE=debian`），glibc **2.23**（`Ubuntu GLIBC 2.23-0kord11k20.5`） |
| 内核/架构 | `Linux 4.4.131-20200710.kylin.desktop-generic #kylin SMP ... aarch64` / `aarch64` |
| CPU | HUAWEI **Kunpeng 920**，8 CPU（`nproc=8`） |
| 内存 | 15 GiB |
| C/C++ 编译器 | `g++ (Ubuntu/Linaro 5.4.0-6kord1~16.04.12) 5.4.0 20160609`，target `aarch64-linux-gnu`；**无 clang**（`/usr/bin/clang*` 不存在） |
| 构建工具 | CMake **3.15.1**、CTest 3.15.1、Ninja **1.5.1** |
| Python | **3.5.2**（< 3.11，故本机不注册脚本门禁） |
| 平台事实 | `__SIZEOF_WCHAR_T__ = 4`（4 字节 `wchar_t`，与 Linux/macOS 一致，**非** Windows 2 字节分支） |
| 磁盘 | 根分区 94G（验证时可用 62G）；4 套构建 + 仓库合计约 4.7G |

## 3. 代码同步与身份

- **同步**：本地 worktree `108-final-aarch64`（HEAD `8d5f7070`）→ `aarch64:/home/user/桌面/tmp-2026-12-16/cxx14-on-cxx98/`，命令：
  `rsync -a --delete --exclude='.git' --exclude='.git/*' --exclude='build*' --exclude='data' ./ aarch64:'/home/user/桌面/tmp-2026-12-16/cxx14-on-cxx98/'`
  （`rsync 3.1.1`；同步后远端 8391 个文件、无 `.git`/`build*`/`data`；相对本地 8405 个文件少的 14 个全部是 `example/**` 下命中 `build*` 排除规则的示例 bat/日志，非构建资产）。
- **身份哈希（双端一致，sha256）**：

  | 文件 | sha256 |
  |---|---|
  | `include/cxx14/version.hpp` | `59dc7b38a122a242842e497f3840452ca7c0e6263e7976c54719e98badebe4d5` |
  | `include/cxx14/cxx14.hpp` | `c078c0f22db793c110b9c7c5e1fe99a6da6cbbc6a7ec3a8762df4e02d2d4585c` |
  | `CMakeLists.txt` | `414acbea3567e0c7e8b2ca66929d93cb48938eaf036fce4ab174f765d8c51c90` |
  | `tests/CMakeLists.txt` | `f59f5e65e74ecd36e2671736ce81255690481371db754c1af94dc3c5c300ecb1` |
  | `include/cxx14/detail/platform/compiler/type_traits_probe.hpp` | `dc8171fc35176e6dc9243c3adaf1e80f879b7d3b2159a15bd69212ccff69582d` |
  | `tests/cxx14/type_traits/type_traits_cxx14_a_review_test.cpp` | `fd602f8ba4968059ab2418f7e6cb117d8ee661ac48b8ec4b21fc45d5cca8e701` |

  其中最后一项是 `8d5f7070` 相对父提交 `774ad10b` 的**唯一**改动（`git diff 774ad10b 8d5f7070`：1 file, +5 行）：`wchar_t` 的 `make_signed/make_unsigned` 基线按平台条件化（2 字节 `wchar_t` → `short`，其余 4 字节平台 → `int`）。本机 `__SIZEOF_WCHAR_T__ = 4`，走 `int/unsigned int` 分支；该分支断言随 247 项测试全绿。
- **HEAD 说明**：验证只针对最新 `main@8d5f7070`；`774ad10b` 的旧构建在 run 进行中按要求中止并删除（构建目录/日志清空），其部分结果**不作任何结论**（详见 §7）。

## 4. 结果矩阵（4/4 配置 PASS）

| 配置 | 编译器 | `CMAKE_BUILD_TYPE` | 优化旗标 | configure | build | warnings | errors | ctest | 判定 |
|---|---|---|---|---|---|---|---|---|---|
| gcc-O0 | g++ 5.4.0 | 空 | `-O0` | rc=0 | rc=0（535/535 目标） | **0** | **0** | **247/247（100%）**，skip 0，0 failed | **PASS** |
| gcc-O1 | g++ 5.4.0 | 空 | `-O1` | rc=0 | rc=0（535/535 目标） | **0** | **0** | **247/247（100%）**，skip 0，0 failed | **PASS** |
| gcc-O2 | g++ 5.4.0 | 空 | `-O2` | rc=0 | rc=0（535/535 目标） | **0** | **0** | **247/247（100%）**，skip 0，0 failed | **PASS** |
| gcc-O3 | g++ 5.4.0 | 空 | `-O3` | rc=0 | rc=0（535/535 目标） | **0** | **0** | **247/247（100%）**，skip 0，0 failed | **PASS** |

- 汇总：配置 **4 个（4 PASS / 0 FAIL / 0 BLOCKED）**；测试执行 **4 × 247 = 988 项次，通过 988、失败 0、跳过 0**；warning **0**、error **0**。
- 每配置 configure + build + ctest 合计耗时（`real`）：O0 **224s**、O1 **304s**、O2 **394s**、O3 **418s**；ctest 本体 `Total Test time (real)` 分别 1.29s / 1.23s / 1.24s / 1.23s（测试多为毫秒级单元用例）。
- 注册测试构成（configure 输出，四配置一致）：**247 = 单元 176 TU + 集成 17 TU + 回归 41 TU + C++14 标准模式 13 TU**；`ctest -N` 输出 **`Total Tests: 247`**。
- 异常扫描：四个 `ctest-O*.log` 中 `Not Run` / `Timeout` / `***Failed` / `Skipped` 命中数均为 **0**；每配置 `Passed` 行数均 **247**。
- 时序标签用例（`cxx14_timing`，4 项）包含在 247 项全量 `ctest -j2` 中并全部 PASS；按任务口径未另跑单独 `-j1` 时序档。

## 5. 配置与证据

- **CMakeCache 关键项（四配置一致，仅 `-O*` 不同）**：

  ```
  CMAKE_BUILD_TYPE:STRING=
  CMAKE_CXX_COMPILER:UNINITIALIZED=/usr/bin/g++
  CMAKE_C_COMPILER:UNINITIALIZED=/usr/bin/gcc
  CMAKE_CXX_FLAGS:STRING=-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O<N>
  CMAKE_GENERATOR:INTERNAL=Ninja
  CMAKE_MAKE_PROGRAM:FILEPATH=/usr/bin/ninja
  ```

- **configure 关键输出**（`cfg-O<N>.log`）：
  `-- cxx14 版本（源码事实源 include/cxx14/version.hpp）：1.0.8`
  `-- cxx14 脚本门禁：FALSE（Python 3.5 < 3.11；门禁要求 Python >= 3.11，老机器只跑 ctest）`
  `-- cxx14 标准模式测试：注册 13 个 TU（源文件级 -std=c++14）`
  `-- cxx14 tests：单元 176 个 TU，集成 17 个 TU，回归 41 个 TU，C++14 标准模式 13 个 TU`
- **每配置逐项证据文件（远端）**：

  | 文件 | 内容 |
  |---|---|
  | `logs/cfg-O{0,1,2,3}.log` | configure 全量日志 |
  | `logs/build-O{0,1,2,3}.log` | build 全量日志（535 目标，`[535/535]` 收尾） |
  | `logs/ctest-O{0,1,2,3}.log` | ctest -j2 全量日志（`100% tests passed, 0 tests failed out of 247`） |
  | `logs/testlist-O{0,1,2,3}.log` | `ctest -N` 清单（`Total Tests: 247`） |
  | `logs/status-O{0,1,2,3}.txt` | 单配置 STATUS 汇总（FLAGS/rc/warn/err/registered/skip/real） |
  | `logs/master.log` | 串行主日志（阶段时间戳 + 每配置 STATUS + 收尾 tail） |
  | `run-matrix.sh` | 复现脚本（严格串行 O0→O3，build/ctest -j2） |

- **`logs/status-O*.txt` 原始行（节选，四份格式相同）**：

  ```
  FLAGS=-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O<N>
  CFG_RC=0  CTEST_N_RC=0  REGISTERED=247
  BUILD_RC=0  CTEST_RC=0
  WARNINGS=0  ERRORS=0  BUILD_FAILED_LINES=0
  CTEST_SUMMARY=100% tests passed, 0 tests failed out of 247
  SKIPPED_HITS=0  REAL_SEC=224/304/394/418
  ```

- **构建目录**：`build-O0` 752M、`build-O1` 1.2G、`build-O2` 1.2G、`build-O3` 1.3G；仓库副本 104M（均在指定目录内）。

## 6. 未跑门禁说明（任务硬性纪律）

- 机器 Python 为 **3.5.2**，低于门禁要求的 3.11；configure 明确输出 `cxx14 脚本门禁：FALSE`。按任务要求**不安装、不改环境**，本机**只跑 C++ 严格档构建与 ctest**。
- 本次验证**未运行**任何 INFRA/覆盖率/API/契约/平台/layer/install/tools 门禁，配置**未开启** `CXX14_ENABLE_INFRA_TESTS=ON` 或 `CXX14_ENABLE_COVERAGE=ON`；门禁只在 ubuntu26 执行（由该机验证任务负责）。
- 因此本报告结论仅覆盖：GCC 5.4.0 × O0–O3 的 C++98 严格档编译与 247 项公开 ctest；不代表门禁/覆盖率结论。

## 7. 关于 774ad10b → 8d5f7070 的过程说明

- 首轮曾按原任务以 `main@774ad10b` 启动矩阵（09:10 起，O0 已完成、O1 构建中）；09:13 上游 `main` 更新为 `8d5f7070`（`wchar_t` 平台条件化）后，按 lead 指令**立即中止并丢弃**该轮全部构建/测试结果（`build-O0..O3` 与 `logs/*` 删除后重新同步、重跑），其数据**不作为任何结论**。
- 本报告全部数据来自 **`8d5f7070` 重新同步后的完整四配置重跑**（远端文件身份见 §3 哈希；`8d5f7070` 相对 `774ad10b` 仅 1 个测试文件 +5 行，库代码/构建脚本逐字节相同）。

## 8. 限制与说明

- 机器仅有 GCC 5.4（无 clang），因此矩阵只覆盖单一编译器 × 四个优化档；跨编译器结论以 ubuntu26/win11/macarm 验证为准。
- 产物仅验证 `-std=c++98` 严格档；C++14 标准模式 13 个 TU 作为其中一部分（源文件级 `-std=c++14`）已 PASS。
- 未跑 ASan/UBSan/TSan/valgrind（本机环境非目标；按任务限制不额外安装/改环境）。
- 所有写操作仅限 `/home/user/桌面/tmp-2026-12-16`；未触碰远端其它目录、sshd、QEMU、系统包与系统配置。

## 9. 结论

**PASS**：`main@8d5f7070` 在 aarch64（Kylin V10，Kunpeng 920）上以 GCC 5.4.0 的 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O0/O1/O2/O3` 严格档、`CMAKE_BUILD_TYPE=` 空、Ninja、build/ctest `-j2` 串行完成四配置验证：**4/4 配置全绿，988/988 测试项次通过，0 warning、0 error、0 failed、0 skipped，无 Not Run/Timeout**。门禁未跑（按任务纪律只在 ubuntu26 跑）。
