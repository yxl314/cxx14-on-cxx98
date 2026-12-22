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

- C++11 新增：`unique_ptr`/`default_delete`、`shared_ptr`/`weak_ptr`、`bad_weak_ptr`、`enable_shared_from_this`、`make_shared`/`allocate_shared`、`static/dynamic/const_pointer_cast`、`get_deleter`、`owner_less`、`hash` 特化、`uninitialized_copy_n`。
- C++14 新增：`make_unique`（本库以 0~8 元重载提供）。
- **废弃/不提供（契约行外负向固化）**：`auto_ptr`、`get_temporary_buffer`/`return_temporary_buffer`、`raw_storage_iterator`、`shared_ptr::unique()`（D）；`shared_ptr` 原子函数的 `volatile` 与 `memory_order` 形式（C）；C++17 `weak_from_this`、`atomic<shared_ptr>`（C）。`allocator<void>`、`allocator<T>::address/construct/destroy/max_size` 归 memory 模块，C++14 保留提供（非本模块废弃项）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `unique_ptr`/`default_delete`/`shared_ptr`/`weak_ptr`/`bad_weak_ptr`/`enable_shared_from_this` | **B** | 自研实现；移动用 `tag`；引用计数用原子/平台原语；控制块布局与标准可观察语义一致 |
| `make_shared`/`allocate_shared`/`make_unique` | **B** | 变参上限 **0~8**；超出需显式 `new` + 构造 |
| `allocator_traits`/`pointer_traits`/`uses_allocator`/`allocator_arg` | **A** | 纯模板（分配器面归 memory 模块） |
| `static/dynamic/const_pointer_cast`、`get_deleter`、`uninitialized_copy_n`、`owner_less`/`hash` | **A** | 平凡新增 |
| `new_allocator::construct/destroy` 变更 | **A** | 签名变化，运行时等价 |
| `auto_ptr` 等废弃族、`shared_ptr::unique()` | **D** | 不模拟；`shared_ptr::unique()` 由负向 NEG-17 固化（不占 47 行） |
| `weak_from_this`、`shared_ptr` 弱序原子形态/`volatile` 重载 | **C** | C++17/弱序，超出 C++14 或不可诚实模拟；`atomic_*_explicit`/`volatile`/`memory_order` 形参由负向 NEG-18/19/20 固化（不占 47 行） |
| 标准属性/对齐/TLS（1.1.8） | **B** | 标准属性零消费点；over-aligned/`operator new` 边界；TLS 无公开 API/无内部载体（见 `smart_ptr.md` §13） |

## 3 实现要点

- **必须自研**：`unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this`/`make_shared`；控制块引用计数（强/弱）与 deleter/allocator 存储。
- **复用**：`::std::allocator`、`uninitialized_copy/fill/fill_n`、`::std::pair`；分配器工具走 memory 模块。
- 引用计数用 `__sync_*`/`__atomic_*` 或平台锁；MSVC 用 interlocked；`shared_ptr` 的原子自由函数在 C++98 下不提供 `volatile` 重载。
- 移动一律 `cxx14::tag<T>`；`enable_shared_from_this` 通过弱引用回填。

## 4 已知边界与校验

- 契约：`smart_ptr.md` 共 47 行（A 8 / B 39 / C 0 / D 0；C/D 项为契约行外负向固化）；单测 `tests/unit/smart_ptr/` 15 个测试 TU + 1 个辅助 TU / 163 TEST；`tests/cxx14/smart_ptr/` 6 TU / 38 TEST；回归 4 TU / 4 TEST；负向 32 条；1.1.8 复核报告 `docs/验证/1.1.8/smart_ptr.md`（P0 共 2 项，均在 `shared_ptr_base.hpp` +36/-3：内部 `__throw_bad_weak_ptr` 补 `CXX14_NORETURN`；`_M_init_ptr`/`_M_init_deleter` 的 `try/catch` 以 `CXX14_COMPILER_HAS_EXCEPTIONS` 守卫以消除 `-fno-exceptions` 硬错；公开头合计 5165 行；新增 B 类边界见契约 §13）；回归 `hunt_r2_smart_ptr_edges_test.cpp`。
- 已知边界：`make_shared` 0~8 元；无 `weak_from_this`；`shared_ptr::unique()` D 类；ILP32 `make_shared` 首选对齐为 B 类登记；`-fno-rtti` 不在承诺面。
- 与 memory 模块的分配器面互相独立，两个聚合头各自自足。
