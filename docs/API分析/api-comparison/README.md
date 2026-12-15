# 逐模块 API 对照表（1.0.6）

> 本目录每个模块一篇，统一按 A/B/C/D 分类；口径为 1.0.5 收口后的 **A1482 / B1570 / C297 / D652 = 4001**（完整 GCC6.4 C++14 公开面差）。
> A = 语义等价；B = 有可复现边界；C = C++98 不可诚实模拟且不提供；D = 废弃/政策不提供。C++98 已有部分只转发，不重复实现。

| 模块 | 文档 | 说明 |
|---|---|---|
| `algorithm` | [algorithm.md](algorithm.md) | 算法/数值；A/B/C/D 与差异族 |
| `atomic` | [atomic.md](atomic.md) | 原子类型/flags/fences；单序政策 C |
| `bitset` | [bitset.md](bitset.md) | bitset 与 hash；hash 4 行 1.0.5 升 A |
| `chrono` | [chrono.md](chrono.md) | 时间/ratio；C++14 UDL C |
| `concurrency` | [concurrency.md](concurrency.md) | thread/mutex/future；allocator-aware A |
| `container` | [container.md](container.md) | 序列/关联/适配器；0~8 元定长 B |
| `cstddef` | [cstddef.md](cstddef.md) | C++98 转发为主 |
| `cstdint` | [cstdint.md](cstdint.md) | C++98/宿主转发为主 |
| `cxx14` | [cxx14.md](cxx14.md) | 伞头与契约总览 |
| `detail` | [detail.md](detail.md) | 内部实现，全部 D 政策 |
| `error` | [error.md](error.md) | error_code/std 异常转发；error trait 升 A |
| `functional` | [functional.md](functional.md) | 函数对象/bind/ref；定长 B |
| `iterator` | [iterator.md](iterator.md) | 迭代器与 reverse/insert 适配 |
| `memory` | [memory.md](memory.md) | allocator/default_delete/shared_ptr 基础 |
| `move` | [move.md](move.md) | move/forward 扩展载体，D/B 政策 |
| `smart_ptr` | [smart_ptr.md](smart_ptr.md) | shared_ptr/unique_ptr；allocator 边界 |
| `tuple` | [tuple.md](tuple.md) | tuple/pair；allocator/定长展开 |
| `type_traits` | [type_traits.md](type_traits.md) | 内建近似/标准版本分支 |
| `typeindex` | [typeindex.md](typeindex.md) | type_index 转发 |
| `utility` | [utility.md](utility.md) | pair/move/swap/get |
| `variadic` | [variadic.md](variadic.md) | 变参展开载体，D 政策 |
| `version` | [version.md](version.md) | 版本宏，D 政策 |

## 阅读与口径

- 每篇包含：范围/公开头、A/B/C/D 分类表、与 GCC6.4 差异、C++98 inherited vs C++14 delta、契约/测试锚点。
- 1.0.3 分类冻结件：`../api-surface/classification/` 与 `../api-surface/classification-summary.md`；1.0.5 升级口径：`../api-surface/classification-1.0.5.md`；1.0.7 A 复审后口径（A1468 / B1584 / C297 / D652）：`../api-surface/classification-1.0.7.md`。
- C++98 可直接使用清单：`../api-surface/classification-cxx98-baseline.md`。
- 逐条契约：`../../test-contract/README.md`。
