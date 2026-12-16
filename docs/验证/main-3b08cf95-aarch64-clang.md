# main@3b08cf95 aarch64 严格档验证报告（Clang 4.0.0 × Debug/O1/O2/O3）

> 报告日期：2026-12-16
> 验证对象：`cxx14_on_cxx98` **`main@3b08cf95`**（`docs(verify): Windows 11 结果合并为总项次`；版本串 `1.0.8`）
> 验证 worktree：`feat/verify-aarch64-clang`（本地 worktree `108-aarch64-clang`，基于 `main@3b08cf95`）
> 验证机器：`aarch64`（ssh 别名；Kylin V10 / aarch64 桌面机）
> 远程工作目录：`/home/user/桌面/tmp-2026-12-16/cxx14-clang-3b08cf95`（仓库 `repo/`、构建 `build-clang-debug`/`build-clang-O1`/`build-clang-O2`/`build-clang-O3`、`tmp/`、`logs/`）
> **结论：PASS** —— 系统 Clang **4.0.0** × **Debug(-O0)/O1/O2/O3** 四个严格档配置：configure/build/ctest 全部 rc=0，**每配置 247/247 测试全部 PASS**，**0 warning / 0 error / 0 failed / 0 skipped**。按任务硬性纪律，**未跑任何门禁**（门禁只在 ubuntu26 跑）。

## 1. 范围与纪律

| 项 | 口径 |
|---|---|
| 严格旗标 | `-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O{0,1,2,3}`（Debug 档取 `-O0`） |
| 构建类型 | `-DCMAKE_BUILD_TYPE=`（**显式空**，优化档只由显式旗标控制） |
| 编译器 | `-DCMAKE_C_COMPILER=/usr/bin/clang -DCMAKE_CXX_COMPILER=/usr/bin/clang++`（系统 Clang **4.0.0**，非 GCC 别名） |
| 生成器 | Ninja（CMake **3.15.1**，`/usr/local/bin/cmake`、`/usr/local/bin/ctest`；`/usr/bin/ninja` **1.5.1**） |
| 每配置流程 | `cmake -S repo -B build-clang-<cfg> -G Ninja ...` → `cmake --build build-clang-<cfg> -j2` → `(cd build-clang-<cfg> && ctest -j2 --output-on-failure)` |
| 并行度 | build/ctest 均 **-j2**（≤2 核）；**四个配置严格串行**（Debug 完成后才 O1，依此类推） |
| TMPDIR | `/home/user/桌面/tmp-2026-12-16/cxx14-clang-3b08cf95/tmp`（未写系统目录） |
| 写入范围 | 仅 `/home/user/桌面/tmp-2026-12-16/cxx14-clang-3b08cf95`；未改远端其它目录/环境配置/sshd/QEMU/系统包，未安装软件 |
| 仓库改动 | 本报告为唯一新增文件；验证期间未修改 `include/`、`src/`、`tests/`、`tools/`、契约等任何代码/测试/契约（验证后关键文件 sha256 与同步时一致） |
| 门禁 | **未运行** INFRA/覆盖率/API/契约/平台/layer/install/tools 等任何门禁；配置未带 `CXX14_ENABLE_INFRA_TESTS` / `CXX14_ENABLE_COVERAGE`（详见 §7） |
| 判定 | configure/build/ctest 全 rc=0 且全量 PASS 才算 PASS；SKIP 不计 PASS（本轮 skip=0） |

## 2. 验证环境

| 项 | 值 |
|---|---|
| 主机名 | `user-220E-M` |
| 系统 | Kylin V10 (juniper)，`ID=kylin`（`ID_LIKE=debian`），glibc **2.23**（`Ubuntu GLIBC 2.23-0kord11k20.5`） |
| 内核/架构 | `Linux 4.4.131-20200710.kylin.desktop-generic #kylin SMP ... aarch64` / `aarch64` |
| CPU | HUAWEI **Kunpeng 920**，2 socket × 4 core = 8 CPU（`nproc=8`，本验证只用 ≤2 核） |
| 内存 | 15 GiB |
| C/C++ 编译器 | `clang version 4.0.0-1kord1 (tags/RELEASE_400/rc1)`，target `aarch64-unknown-linux-gnu`；C 编译器同为 `/usr/bin/clang` 4.0.0；使用系统 GCC **5.4.0** 的 libstdc++ 头（`/usr/lib/gcc/aarch64-linux-gnu/5.4.0`） |
| 构建工具 | CMake **3.15.1**、CTest 3.15.1、Ninja **1.5.1** |
| Python | **3.5.2**（< 3.11，故本机不注册脚本门禁；只跑 C++ ctest） |
| 平台事实 | `sizeof(wchar_t)=4`（4 字节 `wchar_t`，ARM/AArch64 ABI） |
| 磁盘 | 根分区 94G（验证后可用 58G）；仓库副本 104M + 4 套构建约 3.5G |

## 3. 代码同步与身份

- **同步**：本地 worktree `108-aarch64-clang`（HEAD `3b08cf95`，分支 `feat/verify-aarch64-clang`）→ `aarch64:/home/user/桌面/tmp-2026-12-16/cxx14-clang-3b08cf95/repo/`，命令：
  `rsync -a --delete --exclude='.git' --exclude='.git/*' --exclude='build*' --exclude='data' ./ aarch64:'/home/user/桌面/tmp-2026-12-16/cxx14-clang-3b08cf95/repo/'`
  （`rsync 3.5.2`；同步后远端 **8370 个文件**，确认无 `.git` / `build*` / `data`）。
- **版本**：`include/cxx14/version.hpp` 抽出三元组 `1.0.8`（`CXX14_VERSION_STRING "1.0.8"`），configure 亦输出 `-- cxx14 版本（源码事实源 include/cxx14/version.hpp）：1.0.8`。
- **身份哈希（同步时双端一致，sha256；验证后远端复算不变）**：

  | 文件 | sha256 |
  |---|---|
  | `include/cxx14/version.hpp` | `59dc7b38a122a242842e497f3840452ca7c0e6263e7976c54719e98badebe4d5` |
  | `include/cxx14/cxx14.hpp` | `c078c0f22db793c110b9c7c5e1fe99a6da6cbbc6a7ec3a8762df4e02d2d4585c` |
  | `CMakeLists.txt` | `414acbea3567e0c7e8b2ca66929d93cb48938eaf036fce4ab174f765d8c51c90` |
  | `tests/CMakeLists.txt` | `f59f5e65e74ecd36e2671736ce81255690481371db754c1af94dc3c5c300ecb1` |
  | `include/cxx14/detail/platform/compiler/type_traits_probe.hpp` | `dc8171fc35176e6dc9243c3adaf1e80f879b7d3b2159a15bd69212ccff69582d` |

## 4. 结果矩阵（4/4 配置 PASS）

| 配置 | 编译器 | `CMAKE_BUILD_TYPE` | 优化旗标 | configure | build | warnings | errors | ctest | 判定 |
|---|---|---|---|---|---|---|---|---|---|
| Debug(-O0) | clang++ 4.0.0 | 空 | `-O0` | rc=0（6s） | rc=0（223s，535/535 目标） | **0** | **0** | **247/247（100%）**，skip 0，0 failed | **PASS** |
| O1 | clang++ 4.0.0 | 空 | `-O1` | rc=0（6s） | rc=0（292s，535/535 目标） | **0** | **0** | **247/247（100%）**，skip 0，0 failed | **PASS** |
| O2 | clang++ 4.0.0 | 空 | `-O2` | rc=0（5s） | rc=0（357s，535/535 目标） | **0** | **0** | **247/247（100%）**，skip 0，0 failed | **PASS** |
| O3 | clang++ 4.0.0 | 空 | `-O3` | rc=0（5s） | rc=0（359s，535/535 目标） | **0** | **0** | **247/247（100%）**，skip 0，0 failed | **PASS** |

- 汇总：配置 **4 个（4 PASS / 0 FAIL / 0 BLOCKED）**；测试执行 **4 × 247 = 988 项次，通过 988、失败 0、跳过 0**；warning **0**、error **0**、`FAILED:` 行 **0**。
- 每配置 configure+build+ctest 墙钟合计（`real`）：Debug **230s**、O1 **299s**、O2 **364s**、O3 **365s**；整轮矩阵 **19:30:52 → 19:51:50 = 20m58s**（严格串行）。
- ctest 本体 `Total Test time (real)`：**1.29s / 1.25s / 1.23s / 1.24s**（四配置注册测试数均为 **247**）。
- 注册测试构成（configure 输出，四配置一致）：**247 = 单元 176 TU + 集成 17 TU + 回归 41 TU + C++14 标准模式 13 TU**；`ctest -N` 输出均为 **`Total Tests: 247`**。
- 异常扫描：四个 `ctest-*.log` 中 `***Failed` / `***Skipped` / `Not Run` / `***Timeout` 命中数均为 **0**；每配置 `Passed` 行数均 **247**。
- 时序标签用例（`cxx14_timing`，4 项）包含在 247 项全量 `ctest -j2` 中并全部 PASS；按任务口径未另跑单独 `-j1` 时序档。
- 诊断口径说明：build 日志按编译器诊断格式精确统计 `: warning:` / `: error:` 均为 **0**；`grep -i error` 的 24 处命中全部是 **`error` 模块的文件路径**（如 `tests/.../unit/error/error_category_test.cpp`），非诊断信息。

## 5. 配置与证据

- **CMakeCache 关键项（四配置一致，仅 `-O*` 不同）**：

  ```
  CMAKE_BUILD_TYPE:STRING=
  CMAKE_CXX_COMPILER:UNINITIALIZED=/usr/bin/clang++
  CMAKE_C_COMPILER:UNINITIALIZED=/usr/bin/clang
  CMAKE_CXX_FLAGS:STRING=-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O<N>
  CMAKE_GENERATOR:INTERNAL=Ninja
  CMAKE_MAKE_PROGRAM:UNINITIALIZED=/usr/bin/ninja
  ```

- **configure 关键输出**（`cfg-<cfg>.log`）：
  `-- The C/CXX compiler identification is Clang 4.0.0`
  `-- cxx14 版本（源码事实源 include/cxx14/version.hpp）：1.0.8`
  `-- cxx14 脚本门禁：FALSE（Python 3.5 < 3.11；门禁要求 Python >= 3.11，老机器只跑 ctest）`
  `-- C++14 std::atomic 参考侧不可内联：oracle 参考侧测试目标链接 libatomic（atomic）`
  `-- cxx14 标准模式精确性探针：A3=0 A4_move=0 A4_nothrow=0（0 = 该档按契约边界降级）`
  `-- cxx14 标准模式测试：注册 13 个 TU（源文件级 -std=c++14；默认构建 C++14 支持时自动启用）`
  `-- cxx14 tests：单元 176 个 TU，集成 17 个 TU，回归 41 个 TU，C++14 标准模式 13 个 TU`
- **每配置逐项证据文件（远端 `/home/user/桌面/tmp-2026-12-16/cxx14-clang-3b08cf95/logs/`）**：

  | 文件 | 内容 |
  |---|---|
  | `cfg-<cfg>.log` | configure 全量日志（rc=0） |
  | `build-<cfg>.log` | build 全量日志（535 目标，`[535/535]` 收尾，0 warning/0 error） |
  | `ctest-<cfg>.log` | ctest -j2 全量日志（`100% tests passed, 0 tests failed out of 247`） |
  | `testlist-<cfg>.log` | `ctest -N` 清单（`Total Tests: 247`） |
  | `status-<cfg>.txt` | 单配置 STATUS 汇总（FLAGS/rc/warn/err/registered/skip/real） |
  | `env.log` | 机器/编译器/CMake/Ninja/Python/wchar 事实 |
  | `master.log` | 串行主日志（阶段时间戳 + 每配置 STATUS + 汇总 + DONE） |
  | `../run-matrix-clang.sh` | 复现脚本（严格串行 Debug→O1→O2→O3，build/ctest -j2） |

- **`logs/status-*.txt` 原始值（Debug 示例，其余仅 `-O*` 与耗时不同）**：

  ```
  CONFIG=debug
  FLAGS=-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O0
  CFG_RC=0  CTEST_N_RC=0  REGISTERED=247
  BUILD_RC=0  CTEST_RC=0
  WARNINGS=0  ERRORS=0  BUILD_FAILED_LINES=0  CFG_WARNINGS=0
  CTEST_SUMMARY=100% tests passed, 0 tests failed out of 247
  SKIPPED_HITS=0  NOTRUN_HITS=0  TIMEOUT_HITS=0  FAILED_HITS=0  PASSED_LINES=247
  CTEST_REAL=Total Test time (real) =   1.29 sec
  VERDICT=PASS
  ```

- **构建目录**：`build-clang-debug` 754M、`build-clang-O1` 768M、`build-clang-O2` 993M、`build-clang-O3` 999M；仓库副本 104M（均在指定目录内）。

## 6. configure 期能力探测与预期降级

- **C++14 标准模式精确性探针 A3/A4 = 0**：Clang 4.0.0 在 `-std=c++98` 严格档下，`type_traits` 的 C++14 精确路径探针（A3=`is_nothrow_*` 类常量表达式、A4 move/nothrow）取值为 0，项目按契约边界自动降级（项目输出明确 `0 = 该档按契约边界降级`），**不是失败**；10 个 C++14 标准模式 TU 仍在 `-std=c++14` 源文件级档位下注册并全部 PASS。
- **C++14 参考侧 libatomic**：configure 探测到 `std::atomic` 参考侧（oracle）在 aarch64/Clang 4.0 下 8 字节原子不可内联，按项目既有逻辑给参考侧测试目标链接 `libatomic`；库本体（`AUD-001`）仍判定内建自足，无需额外链接。属于项目对目标环境的正常自适应，构建/测试全绿。
- 两个探测均由项目 `CMakeLists.txt` 按能力（`try_compile`/`check_cxx_source_compiles`）自动决定，本验证未改任何探测逻辑或源码。

## 7. 未跑门禁说明（任务硬性纪律）

- 机器 Python 为 **3.5.2**，低于门禁要求的 3.11；configure 明确输出 `cxx14 脚本门禁：FALSE`。按任务要求**不安装、不改环境**，本机**只跑 C++ 严格档构建与 ctest**。
- 本次验证**未运行**任何 INFRA/覆盖率/API/契约/平台/layer/install/tools 门禁，配置**未开启** `CXX14_ENABLE_INFRA_TESTS=ON` 或 `CXX14_ENABLE_COVERAGE=ON`；门禁只在 ubuntu26 执行（由该机验证任务负责）。
- 因此本报告结论仅覆盖：Clang 4.0.0 × Debug(-O0)/O1/O2/O3 的 C++98 严格档编译与 247 项公开 ctest；不代表门禁/覆盖率结论。

## 8. 限制与说明

- 本报告只补 **Clang 4.0.0** 矩阵；同机 GCC 5.4.0 矩阵已由既有 aarch64 验证报告覆盖（`docs/验证/main-9e06f512-aarch64.md`，4/4 PASS），两者合起来才构成该机的双编译器结论。本报告不重复 GCC 结果、也不把 GCC 结论混入本节。
- Clang 4.0.0 为 2017 年版本，`-std=c++98` 严格档（`-pedantic-errors`）能完整编译 535 个目标且零告警，说明库头在该老编译器上无新增诊断；但**不**代表可移植性结论覆盖更新 Clang。
- 产物仅验证 `-std=c++98` 严格档；C++14 标准模式 13 个 TU 作为其中一部分（源文件级 `-std=c++14`）已 PASS。
- 未跑 ASan/UBSan/TSan/valgrind（本机环境非目标；按任务限制不额外安装/改环境）。
- 所有写操作仅限 `/home/user/桌面/tmp-2026-12-16/cxx14-clang-3b08cf95`；未触碰远端其它目录、sshd、QEMU、系统包与系统配置。

## 9. 结论

**PASS**：`main@3b08cf95`（版本 `1.0.8`）在 aarch64（Kylin V10，Kunpeng 920）上以系统 **Clang 4.0.0** 的 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O0/O1/O2/O3` 严格档、`CMAKE_BUILD_TYPE=` 空、Ninja、build/ctest `-j2` 串行完成四配置验证：**4/4 配置全绿，988/988 测试项次通过，0 warning、0 error、0 failed、0 skipped，无 Not Run/Timeout**。门禁未跑（按任务纪律只在 ubuntu26 跑）。
