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

- C++11 新增：`allocator_traits`、`allocator_arg`/`allocator_arg_t`、`uses_allocator`、`pointer_traits`、`addressof`、`align`、`uninitialized_copy_n`。
- C++14 新增：`make_unique`（本库以 0~8 元重载提供，`default_delete` 归 smart_ptr 面）。
- 变更：`new_allocator::construct` 增加变参/右值重载；`new_allocator::destroy` 签名规范化。
- **不提供/边界**：`get_temporary_buffer`/`return_temporary_buffer`、`raw_storage_iterator` 未提供（不在契约 45 行内；见 `detail/container/memory.hpp` 注释）；C++17+ 新接口（#43：`destroy_at`/`uninitialized_move`/`launder`/`align_val_t`/`to_address` 等）按 D 类不提供。`allocator<void>`（#9）与 `allocator::address/construct/destroy`（#3/#6）在 C++14 保留提供（C++17 起才废弃），`allocator::max_size`（#5）为 B 边界。
- `auto_ptr` 属智能指针面（见 smart_ptr 文档）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `allocator_traits`/`pointer_traits`/`uses_allocator`/`allocator_arg(_t)` | **A** | 纯模板；成员检测与回退按标准（`max_size` 回退 `numeric_limits<size_type>::max()/sizeof(value_type)`） |
| `addressof`、`align`、`uninitialized_copy_n` | **A** | 平凡工具，直接实现 |
| `make_unique`（C++14） | **B** | 变参上限 0~8；数组形态按标准；分配走定制 allocator 时按 A 类 |
| `new_allocator::construct/destroy` 变更 | **A** | 签名变化，运行时等价；tag 移动载体路径支持 |
| C++98 `std::allocator` 复用 | **B** | 直接复用宿主 `::std::allocator` 基座；不承诺 C++11 之后的强加语义 |
| `get_temporary_buffer`/`return_temporary_buffer`/`raw_storage_iterator`（契约行外） | **不提供（行外 D）** | 不在 45 行内；按废弃政策不模拟 |
| 标准属性/对齐/TLS 边界（1.1.8） | **B** | 标准属性零消费点（B-1.1.8-1）；TLS 无公开 API/无内部载体（B-1.1.8-2）；`aligned_storage` >256 桶组合边界跨模块登记（B-1.1.8-3）；`allocator` over-aligned 走手工对齐分配路径（#4） |

## 3 实现要点

- **复用**：`::std::allocator`、`uninitialized_copy/fill/fill_n`、`::std::pair`；不自造分配器基类。
- **必须自研**：`allocator_traits`/`pointer_traits`/`uses_allocator` 的检测与回退；`addressof` 绕过重载 `operator&`；`make_unique` 变参 0~8。
- 变参一律走 `variadic::construct`；元素移动走 `tag<T>` 载体。
- `allocator_traits` 的 `construct/destroy` 检测优先用户 allocator 成员，缺失回退到 placement new/显式析构（LWG2466 语义）。

## 4 已知边界与校验

- 契约：`memory.md` 共 45 行（A 33 / B 10 / C 1 / D 1）；单测 `tests/unit/memory/` 12 个主 TU + 1 个辅助 TU / 87 TEST；`tests/cxx14/memory/` 6 TU / 28 TEST；负向 20 条；1.1.8 复核报告 `docs/验证/1.1.8/memory.md`（P0=0、库实现 0 改动；新增 B-1.1.8-1/2/3 登记与 4 条 C++14 负向）；集成与智能指针共用。
- 已知边界：`make_unique` 0~8 元上限；`allocator<void>` 与 `address/construct/destroy` 按 C++14 保留提供（C++17 起废弃，不在本库承诺面）；`get_temporary_buffer`/`raw_storage_iterator` 不提供。
- 与 smart_ptr 的依赖关系：`memory` 提供分配器/工具面，`smart_ptr` 提供所有权设施；两者独立聚合头均自足。
