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

- C++11 新增：`thread`/`this_thread`、四类互斥量、`lock_guard`/`unique_lock`/锁标签/`lock`/`try_lock`/`once_flag`/`call_once`、`condition_variable(_any)`/`notify_all_at_thread_exit`、`future`/`shared_future`/`promise`/`packaged_task`/`async`/`future_error`/`future_status`、`shared_timed_mutex`/`shared_lock`（C++14 新增 `<shared_mutex>`）。
- C++14：新增 `<shared_mutex>`（读写锁）。
- **不提供（C）**：`*_at_thread_exit` 系列（需线程退出钩子）、弱序相关设施（见 atomic 文档）。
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
| `*_at_thread_exit` 系列 | **C** | 需线程退出钩子；退化为“立即就绪”即语义谎言 |

## 3 实现要点

- **必须自研**：整个套件（C++98 无对应设施）；平台层隔离在 `detail/platform/` 与 `detail/concurrency/gthread.hpp`（pthread/Win32）。
- 单线程退化后端必须可编译：无 pthread/Win32 时提供诚实退化（`hardware_concurrency()==1`、同步原语串行化），并在契约中登记 B 边界。
- 超时路径优先单调时钟；`steady_clock` 不存在时改走 `system_clock` 并标注边界。
- `call_once` 保证异常后可重试；`once_flag` 状态与平台原语一致。

## 4 已知边界与校验

- 契约：`concurrency.md`；单测 `tests/unit/concurrency/`；时序敏感用例带 `cxx14_timing` 标签，建议 `ctest -j3 -LE cxx14_timing` + `ctest -j1 -L cxx14_timing` 分开跑。
- 平台边界：无 pthread/Win32 平台为单线程退化后端；Windows 的读写锁为自实现，语义一致但性能不同。
- 并发套件整体 222 条（含 atomic）；atomic 的判定单独见 `02-atomic.md`。
