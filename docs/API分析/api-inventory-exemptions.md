# API 清单对账豁免登记（v1）

> 对应 `tools/config/api_inventory.json` 的 `exempt_missing`。门禁
> `tools/api_inventory_gate.py` 只判 **umbrella 顶层（命名空间级）缺失**；
> 下列条目是「参考面存在、本库不提供」的**预期差异**，逐类登记理由。
> 参考面为仓库内 **vendored GCC 6.4 头**（C++14 严格面）；libstdc++ 扩展名
> （`has_trivial_*`/`value_t`/`is_always_equal`/`const_void_pointer`/`rebind*` 等）
> 已在提取阶段剔除，不进入本表；标准条款以 `docs/test-contract/` 为准。

| 模块 | 豁免条目 | 类别与理由 |
|---|---|---|
| algorithm | `get_temporary_buffer` / `return_temporary_buffer` | C++17 废弃的旧接口，D 类不模拟（见 algorithm 文档 D 类） |
| algorithm | `random_shuffle` | C++14 废弃 / C++17 移除，D 类不提供 |
| atomic | `atomic_char16_t` / `atomic_char32_t` | C 类：C++98 无 `char16_t`/`char32_t` 类型，不用宏伪造标准类型名 |
| atomic | `*_explicit`、`memory_order`、`atomic_thread_fence`、`atomic_signal_fence`、`kill_dependency` | C 类：仅提供单一 `seq_cst`，不提供弱序家族（提供枚举却只做全屏障即语义谎报） |
| atomic | `atomic_init` | C++20 废弃（D 类），不模拟 |
| error | `get_terminate` | C 类：C++98 无查询当前 terminate handler 的接口（宿主 `-std=c++98` 亦不提供），伪造成本/跨库一致性不可接受 |
| error | `get_unexpected` / `set_unexpected` / `unexpected` / `unexpected_handler` | C++11 废弃 / C++17 移除（D 类） |
| error | `uncaught_exception` | C++17 废弃（D 类）；`uncaught_exceptions` 属 C++17，超出 C++14 口径 |
| functional | `first_argument_type` / `second_argument_type` | 随 `unary_function`/`binary_function` 在 C++11 废弃、C++17 移除（D 类） |
| iterator | `iterator`（`std::iterator` 基类） | C++11 废弃 / C++17 移除（D 类）；本库不提供基类，迭代器直接声明五件套 typedef |
| memory | `get_temporary_buffer` / `return_temporary_buffer` / `raw_storage_iterator` | C++17 废弃 / 移除（D 类） |
| smart_ptr | `auto_ptr` | C++11 废弃 / C++17 移除（D 类） |
| smart_ptr | `*_explicit` | 原子弱序接口（C 类，见 atomic） |
| tuple / utility | `complex` | 参考头传递包含的 `<complex>` 名字，本库不实现 complex 模块 |
| utility | `tuple_element_t` | C++14 `_t` 别名模板，C++98 无 alias template（C 类） |
| type_traits | `*_t`（23 个） | C 类：C++98 无 alias template（等价写法 `typename X<T>::type` 可用但不提供 `_t` 名字） |
| type_traits | `is_final` / `is_null_pointer` | C 类：C++98 无 `final` 语义 / 无 `nullptr_t` |

## 维护约定

1. 新增豁免必须同时改 `tools/config/api_inventory.json` 与本表（模块/条目/理由/标准条款）；
2. 修掉一个真实缺失后，**移除对应豁免**并重新跑门禁（防止豁免长期掩盖回归）；
3. 参考面升级（如改用 vendored GCC 6.4）时，逐条复核本表。

## 严格 C++14 复分析结论（2026-12-14）

- 参考面已从「宿主 libstdc++（GCC 15 的 C++14 模式，含 C++17/扩展名）」切换为
  **仓库内 vendored GCC 6.4 头**；扩展名在提取阶段剔除。
- 复分析后**唯一真实缺口**是 `<atomic>` 的 8 个定宽别名
  （`atomic_int8/16/32/64_t`、`atomic_uint8/16/32/64_t`），已在 `308abc8f` 修复。
- 其余「缺失」均为 C/D 类设计选择（C++98 单源码无法提供 alias template /
  `nullptr_t` / `final` / 弱序 / 线程退出钩子 / 查询 terminate handler 等），
  不是与更高版本的错误对比。
