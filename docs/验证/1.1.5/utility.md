# 1.1.5 `utility` 模块审查报告：noexcept / throw / 异常规范

> 版本：1.1.5（属性族：noexcept / throw / 异常规范）
> 模块：`utility`（`include/cxx14/utility/utility.hpp`、`include/cxx14/utility/index_sequence.hpp`；`pair` 实体位于 `include/cxx14/detail/container/pair.hpp`，共享归属 utility，本模块审查其异常规范但不改动该文件）
> 分支：`ver115/utility`（基线 `84acc17ae`；修复、测试与本报告同一提交，见分支顶端）
> 参考：GCC 6.4 `<utility>`、`bits/stl_pair.h`、`bits/move.h`；C++14 oracle：本机 `g++ 13.3 / libstdc++ 13`（`-std=c++14`；aarch64）
> 日期：2026-12-19

## 0. 结论摘要

| 级别 | 数量 | 处置 |
| --- | --- | --- |
| P0 | 4 类 / 22 处 / 1 文件 | 已修：`utility.hpp` 22 处补 `throw()`（`piecewise_construct_t()` 1、`__pair_get` 6、C++98 右值辅助 6、公开 `get` 9） |
| P1 | 0 | — |
| P2 | 3 项 | 新增专项测试 2 个 TU；契约文本 2 处陈旧/平台口径（P2-3 已随 task-61 收口，P2-2 登记，§7） |
| B（边界登记） | 7 组 | 条件 `noexcept`、tag 载体 trait 模型、`pair` 共享边界、`forward` 能力边界等（§5） |
| C（既有平台前提） | 1 项，已收口 | 负向 `make_integer_sequence_out_of_range.cpp` 在 aarch64 不触发（基线同样；非本轮引入）；task-61 已改 `signed char,200` 并同步契约/注释/b-review 探针，负向 **12/12 PASS**（§6） |

- **表达对角拍**（`noexcept(cxx14 表达式)` vs `noexcept(std 同形表达式)`，46 行）：修复前 **41 DIFF** → 修复后 **8 DIFF**；残余 8 行全部为 B 边界或跨模块 `move` 载体（§2.2）。
- **trait 对拍**：`piecewise_construct_t` 的 `is_nothrow_default_constructible` 由 **0 → 1**（g++/clang++，C++98 与 C++14 档一致；`is_constructible<..., int>` 仍为 0，与 std 一致）；`pair<int,long>` 的 4 项条件 trait 差异属 B（§2.3）。
- **`throw()` 体内可抛操作逐处核对**：22 处均为纯引用绑定/字段访问/载体转调；唯一非平凡步骤是 `__move_get` 中的 `tag<T>(T&)` 载体构造（仅指针准入 + `addressof`，不调用用户 `T` 的拷贝/移动/析构/分配器；且 `ver115/move` 已为 `tag(T&)` 补 `throw()`，§4/§8）。
- **测试**：`ctest -R utility` **17/17 PASS**（新增 C++98 单测 8 TEST/49 EXPECT、C++14 对拍 6 TEST/32 static_assert/41 EXPECT）；负向 12 项 **12/12 PASS**（task-61 将平台依赖用例改为 `signed char,200`，§6/§10）；门禁全绿（§10）。
- **共享边界**：按 lead 指示未改 `pair.hpp`；对照 GCC 6.4 `bits/stl_pair.h`，`pair` 实体**没有任何无条件 `noexcept` 站点**（`piecewise_construct_t` 定义在 `<utility>` 段、已修），故 `pair.hpp` 在本属性族无 P0，仅 B（§8.3）。

## 1. 审计口径

沿用 `接口属性审查范围.md` 第 31–51 行与本版任务书：

- **A / P0（必修）**：GCC 6.4 为无条件 `noexcept`（`_GLIBCXX_NOEXCEPT` / 裸 `noexcept` / `= default` 且成员不抛）而本库缺失；或 `throw()` 函数体内存在可抛操作（用户 `T` 的拷贝/移动/构造/析构/赋值、分配器、谓词/比较器/hash、用户 `swap`）；或 `is_nothrow_*` 声称不抛而操作实际可抛。
- **B（登记不改）**：C++98 无法表达的条件 `noexcept`（`NOEXCEPT_IF`/`noexcept(expr)`）→ 省略不写，**禁止为少写条件而写成无条件 `throw()`**；tag 载体模型下 trait 与 std 的口径差；跨模块/共享边界。
- **P2**：补测试、契约/文档同步。
- **C**：既有平台前提/客观未验证（登记证据与建议，不冒充另两类），见 §6。
- **四轨对拍**：① `noexcept(表达式)` 对拍（`noexcept_matrix.cpp`，46 行）；② trait/构造/赋值对拍（`matrix` 内 trait 行 + `trait_matrix` 内 `piecewise` 专测，4 编译器档）；③ 无条件站点逐 API 对照 GCC 6.4 头文件；④ 运行期传播（不 terminate、不吞异常）。探针全在 `/home/honor/桌面/tmp/cxx14-115-probes/utility/`（不入库），清单见 §11。
- **真实性**：矩阵行按表达式形态逐行记录；B 不写成 A；不删/弱化既有断言；不改变既有 API 语义，只在函数声明追加 `throw()`（无函数体改动）。

## 2. 审计矩阵

### 2.1 无条件 `noexcept` 站点对照（GCC 6.4 → 本库）

| # | API / 站点 | GCC 6.4 依据 | 修复前 | 修复后 | 判定 |
| --- | --- | --- | --- | --- | --- |
| 1 | `piecewise_construct_t()` | `bits/stl_pair.h:76` `explicit piecewise_construct_t() = default`（空类，不抛） | 未标 | `throw()`（`utility.hpp:62`） | **P0-4 已修** |
| 2 | `__pair_get<0/1>::__get/__const_get/__move_get`（6 处） | `<utility>:167/172/177/186/191/196` 无条件 `noexcept` | 未标 | `throw()`（98/105/111/124/131/137） | **P0-2 已修** |
| 3 | `get<0/1>(pair&)`、`get<0/1>(const pair&)`、`get<0/1>(pair&&)`（6 处） | `<utility>:202/207/212`（索引）+ `221/226/231/236/241/246`（按类型 6 处）无条件 `noexcept` | 未标 | `throw()`（212/220/228/248/255/262/269/279/288，共 9） | **P0-1 已修** |
| 4 | C++98 右值载体辅助 `__pair_rvalue_get`（2 重载×2 索引 = 4）、`__pair_bytype_rvalue_get_first/second`（2 实参型 + 2 引用型 = 4） | 无 GCC 对应（C++98 载体，对应 GCC 6.4 `get(pair&&)` 3 个重载 207/231/246 的语义） | 未标 | `throw()`（164/172/180/187/194/201，6 处；`__pair_rvalue_get(pair&,true_type)` 等 2 处引用型返回 `T&`，无需构造） | **P0-3 已修** |
| 5 | `pair::swap`、自由 `swap(pair&, pair&)` | `bits/stl_pair.h:415-417`、`476`：`noexcept(__is_nothrow_swappable<...>::value)` **条件** | 无 `throw()` | 保持（条件不可表达） | B-1 |
| 6 | `pair` move 赋值 | `bits/stl_pair.h:384` 条件 `noexcept` | 无 `throw()` | 保持 | B-1 |
| 7 | `pair` 构造/拷贝/移动/赋值 | `stl_pair.h:288-289` `= default`（隐性条件，随元素）；`pair()` 227 无 `noexcept`；比较、`make_pair` 无 `noexcept` | 未标 | 保持 | B-1/B-2 |
| 8 | `forward` / `move` / `move_if_noexcept` / `tag<T>` 构造 | `bits/move.h:47/76/87/101/121/135` 无条件 `noexcept` | 0 处 `throw()`（`move.hpp`） | 不改（move owner；分支 `ver115/move` 已修，§8.1） | 跨模块 P0（已由 move owner 关闭） |
| 9 | `addressof` | `bits/move.h:135` 无条件 `noexcept` | 已有 `throw()`（`detail/platform/support/addressof.hpp:33`） | 一致 | A |
| 10 | `exchange`、`make_pair`、关系运算符、`index_sequence`/`integer_sequence::size()` | GCC 6.4 均无 `noexcept` | 无 `throw()` | 一致 | A |
| 11 | `get<T>(const tag<pair>&)`（按类型 tag 载体） | 无 GCC 直接对应（C++14 按类型 `get<T>(pair&&)` 的 C++98 载体） | 未标 | `throw()`（279/288） | **P0-1 已修** |

说明：`get` 共 9 个声明——索引 3 个（`P&`、`const P&`、`const tag<P>&`）+ 按类型 6 个（`int` 的 `P&`/`const P&`/`const tag<P>&` + `long` 同形）；`utility.hpp` 全文 `throw()` 计数 0 → 22。GCC 6.4 `__pair_get` 的 `__move_get` 返回 `T&&`（纯引用），本库 C++98 载体返回 `tag<T>` 值（见 §4）。

### 2.2 表达对角拍（46 行；旧 41 DIFF → 新 8 DIFF）

对拍文件：`probes/utility/noexcept_matrix.cpp`，在 `-std=c++14` 下用 `g++ 13.3` 分别对「基线头（`probes/utility/base_head/include`）」与「修复头（`include/`）」编译运行，行内容为 `noexcept(cxx14 同形表达式)` 与 `noexcept(std 同形表达式)` 的布尔值。结果：`matrix_old.out` **41 DIFF** → `matrix_new.out` **8 DIFF**。修复掉的 33 行即 §2.1 的 #1–#4、#11（`get` 19 行：索引/const/tag/按类型 + 右值 5 行；`__pair_get` 6 行；右值辅助 6 行；`piecewise` 2 行）。

残余 8 行（`matrix_new.out` 原文）：

```
  DIFF swap(pair&,pair&) free                               cxx14=0 std=1
  DIFF pair<int,long>::swap member                          cxx14=0 std=1
  DIFF move(pair&)                                          cxx14=0 std=1
  DIFF forward(tag<pair>)                                   cxx14=0 std=1
  DIFF is_nothrow_copy_constructible<pair<int,long>>        cxx14=0 std=1
  DIFF is_nothrow_move_constructible<pair<int,long>>        cxx14=0 std=1
  DIFF is_nothrow_move_assignable<pair<int,long>>           cxx14=0 std=1
  DIFF is_nothrow_constructible<pair<int,long>,tag<pair<int,long>>> cxx14=0 std=1
TOTAL=46 DIFF=8
```

分类：

- 行 1–2：GCC 6.4 为条件 `noexcept`（`stl_pair.h:416/476`）→ **B-1**（省略不写，禁止无条件 `throw()`）。
- 行 3–4：`move`/`forward` 属 `ver115/move`，基线未含其修复；按 `82882cfc5` 的 diff（`move`/`move_if_noexcept`/`fwd`/`forward`/`tag` 构造均补 `throw()`），与 `ver115/move` 合并后这两行应归零 → **跨模块，已由 move owner 关闭**（§8.1）。本分支单独对拍仍如实记为 DIFF。
- 行 5–8：`pair` 的 copy/move 构造与 move 赋值、`tag` 载体移动构造为隐性条件或 tag 模型；C++98 无法表达条件 `noexcept`（`pair` 构造/赋值）且 `is_nothrow_move_constructible<T>` 在 C++14 档按 `T(T&&)` 判定而 tag 载体以 `tag<T>` 搬移 → **B-1/B-2**。

其余 38 行（含 9 个 `get` 重载的 `noexcept` 与返回类型引用性、`__pair_get` 6、右值辅助 6、`piecewise` 2、`exchange`/`make_pair`/关系运算符/`index_sequence` 等）修复后 `cxx14 == std`（全为 1 或全为 0）。

### 2.3 trait 与构造/赋值对拍

`piecewise_construct_t`（`probes/utility/pw_trait.cpp`）：

| 项 | g++ C++98 基线 → 修复 | clang++ C++98 基线 → 修复 | g++ C++14 修复 |
| --- | --- | --- | --- |
| `is_default_constructible` | 1 → 1 | 1 → 1 | 1 |
| `is_nothrow_default_constructible` | **0 → 1** | **0 → 1** | **1** |
| `is_constructible<..., int>` | 0 → 0 | 0 → 0 | 0 |
| `is_nothrow_constructible<..., int>` | 0 → 0 | 0 → 0 | 0 |

（`__is_nothrow_constructible` builtin 或 `__has_nothrow_constructor` 路径均对 `throw()` 构造返回真；见 `detail/platform/compiler/type_traits_probe.hpp`。）

`pair<int,long>` trait 对照 std（C++14 档，`matrix_new.out`）：

| trait | cxx14 | std | 判定 |
| --- | --- | --- | --- |
| `is_nothrow_default_constructible` | 0 | 0 | 一致（`pair()` 用户提供、GCC 无 `noexcept`） |
| `is_nothrow_copy_constructible` | 0 | 1 | B-1（隐性条件，C++98 不可表达） |
| `is_nothrow_move_constructible` | 0 | 1 | B-2（tag 模型：`T(T&&)` 绑定拷贝构造） |
| `is_nothrow_copy_assignable` | 0 | 0 | 一致 |
| `is_nothrow_move_assignable` | 0 | 1 | B-1/B-2 |
| `is_nothrow_constructible<pair,int,long>` | 0 | 0 | 一致（C++14 `pair(U1&&,U2&&)` 无 `noexcept`） |
| `is_nothrow_constructible<pair,tag<pair>>` | 0 | 1 | B-2（tag 移动构造未标 `throw()`；`pair(pair&&)` 在 GCC 为 `=default` 隐性条件） |

## 3. P0 详情与修复

修复文件仅 `include/cxx14/utility/utility.hpp`：`git diff --stat` = **22 insertions(+), 22 deletions(-)**，22 行均只在声明后追加 ` throw()`，无函数体/模板/语义改动。`utility.hpp` 基线 `throw()` 计数 0。

### P0-1 公开 `get` 9 处缺失 `throw()`（`utility.hpp:212/220/228/248/255/262/269/279/288`）

- GCC 6.4 `<utility>:202-246`：`get<0/1>(pair&)`、`get<0/1>(const pair&)`、`get<0/1>(pair&&)` 及按类型 `get<int/long>(pair& / const pair& / pair&&)` 共 9 个重载**无条件** `noexcept`；本库 C++98 对应为 `P&`、`const P&`、`const tag<P>&` 三形态（索引 3 个）+ 按类型 6 个。
- 修复：9 个声明加 ` throw()`。语义：返回引用（`P&`/`const P&` 下 `T&`/`const T&`，`tag` 载体下 `tag<T>` 值或 `T&`），体内只做 `__pair_get`/右值辅助转调，不触碰用户元素（§4）。
- 证据：`noexcept_matrix.cpp` 的 `get<0>(P&)`、`get<0>(const P&)`、`get<0>(const tag<P>&)`、`get<int>(P&)`、`get<long>(const P&)`、`get<long>(const tag<P>&)` 等全部 `cxx14==std==1`；单测 `GetIndexThrowSpec`/`GetConstThrowSpec`/`GetTagThrowSpec`/`GetByTypeThrowSpec`；C++14 `GetIndexAndConstPreserveReferences`/`GetTagCarrierIsNoexceptAndPreservesReferences`/`GetByTypeNoexceptAndReferences`。

### P0-2 `__pair_get` 6 处缺失 `throw()`（`utility.hpp:98/105/111/124/131/137`）

- GCC 6.4 `<utility>:167-196`：`__pair_get<0/1>::__get/__const_get/__move_get` 6 处无条件 `noexcept`。
- 修复：6 个静态成员函数加 ` throw()`。体内：`__get`/`__const_get` 仅 `return __pair.first/second;`；`__move_get` 返回 `tag<_Tp>(__pair.first)`（§4）。
- 证据：`InternalGetHelpersThrowSpec`（单测直接以函数指针 `throw()` 类型检查 `__get`/`__const_get`/`__move_get` 6 个）+ `noexcept_matrix.cpp` 对应 6 行。

### P0-3 C++98 右值载体辅助 6 处缺失 `throw()`（`utility.hpp:164/172/180/187/194/201`）

- GCC 6.4 无同名实体；其对应语义是 `get<0/1>(pair&&)` 与按类型 `get<T>(pair&&)` 这 3 个无条件 `noexcept` 重载的 C++98 载体（`tag<P>`：`__pair_rvalue_get<0/1>(P&, false_type)`、`__pair_rvalue_get<0/1>(RP&, true_type)`；按类型 `__pair_bytype_rvalue_get_first/second(P&, false_type)` 及引用型 `_first(RP&, true_type)` 等）。基线已有这些载体但无 `throw()`，导致 C++98 档 `get(const tag<P>&)` 调用链的可抛性未对齐 GCC 无条件站点。
- 修复：6 个辅助声明加 ` throw()`（`__pair_rvalue_get<0/1>` 的 `false_type` 重载 2 处 + `__pair_bytype_rvalue_get_first/second` 的 `false_type` 重载 2 处 + 引用型 2 处；`__pair_rvalue_get<0/1>(RP&, true_type)` 返回 `T&` 仅取成员地址）。体内仅转调 §3.1/§3.2 的 `__get`/`__move_get` 或 `__get`。
- 证据：`InternalGetHelpersThrowSpec` 用带 `throw()` 的函数指针类型检查全部辅助；`noexcept_matrix.cpp` 的 `get<0>(tag<P>)`、`get<int>(tag<P>)`、`get<long>(tag<P>)` 等行；C++14 `GetTagCarrier...`/`GetByType...`。

### P0-4 `piecewise_construct_t` 构造 1 处缺失 `throw()`（`utility.hpp:62`）

- GCC 6.4 `bits/stl_pair.h:76`：`explicit piecewise_construct_t() = default;`（空类，不抛）。本库 `explicit piecewise_construct_t() {}` 未标 → `is_nothrow_default_constructible` / `is_nothrow_constructible<..., int>` 与 std 不一致、C++98 档直达 trait 为假。
- 修复：`explicit piecewise_construct_t() throw() {}`。
- 证据：`pw_trait.cpp` 四档（§2.3）；单测 `PiecewiseConstructTypeNoexceptCtor`；C++14 `PiecewiseConstructTypeNoexcept`（`noexcept(cx::piecewise_construct_t()) == noexcept(std::piecewise_construct_t())` + `CXX14_STD14_VALUE_EQ(is_nothrow_default_constructible, ...)`）。

## 4. `throw()` 体内可抛操作逐处核对

22 处逐类核对：

| 函数类 | 处数 | 体内操作 | 可抛性 | 结论 |
| --- | --- | --- | --- | --- |
| `piecewise_construct_t()` | 1 | 空函数体 | 无 | 安全 |
| `__pair_get::__get` / `__const_get` | 4 | `return first/second;` 引用绑定 | 无（未调用任何用户代码） | 安全 |
| `__pair_get::__move_get` | 2 | `return tag<_Tp>(first/second)`：构造 `tag<T>` 载体 | 仅指针准入：`tag_address_of` 对对象类型走 `cxx14::addressof`（`detail/platform/support/addressof.hpp:33` 已 `throw()`），函数类型走 `&v`；不拷贝/移动/构造/析构用户 `T`，不分配 | 安全（但依赖载体链不抛；见下） |
| 右值载体辅助（`__pair_rvalue_get`、`__pair_bytype_rvalue_get_*`） | 6 | 转调 `__get` 或 `__move_get`；引用型取 `&__pair.first/second` | 同被调方 | 安全 |
| 公开 `get`（9） | 9 | 转调 `__get`/`__const_get`/右值辅助/按类型辅助；`get(const tag<P>&)` 仅做载体解包与转调 | 同被调方 | 安全 |

- 关键说明（与 GCC 6.4 的形态差）：GCC 6.4 的 `__move_get` 返回 `T&&`（**不构造任何东西**）；本库 C++98 无右值引用，用 `tag<T>` 载体表达「移动后的元素」，故 `__move_get` 必须构造 `tag<T>`。该构造不触碰用户 `T`，但**若 `tag(T&)` 构造可抛，则 `__move_get` 的 `throw()` 会 terminate**。核对：`tag(T&)` 体内只有 `tag_address_of<...>::get(v)`（`addressof` 已 `throw()`）或 `&v`；且 `ver115/move` 提交 `82882cfc5` 已给 `tag(T&)` 构造及 `tag` 另一显式构造加 `throw()`（§8.1）。因此合并后整条链为不抛；本分支单独构建时 `tag(T&)` 未标 `throw()`，但体内无可抛操作（非用户代码），不构成 P0。
- 运行期验证（不 terminate、不吞、不触碰用户元素）：
  - 单测 `GetOnThrowingElementDoesNotTouchElement`：`pair<ThrowingElement,long>` 上所有 `get` 形态（索引/const/tag/按类型）在 `ThrowingElement` 构造/拷贝/移动/赋值均抛的前提下正常工作，`ThrowingElement` 实例未被构造/触碰。
  - C++14 `GetOnThrowingElementDoesNotThrow`：`ThrowC` 元素上 9 个 get + `cx::get<0>(cx::move(p))` 等不抛；32 个 `static_assert` 固化 `noexcept` 与返回类型。
- 负向锁定不做的原因：`tag<T>` 载体 / `move` / `forward` / 交换等属跨模块可演进边界（move owner 本轮补齐 `throw()`），C++14 对拍只对无条件站点断言 `noexcept == true`，不对条件边界写 `!noexcept` 负向（避免与 move/pair 后续演进冲突）；C++98 单测对 `pair::swap` 只断言当前省略（`is_nothrow_constructible` 类 B 项不锁定）。

## 5. B 类边界登记（P1 / 不改）

| 编号 | 边界 | 现状 | 不改依据 |
| --- | --- | --- | --- |
| B-1 | `pair` 条件 `noexcept`：`pair::swap`/自由 `swap`（`stl_pair.h:416/476`）、move 赋值（`:384`）、`pair` 拷贝/移动构造与赋值（`:288-289` `=default` 隐性条件） | 全部无 `throw()`；`noexcept` 为 0 | C++98 无 `noexcept(expr)`；写成无条件 `throw()` 会在元素 swap/拷贝抛时 terminate，违反 GCC 语义与真实性红线；省略即 C++98 自然可抛（等价 C++14 条件为假时的行为） |
| B-2 | tag 载体模型 trait 差：`is_nothrow_move_constructible<pair>`、`is_nothrow_move_assignable<pair>`、`is_nothrow_constructible<pair,tag<pair>>` 为 0（std=1） | `pair` 的 tag 移动构造/赋值未标 `throw()`；C++14 档 `is_nothrow_move_constructible<T>` 按 `T(T&&)` 判定，tag-only 类型走拷贝构造 | 载体移动的语义由元素/载体决定；`pair` 的 tag 移动构造体内复制元素/加载，可能抛；无条件 `throw()` 不成立；条件不可表达。与 `move_if_noexcept`（`move.hpp:826-875`）按 `move_traits::nothrow_move`/`has_tag_ctor` 近似的契约 B 一致 |
| B-3 | `pair` 共享边界（`detail/container/pair.hpp` 归 utility，但本轮 lead 指示不改该文件） | 对照 GCC 6.4：`pair` 实体无无条件 `noexcept` 站点（`piecewise_construct_t` 在 `<utility>` 段、已修；`stl_pair.h:384/416/476` 全条件）→ 无 P0 缺口；`pair<p1,p2>::swap`（`pair.hpp:701`）、比较（`726+`）、自由 `swap`（`utility.hpp:298`）、`make_pair` 均与 GCC 一致（可抛或条件） | 无需改；共享边界见 §8.2/§8.3。`pair.hpp` 的 `pair()`/拷贝/移动/tag 构造保持现状（B-1/B-2） |
| B-4 | `get<T>(tag<pair>)` 已提供（`utility.hpp:279/288`）；`docs/test-contract/utility.md:41` 仍写“C++14 右值形态 get<T>(pair&&) 的 C++98 载体未提供” | 语义已覆盖并由 `get_test.cpp`（`get_test.cpp:107-180` 等）与本轮 C++14 测试覆盖 | 契约文字陈旧，非行为缺口；登记 P2-2，不改测试/行为 |
| B-5 | `forward<T>` 能力边界：本库 `forward` 仅单跳（`forward(T&)`/`forward(const T&)`/`forward(tag<T>)`…，`move.hpp:897-921`），显式 `forward<T&>` 不支持；`forward(tag<pair>)` 的 `throw()` 由 move owner 补 | 见 `docs/API分析` 既有 B | 非本轮属性族新增；跨模块 move 负责（§8.1） |
| B-6 | `tag<T>` 载体构造 + `move()` 返回值的 `noexcept`：C++98 下 `noexcept(x)` 本身不可用（C++98 档按“声明含 `throw()` 即不抛”的指针/运行时断言验证）；C++14 档 `noexcept(cxx14::move(x))` 受 `tag` 构造/返回拷贝影响 | 基线 0（`ver115/move` 82882cfc5 已补 `throw()`，合并后归 1） | 跨模块 move；本模块不重复改动 |
| B-7 | 比较器/谓词/hash 不涉及本模块：`utility` 仅 `pair`/`get`/`swap`/`forward`/`move`/`exchange`/`rel_ops`/`index_sequence`；`rel_ops` 与比较运算符按 C++14 无 `noexcept` | 一致 | — |

## 6. C 类：既有平台前提（aarch64 负向用例）

- 现象：`python3 tools/run_negative_tests.py --repo . --cxx g++ --module utility --jobs 2` → **12 项，11 PASS + 1 FAIL[A]**：`utility/make_integer_sequence_out_of_range.cpp` 编译通过（本应失败）。
- 证据与根因：
  - 本机为 **aarch64**，`char` 无符号（`__CHAR_UNSIGNED__=1`）；`tests/negative/utility/make_integer_sequence_out_of_range.cpp（现 :13）` 的 `make_integer_sequence<char, 200>` 中 `200` 落在 `char`（0..255）范围内，`_Seq_negative` 为假，序列合法（size=200）。
  - 基线实现（`probes/utility/base_head/include`）与 `clang++ -std=c++98` 同样**编译通过**（非本轮引入；本轮改动未触及 `index_sequence.hpp`）。
  - ARM 上 std 同样接受 `make_integer_sequence<char,200>`（libstdc++ 以 `char` 无符号求值）；按标准，该实例化在 `char` 无符号平台是良构的。
  - `signed char, 200` 双方均拒：本库 `_Seq_check<true, signed char, 18446744073709551560>` 不完整类型错误；std 报 `narrowing conversion of '200' from 'int' to 'signed char'`。即该负向用例的约束意图在 `signed char` 下跨平台成立。
- 判定：**C 类（既有平台前提，非本轮引入）**；x86 三机（`char` 有符号）下预期仍 PASS。
- **收口（task-61，follow-up 提交）**：按 lead 决定将 `tests/negative/utility/make_integer_sequence_out_of_range.cpp` 的 `char, 200` 改为 `signed char, 200`（不弱化断言：仍验证 `_Tp` 越界 N 编译期拒绝，且覆盖 -128..127 外值；x86/ARM 一致），并同步 `docs/test-contract/utility.md:86`、`include/cxx14/utility/index_sequence.hpp:45` 注释、`docs/API分析/api-surface/b-review/probes/negative/neg_index_sequence_out_of_range.cpp:3`；重跑负向 **12/12 PASS**（g++ 与 clang++，见 §10）。`tests/unit/utility/index_sequence_test.cpp:191` 的 `char, 5` 在范围内，不受影响。

## 7. P2（本轮处置 / 登记）

| 编号 | 内容 | 处置 |
| --- | --- | --- |
| P2-1 | 新增专项测试：`tests/unit/utility/utility_noexcept_test.cpp`（C++98 严格档，8 TEST / 49 EXPECT / 8 CONTRACT 标记，254 行）；`tests/cxx14/utility/utility_cxx14_noexcept_test.cpp`（C++14 对拍，6 TEST / 32 `static_assert` / 41 EXPECT / 6 CONTRACT 标记，308 行） | 已入库；GLOB 自动注册（`tests/CMakeLists.txt:412-416` 的 `tests/cxx14/*/*_test.cpp` → `cxx14_add_test_exe(... STD14)`；单测由 `tests/unit/<module>/*_test.cpp` 自动注册） |
| P2-2 | 契约行陈旧：`docs/test-contract/utility.md:41` 写“C++14 右值形态 `get<T>(pair&&)` 的 C++98 载体未提供”，与现行 `get<T>(const tag<pair>&)`（`utility.hpp:279/288`）及 `get_test.cpp` 覆盖不符；建议改为“由 `get<T>(const tag<pair>&)` 承载” | 登记不改（契约/文档归后续同步，避免越出属性族改动范围）；行为已有测试 |
| P2-3 | 契约行平台口径：`docs/test-contract/utility.md:86` 的 `make_integer_sequence<char,200>` 在 aarch64 不越界；建议改为 `signed char, 200` 并同步 `index_sequence.hpp:45` 注释、b-review 探针与负向用例 | **已收口（task-61）**：负向用例、契约行 86、`index_sequence.hpp` 注释、b-review 探针均改 `signed char, 200`；负向 12/12 PASS（§6） |
| P2-4 | 负向用例：本属性族只收紧 `throw()`、不新增错误形态，无需新增负向用例；既有 12 项中 1 项为平台前提，task-61 改为 `signed char,200` 后 12/12 PASS（§6） | 已核对/已收口 |
| P2-5 | `tests/cxx14/README.md` 用例清单表（行 134）未新增本文件条目；`tuple`/`container` 1.1.5 同例未改 README；README 为示例表非穷举 | 登记不改 |
| P2-6 | `docs/验证/1.1.4/utility.md` 为历史报告，未改动 | 按例 |

## 8. 跨模块发现与风险

### 8.1 `utility` → `move`（`ver115/move` 已修；本分支基线未含）

- GCC 6.4 `<utility>`/`bits/move.h` 的无条件 `noexcept` 站点：`__pair_get` 6、`get` 9（本模块已修）；`bits/move.h` 的 `__addressof` 47、`forward` 76/87、`move` 101、`move_if_noexcept` 121、`addressof` 135 归 `move`。基线 `include/cxx14/move/move.hpp` 0 处 `throw()`；`tag<T>(T&)` 构造在行 437-439，体内仅 `tag_address_of<...>::get(v)`（`addressof` 已 `throw()`）或 `&v`。
- 现状：分支 `ver115/move` 提交 `82882cfc5`（04:34）已为 `move.hpp` 21 处补 `throw()`（含 `tag(T&)`、`move`、`move_if_noexcept`、`forward`、`fwd`、`tag` 另一显式构造；条件 `swap` 仍省略并登记 B）。合并后：本报告 §2.2 残余行 3–4（`move(pair&)`、`forward(tag<pair>)`）预计归零；`tag<pair>` 构造 `throw()` 闭合本模块 §4 的载体链；但 `is_nothrow_move_constructible<pair>`/`is_nothrow_move_assignable<pair>`/`is_nothrow_constructible<pair,tag<pair>>` 仍为 0（`pair` 移动构造/赋值为 tag 模型/条件，B-2 不变）。
- 风险：本分支单独构建（未合并 move 修复）时 `noexcept(cxx14::move(p))` 与 `noexcept(cxx14::forward(...))` 仍为 0，与 `matrix_new.out` 一致；这不是 utility 可修项。仲裁与合并由 lead 负责。

### 8.2 `utility` ↔ `tuple`：`piecewise_construct_t` 双定义（**需 tuple owner 一行同步**）

- `include/cxx14/cxx14.hpp:35-36` 先包含 `tuple/tuple.hpp` 再 `utility/utility.hpp`；`tuple.hpp:103-113` 与 `utility.hpp:57-65` 均以 `#ifndef CXX14_PIECEWISE_CONSTRUCT_DEFINED` 守卫同名 `struct piecewise_construct_t`。**先定义者生效**：经伞头或“先 tuple 后 utility”包含时，生效的是 tuple 版定义。
- 原状：`ver115/tuple`（`f6c21a17d`）未触及该段，生效的 tuple 版为 `explicit piecewise_construct_t() {}`（无 `throw()`），故合并前经伞头消费时 `noexcept(cxx14::piecewise_construct_t())` 为 0（与 GCC 6.4 不符）。
- **已收口（task-61）**：tuple 分支 follow-up 提交 `fdbf76b8e` 将 `include/cxx14/tuple/tuple.hpp:108` 改为 `explicit piecewise_construct_t() throw() {}`（一行；宏守卫不变）。本分支也只在 `utility.hpp` 自己的定义加 `throw()`。
- 合并后验证（模拟合并树 `probes/tuple/merged_include` = tuple 分支 `include/` + 本分支 `utility.hpp`/`index_sequence.hpp`）：伞头、先 tuple、先 utility 三种包含顺序下 `noexcept(cxx14::piecewise_construct_t())` 与 `is_nothrow_default_constructible` 均为 1（g++/clang++ C++14 `static_assert`，C++98 trait 程序 g++/clang++ RC=0）。单独分支中“先 utility 后 tuple”在 tuple 工作树仍取基线 utility 版（未含本分支修复）属正常，合并后一致。探针：`probes/tuple/tie_break_probe*.cpp`。

### 8.3 `pair.hpp` 共享边界结论（未改动）

- 按 lead 指示不直接改 `detail/container/pair.hpp`。审计结论：GCC 6.4 `bits/stl_pair.h` 中 `pair` 实体自身 **0 个无条件 `noexcept` 站点**（`piecewise_construct_t` 定义在 `<utility>` 段，已由本模块修；条件站点 384/416/476 → B-1）；`pair` 的自由 `swap` 在 GCC 位于 `bits/stl_pair.h:476` 且为条件 `noexcept`；比较、`make_pair` 无 `noexcept`。故 `pair.hpp` 在本属性族**无 P0 缺口**，无需 lead 协调改共享文件。若后续其他模块（container 的 `swap`/`move_if_noexcept` 等）要动 `pair.hpp`，本模块 B-1/B-2 结论对其适用。

### 8.4 与 `container`/`functional` 等的边界

- `get(pair)` 定义在 `include/cxx14/utility/utility.hpp`（非 `pair.hpp`），故 `container` 模块 1.1.5 对 `array`/`vector` 等的 `get`/`swap` 修复与本模块无重叠；`pair` 的 `get`/`swap` 由本模块与 `utility.hpp` 覆盖。
- `functional`：`hash`/`equal_to`/`less` 等比较器/hash 不参与 `utility` 任何 `throw()` 函数体（§4）；`pair` 比较与 `rel_ops` 按 C++14 可抛（无 `noexcept`），无需调用方异常规范承诺。
- `umbrella-version`：伞头顺序（`cxx14.hpp:35-36`）导致 §8.2 的先后依赖；若未来调整顺序，需同步验证 `piecewise` trait（勿依赖“恰好 utility 在前”）。

### 8.5 风险汇总

1. **已关闭**：§8.2 伞头下 `piecewise_construct_t` 先后依赖已由 tuple 分支 `fdbf76b8e` 同步 `throw()` 消除；模拟合并树三种包含顺序均 `noexcept==1`（§8.2）。
2. `ver115/move` 未合并前，`move/forward` 残余 2 行 DIFF 会出现在本模块对拍中；合并后应复核归零。
3. aarch64 负向 `char,200` 平台前提已按 §6 收口（`signed char,200`，负向 12/12 PASS，g++/clang++）。
4. 本模块未改 `pair.hpp`，其 `swap`/移动 trait 仍为 B；无 P0 风险。

## 9. 变更文件与提交

- 分支：`ver115/utility`（基线 `84acc17ae`）；提交两笔：
  - `bc2049994`：审计主提交（`utility.hpp` 22 处 `throw()` + 2 个新测试 TU + 本报告初稿）。
  - follow-up（task-61，本分支顶端提交）：负向用例/契约行 86/`index_sequence.hpp:45` 注释/b-review 探针 `char,200` → `signed char,200`，并同步本报告 §6/§7/§10。
- 代码：`include/cxx14/utility/utility.hpp`（22 行 `throw()`，22+/22-；无函数体改动）；`include/cxx14/utility/index_sequence.hpp`（仅注释口径，无代码改动）。
- 测试：
  - `tests/unit/utility/utility_noexcept_test.cpp`（新增，254 行，8 TEST，49 EXPECT，8 CONTRACT）。
  - `tests/cxx14/utility/utility_cxx14_noexcept_test.cpp`（新增，308 行，6 TEST，32 static_assert，41 EXPECT，6 CONTRACT）。
  - `tests/negative/utility/make_integer_sequence_out_of_range.cpp`（follow-up：`char,200` → `signed char,200` + 注释，NEG-EXPECT/NEG-LINE 不变）。
- 报告：`docs/验证/1.1.5/utility.md`（本文件）。
- 未改：`include/cxx14/detail/container/pair.hpp`、`include/cxx14/tuple/tuple.hpp`（由 tuple 分支 `fdbf76b8e` 同步）、`include/cxx14/move/move.hpp`、既有正/负向测试断言、README、历史报告。

## 10. 验证命令与结果

构建目录：`/home/honor/桌面/tmp/cxx14-115-utility-build`（Ninja Release；`CXX14_ENABLE_CXX14_TESTS=ON`；`-j2` 封顶）。

| 项 | 命令 | 结果 |
| --- | --- | --- |
| 配置/构建 | `cmake -S . -B /home/honor/桌面/tmp/cxx14-115-utility-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_CXX14_TESTS=ON`；`cmake --build /home/honor/桌面/tmp/cxx14-115-utility-build --target cxx14_test_unit_utility_utility_noexcept_test cxx14_test_cxx14_utility_utility_cxx14_noexcept_test -j2` | RC=0；新测试 2 TU 编译链接通过（日志 `probes/utility/logs/build_utility.log`） |
| ctest | `ctest --test-dir /home/honor/桌面/tmp/cxx14-115-utility-build -R utility -j2 --output-on-failure` | **17/17 PASS**（含 `utility_noexcept_test`、`utility_cxx14_noexcept_test` 与既有 `tests/regression/utility`；0.15s） |
| C++98 严格编译 | `g++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include -I tests -isystem third_party/googletest/include -isystem third_party/googletest -fsyntax-only tests/unit/utility/utility_noexcept_test.cpp`；`clang++` 同参 | 均 RC=0、0 警告 |
| C++14 严格编译 | 同上 `-std=c++14`（g++/clang++ 各一） | 均 RC=0、0 警告 |
| 表达对角拍 | `g++ -std=c++14 -I include -o probes/utility/noexcept_matrix_new probes/utility/noexcept_matrix.cpp`（旧头 `-I probes/utility/base_head/include` → `noexcept_matrix_old`）并运行 | 旧 **41 DIFF** → 新 **8 DIFF**（46 行；残余 8 行全为 B/跨模块，§2.2） |
| `piecewise` trait 对拍 | `probes/utility/pw_trait.cpp`（`-std=c++98` g++/clang++；`-std=c++14` g++） | 基线 `nt_def=0` → 修复 `nt_def=1`（C++98 两编译器与 C++14 一致，§2.3） |
| 负向 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --module utility --jobs 2`（及 `--filter utility`；clang++ 同） | **12/12 PASS**（follow-up 后；g++ 与 clang++ 均 FAIL 0；此前 `make_integer_sequence_out_of_range.cpp` 为 aarch64 平台前提，§6） |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module utility --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module utility` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1052 条 cxx14 include，0 条细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=854 derived=68 self=786 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（头文件 158，违规 0，悬空 0） |
| 布局 | `python3 tools/check_layout.py --repo .` | PASS（L7 158 个头文件；两级公开面完整） |

说明：负向 11/12→12/12 的变更见 §6：原 FAIL[A] 为既有平台前提（基线、clang 同样编译通过；非本轮引入），follow-up 改为 `signed char,200` 后 g++/clang++ 均 12/12 PASS（不弱化断言）；`python3 tools/run_negative_tests.py --repo . --cxx g++ --filter utility --jobs 2` 同结果（12 项 FAIL 0）。另 contract 5/5 FAIL 0、purity 8/8 FAIL 0、includes PASS 在 follow-up 后复跑均通过。

## 11. 复现（探针清单）

探针目录：`/home/honor/桌面/tmp/cxx14-115-probes/utility/`（不入库）

- `noexcept_matrix.cpp` + `noexcept_matrix_old` / `noexcept_matrix_new` + `matrix_old.out` / `matrix_new.out`（46 行表达对角拍；`base_head/include` 为 `git archive 84acc17ae include/cxx14` 解出的基线头）。
- `pw_trait.cpp` / `pw_trait` / `pw_trait14` / `pw_trait14b`（`piecewise_construct_t` trait 四档对拍；`std_char_probe.cpp`/`char_probe.cpp` 为 aarch64 §6 证据）。
- `ptr_probe.cpp`（C++98 `throw()` 函数指针严格性：正/负向形态；GCC 对“放宽”宽松、Clang 严格，故 C++98 档以正向 + 运行期为主，C++14 档以 `static_assert` 对拍为主）。
- `base_head/`、`base_tree/`（基线头快照）；`logs/`（构建/门禁/负向日志）。
- 入库测试即正/负探针载体：`tests/unit/utility/utility_noexcept_test.cpp`、`tests/cxx14/utility/utility_cxx14_noexcept_test.cpp`；负向 `tests/negative/utility/make_integer_sequence_out_of_range.cpp`（follow-up 后 `signed char,200`）。
- 合并顺序验证（task-61）：`probes/tuple/tie_break_probe*.cpp`（伞头/先 tuple/先 utility 三顺序 + C++98 trait）与模拟合并树 `probes/tuple/merged_include/`；结果见 §8.2。

> **五机汇总轮补充（2026-12-19）**：`tests/unit/utility/utility_noexcept_test.cpp` 230/231 两条 `piecewise_construct_t` 默认构造 trait 断言改用 `CXX14_EXPECT_TRAIT_TRUE/FALSE`（旧编译器近似档跳过；现代档精确，C++14 对拍/探针不变）。

---

## 铁面测试整改（G4，2026-12-19）

依据 `docs/铁面测试规范.md` 与 Lead 补充要求，对 utility 测试面（`tests/unit|regression|negative/cxx14/utility/**`、`tests/unit/utility/support_utility.hpp`）执行去闸门、去平台化、std 对拍迁移与弱化断言恢复。基线 `b81b27b5f`，分支 `ver115/iron-g4`。

### 1. 删除闸门/条件/宏
- `tests/unit/utility/const_volatile_mutable_test.cpp`：删除 `support/cxx14_trait_exact.hpp` 与 1 处闸门（`is_constructible<piecewise_construct_t>`，L280）。
- `tests/unit/utility/conversion_safety_test.cpp`：删除 trait_exact include 与 9 处闸门（`is_constructible` 转换/互操作构造、`is_default_constructible<piecewise_construct_t>`、`is_copy_constructible/is_copy_assignable/is_move_constructible<move_pair>`、tag 构造）。
- `tests/unit/utility/special_members_test.cpp`：删除 trait_exact include 与 7 处闸门（`pair<int,int>`/`pair<copy_sealed,int>` 默认/拷贝/赋值、`pair<const int,int>` 赋值、`is_standard_layout`、`pair<move_only,int>` 拷贝、`piecewise_construct_t` 默认构造）。
- `tests/unit/utility/utility_noexcept_test.cpp`：删除 trait_exact include 与 2 处闸门（`is_default_constructible`/`is_nothrow_default_constructible<piecewise_construct_t>`）。
- 本模块测试目录无 `#if/#ifdef/#elif`（除 include guard）、无 `CXX14_TEST_*`/`CXX14_TT_*`/`CXX14_EXPECT_TRAIT_*`/`CXX14_STD14_*`。

### 2. std 对拍迁移与新增 C++14 TU
- 新增 `tests/cxx14/utility/utility_cxx14_trait_parity_test.cpp`（161 行、1 TEST）：`piecewise_construct_t` 默认/单参构造 trait、`pair` 默认/拷贝/赋值/标准布局/移动/转换/互操作（`std::pair` 输入）trait 与 std 对拍，并做运行期转换值断言。
- `tests/cxx14/utility/utility_cxx14_noexcept_test.cpp`：删除 `support/cxx14_std14_checks.hpp` 与 2 处 `CXX14_STD14_VALUE_EQ`，改严格 `static_assert(std::is_nothrow_default_constructible<...>::value == cxx14::...::value)`；注释中性化。

### 3. C++98 侧严格化与弱化恢复
- `pair_test.cpp`：删除 `TraitsConstraints` 中弱析取断言（`!is_default_constructible<...> || ...` 近似档）→ 类类型精确 trait 迁入 cxx14 parity；`std::string`/`std::size_t` 输入改 `host_string`/`cxx14::size_t`；断言恢复直接值/转换探针。
- `conversion_safety_test.cpp`：闸门迁出；`std::pair` 输入用 `host_short_pair`/`host_int_pair` 别名；删除旧告警分支注释，保留直接转换/构造负向约束。
- `special_members_test.cpp`：闸门迁出；`std::string`→`host_string`，`std::size_t` 用 `cxx14::size_t`/别名；直接断言默认/拷贝/移动/布局行为。
- `const_volatile_mutable_test.cpp`、`utility_noexcept_test.cpp`：删闸门、注释去平台化；`std::size_t` 仅作数据/类型。
- `exchange_test.cpp`、`make_pair_test.cpp`、`index_sequence*.cpp`：`std::string`/`std::pair`/`std::size_t` 仅作具名数据或别名，断言行不含 `std::`。

### 验证
- 构建目录：`/home/honor/桌面/tmp/cxx14-iron-builds/g4`（CMake+Ninja，Debug，`-DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_API_GUARD=OFF`；基线 b81b27b5f）。
- 本模块相关 52 项测试（functional/utility/error × unit/regression/cxx14）全部通过：`100% tests passed, 0 tests failed out of 52`。
- 新增/改动 C++14 TU 在 g++ 13 与 clang++ 18 的 `-std=c++14 -pedantic-errors -Wall -Wextra -Werror` 下语法干净；改动 C++98 TU 在 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` 下语法通过。
- 严格档残余告警（基线既有，非本轮断言口径）：`unit/functional/noexcept_runtime_test.cpp`（C++11 `long long` 字面量）、`unit/functional/rvalue_call_test.cpp`、`unit/utility/const_volatile_mutable_test.cpp`、`unit/utility/ref_value_test.cpp`（GCC 13 `-Wdangling-reference` 误报）、`unit/utility/conversion_safety_test.cpp`（clang 字面量窄化）、`unit/utility/special_members_test.cpp`（clang 自赋值）等；未改动其断言语义。
- 负向测试文件仅做注释平台词中性化，未改动 `// expect-error` 指令。
