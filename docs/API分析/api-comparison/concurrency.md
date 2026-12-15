# concurrency API 对照表（1.0.6）

> **口径**：本表按 **1.0.5 API 分类口径**展开（全局 A/B/C/D = **1482 / 1570 / 297 / 652 = 4001**）；本模块
> **A 114 / B 233 / C 8 / D 11 = 366**（runtime 五模块合计 A 439 / B 502 / C 134 / D 127 = 1202）。
> 分类以 1.0.3 冻结 `classification/runtime.csv` 为唯一行集（含 1.0.3 复核修正 F2：`cxx14::detail` 1 行 B→D；
> F3：`std::operator<<(thread::id)` 1 行 C→D）；1.0.5 的 B→A 升级 1 行在 `error`，不在本模块。
> **本表不在 1.0.6 重新分类**。
> 输入：[classification/runtime.csv](../api-surface/classification/runtime.csv)、[classification-1.0.5.md](../api-surface/classification-1.0.5.md)、
> [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)、[diff/differences.csv](../api-surface/diff/differences.csv)、
> [reference/concurrency.md](../api-surface/reference/concurrency.md)、[target/concurrency.md](../api-surface/target/concurrency.md)、[concurrency 契约](../../test-contract/concurrency.md)。

## 0. 模块范围与公开头

| 项 | 内容 |
|---|---|
| 模块 | `concurrency` —— C++11 线程/互斥/条件变量/future/共享互斥；本库以 C++98 线程后端（POSIX/win32）+ `cxx14::tag<T>` 移动载体 + 0–8 元定长展开实现 |
| 公开头 | `include/cxx14/concurrency/concurrency.hpp`（28 行）、`condition_variable.hpp`（525）、`future.hpp`（4690）、`mutex.hpp`（1463）、`shared_mutex.hpp`（444）、`thread.hpp`（684）；共 **6** 个公开头、**7834** 行（`wc -l`，不含 `detail/concurrency/`）；聚合入口 `#include <cxx14/concurrency/concurrency.hpp>` |
| 目标公开面 | `thread`/`thread::id`、`mutex`/`timed_mutex`/`recursive_mutex`/`recursive_timed_mutex`、`unique_lock`/`lock_guard`/`lock`/`try_lock`、`condition_variable`/`condition_variable_any`/`notify_all_at_thread_exit`、`future`/`promise`/`packaged_task`/`shared_future`/`async`、`shared_mutex`/`shared_timed_mutex`/`shared_lock`、`call_once`/`once_flag`、future 错误类别与枚举模拟 |
| 参考实现 | GCC 6.4 libstdc++ C++14：`third_party/gcc-6.4/include/c++/6/{thread,mutex,condition_variable,future,shared_mutex}`、`bits/std_mutex.h`（reference.csv 行数 353） |
| 标准条款 | **[thread.thread.class]/[thread.thread.id]/[thread.thread.this]/[thread.hash]** 30.3、**[thread.mutex]/[thread.lock]/[thread.once]/[thread.condition]** 30.4/30.5、**[futures]/[futures.state]/[futures.errors]/[futures.unique_future]/[futures.shared_future]/[futures.promise]/[futures.task]/[futures.async]** 30.6、**[thread.sharedmutex]/[thread.lock.shared]** 30.4.1.3/30.4.3.1、**[allocator.uses]** |
| 差异行 | 本模块 366 行（reference_only 110 / target_only 188 / signature_mismatch 56 / kind_mismatch 12） |
| 实现状态 | 1.0.4：**12 行 A 已实现**（promise/packaged_task allocator-aware 构造 + `uses_allocator` 偏特化，契约 #27–#29）；`native_*` 7 行 + `execute_native_thread_routine` 1 行移入 `detail::concurrency`（prune L3/L4）。1.0.5：**无源码改动**，233 行 B 全部「保留 B」（[b-actions/runtime.md](../api-surface/b-actions/runtime.md) §4.3，契约 §9） |
| 契约 | [docs/test-contract/concurrency.md](../../test-contract/concurrency.md)（契约行 29：A 16 / B 11 / C 2 / D 0；1.0.4 新增 #27–#29；契约计数与本表差分行数不同口径） |
| 测试 | `tests/unit/concurrency/`（13 TU）、`tests/negative/concurrency/`（21 条负向，含 1.0.5 新增 4 条 9 元拒绝）、跨模块 `tests/integration/daily_thread_pool_test.cpp` 等 |

### 0.1 本模块统计与 1.0.5 口径对齐

| 指标 | 数值 | 说明 |
|---|---:|---|
| A 语义等价 | **114** | 拷贝封印 45 + 表示差异 23 + reference-only 标准成员 19 + allocator-aware 12（1.0.4 实现）+ 基类继承成员 4 + 泛化 `wait_until` 3 + future 偏特化/traits 4 + 漏采标准成员 4 |
| B 可复现边界 | **233** | arity 131 + tag 移动 71 + enum 模拟 23 + 安全 bool 7 + 线程退出钩子 1 |
| C 不可诚实模拟 | **8** | `set_value_at_thread_exit`/`set_exception_at_thread_exit`/`make_ready_at_thread_exit` 线程退出钩子族 |
| D 废弃/政策不提供 | **11** | `native_*` 7（已移 detail）+ `operator<<(thread::id)` 1 + 特性宏 1 + `execute_native_thread_routine` 1（已移 detail）+ `cxx14::detail` 1 |
| 合计 | **366** | A+B+C+D = 114+233+8+11 = 366（严格闭合） |
| inherited / delta | **0 / 366** | 线程/互斥/future 均为 C++11 新增设施，GCC 6.4 `-std=c++98` 参考面无对应公开面 → 全部 C++14 delta |

## 1. A/B/C/D 分类表

> 列约定：「行数」= 差异行数；「数据行/差异行」= `classification/runtime.csv` 数据行 / `diff/differences.csv` 行号；同族 `reason`/`action` 一致。
> 本模块 A/B 行高度交错（拷贝封印/表示差异/tag 载体重载共享大量重载组），故按成因族归并、标注行段；逐行证据始终在 `runtime.csv` 的 `evidence` 列。

### 1.1 A 类（114 行，语义等价）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| A1 拷贝封印（`= delete`→私有未定义声明） | 45 | 240–349 段（26）、1059–1114 段（14）、1184–1194 段（5） / 288–397、3254–3309、3947–3957 段内 | C++14 [thread.thread.class]/[futures.*] 不可拷贝约束；契约 #1/#5–#8/#10/#14 | 已等价（无动作） | 两者都使拷贝用法编译期拒绝，仅诊断形式差异。证据：ref `thread(const thread&) = delete` / `future(const future&) = delete` vs 目标 private 未定义声明 | 契约 #1/#5–#8/#10/#14；负向 `neg_thread_copy_ctor.cpp`、`neg_thread_copy_assign.cpp`、`neg_future_copy_ctor`（future/promise/packaged_task/unique_lock/once_flag 各 1） |
| A2 `noexcept`/`= default`/constexpr/SFINAE/返回类型拼写 | 23 | 1060–1108 段 / 3255–3303 段 | C++14 对应条款；契约 #1–#26 | 已等价（无动作） | `noexcept`→`throw()`、`= default`/constexpr、SFINAE 哑形参、`__clock_t` 特化→通用模板等表示差异；源级语义等价 | 契约 #1–#26；`unit/concurrency/{thread,mutex,condition_variable,lock}_test.cpp` |
| A3 reference_only：默认构造/析构/参考面漏采标准成员 | 19 | 248–343 段 / 296–391 段 | C++14 对应条款；契约 §1 | 已等价（无动作） | `future`/`shared_future`/`packaged_task` 的默认构造/析构、`get`/`share`、`packaged_task` 基类继承成员等参考面独有行；源级语义等价 | 契约 §1；`unit/concurrency/future_test.cpp:TEST(Future, ValueRoundTripAndInvalidAfterGet)`、`shared_future_test.cpp` |
| A4 allocator-aware 构造 + `uses_allocator` 偏特化 | 12 | 244–245,293–296,298–303 / 292–293,341–344,346–351 | C++14 [futures.promise]/[futures.task]（`allocator_arg` 构造）、[allocator.uses]；契约 #17/#18（1.0.4 新增 #27–#29） | **1.0.4 A-2 已实现**（delta） | `promise<T>`/`promise<T&>`/`promise<void>` 的 `promise(allocator_arg_t, const Alloc&[, promise&&])` 6 行、`packaged_task` allocator 构造 4 行、`uses_allocator<promise/packaged_task>` 2 行；C++98 用 `allocator_traits`/`rebind` 诚实实现共享状态分配。证据：`unit/concurrency/allocator_aware_test.cpp`（`PromiseAllocator`/`PackagedTaskAllocator` 组） | 契约 #27–#29；`unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator, UsesAllocatorForSharedStateAndStorage)`、`TEST(PackagedTaskAllocator, UsesAllocatorForStateAndResult)`；负向 `neg_packaged_task_allocator_copy_ctor.cpp` |
| A5 `packaged_task` 成员经基类继承提供（`get_future`/`reset`/`swap`/`valid`） | 4 | 320,322–324 / 368,370–372 | C++14 [futures.task] 30.6.9；契约 #18 | 已等价 | reference 直接声明、本库经 `_Packaged_task_ops` 基类继承；源级调用语义等价（提取口径未展开继承） | 契约 #18；`unit/concurrency/packaged_task_test.cpp:TEST(PackagedTask, GetFutureThenInvoke)`、`TagMoveSwapAndReset` |
| A6 `wait_until`/`try_lock_until` 泛化实现 | 3 | 291,304–305 / 339,352–353 | C++14 [thread.condition.condvar]/[thread.timedmutex.class]/[thread.sharedtimedmutex.class]；契约 #5/#11/#24 | 已等价（更强的可用性） | reference 为 `__clock_t` 专用模板，本库为任意 `Clock` 的通用模板；语义等价 | 契约 #5/#11/#24；`unit/concurrency/condition_variable_test.cpp:TEST(ConditionVariable, WaitUntilWithArbitraryClockTimesOut)` |
| A7 future 显式偏特化→主模板实例化 + `get` 返回类型 traits | 4 | 241,243,1102,1107 / 289,291,3297,3302 | C++14 [futures.unique_future]/[futures.shared_future]；契约 #15/#16 | 已等价 | reference 的 `future<T&>`/`future<void>` 显式偏特化 → 本库主模板实例化（类型/布局/`sizeof` 一致）；`get()` 返回类型经 `detail::_Future_get_result`/`_Shared_future_get_result` traits 拼写（避开 C++98 类内偏特化） | 契约 #15/#16；`unit/concurrency/future_test.cpp:TEST(Future, ReferenceForm)`、`VoidForm` |
| A8 target-only 漏采标准成员（`swap`/`once_flag` 析构） | 4 | 888,897,761,777 / 1650,1659,1523,1539 | C++14 [futures.unique_future]/[futures.shared_future] swap、[thread.once]；契约 #26/#10 | 已等价（reference 漏采） | `future::swap`/`shared_future::swap`/`promise<void>` 自由 `swap` 为标准成员，GCC 6.4 提取未采全；`once_flag` 显式析构（标准为隐式析构）仅提取口径差异 | 契约 #26/#10；`unit/concurrency/promise_test.cpp:TEST(Promise, TagMoveAndSwapForms)`、`future_test.cpp:TEST(Future, TagMoveSwapForms)` |

> A 类只有 A4 的 12 行是「1.0.4 待实现」（已实现）；其余 102 行为已等价/表示差异/漏采。

### 1.2 B 类（233 行，可复现边界；1.0.5 全部保留 B）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| B1 变参模板→0–8 元定长展开（arity） | 131 | 778–887（92：`async`/`call_once`/`lock`/`try_lock`/`swap`/`thread` 等变参展开）；726–733（8：`packaged_task` 类模板 0–8 元特化）；842–859（18：`packaged_task` 构造 target-only arity 载体）；889–896（8：`packaged_task::operator()` 0–8 元）；1079,1098–1099,1101,1105（5：variadic 签名） | C++14 [futures.async]/[futures.task]/[thread.thread.class]/[thread.lock]；契约 #9/#10/#18/#19 | 保留 B | C++98 无变参模板/转发引用/`decltype`：0–8 元定长重载，**9 元起不提供**；2–8 元非 wrapper 实参按 `const&` 转发；`async` 类函数对象需 `result_type`（C++98 无 `decltype`） | 契约 #9/#10/#18/#19；正向后向 `unit/concurrency/async_test.cpp:TEST(Async, LaunchEnumPolicyZeroToEightArguments)`、`call_once_test.cpp:TEST(CallOnce, AcceptsZeroToSevenLvalueArguments)`；负向 `neg_async_nine_args.cpp`、`neg_call_once_nine_args.cpp`、`neg_thread_nine_args.cpp`、`neg_packaged_task_nine_signature_args.cpp`（1.0.5 新增） |
| B2 `cxx14::tag<T>` 移动载体（右值引用→tag） | 71 | 250–348 段内 21（reference 右值移动构造/赋值）；738–755,762–770 段内 27（`packaged_task` 按 0–8 元签名构造/析构，tag 方案）；1066–1113 段内 12（右值移动 tag）；907–913（7：`packaged_task` 移动赋值经基类 `using`）；734（1：`future` tag 构造）；1185,1192,1195（3：tag 移动 kind 差异） | C++14 [futures.unique_future]/[futures.shared_future]/[futures.promise]/[futures.task]/[thread.thread.class] 移动语义；契约 #1/#7/#15–#18/#25/#26 | 保留 B | C++98 无右值引用/移动语义：`cxx14::tag<T>` 载体 O(1) 接管共享状态/所有权、源置空；源级需 `cxx14::move`，异常规范 `noexcept`→`throw()`/无规格；`packaged_task` 移动赋值经基类 `using _Ops::operator=` | 契约 #1/#7/#15–#18/#25/#26；`unit/concurrency/{future,promise,packaged_task,shared_future,thread}_test.cpp` 的 tag 移动/交换用例（如 `TEST(Future, TagMoveSwapForms)`） |
| B3 `enum class`→`struct + enum _enum` 模拟 | 23 | 280–290（11：`cv_status`/`future_errc`/`future_status` 枚举值）；1187–1190（4：`enum class`→struct kind 差异）；773–776（4：`launch` 位运算）；735–737（3：scoped enum 模拟构造）；899（1：`is_error_code_enum<future_errc::_enum>`） | C++11 `enum class` 的 C++98 模拟；契约 #13/#20–#22、§7.1 | 保留 B | `cv_status`/`future_errc`/`future_status`/`launch` 的 `X::enumerator` 拼写/值等价，但 `X` 是 struct：可隐式转 `_enum`/`int`、不可作枚举模板实参/无强类型；`launch` 位运算与 `is_error_code_enum<future_errc::_enum>` 特化为配套 | 契约 #13/#20–#22、§7.1；`unit/concurrency/future_test.cpp:TEST(FutureStatus, ScopedEnumSimulationBoundary)`（1.0.5 新增）、`TEST(FutureStatus, EnumeratorsDistinct)`、`TEST(LaunchPolicy, BitwiseComposition)`、`TEST(CvStatus, EnumeratorsDistinctAndIntConvertible)` |
| B4 安全 bool 载体（`unique_lock`/`shared_lock` + enum 转换算子） | 7 | 277–278（2：`explicit operator bool`）；756–758（3：scoped enum `operator _enum`）；759–760（2：target-only 安全 bool 转换） | C++11 `explicit operator bool` 的 C++98 载体；契约 #7/#25 | 保留 B | C++98 无 `explicit` 转换函数 → 成员函数指针安全 bool（可隐式转 `bool`，std 为 explicit） | 契约 #7/#25；`unit/concurrency/lock_test.cpp`、`mutex_test.cpp` 安全 bool 用例 |
| B5 `notify_all_at_thread_exit` 线程退出钩子 | 1 | 772 / 1534 | C++14 [thread.condition.nonmember]；契约 #14 | 保留 B | reference 漏采；本库以线程专有数据（TSS）析构器等价实现，通知发生在线程退出阶段（非调用点） | 契约 #14；`unit/concurrency/condition_variable_test.cpp:TEST(NotifyAllAtThreadExit, WakesWaiterWhenThreadExits)` |

> B 闭合：131 + 71 + 23 + 7 + 1 = 233；逐行 disposition 见 [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)（`family=concurrency-*`，233 行全部「保留 B」）。
> 1.0.5 新增 4 条 9 元负向（`neg_async_nine_args`/`neg_call_once_nine_args`/`neg_thread_nine_args`/`neg_packaged_task_nine_signature_args`）与 1 条 enum 边界 TEST，把 arity/enum 边界固化为可复现证据。

### 1.3 C 类（8 行，C++98 不可诚实模拟，显式不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| C1 线程退出钩子族（`promise::set_value_at_thread_exit`/`set_exception_at_thread_exit`/`packaged_task::make_ready_at_thread_exit`） | 8 | 321,328–334 / 369,376–382 | C++14 [futures.promise]/[futures.task]；契约 #23 | 不提供 | C++98 无线程退出钩子；退化为「立即就绪」即语义谎言（就绪时机/析构顺序可观察），故整族不提供 | 契约 #23；负向 `neg_future_set_value_at_thread_exit.cpp`、`neg_packaged_task_make_ready_at_thread_exit.cpp` |

### 1.4 D 类（11 行，废弃/政策不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| D1 `cxx14` 层 `using detail::concurrency::native_*` 内部平台原语 | 7 | 900–906 / 1662–1668 | 政策：内部名不提供；extra-audit L3 | **1.0.4 已删除顶层 using**（仅 `detail::concurrency::native_*`） | `__gthread_*` 是宿主内部名，不冒充公开面；`thread::native_handle_type`/`native_handle()` 标准成员保留 | [prune-report.md](../api-surface/prune-report.md) L3；负向 `neg_native_names_not_exported.cpp` |
| D2 `std::operator<<(ostream&, thread::id)` | 1 | 292 / 340 | C++14 有 [thread.thread.id] 流输出；契约 #4（契约记 C） | D 政策不提供（1.0.3 复核 F3 由 C→D） | C++98 可写但项目政策不提供（不新增 ostream 依赖/ABI）；负向锁定不可用 | 契约 #4（C→D 待统一）；负向 `neg_thread_id_ostream.cpp` |
| D3 `__cpp_lib_shared_timed_mutex` 特性测试宏 | 1 | 306 / 354 | 特性测试宏（SD-6），非 C++14 标准正文 | 不提供（政策） | 本库 `shared_timed_mutex` 为 pthread 实现（契约 #24 B），定义该宏即把 B 近似声明为完整 C++14 特性 → 谎报 | 契约 #24；`neg_shared_timed_mutex_copy_ctor.cpp` |
| D4 `execute_native_thread_routine` 内部 trampoline | 1 | 771 / 1533 | 政策：内部实现设施；extra-audit L4 | **1.0.4 已移入 `detail::concurrency`**（仍 `static`） | 仅线程启动例程使用，无外部 ABI，不应作为公开名 | [prune-report.md](../api-surface/prune-report.md) L4；负向 `neg_execute_native_thread_routine_not_exported.cpp` |
| D5 `cxx14::detail` 内部命名空间 | 1 | 898 / 1660 | 内部命名空间，extra-audit L12 | D 政策：保留内部名，不计公开面 | 1.0.3 复核 F2：`cxx14::detail` 是 internal linker name，非公开 API；不提供任何 `detail` 子名承诺 | [classification/runtime.md](../api-surface/classification/runtime.md) §复核修正 F2 |

> D 闭合：7 + 1 + 1 + 1 + 1 = 11。D1/D4 已由 1.0.4 `prune` 在源码面消除；D2 由 1.0.3 复核 F3 从 C 改判 D。

### 1.5 闭合校验

- 模块闭合：**114 + 233 + 8 + 11 = 366** = `diff/differences.csv` 中 `module=concurrency` 差异行数（110 + 188 + 56 + 12）。
- 1.0.5 处置闭合：B `233 = 保留 B 233 + 升级 A 0`；1.0.4 A 实现 12 行（A4）。
- 复算片段（仓库根）：

```bash
python3 - <<'PY'
import csv,collections
rows=[r for r in csv.DictReader(open('docs/API分析/api-surface/classification/runtime.csv',encoding='utf-8')) if r['module']=='concurrency']
print(collections.Counter(r['class'] for r in rows), sum(1 for r in rows))
PY
# 期望：Counter({'A': 114, 'B': 233, 'C': 8, 'D': 11}) 366；1.0.3 修正 F2/F3 后口径
```

## 2. GCC 6.4 差异摘要

| 指标 | reference（GCC 6.4 C++14） | target（本库 `cxx14`） | matched | reference_only | target_only | signature_mismatch | kind_mismatch |
|---|---:|---:|---:|---:|---:|---:|---:|
| concurrency | 353 | 431 | 175 | 110 | 188 | 56 | 12 |

- **target_only 188**：B 类 174（arity 92+27+20+8+8+7+4+3+3+1+1；含 `packaged_task` 0–8 元展开/tag 载体重载/enum 模拟/安全 bool 载体）+ A 类 4（A8 漏采标准成员 2+1+1）+ D 类 10（`native_*` 7 + trampoline 1 + `cxx14::detail` 1 + 特性宏 1）。与 container/tuple 的 arity 展开同构，是 C++98 变参替代的必然产物。
- **reference_only 110**：A 66（拷贝封印 26 + 默认构造/析构/漏采标准成员 19 + allocator-aware 构造 12 + `packaged_task` 基类继承成员 4 + `wait_until` 3 + future 显式偏特化 2）+ B 34（tag 21 + enum 11 + 安全 bool 2）+ C 8（线程退出钩子）+ D 2（`operator<<(thread::id)` 1 + 特性宏 1）。
- **signature_mismatch 56**：A 39（`noexcept`/SFINAE 23 + 拷贝封印 14 + `get` traits 2）+ B 17（tag 移动 12 + arity 5）。
- **kind_mismatch 12**：拷贝封印 5（A）+ enum 模拟 4 + tag 移动 3（B）。
- **kind_mismatch 12**：enum class→struct 模拟（B3 4）+ 构造/赋值 kind 变化（B2 3）+ 拷贝封印（A1 5）。
- **GCC 6.4 与标准的偏差/提取口径**：(1) `notify_all_at_thread_exit` 在 GCC 6.4 参考面未采到公开行（B5，reference 漏采）；(2) `future/shared_future::swap`、`promise<void>` 自由 `swap` 为参考提取遗漏（A8）；(3) GCC 6.4 以 `__clock_t` 专用 `wait_until` 实现，本库为通用模板（A6，更强可用性）。

## 3. C++98 inherited vs C++14 delta

| 类 | inherited | delta | 合计 | 说明 |
|---|---:|---:|---:|---|
| A | 0 | 114 | 114 | 线程/互斥/future 是 C++11 新增设施，C++98 面无可转发实体 |
| B | 0 | 233 | 233 | arity/tag/enum/safe-bool 载体均为本库 C++14 delta |
| C | 0 | 8 | 8 | 线程退出钩子无 C++98 对应物 |
| D | 0 | 11 | 11 | 内部名/特性宏/政策项 |
| **合计** | **0** | **366** | **366** | 本模块 1.0.4 A 实现 = **12 行**（全部 delta：A4 allocator-aware） |

- `concurrency` 与 `error` 不同：GCC 6.4 `-std=c++98` 下没有 `<thread>`/`<future>` 可用实体，不能 `using` 转发；366 行全部是 C++14 delta。
- 1.0.4 的 A 实现全局 102 行中，本模块贡献 **12 行 delta**（container 23 + concurrency 12 + functional 2 = 37 delta；其余 65 行为 error inherited）——本模块是 runtime 组唯一有 delta A 实现的模块。
- inherited/delta 是「C++98 基线可转发性」维度，不改变 A/B/C/D 类值（分类口径见 [classification-cxx98-baseline.md](../api-surface/classification-cxx98-baseline.md) §1）。

## 4. 契约/测试锚点与待统一项

- **契约锚点**：[concurrency 契约](../../test-contract/concurrency.md) §1（#1–#29；#27–#29 = 1.0.4 allocator-aware 构造与 `uses_allocator`）、§8（1.0.3 公开面收缩：`native_*`/`execute_native_thread_routine` 移 detail）、§9（1.0.5 B 类处置）。
- **测试锚点**：`tests/unit/concurrency/{thread,thread_invoke,future,promise,packaged_task,shared_future,async,call_once,lock,mutex,condition_variable,shared_mutex,allocator_aware}_test.cpp`；负向 21 条（`tests/negative/concurrency/`，含 1.0.5 新增 4 条 9 元拒绝与 `neg_thread_id_ostream`）；`tests/integration/daily_thread_pool_test.cpp`、`chrono_thread_test.cpp`。
- **待统一项（交 task-8/lead，本表不改契约）**：
  1. 契约把 tag 移动/赋值（#1/#7/#16/#17/#25/#26）、lock/try_lock arity（#9）、`future_status` enum 模拟（#21）等记 **A**，1.0.3 分类判 **B**（C++98 语言边界，见 [classification/runtime.md](../api-surface/classification/runtime.md) §7-2/7-3/7-4；[b-actions/runtime.md](../api-surface/b-actions/runtime.md) §7-1）。
  2. 契约 #4 把 `operator<<(thread::id)` 记 **C**，1.0.3 复核 F3 改判 **D**（政策不提供而非不可模拟）。
  3. `notify_all_at_thread_exit` 在契约 #14 记 B（TSS 等价），差量表 B5 同口径；线程退出钩子族 C1 由契约 #23 登记，两套接口口径并存已注明。

## 5. 模块结论

- **A 114 行语义清晰**：拷贝封印/表示差异/reference 漏采/allocator-aware（1.0.4 已实现）；1.0.4 在本模块完成 runtime 组唯一的 delta A 实现（12 行）。
- **B 233 行是模块主特征**：C++98 无变参模板/右值引用/enum class/explicit bool → arity 131、tag 71、enum 23、safe-bool 7、线程退出钩子 1；1.0.5 全部保留 B 并补 4 条 9 元负向 + enum 边界 TEST，未把近似冒充 A。
- **C 8 行与 D 11 行边界干净**：线程退出钩子族（语义谎言）与内部名/特性宏/流输出政策项，均有负向锁定；D1/D4 已由 1.0.4 prune 消除。
- **GCC 6.4 校准点**：reference 漏采 `notify_all_at_thread_exit`/`swap`、`__clock_t` 专用模板与 enum class 表示形态，已在 §2 注明，不当作目标缺面或多面。
- **后续动作**：契约 #1/#7/#9/#16/#17/#21/#25/#26 的 A→B 与 #4 的 C→D 类列统一（task-8 文档轮），不涉及本模块语义修复。
