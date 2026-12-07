# R2-HUNT-concurrency — concurrency 模块 Round-2 blind hunt

> 任务：task-8（hunter-concurrency3 接手；原 owner hunter-concurrency2 进程异常退出、无残留产物）
> 时间：2026-12-07 10:18 起（Asia/Shanghai），90 分钟硬截止。
> 范围：`src/include/cxx14/concurrency/**`（thread / mutex / condition_variable / future / shared_mutex + 聚合头）与 `src/tests/unit/concurrency/**` 所覆盖的公开面。
> 判定口径：`docs/round2-hunting-spec.md` §0；只记 B1/B2/B3 运行期缺陷；语言限制与纯编译期差异不记；契约已声明的边界不记。
> 盲猎声明：**未读** `第五轮bug审查.md`、未读 `reports/` 历史结论；仅读产品头、契约、参考源码树（`src/third_party/gcc-6.4`）。
> 结论：**B1=1，B2=1，B3=0**（P2×1、P3×1）；其余 8 类探针面与 std C++14 差分一致，TSan/ASan/UBSan 干净。

## 0. 覆盖范围 / 工具 / 探针清单

### 0.1 工具与环境

| 用途 | 环境 | 结果 |
|---|---|---|
| 主力差分 | 本机 Ubuntu 26.04 / g++ 15.2.0：cxx14 侧 `-std=c++98 -I src/include -pthread`，std 侧同一份语义代码 `-std=c++14 -DUSE_STD -pthread` | 全部探针双跑逐行 diff |
| TSan | 本机 g++ 15.2.0 `-fsanitize=thread -g -O1` | cv1/lockmtx1/fut1/once1/cv2/thr1/once2 共 7 探针 **0 race**（初版 2 处告警经定位为探针自身设计缺陷——跨线程 unlock、探针内共享标志未同步——修正探针后归零） |
| ASan+UBSan | clang++ 22.1.2 `-fsanitize=address,undefined -g -O1`（gcc15 的 libasan 在本机有 runtime 装载问题，改用 clang） | 8 探针 **0 error / 0 UB / 0 leak** |
| 老编译器 A | `ssh centos6` g++ 4.4.7（scp 探针 + 4.1MB 头树到 `~/r2hunt-conc3/`） | 9 探针全部编译运行，结论与本机一致（见 §1 复现） |
| 老编译器 B | `ssh ubuntu16` g++ 5.4.0，cxx14 侧 + std 侧双跑 diff | 7/7 运行时探针逐行一致；历史版 libstdc++ 差异见 §3 |
| 参考实现核对 | 仓库内 `src/third_party/gcc-6.4/include/c++/6/{mutex,shared_mutex}` | 用于判定"参考 GCC 6.4 是否同行为"（关键，见 §3.1） |

### 0.2 探针清单（`hunt-reports/concurrency/`，全部可复现，源码 + build/ 输出齐全）

| # | 探针文件 | 覆盖 | 结论 |
|---|---|---|---|
| P1 | `cv1.cpp`（14 场景） | condition_variable：notify 先于 wait 的"丢失唤醒"、谓词版、wait_for/wait_until 超时与精度、0/负/过去时刻立即超时、notify_one/notify_all 唤醒计数（3 waiter）、wait 期间放锁、cv_status 取值、2000 轮 ping-pong 压力、无等待者 notify | 与 std 逐行一致，未发现缺陷 |
| P2/P3 | `lockmtx1.cpp`（16 场景） | mutex/recursive_mutex/timed_mutex/recursive_timed_mutex 的 lock/try_lock/try_lock_for/try_lock_until（含超时精度、0/负 duration、释放后成功、递归语义）；lock_guard/unique_lock 全部构造（default/defer/try_to_lock/adopt/timed）、tag 移动/移动赋值/swap/release/误用 system_error 码；`lock()` 2/8 元反序死锁避免 3000 轮、`try_lock()` 失败下标与回滚 | 与 std 逐行一致（含错误码值），未发现缺陷 |
| P4 | `fut1.cpp`（15 场景）+ `fut3.cpp`（6 场景：tag-move 后 promise 析构只报一次 broken_promise、promise<T&>/void 的 broken_promise、moved-from future 析构不丢状态、shared_future 拷贝赋值共享） | future/promise 状态机：重复 get→no_state、get_future 两次→future_already_retrieved、重复 set→promise_already_satisfied、未 set 析构→broken_promise、set_exception 跨线程重抛原类型、future<T&>/future<void>、wait_for/wait_until 三状态、跨线程 set/get、shared_future 多次 get + 4 线程并发 get + 异常每次重抛、future_error what() 前缀 `std::future_error: ` 与 category name、share 后源 invalid、promise swap | 与 std 逐行一致，未发现缺陷 |
| P5 | `fut2.cpp`（14 场景） | packaged_task：调用/get、二次调用抛 promise_already_satisfied 且不再调 callable、reset 后重发、未调用析构→broken_promise、异常传播、带参、tag 移动、default invalid 的 no_state；async：launch::async 真并发线程、默认策略、launch::deferred 到 get 才执行且 wait_for→deferred、异常传播、未 get 的 future 析构等待任务、deferred 的 wait() 执行 | 与 std 逐行一致，未发现缺陷 |
| P6 | `once1.cpp`（11 场景）+ `once2.cpp`（并发异常重试）+ `call_once_state.cpp` / `call_once_copycount.cpp` / `once_invoke_form.cpp` | call_once：0~8 元、左值/const 左值/右值字面量实参、PMF/PMD（对象左值/对象指针）、异常回滚重试、8 线程并发只执行一次、8 线程"首个执行者抛异常→等待者重试"恰好成功一次（attempts=2/success=1/caught=1）、**可调用对象状态/拷贝语义**、INVOKE 形态编译矩阵 | **发现 B1 + B2（见 §1）**；其余场景（含并发异常回滚重试）与 std 一致且 TSan 干净 |
| P7 | `thr1.cpp`（12 场景） | thread：默认/joinable/get_id、join/detach 生命周期与二次误用错误码、tag 移动/移动赋值/swap、this_thread::get_id 一致性、sleep_for/sleep_until(0/过去)/yield 精度、hardware_concurrency、7 元实参、成员函数 INVOKE、native_handle、id hash、**joinable 析构 terminate 死亡测试（fork+waitpid，SIGABRT）** | 与 std 逐行一致（含 SIGABRT=6、invalid_argument=22），未发现缺陷 |
| P8 | `cv2.cpp`（9 场景） | condition_variable_any：unique_lock<mutex> 与自定义 BasicLockable 两种、谓词、wait_for 超时；notify_all_at_thread_exit（线程退出时才通知、主线程谓词唤醒）；shared_timed_mutex：两读者并发、写者排斥读者、try_lock_for/try_lock_shared_for 超时、shared_lock 构造族/tag 移动/误用错误码 | 运行时与 std 一致；shared_lock 误用错误码见 §3.1（判定：非缺陷） |
| P9 | `cv3_misuse.cpp` | unique_lock/shared_lock 六种误用形态错误码逐值差分 | 仅 shared_lock::unlock 一处与新版 libstdc++ 不同（参考 GCC 6.4 相同，见 §3.1） |

复现命令模板（任一探针）：

```bash
cd /home/wpx/桌面/tmp/cxx14-local/hunt-reports/concurrency
R=/home/wpx/桌面/tmp/cxx14-local/on_cxx98
g++ -std=c++98 -I $R/src/include -pthread cv1.cpp -o build/cv1_cxx && ./build/cv1_cxx
g++ -std=c++14 -DUSE_STD -pthread cv1.cpp -o build/cv1_std && ./build/cv1_std
diff <(sed 's/(extra=[^)]*)//' build/cv1_cxx.out) <(sed 's/(extra=[^)]*)//' build/cv1_std.out)   # 空 = 一致
```

本机双跑结果（证据文件 `hunt-reports/concurrency/build/*.out`）：cv1 / lockmtx1 / fut1 / fut2 / thr1 全部 `IDENTICAL` 且 `FAILS=0`；once1 `FAILS=2`（= R2-CONCURRENCY-001 的两个用例，std 侧 0）；cv2 `FAILS=1`（= §3.1 观察项，非缺陷）。

## 1. 缺陷清单

### R2-CONCURRENCY-001（P2 / B1）call_once 按值拷贝可调用对象：对被调用对象的修改丢失，且每次调用都多拷贝

- **现象**：`cxx14::call_once(flag, f, args...)` 先把 `f` 按值拷贝进内部载体（`_Call0::_M_f`），真正执行的是**拷贝副本**。因此 `operator()` 对 functor 自身成员的修改对调用方不可见；且即使 once 已完成、函数体不执行，也仍会发生拷贝（拷贝构造的副作用/异常每次都会发生）。std C++14（参考 GCC 6.4 已应用 LWG DR 2442 "call_once() shouldn't DECAY_COPY()"）以 `INVOKE(std::forward<Callable>(fn), ...)` 调用**原对象**，不拷贝。
- **最小复现**：`hunt-reports/concurrency/call_once_state.cpp`

```cpp
#include <cstdio>
#ifdef USE_STD
# include <mutex>
# define NS std
#else
# include <cxx14/concurrency/concurrency.hpp>
# define NS cxx14
#endif
struct Counter { int n; Counter() : n(0) {} void operator()() { ++n; } };
int main() {
  NS::once_flag fl; Counter c;
  NS::call_once(fl, c);
  std::printf("counter.n=%d\n", c.n);   // std: 1 ; cxx14: 0
  return 0;
}
```

- **复现命令**：

```bash
R=/home/wpx/桌面/tmp/cxx14-local/on_cxx98
g++ -std=c++98 -I $R/src/include -pthread call_once_state.cpp -o cos_cxx && ./cos_cxx
g++ -std=c++14 -DUSE_STD -pthread call_once_state.cpp -o cos_std && ./cos_std
```

- **实际输出**（cxx14，本机 g++15 / centos6 gcc4.4.7 / ubuntu16 gcc5.4 三机一致）：

```
counter.n=0
```

- **std 输出**（本机 g++ 15.2.0 `-std=c++14`；GCC 6.4 参考实现同 —— `src/third_party/gcc-6.4/include/c++/6/mutex:597-604` 已是 by-reference lambda + `std::__invoke(std::forward<_Callable>(__f), ...)`）：

```
counter.n=1
```

- **补充证据（拷贝次数）**：`call_once_copycount.cpp`（两次 `call_once`，functor 统计拷贝构造次数）

  - 本机 cxx14：`copies=4 runs=1`；本机 std（GCC 15）：`copies=0 runs=1`；ubuntu16 std（GCC 5.4，DR2442 之前）：`copies=2 runs=1`（cxx14 侧 `copies=4`）。
  - 即：每次 `call_once` 在 caller→按值形参、形参→内部载体各拷贝 1 次；已完成的 flag 也照拷。
- **另一个可观察后果（同一根因，B2 面）**：不可拷贝的 functor（C++98 可用私有拷贝构造表达；C++14 `call_once` 只要求 Callable、不要求 Copyable）在 cxx14 下无法编译；std 下合法。若 functor 的拷贝构造抛异常，`call_once` 会在 flag 已完成时仍抛出 std 不会抛的异常。
- **分类**：B1（背离 std，运行期可观察）。严重度 P2（数据/状态丢失，可用"传 `&f` 或把状态放外部"绕过）。
- **契约是否已声明**：`docs/test-contract/concurrency.md:36` 仅声明 call_once 的右值实参合法性、异常回滚、并发一次与 INVOKE 语义，**未**声明"可调用对象按值拷贝/状态不保留"这一边界；头文件 B 边界清单（`mutex.hpp:26-53`）亦未声明 → 未声明。

### R2-CONCURRENCY-002（P3 / B2）`call_once(flag, pmf, obj_lvalue, rvalue_arg)` 形态缺失（对象实参被右值重载组变成 const，非 const 成员函数无法 INVOKE）

- **现象**：C++14 的 `call_once` 完美转发实参，`call_once(flag, &T::method, t, 42)`（对象**左值** + 右值实参）合法并调用 `t.method(42)`。本库在实参含右值时必须选 `const _A1&` 重载组，该组把**对象实参也**以 `const _A1` 保存（`_Call2<_Callable, const _A1, const _A2>`），于是 `invoke(pmf, const T&, ...)` 对非 const 成员函数硬编译错误；而对象指针形态（`&t`）正常。C++98 完全可表达该形态（对对象实参保留 `_A1&` 的混合重载组即可），故为接口缺失。
- **最小复现**：`hunt-reports/concurrency/once_invoke_form.cpp`，`-DVARIANT=4` 即该形态（V3 = 对象左值+左值实参，正常；V5 = 对象指针+右值实参，正常；V1/V2/V6/V7 = 0 元 PMF/PMD 对象左值/指针，均正常）：

```cpp
struct T { int data; T() : data(7) {} void method1(int x) { data = x; } };
int main() {
  static NS::once_flag fl; T t;
  NS::call_once(fl, &T::method1, t, 42);      // std 合法；cxx14 编译失败
  return 0;
}
```

- **复现命令**：

```bash
R=/home/wpx/桌面/tmp/cxx14-local/on_cxx98
g++ -std=c++98 -I $R/src/include -pthread -DVARIANT=4 once_invoke_form.cpp -o /tmp/x   # 失败
g++ -std=c++14 -DUSE_STD -pthread -DVARIANT=4 once_invoke_form.cpp -o /tmp/y && /tmp/y  # 成功
```

- **实际输出**（cxx14，g++15，报错摘要；g++4.4.7 同失败）：

```
error: invalid conversion from 'const T*' to 'T*'
  required from 'static void cxx14::__once_detail::_Invoke_helper<_Callable,true>::_M_call(_Fn&, _A1&, _A2&) [with _A1 = const T; _A2 = const int]'
```

- **std 输出**：

```
variant=4 data=42 got=0
```

- **完整编译矩阵**（`hunt-reports/concurrency/build/invoke_matrix.txt`）：

```
V1 cxx14: data=7 got=1 | std: data=7 got=1     # PMF0 + 对象左值
V2 cxx14: data=7 got=1 | std: data=7 got=1     # PMF0 + 对象指针
V3 cxx14: data=5 got=0 | std: data=5 got=0     # PMF1 + 对象左值 + 左值实参
V4 cxx14: COMPILE-FAIL | std: data=42 got=0    # PMF1 + 对象左值 + 右值实参  <-- 缺失形态
V5 cxx14: data=42 got=0 | std: data=42 got=0   # PMF1 + 对象指针 + 右值实参
V6 cxx14: data=7 got=0 | std: data=7 got=0     # PMD + 对象左值
V7 cxx14: data=7 got=0 | std: data=7 got=0     # PMD + 对象指针
```

- **对照**：`thread(&T::m, obj_lvalue/obj_ptr, ...)` 的对应形态与 std 一致（`thr_invoke_form.cpp` V1-V5 全部一致；thread 本就按 std 语义 decay-copy 实参，data 不变属正确行为）。
- **分类**：B2（C++14 标准要求、C++98 可表达、本库未提供该调用形态）。严重度 P3（可用 `&t` 绕过；仅影响编译期可接纳的调用形态，不产生运行期错误结果）。
- **契约是否已声明**：`docs/test-contract/concurrency.md:36` 声称 "call_once 的 INVOKE 语义经实测 PMF/PMD 调用已 PASS（`call_once(f, &T::m, &t)` 合法）"——只覆盖**对象指针**形态，未声明对象左值+右值实参形态不支持 → 未声明。

## 2. 无缺陷面的验证记录（与 std C++14 差分一致）

| 面 | 证据 | 结论 |
|---|---|---|
| condition_variable 全接口 + 谓词/超时/唤醒计数/2000 轮压力 | `build/cv1_{cxx,std}.out` 逐行 IDENTICAL、FAILS=0 | notify 丢失/谓词/超时精度/唤醒数均与 std 一致；cv_status 取值 (0/1) 一致 |
| mutex / recursive_mutex / timed_mutex / recursive_timed_mutex（lock/try_lock/try_lock_for/try_lock_until/超时精度/递归/0负 duration） | `build/lockmtx1_{cxx,std}.out` IDENTICAL、连跑 3 次 FAILS=0 | 全部一致，含 `try_lock_for` 实际阻塞时长（≈请求值）与释放后成功 |
| lock_guard / unique_lock（全部构造、tag 移动/赋值、swap、release、误用 system_error 码） | 同上 + `build/cv3_misuse` | unique_lock 误用码（operation_not_permitted=1 / resource_deadlock_would_occur=35）与 std 逐值一致 |
| `lock()` 2..8 元死锁避免 + `try_lock()` 失败下标/回滚 | lockmtx1：2 元反序 3000 轮无死锁；8 元全部成功；持第 3 把锁时 try_lock 返回 2 且回滚前 2 把 | 与 std 一致 |
| future / promise 状态机全错误路径、异常传播、T&/void、shared_future 多线程 get、tag-move 后析构 | `build/fut1_{cxx,std}.out`、`build/fut3_{cxx,std}.out` 均 IDENTICAL | no_state/already_retrieved/already_satisfied/broken_promise 码值与 what() 前缀（`std::future_error: `）、category（"future"）一致 |
| packaged_task（调用/二次调用/reset/未调用析构/异常/tag 移动/默认 invalid）与 async（async/deferred/默认策略/异常/析构等待/deferred wait） | `build/fut2_{cxx,std}.out` IDENTICAL | 全部一致，含 deferred 到 get/wait 才执行、wait_for→future_status::deferred(2) |
| thread（join/detach/joinable/二次误用码/移动/swap/7 元实参/成员函数 INVOKE/id/hash/sleep 精度/hardware_concurrency） | `build/thr1_{cxx,std}.out` IDENTICAL、FAILS=0 | 全部一致；**joinable 析构 terminate 死亡测试双方均 SIGABRT(6)**；二次 join/detach 双方均 invalid_argument(22) |
| condition_variable_any（unique_lock<mutex> 与自定义 BasicLockable）、notify_all_at_thread_exit、shared_timed_mutex/shared_lock | `build/cv2_{cxx,std}.out` 运行时一致（1 处错误码差异见 §3.1） | 读者并发/写者排斥/超时/线程退出时通知全部与 std 一致 |
| TSan | 7 探针 × 0 race（`build/tsan/*.out`：cv1/lockmtx1/fut1/once1/cv2/thr1/once2） | 无竞态告警（初版 2 处告警定位为探针自身设计问题：跨线程 unlock、探针内共享 sum/标志未同步；修正探针后归零，非库缺陷） |
| ASan+UBSan | clang 22，8 探针 × 0 error（`build/asan2/*.out`） | 无越界/UAF/UB/泄漏；含 fork 死亡测试 |
| 老编译器 | centos6 gcc4.4.7：9 探针编译运行结果与本机一致（once1 FAILS=2、cv2 FAILS=1、call_once_state n=0 同）；ubuntu16 gcc5.4：7 个运行时探针 cxx↔std 逐行一致（fut3/once2 为本机补充） | 结论跨编译器稳定，非新版编译器偶然行为 |

## 3. 观察项（判定：不算缺陷）与线索核查

### 3.1 `shared_lock::unlock()` 未持锁时的 system_error 错误码与**新版** libstdc++ 不同（与 GCC 6.4 参考一致 → 不记）

- 本机（GCC 15 `std::shared_lock`）：`unlock()` 未持锁 → `operation_not_permitted`（code=1）；cxx14 → `resource_deadlock_would_occur`（code=35）。
- 核查仓库内参考源码 `src/third_party/gcc-6.4/include/c++/6/shared_mutex:626-632`：**GCC 6.4 参考实现同样是 `resource_deadlock_would_occur`**，本库是逐段移植；`ubuntu16` GCC 5.4 std 侧实测也是 35。新版 libstdc++/GCC 15 改成了 1。契约与标准条款未固定该错误码，且本库口径是"与 GCC 6.4 C++14 参考等价"→ **不算 B1/B3**，仅记录给 lead 决策是否需要跟随新版（若跟随，改动点在 `shared_mutex.hpp` 的 `shared_lock::unlock`）。其余五类误用形态（unique_lock 的 1/35、shared_lock 的 lock/try_lock 误用）cxx14 与 GCC 15 std 逐值一致。

### 3.2 线索核查：condition_variable 的 `throw()/noexcept` + 内部 `__throw_system_error` 的 terminate 风险

- 声明为 `throw()` 的 `wait`/`notify_one`/`notify_all` 在 `__e != 0` 时确实会 `__throw_system_error(...)`；C++98 `throw()` 下即 `std::terminate`。
- 但 **GCC 6.4 参考实现同样把 `wait`/`notify_one`/`notify_all` 声明为 `noexcept` 并在 `__e` 时 `__throw_system_error`**（`condition_variable.cc` 同版本控制流）→ 行为等价；且该分支要求 pthread_cond_* 在合法使用下返回错误（EINVAL/EPERM），正常并发场景不可注入、无合法触发路径。**不记缺陷**；探针侧 `notify_without_waiter`、销毁前后 notify 等未产生错误返回。
- 同理 `once_flag` 拷贝构造/赋值已改为 private（BUG-TW-CONCURRENCY-001），`once_flag b(a)` 编译期拒绝，与 std deleted 的可观察语义一致。

### 3.3 已声明的定长元数边界（不记）

- `thread` 可调用+0..7 元、`packaged_task`/`async` 0..7 元、`call_once` 0..8 元：契约 §1 #1/#18/#19/#10 已显式声明；8 元 thread 构造在 std 合法但本库编译拒绝，属**已声明边界**，按 hunting-spec §0（契约已声明 → 不算）不记。
- `future` 拷贝=auto_ptr 风格转移、`future_error` 构造公开化、`cv_status`/`launch` 为 struct+enum 模拟、async 类 functor 需 `result_type`：契约 §1 #15/#20/#13/#22 与头注释已声明为 B 边界 → 不记。
- C 类（`set_value_at_thread_exit`/`make_ready_at_thread_exit`/`thread::id` 的 ostream）未提供：契约 §1 #23/#4 已声明 → 不记；本轮仅确认未误提供。

## 4. 未覆盖 / 限制

1. 90 分钟硬截止内优先覆盖公开面主路径与高价值边界；`shared_timed_mutex` 的递归/超时组合矩阵、`condition_variable_any` 的 `_Unlock` 析构抛异常防御分支未逐一构造（该分支需注入 lock() 抛异常的锁类型，属不可注入防御路径）。
2. Windows（MSVC/MinGW）/macOS 后端未跑（本任务仅要求本机 + centos6/ubuntu16；`win11`/`macos` 可达但时间不允许）。`notify_all_at_thread_exit` 的 Win32 FLS 实现、SINGLE 降级路径未实测。
3. 老编译器 32 位（`-m32`）未跑：本机缺 32 位 libstdc++ 运行库（THREAD 探针需 32 位 pthread 运行环境），centos6 有自建 32 位 libstdc++ 但本轮未覆盖；concurrency 逻辑与指针宽度无关（未发现指针宽度敏感点）。
4. R2-CONCURRENCY-002 属编译期可接纳形态缺失（B2），按 spec §0 对"纯编译期差异"的宽容解释存在被 lead 降级为"非缺陷"的可能；建议 lead 按 B2 口径裁决（依据：C++14 标准要求 + C++98 可表达 + 契约仅声称 `&t` 形态）。
5. R2-CONCURRENCY-001 的严重度可在 P2/P3 间讨论：判定 P2 的依据是"对被调用对象的状态修改丢失"是用户可观察的语义变化（且 flag 已完成时仍拷贝，拷贝副作用/异常可观察），不是仅罕见形态。
6. 本报告只记录**运行期**结论；未对既有 27 个 concurrency 单测做重跑（任务禁止改测试；单测基线全绿，狩猎用独立差分探针）。
7. task-8 的 owner 为 `hunter-concurrency2`（其两次异常退出），本 agent 认领时 `claim` 返回 `owned by another member`，故**未改 task-8 状态**；本报告与结论由 lead 收口（建议 lead reassign/complete）。

## 5. 证据索引（均在工作区，可直接复跑）

```
hunt-reports/R2-HUNT-concurrency.md                本报告
hunt-reports/concurrency/*.cpp                     全部探针源码（11 个）
hunt-reports/concurrency/build/*.out               本机双跑输出（每次 run 的逐行 PASS/FAIL）
hunt-reports/concurrency/build/invoke_matrix.txt   call_once INVOKE 编译矩阵
hunt-reports/concurrency/build/tsan/*.out          TSan 输出（7 探针，0 race）
hunt-reports/concurrency/build/asan2/*.out         ASan+UBSan 输出（8 探针，0 error）
hunt-reports/concurrency/build/lockmtx1_*.log      编译日志（含 -Wall 告警，仅供追溯）
远端：centos6/ubuntu16 ~/r2hunt-conc3/{include,probes}（已保留，可复跑老编译器验证）
```
