# memory —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/memory/`（聚合头 `memory.hpp`；`allocator.hpp`） |
| 标准头 | `<memory>`（分配器/工具面；智能指针见 `15-smart_ptr.md`） |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [memory.md](../test-contract/memory.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增：`allocator_traits`、`allocator_arg`/`allocator_arg_t`、`uses_allocator`、`pointer_traits`、`addressof`、`align`、`uninitialized_copy_n`、`make_unique`（C++14）。
- 变更：`new_allocator::construct` 增加变参/右值重载；`new_allocator::destroy` 签名规范化。
- **废弃（D）**：`get_temporary_buffer`/`return_temporary_buffer`、`raw_storage_iterator`、`allocator<void>`、`allocator<T>` 的 `address/construct/destroy/max_size`（标准后续废弃/移除）不模拟。
- `auto_ptr` 属智能指针面（见 smart_ptr 文档）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `allocator_traits`/`pointer_traits`/`uses_allocator`/`allocator_arg(_t)` | **A** | 纯模板；成员检测与回退按标准（`max_size` 回退 `numeric_limits<size_type>::max()/sizeof(value_type)`） |
| `addressof`、`align`、`uninitialized_copy_n` | **A** | 平凡工具，直接实现 |
| `make_unique`（C++14） | **B** | 变参上限 0~8；数组形态按标准；分配走定制 allocator 时按 A 类 |
| `new_allocator::construct/destroy` 变更 | **A** | 签名变化，运行时等价；tag 移动载体路径支持 |
| C++98 `std::allocator` 复用 | **B** | 直接复用宿主 `::std::allocator` 基座；不承诺 C++11 之后的强加语义 |
| `get_temporary_buffer` 等废弃项 | **D** | 不模拟 |

## 3 实现要点

- **复用**：`::std::allocator`、`uninitialized_copy/fill/fill_n`、`::std::pair`；不自造分配器基类。
- **必须自研**：`allocator_traits`/`pointer_traits`/`uses_allocator` 的检测与回退；`addressof` 绕过重载 `operator&`；`make_unique` 变参 0~8。
- 变参一律走 `variadic::construct`；元素移动走 `tag<T>` 载体。
- `allocator_traits` 的 `construct/destroy` 检测优先用户 allocator 成员，缺失回退到 placement new/显式析构（LWG2466 语义）。

## 4 已知边界与校验

- 契约：`memory.md`（A/B/C/D 逐条）；单测 `tests/unit/memory/`；集成与智能指针共用。
- 已知边界：`make_unique` 0~8 元上限；`allocator<void>` 与废弃成员按 C++98 宿主形态保留但不承诺 C++11+ 语义（D 类例外说明见契约）。
- 与 smart_ptr 的依赖关系：`memory` 提供分配器/工具面，`smart_ptr` 提供所有权设施；两者独立聚合头均自足。
