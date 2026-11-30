# future / promise / async / packaged_task 对齐（W2，GCC 6.4 C++14 源改造）

本文件记录 `src/include/cxx14/concurrency/future.hpp` 从 GCC 6.4 libstdc++
`<future>`（1757 行）C++14 分支改造为纯 C++98 的保留/改写/跳过矩阵、共享状态
实现映射、C++98 差异、审计数据与 el6 验证结果。

- 源码基线：honor `feat/stl-concurrency`（缺口盘点 §0 硬性口径）。
- GCC 参考源（third_party 只读）：`include/c++/6/future`（按
  `__cplusplus == 201402L` 取 C++14 分支）、`bits/atomic_futex.h`（T3 已改造为
  `detail/atomic/atomic_futex.hpp`）、`bits/functexcept.h` 的 `__throw_future_error`。
- 交付：`concurrency/future.hpp`；测试 `src/tests/future_test.cpp`；负向 4 例；
  本文件；`concurrency/concurrency.hpp` 追加 future include；审计工具新增 future 模块。

## 1. GCC 源 → 保留 / 改写 / 跳过矩阵

| GCC 6.4 `<future>` 区段（行号为参考锚点） | 状态 | 本库落点与说明 |
| --- | --- | --- |
| L74-190 `future_errc` / `future_category` / `make_error_code` / `future_error` / `launch` / `future_status` | 结构保留，scoped enum→struct+enum | `future_errc`/`launch`/`future_status` 用 `struct { enum _enum {...}; }` 保住 `future_errc::xxx` 拼写；`is_error_code_enum` 特化、`future_category()` 静态单例（`error_category` 派生，name/message 逐项拷贝）；`future_error : ::std::logic_error` 保留 `code()/what()`；`launch` 位运算保留并补 `_enum` 参与重载（C++98 enum 无作用域，避免与内建 int 二义） |
| L189-300 `__future_base::_Result_base` / `_Result<T>/<T&>/<void>` | 结构保留，分配器版本跳过 | `_Result_base` 保留 `exception_ptr _M_error` + 虚 `_M_destroy`（shared_ptr 管理结果对象，`_M_destroy` 为占位）；`_Result<T>` 用 aligned 联合体（char 数组 + long double/void* 对齐）替代 `__gnu_cxx::__aligned_buffer`，placement new + `_M_initialized`；引用/void 特化与 GCC 一样放命名空间作用域（C++98 不允许类内显式特化）；`_Result_alloc`/allocator 构造跳过 |
| L300-575 `_State_baseV2` | 结构保留，`function<_Ptr()>`→setter 模板 | 成员 `shared_ptr<_Result_base> _M_result`、`__atomic_futex_unsigned<> _M_status`、`atomic_flag _M_retrieved`、`once_flag _M_once` 保留；`wait/wait_for/wait_until` 控制流逐段保留（acquire/release MO、deferred 判定、`_M_complete_async`、DR2100 join 注释）；`_M_set_result` 用模板 setter + 本地 `_Set_result_op` 走 `call_once`（GCC 的 `function<_Ptr()>`+成员指针 call_once 在 C++98 无等价，改用函数对象）；`_M_set_delayed_result` **退化为立即就绪**（C++98 无 `__at_thread_exit` 设施，见 §3）；`_M_break_promise` 造 broken_promise 异常并 store-notify；`_S_check` 抛 no_state |
| L575-615 `_Async_state_common` 兼容层 / `_Task_state_base` / `_Deferred_state` 前向声明 | 跳过 ABI 兼容层 | GCC 6.4 的 `_GLIBCXX_ASYNC_ABI_COMPAT` 旧 ABI 分支不实现；保留 `_Task_state_base`/`_Deferred_state`/`_Async_state_commonV2`/`_Async_state_impl` 的 C++14 名字与结构 |
| L615-660 `_Result<T&>` / `_Result<void>` 特化 | 保留 | 引用结果存 `_Res*`；void 结果无存储 |
| L647-660 `__is_location_invariant` | 跳过 | 属于 GCC `std::function` 小对象优化的内部约束，C++98 侧本库 function 不依赖（不参与语义） |
| L659-749 `__basic_future` | 结构保留 | `shared_ptr<_State_base> _M_state`、`valid/wait/wait_for/wait_until`、`_M_get_result`（wait→rethrow→静态转结果）、`_M_swap`、`_Reset` 保留；禁用拷贝改为受保护“共享状态”拷贝（供 C++98 return-by-value / future 的 auto_ptr 式转移）；跨类型构造（shared_future→future、future→shared_future）保留 |
| L749-879 `future<T>` / `<T&>` / `<void>` | 结构保留 | `get()` 先 `_Reset` 再取结果（第二次 get 抛 no_state）；`share()` 保留；移动构造/赋值→`tag<future>`；C++98 额外提供拷贝构造/赋值（转移共享状态，见 §3） |
| L879-1029 `shared_future<T>` / `<T&>` / `<void>` | 结构保留 | 多副本共享状态、`get()` 常引用/引用/void 三形态、拷贝与 tag 移动构造保留 |
| L1029-1318 `promise<T>` / `<T&>` / `<void>` | 结构保留，allocator 构造跳过 | `_M_future`+`_M_storage` 结构、析构 `!_M_future.unique()` 时 `_M_break_promise`、`set_value`/`set_exception`/`set_*_at_thread_exit`/`swap`/tag 移动保留；allocator_arg_t 重载与 `uses_allocator` 特化跳过；`set_*_at_thread_exit` 立即就绪（同 §3） |
| L1318-1366 `_Task_setter` | 保留 | 结果 setter 捕获 callable 返回值/异常（catch(...) 写 `_M_error`）；void 特化保留；`__forced_unwind` 略（C++98 无该 ABI 入口） |
| L1366-1455 `_Task_state_base<_Res(_Args...)>` / `_Task_state` | 结构保留，变参→0~8 元 | `_M_run(_Args&&...)`→`_M_run(_A0..)` 定长；`_M_run_delayed(... , weak_ptr<_State_base>)` 保留；`_M_reset` 重造状态；`__bind_simple`→`detail::_Bind_simple`；`_S_maybe_wrap_ref` 的 std::ref 语义→`_Bind_store`（左值引用存 `reference_wrapper`，值按 decay 存） |
| L1446-1473 `__create_task_state` / `__constrain_pkgdtask` | 改写 | 用本库 `shared_ptr`/`new _Task_state<...>` 直接在 packaged_task 构造器内落地；C++11 `enable_if` 约束不实现（构造器模板只接受非 packaged_task 形态，见 §3） |
| L1473-1588 `packaged_task<_Res(_Args...)>` | 结构保留（0~8 元 9 个偏特化） | `_M_state`、默认/template ctor、tag 移动、`valid/get_future/operator()/make_ready_at_thread_exit/reset/swap` 保留；`operator()` 首次执行、二次抛 promise_already_satisfied；`reset()` 保留旧 future 语义；拷贝私有 |
| L1588-1653 `_Deferred_state` | 结构保留 | `_M_result`+`_M_fn`、`_M_complete_async` 里 `_M_set_result(_S_task_setter(...), true)`（call_once 保证只执行一次，`__ignore_failure`）、`_M_is_deferred_future()` 返回 true，逐段保留 |
| L1622-1688 `_Async_state_commonV2` / `_Async_state_impl` | 结构保留，lambda→runner | `thread _M_thread` + `once_flag _M_once`、`_M_join`（call_once(thread::join)）、`_M_complete_async` join、析构 join 保留；GCC lambda 捕获 this→嵌套 `_Runner` 函数对象；`__forced_unwind` 处理略（本库线程不注入取消异常） |
| L1690-1760 `_S_make_deferred_state` / `_S_make_async_state` / `async` | 结构保留，变参→0~8 元 | `_S_make_*_state` 用 `_BoundFn::result_type` 建状态；`async(launch, Fn, Args...)` 逐段保留（async 优先、system_error(resource_unavailable_try_again) 回退 deferred、无 policy=async|deferred）；`launch::_enum` 首参补转发重载并用 SFINAE 把无 policy 重载对 launch 关掉（避免 C++98 struct-enum 精确匹配） |
| `bits/atomic_futex.h` | 直接用 T3 改造件 | 无 futex 平台回退到 pthread cond 由该头内部完成；future 不直接依赖 `<condition_variable>` |

### 1.1 明确跳过（C++11/14 语言设施或依赖）

- allocator-extended 构造（`allocator_arg_t`、promise/packaged_task 的分配器重载、
  `uses_allocator` 特化）与 `_Result_alloc`。
- `initializer_list`、C++17 的 `future::then` 等扩展。
- GCC 的 `_GLIBCXX_ASYNC_ABI_COMPAT` 旧共享状态 ABI 分支。
- `__is_location_invariant`（std::function 优化内部 trait；本库 function 不用）。
- `__cxxabiv1::__forced_unwind` 取消异常处理。
- `set_value_at_thread_exit` / `set_exception_at_thread_exit` /
  `make_ready_at_thread_exit` 的“线程退出时才就绪”时序：C++98 基线没有
  `__at_thread_exit` TLS 析构注册设施（线程模块未提供），本轮退化为
  **立即就绪**；接口、错误码与析构 broken_promise 语义不变。文档化差异（§3）。
- `std::async` 的 8 元以上实参：元数上限 8（`_Bind_simple`/`_Task_state` 0~8 元）。
- 可调用体必须提供 `result_type`（C++98 没有 `decltype`；`async` 返回类型与
  `_Bind_simple` 用本库 TR1 口径 `result_of`，函数指针/成员指针自带结果类型，
  普通函数对象需 `typedef ... result_type`）。

## 2. 共享状态实现映射

| GCC 6.4（C++14） | 本库（C++98） | 说明 |
| --- | --- | --- |
| `unique_ptr<_Result_base, _Deleter>` | `shared_ptr<_Result_base>` | 结果对象生命周期由 shared_ptr 管理；`_M_destroy` 保留虚占位 |
| `__atomic_futex_unsigned<> _M_status` | `detail::atomic_futex::__atomic_futex_unsigned<>` | T3 改造件，`_M_load(_when_equal/_for/_until)/_M_store_notify_all` 逐字调用；wait_for 把 chrono duration 转相对纳秒、wait_until 把任意时钟绝对时间转相对纳秒 |
| `atomic_flag _M_retrieved` | `atomic_flag` | 构造后 `clear(relaxed)`（C++98 无类内 `= ATOMIC_FLAG_INIT` 初始化器） |
| `once_flag + call_once` | `once_flag + call_once` | `_M_set_result` 用本地 `_Set_result_op` 函数对象，避免 GCC 的成员函数指针 call_once 形态 |
| `shared_ptr<_State_baseV2> _M_state`（future/promise/task） | 同左 | 状态共享/析构 broken_promise 判定 `unique()` 逐段保留 |
| `thread + once_flag`（async 状态） | `thread + once_flag` | `_M_join` 用 `detail::_Join_thread` 函数对象；析构直接 join |
| deferred 状态 | `_Deferred_state` | 首次 wait/get 触发 `_M_complete_async` → `_M_set_result(..., true)`（call_once 保证只跑一次） |
| exception_ptr + rethrow | `cxx14::exception_ptr` + `rethrow_exception` | 逐字保留；依赖见 §5（异常重抛的已知依赖问题） |
| `condition_variable` | **不直接使用** | GCC C++14 future 走 atomic_futex；cv 仅作为 atomic_futex 无 futex 平台的内部回退（由该 detail 头处理） |

## 3. C++98 差异与取舍

1. **变参 → 0~8 元定长**：`_Task_state_base`/`_Task_state`/`packaged_task`/
   `async` 各有 0~8 元偏特化/重载；`_Args&&...`→`_A0..` 值形参（函数签名里的
   左值引用仍按 `_A&` 绑定，`_Bind_store` 用 `reference_wrapper` 保住实参引用语义）。
2. **右值/完美转发 → tag/rvalue/move**：future/promise/packaged_task 的移动构造/
   赋值用 `const tag<T>&`；结果设置 `set_value(tag<T>)` 走 `_Result::_M_set(tag)`
   的 move_if_noexcept。
3. **future 的 C++98 拷贝语义**：标准 C++11 future 是 move-only，但 C++98 的
   `return future<T>(...)` / `f = async(...)` 需要可访问拷贝构造；本库按 auto_ptr
   风格实现“拷贝=转移共享状态”，并在文档中标注差异（不做深拷贝）。
4. **at_thread_exit 退化**：见 §1.1；接口保留、时序差异文档化。
5. **`launch`/`future_status` 不是 scoped enum**：用 struct+未命名 enum 模拟
   `launch::async` 拼写；`launch` 位运算补 `_enum` 重载；`async` 的无 policy
   重载用 trait `__is_launch_policy` + enable_if 排除 launch 首参。
6. **future_error 基类**：`::std::logic_error`（显式全局限定，避免 C++14 编译时
   与 `cxx14::std` shim 名称冲突）。
7. **result_of 口径**：可调用体需 `result_type`（TR1）；成员函数指针支持
   `(object* , args...)` 形态（invoke 实现）。
8. **`_Result<T>` 存储**：aligned 联合体替代 `__aligned_buffer`；未实现
   `_M_destroy` 的真实释放（shared_ptr 负责 delete）。
9. **错误码/类别**：`future_errc` 1..4 与 GCC 顺序一致，`future_category().message`
   逐项拷贝 GCC 文本；`make_error_code`/`make_error_condition` 重载保留。

## 4. 同源度（`port_audit_container.py`，去注释/空行口径）

新增模块 `("future", ["future"], "concurrency/future.hpp")`：

| 模块 | 有效代码行 | 严格命中 | 严格率 | 松命中 | 松命中率 |
| --- | ---: | ---: | ---: | ---: | ---: |
| future | 1675 | 425 | 25.4% | 1412 | 84.3% |

- 松命中 84.3%：GCC 的类名/成员名/注释/控制流骨架大多保留（`_Result_base`、
  `_State_baseV2`、`__basic_future`、promise/packaged_task/_Deferred_state/
  _Async_state_impl 的逐段结构）。
- 严格率 25.4% 低于容器类（70~76%）：future 是“变参+完美转发+右值”最集中的
  头之一，C++98 要把每个包展开改写成 0~8 元定长（9 套 `_Task_state`/
  `packaged_task`/`async` 代码）、把 `std::function`/成员指针 call_once/lambda
  替换成函数对象、把 `__at_thread_exit` 退化，这些新增/改写字面行无法逐字等于
  原文；未为审计数字做结构简化。
- 建议门禁：future 严格率 25.4%（阈值 23.4，基线−2pp）。

## 5. el6 验证（经 win11 跳板）

| 项目 | 结果 |
| --- | --- |
| `el6_ci.py --cxx g++`（GCC 4.4.7） | 自测 **70/70**、警告 **0**、门禁（negative/layout/port_audit/gcc_tests）**全部通过**，PASS |
| `el6_ci.py --cxx /usr/local/bin/g++-9 --skip-gcc-tests` | 自测 **70/70**、警告 **0**、门禁全部通过，PASS |
| 负向测试 | **121/121 PASS**（新增 4 个 future/packaged_task 负向） |
| `future_test` | 全部检查通过；重复运行 3 次均通过（不 flaky） |
| valgrind（多线程压力：8 线程 × 2000 producer + 8 线程 × 2000 shared_future consumer + 200 async） | **0 invalid / 0 leak / exit 0** |
| 与真实 `std::future`（el6 g++-9 `-std=c++14`）差分 | 值/void/引用、异常传播、broken_promise 错误码、packaged_task、async async/deferred、wait_for 超时/就绪、shared_future 多次 get 全部一致（DIFF OK） |

### 5.1 已知依赖问题：exception_ptr 重抛（非本任务文件）

`future_test` 的**异常传播**路径在 valgrind 下会报 invalid read，根因不在 future：
本库 `src/include/cxx14/error/exception.hpp` 的 `rethrow_exception`（task-38
交付）在重抛时引用计数少算 1，抛出的异常对象在 catch 开始前被释放。最小复现
（不涉及 future，el6 g++4.4.7 + valgrind）：

```cpp
cxx14::exception_ptr p = cxx14::make_exception_ptr(std::runtime_error("x"));
try { cxx14::rethrow_exception(p); } catch (std::runtime_error &) { }
```

valgrind 在 `__cxa_begin_catch` 处报 “Invalid read ... block free'd by
`exception_ptr::_M_release`”。该缺陷属 error/exception 模块，修复需在
`rethrow_exception` 中为“抛出所有权”额外持有一份引用（或在 `_M_release` 中
区分 throw 所有权），不在本任务写范围；已上报 lead 裁决。future 侧逐字保留了
GCC 的 `rethrow_exception(__res._M_error)` 用法，异常语义（类型/内容/错误码）
在功能测试与 std 差分中均正确。

## 6. 已知边界

1. 元数 0~8；`async`/`packaged_task` 8 元以上实参不实现。
2. `set_value_at_thread_exit`/`set_exception_at_thread_exit`/
   `make_ready_at_thread_exit` 立即就绪（时序差异，接口保留）。
3. allocator-extended 构造、`uses_allocator`、initializer_list、C++17 扩展跳过。
4. future 拷贝为“转移共享状态”（auto_ptr 式），非深拷贝；标准 future 为 move-only。
5. 可调用体需 `result_type`（TR1 result_of 口径）；无 RTTI 不受影响。
6. 异常重抛的 valgrind 依赖问题见 §5.1。
7. `launch`/`future_status` 为 struct+enum 模拟，不是真正的 scoped enum
   （存在到内层 enum 的隐式转换，与 GCC <中其它 C++98 改造一致）。
