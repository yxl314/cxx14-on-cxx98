# move 模块 1.1.5 属性验证（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 | **1.1.5**（属性族：`noexcept` / `throw` / 异常规范） |
| 模块 | `move`（`include/cxx14/move/**`、`tests/unit/move/**`、`tests/cxx14/move/**`）；只读核对 iterator 的 `move_iterator`、container 的 `iter_swap`/`swap_ranges`、platform 的 `addressof` |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/move` / `ver115/move` |
| 基线 | 1.1.4 `84acc17ae` |
| 参考 | C++14 N4140 `[forward]`、`[utility.swap]`、`[utility.exchange]`、`[move.iterators]`、`[res.on.exception.handling]`；vendored GCC 6.4 `bits/move.h`、`utility`、`bits/stl_iterator.h`；宿主 `g++ 13.3 -std=c++14` 的 `std::` 对拍；C++98 抛异常传播探针 |
| 审计维度 | 公开入口声明层异常规范（`move`/`move_if_noexcept`/`fwd`/`forward`/`swap`/`exchange`）；`noexcept(expr)` 与 `is_nothrow_*` 可观察属性；`move_traits<T>::nothrow_move` 与 `move_if_noexcept` 分派路径；`throw()` 内可抛调用/terminate 风险；`tag`/`rvalue`/`move_traits` 扩展面边界；跨模块 `move_iterator`/`iter_swap`/`addressof` 只读核对 |
| 结论 | **本模块 P0 = 1 类（21 处声明）**：`move` 11 载、`move_if_noexcept`、`fwd` 3 载、`forward` 3 载共 **18 处**无条件 noexcept 入口，加 **X-1 同源 3 处 `tag` 载体构造**（`:438` 值构造、`:456` 转换构造、`:466` 内部存储构造），缺失 `throw()`，已补齐。**P1/B = 1**：`swap` 类/联合与数组的条件 `noexcept` 省略（C++98 不可表达，登记 B-1）。**P2 = 4**（文档同步、宿主 `std::exchange` 漂移基线、测试缺口已补、扩展面说明）。**跨模块**：algorithm 报告 §6 的 X-1（`move` 缺 noexcept）、X-2（`move_if_noexcept` 缺 noexcept）本轮关闭；X-3（`swap` 条件 noexcept）落为 B-1；X-4（`swap` 标量/指针无重载）为既有 C 类 #27。**functional 报告 X-1**（`noexcept(function(cxx14::move(f)))`/赋值 为假）经组合探针定位：两式根因是 `move(T&)` 缺 `throw()`（已含于 18 处）；`tag` 载体构造只取址（在 `move` 体内调用），但 `noexcept(tag<T>(x))`/`is_nothrow_constructible<tag<T>, T&>` 亦误判为 false 且与“tag 构造不抛”契约不一致，故 3 处按 P0 同源补齐；`tag<void>` 不可构造不加；数组/函数/cv 入口已由 18 处与 `tag_address_of` 覆盖，无遗漏入口。`exchange` 按 C++14 / GCC 6.4 **无 `noexcept`** 对齐（宿主 libstdc++ 13 的条件 `noexcept` 为漂移，不跟随，见 §4）。 |
| 测试 | 新增 `tests/cxx14/move/move_cxx14_noexcept_test.cpp`（7 TEST、72 EXPECT、4 `static_assert`：25 项 `noexcept` 对拍、5 项 `fwd`/`forward` 正向、14 项 `swap` 边界、6 项 `exchange`、5 项抛传播、1 项函数入口运行时；X-1/tag 测试 16 项 = tag 值/转换构造 5 + `tag<void>` 不可构造 1 + move/载体链 5 + tag 特征值 4 + B-2 载体特征 1）；新增 `tests/unit/move/exception_propagation_test.cpp`（5 TEST、25 EXPECT：18 处入口与 3 处 tag 构造的 `throw()` 包络、`swap`/`exchange` 异常传播、`move_if_noexcept` 回退延迟拷贝）；X-1 组合探针 `x1_probe`（functional `610eb51f4` + 本模块）与负向 12 项复跑 |
| 源码改动 | `include/cxx14/move/move.hpp` **+31 / −27**：18 处 std 对齐声明 + 3 处 `tag` 载体构造（`:438`/`:456`/`:466`）补 ` throw()`，头注释与 `move_if_noexcept`/`fwd`/`forward`/`tag`/`tag<void>` 注释同步；未改其它头文件、测试基建、契约、负向用例 |
| 结果 | 新增 2 目标 **12 TEST 全 PASS**（C++14 7/7、C++98 5/5；ctest `#178`、`#319`）；move 归属 **14/14 全 PASS**；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors` 下 `g++ 13.3` / `clang++ 18.1` × C++98 / C++14 共 4 组合零告警；探针 `noexcept_matrix` 43 checks（**0 mismatch / 8 documented diff**：`swap` 4 + `exchange` 宿主漂移与 tag-as-U 4）、`propagate_cxx98` **22/22**、X-1 组合探针三式 1/1/1 与 std 一致；负向 `--filter move` **28 项 0 FAIL**（`move/` 12 项全 PASS）。按 lead 指令未跑全量 329、未跑五机（由 lead 统一）。 |

## 1. 审计口径与 P 级定义

- **P0**（须本轮修复）：C++14 合法用法被 `throw()`/错误规范破坏，或异常规范与 C++14 可观察属性不一致到错误程度。具体到异常规范族：可抛函数误标 `throw()`；C++14 条件 `noexcept` 被写成 `throw()`；C++14 **无条件 `noexcept`** 缺失导致 `noexcept(expr)`/`is_nothrow_*` 误判；trait 申报 nothrow 而对应操作实际可抛；析构/move/swap/allocator 等关键路径规范错误；`throw()` 函数体内存在可抛调用（含隐式调用）。
- **P1 / B**：C++98 语言不可精确表达、按策略登记近似。审查范围 §3.1 默认策略：C++14 **条件 `noexcept`** 在 C++98 无 `noexcept(expr)` 运算符与 `is_nothrow_*` trait → **省略 + 登记 B**；`noexcept` 运算符本身不存在 → 语言层 B，由 `tests/cxx14` 对拍覆盖。判定 B 须给出 std 行为对照与省略理由，不得当 A。
- **P2**：契约/文档同步、注释不实、测试缺口、跨模块移交。
- **红线**：不得为"看起来像 A"把可抛操作标 `throw()`；真实性以实机抛异常（C++98 探针/单测不 terminate、异常可达调用方）与 C++14 `noexcept` 对拍为准。

**C++98 语义对照要点**：C++98 的 `throw()` 等价 C++14 `noexcept(true)`（体内抛出 → 直接 `std::terminate`，调用方不可捕获）；C++98 不写异常规范 = 可抛任意异常；C++14 不写 `noexcept` = potentially-throwing（`noexcept(expr)==false`）。因此 `move` 家族原本"0 处规范"在 C++14 下是**可抛**，而 C++14 规范对 `std::move`/`std::forward`/`std::move_if_noexcept` 均为**无条件 `noexcept`**——这是本轮 P0 的来源。

**move 模块 1.1.5 检查面**：

| 面 | 位置 | 修复前 | 判定 |
|---|---|---|---|
| `move(T&)` 8 入口 11 载 | `include/cxx14/move/move.hpp:717-825` | 0 处规范 | P0 → 已补 `throw()` |
| `move_if_noexcept(T&)` | `move.hpp:870-877` | 0 处 | P0 → 已补 |
| `fwd` 3 载（扩展） | `move.hpp:894-910` | 0 处 | 随 `forward` 对齐（同族无条件不抛） |
| `forward` 3 载 | `move.hpp:912-928` | 0 处 | P0 → 已补 |
| `swap(T&,T&)` 类/联合 | `move.hpp:1180-1188` | 0 处 | B-1（条件 `noexcept` 省略） |
| `swap(T(&)[N],T(&)[N])` 数组 | `move.hpp:1192-1202` | 0 处 | B-1 |
| `exchange` 两入口 | `move.hpp:1211-1224`（拷贝）、`:1310-1322`（tag） | 0 处 | A（C++14 / GCC 6.4 无规范；宿主漂移见 §4） |
| `tag` 载体构造（X-1） | `move.hpp:438-466`：值构造 `:438`、转换构造 `:456`、内部存储构造 `:466` | 0 处 | **P0 同源** → 已补 `throw()`（3 处；`tag<void>` 不可构造不加） |
| `rvalue` / `move_traits` 扩展面 | `move.hpp:82-171`（前置声明/存储）、`:251-422`（traits/分派）、`:488-680`（`rvalue`） | 0 处 | 扩展（无 std 对应，不新增规范；`~rvalue` 等契约边界不变） |
| `addressof`（platform 归属） | `include/cxx14/detail/platform/support/addressof.hpp:33` | 已有 `throw()` | A（只读；与 `move.h:135` 一致） |
| `move_iterator`（iterator 归属） | `include/cxx14/iterator/iterator.hpp:1214-1421` | 0 处 | A（只读；C++14 `[move.iterators]` 无 `noexcept`） |
| `iter_swap` / `swap_ranges`（container 归属） | `include/cxx14/detail/container/algorithm.hpp:240` / `:253` | 0 处 | A（只读；对拍一致） |
| `move`/`move_backward`（algorithm 归属） | `include/cxx14/algorithm/algorithm.hpp:973-1013` | 0 处 | A（只读；C++14 无规范） |

**P0 复核方式**（不只靠 grep）：(1) 声明层逐文件 grep `throw(`/`noexcept`（§7）；(2) C++14 `noexcept(expr)` 对拍：`move` 17、`move_if_noexcept` 5、`forward` 3，另 `fwd`/`forward` 5 项、`tag` 值/转换构造 5 项直接断言为真，tag 特征值 4 项；(3) C++98 实机：21 处声明（18 处入口 + 3 处 tag 构造）包进 `throw()` 包络函数调用（若体内抛出即 terminate，测试失败），并验证 `swap`/`exchange`/回退消费的异常确实传播；(4) 逐函数核对函数体无抛点（§3.3）；(5) X-1 跨模块组合探针：`x1_probe` 对拍 `std::function`（§3.5）。

## 2. C++14 异常规范清单与对照表

C++14 N4140：`move(T&&)` / `forward` 两载 / `move_if_noexcept(T&)` 均为**无条件 `noexcept`**（`[forward]`）；`swap` 类为 `noexcept(is_nothrow_move_constructible<T>::value && is_nothrow_move_assignable<T>::value)`，数组为 `noexcept(noexcept(swap(*a, *b)))`（`[utility.swap]`）；`exchange` **无** `noexcept` 规范（`[utility.exchange]`，Effects 为 `T old_val = std::move(obj); obj = std::forward<U>(new_val); return old_val;`）；`move_iterator` 无 `noexcept`（`[move.iterators]`）。GCC 6.4 对照：`move.h:76/87`（`forward`）、`:101`（`move`）、`:121`（`move_if_noexcept`）、`:135`（`addressof`）均带 `noexcept`；`move.h:179-180`（类 `swap`）、`:184`/`:202-206`（数组 `swap`，`__is_nothrow_swappable`）为条件 `noexcept`；`utility:251-255` 的 `exchange` 无 `noexcept`（`__exchange` 亦无）；`stl_iterator.h` 的 `move_iterator` 无 `noexcept`。`cxx14` 修复前 `move.hpp` 公开面 **0 处** `throw()`/`noexcept` 说明符（`throw;` 仅 `:515`/`:638` 载体回收重抛，非公开入口、不属本族）。`tag` 载体构造无 std 对应入口，但 `move()` 函数体调用之，且 GCC 6.4 `std::move` 为纯 cast（无抛）→ cxx14 载体构造语义上应不抛、标 `throw()`（X-1 同源，见 §3.5）。逐族对照：

| # | 家族 / 入口 | 位置（move.hpp） | C++14 / GCC 6.4 规范 | 修复前 cxx14 | 修复后 cxx14 | 判定 |
|---|---|---|---|---|---|---|
| 1 | `move(T&)` ① 平凡 → `T` | `:717-726`（声明 `:723`） | 无条件 `noexcept`（`move.h:101`） | 无规范（false） | `throw()`（true） | P0 → A |
| 2 | `move(T&)` ② 非平凡 → `tag<T>` | `:735-747`（声明 `:744`） | 同上 | 无（false） | `throw()`（true） | P0 → A |
| 3 | `move(const tag<T>&)` ③ | `:752-756`（声明 `:753`） | 扩展（GCC 源码转调形态，无 std 对应） | 无（false） | `throw()`（true） | 扩展，对齐不抛 |
| 4 | `move(const rvalue<T>&)` ④ | `:760-764`（声明 `:761`） | 扩展 | 无（false） | `throw()`（true） | 扩展，对齐不抛 |
| 5 | `move(T(&)[N])` ⑤ 四 cv 数组 | `:769-779`（声明 `:770/:773/:776/:779`） | 无条件 `noexcept`（`move.h:101` 模板覆盖数组） | 无（false） | `throw()`（true） | P0 → A |
| 6 | `move(const T&)` ⑥ | `:787-796`（声明 `:793`） | 扩展近似（std 返回 `const T&&`，本库 `const T&`） | 无（false） | `throw()`（true） | 扩展，对齐不抛 |
| 7 | `move(volatile T&)` ⑦ | `:802-812`（声明 `:809`） | 扩展近似（std 返回 `volatile T&&`） | 无（false） | `throw()`（true） | 扩展，对齐不抛 |
| 8 | `move(T&)` ⑧ 函数左值 | `:819-825`（声明 `:822`） | 扩展近似（std 返回 `Fn&&`） | 无（false） | `throw()`（true） | 扩展，对齐不抛 |
| 9 | `move_if_noexcept(T&)` | `:870-877`（声明 `:873`） | 无条件 `noexcept`（`move.h:121`） | 无（false） | `throw()`（true） | P0 → A |
| 10 | `fwd` 三载（tag/rvalue/裸左值） | `:894-910`（声明 `:895/:901/:907`） | 扩展（`forward` 的 tag/rvalue 形态） | 无（false） | `throw()`（true） | 扩展，对齐不抛 |
| 11 | `forward` 三载 | `:912-928`（声明 `:913/:919/:925`） | 无条件 `noexcept`（`move.h:76/87`） | 无（false） | `throw()`（true） | P0 → A |
| 12 | `swap(T&,T&)` 类/联合 | `:1180-1188`（声明 `:1185`） | 条件 `noexcept`（`move.h:179-180`） | 无（false） | 无（false） | **B-1**（§4） |
| 13 | `swap(T(&)[N],T(&)[N])` 数组 | `:1192-1202`（声明 `:1196`） | 条件 `noexcept`（`move.h:184/202-206`） | 无（false） | 无（false） | **B-1**（§4） |
| 14 | `exchange(T&, const T&)` | `:1211-1224`（声明 `:1212`） | **无** `noexcept`（`utility:251-255` 无） | 无（false） | 无（false） | A（与 C++14/GCC 6.4 一致；宿主漂移见 §4） |
| 15 | `exchange(T&, const tag<T>&)` | `:1310-1322`（声明 `:1311`） | 扩展（`std::exchange` 无 tag 重载） | 无（false） | 无（false） | 扩展（不标；抛透传） |
| 16 | `addressof`（platform） | `detail/platform/support/addressof.hpp:33` | 无条件 `noexcept`（`move.h:135`） | `throw()`（true） | `throw()`（true） | A（只读核对） |
| 17 | `move_iterator`（iterator） | `iterator.hpp:1214-1421` | 无 `noexcept`（`stl_iterator.h` 无） | 无（false） | 无（false） | A（只读核对） |
| 18 | `iter_swap`/`swap_ranges`（container） | `detail/container/algorithm.hpp:240`/`:253` | 无 `noexcept` | 无（false） | 无（false） | A（只读核对） |
| 19 | `tag(T&)` 值构造（含函数类型） | `:438-439`（声明 `:438`） | 扩展（GCC `std::move` 纯 cast；tag 只取址） | 无（false） | `throw()`（true） | **P0 同源（X-1）** |
| 20 | `tag(const tag<_Up>&)` 转换构造 | `:451-457`（声明 `:456`） | 扩展（派生→基类/cv 与 std 转换对齐） | 无（false） | `throw()`（true） | **P0 同源（X-1）** |
| 21 | `tag(tag_storage_tag, T*)` 存储构造（protected） | `:466` | 内部（rvalue 载体指向自身存储） | 无（false） | `throw()`（true） | 配套（仅存指针） |
| 22 | `tag<void>` 惰性特化 | `:479-483`（私有 `tag();`） | 扩展占位；不可构造 | 不可构造（无入口） | 不可构造（不加） | 不变（不标） |

> 注：`move` 的 8 个入口共 **11 个声明**（①1 + ②1 + ③1 + ④1 + ⑤数组 4 + ⑥1 + ⑦1 + ⑧1）；加上 `move_if_noexcept` 1、`fwd` 3、`forward` 3，std 对齐新增 `throw()` **18 处**；`tag` 载体构造 3 处（`:438`/`:456`/`:466`，X-1 同源）→ 合计 **21 处声明**。`tag` 无数组/cv/函数独立构造（函数类型由 `tag_address_of` 特化走内置 `&`，同一 `tag(T&)` 覆盖；cv/派生由转换构造覆盖）；`tag<void>` 私有默认构造不可构造、无入口。`rvalue`/`move_traits`/`make_rvalue*` 等其他扩展面未新增规范；`~rvalue` 等既有异常边界（契约 #4–#8）不变。

## 3. P0 修复

### 3.1 问题与证据

1. **声明层**：修复前 `move.hpp` 公开面 0 处 `noexcept`/`throw()`；而 C++14 对 `move`/`forward`/`move_if_noexcept` 均为无条件 `noexcept`，GCC 6.4 参考实现同样带 `noexcept`（`move.h:76/87/101/121`）。
2. **可观察属性**：algorithm 报告 §6 X-1/X-2 实测（`move_primitives_noexcept` 探针）`noexcept(cxx14::move(x))==0`、`noexcept(cxx14::move_if_noexcept(x))==0`，而 `noexcept(std::move(x))==1`、`noexcept(std::move_if_noexcept(x))==1`；本轮新增 C++14 对拍中 `move` 17 项、`move_if_noexcept` 5 项、`forward` 3 项在修复前均会因 `cxx14 false vs std true` 失败。C++14 泛型代码按 `noexcept(expr)` / `is_nothrow_*` 选路（`std::vector` 重定位、用户容器、`noexcept` 条件分支）时，会把本库 `move` 系列误判为可抛，落入拷贝/保守分支或直接编译期拒绝（如 `static_assert(noexcept(cxx14::move(x)))`）。
3. **契约矛盾**：`docs/test-contract/move.md` 行 #10–#18「异常保证」列均为「不抛」（#11–#17 的 B 是返回类型/形态边界，不是异常边界），声明却未表达，属契约与实现不一致。
4. **算法族联动**：algorithm 的 `move`/`move_backward` 等把"移动不抛"作为隐含前提；`is_nothrow_move_constructible` 类泛型适配也依赖该声明（本库容器用 `move_traits` 分派，故非自身 P0，但对外 C++14 可观察面不一致）。
5. **X-1 联动（functional 报告 X-1 行 271）**：functional 报告实测 `noexcept(cxx14::function(cxx14::move(f)))` 与 `noexcept(f = cxx14::move(f2))` 为 false，而 `std::function` 为 true；其 X-1 行指向 `move.hpp:436` 的 `tag(T&)` 构造与 `move(T&)` 载体链无 `throw()`。本模块组合探针（functional `610eb51f4` + 本模块）复现：仅修 18 处而 `tag` 构造未标时，X-1 两式已为 1（`tag` 构造发生在 `move` 的 `throw()` 函数体内，其自身规范不进入该表达式）；但 `noexcept(cxx14::tag<CF>(f))`、`noexcept(tag<Base>(tag<Derived>(d)))`、`is_nothrow_constructible<tag<CF>, CF&>` 仍为 0，且 `move` 的 `throw()` 体内调用无规范构造、契约“tag 构造不抛”与声明不一致。故 3 处 `tag` 构造按 P0 同源补齐（§3.5）。

### 3.2 根因与修法

- **根因**：1.1.4 头注释（原行 29–32）"noexcept/constexpr 不模拟"把 **无条件 `noexcept`** 与 **条件 `noexcept`** 合并省略；未区分"函数体天然不抛、可直接 `throw()`"与"依赖类型 trait 的条件 `noexcept`、C++98 无法表达"。前者是 1.1.5 属性族中必须对齐的 A 面，后者才是 B。
- **修法**：只给 21 处**声明**补 ` throw()`（C++98 的 `noexcept(true)`；18 处 std 对齐 + 3 处 `tag` 载体构造），不改函数体、返回类型、重载集合、可调用性；数组返回引用的声明用 `inline T (&move(T (&x)[N]) throw())[N]` 语法（C++98/C++14 双档验证通过）；不使用 `noexcept` 关键字，保持 C++98 编译。同步注释：头注释改为“无条件 noexcept 以 throw() 对齐（含 tag 载体构造）；条件 noexcept 不模拟（swap 省略登记 B）；exchange 按 C++14 无规范”；`move_if_noexcept`、`fwd`/`forward`、`tag` 构造与 `tag<void>` 注释同步。**未改动**：`rvalue`、`move_traits`（含默认 `nothrow_move` 逻辑）、`make_rvalue*`、`swap`（B）、`exchange`（C++14 无规范）、`tag<void>` 私有构造。
- **21 处清单**：`move` ①`:723`、②`:744`、③`:753`、④`:761`、⑤数组 `:770/:773/:776/:779`、⑥`:793`、⑦`:809`、⑧`:822`；`move_if_noexcept :873`；`fwd :895/:901/:907`；`forward :913/:919/:925`；`tag` 值构造 `:438`、转换构造 `:456`、存储构造 `:466`。

### 3.3 `throw()` 安全性论证（为何不会把合法异常引向 terminate）

逐函数核对函数体（`move.hpp` 修复后行）：

- `move` ① `:723-726`（声明 `:723`，体 `:725`）：`return x;`（平凡类型副本，编译器生成，无用户代码）。
- `move` ② `:744-747`（声明 `:744`，体 `:746`）：`return tag<T>(x);`——`tag<T>` 构造（`:438-466`，含 `:456-466` 转换构造）只做 `tag_address_of<T>::get(v)`（走 `addressof` 绕 `operator&`；`addressof` 在 `addressof.hpp:33` 已 `throw()`；函数类型走内置 `&`）与指针赋值，无分配、无用户代码。
- `tag` 值构造 `:438-439`、转换构造 `:451-457`、存储构造 `:466`（X-1 同源）：值构造只取址；转换构造仅编译期 `is_convertible` 判定（`Derived*`→`Base*` 等）+ 同样取址；存储构造仅存指针。三者均无分配、无用户代码（X-1 证据见 §3.5）。
- `move` ③ `:753-756`：`return t;`（`tag<T>` 复制，单指针，隐式拷贝构造不抛）；④ `:761-764`：`return tag<T>(r.get());`（同上取址构造）。
- `move` ⑤ `:770/:773/:776/:779`：返回数组引用（no-op），无调用。
- `move` ⑥ `:793-796` / ⑦ `:809-812` / ⑧ `:822-825`：返回 const / volatile / 函数引用，无调用。
- `move_if_noexcept` `:873-877`：`move_if_noexcept_impl<true>::apply` 返回 `tag<T>(x)`（取址），`<false>` 返回 `const T&`；分派只读 `move_traits<T>::nothrow_move`（编译期常量）。
- `fwd` `:894-910`（`:895/:901/:907`）：`tag<T>(t.get())` / `tag<T>(r.get())` / 返回 `const P&`，均取址/引用；`forward` `:912-928`（`:913/:919/:925`）：`fwd(t)` / `fwd(r)` / 返回 `const P&`（`fwd` 只返回 tag 或引用），无抛点。

即 21 处均为纯打标/引用返回/编译期分派，调用点不存在可抛的用户代码；与 GCC 6.4 同函数 `noexcept` 一致。C++98 侧由 `throw()` 包络直接实证：`run_unconditional_family() throw()` 逐一调用 18 处入口、`run_tag_carrier_family() throw()` 包络 3 处 tag 构造，若任何一处抛出即 `std::terminate`（测试不会通过），实测通过。

### 3.4 修复前后对照与回归

| 证据 | 修复前 | 修复后 |
|---|---|---|
| `noexcept(cxx14::move(x))`（平凡/数组/tag 等 17 项） | false | true（== std true） |
| `noexcept(cxx14::move_if_noexcept(x))`（5 项） | false | true（== std true） |
| `noexcept(cxx14::forward<T>(...))`（3 项） | false | true（== std true） |
| `fwd`/`forward` 5 项显式断言 | false | true |
| `tag` 值/转换构造 5 项（`noexcept(tag<T>(x))` 等） | false | true |
| `is_nothrow_constructible<tag<Tagged>, Tagged&>` / 转换构造特征 | false | true（`is_constructible`/`is_convertible` 不变） |
| X-1 组合式 `noexcept(CF(cxx14::move(f)))` / 赋值（functional `610eb51f4`） | false | true（== std true；根因 `move` 缺 `throw()`） |
| `move` 声明层 grep | 0 处 `throw()`/`noexcept` | 21 处 `throw()`，0 处 `noexcept` 说明符 |
| 语义 | 打标不搬空（101 保留）；消费搬空（源 −1→101） | 不变（`UnconditionalEntriesDoNotThrow` 逐项断言） |
| 异常传播（C++98） | swap/exchange/move_if_noexcept 回退透传 | 不变（`propagate_cxx98` 22/22；新单测 10 项 `EXPECT_THROW`） |

**边界/负向**：未改负向用例与可调用性；`throw()` 不参与重载决议（C++98 函数类型异常规范不影响重载/转换），`tests/negative/move/` 12 项未改并复跑 `--filter move` 全 PASS（28 项匹配 0 FAIL，含 `neg_swap_scalar_rejected`、`neg_tag_implicit_conversion` 等）；`rvalue` 的 `throw;`（`:515`、`:638`，堆壳回收后重抛，契约 #5/#6）与新增 21 处入口无调用关系，行为不变。`tag` 构造补 `throw()` 后 `is_convertible<Tagged&, tag<Tagged>>` 仍为 0（explicit 未变）、`is_constructible` 仍为 1，`tag<void>` 仍不可默认构造。

### 3.5 X-1 跨模块专题：`function` 的 tag 载体链、`tag` 构造与 B-2

（lead m00869 要求评估；functional 报告 X-1 行 271、B-2 行 191；未改 functional 头文件，由 functional 分支 `610eb51f4` 自行修复。）

**证据链（`$PB/x1_probe.cpp`，C++14；`CF=cxx14::function<int()>`，`SF=std::function<int()>`；输出见 `x1_probe.before_tag_throw.txt` / `x1_probe_combined.txt` / `x1_probe_moveonly.txt`）**：

| 表达式 / 特征 | 仅 move 18 处（tag 未标；+functional `610eb51f4`） | move 18+3 处（+functional `610eb51f4`，最终） | move 18+3 处 + 旧 functional（`84acc17ae`） | std 对照 |
|---|---|---|---|---|
| `noexcept(cxx14::move(f))` | 1 | 1 | 1 | 1 |
| `noexcept(CF(cxx14::move(f)))` | 1 | 1 | **0** | 1 |
| `noexcept(f = cxx14::move(f2))` | 1 | 1 | **0** | 1 |
| `noexcept(cxx14::tag<CF>(f))` | **0** | 1 | 1 | — |
| `noexcept(tag<Base>(tag<Derived>(d)))` | **0** | 1 | 1 | — |
| `is_nothrow_constructible<tag<CF>, CF&>` | **0** | 1 | 1 | — |
| `is_nothrow_constructible<CF, tag<CF>>` | 1 | 1 | **0** | 1 |
| `is_constructible<tag<CF>, CF&>` / `is_convertible<CF&, tag<CF>>` | 1 / 0 | 1 / 0 | 1 / 0 | — |
| `is_nothrow_move_constructible<CF>`（std::/cxx14::）/ move_assignable / `is_nothrow_constructible<CF, CF&&>` | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 0 / 0 / 0 / 0 | 1 / 1 / 1 / 1 |

- **根因拆解**：X-1 两条残余表达式 `noexcept(CF(cxx14::move(f)))`、`noexcept(f = cxx14::move(f2))` 由 **`move(T&)` 缺 `throw()`** 直接造成——`noexcept(expr)` 计入实参求值（实测 `noexcept(f(g()))` 在 `g` 可抛时为 false），而 `tag` 构造发生在 `move` 的 `throw()` 函数体内，其自身规范不进入这两式；仅修 18 处即令两式转 1（表中第 2 列）。
- **哪些 move 入口应加 `throw()`**：(a) 18 处 std 对齐入口（§3.2 清单）；(b) `tag` 载体构造 **3 处**：公开 `tag(T&)` `:438`、公开转换构造 `:456`、protected 存储构造 `:466`。理由：`move` 的 `throw()` 体内调用它们，声明须与契约“tag 构造不抛”一致；且直观察觉 `noexcept(tag<T>(x))`/`is_nothrow_constructible<tag<T>, T&>` 修复前误判为 false。(c) `tag<void>` `:479-483` 私有默认构造不可构造、**无入口**，不加 `throw()`（`is_default_constructible<tag<void>>` 仍为 false）。(d) 数组/函数/cv：`move` 侧已由 ⑤ 四 cv 数组、⑧ 函数、⑥/⑦ cv 覆盖；`tag` 侧无独立数组/cv/函数重载——函数类型由 `tag_address_of` 特化走内置 `&`、同一 `tag(T&)` 覆盖，cv/派生由转换构造覆盖 → **无遗漏入口**。
- **SFINAE/重载/调用兼容**：异常规范不参与函数重载决议/签名（C++98 `[dcl.fct]`、C++14 `[except.spec]`）；`tag` 构造仍 `explicit`（`is_convertible<Tagged&, tag<Tagged>> == 0`）、`is_constructible == 1`，重载集合未增删；数组返回引用声明 `inline T (&move(T (&x)[N]) throw())[N]` 两档编译通过；12 个 `move/` 负向复跑全 PASS，14 个 move 测试目标全 PASS；`is_nothrow_*` 仅新增真值（tag 值/转换构造、载体链），不改变可用性/重载选择。
- **与 `move_traits` 契约一致**：`move_traits<T>::nothrow_move` 仍默认取 `has_tag_ctor<T>::value`（检测构造存在性，不读 noexcept；未改）；`move_if_noexcept` 分支逻辑未改。修复前 `tag` 构造“契约不抛”却无 `throw()` 是契约与声明不一致；补齐后一致。用户自定义 tag 构造若实际抛出属契约 #4–#8 违约（`move_if_noexcept` 注释已载），不在本次 P0 范围。
- **B-2（functional 登记，非 move 修复面）**：C++98 载体形态无真实 `T&&` 移构，`CF&&` 绑定 `const CF&` 拷贝构造（非 noexcept），故 `is_nothrow_move_constructible<CF>`/`is_nothrow_move_assignable<CF>`/`is_nothrow_constructible<CF, CF&&>` 恒 0 vs `SF` 1（组合探针实测，与 functional 报告一致）。`is_nothrow_constructible<CF, tag<CF>>` 组合后 1/1；`noexcept(CF(cxx14::move(f)))`、赋值 1/1。move 侧只用 `tag` 载体（契约 #20/#22，1.1.4 已登记），不引入 `T&&` 移构；B-2 归 functional 载体形态，**不作为 move 的 P0/P1**。

## 4. P1/B 登记与参考边界

### B-1：`swap` 类/联合与数组的条件 `noexcept` 省略（P1/B）

- **C++14 规范**：类 `swap(T&,T&)` 为 `noexcept(is_nothrow_move_constructible<T>::value && is_nothrow_move_assignable<T>::value)`；数组 `swap(T(&)[N],T(&)[N])` 为 `noexcept(noexcept(swap(*a, *b)))`（GCC 6.4：`move.h:179-180`；数组 `:184`/`:202-206` 用 `__is_nothrow_swappable<_Tp>::value`）。
- **cxx14 现状**：两重载均**不写**异常规范（`move.hpp:1180-1188`、`:1192-1202`），C++14 下 `noexcept(cxx14::swap(...))` 恒为 false；函数体内 `swap_one`/`swap_dispatch`/`element_swap_dispatch` 在 tag 移动三交换、拷贝回退交换中有可抛点（T 的拷贝/赋值/自定义 swap 可抛），异常按契约 #20/#21 透传，不 terminate。
- **省略理由**：C++98 无 `noexcept(expr)` 运算符、无 `is_nothrow_move_constructible`/`is_nothrow_move_assignable`/`is_nothrow_swappable`；`move_traits<T>::nothrow_move` 是**逐类人工申报**，不能对任意 T（含数组递归、ADL `swap`、成员 `swap` 优先级）等价推导条件；写无条件 `throw()` 会令抛异常 T 的 swap 直接 terminate（违反红线）；写动态 `throw(T…)` 不新增。故按审查范围默认策略"条件 `noexcept` 省略 + 登记 B"。
- **实测差异（`noexcept(cxx14::swap)` vs `noexcept(std::swap)`）**：

| 实参 | cxx14 | std（GCC 6.4/C++14 语义） | 说明 |
|---|---|---|---|
| NothrowCopy 类（拷贝 ctor/assign `noexcept`） | false | **true** | 可观察差异：std 走类 `swap` 条件 noexcept |
| NothrowCopy 数组 | false | **true** | 同上（数组递归） |
| NothrowTagged 类（tag 移动 ctor/assign `noexcept`） | false | **true** | std 以 is_nothrow_move_constructible/assignable 判定 |
| `int[3]` 数组 | false | **true** | std 数组条件经 `is_nothrow_swappable<int>` |
| ThrowingCopy 类 / 数组 | false | false | 一致 |
| Tagged 类（tag 移动可抛） | false | false | 一致 |

- **风险与边界**：`noexcept(cxx14::swap(...))` 保守为 false，方向安全（不会 terminate）；依赖 `noexcept(swap)` 的泛型代码会退到拷贝/移动或其它分支，不改变结果语义（swap 本身仍可用，异常透传）；与 1.1.4 已登记 B/C 边界一致（`swap` 属"类/联合 + 数组"，标量/指针为既有 C 类 #27）。C++14 测试对 7 组实参断言 cxx14 false + std true/false 对照（4 项 documented diff），探针同口径。

### B-2（functional 登记，非 move 修复面）：C++98 载体无真实 `T&&` 移构

- **现象**：组合探针中 `std::is_nothrow_move_constructible<CF>`、`cxx14::is_nothrow_move_constructible<CF>`、`std::is_nothrow_move_assignable<CF>`、`std::is_nothrow_constructible<CF, CF&&>` 均为 0，而 `std::function` 为 1；`noexcept(CF(std::declval<CF&&>()))` 亦为 0。
- **原因**：C++98 无右值引用，`CF&&` 在 C++14 档绑定 `const CF&` 拷贝构造（非 `noexcept`）；`CF` 的 `function(const tag<function>&) throw()` 只消费 `tag`，不改变 `CF&&` 的重载选择。move 模块按 1.1.4 契约 #20/#22 返回 `tag<T>` 载体而非 `T&&`，属已登记形态边界。
- **归属**：functional 报告 B-2 已登记；本次 X-1 修复后 `is_nothrow_constructible<CF, tag<CF>>` 与 `noexcept(CF(cxx14::move(f)))` 均为 1（组合树），B-2 四项特征仍 0 vs std 1（属载体形态，不是 move 入口规范缺失）。move 不新增 B；若未来 C++14 档为 `function` 增加真实 `function(function&&) throw()` 等另立评审。

### 参考边界：`exchange` 无 `noexcept`（A；附宿主漂移说明）

- C++14 N4140 `[utility.exchange]`：`template <class T, class U = T> T exchange(T& obj, U&& new_val);` **无** `noexcept` 说明符；GCC 6.4 `utility:251-255` 实现亦无（`__exchange` 亦无）。cxx14 `exchange` 两入口（`:1212`、`:1311`）均无规范 → **A**（与 C++14/GCC 6.4 一致）。
- **宿主漂移**：宿主 libstdc++ 13.3 `/usr/include/c++/13/utility:97-100` 在 C++14 模式给 `std::exchange` 加了条件 `noexcept(__and_<is_nothrow_move_constructible<_Tp>, is_nothrow_assignable<_Tp&, _Up>>::value)`（DR/实现演进）。实测宿主对 `int`、NothrowCopy、NothrowTagged 返回 true，而 GCC 6.4 无规范 → 若直接与宿主 `std::exchange` 做 `noexcept` 对拍会出现 3 项 mismatch。**口径**：以 C++14 标准 + vendored GCC 6.4 为参考，cxx14 保持无规范（false），不跟随宿主；后续 C++14 对拍不应把 `exchange` 与宿主 std 直接比较（P2-3）。
- 既有 C 类边界未变：#27 `swap` 标量/指针不提供（负向 `neg_swap_scalar_rejected.cpp` 固化）；`exchange` 无 tag 入口的 std 对应等见 1.1.4 报告 B-1..B-9；本轮未新增 C。

## 5. P2 与测试补充

- **P2-1（已补测试）**：本模块此前无 C++14 异常规范对拍、无 C++98 异常传播单测（1.1.4 测试偏语义/契约）。新增：
  - `tests/cxx14/move/move_cxx14_noexcept_test.cpp`（441 行，7 TEST、72 EXPECT、4 `static_assert`）：`static_assert(CXX14_TEST_STD_LEVEL >= 201402L)`；25 项 `CHECK_NOEXCEPT_EQ`（`move` 17、`move_if_noexcept` 5、`forward` 3）、5 项 `fwd`/`forward` 为真、14 项 `swap` 边界（7 组 cxx14 false + std true 4/false 3）、6 项 `exchange` cxx14 false（不 host 对拍）、5 项抛传播（swap CopyThrow 类/数组、TagThrow 类；exchange CopyThrow 拷贝入口、ThrowTag tag 入口）、1 项函数入口运行时（`free_function`，顺带避开 clang `-Wunneeded-internal-declaration`）；新增 `TagCarrierConstructorsNoexcept` 16 项：5 项 tag 值/转换构造 `noexcept` 为真、1 项 `tag<void>` 不可默认构造、5 项 move→载体链（`noexcept(cxx14::move(carrier))`、`CarrierLike(cxx14::move(carrier))`、赋值、`is_nothrow_constructible/assignable<CarrierLike, tag<CarrierLike>>`）、4 项 tag 特征值（`is_nothrow_constructible`、`is_constructible`、`is_convertible==0`、转换构造特征）、1 项 B-2 载体特征（`is_nothrow_move_constructible<CarrierLike>==false`）；3 项 `static_assert` 校验 `move_traits<T>::nothrow_move`（Tagged=1、DeclaredFallback=0、int=0）。
  - `tests/unit/move/exception_propagation_test.cpp`（401 行，5 TEST、25 EXPECT）：`run_unconditional_family() throw()` 包络 18 处入口、`run_tag_carrier_family() throw()` 包络 3 处 tag 构造（X-1）；`SwapPropagatesExceptions`（5 项 EXPECT_THROW + 3 项值断言）、`ExchangePropagatesExceptions`（4 项 EXPECT_THROW + 3 项值断言，含 tag 入口 `exchange(obj, move(obj))` 得 9/源 −1）、`MoveIfNoexceptDefersCopyToConsumer`（const 引用回退 + 消费者拷贝抛）、`UnconditionalEntriesDoNotThrow`（打标/消费语义与 -1→101）、`TagCarrierConstructorsDoNotThrow`（值 21/源 −1、31/−1）。
- **P2-2（文档同步，未改）**：`docs/API分析/api-comparison/move.md:101-102` 旧结论只列返回形态/源状态/exchange 载体/move_if_noexcept 判定来源，未记录"无条件 noexcept 缺失（1.1.5 已修）/条件 noexcept 省略（B-1）/exchange 宿主漂移"；`docs/API分析/14-move.md:14,25,35` 未提异常规范对齐；建议 1.1.5 汇总时统一补注（本模块写入范围仅 `docs/验证/1.1.5/move.md`，未改 API 分析文档）。
- **P2-3（宿主漂移基线）**：见 §4 `exchange`；建议 1.1.5 五机/后续对拍脚本将 `exchange` 从 `noexcept(cxx14)==noexcept(std)` 的强对拍中排除，或固定以 GCC 6.4 为参考；本模块测试只断言 cxx14 false。补 `tag` 构造 `throw()` 后，`std::exchange(nt1, tag<NothrowTagged>(nt2))` 的 std 侧变为 true、cxx14 tag 入口仍 false（tag-as-U documented diff，见 §7.4），属同一 P2-3 口径。
- **P2-4（扩展面说明）**：`tag`/`rvalue`/`move_traits` 无 C++14 std 对应；本轮仅 `tag` 载体构造 3 处按 X-1 同源补 `throw()`（值/转换/存储构造；`tag<void>` 不可构造不加），其余扩展面未加规范：`rvalue` 拷贝/赋值/析构按契约 #5–#8 吞下 destroy 违约并管理 `_M_live`，`throw;` 仅 `:515/:638` 堆壳回收后重抛，行为未变；`~rvalue` 析构可调用用户代码（异常吞下）。`tag` 构造/赋值契约“不抛”现与声明一致；用户自定义 tag 构造若实际抛出仍属契约违约。`move_iterator`（iterator 归属，`iterator.hpp:1214-1421`，0 处规范，与 C++14 一致）与 `iter_swap`/`swap_ranges`（container 归属，`detail/container/algorithm.hpp:240/:253`，0 处规范）只读核对，未改。

## 6. 跨模块发现

1. **algorithm 报告 §6 X-1（`move` 缺无条件 noexcept，候选 P0）**：本模块已修（`move` 11 载 `throw()`，另 X-1 同源 3 处 tag 构造）；algorithm 报告 §6 的 `move_primitives_noexcept` 探针中 `move(C)`/`move(int)` 两项应转为 true==true。**关闭**（本模块未改 algorithm 文件，由 lead 汇总时在 §6 标注关闭即可；与 functional 报告 X-1 的联动见 §3.5/§6 第 9 条）。
2. **X-2（`move_if_noexcept` 缺无条件 noexcept，候选 P0）**：本模块已修（`:873`）；探针 `move_if_noexcept`/`move_if_noexcept_class` 两项应转为 true==true。**关闭**。
3. **X-3（`swap` 类/数组缺条件 noexcept，候选 B）**：落为 **B-1**（§4）；探针 `swap_class`/`swap_array` 两项仍为 mismatch，按 B 记录（非 P0）。注：algorithm 探针中的 `swap_class` 用平凡可拷贝类（trivially copyable 的 Gen 类）std true/cxx14 false，属 B-1 覆盖范围（三次拷贝可抛；cxx14 无规范）。
4. **X-4（`swap` 标量/指针无重载）**：既有契约 #27 C 类，负向 `neg_swap_scalar_rejected.cpp` 固化，非本轮范围，不新增。
5. **iterator**：`move_iterator`（`iterator.hpp:1214-1421`）0 处 `noexcept`/`throw()`，与 C++14 `[move.iterators]` 无 `noexcept`、GCC 6.4 `stl_iterator.h` 无 `noexcept` 一致；`__make_move_if_noexcept_iterator` 类内部 helper 亦无规范（与 GCC 6.4 一致）；未改。**跨模块无新增动作**。
6. **container**：`detail/container/algorithm.hpp:240/:253` 的 `iter_swap`/`swap_ranges` 0 处规范（与 algorithm 报告 C++14 无 `noexcept` 一致）；`algorithm.hpp:973-1013` 的 `move`/`move_backward` 已由 algorithm 报告核对（0 处规范）；未改。
7. **platform**：`addressof.hpp:33` 已有 `throw()`，与 `move.h:135` 一致（本轮 `move` ②③④⑧/`fwd` 取址依赖它，正向佐证）；未改。**共享文件均未改动**；无归属争议。
8. **其它模块依赖**：`cxx14::exchange` 仅 `move.hpp` 定义，其它模块（utility 等）使用 tag/rvalue/exchange 时按既有异常语义；本轮只加 `throw()` 声明，不改变任何可抛边界 → 无连带修改。
9. **functional 报告 X-1（`tag` 载体构造 + move 载体链无 `throw()`，候选 P0）与 B-2**：X-1 与本模块直接相关，已评估并修复——X-1 两式根因是 `move(T&)` 缺 `throw()`（18 处内）；`tag` 载体构造 3 处（`:438`/`:456`/`:466`）按 P0 同源补齐（§3.5）。组合探针（本模块 + functional `610eb51f4`）X-1 三式 1/1/1 与 std 一致；move-only 树（旧 functional）剩余 `CF(move(f))`=0 由 functional 的 `function(tag)` 构造规范决定，`610eb51f4` 已补 `throw()`。**关闭**。B-2（`is_nothrow_move_*<CF>` 0 vs std 1 等）归 functional 载体形态，非 move 修复面（§3.5/§4）；未改 functional 头文件。

## 7. 验证命令与结果

环境：`g++ 13.3.0`、`clang++ 18.1.3`、`cmake 3.28.3`、`nproc=8`；worktree `/home/honor/桌面/tmp/cxx14-115-worktrees/move`（分支 `ver115/move`，基线 `84acc17ae`）；探针/构建目录 `PB=/home/honor/桌面/tmp/cxx14-115-probes/move`。按 lead 要求串行、`-j2`、长命令后台执行，未跑全量。

1. **声明层核对**：
   ```
   grep -nE 'throw[[:space:]]*\(|noexcept' include/cxx14/move/move.hpp
   ```
   结果：命中 45 行 = 28 行含 `throw()`（**21 处声明**：438,456,466 + 723,744,753,761,770,773,776,779,793,809,822,873,895,901,907,913,919,925；7 行注释：30、437、450、465、477、841、892）+ 17 行仅含 `noexcept`（注释/标识符，**0 处说明符**）；`throw;` 2 处（515、638）。`include/cxx14/move/detail/*.hpp`、`iterator.hpp`、`detail/container/algorithm.hpp`：0 处 `throw()`/`noexcept`。
2. **配置/构建/运行**：
   ```
   cmake -S . -B "$PB/build" -DCMAKE_BUILD_TYPE=Debug
   cmake --build "$PB/build" -j2 --target cxx14_test_unit_move_exception_propagation_test cxx14_test_cxx14_move_move_cxx14_noexcept_test
   ctest --test-dir "$PB/build" -R "unit_move_|cxx14_move_" --output-on-failure -j2
   ```
   结果：14 个 move 归属目标（12 既有 + 2 新）；`100% tests passed, 0 tests failed out of 14`（新增 `#178 cxx14_test_unit_move_exception_propagation_test`、`#319 cxx14_test_cxx14_move_move_cxx14_noexcept_test`；既有 `#177/#179–#188/#318` 全通过）。新测试：C++14 **7/7** PASSED（`[  PASSED  ] 7 tests.`），C++98 **5/5** PASSED。
3. **严格档编译（4 组合，均 `-O2 -Wall -Wextra -Werror -pedantic-errors`）**：
   ```
   g++     -std=c++98 -I include -I tests -isystem third_party/googletest/include -isystem third_party/googletest -c tests/unit/move/exception_propagation_test.cpp -o "$PB/obj/cxx98_gcc.o"
   clang++ -std=c++98 ...（同上）
   g++     -std=c++14 -DCXX14_TEST_STD_LEVEL=__cplusplus ... -c tests/cxx14/move/move_cxx14_noexcept_test.cpp -o "$PB/obj/cxx14_gcc.o"
   clang++ -std=c++14 ...（同上）
   ```
   结果：4 组合全部 exit 0、零告警（clang++ C++14 曾因 `free_function` 未使用报 `-Wunneeded-internal-declaration`，补 `EXPECT_EQ(2, free_function(1))` 后通过；C++98 转换构造声明曾触发 `-Wvexing-parse`，加一对括号消歧后通过）。
4. **探针 `noexcept_matrix`（C++14 对拍矩阵）**：
   ```
   g++ -std=c++14 -O0 -Wall -Wextra -I include "$PB/noexcept_matrix.cpp" -o "$PB/noexcept_matrix" && "$PB/noexcept_matrix"
   ```
   结果：`checks=43 mismatches=0 documented_diff=8`。43 项 = `move` 17 + `move_if_noexcept` 5 + `forward` 3 + `fwd`/`forward` 正向 5 + `swap` 7 组 14 断言（cxx14 恒 false；std true 4：NothrowCopy 类/数组、NothrowTagged 类、int 数组）+ `exchange` 6（cxx14 恒 false；std true 4：int、NothrowCopy、NothrowTagged，以及 `exchange(nt1, tag<NothrowTagged>(nt2))`）。8 项 documented diff = `swap` 4（B-1）+ `exchange` 4（宿主漂移 3 + tag-as-U 1：`std::exchange` 模板把 `cxx14::tag` 当 `U&&`、`NothrowTagged&` 可由 tag 赋值且 `tag` 构造补 `throw()` 后实参求值不抛 → std 侧 true；cxx14 tag 入口按设计无规范仍 false）；`move`/`move_if_noexcept`/`forward`/`fwd` 家族 0 mismatch。注：tag 构造补 `throw()` 前该矩阵为 7 项 documented diff（tag-as-U 行因 `tag` 构造可能抛而 std 侧也为 false）；补后转 8，属预期新增的可观察点，已在测试/报告固化（非 mismatch）。
5. **探针 `propagate_cxx98`（C++98 异常传播）**：
   ```
   g++ -std=c++98 -O0 -Wall -Wextra -I include "$PB/propagate_cxx98.cpp" -o "$PB/propagate_cxx98" && "$PB/propagate_cxx98"
   ```
   结果：零告警编译；`passed=22 failed=0`（throw() 包络 1；move 语义 3；swap 5 抛 + 3 值；exchange 4 抛 + 4 值；move_if_noexcept 回退 2）。
6. **X-1 组合探针（move × functional 跨模块）**：
   ```
   cp include/cxx14/move/move.hpp "$PB/x1_include/cxx14/move/move.hpp"   # functional 610eb51f4 的 include 树 + 本模块 move.hpp
   g++ -std=c++14 -Wall -Wextra -I "$PB/x1_include" "$PB/x1_probe.cpp" -o "$PB/x1_probe_combined" && "$PB/x1_probe_combined" > "$PB/x1_probe_combined.txt"
   g++ -std=c++14 -Wall -Wextra -I include "$PB/x1_probe.cpp" -o "$PB/x1_probe_moveonly" && "$PB/x1_probe_moveonly" > "$PB/x1_probe_moveonly.txt"
   ```
   结果见 §3.5 表：组合树 `noexcept(CF(cxx14::move(f)))` / `noexcept(f = cxx14::move(f2))` = 1/1（== std 1/1）；`noexcept(tag<CF>(f))`、转换构造、`is_nothrow_constructible<tag<CF>, CF&>` = 1；move-only 树（旧 functional）X-1 两式 = 0/0（残余归 functional `function(tag)` 构造规范，已由 `610eb51f4` 补）；`is_nothrow_move_constructible<CF>` 等 B-2 特征两树均为 0 vs SF 1。三份输出：`x1_probe.before_tag_throw.txt`（仅 move 18 处）、`x1_probe_combined.txt`、`x1_probe_moveonly.txt`。
7. **负向复跑（零改动验证）**：
   ```
   python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --filter move
   ```
   结果：`小结：28 项，FAIL 0 项`（`move/` 12 项全 PASS，另 16 项为路径含 `move` 的 type_traits/utility 用例，亦 PASS）；`throw()` 未改变 SFINAE/重载/编译拒绝行为（`neg_swap_scalar_rejected`、`neg_tag_implicit_conversion`、`neg_move_temp_object_rejected` 等）。
8. **源码 diff 核对**：`git diff --stat` → `include/cxx14/move/move.hpp | 58 ++++++-----`，`1 file changed, 31 insertions(+), 27 deletions(-)`；`git diff --check` 干净；报告写入 `docs/验证/1.1.5/move.md`；新测试 2 文件（C++14 441 行 / C++98 401 行）。
9. **未跑项**：全量 329 项 ctest（lead 要求不全量；move 归属 14 项已全跑）；负向未跑全量集合（仅 `--filter move`，其余模块未改）；五机验证由 lead 统一做。

## 8. 风险、边界与遗留

- **P0 遗留**：无（21 处声明已与 C++14 无条件 `noexcept`/GCC 6.4 参考及“tag 构造不抛”契约对齐；函数体无抛点，C++98 探针与 `throw()` 包络实证不 terminate；X-1 组合式 1/1 与 std 一致）。
- **B-1 风险**：`noexcept(cxx14::swap(...))` 保守 false（条件 `noexcept` 在 C++98 不可表达）；仅影响依赖 `noexcept(swap)` 的泛型分支，不影响 swap 可用性与异常传播；待未来 C++14 档或类型 traits 引入后再评估是否升级。
- **B-2（functional 登记）**：`is_nothrow_move_constructible<CF>`/`is_nothrow_move_assignable<CF>`/`is_nothrow_constructible<CF, CF&&>` 恒 0 vs `std::function` 1，源于 C++98 载体形态（`CF&&` 绑 `const CF&` 拷贝构造，非 noexcept）；move 侧不新增 B，`is_nothrow_constructible<CF, tag<CF>>` 与 `noexcept(CF(cxx14::move(f)))` 已闭合（§3.5）。
- **参考漂移**：宿主 libstdc++ 13 的 `std::exchange` 条件 `noexcept` 与 GCC 6.4/标准不同；本模块按标准+GCC 6.4 保持无规范；对拍矩阵中 `exchange`/tag-as-U 4 项为 documented diff（P2-3）。
- **扩展面**：`tag` 载体构造 3 处已按 X-1 同源补 `throw()`；`tag<void>` 不可构造不加；`rvalue`/`move_traits`/`make_rvalue*` 等无 std 对应，未新增规范；`rvalue`/`move_traits` 的异常边界维持 1.1.4（契约 #4–#8）未改；用户自定义 tag 构造若实际抛出属契约违约（非本轮 P0）。
- **未做**：未改其它模块文件、未改契约/API 分析/负向/测试基建（`functional` 头文件未动，由 functional 分支 `610eb51f4` 自行修复）、未跑全量/五机；algorithm 报告 §6 的 X-1/X-2/X-3 与 functional 报告 X-1/B-2 的汇总状态由 lead 统一处理（本报告 §3.5/§6 已给证据与结论）。

> **五机汇总轮补充（2026-12-19）**：`tests/unit/move/exception_propagation_test.cpp` 与 `tests/cxx14/move/move_cxx14_noexcept_test.cpp` 中 4 处 `throw boom(); return *this;` 的不可达 `return *this;` 已删除（MSVC `/W4 /WX` C4702 → C2220；C++98 尾 throw 合法，无行为/断言变化）。其余验证不变。

## 9. 铁面测试整改（1.1.5 G6，2026-12-19）

按 `docs/铁面测试规范.md`：测试不得引用 `CXX14_TEST_*`/能力/档位/平台/配置宏或 std oracle（C++14 目录允许 std 对拍，但 C++14 自检不得依赖配置宏）。

- `tests/cxx14/move/move_cxx14_noexcept_test.cpp`：`static_assert(CXX14_TEST_STD_LEVEL >= 201402L, ...)` 改为纯 C++14 语言设施自检（`constexpr sum_to_six()` 循环体为 C++14 新增，旧标准模式编译即失败；不依赖配置宏）；其余 noexcept 对拍断言不变（原已无条件）。
- `tests/unit/move/**`、`tests/regression/move/**`：扫描无禁用宏、无 std oracle，未改（含 §8 五机补充的不可达 `return *this;` 清理已在基线）。
- 验证：move 模块 14 项用例（unit 12 + cxx14 2）在 g++ 13.3.0 与 clang++ 18.1.3 的 G6 范围 94 目标 ctest 中全部通过；`test_purity --gate` 8 项 0 FAIL；`check_test_includes` PASS。
- 残留：§8 B-1（条件 noexcept 保守 false）、B-2（functional 跨模块，已由 `610eb51f4` 闭合并保留登记）不变；本轮无新增 B。
