# concurrency 模块测试契约（`<cxx14/concurrency/concurrency.hpp>`）

> 任务：task-55（Phase 1 测试重写，concurrency 模块）；分支 `feat/test-concurrency`。
> 规范：[`../test-spec.md`](../test-spec.md)；模板 [`_TEMPLATE.md`](_TEMPLATE.md)。
> 覆盖率例外：[`concurrency.coverage-exceptions`](concurrency.coverage-exceptions)（**210 条** A/B/C 结构性，v7.7.0 集成树实测；属 16 个例外文件 / 593 条 gate 口径）。
> **沙箱副本：测试代码与本文由 lead 落盘迁入 `/home/wpx/桌面/tmp/cxx14/wt-test-concurrency`。**

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `concurrency`（聚合头 `#include <cxx14/concurrency/concurrency.hpp>`） |
| 公开头文件 | `thread.hpp`(722) / `mutex.hpp`(1607) / `condition_variable.hpp`(581) / `shared_mutex.hpp`(444) / `future.hpp`(3957) + 聚合头 `concurrency.hpp`(35)，共 6 个（不含 `detail/`） |
| 标准依据 | [thread.thread.class]/[thread.thread.id]/[thread.thread.this]/[thread.hash]（30.3）、[thread.mutex]/[thread.lock]/[thread.once]/[thread.condition]（30.4/30.5）、[futures]/[futures.state]/[futures.errors]/[futures.unique_future]/[futures.shared_future]/[futures.promise]/[futures.task]/[futures.async]（30.6）、[thread.sharedmutex]/[thread.lock.shared]（30.4.1.3/30.4.3.1） |
| 参考 | GCC 6.4 libstdc++ C++14 分支（`<thread>/<mutex>/<condition_variable>/<future>/<shared_mutex>/bits/std_mutex.h`） |
| 测试目录 | `tests/unit/concurrency/`（**27 TU / 280 TEST**（v7.7.1 + A-R4 回归/覆盖率补充实测）+ 3 组 oracle：arity_matrix / async / call_once / call_once_invoke / concurrency_enums / concurrency_lock / concurrency_thread_id / condition_variable / coverage_alloc_fail / coverage_fill / coverage_fill2 / future / future_error / lock / mutation_gap / mutation_kill / mutex / packaged_task / shared_future / shared_mutex / thread、**future_pmd / thread_moveonly / thread_invoke_callable**（A-009/A-010/A-005 回归）、**future_tag_arity**（A-R4-COMPOSITE-002/003 覆盖率补充：packaged_task/async tag 构造 0..8 元逐元数实例化执行））、`tests/negative/concurrency/`（14 条） |
| 负责任务 | task-55 / 分支 `feat/test-concurrency`（沙箱副本交付） |
| 完成状态 | **已完成（v7.7.0 集成树 `6a11571` 计数冻结）**：功能测试 **24/24 TU（207 TEST）**全绿、负向 14/14 PASS、TSan 0 race、ASan/UBSan 0 错误、mutation 已回收；A-005（thread INVOKE）/A-009/A-010（PMD result 族）回归 TU 已入库；覆盖率例外 210 条（v7.7.0 实测，第三轮 Wave-3 清理历史见 `concurrency.coverage-exceptions` 头注释） |

## 1. 接口契约表

> A = 语义等价；B = 有边界近似（边界已测）；C = C++98 不可诚实模拟；D = 标准已废弃/不提供。
> 用例文件均在 `tests/unit/concurrency/`；负向在 `tests/negative/concurrency/`。

| # | 接口签名 | A/B/C/D | 标准条款 | 语义要求/边界 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|
| 1 | `thread`：默认/可调用+0..7 元构造、`tag<thread>` 移动构造/赋值、`swap`、`join`、`detach`、`joinable`、`get_id`、`native_handle`、`hardware_concurrency` | A | [thread.thread.class] 30.3.1 | joinable 后析构/移动赋值 → terminate（death test）；join/detach 后 joinable=false | `thread_test.cpp`（13 用例）、`arity_matrix_test.cpp`、`thread_invoke_callable_test.cpp`（INVOKE 全形态：函数指针/函数对象/bind 结果/reference_wrapper/PMF/PMD + async 回归，A 类修复）、**move-only 可调用体（`thread(cxx14::move(m))`，A-012 修复；`tag<Callable>` 0~8 元构造就地移动）**、**丢弃返回值语义（A-R4-CONCURRENCY-001：非 void 返回且无 `result_type` 的普通类函数对象 0..7 元可直接构造/执行；thread 走 `_Invoke_discard` 直接调用并丢弃结果，PMF/PMD 仍走 INVOKE 分派）**、`thread_discard_result_test.cpp`、`concurrency_thread_id_test.cpp` | [x] |
| 2 | `thread::id` + 六个比较 + `hash<thread::id>` | A | [thread.thread.id]/[thread.hash] | 默认 id 可比较；跨线程 id 不等且全序；hash 一致 | `thread_test.cpp`、`concurrency_thread_id_test.cpp`（oracle 组 2） | [x] |
| 3 | `this_thread::{get_id,yield,sleep_for,sleep_until}` | B | [thread.thread.this] | 睡眠/让出依赖平台时钟；`-std=c++98` 下用 chrono API | `thread_test.cpp` | [x] |
| 4 | `operator<<(ostream&, thread::id)` | **C** | — | 头注释文档化不提供（避免引入 iostream 依赖） | `neg_thread_id_ostream.cpp` | [x] |
| 5 | `mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`：lock/try_lock/unlock/try_lock_for/try_lock_until/native_handle | A | [thread.mutex.class]/[thread.timedmutex.class] | 递归 mutex 可重入；timed 超时返回 false；错误路径抛 system_error（平台失败分支不可注入） | `mutex_test.cpp`（10 用例） | [x] |
| 6 | `lock_guard`（ctor/adopt_lock） | A | [thread.lock.guard] | 构造加锁、析构解锁；adopt 不重复加锁 | `lock_test.cpp` | [x] |
| 7 | `unique_lock`：默认/mutex/defer/try_to_lock/adopt/timed 构造、`tag` 移动构造/赋值、lock/try_lock/try_lock_for/try_lock_until/unlock/release/owns_lock/swap/mutex()/安全 bool | A | [thread.lock.unique] 30.4.3 | 误用（重复 lock、未持有 unlock）抛 system_error（code 与 errc 等价比较）；B：安全 bool 替代 explicit operator bool | `lock_test.cpp`（13 用例）、`concurrency_lock_test.cpp`（oracle 组 3） | [x] |
| 8 | 锁标签 `defer_lock`/`try_to_lock`/`adopt_lock` | A | [thread.lock] | 普通类型对象 | `lock_test.cpp` | [x] |
| 9 | `lock(...)`/`try_lock(...)` 2..8 元 | A | [thread.lock.algorithm] 30.4.4 | 死锁避免（逆序两线程）；try_lock 返回失败下标且释放已得锁 | `lock_test.cpp`（14 用例） | [x] |
| 10 | `once_flag` + `call_once` 0..8 元（左值/右值实参重载） | B | [thread.once] 30.4.5 | **回归 BUG-CONCURRENCY-002**：右值实参（字面量）合法；异常回滚可重试；并发只执行一次。**B 边界（已复核收窄）：call_once 的 INVOKE 语义经实测 PMF/PMD 调用已 PASS（`call_once(f, &T::m, &t)` 合法；A-008/call_once 复核更正 stale 描述）；once_flag 拷贝构造/赋值声明为 public 未定义（std deleted），见 BUG-TW-CONCURRENCY-001** | `call_once_test.cpp`（5 用例）、`arity_matrix_test.cpp` | [x] |
| 11 | `condition_variable`：notify_one/notify_all/wait/wait(pred)/wait_for/wait_until(+pred)/native_handle | A | [thread.condition.condvar] 30.5.1 | 超时返回 `cv_status::timeout`；谓词版无虚假唤醒；wait 期间锁释放/重获 | `condition_variable_test.cpp`（14 用例） | [x] |
| 12 | `condition_variable_any` 同接口 + 任意 BasicLockable | B | [thread.condition.condvarany] 30.5.2 | 自定义 BasicLockable 模板可实例化；内部 `_Unlock` 异常展开回锁为防御路径 | `condition_variable_test.cpp` | [x] |
| 13 | `cv_status`（`no_timeout`/`timeout`） | B | [thread.condition] | struct+enum 模拟 scoped enum，可隐式转 int（文档化差异） | `condition_variable_test.cpp`、oracle 组 1 | [x] |
| 14 | `notify_all_at_thread_exit(cv, unique_lock<mutex>)` | B | [thread.condition.nonmember] | pthread key 析构器等价实现；真实线程退出时通知（非立即） | `condition_variable_test.cpp` | [x] |
| 15 | `future<T>`：默认/tag 移动/get/wait/wait_for/wait_until/valid/share/swap；`future<T&>`、`future<void>` | B | [futures.unique_future] 30.6.6 | get 后 invalid；重复 get/无状态抛 future_error(no_state)；等待超时返回 timeout；**B 边界：C++98 无法依赖 return-by-value 的移动构造，拷贝构造/赋值按 auto_ptr 风格“转移共享状态”（源变 invalid），头注释文档化** | `future_test.cpp`（22 用例）、`concurrency_enums_test.cpp`（oracle 组 1） | [x] |
| 16 | `shared_future<T>`：默认/tag 移动/拷贝、get 多次、wait 族、valid、swap；引用/void 形态 | A | [futures.shared_future] 30.6.7 | 拷贝共享状态；get 可多次；异常每次 get 重抛 | `shared_future_test.cpp`（9 用例） | [x] |
| 17 | `promise<T>`/`<T&>`/`void`：get_future/set_value(+tag)/set_exception/swap/tag 移动、析构 broken_promise | A | [futures.promise] 30.6.6.4 | get_future 两次抛 future_already_retrieved；重复 set 抛 promise_already_satisfied；未 set 析构 → future::get 抛 broken_promise；set_exception 跨线程重抛原类型 | `future_test.cpp` | [x] |
| 18 | `packaged_task<R(Args...)>`：构造/tag 移动/operator()/valid/get_future/reset/swap，0..7 元 | B | [futures.task] 30.6.9 | **回归 BUG-CONCURRENCY-001**：operator() 调原可调用体（reset 后状态 r2==2）；重复调用抛 promise_already_satisfied 且不调用可调用体；异常经 future 传播；未调用析构 → broken_promise。**A-R4-COMPOSITE-002 修复：`tag<_Fn>` 载体构造（`packaged_task<R(Args...)> pt(cxx14::move(move_only_f))` 就地移动，0..8 元；reset() 亦以 tag 移动重建状态）**。**v8.1 起不要求 `result_type`**：packaged_task 的结果类型由签名 `R(Args...)` 给出，内部 `_Task_functor` 直接调用可调用体（`R=void` 时丢弃返回值），无 result_type 的类函数对象可用（`no_result_type_dependency_test.cpp` 固化） | `packaged_task_test.cpp`（10 用例）、`arity_matrix_test.cpp`、`future_moveonly_test.cpp`、`future_tag_arity_test.cpp`（0..8 元 tag 构造逐元数覆盖）、`no_result_type_dependency_test.cpp`（4 用例：function/packaged_task/0 元+reset/void 结果） | [x] |
| 19 | `async`：默认策略/launch::async/launch::deferred/组合策略，0..7 元 | B | [futures.async] 30.6.8 | async 在其它线程执行（id 对照）；deferred 在 get 时调用线程执行、wait_for 返回 future_status::deferred；异常经 get 重抛；未 get 的 async future 析构等待线程。**A-R4-COMPOSITE-003 修复：`tag<_Fn>` 载体重载 0..8 元（`async(launch, cxx14::move(move_only_f), args...)` 与默认策略 `async(cxx14::move(move_only_f), args...)`；内部由 `_Async_tag_maker` 在共享状态里就地 tag 移动任务体，不拷贝）**。**B 边界：类函数对象需 `result_type`（async 返回类型在 C++98 无 `decltype`，只能经弱结果类型推导，与 packaged_task 的已知签名路径不同）；线程创建失败分支不可注入** | `async_test.cpp`（10 用例）、`arity_matrix_test.cpp`、`future_moveonly_test.cpp`、`future_tag_arity_test.cpp`（0..8 元 tag 载体重载逐元数覆盖） | [x] |
| 20 | `future_error`/`future_errc`/`future_category`/`make_error_code`/`make_error_condition`/`is_error_code_enum` | B | [futures.errors] 30.6.5 | what() 前缀必须是 `std::future_error: `（回归）；category name=="future"；error_code/condition 由 future_errc 构造；**B 边界：future_error 构造在 std 中私有（仅 future/promise 内部），本库公开便于黑盒测试（扩展）** | `future_error_test.cpp`（7 用例）、oracle 组 1 | [x] |
| 21 | `future_status`（ready/timeout/deferred） | A | [futures.unique_future] | 三值互异；超时/就绪/deferred 实测 | `future_error_test.cpp`、oracle 组 1 | [x] |
| 22 | `launch`（async/deferred + 位运算） | B | [futures.async] | struct+enum 模拟 scoped enum；`async|deferred` 组合可用 | `future_error_test.cpp`、oracle 组 1 | [x] |
| 23 | `set_value_at_thread_exit`/`set_exception_at_thread_exit`/`make_ready_at_thread_exit` | **C** | [futures.promise]/[futures.task] | C++98 无线程退出钩子，退化为“立即就绪”即语义谎言 → 整体不提供（头注释+差分-04 §5 文档化） | `neg_future_set_value_at_thread_exit.cpp`、`neg_packaged_task_make_ready_at_thread_exit.cpp` | [x] |
| 24 | `shared_timed_mutex`：lock/try_lock/unlock/try_lock_for/try_lock_until/lock_shared/try_lock_shared/try_lock_shared_for/try_lock_shared_until/unlock_shared | B | [thread.sharedtimedmutex.class] | pthread_rwlock 实现；读写互斥/读读并发实测；B：无 timed 平台退化（本机 POSIX 正常） | `shared_mutex_test.cpp`（10 用例） | [x] |
| 25 | `shared_lock`：默认/mutex/defer/try_to_lock/adopt/timed 构造、tag 移动构造/赋值、lock/try_lock/try_lock_for/try_lock_until/unlock/release/owns_lock/swap/mutex()/安全 bool | A | [thread.lock.shared] 30.4.3.1 | 与 unique_lock 对称语义；共享锁不阻塞读读 | `shared_mutex_test.cpp` | [x] |
| 26 | `swap` 自由函数（thread/promise/future/shared_future/packaged_task/unique_lock/shared_lock） | A | 各 [*.swap] | 交换语义/源状态 | 各 TU 的 swap 用例 | [x] |

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧 | 被测侧 TU | 已知差异 |
|---|---|---|---|---|---|
| 1 | future_errc/future_status/launch/cv_status 枚举值、future_category、make_error_code/condition | `oracle/concurrency_enums_cases.hpp` | `oracle/concurrency_enums_stdref.cpp`（C++14 `std::`） | `concurrency_enums_test.cpp`（C++98 `cxx14::`） | 无（what() 前缀在 `future_error_test.cpp` 以固定期望值断言，因 std::future_error 构造私有无法在参考侧构造） |
| 2 | thread::id 默认值语义/比较/哈希稳定性 | `oracle/concurrency_thread_id_cases.hpp` | `oracle/concurrency_thread_id_stdref.cpp` | `concurrency_thread_id_test.cpp` | 无（跨线程动态部分在 `thread_test.cpp` 直接断言） |
| 3 | unique_lock/lock_guard/锁标签 owns_lock/release/move/swap 语义 | `oracle/concurrency_lock_cases.hpp` | `oracle/concurrency_lock_stdref.cpp` | `concurrency_lock_test.cpp` | 无（B 类安全 bool 在 `lock_test.cpp` 断言） |

## 3. 负向测试清单（12 条，全 PASS）

> `future` 拷贝在 cxx14 是**公开的 auto_ptr 风格转移**（B 类边界，见 §1 #15），
> 不能作为"必须编译失败"的负向用例；原 `neg_future_copy_ctor.cpp` 已删除。

| # | 契约点 | 用例 | NEG-EXPECT（措辞无关） |
|---|---|---|---|
| 1 | thread 不可拷贝构造 | `neg_thread_copy_ctor.cpp` | `private|cannot be copied|deleted` |
| 2 | thread 不可拷贝赋值 | `neg_thread_copy_assign.cpp` | 同上 |
| 3 | mutex 不可拷贝 | `neg_mutex_copy_ctor.cpp` | 同上 |
| 4 | unique_lock 不可拷贝 | `neg_unique_lock_copy_ctor.cpp` | 同上 |
| 5 | promise 不可拷贝 | `neg_promise_copy_ctor.cpp` | 同上 |
| 7 | packaged_task 不可拷贝 | `neg_packaged_task_copy_ctor.cpp` | 同上 |
| 8 | condition_variable 不可拷贝 | `neg_condition_variable_copy_ctor.cpp` | 同上 |
| 9 | shared_timed_mutex 不可拷贝 | `neg_shared_timed_mutex_copy_ctor.cpp` | 同上 |
| 10 | C 类：promise::set_value_at_thread_exit 不提供 | `neg_future_set_value_at_thread_exit.cpp` | `no member|not a member|no matching function` |
| 11 | C 类：packaged_task::make_ready_at_thread_exit 不提供 | `neg_packaged_task_make_ready_at_thread_exit.cpp` | 同上 |
| 12 | C 类：thread::id 的 ostream 输出不提供 | `neg_thread_id_ostream.cpp` | `no match|no operator|invalid operands` |

> 已发现并登记（不改库）：`once_flag` 拷贝构造/赋值曾声明为 public 未定义 → `neg_once_flag_copy_ctor.cpp` 编译通过（仅链接失败），无法作为负向用例锁定，改由报告 found-bugs 登记（BUG-TW-CONCURRENCY-001）。

## 4. 覆盖率记录（公开接口口径，`--backend gcov`，本机 g++15.2/Ubuntu26）

| 口径 | line | branch | 说明 |
|---|---|---|---|
| 原始（无例外，全部已编译行/分支） | **94.5%**（1594/1687） | **70.0%**（1955/2791） | task-112 补测后基线（task-55 时为 84.0%/55.9%） |
| 仅 task-55 的 205 条结构性例外 | 98.4%（1459/1482） | 78.3%（1890/2413） | 补测后、未加新增登记 |
| 最终（353 条例外，含 task-112 新增 148 条登记） | **100.0%**（1334/1334） | **100.0%**（1116/1116） | **`--gate` PASS** |
| **v7.7.0 文档冻结口径** | — | — | **例外文件实测 210 条**（16 例外文件 / 593 条 gate 口径的组成部分；上表 353/89 行为历史记录） |

**v8.3 签名级探针后重测（task-69，2026-12-08）**：`cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF` → `cmake --build _cov -j4` → `ctest --test-dir _cov -L cxx14_module_concurrency -j4`（**28/28 PASS**，含签名级探针 TU `tests/unit/concurrency/api_conformance_test.cpp`，27 TEST）→ `python3 tools/coverage_report.py --build-dir _cov --module concurrency --gate`：line **2034/2175 = 93.5%**、branch **1181/1750 = 67.5%**。探测前基线（lead 提供）为 line 93.8% / branch 68.0%，探针使大量此前**未实例化模板面**（packaged_task 0~7 元、async 0~7 元、future/promise 三形态、shared_timed_mutex/shared_lock、condition_variable_any 等）进入 gcov 分母；未覆盖 141 行逐行登记于 `（已归档）`（机器可解析格式，分类 `[EH]`/`[platform]`/`[C]`），无「可达且可注入」未测接口。锚点迁移由 lead 统一执行（本任务不改 `.coverage-exceptions`），迁移后 gate 方可 100%/100%。

**v8.3 决策点分支收口（task-71，2026-12-08）**：新增 `tests/unit/concurrency/coverage_decisions_test.cpp`（6 TEST：future_category message switch 四 case、async(launch::async) future 析构 join、async 8 参 policy 双臂、timed_mutex 非正/正超时矩阵、shared_timed_mutex EBUSY 读锁失败、shared_lock 移动赋值持锁臂）。验证：`cmake -S . -B _cov_cf -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF` → `cmake --build _cov_cf -j4` → `ctest --test-dir _cov_cf -L "cxx14_module_concurrency|cxx14_module_functional" -j4`（**51/51 PASS**）→ `python3 tools/coverage_report.py --repo . --build-dir _cov_cf --module concurrency --gate --max-items 0`：line **2034/2034 = 100%**、branch **302/330 = 91.5%**（较探针前 298/330 收掉 4 条计数臂 + 3 条 eh_bookkeeping 臂）。剩余 **29 条分支臂**逐条分类（23 `[platform]` + 2 `[EH]` + 4 `[C]`）见 `（已归档）`，待 lead 统一登记 `.coverage-exceptions` 后 gate 可达 100%。

task-112 新增登记 148 条分类：A 平台错误分支 22 / B EH·cleanup/分配失败边 44 / C 防御性·UB·death-child 不回写 12 / D 多实例化合成分支 26 / E gcov 行映射尾行与模板实例化记账 44。原则不变：**能测的真实语义路径全部补测**（见 §4.1），仅对不可注入/不可回写的结构性分支登记；登记项数与理由逐条见 `concurrency.coverage-exceptions`。

**T4 纯 C++98 改造后重测（2026-12-09，pure98/t4-chrono-concurrency）**：删除 `thread.hpp` 的
`CXX14_LANG_VERSION` 守卫与 `condition_variable.hpp` 的 C++17 `uncaught_exceptions()` 分支（固定使用
GCC 6.4 原文 `std::uncaught_exception()` 入口）后，C++98（`-std=c++98`）构建 + concurrency ctest **29/29 PASS**；
`python3 tools/coverage_report.py --build-dir ../cxx14-cov-t4 --module concurrency --gate`：
line **2010/2010 = 100%**、branch **264/264 = 100%**，例外仍 **165 条**（`condition_variable.hpp` 17 行锚点
因删除 C++17 分支前移重算，其余不变）。契约行数不变（`conformance_guard` 统计 26 行）。

### 4.1 task-112 新增 TU（3 个，36 TEST；总 18 TU / 168 TEST）

| TU | 覆盖内容 |
|---|---|
| `coverage_fill_test.cpp`（22 TEST） | promise/future 三形态状态机错误路径；packaged_task int 返回 0..7 元 reset 矩阵；async deferred 4..7 元/deferred wait 族/async 异常形态；**wait 期间就绪**（`promise.set_value` + mutex/cv 握手，100 轮，无 sleep）；`try_lock` 失败位置矩阵 2..8 元；`lock` 重试路径 2..8 元；unique_lock/shared_lock/unique_lock<timed> 误用矩阵；timed 0/负 duration；call_once 等待者路径；cv/cv_any 超时与时钟矩阵；notify_all_at_thread_exit 第二实例；shared_timed_mutex timed 路径 |
| `coverage_fill2_test.cpp`（9 TEST） | thread join/detach 二次错误路径、默认/移动后状态；sleep_for(0/负)+sleep_until(过去)；try_lock 失败位置高元数补全；四种 mutex 类型 × unique_lock 误用；call_once 等待者 100 轮（ready 闩锁确保先入等待）；moved-from promise/task/future 析构；future 拷贝赋值转移（B 类边界）；shared_lock release/重绑定/二次 unlock；cv_any 谓词自定义锁 |
| `coverage_alloc_fail_test.cpp`（5 TEST） | 全局 `operator new` 计数 + 定点抛 bad_alloc：promise(值/引用/void)、packaged_task 0..7 元 ctor/reset、async deferred/async 0..7 元、thread 创建、async wait-后-析构 的 new-表达式 EH 清理边；结果对象拷贝抛异常的 setter catch 路径（packaged_task/async/deferred）；正常路径回归 |

```bash
cmake -S . -B build-cov -DCXX14_ENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov -j2 --target <18 个 concurrency 测试目标>
ctest --test-dir build-cov -L cxx14_module_concurrency      # 18/18 PASS
python3 tools/coverage_report.py --build-dir build-cov --module concurrency \
        --backend gcov --gate                              # PASS 100%/100%
# 三套数字证据：evidence/coverage_raw.log / coverage_old_exc.log / coverage_gate_final.log
```

## 5. 先红后绿（mutation）证据（3/3 KILLED）

| # | 契约点 | 注入位置 | 注入 | 结果 |
|---|---|---|---|---|
| 1 | future_error::what 前缀 `std::future_error: ` | `future.hpp:201` | replace `"std::future_error: "` → `"future_error: "` | **MUTATION KILLED**（FutureError.WhatHasStdPrefix/ThrownAndCaughtAsLogicError FAIL） |
| 2 | call_once 异常回滚（重试语义） | `mutex.hpp:1148` | replace `__once._M_state = 0;` → `= 2;` | **MUTATION KILLED**（CallOnce.ExceptionRollsBackAndAllowsRetry FAIL） |
| 3 | thread::joinable 语义 | `thread.hpp:306` | replace `return !(_M_id == id());` → `return (_M_id == id());` | **MUTATION KILLED**（ThreadDeathTest.DestructorTerminatesWhenJoinable FAIL） |
| 4 | #8 锁标签 `defer_lock_t` 默认构造 | `mutex.hpp:425` | replace `explicit defer_lock_t() { }` → `explicit defer_lock_t(int) { }` | **SIGNATURE-MUTATION KILLED-BY-BUILD**：签名级探针 `api_conformance_test.cpp` 的 `CXX14_CONFORMANCE_CTOR(cxx14::defer_lock_t, ())` 编译失败（`no matching function for call to defer_lock_t::defer_lock_t()`）；还原后编译通过（GREEN_RC=0） |

命令模板：`python3 tools/test_mutation_smoke.py --repo . --build-dir build-cov --module concurrency --file include/cxx14/concurrency/<hpp> --line N --kind replace --old '<old>' --new '<new>'`
（证据：`evidence/mutation_a.log` / `mutation_b.log` / `mutation_c.log`；注入后头文件均已还原，`git status` 无库改动。）

## 6. 完成核对清单

- [x] 公开头逐项列尽接口行（thread/mutex/lock/cv/future/shared_mutex 全量；含 C 类 3 行与 B 类边界行）
- [x] A 类等价验证；B 类边界与已知差异已登记并测试；C 类有负向用例（12 条 PASS）
- [x] 每契约簇有 gtest 断言（**20 TU / 188 TEST**；无恒真、无 GTEST_SKIP/DISABLED、无 detail include、无自带 main）
- [x] oracle 双标准差分 3 组，逐项 name/value 比对（无静默白名单）
- [x] TSan：15/15 目标 PASS，0 race warning（`-fsanitize=thread`，证据 `evidence/tsan_run4.log`）
- [x] ASan+UBSan：15/15 目标 PASS，0 error（证据 `evidence/asan_run2.log`）
- [x] mutation 3/3 KILLED
- [ ] `coverage_report.py --module concurrency --gate` PASS —— **未完成**（95.7%/65.8%，见 §4）
- [ ] `test_purity`/`test_scope_matrix` 门禁 —— 待 lead 落盘后在主 worktree 跑（沙箱副本无完整工具链路径）
- [ ] 六机验收 —— lead 全局收口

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
