# 1.1.5 `utility` 模块审查报告：noexcept / throw / 异常规范

| 项 | 内容 |
|---|---|
| 版本 / 主题 | cxx14 1.1.5 / noexcept、`throw()`、异常规范 |
| 模块 | `utility`（`include/cxx14/utility/utility.hpp` 308 行、`index_sequence.hpp`；`pair` 实体位于 `include/cxx14/detail/container/pair.hpp`，共享归属 utility——本模块审查其异常规范但不改该文件） |
| 集成状态 | 分支 `ver115/integration` @ `a947fd5f5`（1.1.5 审计基线 `84acc17ae`；修复与测试已合入集成） |
| 参考真值 | GCC 6.4 `<utility>`、`bits/stl_pair.h`、`bits/move.h`；C++14 标准 [utility]、[pairs]、[pair.astuple]、[forward]、[move] 等 |
| 审计口径 | `docs/接口属性审查范围.md` §0–§9；P0/P1/B/C/P2 分级与四轨对拍 |
| 探针 | `/home/honor/桌面/tmp/cxx14-115-probes/utility/`（`noexcept_matrix.cpp`、`base_head/`、`matrix_old.out`、`matrix_new.out`、`pw_trait.cpp`、`ptr_probe.cpp`、`logs/`） |
| 验证 | 全量集成 ctest g++ 13.3 / clang++ 18.1 各 `374/374`；本模块标签 **17/17**；负向 12/12；严格档 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` |

## 0. 结论摘要

| 级别 | 数量 | 处置 |
|---|---|---|
| P0 | 4 类 / 22 处 / 1 文件 | 已修：`utility.hpp` 22 处补 `CXX14_DETAIL_NOEXCEPT`（`piecewise_construct_t()` 1、`__pair_get` 6、C++98 右值载体辅助 6、公开 `get` 9）；C++98 展开为 `throw()` |
| P1 | 0 | — |
| P2 | 6 项（2 项已闭环，2 项已做/无需新增，2 项登记后续） | 新增专项测试 2 个 C++14 TU + 1 个 C++98 TU；`signed char,200` 负向用例/契约/注释收口；契约 row 41 措辞、README 列表登记（§7） |
| B（边界登记） | 7 组 | 条件 `noexcept`（`pair::swap`/移动/赋值）、tag 载体 trait 模型、`pair` 共享边界、`forward` 能力边界等（§5） |
| C（既有平台前提） | 1 项，已收口 | 负向 `make_integer_sequence_out_of_range.cpp` 由 `char,200` 改 `signed char,200`，跨平台一致；负向 12/12（§6） |
| 表达对角拍 | 46 行；审计前 **41 DIFF** → 修复后 **8 DIFF** → 集成复测 **6 DIFF** | 残余 6 行全部为 B-1（`pair` swap 2 行）/B-2（`pair` trait 4 行）；其余 40 行 `cxx14 == std` |
| trait 对拍 | `piecewise_construct_t` `is_nothrow_default_constructible` **0 → 1**（g++/clang++，C++98 与 C++14 一致） | `is_constructible<..., int>` 仍 0/0；`pair<int,long>` 6 项条件 trait 差异归 B-1/B-2（§2.3） |
| 测试 | unit `utility_noexcept_test.cpp` 211 行 / 7 TEST / 35 EXPECT；cxx14 2 TU（`utility_cxx14_noexcept_test.cpp` 311 行 / 6 TEST / 34 `static_assert` / 41 EXPECT；`utility_cxx14_trait_parity_test.cpp` 161 行 / 1 TEST / 26 `static_assert` / 20 EXPECT）；负向 12 条 | 本模块 ctest 17/17；负向 12/12（g++/clang++） |

- **`throw()` 体内可抛操作逐处核对**：22 处均为纯引用绑定/字段访问/载体转调；唯一非平凡步骤是 `__move_get` 的 `tag<T>(T&)` 载体构造（仅取址 + 指针准入，不调用用户 `T` 的拷贝/移动/析构/分配器；且 `move.hpp` 已为 `tag(T&)` 等载体链补 `CXX14_DETAIL_NOEXCEPT`，§4/§8）。
- **共享边界**：按 lead 指示未改 `pair.hpp`；对照 GCC 6.4 `bits/stl_pair.h`，`pair` 实体**没有任何无条件 `noexcept` 站点**（`piecewise_construct_t` 定义在 `<utility>` 段，已修），故 `pair.hpp` 在本属性族无 P0，仅 B（§8.3）。
- **测试面最终口径**：本模块测试零平台/编译器宏、零能力分档、零 `#if`（除 include guard）、零跳过/放宽；std 对拍统一在 `tests/cxx14/utility/`（`-std=c++14`）；C++98 测试只做本库契约直接断言（断言行不含 `std::`，`std::` 仅作输入数据/类型别名）；标准强制项严格对拍/直接断言，标准未规定/条件项登记 B（§5、§7）。

## 1. 审计口径

沿用 `接口属性审查范围.md` §0–§9：

- **A / P0（必修）**：GCC 6.4 为无条件 `noexcept`（`_GLIBCXX_NOEXCEPT`/裸 `noexcept`/`= default` 且成员不抛）而本库缺失；或 `throw()` 函数体内存在可抛操作（用户 `T` 的拷贝/移动/构造/析构/赋值、分配器、谓词/比较器/hash、用户 `swap`）；或 `is_nothrow_*` 声称不抛而操作实际可抛。
- **B（登记不改）**：C++98 无法表达的条件 `noexcept`（`NOEXCEPT_IF`/`noexcept(expr)`）→ 省略不写，**禁止为对拍写成无条件 `throw()`**；tag 载体模型下 trait 与 std 的口径差；跨模块/共享边界。
- **P2**：补测试、契约/文档同步。
- **C**：既有平台前提/客观未验证（登记证据与建议，不冒充另两类），见 §6。
- **四轨对拍**：① `noexcept(表达式)` 对拍（46 行）；② trait/构造/赋值对拍；③ 无条件站点逐 API 对照 GCC 6.4 头文件；④ 运行期传播（不 terminate、不吞异常、不触用户元素）。
- **真实性**：矩阵行按表达式形态逐行记录；B 不写成 A；不删/弱化既有断言；不改变既有 API 语义，只在函数声明追加 `CXX14_DETAIL_NOEXCEPT`（无函数体改动）。

## 2. 审计矩阵

### 2.1 无条件 `noexcept` 站点对照（GCC 6.4 → 本库，当前行号）

| # | API / 站点 | GCC 6.4 依据 | 修复前 | 当前（`CXX14_DETAIL_NOEXCEPT`） | 判定 |
|---|---|---|---|---|---|
| 1 | `piecewise_construct_t()` | `bits/stl_pair.h:76` `explicit piecewise_construct_t() = default`（空类，不抛） | 未标 | 1 处（`utility.hpp:65`） | **P0-4 已修** |
| 2 | `__pair_get<0/1>::__get` / `__const_get` / `__move_get` | `<utility>:167/172/177/186/191/196` 无条件 `noexcept` | 未标 | 6 处（`101/108/114/127/134/140`） | **P0-2 已修** |
| 3 | 公开 `get<0/1>(pair&)`、`get<0/1>(const pair&)`、`get<0/1>(const tag<pair>&)` + 按类型 `get<int/long>(pair& / const pair& / const tag<pair>&)` | `<utility>:202/207/212`（索引）+ `221/226/231/236/241/246`（按类型）无条件 `noexcept` | 未标 | 9 处（`215/223/231/251/258/265/272/282/291`） | **P0-1 已修** |
| 4 | C++98 右值载体辅助 `__pair_rvalue_get<0/1>`（`false_type`/`true_type` 4 处）、`__pair_bytype_rvalue_get_first/second`（4 处） | 无 GCC 同名实体；对应 GCC 6.4 `get(pair&&)` 3 个重载与按类型 `get<T>(pair&&)` 的无条件 `noexcept` 语义 | 未标 | 6 处（`167/175/183/190/197/204`） | **P0-3 已修** |
| 5 | `pair::swap`、自由 `swap(pair&,pair&)` | `bits/stl_pair.h:415-417`、`476`：`noexcept(__is_nothrow_swappable<...>::value)` **条件** | 无 | 保持（条件不可表达） | B-1 |
| 6 | `pair` move 赋值 | `bits/stl_pair.h:384` 条件 `noexcept` | 无 | 保持 | B-1 |
| 7 | `pair` 构造/拷贝/移动/赋值/比较/`make_pair` | `stl_pair.h:288-289` `= default`（隐性条件，随元素）；`pair()` 227 无 `noexcept`；比较、`make_pair` 无 `noexcept` | 未标 | 保持 | B-1/B-2 |
| 8 | `forward` / `move` / `move_if_noexcept` / `tag<T>` 构造 | `bits/move.h:47/76/87/101/121/135` 无条件 `noexcept` | `move.hpp` 0 处 | **已由集成迁移闭合**：`move.hpp` 28 处 `CXX14_DETAIL_NOEXCEPT`（`tag` 载体 `441/459/469`、`move` `726/747/756/764/776/782/796/812/825`、`move_if_noexcept` `876`、`fwd`/`forward` `898–928`） | 跨模块 X-1（已关闭） |
| 9 | `addressof` | `bits/move.h:135` 无条件 `noexcept` | 已有 | 已有（`detail/platform/support/addressof.hpp`） | A（一致） |
| 10 | `exchange`、`make_pair`、关系运算符、`index_sequence`/`integer_sequence::size()` | GCC 6.4 均无 `noexcept` | 无 | 无 | A（一致） |
| 11 | `get<T>(const tag<pair>&)`（按类型 tag 载体） | 无 GCC 直接对应（C++14 按类型 `get<T>(pair&&)` 的 C++98 载体） | 未标 | 2 处（`282/291`） | **P0-1 已修** |

说明：`get` 共 9 个声明——索引 3 个（`P&`、`const P&`、`const tag<P>&`）+ 按类型 6 个（`int` 的 `P&`/`const P&`/`const tag<P>&` + `long` 同形）；`utility.hpp` 全文 `CXX14_DETAIL_NOEXCEPT` 代码 22 处。GCC 6.4 `__pair_get` 的 `__move_get` 返回 `T&&`（纯引用）；本库 C++98 载体返回 `tag<T>` 值（§4）。

### 2.2 表达对角拍（46 行；审计前 41 DIFF → 修复后 8 DIFF → 集成 6 DIFF）

对拍文件：`noexcept_matrix.cpp`，`-std=c++14`；基线头（`base_head/include`，`84acc17ae` 快照）→ `matrix_old.out` **41 DIFF**；修复后（功能分支 `ver115/utility`）→ `matrix_new.out` **8 DIFF**。修复掉的 33 行即 §2.1 的 #1–#4、#11 及 `get` 右值/按类型覆盖行。

残余 8 行（`matrix_new.out`，审计时）与集成后归属：

```
  DIFF swap(pair&,pair&) free                               cxx14=0 std=1
  DIFF pair<int,long>::swap member                          cxx14=0 std=1
  DIFF move(pair&)                                          cxx14=0 std=1   ← X-1 集成后闭合
  DIFF forward(tag<pair>)                                   cxx14=0 std=1   ← X-1 集成后闭合
  DIFF is_nothrow_copy_constructible<pair<int,long>>        cxx14=0 std=1
  DIFF is_nothrow_move_constructible<pair<int,long>>        cxx14=0 std=1
  DIFF is_nothrow_move_assignable<pair<int,long>>           cxx14=0 std=1
  DIFF is_nothrow_constructible<pair<int,long>,tag<pair<int,long>>> cxx14=0 std=1
TOTAL=46 DIFF=8   （审计时）
```

- 行 1–2：GCC 6.4 条件 `noexcept`（`stl_pair.h:416/476`）→ **B-1**（省略不写，禁止无条件 `throw()`）。
- 行 3–4：`move`/`forward` 属 `move` 模块；集成 `move.hpp` 补齐 `CXX14_DETAIL_NOEXCEPT` 后两行与 std 一致（**X-1 关闭**）。**集成复测**：`g++ -std=c++14 -I include noexcept_matrix.cpp` → `grep -c DIFF` = **6**（仅行 1–2、5–8）。
- 行 5–8：`pair` 的 copy/move 构造与 move 赋值、`tag` 载体移动构造为隐性条件或 tag 模型；C++98 无法表达条件 `noexcept` 且 `is_nothrow_move_constructible<T>` 在 C++14 档按 `T(T&&)` 判定而 tag 载体以 `tag<T>` 搬移 → **B-1/B-2**。

其余 40 行修复/集成后 `cxx14 == std`（全为 1 或全为 0），无 `cxx14=true` 假阳性。

### 2.3 trait 与构造/赋值对拍

`piecewise_construct_t`（`pw_trait.cpp`，四档）：

| 项 | g++ C++98 基线 → 修复 | clang++ C++98 基线 → 修复 | g++ C++14 修复 |
|---|---|---|---|
| `is_default_constructible` | 1 → 1 | 1 → 1 | 1 |
| `is_nothrow_default_constructible` | **0 → 1** | **0 → 1** | **1** |
| `is_constructible<..., int>` | 0 → 0 | 0 → 0 | 0 |
| `is_nothrow_constructible<..., int>` | 0 → 0 | 0 → 0 | 0 |

`pair<int,long>` trait 对照 std（C++14 档）：

| trait | cxx14 | std | 判定 |
|---|---|---|---|
| `is_nothrow_default_constructible` | 0 | 0 | 一致（`pair()` 用户提供、GCC 无 `noexcept`） |
| `is_nothrow_copy_constructible` | 0 | 1 | B-1（隐性条件，C++98 不可表达） |
| `is_nothrow_move_constructible` | 0 | 1 | B-2（tag 模型：`T(T&&)` 绑定拷贝构造） |
| `is_nothrow_copy_assignable` | 0 | 0 | 一致 |
| `is_nothrow_move_assignable` | 0 | 1 | B-1/B-2 |
| `is_nothrow_constructible<pair,int,long>` | 0 | 0 | 一致（C++14 `pair(U1&&,U2&&)` 无 `noexcept`） |
| `is_nothrow_constructible<pair,tag<pair>>` | 0 | 1 | B-2（tag 移动构造未标 `CXX14_DETAIL_NOEXCEPT`；`pair(pair&&)` 隐性条件） |

## 3. P0 详情与修复

修复仅 `include/cxx14/utility/utility.hpp`（`CXX14_DETAIL_NOEXCEPT` 22 处；C++98 展开 `throw()`，C++11+ 展开 `noexcept`），无函数体/模板/语义改动。

### P0-1 公开 `get` 9 处（`utility.hpp:215/223/231/251/258/265/272/282/291`）

- GCC 6.4 `<utility>:202-246`：`get<0/1>(pair&)`、`get<0/1>(const pair&)`、`get<0/1>(pair&&)` 及按类型 `get<int/long>(pair& / const pair& / pair&&)` 共 9 个重载**无条件** `noexcept`；本库 C++98 对应为 `P&`、`const P&`、`const tag<P>&` 三形态（索引 3 个）+ 按类型 6 个。
- 修复：9 个声明加 `CXX14_DETAIL_NOEXCEPT`。返回引用/载体；体内只做 `__pair_get`/右值辅助转调，不触碰用户元素（§4）。
- 证据：矩阵对应 9 行 `cxx14==std==1`；单测 `GetIndexThrowSpec`/`GetConstThrowSpec`/`GetTagThrowSpec`/`GetByTypeThrowSpec`；C++14 对拍 `GetIndexAndConstPreserveReferences`/`GetTagCarrierIsNoexceptAndPreservesReferences`/`GetByTypeNoexceptAndReferences`。

### P0-2 `__pair_get` 6 处（`utility.hpp:101/108/114/127/134/140`）

- GCC 6.4 `<utility>:167-196`：`__pair_get<0/1>::__get/__const_get/__move_get` 6 处无条件 `noexcept`。
- 修复：6 个静态成员函数加 `CXX14_DETAIL_NOEXCEPT`。体内：`__get`/`__const_get` 仅 `return __pair.first/second;`；`__move_get` 返回 `tag<_Tp>(__pair.first)`（§4）。
- 证据：`InternalGetHelpersThrowSpec`（函数指针类型直接检查 6 个）+ 矩阵 6 行。

### P0-3 C++98 右值载体辅助 6 处（`utility.hpp:167/175/183/190/197/204`）

- GCC 6.4 无同名实体；对应语义是 `get<0/1>(pair&&)` 与按类型 `get<T>(pair&&)` 的无条件 `noexcept` 重载的 C++98 载体（`__pair_rvalue_get<0/1>`、`__pair_bytype_rvalue_get_first/second` 及引用型）。
- 修复：6 个辅助声明加 `CXX14_DETAIL_NOEXCEPT`；体内仅转调 `__get`/`__move_get` 或取成员地址。
- 证据：`InternalGetHelpersThrowSpec` 以带 `throw()`/`noexcept` 的函数指针类型检查；矩阵 `get<0>(tag<P>)`、`get<int>(tag<P>)` 等行；C++14 `GetTagCarrier...`/`GetByType...`。

### P0-4 `piecewise_construct_t` 构造 1 处（`utility.hpp:65`）

- GCC 6.4 `bits/stl_pair.h:76`：`explicit piecewise_construct_t() = default;`（空类，不抛）。本库 `explicit piecewise_construct_t() {}` 未标 → `is_nothrow_default_constructible` 与 std 不一致、C++98 档直达 trait 为假。
- 修复：`explicit piecewise_construct_t() CXX14_DETAIL_NOEXCEPT {}`。
- 证据：`pw_trait.cpp` 四档（§2.3）；单测 `PiecewiseConstructTypeNoexceptCtor`；C++14 对拍 `PiecewiseConstructTypeNoexcept`（`noexcept(cx::piecewise_construct_t()) == noexcept(std::piecewise_construct_t())` + `static_assert` trait 同值）。

## 4. `CXX14_DETAIL_NOEXCEPT` 体内可抛操作逐处核对

22 处逐类核对：

| 函数类 | 处数 | 体内操作 | 可抛性 | 结论 |
|---|---|---|---|---|
| `piecewise_construct_t()` | 1 | 空函数体 | 无 | 安全 |
| `__pair_get::__get` / `__const_get` | 4 | `return first/second;` 引用绑定 | 无（未调用任何用户代码） | 安全 |
| `__pair_get::__move_get` | 2 | `return tag<_Tp>(first/second)`：构造 `tag<T>` 载体 | 仅指针准入：`tag_address_of` 对对象类型走 `cxx14::addressof`（`detail/platform/support/addressof.hpp:33` 已 `CXX14_DETAIL_NOEXCEPT`），函数类型走 `&v`；不拷贝/移动/构造/析构用户 `T`，不分配 | 安全（依赖载体链不抛） |
| 右值载体辅助（`__pair_rvalue_get`、`__pair_bytype_rvalue_get_*`） | 6 | 转调 `__get` 或 `__move_get`；引用型取 `&__pair.first/second` | 同被调方 | 安全 |
| 公开 `get`（9） | 9 | 转调 `__get`/`__const_get`/右值辅助/按类型辅助；`get(const tag<P>&)` 仅做载体解包与转调 | 同被调方 | 安全 |

- **关键形态差**：GCC 6.4 的 `__move_get` 返回 `T&&`（不构造任何东西）；本库 C++98 无右值引用，用 `tag<T>` 载体表达「移动后的元素」，故 `__move_get` 必须构造 `tag<T>`。该构造不触碰用户 `T`；集成后 `move.hpp` 的 `tag(T&)` 构造（`:441`）及 `tag(T*)`/`tag_storage_tag` 等（`:459/469`）均 `CXX14_DETAIL_NOEXCEPT`，整条链不抛。**若载体构造可抛则会 terminate**，故载体链列 §8.1 跨模块约束。
- 运行期验证（不 terminate、不吞、不触碰用户元素）：
  - 单测 `GetOnThrowingElementDoesNotTouchElement`：`pair<ThrowingElement,long>` 上所有 `get` 形态（索引/const/tag/按类型）在 `ThrowingElement` 构造/拷贝/移动/赋值均抛的前提下正常工作，`ThrowingElement` 实例未被构造/触碰。
  - C++14 `GetOnThrowingElementDoesNotThrow`：`ThrowC` 元素上 9 个 get + `get<0>(move pair)` 等不抛；34 个 `static_assert` 固化 `noexcept` 与返回类型。
- 未对条件边界（`pair::swap`/tag 移动构造）写负向 `!noexcept` 断言：C++98 档只直接断言当前省略（B-1/B-2），由 C++14 对拍锁定 std 侧为 1、本库侧按 B 记录（§5）。

## 5. B 类边界登记（P1 / 不改）

| 编号 | 边界 | 现状 | 不改依据 |
|---|---|---|---|
| B-1 | `pair` 条件 `noexcept`：`pair::swap`/自由 `swap`（`stl_pair.h:416/476`）、move 赋值（`:384`）、`pair` 拷贝/移动构造与赋值（`:288-289` `=default` 隐性条件） | 全部无 `CXX14_DETAIL_NOEXCEPT`；矩阵残余行 1–2、5–8 | C++98 无 `noexcept(expr)`；写成无条件 `throw()` 会在元素 swap/拷贝抛时 terminate，违反 GCC 语义与真实性红线；省略即 C++98 自然可抛（等价 C++14 条件为假时的行为） |
| B-2 | tag 载体模型 trait 差：`is_nothrow_move_constructible<pair>`、`is_nothrow_move_assignable<pair>`、`is_nothrow_constructible<pair,tag<pair>>` 为 0（std=1） | `pair` 的 tag 移动构造/赋值未标 `CXX14_DETAIL_NOEXCEPT`；C++14 档 `is_nothrow_move_constructible<T>` 按 `T(T&&)` 判定，tag-only 类型走拷贝构造 | 载体移动的语义由元素/载体决定；`pair` 的 tag 移动构造体内复制元素/加载，可能抛；无条件 `throw()` 不成立；条件不可表达。与 `move_if_noexcept` 的 `move_traits` 近似契约 B 一致 |
| B-3 | `pair` 共享边界（`detail/container/pair.hpp` 归 utility，本轮不改该文件） | 对照 GCC 6.4：`pair` 实体无无条件 `noexcept` 站点（`piecewise_construct_t` 在 `<utility>` 段、已修；`stl_pair.h:384/416/476` 全条件）→ 无 P0 缺口；`pair<p1,p2>::swap`、比较、自由 `swap`、`make_pair` 均与 GCC 一致 | 无需改；`pair.hpp` 的 `pair()`/拷贝/移动/tag 构造保持现状（B-1/B-2） |
| B-4 | `get<T>(tag<pair>)` 已提供（`utility.hpp:282/291`）；`docs/test-contract/utility.md:41` 仍写“C++14 右值形态 `get<T>(pair&&)` 的 C++98 载体未提供…用 `get<T>(tag<pair>)/get<I>` 表达” | 行为已覆盖并由 `get_test.cpp` 与本轮 C++14 测试覆盖 | 契约文字陈旧（非行为缺口）；登记 P2-2，不改测试/行为 |
| B-5 | `forward<T>` 能力边界：本库 `forward` 仅单跳（`forward(T&)`/`forward(const T&)`/`forward(tag<T>)` 等，`move.hpp:898-928`），显式 `forward<T&>` 不支持 | 既有 capability B | 非本轮属性族新增；`forward` 无条件 `noexcept` 已随 X-1 迁移闭合 |
| B-6 | `tag<T>` 载体构造 + `move()`/`forward()` 返回值的 `noexcept` | **已关闭**：`move.hpp:441/459/469`（tag 构造链）与 `:726/747/756/764/776/782/796/812/825/876/898/904/910/916/922/928` 共 28 处 `CXX14_DETAIL_NOEXCEPT`；矩阵 `move(pair&)`/`forward(tag<pair>)` 两行与 std 一致 | 跨模块 X-1 已合入；本模块无需再改 |
| B-7 | 比较器/谓词/hash 不涉及本模块：`utility` 仅 `pair`/`get`/`swap`/`forward`/`move`/`exchange`/`rel_ops`/`index_sequence`；`rel_ops` 与比较运算符按 C++14 无 `noexcept` | 一致 | — |

**标准未规定项**：`rel_ops` 模板（`operator>`/`<=`/`>=`）与 `exchange`/`make_pair`/比较运算符的 `noexcept` 标准未规定（GCC 6.4 亦无），不写任何 `CXX14_DETAIL_NOEXCEPT`、不做 std 对拍负向；`piecewise_construct_t()` 的空类构造由标准/参考实现 `= default` 保证不抛，按无条件面处理（P0-4）。

## 6. C 类：既有平台前提（已收口）

- 现象（1.1.5 审计时）：负向用例 `tests/negative/utility/make_integer_sequence_out_of_range.cpp` 原用 `make_integer_sequence<char, 200>`；在 `char` 无符号平台（`__CHAR_UNSIGNED__`）`200` 落在 `0..255` 内，实例化合法、本应编译失败却通过（基线与本库同样；非本轮引入，属平台前提 C）。
- 收口：改为 `signed char, 200`（`-128..127` 外，`_Seq_negative` 为真；本库与 std 均编译期拒绝），并同步 `docs/test-contract/utility.md:86`、`include/cxx14/utility/index_sequence.hpp:45` 注释、负向用例 `:13` 与 b-review 探针；`tests/unit/utility/index_sequence_test.cpp` 的 `char,5` 在范围内不受影响。
- 最终：`tests/negative/utility/` 12 条，g++/clang++ 均 **12/12 PASS**，不依赖 `char` 符号性/构架；不再保留平台前提 C 项。

## 7. P2（处置与登记）

| 编号 | 内容 | 处置 |
|---|---|---|
| P2-1 | 专项测试：`tests/unit/utility/utility_noexcept_test.cpp`（C++98 严格档，211 行 / 7 TEST / 35 EXPECT）；`tests/cxx14/utility/utility_cxx14_noexcept_test.cpp`（C++14 对拍，311 行 / 6 TEST / 34 `static_assert` / 41 EXPECT）；`tests/cxx14/utility/utility_cxx14_trait_parity_test.cpp`（161 行 / 1 TEST / 26 `static_assert` / 20 EXPECT，承接 C++98 测试中的类类型精确 trait 对拍） | 已入库；GLOB 自动注册（`tests/cxx14/*/*_test.cpp` → `cxx14_add_test_exe(... STD14)`；unit 按 `tests/unit/<module>/*_test.cpp` 自动注册） |
| P2-2 | 契约行陈旧：`docs/test-contract/utility.md:41` 写“C++14 右值形态 `get<T>(pair&&)` 的 C++98 载体未提供”，与现行 `get<T>(const tag<pair>&)`（`utility.hpp:282/291`）及 `get_test.cpp` 覆盖不符；建议改为“由 `get<T>(const tag<pair>&)` 承载” | 登记不改（契约/文档归后续同步，避免越出属性族改动范围）；行为已有测试 |
| P2-3 | 契约行平台口径：`docs/test-contract/utility.md:86` 的 `make_integer_sequence<char,200>` 在无符号 char 平台不越界；建议改 `signed char, 200` 并同步 `index_sequence.hpp:45` 注释、b-review 探针与负向用例 | **已收口**：负向用例、契约行 86、`index_sequence.hpp:45` 注释、b-review 探针均改 `signed char, 200`；负向 12/12 PASS（§6） |
| P2-4 | 负向用例：本属性族只收紧 `CXX14_DETAIL_NOEXCEPT`、不新增错误形态；既有 12 项全部通过（含 `signed char,200` 越界） | 已核对通过 |
| P2-5 | `tests/cxx14/README.md` 用例清单（示例表，非穷举）未新增本模块条目；tuple/container 等 1.1.5 用例同例未改 | 登记不改 |
| P2-6 | `docs/验证/1.1.4/utility.md` 为历史报告，未改动 | 按例 |

## 8. 跨模块发现与风险

### 8.1 `utility` → `move`（X-1，已集成关闭）

- GCC 6.4 `<utility>`/`bits/move.h` 的无条件 `noexcept` 站点：`__pair_get` 6、`get` 9（本模块已修）；`bits/move.h` 的 `__addressof` 47、`forward` 76/87、`move` 101、`move_if_noexcept` 121、`addressof` 135 归 `move`。
- 集成状态：`include/cxx14/move/move.hpp` 28 处 `CXX14_DETAIL_NOEXCEPT`（`tag(T&)`、显式 tag 构造、`move` 重载、`move_if_noexcept`、`fwd`、`forward`、数组/引用重载）；矩阵 `move(pair&)`、`forward(tag<pair>)` 两行闭合（§2.2）。本模块 §4 的载体链依赖（`__move_get` → `tag<T>` 构造）随之闭合。
- 残余：`pair` 的 tags 移动 trait 差（`is_nothrow_move_constructible`/`move_assignable`/`constructible<pair,tag>`）不随 X-1 闭合（B-2）。

### 8.2 `utility` ↔ `tuple`：`piecewise_construct_t` 双定义（已收口）

- `include/cxx14/cxx14.hpp` 先 `tuple/tuple.hpp` 后 `utility/utility.hpp`；`tuple.hpp:110-116` 与 `utility.hpp:63-67` 均以 `#ifndef CXX14_PIECEWISE_CONSTRUCT_DEFINED` 守卫同名 `struct piecewise_construct_t`；两处定义现均为 `explicit piecewise_construct_t() CXX14_DETAIL_NOEXCEPT {}`（`tuple.hpp:113`、`utility.hpp:65`）。
- 结论：无论经伞头、先 tuple 还是先 utility 包含，生效定义均无条件不抛；`noexcept` 与 `is_nothrow_default_constructible` 均 1（审计时 tie-break 探针 `probes/tuple/tie_break_probe*.cpp` 三顺序 + C++98 trait 验证；集成两处一致）。伞头顺序变化不再影响该 trait。
- 备注：该类型在 `tuple` 与 `utility` 共享，头注释/归属以既有宏守卫为准；若未来合并为单一定义，需同步两模块契约与测试。

### 8.3 `pair.hpp` 共享边界结论（未改动）

- 按 lead 指示不直接改 `detail/container/pair.hpp`。审计结论：GCC 6.4 `bits/stl_pair.h` 中 `pair` 实体自身 **0 个无条件 `noexcept` 站点**（`piecewise_construct_t` 定义在 `<utility>` 段，已由本模块修；条件站点 384/416/476 → B-1）；`pair` 的自由 `swap` 在 GCC 位于 `bits/stl_pair.h:476` 且为条件 `noexcept`；比较、`make_pair` 无 `noexcept`。故 `pair.hpp` 在本属性族**无 P0 缺口**，无需 lead 协调改共享文件。
- 若后续其他模块（container 的 `swap`/`move_if_noexcept` 等）要动 `pair.hpp`，本模块 B-1/B-2 结论对其适用，须重跑 §2 矩阵。

### 8.4 与 `container`/`functional`/`tuple` 等其他模块的边界

- `get(pair)` 定义在 `include/cxx14/utility/utility.hpp`（非 `pair.hpp`）；`container` 模块对 `array`/`vector` 等的 `get`/`swap` 修复与本模块无重叠；`pair` 的 `get`/`swap` 由本模块与 `utility.hpp` 覆盖。
- `functional`：`hash`/`equal_to`/`less` 等比较器与 hash 不参与 `utility` 任何 `CXX14_DETAIL_NOEXCEPT` 函数体（§4）；`pair` 比较与 `rel_ops` 按 C++14 可抛（无 `noexcept`）。
- 伞头顺序（`cxx14.hpp:35-36`）下 `piecewise_construct_t` 两定义均不抛（§8.2），无先后依赖风险。

### 8.5 风险汇总

1. 无 P0 遗留；残余矩阵 6 行全部为 B-1/B-2 登记项，无假阳性。
2. 载体链约束：`__move_get` 在 `CXX14_DETAIL_NOEXCEPT` 内构造 `tag<T>`；若后续 `move` 模块回归 `tag(T&)` 的规范，将导致 terminate。X-1 已闭合，建议 `move` owner 保持该链 28 处 `CXX14_DETAIL_NOEXCEPT`。
3. 契约 row 41 措辞与 README 示例表未同步（P2-2/P2-5，文档面，不影响行为/测试）。
4. `pair` 条件 `noexcept` 与 tag trait 差（B-1/B-2）在 C++98 不可消除；下游不得以 `throw()` 覆盖，测试不写负向。

## 9. 变更文件与测试面

- **库侧**：`include/cxx14/utility/utility.hpp`（22 处 `CXX14_DETAIL_NOEXCEPT`；无函数体改动）；`include/cxx14/utility/index_sequence.hpp`（仅 `:45` 注释 `signed char, 200`）；未改 `pair.hpp`、`tuple.hpp`、`move.hpp`（由 tuple/move owner 同步）。
- **测试侧（当前集成树）**：
  - `tests/unit/utility/utility_noexcept_test.cpp`（211 行 / 7 TEST / 35 EXPECT）：`GetIndexThrowSpec`、`GetConstThrowSpec`、`GetTagThrowSpec`、`GetByTypeThrowSpec`、`GetOnThrowingElementDoesNotTouchElement`、`PiecewiseConstructTypeNoexceptCtor`、`PairSwapConditionalBoundaryStaysFalse`。
  - `tests/cxx14/utility/utility_cxx14_noexcept_test.cpp`（311 行 / 6 TEST / 34 `static_assert` / 41 EXPECT）：无条件面与 `std::` 严格对拍 + 运行期 `ThrowC` 不触碰；条件面登记 B-1/B-2。
  - `tests/cxx14/utility/utility_cxx14_trait_parity_test.cpp`（161 行 / 1 TEST / 26 `static_assert` / 20 EXPECT）：`piecewise_construct_t`、`pair<int,int>`/`pair<copy_sealed,int>`/`pair<const int,int>`/`pair<move_only,int>`、转换/互操作（`std::pair` 仅作输入类型）trait 与 `std::` 对拍；运行期转换值断言。
  - `tests/negative/utility/make_integer_sequence_out_of_range.cpp`（`signed char, 200`）；负向共 12 条。
- **文档**：本报告；`docs/test-contract/utility.md:86` 与 `index_sequence.hpp:45` 注释已同步 `signed char,200`。
- **审计与合入记录**：1.1.5 审计提交 `bc2049994`（`ver115/utility`）及其 task-61 follow-up，随后合入集成 `a947fd5f5`。

## 10. 验证命令与结果

| 项 | 命令 | 结果 |
|---|---|---|
| 全量集成 ctest | `ctest --test-dir /home/honor/桌面/tmp/cxx14-final-builds/build-gcc-O2 -j2 --output-on-failure`；`build-clang-O2` 同 | **374/374 passed**（g++13.3 / clang++18.1，日志 `gcc-O2-ctest2.log` / `clang-O2-ctest2.log`）；本模块标签 `cxx14_module_utility` = **17**（unit 12 + regression 3 + cxx14 2） |
| 负向 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --filter utility --jobs 2`；clang++ 同 | **12/12 PASS**（FAIL 0） |
| 严格档 C++98 | `g++/clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include -isystem third_party/googletest/include -isystem third_party/googletest -fsyntax-only tests/unit/utility/utility_noexcept_test.cpp`（及改动 TU） | RC=0，0 警告 |
| 严格档 C++14 | `g++/clang++ -std=c++14 -pedantic-errors -Wall -Wextra -Werror ... tests/cxx14/utility/*.cpp` | RC=0，0 警告 |
| 表达对角拍 | `g++ -std=c++14 -I base_head/include noexcept_matrix.cpp` → `matrix_old.out`；`g++ -std=c++14 -I include noexcept_matrix.cpp` → `matrix_new.out`；集成复测 `g++ -std=c++14 -I /home/honor/桌面/code/cxx14-on-cxx98/include noexcept_matrix.cpp` | 审计前 **41 DIFF** → 修复后 **8 DIFF** → 集成 **6 DIFF**（46 行；残余 6 行全为 B-1/B-2） |
| `piecewise` trait 对拍 | `pw_trait.cpp`（g++/clang++ `-std=c++98`；g++ `-std=c++14`） | 基线 `nt_def=0` → 修复 `nt_def=1`；`is_constructible<...,int>` 0/0；四档一致 |
| 测试面终检 | 测试纯度/契约引用/include 粒度/层叠/布局/许可检查由集成终检统一执行 | 集成终态：测试侧无平台/编译器宏、无能力分档、无 `#if`（除 include guard）、无跳过；三模块负向 48 条、全量 ctest 374/374 |

## 11. 复现（探针清单）

探针目录：`/home/honor/桌面/tmp/cxx14-115-probes/utility/`（不入库）

- `noexcept_matrix.cpp` + `matrix_old.out`（41 DIFF，基线头 `base_head/include`）/ `matrix_new.out`（8 DIFF）；集成复测输出见 §10（6 DIFF）。
- `pw_trait.cpp`（`piecewise_construct_t` trait 四档）；`ptr_probe.cpp`（C++98 `throw()`/`noexcept` 函数指针严格性；GCC 对函数类型异常规范的适配较宽松、Clang 严格，故严格证据以 C++14 `static_assert` + C++98 运行期/类型检查为主）。
- `base_head/`（`84acc17ae` 头快照）；`logs/`（构建/矩阵/负向日志）。
- 入库测试即正/负探针载体：`tests/unit/utility/utility_noexcept_test.cpp`、`tests/cxx14/utility/utility_cxx14_noexcept_test.cpp`、`tests/cxx14/utility/utility_cxx14_trait_parity_test.cpp`；负向 `tests/negative/utility/make_integer_sequence_out_of_range.cpp`。
- 合并顺序验证：`/home/honor/桌面/tmp/cxx14-115-probes/tuple/tie_break_probe*.cpp`（伞头/先 tuple/先 utility 三顺序 + C++98 trait）。
