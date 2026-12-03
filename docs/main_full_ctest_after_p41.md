# 修复后本机全量 ctest 复跑报告

> **历史证据（非当前基线，不得作为豁免依据）**：本文是 `main = 46657a5` 时点的一次性本机 ctest 快照；
> 当前 main 已进入零容忍整改期（架构/门禁持续变化），构建与测试尚未按当前基线重跑。本文
> 118/118、`gcc_tests` PASS、FAIL-LIB=0 等数字**不得引用为当前“已通过”依据**，也不能登记为
> allowlist/baseline/skip 豁免。当前是否通过只以当前 main 实跑结果为准（门禁违规清零前应为 FAIL）。
> 历史快照统一索引见 [历史文档索引](历史文档索引.md)。

> **性质：P41/P42 修复后的一次性本机全量 ctest 复跑（只跑一次，不重复、不跑矩阵）。**
> 基线：`main = 46657a5`（含 P41 修复 `20bfe13`、P42 告警修复及 P27 测试范围收口）。
> 工作树：`/tmp/platform-team/p51`，分支 `platform/p51`。
> 本轮**未修改代码/测试**；失败只分类报告（本轮实际 0 失败）。

## 1. 环境与配置

| 项 | 值 |
|---|---|
| main commit | `46657a5`（`46657a5 文档：同步重写后的提交哈希引用`） |
| P41 修复 | `20bfe13 修复：分配器构造和析构优先使用分配器自身实现，并补回归测试` |
| OS / CPU | Ubuntu 26.04.1 LTS / x86_64，8 核（构建 `-j8`；测试严格 `-j1`） |
| cmake / g++ / ninja | 4.2.3 / 15.2.0 / 1.13.2 |
| 构建目录 | `/tmp/p51-build`（不污染工作树，结束后已清理） |

### 1.1 configure（一次）

```bash
cmake -S src -B /tmp/p51-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCXX14_ENABLE_INFRA_TESTS=ON
```

- 时间：`2026-12-03T09:41:56+08:00` → `2026-12-03T09:41:57+08:00`
- 结果：RC=0；`公开模块 CTest 测试：91 个（LABELS=cxx14_public）`
- `ctest -N` 实际注册 **118 个目标**（= 公开模块 91 + infra 单列 27，与任务预期一致）：
  - `cxx14_public`：91（18 公开模块口径）
  - `cxx14_infra`：27（numeric/smoke、composite/cross 探针、negative/gcc_tests、布局/分层/平台/依赖等门禁）

## 2. 构建（一次，可并行）

```bash
cmake --build /tmp/p51-build -j8
```

- 时间：`2026-12-03T09:42:02+08:00` → `2026-12-03T09:43:33+08:00`（约 91 s）
- 结果：**BUILD_RC=0**；ninja 共 **221** 个构建步骤，生成 **100 个测试可执行文件**
- **构建告警：0 条**（P39 曾报的 `container_hashtable_overaligned_test.cpp:155
  __s32 may be used uninitialized` 已由 P42 修复，本轮全量构建 0 warning 确认）
- 日志：`/tmp/p51-build.log`

## 3. 全量 ctest（严格串行 `-j1`，只执行一次）

```bash
flock /tmp/cxx14-full-ctest-p51.lock \
  ctest --test-dir /tmp/p51-build -j1 --output-on-failure --test-output-size-failed 1048576
```

### 3.1 结果

| 项 | 数值 |
|---|---:|
| 总测试数 | **118** |
| 通过 | **118** |
| 失败 | **0** |
| 通过率 | **100%**（`100% tests passed, 0 tests failed out of 118`） |
| ctest 退出码 | **0** |
| 总耗时 | **80.76 s** |

标签耗时摘要（真实输出）：`cxx14_infra = 75.55 sec (27 tests)`、`cxx14_public = 5.08 sec (91 tests)`；
各公开模块标签（algorithm/atomic/bitset/chrono/concurrency/container/cxx14/error/functional/iterator/
memory/move/smart_ptr/tuple/type_traits/typeindex/utility/variadic）均全部通过。

### 3.2 串行证据

| 事件 | 时间戳 |
|---|---|
| ctest 开始 | `2026-12-03T09:43:37+08:00` |
| ctest 结束 | `2026-12-03T09:44:58+08:00` |
| 总耗时 | `Total Test time (real) = 80.76 sec` |
| 退出码 | `CTEST_RC=0` |
| 整机锁 | `/tmp/cxx14-full-ctest-p51.lock`（flock，09:43 创建，全程持有） |

- 显式 `-j1`：ctest 输出 `Start N:` 逐项出现，无并行测试进程。
- 只执行 **一次**全量 ctest；未重跑任何用例、未跑跨系统矩阵。

## 4. `gcc_tests` / LWG2070 真实结果

`gcc_tests`（CTest #108）：**PASS**（14.43 s）。其四态报告
（`build/gcc-tests/cxx98/report.json`，已复制到 `/tmp/p51-artifacts/gcc-report-cxx98.json`）：

| 桶 | 数量 |
|---|---:|
| PASS | **71** |
| **FAIL-LIB** | **0** |
| SKIP-TESTCXX11 | 32 |
| SKIP-HARD | 34 |
| 总计 | 137 |

- P39 预检中的唯一失败用例 **`shared_ptr/creation/private` 现在状态 = PASS**（`bucket=PASS`，
  无 error detail）；LWG2070（`allocate_shared` 优先走分配器成员 `construct/destroy`）已由
  P41 修复 `20bfe13` 解决。
- `FAIL-LIB=0`，gcc_tests 门禁不再因该缺陷失败。

## 5. 失败清单与分类

**本轮 0 失败**，`Testing/Temporary/LastTestsFailed.log` 不存在（空）；无需分类，也没有需要
移交 task-26 的失败项。

## 6. 结论

- 修复后本机全量 ctest：**118/118 通过（100%），0 失败，退出码 0**，总耗时 80.76 s。
- 修复前 P39 的 1 项失败（`gcc_tests` FAIL-LIB，LWG2070）**已清零**；
  `gcc_tests` 真实 PASS，FAIL-LIB=0。
- P42 告警修复在本轮全量构建中得到确认：**0 warning**。
- 本轮仅本机验证；**最终 92 组跨系统矩阵仍未执行**，待最终矩阵任务在最新 main 上运行。

## 7. 产物路径

| 产物 | 路径 |
|---|---|
| 本报告 | `/tmp/platform-team/main-full-ctest-after-p41.md`（可提交副本：`docs/main_full_ctest_after_p41.md`） |
| configure/build/ctest 日志 | `/tmp/p51-configure.log`、`/tmp/p51-build.log`、`/tmp/p51-ctest.log` |
| `ctest -N` 清单 | `/tmp/p51-ctest-N.log`（118 目标） |
| gcc_tests 四态 JSON | `/tmp/p51-artifacts/gcc-report-cxx98.json`（原 `build/gcc-tests/cxx98/report.json`） |
| 串行锁 | `/tmp/cxx14-full-ctest-p51.lock` |

## 8. 复现命令

```bash
cmake -S src -B /tmp/p51-build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build /tmp/p51-build -j8
flock /tmp/cxx14-full-ctest-p51.lock \
  ctest --test-dir /tmp/p51-build -j1 --output-on-failure --test-output-size-failed 1048576
# 查看 gcc_tests 四态（PASS 71 / FAIL-LIB 0）
python3 -c "import json;print(json.load(open('build/gcc-tests/cxx98/report.json'))['summary'])"
```
