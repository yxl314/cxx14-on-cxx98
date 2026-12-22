# container —— API 差分与模拟

| 项 | 内容 |
|---|---|
| 模块 | `include/cxx14/container/`（聚合头 `container.hpp`；含 `array/vector/deque/list/forward_list/map/set/unordered_*` 等） |
| 标准头 | `<array>` `<vector>` `<deque>` `<list>` `<forward_list>` `<map>` `<set>` `<unordered_map>` `<unordered_set>` 及适配器 `<stack>` `<queue>` |
| 差分口径 | C++11 计入 C++14；C++17 及以后排除 |
| 判定档位 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 废弃（不模拟） |
| 契约 | [container-sequences.md](../test-contract/container-sequences.md) · [container-associative.md](../test-contract/container-associative.md) |
| 来源 | 原五域文档中的本模块部分（已按模块拆分、校正） |

## 1 差分（C++14 相对 C++98）

- **C++11 新增容器**：`array`、`forward_list`、四个 `unordered_*`（含 bucket 接口、`hash_function`/`key_eq`/`load_factor`/`rehash`/`reserve`/`emplace*`）。
- **现有序列/关联容器新增成员**：`emplace`/`emplace_back`/`emplace_front`/`emplace_hint`/`emplace_after`、`cbegin/cend/crbegin/crend`、`shrink_to_fit`、`data`、右值 `push_back/push_front/push`；C++14 关联容器透明比较器查找重载（`count/find/equal_range/lower_bound/upper_bound` 与 `insert` 模板重载）。
- **适配器**：`stack`/`queue` 的 `emplace`/`swap`/右值 `push`/`uses_allocator`（`bitset` 已独立成模块，见 `03-bitset.md`）。
- **既有容器新增/变更成员**：序列容器的 `assign/insert/erase/resize/clear` 等右值与列表重载、关联容器 `erase/insert`；C++14 透明比较器与 `constexpr` 变化（逐条契约行见 `container-sequences.md` / `container-associative.md`）。
- **不提供（C）**：`initializer_list` 构造/插入重载（C++98 无语法）、C++17 非成员 `size/empty/data`、标准本身未提供的反向接口与 C++17/C++20 越界项（如 `list` 下标、`deque::reserve`、`try_emplace`、`contains` 等，逐条见两契约 C/D 行）；容器/算法的 `constexpr` 求值不在 A 类定义内。

## 2 模拟判定与边界

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| 新增容器 `array`/`forward_list`/四个 `unordered_*` | **A** | 自研容器（C++98 容器无法注入 emplace/移动语义） |
| `cbegin/cend/crbegin/crend`/`data`/`shrink_to_fit` 等平凡成员 | **A** | 直接实现，运行时一致 |
| `emplace` 族 | **B** | 变参转 `variadic::construct`，**最多 8 个实参**；**B8 已修复**：各 `emplace*` 入口的非 const 左值实参按非 const 引用转发（见 `container-sequences.md` #40/#43/#52/#63/#78/#102 与 `container-associative.md` 对应行），元素绑定原对象；残余边界 = 0~8 元上限、实参混入临时量时整组退回 `const&` 档 |
| 右值重载（`push_back(T&&)` 等） | **B** | 用 `cxx14::tag<T>` 载体，调用点须写 `cxx14::move(x)`；不伪造 `T&&` |
| 关联容器 C++14 透明查找重载 | **B** | 需 `is_transparent` SFINAE 检测；老编译器上按能力分档 |
| 适配器 `emplace`/`swap`/右值 `push` | **B** | 复用底层容器 + `tag` 转发 |
| `initializer_list` 重载、`constexpr`、C++17 非成员访问 | **C** | 语法/编译期语义不可诚实模拟 |
| 标准未提供的反向/边界接口（`list`/`deque`/`forward_list` 越界成员、`const_iterator`→`iterator`、`set::operator[]`、`priority_queue` 比较、无序容器异构查找等） | **C** | 按标准不提供/负向锁定（逐条见 `container-sequences.md` / `container-associative.md` C 行） |

## 3 实现要点

- **容器必须自研**：`emplace`/移动无法注入 C++98 容器；底层节点/桶实现与 libstdc++ C++14 语义对齐但不依赖 `<bits/*>`。
- **必须复用**：C++98 算法、迭代器基座（tags、`iterator_traits`、`reverse_iterator`、插入/流迭代器、`distance`/`advance`）、`variadic`/`move`/`memory` 基座、异常基类（`bitset` 独立成模块，见 `03-bitset.md`）。
- 变参一律走 `variadic::construct`（0~8 元）；移动一律走 `cxx14::tag<T>`。
- 关联容器透明比较器用成员模板 SFINAE；适配器 `uses_allocator` 特化按标准。

## 4 已知边界与校验

- 契约：`container-sequences.md` 134 行（A 104 / B 23 / C 7 / D 0）+ `container-associative.md` 41 行（A 30 / B 3 / C 4 / D 4），合计 175 行；单测 `tests/unit/container/` 36 TU / 405 TEST；`tests/cxx14/container/` 4 TU / 26 TEST；负向 46 条；回归 `tests/regression/container/`；1.1.8 复核报告 `docs/验证/1.1.8/container.md`（P0=0；1.1.8 增 B 行：序列 #130–#134、关联 #40–#41；新增 C++14 负向：序列 #16–#18、关联 #12）。
- 逐条 A/B/C/D 判定见契约；历史“新增 295 / 变更 27”为早期差分清单口径，已被契约行计数取代。
- 已知边界：B8 残余（0~8 元、临时量回退 `const&`）、`pair` 的 tag 移动构造不提供（见 utility 文档）、透明比较器依赖编译器成员模板特化能力。
