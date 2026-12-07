# 本机（localhost）矩阵报告（task-53）

> 执行：`_matrix/run_matrix.sh localhost <label> <cc> <cxx> <opt> <arch>`（`PATH=_matrix/bin:$PATH`
> 用 ssh 包装器绕过本机 ssh_config 权限问题；`CXX14_REMOTE_BASE` 指向 workspace 内可写目录）。
> 源码：`git archive HEAD`（main `d86bb70`）；构建 `-j2`、ctest `-j2`、每批 2 配置并行。
> 工具链/32 位依赖/sanitizer 可用性见 `_matrix/local.md`。
> **注意**：矩阵基于 main HEAD，模块修复分支（type_traits/variadic/…）尚未合并，
> 故 gcc11 的 48 条告警是 lead-findings L-4..L-9 的已知存量项，不是新回归。

## 1. 配置矩阵（19 配置）

| # | 标签 | 编译器 | 优化 | 位宽 | rc | 失败 | 告警 | 结论 |
|---|---|---|---|---|---|---|---|---|
| 1 | local-gcc15-dbg-64 | g++ 15.2 | Debug | 64 | 0 | 0 | 0 | PASS 335/335 |
| 2 | local-gcc15-o0-64 | g++ 15.2 | O0 | 64 | 0 | 0 | 0 | PASS 335/335 |
| 3 | local-gcc15-o1-64 | g++ 15.2 | O1 | 64 | 0 | 0 | 0 | PASS 335/335 |
| 4 | local-gcc15-o2-64 | g++ 15.2 | O2 | 64 | 0 | 0 | 0 | PASS 335/335 |
| 5 | local-gcc15-o3-64 | g++ 15.2 | O3 | 64 | 0 | 0 | 0 | PASS 335/335 |
| 6 | local-gcc15-o3-32 | g++ 15.2 | O3 | 32 | 8 | 1 | 2 | FAIL：`install_export_guard`（L-12，task-55） |
| 7 | local-gcc11-o1-64 | g++ 11.5 | O1 | 64 | 0 | 0 | 48 | PASS 335/335（告警=L-4..L-9 存量） |
| 8 | local-gcc11-o2-64 | g++ 11.5 | O2 | 64 | 0 | 0 | 48 | PASS 335/335（同上） |
| 9 | local-gcc11-o3-64 | g++ 11.5 | O3 | 64 | 0 | 0 | 48 | PASS 335/335（同上） |
| 10 | local-gcc11-o1-32 | g++ 11.5 | O1 | 32 | BLOCKED | — | — | 环境缺 gcc-11 32 位 multilib（见 §3.3） |
| 11 | local-gcc11-o2-32 | g++ 11.5 | O2 | 32 | BLOCKED | — | — | 同上 |
| 12 | local-gcc11-o3-32 | g++ 11.5 | O3 | 32 | BLOCKED | — | — | 同上 |
| 13 | local-clang22-o0-64 | clang 22.1 | O0 | 64 | 0 | 0 | 0 | PASS 335/335 |
| 14 | local-clang22-o1-64 | clang 22.1 | O1 | 64 | 0 | 0 | 0 | PASS 335/335（首轮 gcc_tests 与 o0 并发共享 gcc-tests 构建目录竞态，单跑复验 PASS；新目录基线下整配置重跑 335/335） |
| 15 | local-clang22-o3-64 | clang 22.1 | O3 | 64 | 0 | 0 | 0 | PASS 335/335 |
| 16 | local-clang22-o0-32 | clang 22.1 | O0 | 32 | 2 | — | 10 | BUILD FAIL：L-14 `__atomic_compare_exchange` 需 libatomic（task-55） |
| 17 | local-clang22-o1-32 | clang 22.1 | O1 | 32 | 2 | — | 13 | BUILD FAIL：同 L-14 |
| 18 | local-clang22-o2-32 | clang 22.1 | O2 | 32 | 2 | — | 13 | BUILD FAIL：同 L-14（lead 已登记） |
| 19 | local-clang22-o3-32 | clang 22.1 | O3 | 32 | 2 | — | 13 | BUILD FAIL：同 L-14 |

**汇总**：矩阵 19 配置 = **PASS 11**（gcc15 64 位 5 + gcc11 64 位 3 + clang22 64 位 3）+ **FAIL 5**
（1×L-12 + 4×L-14，均 task-55）+ **BLOCKED 3**（gcc-11 32 位环境缺 multilib）。
另有 FORTIFY 全量 335/335 PASS、ASan+UBSan/TSan 见 §2。**无本机库语义失败**；
`local-gcc15-o3-32` 唯一失败项为安装导出守卫架构不一致（L-12）。

## 2. Sanitizer / FORTIFY（g++ 15.2，main HEAD 全量 335 用例）

| 配置 | 构建 | ctest | 结论 |
|---|---|---|---|
| ASan+UBSan（`-fsanitize=address,undefined -fno-sanitize-recover=all -O1 -g`，`detect_leaks=1`） | 0 error；8 warning（functional/invoke 与 mem_fn 的 `-Wmaybe-uninitialized`，仅该构型出现，可疑假阳性，见 §4.4） | **329/335（6 failed）** | 见 §3.1 归因；**含 2 类真实/基础设施问题** |
| TSan（`-fsanitize=thread -O1 -g`，`halt_on_error=0`） | 0 error；4 warning（`allocator.hpp:230` `-Wfree-nonheap-object` + smart_ptr 测试 L-6×3） | **330/335（5 failed）** | 见 §3.2；含 1 条真实数据竞争 |
| `-O3 -D_FORTIFY_SOURCE=2` | 0 error / 0 warning | **335/335 PASS** | PASS |

ASan/TSan 全量均 **0 leak 报告**（`detect_leaks=1` 下无 LeakSanitizer 条目）。

## 3. 失败项归因（最小复现 + 归属）

### 3.1 ASan+UBSan 6 项

| # | 用例 | 现象 | 归因/归属 |
|---|---|---|---|
| 1 | container/sequence_deque_extra_test | UBSan：`deque.hpp:1291 store to misaligned address ... for type 'int *'` | **真实 UB（库缺陷）**：deque 的 map 元素（`_Tp*` 指针）按错误步长/偏移写入导致 8 字节指针落在 4 字节对齐地址。**上报 lead，建议派 container 修复任务**；ASan 下同报 `allocation-size-too-big`（见 #4） |
| 2 | container/sequence_internal_edges_test | 同上 `deque.hpp:1291` | 同上（同一根因） |
| 3 | container/sequence_remaining_arms_test | 同上 `deque.hpp:1291` | 同上（同一根因） |
| 4 | container/container_allocator_move_stateful_test | `deque.hpp:1291` + `allocator.hpp:219` 分配 `0x400000000000050` 字节 | **真实 UB** 同上；超巨分配为测试刻意触发 `bad_alloc/length_error` 的假设（见 #5） |
| 5 | concurrency/coverage_alloc_fail_test | ASan `alloc-dealloc-mismatch`（malloc vs operator delete）在 gtest `MakeAndRegisterTestInfo` | **基础设施（sanitizer 集成）**：gtest 静态库与测试 TU 的分配器插桩不一致；`ASAN_OPTIONS=alloc_dealloc_mismatch=0` 下单项复验 **PASS**。归属 task-55（sanitizer 构建口径：gtest 同步插桩或矩阵显式选项） |
| 6 | install_export_guard | 下游消费者链接 `undefined reference to __asan_init` | **基础设施**：guard 的消费者探测未继承构建的 sanitizer 旗标（静态库带 ASan，消费者未链接 ASan）。归属 task-55 |

补充：container 4 个用例在 ASan 内的 `allocation-size-too-big` 是**测试假设**问题——测试用
`0x400000000000050` 字节这种不可实现分配来期望 `bad_alloc/length_error`，ASan/TSan 在 C++
抛异常前就中止；建议测试改用「抛出 bad_alloc 的自定义 allocator / 注入 new_handler」而非真实巨分配，
或在 sanitizer 矩阵中显式登记该组（不得静默跳过）。该修复归属 container 测试 owner，本任务只归因。

### 3.2 TSan 5 项

| # | 用例 | 现象 | 归因/归属 |
|---|---|---|---|
| 1 | concurrency/coverage_fill_test | `WARNING: ThreadSanitizer: data race ... coverage_fill_test.cpp:747 CoverageFill_WaitReadyWhileWaiting_Test::TestBody()` | **真实数据竞争（待定归属）**：属 concurrency 覆盖测试（`WaitReadyWhileWaiting`）的竞态；**上报 lead 派 concurrency 任务**判定是测试自身竞态还是库（condition_variable/future）缺陷 |
| 2–4 | container/sequence_{deque_extra,internal_edges,remaining_arms}_test | `allocation-size-too-big`（0x400000000000050） | 同上测试假设问题（§3.1 补充）；TSan 提示 `allocator_may_return_null=1`，但设置后 TSan 仍对超上限请求中止（复验 3/3 仍 fail），需测试侧改造或矩阵显式登记 |
| 5 | install_export_guard | 消费者链接缺 TSan runtime | 同 §3.1 #6（task-55） |

补充：TSan 构建有 `allocator.hpp:230: 'operator delete' called on pointer with nonzero offset
[-Wfree-nonheap-object]` 告警（`-O1 -fsanitize=thread` 才出现），疑似 deallocate 指针偏移处理问题，
**与 deque 缺陷可能同源**，建议 container 任务一并排查。

### 3.3 gcc-11 32 位（BLOCKED，非项目缺陷）

环境仅安装 gcc-15 的 32 位 multilib：
- `/usr/lib/gcc/x86_64-linux-gnu/11/32/` 不存在（`libgcc-11-dev` 仅 amd64）；
- `/usr/include/c++/11/x86_64-linux-gnu/32/bits/c++config.h` 不存在；
- `g++-11 -m32` 最小链接即失败（`找不到 -lstdc++/-lgcc`）。

解决：安装 `gcc-11-multilib g++-11-multilib libc6-dev-i386`（需 root）或在 6 平台矩阵中以
「N/A（环境缺 multilib）」显式登记；本机其它配置不受影响。

### 3.4 clang22 32 位（BLOCKED-by-L-14）

clang `-m32` 下 8 字节原子降级为 `__atomic_compare_exchange` 库调用，CMake 未链接 libatomic
（lead L-14，task-55）。本轮 4 配置（o0/o1/o2/o3）均在 `atomic_arithmetic_test` /
`atomic_backend_default_test` 链接期失败，构建告警 10~13 条（全部为该链接失败前的既有告警）。
修复（task-55）后用同一命令重跑即可。

### 3.5 已知告警（非本轮回归）

- gcc11 64 位 48 条 = `smart_ptr` 14（L-6）+ `type_traits.hpp` 11（L-4，分支已修）+ `variadic` 6
  （L-8，分支已修）+ `algorithm` 6（L-7）+ `iterator.hpp`/测试 10（L-5）+ `container` 1（L-9）。
  其中 type_traits/variadic 修复分支未合并 main，合并后预计降至 ~31 条。
- gcc15 全配置 0 告警；clang22 64 位 0 告警。

## 4. 结论

1. **本机矩阵（main HEAD）核心语义面全绿**：gcc15 64 位全档、clang22 全部 64 位配置
   335/335 且 0 告警；gcc11 64 位 335/335（48 条已知存量告警）；FORTIFY 335/335。
2. **5 个 FAIL 全部落在已登记 infra 项**：L-12（32 位安装导出守卫，1 个）+ L-14（clang -m32
   libatomic，4 个），均 task-55 修复范围，非库语义缺陷。
3. **sanitizer 揭示 2 条新问题 + 1 条基础设施缺口**，已上报 lead：
   - **真实 UB**：`include/cxx14/container/deque.hpp:1291` 指针元素 map 未对齐写入
     （ASan+UBSan，3+ 用例；与 TSan `allocator.hpp:230 -Wfree-nonheap-object` 可能同源）→
     建议派 container 修复任务。
   - **真实数据竞争**：`tests/unit/concurrency/coverage_fill_test.cpp:747`（`WaitReadyWhileWaiting`）→
     建议派 concurrency 任务判定测试/库责任。
   - **测试假设**：container 3 个用例以不可实现巨分配测 `bad_alloc`，ASan/TSan 下不可用；
     建议 container 测试 owner 改用注入式 allocator，或在 sanitizer 矩阵中显式登记并打印原因。
   - **基础设施**：sanitizer 构建下 `install_export_guard` 消费者未继承 sanitizer 旗标（1+1 项）、
     gtest 与测试插桩不一致（`alloc_dealloc_mismatch`）→ task-55。
4. **gcc-11 32 位无法执行**：环境缺 multilib（非项目缺陷，见 §3.3）。
5. 本报告所有失败均**未放行**：失败项保持红，已在结果文件与本文档归因；无 allowlist。
