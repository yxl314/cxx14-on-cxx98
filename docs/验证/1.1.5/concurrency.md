# concurrency 模块 · 1.1.5 属性审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / throw() 申报与真实性）** |
| 模块 | `concurrency`（公开头 `include/cxx14/concurrency/{concurrency,future,mutex,shared_mutex,condition_variable,thread}.hpp`，共 161 处 `throw()`：future 102、mutex 28、shared_mutex 15、condition_variable 12、thread 4） |
| worktree / 分支 | 审计：`/home/honor/桌面/tmp/cxx14-115-worktrees/concurrency` @ `ver115/concurrency`（基线 `84acc17ae`）；铁面测试整改：`/home/honor/桌面/tmp/cxx14-iron-worktrees/g2` @ `ver115/iron-g2`（基线 `b81b27b5f`，提交 `2768b57d1`、`99a6c5084`） |
| 参考 | C++14（N4140）`[futures.*]`/`[thread.*]`/`[thread.mutex.*]`/`[thread.condition.*]`/`[thread.once]`/`[res.on.exception.handling]`；**GCC 6.4 libstdc++**（`third_party/gcc-6.4/include/c++/6/{future,thread,mutex,shared_mutex,condition_variable,bits/std_mutex.h,bits/shared_ptr.h}`，**唯一基准**）；libstdc++ 13（g++ 13.3.0）仅作「标准未规定/实现可变项」的证据（不作基准，§4.2）；编译器 g++ 13.3.0 / clang++ 18.1.3（C++98/C++14 双模式） |
| 结论 | **P0 = 3（已修复）**：① `condition_variable_any` 旧内部 `_Unlock` 析构在 C++14 档隐式 `noexcept(true)`，等待结束重取用户锁若抛异常即 **terminate**（GCC 6.4 为 `~_Unlock() noexcept(false)`）；改为显式 `unlock()/lock()` + try/catch 结构，恢复异常传播并消除丢失唤醒窗口。② `future_errc`/`launch`/`future_status`/`cv_status` 四个枚举载体的构造与 `operator _enum()`（8 处）缺 `throw()`，C++14 `noexcept(...)` 为 false。③ `launch` 的 17 个位运算重载（`& | ^ ~ &= |= ^=`，含 `_enum` 混合重载）缺 `throw()`，`noexcept(launch::async \| launch::deferred)` 等为 false；统一 `throw()` 强化（契约选择，§4.2）。**P2 = 3（已做）**：新增 C++14 属性/运行期回归 TU（94 static_assert + 9 TEST）、C++98 异常传播 unit TU（9 TEST）、C++14 trait 迁移 TU（10 TEST）；`condition_variable` 头注更新。**P1/B 新登记 0 项**（1.1.4 B 组不变）；**标准未规定/实现可变项（契约选择）8 项**（§4.2，C++14 测试统一 cxx14 直接断言并登记）；**跨模块 3 项**（smart_ptr、move 已由各自 1.1.5 审计闭环/更新；error 行为说明，§4.3）。 |
| 验证 | `ctest` concurrency 范围 **23/23 PASS**（18 unit + 3 regression + 2 cxx14）；chrono+concurrency 合计 **40/40**（非 timing 36/36 + timing 4/4 串行）；负向 concurrency **26/26**；`noexcept` 对拍探针 **244 项：基线 DIFF=18 → 修复后 DIFF=0**（标准未规定项 5 单列、B1 载体 14 单列）；运行期探针先红后绿（C++14 基线 exit=134 terminate → 修后 caught=1/exit=0，C++98 同）；严格档（8 头 + 22 unit TU + 5 cxx14 TU，g++/clang++ × C++98/C++14）0 告警；门禁 `test_purity.py` FAIL 0、license bad=0、includes PASS、contract PASS；基线 C++14 gtest 红 27 处 static_assert → 修复后全绿 |

## 1. 审计口径与范围边界

- 1.1.5 判级（`接口属性审查范围.md` §3）：
  - **P0**：标准/GCC 6.4 为**无条件 noexcept** 而 cxx14 缺失（退化）；条件 noexcept 被写成无条件 throw()（体内可抛）；`throw()` 体内含可抛调用而 C++14 应传播；trait 声称 nothrow 但实际可抛；析构/移动异常规范错误。
  - **P1/B**：C++98 载体导致的近似/不可表达；跨模块归属项。
  - **P2**：载体辅助操作如实标注、测试与文档同步。
  - **真实性红线**：不得伪标 throw()/noexcept；`throw()` 只用于「体内恒不抛」或「标准明定无条件 noexcept（可抛即按契约 terminate，与 GCC 同）」。
- **铁面测试口径**：测试侧零平台/编译器宏、零能力分档、零 `#if`（除 include guard）、零跳过/放宽；C++14 `std` 对拍统一在 `tests/cxx14/concurrency/`，标准强制项严格 `std::` 对拍/断言；标准未规定项统一 cxx14 直接断言并登记为「契约选择」（§4.2）。
- 写域：`include/cxx14/concurrency/**`、`tests/{unit,regression,cxx14,negative}/concurrency/**`、`tests/cxx14/concurrency/**`、本报告。只读对拍（不改）：`detail/concurrency/**`、平台层 `detail/platform/os/**` 与 `compiler/*atomic*`、`error/system_error.hpp`、`smart_ptr/**`、`functional/**`、`detail/callable*`、`detail/container/allocator.hpp`。
- 排除/边界：
  - C++14 无 `scoped_lock`、无 `shared_mutex` 之外的 C++17 设施；`set_value_at_thread_exit`/`make_ready_at_thread_exit` 为 1.1.4 D 类契约（#23）**不提供**，其缺失已由既有负向测试锁定，本次不补。
  - **不做语言模式分支**：库头/门禁禁止基于 `__cplusplus` 的预处理分支（仅 `type_traits_language.hpp` 例外）；C++98/C++14 共用同一套 `throw()` 源码——`throw()` 在 C++14 档等价 `noexcept(true)`，对「标准/GCC 6.4 无条件 noexcept」项即以 `throw()` 表达；条件 noexcept 在 C++98 无法表达，按 §4.2 登记。
  - `thread.hpp` 的 `#define noexcept throw()` 宏窗口（113–118 与 679–684）：窗口内 4 处 `throw()`（`swap(thread&)`、`swap(thread&,thread&)`、`operator>`、`operator>=`）在 C++14 档词法映射为 `noexcept`，与 GCC 6.4 `thread:310/316/...` 一致，**不误判为退化**。
  - `detail/concurrency/**`（`_Bind_simple`、callable 存储、`abi_select`）与平台层（`native_*`、`cond_timedwait`）只读；发现跨模块缺口只登记并回报 lead。
- 参考清单（GCC 6.4）：
  - `future`：`future`/`shared_future` 移动构造/移动赋值 `noexcept`；`promise()` 无 noexcept；`promise`/`packaged_task`/`future`/`shared_future` 成员/自由 `swap`（promise :1131、packaged_task :1578 `noexcept`；future/shared_future 无 swap）；`future_error` 构造无 noexcept、`what()/code()` `noexcept`；`~_State_baseV2`/`~_Result_base` 虚析构；`_Result() noexcept`（:227）；`_M_set`（引用特化 :293）`noexcept`；`share()` **无** noexcept（:788/831/874）；`async` 无 noexcept；`_M_set_result`/`_M_run_async` 无 noexcept；`_Unlock`（cva）`~_Unlock() noexcept(false)`（condition_variable:199）。
  - `thread`：`thread() noexcept`、`~thread()`、`joinable() noexcept`、`get_id() noexcept`、`hardware_concurrency() noexcept`、`swap`/`operator>`/`>=`、`id` 比较/`hash` `noexcept`；`join`/`detach`/`native_handle` 无 noexcept。
  - `mutex` 族：`mutex()`/`~mutex()` `noexcept`、`lock` 无 noexcept、`try_lock`/`unlock` `noexcept`；`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex` 同构（`recursive_timed_mutex::try_lock` GCC 6.4 **无** noexcept :402）；`lock_guard` 构造（adopt 构造无 noexcept :164）/析构 noexcept；`unique_lock` 构造/析构/`swap`/`release`/`owns_lock`/`operator bool`（adopt 构造 6.4 无 noexcept :209，`defer` 无、`owns_lock`/`mutex()`/`release()` `noexcept`）；`call_once` 无 noexcept、`once_flag()` `noexcept`、`once_flag` 析构；`this_thread::*`（`get_id`/`yield` `noexcept`，`sleep_*` 无 noexcept）。
  - `shared_mutex`：`shared_mutex`/`shared_timed_mutex` 构造/析构 `noexcept`；`lock`/`try_lock`/`unlock`/`try_lock_shared` 等无 noexcept（GCC 6.4）；`shared_lock` 构造/析构/`swap`/`release`（adopt 构造 6.4 无 noexcept、move noexcept）。
  - `condition_variable`：`condition_variable()`/`~condition_variable()` `noexcept`、`notify_one/notify_all` `noexcept`、`wait(unique_lock&)` GCC 6.4 **noexcept**（:92）、`wait_for/wait_until` 无 noexcept；`condition_variable_any` 各 wait 无 noexcept、`notify_*` `noexcept`、`_Unlock::lock/unlock` `noexcept`、`~_Unlock() noexcept(false)`；`notify_all_at_thread_exit` 无 noexcept。
- 方法：逐头通读 5 头并对 GCC 6.4 全量 grep 建立真值表；三列 C++14 对拍探针（244 项 `noexcept(expr)` / `is_nothrow_*`）；先红后绿（`git archive 84acc17ae include` 快照 `baseline_include/` 跑同一探针/测试）；运行期异常传播探针（锁违约、用户可抛操作）；新增 C++14/unit gtest；严格档双编译器双模式；`ctest` 回归；铁面整改（G2）迁移与门禁复跑。

## 2. 对拍结果

### 2.1 探针矩阵（`-std=c++14`，g++ 13.3.0；`/home/honor/桌面/tmp/cxx14-115-probes/concurrency/`）

`probe_noexcept_v2`（244 项：`noexcept(expr)` 对拍 190 项 + trait 对拍 + 负向/边界；`std` = libstdc++ 13，`base6.4` = GCC 6.4 手工真值，`cxx14` = 本库）：

```
基线（84acc17ae 头）：TOTAL=244 DIFF=18 DRIFT=5 B1=14
修复后（工作树头）  ：TOTAL=244 DIFF=0  DRIFT=5 B1=14
```

- **DIFF=18 → 0**：全部为本次 P0-2/P0-3 修复面（`make_error_code/condition(future_errc::x)`、`future_errc/launch/future_status/cv_status(_enum)` 构造、四者 `operator _enum()`、`launch` 全部位运算/比较相关表达式）。
- **DRIFT=5**（cxx14 与 GCC 6.4 一致、与 libstdc++ 13 不同；属标准未规定/实现可变项，契约选择保留，§4.2）：`future::share`（0/0）、`mutex::native_handle`（0/0）、`unique_lock(m, adopt_lock)`（0/0）、`lock_guard(m, adopt_lock)`（0/0）、`condition_variable::wait(unique_lock&)`（1/1）。
- **B1=14**：tag 移动载体（`future<int>`、`shared_future<int>`、`promise<int>`、`packaged_task<int()>`、`thread`、`unique_lock<mutex>`、`shared_lock<shared_timed_mutex>` 的 move_ctor/move_assign）。其中 12 项 cxx14=false/std=true（7 个 move_assign + promise/packaged_task/thread/unique_lock/shared_lock 的 move_ctor）；`future<int>`/`shared_future<int>` move_ctor 为 true（`_Future_ref` 转换 / `shared_future` 拷贝构造 `throw()` 路径）。1.1.4 B1 不变，本次不修。
- **另 3 项强化**（cxx14=1 与 libstdc++ 13 同、与 GCC 6.4 不同；契约选择，§4.2）：`recursive_timed_mutex::try_lock`、`timed_mutex::try_lock`、`launch` 位运算。

### 2.2 参考真值 vs 1.1.4 现状 vs 1.1.5 处置

| 实体/位置 | GCC 6.4 基准 | 修复前（1.1.4 基线，C++14 `noexcept`） | 1.1.5 处置 |
|---|---|---|---|
| `condition_variable_any::_Unlock::~_Unlock`（condition_variable.hpp:359-381 旧） | `condition_variable:199` `~_Unlock() noexcept(false)`；正常路径 `_M_lock.lock()` 抛出向外传播 | 无异常规范 → **隐式 noexcept(true)** → 重取用户锁抛异常 **terminate** | **P0-1** 删除 `_Unlock`，wait/wait_until 显式 unlock/lock + try/catch（见 §3） |
| `future_errc(_enum)` / `operator _enum()`（future.hpp:108/109） | enum class 构造/转换不抛、noexcept | false | **P0-2** 补 throw() → true |
| `launch(_enum)` / `operator _enum()`（future.hpp:206/207） | 同上 | false | **P0-2** 补 throw() → true |
| `future_status(_enum)` / `operator _enum()`（future.hpp:322/323） | 同上 | false | **P0-2** 补 throw() → true |
| `cv_status(_enum)` / `operator _enum()`（condition_variable.hpp:56/57） | 同上 | false | **P0-2** 补 throw() → true |
| `launch` 位运算 17 重载（future.hpp:214-310）：`& \| ^ ~ &= \|= ^=`（launch,launch）+ 10 个 `_enum`/混合重载 | 无 noexcept（`future:133-160` 自由函数未标；libc++ C++14 档同） | false（`launch::async \| launch::deferred`、`~launch::async`、`l \|= launch::deferred`、`_enum & _enum` 等） | **P0-3** 17 处补 throw() → true（强化，§4.2） |
| `make_error_code(future_errc)` / `make_error_condition`（future.hpp:167/172） | `noexcept` | 函数本身 1.1.4 已 `throw()`；但参数 `future_errc::x` 转换未标 → `noexcept(make_error_code(future_errc::x))` false | 随 P0-2 修复 → true（变量形式 1.1.4 本已 true） |
| `future/shared_future/promise/packaged_task/thread` 移动构造/赋值、`swap`、析构、`join/detach/get_id`、`valid`、`wait*`、`set_*` | 已逐项对拍 | 已对齐（含 `promise`/`packaged_task` 自由 `swap` `throw()`；`future_error` 构造无 noexcept、`what/code` `throw()`；`packaged_task` 无函数构造/tag 移动构造 `throw()`） | 无需改（负向对照保留：`get/wait*/set_*/operator()/join/detach/async/lock/unlock` 等不标 noexcept） |
| `mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`shared_mutex`/`shared_timed_mutex` 的 ctor/dtor/try_lock/`native_handle` | 见 §1；`recursive_timed_mutex::try_lock` 6.4 无 noexcept | ctor/dtor/try_lock `throw()`；`lock` 无；`native_handle` 无；`recursive_timed_mutex::try_lock` `throw()` | 无需改；`recursive_timed_mutex::try_lock` 保留（强化，§4.2）；`native_handle` 按 6.4（§4.2） |
| `lock_guard`/`unique_lock`/`shared_lock` 构造/析构/move/swap/release/`operator bool`/`owns_lock`/`mutex` | adopt 构造 GCC 6.4 无 noexcept（=cxx14）；defer/move/swap/release 对齐 | 对齐（adopt 无规范 → 0） | 无需改；adopt 构造按 6.4 保留（§4.2） |
| `condition_variable` wait/wait_for/wait_until/notify/ctor/dtor；`condition_variable_any` wait*/notify/pred 重载/ctor/dtor | `cv::wait` noexcept；其余无 | `cv::wait` `throw()`；其余无；cva notify `throw()` | 无需改；`cv::wait` 按 GCC 6.4 保留 `throw()`（§4.2） |
| `call_once` / `once_flag` / `this_thread::*` | `once_flag()` noexcept；`call_once` 无；`sleep_*` 无 | 对齐（`once_flag()` `throw()`；`yield/get_id` `throw()`） | 无需改 |
| `async` 各重载 | 无 noexcept | 无 | 无需改（`!noexcept(async(...))` 负向锁定） |
| `notify_all_at_thread_exit`（by-value / tag 重载） | 无 noexcept | 无 | 无需改 |
| `future::share` | `future:788/831/874` **无** noexcept | 无（与 6.4 同） | 保持不标；libstdc++ 13 为 `noexcept`（LWG 2556），按参考基准登记契约选择（§4.2） |
| `shared_future(const shared_future&)` | 无规范（0） | `throw()`（1） | 保持（标准允许强化，引用计数拷贝恒不抛），§4.2 记录 |
| 1.1.4 D 类不提供：`set_value_at_thread_exit`/`make_ready_at_thread_exit` | — | 不提供（契约 #23） | 本次不补（既有负向测试锁定） |

### 2.3 运行期异常传播对拍（先红后绿）

- `probe_unlock_14_base`（baseline 头 + `-std=c++14`，`condition_variable_any::wait_for` + 第 2 次 `lock()` 抛 `"relock"`）：**exit=134**，`terminate called after throwing an instance of 'std::runtime_error'  what():  relock`（红）。
- `probe_unlock_14_new`：`caught=1 what=relock exit=0`；`probe_unlock_98_new`（`-std=c++98` 旧库路径）同；libstdc++ 13 的 `std::condition_variable_any` 行为相同（`caught=1`，参考证据）。
- `probe_unlock2`（两种语言档结果一致、exit=0）：(a) 重取第 2 次 `lock()` 抛 → `a_relock caught=1 locks=2 unlocks=1`；(b) 首次 `unlock()` 抛 → `b_unlock caught=1 locks=1 unlocks=1`；(c) 正常 1 ms 超时 → `c_normal caught=0 timeout=1 locks=2 unlocks=1`。baseline C++14 在 (a) 同样 exit=134（红）。
- 其余运行期面（C++14 新 gtest 与 unit 共用断言）：`promise::set_value` 拷贝抛传播且可重试、`packaged_task` 用户异常经 `get` 重抛、`async`（async/deferred）用户异常重抛、`call_once` 异常回滚可重试、`unique_lock` 违约抛 `cxx14::system_error`（均绿，见 §7）。

### 2.4 基线红（C++14 gtest）

`g++ -std=c++14 -I baseline_include ... -fsyntax-only tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp` → **27 处 static_assert failed**（`make_error_code(future_errc)` 2、四载体构造/转换 6、launch 位运算/混合 10+ 等）；修复后 0。完整基线 DIFF 清单见 `out_noexcept_v2_base.txt`。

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
- **证据**：§2.3 红/绿；`tests/unit/concurrency/exception_propagation_test.cpp` 与 C++14 gtest 各 3 个 cva 运行期 TEST 锁定 unlock 抛/重取抛/正常超时/谓词唤醒路径。

### P0-2 四个枚举载体的构造与 `operator _enum()` 缺 `throw()`（8 处）

- `future.hpp:108/109` `future_errc(_enum)`、`operator _enum()`；`:206/207` `launch(_enum)`、`operator _enum()`；`:322/323` `future_status(_enum)`、`operator _enum()`；`condition_variable.hpp:56/57` `cv_status(_enum)`、`operator _enum()`。
- **根因**：C++14 中 `std::launch/future_errc/future_status/cv_status` 是枚举，枚举值构造/转换是内建 `noexcept(true)`；本库用 `struct + enum _enum` 载体模拟，构造函数/转换函数漏标 `throw()`，C++14 档 `noexcept(...)` 退化为 false（`future_errc::x`、`make_error_code(future_errc::x)`、`launch::async` 等表达式均受影响）。
- **修复**：8 处补 `throw()`（体内仅枚举/整型赋值，恒不抛）。
- **证据**：baseline DIFF 18 项中 8 项直接对应，修复后 0；C++14 gtest 正向 static_assert（含与 std 对拍）与基线 27 红。

### P0-3 `launch` 位运算 17 个重载缺 `throw()`（future.hpp:214-310）

- 7 个 `(launch, launch)`：`& | ^ ~ &= |= ^=`；10 个 `_enum`/混合：`&(launch,_enum)`、`|(launch,_enum)`、`&(_enum,_enum)`、`|(_enum,_enum)`、`&(_enum,launch)`、`|(_enum,launch)`、`^(launch,_enum)`、`^(_enum,launch)`、`^(_enum,_enum)`、`~(_enum)`。
- **根因**：`launch` 在 C++14 为 `enum class`，GCC 6.4 libstdc++ 以自由函数实现位运算且**未标 noexcept**（`future:133-160`；libc++ C++14 档同样未标）；libstdc++ 13/15 与较新实现该表达式为 `noexcept(true)`。本库 17 个重载统一 `throw()` 强化（标准允许，对齐标准语义/较新实现；按契约选择登记 §4.2），不因实现差异回退。修复前基线 `noexcept(cxx14::launch::async | cxx14::launch::deferred)`、`noexcept(~cxx14::launch::async)`、`noexcept(l |= cxx14::launch::deferred)` 等为 false。
- **修复**：17 处补 `throw()`（体内仅 `_M_e` 整型/枚举转换，恒不抛）。
- **证据**：baseline DIFF 18 项中 10 项属此面；修复后 0；C++14 gtest 直接断言 cxx14 侧 `noexcept` 为真（契约选择，不与 std 对拍，避免跨实现脆裂）。

## 4. B 登记、标准未规定项（契约选择）与跨模块发现

### 4.1 既有 B 组（未新增）

- **B1**（1.1.4 已登记）：tag 移动载体（`future`/`shared_future`/`promise`/`packaged_task`/`thread`/`unique_lock`/`shared_lock` 的 move_ctor/move_assign），探针 14 行、其中 12 项 cxx14=false/std=true；本库 C++14 移动经 tag 载体表达，`is_move_constructible` 等 trait 与 std 存在既有差异。本次未修。
- **B2/B3 家族（1.1.4 已登记）**：safe-bool、scoped-enum 载体可转换性差异；本次未新增。
- **载体比较歧义（1.1.4 B3 家族，未改）**：`future_errc a, b; a == b` 报 `ambiguous overload for 'operator=='`（内建经 `operator _enum` 与 `cxx14::operator==(const error_code&, const error_code&)` 经 `error_code` 模板构造两条路）；`ec == future_errc::x` 可用。属 error/system_error 载体设计面，若后续统一清理建议归 error 模块。

### 4.2 标准未规定/实现可变项（契约选择，8 项 + 1 备注）

以下各项 C++14 原文无唯一强制规范，GCC 6.4（基准）与较新实现（libstdc++ 13，证据）取值不同；本库按「GCC 6.4 基准优先；标准允许时以 `throw()` 作恒不抛强化」确定处理，并在 C++14 测试中**直接断言 cxx14 侧**（不写 `std::` 对拍），在此登记为契约选择：

| # | 项 | GCC 6.4 基准 | libstdc++ 13（证据） | 本库 cxx14 处置 | C++14 测试 |
|---:|---|---|---|---|---|
| 1 | `future::share` | 无 noexcept（`future:788/831/874`；LWG 2556 前） | `noexcept` | 保持无 noexcept（=GCC 6.4） | cxx14 直接断言 false |
| 2 | `condition_variable::wait(unique_lock&)` | `noexcept`（`condition_variable:92`） | 移除 | 保持 `throw()`（=GCC 6.4） | cxx14 直接断言 true |
| 3 | `mutex::native_handle` | 无 noexcept（`mutex:124-125`） | `noexcept` | 保持无 noexcept（=GCC 6.4） | cxx14 直接断言 false |
| 4 | `unique_lock(m, adopt_lock)` | 无 noexcept（`bits/std_mutex.h:209`） | `noexcept` | 保持无 noexcept（=GCC 6.4） | cxx14 直接断言 false |
| 5 | `lock_guard(m, adopt_lock)` | 无 noexcept（`bits/std_mutex.h:164`） | `noexcept` | 保持无 noexcept（=GCC 6.4） | cxx14 直接断言 false |
| 6 | `recursive_timed_mutex::try_lock` | 无 noexcept（`mutex:402`） | `noexcept` | `throw()` 强化（体内仅 `native_recursive_mutex_trylock`，恒不抛） | cxx14 直接断言 true |
| 7 | `timed_mutex::try_lock` | 无 noexcept（`mutex` 原文 `timed_mutex::try_lock` 未标） | `noexcept` | `throw()` 强化（体内仅 `native_timed_mutex_trylock`，恒不抛） | cxx14 直接断言 true |
| 8 | `launch` 位运算 17 重载（`& \| ^ ~ &= \|= ^=`） | 无 noexcept（`future:133-160` 自由函数；libc++ C++14 档同） | `noexcept`（`noexcept(launch::async \| launch::deferred)` true） | `throw()` 强化（体内仅枚举/整型转换，恒不抛） | cxx14 直接断言 true |

- **备注**：`shared_future(const shared_future&)`：GCC 6.4 无规范、libstdc++ 13 为 `noexcept`；本库 `throw()`（引用计数拷贝恒不抛，标准允许强化）→ C++14 测试直接断言 true。
- **测试依据**：`tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp` 的 `Cxx14LaunchBitwiseOperatorsAreNoexcept`、`Cxx14TryLockNoexceptContract`、`ConditionVariableWaitIsNoexcept`、`SharedLockAdoptCtorIsNotNoexcept` 等 static_assert 直接断言上述 cxx14 侧取值；标准强制项（§2.2 其余各行）则严格与 `std::` 对拍/断言。
- **口径**：上述 5 项「对齐 GCC 6.4」与 3 项「强化」均为显式契约选择，非测试弱化；若未来 lead 统一改按较新标准/实现口径，须同步改库、测试、契约与本表。

### 4.3 跨模块发现（已闭环/更新）

1. **smart_ptr（已闭环）**：`shared_ptr` 拷贝/移动构造、拷贝/移动赋值、`swap` 及 `__shared_ptr` 对应操作在 GCC 6.4 为 `noexcept`（`bits/shared_ptr.h:107/229/271`、`bits/shared_ptr_base.h`），1.1.4 时 cxx14 均未标（仅 `bad_weak_ptr` 有）；**已由 1.1.5 smart_ptr 审计闭环**（`docs/验证/1.1.5/smart_ptr.md`：P0=6 类已修复，含 `shared_ptr`/`weak_ptr` 等）。concurrency 的 `throw()` 方法体内调用 shared_ptr 拷贝/tag 移动/swap（`_Future_ref`、cva `_M_mutex`、`_M_future` 状态共享），实际仅原子引用计数、恒不抛；修复前亦无 terminate 风险，现属性面已齐。
2. **move（已闭环/更新）**：`cxx14::move`/`move_if_noexcept`/`fwd`/`forward` 与 3 处 `tag` 载体构造已由 move 1.1.5 补齐无条件 noexcept（`include/cxx14/move/move.hpp`；`docs/验证/1.1.5/move.md`）；`cxx14::swap<T>` 条件 noexcept 因 C++98 载体不可表达而省略（move 报告 B-1）。本模块 C++14 测试对拍使用 `declval<const tag<T>&>` 载体形式，不依赖 `cxx14::move` 的 noexcept；`using std::swap; swap(a,b)` 二义为 move/chrono 共性，已回报 lead、建议 move 模块后续登记。
3. **error/system_error（行为说明）**：`__throw_system_error` 抛 `cxx14::system_error`（派生 `std::runtime_error`，**非** `std::system_error`）；`future_error` 继承 `logic_error`，`what()` 前缀 `"std::future_error: "` 与 GCC 6.4 同；测试按 cxx14 类型断言，无行为变更。
- **继承风险**：`condition_variable::wait`/`notify_*` 与 `future_error` 系列 `throw()` 体内在错误路径可调用 `__throw_system_error`/`__throw_future_error`（→terminate），与 GCC 6.4 同源无条件 noexcept 行为一致，保留；`future.hpp` 的 `_M_break_promise` 等内部 `throw()`（`~_State_baseV2`/`~_Result_base` 期）经对拍无退化。

## 5. P2（已做 / 建议）

- 已做：
  1. `condition_variable.hpp` 文件头注更新（第 13 行：条件等待改为显式解锁/重取用户锁，说明异常传播与持锁次序）；
  2. 新增 `tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp`：682 行，**94 处 static_assert**（正向 + 负向 + 与 std 对拍 + 契约选择直接断言）+ **9 个运行期 TEST / 35 EXPECT**（cva 三路径/谓词唤醒、promise 拷贝抛重试、packaged_task/async 异常重抛、call_once 回滚重试、unique_lock 违约）；
  3. 新增 `tests/unit/concurrency/exception_propagation_test.cpp`（C++98 档，301 行，9 TEST / 35 EXPECT，与 C++14 档同组运行期断言）；
  4. 新增 `tests/cxx14/concurrency/concurrency_cxx14_traits_test.cpp`（C++14 档，446 行，10 TEST / 122 EXPECT）：铁面整改迁入的 trait 断言 67 条与 `std::` 对拍（§9）；
  5. 探针资产存档 `cxx14-115-probes/concurrency/`（`probe_noexcept_v2.cpp`、`probe_unlock*.cpp`、`diag_*.cpp`、`baseline_include/`、输出）。
- 建议（未做，避免越界）：
  - `docs/test-contract/concurrency.md` 未改（`check_contract_refs.py --module concurrency` 当前 PASS；异常规范条目可后续按需补）；
  - `future::share` 若未来改按较新标准（LWG 2556）口径可补 noexcept，须与 §4.2 契约选择表同步；
  - `future_errc` 比较歧义统一归 error 模块登记。

## 6. 变更文件

| 文件 | 变更 |
|---|---|
| `include/cxx14/concurrency/future.hpp` | +23/-23：`future_errc`/`launch`/`future_status` 构造与 `operator _enum()` 补 `throw()`（6 行）；`launch` 17 个位运算重载补 `throw()`（G2 未改） |
| `include/cxx14/concurrency/condition_variable.hpp` | +52/-39：`cv_status` 构造/`operator _enum()` 补 `throw()`（2 行）；删除 `_Unlock`；`condition_variable_any::wait`/`wait_until` 显式 unlock/lock + try/catch；头注 1 行（G2 未改） |
| `tests/cxx14/concurrency/concurrency_cxx14_noexcept_test.cpp` | 新增 682 行：94 static_assert + 9 TEST / 35 EXPECT；G2 注释中性化、移除失效 support include、标准未规定项改 cxx14 直接断言 |
| `tests/cxx14/concurrency/concurrency_cxx14_traits_test.cpp` | 新增 446 行：10 TEST / 122 EXPECT（G2 迁移 trait 断言 67 条并与 `std::` 对拍） |
| `tests/unit/concurrency/exception_propagation_test.cpp` | 新增 301 行：9 TEST / 35 EXPECT（C++98 档异常传播回归；G2 本地异常类型/字符串断言清理） |
| `tests/unit/concurrency/` 修改 12 文件 | `allocator_aware`（注释）、`async`、`call_once`、`const`、`explicit`、`future`、`lock`、`packaged_task`、`promise`、`ref`、`shared_future`、`special_members`（§9.1） |
| `tests/regression/concurrency/hunt_r2_d_02_test.cpp` | 注释中性化（1 处；逻辑不变） |
| `docs/验证/1.1.5/concurrency.md` | 本报告 |
| `docs/test-contract/concurrency.md` | 未改 |
| 未改动 | `detail/concurrency/**`、平台层、smart_ptr/error/functional/move、`tests/CMakeLists.txt`、`tests/support/**`、`tools/**`、`tests/negative/concurrency/**`（26 文件 0 变更） |

探针（**不入库**）：`/home/honor/桌面/tmp/cxx14-115-probes/concurrency/`。

## 7. 最终验证证据（2026-12-19，g++ 13.3.0 / clang++ 18.1.3，串行 `-j2`）

- **构建**（`iron-g2`）：`cmake -S . -B /home/honor/桌面/tmp/cxx14-115-builds/iron-g2 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON`；35 个目标 0 错误 0 告警（`iron-g2.build.log`、`iron-g2.build2.log`）。
- **ctest**：
  - concurrency 范围（`-R "cxx14_test_(cxx14_concurrency|unit_concurrency|regression_concurrency)"`）→ **23/23 PASS** = 18 unit（含 `exception_propagation_test`、`thread_test`）+ 3 regression（`hunt_r1_c5_01`、`hunt_r2_d_01`、`hunt_r2_d_02`）+ 2 cxx14（`noexcept` / `traits`）；非 timing 20 + timing 3 串行。
  - chrono 范围 17/17；合并 chrono+concurrency **40/40**（非 timing 36/36 + timing 4/4 串行，`iron-g2.ctest*.log`）。注：`ctest -R concurrency` 另命中 atomic 模块的 `cxx14_test_unit_atomic_atomic_concurrency_test`，不在本模块范围、不计入 23。
- **负向**：`python3 tools/run_negative_tests.py --module concurrency --jobs 2` → **26/26 PASS**（`iron-g2.neg_conc.log`：A 真实违规 0、C 客观未验证 0、B 0；rc=0）。
- **严格档**：8/8 公开头组合（g++/clang++ × `-std=c++98`/`-std=c++14` × chrono/concurrency 聚合头）+ 22 个 unit TU（`-std=c++98 -pedantic-errors -Wall -Wextra -Werror`）+ 5 个 cxx14 TU（`-std=c++14` 同旗标）全部 rc=0（`iron-g2.strict_rc.txt`=0）。gtest 头在严格档自身告警以 `-isystem` 隔离，与库/测试代码无关。
- **门禁**：`python3 tools/test_purity.py` 全仓 FAIL 0；`tools/check_license_headers.py` bad=0；`tools/check_test_includes.py` PASS；`tools/check_contract_refs.py --module concurrency` FAIL 0。
- **探针对拍**（`/home/honor/桌面/tmp/cxx14-115-probes/concurrency/`，`-I $W/include`）：
  - `probe_noexcept_v2` → `TOTAL=244 DIFF=0 DRIFT=5 B1=14`；`probe_noexcept_v2_base`（baseline 头）→ `TOTAL=244 DIFF=18 DRIFT=5 B1=14`；
  - `probe_unlock_14_base` → exit=134 terminate（红）；`probe_unlock_14_new`/`probe_unlock_98_new` → `caught=1 what=relock exit=0`；`probe_unlock2_14`/`probe_unlock2_98` → (a)(b)(c) 结果一致；
  - 基线 C++14 gtest 红：`-I baseline_include` 编译 → 27 处 static_assert failed；修复后 0。
- **库缺陷**：**无**（`include/**` 未改）。
- **未跑**：全量 327 测试、negative/infra/API-guard 全量目标（按要求只做本模块相关）；未 ssh 远程、未动主仓与其他 worktree。

## 8. 后续交接 / 风险

- 风险/口径：
  1. `condition_variable_any` 的 catch 分支靠 `_M_cond.wait` 抛 `system_error` 触发，属防御路径；运行期测试只覆盖用户锁 unlock/lock 抛（可确定性构造），未构造 `native_cond_timedwait` 失败（需注入平台层错误，超范围）；
  2. `condition_variable::wait`/`notify_*` 的 `throw()` 在底层 pthread 失败时会 terminate，属 GCC 6.4 同源契约（§4.2 #2）；
  3. 契约选择 8 项 + 1 备注（§4.2）已按「GCC 6.4 基准优先；标准允许时 `throw()` 强化」定稿并在 C++14 测试中直接断言；若未来统一改按较新标准/实现口径，需同步改库、测试、契约与本表；
  4. 跨模块：smart_ptr、move 已闭环/更新（§4.3）；`using std::swap` 二义与 `cxx14::swap` 条件 noexcept 缺口归 move 后续登记；
  5. 负向 26 文件、regression 3 文件均未增删（regression 仅 `hunt_r2_d_02` 注释中性化），行为面未扩大。
- 耗时：审计约 80 分钟（原任务 25–35 分钟目标；主要花在 cva 丢失唤醒次序修正、两档探针/测试迭代与并发回归）；铁面整改 G2 约 2 小时。

## 9. 铁面测试整改（G2，2026-12-19）

按 `docs/铁面测试规范.md` 整改，最终形态见 §1–§8：删除 trait 精确性闸门与 `support/cxx14_trait_exact.hpp` 依赖；trait 断言整体迁 `tests/cxx14/concurrency/concurrency_cxx14_traits_test.cpp`（C++14 标准模式，跨平台同一断言集）并与 `std::` 对拍（标准强制项）；C++98 unit 只保留可无条件判定的本库契约断言（`std` 仅作输入数据或公开类型，断言行零 `std::`）；`std::runtime_error`/`std::string` 断言改本地异常类型与 `EXPECT_STREQ`/纯 C++98 helper；`lock_test` 本地辅助宏去 `CXX14_` 前缀；`cxx14` 对拍测试注释中性化，标准强制项 `std::` 对拍全部保留，标准未规定项保持 cxx14 直接断言并登记契约选择（§4.2）。**`include/**` 未改，无库缺陷**。

### 9.1 删除 / 新增 / 修改测试文件（G2）

- **新增（1）**：`tests/cxx14/concurrency/concurrency_cxx14_traits_test.cpp`（446 行，10 TEST，122 EXPECT）：`MoveOnlyTypesAreNotCopyable`、`CopyableControlsAndValueTypes`、`DefaultConstructibilityMatrix`、`FutureCopyPathsAreAllSealed`、`ConstFutureTransferIsRejected`、`ExplicitSingleArgumentConstructorsAndConversions`、`FutureConstBoundaryTraits`、`FutureLvalueCopyIsSealed`、`MoveOnlyTypesConstBoundaryAndCarrierForms`、`LvalueFutureTransferIsSealed`。含 trait 与 `std::` 对拍（标准强制项，如 `future`/`promise`/`packaged_task`/`thread`/`unique_lock`/`shared_lock` 的 `is_move_constructible/assignable`、`is_copy_constructible`、`is_convertible`、单参构造显式性等，两端同值）；`future_error(error_code)` 可构造=true/不可隐式转换=false 以直接断言锁定（本库公开构造属契约，较新 std 实现为私有，不做 std 对拍）。
- **修改 cxx14（1）**：`concurrency_cxx14_noexcept_test.cpp`（注释中性化；移除失效的 `#include "support/cxx14_std14_checks.hpp"`（R1/R8，未使用其任何宏）；标准强制项 `std::` 对拍全部保留；标准未规定项改 cxx14 侧直接断言；运行期 9 TEST 不变）。
- **修改 unit（13，含审计新增的 exception_propagation_test.cpp）**：
  - 闸门迁移 5 文件：`const_test.cpp`、`explicit_test.cpp`、`future_test.cpp`、`ref_test.cpp`、`special_members_test.cpp`（删除 `support/cxx14_trait_exact.hpp` 包含与 67 条 `CXX14_EXPECT_TRAIT_*`/`CXX14_TT_EXACT_OR` 闸门，断言迁 §9.2）；`special_members_test.cpp` 的 `expect_move_only` 模板及 `MoveOnlyTypesAreNotCopyable`、`CopyableControlsAndValueTypes`、`DefaultConstructibilityMatrix`、`FutureCopyPathsAreAllSealed` 整测试迁 cxx14，unit 保留运行期构造/析构块。
  - 异常/字符串断言清理 7 文件：`async_test.cpp`、`call_once_test.cpp`、`packaged_task_test.cpp`、`shared_future_test.cpp`、`future_test.cpp`、`promise_test.cpp`、`exception_propagation_test.cpp`（`std::runtime_error` → 本地异常类型或 `throw 1/2` + `EXPECT_THROW(..., int)`/`catch (int)`；`std::string` 断言 → `EXPECT_STREQ` 与纯 C++98 `starts_with` helper；`promise_test.cpp` 保留 `catch (const std::logic_error&)`——测试契约 `future_error` 派生自 `logic_error`，`<stdexcept>` 仅因此保留；其余不再需要的 `<stdexcept>`/`<string>`/`<cstring>` 删除）。
  - `lock_test.cpp`：本地辅助宏 `CXX14_LOCK_RETRY_ARGS_2..8`/`CXX14_TRY_FAIL_CASE`/`CXX14_LOCK_RETRY_CASE` → `LOCK_RETRY_ARGS_*`/`TRY_FAIL_CASE`/`LOCK_RETRY_CASE`（非能力宏、非条件编译，仅去 `CXX14_` 前缀避免误伤）；门禁收尾补强 `LockAlgorithm.LockTwoToEightMutexes` 断言（见 §9.2）。
  - `allocator_aware_test.cpp`：仅注释中性化。
- **修改 regression（1）**：`hunt_r2_d_02_test.cpp` 仅注释中性化（`std::clock()` 语义探测逻辑保留，非编译期闸门/非 `#if`）。
- **其余范围复核**：`tests/negative/concurrency/**`（26 文件）0 变更；`condition_variable_test.cpp`、`mutex_test.cpp`、`shared_mutex_test.cpp`、`thread_invoke_test.cpp`、`thread_test.cpp`、其余 2 个 regression 文件未改；`tests/integration/**` 无需改。**无删除测试文件**（concurrency 无能力宏/钩子/裁剪档测试）。

### 9.2 断言迁移与计数

- **闸门删除**：修改文件内 110 行（chrono+concurrency 合计；concurrency 侧为 67 条 trait 闸门所在行及其余清理）+ 删除 TU 内 0 行；`support/cxx14_trait_exact.hpp` 包含移除 5 处（本模块 5）；**新增 0**。
- **trait 断言迁移（67 条，全部改 `EXPECT_TRUE/FALSE` 进入 `concurrency_cxx14_traits_test.cpp`，标准强制项同时与 `std::` 对拍）**：`const_test.cpp` 3、`explicit_test.cpp` 14、`future_test.cpp` 3、`ref_test.cpp` 12、`special_members_test.cpp` 35（含 `expect_move_only` 19 类型 + `FutureCopyPathsAreAllSealed` 等）。
- **断言/TEST 行计数**：修改文件删 111 行、加 22 行；新增 TU 10 TEST / 122 EXPECT（另有审计新增的 `exception_propagation_test.cpp` 9 TEST / 35 EXPECT 与 `concurrency_cxx14_noexcept_test.cpp` 9 TEST / 35 EXPECT / 94 static_assert，见 §5/§6）。
- **门禁收尾补强（2026-12-19，lead 复核 2 处）**：① `concurrency_cxx14_noexcept_test.cpp` 删除失效 support include（R1/R8）；② `lock_test.cpp` 的 `LockAlgorithm.LockTwoToEightMutexes` 原先仅有 lock/unlock 调用（R6 空断言），补真实断言：2..8 元每把锁 `cxx14::lock(...)` 后以 `OtherThreadTryLock` 验证异线程 `try_lock` 失败（当前线程持有）、unlock 后 `EXPECT_TRUE(try_lock())` 再 unlock，共 +70 条 EXPECT；原调用覆盖不变、未改 R9 宏。
- **直接断言 + 契约选择（标准未规定/实现可变项，§4.2）**：`launch` 位运算、`timed_mutex::try_lock`/`recursive_timed_mutex::try_lock`、`shared_lock(m, adopt_lock)`、`condition_variable::wait`、`mutex::native_handle`、`unique_lock(m, adopt_lock)`、`lock_guard(m, adopt_lock)`、`future::share` 等按 §4.2 表在 C++14 测试中直接断言 cxx14 侧取值并登记，不写成 `std` 对拍；这些为契约选择，非测试弱化。C++14 测试对 `std::` 的对拍仅用于标准强制项。

### 9.3 验证证据（G2，2026-12-19）

见 §7：iron-g2 构建 35 目标 0 错 0 警；ctest concurrency 23/23、chrono 17/17、合并 40/40；负向 concurrency 26/26；严格档 30 TU + 8 头两编译器双档 rc=0；门禁 FAIL 0；探针 244 项 DIFF 0；基线红 27 → 0。

### 9.4 G2 提交信息

- worktree `/home/honor/桌面/tmp/cxx14-iron-worktrees/g2`，分支 `ver115/iron-g2`，基线 `b81b27b5f`；提交 `2768b57d1`（chrono/concurrency 铁面测试整改、契约 §12、两份报告，集成到本仓同哈希）与 `99a6c5084`（门禁收尾：support include 移除 + `lock_test` 断言补强，仅 concurrency 侧）。
- 触及文件仅测试范围（`tests/unit/{chrono,concurrency}/**`、`tests/cxx14/{chrono,concurrency}/**`、`tests/trust` 之外）、`docs/验证/1.1.5/{chrono,concurrency}.md`、`docs/test-contract/chrono.md`（lead 定稿）；未动 `tests/CMakeLists.txt`、`tests/support/**`（`support/cxx14_trait_exact.hpp` 文件本身保留于 tests/support，供其他模块/工具使用；本模块测试不再包含）、`tools/**`、`include/**`、其他模块。

### 9.5 整改历史（已废止）

以下旧方案已**废止**并被 §1–§9 取代，不构成现行测试/契约/验证依据：
- trait 精确性闸门（`support/cxx14_trait_exact.hpp` 包含、`CXX14_EXPECT_TRAIT_*`/`CXX14_TT_EXACT_OR` 宏、按编译器精确/近似档分支）及由 unit 直接用 `std::runtime_error`/`std::string` 书写的断言行；
- `CXX14_*` 前缀的本地辅助宏名（已改 `LOCK_RETRY_ARGS_*` 等）；
- 旧报告「汇总轮补充」段中按平台档位跳过/放宽、删除 `std` 对拍、强对拍改仅保留本库侧断言等旧口径；现行口径统一为：测试侧零平台/编译器宏、零能力分档、零 `#if`（除 include guard）、零跳过/放宽；C++14 `std` 对拍统一在 `tests/cxx14/`；标准强制项严格对拍/断言；标准未规定项统一 cxx14 直接断言并登记契约选择（§4.2）。
