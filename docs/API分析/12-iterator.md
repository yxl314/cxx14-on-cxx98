# iterator —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/iterator/`（聚合头 `iterator.hpp`） |
| 标准头 | `<iterator>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [iterator.md](../test-contract/iterator.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- C++11 新增工具：`next`/`prev`、非成员 `begin`/`end`、`move_iterator`/`make_move_iterator`。
- C++14 新增工具：`cbegin`/`cend`/`rbegin`/`rend`/`crbegin`/`crend`、`make_reverse_iterator`（#17，DR2285）。
- 变更：`iterator_traits` 按 C++14（DR2408）要求 SFINAE 友好；本库用结构转发等价实现（C++98 无 alias template）。
- C++17 废弃：`std::iterator` 基类（C++20 移除；D 类不提供，负向锁定）。
- **不提供（C）**：C++17 的 `size`/`empty`/`data` 迭代器辅助；`initializer_list` 相关重载（C++98 无语法）。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| `next`/`prev`/`begin`/`end`/`cbegin`/`cend`/`rbegin`/`rend`/`crbegin`/`crend`/`make_reverse_iterator` | **A** | 平凡新增，直接实现 |
| `move_iterator`/`make_move_iterator` | **B** | 依赖 `tag<T>` 移动载体；`operator*` 返回 tag 形态 |
| `iterator_traits` 规范化（DR2408） | **A（B：诊断差异）** | 严格按 GCC 6.4 的 `_Tp*`/`const _Tp*` 偏特化 + 结构转发；C++98 下 SFINAE 诊断差异属已知实现边界 |
| B9：成员-only range 的 `begin/end` 兜底 | **B** | 通过 `iterator_detail` 选择器 + `CXX14_TYPEOF` 实现成员检测兜底；非 range 仍是 SFINAE 失败（不是硬错误） |
| B6：公开归一入口 `iterator_category_t`/`normalize_iterator_tag` | **A（公开扩展）** | 消费方可替代手写归一；宿主派生 iterator tag 原样返回为 B 边界 |
| `std::iterator` 基类 | **D** | 不提供（C++17 废弃 / C++20 移除） |

## 3 实现要点

- **必须自研**：C++11 迭代器工具、`move_iterator`、成员-only range 兜底选择器；`iterator_traits` 结构转发。
- **复用**：C++98 的 tags、`reverse_iterator`、插入/流迭代器、`distance`/`advance`。
- B9 兜底只在「成员 `begin/end` 存在但非 range 形态」时生效；非 range 类型必须保持替换失败，避免泛化重载污染。
- B6 公开 `normalize_iterator_tag`/`iterator_category_t`/`normalize_iterator_category`，供消费方归一宿主派生 tag。

## 4 已知边界与校验

- 契约：`iterator.md` 共 40 行（A 34 / B 3 / C 2 / D 1）；单测 `tests/unit/iterator/` 15 TU / 80 TEST；`tests/cxx14/iterator/` 6 TU / 21 TEST；回归 2 TU；负向 13 条；1.1.8 对齐/TLS/标准属性复核报告 `docs/验证/1.1.8/iterator.md`（P0=0；新增 1 TU / 7 TEST 与 2 条 C++14 负向）；回归 `hunt_ex_b9_b6_test.cpp`。
- 已知边界：宿主派生 iterator tag 原样返回（B 类）；C++98 无 `iterator_traits` 的 SFINAE 诊断一致性（B 类）；`std::iterator` 基类 D 类。
- 迭代器与算法合计契约行：40 + 102 = 142 行（逐条 A/B/C/D 见各自契约）；历史“差分新增 38 / 变更 1”为早期差分清单口径，已被契约行计数取代。
