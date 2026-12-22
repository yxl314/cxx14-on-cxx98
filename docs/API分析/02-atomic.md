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

- C++11 新增头，本库提供：`atomic_flag`、整型/指针/`bool` 的 `atomic<T>` 特化、`atomic_*` 类型别名（43 个；含定宽 int8/16/32/64 与 least/fast 族）、自由函数（`atomic_load/store/exchange/compare_exchange_weak/strong/fetch_*`、`atomic_flag_test_and_set/clear`、`atomic_is_lock_free`）与 `ATOMIC_*_LOCK_FREE` 宏。另在 §1.8 登记 5 项非标准兼容设施（A27–A31，不计 C++14 面）。
- **不提供（C）**：`memory_order` 及弱序家族、`*_explicit` 变体、`atomic_thread_fence`/`atomic_signal_fence`、`kill_dependency`、任意 trivially-copyable 的泛型 `atomic<T>`、`atomic_char16_t`/`atomic_char32_t` 等 C++98 不存在的类型别名、`atomic<T*>::fetch_add` 对 void/函数/不完整类型指针（#C8）。
- **提供（A）**：`volatile`/`const volatile` 原子成员与非成员重载（1.1.1 补齐；C++14 要求，C++20 才废弃）。
- **废弃（D）**：`atomic_init`、`ATOMIC_VAR_INIT`、`ATOMIC_FLAG_INIT`（C++20 移除口径不提供），以及标准要求不可拷贝的 `atomic` 拷贝构造/拷贝赋值（#D5，负向锁定）。
- C++14 对原子设施无新接口（本模块无 C++14 增量）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `atomic_flag` / 整型/指针/`bool` 特化 | **A** | 单一 `seq_cst` 语义（最强序），运行时行为与 C++14 一致；不支持弱序 |
| 自由函数（非 `_explicit`）与 `atomic_*` 别名 | **A** | 基于 `seq_cst` 操作逐条实现 |
| `ATOMIC_*_LOCK_FREE` 宏 | **B** | 取编译器 `__GCC_ATOMIC_*_LOCK_FREE` 等价能力；老编译器给保守值，必须与后端一致 |
| 弱内存序、`*_explicit`、fence、`kill_dependency` | **C** | C++98 编译器无弱序指令；提供枚举却只做全屏障属语义谎报 |
| 泛型 `atomic<T>`（任意 trivially-copyable） | **C** | C++98 无法判定 trivially-copyable，泛化会破坏原子性保证 |
| `atomic<T*>::fetch_add` 对 void/函数/不完整类型指针 | **C（标准即非法）** | 指针算术要求完整对象类型；负向 `neg_void_pointer_arithmetic_rejected.cpp` 锁定 |
| `atomic_init`/`ATOMIC_*_INIT`/`atomic` 拷贝构造与拷贝赋值 | **D** | 初始化宏按 C++20 移除口径不提供；`atomic` 按标准不可拷贝（负向 `neg_copy_constructor_private.cpp` 锁定） |

## 3 实现要点

- 平台原语隔离在 `detail/atomic/` 与 `detail/platform/`：GCC `__sync_*`/`__atomic_*`、MSVC interlocked；无原生支持时退化为平台锁后端。
- **volatile 重载**：`atomic` 的 C++14 volatile/const volatile 重载去 cv 后委托同一 seq_cst 后端；语言层 cv traits 保留。
- 仅提供 `seq_cst`；不暴露 `memory_order`，避免“枚举存在但语义不全”的假模拟。
- `ATOMIC_*_LOCK_FREE` 与后端同源；老编译器保守值在契约中登记。

## 4 已知边界与校验

- 契约：`atomic.md` 共 55 行（A 32 / B 11 / C 8 / D 4；含 §1.8 兼容设施 5 行 A27–A31，不含兼容 50 行 = A 27 / B 11 / C 8 / D 4；1.1.8 增 B9–B11 三行）；单测 `tests/unit/atomic/` 14 TU / 75 TEST；`tests/cxx14/atomic/` 5 TU / 20 TEST；负向 23 条；1.1.8 复核报告 `docs/验证/1.1.8/atomic.md`（P0=0，公开头未改；B9 TLS 载体边界、B10 标准属性零消费点、B11 对齐 `_S_alignment`/over-aligned）；覆盖率门禁要求该模块 100%。
- 已知平台差异：无原生 64 位原子/无 CAS 的 32 位平台回退到锁后端（仍为 A 语义，性能不同）。
- 泛型 `atomic<T>` 与弱序是显式 C 类；负向用例锁定不提供。
