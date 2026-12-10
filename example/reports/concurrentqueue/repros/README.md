# ConcurrentQueue × cxx14 移植 —— 最小复现（库缺陷/缺口）

复现均在 `<worktree>/include` 下用 `g++ -std=c++11 -I<worktree>/include -fsyntax-only` 验证；
每条都是**单一 API 的最小 TU**，不依赖队列代码。分类：
- **A**：本仓按设计不提供（语义替代存在、代价已量化）
- **B**：本仓缺公开面（可补，CQ 侧先用宿主 std 补齐）
- **C**：本仓实现缺口/与 C++11 语义不等价（移植被迫绕行）

| 编号 | 类别 | 结论一句话 |
|---|---|---|
| R01 | C | `cxx14::is_move_constructible` 与 `is_copy_constructible` 同值，move-only 类型判 false |
| R02 | C | cxx14 tag 移动模型要求类型实现 tag 构造，泛型容器无法移动未 opt-in 类型 |
| R03 | A | cxx14 atomic 单一 seq_cst：无 memory_order/弱序族/fence API |
| R04 | B | 定宽整型在 `cxx14::detail`（非公开），`uint32_t`/`max_align_t` 无公开路径 |
| R05 | C | `cxx14::is_rvalue_reference` 恒 false（C++98 语言边界） |
| R06 | B | `cxx14::move` 不接受临时量/字面量（无完美转发） |

## 实测编译输出（原文）

R01：`error: static assertion failed: EXPECTED move constructible, but cxx14 says false`

R02：`error: no matching function for call to 'User::User(cxx14::detail::minimal::enable_if<true, cxx14::tag<User> >::type)'`

R03：`error: 'memory_order_relaxed' is not a member of 'cxx14'` /
`'atomic_thread_fence' is not a member of 'cxx14'`

R04：`error: 'uint32_t' is not a member of 'cxx14'; did you mean 'uint64_t'?` /
`'max_align_t' is not a member of 'cxx14'`

R05：`error: static assertion failed: EXPECTED true for int&&, cxx14 says false`

R06：`error: no matching function for call to 'move(T)'` /
`note: cannot bind non-const lvalue reference of type 'T&' to an rvalue of type 'T'`

## 移植侧绕行（不改本库）

- R01 → 用 `cxx14::is_constructible<T, T&&>` 判定语言层移动能力（compat 头）。
- R02 → 元素搬运按 `move_traits<T>::steal_from`（tag 优先）分派；对未 opt-in 的
  类型用 C++11 语言层右值转换落地（CQ 测试断言 `moved` 标志，必须真移动）。
- R03 → 删除 288 个 order 实参；9 处栅栏改用公开契约
  `cxx14::atomic_contract::atomic_ref_fence_acq_rel()`。
- R04 → `cstdint/cstddef` 整组保留宿主 std（同一设施不混用），报告列明。
- R05 → 4 处 `MOODYCAMEL_NOEXCEPT_*` 宏调用改为 `portstd::ctor_nothrow` /
  `move_assign_nothrow`（按元素实际能力分派）。
- R06 → 完美转发位置改写为定长 `const&` 实参 + `cxx14::tag<T>` 意图；
  批量/单向入队避免 `std::forward`。
