# 差分 02 · STL（容器 / 迭代器 / 算法 / 支撑层）

| 项 | 内容 |
|---|---|
| 域 | STL（容器 / 迭代器 / 算法 / 支撑层） |
| 口径 | C++11 计入 C++14；C++17 及以后排除 |
| 标记 | `C++11`/`C++14` = 引入或改变的标准版本；`D` = 废弃/移除（不模拟） |
| 配套 | [模拟分析](cxx14模拟-02-STL.md) · [兼容说明](../cxx14兼容说明.md) |

## 1 总览

| 子域 | 头数 | 新增 | 变更 |
|---|---:|---:|---:|
| 容器 | 12 | 295 | 27 |
| 迭代器与算法 | 3 | 38 | 1 |
| 支撑层（非五域目标） | 5 | 86 | 2 |
| **合计** | **20** | **419** | **30** |

## 2 容器

### 2.1 C++11 新增容器（C++98 完全没有）

| 头 | 内容 |
|---|---|
| `<array>` | `array`；`get`、`swap`、`tuple_size`、`tuple_element` 特化；成员 `at back begin cbegin cend crbegin crend data empty end fill front max_size rbegin rend size swap` |
| `<forward_list>` | `forward_list` 及全部成员（`before_begin` `cbefore_begin` `emplace_after` `emplace_front` `insert_after` `erase_after` `splice_after` `merge` `sort` `reverse` `unique` `remove*` `resize` `assign` `push_front` `pop_front` …） |
| `<unordered_map>` `<unordered_set>` `<unordered_multimap>` `<unordered_multiset>` | 四容器及其 bucket 接口（`bucket` `bucket_count` `bucket_size` `max_bucket_count`）、`hash_function` `key_eq` `load_factor` `max_load_factor` `rehash` `reserve` `emplace` `emplace_hint` 等 |

### 2.2 现有序列容器新增成员

| 容器 | C++11 新增 |
|---|---|
| `vector` | `emplace` `emplace_back` `cbegin` `cend` `crbegin` `crend` `shrink_to_fit` `data` |
| `deque` | `emplace` `emplace_back` `emplace_front` `cbegin` `cend` `crbegin` `crend` `shrink_to_fit` |
| `list` | `emplace` `emplace_back` `emplace_front` `cbegin` `cend` `crbegin` `crend` |
| 共同 | `push_back`/`push_front`/`push` 的右值重载（C++11）；`assign`/`insert`/`erase`/`resize`/`clear` 的右值与列表重载（见 §6） |

### 2.3 关联容器新增成员

| 容器 | C++11 | C++14 |
|---|---|---|
| `map` `multimap` | `emplace` `emplace_hint` `cbegin` `cend` `crbegin` `crend` | `count` `find` `equal_range` `lower_bound` `upper_bound` 的透明比较器模板重载 |
| `set` `multiset` | `emplace` `emplace_hint` `cbegin` `cend` `crbegin` `crend` | 同上 + `insert` 模板重载 |

### 2.4 容器适配器与 `bitset`

| 头 | 新增 |
|---|---|
| `<stack>` `<queue>` | `emplace`、`swap`、右值 `push`；`uses_allocator` 特化 |
| `<bitset>` | `to_ullong`；`hash` 特化 |

## 3 迭代器 `<iterator>`

| 组 | 接口 |
|---|---|
| 工具 | `next` `prev` `begin` `end` `cbegin` `cend` `rbegin` `rend` `crbegin` `crend` `make_reverse_iterator` |
| 移动迭代器 | `move_iterator`、`make_move_iterator` |
| 变更 | `iterator_traits`：严格按 GCC 6.4 只提供 `_Tp*` / `const _Tp*` 两个偏特化；C++14 的 SFINAE-friendly（DR2408）版本在 C++98 以结构转发等价实现（编译期诊断差异属已知实现边界） |

## 4 算法与数值

### 4.1 `<algorithm>`

| 组 | 接口 |
|---|---|
| 条件判定（C++11） | `all_of` `any_of` `none_of` `is_partitioned` `is_sorted` `is_sorted_until` `is_permutation` |
| 复制/移动（C++11） | `copy_if` `copy_n` `move` `move_backward` `partition_copy` |
| 查找（C++11） | `find_if_not` `partition_point` |
| 最值（C++11） | `minmax` `minmax_element` |
| 随机（C++11） | `shuffle` |
| C++14 重载 | `equal`、`mismatch` 的四迭代器重载 |

### 4.2 `<numeric>`

| 接口 | 标准 |
|---|---|
| `iota` | C++11 |

## 5 支撑层（非五域目标，但五域实现所必需）

| 头 | 新增 | 废弃（D） |
|---|---|---|
| `<utility>` | `move` `forward` `declval` `piecewise_construct`、`pair` 的 `get`/`tuple_size` 支持；`pair` 提供 **tag 转发构造三段形态**（`pair(tag,tag)` / `pair(tag,const&)` / `pair(const&,tag)`），用于 move-only 元素的就地构造（`map::emplace` / `insert(make_pair(k,tag(v)))` / `operator[]` 消费方见证；集成 `dc18fc7`/`976e1ab`） | `rel_ops` |
| `<functional>` | `function` `bind` `mem_fn` `reference_wrapper` `ref/cref` `hash` `bit_and/or/xor`、`invoke`（C++17 名字；本库作为 INVOKE 语义的公开扩展提供，见 §8 范围外） | `bind1st` `bind2nd` `ptr_fun` `mem_fun` `mem_fun_ref` `not1` `not2` `unary_function` `binary_function` |
| `<tuple>` | `tuple` `tuple_size` `tuple_element` `get` `make_tuple` `tie` `forward_as_tuple` `tuple_cat` `ignore`（`apply` 是 C++17 且 GCC 6.4 无，**不提供**） | — |
| `<exception>` | `exception_ptr` `current_exception` `rethrow_exception` `make_exception_ptr` `nested_exception` `throw_with_nested` `rethrow_if_nested`、`exception_ptr` 比较 | `uncaught_exception()` `unexpected` `unexpected_handler` `set_unexpected` |
| `<system_error>` | `error_code` `error_condition` `error_category` `system_error` `system_category` `generic_category`、`errno` 常量、`is_error_code_enum` | — |

## 6 变更清单（30 条）

| 子域 | 变更实体 |
|---|---|
| 容器 | `vector::assign/erase/insert/push_back/resize`；`deque::assign/erase/insert/resize`；`list::assign/erase/insert/merge/push_back/resize/splice`；`map::erase/insert`；`multimap::erase/insert`；`set::insert`；`multiset::erase` |
| 迭代器 | `iterator_traits` |
| 支撑层 | `pair`；`allocator`（见 [智能指针文档](cxx14差分-03-智能指针.md)） |

| 变更来源 | 说明 |
|---|---|
| 右值引用重载 | `push_back(T&&)` 等，C++11 起 |
| `constexpr` | 部分成员变为 constexpr，C++14 |
| 模板化查找 | 透明比较器重载，C++14 |
| `noexcept` 规范 | 异常规范变化 |

## 7 废弃 / 移除（D 类：不模拟）

| 接口 | 头 | 废弃 | 移除 |
|---|---|---|---|
| `std::iterator` 基类 | `<iterator>` | C++17 | — |
| `random_shuffle` | `<algorithm>` | C++14 | C++17 |
| `rel_ops` | `<utility>` | C++20 | — |
| `bind1st` / `bind2nd` | `<functional>` | C++11 | C++17 |
| `ptr_fun` `mem_fun` `mem_fun_ref` `not1` `not2` `unary_function` `binary_function` | `<functional>` | C++11 | C++17 |
| `uncaught_exception()` | `<exception>` | C++17 | C++20 |
| `unexpected` `unexpected_handler` `set_unexpected` | `<exception>` | C++11 | C++17 |
| `copy_exception` | `<exception>` | C++11 | C++17 |

## 8 校验

| 校验项 | 结果 |
|---|---|
| 生成器自检 | 容器/迭代器/算法条目解析正常；C++17（非成员 `size/empty/data`）不出现 |
| 变更条目 | 30 条，已逐条列出 |
| 可回查 | 每条可回溯 `bits/stl_*.h`、`bits/hashtable.h` 等 GCC 6.4 源码 |
| 范围外（说明） | `cxx14::invoke` 是 **C++17 名字**（C++14 标准面无该接口，故不计入本清单的 C++14 等价条目）；本库在 `functional/invoke.hpp` 作为 INVOKE 语义的**公开扩展**提供——它是 `function`/`bind`/`mem_fn` 的实现基础，经 `functional/functional.hpp`（模块聚合头）可达，由 functional 模块契约 #6~#13 与单测/双标准差分覆盖（不是 detail 私有名） |
| GCC 源忠实项 | `vector<bool>::data()` 非标准成员是 GCC 源忠实保留的 debug 内部桩，不删 |
