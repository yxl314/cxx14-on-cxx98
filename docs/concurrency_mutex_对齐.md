# W2·mutex 族对齐（GCC 6.4 C++14 → cxx14 C++98）

> task-47。参考源（只读，GCC 6.4 libstdc++ **C++14 分支**）：
> - `src/third_party/gcc-6.4/include/c++/6/mutex`（633 行）
> - `src/third_party/gcc-6.4/include/c++/6/bits/std_mutex.h`（373 行）
>
> 口径：逐段拷贝，保留 `__mutex_base`/`__recursive_mutex_base`/
> `__timed_mutex_impl`/`mutex`/`recursive_mutex`/`timed_mutex`/
> `recursive_timed_mutex`/`lock_guard`/`unique_lock`/`once_flag`/`call_once`/
> `lock`/`try_lock` 的类名、成员名、注释、语句顺序与异常结构；只做 C++98
> 词汇替换。C++11 头 `<mutex>` 不得 include；底层用 T1 的
> `detail/concurrency/gthread.hpp`。

## 1. 交付

| 文件 | 说明 |
|---|---|
| `src/include/cxx14/concurrency/mutex.hpp` | 1375 行；mutex 族 + lock_guard/unique_lock + once_flag/call_once + lock/try_lock |
| `src/include/cxx14/concurrency/concurrency.hpp` | 并发模块聚合头（后续 CV/thread/future 任务追加） |
| `src/tests/mutex_test.cpp` | 46 checks：4 种 mutex、递归/超时/try_lock、lock_guard、unique_lock 全接口、call_once（0~8 元 + 异常重试）、lock/try_lock 回滚与反序压力、多线程计数 |
| `src/tests/negative/neg_mutex_copy_ctor.cpp` | 负向：mutex 不可拷贝 |
| `src/tests/negative/neg_unique_lock_copy_ctor.cpp` | 负向：unique_lock 不可拷贝 |
| `src/tools/port_audit_container.py` | 新增 `mutex` MODULE（`mutex` + `bits/std_mutex.h`） |
| 本文档 | 矩阵 / 数据 / 边界 |

## 2. GCC 源 → 保留 / 改写 / 跳过矩阵

### 2.1 `bits/std_mutex.h` → `__mutex_base` / `mutex`

| GCC 6.4 C++14 | 处理 |
|---|---|
| `class __mutex_base`（`__native_type = __gthread_mutex_t`、`_M_mutex`、构造 `__GTHREAD_MUTEX_INIT_FUNCTION`、析构 destroy、私有拷贝） | **保留**结构/成员名/析构；构造函数内错误注释原样保留；C++98 无 `= default`/`= delete`，拷贝改私有声明 |
| `class mutex : private __mutex_base`：`lock/try_lock/unlock/native_handle`、错误注释、`__throw_system_error(__e)` | **逐段保留**；`noexcept`→`throw()`；`__gthread_mutex_*` 调用全限定（见 §3） |
| `bits/std_mutex.h` 的 `__mutex_base` 在 GCC 6.4 还含 `_M_mutex` 静态初始化分支 | 本库 pthread 后端统一走 `__GTHREAD_MUTEX_INIT_FUNCTION`（Linux 有该宏），语义等价；条件分支在文档说明 |

### 2.2 `<mutex>` → `__recursive_mutex_base` / recursive_mutex

| GCC C++14 | 处理 |
|---|---|
| `class __recursive_mutex_base`（`__native_type`、`_M_mutex`、`__GTHREAD_RECURSIVE_MUTEX_INIT`/`INIT_FUNCTION` 条件、析构 destroy） | **保留**结构与成员名；T1 的 gthread 在 Linux 只提供 `__GTHREAD_RECURSIVE_MUTEX_INIT`（无 init function），本库用 `pthread_mutexattr_settype(PTHREAD_MUTEX_RECURSIVE)` 完成等价初始化（GCC gthr-posix 的 `init_function` 即同一实现），封装在 `__mutex_detail::__recursive_mutex_init` |
| `recursive_mutex`：lock/try_lock/unlock/native_handle、递归锁错误注释 | **逐段保留** |

### 2.3 `<mutex>` → `__timed_mutex_impl` / timed_mutex / recursive_timed_mutex

| GCC C++14 | 处理 |
|---|---|
| `__timed_mutex_impl<_Derived>`：`__clock_t=chrono::high_resolution_clock`；`_M_try_lock_for`（duration_cast + `ratio_greater` 进位 + `steady_clock::now()`）；`_M_try_lock_until`（time_point_cast<seconds> + duration_cast<nanoseconds> + timespec） | **保留算法与控制流**；`using chrono::steady_clock`→`typedef`，`auto`→显式 `__steady_duration/__seconds_point`，`ratio_greater<...>()`→`cxx14::ratio_greater<...>::value`；`__gthread_time_t` 全限定 |
| `timed_mutex : private __mutex_base, public __timed_mutex_impl<timed_mutex>`：lock/try_lock/try_lock_for/try_lock_until/unlock/native_handle、friend、`_M_timedlock` | **逐段保留**；超时底层 `__gthread_mutex_timedlock`（POSIX `pthread_mutex_timedlock`） |
| `recursive_timed_mutex` 同构（recursive gthread） | **保留** |
| `_GTHREAD_USE_MUTEX_TIMEDLOCK=0` 时 GCC 用 condition_variable/thread 实现的 fallback（`timed_mutex` 内嵌 `mutex+cv+bool`；`recursive_timed_mutex` 内嵌 thread::id/count） | **跳过**（本库 T1 gthread 在 pthread 后端恒提供 timedlock；单线程/`CXX14_GTHREAD_NO_TIMEDLOCK` 后端下 timed 类型不提供，文档边界） |

### 2.4 `<mutex>` → lock tags / lock_guard / unique_lock

| GCC C++14 | 处理 |
|---|---|
| `defer_lock_t`/`try_to_lock_t`/`adopt_lock_t` 与 `defer_lock/try_to_lock/adopt_lock` 常量 | **保留**类名/构造/常量名 |
| `lock_guard`：`explicit lock_guard(mutex_type&)`、`(mutex_type&, adopt_lock_t)`、析构 unlock、私有拷贝 | **逐段保留** |
| `unique_lock`：默认/explicit lock/defer/try/adopt/`time_point`/`duration` 构造；`~unique_lock`；移动构造/赋值；`lock/try_lock/try_lock_until/try_lock_for/unlock/swap/release/owns_lock/operator bool/mutex`；`_M_device/_M_owns` | **保留**全部接口与错误路径（`__throw_system_error(errc::operation_not_permitted / resource_deadlock_would_occur)`）；C++11 移动→本库 move 模块：`unique_lock(const cxx14::tag<unique_lock>&)` O(1) 接管 + `operator=(const tag&)`；`explicit operator bool`→安全 bool 成员指针；`noexcept`→`throw()`；`std::__addressof`→`&__m`；`std::swap`→手写交换（不引入 `<algorithm>` 依赖） |
| `swap(unique_lock&, unique_lock&)` 重载 | **保留** |
| C++17 `scoped_lock` | **跳过**（任务明确不做） |

### 2.5 `<mutex>` → once_flag / call_once / lock / try_lock

| GCC C++14 | 处理 |
|---|---|
| `once_flag`（`__gthread_once_t _M_once`、`__GTHREAD_ONCE_INIT`、私有拷贝） | **保留**；C++98 把实现细节 `_M_once` 公开（避免 9 个 call_once 重载的 friend 散落；不属公开接口承诺） |
| `call_once`：C++14 `__thread void* __once_callable` + `__once_proxy` + tuple 变参绑定 | **改写**：C++98 无 `thread_local`/变参，用 gthread TLS key（`__gthread_key_create/getspecific/setspecific`）保存当前线程 `_Callable_base*`，`__gthread_once` 回调 `_M_proxy` 调用虚 `_M_run`；0~8 元定长 `call_once` 重载（`_Call0`..`_Call8`），参数按左值引用绑定（8 元以上文档边界） |
| `call_once` 异常语义（抛异常则 once 未完成，下次重试） | **保留**：依赖 glibc `pthread_once` 在 init 函数抛异常时的行为；本库 el6 实测第一次 throw 后 flags 未完成、第二次重试成功（测试 `call_once retries after exception`） |
| `lock(...)`/`try_lock(...)`：C++14 `tuple<_Lock&...>` + `__try_lock_impl<_Idx>` 递归、`unique_lock` first + `release` | **改写**：C++98 无变参，按 2~8 元定长展开**同一算法**：`lock` 用 `unique_lock` 保护首锁（失败自动释放），`try_lock` 依次尝试并在失败时逆序 unlock 已持有锁；返回 -1/失败下标语义与 GCC 一致（下标从 0 开始） |

### 2.6 命名空间/错误/超时适配

- `__gthread_*` 在 T1 中位于 `cxx14::detail::concurrency`（避免与 libstdc++ 自带 `bits/gthr` 全局重名）。GCC 原文为全局函数；本库所有调用写全限定名 `detail::concurrency::__gthread_xxx`，**函数名/参数/控制流不变**。这是 mutex.hpp 与 GCC 原文 token 差异的主要来源（见 §5 同源度说明）。
- 错误路径统一 `cxx14::__throw_system_error(int)`（T1 error 模块；`errc` 为 C++98 `struct+enum` 模拟，故 `int(errc::x)` 显式转换）。
- 超时用 `cxx14::chrono`：`steady_clock` 单调钟、`duration_cast`、`time_point`；el6 的 `steady_clock::now()` 走 `syscall(SYS_clock_gettime, CLOCK_MONOTONIC)`，无需 `-lrt`（chrono 模块注释同口径）。精度为纳秒（`timespec`），实际受调度粒度影响；`_M_try_lock_for` 按 GCC 原算法在 steady 周期更细时 `++__rt` 向上取整，避免提前超时。

## 3. gthread 映射表

| mutex 族调用 | T1 gthread API |
|---|---|
| `mutex::lock/try_lock/unlock` | `__gthread_mutex_lock/trylock/unlock` |
| `timed_mutex::_M_timedlock` | `__gthread_mutex_timedlock` |
| `recursive_mutex::*` | `__gthread_recursive_mutex_lock/trylock/unlock` |
| `recursive_timed_mutex::_M_timedlock` | `__gthread_recursive_mutex_timedlock` |
| `__mutex_base` 构造/析构 | `__GTHREAD_MUTEX_INIT_FUNCTION` / `__gthread_mutex_destroy` |
| `__recursive_mutex_base` 构造/析构 | `pthread_mutexattr_settype(PTHREAD_MUTEX_RECURSIVE)` 等价 init / `__gthread_recursive_mutex_destroy` |
| `once_flag`/`call_once` | `__GTHREAD_ONCE_INIT`、`__gthread_once`、`__gthread_key_create/getspecific/setspecific` |

## 4. 测试与 el6 数据

测试覆盖（46 checks）：
1. `mutex` try_lock/lock/unlock/native_handle；`recursive_mutex` 递归 try_lock。
2. `timed_mutex`/`recursive_timed_mutex` 未竞争 `try_lock_for/try_lock_until`；竞争超时（子线程持锁 50ms，主线程 `try_lock_for(1ms)` 失败，释放后成功）。
3. `lock_guard` 默认/adopt；`unique_lock` 默认/defer/try/adopt/duration/time_point、tag 移动构造/赋值、swap/release/owns_lock/operator bool/mutex；未持锁 unlock、重复 lock 抛 `system_error` 且 errc 正确。
4. `call_once` 0（一次）/1~8 元参数、异常后重试。
5. `lock()` 2/3/4 锁；`try_lock` 失败回滚与返回下标；2 锁反序多线程压力（2×2000 次）。
6. 多线程计数：`mutex` 4×5000=20000、`recursive_mutex` 3×2000（双重加锁）=6000；`call_once` 8 线程恰好一次。
7. 负向：mutex/unique_lock 拷贝必须编译失败（NEG-EXPECT 命中）。

el6 验证（CentOS 6.10，4 核；g++4.4.7 / g++-9.1.1，`-std=c++98 -O2 -Wall -Wextra -pedantic -pthread`）：

| 门禁 | g++ 4.4.7 | g++-9 9.1.1 |
|---|---|---|
| el6_ci 自测 | **63/63 PASS，0 警告** | **63/63 PASS，0 警告** |
| negative | **106/106 PASS** | **106/106 PASS** |
| layout/port_audit/gcc_tests | PASS（临时集成） | PASS（临时集成） |
| 多线程压力重复 3 次 | **3/3 PASS** | 同左 |
| valgrind memcheck | **0 error / 0 leak**（见下注） | — |
| 结论 | **PASS** | **PASS** |

valgrind 注：`--leak-check=full --error-exitcode=99` 直接跑会命中 glibc 2.12
`pthread_mutex_timedlock` 的已知 **false positive**：
`Syscall param futex(dummy) contains uninitialised byte(s)`（栈顶
`__lll_timedlock_wait`，与调用方 timespec 无关）。项目内用 suppression
（`--suppressions` 一条 `futex(dummy)`/`__lll_timedlock_wait`）过滤后
**0 error / 0 leak**；除该 glibc 假阳性外无任何无效读写/泄漏。

复跑：
```bash
SSH_EL6='ssh -o ProxyJump=win11 -o HostKeyAlgorithms=+ssh-rsa -o PubkeyAcceptedKeyTypes=+ssh-rsa el6'
$SSH_EL6 'cd /tmp/mx-el6 && export LC_ALL=C LANG=C && \
  python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2 && \
  python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2'
$SSH_EL6 'cd /tmp/mx-el6 && \
  g++ -std=c++98 -O2 -pthread -I src/include src/tests/mutex_test.cpp -o /tmp/mxt && \
  for i in 1 2 3; do /tmp/mxt; done'
```

## 5. 同源度（`port_audit_container.py`）

新增 `mutex` MODULE：参考 `mutex` + `bits/std_mutex.h`，目标
`concurrency/mutex.hpp`。实测（el6，`有效行 625 / 严格 141`）：

| 模块 | 有效行 | 严格命中 | 严格率 | 松命中 | 松命中率 |
|---|---:|---:|---:|---:|---:|
| mutex | 625 | 141 | **22.6%** | 432 | **69.1%** |

说明（如实报告）：`<mutex>` C++14 源中 C++11-only 语法密度极高，C++98 化时
不可保留 token 的行集中在：
- `noexcept` 全部→`throw()`（每行差 1 token）；
- `= default` / `= delete`→构造函数体 / 私有声明（整行 token 不同）；
- `using chrono::steady_clock`→`typedef`、`auto`→显式类型（`__timed_mutex_impl`）；
- C++14 变参 `call_once`/`lock`/`try_lock`→0~8 元定长展开（GCC tuple/递归代码被
  替换为同算法定长代码）；
- `__gthread_*` 全限定命名空间适配（T1 为避免与 libstdc++ 全局 gthr 冲突）；
- `std::__addressof/std::swap/std::forward`→C++98 等价。

因此严格率（整行 token 完全同源）为 22.6%，**松命中率 69.1%**（结构/算法同源），
逐段保留/改写/跳过项见 §2，可人工复核。对比：gthread 80.4%、atomicity 81.8%
（C 风格头几乎无 C++11 语法）；容器 70~76%。建议门禁不把 mutex 钉 70%，
或改用"矩阵逐段复核 + 松命中≥65%"作为回归口径。

## 6. 已知边界

1. **timed 后端**：仅 pthread/winpthreads 后端提供 `timed_mutex`/
   `recursive_timed_mutex`；`CXX14_GTHREAD_SINGLE` 或
   `CXX14_GTHREAD_NO_TIMEDLOCK` 下不提供（GCC 的 condition_variable fallback
   需要 CV/thread 模块，属 W2 后续任务）。
2. **call_once 参数**：支持 0~8 元，参数按左值引用绑定（C++98 无完美转发；
   `std::ref`/绑定引用语义由调用方保证生命周期）；8 元以上编译期无匹配。
3. **lock/try_lock**：支持 2~8 个锁（1 个锁无意义，GCC 也只从 2 元起；
   0 元/9 元以上不支持）。
4. **`adopt_lock` 契约**：调用方必须已持锁，否则行为未定义（与标准一致；
   测试/负向不模拟 UB）。
5. **`once_flag` 异常重试**：依赖 glibc `pthread_once` 在 init 函数异常后的
   状态；el6 glibc 2.12 实测可重试，其它 platform 需复测（文档冻结）。
6. **集成冲突（需 lead 处理）**：`cxx14/atomic/atomic.hpp` 已有
   `cxx14::lock_guard`（内部 spinlock 用），与本任务 `<mutex>` 公开
   `lock_guard` 同名冲突；本分支未改 atomic（非本任务 scope），自测时临时把
   atomic 的类改名为 `atomic_lock_guard` 并同步其测试。集成时请把 atomic 的
   内部 guard 移入 `cxx14::detail`（推荐 `detail::__atomic_lock_guard`）或改名，
   再包含 mutex 聚合头；否则伞头编译失败。
7. **单线程后端**：`__GTHREADS` 未定义时 `once_flag`/`call_once` 不提供；
   mutex 族仍可用（gthr-single stubs）。

## 7. 集成提示（lead）

1. `src/include/cxx14/cxx14.hpp` 在 chrono 之后加入：
   `#include <cxx14/concurrency/concurrency.hpp>`。
2. `check_layout.py`：`MODULES` 增加 `"concurrency"`（模块聚合头
   `concurrency/concurrency.hpp` 已提供）；`DETAIL_TEST_ALLOW` 无需新增
   （mutex_test 只包含公开聚合头）。
3. 解决 atomic `lock_guard` 同名冲突（见 §6.6），再跑全量门禁。
4. `port_audit_container.py` 的 `mutex` 映射已在本分支提交，lead 合并即可。
