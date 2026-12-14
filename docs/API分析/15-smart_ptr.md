# smart_ptr —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/smart_ptr/`（聚合头 `smart_ptr.hpp`；`shared_ptr.hpp`、`shared_ptr_base.hpp`、`shared_ptr_atomic.hpp`） |
| 标准头 | `<memory>`（智能指针部分） |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [smart_ptr.md](../test-contract/smart_ptr.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增：`unique_ptr`/`default_delete`、`shared_ptr`/`weak_ptr`、`bad_weak_ptr`、`enable_shared_from_this`、`make_shared`/`allocate_shared`、`make_unique`（C++14）、`static/dynamic/const_pointer_cast`、`get_deleter`、`owner_less`、`hash` 特化、`uninitialized_copy_n`。
- **废弃（D）**：`auto_ptr`、`get_temporary_buffer`/`return_temporary_buffer`、`raw_storage_iterator`、`allocator<void>`、`allocator<T>::address/construct/destroy/max_size`、`shared_ptr::unique()`、`shared_ptr` 原子函数的 `volatile` 重载。
- C++17 的 `weak_from_this` 不在 C++14 口径内（不提供）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `unique_ptr`/`default_delete`/`shared_ptr`/`weak_ptr`/`bad_weak_ptr`/`enable_shared_from_this` | **B** | 自研实现；移动用 `tag`；引用计数用原子/平台原语；控制块布局与标准可观察语义一致 |
| `make_shared`/`allocate_shared`/`make_unique` | **B** | 变参上限 **0~8**；超出需显式 `new` + 构造 |
| `allocator_traits`/`pointer_traits`/`uses_allocator`/`allocator_arg` | **A** | 纯模板（分配器面归 memory 模块） |
| `static/dynamic/const_pointer_cast`、`get_deleter`、`uninitialized_copy_n`、`owner_less`/`hash` | **A** | 平凡新增 |
| `new_allocator::construct/destroy` 变更 | **A** | 签名变化，运行时等价 |
| `auto_ptr` 等废弃族 | **D** | 不模拟 |
| `weak_from_this`、`shared_ptr` 弱序原子形态 | **C** | C++17/弱序，超出 C++14 或不可诚实模拟 |

## 3 实现要点

- **必须自研**：`unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this`/`make_shared`；控制块引用计数（强/弱）与 deleter/allocator 存储。
- **复用**：`::std::allocator`、`uninitialized_copy/fill/fill_n`、`::std::pair`；分配器工具走 memory 模块。
- 引用计数用 `__sync_*`/`__atomic_*` 或平台锁；MSVC 用 interlocked；`shared_ptr` 的原子自由函数在 C++98 下不提供 `volatile` 重载。
- 移动一律 `cxx14::tag<T>`；`enable_shared_from_this` 通过弱引用回填。

## 4 已知边界与校验

- 契约：`smart_ptr.md`（43 条：A24/B12/C2/D5，另含 4 项 allocator 废弃成员说明）；单测 `tests/unit/smart_ptr/`、回归 `hunt_r2_smart_ptr_edges_test.cpp`。
- 已知边界：`make_shared` 0~8 元；无 `weak_from_this`；`shared_ptr::unique()` D 类；ILP32 `make_shared` 首选对齐为 B 类登记；`-fno-rtti` 不在承诺面。
- 与 memory 模块的分配器面互相独立，两个聚合头各自自足。
