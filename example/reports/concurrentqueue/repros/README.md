# ConcurrentQueue × cxx14 移植 —— 最小复现（库缺陷/缺口）与当前状态（1.1.0 预发布快照）

> **快照元数据**
> - **适用版本**：`cxx14_on_cxx98` **1.1.0 预发布**
> - **库代码基线**：**`5c2cfafe`**（HEAD `2430298d` 清理提交；`include/` 树一致；`version.hpp` 常量仍 1.0.8 未 bump）
> - **快照日期**：**2026-12-17**
> - **证据基线**：本快照在 `5c2cfafe` 上重跑 6 个最小复现（g++ c++11 `-fsyntax-only`，状态与 port-v5 一致）+ 本快照完整 4 组合/45×45×4/TSan/`-m32` 重跑；历史 port-v5（`9b062289`，2026-12-11）三轮复验记录见 `../PORTING.md` §1/§8 与 `../logs/`。

复现均在 `<repo>/include` 下用 `g++ -std=c++11 -I<repo>/include -fsyntax-only` 验证；每条都是**单一 API 的最小 TU**，不依赖队列代码。

**当前状态（1.1.0 快照 `5c2cfafe`，与 port-v5 `9b062289` 一致）**：6 条中 **3 条已由库修复（R01/R04/R05，现在编译通过、rc=0）**，3 条仍为设计边界（R02/R03/R06，仍 rc=1）。历史三轮复验：`fbe61649`（R1–R3 后）/`7fd6b228`（+N1/B6/B9）时 6/6 仍 REPRODUCED；`9b062289`（type-traits builtins A1–A4/B5 + B13 公开头）后 R01/R04/R05 转为 PASS，本快照重跑维持。

分类（**本地口径**，与历史共享文档 `example/移植问题发现.md` 的 A/B/C 定义不同，映射见 §3；该文档已于 1.1.0 快照清理移除，现行跨项目状态见 `example/移植报告.md` §5.1）：
- **A（本地）**：本仓按设计不提供（语义替代存在、代价已量化）
- **B（本地）**：本仓缺公开面（可补，CQ 侧先用宿主 std 补齐）
- **C（本地）**：本仓实现缺口/与 C++11 语义不等价（移植被迫绕行）

| 编号 | 类别（本地/共享） | 结论一句话 | 当前状态（1.1.0 快照重跑） |
|---|---|---|---|
| R01 | C / A4（A 类缺陷） | `cxx14::is_move_constructible` 曾与 `is_copy_constructible` 同值，move-only 类型判 false | **已修复**（C++11+ 档；rc=0） |
| R02 | C / B2（B 类边界） | cxx14 tag 移动模型要求类型实现 tag 构造，泛型容器无法移动未 opt-in 类型 | **仍存在**（rc=1） |
| R03 | A / B12（B 类边界） | cxx14 atomic 单一 seq_cst：无 memory_order/弱序族/fence API | **仍存在**（rc=1，设计边界） |
| R04 | B / B13（B 类边界） | 定宽整型曾在 `cxx14::detail`（非公开），`uint32_t`/`max_align_t` 无公开路径 | **已修复**（公开头；CQ 已迁移，rc=0） |
| R05 | C / A1（A 类缺陷） | `cxx14::is_rvalue_reference` 曾恒 false（C++98 语言边界） | **已修复**（C++11+ 档；rc=0） |
| R06 | B / B14（B 类边界） | `cxx14::move` 不接受临时量/字面量（无完美转发） | **仍存在**（rc=1） |

## 1. 实测编译输出（历史复现原文；R01/R04/R05 曾 REPRODUCED，现已修复）

R01：`error: static assertion failed: EXPECTED move constructible, but cxx14 says false`
（现编译通过：`is_move_constructible<MoveOnly>=1`）

R02：`error: no matching function for call to 'User::User(cxx14::detail::minimal::enable_if<true, cxx14::tag<User> >::type)'`

R03：`error: 'memory_order_relaxed' is not a member of 'cxx14'` /
`'atomic_thread_fence' is not a member of 'cxx14'`

R04：`error: 'uint32_t' is not a member of 'cxx14'; did you mean 'uint64_t'?` /
`'max_align_t' is not a member of 'cxx14'`
（现编译通过：公开头已提供全族定宽类型/`max_align_t`）

R05：`error: static assertion failed: EXPECTED true for int&&, cxx14 says false`
（现编译通过：`is_rvalue_reference<int&&>=1`）

R06：`error: no matching function for call to 'move(T)'` /
`note: cannot bind non-const lvalue reference of type 'T&' to an rvalue of type 'T'`

## 2. 当前探针（1.1.0 快照 `5c2cfafe` 重跑）

```txt
cxx14::is_move_constructible<MoveOnly>             = 1   (std=1)
cxx14::is_move_constructible<std::unique_ptr<int>> = 1   (std=1)
cxx14::is_constructible<MoveOnly, MoveOnly&&>      = 1
cxx14::is_rvalue_reference<int&&>                  = 1
cxx14::is_reference<int&&>                         = 1
cxx14::remove_reference<int&&>::type == int        = 1
R04：cxx14::uint32_t / cxx14::int64_t / cxx14::size_t / cxx14::max_align_t 均为公开面
```

> 本快照重跑命令：`g++ -std=c++11 -I<repo>/include cq_probe.cpp -o cq_probe && ./cq_probe`；输出与 port-v5（`9b062289`）逐值一致。

## 3. 与共享文档的分类映射

本目录/`../PORTING.md` §8 使用**本地 A/B/C 分类**（A=按设计不提供、B=缺公开面、C=实现缺口），
历史共享文档 `example/移植问题发现.md` 使用**共享 A/B/C 分类**（A=真实缺陷、B=设计边界、C=缺口）；该文档已于 1.1.0 快照清理移除，口径并入 `example/移植报告.md` §5.1。
逐条映射：`R01→A4（已修复）`、`R02→B2`、`R03→B12`、`R04→B13（已修复）`、`R05→A1（已修复）`、`R06→B14`。

## 4. 移植侧绕行（不改本库；B13 迁移后状态，1.1.0 快照不变）

- R01 → 原用 `cxx14::is_constructible<T, T&&>` 判定语言层移动（compat 头）；**库修复后仍保留该等价写法**（与 `is_move_constructible` 修复档语义一致，无回归；可后续简化）。
- R02 → 元素搬运按 `move_traits<T>::steal_from`（tag 优先）分派；对未 opt-in 的类型用 C++11 语言层右值转换落地（仍必要）。
- R03 → 删除 288 个 order 实参；9 处栅栏改用公开契约 `cxx14::atomic_contract::atomic_ref_fence_acq_rel()`（仍必要）。
- R04 → **已迁移**：`<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` 取代宿主整组（119 站点；`max_align_t` 2 处 B 类例外保留宿主）。
- R05 → 4 处 `MOODYCAMEL_NOEXCEPT_*` 宏调用已改 `portstd::ctor_nothrow`/`move_assign_nothrow`；库修复后行为等价，保留。
- R06 → 完美转发位置改写为定长 `const&` 实参 + `cxx14::tag<T>` 意图（仍必要）。

> 证据与完整重跑结果见 `../PORTING.md` §3–§6/§8/§11；本快照复跑日志在仓库外 `/home/wpx/桌面/tmp/cxx14-110-reports-run/logs/`。
