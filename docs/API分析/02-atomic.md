# atomic —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/atomic/`（聚合头 `atomic.hpp`，平台后端在 `detail/atomic/`） |
| 标准头 | `<atomic>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [atomic.md](../test-contract/atomic.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增头，本库提供：`atomic_flag`、整型/指针/`bool` 的 `atomic<T>` 特化、`atomic_*` 类型别名（43 个；含定宽 int8/16/32/64 与 least/fast 族）、自由函数（`atomic_load/store/exchange/compare_exchange_weak/strong/fetch_*`、`atomic_flag_test_and_set/clear`、`atomic_is_lock_free`）与 `ATOMIC_*_LOCK_FREE` 宏。
- **不提供（C）**：`memory_order` 及弱序家族、`*_explicit` 变体、`atomic_thread_fence`/`atomic_signal_fence`、`kill_dependency`、任意 trivially-copyable 的泛型 `atomic<T>`、`atomic_char16_t`/`atomic_char32_t` 等 C++98 不存在的类型别名、`*_at_thread_exit` 系列。
- **提供（A）**：`volatile`/`const volatile` 原子成员与非成员重载（1.1.1 补齐；C++14 要求，C++20 才废弃）。
- **废弃（D）**：`atomic_init`、`ATOMIC_VAR_INIT`、`ATOMIC_FLAG_INIT`、`memory_order_consume`。
- C++14 对原子设施无新接口（本模块无 C++14 增量）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `atomic_flag` / 整型/指针/`bool` 特化 | **A** | 单一 `seq_cst` 语义（最强序），运行时行为与 C++14 一致；不支持弱序 |
| 自由函数（非 `_explicit`）与 `atomic_*` 别名 | **A** | 基于 `seq_cst` 操作逐条实现 |
| `ATOMIC_*_LOCK_FREE` 宏 | **B** | 取编译器 `__GCC_ATOMIC_*_LOCK_FREE` 等价能力；老编译器给保守值，必须与后端一致 |
| 弱内存序、`*_explicit`、fence、`kill_dependency` | **C** | C++98 编译器无弱序指令；提供枚举却只做全屏障属语义谎报 |
| 泛型 `atomic<T>`（任意 trivially-copyable） | **C** | C++98 无法判定 trivially-copyable，泛化会破坏原子性保证 |
| `*_at_thread_exit` 系列 | **C** | 需线程退出钩子，退化为“立即就绪”即语义谎言 |
| `atomic_init`/`ATOMIC_*_INIT`/`memory_order_consume` | **D** | 按 C++20 废弃口径不提供 |

## 3 实现要点

- 平台原语隔离在 `detail/atomic/` 与 `detail/platform/`：GCC `__sync_*`/`__atomic_*`、MSVC interlocked；无原生支持时退化为平台锁后端。
- **volatile 重载**：`atomic` 的 C++14 volatile/const volatile 重载去 cv 后委托同一 seq_cst 后端；语言层 cv traits 保留。
- 仅提供 `seq_cst`；不暴露 `memory_order`，避免“枚举存在但语义不全”的假模拟。
- `ATOMIC_*_LOCK_FREE` 与后端同源；老编译器保守值在契约中登记。

## 4 已知边界与校验

- 契约：`atomic.md`；单测 `tests/unit/atomic/`；覆盖率门禁要求该模块 100%。
- 已知平台差异：无原生 64 位原子/无 CAS 的 32 位平台回退到锁后端（仍为 A 语义，性能不同）。
- 泛型 `atomic<T>` 与弱序是显式 C 类；负向用例锁定不提供。
