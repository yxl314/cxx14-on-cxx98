# concurrency —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/concurrency/`（聚合头 `concurrency.hpp`，含 `thread/mutex/condition_variable/future/shared_mutex.hpp`） |
| 标准头 | `<thread>`、`<mutex>`、`<condition_variable>`、`<future>`、`<shared_mutex>`（C++14） |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [concurrency.md](../test-contract/concurrency.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增：`thread`/`this_thread`、四类互斥量、`lock_guard`/`unique_lock`/锁标签/`lock`/`try_lock`/`once_flag`/`call_once`、`condition_variable(_any)`/`notify_all_at_thread_exit`、`future`/`shared_future`/`promise`/`packaged_task`/`async`/`future_error`/`future_status`。
- C++14：新增 `<shared_mutex>`（`shared_timed_mutex`/`shared_lock`，读写锁）。
- **不提供（C）**：`operator<<(ostream&, thread::id)`（#4，避免 iostream 依赖）、`promise::set_value_at_thread_exit`/`set_exception_at_thread_exit`、`packaged_task::make_ready_at_thread_exit`（#23，需线程退出钩子；`notify_all_at_thread_exit` 由 #14 B 类提供）、公开 TLS API（#35 不提供；弱序相关设施见 atomic 文档）。
- **废弃（D）**：无（并发套件为 C++11 全新引入；无 C++14 废弃项）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `thread`/四类互斥量/`lock_guard`/`unique_lock`/锁标签/`lock`/`try_lock` | **B** | 基于 pthread/Win32 平台层；可观察语义与标准一致，异常/中断边界依赖平台 |
| `condition_variable(_any)`、`notify_all_at_thread_exit` | **B** | 平台条件变量；`notify_all_at_thread_exit` 依赖线程退出钩子能力，退化后端下诚实实现 |
| 带超时等待（`wait_for/until`、`try_lock_for/until`） | **B** | 依赖单调时钟；系统时间调整不影响单调路径 |
| `future`/`shared_future`/`promise`/`packaged_task`/`async` | **B** | 自研共享状态；`async` 启动策略与异常传播须与标准一致 |
| `once_flag`/`call_once` | **B** | 异常后可重试；与标准一致 |
| `shared_timed_mutex`/`shared_lock`（C++14） | **B** | 需读写锁原语（`pthread_rwlock`）；Windows 自实现 |
| `set_*_at_thread_exit` / `make_ready_at_thread_exit` | **C** | 需线程退出钩子；退化为“立即就绪”即语义谎言（`notify_all_at_thread_exit` 属 B 类 `#14`） |
| `operator<<(thread::id)`（#4）、公开 TLS API（#35） | **C** | 不提供（避免 iostream 依赖 / 无 `thread_local` 库接口）；契约登记、负向锁定 |

## 3 实现要点

- **必须自研**：整个套件（C++98 无对应设施）；平台层隔离在 `detail/platform/` 与 `detail/concurrency/gthread.hpp`（pthread/Win32）。
- 单线程退化后端必须可编译：无 pthread/Win32 时提供诚实退化（`hardware_concurrency()==1`、同步原语串行化），并在契约中登记 B 边界。
- 超时路径优先单调时钟；`steady_clock` 不存在时改走 `system_clock` 并标注边界。
- `call_once` 保证异常后可重试；`once_flag` 状态与平台原语一致。
- **1.1.8 标准属性/对齐/TLS**：future 异常助手 `__throw_future_error` 使用 `[[noreturn]]`（#32 A）；结果存储经 `aligned_buffer`/`aligned_storage` 并按 `alignof(_Res)` 对齐，`packaged_task::reset()` 保留分配器（#33 A）；`aligned_storage` 对齐桶上限 256、>256 编译期拒绝（#34 B）；公开面不新增 TLS API，`notify_all_at_thread_exit` 每线程退出链载体登记为 C 类边界（#35）。

## 4 已知边界与校验

- 契约：`concurrency.md` 共 35 行（A 18 / B 14 / C 3 / D 0；1.1.8 增 #32–#35）；配套 `atomic.md` 55 行（不含 §1.8 兼容 5 行为 50 行 = A27/B11/C8/D4）；单测 `tests/unit/concurrency/` 19 TU / 224 TEST；`tests/regression/` 3 TU / 11 TEST；`tests/cxx14/concurrency/` 5 TU / 38 TEST；负向 27 条；1.1.8 复核报告 `docs/验证/1.1.8/concurrency.md`；时序敏感用例带 `cxx14_timing` 标签，建议 `ctest -j3 -LE cxx14_timing` + `ctest -j1 -L cxx14_timing` 分开跑。
- 平台边界：无 pthread/Win32 平台为单线程退化后端；Windows 的读写锁为自实现，语义一致但性能不同。
- 合计口径：concurrency 35 行 + atomic C++14 面 50 行（55 行减 §1.8 兼容 5 行）= 85 行；含 §1.8 兼容设施 5 行则为 90 行。atomic 的判定单独见 `02-atomic.md`。
