# 模拟 02 · STL（容器 / 迭代器 / 算法 / 支撑层）

| 项 | 内容 |
|---|---|
| 域 | STL（容器 / 迭代器 / 算法 / 支撑层） |
| 判定 | A 可模拟 / B 有边界 / C 不可诚实模拟（不提供）/ D 明确不模拟（废弃） |
| 模拟定义 | 提供同名接口且运行时/使用效果与 C++14 一致；不追求编译期一致 |
| 配套 | [差分清单](cxx14差分-02-STL.md) · [兼容说明](../cxx14兼容说明.md) |

## 1 判定汇总

| 子域 | 条目 | A | B | C | D |
|---|---:|---:|---:|---:|---:|
| 容器 | 295 | 210 | 65 | 10 | 10 |
| 迭代器与算法 | 38 | 26 | 8 | 2 | 2 |
| 支撑层 | 86 | 50 | 21 | 10 | 5 |
| **合计** | **419** | **286** | **94** | **22** | **17** |

## 2 容器

| 组 | 判定 | 说明 / 边界 |
|---|---|---|
| 新增容器 `array`/`forward_list`/四个 `unordered_*` | **A** | 自研容器（C++98 容器无法注入 emplace/移动语义） |
| `cbegin`/`cend`/`crbegin`/`crend`/`data`/`shrink_to_fit` | **A** | 平凡新增，直接实现 |
| `emplace` 族 | **B** | 变参转 `variadic::construct`，**最多 8 个实参**；超出需用户显式构造。**B8 已修复**（`fc2e6373`）：emplace/emplace_back/emplace_front/emplace_hint/emplace_after 的**非 const 左值实参按非 const 引用转发**（容器全族 234 入口，元素构造绑定原对象）；残余边界 = 0~8 元定长上限、实参混入临时量时整组退回 `const&` 档 |
| 右值重载（`push_back(T&&)`/`push_front`/`push`/`insert`/`assign`） | **B** | 用 `cxx14::tag<T>` 载体，调用点须写 `cxx14::move(x)` |
| `map`/`set` 的 C++14 透明查找重载 | **B** | 需 `is_transparent` 检测（SFINAE）；要求编译器支持成员模板特化 |
| 平凡新增成员（非 constexpr 版） | **A** | 去掉 `constexpr` 后运行时一致 |
| `bitset::to_ullong`、`hash` 特化 | **A** | 逐位计算/纯哈希，运行时一致 |

## 3 迭代器与算法

| 组 | 判定 | 说明 |
|---|---|---|
| `next`/`prev`/`begin`/`end`/`cbegin`/`cend`/`rbegin`/`rend`/`crbegin`/`crend`/`make_reverse_iterator` | **A** | 平凡新增 |
| `move_iterator`/`make_move_iterator` | **B** | 依赖 `tag` 移动载体；`operator*` 返回 `tag<T>` |
| C++11 算法（`all_of`/`any_of`/`none_of`/`copy_if`/`copy_n`/`find_if_not`/`is_partitioned`/`is_sorted*`/`is_permutation`/`partition_copy`/`partition_point`/`minmax*`/`shuffle`/`iota`） | **A** | 纯算法，可逐行移植 |
| `move`/`move_backward`（算法版） | **B** | 元素按 `tag` 移动 |
| C++14 `equal`/`mismatch` 四迭代器重载 | **A** | 朴素实现 |
| `iterator_traits` 规范化 | **A** | 补齐指针/成员指针特化 |

## 4 支撑层

| 组 | 判定 | 说明 |
|---|---|---|
| `function`/`bind`/`mem_fn`/`reference_wrapper`/`ref`/`cref` | **B** | `bind` 变参上限 0~8；`function` 需类型擦除（自研） |
| `tuple` 族（`make_tuple`/`tie`/`tuple_cat`/`get`/`tuple_size`/`tuple_element` 等；`apply` 不提供） | **B** | 变参上限 0~8 |
| `<utility>`：`move`/`forward`/`declval`/`pair` | **B** | `tag` 移动载体；`pair` 复用 `::std::pair`，但不提供 pair 自身的 tag 移动构造 |
| `<exception>`：`exception_ptr`/`nested_exception` 族 | **A** | 唯一公共壳在 `error/exception.hpp`，全部 ABI 操作经 `exception_ptr_ops<platform_id>` 分派；Itanium 原语层 GNU 路径委托宿主 libstdc++ 的 C++11 exception_ptr ABI 入口（CXXABI_1.3.3，不碰内部布局），libc++abi 用其 `__cxa_*` 引用计数原语；MSVC 原语层走 `detail/platform/abi/msvc.hpp`。`detail/platform/abi/{itanium,msvc}.hpp` 只留原语，不再定义公开类 |
| `<system_error>`：`error_code`/`error_category`/`system_error` | **A** | 纯值类型 |

## 5 不可诚实模拟（C 类：不提供）

| 项 | 理由 |
|---|---|
| `initializer_list` 构造/插入重载 | C++98 无 initializer_list 语法 |
| 容器/算法的 `constexpr` 求值 | 编译期语义无法保证 |
| 非成员 `size`/`empty`/`data` | C++17 特性，超出目标范围 |
| `apply`（tuple） | C++17 名字，GCC 6.4 无 → 不提供 |
| `_t` 别名模板、UDL | 语法层不可能 |

> **`cxx14::invoke` 说明**：C++17 名字，C++14 标准面无该接口；本库为 `function`/`bind`/`mem_fn` 的 INVOKE 语义提供**公开扩展**（`functional/invoke.hpp`，经模块聚合头可达，functional 模块契约 #6~#13 覆盖），不计入 C++14 等价条目（差分口径见 [差分 02 §8](cxx14差分-02-STL.md)）。

## 6 废弃（D 类：不提供）

| 接口 | 废弃 | 移除 |
|---|---|---|
| `std::iterator` 基类 | C++17 | — |
| `random_shuffle` | C++14 | C++17 |
| `rel_ops` | C++20 | — |
| `bind1st` / `bind2nd` | C++11 | C++17 |
| `ptr_fun`/`mem_fun`/`mem_fun_ref`/`not1`/`not2`/`unary_function`/`binary_function` | C++11 | C++17 |
| `uncaught_exception()` | C++17 | C++20 |
| `unexpected`/`unexpected_handler`/`set_unexpected` | C++11 | C++17 |
| `copy_exception` | C++11 | C++17 |

## 7 实现要点

| 序号 | 要点 |
|---:|---|
| 1 | **容器必须自研**（emplace/移动无法注入 C++98 容器） |
| 2 | **必须复用**：44 个 C++98 算法、迭代器基座（tags/`iterator_traits`/`reverse_iterator`/插入与流迭代器/`distance`/`advance`）、`std::bitset` 继承、异常基类 |
| 3 | 变参一律走 `variadic::construct`（0~8 元） |
| 4 | 移动一律走 `cxx14::tag<T>` |

## 8 校验

| 校验项 | 结果 |
|---|---|
| 判定覆盖率 | 419 条目全部有判定 |
| C/D 条目 | C=22、D=17，均有逐项理由 |
| 与差分清单一致 | 子域条目数（295/38/86）与差分清单总览一致 |
| 已知边界 | `<utility> pair` 的 tag 移动构造 / `make_pair` tag 重载不提供（C++98 下 pair 保持值语义，容器域 pair 头不承诺 C++14 移动入口） |
| B8 非 const 左值档 | 容器 `emplace` 族非 const 左值实参按非 const 引用转发（234 入口，`fc2e6373` 已修复）；残余 = 0~8 元上限、实参含临时量时退回 `const&` 档（契约 `container-sequences.md` #40/#43/#63/#78/#102、`container-associative.md` #6/#17） |
