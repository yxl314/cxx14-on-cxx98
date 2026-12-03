# 本地全量 ctest 预检报告（历史证据，非当前基线）

> **历史证据（非当前基线）**：本预检是 P39 时点（`551576e`）的历史结果。文中“登记豁免/跳过”等旧口径已废止；
> 相关 FAIL-LIB 与降级项均为 **must_fix 缺陷**，当前门禁应 FAIL，修复归零后才恢复，不得登记豁免或跳过。

> **性质：task-39 一次性全量预检（只跑一次，不重复、不跑矩阵）。**
> 目的：最终全矩阵前，提前暴露多轮跨任务合并后的集成回归。
> 本报告只记录真实执行结果并给失败分类；**不修改代码/测试**，修复由 task-26/task-27 决定。

## 1. 基线与环境

| 项 | 值 |
|---|---|
| 工作树 | `/tmp/platform-team/p39`，分支 `platform/p39` |
| main commit | `581e2c28fe18a6e3045719b92d59c4c8c33dc4c0`（`581e2c2 文档：把新报告加入索引，修正 README 中的绝对路径`） |
| 基线说明 | 已包含 P17/P18/P19/P20/P21/P22/P24/P29/P31/P32/P33/P34/P35/P38 的合并结果 |
| OS | Ubuntu 26.04.1 LTS，x86_64 |
| CPU | 8 核（构建并行 `-j8`；测试严格串行 `-j1`） |
| cmake | 4.2.3 |
| g++ | 15.2.0 (Ubuntu 15.2.0-16ubuntu1) |
| ninja | 1.13.2 |
| python3 | 系统 `/usr/bin/python3` |
| 构建目录 | `/tmp/p39-build`（不污染工作树，工作树保持干净） |

## 2. 配置与构建（各执行一次）

### 2.1 configure

```bash
cd /tmp/platform-team/p39
cmake -S src -B /tmp/p39-build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

- 时间：`2026-12-03T09:19:18+08:00` → `2026-12-03T09:19:19+08:00`
- 结果：**成功**（RC=0），Compiler identification GNU 15.2.0，Threads found
- 日志：configure 未单独落盘；构建日志 `/tmp/p39-build.log` 前段包含配置环境信息

### 2.2 build（可并行）

```bash
cmake --build /tmp/p39-build -j8
```

- 时间：`2026-12-03T09:19:26+08:00` → `2026-12-03T09:20:22+08:00`（约 56 s）
- 结果：**成功**（BUILD_RC=0），ninja 共 213 个构建步骤，生成 **96 个测试可执行文件**
- 构建告警：1 条（测试源码，非失败）：
  - `src/tests/unit/container/container_hashtable_overaligned_test.cpp:155:16: warning: '__s32' may be used uninitialized [-Wmaybe-uninitialized]`
  - 归类：环境/编译器告警（测试源文件在 `-O2` 下的 maybe-uninitialized 假阳性），**不影响构建/测试结果**；按任务边界不改
- 完整日志：`/tmp/p39-build.log`

## 3. 全量 ctest（严格串行 `-j1`，只执行一次）

### 3.1 实际命令

```bash
flock /tmp/cxx14-full-ctest-p39.lock \
  ctest --test-dir /tmp/p39-build -j1 --output-on-failure --test-output-size-failed 1048576
```

- `-j1`：显式串行，一次只运行一个测试进程；ctest 输出中 `Start N:` 逐项出现，无并行测试。
- `flock /tmp/cxx14-full-ctest-p39.lock`：整机锁文件（`Dec 3 09:20` 创建），作为单组合串行执行证据。
- 只执行了 **一次**；未重跑任何用例、未跑矩阵。

### 3.2 串行证据（时间戳）

| 事件 | 时间戳 |
|---|---|
| ctest 开始 | `2026-12-03T09:20:36+08:00` |
| ctest 结束 | `2026-12-03T09:21:13+08:00` |
| 总耗时 | `Total Test time (real) = 36.58 sec` |
| ctest 退出码 | `CTEST_RC=8`（有测试失败） |
| 串行锁 | `/tmp/cxx14-full-ctest-p39.lock`（flock，全程持有） |

### 3.3 测试集规模

`ctest -N` 实际注册 **114** 个测试目标（当时 main 仍是 task-27 收口前的测试集；task-30 审计时为 110，后续合并新增了测试）：

| 类别 | 数量 | 说明 |
|---|---:|---|
| `cxx14_test_unit_*`（gtest 单元） | 82 | `src/tests/unit/**` |
| `cxx14_test_integration_*`（gtest 集成） | 14 | `src/tests/integration/**` |
| `cxx14_cross_*`（编译/ODR/宏探针） | 8 | `src/tests/integration/composite/cross` 注册项 |
| 门禁/专项 | 10 | `gcc_tests`、`layout_guard`、`test_include_guard`、`module_guard`、`negative_tests`、`platform_guard`(+selftest)、`layer_guard`(+selftest)、`std_deps_guard` |
| **合计** | **114** | 最终矩阵口径以 task-27 收口后的测试集为准 |

### 3.4 结果汇总

| 项 | 数值 |
|---|---:|
| 总测试数 | **114** |
| 通过 | **113** |
| 失败 | **1** |
| 通过率 | 99%（`99% tests passed, 1 tests failed out of 114`） |
| 失败测试 | `#105 gcc_tests` |
| ctest 退出码 | 8 |

> 除 `gcc_tests` 外，其余 113 项全部通过：82 个单元、14 个集成、8 个 cross 探针、`layout_guard`、`test_include_guard`、`module_guard`、`negative_tests`（216/216）、`platform_guard`(+selftest)、`layer_guard`(+selftest)、`std_deps_guard` 均 Passed。

## 4. 失败清单与分类

### 4.1 失败项

| 测试 | 耗时 | 退出码/现象 |
|---|---|---|
| `#105 gcc_tests`（`run_gcc_tests.py --profile cxx98 --jobs 4`） | 6.44 s | 失败（FAIL-LIB=1） |

失败细节（gcc_tests 四态统计，JSON：`/tmp/p39-build/gcc-tests/cxx98/report.json`）：

| 桶 | 数量 |
|---|---:|
| PASS | 70 |
| FAIL-LIB | **1** |
| SKIP-TESTCXX11 | 32 |
| SKIP-HARD | 34 |
| 总计 | 137 |

失败用例（`FAIL-LIB`）：

```text
shared_ptr/creation/private
[run/compile]
/tmp/platform-team/p39/src/include/cxx14/detail/container/allocator.hpp:503:18:
  error: 'Private::~Private()' is private within this context
```

错误链（测试侧已按 C++98 适配，测试源码本身可表达）：

```text
shared_ptr_base.hpp:747  allocator_traits<_Alloc>::destroy(_M_impl._M_alloc(), _M_ptr());
allocator.hpp:503        { __p->~_Up(); }   // 未分派到 allocator 的成员 destroy
test.cc:42               class Private { private: ~Private() = default; ... };
```

根因：`allocate_shared` 的控制块就地析构固定走 `allocator_traits` 的 C++98 兜底 `__p->~_Up()`，**未优先调用分配器的成员 `destroy`**（LWG 2070 场景）。测试的 `MyAlloc` 是 `Private` 的 friend 并提供了 `destroy(T*)`，按 C++14 语义应经该成员销毁私有析构对象。

### 4.2 分类结论

| 维度 | 结论 |
|---|---|
| **主分类** | **代码（库）**：`allocator_traits::destroy` 的 C++98 兜底路径丢失“优先调用 allocator 成员 destroy”的语义，导致私有析构场景编译失败 |
| 测试问题？ | 否。测试源码已由 `run_gcc_tests.py` 机械适配为 C++98（`= default` 仅产生 `-Wc++11-extensions` 告警），源码本身 C++98 可表达 |
| 配置/环境问题？ | 否。GCC 15.2.0 / Release / 编译与链接正常；除该项外 113/114 通过 |
| 是否本轮合并新引入？ | **倾向既有已知降级，而非本轮合并回归**。仓库已有登记：`src/tests/gcc/fail_lib_repros/README.md`（`allocate_shared_private_dtor.cpp`）与 `src/README.md` 的 FAIL-LIB 已知清单均把 `shared_ptr/creation/private` 列为“allocate_shared 未走 allocator 的 construct/destroy（README 已知降级，LWG2070）”；静态对照：`allocator.hpp` 的 C++98 `destroy` 兜底自 `c435602` 起即存在，P32（`a92d045`）只是把 `construct/destroy` 家族收编进共享基类、未恢复成员 `destroy` 分派 → 该缺口在本轮合并前已在代码中 |
| 门禁口径 | `gcc_tests` 是**有意门禁**：`FAIL-LIB>0` 即失败（README 明示）。因此当前 full ctest 必然 1 失败；这属于**必须修复的缺陷**（不得登记为跳过/豁免）；修复归零前门禁应保持 FAIL |
| 计数漂移 | `probe_docs.py` 的 `EXPECT_GCC` 仍期望 `(137, 71, 0, 32, 34)`，本次实测 `(137, 70, 1, 32, 34)`（FAIL-LIB 1）；probe_docs 计数项归 task-27/26 统一，本任务不改计数 |

### 4.3 复现命令（仅记录，本任务未重跑）

```bash
# 全量（同本次执行方式）
flock /tmp/cxx14-full-ctest-p39.lock \
  ctest --test-dir /tmp/p39-build -j1 --output-on-failure --test-output-size-failed 1048576

# 单跑 gcc_tests
ctest --test-dir /tmp/p39-build -R '^gcc_tests$' -j1 --output-on-failure

# 直接跑 GCC 套件四态报告（JSON 证据）
python3 src/tools/run_gcc_tests.py --profile cxx98 --json /tmp/gcc-report.json

# 已知降级最小复现
g++ -std=c++98 -I src/include src/tests/gcc/fail_lib_repros/allocate_shared_private_dtor.cpp -o /tmp/repro && /tmp/repro
```

### 4.4 对 task-26 / task-27 的建议（本任务不实施）

1. **代码路线**（推荐，若要求 gcc_tests 绿）：在 `_Sp_counted_ptr_inplace::_M_dispose`（及构造）路径改为经 allocator 的 `construct/destroy` 成员分派（或在 C++98 能力内恢复 `allocator_traits::destroy` 对成员 `destroy` 的优先选择），修复 LWG2070 场景；修复后补/更新回归。
2. **口径路线**：若该项确认为“已知降级不修复”，则把 `shared_ptr/creation/private` 加入 `run_gcc_tests.py` 的显式已知降级/skip 清单并在文档声明，使 `gcc_tests` 门禁反映“已知降级”。
3. task-27 收口测试集时，注意当前 114 个 CTest 目标与 task-30 审计的 110 不一致（后续合并新增测试），最终矩阵口径以 task-27 为准。

## 5. 产物路径

| 产物 | 路径 |
|---|---|
| 本报告 | `/tmp/platform-team/main-full-ctest-precheck.md`（可提交副本：`docs/main_full_ctest_precheck.md`） |
| 全量 ctest 完整日志 | `/tmp/p39-ctest.log` |
| 构建日志 | `/tmp/p39-build.log` |
| `ctest -N` 清单 | `/tmp/p39-ctest-N.log`（注册 114 个测试目标） |
| gcc_tests JSON 报告 | `/tmp/p39-build/gcc-tests/cxx98/report.json` |
| gcc_tests 适配副本/日志 | `/tmp/p39-build/gcc-tests/cxx98/` |
| 失败清单 | `/tmp/p39-build/Testing/Temporary/LastTestsFailed.log`（`105:gcc_tests`） |
| 串行锁 | `/tmp/cxx14-full-ctest-p39.lock` |

## 6. 结论

- 当时 main（`581e2c2`）本地全量 ctest（历史结果，非当前基线）：**113/114 通过，1 项失败（`gcc_tests`）**，总耗时 36.58 s。
- 唯一失败集中在 `gcc_tests` 的 `shared_ptr/creation/private`（FAIL-LIB）：**代码（库）已知降级**（allocate_shared 未走 allocator 的 construct/destroy，LWG2070），非测试/配置/环境问题，静态对照倾向“既有降级”而非本轮合并新回归。
- 其余所有 gtest/cross/门禁均通过，**未发现其它多轮合并后的集成回归**。
- 该项只能修复归零，**禁止登记豁免/跳过**；本任务只跑一次、未修改代码/测试、未跑矩阵。
