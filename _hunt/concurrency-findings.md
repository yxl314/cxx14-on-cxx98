# M-concurrency 缺陷狩猎报告（task-22）

- 模块：`concurrency`（`include/cxx14/concurrency/`、`include/cxx14/detail/concurrency/`、`include/cxx14/detail/platform/os/{posix,win32}/`、`tests/unit/concurrency/`、`tests/integration/phase2/*concurrency*`）
- 狩猎分支：`hunt/concurrency`（worktree `/home/wpx/桌面/tmp/main-project/_wt/fix-version-concurrency`，基线 `d67d7f1`，已 merge main）
- 只读代码；本报告 + `_hunt/concurrency/` 探针为产出，未修改库/测试源码。
- 结论：**未发现库级 P0（死锁/数据竞争/崩溃）或 P1 库缺陷**；发现 **1 条 P1 构建/矩阵缺陷（旧编译器 oracle 跳过探测缺口）**、**3 条测试资产缺陷**（其中 1 条 TSan 数据竞争、1 条 ASan alloc-dealloc-mismatch、1 条旧 GCC 告警）、**3 条 P3 文档/平台风险**。

## 1. 缺陷清单

### F-1 [P1][构建/矩阵] 旧编译器（无 C++14 参考侧）oracle 测试跳过探测缺口 → 3 个 concurrency TU 链接失败

- 事实：`centos6`（gcc 4.4.7 / clang 3.4，无 `-std=c++14`）上构建 concurrency 测试目标时：
  ```
  concurrency_enums_test.cpp:(.text+0x242): undefined reference to `cxx14_oracle_enums_cases'
  concurrency_enums_test.cpp:(.text+0x24a): undefined reference to `cxx14_oracle_enums_count'
  concurrency_lock_test.cpp:(.text+0x7d2): undefined reference to `cxx14_oracle_lock_cases'
  ...
  make[1]: *** [tests/cxx14_test_unit_concurrency_concurrency_enums_test] Error 2
  ```
- 根因：`tests/CMakeLists.txt:244-246` 的「无 C++14 参考侧 → SKIP oracle 用例」探测正则只匹配
  `*_std_cases(` 与 `*_std_<symbol>(`；但这 3 个 TU 引用的是 **C-API 前缀 `cxx14_oracle_<name>_(cases|count)`**
  （`tests/unit/concurrency/oracle/*_cases.hpp`），不匹配 → 未 SKIP，而参考侧 `_oracle_lib` 未生成 → 链接期悬空 extern。
- 影响面：全库共 4 个 TU 使用该命名（3 × concurrency + `tests/unit/cxx14/oracle_smoke_test.cpp`），在 gcc4.4.7 / clang3.4 等无 C++14 平台矩阵上均无法链接；concurrency 矩阵在 centos6 上必然失败。
- 建议（归 task-23/矩阵修复）：把跳过探测正则扩为 `_std_cases[ \t]*\(|_std_[A-Za-z0-9_]+[ \t]*\(|cxx14_oracle_[A-Za-z0-9_]+[ \t]*\(`（或在无 C++14 时对这些 TU 统一登记 SKIP）；不得用 allowlist。
  **修复状态**：lead 已在 main `eba7b96` 把 oracle SKIP 探测通用化覆盖 `cxx14_oracle_*`，本 findings 在
  merge 前基线（d67d7f1）上观察到此缺陷；merge 后需在 centos6 gcc4.4.7/clang3.4 复验转绿（task-23 处理）。
- 证据：`_hunt/concurrency/results/concurrency-centos6-gcc447.txt` 与远端 `~/cxx14-hunt/concurrency-centos6-gcc447/build.log`（本机留存摘要见 `_hunt/concurrency/logs/remote-centos6-summary.txt`）。

### F-2 [P2][测试资产] `coverage_fill_test.cpp` 用 `volatile` 跨线程闩锁 → TSan data race

- 事实：TSan 全量 concurrency 测试集（30 个 ctest 用例）**29/30 PASS，1 FAIL**：
  ```
  WARNING: ThreadSanitizer: data race (pid=6407)
    Write of size 4 ... by main thread:
      #0 CoverageFill_WaitReadyWhileWaiting_Test::TestBody()
         tests/unit/concurrency/coverage_fill_test.cpp:747
    Previous read of size 4 ... by thread T241:
      #0 ReadyWhileWaitingSetter::operator()()
         tests/unit/concurrency/coverage_fill_test.cpp:731
  SUMMARY: ThreadSanitizer: data race ... CoverageFill_WaitReadyWhileWaiting_Test::TestBody()
  ```
- 根因：`ReadyWhileWaitingSetter` 用 `volatile int *go` 做「主线程置 1 / 工作线程自旋等 1」的跨线程闩锁
  （`coverage_fill_test.cpp:728,732,744,762`）。`volatile` 只约束本线程可见性，**不是 C++ 内存模型的同步原语**，
  无 happens-before 边；TSan 判定 data race。同文件还有 `for (volatile int i...)` 的忙等延时（本身无害，
  但与同型 `volatile` 闩锁相邻，容易被模仿）。
- 建议（归 task-23）：改用 `cxx14::atomic<int>` / `mutex+condition_variable` 闩锁（或 reuse `concurrency_test_helpers.hpp`
  中已有同步设施）；保持「先入等待再置 ready」的覆盖语义。
- 证据：`_hunt/concurrency/logs/tsan-ctest.log`（TSan 全 concurrency 套件）。

### F-3 [P2][测试资产] `coverage_alloc_fail_test.cpp` 覆写全局 `operator new`（malloc）但未覆写 `operator delete` → ASan alloc-dealloc-mismatch

- 事实：ASan+UBSan 全量 concurrency 测试集（工作区内应用 `ASAN_OPTIONS=verify_asan_link_order=0` 绕过沙箱运行时限制后）
  **29/30 PASS，1 FAIL**：
  ```
  ERROR: AddressSanitizer: alloc-dealloc-mismatch (malloc vs operator delete)
    #0 operator delete(void*) ... asan_new_delete.cpp
    #1 std::__new_allocator<char>::deallocate ...
    #6 testing::internal::MakeAndRegisterTestInfo ... gtest.cc:2597
  allocated by thread T0 here:
    #1 operator new(unsigned long) tests/unit/concurrency/coverage_alloc_fail_test.cpp:72  → std::malloc
  ```
- 根因：该 TU 为注入 bad_alloc 覆写了全局 `operator new`/`operator new[]`（内部 `std::malloc`）与
  `operator delete[]`，但**未提供配对的 `operator delete(void*)`**；gtest 静态注册期的 `new/delete`
  走「自定义 malloc 分配 + 默认 operator delete 释放」，ASan 判配型不匹配（跨分配器释放，属未定义/不可移植行为）。
- 建议（归 task-23）：补 `void operator delete(void *p) throw() { std::free(p); }`（与 `new[]/delete[]` 对称），
  保留计数/注入逻辑；ASan 配置中不要永久关闭 `alloc_dealloc_mismatch`（这是测试 bug 不是工具噪音）。
- 证据：`_hunt/concurrency/logs/asan-ctest2.log`。

### F-4 [P3][测试资产/可移植性] g++ 5.4 对 `#pragma GCC diagnostic ignored "-Wmismatched-new-delete"` 报 -Wpragmas

- 事实：ubuntu16 / g++5.4 构建 concurrency 目标时出现 1 条 warning（与「0 warning」矩阵目标冲突）：
  ```
  tests/unit/concurrency/coverage_alloc_fail_test.cpp:64:33: warning:
    unknown option after '#pragma GCC diagnostic' kind [-Wpragmas]
  ```
- 根因：这些 `#pragma GCC diagnostic` 选项在旧 GCC 上不受支持（`-Wmismatched-new-delete` 是 GCC 11+；
  g++4.4.7 连 `-Wnonnull` 的 diagnostic pragma 也报「expected [error|warning|ignored]」），且缺版本门控：
  - `coverage_alloc_fail_test.cpp:60-64,94`（`-Wmismatched-new-delete` push/pop）；
  - `coverage_fill_test.cpp:954-958,1005-1008`（`-Wnonnull` push/pop）。
- 影响：ubuntu16/g++5.4 1 条 warning（warns=1）；centos6/g++4.4.7 **5 条 warning**（warns=5），
  均与 concurrency 矩阵「0 warning」目标冲突。
- 建议：`#if defined(__GNUC__) && (__GNUC__ >= 11)`（-Wmismatched-new-delete）/ 对 `-Wnonnull` 按实际支持
  版本门控，或统一用 `__has_warning` 风格检测；不得关闭全局告警。
- 证据：`_hunt/concurrency/results/concurrency-ubuntu16-gcc54.txt`（warns=1）、
  `_hunt/concurrency/results/concurrency-centos6-gcc447.txt`（warns=5）与远端 build.log:186-188,234-235。

### F-5 [P3][文档] `condition_variable_any::_Unlock` 注释与实现不一致

- 事实：`include/cxx14/concurrency/condition_variable.hpp:481-486` 注释称「统一用 catch(...) 保护，
  失败时吞掉异常」；实现（同文件 `:487-497`）实际为：
  ```
  if (::std::uncaught_exception()) { try { lock(); } catch (...) {} } else lock();
  ```
  即**仅异常展开路径吞异常**，正常返回路径 `lock()` 失败会向外传播。
- 评价：实现符合 C++14 [thread.condition.condvarany]（lock() 抛出的异常应传播；GCC 仅为避免
  forced_unwind 时 terminate 而在展开路径吞掉），**不是语义缺陷**；但注释与代码不符，且与 libstdc++
  「总是 catch(...)」存在可观测差异，应在注释/`docs/cxx14差分-04` 登记为 B 边界差异。
- 建议：修正注释或登记到兼容说明（归文档/契约同步，不阻塞）。

### F-6 [P3][平台风险/静态复核] Win32 自实现 rwlock 的 writer-preference 与 try 路径

- 事实（静态复核 `include/cxx14/detail/platform/os/win32/gthread.hpp:783-960`）：Win32 无 `pthread_rwlock_*`，
  用 `CRITICAL_SECTION + CONDITION_VARIABLE + readers/writer/waiting_writers` 自实现。`wrlock` 维护
  `_M_waiting_writers` 并在 `rdlock` 中据此阻塞新读者（写者优先，文档化），但 `trywrlock`
  （`:859-868`）不检查 `_M_waiting_writers`、也不递增/递减该计数，后到的 `try_lock` 可「插队」已等待的
  writer，`unlock` 后 `WakeAll` 再竞争可能让已等待 writer 长期拿不到锁。
- 评价：标准不要求 `try_lock` 公平性（与 pthread 默认实现一致），**不构成规范缺陷**；但与头注释宣称的
  「写者优先」在小概率窗口不一致，且 Win32 路径无法在本机执行验证。归类为「P3 静态复核风险」，
  建议在 win11 矩阵上用「持续 trywrlock + 等待写者」压力探针验证（见 §5 遗留项）。
- 另：`__gthread_rwlock_init`/`__gthread_recursive_mutex_init_function` 的 Init 失败在 Win32 是 SEH
  异常（`STATUS_NO_MEMORY`）而非返回 ENOMEM，`shared_timed_mutex` 构造的 system_error 错误面与
  pthread 平台不同（P3 平台差异，已在头注释声明）。

### F-7 [P3][文档] `cv_status`/`launch` 隐式转换溢出既有文档口径（复核，非新缺陷）

- 复核 `docs/test-contract/concurrency.md` #13/#22 与头注释：`cv_status`、`launch` 用 struct+enum
  模拟 scoped enum，允许 `int` 隐式转换（B 类已文档化）；本波不再重复登记，仅确认文档与实现一致。

### F-8 [P3][平台告警] clang 3.4 对 `arch/cache_line.hpp` 常量逻辑或报 18 warnings（0 warning 矩阵冲突）

- 事实：centos6 / clang 3.4.2 构建 concurrency 测试目标时 `build.log` 出现 18 条：
  ```
  include/cxx14/detail/platform/arch/cache_line.hpp:62:29: warning:
    use of logical '||' with constant operand [-Wconstant-logical-operand]
  （同型：:68/:74/:76/:79/:85，均为 CXX14_ARCH_* 归一化宏参与的 enum 初始化）
  ```
- 根因：`cache_line.hpp:58-85` 的 enum 初值用它 `(CXX14_ARCH_X86 || CXX14_ARCH_X86_64 || ...) ? 64 : ...`；
  clang 3.4 的 `-Wconstant-logical-operand`（默认在 `-Wall`？实测 -Wextra 下触发）把常量逻辑或按可疑写法告警。
  该头被 concurrency 传递包含（platform.hpp），故 concurrency 目标无法满足 clang3.4「0 warning」。
- 建议：把常量逻辑或改为 `(CXX14_ARCH_X86 != 0) || (CXX14_ARCH_X86_64 != 0)` 或等价的位/三元表达，
  保持归一化宏语义不变；这属平台/arch 头（矩阵任务/平台 owner），不阻塞 concurrency 语义。
- 证据：`_hunt/concurrency/results/concurrency-centos6-clang34.txt`（warns=18）与远端 `build.log`。

## 2. 「已复核无缺陷」矩阵（动态证据）

### 2.1 本地多配置（worktree，-j2；concurrency 相关 ctest 30 用例）

| 配置 | 命令要点 | 结果 |
|---|---|---|
| TSan | `-fsanitize=thread -O1 -g`，全量构建 concurrency 目标 | **29/30 PASS**；唯一 FAIL = F-2（测试资产 race），**0 条库代码 race 报告** |
| ASan+UBSan | `-fsanitize=address,undefined -O1` | **29/30 PASS**；唯一 FAIL = F-3（测试资产 mismatch），**0 条库代码越界/UAF/UB** |
| 32 位 `-m32` | `-m32 -O2 -g`，整个 concurrency 测试集 | **30/30 PASS**；8 字节 `atomic<int64>` 1e6 计数无撕裂；`pthread_mutex_t/cond/rwlock` offsetof 对齐正常（32 位偏移 4/28/124） |
| O3 + `-Werror` | `-O3 -Werror`，整个 concurrency 测试集 | **30/30 PASS，0 warning** |
| 基线 Release | 默认 `-Wall -Wextra -pedantic` | 30/30 PASS（TSan/32/O3 之外的常规口径） |
| 本机编译器矩阵 | g++ 15.2 / 11.4 / 14 / 5.4 / 4.4.7，clang++ 22/21/18/17 | 探针 p1/p4/p6 全部**编译 + 运行 PASS**（`-std=c++98 -O2 -Wall -Wextra -pedantic -Werror`） |

### 2.2 自研探针（`_hunt/concurrency/probes/`，独立 main + CHECK 断言，不依赖 gtest）

| 探针 | 覆盖 | 结果 |
|---|---|---|
| `p1_cv.cpp` | 4 生产者×4 消费者 **1e6 notify_one/wait**；notify-before-wait 不可消费；notify_all 唤醒 | 5/5 PASS；TSan/ASan/UBSan/-m32 同 PASS |
| `p2_future.cpp` | broken_promise 10 万次、set 后析构、async 异常传播 200 次、async future 立即析构（join 语义）、deferred、packaged_task 错误路径、shared_future 并发 get 20 万 | 16/16 PASS；TSan/ASan/UBSan/-m32 同 PASS |
| `p3_thread.cpp` | joinable/join 二次/自 join（resource_deadlock_would_occur）/detach 二次/tag 移动/get_id/1000 线程/64 线程 id 唯一性/sleep_for 精度 | 16/16 PASS（自 join 在 TSan 下跳过：libtsan 对 pthread_join(self) 拦截器内部断言限制，非库缺陷）；TSan/ASan/-m32 同 PASS |
| `p4_sync.cpp` | mutex 1e6 竞争、recursive 1000 层、try_lock 失败、timed_mutex 超时精度、shared_timed_mutex 读写互斥+超时、双向 `lock()` 10 万次、call_once 异常重试/并发一次、unique_lock 语义、condition_variable_any | 1026/1026 PASS；TSan/ASan/UBSan/-m32 同 PASS |
| `p5_platform.cpp` | 同步原语 alignof/offsetof（32/64 位）、`atomic<int64>` 8 字节原子性、`notify_all_at_thread_exit` 退出阶段通知+持锁到退出、cv 超时精度/过去/零/负超时、system_clock/steady_clock wait_until | 20/20 PASS（64 位与 -m32）；TSan/ASan/UBSan 同 PASS |
| `p6_future2.cpp` | future wait_for 负/零/过去、长等待被提前置值、跨线程 promise 析构 broken_promise、moved-from promise、future 先销毁、deferred shared_future 两线程 get 恰好一次、async share、packaged_task 跨线程+reset | 20/20 PASS；TSan/ASan/UBSan 同 PASS |

> 探针修正说明：初版 3 个探针自身有误（消费者需求 > 生产者供给导致挂起、`result_type` 缺失、
> `cv_status` 限定位、自 join 探针与库对象并发写），均定位为探针 bug 并修正后 PASS；**未作为库缺陷上报**。
> 只列经复核的真实缺陷（F-1..F-4），避免假阳性。

### 2.3 平台矩阵（concurrency 测试；`_hunt/concurrency/run-remote.sh`/`run-win11.sh`）

| 平台 | 工具链 | 结果 |
|---|---|---|
| localhost | g++ 15.2 / clang++ 22.1 | 30/30 PASS × TSan/ASan/32/O3 配置 |
| ubuntu22 | g++ 11.4 / clang++ 14 | 见 §5（远端过载，结果待补） |
| ubuntu16 | g++ 5.4.0 / clang 3.8 | **30/30 PASS（warns=1，F-4）** |
| centos6 | g++ 4.4.7 | **27/30 PASS**；3 Not Run = 3 个 oracle TU（F-1，修复在 main `eba7b96`）；**warns=5 = F-4** |
| centos6 | clang 3.4.2 | **27/30 PASS**；3 Not Run 同上；**18 warnings = F-8**（arch/cache_line.hpp） |
| macos | Apple clang 17 | 见 §5（远端负载，矩阵重跑中/待补） |
| win11 | MSVC 14.51 x64 + Ninja | **30/30 PASS**（Release/x64，`/utf-8`；首轮失败为矩阵脚本 bug：`; echo` 被当 Ninja target，非库缺陷） |

## 3. 数据竞争/死锁重点复核结论

1. **condition_variable 丢失唤醒**：p1 A（1e6 notify/wait：消费计数=生产计数）、p1 B（notify 先于 wait 不可被
   “消费”，谓词假必须等满超时）、p1 C（notify_all 唤醒全部）PASS；4 组配置 + 6 探针 TSan 0 库代码 race。
2. **future 共享状态生命周期**：p2 D（async future 立即析构阻塞到任务完成，std 语义）、p2 F/G、p6 C/E
   （promise 析构 broken_promise、future 先销毁后 set_value、moved-from promise 不误 break）PASS；
   ASan 0 UAF/双重释放。
3. **thread joinable 语义**：p3 A-E（join 二次 invalid_argument、detach 二次、自 join
   resource_deadlock_would_occur、tag 移动源非 joinable、get_id 一致）PASS。
4. **shared_mutex 公平性/超时**：p4 F（读 15 万/写 4 万正确）、G（写持锁时 try_lock_for/try_lock_shared_for
   均超时，40ms）PASS；B 边界「读写优先级由平台 rwlock 决定」与头注释一致；Win32 自实现静态风险见 F-6。
5. **call_once**：p4 I（首次抛异常→回滚重试、6 线程 6000 次调用 executed==1）PASS；once_flag 拷贝已私有声明
   （BUG-TW-CONCURRENCY-001 已修复，复核确认）。
6. **32 位**：`sizeof(void*)/long==4`；同步原语对齐 4/8 字节；atomic<int64> 1e6 无撕裂；全部探针/测试在
   `-m32` 下 PASS。
7. **平台原语**：POSIX（pthread_cond_timedwait/rwlock timed/mutex timedlock、macOS 轮询回退）静态复核
   与 Linux 实测 PASS；Windows SRW/CONDITION_VARIABLE 路径静态复核见 F-6（本地无 MSVC，靠 win11 矩阵）。

## 4. 证据路径

- 本文件：`_hunt/concurrency-findings.md`（本分支提交）
- 探针源码：`_hunt/concurrency/probes/{check.h,p1_cv,p2_future,p3_thread,p4_sync,p5_platform,p6_future2}.cpp`
- 复现脚本：`_hunt/concurrency/{run-local.sh,run-remote.sh,run-win11.sh,remote-build.sh}`
- 本地日志（**不入库**：仓库根 `.gitignore` 的 `*.log` 规则；原始件在工作树
  `_hunt/concurrency/logs/`，同一份副本在仓库外 `/home/wpx/桌面/tmp/main-project/_hunt/concurrency-builds/logs/`）：
  `tsan-ctest.log`、`asan-ctest2.log`、`32-ctest.log`、`o3-ctest.log`、各探针 `*_tsan/_asan.log`。
- 远端/win11 结果：`_hunt/concurrency/results/*.txt`
- 实验构建/大日志（不入库）：`/home/wpx/桌面/tmp/main-project/_hunt/concurrency-builds/`

## 5. 遗留项与后续（交 task-23 / 矩阵任务）

1. **F-1 修复**：扩展 oracle 跳过探测正则覆盖 `cxx14_oracle_*` 命名（4 个 TU：3 concurrency + cxx14 oracle_smoke），
   修复后 centos6 gcc4.4.7/clang3.4 矩阵重跑（当前 27 项先跑，3 项记为已知链路缺陷）。
2. **F-2/F-3/F-4 修复**：均属 tests 资产，task-23 修复后需 TSan/ASan 全量 concurrency 套件 30/30 且 0 warning
   （含 g++5.4）。
3. **macos/ubuntu22 结果补齐**：macos（Apple clang17）与 ubuntu22（g++11）矩阵在本次狩猎窗口内
   因远端负载/传输耗时未收齐，落盘后追加到本文件 §2.3（不改结论）；win11 首轮失败是矩阵脚本把
   `; echo` 当 Ninja target（无 build 产物），已修复，重跑 **30/30 PASS**，非库缺陷。
4. **Win32 rwlock 压力验证**（F-6 建议）：win11 上增加「持续 trywrlock 插队 + 等待写者」压力探针，
   验证写者优先窗口；另验证 `shared_timed_mutex` 在 SRW 自实现下的 timed 轮询精度。

## 6. 修复状态（task-23）

| 编号 | 修复 | 文件 | 验证 |
|---|---|---|---|
| F-1 | main 已把 oracle SKIP 通用化：无 C++14 参考侧时**整测试不注册**（不再依赖文本扫描），`cxx14_oracle_*` 命名同样覆盖 | `tests/CMakeLists.txt`（merge main） | centos6 g++4.4.7/clang3.4 矩阵复验（见 task-23 报告） |
| F-2 | 跨线程闩锁 `volatile int*` → `Latch`（mutex+condition_variable），本地延时自旋保留但不再共享变量 | `tests/unit/concurrency/coverage_fill_test.cpp` | TSan concurrency 全量 0 race（task-23 本地矩阵） |
| F-3 | 补配对全局 `operator delete(void*)`（`std::free`） | `tests/unit/concurrency/coverage_alloc_fail_test.cpp` | ASan+UBSan concurrency 全量 0 error |
| F-4 | `#pragma GCC diagnostic` 按 `__GNUC__ >= 11` 门控（`-Wmismatched-new-delete` / `-Wnonnull`），旧 GCC 不展开 | 同上两个测试文件 | g++4.4.7/5.4 构建 0 warning |
| F-5 | `condition_variable_any::_Unlock` 注释改为「展开路径吞异常 / 正常路径传播」的准确描述 | `include/cxx14/concurrency/condition_variable.hpp` | 文档复核 |
| F-8 | `cache_line.hpp` 常量组合 `||` → `|`（整型常量语义等价，消 clang3.4 `-Wconstant-logical-operand` 告警） | `include/cxx14/detail/platform/arch/cache_line.hpp` | clang3.4 构建 0 warning；g++/clang 新版本回归 |
| F-6 | 保留为平台差异登记（Win32 `trywrlock` 不参与写者优先；标准不要求 try 公平性），见 `docs/test-contract/concurrency.md` §7 | 文档 | win11 矩阵 30/30 |

### 6.1 修复后验证（task-23）

| 验证项 | 结果 |
|---|---|
| 本地全量 | 构建 353 TU 0 warning；ctest **335/335 PASS**；`run_all` **14/14 PASS（违规 0）** |
| 本地 TSan（concurrency 全量） | **30/30 PASS，0 race 报告**（修复前 29/30 = F-2） |
| 本地 ASan+UBSan（concurrency 全量） | **30/30 PASS，0 报告**（修复前 29/30 = F-3） |
| 本地 32 位 `-m32` | 30/30 PASS，0 warning |
| 本地 O3 `-Werror` | 30/30 PASS，0 warning |
| ubuntu16 g++5.4 / clang3.8 | 30/30 PASS，**warns=0**（修复前 g++5.4 warns=1） |
| centos6 g++4.4.7 / clang3.4 | **27/27 PASS，warns=0**（3 个无 C++14 oracle 用例正确 SKIP；修复前 clang3.4 warns=18） |
| win11 MSVC 14.51 x64 | 30/30 PASS（Ninja/Release） |
| ubuntu22 g++11 / clang14 | 与其它队友矩阵任务抢 host 导致重复 label 并发 rm -rf 失败，重跑（见 task-23 报告） |
| macos Apple clang17 | 远端多轮 banner 超时，重跑（见 task-23 报告） |
