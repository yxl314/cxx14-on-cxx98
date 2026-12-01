# condition_variable 族 C++14 对齐报告（GCC 6.4 C++14 分支 → C++98）

## 0. 结论摘要

| 项 | 结果 |
| --- | --- |
| 公开头 | `src/include/cxx14/concurrency/condition_variable.hpp`（约 550 行；`condition_variable` / `condition_variable_any` / `cv_status` / `notify_all_at_thread_exit`） |
| 模块聚合 | `src/include/cxx14/concurrency/concurrency.hpp` 追加 `condition_variable.hpp`（同模块聚合头；伞头 `cxx14.hpp` 由 lead 集成） |
| 自测 | `src/tests/condition_variable_test.cpp`（约 560 行；超时/谓词/虚假唤醒/8 线程生产者-消费者 × 3 轮/condition_variable_any 自定义锁/notify_all_at_thread_exit/notify_all） |
| 负向 | 3 条（拷贝构造 ×2、wait 只收 `unique_lock<mutex>&`） |
| 保真度（`port_audit_container.py`） | condition_variable：有效行 191，严格同源 **90 = 47.1%**，松命中 130 = 68.1%（成员函数体在 GCC `src/c++11/condition_variable.cc`，参考树未收录；本头按同版本 out-of-line 语义补 inline，见 §2） |
| el6 g++ 4.4.7 | 全量自测 65/65、警告 0、门禁全过、负向（当时快照）114/114、压力重复 3 次不 flaky、valgrind clean |
| el6 g++ 9.1.1 | 全量自测 65/65、警告 0、门禁全过、负向（当时快照）114/114 |

> 口径同 `docs/STL与并发_缺口盘点.md` §0：按 `__cplusplus == 201402L` 取 GCC 6.4
> C++14 分支逐段拷贝，只做 C++98 词汇替换；超时用本库 `cxx14::chrono`，锁用
> `cxx14::mutex/unique_lock/lock_guard`，不 include C++11 `<condition_variable>`/
> `<mutex>`/`<chrono>`。

## 1. 源清单

| GCC 6.4 源 | 行数 | 取用 | 本库落地 |
| --- | --- | --- | --- |
| `include/c++/6/condition_variable` | 313 | C++14 分支（`enum class cv_status`、`condition_variable` 类声明、`condition_variable_any` 全部 inline 成员、`notify_all_at_thread_exit` 声明、`__at_thread_exit_elt`） | `concurrency/condition_variable.hpp` |
| `include/c++/6/bits/std_mutex.h` | 373 | `__mutex_base`/`mutex`/`__timed_mutex_impl`/`unique_lock/lock_guard` 的 gthread 用法（本库已由 `concurrency/mutex.hpp` 提供，不重复定义） | `concurrency/mutex.hpp`（T3 交付，本任务只使用） |
| `src/c++11/condition_variable.cc` | — | **参考树未收录**；按 GCC 6.4 同版本 out-of-line 实现的语义（`__gthread_cond_init/destroy/signal/broadcast/wait/timedwait` 控制流）补 inline 定义 | `condition_variable.hpp` 类外 inline 定义段 |

## 2. 「GCC 源 → 保留 / 改写 / 跳过」矩阵

| 设施（GCC C++14） | 保留（逐行同源） | 改写（C++98 词汇替换） | 跳过（原因） |
| --- | --- | --- | --- |
| `enum class cv_status { no_timeout, timeout }` | 枚举值名/顺序 | C++98 无 scoped enum → `__cv_detail::cv_status`（struct + 未命名 enum + 到内层 enum 的隐式转换），签名 `typedef __cv_detail::cv_status cv_status;` 保住 `cv_status::timeout` 拼写 | — |
| `condition_variable` 类声明（`_M_cond`、`native_handle_type`、notify/wait/wait_until/wait_for/谓词重载/`__wait_until_impl`） | 成员声明、参数名、模板参数、注释、重载集合顺序 | `noexcept` 去除；`#ifdef __GTHREAD_COND_INIT` 的类内静态初始化器（C++11 语法）→ 构造期 `pthread_cond_init`（pthread 后端）/ 空操作（单线程后端）；`auto`/`decltype`（DR 887 与 `__wait_until_impl` 中间变量、`time_point_cast<seconds>`/`duration_cast<nanoseconds>`）→ 显式 typedef/类型；`std::time_t` → `::std::time_t`（避免 `cxx14::std` 子命名空间遮蔽，见 §5） | `condition_variable(const&) = delete`（→ 私有声明，见 C++98 词汇替换） |
| `condition_variable` out-of-line 成员（ctor/dtor/notify_one/notify_all/wait） | 控制流（`__gthread_cond_signal/broadcast/wait` + 错误码 `__throw_system_error`） | 补 inline 定义（参考树无 .cc）；GCC 在 `__GTHREAD_COND_INIT` 平台空实现初始化、非该平台 `__GTHREAD_COND_INIT_FUNCTION`，本库统一 `pthread_cond_init`（同在 pthread 后端语义等价） | — |
| `condition_variable_any`（`_M_cond`+`_M_mutex` shared_ptr、`_Unlock<_Lock>` scoped-unlock、notify_one/all、wait/wait_until/wait_for 及谓词形态） | 类体、成员名、注释、控制流、`_Unlock` 的“析构时重锁/异常时保护”结构 | `noexcept`/`= default` 去除；`std::make_shared<mutex>()` → `cxx14::make_shared<mutex>()`；`std::move(__my_lock)` → `cxx14::move(__my_lock)`（tag 载体 O(1) 接管）；`std::move(__p)`（谓词转发）→ 按值拷贝；`__try/__catch(__cxxabiv1::__forced_unwind&)/__throw_exception_again/__catch(...)` → C++98 `try/catch(...)`（强制展开异常是 ABI 内部类型，不可移植；语义差异文档化） | `inline namespace _V2`（C++98 无 inline namespace；两个类名不冲突，直接定义在 cxx14） |
| `notify_all_at_thread_exit(condition_variable&, unique_lock<mutex>)` | 签名/语义（GCC 源声明） | GCC 实现依赖 `<thread>` 线程代理的 `__at_thread_exit_elt` 链；W2 thread 模块尚未合入 → 用 pthread key 析构器等价实现（`__at_thread_exit_elt` 链 + `_M_cb(void*)` 协议保留；退出时先 unlock 再 `notify_all`）；C++98 调用点形态 `cxx14::move(lk)` 另加 `const tag<unique_lock<mutex>>&` 重载（g++ 4.4 按值拷贝初始化不选 tag 构造，直接初始化才行） | 主线程进程退出时的 key 析构行为依赖 libc（POSIX 只规定非主线程退出），文档化 |
| `__at_thread_exit_elt` | 结构体（`_M_next`/`_M_cb`） | 仅作为线程退出链节点协议保留；具体节点从它派生（`__cv_at_exit_arg`）并携带 cond/lock | — |
| `__GTHREAD_*` 宏 / gthread 类型 | `__gthread_cond_t`/`__gthread_time_t`/`__gthread_cond_wait/timedwait/signal/broadcast/destroy` 全部来自 T1 的 `detail/concurrency/gthread.hpp` | gthread 未提供 cond init 函数 → 本模块用 `pthread_cond_init/destroy`（pthread 后端）；单线程后端空操作 | — |

## 3. 接口矩阵

| C++14 设施 | 本库形态（`cxx14::`） | 状态 |
| --- | --- | --- |
| `cv_status` / `cv_status::no_timeout` / `cv_status::timeout` | `cv_status`（struct + 内层 enum + 隐式转换） | 保留（C++98 拼写等价） |
| `condition_variable()` / `~condition_variable()` | 同名，`throw()` | 保留 |
| `notify_one()` / `notify_all()` | 同名，`throw()` | 保留 |
| `wait(unique_lock<mutex>&)` / `wait(lock, pred)` | 同名 | 保留（仅 `unique_lock<mutex>&`，与 GCC 一致） |
| `wait_until(lock, time_point<system_clock,D>)` / 任意时钟形态 / 谓词形态 | 同名（DR 887 时钟同步路径保留） | 保留 |
| `wait_for(lock, duration)` / 谓词形态 | 同名 | 保留 |
| `native_handle()` / `native_handle_type` | 同名 | 保留 |
| `condition_variable_any()` / notify/wait/wait_until/wait_for/谓词 | 同名；`_Unlock<_Lock>` 内部结构 | 保留 |
| `notify_all_at_thread_exit(cv&, unique_lock<mutex>)` | 同名 + `const tag<unique_lock<mutex>>&` 调用点重载 | 保留（线程退出挂接用 pthread key 等价实现） |
| 不可拷贝（GCC `= delete`） | 私有声明 | 保留（编译期拒绝） |

## 4. C++11/14 → C++98 词汇替换清单

1. `noexcept` / `constexpr` / `= default` / `= delete`（→ 私有声明）/ `inline namespace` 去除。
2. `auto`/`decltype`：
   - DR 887 未知时钟同步：`__delta_t = __duration_common_type<_Duration, Clock::duration>::type`、
     `__s_time_point = system_clock::time_point`；
   - `__wait_until_impl`：`time_point<system_clock, seconds>` / `chrono::nanoseconds`。
3. `std::` 名字：`std::time_t` → `::std::time_t`（重要：模块内 `cxx14::std` 子命名空间
   可能由 `detail/ext_shim.hpp` 建立，未限定 `std::` 会被遮蔽）；其余宿主 std 名字同理
   加 `::std::`。
4. 移动语义：`std::move(__my_lock)` → `cxx14::move(__my_lock)` + `unique_lock(const tag&)`
   O(1) 接管；`std::move(__p)` → 按值拷贝（谓词按值语义不变）。
5. 共享状态：`std::shared_ptr<mutex>`/`std::make_shared` → `cxx14::shared_ptr`/`cxx14::make_shared`。
6. 线程退出挂接：`__at_thread_exit_elt` 链 + pthread key 析构器（thread 模块未合入时的等价实现）。

## 5. 跨任务 seam 与已知问题（需 lead/T3 裁决）

1. **`cxx14::std` 遮蔽与 mutex.hpp 的 `std::time_t`**（T3 文件，本次未改）：
   `smart_ptr` 的 `detail/ext_shim.hpp` 会在 `namespace cxx14` 内建立子命名空间
   `cxx14::std`（GCC 原文 `std::` 限定名的 C++98 等价物，仅导入 size_t/ptrdiff_t/
   exception/type_info/bad_alloc/nothrow/less 等）。`concurrency/mutex.hpp`
   （task-47）在 `namespace cxx14` 内使用了未限定的 `std::time_t`，因此**当
   ext_shim 先于 mutex.hpp 被包含时**会解析成 `cxx14::std::time_t` 而编译失败。
   本任务的对策（不在本分支改 T3 文件）：
   - 本头内所有宿主 std 名字写 `::std::`；
   - 模块聚合 `concurrency/concurrency.hpp` 的包含顺序为 mutex → condition_variable，
     且伞头集成时 **concurrency 聚合必须放在 smart_ptr 之前**（本任务自测的临时
     伞头即按此顺序；已报 lead/T3）。
   - **根治建议**：mutex.hpp 中 `std::time_t` 改为 `::std::time_t`（T3 owner 处理）。
2. **`cxx14::lock_guard` 重定义**（T3 atomic 任务内部同名类）：atomic.hpp 与
   mutex.hpp 各自定义 `cxx14::lock_guard`，两者同 TU 包含即重定义错误。lead 已知
   由 T3 atomic owner 处理（本自测在 el6 工作副本临时改名为 `atomic_lock_guard`
   以跑通全量 CI，未提交）。
3. **条件变量初始化**：T1 gthread 未提供 cond 的 init/destroy 函数（只有
   `__gthread_cond_destroy`；无 init 函数，pthread 后端的 static init 宏在 C++98
   不能用作类内初始化器）。本头用 `pthread_cond_init/destroy`（pthread 后端）/
   空操作（单线程后端）作为 seam，建议 T1 后续补 `__GTHREAD_COND_INIT_FUNCTION`
   等价函数（本任务未改 detail/concurrency 文件）。
4. **`notify_all_at_thread_exit` 的线程退出挂接**：GCC 6.4 依赖 `<thread>` 的
   线程代理；W2 thread 任务（task-48）合入后应改为复用其 `__at_thread_exit_elt`
   链（本实现已保留同一节点协议，替换挂接点即可）。主线程进程退出的 key 析构
   行为依赖 libc，文档化。
5. 参考树无 `src/c++11/condition_variable.cc`：成员函数体按 GCC 6.4 同版本
   out-of-line 语义补 inline，保真度审计因此只有 47.1%（类声明/注释/内联成员
   同源，实现段为语义等价重写）；详见 §2。

## 6. 测试与压力数据

`src/tests/condition_variable_test.cpp`（C++98，pthread 线程，无 lambda/auto）：

| 组 | 内容 | 结果 |
| --- | --- | --- |
| 1 | `cv_status` 拼写/比较；无等待者 notify 不阻塞（cv 与 cv_any） | PASS |
| 2 | `wait_for` 超时（实测 elapsed ≥ 请求值）、`wait_until` 过去/未来、谓词形态、任意时钟 DR887、`wait_for(0)` | PASS |
| 3 | 单生产者-多消费者队列：**8 线程（1 生产者 + 7 消费者）× 20000 项 × 重复 3 次**，校验总数/和/无丢失 | PASS（3/3 不 flaky） |
| 4 | 虚假唤醒/丢失唤醒保护：先 notify 不改谓词 → 谓词 wait 不返回；再置位 notify → 返回 | PASS |
| 5 | `condition_variable_any`：`unique_lock<mutex>`、自定义 BasicLockable（`CustomLock`）、`unique_lock<timed_mutex>`、notify_all 多等待者 | PASS |
| 6 | `notify_all_at_thread_exit`：线程持锁退出 → 挂接点解锁并 notify_all，等待方观察到标志 | PASS |
| 7 | notify_all 唤醒全部等待者（4 线程） | PASS |

压力说明：`8 线程 × 20000 项 × 3 轮` = 480000 次入队/出队；每项 notify_one，
结束 notify_all；校验 `consumed == 20000`、`sum == 200010000`、队列空。
本测试在 el6 连续运行 3 次（每次内部 3 轮）无 flaky；valgrind memcheck 0 error/0 leak。

## 7. el6 验证数据（仅 el6）

环境：CentOS 6.10，g++ 4.4.7 / g++ 9.1.1，C++98 口径
`-std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include`。

| 项 | g++ 4.4.7 | g++ 9.1.1 |
| --- | --- | --- |
| 全量自测 | **65/65 PASS** | **65/65 PASS** |
| 警告 | **0 行** | **0 行** |
| 门禁（负向/布局/审计） | 全部通过 | 全部通过 |
| `condition_variable_test` | PASS（连续 3 次） | PASS（另 `-Werror` 复编 0 警告） |
| 负向 | 114/114 PASS | 114/114 PASS |
| valgrind（新测试，`--leak-check=full -q`） | 0 error / 0 leak | — |

命令：

```sh
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
python3.11 src/tools/run_negative_tests.py --repo src --cxx g++            # 114/114
python3.11 src/tools/run_negative_tests.py --repo src --cxx /usr/local/bin/g++-9
for i in 1 2 3; do ./condition_variable_test || exit 1; done               # 3 次不 flaky
g++ -std=c++98 -O1 -g -pthread -I src/include \
    src/tests/condition_variable_test.cpp src/src/libs.cpp -o /tmp/cv_vg && \
    valgrind --error-exitcode=9 --leak-check=full -q /tmp/cv_vg
```

## 8. 负向测试（3 条）

| 用例 | 期望拒绝原因 | GCC 依据 |
| --- | --- | --- |
| `neg_cv_copy_ctor.cpp` | `condition_variable` 拷贝构造（私有声明） | GCC `= delete` |
| `neg_cv_any_copy.cpp` | `condition_variable_any` 拷贝构造 | GCC `= delete` |
| `neg_cv_wait_wrong_lock.cpp` | `wait(lock_guard&)` 无匹配（只收 `unique_lock<mutex>&`） | GCC 签名 |

## 9. 集成指引（交给 lead）

本任务修改：`src/include/cxx14/concurrency/condition_variable.hpp`（新）、
`src/include/cxx14/concurrency/concurrency.hpp`（追加 include）、测试、负向、
`src/tools/port_audit_container.py`（MODULES +condition_variable）、本文档。
自测时对以下两处做了**临时改动（未提交）**，需 lead/T3 处理：

1. `src/include/cxx14/cxx14.hpp`：追加
   `#include <cxx14/concurrency/concurrency.hpp>`，且必须放在
   `<cxx14/smart_ptr/smart_ptr.hpp>`（及其它 ext_shim 使用者）**之前**，
   否则 mutex.hpp 的 `std::time_t` 会被 `cxx14::std` 遮蔽（见 §5.1）。
2. `src/tools/check_layout.py` 的 MODULES 已含 `"concurrency"`（T3 集成时加过），
   无需再改；L4 细头 `condition_variable.hpp` 只被同模块聚合包含 ✓。
3. atomic `lock_guard` 重名（§5.2）与 mutex `std::time_t`（§5.1）由 T3/lead 修；
   本任务提交不包含对 atomic/mutex 文件的任何修改。
4. `concurrency/concurrency.hpp` 聚合头已提交含 cv include；伞头行由 lead 统一加。
5. gthread cond init seam（§5.3）建议 T1 补 `__GTHREAD_COND_INIT_FUNCTION` 等价
   函数；当前实现依赖 pthread 后端（`CXX14_GTHREAD_PTHREAD`），单线程后端退化
   为立即通知（文档化）。

## 10. 交付物清单

| 文件 | 说明 |
| --- | --- |
| `src/include/cxx14/concurrency/condition_variable.hpp` | 公开头（cv/cv_any/cv_status/notify_all_at_thread_exit） |
| `src/include/cxx14/concurrency/concurrency.hpp` | 聚合头追加 cv include |
| `src/tests/condition_variable_test.cpp` | 自测（压力/超时/谓词/any/线程退出通知） |
| `src/tests/negative/neg_cv_*.cpp` | 3 条负向 |
| `src/tools/port_audit_container.py` | MODULES +condition_variable 条目 |
| `docs/concurrency_condition_variable_对齐.md` | 本文件 |

提交规范：仅 `feat/stl-concurrency-cv` 分支提交，不 push、不碰 main、不合并。
