# concurrency 模块 · 1.1.5 属性审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / throw() 申报与真实性）** |
| 模块 | `concurrency`（公开头 `include/cxx14/concurrency/{concurrency,future,mutex,shared_mutex,condition_variable,thread}.hpp`，共 161 处 `throw()`：future 102、mutex 28、shared_mutex 15、condition_variable 12、thread 4） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/concurrency` / `ver115/concurrency`（基线 `84acc17ae`） |
| 参考 | C++14（N4140）[futures.*]/[thread.*]/[thread.mutex.*]/[thread.condition.*]/[thread.once]/[res.on.exception.handling]；**vendored GCC 6.4 libstdc++**（`third_party/gcc-6.4/include/c++/6/{future,thread,mutex,shared_mutex,condition_variable,bits/std_mutex.h,bits/shared_ptr.h}`，唯一基准）＋宿主 g++ 13.3.0 std 作第二观察列（参考漂移单列）；编译器 g++ 13.3.0 / clang++ 18.1.3（C++98/C++14 双模式） |
| 结论 | **P0 = 3（已修复）**：① `condition_variable_any` 的内部 `_Unlock` 析构在 C++14 档隐式 `noexcept(true)`，等待结束重取用户锁若抛异常即 **terminate**（GCC 6.4 为 `~_Unlock() noexcept(false)`，正常路径异常向外传播）；改为显式 `unlock()/lock()` + try/catch 结构，恢复传播语义并消除丢失唤醒次序问题。② `future_errc`/`launch`/`future_status`/`cv_status` 四个枚举载体的构造与 `operator _enum()`（8 处）缺 `throw()`，C++14 `noexcept(...)` 为 false，违反标准/GCC 6.4 无条件 noexcept 基准。③ `launch` 的 17 个位运算重载（`& | ^ ~ &= |= ^=`，含 `_enum` 混合重载）缺 `throw()`，`noexcept(launch::async | launch::deferred)` 等为 false（std 枚举内建运算为 true）。**P2 = 2（已做）**：新增 C++14 属性/运行期回归 1 TU（94 static_assert + 9 TEST）与 C++98 异常传播 unit 1 TU（9 TEST）；cva 头注同步。**P1/B 新登记 0 项**（1.1.4 的 B 组不变）；**参考漂移 6 项**（`future::share` 等）与**跨模块发现 2 项**（smart_ptr `shared_ptr` 系列缺 noexcept；move 缺 noexcept）见 §4。 |
| 验证 | `ctest -R concurrency -j1` **23/23 通过**（18 unit = 17 既有 + 1 新；3 regression；1 atomic_concurrency；1 新 C++14）；`noexcept` 对拍探针 **244 项：基线 DIFF=18 → 修复后 DIFF=0**（B1 载体 14、漂移 5 单列）；运行期探针先红后绿（基线 C++14 exit=134 terminate → 修后 caught=1/exit=0，C++98/C++14 一致）；严格档 g++/clang++ × C++98/C++14 **4/4 rc=0**；基线 C++14 gtest 红 27 处 static_assert → 修复后全绿 |

## 1. 审计口径与范围边界

- 1.1.5 判级（`接口属性审查范围.md` §3）：
  - **P0**：标准/GCC 6.4 为**无条件 noexcept** 而 cxx14 缺失（退化）；条件 noexcept 被写成无条件 throw()（体内可抛）；`throw()` 体内含可抛调用而 C++14 应传播；trait 声称 nothrow 但实际可抛；析构/移动异常规范错误。
  - **P1/B**：C++98 载体导致的近似/不可表达；跨模块归属项。
  - **P2**：载体辅助操作如实标注、测试与文档同步。
  - **真实性红线**：不得伪标 throw()/noexcept；`throw()` 只用于「体内恒不抛」或「标准明定无条件 noexcept（可抛即按契约 terminate，与 GCC 同）」。
- 写域：`include/cxx14/concurrency/**`、`tests/{unit,negative,cxx14}/concurrency/**`、本报告。只读对拍（不改）：`detail/concurrency/**`、平台层 `detail/platform/os/**` 与 `compiler/*atomic*`、`error/system_error.hpp`、`smart_ptr/**`、`functional/**`、`detail/callable*`、`detail/container/allocator.hpp`。
- 排除/边界：
  - C++14 无 `scoped_lock`、无 `shared_mutex` 之外的 C++17 设施；`set_value_at_thread_exit`/`make_ready_at_thread_exit` 为 1.1.4 D 类契约（#23）**不提供**，其缺失已由既有负向测试锁定，本次不补。
  - **不做语言模式分支**：库头/门禁禁止基于 `__cplusplus` 的预处理分支（仅 `type_traits_language.hpp` 例外）；C++98/C++14 共用同一套 `throw()` 源码——`throw()` 在 C++14 档等价 `noexcept(true)`，对「标准/GCC 6.4 无条件 noexcept」项即以 `throw()` 表达；条件 noexcept 在 C++98 无法表达，一律按 §4 登记。
  - `thread.hpp` 的 `#define noexcept throw()` 宏窗口（113–118 与 679–684）：窗口内 4 处 `throw()`（`swap(thread&)`、`swap(thread&,thread&)`、`operator>`、`operator>=`）在 C++14 档词法映射为 `noexcept`，与 GCC 6.4 `thread:310/316/...` 一致，**不误判为退化**。
  - `detail/concurrency/**`（`_Bind_simple`、callable 存储、`abi_select`）与平台层（`native_*`、`cond_timedwait`）只读；发现跨模块缺口只登记并回报 lead。
- 参考清单（GCC 6.4）：
  - `future`：`future`/`shared_future` 移动构造/移动赋值 `noexcept`；`promise()` 无 noexcept；`promise`/`packaged_task`/`future`/`shared_future` 成员/自由 `swap`（promise :1131、packaged_task :1578 `noexcept`）；`future_error` 构造无 noexcept、`what()/code()` `noexcept`；`~_State_baseV2`/`~_Result_base` 虚析构；`_Result() noexcept`（:227）；`_M_set`（引用特化 :293）`noexcept`；`share()` **无** noexcept（:788/831/874）；`async` 无 noexcept；`_M_set_result`/`_M_run_async` 无 noexcept；`_Unlock`（cva）`~_Unlock() noexcept(false)`（condition_variable:199）。
  - `thread`：`thread() noexcept`、`~thread()`、`joinable() noexcept`、`get_id() noexcept`、`hardware_concurrency() noexcept`、`swap`/`operator>`/`>=`、`id` 比较/`hash` `noexcept`；`join`/`detach`/`native_handle` 无 noexcept。
  - `mutex` 族：`mutex()`/`~mutex()` `noexcept`、`lock` 无 noexcept、`try_lock`/`unlock` `noexcept`；`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex` 同构（GCC 6.4 `recursive_timed_mutex::try_lock` **无** noexcept :402；GCC 13/标准为 `noexcept`）；`lock_guard` 构造/析构（adopt 构造无 noexcept :164）；`unique_lock` 构造/析构/`swap`/`release`/`owns_lock`/`operator bool`（adopt 构造无 noexcept :209，`defer` 无、`owns_lock`/`mutex()`/`release()` `noexcept`）；`call_once` 无 noexcept、`once_flag()` `noexcept`、`once_flag` 析构；`this_thread::*`（`get_id`/`yield`/`sleep_for`/`sleep_until`：`sleep_*` 无 noexcept）。
  - `shared_mutex`：`shared_mutex`/`shared_timed_mutex` 构造/析构 `noexcept`、`lock`/`try_lock`/`unlock` / `try_lock_shared` 等（GCC 6.4 与 GCC 13 均无 noexcept 于 lock/try_lock 类）；`shared_lock` 构造/析构/`swap`/`release`（adopt 构造 GCC 6.4 无 noexcept、move noexcept）。
  - `condition_variable`：`condition_variable()`/`~condition_variable()` `noexcept`、`notify_one/notify_all` `noexcept`、`wait(unique_lock&)` GCC 6.4 **noexcept**（GCC 13 已移除）、`wait_for/wait_until` 无 noexcept；`condition_variable_any` 各 wait 无 noexcept、`notify_*` `noexcept`、`_Unlock::lock/unlock` `noexcept`、`~_Unlock() noexcept(false)`；`notify_all_at_thread_exit` 无 noexcept。
- 方法：逐头通读 5 头并对 GCC 6.4 全量 grep 建立真值表；三列 C++14 对拍探针（244 项 `noexcept(expr)` / `is_nothrow_*`）；先红后绿（`git archive 84acc17ae include` 快照 `baseline_include/` 跑同一探针/测试）；运行期异常传播探针（锁违约、用户可抛操作）；新增 C++14/unit gtest；严格档 4 编译；`ctest -R concurrency` 回归。

## 2. 对拍结果

### 2.1 探针矩阵（`-std=c++14`，g++ 13.3.0；`/home/honor/桌面/tmp/cxx14-115-probes/concurrency/`）

`probe_noexcept_v2`（244 项：`noexcept(expr)` 对拍 190 项 + trait 对拍 + 负向/边界；`std` = 宿主 GCC13，`base6.4` = GCC 6.4 手工真值，`cxx14` = 本库）：

```
基线（84acc17ae 头）：TOTAL=244 DIFF=18 DRIFT=5 B1=14
修复后（工作树头）  ：TOTAL=244 DIFF=0  DRIFT=5 B1=14
```

- **DIFF=18 → 0**：全部为本次 P0-2/P0-3 修复面（`make_error_code/condition(future_errc::x)`、`future_errc/launch/future_status/cv_status(_enum)` 构造、四者 `operator _enum()`、`launch` 全部位运算/比较相关表达式；`future::share`、`mutex::native_handle` 等归 DRIFT/B1 单列）。
- **DRIFT=5**（cxx14 = GCC 6.4，GCC 13 已漂移；按 1.1.4 口径以 GCC 6.4/C++14 原文为准，**不改**）：`future::share`（0 vs 1）、`mutex::native_handle`（0 vs 1）、`unique_lock(m, adopt_lock)`（0 vs 1）、`lock_guard(m, adopt_lock)`（0 vs 1）、`condition_variable::wait(unique_lock&)`（1 vs 0）。
- **B1=14**：tag 移动载体（`future<int>`、`shared_future<int>`、`promise<int>`、`packaged_task<int()>`、`thread`、`unique_lock<mutex>`、`shared_lock<shared_timed_mutex>` 的 move_ctor/move_assign）。其中 12 项 cxx14=false/std=true（7 个 move_assign + promise/packaged_task/thread/unique_lock/shared_lock 的 move_ctor）；`future<int>`/`shared_future<int>` move_ctor 为 true（`_Future_ref` 转换 / `shared_future` 拷贝构造 throw() 路径）。1.1.4 B1 不变，本次不修。

### 2.2 参考真值 vs 1.1.4 现状 vs 1.1.5 处置

| 实体/位置 | GCC 6.4 基准 | 1.1.4 现状（C++14 `noexcept`） | 1.1.5 处置 |
|---|---|---|---|
| `condition_variable_any::_Unlock::~_Unlock`（condition_variable.hpp:359-381 旧） | `condition_variable:199` `~_Unlock() noexcept(false)`；正常路径 `_M_lock.lock()` 抛出向外传播 | 无异常规范 → **隐式 noexcept(true)** → 重取用户锁抛异常 **terminate** | **P0-1** 删除 `_Unlock`，wait/wait_until 显式 unlock/lock + try/catch（见 §3） |
| `future_errc(_enum)` / `operator _enum()`（future.hpp:108/109） | enum class 构造/转换不抛、noexcept | false | **P0-2** 补 throw() → true |
| `launch(_enum)` / `operator _enum()`（future.hpp:206/207） | 同上 | false | **P0-2** 补 throw() → true |
| `future_status(_enum)` / `operator _enum()`（future.hpp:322/323） | 同上 | false | **P0-2** 补 throw() → true |
| `cv_status(_enum)` / `operator _enum()`（condition_variable.hpp:56/57） | 同上 | false | **P0-2** 补 throw() → true |
| `launch` 位运算 17 重载（future.hpp:214-310）：`& | ^ ~ &= |= ^=`（launch,launch）+ 10 个 `_enum`/混合重载 | enum class 内建位运算 noexcept(true) | false（`launch::async \| launch::deferred`、`~launch::async`、`l \|= launch::deferred`、`_enum & _enum` 等） | **P0-3** 17 处补 throw() → true |
| `make_error_code(future_errc)` / `make_error_condition`（future.hpp:167/172） | `noexcept` | 函数本身 1.1.4 已 throw()；但参数 `future_errc::x` 转换未标 → `noexcept(make_error_code(future_errc::x))` false | 随 P0-2 修复 → true（变量形式 1.1.4 本已 true） |
| `future/shared_future/promise/packaged_task/thread` 移动构造/赋值、`swap`、析构、`join/detach/get_id`、`valid`、`wait*`、`set_*` | 已逐项对拍 | 已对齐（含 `promise`/`packaged_task` 自由 `swap` `throw()`；`future_error` 构造无 noexcept、`what/code` `throw()`；`packaged_task` 无函数构造/tag 移动构造 `throw()`） | 无需改（负向对照保留：`get/wait*/set_*/operator()/join/detach/async/lock/unlock` 等不标 noexcept） |
| `mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`shared_mutex`/`shared_timed_mutex` 的 ctor/dtor/try_lock/`native_handle` | 6.4 见 §1；`recursive_timed_mutex::try_lock` 6.4 无 noexcept | ctor/dtor/try_lock `throw()`；`lock` 无；`native_handle` 无；`recursive_timed_mutex::try_lock` `throw()` | 无需改；`recursive_timed_mutex::try_lock` 保留（=GCC13/标准，合法强化，登记漂移） |
| `lock_guard`/`unique_lock`/`shared_lock` 构造/析构/move/swap/release/`operator bool`/`owns_lock`/`mutex` | adopt 构造 GCC 6.4 无 noexcept（=cxx14）；defer/move/swap/release 对齐 | 对齐（adopt 无规范→0） | 无需改；adopt 漂移登记 |
| `condition_variable` wait/wait_for/wait_until/notify/ctor/dtor；`condition_variable_any` wait*/notify/pred 重载/ctor/dtor | `cv::wait` noexcept；其余无 | `cv::wait` `throw()`；其余无；cva notify `throw()` | 无需改；`cv::wait` 漂移登记（保持 throw()，体内不可抛路径与 GCC 同） |
| `call_once` / `once_flag` / `this_thread::*` | `once_flag()` noexcept；`call_once` 无；`sleep_*` 无 | 对齐（`once_flag()` `throw()`；`yield/get_id` `throw()`） | 无需改 |
| `async` 各重载 | 无 noexcept | 无 | 无需改（`!noexcept(async(...))` 负向锁定） |
| `notify_all_at_thread_exit`（by-value / tag 重载） | 无 noexcept | 无 | 无需改 |
| `future::share` | `future:788/831/874` **无** noexcept | 无（与 6.4 同） | 保持不标；GCC 13 为 `noexcept`（LWG 2556，GCC13 `future:1064` 注释），登记漂移 |
| `shared_future(const shared_future&)` | 无规范（0） | `throw()`（1） | 保持（=GCC13、标准允许强化；引用计数拷贝恒不抛），登记说明 |
| 1.1.4 D 类不提供：`set_value_at_thread_exit`/`make_ready_at_thread_exit` | — | 不提供（契约 #23） | 本次不补（既有负向测试锁定） |

### 2.3 运行期异常传播对拍（先红后绿）

- `probe_unlock_14_base`（baseline 头 + `-std=c++14`，`condition_variable_any::wait_for` + 第 2 次 `lock()` 抛 `"relock"`）：**exit=134**，`terminate called after throwing an instance of 'std::runtime_error'  what():  relock`（红）。
- `probe_unlock_14_new`：`caught=1 what=relock exit=0`；`probe_unlock_98_new`（`-std=c++98` 旧库路径）同；host `std::condition_variable_any` 同（`caught=1`）。
- `probe_unlock2`（两种语言档结果一致、exit=0）：(a) 重取第 2 次 `lock()` 抛 → `a_relock caught=1 locks=2 unlocks=1`；(b) 首次 `unlock()` 抛 → `b_unlock caught=1 locks=1 unlocks=1`；(c) 正常 1 ms 超时 → `c_normal caught=0 timeout=1 locks=2 unlocks=1`。baseline C++14 在 (a) 同样 exit=134（红）。
- 其余运行期面（C++14 新 gtest 与 unit 共用断言）：`promise::set_value` 拷贝抛传播且可重试、`packaged_task` 用户异常经 `get` 重抛、`async`（async/deferred）用户异常重抛、`call_once` 异常回滚可重试、`unique_lock` 违约抛 `cxx14::system_error`（均绿，见 §7）。

### 2.4 基线红（C++14 gtest）

`g++ -std=c++14 -I baseline_include ... -fsyntax-only tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp` → **27 处 static_assert failed**（`make_error_code(future_errc)` 2、四载体构造/转换 6、launch 位运算/混合 10+、等）；修复后 0。完整基线 DIFF 清单见 `out_noexcept_v2_base.txt`。

## 3. P0（已修复）

### P0-1 `condition_variable_any` 的 `_Unlock` 析构在 C++14 档隐式 noexcept → 重取用户锁抛异常即 terminate

- **位置**：`include/cxx14/concurrency/condition_variable.hpp`（旧 359-381 `_Unlock`；wait 408-420、wait_until 430-441）。
- **根因**：旧实现用 RAII 守卫在 `~_Unlock()` 中重取用户锁；C++98 档无异常规范析构不视为 `noexcept(true)`，C++14 档则**隐式 `noexcept(true)`**，`_M_lock.lock()` 一旦抛出即 `terminate`。GCC 6.4 显式 `~_Unlock() noexcept(false)`（`condition_variable:199`），正常路径异常向外传播。另外旧 `uncaught_exception` 分支在栈展开期吞掉 `lock()` 异常，会留下「用户锁未重取/内部互斥量未释放」的不一致状态；且等待期间抛系统错误时同样经析构被吞/terminate。
- **修复**（同一套源码兼容 C++98/C++14，无语言分支）：删除 `_Unlock`；wait/wait_until 显式：
  1. 构造内部 `unique_lock<mutex>` 并 `cxx14::move` 接管（**先持内部互斥量**，与 GCC 持锁次序一致，避免「先 unlock 用户锁再取内部锁」的丢失唤醒窗口）；
  2. `__lock.unlock()`（失败直接传播，内部锁仍由 `__my_lock2` 释放）；
  3. `try { _M_cond.wait(__my_lock2); } catch (...) { __my_lock2.unlock(); try { __lock.lock(); } catch (...) { } throw; }`（wait_until 同形，`__status = _M_cond.wait_until(__my_lock2, __atime)`）；
  4. 正常路径 `__my_lock2.unlock(); __lock.lock();`（重取失败向外传播，**不 terminate**），wait_until `return __status;`。
- **真实性**：`_M_cond.wait` 的 `catch` 路径可达（`wait_until` → `native_cond_timedwait_until` 可抛 `system_error`），故保留 catch 补偿；`condition_variable::wait` 仍 `throw()`（体内直接 `native_cond_wait`，错误即 `__throw_system_error`→terminate，与 GCC 6.4 noexcept 行为一致）。
- **证据**：§2.3 红/绿；`tests/unit/concurrency/exception_propagation_test.cpp` 与 C++14 gtest 各 3 个 cva 运行期 TEST 锁死 unlock 抛/重取抛/正常超时/谓词唤醒路径。

### P0-2 四个枚举载体的构造与 `operator _enum()` 缺 `throw()`（8 处）

- `future.hpp:108/109` `future_errc(_enum)`、`operator _enum()`；`:206/207` `launch(_enum)`、`operator _enum()`；`:322/323` `future_status(_enum)`、`operator _enum()`；`condition_variable.hpp:56/57` `cv_status(_enum)`、`operator _enum()`。
- **根因**：C++14 中 `std::launch/future_errc/future_status/cv_status` 是枚举，枚举值构造/转换是内建 `noexcept(true)`；本库用 `struct + enum _enum` 载体模拟，构造函数/转换函数漏标 `throw()`，C++14 档 `noexcept(...)` 退化为 false（`future_errc::x`、`make_error_code(future_errc::x)`、`launch::async` 等表达式均受影响）。
- **修复**：8 处补 `throw()`（体内仅枚举/整型赋值，恒不抛）。
- **证据**：baseline DIFF 18 项中 8 项直接对应，修复后 0；C++14 gtest 正向 static_assert（含与 std 对拍）与基线 27 红。

### P0-3 `launch` 位运算 17 个重载缺 `throw()`（future.hpp:214-310）

- 7 个 `(launch, launch)`：`& | ^ ~ &= |= ^=`；10 个 `_enum`/混合：`&(launch,_enum)`、`|(launch,_enum)`、`&(_enum,_enum)`、`|(_enum,_enum)`、`&(_enum,launch)`、`|(_enum,launch)`、`^(launch,_enum)`、`^(_enum,launch)`、`^(_enum,_enum)`、`~(_enum)`。
- **根因（五机汇总轮修正）**：GCC 6.4 原文（`third_party/gcc-6.4/include/c++/6/future:133-160`）的 `launch` 位运算与比较**未标 `noexcept`**，Apple libc++（C++14 档）同样未标；libstdc++ 13/15 标 `noexcept`（std::launch 为枚举，内建位运算恒 true）——属**宿主 std 漂移**。本库按标准允许强化且不违背 GCC 6.4（1.1.4 口径），统一以 `throw()` 对齐 libstdc++ 13/15/标准，不随 libc++ 回退。修复前基线 `noexcept(cxx14::launch::async | cxx14::launch::deferred)`、`noexcept(~cxx14::launch::async)`、`noexcept(l |= cxx14::launch::deferred)` 等为 false。
- **修复**：17 处补 `throw()`（体内仅 `_M_e` 整型/枚举转换，恒不抛）。
- **证据**：baseline DIFF 18 项中 10 项属此面；修复后 0；C++14 gtest 直接断言 cxx14 侧 `noexcept` 为真，**不与宿主 std 对拍**（见 §4 #7；macOS libc++ 的 std 位运算非 noexcept）。

## 4. P1 / B 登记、参考漂移与跨模块发现

- **既有 B 组不变**（1.1.4 已登记）：B1 tag 移动载体（探针 14 行，其中 12 项 `is_nothrow_move_*` 与 std 不同）；B2 safe-bool；B3 scoped-enum 载体可转换性差异。本次**未新增 P1/B**。
- **载体比较歧义（1.1.4 B3 家族，非 1.1.5 回归，未改）**：`future_errc a, b; a == b` 报 `ambiguous overload for 'operator=='`（内建经 `operator _enum` 与 `cxx14::operator==(const error_code&, const error_code&)` 经 `error_code` 模板构造两条路）；`ec == future_errc::x` 可用。属 error/system_error 载体设计面；若后续统一清理建议归 error 模块。
- **参考漂移（以 GCC 6.4 为准保留，登记 8 项）**：
  1. `future::share`：GCC 6.4 无 noexcept（C++14 原文同），GCC 13 标 `noexcept`（LWG 2556，GCC13 `future:1064` 注释）；保持不标（`noexcept(f.share())` false = GCC 6.4）。
  2. `condition_variable::wait(unique_lock&)`：GCC 6.4 noexcept（cxx14 `throw()` 同），GCC 13 移除；保持 `throw()`。
  3. `mutex::native_handle`：GCC 6.4 无、GCC 13 noexcept；保持无。
  4. `unique_lock(m, adopt_lock)`：GCC 6.4 无、GCC 13 noexcept；保持无。
  5. `lock_guard(m, adopt_lock)`：GCC 6.4 无、GCC 13 noexcept；保持无。
  6. `recursive_timed_mutex::try_lock`：GCC 6.4 无、GCC 13/标准 noexcept；cxx14 `throw()`（体内仅 `native_recursive_mutex_trylock`，恒不抛）——=GCC13/标准，**合法强化**，保留。
  - 另 `shared_future(const shared_future&)` cxx14 标 `throw()`（GCC 6.4 无、GCC 13 noexcept）；引用计数拷贝恒不抛，标准允许强化，保留并在此记录。
  7. `std::launch` 位运算 `& | ^ ~ &= |= ^=` 与比较 noexcept：GCC 6.4 原文（`future:133-160`）**无** noexcept，Apple libc++ C++14 档亦无；libstdc++ 13/15 与标准标 `noexcept`（std::launch 为枚举，内建运算恒 true）。cxx14 统一 `throw()` 强化（标准允许、与 GCC 6.4 不冲突），**不随宿主 libc++ 回退**；C++14 gtest 不再与宿主 std 对拍，改为直接断言 cxx14 为真。
  8. `timed_mutex::try_lock` / `recursive_timed_mutex::try_lock`：GCC 6.4 与 libstdc++ 14 均无 noexcept，libstdc++ 13/15 与 libc++ 标；cxx14 保留 `throw()`（#6 为 recursive_timed_mutex 同项，此处覆盖 timed_mutex；体内仅 native trylock，恒不抛），C++14 gtest 同样改为直接断言 cxx14 为真。
- **跨模块发现（只登记回报 lead，未改）**：
  1. **smart_ptr**：`shared_ptr` 拷贝/移动构造、拷贝/移动赋值、`swap` 及 `__shared_ptr` 对应操作在 GCC 6.4 为 `noexcept`（`bits/shared_ptr.h:107/229/271`、`bits/shared_ptr_base.h`），cxx14 均未标（仅 `bad_weak_ptr` 有）；C++14 `noexcept(shared_ptr<int>(sp))` 为 false vs std true，属「GCC 6.4 无条件 noexcept 缺失」类 P0 候选，建议转 smart_ptr 审计。concurrency 的 `throw()` 方法体内调用 shared_ptr 拷贝/tag 移动/swap（`_Future_ref`、cva `_M_mutex`、`_M_future` 状态共享），实际仅原子引用计数、恒不抛，**当前无 terminate 风险**，但跨模块属性不齐。
  2. **move**：algorithm 已报 `cxx14::move`/`move_if_noexcept` 缺无条件 noexcept；concurrency C++14 档 `noexcept(cxx14::move(x))` 同理为 false（属 B/跨模块，非本模块）；本模块 C++14 测试的对拍均用 `declval<const tag<T>&>` 规避载体调用，不依赖该修复。
  3. **error/system_error**：`__throw_system_error` 抛 `cxx14::system_error`（派生 `std::runtime_error`，**非** `std::system_error`）；`future_error` 继承 `logic_error`，`what()` 前缀 `"std::future_error: "` 与 GCC 6.4 同；本次测试按 cxx14 类型断言，无行为变更。
- **继承风险**：`condition_variable::wait`/`notify_*` 与 `future_error` 系列 `throw()` 体内在错误路径可调用 `__throw_system_error`/`__throw_future_error`（→terminate），与 GCC 6.4 同源无条件 noexcept 行为一致，保留；`future.hpp` 的 `_M_break_promise` 等内部 `throw()`（`~_State_baseV2`/`~_Result_base` 期）经对拍无退化。

## 5. P2（已做 / 建议）

- 已做：
  1. `condition_variable.hpp` 文件头注更新（第 13 行：条件等待改为显式解锁/重取用户锁，说明异常传播与持锁次序）；
  2. 新增 `tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp`：**94 处 static_assert**（正向 + 负向 + 与 std 对拍 + 参考漂移锁定）+ **9 个运行期 TEST**（cva 三路径/谓词唤醒、promise 拷贝抛重试、packaged_task/async 异常重抛、call_once 回滚重试、unique_lock 违约）；
  3. 新增 `tests/unit/concurrency/exception_propagation_test.cpp`（C++98 档，9 TEST，与 C++14 档同组运行期断言）；
  4. 探针资产存档 `cxx14-115-probes/concurrency/`（`probe_noexcept_v2.cpp`、`probe_unlock*.cpp`、`diag_*.cpp`、`baseline_include/`、输出）。
- 建议（未做，避免越界）：
  - `docs/test-contract/concurrency.md` 补异常规范条目（本次未改契约文件；新增测试用 `// CONTRACT: concurrency:<n>` 约定可后续补）；
  - `future::share` 若未来升 C++17 口径可补 noexcept（须同步 move 修复）；
  - `future_errc` 比较歧义统一归 error 模块登记。

## 6. 变更文件

| 文件 | 变更 |
|---|---|
| `include/cxx14/concurrency/future.hpp` | +23/-23：`future_errc`/`launch`/`future_status` 构造与 `operator _enum()` 补 `throw()`（6 行）；`launch` 17 个位运算重载补 `throw()` |
| `include/cxx14/concurrency/condition_variable.hpp` | +52/-39：`cv_status` 构造/`operator _enum()` 补 `throw()`（2 行）；删除 `_Unlock`；`condition_variable_any::wait`/`wait_until` 显式 unlock/lock + try/catch；头注 1 行 |
| `tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp` | 新增：94 static_assert + 9 TEST |
| `tests/unit/concurrency/exception_propagation_test.cpp` | 新增：9 TEST（C++98 档异常传播回归） |
| `docs/验证/1.1.5/concurrency.md` | 新增：本报告 |

探针（**不入库**）：`/home/honor/桌面/tmp/cxx14-115-probes/concurrency/`。
未改动 `detail/concurrency/**`、平台层、smart_ptr/error/functional/move 等跨模块文件。

## 7. 构建与验证（本机 g++ 13.3.0 / clang++ 18.1.3，串行 `-j2`）

```sh
W=/home/honor/桌面/tmp/cxx14-115-worktrees/concurrency
B=/home/honor/桌面/tmp/cxx14-115-build-concurrency
cmake -G Ninja -S "$W" -B "$B" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_INFRA_TESTS=OFF
ninja -C "$B" -j2 cxx14_test_cxx14_concurrency_concurrency_cxx14_noexcept_test \
  cxx14_test_unit_concurrency_exception_propagation_test
# 另构建模块内既有 unit_concurrency_* 与 regression_concurrency_* 目标后：
ctest --test-dir "$B" -R concurrency -j1
# 100% tests passed, 0 tests failed out of 23
#   18 unit（17 既有 + 新 exception_propagation_test）
#   3 regression（hunt_r1_c5_01、hunt_r2_d_01、hunt_r2_d_02）
#   1 atomic_concurrency（atomic 模块，标签命中）
#   1 cxx14 新 concurrency_cxx14_noexcept_test
```

- 新增两 TU 直接运行：`exception_propagation_test` 9/9 通过（3 ms）；`concurrency_cxx14_noexcept_test` 9/9 通过（3 ms）。
- 严格档（`-Wall -Wextra -Werror -pedantic-errors -fsyntax-only`，gtest 以 `-isystem` 引入）：
  - `g++ -std=c++98` 与 `clang++ -std=c++98`：`tests/unit/concurrency/exception_propagation_test.cpp` rc=0；
  - `g++ -std=c++14` 与 `clang++ -std=c++14`：`tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp` rc=0。
  - 注：gtest 头在 C++98 严格档自身有 `-Wvariadic-macros`/`-Wc++11-long-long` 告警，按构建系统惯例以 `-isystem` 隔离，与本模块无关。
- 对拍探针（`/home/honor/桌面/tmp/cxx14-115-probes/concurrency/`，`-I $W/include`）：
  - `probe_noexcept_v2` → `TOTAL=244 DIFF=0 DRIFT=5 B1=14`；`probe_noexcept_v2_base`（baseline 头）→ `TOTAL=244 DIFF=18 DRIFT=5 B1=14`；
  - `probe_unlock_14_base` → exit=134 terminate（红）；`probe_unlock_14_new`/`probe_unlock_98_new` → `caught=1 what=relock exit=0`；`probe_unlock2_14`/`probe_unlock2_98` → (a)(b)(c) 结果一致；
  - 基线 C++14 gtest 红：`-I baseline_include` 编译 → 27 处 static_assert failed；修复后 0。
- 未跑全量 327 测试、未跑 negative/infra/API-guard 目标（按要求只做本模块相关）；未 ssh 远程、未动主仓与其他 worktree。

## 8. 后续交接 / 风险

- 分支 `ver115/concurrency` 提交含：2 头 + 2 测试 + 本报告；仅本模块范围。
- 风险/口径：
  1. `condition_variable_any` 的 catch 分支靠 `_M_cond.wait` 抛 `system_error` 触发，属防御路径；运行期测试只覆盖用户锁 unlock/lock 抛（可确定性构造），未构造 `native_cond_timedwait` 失败（需注入平台层错误，超范围）；
  2. `condition_variable::wait`/`notify_*` 的 `throw()` 在底层 pthread 失败时会 terminate，属 GCC 6.4 同源契约；
  3. 若 lead 决定按 GCC 13 而非 GCC 6.4 对齐 `future::share`/`adopt_lock`/`cv::wait` 等 6 项漂移，需统一改口径并在 C++14 gtest 同步（当前按 1.1.4 报告 line 15「以 GCC 6.4 为准」执行）；
  4. 跨模块：smart_ptr `shared_ptr` 系列 noexcept 缺口建议尽快转交 smart_ptr 审计（本模块 throw() 方法依赖其实际不抛，当前无功能风险，但属性面未闭合）；
  5. 任务耗时约 80 分钟（起始 03:06），超出 25–35 分钟目标：主要花在 cva 丢失唤醒次序修正、两档探针/测试迭代与 23 项并发回归。

## 9. 铁面测试整改（G2，2026-12-19）

按 `docs/铁面测试规范.md` 整改：删除 trait 精确性闸门与 `support/cxx14_trait_exact.hpp` 依赖；trait 断言整体迁 `tests/cxx14/concurrency/`（C++14 标准模式，五机同源同断言）并与 `std::` 对拍；C++98 unit 只保留可无条件判定的本库契约断言（`std` 仅作输入数据或公开类型）；`std::runtime_error`/`std::string` 断言改本地异常类型与 `EXPECT_STREQ`/纯 C++98 helper；`lock_test` 本地辅助宏去 `CXX14_` 前缀；`cxx14` 对拍测试注释中性化、标准强制项 `std::` 对拍全部保留、标准未规定项保持 cxx14 直接断言。**`include/**` 未改，无库缺陷**。

### 9.1 删除 / 新增 / 修改测试文件

- **新增（1）**：`tests/cxx14/concurrency/concurrency_cxx14_traits_test.cpp`（446 行，10 TEST，122 EXPECT）：`MoveOnlyTypesAreNotCopyable`、`CopyableControlsAndValueTypes`、`DefaultConstructibilityMatrix`、`FutureCopyPathsAreAllSealed`、`ConstFutureTransferIsRejected`、`ExplicitSingleArgumentConstructorsAndConversions`、`FutureConstBoundaryTraits`、`FutureLvalueCopyIsSealed`、`MoveOnlyTypesConstBoundaryAndCarrierForms`、`LvalueFutureTransferIsSealed`。含 trait 与 `std::` 对拍（标准强制项，如 `future`/`promise`/`packaged_task`/`thread`/`unique_lock`/`shared_lock` 的 `is_move_constructible/assignable`、`is_copy_constructible`、`is_convertible`、单参构造显式性等，两端同值）；`future_error(error_code)` 可构造=true/不可隐式转换=false 以直接断言锁定（本库公开构造属契约，较新 std 实现为私有，不做 std 对拍）。
- **修改 unit（12）**：
  - 闸门迁移 5 文件：`const_test.cpp`、`explicit_test.cpp`、`future_test.cpp`、`ref_test.cpp`、`special_members_test.cpp`（删除 trait_exact 包含与 67 条 `CXX14_EXPECT_TRAIT_*` 闸门，断言迁 §9.2）；`special_members_test.cpp` 的 `expect_move_only` 模板及 `MoveOnlyTypesAreNotCopyable`、`CopyableControlsAndValueTypes`、`DefaultConstructibilityMatrix`、`FutureCopyPathsAreAllSealed` 整测试迁 cxx14，unit 保留运行期构造/析构块。
  - 异常/字符串断言清理 7 文件：`async_test.cpp`、`call_once_test.cpp`、`packaged_task_test.cpp`、`shared_future_test.cpp`、`future_test.cpp`、`promise_test.cpp`、`exception_propagation_test.cpp`（`std::runtime_error`→本地异常类型或 `throw 1/2` + `EXPECT_THROW(..., int)`/`catch (int)`；`std::string` 断言→`EXPECT_STREQ` 与纯 C++98 `starts_with` helper；`promise_test.cpp` 保留 `catch (const std::logic_error&)`——测试契约 `future_error` 派生自 `logic_error`，`<stdexcept>` 仅因此保留；其余不再需要的 `<stdexcept>`/`<string>`/`<cstring>` 删除）。
  - `lock_test.cpp`：本地辅助宏 `CXX14_LOCK_RETRY_ARGS_2..8`/`CXX14_TRY_FAIL_CASE`/`CXX14_LOCK_RETRY_CASE` → `LOCK_RETRY_ARGS_*`/`TRY_FAIL_CASE`/`LOCK_RETRY_CASE`（非能力宏、非条件编译，仅去 `CXX14_` 前缀避免误伤）。
  - `allocator_aware_test.cpp`：仅注释中性化（参考面 C++14 `<future>`）。
- **修改 cxx14（1）**：`concurrency_cxx14_noexcept_test.cpp`（注释中性化：去宿主/编译器/标准库实现名，改「参照实现/契约选择」；标准强制项与 `std::` 对拍全部保留；标准未规定项保持 cxx14 侧直接断言）。
- **其余范围复核**：`tests/negative/concurrency/**`（26 文件）、`tests/regression/concurrency/**`（3 文件）无能力宏/`#if`/`std` 断言对拍；`hunt_r2_d_02_test.cpp` 仅注释中性化（`std::clock()` 语义探测逻辑保留，非编译期闸门/非 `#if`）；`tests/integration/**` 无需改。**无删除测试文件**（concurrency 无能力宏/钩子/裁剪档测试）。

### 9.2 断言迁移与计数

- **闸门删除**：修改文件内 110 行（其中本模块 trait 闸门 67 行 + 其余为 chrono，见 chrono.md §10）+ 删除 TU 内 0 行 + `support/cxx14_trait_exact.hpp` 包含 5 处；**新增 0**。
- **trait 断言迁移（67 条，全部改 `EXPECT_TRUE/FALSE` 进入 `concurrency_cxx14_traits_test.cpp`，标准强制项同时与 `std::` 对拍）**：`const_test.cpp` 3、`explicit_test.cpp` 14、`future_test.cpp` 3、`ref_test.cpp` 12、`special_members_test.cpp` 35（含 `expect_move_only` 19 类型 + `FutureCopyPathsAreAllSealed` 等）。
- **断言/TEST 行计数**：修改文件删 111 行、加 22 行；新增 TU 10 TEST / 122 EXPECT。
- **门禁收尾补强（2026-12-19，lead 复核 2 处）**：① `tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp` 删除失效的 `#include "support/cxx14_std14_checks.hpp"`（R1/R8；文件未使用其任何宏）；② `tests/unit/concurrency/lock_test.cpp` 的 `LockAlgorithm.LockTwoToEightMutexes` 原先仅有 lock/unlock 调用（R6 空断言），补真实断言：2..8 元每把锁 `cxx14::lock(...)` 后以 `OtherThreadTryLock` 验证异线程 `try_lock` 失败（当前线程持有）、unlock 后 `EXPECT_TRUE(try_lock())` 再 unlock，共 +70 条 EXPECT，原调用覆盖不变、未改 R9 宏。
- **直接断言 + 契约选择（标准未规定/实现可变项，保持 cxx14 侧断言，不写成 `std` 对拍）**：`launch` 位运算（`&`/`|`/`^`/`~`/复合赋值）按 C++14 原文与参照实现均无 noexcept 规范，本库统一 `throw()` 强化 → cxx14 直接断言；`timed_mutex::try_lock`/`recursive_timed_mutex::try_lock` 同；`shared_lock(m, adopt_lock)` 非 noexcept 直接断言；`condition_variable::wait`、`mutex::native_handle`、`unique_lock(m, adopt_lock)`、`lock_guard(m, adopt_lock)` 等参照实现无 noexcept 的项按 GCC 6.4/C++14 原文口径保留；`future::share` 参照实现（GCC 6.4）无 noexcept、较新 std 实现有 → 保留参照口径并登记（原 §4 漂移表）。这些为 §4/§6 已登记选择，非测试弱化。
- **旧段落处置**：删除报告末尾「五机汇总轮补充」段（含宿主删对拍/强对拍改直接断言背书）；事实由本节按契约选择登记。

### 9.3 验证证据（pad，2026-12-19；GCC 13.3.0 / Clang 18.1.3）

- 构建：`cmake -S . -B /home/honor/桌面/tmp/cxx14-115-builds/iron-g2 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON`；G2 相关 35 目标 0 错误 0 告警（`iron-g2.build.log`、`iron-g2.build2.log`）。
- `ctest`（chrono + concurrency 相关，含 `-L cxx14_timing` 串行）：非 timing **36/36 PASS**，timing **4/4 PASS**，合计 40/40（其中 concurrency 23 = 18 unit + 3 regression + 2 cxx14；chrono 17）。`iron-g2.ctest.log`、`iron-g2.ctest_timing.log`。
- 负向：`tools/run_negative_tests.py --module concurrency --jobs 2` **26/26 PASS**。
- 严格档：8/8 头文件组合（g++/clang++ × `-std=c++98`/`-std=c++14` × chrono/concurrency 聚合头）0 告警；22 个改动/新增 unit TU（两编译器 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror`，含 `lock_test.cpp` 宏改名、`exception_propagation_test.cpp`、`promise_test.cpp` 等）与 5 个 cxx14 TU（两编译器 `-std=c++14` 同旗标）全部 rc=0（`iron-g2.strict_rc.txt`=0）。
- 门禁：`tools/test_purity.py --module concurrency` **FAIL 0**（8 项全过）；`tools/check_license_headers.py` bad=0；`tools/check_test_includes.py` PASS；`tools/check_contract_refs.py --module concurrency` **FAIL 0**。
- 复跑命令：`ctest -R "cxx14_test_(cxx14_chrono|cxx14_concurrency|unit_chrono|unit_concurrency|integration_chrono|regression_concurrency)"`（非 timing 36、timing 4）。
- 库缺陷：**无**（`include/**` 未改）。

### 9.4 G2 提交信息

- worktree `/home/honor/桌面/tmp/cxx14-iron-worktrees/g2`，分支 `ver115/iron-g2`，基线 `b81b27b5f`；提交仅含本模块测试范围（`tests/unit/{chrono,concurrency}/**`、`tests/cxx14/{chrono,concurrency}/**`、`tests/negative/chrono/neg_steady_clock_absent.cpp`（删）、`tests/regression/concurrency/hunt_r2_d_02_test.cpp`）与本报告、`docs/验证/1.1.5/chrono.md`；未动 `tests/CMakeLists.txt`、`tests/support/**`、`tools/**`、`include/**`、其他模块。
