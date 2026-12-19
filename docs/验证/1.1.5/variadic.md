# variadic 模块 · 1.1.5 属性审计报告（noexcept / throw() / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / 第二轮（属性族：**noexcept / throw() / 异常规范**） |
| 模块 | `variadic`（`include/cxx14/variadic/**`、`tests/unit/variadic/**`、`tests/cxx14/variadic/**`） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/variadic`，分支 `ver115/variadic`，基线 `84acc17ae`（1.1.4 集成）；commit 见 `git log -1` |
| 审查清单 | `接口属性审查范围.md` §3.1（四类规范与默认策略）/§3.2（A–E）/§3.3（P 级定义）/§4（写入范围）/§5（工作流）；`docs/1.1.5计划书.md` |
| 参考 | 本模块是**纯扩展模块**（std 无 variadic；`docs/API分析/api-comparison/variadic.md:11-14,69`：A=0/B=0/C=0/D=159），无 C++14/GCC 6.4 同名头可逐条对拍。运行期面以等价表达式的 C++14 异常语义为参照：`new T(args...)` / placement `new (storage) T(args...)`（`[expr.new]`、`[except.spec]`）；`[temp.variadic]` 14.5.3 与 `[meta]` 20.15 只作类型层语义参照（无异常规范可挂） |
| 编译器 | 本机 g++ 13.3.0 / clang++ 18.1.3；严格档 `-std=c++98`（单元/既有面）与 `-std=c++14`（标准模式面） |
| 结论 | **P0 = 0**；P1/B = **B-1**（条件 noexcept 省略）+ **N/A-1 面登记**；P2 = 4 项；**运行期零改动**（`variadic.hpp` 仅 +9 行注释）；新增 C++14 标准模式断言 75 个 `static_assert` + 1 TEST/11 EXPECT；新增 C++98 异常行为 5 TEST/30 EXPECT |
| 测试 | `ctest -R variadic` **16/16**（含新增 `variadic_exception_test`、`variadic_cxx14_noexcept_test`）；负向 **7/7**；严格档 g++/clang++ × C++98/C++14 **4/4** 零告警；门禁全过（purity 15 项 FAIL 0 / contract 5 项 FAIL 0 / includes PASS / license bad=0） |
| 源码改动 | `include/cxx14/variadic/variadic.hpp` +9 行（**仅文件头注释**，写明异常规范审计结论）；零运行期/零规范声明改动 |
| 结果 | 无 P0 可修（结构上不存在错误规范）；新增测试与报告入库；未改他人文件、未改平台/构建/版本/文档债对象 |

---

## 1. 审计口径与关键事实

### 1.1 先判 N/A，再判运行期面

| 面 | 内容 / 位置 | 异常规范判定 |
|---|---|---|
| 类型层 | `typelist.hpp` 全头：`null_type`(:35)、`typelist`(:40)、`tuple_size`(:127-154)、`tuple_element`(:160-196)、`contains`(:200-236)、`index_of`(:247-296)、`push_front`(:305)、`push_back`(:321)、`concat`(:337)、`detail::reverse_impl/reverse`(:355-374)；`variadic.hpp` 的 `construct_param*`(:79-151)、`construct_param_lvalue`(:222-247)、元信息 `value_type`/`typelist_type`/`arity`/`paramN` | **N/A**：纯类型/编译期常量（typedef、`static const`、空聚合），**无运行期函数声明**可挂异常规范；C++14 在这些名字上亦无对应声明（`tuple_size`/`tuple_element` 是 std 同名 trait 实例化，属 D 扩展政策） |
| 预处理宏 | `CXX14_TYPELIST_1..8`（`variadic.hpp:877-889`）、`CXX14_TYPELIST(...)`、`CXX14_PP_NARG*`（`include/cxx14/detail/platform/support/variadic_pp.hpp`，150 行；`:34` `#pragma GCC system_header` 仅告警策略） | **N/A**：仅预处理展开，无运行期声明 |
| 运行期面 | `variadic::construct<T, TL>` 静态成员 `apply` / `in_place`（0~8 元 + 左值族模板） | **可抛（无规范）= 正确**：`apply` 等价 `new T(args...)`（分配可抛 `std::bad_alloc` + 构造可抛）；`in_place` 等价 placement `new (storage) T(args...)`（构造可抛）；异常必须原样透传（契约 `docs/test-contract/variadic.md:46-48` #17/#18/#19"分配/构造异常透传"），加无条件 `throw()`/`noexcept` 会 terminate（§3.3 P0 红线） |
| tag 透传 | `typelist<tag<X>>` → 以 `const tag<X>&` 原样转发；`tag` 仅前向声明（`variadic.hpp:63`） | 目标 ctor 异常透传（契约 `variadic.md:56` #27）；`tag` 的构造/异常规范属 move 模块，本模块只透传、不声明 |
| 不可表达面 | C 类：变参模板语法/参数包展开/引用折叠/完美转发；D 类扩展政策 159 行（`api-comparison/variadic.md:30,69`） | C++14 无对应声明，不产生异常规范差异行；不在审计对象 |

结论：类型层/宏面按 §3.2 判 **N/A**；运行期面只有 `construct` 0~8 元 `apply`/`in_place` 与左值族变体，等价 C++14 的 `new` 表达式、**本来就可抛**，故"无 `throw()`/`noexcept`"是正确状态。

### 1.2 结构扫描（零规范声明）

`grep -nE 'noexcept|throw\(|try|catch'` 扫 `include/cxx14/variadic/**` + `include/cxx14/detail/platform/support/variadic_pp.hpp`：命中 **3 行，全部是本次新增的文件头注释**（`variadic.hpp:37`、`:39`、`:40`，位于 `:34-42` 的"异常规范（1.1.5 审计）"段）。代码行中 `noexcept`/`throw()`/`throw(`/`try`/`catch`/`throw;` 均为 0 处。

运行期入口与体内表达式（逐行核对，锚点行号以本分支为准）：

| 入口 | 位置 | 体内表达式 | 可抛性 |
|---|---|---|---|
| `apply(...)` 0 元 | `variadic.hpp:280` | `return new T();` | 分配 + 默认构造 |
| `apply(...)` 1~8 元 | `:305`、`:366`、`:430`、`:497`、`:569`、`:644`、`:722`、`:803` | `return new T(a1, ..., aN);` | 分配 + 构造 |
| 左值族 `apply` / `in_place` | 各元特化内 `_M_lvalue_ok`（`:326`、`:388`、`:453`、`:522`、`:596`、`:672`、`:751`、`:834`）门控的模板族：1 元 `:337-347`、2 元 `:399-409`、3 元 `:464-474`、4 元 `:533-543`、5 元 `:607-617`、6 元 `:683-693`、7 元 `:762-772`，8 元同构 | 同一 `new` 表达式 | 同上 |
| `in_place(storage, ...)` 0 元 | `:287` | `return ::new (storage) T();` | 构造（+ 实参求值/转换） |
| `in_place(storage, ...)` 1~8 元 | `:310`、`:371`、`:435`、`:502`、`:575`、`:650`、`:728`、`:809` | `return ::new (storage) T(a1, ..., aN);` | 同上 |
| tag 透传路径 | `variadic.hpp:63`（`class tag;` 前向声明） | 目标 `T(const tag<X>&)` 自行 `get()` | 目标 ctor 可抛 |

### 1.3 条件 noexcept 基准（B-1 的来源）

C++14 placement-new 表达式的异常规范是条件式（等价 `std::is_nothrow_constructible<T, Args...>`），探针/测试实测基准：

- `noexcept(::new (buf) NoThrowTarget(1)) == true`、`noexcept(::new (buf) ThrowTarget(1)) == false`（不抛/可抛目标，`NoThrowTarget` 构造显式 `noexcept`；C++14 未声明 noexcept 的用户构造视为 potentially-throwing）；
- `noexcept(::new NoThrowTarget(1)) == false`（`new` 表达式含分配，无论 T 是否 nothrow 均 potentially-throwing）；
- `std::is_nothrow_constructible<NoThrowTarget, int>::value == true`、`... <ThrowTarget, int>::value == false`。

C++98 无依赖条件异常规范载体，按 `接口属性审查范围.md` §3.1 规则 2 默认策略：**不写规范、登记 B**。故：
- `apply`：C++14 基准 `noexcept(::new T(...))` 本身恒 false → cxx14 无规范与基准一致，**不是差异**；
- `in_place`：C++14 条件 noexcept 在 C++98 不可表达 → `noexcept(cxx14::variadic::construct<NoThrowTarget, L>::in_place(...))` 恒 false（对 nothrow 目标也是 false），与 `is_nothrow_constructible` 的 true 形成可观察差异 → **B-1**，不得当 A。

### 1.4 1.1.4 交接与历史

`docs/验证/1.1.4/variadic.md` 全文无 `noexcept`/`throw()`/异常规范审计条目（1.1.4 的 P0=1 是左值族绑定门禁，与本轮属性族无关）；本轮从零登记，不改 1.1.4 结论、不改其 P0/P1/B/P2 计数。本轮无既有规范声明可误标，亦无"1.1.4 遗留 P0"。

---

## 2. C++14 规范清单与断言结果

### 2.1 逐面对照表

| 面 / API | 位置 | 可抛操作 | C++14 基准异常规范 | 本库当前 | 判定 |
|---|---|---|---|---|---|
| `construct<T,TL>::apply()` 0 元 | `:280` | `new T()`（分配+构造） | 无（potentially-throwing；`noexcept(::new T())`=false） | 无规范 | **A**（基准即无；透传） |
| `apply(1..8)` + 左值族 | `:305/:366/:430/:497/:569/:644/:722/:803`；左值族 `:337-347/:399-409/:464-474/:533-543/:607-617/:683-693/:762-772` 及 8 元同构（同 `_M_lvalue_ok` 门控） | `new T(a...)` | 无（同上） | 无规范 | **A** |
| `in_place(storage)` 0 元 | `:287` | placement `new` 构造 T | 条件 noexcept：`is_nothrow_constructible<T>` | 无规范（省略） | **B-1** |
| `in_place(storage, 1..8)` + 左值族 | `:310/:371/:435/:502/:575/:650/:728/:809` 与左值族 | placement `new` 构造 T | 条件 noexcept：`is_nothrow_constructible<T, A1..., 入参>` | 无规范（省略） | **B-1** |
| tag 透传（经 apply/in_place 同入口） | `:63` 前向声明 | 目标 ctor `T(const tag<X>&)` | 同 apply/in_place；std 无对拍项 | 无规范 | apply 侧 A / in_place 侧 B-1；异常透传 |
| `construct<T,TL>` 主模板（9+ 元） | `:266-267`（`struct construct;`） | 无成员/不可实例化 | — | — | **B**（编译失败；负向 `neg_variadic_construct_nine_args.cpp` 覆盖；与异常规范无关） |
| 类型层 `typelist` 算法/元信息 | `typelist.hpp`（§1.1）；`variadic.hpp:79-151,222-247` | 无运行期函数 | std 无 variadic 对应声明 | 0 处规范 | **N/A** |
| 宏 / 平台衔接 | `variadic.hpp:877-889`；`variadic_pp.hpp` | 预处理 | — | 0 处规范 | **N/A** |

> `apply` 与 `in_place` 的"可抛"是契约要求（`docs/test-contract/variadic.md:46-48` #17-#19 异常保证列"分配/构造异常透传"/"同上"；`docs/test-contract/variadic.md:56` #27"目标 ctor 异常透传"），本库 `apply`/`in_place` 体内没有任何 `try`/`catch` 或 `throw` 语句，异常原样穿过。

### 2.2 入库 C++14 标准模式断言测试（新增）

`tests/cxx14/variadic/variadic_cxx14_noexcept_test.cpp`（278 行；源级 `-std=c++14`；仅公开头 `<cxx14/variadic/variadic.hpp>` + `<cxx14/move/move.hpp>`（tag 载体）+ gtest；不写平台/标准分支；标准模式由构建层 `-std=c++14` 保证）。

断言规模：**75 个 `static_assert`（33 源行，含宏展开）+ 1 TEST / 11 EXPECT**：

| 断言组 | 数量 | 锁定内容 |
|---|---|---|
| 0 元 `apply()`/`in_place()` 无规范 | 6 | `NoThrowTarget`/`ThrowTarget` × 两入口 `noexcept` 均 false |
| 0 元 trait 基准 | 2 | `is_nothrow_default_constructible<NoThrow>=true`、`<Throw>=false` |
| 1~8 元 `apply`/`in_place` 无规范 | 32 | 每元 4 入口 × 2 目标全 false（与 placement-new 的 true/false 基准分离） |
| 1~8 元 trait 基准 | 16 | `is_nothrow_constructible<T, int...>` 对照（NoThrow true / Throw false） |
| 左值族（1 元代表） | 6 | `declval<int&>()` 的 `apply`/`in_place` × 不抛/可抛全 false + trait 基准 |
| tag 载体 `typelist<tag<Payload>>` | 6 | 4 个入口 `noexcept` false + `is_nothrow_constructible<NoThrowTagConsumer/ThrowTagConsumer, tag<Payload>>` 基准 |
| N/A 面证据 | 7 | `noexcept(tuple_size/contains/index_of 元常量)` true；`is_empty<null_type/typelist>` true；`is_same<CXX14_TYPELIST(int,char), type_list2>` true |

运行期 TEST `VariadicCxx14Noexcept.ConstructEntryPointsArePotentiallyThrowing`（`:254`）：`apply`/`in_place` 的 `noexcept` false；`noexcept(NoThrowTarget(1))` true vs `ThrowTarget(1)` false；`is_nothrow_constructible` 对拍；`EXPECT_THROW(..., int)` 覆盖 `apply`/`in_place` 与 tag `apply`/`in_place` 四条异常透传路径（4 个 EXPECT_THROW）。

### 2.3 入库 C++98 异常行为测试（新增）

`tests/unit/variadic/variadic_exception_test.cpp`（287 行；纯 C++98、纯公开头；**5 TEST / 30 EXPECT**：`EXPECT_EQ` 21、`EXPECT_THROW` 7、`EXPECT_TRUE` 1、`EXPECT_FALSE` 1）：

| TEST | 位置 | 覆盖 |
|---|---|---|
| `AllocationFailurePropagatesThroughApply` | `:159` | 注入失败 `operator new`（`std::bad_alloc`）→ `apply` 原样传播；恢复后构造成功、无残留状态 |
| `CtorThrowReleasesAllocatedStorage` | `:180` | `new` 分配成功后 ctor 抛 → 异常透传、`operator delete` 被调、live 计数归零（无泄漏） |
| `InPlaceDoesNotAllocate` | `:204` | `in_place` 全程 `operator new` 调用数 == 0；对象地址 == storage、就地构造 |
| `InPlaceThrowLeavesStorageReusable` | `:230` | ctor 抛 → 原异常透传、storage 字节不变；同一 storage 再次 `in_place` 成功、析构正常 |
| `TagInPlaceThrowPropagatesAndStorageReusable` | `:264` | `ThrowingOnceTagConsumer` 首次抛、storage 可复用；tag `apply`/`in_place` 两条路径抛透传；不抛 tag 目标正常 |

补齐的既有测试缺口：旧套件只有 ctor 抛透传（`variadic_construct_test.cpp:283`、`:295`；`variadic_tag_test.cpp:66`/`:86`；`hunt_r2_construct_test.cpp:200`），**没有** `bad_alloc` 注入、泄漏计数、`in_place` 零分配、storage 复用与 tag in_place 抛的断言；本轮补齐且不改旧测试。

### 2.4 桌面探针（C++14 99 项 + C++98 36 项，均 0 失配）

- `$PB/probe_noexcept_matrix.cpp`（C++14；`$PB=/home/honor/桌面/tmp/cxx14-115-probes/variadic`）：0~8 元 `apply`/`in_place` × `NoThrowTarget`/`ThrowTarget`、placement-new/new 表达式基准、`is_nothrow_constructible`、左值族、tag 载体、N/A 面；g++ 13.3 与 clang++ 18.1 各跑一次：`checks=99 mismatches=0`（两次）。
- `$PB/probe_cxx98_propagation.cpp`（C++98）：bad_alloc 注入/释放、no-leak 计数、`in_place` 零分配与 storage 复用、tag 透传：`checks=36 failed=0`（g++）。
- 探针只作探索证据、不入库；结论与入库测试逐项一致。

---

## 3. P0：无（N/A 面 + 运行期面按"透传"正确）

### 3.1 为什么 P0 = 0（不是漏修）

1. **类型层/宏/平台衔接**是纯类型与预处理面，没有函数声明可挂规范（§1.1）；C++14 亦无 `variadic` 同名头，故无"应写 `throw()` 而缺失"的对象 → 按 §3.3 无 P0 对象。
2. **运行期 `apply`/`in_place`** 体内是 `new` / placement `new`，可抛；C++14 基准 `noexcept(::new T(...))` 本身恒 false，`throw()`/`noexcept` 均不应写；结构扫描 0 处规范声明，故不存在"`throw()` 内可抛"或"条件 noexcept 强写 `throw()`"的错误。
3. **trait 层**：本模块不自定义 `is_nothrow_*`/`has_nothrow_*` trait；错误 trait 只可能来自 type_traits 模块（其报告负责）。`std::is_nothrow_constructible<T, ...>` 描述目标 T 的构造，从未被本模块声明改写。
4. **行为层**：无析构/`swap`/allocator/`move_if_noexcept` 公开面（本模块不提供这些名字；`tag` 的移动语义在 move 模块）；异常传播与资源语义已实测（§2）。
5. **1.1.4 遗留**：1.1.4 P0（左值绑定门禁）已在 1.1.4 修复；本轮不改其代码路径（`variadic.hpp` 只加文件头注释，+9 行），无回归（既有 13 个 unit/variadic + 1 个 integration 全过）。

### 3.2 负向证据（防假绿 / 防未来回退）

- 若误在 `apply`/`in_place` 加 `throw()`：新 C++98 测试的 `CtorThrow...`/`InPlaceThrow...`/`TagInPlaceThrow...` 与 C++14 的 4 个 `EXPECT_THROW` 会因 terminate 失败；当前全绿 = 未被误标。
- N/A 面以 7 个 `static_assert` 固定（元常量 `noexcept` true、`is_empty`、宏仅类型表），不是口头声明。
- B-1 以 `static_assert(!noexcept(in_place(...)))` + `is_nothrow_constructible` 基准同表锁定，避免未来把条件 noexcept 误升为 A/误加 `throw()`。

---

## 4. P1 / B 与 P2 登记

### 4.1 P1 / B 登记表

| 编号 | 级别 | 位置 / 对象 | 内容 | 处置 / 影响 | 1.1.6 |
|---|---|---|---|---|---|
| N/A-1 | 登记（N/A） | `typelist.hpp` 全头；`variadic.hpp` 类型层/元信息/宏；`variadic_pp.hpp` | 纯类型/预处理面，无运行期函数声明；C++14 无 variadic 模块可对拍（D=159 扩展政策） | 按 §3.1/§3.3 N/A 登记；C++14 测试用 7 个 `static_assert` 锁定"纯类型层"证据；不假装补规范 | 无（D 扩展政策不变） |
| B-1 | B | `variadic.hpp:287,310,371,435,502,575,650,728,809` 及左值族 `in_place` | C++14 placement-new 条件 noexcept（`is_nothrow_constructible<T, Args...>`）在 C++98 无等价载体；按 §3.1 规则 2 默认策略省略 | 不写规范；`noexcept(in_place)` 对 nothrow 目标恒 false（vs trait true 的可观察差异）；C++14 测试 6 条（in_place 组）+ 探针锁定；**不得当 A** | 无（C++98 语言无载体；非本库目标语言） |
| tag（无新增） | — | `variadic.hpp:63` tag 前向声明 + 透传 | 目标 ctor 异常透传；tag 构造/异常规范归 move 模块 | 与 move 1.1.5 报告一致；本模块不定义 tag 规范、不联动修改 | 无 |

补充：
- **`apply` 不是 B**：C++14 基准 `noexcept(::new T(...))` 含分配，恒 false；cxx14 `apply` 无规范与之一致（探针 `new NoThrow false` 锁定），不登记差异。
- 1.1.4 的 P1/B（元数上限 0~8、`const A&` 转发模型、tag 透传、宏 C99 依赖等 6 项）与本轮不冲突；无本轮需承接的 P0，无非异常规范面的 B 变更。
- 未把任何 B 写成 A；B-1 在测试与报告双处标注。

### 4.2 P2-1：C++14 标准模式断言入库（新增）
`tests/cxx14/variadic/variadic_cxx14_noexcept_test.cpp`（278 行）。此前 `tests/cxx14/` 无 `variadic/` 目录；本轮新增后由测试 CMake 的源级 `-std=c++14` 与 GLOB 自动注册（ctest #329）。

### 4.3 P2-2：C++98 异常行为测试入库（新增）
`tests/unit/variadic/variadic_exception_test.cpp`（287 行）。纯 C++98、纯公开头、无平台/标准分支；覆盖 §2.3 五个场景；不改既有测试。

### 4.4 P2-3：探针留档（不入库）
`/home/honor/桌面/tmp/cxx14-115-probes/variadic/`：`probe_noexcept_matrix.cpp`（99 项）、`probe_cxx98_propagation.cpp`（36 项）及编译产物；复跑命令见 §6。探针不提交仓库（工作流 §5.2）。

### 4.5 P2-4：注释与文档债
- 已补：`include/cxx14/variadic/variadic.hpp:34-42` 文件头新增"异常规范（1.1.5 审计）"段（+9 行），写明 N/A 面、`apply`/`in_place` 不写规范的理由（透传/终止风险）、B-1 默认策略与"不得当 A"；不改任何代码。
- 未改（记 1.1.6 文档轮，不动他人/总览文件）：`docs/API分析/api-comparison/variadic.md:11` 公开头行数仍写 477 + 405 = 882（实际 `variadic.hpp` 925、`typelist.hpp` 411，另有内部头 11 行与平台衔接头 150 行；1.0.6 起陈旧计数，非本轮属性）；`tests/cxx14/README.md:3-5` 覆盖模块清单仍只列 `type_traits`/`functional`/`bitset`/`move`（未含 1.1.5 新增的 `algorithm`/`cstdint`/`variadic` 等）；`docs/test-contract/variadic.md` 的异常保证列（#17-#19/#27）已写"透传"，无需改，但是否需新增独立"异常规范"小节可留给 1.1.6 统一口径。
- 未改 `接口属性审查范围.md`、计划书、`CHANGELOG.md`、版本/伞头/CMakeLists、其它模块与共享 `detail/platform/**`。

---

## 5. 变更文件

| 文件 | 改动 | 说明 |
|---|---|---|
| `include/cxx14/variadic/variadic.hpp` | +9 行（仅注释；`git diff --stat`：1 file changed, 9 insertions(+)） | 文件头异常规范审计说明；**无运行期/规范声明改动** |
| `tests/cxx14/variadic/variadic_cxx14_noexcept_test.cpp` | 新增 278 行 | C++14 noexcept 标准模式断言（75 static_assert + 1 TEST/11 EXPECT） |
| `tests/unit/variadic/variadic_exception_test.cpp` | 新增 287 行 | C++98 异常传播/分配/资源语义（5 TEST/30 EXPECT） |
| `docs/验证/1.1.5/variadic.md` | 新增（本报告） | 1.1.5 variadic 审计报告 |

未改：`typelist.hpp`、`detail/variadic_pp_include.hpp`、`detail/platform/support/variadic_pp.hpp`、`tests/unit/variadic/**` 既有文件、`tests/negative/variadic/**`、`tests/CMakeLists.txt`、契约/API 文档、`include/cxx14/cxx14.hpp`、版本/CHANGELOG、其它模块；未新增负向用例（无新增拒绝面）；未改 `docs/验证/1.1.4/**`。

---

## 6. 构建与验证（串行，-j2）

```sh
WT=/home/honor/桌面/tmp/cxx14-115-worktrees/variadic
PB=/home/honor/桌面/tmp/cxx14-115-probes/variadic
BUILD=/home/honor/桌面/tmp/cxx14-115-builds/variadic

cmake -S "$WT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$BUILD" --target \
  cxx14_test_unit_variadic_variadic_exception_test \
  cxx14_test_cxx14_variadic_variadic_cxx14_noexcept_test -j2
ctest --test-dir "$BUILD" -R variadic --output-on-failure
# 结果：16/16 通过 —— 14 个 unit/variadic（含新增 variadic_exception_test）、
#       1 个 integration、1 个 C++14 标准模式断言测试
python3 tools/run_negative_tests.py --repo "$WT" --cxx g++ --jobs 2 --filter variadic
# 结果：7 项 PASS / FAIL 0（A 0、C 0、B 0）
```

严格档（g++ 13.3.0 / clang++ 18.1.3；`-pedantic-errors -Wall -Wextra -Werror`，`-I include -isystem third_party/googletest/include -I tests -Itests/unit/variadic`；工作件写入 `$PB/strict/`）：

| 测试文件 | g++ `-std=c++98` | clang++ `-std=c++98` | g++ `-std=c++14` | clang++ `-std=c++14` |
|---|---|---|---|---|
| `tests/unit/variadic/variadic_exception_test.cpp` | PASS | PASS | n/a | n/a |
| `tests/cxx14/variadic/variadic_cxx14_noexcept_test.cpp` | n/a | n/a | PASS | PASS |

命令形如：
```sh
g++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include \
  -isystem third_party/googletest/include -I tests -Itests/unit/variadic \
  -c tests/unit/variadic/variadic_exception_test.cpp -o "$PB/strict/ug98.o"
```

探针复跑：
```sh
g++ -std=c++14 -O2 -I "$WT/include" "$PB/probe_noexcept_matrix.cpp" -o "$PB/probe_noexcept_matrix_gcc" \
  && "$PB/probe_noexcept_matrix_gcc"      # checks=99 mismatches=0
clang++ -std=c++14 -O2 -I "$WT/include" "$PB/probe_noexcept_matrix.cpp" -o "$PB/probe_noexcept_matrix_clang" \
  && "$PB/probe_noexcept_matrix_clang"    # checks=99 mismatches=0
g++ -std=c++98 -O2 -I "$WT/include" "$PB/probe_cxx98_propagation.cpp" -o "$PB/probe_cxx98_propagation_gcc" \
  && "$PB/probe_cxx98_propagation_gcc"     # checks=36 failed=0
```

门禁（`--repo "$WT"`）：
```sh
python3 tools/check_license_headers.py --repo .   # total=904 derived=68 self=836 bad=0
python3 tools/check_test_includes.py --repo .     # PASS（1167 条 cxx14 include，允许 21 个头，0 detail）
python3 tools/test_purity.py --repo .             # 15 项，FAIL 0
python3 tools/check_contract_refs.py --repo .     # 5 项，FAIL 0
```

---

## 7. 跨模块发现 / 风险 / 1.1.6 交接

1. **无跨模块 P0/P1 移交**。tag 载体异常规范归 move 模块（1.1.5 move 报告/提交）；本模块只在契约 #27 透传 `const tag<X>&`，不声明 tag 规范、无需联动改动。若 move 侧后续调整 tag 构造规范，本模块 tag 组断言（6 个 `static_assert` + 2 个 `EXPECT_THROW`）可作为下游再验。
2. **B-1 的下游影响**：消费模块（container emplace、tuple、function、smart_ptr `make_shared`、utility 等）若在本模块 `construct::in_place` 之上再声明异常规范，不得把 `in_place` 当作 nothrow；条件规范需自行以 `is_nothrow_constructible` 判断，本模块不提供 nothrow trait。登记给 1.1.6/后续模块，不构成本轮缺陷。
3. **平台/宏面**：`variadic_pp.hpp` 归 umbrella-version（平台层），本轮未改（告警策略编译指示，无异常规范）；`CXX14_TYPELIST(...)` 9~16 元显式诊断与异常规范无关，既有负向 7 项全过。
4. **风险**：无。运行期零改动、既有 13 个 unit/variadic + 1 个 integration + 负向 7 项 + 严格档 4/4 全绿；新测试只固定现有正确行为，不引入平台/标准分支、不引入编译期新约束。
5. **1.1.6 交接**：无待办代码；§4.5 文档债（api-comparison 行数、tests/cxx14/README 模块清单、契约是否加"异常规范"小节）由文档维护轮统一处理；若未来引入 C++11+ 档（非当前目标）可重估 B-1。

## 8. 测试侧铁面口径与最终验证（2026-12-19）

### 8.1 最终口径

- 测试侧**零平台/编译器宏、零能力分档、零 `#if`（include guard 除外）、零跳过/放宽**：`tests/unit/variadic`、`tests/negative/variadic`、`tests/cxx14/variadic` 三目录不引用 trait 精确性/标准等级/编译器分支宏，不含 `GTEST_SKIP` 或条件早退；标准模式仅由构建层对 `tests/cxx14/**` 施加 `-std=c++14`。
- **本模块无 C++14 同名头可对拍**（std 无 variadic；§1.1/§1.2）：运行期 `apply`/`in_place` 可抛性以 C++14 模式直接 `static_assert` 锁定（`noexcept` 恒 false），placement-new 条件异常规范基准以 `std::is_nothrow_constructible` 同表对照（泛型标准设施，非模块对照）；N/A 类型层以 7 条 `static_assert` 固定。
- **B-1 条件 noexcept 省略**：`in_place` 在 C++98 无等价载体，按默认策略不写规范；以 cxx14 侧 `!noexcept` 直接断言锁定，登记见 §4.1，不当作 A。
- **C++98 异常行为测试**：`tests/unit/variadic/variadic_exception_test.cpp` 以运行期 `EXPECT_THROW`/`EXPECT_EQ` 锁定异常透传、分配失败与资源释放语义；无 `std::` oracle。
- 负向用例 7 项全部通过、未删未弱化；无新增拒绝面。

### 8.2 最终测试清单与计数

| 测试 | 位置 | 规模 |
|---|---|---|
| C++14 标准模式断言 | `tests/cxx14/variadic/variadic_cxx14_noexcept_test.cpp` | 1 TEST / 75 `static_assert`（33 源行，含宏展开）/ 11 EXPECT / 278 行 |
| C++98 异常行为 | `tests/unit/variadic/variadic_exception_test.cpp` | 5 TEST / 30 EXPECT / 287 行 |
| 负向用例 | `tests/negative/variadic/*.cpp` | 7 项 |

### 8.3 两编译器最终复核结果（2026-12-19）

| 检查 | GCC 13.3 | Clang 18.1 |
|---|---|---|
| 构建（variadic 16 个 ctest 目标） | RC=0 | RC=0 |
| `ctest -R variadic` | 16/16 PASS | 16/16 PASS |
| negative variadic | 7/7 PASS | —（负向 runner 按 GCC 口径） |
| 严格档（`-pedantic-errors -Wall -Wextra -Werror`） | C++98 / C++14 各 TU PASS | 同左 |

> 日志在 `/home/honor/桌面/tmp/cxx14-iron-probes/g5/`（`build_gcc.log`、`build_clang.log`、`ctest_gcc_per_module.log`、`ctest_gcc.log`、`ctest_clang.log`、`negative_gcc.log`），不入库。

### 8.4 整改历史（已废止）

- 1.1.5 早期 `variadic_cxx14_noexcept_test.cpp` 含测试侧标准等级闸门 `static_assert(CXX14_TEST_STD_LEVEL >= 201402L)`，已删除（标准模式由构建层 `-std=c++14` 保证）；C++98 单测原本无 trait 精确性宏。
- 全部 variadic 测试（unit/cxx14/negative）注释已统一为条款/契约描述；断言未删未弱化。
- 上述历史处置不改变最终测试语义；最终状态以 §8.1–§8.3 为准。
