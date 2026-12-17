# ConcurrentQueue × cxx14 移植 —— 最小复现（缺陷/缺口）与状态（1.1.0 快照）

- **适用版本**：`cxx14_on_cxx98` **1.1.0**
- **快照日期**：**2026-12-17**
- **项目**：moodycamel::ConcurrentQueue v1.0.5（上游 pin `9afb99746f0f5fc94ac8aef737053ae0481ba8d1`）
- **结果**：6 条中 **3 条已修复（R01/R04/R05，rc=0）**，3 条仍为设计边界（R02/R03/R06，rc=1）

复现均在 `<repo>/include` 下用 `g++ -std=c++11 -I<repo>/include -fsyntax-only` 验证；每条都是**单一 API 的最小 TU**，不依赖队列代码。

分类（**本地口径**，与共享分类的映射见 §3）：
- **A（本地）**：本仓按设计不提供（语义替代存在、代价已量化）
- **B（本地）**：本仓缺公开面（可补，CQ 侧先用宿主 std 补齐）
- **C（本地）**：本仓实现缺口/与 C++11 语义不等价（移植被迫绕行）

| 编号 | 类别（本地/共享） | 结论一句话 | 当前状态 |
|---|---|---|---|
| R01 | C / A4（A 类缺陷） | `cxx14::is_move_constructible` 曾与 `is_copy_constructible` 同值，move-only 类型判 false | **已修复**（C++11+ 档；rc=0） |
| R02 | C / B2（B 类边界） | cxx14 tag 移动模型要求类型实现 tag 构造，泛型容器无法移动未 opt-in 类型 | **仍存在**（rc=1） |
| R03 | A / B12（B 类边界） | cxx14 atomic 单一 seq_cst：无 memory_order/弱序族/fence API | **仍存在**（rc=1，设计边界） |
| R04 | B / B13（B 类边界） | 定宽整型曾在 `cxx14::detail`（非公开），`uint32_t`/`max_align_t` 无公开路径 | **已修复**（公开头；CQ 已迁移，rc=0） |
| R05 | C / A1（A 类缺陷） | `cxx14::is_rvalue_reference` 曾恒 false（C++98 语言边界） | **已修复**（C++11+ 档；rc=0） |
| R06 | B / B14（B 类边界） | `cxx14::move` 不接受临时量/字面量（无完美转发） | **仍存在**（rc=1） |

## 1. 编译输出（当前）

R02：`error: no matching function for call to 'User::User(cxx14::detail::minimal::enable_if<true, cxx14::tag<User> >::type)'`

R03：`error: 'memory_order_relaxed' is not a member of 'cxx14'` /
`'atomic_thread_fence' is not a member of 'cxx14'`

R06：`error: no matching function for call to 'move(T)'` /
`note: cannot bind non-const lvalue reference of type 'T&' to an rvalue of type 'T'`

R01/R04/R05：编译通过（rc=0）；对应运行时探针输出如下。

## 2. 当前探针

```txt
cxx14::is_move_constructible<MoveOnly>             = 1   (std=1)
cxx14::is_move_constructible<std::unique_ptr<int>> = 1   (std=1)
cxx14::is_constructible<MoveOnly, MoveOnly&&>      = 1
cxx14::is_rvalue_reference<int&&>                  = 1
cxx14::is_reference<int&&>                         = 1
cxx14::remove_reference<int&&>::type == int        = 1
R04：cxx14::uint32_t / cxx14::int64_t / cxx14::size_t / cxx14::max_align_t 均为公开面
```

验证命令：`g++ -std=c++11 -I<repo>/include cq_probe.cpp -o cq_probe && ./cq_probe`。

## 3. 与共享分类的映射

本目录/`../PORTING.md` §8 使用**本地 A/B/C 分类**（A=按设计不提供、B=缺公开面、C=实现缺口）；共享分类（A=真实缺陷、B=设计边界、C=缺口）见 `example/移植报告.md` §5.1。
逐条映射：`R01→A4（已修复）`、`R02→B2`、`R03→B12`、`R04→B13（已修复）`、`R05→A1（已修复）`、`R06→B14`。

## 4. 移植侧绕行（不改本库）

- R01 → 原用 `cxx14::is_constructible<T, T&&>` 判定语言层移动（compat 头）；保留该等价写法（与 `is_move_constructible` 修复档语义一致，无回归）。
- R02 → 元素搬运按 `move_traits<T>::steal_from`（tag 优先）分派；对未 opt-in 的类型用 C++11 语言层右值转换落地（仍必要）。
- R03 → 删除 288 个 order 实参；9 处栅栏改用公开契约 `cxx14::atomic_contract::atomic_ref_fence_acq_rel()`（仍必要）。
- R04 → **已迁移**：`<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` 取代宿主整组（119 站点；`max_align_t` 2 处 B 类例外保留宿主）。
- R05 → 4 处 `MOODYCAMEL_NOEXCEPT_*` 宏调用已改 `portstd::ctor_nothrow`/`move_assign_nothrow`；行为等价，保留。
- R06 → 完美转发位置改写为定长 `const&` 实参 + `cxx14::tag<T>` 意图（仍必要）。

> 完整验证结果见 `../PORTING.md` §3–§6/§8/§11；日志在仓库外 `/home/wpx/桌面/tmp/cxx14-110-reports-run/logs/`。
