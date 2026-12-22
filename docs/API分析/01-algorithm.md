# algorithm —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/algorithm/`（聚合头 `algorithm.hpp`、`numeric.hpp`） |
| 标准头 | `<algorithm>`、`<numeric>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [algorithm.md](../test-contract/algorithm.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- **C++11 新增算法**：条件判定 `all_of` `any_of` `none_of` `is_partitioned` `is_sorted` `is_sorted_until` `is_permutation`；复制/移动 `copy_if` `copy_n` `move` `move_backward` `partition_copy`；查找 `find_if_not` `partition_point`；最值 `minmax` `minmax_element`；随机 `shuffle`；数值 `iota`（`<numeric>`）。其中 `move`/`move_backward` 与 `shuffle(first,last,gen)` 属 B 边界（tag 载体/引擎接口载体），见 §2。
- **C++14 重载**：`equal`、`mismatch` 的四迭代器重载（第二区间自带结尾）。
- **废弃/移除（D）**：`random_shuffle`（C++14 废弃、C++17 移除）不提供。
- **不提供（C）**：`shuffle(first,last)` 无引擎版（#47）；C++17 算法 `clamp`/`sample`/`for_each_n`/`reduce`/`gcd`/`lcm`/`search` searcher 重载（#93–#98）；`min/max/minmax(initializer_list)`（#99，C++98 无花括号实参语法）；`constexpr` 求值承诺不在 A 类定义内（文档登记，不占契约行）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| C++11 条件判定/复制/查找/最值/`iota` 算法 | **A** | 纯算法，逐行移植；迭代器与谓词语义与 C++14 一致 |
| `move` / `move_backward`（算法版） | **B** | 元素按 `cxx14::tag<T>` 载体移动；调用点/容器需配合 tag 消费 |
| `shuffle(first,last,gen)` | **B** | 引擎接口为 C++98 载体 `gen(n)` 返回 `[0,n)`，非标准 URBG；确定性引擎可复现置换 |
| C++14 `equal` / `mismatch` 四迭代器重载 | **A** | 朴素实现，行为与标准一致 |
| `random_shuffle` | **D** | 不提供（C++14 已废弃）；需随机打乱用 `shuffle` + 随机引擎 |
| `shuffle(first,last)` 无引擎版、C++17 算法（`clamp`/`sample`/`for_each_n`/`reduce`/`gcd`/`lcm`/searcher）、`initializer_list` 重载 | **C** | 无引擎/标准要求/语法不可表达/超出 C++14 目标 → 不提供，负向锁定 |

## 3 实现要点

- **复用**：C++98 的 44 个算法、迭代器基座（tags、`iterator_traits`、插入/流迭代器、`distance`/`advance`）。
- **必须自研**：C++11 新增算法本体与 C++14 四迭代器重载；`move` 系列走 `tag<T>`。
- 谓词/比较器按值传递（C++98 调用点），异常与复杂度保持标准要求。

## 4 已知边界与校验

- 契约覆盖：`algorithm.md` 共 102 行（A 90 / B 3 / C 8 / D 1），逐条标记 A/B/C/D 与测试证据；单测 `tests/unit/algorithm/` 22 个主 TU + 1 个辅助 TU / 266 TEST；`tests/cxx14/algorithm/` 4 TU / 28 TEST；负向 15 条；集成见 `tests/integration/`。1.1.8 标准属性/对齐/TLS 复核（P0：over-aligned 临时缓冲按 `alignof(T)` 对齐）报告见 `docs/验证/1.1.8/algorithm.md`。
- `random_shuffle` 为 D 类，负向用例锁定“不提供”；C++17 名字由伞头负向用例锁定不导出。
- 已知平台边界：无（算法本身不依赖平台）；移动语义限制继承 `move` 模块。
