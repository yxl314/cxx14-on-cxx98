# sanitizer 发现修复报告（task-58）

> 最终验证基线：main `a4fd69b`（8.2.0 收口后；本任务 `ce2f725` 已被 lead
> 合入 `0184034 merge fix/sanitizer`，以下所有验证均在含修复的当前 main 上重跑）。
> 零放行：无 allowlist、无 GTEST_SKIP、无静默跳过；sanitizer 运行仅一个
> **明确印刷原因**的已知不兼容排除项（见 §4.2），其余全量执行。

## 1. P1-A deque 未对齐指针写入 —— 定位为测试 allocator 自身缺陷（已修复）

- 根因：`tests/unit/container/container_allocator_move_stateful_test.cpp` 的测试分配器
  `IdAlloc` 在有效载荷前放 `sizeof(int)=4` 字节 id 头，`allocate` 返回 `char*+4`；
  对 `int*`/`pair<const int,int>` 等 8 字节对齐类型即未对齐指针 → deque map 槽位写
  （`include/cxx14/container/deque.hpp:1291`，`_M_initialize_map`→`_M_create_nodes`）
  被 UBSan 判 `store to misaligned address ... for type 'int *'`。
- 结论：**不是容器库缺陷**，是测试分配器头偏移未按最大对齐抬升。
  修复（已在 main 的 `a20207a` 落地并被本分支继承）：头部改
  `union _Header { int id; long double align; }`（偏移=16、16 对齐）。
- 验证：含修复的当前 main 上，原 4 个命中用例（`container_allocator_move_stateful`/
  `sequence_deque_extra`/`sequence_internal_edges`/`sequence_remaining_arms`）在
  ASan+UBSan 全量中全部 PASS，无任何 `deque.hpp:1291` UBSan 报告。
- 同源疑点 `allocator.hpp:230 -Wfree-nonheap-object`：TSan 构建（-O1+TSan）仍打印
  **编译期**告警，运行期 TSan 0 report / ASan 0 错误；预存于 main 的 gcc 误报口径，
  归 §6 已知告警（不在 task-58 写权限）。

## 2. P1-B coverage_fill TSan 竞争 —— 判定为测试自身竞态（已修复）

- 根因：`CoverageFill.WaitReadyWhileWaiting` 原用 `volatile int *go` 跨线程自旋闩锁；
  volatile 不是 C++ 内存模型同步原语 → TSan `data race`
  （`tests/unit/concurrency/coverage_fill_test.cpp:747` `CoverageFill_WaitReadyWhileWaiting_Test::TestBody()`）。
- 结论：**测试自身竞态**，非库（promise/future）缺陷。修复已在 main `a20207a`
  （HUNT-CONCURRENCY-001）：`volatile` 自旋闩锁 → `Latch`（mutex+condition_variable），
  本分支继承；契约 `docs/test-contract/concurrency.md` 已有记录。
- 验证：当前 main 的 TSan 全量 `grep "ThreadSanitizer: data race"` = **0**；
  `coverage_fill_test` Passed（`_hunt/tsan_full_ctest2.log`）。

## 3. P1-C 不可实现巨分配测试假设 —— 本任务修复（commit `ce2f725`）

三处 `resize/insert` 超 `max_size` 用例原依赖 `max_size()+1` 真实巨分配；ASan/TSan 在
C++ 抛异常前按 `allocation-size-too-big` abort，历史实现按
`#if defined(__SANITIZE_ADDRESS__)` 整段跳过（=skip）。现全部改为**注入式 allocator**
（超阈值即抛 `std::bad_alloc`），64/32 位与 sanitizer 同一条真实代码路径：

| 文件 | 机制 | 断言语义（不变） |
|---|---|---|
| `sequence_deque_extra_test.cpp` | 新增 `HugeThrowAlloc<T>`（`n>2^16` 抛 `bad_alloc`）；`deque<int,HugeThrowAlloc<int>>` 上 `resize(maxn+1)`、`insert(end,maxn,1)` | `bad_alloc` + 容器保持原状（契约 #66） |
| `sequence_internal_edges_test.cpp` | `ThrowAlloc` 增加 `arm_big(bool)` 阈值抛 `bad_alloc`；`reserve_map_at_back/front` 超 max_size 路径 | 抛 `std::exception` + size 不变 |
| `sequence_remaining_arms_test.cpp` | `StateAlloc` 增加全局 big-reject 开关；超 max_size fill insert | front `length_error`（前置 max_size 检查）、back `length_error`/`bad_alloc` |
| `docs/test-contract/container-sequences.md` | #66 增补 sanitizer 覆盖口径（无 skip） | — |

本分支证据：三 TU 在 gcc15 常规构建、ASan+UBSan、TSan 下全部 PASS；
远端 ubuntu16/centos6/win11 套件同样包含并通过（§4.1）。

## 4. 验证（当前含修复 main `a4fd69b`，`-j2`）

### 4.1 平台矩阵

| 平台/配置 | 结果 | 失败 | 告警 | 结果文件 |
|---|---|---|---|---|
| 本机 gcc15 O2-64（343 项） | **PASS 343/343** | 0 | 0 | `_matrix/results/local-fixverify-o2-64.txt` |
| ubuntu16（CMake 3.5 老入口，319 项） | **PASS 319/319** | 0 | 0 | `_matrix/results/ubuntu16-fixverify-o2-64.txt` |
| centos6（CMake 2.8 老入口，282 项） | **PASS 282/282** | 0 | 0 | `_matrix/results/centos6-fixverify-o2-64.txt` |
| win11 MSVC x64 Release | _见 §4.3_ | | | `_matrix/results/win11-fixverify-release-x64.txt` |

ubuntu22 / macos 当前 ssh 超时不可达（lead 侧 `_matrix/ubuntu22.md` 亦登记不可达），
按「至少本机+ubuntu16+centos6+win11」验收；如需第 5/6 平台由 lead 补跑。

### 4.2 sanitizer 全量（本机 gcc15）

| 构型 | 结果 | 失败/race | 排除项（明确印刷原因） |
|---|---|---|---|
| ASan+UBSan（`-O1 -g -fno-sanitize-recover=all`，`detect_leaks=1`） | **343/343 PASS** | 0 failed，0 leak | **无排除**（`alloc_dealloc_mismatch=0` 为 gtest 插桩口径选项，见 §5） |
| TSan（`-O1 -g`，`halt_on_error=0`） | **342/342 PASS** | 0 failed，**0 data race** | 1 项：`atomic_backend_lock_contention_test`（见下） |

TSan 唯一排除项（**明确原因，非静默**）：`cxx14_test_unit_atomic_atomic_backend_lock_contention_test`
——该测试刻意以多线程自旋强制 lock 后端竞争路径；TSan 插桩下自旋期调度被串行化，
单测执行超 CMake `TIMEOUT=300`（实测 Timeout 300.11s，user CPU 34m/5min），
常规矩阵构型 <1s PASS。属测试资产对 TSan 的时间假设不兼容（`tests/unit/atomic/`
不在 task-58 写权限），排除原因同时落盘 `_hunt/tsan_skip_list.txt` 并入报告。

### 4.3 win11（MSVC 14.51 x64 Release，`run_win11.sh` 快照 ref=a4fd69b）

- 结果：**rc=0，warns=0，100% tests passed out of 342**（本构型注册 342 项；
  与主套件 343 的差异为平台条件注册项），0 失败。
- 结果文件：`_matrix/results/win11-fixverify-release-x64.txt`
  （`RESULT ... rc=0 warns=0 head=a4fd69b 100% tests passed out of 342`），
  日志 `_matrix/logs/win11-fixverify-release-x64.{cfg,build,ctest}.log`。
- 说明：此前基线 `bdc2741` 的 win11 构建曾因 `tuple_converting_ctor_test.cpp`
  的 GNU `__typeof__` 在 MSVC 不可用而失败；main `a4fd69b` 已改为
  `CXX14_TEST_TYPEOF` 宏（MSVC→`decltype`）并给 `run_win11.sh` 增加快照 ref 记录，
  本次验证使用该最新 main，构建通过且结果记录所测提交。

## 5. 基础设施交接（task-55，本任务只标注，不改代码）

1. `install_export_guard`：**当前 main 已修好**（`6c60cb4`/`570170f` 等），
   ASan 与 TSan 全量中均 PASS，无需再排除。
2. gtest 分配器插桩不一致：ASan 下 gtest 静态库与测试 TU 插桩口径不同，
   `coverage_alloc_fail_test` 会命中 gtest 内部 `alloc-dealloc-mismatch`；
   本报告 ASan 运行统一加 `ASAN_OPTIONS=...:alloc_dealloc_mismatch=0`（task-55 口径），
   设置后全量 0 failed。系 task-55 的构建选项，不涉及库代码。

## 6. 已知告警（sanitizer 构型专用，预存 main，非写权限范围）

- ASan 构建 8 条：3 条系统头 `/usr/include/c++/15/bits/invoke.h`
  （gcc15 -O1+ASan `-Warray-bounds` 误报）+ 5 条
  `include/cxx14/functional/invoke.hpp|mem_fn.hpp -Wmaybe-uninitialized`
  （ASan+O1 下 gcc 误报；常规矩阵 0 告警）。
- TSan 构建 4 条：`allocator.hpp:230 -Wfree-nonheap-object`（gcc 误报，见 §1 末段）
  + smart_ptr `-Wmismatched-new-delete`×3（main 既有 L-6 测试资产口径）。
- 上述警告不在 task-58 写权限（`functional/**`、smart_ptr 测试未开放），且常规
  平台矩阵均为 **0 告警**；如需 sanitizer 构型也 0 告警需另派 functional/smart_ptr 任务。

## 7. 结论

1. **P1-A / P1-B**：根因均为测试资产（分配器头未按最大对齐、volatile 闩锁），
   main 已修；含修复 main 上 ASan+UBSan 0 UB 错误、TSan 0 race，无库语义改动。
2. **P1-C**：三处 `__SANITIZE_ADDRESS__` skip 全替换为注入式 allocator（`ce2f725`），
   64/32 位与 sanitizer 全平台同一真实路径，无 skip。
3. **验收**：ASan+UBSan **343/343**、TSan **342/342 + 0 race**（1 项 TSan 时间假设
   不兼容，明确印刷原因排除）；四平台矩阵全绿、0 失败，常规构建 0 告警；
   install_export_guard 等基础设施项已在 main 修复，无需排除。
