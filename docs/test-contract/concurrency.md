# concurrency 模块测试契约（`<cxx14/concurrency/concurrency.hpp>`）

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `concurrency`（聚合头 `#include <cxx14/concurrency/concurrency.hpp>`） |
| 公开头文件 | `include/cxx14/concurrency/concurrency.hpp`（54 行）、`include/cxx14/concurrency/condition_variable.hpp`（550 行）、`include/cxx14/concurrency/future.hpp`（4926 行）、`include/cxx14/concurrency/mutex.hpp`（1582 行）、`include/cxx14/concurrency/shared_mutex.hpp`（475 行）、`include/cxx14/concurrency/thread.hpp`（695 行）；共 **6** 个公开头（排除 `detail/`；合计 8282 行）；模块私有 detail 新增 `detail/allocator_include.hpp`（19 行，allocator/uses_allocator 设施唯一转发点） |
| 标准依据 | [thread.thread.class]/[thread.thread.id]/[thread.thread.this]/[thread.hash]（30.3）、[thread.mutex]/[thread.lock]/[thread.once]/[thread.condition]（30.4/30.5）、[futures]/[futures.state]/[futures.errors]/[futures.unique_future]/[futures.shared_future]/[futures.promise]/[futures.task]/[futures.async]（30.6）、[thread.sharedmutex]/[thread.lock.shared]（30.4.1.3/30.4.3.1） |
| 参考 | **oracle 统一口径：本地 GCC 6.4 参考源码（`third_party/gcc-6.4/include/c++/6/`）是唯一统一基准**；宿主 `::std` 仅作标准强制可观察语义（返回类型、标准类型关系等）的补充对照，不是基准（不作枚举数值/实现定义表示 oracle）。GCC 6.4 libstdc++ C++14 分支：`<thread>/<mutex>/<condition_variable>/<future>/<shared_mutex>/bits/std_mutex.h`；载体数值出处：`future_errc`=`future:65-71`、`launch`=`future:127-152`、`future_status`=`future:164-169`、`cv_status`=`condition_variable:62` |
| 测试目录 | `tests/unit/concurrency/`（19 个 TU / 224 个 TEST）；`tests/regression/concurrency/`（3 个 TU / 11 个 TEST）；`tests/cxx14/concurrency/`（7 个 TU / 46 个 TEST；1.1.10 新增 `concurrency_cxx14_type_member_attr_test.cpp` 1 TU / 5 TEST）；`tests/negative/concurrency/`（**27** 条负向用例；1.1.11 删除 7 条并重编号，1.1.10 新增 #31–#34 现为 #24–#27）；跨模块断言见 `tests/integration/` |
| 契约维护 | 本轮测试重写同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`） |
| 完成状态 | **1.1.8 标准属性 / 对齐 / TLS 审查（task-190，worker w118b-7）已完成，报告见 `docs/验证/1.1.8/concurrency.md`；1.1.7 virtual / override / final 复核（task-165）已完成，报告见 `docs/验证/1.1.7/concurrency.md`；1.1.6 constexpr / auto / 返回类型交付（task-119 + task-130 B #31 收口 + task-159 GCC 6.4 唯一基准口径同步，报告见 `docs/验证/1.1.6/concurrency.md`）**：契约 1.1.11 前 39 行（A 18 / B 18 / C 3 / D 0；1.0.8 新增 #30 成员 swap 扩展 = B；1.1.6 新增 #31 C++14 constexpr 子集与平台/标准边界 = B，已随 task-130 收口 `mutex()`/`once_flag()` C++14 constexpr；1.1.8 新增 #32 `[[noreturn]]` 抛出助手 = A、#33 结果存储对齐/`reset()` 保分配器 = A、#34 `aligned_storage` 256 桶边界 = B、#35 TLS 公开面不提供 = C；1.1.10 新增 #36 递归/定时/共享互斥量平凡性 = B、#37 `once_flag` 布局 = B、#38 四枚举载体类型属性 = B、#39 tag 派生移动 traits = B）；`tests/unit/concurrency/` 19 个 TU / 224 TEST；`tests/regression/concurrency/` 3 个 TU / 11 TEST；`tests/cxx14/concurrency/` 7 个 TU / 46 TEST；负向 34 条；**1.1.9 声明与链接审查（task-219，worker w118b-3）：§15 已交付（枚举载体值初始化 0 / 去默认实参 = P0；`execute_native_thread_routine` 由 `static` 改 `inline` 弱符号 = P0；hidden friend 限定名负向 2 条 + `launch` 隐式 int 负向 1 条；2-TU 跨 TU 线程启动/join 测试；新增 cxx14 1 TU / 3 TEST、负向 3 条 #28–#30）**；**1.1.10 类型/成员/模板属性审查（task-239，worker w118b-3）：§16 已交付（锁标签 `explicit ... = default` + 常量 `const` = P0-1，GCC 6.4 `bits/std_mutex.h:132-148` 同形；`__mutex_base`/`mutex`/`once_flag` 拷贝构造/赋值改 `= delete` = P0-2，GCC 6.4 `std_mutex.h:97-98`/`mutex:570-572` 同形；递归/定时/共享互斥量平凡性、`once_flag` 布局、四枚举载体类型属性、tag 派生移动 traits 登记 B #36–#39；`~` 返回类型纠错（返回 `launch`）；新增 cxx14 1 TU / 5 TEST、负向 4 条 #31–#34；报告 `docs/验证/1.1.10/concurrency.md`）**；**1.1.8 标准属性 / 对齐 / TLS 审查（task-190）：§14 已交付（`__throw_future_error` 补 `CXX14_NORETURN`、`_Result` 改 `aligned_buffer` + `_M_reset` 保留分配器、i386 ABI 实测、TLS 载体审计；新增 cxx14 1 TU / 9 TEST、负向 1 条 #27）**；**1.1.7 virtual / override / final 复核（task-165）：§13 已交付（override 41 站点 / final 11 站点补标，公开多态面/虚析构/访问控制审计，1.1.6 B#31 边界保持；新增 cxx14 5 TEST + C++98 5 TEST）**；**1.1.9 声明与链接审查（task-219，worker w118b-3）：§15 已交付（枚举载体零值初始化 + `execute_native_thread_routine` static→inline；新增 cxx14 1 TU / 3 TEST、负向 3 条 #28–#30；报告 `docs/验证/1.1.9/concurrency.md`）**；**1.1.11 负向测试修订（task-261，worker w118b-3）：§17 已交付（34→27 条：删除 7 条 = 释放条目 5 条 原 #10/#11/#12/#28/#29 + 实现细节 2 条 原 #20/#21；保留 27 条 = N1 22 + N2 5 + N3 0；行 #4/#23 改 R 释放待 1.1.12 实现、新增 #40 `thread::id` 命名空间作用域非成员 R；契约 40 行 A18/B18/C1/D0/R3；契约行/负向/§14–§16 旧编号同步；不改库源码、不改共享 `cxx14.md`）**；契约对账 `python3 tools/check_contract_refs.py --repo . --module concurrency`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module concurrency --gate` 输出为准 |

**A/B/C/D 计数**：A 类 18 行、B 18 行、C 类 1 行（#35 TLS 公开面不提供）、D 类 0 行、**R 类 3 行**（1.1.11 复核释放、P0 待 1.1.12 实现：#4、#23、#40；共 40 行；1.1.11 前为 39 行 A18/B18/C3/D0）。

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已测）；C = C++98 不可诚实模拟；D = 标准已废弃/不提供；R = 1.1.11 负向修订复核为「本应支持（C++14 标准要求）但现行实现未提供/实现细节偏差」，转释放条目、P0 待 1.1.12 实现（不计 A/B/C/D）。
> 用例文件均在 `tests/unit/concurrency/`；负向在 `tests/negative/concurrency/`。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求/边界 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|
| 1 | `thread`：默认/可调用+0..7 元构造、`tag<thread>` 移动构造/赋值、`swap`、`join`、`detach`、`joinable`、`get_id`、`native_handle`、`hardware_concurrency` | A | [thread.thread.class] 30.3.1 | joinable 后析构/移动赋值 → terminate（death test）；join/detach 后 joinable=false | `unit/concurrency/thread_invoke_test.cpp:TEST(ThreadInvoke, FreeFunctionPointerForms)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadInvoke, FunctorForm)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadInvoke, ReferenceWrapperForm)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadInvoke, BindResultForm)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadInvoke, MemberFunctionPointerForms)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadInvoke, MemberDataPointerForms)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadInvoke, MoveOnlyCallableZeroArg)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadInvoke, MoveOnlyCallableWithOneToEightArgs)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadDiscardResult, NonVoidFunctorsWithoutResultType)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadDiscardResult, NonVoidFreeFunctionPointer)`；`unit/concurrency/thread_invoke_test.cpp:TEST(ThreadDiscardResult, NonVoidMemberFunctionPointer)`；`unit/concurrency/thread_test.cpp:TEST(Thread, DefaultConstructedIsNotJoinable)`；`unit/concurrency/thread_test.cpp:TEST(Thread, ConstructJoinRunsCallable)`；`unit/concurrency/thread_test.cpp:TEST(Thread, CallableWithZeroToSevenArguments)`；`unit/concurrency/thread_test.cpp:TEST(Thread, TagMoveAndSwapTransferOwnership)`；`unit/concurrency/thread_test.cpp:TEST(Thread, DetachMakesNotJoinableButRuns)`；`unit/concurrency/thread_test.cpp:TEST(Thread, JoinDetachOnNonJoinableThrowsSystemError)`；`unit/concurrency/thread_test.cpp:TEST(Thread, NativeHandleDoesNotChangeState)`；`unit/concurrency/thread_test.cpp:TEST(Thread, HardwareConcurrencyIsStableNonNegativeHint)`；`unit/concurrency/thread_test.cpp:TEST(ThreadDeathTest, DestructorTerminatesWhenJoinable)`；`unit/concurrency/thread_test.cpp:TEST(ThreadDeathTest, MoveAssignmentToJoinableTerminates)`；`unit/concurrency/thread_test.cpp:TEST(ThreadDeathTest, UncaughtExceptionInThreadTerminates)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, DurationAliasesFeedThreadSleep)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, FutureWaitForUsesChronoDuration)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, ConditionVariableWaitForTimeoutAndNotification)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, WorkerExceptionPropagatesThroughFuture)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, AtomicCounterAcrossThreads)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, SystemErrorPropagatesAcrossThreadViaPromise)`；`cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(ConcurrencyLinkOdr, ThreadStartFromBothTusJoinAndReturnRealIds)` | `[x]` |
| 2 | `thread::id` + 六个比较 + `hash<thread::id>` | A | [thread.thread.id]/[thread.hash] | 默认 id 可比较；跨线程 id 不等且全序；hash 一致（**限定名 `cxx14::operator==`/`operator<` 不可见：该实现细节 1.1.11 复核改列释放条目 #40，见 §17.2 R-3；公开表达式/ADL 仍可用**） | `unit/concurrency/thread_test.cpp:TEST(Thread, IdOrderingAcrossThreads)`；`unit/concurrency/thread_test.cpp:TEST(Thread, IdHashIsStable)`；`cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(ConcurrencyLinkOdr, ThreadIdPublicComparisonsAndHash)` | `[x]` |
| 3 | `this_thread::{get_id,yield,sleep_for,sleep_until}` | B | [thread.thread.this] | 睡眠/让出依赖平台时钟；`-std=c++98` 下用 chrono API | `unit/concurrency/thread_test.cpp:TEST(Thread, ThisThreadIdAndYield)`；`unit/concurrency/thread_test.cpp:TEST(Thread, SleepForNonPositiveAndPastSleepUntilReturnImmediately)`；`unit/concurrency/thread_test.cpp:TEST(Thread, SleepForAndSleepUntilFutureReturn)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, DurationAliasesFeedThreadSleep)` | `[x]` |
| 4 | `operator<<(ostream&, thread::id)` | **R（1.1.11 释放；P0 待 1.1.12 实现）** | [thread.thread.id]（`operator<<` 为命名空间作用域非成员模板） | 1.1.11 复核：C++14 标准强制 API；旧 C 类理由「避免引入 iostream 依赖/C++98 无流」不成立（`<ostream>`/`<iosfwd>` 为 C++98 设施；GCC 6.4 `thread:109-111,261-270` 以 friend 声明+命名空间定义提供，`<thread>` 不直接含 `<ostream>`）。现状：`thread.hpp:71` 仅注释不提供；1.1.11 删除负向 `neg_thread_id_ostream.cpp` 并转释放条目（§17.2 R-4），不改库源码。1.1.12 需补 `operator<<` 声明/定义+正测（数值输出/往返/宽窄字符模板）并回填 A/B | —（1.1.11 删负向） | `[ ]`（未实现） |
| 5 | `mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`：lock/try_lock/unlock/try_lock_for/try_lock_until/native_handle | A | [thread.mutex.class]/[thread.timedmutex.class] | 递归 mutex 可重入；timed 超时返回 false；**极值截止时刻/超长相对时长按「有效无限等待」处理（`HUNT-R2-D-01` 已修复 `3bc3e80`，见 §7.2）**；错误路径抛 system_error（平台失败分支不可注入） | `unit/concurrency/mutex_test.cpp:TEST(Mutex, LockUnlockTryLockAndNativeHandle)`；`unit/concurrency/mutex_test.cpp:TEST(Mutex, TryLockContendedByOtherThreadFails)`；`unit/concurrency/mutex_test.cpp:TEST(RecursiveMutex, RecursiveLockAndTryLock)`；`unit/concurrency/mutex_test.cpp:TEST(TimedMutex, TryLockForMatrix)`；`unit/concurrency/mutex_test.cpp:TEST(TimedMutex, TryLockUntilMatrix)`；`unit/concurrency/mutex_test.cpp:TEST(RecursiveTimedMutex, RecursiveAndTimedOperations)` | `[x]` |
| 6 | `lock_guard`（ctor/adopt_lock） | A | [thread.lock.guard] | 构造加锁、析构解锁；adopt 不重复加锁 | `unit/concurrency/lock_test.cpp:TEST(LockGuard, LocksOnConstructionUnlocksOnDestruction)`；`unit/concurrency/lock_test.cpp:TEST(LockGuard, AdoptLockDoesNotRelock)` | `[x]` |
| 7 | `unique_lock`：默认/mutex/defer/try_to_lock/adopt/timed 构造、`tag` 移动构造/赋值、lock/try_lock/try_lock_for/try_lock_until/unlock/release/owns_lock/swap/mutex()/安全 bool | A | [thread.lock.unique] 30.4.3 | 误用（重复 lock、未持有 unlock）抛 system_error（code 与 errc 等价比较）；B：安全 bool 替代 explicit operator bool | `unit/concurrency/lock_test.cpp:TEST(UniqueLock, DefaultAndMutexConstructors)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, DeferAndTryToLockConstructors)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, AdoptLockConstructor)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, TimedConstructors)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, TryLockForAndUntilMembers)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, TagMoveConstructionAndAssignment)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, ReleaseDoesNotUnlock)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, SwapAndFreeSwap)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, MisuseThrowsSystemError)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, WorksWithAllMutexFamilies)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, ConditionVariableWaitForTimeoutAndNotification)` | `[x]` |
| 8 | 锁标签 `defer_lock`/`try_to_lock`/`adopt_lock` | A | [thread.lock] | 普通类型对象 | `unit/concurrency/lock_test.cpp:TEST(LockTag, TagsAreValueTypes)` | `[x]` |
| 9 | `lock(...)`/`try_lock(...)` 2..8 元 | A | [thread.lock.algorithm] 30.4.4 | 死锁避免（逆序两线程）；try_lock 返回失败下标且释放已得锁 | `unit/concurrency/lock_test.cpp:TEST(LockAlgorithm, LockTwoToEightMutexes)`；`unit/concurrency/lock_test.cpp:TEST(LockAlgorithm, TryLockTwoToEightSucceeds)`；`unit/concurrency/lock_test.cpp:TEST(LockAlgorithm, TryLockFailureIndexMatrix)`；`unit/concurrency/lock_test.cpp:TEST(LockAlgorithm, LockRetriesUntilAllAcquired)`；`unit/concurrency/lock_test.cpp:TEST(LockAlgorithm, DeadlockAvoidanceOppositeOrder)` | `[x]` |
| 10 | `once_flag` + `call_once` 0..8 元（左值/右值实参重载） | B | [thread.once] 30.4.5 | **回归 BUG-CONCURRENCY-002**：右值实参（字面量）合法；异常回滚可重试；并发只执行一次。**B 边界（已复核收窄）：call_once 的 INVOKE 语义经实测 PMF/PMD 调用已 PASS（`call_once(f, &T::m, &t)` 合法；A-008/call_once 复核更正 stale 描述）；once_flag 拷贝构造/赋值：C++98 档 private 声明、C++14 档 `= delete`（1.1.10 P0-2 收口，std `= delete`），见 BUG-TW-CONCURRENCY-001**；**B 边界（Hunt-R2 F1）：callable 按值拷贝**——左值 callable 的内部状态修改对调用方不可见（std 用 `Callable&&` 转发；C++98 无转发引用，`_Callable&` 重载实测对类左值/函数左值二义性不可行）；右值 callable 不受影响；状态可见性 workaround：`cxx14::ref(obj)`/`cxx14::cref(obj)`。回归：`unit/concurrency/call_once_test.cpp:TEST(CallOnce, CallableCopiedByValueStateNotVisible)`、`TEST(CallOnce, RefWrappedCallableStateVisible)`、`TEST(CallOnce, ExceptionLeavesFlagUnsetAndRetrySucceeds)`** | `unit/concurrency/call_once_test.cpp:TEST(CallOnce, SingleThreadRunsExactlyOnce)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnce, AcceptsZeroToSevenLvalueArguments)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnce, AcceptsRvalueArguments)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnce, ExceptionRollsBackAndAllowsRetry)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnce, ConcurrentCallsRunExactlyOnce)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnce, ConcurrentWaitersStillRunOnce)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnceInvoke, MemberFunctionPointerForms)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnceInvoke, MemberFunctionPointerWithObjectReference)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnceInvoke, MemberDataPointerForm)`；`unit/concurrency/call_once_test.cpp:TEST(CallOnceInvoke, ConcurrentMemberPointerCallsOnce)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, TimeoutHandshakesWithoutSleep)` | `[x]` |
| 11 | `condition_variable`：notify_one/notify_all/wait/wait(pred)/wait_for/wait_until(+pred)/native_handle | A | [thread.condition.condvar] 30.5.1 | 超时返回 `cv_status::timeout`；谓词版无虚假唤醒；wait 期间锁释放/重获；**极值绝对时刻/超长相对时长按「有效无限等待」（`HUNT-R2-D-01` 已修复 `3bc3e80`，见 §7.2）** | `unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitAndNotifyOne)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitPredicateAndNotify)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitForTimesOutWithoutNotify)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitUntilWithArbitraryClockTimesOut)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitForReturnsNoTimeoutWhenNotified)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitUntilReturnsNoTimeoutWhenNotified)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitForPredicateTrueAndFalse)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitUntilPredicateWhenNotified)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, NotifyAllWakesAllWaiters)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, NativeHandleIsNonNull)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, ConditionVariableWaitForTimeoutAndNotification)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, TimeoutHandshakesWithoutSleep)` | `[x]` |
| 12 | `condition_variable_any` 同接口 + 任意 BasicLockable | B | [thread.condition.condvarany] 30.5.2 | 自定义 BasicLockable 模板可实例化；内部 `_Unlock` 异常展开回锁为防御路径；**极值时刻同 `condition_variable`（`HUNT-R2-D-01` 已修复 `3bc3e80`，见 §7.2）** | `unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariableAny, PredicateWaitAndNotify)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariableAny, WorksWithCustomBasicLockable)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariableAny, TimedWaitTimeoutAndPredicate)`；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariableAny, TimedWaitNotified)` | `[x]` |
| 13 | `cv_status`（`no_timeout`/`timeout`） | B | [thread.condition] | struct+enum 模拟 scoped enum，可隐式转 int（文档化差异） | `unit/concurrency/condition_variable_test.cpp:TEST(CvStatus, EnumeratorsDistinctAndIntConvertible)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, TimeoutHandshakesWithoutSleep)`；`cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)` | `[x]` |
| 14 | `notify_all_at_thread_exit(cv, unique_lock<mutex>)` | B | [thread.condition.nonmember] | pthread key 析构器等价实现；真实线程退出时通知（非立即） | `unit/concurrency/condition_variable_test.cpp:TEST(NotifyAllAtThreadExit, WakesWaiterWhenThreadExits)`；`unit/concurrency/condition_variable_test.cpp:TEST(NotifyAllAtThreadExit, MultipleRegistrationsPerThread)` | `[x]` |
| 15 | `future<T>`：默认/tag 移动/get/wait/wait_for/wait_until/valid/share/swap；`future<T&>`、`future<void>` | B | [futures.unique_future] 30.6.6 | get 后 invalid；重复 get/无状态抛 future_error(no_state)；等待超时返回 timeout；**B 边界（1.0.8 收窄）：C++98 无法依赖 return-by-value 的移动构造 → 拷贝构造仍为公开 auto_ptr 风格“转移共享状态”（源变 invalid，头注释文档化；4 行保留 B）；拷贝赋值已于 1.0.8 改为 private 未定义声明封印（与 std `= delete` 同为编译期拒绝 → 升级 A，负向 `neg_future_copy_assign.cpp`），转移改写 tag 赋值 `f = cxx14::move(g)`**；**极值相对时长/绝对时刻：按「有效无限等待」正常阻塞（禁止 int64 溢出导致的 EINVAL 忙等；`HUNT-R2-D-02` 已修复 `3bc3e80`，见 §7.2）** | `unit/concurrency/future_test.cpp:TEST(Future, ValueRoundTripAndInvalidAfterGet)`；`unit/concurrency/future_test.cpp:TEST(Future, DefaultConstructedOperationsThrowNoState)`；`unit/concurrency/future_test.cpp:TEST(Future, SecondGetThrowsNoState)`；`unit/concurrency/future_test.cpp:TEST(Future, WaitForStatusTimeoutThenReady)`；`unit/concurrency/future_test.cpp:TEST(Future, WaitUntilStatusTimeoutThenReady)`；`unit/concurrency/future_test.cpp:TEST(Future, WaitCompletesWhileWaiting)`；`unit/concurrency/future_test.cpp:TEST(Future, WaitReturnsAfterAnotherThreadSetsValue)`；`unit/concurrency/future_test.cpp:TEST(Future, GetRethrowsStoredException)`；`unit/concurrency/future_test.cpp:TEST(Future, ReferenceForm)`；`unit/concurrency/future_test.cpp:TEST(Future, VoidForm)`；`unit/concurrency/future_test.cpp:TEST(Future, ShareTransfersState)`；`unit/concurrency/future_test.cpp:TEST(Future, TagMoveSwapForms)`；`unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)`；`unit/concurrency/future_test.cpp:TEST(Future, ThrowingResultCopyKeepsStateUnready)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, FutureWaitForUsesChronoDuration)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, WorkerExceptionPropagatesThroughFuture)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, MakeExceptionPtrFeedsFutureDirectly)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, TimeoutHandshakesWithoutSleep)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, SystemErrorPropagatesAcrossThreadViaPromise)` | `[x]` |
| 16 | `shared_future<T>`：默认/tag 移动/拷贝、get 多次、wait 族、valid、swap；引用/void 形态 | A | [futures.shared_future] 30.6.7 | 拷贝共享状态；get 可多次；异常每次 get 重抛；**wait 族极值输入同 `future`（`HUNT-R2-D-02` 已修复 `3bc3e80`，见 §7.2）** | `unit/concurrency/async_test.cpp:TEST(Async, ConcurrentGetsOnDeferredSharedFuture)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, FromFutureIsCopyableAndGettableManyTimes)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, DefaultConstructedInvalidSemantics)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, BrokenPromisePropagates)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, CopySharesState)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, ExceptionPropagatesOnEveryGet)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, ReferenceForm)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, VoidForm)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, TagMoveAndSwapForms)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, WaitFamilyStatuses)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, NestedExceptionChainAcrossThreadAndSharedFuture)` | `[x]` |
| 17 | `promise<T>`/`<T&>`/`void`：get_future/set_value(+tag)/set_exception/swap/tag 移动、析构 broken_promise | A | [futures.promise] 30.6.6.4 | get_future 两次抛 future_already_retrieved；重复 set 抛 promise_already_satisfied；未 set 析构 → future::get 抛 broken_promise；set_exception 跨线程重抛原类型；**结果拷贝抛出（`HUNT-R3-B-S2`，R3 边界）**：`set_value(const T&)` 内部拷贝结果对象抛异常时**无效果、shared state 保持未就绪、可重试**（重试成功后 `get()` 正常返回），期间直接 `future::get()` **阻塞等待就绪**（不抛 `future_error`）；与 std GCC15 一致（`[futures.promise]` 对结果拷贝抛出无额外承诺），见 §7.3 | `unit/concurrency/promise_test.cpp:TEST(Promise, ValueRoundTrip)`；`unit/concurrency/promise_test.cpp:TEST(Promise, GetFutureTwiceThrows)`；`unit/concurrency/promise_test.cpp:TEST(Promise, SetValueTwiceThrows)`；`unit/concurrency/promise_test.cpp:TEST(Promise, SetExceptionTwiceThrows)`；`unit/concurrency/promise_test.cpp:TEST(Promise, DestructedBreaksFutureValue)`；`unit/concurrency/promise_test.cpp:TEST(Promise, DestructedBreaksFutureReference)`；`unit/concurrency/promise_test.cpp:TEST(Promise, DestructedBreaksFutureVoid)`；`unit/concurrency/promise_test.cpp:TEST(Promise, SetExceptionPropagatesOriginalType)`；`unit/concurrency/promise_test.cpp:TEST(Promise, ReferenceForm)`；`unit/concurrency/promise_test.cpp:TEST(Promise, VoidForm)`；`unit/concurrency/promise_test.cpp:TEST(Promise, TagMoveAndSwapForms)`；`unit/concurrency/promise_test.cpp:TEST(Promise, ReferenceAndVoidMoveForms)`；`unit/concurrency/promise_test.cpp:TEST(Promise, MovedFromDestructorKeepsStateAlive)`；**1.0.8：三形态 tag 移动构造补 `throw()`，对齐 std `noexcept`（tag 拼写/形参类型边界保留 B）**；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, FutureWaitForUsesChronoDuration)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, WorkerExceptionPropagatesThroughFuture)`；`integration/error_future_test.cpp:TEST(ErrorFutureChain, MakeExceptionPtrFeedsFutureDirectly)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, SystemErrorPropagatesAcrossThreadViaPromise)`；`integration/xintegration_error_future_test.cpp:TEST(IntegrationErrorFuture, NestedExceptionChainAcrossThreadAndSharedFuture)` | `[x]` |
| 18 | `packaged_task<R(Args...)>`：构造/tag 移动/operator()/valid/get_future/reset/swap，0..7 元 | B | [futures.task] 30.6.9 | **回归 BUG-CONCURRENCY-001**：operator() 调原可调用体（reset 后状态 r2==2）；重复调用抛 promise_already_satisfied 且不调用可调用体；异常经 future 传播；未调用析构 → broken_promise。**A-R4-COMPOSITE-002 修复：`tag<_Fn>` 载体构造（`packaged_task<R(Args...)> pt(cxx14::move(move_only_f))` 就地移动，0..8 元；reset() 亦以 tag 移动重建状态）**。**v8.1 起不要求 `result_type`**：packaged_task 的结果类型由签名 `R(Args...)` 给出，内部 `_Task_functor` 直接调用可调用体（`R=void` 时丢弃返回值），无 result_type 的类函数对象可用（`no_result_type_dependency_test.cpp` 固化） | `unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, OperatorCallsStoredCallable)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, GetFutureThenInvoke)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, GetFutureTwiceThrows)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, ZeroToSevenArguments)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, SecondInvokeThrowsAndDoesNotRun)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, ExceptionPropagatesThroughFuture)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, NonVoidExceptionPropagatesThroughFuture)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, DestructWithoutInvokeBreaksFuture)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, TagMoveSwapAndReset)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, MoveOnlyCallableTagConstructorZeroToEightArgs)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, NoResultTypeRequired)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, MemberPointerCallables)` | `[x]` |
| 19 | `async`：默认策略/launch::async/launch::deferred/组合策略，0..7 元 | B | [futures.async] 30.6.8 | async 在其它线程执行（id 对照）；deferred 在 get 时调用线程执行、wait_for 返回 future_status::deferred；异常经 get 重抛；未 get 的 async future 析构等待线程。**A-R4-COMPOSITE-003 修复：`tag<_Fn>` 载体重载 0..8 元（`async(launch, cxx14::move(move_only_f), args...)` 与默认策略 `async(cxx14::move(move_only_f), args...)`；内部由 `_Async_tag_maker` 在共享状态里就地 tag 移动任务体，不拷贝）**。**B 边界：类函数对象需 `result_type`（async 返回类型在 C++98 无 `decltype`，只能经弱结果类型推导，与 packaged_task 的已知签名路径不同）；线程创建失败分支不可注入** | `unit/concurrency/async_test.cpp:TEST(Async, LaunchAsyncRunsOnAnotherThread)`；`unit/concurrency/async_test.cpp:TEST(Async, DefaultPolicyProducesResult)`；`unit/concurrency/async_test.cpp:TEST(Async, DeferredDoesNotRunUntilGet)`；`unit/concurrency/async_test.cpp:TEST(Async, DeferredRunsOnCallingThread)`；`unit/concurrency/async_test.cpp:TEST(Async, CombinedPolicyWorks)`；`unit/concurrency/async_test.cpp:TEST(Async, PassesArguments)`；`unit/concurrency/async_test.cpp:TEST(Async, ExceptionPropagatesThroughGet)`；`unit/concurrency/async_test.cpp:TEST(Async, VoidResultReadyStatus)`；`unit/concurrency/async_test.cpp:TEST(Async, DestroyAsyncFutureWithoutGetJoinsThread)`；`unit/concurrency/async_test.cpp:TEST(Async, DestroyDeferredFutureWithoutGetDoesNotRun)`；`unit/concurrency/async_test.cpp:TEST(Async, WaitOnAsyncFuture)`；`unit/concurrency/async_test.cpp:TEST(Async, LaunchAsyncTagMoveOnlyArityZeroToEight)`；`unit/concurrency/async_test.cpp:TEST(Async, LaunchDeferredTagMoveOnlyArityZeroToEight)`；`unit/concurrency/async_test.cpp:TEST(Async, DefaultPolicyTagMoveOnlyArityZeroToEight)`；`unit/concurrency/async_test.cpp:TEST(Async, LaunchEnumPolicyZeroToEightArguments)`；`unit/concurrency/async_test.cpp:TEST(Async, DeferredPolicyWithOneAndTwoArguments)`；`unit/concurrency/async_test.cpp:TEST(Async, DeferredPolicyWithFourToEightArguments)`；`unit/concurrency/async_test.cpp:TEST(Async, ConcurrentGetsOnDeferredSharedFuture)`；`unit/concurrency/async_test.cpp:TEST(Async, NonVoidExceptionPropagatesThroughGet)`；`unit/concurrency/async_test.cpp:TEST(Async, MemberPointerCallables)` | `[x]` |
| 20 | `future_error`/`future_errc`/`future_category`/`make_error_code`/`make_error_condition`/`is_error_code_enum` | B | [futures.errors] 30.6.5 | what() 前缀必须是 `std::future_error: `（回归）；category name=="future"；**标准惯用写法必须可编译**：`e.code() == cxx14::future_errc::x`、`cxx14::error_code ec = cxx14::future_errc::x`、`cxx14::make_error_code(cxx14::future_errc::x)`（`is_error_code_enum` 对 future_errc **枚举值类型** `future_errc::_enum` 为真，与本库 `errc::_enum` 口径一致；`HUNT-R1-C5-01` 实测当前实现 trait 挂在包装 struct 上、惯用写法编译失败，修复由独立缺陷任务落地——修复前该写法不承诺）。**B 边界：future_error 构造在 std 中私有（仅 future/promise 内部），本库公开便于黑盒测试（扩展）** | `unit/concurrency/promise_test.cpp:TEST(FutureError, ErrcValuesAndTrait)`；`unit/concurrency/promise_test.cpp:TEST(FutureError, CategoryNameAndErrorCodeFactories)`；`unit/concurrency/promise_test.cpp:TEST(FutureError, CategoryMessages)`；`unit/concurrency/promise_test.cpp:TEST(FutureError, WhatPrefixAndCode)`；`unit/concurrency/promise_test.cpp:TEST(FutureError, CaughtAsLogicError)`；`unit/concurrency/future_polymorphism_test.cpp:TEST(FuturePolymorphism, FutureErrorBaseReferenceDispatch)`；`unit/concurrency/future_polymorphism_test.cpp:TEST(FuturePolymorphism, BrokenPromiseThrowsFutureError)`；`unit/concurrency/future_polymorphism_test.cpp:TEST(FuturePolymorphism, UserDerivedFutureErrorVirtualDispatchAndDeletion)`；`unit/concurrency/future_polymorphism_test.cpp:TEST(FuturePolymorphism, UserErrorCategoryVirtualDispatchAndDeletion)`；`unit/concurrency/future_polymorphism_test.cpp:TEST(FuturePolymorphism, FutureCategoryVirtualDispatch)`；`cxx14/concurrency/concurrency_cxx14_override_final_test.cpp:TEST(ConcurrencyOverrideFinal, PublicPolymorphicSurfaceMatchesStd)`；`cxx14/concurrency/concurrency_cxx14_override_final_test.cpp:TEST(ConcurrencyOverrideFinal, FutureErrorVirtualDispatchAndBrokenPromise)`；`cxx14/concurrency/concurrency_cxx14_override_final_test.cpp:TEST(ConcurrencyOverrideFinal, UserDerivedFutureErrorFinalDispatchAndDeletion)`；`cxx14/concurrency/concurrency_cxx14_override_final_test.cpp:TEST(ConcurrencyOverrideFinal, UserErrorCategoryFinalDispatchAndDeletion)`；`cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)` | `[x]` |
| 21 | `future_status`（ready/timeout/deferred） | A | [futures.unique_future] | 三值互异；超时/就绪/deferred 实测 | `unit/concurrency/async_test.cpp:TEST(Async, DeferredDoesNotRunUntilGet)`；`unit/concurrency/future_test.cpp:TEST(Future, WaitForStatusTimeoutThenReady)`；`unit/concurrency/future_test.cpp:TEST(FutureStatus, EnumeratorsDistinct)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, FutureWaitForUsesChronoDuration)`；`cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)` | `[x]` |
| 22 | `launch`（async/deferred + 位运算） | B | [futures.async] | struct+enum 模拟 scoped enum；`async\|deferred` 组合可用；**1.1.9 起 `launch()` 值初始化为 0（GCC 6.4 `future:127-131`），去默认实参；带值仅接受 `_enum`，`int` 不隐式转换（负向 #23，原 #30）** | `unit/concurrency/future_test.cpp:TEST(LaunchPolicy, BitwiseComposition)`；`cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)` | `[x]` |
| 23 | `set_value_at_thread_exit`/`set_exception_at_thread_exit`/`make_ready_at_thread_exit` | **R（1.1.11 释放；P0 待 1.1.12 实现）** | [futures.promise]（30.6.6.4）/ [futures.task]（30.6.9） | 1.1.11 复核：C++14 标准强制成员；旧 C 类理由「C++98 无线程退出钩子，退化为立即就绪即语义谎言」不成立——`notify_all_at_thread_exit` 已用 pthread key/FLS 退出链实现（`condition_variable.hpp:247-350,503-550`），GCC 6.4 `future:1108-1125,1215-1224,1307-1313,1558` 以 `_M_set_delayed_result` + `__at_thread_exit_elt::_Make_ready` 提供。现状：`future.hpp:41` 注释仅写 C 类口径、无延迟结果机制；1.1.11 删除负向 `neg_future_set_value_at_thread_exit.cpp`/`neg_packaged_task_make_ready_at_thread_exit.cpp` 并转释放条目（§17.2 R-1/R-2），不改库源码。1.1.12 需补延迟结果/退出链复用 + 三形态 promise/`packaged_task` 正测并回填 A/B | —（1.1.11 删负向 2 条） | `[ ]`（未实现） |
| 24 | `shared_timed_mutex`：lock/try_lock/unlock/try_lock_for/try_lock_until/lock_shared/try_lock_shared/try_lock_shared_for/try_lock_shared_until/unlock_shared | B | [thread.sharedtimedmutex.class] | pthread_rwlock 实现；读写互斥/读读并发实测；B：无 timed 平台退化（本机 POSIX 正常） | `unit/concurrency/shared_mutex_test.cpp:TEST(SharedTimedMutex, ExclusiveLockAndTryLock)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedTimedMutex, SharedLockAndTryLockShared)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedTimedMutex, ConcurrentReadersAreAllowed)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedTimedMutex, WriterExcludesReaders)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedTimedMutex, ReaderExcludesWriter)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedTimedMutex, TimedExclusiveLockMatrix)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedTimedMutex, TimedSharedLockMatrix)` | `[x]` |
| 25 | `shared_lock`：默认/mutex/defer/try_to_lock/adopt/timed 构造、tag 移动构造/赋值、lock/try_lock/try_lock_for/try_lock_until/unlock/release/owns_lock/swap/mutex()/安全 bool | A | [thread.lock.shared] 30.4.3.1 | 与 unique_lock 对称语义；共享锁不阻塞读读 | `unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, DefaultMutexAndDeferConstructors)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, TryToLockConstructor)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, AdoptLockConstructor)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, TimedConstructors)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, TryLockMembers)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, TagMoveAndSwapForms)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, ReleaseDoesNotUnlock)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, MisuseThrowsSystemError)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, ConcurrentSharedOwnersAreAllowed)` | `[x]` |
| 26 | `swap` 自由函数（`thread`/`promise`/`packaged_task`/`unique_lock`/`shared_lock`；标准 `[*.swap]`；`cxx14::swap` 泛型对 `future`/`shared_future` 以 tag 移动完成交换） | A | 各 [*.swap] | 交换语义/源状态；成员扩展见 #30 | `unit/concurrency/future_test.cpp:TEST(Future, TagMoveSwapForms)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, TagMoveConstructionAndAssignment)`；`unit/concurrency/lock_test.cpp:TEST(UniqueLock, SwapAndFreeSwap)`；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, TagMoveSwapAndReset)`；`unit/concurrency/promise_test.cpp:TEST(Promise, TagMoveAndSwapForms)`；`unit/concurrency/promise_test.cpp:TEST(Promise, ReferenceAndVoidMoveForms)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, TagMoveAndSwapForms)`；`unit/concurrency/shared_mutex_test.cpp:TEST(SharedLock, TagMoveAndSwapForms)`；`unit/concurrency/thread_test.cpp:TEST(Thread, TagMoveAndSwapTransferOwnership)` | `[x]` |
| 27 | `promise<T>`/`<T&>`/`<void>`：`promise(allocator_arg_t, const Alloc&)` 与 allocator-extended 移动构造 `promise(allocator_arg_t, const Alloc&, promise&&)`（C++98 载体：`cxx14::move(p)`） | A | [futures.promise] 30.6.5 + LWG 2095 + [allocator.uses]/[allocator.tag] | 前置 allocator 构造用该分配器分配共享状态与结果存储（`allocate_shared` 经 `allocator_traits` 的 rebind/construct，GCC 6.4 `_S_allocate_result` 同义）；allocator 移动构造仅转移共享状态/存储，allocator 不参与（标准/DR 注记 “a is not used”，GCC 同形）；三形态同形 | `unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator, UsesAllocatorForSharedStateAndStorage)`；`unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)`；`unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator, ReferenceAndVoidForms)` | `[x]` |
| 28 | `packaged_task<R(Args...)>`：allocator-extended 构造 4 形式（`(allocator_arg, a)` 无状态、`(allocator_arg, a, F)` 分配共享状态/结果存储/存储任务、`(allocator_arg, a, packaged_task&&)` 转移、`(allocator_arg, a, const packaged_task&)` = delete）+ tag 载体 move-only 形态，0..8 元 | A | [futures.task] 30.6.9 + LWG 2095 + [allocator.uses] | 用 __a 经 `allocate_shared` 分配状态对象与结果存储；`(allocator_arg, a)` 无共享状态（a 不参与）；allocator 移动构造只转移（“a is not used”）；allocator 拷贝构造标准为 `= delete`，C++98 以 private 未定义声明封印（编译期拒绝）；`reset()` 沿用原分配器经 `_Task_state_reset` 重建状态/结果存储（GCC 6.4 口径；标准 as-if 语义不变，见 §7.4） | `unit/concurrency/allocator_aware_test.cpp:TEST(PackagedTaskAllocator, UsesAllocatorForStateAndResult)`；`unit/concurrency/allocator_aware_test.cpp:TEST(PackagedTaskAllocator, ZeroToEightArities)`；`unit/concurrency/allocator_aware_test.cpp:TEST(PackagedTaskAllocator, EmptyTaskHasNoSharedState)`；`unit/concurrency/allocator_aware_test.cpp:TEST(PackagedTaskAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)`；`unit/concurrency/allocator_aware_test.cpp:TEST(PackagedTaskAllocator, MoveOnlyCallableTagCarrier)`；`unit/concurrency/allocator_aware_test.cpp:TEST(PackagedTaskAllocator, ResetRebuildsState)`；`negative/concurrency/neg_packaged_task_allocator_copy_ctor.cpp`（=delete 封印）；`cxx14/concurrency/concurrency_cxx14_attributes_align_test.cpp:TEST(ConcurrencyCxx14AttributesAlign, AllocatorAwarePackagedTaskAlignsOverAlignedResult)`（reset 后仍走原分配器并保持 over-aligned 结果对齐） | `[x]` |
| 29 | `uses_allocator<promise<_Res>, Alloc>` / `uses_allocator<packaged_task<_Res>, Alloc>` 偏特化（`true_type`） | A | [allocator.uses] 20.7.6 + GCC 6.4 `future:1135/1582` | 对任意 `Alloc` 值均为 true（值不依赖 Alloc，标准只要求 `Alloc` 是 Allocator）；非 allocator-aware 类型保持 false；偏特化定义在主模板命名空间，`cxx14::uses_allocator` 同一实体生效 | `unit/concurrency/allocator_aware_test.cpp:TEST(UsesAllocatorTrait, PromiseIsAllocatorAware)`；`unit/concurrency/allocator_aware_test.cpp:TEST(UsesAllocatorTrait, PackagedTaskIsAllocatorAware)` | `[x]` |
| 30 | `future::swap(future&)` / `shared_future::swap(shared_future&)` 成员扩展（C++14 `[futures.unique_future]`/`[futures.shared_future]` **均无成员 swap**；GCC 6.4 参考源码无公开成员 swap，本机 `::std` 补充对照实测 `a.swap(b)` 编译失败） | B | —（非标准扩展） | 交换共享状态指针（`_M_swap`）、源状态互换；自交换无操作；语义与 `cxx14::swap` 一致。**1.0.8 复核：extra-audit 原“标准成员（libc++ 声明）”判定有误，按扩展保留 B**（runtime row 888/897） | `unit/concurrency/future_test.cpp:TEST(Future, TagMoveSwapForms)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, TagMoveAndSwapForms)` | `[x]` |
| 31 | C++14 常量求值子集（constexpr / 返回类型轮）：锁标签（`defer_lock_t`/`try_to_lock_t`/`adopt_lock_t` 默认构造、`defer_lock`/`try_to_lock`/`adopt_lock` 常量）、`cv_status`/`future_errc`/`future_status`/`launch` 载体构造与 `_enum` 转换、`launch` 的按位与、或、异或、取反（含 `_enum` 混合重载）、`mutex`/`once_flag` 常量构造、`future`/`shared_future` 返回类型 | B | [thread.lock] 30.4.2；[thread.mutex.class] 30.4.1.2.1；[thread.once.onceflag] 30.4.4.1；[futures.errors]/[futures.async]/[futures.unique_future]/[futures.shared_future]；GCC 6.4 `bits/std_mutex.h`/`<future>`/`<condition_variable>` | C++14 档 `CXX14_DETAIL_CONSTEXPR` 展开为 `constexpr`：锁标签与四个载体可常量求值；载体数值与 `~` 以**本地 GCC 6.4 参考源码为唯一基准**：`future_errc`=1/2/3/4（`future:65-71`）、`launch` async=1/deferred=2（`future:127-131`；`any=3` 为本库 `async|deferred` 扩展，GCC 6.4 无 `any` 名）、`future_status` ready0/timeout1/deferred2（`future:164-169`）、`cv_status` no_timeout0/timeout1（`condition_variable:62`）；`launch` 位运算常量求值可用（`~` 返回 `launch`、值等价 int 按位取反 `-2/-3/-4`，与 GCC 6.4 `future:151-152` 同口径；1.1.10 更正返回类型口径，见 §16.2；`&= |= ^=` 保持非 constexpr，GCC 6.4 同）；宿主 `::std` 仅作标准强制可观察语义（返回类型、标准类型关系等）的补充对照，不作枚举数值/表示基准。**task-130 收口**：`mutex()`/`once_flag()` 的 C++14 `constexpr` 已按 GCC 6.4 同口径以平台静态初始化 + 平凡析构实现（三后端新增 `CXX14_GTHREAD_MUTEX_INIT`/`CXX14_GTHREAD_COND_INIT`，`concurrency_backend` 增 `mutex_init_value()`/`cond_init_value()`，`mutex.hpp` 经 `CXX14_TT_CXX14` 分支在 C++14 档使用静态初始化 + `= default` 析构、C++98/C++11 保留原运行期路径；详见 §7.5/§12.5）；平台边界：Win32 路径仅编译推理（待 lead 三机矩阵验证）、C++11 档仍不可常量求值。**其余边界**：① `future()`/`shared_future()` 标准未要求 constexpr、析构非平凡（`::std` 同样不可声明 constexpr 变量），不标；② C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空，常量求值不可承诺；③ `launch::_enum` 增 `_all_bits = -1` 仅拓宽未命名枚举值域以支持 `~` 的负结果常量求值（GCC 6.4 以 int 底层；C++98 emulation 必要边界），不改变既有枚举值与运算结果 | `cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp:TEST(ConcurrencyConstexpr, ConstexprTagsDriveScopedLocks)`；`...:CarrierValuesMatchGcc64Reference`；`...:FutureStatusInObservableWait`；`...:FutureErrcValuesInObservableError`；`...:MutexAndOnceFlagConstexprObjectsUsableAtRuntime` | `[x]` |
| 32 | `__throw_future_error(int)` 抛出助手声明点/定义点的 `[[noreturn]]` 标准属性（`cxx14::` 公开命名空间内 future 异常唯一助手；与 `noexcept`/`throw()` 交互）；`[[deprecated]]`/`[[carries_dependency]]` 无消费点登记 | A | [dcl.attr.noreturn]（`[[noreturn]]`；函数若返回则 UB）；GCC 6.4 `bits/functexcept.h:101` `__throw_future_error` 带 `__attribute__((__noreturn__))`；`future_error` 的 `noexcept` 语义见 [futures.errors]/[res.on.exception.handling] | C++14 档 `CXX14_NORETURN` 展开为标准 `[[noreturn]]`（GNU/Clang/MSVC C++14 一致）；C++98/C++11 档回退 `__attribute__((noreturn))`/`__declspec(noreturn)`（GNU/Clang 实测、MSVC 仅编译推理 → B-3）。声明（`future.hpp:603`）与定义（`future.hpp:4907`）同标；该助手自身抛 `future_error`、不是 `noexcept`，`[[noreturn]]` 不改变异常规范、也不给调用方 `noexcept` 承诺；`future_error` 析构/`what()`/`code()` 保持 `CXX14_DETAIL_NOEXCEPT`（C++14 `noexcept` / C++98 `throw()`）。`-Wreturn-type` 由“仅调用该助手的非 void 函数”探针 `no_return_future_error()` 锁定（声明点缺属性即严格档编译失败）。**`[[deprecated]]`/`[[carries_dependency]]`**：concurrency 公开面 0 个废弃 API、无 `memory_order_consume`/`kill_dependency` 依赖链，0 消费点，不新增宏（C-2/C-3 登记） | `cxx14/concurrency/concurrency_cxx14_attributes_align_test.cpp:TEST(ConcurrencyCxx14AttributesAlign, NoreturnThrowFutureError)` | `[x]` |
| 33 | `alignof`/`alignment_of`/`aligned_storage` 对拍；`future`/`promise`/`packaged_task` 结果存储对齐（`_Result<_Res>` 经 `detail::aligned_buffer<_Res>` + `aligned_storage`，对齐 = `alignof(_Res)`）；allocator-aware 路径与 `packaged_task::reset()` 保留分配器 | A | [expr.alignof]/[dcl.align]；[futures.state]/[futures.promise]/[futures.task]；GCC 6.4 `future:1099-1120`（`_Result` 就地存储）、`future:1437-1460`（`_Task_state::_M_reset` 以 `_M_alloc` 重建） | 公开类型 `alignof` 与 `cxx14::alignment_of` 对拍、同步对象对齐 x86_64=8 / i386=4（各自 ABI，不劣于 `::std`）；结果存储经 `aligned_buffer<_Res>`：**默认 `new` 路径**（`new _Result<_Res>` / `new _Task_state`）在 C++14 全局 `operator new` 的 `max_align_t` 承诺内保证对齐（`MaxAligned` 实测 `&result % alignof == 0`）；**over-aligned 结果**（`alignas(64)`）经 allocator-aware promise/packaged_task + 对齐分配器，控制块内 `aligned_buffer` 偏移按 `alignof(_Res)` 对齐（x86_64 与 i386 `-m32` 实测 `&result % 64 == 0`）；`_Task_state_reset` 使 `reset()` 沿用原分配器重建状态/结果存储（`_Alloc=void` 走默认 `new`；GCC 6.4 同口径，§7.4 已更新；两者 allocate/deallocate 配平）。**`_Result<_Res&>`/`_Result<void>`** 无值存储，不受影响；公开 `future`/`promise`/`packaged_task` 布局不变。边界：默认 `new` 路径 over-`max_align_t` 不保证（B-1）；i386 ABI 实测 `-m32`（B-4，Win32 未实机） | `cxx14/concurrency/concurrency_cxx14_attributes_align_test.cpp:TEST(ConcurrencyCxx14AttributesAlign, AlignofMatchesAlignmentOfForPublicTypes)`；`...:AlignedStorageCarriesPublicTypes`；`...:PromiseStoresMaxAlignedResultAligned`；`...:DefaultPackagedTaskStoresMaxAlignedResultAligned`；`...:AllocatorAwarePromiseAlignsOverAlignedResult`；`...:AllocatorAwarePackagedTaskAlignsOverAlignedResult`；`unit/concurrency/allocator_aware_test.cpp:TEST(PackagedTaskAllocator, ResetRebuildsState)` | `[x]` |
| 34 | `aligned_storage` 对齐桶上限 256：对齐 1..256 的 over-aligned 结果可承载；对齐 `>256`（如 `alignas(512)`）在实例化结果存储时编译期拒绝，不静默降级 | B | —（`aligned_storage` 实现边界；C++14 无 over-aligned `operator new`，结果存储桶上限属实现定义边界；GCC 6.4 `std::aligned_storage` 支持任意 2 的幂） | `aligned_storage<sizeof(T), alignment_of<T>::value>` 桶 1/2/4/8/16/32/64/128/256；64/256 桶实例化与地址对齐实测通过；`alignof(Over512)=512`、`alignment_of<Over512>=512` 如实报告不封顶，而 `promise<Over512>` 实例化在 `type_traits.hpp:5559` 报不完整类型（g++ `invalid use of incomplete type` / clang++ `implicit instantiation of undefined template`）；负向 #22（原 #27）锁定；`type_traits` 属共享平台头，本模块不改（跨模块为既定边界） | `cxx14/concurrency/concurrency_cxx14_attributes_align_test.cpp:TEST(ConcurrencyCxx14AttributesAlign, AlignedStorageBucketsUpTo256)`；`negative/concurrency/neg_future_overaligned_result_512.cpp` | `[x]` |
| 35 | TLS：公开 API 不提供 `thread_local` 设施（无公开 TLS API）；内部 TLS 载体（`notify_all_at_thread_exit` 每线程退出链）审计 | **C** | [dcl.stc] `thread_local` 为语言设施；[thread.condition.nonmember] 仅要求线程退出时通知，未规定内部 TLS 载体 | concurrency 6 个公开头 `thread_local`/`__thread`/`pthread_key`/`FlsAlloc`/`TlsAlloc` 0 命中（仅 `thread.hpp` 注释提及），公开面 0 个 TLS API、不新增（C-1）；内部载体仅 `notify_all_at_thread_exit` 退出链：POSIX `pthread_key_t`（`detail/concurrency/platform/gthread.hpp:61`，`pthread_key_create/setspecific/getspecific`）、Win32 `FlsAlloc`（`gthread.hpp:416-475`，带回调，`FlsFree` 不触发回调）、`CXX14_GTHREAD_SINGLE` `int` 桩（`single/gthread.hpp:67,97-116`）；退出链由 `condition_variable.hpp:500-545` 的 `__cv_at_exit_arg`/`__cv_at_exit_push` 实现，每线程独立建立/释放；跨线程数据经 native handle/共享状态，不用 `__thread`/`thread_local`。退出通知语义由既有 unit `NotifyAllAtThreadExit` 2 项 + 新 TU `ThreadExitNotifyChainsArePerThread` 覆盖；Win32 路径仅编译推理/未实机（B） | `cxx14/concurrency/concurrency_cxx14_attributes_align_test.cpp:TEST(ConcurrencyCxx14AttributesAlign, ThreadExitNotifyChainsArePerThread)`；`unit/concurrency/condition_variable_test.cpp:TEST(NotifyAllAtThreadExit, WakesWaiterWhenThreadExits)`；`...:MultipleRegistrationsPerThread` | `[x]` |
| 36 | `recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`shared_timed_mutex` 类型属性：`is_literal_type`/`is_trivially_destructible`/`is_trivially_copyable` | B | [thread.mutex.class]/[thread.timedmutex.class]/[thread.sharedtimedmutex.class]；GCC 6.4 `<mutex>:64-88,91-100,175-185`、`<shared_mutex>:146-205`（静态初始化宏 + `= default` 构造/析构 → 平凡） | GCC 6.4/Linux 静态初始化路径下四类为 literal + 平凡析构 + trivially copyable（本机 `::std` 补充对照同为 `1/1/1`）；本库四类仍走运行期 `native_*_init`/`destroy`（`recursive_mutex` 运行期构造/析构 `mutex.hpp:181-214`、`timed_mutex` `:298-305`、`recursive_timed_mutex` `:365-373`、`shared_timed_mutex` 基类 `__shared_mutex_pthread`；共享平台静态初始化助手只覆盖 mutex/cond/once，rwlock/递归静态初始化未提供）→ `is_literal_type`/`is_trivially_destructible`/`is_trivially_copyable` = `0/0/0`（`::std` 补充 `1/1/1`）；`standard_layout`/`is_trivially_default_constructible` 等其余口径一致。1.1.10 登记 B 边界（B-1），不改共享平台头 | `cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp:TEST(ConcurrencyTypeMemberAttr, MutexFamilyStandardBehavior)`；`cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp:TEST(ConcurrencyTypeMemberAttr, MutexAndOnceFlagTrivialityAndSealMatchGcc64)` | `[x]` |
| 37 | `once_flag` 布局（`sizeof`/`alignof`）与成员载体 | B | [thread.once.onceflag] 30.4.4.1（仅要求 `constexpr once_flag() noexcept`、不可拷贝；布局实现定义）；GCC 6.4 `<mutex>:558-575` 单 `__native_type _M_once = __GTHREAD_ONCE_INIT`（x64 sizeof/alignof=4/4） | 标准强制属性已对齐（C++14 `constexpr` 默认构造、拷贝 `= delete`、trivially copyable；1.1.10 P0-2）。布局为实现定义差异：本库 `once_flag` 含 `native_mutex_type _M_mutex`（40）+ `native_cond_type _M_cond`（48）+ `int _M_state`（4）→ x64 实测 `sizeof/alignof = 96/8`（`::std` 补充 4/4，与 GCC 6.4 同）；i386 `-m32` 实测 76/4（GCC 6.4 4/4）；成员构成由 `sizeof(once_flag) >= sizeof(mutex)+sizeof(condition_variable)+sizeof(int)` 锁定；三态状态机并发语义已由 1.1.x 测试锁定，不为布局改实现 | `cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp:TEST(ConcurrencyTypeMemberAttr, MutexAndOnceFlagTrivialityAndSealMatchGcc64)` | `[x]` |
| 38 | 四个枚举载体（`future_errc`/`launch`/`future_status`/`cv_status`）的类型属性：`is_enum`/`is_trivial`/`is_pod`/`is_trivially_default_constructible`（GCC 6.4 为 `enum class`：`is_literal_type`/`is_trivially_copyable` 同真） | B | [futures.errors]/[futures.async]/[futures.unique_future]/[thread.condition]；GCC 6.4 `future:65-71/127-131/164-169`、`condition_variable:62`（`enum class`） | GCC 6.4/`::std` 四载体：`is_enum/is_trivial/is_pod/is_trivially_default_constructible/is_literal_type/is_trivially_copyable` 全为真。本库以 `struct X { enum _enum; ... }` 模拟（保住 `X::enumerator` 拼写与 `_enum` 数值/转换，1.1.9 §15.1）：`is_enum`/`is_trivial`/`is_pod`/`is_trivially_default_constructible` = 假，`is_literal_type`/`is_trivially_copyable` 真、`sizeof`/`alignof` 四载体对拍一致；与 #13/#20–#22 既有 enum 模拟 B 边界同源（条数登记为 #38；`cv_status` 1.1.8 对齐口径不回退） | `cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp:TEST(ConcurrencyTypeMemberAttr, LaunchTildeAndCarrierBoundary)` | `[x]` |
| 39 | 五类 tag 移动载体的派生移动 traits：`thread`/`promise<T>`/`packaged_task<R(...)>`/`unique_lock<M>`/`shared_lock<M>` 的 `is_move_constructible`/`is_move_assignable`；`future<T>` 的 `is_move_assignable`；`cxx14::move(x)` 返回 `tag<X>` | B | [thread.thread.class]/[futures.promise]/[futures.task]/[thread.lock.unique]/[thread.lock.shared]/[futures.unique_future]；GCC 6.4 各类型移动构造/移动赋值（如 `thread:75-84`、`std_mutex.h:223-238`）；本库 tag 载体协议（1.0.5 B 口径） | GCC 6.4/`::std`：`thread`/`promise`/`packaged_task`/`unique_lock`/`shared_lock` 可移动构造/赋值（`is_move_constructible/assignable` 真）；本库经 `cxx14::move(x)` → `tag<X>` 载体 + `X(const tag<X>&)`/`operator=(const tag<X>&)`，五类 `is_move_constructible`/`is_move_assignable` = 假；`future<T>` 经 `_Future_ref` 可移动构造（真，同 std）但无 `operator=(future&&)` → `is_move_assignable` = 假（std 真；tag 赋值提供移动赋值语义）；`shared_future<T>` 可拷贝/移动与 std 一致；运行时经 tag 移动后源失效/目标取值实测正常。与 #1/#7/#15–#18/#25/#26 tag 边界同源（派生 traits 差异条数登记为 #39） | `cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp:TEST(ConcurrencyTypeMemberAttr, TagMoveDerivedTraitsAreBoundary)` | `[x]` |
| 40 | `thread::id` 的 `operator==`/`operator<` 作为命名空间作用域非成员（限定名 `cxx14::operator==`/`operator<` 可用、可取址；ADL 表达式可用） | **R（1.1.11 释放；P0 待 1.1.12 实现）** | [thread.thread.id]（非成员 `operator==`/`operator<`/`!=`/`<=`/`>`/`>=` 声明于命名空间作用域） | 1.1.11 复核：标准要求比较函数为命名空间作用域非成员；现行 `thread.hpp:164-186` 把 `==`/`<` 声明为 hidden friend（旧 B-1 口径，与 GCC 6.4 `thread:88-107` 同形），`cxx14::operator==`/`cxx14::operator<` 限定名不可见；而 `!=`/`<=`/`>`/`>=` 已是命名空间函数（`thread.hpp:480+`）——标准一致性缺口，非 C++98 语言边界。1.1.11 删除负向 `neg_thread_id_qualified_eq.cpp`/`neg_thread_id_qualified_lt.cpp` 并转释放条目（§17.2 R-3）；1.1.12 需改 friend 声明+命名空间定义（可参照 GCC 6.4 `operator<<` 写法）并补正测（限定名/取址/ADL） | —（1.1.11 删负向 2 条） | `[ ]`（未实现） |

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/concurrency/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module concurrency`）。

## 3. 负向测试清单（27 条，全 PASS；1.1.11 由 34 条重分类/删除 7 条后重编号）

> **1.1.11 负向修订（task-261）分类规则**：N1 = C++14 明确禁止/无匹配（保留并补 C++14 依据）；N2 = C++98 语言边界（保留并写替代写法）；N3 = 实现假设（删除，清零）。原 **#13/#14/#15/#28/#29** 共 5 条为「本应支持却被误锁/实现假设」→ 删除并转 §17.2 释放条目（R-1..R-4，P0 待 1.1.12 实现）；原 **#20/#21** 共 2 条为实现细节/公开面收缩（非 C++14 属性）→ 删除（§17.3）。其余 27 条保留并重编号：**#1–#12 不变**、原 #16–#19→**#13–#16**、原 #22–#27→**#17–#22**、原 #30–#34→**#23–#27**；§14/§15/§16 历史叙述中的旧编号按此映射（该处保留旧号并随文注明）。
> `future` 拷贝在 cxx14 是**公开的 auto_ptr 风格转移**（B 类边界，见 §1 #15），
> 不能作为"必须编译失败"的负向用例；原 `neg_future_copy_ctor.cpp` 已删除。

| # | 分类 | 契约点 / C++14 依据（N1）或边界与替代写法（N2） | 用例 | NEG-EXPECT（措辞无关） |
|---|---|---|---|---|
| 1 | N1 | thread 不可拷贝构造（[thread.thread.constr] `thread(const thread&) = delete`；GCC 6.4 `thread:121`；host std C++14 同拒） | `neg_thread_copy_ctor.cpp` | `private\|cannot be copied\|deleted` |
| 2 | N1 | thread 不可拷贝赋值（[thread.thread.constr] `thread& operator=(const thread&) = delete`；GCC 6.4 `thread:149`） | `neg_thread_copy_assign.cpp` | 同上 |
| 3 | N1 | mutex 不可拷贝（[thread.mutex.requirements.mutex] `mutex(const mutex&) = delete`；GCC 6.4 `bits/std_mutex.h:97`） | `neg_mutex_copy_ctor.cpp` | 同上 |
| 4 | N1 | unique_lock 不可拷贝构造（[thread.lock.unique.cons] `unique_lock(const unique_lock&) = delete`；GCC 6.4 `bits/std_mutex.h:235`） | `neg_unique_lock_copy_ctor.cpp` | 同上 |
| 5 | N1 | promise 不可拷贝构造（[futures.promise] `promise(const promise&) = delete`；GCC 6.4 `future:1064,1175,1267`） | `neg_promise_copy_ctor.cpp` | 同上 |
| 6 | N1 | once_flag 不可拷贝（C++98 档 private 未定义声明；C++11+ 档 `= delete`，见 #26/#27；[thread.once.onceflag] 不可拷贝；GCC 6.4 `<mutex>:570-572`） | `neg_once_flag_copy.cpp` | `private\|cannot be copied\|deleted` |
| 7 | N1 | packaged_task 不可拷贝构造（[futures.task.members] `packaged_task(const packaged_task&) = delete`；GCC 6.4 `future:1514`） | `neg_packaged_task_copy_ctor.cpp` | 同上 |
| 8 | N1 | condition_variable 不可拷贝（[thread.condition.condvar] `condition_variable(const condition_variable&) = delete`；GCC 6.4 `condition_variable:82-83`） | `neg_condition_variable_copy_ctor.cpp` | 同上 |
| 9 | N1 | shared_timed_mutex 不可拷贝（[thread.sharedtimedmutex.class] `shared_timed_mutex(const shared_timed_mutex&) = delete`；GCC 6.4 `shared_mutex:373-374`） | `neg_shared_timed_mutex_copy_ctor.cpp` | 同上 |
| 10 | N1 | move-only 可调用体仅私有拷贝、无 cxx14 tag 移动协议构造 → thread 存储拒绝（C++14 [thread.thread.constr] 要求可调用体 decay-copy / MoveConstructible，无 move 构造者 std 亦拒；GCC 6.4 `thread:127+` 以 `__decay_copy` 构造；tag 载体是实现承载方式） | `neg_thread_moveonly_requires_tag_ctor.cpp` | `private\|cannot be copied\|deleted\|no matching\|no type` |
| 11 | N1 | thread 的 INVOKE 实参不匹配（PMF 缺对象/int 实参）必须拒绝，不得被万能入口吞掉（C++14 [thread.thread.constr] INVOKE 语义；GCC 6.4 `thread:127-140` 不匹配即无匹配） | `neg_thread_pmf_wrong_arg.cpp` | `no match\|no matching function\|cannot be used as a function\|invalid conversion\|too few arguments\|wrong number of arguments` |
| 12 | N1 | packaged_task 的 allocator-extended 拷贝构造（标准 `= delete`；[futures.task.members]；GCC 6.4 `future:1514-1515`；C++98 private 未定义封印）必须编译期拒绝 | `neg_packaged_task_allocator_copy_ctor.cpp` | `private\|cannot be copied\|deleted\|no matching\|no type` |
| 13 | N2 | 变参上限：async（fn + 9 实参）拒绝——C++14 [futures.async] 变参 `async(F&&, Args&&...)` 合法；C++98 无变参模板，本库以 0~8 元定长重载展开（B 边界，行 #19）。替代：把多余实参打包进函数对象/结构体（如 `struct Nine { int operator()() const; ... };`）后走 0 元入口，或改为 ≤8 元 | `neg_async_nine_args.cpp` | `no matching\|no type\|too many\|invalid` |
| 14 | N2 | 变参上限：call_once（fn + 9 实参）拒绝——[thread.once.callonce] 变参；C++98 0~8 元（B，行 #10）。替代：同上包装可调用体为 0 元（或把实参存入结构体成员）后 `call_once(flag, fn)` | `neg_call_once_nine_args.cpp` | 同上 |
| 15 | N2 | 变参上限：packaged_task 9 元签名特化不存在——[futures.task] 变参 `packaged_task<R(Args...)>`；C++98 0~8 元特化（B，行 #18）。替代：把若干实参合并为结构体参数，签名 ≤8 元（如 `packaged_task<int(Pack)>`） | `neg_packaged_task_nine_signature_args.cpp` | `no matching\|no type\|incomplete\|invalid` |
| 16 | N2 | 变参上限：thread（fn + 9 实参）拒绝——[thread.thread.constr] 变参；C++98 0~8 元（B，行 #1）。替代：函数对象包装或把实参打包为结构体（≤8 元）后启动线程 | `neg_thread_nine_args.cpp` | `no matching\|no type\|too many\|invalid` |
| 17 | N1 | promise 不可拷贝赋值（[futures.promise] `promise& operator=(const promise&) = delete`；GCC 6.4 `future:1080,1191,1283`；1.0.7 A 复审修复） | `neg_promise_copy_assign.cpp` | `private\|cannot be copied\|deleted` |
| 18 | N1 | packaged_task 不可拷贝赋值（[futures.task.members] `operator=(const packaged_task&) = delete`；GCC 6.4 `future:1515`；1.0.7 修复） | `neg_packaged_task_copy_assign.cpp` | 同上 |
| 19 | N1 | unique_lock 不可拷贝赋值（[thread.lock.unique.cons] `operator=(const unique_lock&) = delete`；GCC 6.4 `bits/std_mutex.h:236`；1.0.7 修复） | `neg_unique_lock_copy_assign.cpp` | 同上 |
| 20 | N1 | shared_lock 不可拷贝赋值（[thread.lock.shared.cons] `operator=(const shared_lock&) = delete`；GCC 6.4 `shared_mutex:582`；1.0.7 修复） | `neg_shared_lock_copy_assign.cpp` | 同上 |
| 21 | N1 | future 不可拷贝赋值（[futures.unique_future] `future& operator=(const future&) = delete`；GCC 6.4 `future:772,815,858`；1.0.8 B 收口升级；C++98 private 未定义封印，转移用 tag 赋值） | `neg_future_copy_assign.cpp` | `private\|cannot be copied\|deleted` |
| 22 | N2 | future 结果存储对齐桶上限 256：over-256（`alignas(512)`）结果类型实例化 `promise<T>`/`future<T>`/`packaged_task<T()>` 必须编译期拒绝（不得静默降级/错位）——C++14 标准允许 over-aligned 结果类型（无上限）；本库 `aligned_storage` 1..256 桶限制（B，行 #34 / §14.2）。替代：结果存指针/句柄并在外部按 512 对齐分配（如 `promise<T*>`），或把结果对齐降到 ≤256 | `neg_future_overaligned_result_512.cpp` | `incomplete type\|implicit instantiation of undefined template\|undefined template` |
| 23 | N1 | launch 带值构造仅接受嵌套 `_enum`，`int` 不隐式转换（[futures.async] `enum class launch` 为 scoped；GCC 6.4 `future:127-131`；1.1.9 去默认实参后值初始化为 0） | `neg_launch_implicit_int.cpp` | `invalid conversion\|no viable conversion\|no matching\|cannot convert` |
| 24 | N1 | mutex 不可拷贝构造（C++14 档 `= delete`，1.1.10 P0-2；C++98 档仍 private 未定义声明；GCC 6.4 `bits/std_mutex.h:97`） | `neg_mutex_copy_ctor_deleted.cpp` | `deleted\|cannot be copied\|private` |
| 25 | N1 | mutex 不可拷贝赋值（C++14 档 `= delete`，1.1.10 P0-2；GCC 6.4 `bits/std_mutex.h:98`） | `neg_mutex_copy_assign_deleted.cpp` | 同上 |
| 26 | N1 | once_flag 不可拷贝构造（C++14 档 `= delete`，1.1.10 P0-2；C++98 档仍 private 未定义声明；GCC 6.4 `<mutex>:570`） | `neg_once_flag_copy_ctor_deleted.cpp` | 同上 |
| 27 | N1 | once_flag 不可拷贝赋值（C++14 档 `= delete`，1.1.10 P0-2；GCC 6.4 `<mutex>:572`） | `neg_once_flag_copy_assign_deleted.cpp` | 同上 |

> 注：**1.1.11 分类计数：N1 22 条（#1–#12、#17–#21、#23–#27）、N2 5 条（#13–#16、#22）、N3 0 条**；N2 替代写法见各行。N1 删除类臂 19 条（#1–#9、#12、#17–#21、#24–#27）的 C++14 依据均为对应类型的 `= delete` 拷贝构造/赋值（GCC 6.4 行号锚点见各行，host `::std` C++14 同拒）；N1 其余 3 条为 #10（可调用体 MoveConstructible/decay-copy）、#11（INVOKE 不匹配）、#23（`enum class launch` 无 int 隐式转换）。
> 注：`once_flag` 的拷贝构造/赋值在 C++98 档为 private 未定义声明、C++11+ 档为 `= delete`（1.1.10 P0-2，std `= delete`）；`neg_once_flag_copy.cpp`（C++98 默认档，现 #6）与 `neg_once_flag_copy_ctor_deleted.cpp`/`neg_once_flag_copy_assign_deleted.cpp`（C++14 档，1.1.10 新增原 #33/#34，现 #26/#27）在编译期被拒绝（旧「public 未定义 → 仅链接失败」的 found-bugs 登记已过时）。
> 注：第 17–20 条（原 #22–#25）为 1.0.7 A 复审新发现——`promise`（三形态）/`packaged_task`（0~8 元九特化）/`unique_lock`/`shared_lock` 仅私有封印了拷贝构造，未封印编译器隐式生成的拷贝赋值（`using _Ops::operator=` 不抑制隐式拷贝赋值），导致 `a = b;` 可编译并与 std 的 `= delete` 行为不一致；已补 private 未定义 `operator=(const X&)` 封印并逐条负向锁定。
> 注：原 #20/#21 的负向删除不表示放宽行为——`native_*` 顶层名与 `detail::concurrency::execute_native_thread_routine` 仍不在公开面（§8/§15.2 事实保留），只是不应以「必须编译失败」负向锁定实现细节（N3，§17.3）。

## 4. 覆盖率记录（公开接口口径，`--backend gcov`，本机 g++15.2/Ubuntu26）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module concurrency --gate` 输出为准；本文件不固化新数字。
> 1.1.8 task-206 重建覆盖率基线后的实测见 §6 完成清单与 `docs/验证/1.1.8/concurrency.md` §7 附记（历史数字以门禁输出为准，不在此回写）。

## 5. 先红后绿（mutation）证据（3/3 KILLED）

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 完成核对清单

- [x] 公开头逐项列尽接口行（thread/mutex/lock/cv/future/shared_mutex 全量；含 C 类 3 行与 B 类边界行）
- [x] A 类等价验证；B 类边界与已知差异已登记并测试；C 类有负向用例（§3 负向清单 34 条全 PASS；1.1.8 新增 #27；1.1.9 新增 #28–#30；1.1.10 新增 #31–#34）
- [x] 每契约簇有 gtest 断言（实测 **19 unit TU / 224 TEST + 3 regression TU / 11 TEST + 7 cxx14 TU / 46 TEST**；无恒真、无 GTEST_SKIP/DISABLED、无 detail include、无自带 main；1.1.10 task-239 后计数）
- [x] oracle 双标准差分 3 组，逐项 name/value 比对（无静默白名单）
- [x] TSan：15/15 目标 PASS，0 race warning（`-fsanitize=thread`，证据 `evidence/tsan_run4.log`）
- [x] ASan+UBSan：15/15 目标 PASS，0 error（证据 `evidence/asan_run2.log`）
- [x] mutation 3/3 KILLED
- [x] `coverage_report.py --module concurrency --gate` PASS —— **1.1.8 task-206 已完成**：行/分支均 100.0%（2183/2183 行、267/267 分支），例外登记 106 条，证据 `/tmp/w118b7/cov-gate-final.log`（例外清单与重建说明见 `docs/验证/1.1.8/concurrency.md` §7 附记）
- [x] `test_purity` 门禁 —— **已通过**（`python3 tools/test_purity.py --repo . --module concurrency --gate`：16 项，FAIL 0，退出码 0；见 `docs/验证/1.1.8/concurrency.md` §7）
- [ ] 六机验收 —— 当前三机验收由 lead 收口（1.1.8 三机 8 配置严格验证待 lead 执行与落盘；1.1.7 及更早矩阵记录见 §7）

## 7. 平台差异与矩阵补记（v8.2 M-concurrency 狩猎/修复）

> 本节登记并发原语/测试资产在非 Linux-x86_64 平台上的**已确认差异与边界**；
> 结论来自 `（已归档）` 的 TSan/ASan/32 位/O3 +
> ubuntu16/centos6/macos/win11 矩阵实测（task-22/23）。

| 差异点 | 平台 | 口径（已文档化，不伪装等价） | 验证 |
|---|---|---|---|
| 条件变量/互斥/读写锁原生实现 | POSIX（Linux/macOS） | `pthread_cond_*`/`pthread_mutex_*`/`pthread_rwlock_*`；macOS 无 `pthread_mutex_timedlock`/`pthread_rwlock_timed*`，按绝对 deadline 轮询 trylock（1ms 粒度，B 边界） | macOS clang17 + ubuntu16/centos6 矩阵 |
| 读写锁原生实现 | Windows（MSVC） | 无 `pthread_rwlock_*`；`CRITICAL_SECTION + CONDITION_VARIABLE + 计数`自实现，写者优先（等待写者存在时新读者阻塞）；**`trywrlock` 不参与写者优先计数**（标准不要求 try 公平性；后到 try 可插队已等待 writer，属可接受平台差异）；Init 失败为 SEH 异常而非返回 ENOMEM | win11 MSVC 14.51 x64 矩阵 30/30 PASS；静态复核见 findings F-6 |
| `notify_all_at_thread_exit` 实现 | POSIX / Windows | 线程专有数据（pthread key / FLS）析构器：通知发生在**线程退出阶段**而非调用点；单线程退化后端立即通知 | `p5_platform` 探针 + win11 矩阵 |
| 32 位对齐/8 字节原子 | `-m32`（x86） | `pthread_mutex_t/cond_t/rwlock_t` offsetof 对齐正常；`atomic<int64>` 1e6 计数无撕裂 | `-m32` 全 30 用例 + p5 探针 |
| 旧编译器（无 C++14 参考侧） | gcc 4.4.7 / clang 3.4 / gcc5.4 | oracle 双标准参考侧明确 SKIP（整测试不注册，打印原因）；测试资产 `#pragma GCC diagnostic` 按 GCC 版本门控，避免旧 GCC `-Wpragmas`；`arch/cache_line.hpp` 常量组合改用按位或，消除 clang3.4 `-Wconstant-logical-operand` | centos6 gcc4.4.7/clang3.4、ubuntu16 g++5.4 矩阵 0 warning |

测试资产修复（HUNT 编号同 findings）：`coverage_fill_test.cpp` 的跨线程闩锁
`volatile` → `Latch`（mutex+condition_variable，消除 TSan data race）；
`coverage_alloc_fail_test.cpp` 补齐与自定义 `operator new`（malloc）配对的全局
`operator delete`（消除 ASan alloc-dealloc-mismatch）。

### 7.1 `future_errc`/`error_code` 惯用写法契约（`HUNT-R1-C5-01`）

- **标准依据**：C++14 [futures.errors] 30.6.5 —— `enum class future_errc` 且
  `is_error_code_enum<future_errc>` 特化；`future_error::code()` 与
  `future_errc` 枚举值可直接比较（`error_code` 的模板枚举构造/隐式转换按
  `is_error_code_enum` 启用）。参考实现 GCC 6.4 `future:65-75` 同形。
- **契约要求（A/B 面，测试由修复任务补）**：以下标准惯用写法必须可编译：
  `e.code() == cxx14::future_errc::x`、`cxx14::error_code ec = cxx14::future_errc::x`；
  现有可行改写 `cxx14::make_error_code(cxx14::future_errc::x)` 必须可用。
- **当前实现差异（只登记，修复由独立任务落地）**：`future.hpp` 把 scoped enum 模拟为
  「`struct future_errc` + 内部 `enum _enum`」，但 `is_error_code_enum` 特化挂在
  包装 struct 上，枚举值实际类型 `future_errc::_enum` 未命中 trait → 惯用写法
  编译失败（g++/clang/MSVC 三端复现；本库 `errc` 的正确口径是特化 `errc::_enum`）。
- **测试现状**：`FutureError.ErrcValuesAndTrait` 只覆盖 trait/工厂，未覆盖上述惯用写法；
  修复任务需在 `tests/unit/concurrency/` 补正向用例并保持本契约行口径。

### 7.2 极值时间输入的等待语义契约（`HUNT-R2-D-01` / `HUNT-R2-D-02`，R2 已修复）

> 位置：`docs/test-contract/concurrency.md` 的 `condition_variable`/`condition_variable_any`/
> `timed_mutex`/`shared_timed_mutex`/`future`/`shared_future` 行。标准依据：C++14
> [thread.condition.condvar]、[thread.timedmutex.class]、[thread.sharedtimedmutex.class]、
> [futures.unique_future]/[futures.shared_future]。
>
> **状态：已修复**（R2 代码修复 commit `3bc3e80`，分支 `fix/r2-concurrency`，基于 main
> `88741a7`；本契约按该修复的实际语义同步，D-01/D-02 均收口）。

- **标准语义**：`wait_until(abs_time)`/`try_lock_until(abs_time)` 在 `abs_time` 到期前应阻塞等待
  通知/取得锁；`wait_for(rel_time)`/`try_lock_for(rel_time)` 应在相对时长到期前阻塞，到期返回
  `timeout`/`false`。`time_point::max()` 等「远超可实现时间」的输入在语义上等价于**无限等待**
  （到期点不可达），实现不得因内部换算把它变成「已到期」。
- **库内换算事实（修复前根因，历史记录）**：后端把任意时钟的绝对截止时刻换算到
  `CLOCK_REALTIME` 纳秒（`detail/platform/os/concurrency_backend.hpp` 的 `to_backend_abs_ns`；
  `future` 侧在 `detail/atomic/atomic_futex.hpp` 的 `system_now_ns() + rtime_ns`）。当
  `abs_time = steady_clock::now()+N` 或相对时长 `> INT64_MAX − CLOCK_REALTIME 当前纳秒`
  （实测阈值 ≈ `7.43e18 ns ≈ 235 年`）时发生 **signed int64 溢出（UB）**：
  - D-01：回绕为负的绝对时刻 → `pthread_cond_timedwait`/`mutex_timedlock` 立即 ETIMEDOUT，
    `wait_until`/`try_lock_until` **立即返回 timeout/false**（std 正常等待 100ms）；
  - D-02：`future`/`shared_future` 的 `wait_for`/`wait_until` → futex
    `FUTEX_WAIT_BITSET|FUTEX_CLOCK_REALTIME` 得到 EINVAL，`_M_load_and_test_until` 把
    「非 ETIMEDOUT」当「值可能已变」继续循环 → **无进展忙等（~100% CPU）**，无通知时永不返回。
- **契约承诺（修复后实际语义，按 std）**：
  1. **相对时长饱和**：任意 `duration` → 纳秒相对量时，先按 `long double` 估算，超过
     `nanoseconds::max()` 的输入饱和到上限（留 1/2²⁰ 浮点余量，避免 `duration_cast` 内部
     乘除先溢出）；非正相对量归零（公开层据此立即尝试/立即超时，不多等）。
  2. **绝对截止时刻**：先在该 Clock **自身时间点域**比较——已过期/相等（含
     `time_point::min()` 等极值，避免 `now − min` 溢出）→ 相对量 0（立即 `timeout`/`false`）；
     否则按 1 饱和后，把「现在 + 剩余量」钳到后端安全余量（**int64 纳秒表示空间的约一半**，
     离 int64 上限约 **146 年**；`_M_backend_max_room_ns`），保证 `now + rel` 不发生 int64
     溢出、后端原语收到「远未来」而非回绕的过去时刻 → `wait_until`/`try_lock_until` 按 std
     语义正常阻塞到 notify/unlock。
  3. `future`/`shared_future` 的 `wait_for`/`wait_until` 同样走饱和路径：极值输入下
     **禁止 EINVAL 无进展循环**（无通知时睡眠等待、**0 CPU 自旋**；就绪后正常返回 `ready`）。
  4. 负/零相对时长、已过去的绝对时刻仍**立即** `timeout`/`false`。
- **32 位 `time_t` 平台（S-2，本轮已顺带修复）**：绝对秒交给后端前按 `sizeof(time_t)` 位宽
  **钳到 `time_t` 上限**（按位宽判断、无平台宏），使极值截止成为「有效无限等待」而不是截断
  成过去时刻。**仍登记为 B 平台边界**：32 位 `time_t` 无法表达 2038 之后的绝对时刻，极值
  截止被钳到 `time_t` 上限，等待长度语义为「有效无限但**不精确**」；契约只承诺 64 位
  `time_t` 平台的精确极值语义。修复前 m32 实测 `timeout_0,0ms`（错误立即返回）、`got_0,0ms`、
  `future` CPU 71ms；修复后 `timeout_0,100ms`（真实等到 notify）、`got_1,100ms`、CPU 0ms。
- **回归用例（已随修复提交）**：
  - `tests/regression/concurrency/hunt_r2_d_01_test.cpp`：
    `ConcurrencyRegression.HuntR2D01WaitUntilSteadyMaxWaitsForNotify`、
    `ConcurrencyRegression.HuntR2D01WaitUntilSystemMaxWaitsForNotify`、
    `ConcurrencyRegression.HuntR2D01WaitForHugeDurationsWaitsForNotify`、
    `ConcurrencyRegression.HuntR2D01TimedMutexHugeDeadlineAcquiresAfterUnlock`、
    `ConcurrencyRegression.HuntR2D01SharedTimedMutexHugeDeadlineAcquires`、
    `ConcurrencyRegression.HuntR2D01PastAndNegativeDeadlinesStillTimeOut`；
  - `tests/regression/concurrency/hunt_r2_d_02_test.cpp`：
    `ConcurrencyRegression.HuntR2D02WaitForHugeDurationsReturnsReady`、
    `ConcurrencyRegression.HuntR2D02WaitUntilSteadyMaxReturnsReady`、
    `ConcurrencyRegression.HuntR2D02HugeWaitForDoesNotBusySpin`、
    `ConcurrencyRegression.HuntR2D02PastDeadlinesAndReadyFastPath`。
- **验证证据（修复分支）**：默认 ctest **197/197**（195 基线 + 2 条新回归 TU）；gcc15/clang22
  严格档 x64（`-std=c++98 -pedantic-errors -Wall -Wextra -Werror -O2`）0 告警且 197/197；
  受影响 TU 严格档 ×64/m32 40/40 0 告警；UBSan（signed-overflow）跑两条新回归 0 报告
  （修复前同用例分别报 `chrono.hpp:524` 的 `operator+` 与 `atomic_futex.hpp:218` 溢出）。
  R2 狩猎修复前证据：`logs/repro_extreme_deadline.log`、`logs/ubsan_stack.log`、
  `logs/repro_future_spin*`、`logs/ubsan_future.log`。
- **m32 差分 oracle 口径（`R3-A-S2`，R3 `-m32` 狩猎复验）**：32 位 `time_t` 下**宿主 std
  GCC15 自身**的极值等待不是合格 oracle：实测 `timed_mutex::try_lock_until(2038+/max)` /
  `try_lock_for(1e6h)` 立即 `false`（32 位 `time_t` 截断），`condition_variable::wait_until
  (2039+/max)` / `wait_for(1e6h)` 进入 EINVAL→伪唤醒**忙等（≈100% 单核，窗口 60ms）**；
  cxx14 按本节饱和/钳制路径真实等待（dt≈60ms、CPU≤1ms）。后续 m32 极值等待只按本契约语义
  判定、**不做 std 差分**；R2-D-01/02 在 m32 的修复后回归与已文档化边界复验（容器
  `max_size`、`unordered` rehash 回绕、ILP32 `make_shared` 首选对齐等）见 R3 `-m32`
  狩猎报告（`R3-A-S4`，口径不变）。

### 7.3 异常安全边界补记（`HUNT-R3-B-S2`，R3 异常注入狩猎）

- **`promise<T>::set_value(const T&)` 结果对象拷贝抛出**：本次 `set_value` **无效果**，
  shared state 保持「未就绪」，可再次 `set_value`（成功后 `future::get()` 正常取值）；
  在重试成功之前直接调用 `future::get()` 会**阻塞等待就绪**（而不是立即抛 `future_error`），
  等待方只能由调用方重试成功或破坏 promise（析构 → `broken_promise`）来解除。
  与 std GCC15 逐注入点一致（`[futures.promise]` 未对结果拷贝抛出作额外承诺），
  已由单测 `unit/concurrency/future_test.cpp:TEST(Future, ThrowingResultCopyKeepsStateUnready)`
  （拷贝抛后状态保持未就绪）锁定；R3 注入矩阵（`case_promise_setvalue`：
  `wait_for(0)==timeout` + 重试成功断言）为补充证据。消费方不要把“拷贝抛”当成
  已满足或可重入 set 的 promise；需要在拷贝失败时尽快通知等待方的协议应改为
  `set_exception(exception_ptr)` 或自行在调用点先完成拷贝。

### 7.4 1.0.4 A-3：allocator-aware 构造与 `uses_allocator` 偏特化（task-20）

> 标准依据：C++14 [futures.promise]/[futures.task]/[allocator.uses]/[allocator.tag]
> 与 LWG 2095（promise/packaged_task 的 uses-allocator 构造；GCC 6.4 参考面已应用
> 该 DR）。分类：`docs/API分析/api-surface/classification/runtime.csv` A-5 共 12 行
> （6 promise + 4 packaged_task + 2 uses_allocator）。

- **实现面（C++98 诚实等价，非变参/非转发引用）**：
  - `promise<T>/<T&>/<void>`：`promise(allocator_arg_t, const Alloc&)` 用该分配器
    `allocate_shared` 分配共享状态与结果存储；allocator-extended 移动构造以
    `const tag<promise>&`（`cxx14::move(p)` 的载体）接收，只转移成员（allocator 不参与）。
  - `packaged_task<R(Args...)>`（0..8 元固定签名）：`(allocator_arg, a)` 无共享状态；
    `(allocator_arg, a, F)` 用 a 经 `allocate_shared` 分配 `_Task_state`（含存储任务）
    且 `_Task_state_base` 用同一 a 分配结果存储；`(allocator_arg, a, packaged_task&&)`
    以 `tag<packaged_task>` 载体转移；`(allocator_arg, a, const packaged_task&)` 为标准
    `= delete`，C++98 以 private 未定义声明封印（负向用例锁定）。move-only 可调用体
    走 `tag<_Fn>` 载体重载，不拷贝。
  - `uses_allocator<promise<_Res>, Alloc>` / `<packaged_task<_Res>, Alloc>`：偏特化
    `true_type`（必须定义在主模板 `detail::memory` 命名空间；`cxx14::uses_allocator`
    是同一实体的 using 转发）。
- **可观察 allocator 语义（计数分配器实测）**：`promise`/`packaged_task` 的 allocator
  前置构造各产生 2 次分配（共享状态 + 结果存储，GCC 6.4 同为 2 次）且析构后
  allocate/deallocate 配平；allocator-extended 移动构造与 `(allocator_arg, a)` 空任务
  产生 **0** 次分配（“a is not used”）。测试见 §1 #27/#28。
- **`reset()` 口径**：标准 [futures.task.members]/22 为 “as if
  *this = packaged_task(std::move(f))”——标准把新状态描述为一次普通
  `packaged_task` 构造，未规定是否沿用原分配器；本库按**唯一基准 GCC 6.4**
  （`future:1437-1460` `_Task_state::_M_reset` 以 `_M_alloc` 重建状态）**保留原
  分配器**重建状态/结果存储（`_Task_state_reset`；`_Alloc=void` 时走默认 `new`），
  旧状态（含结果存储）仍由原分配器回收。1.1.8 前曾按“默认分配重建”实现，现统一
  到 GCC 6.4 口径并可观察（分配计数 / over-aligned 结果对齐），见 §14。
- **LWG 2095 构造清单**：`(allocator_arg_t, const Allocator&)` 与
  `(allocator_arg_t, const Allocator&, promise&&/packaged_task&&)` 是该 DR 新增的
  uses-allocator 构造；`(allocator_arg_t, const Allocator&, const packaged_task&) = delete`
  同批新增，用于让 `uses_allocator` 构造协议在拷贝场景编译期失败。
- **门禁证据**：契约对账 `check_contract_refs --module concurrency`、负向
  `run_negative_tests.py`、`test_purity`/`check_test_includes`/`check_layout` 见任务回报。

### 7.5 1.1.6 C++14 constexpr 能力边界与平台依赖（B #31；task-119 登记，task-130 收口；task-159 GCC 6.4 唯一基准口径）

- **oracle 口径（task-159）**：本地 GCC 6.4 参考源码（`third_party/gcc-6.4/include/c++/6/`）是唯一统一基准；载体数值与 `~` 一律锁 GCC 6.4（`future_errc` 1/2/3/4、`launch` async=1/deferred=2 + 本库 `any=3` 扩展、`future_status` ready0/timeout1/deferred2、`cv_status` no_timeout0/timeout1；`~` 返回 `launch`、值等价 int 取反 `-2/-3/-4`（1.1.10 §16.2 更正返回类型口径；出处 `future:65-71/127-152/164-169`、`condition_variable:62`）；宿主 `::std` 仅作标准强制可观察语义（返回类型、标准类型关系等）的补充对照，不作枚举数值/表示 oracle。
- **已恢复（C++14 档，GCC 6.4 同站点）**：`mutex.hpp` 的 3 个锁标签默认构造与 3 个标签对象、`mutex()`/`once_flag()`（task-130 后）；`condition_variable.hpp` 的 `cv_status` 构造/转换；`future.hpp` 的 `future_errc`/`launch`/`future_status` 构造/转换与 `launch` 的 `& | ^ ~`（含 `_enum` 混合重载）。`thread.hpp`/`shared_mutex.hpp` 与 GCC 6.4 一致无 constexpr 站点；`&= |= ^=` 保持非 constexpr（GCC 6.4 同）。
- **平台依赖收口（task-130）**：C++14 [thread.mutex.class] 要求 `constexpr mutex() noexcept;`、[thread.once.onceflag] 要求 `constexpr once_flag() noexcept;`。GCC 6.4 `bits/std_mutex.h` 在 `__GTHREAD_MUTEX_INIT` 可用时以静态初始化 + 默认化析构（平凡）实现；本库经共享平台层三后端（`include/cxx14/detail/platform/os/{posix,win32,single}/gthread.hpp`）新增 `CXX14_GTHREAD_MUTEX_INIT`（POSIX `PTHREAD_MUTEX_INITIALIZER`、Win32 `SRWLOCK_INIT`、SINGLE `0`）与 `CXX14_GTHREAD_COND_INIT`（POSIX `PTHREAD_COND_INITIALIZER`、Win32 `CONDITION_VARIABLE_INIT`、SINGLE `0`），并在 `concurrency_backend.hpp` 新增 `mutex_init_value()`/`cond_init_value()`（constexpr 返回静态初始化拷贝）；`mutex.hpp` 以 `#if CXX14_TT_CXX14` 分支：C++14 档 `__mutex_base`/`once_flag` 改为静态初始化 + `~...() = default`（`mutex` 无显式析构），`mutex()`/`once_flag()` 标 `CXX14_DETAIL_CONSTEXPR`；C++98/C++11 档保留原运行期 `mutex_init`/`cond_init`/`*_destroy` 路径逐字不变；`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex` 不动。C++14 档 `mutex`/`once_flag` 为字面类型、可 `constexpr` 变量，且满足标准对 `is_literal_type`/`is_trivially_destructible`/`noexcept` 的要求（本机 `::std::mutex`/`::std::once_flag` 仅作补充对照，非基准）；运行期 lock/try_lock/unlock/call_once/condition_variable 行为由 `tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp:TEST(ConcurrencyConstexpr, MutexAndOnceFlagConstexprObjectsUsableAtRuntime)` 与 `桌面/tmp/cxx14-116-worker4-probes/w4_b31_probe.cpp` 覆盖。平台边界：POSIX 实测、SINGLE 实测（`-DCXX14_GTHREAD_SINGLE`）、Win32 仅编译推理（`SRWLOCK_INIT`/`CONDITION_VARIABLE_INIT` 零值语义），未在本机运行，留 lead 三机矩阵验证；**跨平台预验证（macOS/win/centos）本轮未重跑（待预验证/已知原因）**：macOS 旧预验证曾暴露 libc++ `std::launch` 的 `~` 掩码差异，现已改按 GCC 6.4 唯一基准断言、不依赖宿主 stdlib 表示（待 macOS 重跑确认）；centos/旧编译器矩阵未重跑；不引用旧预验证作为本轮通过证据。
- **标准/实现边界**：`future()`/`shared_future()` 的 GCC 6.4 constexpr 依赖其 `__shared_ptr` 默认构造 constexpr；C++14 标准未要求 constexpr，且 `future`/`shared_future` 析构非平凡，本机 `::std::future`/`::std::shared_future` 补充对照实测同样不可声明 constexpr 变量（非基准）；C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空，常量求值不可承诺。
- **测试**：`tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`（当前树实测 642 行 / 5 TEST / 149 处 static_assert / 46 处 `EXPECT_`；CONTRACT 标记在 `:490`；类名含 `CarrierValuesMatchGcc64Reference`），运行 `cxx14_test_cxx14_concurrency_concurrency_cxx14_constexpr_test` 与 `ctest -R "^cxx14_test_(unit|regression|cxx14)_concurrency_"` 全 PASS（24/24）；证据见 `docs/验证/1.1.6/concurrency.md` §6。

---

## 8. 1.0.3 公开面收缩（task-4）

- 删除 `native_t/native_create/native_join/native_detach/native_self/native_yield/native_time_t` 的 cxx14 顶层 using；实现只用 `detail::concurrency::native_*`（`__gthread_*` 是宿主内部名，不冒充公开面）。
- `execute_native_thread_routine` 移入 `detail::concurrency`（1.0.3 时为 `static`；1.1.9 task-219 改为 `inline` 弱符号以满足 inline 函数 ODR，仍只在 `detail::concurrency`、无外部 ABI，见 §15.2）。
- 标准公开成员 `thread::native_handle_type` / `native_handle()` 不变。
- 负向锁定（历史）：`tests/negative/concurrency/neg_native_names_not_exported.cpp`、`neg_execute_native_thread_routine_not_exported.cpp`。**1.1.11 复核（task-261）**：两者锁定的是 1.0.3 已移除的旧内部适配名/实现细节（`native_t`、`detail::concurrency::execute_native_thread_routine`），不属 C++14 接口契约（非 N1/N2/N3 接口类），已在 1.1.11 删除（§17.1/#20/#21）；公开面收缩事实与 `nm` 弱符号证据保留在 §15.2。
- 对账：`docs/API分析/api-surface/prune-report.md`。

## 9. 1.0.5 B 类处置（task-27，runtime 组）

> 输入：`docs/API分析/api-surface/classification/runtime.csv` 的 concurrency **B 233 行**；逐行
> disposition 见 `docs/API分析/api-surface/b-actions/runtime.csv`（`family=concurrency-*`），摘要见
> `b-actions/runtime.md` §2/§4.3。处置口径：保留 B（无升级 A 行）。

| 族 | 行数 | 处置 | 可复现边界（C++98 / platform） | 契约/测试锚点 |
|---|---:|---|---|---|
| arity（变参→0~8 元） | 131 | 保留 B | C++98 无变参模板/转发引用/`decltype`：`async`/`call_once`/`packaged_task`/`thread`/`lock`/`try_lock`/`swap` 等**0~8 元定长重载**；9 元起不提供；2~8 元非 wrapper 实参按 `const&` 转发；`async` 类函数对象需 `result_type` | #9/#10/#18/#19；正向后向 `unit/concurrency/async_test.cpp:TEST(Async, LaunchEnumPolicyZeroToEightArguments)` 等；负向新增 `tests/negative/concurrency/neg_async_nine_args.cpp`、`neg_packaged_task_nine_signature_args.cpp`、`neg_call_once_nine_args.cpp`、`neg_thread_nine_args.cpp` |
| tag 移动 | 71 | 保留 B | C++98 无右值引用/移动语义：`cxx14::tag<T>` 载体（O(1) 接管共享状态/所有权、源置空），源级需 `cxx14::move`，异常规范 `noexcept`→`throw()`/无规格；`packaged_task` 移动赋值经基类 `using _Ops::operator=` 提供 | #1/#7/#15–#18/#25/#26；`unit/concurrency/{future,promise,packaged_task,shared_future,thread}_test.cpp` 的 tag 移动/交换用例 |
| enum 模拟（`cv_status`/`future_errc`/`future_status`/`launch`） | 23 | 保留 B | C++11 `enum class` → `struct X { enum _enum; X(_enum); operator _enum(); }`：`X::enumerator` 拼写/值等价、可隐式转 `_enum/int`，但 `X` 是 struct（不可作枚举模板实参/无强类型）；`launch` 位运算与 `is_error_code_enum<future_errc::_enum>` 特化为模拟配套 | #13/#20–#22、§7.1；`unit/concurrency/future_test.cpp:TEST(FutureStatus, ScopedEnumSimulationBoundary)`（新增）、`TEST(FutureStatus, EnumeratorsDistinct)`、`TEST(LaunchPolicy, BitwiseComposition)` |
| 安全 bool（`unique_lock`/`shared_lock::operator bool`） | 7 | 保留 B | C++98 无 `explicit operator bool` → 成员函数指针安全 bool（可隐式转 `bool`，std 为 explicit） | #7/#25；`unit/concurrency/lock_test.cpp`、`unit/concurrency/mutex_test.cpp` 的安全 bool 用例 |
| 线程退出钩子 `notify_all_at_thread_exit` | 1 | 保留 B | reference 漏采；本库以线程专有数据（TSS）析构器等价实现，通知发生在线程退出阶段 | #14；`unit/concurrency/condition_variable_test.cpp`（线程退出通知用例） |

- 闭合：concurrency B `233 = 131 + 71 + 23 + 7 + 1`。
- 1.0.5 **无新增实现**；未把 9 元上限/tag 载体/enum 模拟近似冒充 A。

## 10. 1.0.7 A 类复审修复（runtime 组，task-33）

1.0.7 A 复审对 runtime 组 439 条 A 行逐条复核（命名/用法/参数/返回/运行时效果/异常/并发语义 vs C++14 std），
其中 concurrency 侧发现 4 类「拷贝封印只封了拷贝构造、未封隐式拷贝赋值」的实现缺陷，均已修复：

| 缺陷 | 契约点 | 症状（修复前） | 修复 | 负向证据 |
|---|---|---|---|---|
| BUG-CONCURRENCY-003 | #17 promise 三形态 | `promise<int> a, b; a = b;` 可编译（隐式拷贝赋值共享 shared_ptr 状态），std 为 `= delete` | `future.hpp` 三形态补 `promise &operator=(const promise &);` private 未定义 | `negative/concurrency/neg_promise_copy_assign.cpp` |
| BUG-CONCURRENCY-004 | #18 packaged_task 0~8 元九特化 | `packaged_task<R(...)> a, b; a = b;` 可编译；std `= delete` | 九特化补 `packaged_task &operator=(const packaged_task &);` private 未定义 | `negative/concurrency/neg_packaged_task_copy_assign.cpp` |
| BUG-CONCURRENCY-005 | #7 unique_lock | `unique_lock<mutex> a(m), b(m); a = b;` 可编译并浅拷贝指针/owns 标志；std `= delete` | `mutex.hpp` 补 `unique_lock &operator=(const unique_lock &);` private 未定义 | `negative/concurrency/neg_unique_lock_copy_assign.cpp` |
| BUG-CONCURRENCY-006 | #25 shared_lock | 同 unique_lock（`shared_mutex.hpp`） | 补 `shared_lock &operator=(const shared_lock &);` private 未定义 | `negative/concurrency/neg_shared_lock_copy_assign.cpp` |

复核口径与结论：

- **copy 封印类 A 行**（reference `= delete` → 本库 private 未定义）：修复后 9 条 copy ctor/assign 行（thread/mutex/cv/once_flag/promise/packaged_task/locks）全部编译期拒绝，与 std 一致；`future` 的拷贝是**公开 auto_ptr 风格转移**（B 类边界 #15，非缺陷），故 6 条 future copy 行在 a-review 中登记为 B（不得继续标 A）。
- **tag 移动类行**（`promise` allocator-extended move ctor 3 条、`packaged_task` allocator-extended move ctor 1 条、`packaged_task` 变参类行 1 条、`thread` 变参类行 1 条）按 b-actions「tag 移动 / 变参→0~8 元」既有 B 口径复核并登记为 B，不在 A 计数内继续保留。
- 其余 A 行（默认构造/析构/noexcept→throw()、get/share/swap/valid/reset、condition_variable wait_until、shared_timed_mutex try_lock_until、launch 位运算、uses_allocator 特化、allocator-aware 构造）通过 std 对拍探针（future/promise/packaged_task/future_status/future_errc 值、wait_for 状态、once_flag、mutex/lock 行为）与既有 59 项 runtime 单测/回归/集成全绿验证为语义等价。

## 11. 1.0.8 B 类收口（runtime 组，task-36）

> 输入：1.0.5 `b-actions/runtime.csv` 的 concurrency B 233 行 + 1.0.7 降 B 13 行（concurrency 部分）；
> 逐行处置见 `docs/API分析/api-surface/b-review/runtime.csv`（runtime 组 516 行）与 `b-review/runtime.md`。

| 项 | 行数 | 1.0.8 处置 | 证据 |
|---|---:|---|---|
| future 拷贝赋值（runtime row 311/312/1103，1.0.7 降 B） | 3 | **升级 A**：`future& operator=(const future&)` 改 private 未定义声明封印（与 std `= delete` 同为编译期拒绝）；类型内转移用 tag 赋值 | `tests/negative/concurrency/neg_future_copy_assign.cpp`；`unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)`（tag 赋值转移）；`cxx14::swap` 泛型（tag 移动）不受影响 |
| future 拷贝构造（runtime row 249/252/1065，1.0.7 降 B） | 3 | **保留 B**：C++98 return-by-value（`future<int> f = p.get_future();`）要求拷贝构造可访问（`private` 实测编译失败），只能保留公开 auto_ptr 风格转移；std 为 `= delete` | `unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)`；头注释 `future.hpp` `future(const future&)` |
| promise/packaged_task allocator-extended tag 移动构造（row 294/298/300/302，1.0.7 降 B） | 4 | **保留 B（边界收窄）**：`&&` 形参 → `const tag<T>&` 载体（C++98 无右值引用）；promise 三形态**纯 tag 移动构造补 `throw()`**（对齐 std `noexcept`） | `unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)`；`...PackagedTaskAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)` |
| `future::swap`/`shared_future::swap` 成员扩展（row 888/897，1.0.7 降 B） | 2 | **保留 B（标准成员判定更正）**：C++14 `[futures.unique_future]`/`[futures.shared_future]` 均**无成员 swap**（GCC 6.4 头无公开 swap；libstdc++ 15 实测 `a.swap(b)` 编译失败）；本库为非标准扩展，语义为共享状态交换 | 契约 #30；`unit/concurrency/future_test.cpp:TEST(Future, TagMoveSwapForms)`；`unit/concurrency/shared_future_test.cpp:TEST(SharedFuture, TagMoveAndSwapForms)`（自交换/状态互换/`cxx14::swap` 回交换） |
| `packaged_task<R(Args...)>` 变参 → 0~8 元九特化（row 1061，1.0.7 降 B） | 1 | **保留 B**：C++98 无变参类模板，arity 上限 8 | 负向 `neg_packaged_task_nine_signature_args.cpp` |
| 其余 B 族（arity 131 / tag 移动 71 / enum 模拟 23 / 安全 bool 7 / 线程退出钩子 1 等） | 220 | **保留 B**（逐行复核边界可复现，无新 bug） | 见 `b-review/runtime.csv` 逐行 `evidence`/`test_ref`；负向 4 条 arity 上限 |

- 闭合（concurrency）：B 233（1.0.5）+ 13（1.0.7 降 B）= **246**；1.0.8 = **3 upgrade-a + 3 fix-b + 240 keep-b = 246**。
- **不冒充 A**：tag 移动/arity/枚举模拟/成员 swap 扩展均保留 B；升级 A 仅 future 拷贝赋值（编译期拒绝等价）与（chrono）`duration()` 默认构造。
- 1.0.8 代码改动（concurrency 仅 `include/cxx14/concurrency/future.hpp`）：future 拷贝赋值封印（+3 行净）、promise 三形态 tag 移动构造补 `throw()`（同行）；未改 1.0.4/1.0.5/1.0.7 已实现 A 语义。
- 文档更正：`extra-audit.md` §「future::swap/shared_future::swap 标准成员（libc++ 明确声明）」判定**有误**（libc++ 源码同位置为 `_M_swap`/`promise::swap`，非 `future` 公开成员）；1.0.8 以 `b-review/runtime.md` §3 记录更正，extra-audit 文件按写作用域未改，交 lead 决定是否同步。


## 12. 1.1.6 constexpr / auto / 返回类型轮（task-119 + task-130，constexpr/auto/返回类型族）

> 报告：`docs/验证/1.1.6/concurrency.md`。任务分两轮：task-119 只读审计 6 个公开头后改 `include/cxx14/concurrency/{mutex,condition_variable,future}.hpp` 的 constexpr 标注与 `launch::_enum` 值域补位，并登记 `mutex()`/`once_flag()` 平台依赖未达（B #31）；task-130 经 lead 裁决在 1.1.6 内收口 B #31，改共享平台层三后端 gthread 头、`concurrency_backend.hpp` 与 `mutex.hpp` 的 C++14 静态初始化路径（见 §12.5）。两轮均不改控制流、成员布局、ABI 与 `noexcept` 语义。

### 12.1 修改明细

| 文件 | 变更 | 站点（修改后） |
|---|---|---|
| `mutex.hpp` | 3 个锁标签默认构造标 `CXX14_DETAIL_CONSTEXPR`；3 个标签对象标 `static const CXX14_DETAIL_CONSTEXPR` | `defer_lock_t()`/`try_to_lock_t()`/`adopt_lock_t()`（420-435）；`defer_lock`/`try_to_lock`/`adopt_lock`（439-445） |
| `condition_variable.hpp` | `cv_status` 构造与 `operator _enum()` 标 `CXX14_DETAIL_CONSTEXPR` | `__cv_detail::cv_status`（59-60） |
| `future.hpp` | `future_errc`/`launch`/`future_status` 构造与 `operator _enum()` 标 `CXX14_DETAIL_CONSTEXPR`；`launch` 的 4 个位运算（与/或/异或/取反）与 10 个 `_enum` 混合重载标 `CXX14_DETAIL_CONSTEXPR`；`launch::_enum` 增 `_all_bits = -1` | `future_errc`（111-112）、`launch`（217-218、223-322；`_all_bits` 214）、`future_status`（333-334） |

C++14 档 `CXX14_DETAIL_CONSTEXPR` 经 `platform.hpp` → `detail/platform/compiler/constexpr_spec.hpp` 展开为 `constexpr`；C++11/C++98 档为空（`noexcept`/`CXX14_DETAIL_NOEXCEPT` 与本轮改动无关，未动）。

### 12.2 新增对拍测试

`tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`（当前树实测 642 行，5 个 TEST，149 处 static_assert，46 处 `EXPECT_`；类名 `CarrierValuesMatchGcc64Reference`）：
- 锁标签/`cv_status`/`future_errc`/`future_status`/`launch` 字面类型与常量求值；载体数值与 `~` 锁定**本地 GCC 6.4 参考源码**（`future_errc`=1/2/3/4、`launch` async=1/deferred=2 + 本库 `any=3` 扩展、`future_status`=ready0/timeout1/deferred2、`cv_status`=no_timeout0/timeout1；`future:65-71/127-152/164-169`、`condition_variable:62`），宿主 `::std` 仅作标准强制可观察语义的补充对照，不作枚举数值基准；
- `launch` 的 `& | ^ ~`、`_enum` 混合重载与 `~async=-2`/`~deferred=-3`/`~any=-4` 常量结果校验（`~` 返回 `launch`、值等价 int 取反 `-2/-3/-4`，与本地 GCC 6.4 `future:151-152` 同口径；1.1.10 §16.2 更正返回类型口径；不依赖宿主 stdlib 的 `launch` 底层表示）；`c_l_xor` 期望 2；
- `future`/`shared_future` `get()` 三形态、`share()`、`valid()`、`wait_for`/`wait_until`、`future_error`/`future_category`/`make_error_code`、launch 运算、锁/线程/条件变量代表性返回类型 `decltype`/`is_same` 对照（标准强制返回类型；本地 GCC 6.4 参考源码 + 本机 `::std` 补充对照）；
- 运行期不依赖宿主 `::std` 实现定义表示：`CarrierValuesMatchGcc64Reference` 直接断言 GCC 6.4 常量（`future_errc` 1/2/3/4、`launch` 1/2/3、`~` -2/-3/-4、`future_status` 0/1/2、`cv_status` 0/1）；`FutureErrcValuesInObservableError` 断言 `code().value()` 1/2/3/4 与 `broken_promise`=`4`；`FutureStatusInObservableWait` 的 `wait_for` 用 `cxx14::chrono::milliseconds(0)`（`#include <chrono>` 在 `:51`）；
- 运行期验证 constexpr 标签对象驱动 `unique_lock`（`defer_lock`/`try_to_lock`/`adopt_lock`）、载体运行期取值、`future_status` 在真实 `wait_for` 中的可观察值、`broken_promise` 触发 `future_error` 的 error code 值。
- `mutex`/`once_flag`（task-130 后）：C++14 字面类型/平凡析构/`noexcept` 满足标准要求（本机 `::std` 补充对照一致）、`constexpr` 变量与运行期 lock/try_lock/unlock/call_once（`MutexAndOnceFlagConstexprObjectsUsableAtRuntime`）。

`// CONTRACT: concurrency:31` 标记位于 `tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp:490`（`TEST(ConcurrencyConstexpr, ConstexprTagsDriveScopedLocks)` 前）。

### 12.3 未达项与跨模块依赖（B #31）

- **`mutex()`/`once_flag()` constexpr（P0 平台依赖，task-119 未达 → task-130 已收口，见 §12.5）**：规范依据 [thread.mutex.class]/[thread.once.onceflag]；GCC 6.4 以 `__GTHREAD_MUTEX_INIT`/`__GTHREAD_ONCE_INIT` 静态初始化 + 平凡析构实现。task-119 时本库三套 OS 后端（`posix`/`win32`/`single` 的 gthread 头）只有运行期 `mutex_init`/`cond_init` 函数、无可用的静态初始化宏与能力位；`mutex` 基类 `__mutex_base` 与 `once_flag` 析构非平凡（C++98 无 `= default`），故当时登记 B #31 并上报 lead；task-130 经 lead 授权后已按 §12.5 完成改造。
- **`future()`/`shared_future()`（标准/实现边界）**：C++14 标准未要求 constexpr；GCC 6.4 之所以 constexpr 依赖其 `__shared_ptr`/`__shared_count` 默认构造 constexpr；本库 `future`/`shared_future` 析构非平凡，本机 `::std::future`/`::std::shared_future` 补充对照实测同样不可声明 constexpr 变量（非基准），故不标 constexpr。
- **C++11 档**：`CXX14_DETAIL_CONSTEXPR` 为空（设计边界），常量求值不可承诺；C++98 编译/运行语义零变化。

### 12.4 验证与门禁

- 探针（基线红→修复绿）/6 组合标准模式/24 个 concurrency 测试二进制/负向 26 条/`test_purity`/`check_contract_refs`/`check_test_includes`/`check_license_headers`/`check_layout`/`check_platform_guard`/`check_api_guard` 实测命令与输出见 `docs/验证/1.1.6/concurrency.md` §6，此处以该报告为准。

### 12.5 task-130（B #31 收口）：C++14 `mutex()`/`once_flag()` 静态初始化改造

> lead 裁决（m01504）：B #31 在 1.1.6 内做；写域：三 OS gthread 头、`concurrency_backend.hpp`、`mutex.hpp`、`tests/cxx14/concurrency/`、`docs/test-contract/concurrency.md`、`docs/验证/1.1.6/concurrency.md`；不碰 smart_ptr/其它模块、不 commit。

| 文件 | 变更 | 站点（修改后） |
|---|---|---|
| `include/cxx14/detail/platform/os/posix/gthread.hpp` | 新增 `CXX14_GTHREAD_MUTEX_INIT`=`PTHREAD_MUTEX_INITIALIZER`、`CXX14_GTHREAD_COND_INIT`=`PTHREAD_COND_INITIALIZER`（附注释；保留 `CXX14_GTHREAD_ONCE_INIT` 与递归互斥初始化函数） | `ONCE_INIT` 宏后 |
| `include/cxx14/detail/platform/os/win32/gthread.hpp` | 新增 `CXX14_GTHREAD_MUTEX_INIT`=`SRWLOCK_INIT`、`CXX14_GTHREAD_COND_INIT`=`CONDITION_VARIABLE_INIT`（SRWLOCK/CONDITION_VARIABLE 零值语义；递归互斥仍函数式初始化） | `ONCE_INIT` 宏后 |
| `include/cxx14/detail/platform/os/single/gthread.hpp` | 新增 `CXX14_GTHREAD_MUTEX_INIT`=`0`、`CXX14_GTHREAD_COND_INIT`=`0` | `ONCE_INIT` 宏后 |
| `include/cxx14/detail/platform/os/concurrency_backend.hpp` | 新增 `static CXX14_DETAIL_CONSTEXPR native_mutex_type mutex_init_value()`（`:200-205`）、`static CXX14_DETAIL_CONSTEXPR native_cond_type cond_init_value()`（`:207-212`）：返回静态初始化宏副本；C++98/C++11 下宏空仍可作普通 mem-init 函数 | `mutex_init` 前 |
| `include/cxx14/concurrency/mutex.hpp` | `#if CXX14_TT_CXX14` 分支：C++14 档 `__mutex_base()` 静态初始化 + `~__mutex_base() = default`（`:92-100`）、`mutex()` `CXX14_DETAIL_CONSTEXPR` 且无显式析构（`:124-130`）、`once_flag()` 静态初始化三成员 + `~once_flag() = default`（`:1101-1110`）；`#else` 原运行期 `mutex_init`/`cond_init`/`*_destroy` 路径逐字保留（`:101-110`、`:1111-1124`）；`recursive_*`/`timed_*` 不动 | `:92-110`、`:124-130`、`:1101-1124` |

- **规范边界**：C++14 档 `mutex`/`once_flag` 为字面类型（`is_literal_type`）、`is_trivially_destructible` 为真、`noexcept` 构造满足标准要求（本机 `::std::mutex`/`::std::once_flag` 仅作补充对照），可声明 `constexpr cxx14::mutex`/`constexpr cxx14::once_flag` 变量；C++98/C++11 档行为/布局与改造前一致（运行期 init/destroy 路径）。
- **平台验证范围**：POSIX（默认）与 SINGLE（`-DCXX14_GTHREAD_SINGLE`）在本机 g++/clang++ 实测（`桌面/tmp/cxx14-116-worker4-probes/w4_b31_probe.cpp`、`w4_b31_modes.cpp` 及多模式回归 12 组合）；Win32 仅按 `SRWLOCK_INIT`/`CONDITION_VARIABLE_INIT` 零值语义做编译推理，未在本机运行，留 lead 三机矩阵复测。
- **规范门禁**：业务头 `#if CXX14_TT_CXX14` 属 `platform_guard` R5+ 白名单能力宏（编译器/标准能力分支），仅用于 `mutex.hpp` 分支选择；未在业务头引入 `CXX14_GTHREAD_*`/`_WIN32`/`__cplusplus` 等身份或平台分支。
- **证据**：基线 `constexpr cxx14::mutex`/`once_flag` 报 not literal（`mutex`/`once_flag` 非平凡析构）→ 修复后 g++/clang++ C++14 编译+运行 rc=0；`tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`（当前树实测 642 行，5 TEST / 149 处 static_assert，CONTRACT 标记 `:490`，含 `MutexAndOnceFlagConstexprObjectsUsableAtRuntime`）；24/24 concurrency ctest、26/26 负向、门禁结果见 `docs/验证/1.1.6/concurrency.md` §6。

### 12.6 task-159：GCC 6.4 唯一基准口径与当前测试实测同步

- **口径**：本契约与 `docs/验证/1.1.6/concurrency.md` 统一写明「本地 GCC 6.4 参考源码（`third_party/gcc-6.4/include/c++/6/`）是唯一统一基准」；废弃「宿主 libstdc++ 15 作对照 oracle」「libc++ 掩码差异所以不跨 stdlib 对拍」等旧表述；宿主 `::std` 仅作标准强制可观察语义（返回类型、标准类型关系等）的补充对照，不作枚举数值/实现定义表示基准。
- **数值锁定（以本地 GCC 6.4 源码为准）**：`launch` async=1/deferred=2（`future:127-131`；`any=3` 为本库 `async|deferred` 扩展，GCC 6.4 无 `any` 名）；`~` 返回 `launch`、值等价 int 取反 `-2/-3/-4`（`future:151-152`；1.1.10 §16.2 更正返回类型口径）；`future_errc` 1/2/3/4（`future:65-71`）；`future_status` ready0/timeout1/deferred2（`future:164-169`）；`cv_status` no_timeout0/timeout1（`condition_variable:62`）。
- **当前测试实测（本树，`tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`，15:54 版）**：642 行、5 TEST（`:491/:532/:566/:580/:616`）、149 处 `static_assert`（分节 21/7/8/8/38/67）、46 处 `EXPECT_`、`// CONTRACT: concurrency:31` 在 `:490`；`#include <chrono>` 在 `:51`；运行期类 `CarrierValuesMatchGcc64Reference`（原 `CarrierValuesMatchStdAtRuntime` 更名）；`FutureErrcValuesInObservableError` 断言 1/2/3/4 与 `broken_promise=4`；`c_l_xor` 期望 2。注：task-159 初稿中的 638 行/`:486` 是 15:50 快照，lead 15:54 补参考口径注释并加 `#include <chrono>` 后当前树为 642 行/`:490`（lead 15:57 消息已确认），本节与报告按当前树实测同步。
- **复跑证据**：`ninja -C 桌面/tmp/cxx14-116-worker4 -j1 cxx14_test_cxx14_concurrency_concurrency_cxx14_constexpr_test` rc=0；直接运行 5/5 PASS；`ctest` 该目标 Passed；`clang++` 严格编译+链接+运行 5/5 PASS；`ctest` 24 个 concurrency 目标 24/24 PASS；`test_purity --module concurrency --gate` 16 项 FAIL 0；`check_test_includes` PASS；`check_contract_refs --module concurrency` 5 项 FAIL 0；`git diff --check` rc=0（日志见 `桌面/tmp/cxx14-116-worker4-probes/logs/task159-*.log`）。
- **跨平台预验证**：macOS/win/centos 预验证本轮未重跑（待预验证/已知原因）；Win32 仅编译推理、未实机；不引用旧预验证结果作为本轮通过证据。

## 13. 1.1.7 virtual / override / final 复核（task-165，worker-4）

> 报告：`docs/验证/1.1.7/concurrency.md`。范围：6 个公开头 `include/cxx14/concurrency/{concurrency,condition_variable,future,mutex,shared_mutex,thread}.hpp`；判定口径 `接口属性审查范围.md` §4、`docs/1.1.7计划书.md` §P0。**1.1.6 B#31 结论保持**：`mutex()`/`once_flag()` C++14 字面类型 + 平凡析构（`is_literal_type` 真）、`future()`/`shared_future()` 标准未要求 constexpr 且析构非平凡（不可声明 constexpr 变量），两类边界均未改动。

### 13.1 修改明细（仅标注，无行为/布局/ABI/异常规范变化）

| 文件 | 变更 | 站点（修改后） |
|---|---|---|
| `future.hpp` | 补 `CXX14_DETAIL_OVERRIDE` 31 处；内部类补 `CXX14_DETAIL_FINAL` 11 处 | override：`__future_category::name/message`（143/145）、`future_error` 析构/`what`（190/192）、`_Result` 析构（633）、`_Result<_Res>::_M_destroy`（664）、`_Result<_Res&>::_M_destroy`（875）、`_Result<void>::_M_destroy`（884）、9 个 `_Task_state` 特化的 `_M_run`/`_M_reset`（1388/1402 … 2036/2050）、`_Deferred_state::_M_complete_async`/`_M_is_deferred_future`（2142/2150）、`~_Async_state_commonV2`/`_M_complete_async`（2156/2158）、`~_Async_state_impl`（2294）；final：`_Task_state` 9 元数特化（1351/1438/1519/1600/1681/1762/1843/1924/2005）、`_Deferred_state`（2073）、`_Async_state_impl`（2172）；`_Async_state_commonV2` 非 final（`_Async_state_impl` 基类） |
| `mutex.hpp` | 补 `CXX14_DETAIL_OVERRIDE` 9 处 + 1 段审计注释 | `_Call0.._Call8::_M_run`（1221/1230/1241/1253/1267/1284/1302/1322/1344）；`__once_detail::_Callable_base` 虚析构（1176）为基类非 override 站点，`1173-1175` 为 C++98 析构规范审计注释 |
| `thread.hpp` | 补 `CXX14_DETAIL_OVERRIDE` 1 处 | `_State_impl::_M_run`（462；`_State` 基类 `virtual void _M_run() = 0` 在 148） |
| `condition_variable.hpp` / `shared_mutex.hpp` / `concurrency.hpp` | 无（无可标注虚函数） | — |

- 宏来自 T0 `detail/platform/compiler/override_spec.hpp`（`CXX14_DETAIL_OVERRIDE`=C++14+ `override`；`CXX14_DETAIL_FINAL`=C++14+ `final`；C++98/C++11 为空），经 `platform.hpp` 传递；业务头零 `#if __cplusplus`/零平台身份宏。
- `_Result` 非 final（`_Result<_Res&>`/`_Result<void>` 派生）；`_Callable_base`/`_Task_state_base`/`_State` 保留多态基类/派生结构；`_Deferred_state`/`_Async_state_impl`/`_Task_state` 为内部实现类，final 仅编译期保护、不改公开 API。`thread::_State` 为 `thread` public 段历史嵌套实现名，保留未动。

### 13.2 审计结论

- 公开多态类：`future_error`（`future.hpp:178`，虚析构 `noexcept`，`what()` 覆写 `std::exception`，可达基类 `logic_error`/`exception`）；`error_category`（`future_category()` 返回其引用；error 模块审计范围）—— 二者 1.1.7 面完整，`future_error` 拷贝可构造/可赋值、`is_final` 为假；`future_error` 非 final 允许用户派生覆写 `what()`。
- 23 个公开非多态类型（mutex 族/once_flag/cv/cv_any/shared_timed_mutex/lock_guard/unique_lock/shared_lock/thread/promise/future/shared_future/packaged_task/launch/future_errc/future_status/cv_status/3 标签）trait 对拍 `!is_polymorphic`；5 类标准布局（mutex 族+cv）trait 对拍；`_Future_result`/`_State_base`/`_Task_state` 等内部多态基类不进入公开面。
- 访问控制：公开多态类的虚析构均为 public；`error_category::name()/message()` 纯虚保持 public 且类保持抽象；`_Callable_base` 位于 `mutex.hpp` 内部命名空间 `__once_detail`；`_State`/`_Task_state_base` 为内部类（`thread::_State` 历史嵌套名例外，见 B 登记）。
- override 缺口（`-Wsuggest-override` 基线，HEAD 行号；future/thread 与当前一致，mutex 较当前少 3 行）：修前 concurrency **110 条 warning / 36 告警站点**（future 27 + mutex 9；thread 0，因 `thread.hpp:18-20` `#pragma GCC system_header` 屏蔽；4 个 future 析构覆写与 thread 1 个覆写不触发该告警；`_Callable_base` 基类析构非 override 站点）；修后 g++ `-Wsuggest-override` 0 warning、clang++ `-Winconsistent-missing-override` 0 warning。41 个 override 站点全部显式标注并由 C++14 编译器校验签名/返回型/异常规范。

### 13.3 新增测试与证据

- `tests/cxx14/concurrency/concurrency_cxx14_override_final_test.cpp`（441 行，5 TEST，47 `EXPECT_`，52 处 `static_assert`，4 个 `// CONTRACT: concurrency:20` 标记）：公开多态面 trait 与运行期虚派发（`future_error`/`error_category`/`logic_error`/`exception` 引用与指针；broken_promise 传递）、用户 `final` 派生类 `user_future_error final : cxx14::future_error` 与 `user_error_category final : cxx14::error_category` 的 `override` 覆写/多态删除/析构计数、用户 `final` 调用对象经 `thread`/`call_once`/`packaged_task`/`async` 路径（`final_counter` 带 `result_type`）。
- `tests/unit/concurrency/future_polymorphism_test.cpp`（258 行，5 TEST，5 个 `// CONTRACT: concurrency:20` 标记，C++98 `throw()` 覆写语法）：base 引用/多态删除/broken_promise/用户派生 `future_error`/用户派生 `error_category`/`future_category` 虚派发。
- 证据（本机 `g++ 15.2.0`/`clang++ 22.1.2`，严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`，独立构建 `/tmp/cxx14-117-worker4`，探针/日志 `/home/wpx/桌面/tmp/cxx14-117-worker4-probes/`）：新 TU 严格档 rc=0；6 模式运行探针 6/6 rc=0；`ctest -R "^cxx14_test_(unit|regression|cxx14)_concurrency_"` **26/26 二进制 PASS**（unit 19 TU/224 TEST、regression 3 TU/11 TEST、cxx14 4 TU/29 TEST 全绿）；负向 26/26 PASS（g++ 与 clang++）；1.1.6 B#31 探针保持（literal mutex/once_flag rc=0；`constexpr future/shared_future` 拒绝 rc=1）；门禁 `test_purity` 16/16、`check_contract_refs`、`check_test_includes`、`check_license_headers`、`check_layout`、`platform_guard` 10/10、`api_guard` PASS；详见 `docs/验证/1.1.7/concurrency.md` §7、§8。

### 13.4 B 类边界登记（未改）

| 编号 | 边界 | 处置/证据 |
|---|---|---|
| B-1 | C++98/C++11 无 `override`/`final` 编译期检查（`CXX14_DETAIL_OVERRIDE/FINAL` 宏空，B 类；C++14 档生效） | 保持；C++98 单测仍用 `throw()` 覆写语法运行验证 |
| B-2 | `-Wsuggest-override` 不覆盖析构覆写（future 4 处 dtor）与 `system_header` 头（thread 1 处）；该 5 站点由显式 `override` 关键字/编译器校验，不由告警探针计数 | 报告 §7 如实登记；非库缺陷 |
| B-3 | `_Callable_base` 为 C++98 `call_once` 状态包装的模拟载体（GCC 6.4 无对应；1.1.5 B-6 沿用）：C++14 隐式 `noexcept` 对齐 std/宿主，C++98 显式 `CXX14_DETAIL_NOEXCEPT`（`throw()`）为宏边界；用户调用对象析构 `throw` 的 `call_once` 在 C++14 与宿主行为一致被编译器拒绝 | 不改（避免与 GCC 6.4 C++98 形态分叉）；证据见报告 §5 |
| B-4 | `thread::_State` 为 `thread` public 段历史嵌套实现名（标准无此名） | 保留；不属公开 API；不作为 final 标注对象（`_State_impl` 派生） |
| B-5 | 1.1.6 B#31 平台/标准边界沿用：mutex/once_flag 字面类型（POSIX/SINGLE 实测、Win32 编译推理）、future/shared_future 非字面（标准未要求 constexpr） | 未改；见 §12.5/§12.3 |

## 14. 1.1.8 标准属性 / 对齐 / TLS 审查（task-190，worker w118b-7）

审计范围：concurrency 6 个公开头（`include/cxx14/concurrency/{concurrency,condition_variable,future,mutex,shared_mutex,thread}.hpp`），基准为本地 GCC 6.4（`third_party/gcc-6.4/include/c++/6/` 与 `bits/functexcept.h`），宿主 `::std` 仅作标准强制可观察语义补充。报告全文（9 节、真实命令与结果）见 `docs/验证/1.1.8/concurrency.md`。

### 14.1 标准属性（`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`）

- `[[noreturn]]`（A，行 #32）：`cxx14::__throw_future_error(int)` 是 future 异常唯一抛出助手；C++14 标准属性经 `CXX14_NORETURN`（`include/cxx14/detail/platform/compiler/attributes.hpp`，T0 维护，本模块只读引用）在声明（`future.hpp:603`）与定义（`future.hpp:4907`）同标；GCC 6.4 `bits/functexcept.h:101` 同名助手带 `__attribute__((__noreturn__))`。`noexcept` 交互：该助手自身抛 `future_error`、不是 `noexcept`，`[[noreturn]]` 不改变异常规范、不给调用方 `noexcept` 承诺；`future_error` 析构/`what()`/`code()` 的 `CXX14_DETAIL_NOEXCEPT`（C++14 `noexcept` / C++98 `throw()`）保持不变（1.1.7 结论不回退）。`-Wreturn-type` 守卫：命名空间内 `no_return_future_error()` 仅调用该助手，声明点缺 `[[noreturn]]` 时严格档编译失败。
- `[[deprecated]]`：concurrency 公开面 0 个废弃 API、源码 0 命中；无消费点，不新增宏（C-2）。
- `[[carries_dependency]]`：concurrency 无 `memory_order_consume`/`kill_dependency` 依赖链、源码 0 命中；无消费点，不新增宏（C-3）。

### 14.2 对齐（结果存储 / 控制块 / 同步对象 / i386 ABI）

- 同步对象：公开 mutex 族 / `once_flag` / `condition_variable` / `condition_variable_any` / `shared_timed_mutex` 的 `alignof` 与 `cxx14::alignment_of` 对拍；x86_64 实测 8、i386（`-m32`）实测 4，与各自 ABI 的 pthread 类型一致，不劣于 `::std`。
- 结果存储（P0）：旧 `_Result<_Res>` 手写 `union _Bulk { char _M_bytes[sizeof(_Res)]; long double _M_align_ld; void *_M_align_p; }`（x86_64 对齐 16、i386 对齐 4），对 over-aligned 结果不保证对齐；1.1.8 改为 `::cxx14::detail::aligned_buffer<_Res>`（`future.hpp:633`），底层 `cxx14::aligned_storage<sizeof(_Res), alignment_of<_Res>::value>`，对齐 = `alignof(_Res)`，支持 1..256 桶（`include/cxx14/detail/platform/support/aligned_buffer.hpp`）。`_Result<_Res&>`/`_Result<void>` 无值存储，不受影响。
- `packaged_task::reset()`（P0）：旧实现 `new _Task_state<_Fn, _Alloc, _Res()>(cxx14::move(_M_fn))` 走非 allocator 构造，丢失原分配器；1.1.8 改为 `_Task_state_reset<_Fn, _Alloc>::_M_make`（`_Alloc=void` 走 `new`，非 void 走 `allocate_shared` 用原分配器），与 GCC 6.4 `future:1437-1460` 的 `_M_reset` 同口径。可观察：allocator-aware + 64 对齐分配器下 `reset()` 后结果地址仍 `%64==0`，allocate/deallocate 配平。
- 默认 `new` 路径：C++14 无 over-aligned `operator new`，`new _Result<_Res>` / `new _Task_state` 只保证 `max_align_t`（x86_64 16 / i386 4）；`alignas(64)` 结果在默认路径不承诺对齐，须走 allocator-aware + 对齐分配器（B-1）。
- 256 桶上限：`aligned_storage` 主模板只声明不定义，`alignas(512)` 结果实例化 `promise<Over512>` 在 `type_traits.hpp:5559` 编译期拒绝（g++ `invalid use of incomplete type`；clang++ `implicit instantiation of undefined template`）；`alignment_of<Over512>` 仍如实报告 512 不封顶。负向 #22（原 #27）锁定（B-2/#34）。
- i386 ABI：本机 `-m32` 严格档编译/运行（结果 64 对齐 `&result % 64 == 0` 实测通过；x86_64/i386 的 `alignof` 差异按 ABI 如实登记）；Win32/MSVC 未实机，仅编译推理。

### 14.3 TLS（公开面 + 内部载体）

- 公开面：concurrency 6 头无 `thread_local` 公开 API、无 `__thread`/TLS 声明（`thread.hpp` 仅注释提及）；不新增公开 TLS API 与无消费点宏（C-1）。
- 内部载体：仅 `notify_all_at_thread_exit` 每线程退出链——POSIX `pthread_key_t`（`detail/concurrency/platform/gthread.hpp:61`，`pthread_key_create/setspecific/getspecific`）、Win32 `FlsAlloc`（`gthread.hpp:416-475`，带回调；`FlsFree` 不触发回调，退出回调由线程退出链约定）、`CXX14_GTHREAD_SINGLE` 桩（`single/gthread.hpp:67,97-116` 的 `int` 载体）；退出链在 `condition_variable.hpp:500-545` 用 `__cv_at_exit_arg`/`__cv_at_exit_push` 每线程独立建立/释放；库内跨线程数据经 native handle/共享状态，不用 `__thread`/`thread_local`。
- 语义证据：`condition_variable_test.cpp:575/595` 既有 2 项 + 新 TU `ThreadExitNotifyChainsArePerThread`（顺序两阶段、每线程独立注册/退出；C 类行按门禁规则不挂 `CONTRACT` 标记）；TSan 无告警。
- 平台差异（B，未实机）：Win32 `FlsAlloc` 路径为编译推理/既有 B 登记，未实机；SINGLE 桩仅单线程退化。

### 14.4 B/C 登记汇总

| 编号 | 类别 | 边界 | 处置/证据 |
|---|---|---|---|
| B-1 | B | 默认 `new` 路径 over-`max_align_t` 结果不保证对齐（C++14 无 over-aligned `operator new`） | 登记；over-aligned 结果须走 allocator-aware + 对齐分配器（测试 `AllocatorAware*`）；标准不要求默认路径支持 |
| B-2 | B | `aligned_storage` 对齐桶上限 256（1..256 可承载，over-256 编译期拒绝） | 行 #34；负向 #22（原 #27）；`type_traits` 跨模块边界（未改共享头） |
| B-3 | B | C++98/C++11 档 `CXX14_NORETURN` 回退 `__attribute__((noreturn))`/`__declspec(noreturn)`；MSVC 仅编译推理未实机 | 三组合实测（GNU/Clang）；Win32/MSVC 未实机 |
| B-4 | B | `aligned_storage`/`alignment_of` 的 i386/Win32 ABI 差异 | i386 `-m32` 实测；Win32 未实机 |
| C-1 | C | 公开 TLS API 不提供（无 `thread_local` 库接口） | 行 #35；不新增 |
| C-2 | C | `[[deprecated]]` 无消费点 | 不新增宏；登记 |
| C-3 | C | `[[carries_dependency]]` 无消费点 | 不新增宏；登记 |

### 14.5 门禁与不回退

- 1.1.6 B#31 不回退：`mutex()`/`once_flag()` C++14 `constexpr`/静态初始化探针保持（g++ 15.2 / clang++ 22.1.2 rc=0）；`future`/`shared_future` 非字面类型边界保持。
- 1.1.7 override/final 不回退：`concurrency_cxx14_override_final_test`、`future_polymorphism_test` 等全绿；`_Result`/`_Task_state` 虚函数标注保持。
- 门禁：负向 27/27、`check_contract_refs`、`test_purity --gate`、`coverage_report --module concurrency --gate`、独立 cmake/ninja ctest 27/27 均 PASS（以最终命令输出为准，见报告 §7）。

## 15. 1.1.9 声明与链接审查（task-219，worker w118b-3）

审计范围：concurrency 6 个公开头（`include/cxx14/concurrency/{concurrency,condition_variable,future,mutex,shared_mutex,thread}.hpp`），基准为本地 GCC 6.4（`third_party/gcc-6.4/include/c++/6/`），宿主 `::std` 仅作标准强制可观察语义补充。报告全文（9 节、真实命令与结果）见 `docs/验证/1.1.9/concurrency.md`。

### 15.1 枚举载体值初始化口径（P0，B 边界）

- 问题：`future_errc`/`launch`/`future_status`/`cv_status` 以 `struct` + 未命名 `enum` 模拟 scoped enum；原默认实参 `future_errc(_enum __e = future_already_retrieved)`/`launch(_enum __e = async)`/`cv_status(_enum = no_timeout)`/`future_status(_enum = ready)` 使 `future_errc()` 得 1、`launch()` 得 1，与 GCC 6.4 `enum class`（`future:65-71/127-131/164-169`、`condition_variable:62`）值初始化/默认初始化得 0 不一致。修复：零值默认构造 `_M_e(static_cast<_enum>(0))` + 仅收 `_enum` 的带值构造（无默认实参）。
- 证据：`tests/cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)`（值初始化/列表初始化=0、枚举数值、`launch` 位运算、`~` 返回 `launch`（值等价 int 按位取反）、`make_error_code`、宿主 `::std` 值初始化=0 补充对照）；`concurrency_cxx14_constexpr_test.cpp` 的 `c_fe_default`/`c_l_default` 常量断言同步改为 0。默认初始化（`T t;`）在真实 `enum class` 下未初始化、本模拟载体恒 0：B 边界登记。
- 负向 #30（1.1.11 重编号为 #23）：`launch` 不隐式接受 `int`（`neg_launch_implicit_int.cpp`）。

### 15.2 `execute_native_thread_routine` 内部链接 → inline 弱符号（P0）

- 问题：`thread.hpp` 中 `detail::concurrency::execute_native_thread_routine` 原为 `static`（内部链接），被 `inline` 成员 `thread::_M_start_thread` 取地址；C++14 [basic.def.odr]/6 要求 inline 函数/模板中 odr-use 的实体在所有 TU 为同一实体，`static` 造成每 TU 一份、潜在 ODR 违规。
- 修复：改 `inline`（头文件内定义），符号表由本地 `t` 变为弱符号 `W`，仍只在 `detail::concurrency`；公开面收缩不变（1.1.11 复核：该实现细节不属 C++14 接口契约，负向 #20 已删除，见 §17.1/§17.3）。
- 证据：`nm -C` 探针对同一 TU 修复前 `t cxx14::detail::concurrency::execute_native_thread_routine(void*)`、修复后 `W ...`（严格档 g++/clang++、x64/-m32）；跨 TU 链接运行：`tests/cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp` + `_tu2.cpp`（2-TU：`ThreadStartFromBothTusJoinAndReturnRealIds`）。
- 说明：链接期负向无法在「仅 `-c` 编译」负向框架内表达；以 `nm` 符号表 + 2-TU 链接运行佐证，不伪造负向用例。

### 15.3 B 类边界登记

| 编号 | 类别 | 边界 | 处置/证据 |
|---|---|---|---|
| B-1 | ~~B~~ **R（1.1.11 释放）** | `thread::id::operator==`/`operator<` 为 hidden friend（GCC 6.4 `thread:88-107` 同形），标准 [thread.thread.id] 要求命名空间作用域非成员；1.1.11 复核改列释放条目（§17.2 R-3 / 行 #40），P0 待 1.1.12 实现；负向 #28/#29 已删除 | 行 #40；公开表达式/ADL 仍可用（`ThreadIdPublicComparisonsAndHash`）；限定名/取址待 1.1.12 补正测 |
| B-2 | B | 枚举模拟载体默认初始化恒 0（真实 `enum class` 默认初始化未初始化） | 值初始化/列表初始化与 GCC 6.4 一致；`EnumValueInitAndCarrierValuesMatchGcc64` |
| B-3 | 非契约（实现细节） | `execute_native_thread_routine` 仍为 `detail` 非公开名（无 ABI 承诺） | 1.1.11 复核：实现细节/公开面收缩，非标准接口/非 C++98 边界（不属 N1/N2/N3），负向 #20 删除（§17.1）；`nm` 弱符号证据保留 §15.2 |

### 15.4 门禁与验证

- 负向 30/30（g++ / clang++，`run_negative_tests.py --module concurrency`；1.1.11 修订后为 27 条，见 §3/§17.6）；cxx14 6 TU / 41 TEST 严格档 2 编译器 + `-m32` 全 PASS；`test_purity.py --module concurrency --gate` 16/16；`check_contract_refs.py --module concurrency` PASS；独立 cmake/ninja `ctest -R concurrency` PASS（结果见报告 §7）。

## 16. 1.1.10 类型 / 成员 / 模板属性审查（task-239，worker w118b-3）

审计范围：concurrency 6 个公开头（`include/cxx14/concurrency/{concurrency,condition_variable,future,mutex,shared_mutex,thread}.hpp`），基准为本地 GCC 6.4（`third_party/gcc-6.4/include/c++/6/`），宿主 `::std` 仅作标准强制可观察语义补充；1.1.10 仅改 `mutex.hpp`，其余公开头零改动；**未改任何共享平台头/其它模块**。报告全文（9 节、真实命令与结果）见 `docs/验证/1.1.10/concurrency.md`。

### 16.1 P0 修复：锁标签平凡性（P0-1）与 `mutex`/`once_flag` 拷贝封印（P0-2）

- **P0-1 锁标签默认构造**：问题——`defer_lock_t`/`try_to_lock_t`/`adopt_lock_t` 原为 `explicit CXX14_DETAIL_CONSTEXPR X() { }`（用户提供构造），C++14 档 `is_trivial`/`is_trivially_default_constructible`/`is_literal_type` 等与 GCC 6.4 不一致（GCC 6.4 `bits/std_mutex.h:132/135/139` 为 `explicit X() = default;`，平凡且字面；对象 `bits/std_mutex.h:142-147` `constexpr X x { };`）。
  修复：`mutex.hpp` 在 `#if CXX14_TT_CXX11` 档改 `explicit X() = default;`（C++11 与 C++14 均合法；C++11 档同步变为平凡/字面，与 GCC 6.4 C++11 同）；C++98 档保留空体构造（无 `= default` 语法，近似路径，登记 B-5）。标签对象保持 `static const CXX14_DETAIL_CONSTEXPR X x = X();`（C++14 `constexpr`、C++11 `const` 字面对象；GCC 6.4 为 `constexpr ... { }`，语义等价；`decltype(&x)` 为 `const X*`）。
  证据：`cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp:TEST(ConcurrencyTypeMemberAttr, LockTagTraitsAndConstantsMatchGcc64)`（与 `::std` 对拍平凡/字面/empty/sizeof、`constexpr` 默认构造、`decltype(&cxx14::defer_lock)`、运行期地址稳定/互异）。
- **P0-2 `mutex`/`once_flag` 拷贝封印**：问题——`__mutex_base`/`mutex` 与 `once_flag` 在 C++11+ 档原为 private 未定义声明，`is_copy_constructible`/`is_copy_assignable` 虽同为假，但与 GCC 6.4 的公开 `= delete` 不一致（`bits/std_mutex.h:97-98` `mutex(const mutex&) = delete; mutex& operator=(const mutex&) = delete;`；`<mutex>:558-575` `struct once_flag` 的 `:570-572` `once_flag(const once_flag&) = delete; once_flag& operator=(const once_flag&) = delete;`）。
  修复：`__mutex_base`、`mutex`、`once_flag` 在 `#if CXX14_TT_CXX11` 档改 `= delete`（C++11+ 生效，诊断/可观察语义同 GCC 6.4）；`#else`（C++98）保留 private 未定义声明不变。
  证据：`...:TEST(ConcurrencyTypeMemberAttr, MutexAndOnceFlagTrivialityAndSealMatchGcc64)`（`is_trivially_copyable`/`is_copy_constructible`/`is_copy_assignable` 与 `::std` 对拍；`is_literal_type`/`is_trivially_destructible` C++14 档与 `::std`/GCC 6.4 同真）；负向 #31–#34。
- 负向（4 条，`// NEG-STD: c++14`）：`neg_mutex_copy_ctor_deleted.cpp`（NEG-LINE `cxx14::mutex b(a);`）、`neg_mutex_copy_assign_deleted.cpp`（`b = a;`）、`neg_once_flag_copy_ctor_deleted.cpp`（`cxx14::once_flag b(a);`）、`neg_once_flag_copy_assign_deleted.cpp`（`b = a;`），NEG-EXPECT 均 `deleted|cannot be copied|private`。

### 16.2 `~` 返回类型口径更正（P2 文档；无代码变化）

- 1.1.9 报告与契约旧文把 `launch` 的 `~` 写成「int 取反」；按本地 GCC 6.4 `future:151-152`，`operator~` 的返回类型是 `launch`（`return static_cast<launch>(~static_cast<int>(__x));`），值为 `-2/-3/-4`。本库 `future.hpp:249`（及 `_enum` 重载 `:327`）同样返回 `launch`、值 `-2/-3/-4`；1.1.9 测试 `static_cast<int>(~launch::async) == -2` 等数值断言仍正确。**仅改本契约旧文行文并新登记 §16.2；不改库头、不回改 `docs/验证/1.1.9/concurrency.md`**（1.1.10 报告 §2/§8 说明）。负向 #30（`launch` 不接受 `int`）不受影响。

### 16.3 B 边界登记

| 编号 | 类别 | 边界 | 处置/证据 |
|---|---|---|---|
| B-1 | B | `recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`shared_timed_mutex` 类型属性：GCC 6.4 以静态初始化 + `= default` 构造/析构（`<mutex>:64-88,91-100,175-185`、`<shared_mutex>:146-205`）为 literal + 平凡析构 + trivially copyable；本库四类走运行期 `native_*_init`/`destroy`（`mutex.hpp` 递归/定时构造析构、`__shared_mutex_pthread` 基类），`is_literal_type`/`is_trivially_destructible`/`is_trivially_copyable` = `0/0/0`（本机 `::std` 补充 `1/1/1`） | 行 #36；`cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp:TEST(ConcurrencyTypeMemberAttr, MutexFamilyStandardBehavior)`（并锁 `!is_copy_constructible`/nothrow/standard layout）；不改共享平台头 |
| B-2 | B | `once_flag` 布局：本库三成员 `_M_mutex`+`_M_cond`+`_M_state`（x64 `sizeof/alignof=96/8`、i386 `-m32` `76/4`）；GCC 6.4 单 `__native_type _M_once`（4/4） | 行 #37；`MutexAndOnceFlagTrivialityAndSealMatchGcc64`；三态状态机语义不回退 |
| B-3 | B | 四枚举载体（`future_errc`/`launch`/`future_status`/`cv_status`）为 `struct`+`_enum` 模拟：`is_enum`/`is_trivial`/`is_pod`/`is_trivially_default_constructible` = 0（GCC 6.4 `enum class` 为 1）；`is_literal_type`/`is_trivially_copyable` 同真 | 行 #38；`LaunchTildeAndCarrierBoundary`；与行 #13/#20–#22 enum 模拟同源 |
| B-4 | B | 五类 tag 移动（`thread`/`promise`/`packaged_task`/`unique_lock`/`shared_lock`）`is_move_constructible`/`is_move_assignable` = 0（tag 载体 + `cxx14::move(x)`；GCC 6.4 为 1）；`future<T>` 可移动构造、`is_move_assignable` = 0（tag 赋值提供移动赋值语义；GCC 6.4 为 1） | 行 #39；`TagMoveDerivedTraitsAreBoundary`；与 #1/#7/#15–#18/#25/#26 tag 移动同源 |
| B-5 | B | C++11 档：`CXX14_DETAIL_CONSTEXPR` 为空；标签 `= default` 已平凡/字面（同 GCC 6.4 C++11），但 `mutex`/`once_flag`/四枚举载体仍走运行期/非 constexpr 路径（C++11 `is_literal_type` = 0，GCC 6.4 C++11 为 1）；既有设计边界（§7.5/§12.3 B#31，1.1.10 不重开）；C++98 档标签无 `= default`、保持空体构造近似（GCC 6.4 C++98 不提供 `<mutex>`，`<mutex>:35-36` 走 `c++0x_warning.h`） | C++11/C++14 探针类型属性表（报告 §3）；C++11 严格档 21/22 unit+regression 测试 PASS，`shared_future_test` 预存 `-Wdeprecated-copy` 见 §16.7 |

### 16.4 源码改动、测试与计数

- 源码：仅 `include/cxx14/concurrency/mutex.hpp`（1544→1582 行，+38）：`__mutex_base`/`mutex` 拷贝构造/赋值与 `once_flag` 拷贝构造/赋值在 `#if CXX14_TT_CXX11` 档改 `= delete`；三 tag 默认构造在该档改 `= default`；其余分支（C++98 私有声明/运行期 init/destroy）逐字保留。未改共享平台头/其它模块。
- 新增 `tests/cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp`（1 TU / 5 TEST / 10 个 `CONTRACT` 标记：`:8/:31/:5/:10/:37/:24/:36/:22/:38/:39`）；`tests/cxx14/concurrency/` 合计 7 TU / 46 TEST（原 6 TU / 41 TEST；`ctest -R concurrency` 30 项）。
- 负向：新增 #31–#34（`// NEG-STD: c++14`）→ 34 条；旧负向 #1–#30 仍 C++98 默认档（`neg_once_flag_copy.cpp` 保持 private 封印路径）。（1.1.11 删除 7 条并重编号后为 27 条：原 #31–#34 → #24–#27，原 #1–#9 → #1–#9 不变，见 §3/§17.2。）
- 1.1.9 回归：`concurrency_cxx14_link_odr_test`/`constexpr_test`/`attributes_align_test`/`noexcept_test`/`override_final_test`/`traits_test` 全 PASS；`tests/unit/concurrency/` 19 TU / 224 TEST、`tests/regression/concurrency/` 3 TU / 11 TEST 全 PASS。

### 16.5 未改动 / 跨模块与共享平台事项

- 递归/定时/共享互斥量平凡性（B-1）未修：需共享平台层提供静态初始化设施；现状 `detail/platform/os/posix/gthread.hpp:74-82` 已有 `CXX14_GTHREAD_MUTEX_INIT`/`CXX14_GTHREAD_COND_INIT`/`CXX14_GTHREAD_RECURSIVE_MUTEX_INIT`，`detail/platform/os/concurrency_backend.hpp:198-241` 有 `mutex_init_value()`/`cond_init_value()`/递归互斥量分支，但无 rwlock 静态初始化值接入（`__shared_mutex_pthread` 仍运行期 `native_rwlock_init`/`destroy`）、`recursive_mutex`/`timed_mutex` 仍运行期；本轮按计划登记 B、不改共享头（需 lead 授权/跨模块协作）。
- C++11 严格档既有 `tests/unit/concurrency/shared_future_test.cpp` `-Werror=deprecated-copy`（`future.hpp:2656` 用户提供 `shared_future` 拷贝构造 → 隐式拷贝赋值弃用告警）——非本次改动引入、非项目 `-Werror` 构建配置；C++14 严格档全 PASS；建议后续模块处理（本轮未改）。

### 16.6 验证命令与结果（摘要；完整输出见 `docs/验证/1.1.10/concurrency.md` §7）

- 严格 C++14 x64（g++ 15.2.0 / clang++ 22.1.2，`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：7 TU 编译并运行 PASS（46 TEST）。
- 严格 C++14 `-m32`（g++/clang++，32 位 gtest 对象）：7 TU 编译并运行 PASS（46 TEST）。
- 严格 C++98（g++/clang++）：19 unit + 3 regression = 22 TU 全部 PASS（224+11 TEST）。
- 严格 C++11（g++/clang++）：42/44 PASS；`shared_future_test` 因上述预存 `-Wdeprecated-copy` 未过（非本次改动）。
- 负向：`run_negative_tests.py --module concurrency --cxx g++` 34/34 PASS、`--cxx clang++` 34/34 PASS（1.1.10 时点；1.1.11 修订后 27/27，见 §17.6）。
- 门禁：`test_purity --module cxx14 --gate` 16/16、`--module concurrency --gate` 16/16；`check_contract_refs --module concurrency` 5/5；`check_test_includes` PASS（1557 条 cxx14 include/21 头）；`check_license_headers` total=1250 derived=68 self=1182 bad=0；`git diff --check` rc=0。
- `ctest -R concurrency`：30/30 PASS（4.58–4.61s）；独立构建目录 `/home/wpx/桌面/tmp/cxx14-1110-w118b-3/build`（g++ 15.2.0）。

### 16.7 未执行 / 遗留

- Win32/MSVC、macOS/AppleClang、CentOS6 老编译器未实机（按计划由 lead 三机矩阵/预验证）；本机仅 Linux x64/i386。
- TSan/ASan/覆盖率门禁未重跑（1.1.10 改动仅属类型属性与删除声明）；`coverage_report` 未更新。
- `docs/验证/1.1.9/concurrency.md` 中 `~` 返回类型旧行文不回改（历史交付），以 §16.2 为准。
- B-1（递归/定时/共享互斥量平凡性）与 B-5（C++11/C++98 边界）登记，无升级为 P0；未改共享平台头。
- `tests/unit/concurrency` 与 `tests/regression/concurrency` 未新增用例（本任务仅新增 cxx14 测试与负向 4 条）。

## 17. 1.1.11 负向测试修订（task-261，worker w118b-3）

> 依据：`docs/1.1.11计划书.md` §1 负向三分类（N1 标准禁止/无匹配；N2 C++98 语言边界；N3 实现假设/实现细节）与 lead 裁定（m05433）：1.1.11 **不改库源码**；**A 组（本应支持却被锁）**删除对应负向并登记「释放条目（本应支持、库未实现），P0 待 1.1.12 实现」，契约对应行记「1.1.11 释放，P0 待 1.1.12 实现」，不标 B/C，不写“已实现”；B 组 N3 删除；C 组 N2 保留并写替代写法；#13→N1、#30→N1 保留。
> 本任务仅改：`docs/test-contract/concurrency.md`、`docs/验证/1.1.11/concurrency.md`、`tests/negative/concurrency/`（删 7 条）；**未改 `include/**`、`src/**`、既有正测**。负向 34 → **27** 条。

### 17.1 分类结果与删除清单（7 条）

| 项 | 原负向 | 分类 | 处置 | 依据 |
|---|---|---|---|---|
| A-1 | `neg_future_set_value_at_thread_exit.cpp`（原 #13） | N3（实现假设：无 setter 钩子即 C 类「未验证」） | **删除** | [futures.promise] 30.6.6.4 / [futures.task] 30.6.9 C++14 强制成员；释放条目 R-1/R-2（§17.2），行 #23 |
| A-2 | `neg_packaged_task_make_ready_at_thread_exit.cpp`（原 #14） | N3 | **删除** | 同上（R-2） |
| A-3 | `neg_thread_id_ostream.cpp`（原 #15） | N3（避免 iostream 依赖的 C 类理由不成立：`<ostream>`/`<iosfwd>` 为 C++98 设施） | **删除** | [thread.thread.id] 30.3.1.2 非成员模板 `operator<<`；释放条目 R-4（§17.2），行 #4 |
| A-4 | `neg_thread_id_qualified_eq.cpp`（原 #28） | N3（hidden friend 实现细节，限定名不可见） | **删除** | [thread.thread.id] 要求命名空间作用域非成员；释放条目 R-3，行 #40；ADL 表达式仍可用（正测 `ThreadIdPublicComparisonsAndHash`） |
| A-5 | `neg_thread_id_qualified_lt.cpp`（原 #29） | N3 | **删除** | 同上（R-3） |
| B-1 | `neg_native_names_not_exported.cpp`（原 #20） | 非 N1/N2/N3（实现细节/公开面收缩，非标准接口） | **删除** | 1.0.3 已移除旧适配名；无 ABI/接口承诺；公开面收缩事实保留 §8/§15.2 |
| B-2 | `neg_execute_native_thread_routine_not_exported.cpp`（原 #21） | 同上（`detail::concurrency::execute_native_thread_routine` 实现细节） | **删除** | 同上；`nm` 弱符号 `W` 事实保留 §15.2 |

**保留下来的 27 条重编号映射**（旧 → 新）：#1–#12 不变→#1–#12；#13–#15 删除；#16–#19→#13–#16；#20/#21 删除；#22–#27→#17–#22；#28/#29 删除；#30–#34→#23–#27。
**分类计数：N1 22 条**（#1–#12、#17–#21、#23–#27；其中 #1–#9、#12、#17–#21、#24–#27 为 C++14 类型不可拷贝/不可赋值，共 19 条；#10 可调用体 MoveConstructible/decay-copy；#11 INVOKE 实参不匹配；#23 `enum class launch` 无 int 隐式转换）、**N2 5 条**（#13–#16 变参上限 9 元、#22 对齐桶 256 上限）、**N3 0 条**。逐条 N1 依据/GCC 6.4 行锚与 N2 替代写法见 §3 表。

### 17.2 释放条目（本应支持、库未实现/实现细节；P0 待 1.1.12）

> 这些条目**本次不实现、不标 B/C、不改库头**；由 1.1.12 计划排期实现并补正测/负向。1.1.11 仅更正负向分类与契约行状态；关联行 #4/#23/#40 已改为「1.1.11 释放，P0 待 1.1.12 实现」。

| 释放 | 条目 | C++14 标准依据 | 当前实现现状（证据） | 1.1.12 处置 |
|---|---|---|---|---|
| R-1 | `promise::set_value_at_thread_exit` / `set_exception_at_thread_exit` | [futures.promise] 30.6.6.4 | `include/cxx14/concurrency/future.hpp` `promise` 无该成员；`future.hpp:526/529` 仅 `__cv_detail::__at_thread_exit_*` 前向声明，`detail` 内 `__at_thread_exit_elt`/`__cv_at_exit_push` 已存在但未接 `promise` | 复用/扩展退出钩子，补正测（线程退出后才就绪） |
| R-2 | `packaged_task::make_ready_at_thread_exit` | [futures.task] 30.6.9 | `promise`/`packaged_task` 均无；GCC 6.4 `future:1558` 有 | 同上 |
| R-3 | `thread::id` 命名空间作用域非成员 `operator==`/`operator<`（限定名/取址可用；GCC 6.4 `thread:88-107,261-270` 为 hidden friend，标准 [thread.thread.id] 要求命名空间非成员） | [thread.thread.id] 30.3.1.2 | 目前 hidden friend（行 #40 R-3）；ADL 表达式可用（正测通过）；`&cxx14::operator==`/`operator<` 不解析 | 改/补命名空间非成员（注意避免与 GCC 6.4 同形 hidden friend 的 ABI/重载风险，登记 B）；补正测+负向 |
| R-4 | `operator<<(ostream&, thread::id)` | [thread.thread.id] 30.3.1.2（非成员模板） | `thread.hpp:71` 注释称暂不提供；GCC 6.4 `thread:109-111` 声明（模板内用 `ostream`/`ios_base`） | 按 `<ostream>` 依赖评估后实现；补正测（格式与 GNU 一致） |
| R-5 | 上述 R-1..R-4 的负向（原 #13/#14/#15/#28/#29） | 同上 | 已删除（§17.1） | 实现后以正测 +（可编译期拒绝者）新负向补回；1.1.12 负向表重编 |

> 说明：R-1/R-2 的旧 C 类理由「C++98 无线程退出钩子，退化为立即就绪」在 C++14 强制档不成立；R-3/R-4 的「hidden friend 可接受/避免 iostream 依赖」是 C++98 兼容便利，非 C++14 标准接口形态。详见 `docs/验证/1.1.11/concurrency.md` §3/§5/§8。

### 17.3 非接口项删除说明

- `neg_native_names_not_exported.cpp`（原 #20）、`neg_execute_native_thread_routine_not_exported.cpp`（原 #21）锁定的是 1.0.3 已移除的旧内部适配名 `native_t` 与 `detail::concurrency::execute_native_thread_routine`（实现细节、无 ABI 承诺），均不属 N1/N2/N3 接口类缺陷。已删除；公开面收缩与 `nm` 弱符号 `W` 证据保留 §8/§15.2。`thread::native_handle()`、`mutex::native_handle()` 等标准 API 不受影响（既有断言保留）。
- 原 `neg_future_copy_ctor.cpp`（1.0.3 删除，B 类 auto_ptr 风格转移）等历史删除项不回退；`future` 拷贝转移为 B 类边界见 §1 #15。

### 17.4 N1 依据口径（22 条）

- [thread.thread.constr]：`thread` 拷贝构造/拷贝赋值 `= delete`（GCC 6.4 `thread:120-124,149`；host `::std` C++14 同拒）→ #1/#2；INVOKE 实参不匹配 → #11。
- [thread.mutex.requirements.mutex] / [thread.once.onceflag]：`mutex` 不可拷贝（GCC 6.4 `bits/std_mutex.h:97-98`）→ #3/#24/#25；`once_flag` 不可拷贝（GCC 6.4 `<mutex>:570-572`）→ #6/#26/#27。
- [thread.lock.unique.cons]：`unique_lock` 不可拷贝（GCC 6.4 `bits/std_mutex.h:235-236`）→ #4/#19；`shared_lock`（GCC 6.4 `shared_mutex:581-582`）→ #20。
- [futures.promise] / [futures.task] / [futures.unique_future]：`promise` 不可拷贝（GCC 6.4 `future:1064,1080,1175,1191,1267,1283`）→ #5/#17；`packaged_task` 不可拷贝（GCC 6.4 `future:1514-1515`）→ #7/#12/#18；`future` 不可拷贝赋值（GCC 6.4 `future:768-772,815,858`）→ #21。
- [thread.condition.condvar] / [thread.sharedtimedmutex.class]：`condition_variable` 不可拷贝（GCC 6.4 `condition_variable:82-83`）→ #8；`shared_timed_mutex` 不可拷贝（GCC 6.4 `shared_mutex:373-374`）→ #9。
- 非 `=delete` 的 N1：#10「可调用体须 MoveConstructible/decay-copy」（GCC 6.4 `thread:127+`）——非 tag 移动协议的可调用体被拒；#11 INVOKE 不匹配；#23 `enum class launch` 仅接受 `_enum`、无 `int` 隐式转换（GCC 6.4 `future:127-131`；[futures.async]）。
- 说明：C++98 默认档负向（`neg_mutex_copy_ctor.cpp`、`neg_once_flag_copy.cpp` 等）依赖 private 未定义声明/无匹配，在 C++14 档才走 `= delete`；N1 依据按 C++14 标准接口，C++98 档仍由 `NEG-EXPECT` 兼容词（`private|cannot be copied|deleted`）覆盖。

### 17.5 N2 替代写法（5 条）

- #13–#16 变参上限 9 元（`async`/`call_once`/`thread`/`packaged_task< R(Args...) >`）：C++98 无变参模板，本库 0~8 元定长展开（B，行 #1/#10/#18/#19）。替代：把实参打包进结构体/函数对象，走 ≤8 元入口（如 `struct Pack { ... };` 传 1 个 `Pack` 实参，或 0 元 `operator()`）；`packaged_task<int(Pack)>`；`thread ` 传打包后的 0 元可调用体。
- #22 over-256 结果对齐（`alignas(512)` 结果 `promise<T>`/`future<T>`/`packaged_task<T()>`）：C++14 无 over-aligned `operator new`，本库 `aligned_storage` 桶上限 256（B，行 #34/§14.2）。替代：结果存 `T*`/句柄并在外部按 512 对齐分配（`promise<T*>`），或把结果对齐降到 ≤256。
- 两条替代口径均已在 §3 表各行写明；负向文件注释保留「B 类」措辞。

### 17.6 1.1.11 验证（本机实跑）

- 负向：`python3 tools/run_negative_tests.py --repo . --module concurrency --cxx g++` → **27 项，FAIL 0**；`--cxx clang++` → **27 项，FAIL 0**（RC=0；`tests/negative/concurrency` 27 文件）。
- 契约：`python3 tools/check_contract_refs.py --repo . --module concurrency` → **5 项 PASS，A/B 接口契约行 36 条、B 边界行 0 条、标记 313 个（32 文件）**（RC=0；本任务 +契约行 #40；标记数含同树其他 1.1.11 模块并发改动，非本任务单独增量）。
- 纯净度：`python3 tools/test_purity.py --repo . --module concurrency --gate` → **16 项 FAIL 0**（RC=0；R1–R16 规零）。
- 差异卫生：本任务范围文件（`docs/test-contract/concurrency.md`、负向删除、报告）无空白错误；全仓 `git diff --check` 对并发工作的其它模块文件报 `docs/test-contract/container-*.md: new blank line at EOF`（非本模块）。
- 独立构建/ctest：`cmake -S . -B /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_COVERAGE=OFF -DCXX14_ENABLE_CXX14_TESTS=AUTO -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_INSTALL=ON`（CFG_RC=0）→ `ninja -j4` 30 个 concurrency 测试目标 67 步 BUILD_RC=0 → `ctest -R concurrency` **100% tests passed, 0 failed out of 30**（总 4.86s；CTEST_RC=0）。
- 库头/正测：未改 `include/**`、`src/**`、`tests/{unit,regression,cxx14}/concurrency/**`；不重跑 1.1.10 已验证的严格档正测（报告见 `docs/验证/1.1.10/concurrency.md` 与 §16）。
- 许可头：`python3 tools/check_license_headers.py --repo .` → `total=1301 derived=68 self=1233 bad=0`（本报告落盘后；RC=0）；`python3 tools/check_test_includes.py --repo .` → PASS（1625 条 cxx14 include，21 允许头；0 细粒度/detail；RC=0）。

### 17.7 未执行声明与后续

- 本任务不实现 R-1..R-5（P0 待 1.1.12）；未改库源码/共享平台头；未跑三机矩阵（1.1.11 打 tag 前由 lead 安排）；未跑 TSan/ASan/覆盖率；`coverage_report` 未更新。
- 终端 `docs/验证/1.1.11/concurrency.md` 9 节报告独立落盘（含分类表、删除/保留映射、验证输出摘要）。
- 后续（1.1.12）：R-1/R-2（at_thread_exit 钩子接 promise/packaged_task）、R-3（id 非成员 ==/< 命名空间作用域）、R-4（operator<<）实现与正/负向补回；N2 若未来放宽变参/对齐桶需同步本表。
