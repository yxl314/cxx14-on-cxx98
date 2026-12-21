# cxx14 1.1.5 chrono 模块审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / throw() 申报与真实性）** |
| 模块 | `chrono`（公开头 `include/cxx14/chrono/chrono.hpp` 1276 行、`ratio.hpp` 726 行；本模块 **0 处** noexcept 申报缺口） |
| worktree / 分支 | 审计：`/home/honor/桌面/tmp/cxx14-115-worktrees/chrono` @ `ver115/chrono`（基线 `84acc17ae`）；铁面测试整改：`/home/honor/桌面/tmp/cxx14-iron-worktrees/g2` @ `ver115/iron-g2`（基线 `b81b27b5f`，提交 `2768b57d1`） |
| 源码改动 | **无**（`include/cxx14/chrono/**` 零改动；改动仅测试、契约 §12 与本报告） |
| 参考 | C++14（N4140）`[time.duration.*]`/`[time.point.*]`/`[time.clock.*]`/`[ratio]`/`[res.on.exception.handling]`；**GCC 6.4 libstdc++**（`third_party/gcc-6.4/include/c++/6/bits/chrono.h`、`ratio.h`，`-std=c++14` 行为，**唯一基准**）；libstdc++ 13（g++ 13.3.0）仅作「标准未规定/实现可变项」的证据（不作基准，见 §6.3） |
| 审计口径 | 以「展开宏窗口后的声明」对照 GCC 6.4/N4140 逐函数核对；`noexcept(expr)` 与 trait 对拍；奇异 rep 运行期行为；C++98 与 C++14 双模式严格档。**铁面测试口径**：测试侧零平台/编译器宏、零能力分档、零 `#if`（除 include guard）、零跳过/放宽；C++14 `std` 对拍统一在 `tests/cxx14/chrono/`，标准强制项严格 `std::` 对拍/断言；标准未规定项统一 cxx14 直接断言并登记为「契约选择」（§6.3） |
| 测试证据 | `tests/unit/chrono/` 12 文件 93 TEST（C++98 档：仅无条件本库契约断言，`std` 仅作输入数据/公开类型，断言行零 `std::`）；`tests/cxx14/chrono/` 3 文件 13 TEST / 137 EXPECT / 1 static_assert；负向 `tests/negative/chrono/` 18 文件；集成 `tests/integration/{chrono_thread_test,xintegration_chrono_atomic_test}.cpp` 2 文件 6 TEST |
| 探针目录 | `/home/honor/桌面/tmp/cxx14-115-probes/chrono/`（6 组 242 行；不入库） |
| 构建 / 验证 | 最终验证构建 `/home/honor/桌面/tmp/cxx14-115-builds/iron-g2`；g++ 13.3.0、clang++ 18.1.3；未 ssh 远程、未跑全量 327 测试（只做本模块相关构建/探针/负向） |
| 结论 | **P0 = 0**、**P1 = 0**、**B 登记 2 项**（既有 B-1/B-2，未新增）、**标准未规定项（契约选择）1 类**（`duration_values`/`duration`/`time_point` 的 `zero/min/max` 不标 noexcept，§6.3）、**P2 = 3**；探针 6 组 242 行差异仅为 B 项（B-1 11 对、B-2 2 对）与标准未规定项（14 对，无唯一对拍真值、仅登记 cxx14 侧）；最终回归：ctest chrono **17/17**（12 unit + 2 integration + 3 cxx14）、负向 chrono **18/18**、严格档 0 告警、门禁 FAIL 0；**库缺陷 0** |

## 1. 结论摘要

| 项 | 数量 | 内容 |
|---|---:|---|
| P0 | 0 | 无「无条件 noexcept 缺失 / 条件 noexcept 被写成无条件 throw() / `throw()` 体内含可抛调用 / trait 声称 nothrow 实际可抛 / 析构移动异常规范错误」。GCC 6.4 仅 4 个函数无条件 noexcept（`system_clock::now/to_time_t/from_time_t`、`steady_clock::now`），本库 4 处均 `throw()`（宏窗口）→ C++14 `noexcept(expr)` 为 true，与基准一致 |
| P1 | 0 | — |
| B | 2 | **B-1**（既有 #11/1.1.2 P2③/1.1.3 P2①）：`duration()` 默认构造 nothrow 边界（本库用户 ctor 恒不标 `throw()` → `is_nothrow_default_constructible` 恒 false；GCC 6.4 `= default` 对 nothrow-default rep 为 true）。**B-2**（既有 1.1.2 P2③/1.1.3 P2②）：`duration` 因 C++98 载体不能写 `= default` 拷贝/析构/赋值而具有隐式 move（仅奇异 rep 可观察） |
| 标准未规定项（契约选择） | 1 类 | `duration_values::zero/min/max`、`duration::zero/min/max`、`time_point::min/max`：N4140 与 GCC 6.4 均无 noexcept；libstdc++ 13（`bits/chrono.h:498/502/506/523/673/677/681/993/997`）补了 `noexcept`，属标准未规定/实现可变项（证据）。**契约选择**：按 C++14 原文与 GCC 6.4 基准不标 `throw()`/`noexcept`（`noexcept(zero()/min()/max())` 为 false）；C++14 测试直接断言 cxx14 侧，不写 `std::` 对拍（无唯一真值） |
| P2 | 3 | 见 §5、§8 |
| 探针对拍 | 6 组 / 242 行 | 差异：B-1 11 对（22 行）+ B-2 2 对（4 行）+ 标准未规定项 14 对（28 行，无唯一对拍真值，已登记 §6.3）；其余 0 |
| 测试回归（最终） | 全绿 | ctest chrono **17/17**（12 unit + 2 integration + 3 cxx14）；合并 chrono+concurrency **40/40**（非 timing 36/36 + timing 4/4 串行）；负向 chrono **18/18**；严格档（8 头 + 22 unit TU + 5 cxx14 TU，两编译器双语言档）0 告警；`test_purity.py` 全仓 FAIL 0、`check_license_headers.py` bad=0、`check_test_includes.py` PASS、`check_contract_refs.py --module chrono` FAIL 0 |

## 2. 最终测试与文件布局

| 位置 | 文件 / 计数 | 形态 |
|---|---|---|
| `tests/unit/chrono/` | 12 `*_test.cpp`（93 TEST）+ `clock_test_odr_tu.cpp`、`ratio_test_odr_tu.cpp`、`support_chrono_shared.hpp` | C++98 档；仅无条件本库契约断言（`std` 仅作输入数据/公开类型，断言行零 `std::`）；`noexcept_throw_test.cpp` 3 TEST / 30 EXPECT，`user_macro_test.cpp` 68 行 1 TEST / 8 EXPECT（普通用户宏快照/语义，不重定义关键字宏） |
| `tests/cxx14/chrono/` | 3 文件 13 TEST / 137 EXPECT / 1 static_assert：`chrono_cxx14_noexcept_parity_test.cpp`（324 行，6 TEST，79 EXPECT，1 static_assert）、`chrono_cxx14_steady_contract_test.cpp`（117 行，2 TEST，28 EXPECT，`// CONTRACT: chrono:39` 于 `TEST(ChronoSteadyContract, DefaultSteadyClockAvailableAndMonotonic)` 上方）、`chrono_cxx14_traits_test.cpp`（155 行，5 TEST，30 EXPECT） | C++14 标准模式；标准强制项严格 `std::` 对拍/断言；标准未规定项 cxx14 直接断言并登记契约选择（§6.3） |
| trait 迁移（G2） | 17 条 trait 断言自 unit 迁入 `chrono_cxx14_traits_test.cpp`（`const_test` 2、`conversions_test` 6、`noexcept_throw_test` 1、`special_members_test` 8），以 `EXPECT_TRUE/EXPECT_FALSE` + `::std` 对拍 | 铁面整改最终形态 |
| `tests/integration/` | `chrono_thread_test.cpp`（3 TEST）、`xintegration_chrono_atomic_test.cpp`（3 TEST） | 既有；两类均命中 `cxx14_timing` 标签（串行运行） |
| `tests/negative/chrono/` | 18 文件 | 负向编译/语义锁定 |
| `docs/test-contract/chrono.md` | §12（1.1.5 异常规范维度）与 row 39/40 最终口径（由 lead 定稿）：row 39 = `steady_clock` 默认能力档（由 `chrono_cxx14_steady_contract_test.cpp:TEST(ChronoSteadyContract, DefaultSteadyClockAvailableAndMonotonic)` 覆盖）；row 40（POSIX 钩子）已从公开契约移除 | `check_contract_refs.py --module chrono` PASS |
| 旧测试文件 | `hooks_test.cpp`、`steady_disabled_test.cpp`、`neg_steady_clock_absent.cpp` 已删除（已废止的旧方案，见 §10） | — |

## 3. P0 修复清单

无 P0 项。审查中两处易误判点经核对后均判非 P0：

| 事项（位置） | GCC 6.4 / N4140 基准 | 本库（C++14 `noexcept(expr)`） | 处置 |
|---|---|---|---|
| `chrono.hpp:84-95` / `1261-1269` 宏窗口（`#define noexcept throw()`） | — | 展开后 4 处 `noexcept` 申报为 `throw()`，C++14 档等价 `noexcept(true)`；`noexcept(system_clock::now())` 等为 true | 库头实现机制，非缺陷；探针以展开后声明为准 |
| `duration_values::zero/min/max`、`duration::zero/min/max`、`time_point::min/max` | 原文与 GCC 6.4 无 noexcept；libstdc++ 13 为 `noexcept`（实现差异证据） | 无 `throw()`（`noexcept(...)` 为 false），与 GCC 6.4 一致 | **契约选择**（标准未规定项）：保留不标；C++14 测试直接断言 cxx14 为 false 并登记（§6.3）。不因某实现强化而改动，不影响任何已规定契约 |
| `duration()` 默认构造 / `duration` 隐式 move | `= default` 语义（B-1/B-2） | 见 §6.1/§6.2 | B 登记（既有） |

## 4. 审计范围与方法

### 4.1 宏窗口（审查以展开后声明为准）

`chrono.hpp:84-95`：`#if CXX14_COMPILER_KNOWN` 内 `push_macro("constexpr")`/`push_macro("noexcept")`，随后无条件 `#undef constexpr`/`#undef noexcept`、`#define constexpr`/`#define noexcept throw()`；`1261-1269` 恢复。即：
- C++98 档：`noexcept` 源文 → `throw()`（标准 C++98 支持）；
- C++14 标准模式：`noexcept` 源文先被 `#undef`（此时为关键字，未定义宏可安全 undef）再 `#define noexcept throw()` → 声明为 `throw()`，C++14 下 `throw()` 等价 `noexcept(true)`，`noexcept(expr)` 真实可观察。

**展开后源码位点**（`grep -n "noexcept" include/cxx14/chrono/chrono.hpp`）：888（`system_clock::now` 声明）、892（`to_time_t`）、899（`from_time_t`）、929（`steady_clock::now` 声明）、959/968（对应定义）；`ratio.hpp` 0 处。宏窗口是库头实现机制；**测试侧零平台/编译器宏、零能力分档、零 `#if`（除 include guard）、零跳过/放宽**。

### 4.2 声明清单与对照方法

1. 扫描两公开头（含 `detail/` 间接头）的 `noexcept`/`throw(` 与 GCC 6.4 `chrono`/`ratio` 全部 `noexcept`；
2. 逐函数对照 GCC 6.4 行号与 N4140 条款（`[time.duration.*]`、`[time.point.*]`、`[time.clock.*]`、`[ratio]`）；
3. 建立 `noexcept(expr)` 探针对（std 与 cxx14 同表达式），覆盖 duration 构造/观察/算术/比较/cast/zero/min/max、time_point 全套、clock 4 函数、ratio、trait 矩阵、swap；
4. 对奇异 rep（nothrow/throwing copy/move/assign/dtor）做 traits + 运行期行为探针（C++14 模式）与 C++98 档 trait 探针；
5. C++98 严格档与 C++14 严格档确认头/测试 0 告警。

### 4.3 参照真值要点

- GCC 6.4 `chrono` 仅 4 个函数带 `noexcept`（`bits/chrono.h` 731/735/742/766；对应定义未重复写）；`ratio` 无函数；`duration_values`/`duration::zero/min/max`/`time_point::min/max` 均无 noexcept；duration 类概要 `duration() = default; ~duration() = default; duration(const duration&) = default; duration& operator=(const duration&) = default;`（显式 defaulted 拷贝/析构/赋值抑制隐式 move）。
- N4140 同：`[time.duration]` 类概要强制四行 `= default`；`[time.duration.cons]`、`[time.duration.observer]`、`[time.duration.arithmetic]`、`[time.duration.special]`、`[time.duration.cast]`、`[time.point.special]` 无 noexcept；`[time.clock.system]`/`[time.clock.steady]` 的 `now`/`to_time_t`/`from_time_t` noexcept。
- libstdc++ 13（仅作标准未规定项证据，不作基准）：`bits/chrono.h:498/502/506`（duration_values）、`523`（`_S_gcd`）、`673/677/681`（duration zero/max/min）、`993/997`（time_point min/max）新增 noexcept；`system_clock`/`steady_clock` 4 函数与 GCC 6.4 同。
- 标准定义 `duration() = default` 对 `is_nothrow_default_constructible` 的条件性：std 对 nothrow-default rep 为 true、对 throwing-default rep 为 false；cxx14 用户 ctor 无规范 → 恒 false（B-1）。

## 5. 探针对拍结果

探针均位于 `/home/honor/桌面/tmp/cxx14-115-probes/chrono/`；C++14 档 `g++ -std=c++14 -I include -DUSE_CXX14`（std 对照不加 `-DUSE_CXX14`），C++98 档 `g++ -std=c++98 -I include`。**本模块无源码改动**；下表「差异」为 std 与 cxx14 输出不同行数。

| 探针 | 覆盖 | 行数 | 差异 | 归属 |
|---|---|---:|---:|---|
| `probe_noexcept.cpp`（`std_before.txt`/`cxx_before.txt`，`diff_before.txt`） | duration 构造/观察/算术/比较/cast/zero/min/max（d01–d31）、time_point 全套（t01–t12）、clock（c01–c05）、traits（T01–T26）、`__has_nothrow_*`（H01–H05）、cxx14 traits（X01–X11） | 126 | 22 行（11 对） | 8 对 B-1（d01/d02、T01/T02/T25/T26/H01、X01）+ 14 对标准未规定项（d20–d31、t11/t12，§6.3，仅登记 cxx14 侧） |
| `probe_noexcept2.cpp`（`std2_before.txt`/`cxx2_before.txt`，`diff2_before.txt`） | clock/ratio traits（T27–T37）、自定义 rep（u01–u05、U01–U06）、swap（s01–s04）、cast/now/tp（x01–x07）、time_point traits（X20–X25） | 40 | 6 行（3 对） | 3 对 B-1（u01/U01/U06 = NothrowDefault rep）；其余 0 差异（含 `T27–T37` 全 1、swap s01–s04、x01–x07、X20–X25） |
| `probe_traits.cpp`（`std3.txt`/`cxx3.txt`） | throwing copy / throwing assign / throwing dtor rep 的 std 与 cxx14 双套 trait + 运行期 caught | 20 | 0 | 全部一致：throwing copy rep 的 copy/move/assign=0；throwing assign rep 的 copy ctor=1、assign=0；throwing dtor rep 的 dtor=0；`caught 3` 两侧相同 |
| `probe98.cpp`（`probe98_out.txt`，C++98 档） | C++98 宏展开模式下 25 个 trait/可观察面（P01–P25） | 25 | 0 | 25/25：copy/move/assign/dtor=1；rep ctor=0；def 非 nothrow；clock/ratio=1；B-1 预期 0 |
| `probe98_traits.cpp`（`probe98_traits_out.txt`，C++98 档） | throwing rep 的 cxx14 trait + 运行期 caught（9 行 + caught） | 9+1 | 0 | c01–c03=0、a01=1、a02/a03=0、d01/d02=0、`caught 3` |
| `probe_weird.cpp`（`weird_std.txt`/`weird_cxx.txt`） | 奇异 rep 的 move/copy/assign/dtor 语义（move 抑制 vs 隐式 move） | 22 | 9 行 | **B-2**：4 行 `MoveThrow`（`is_nothrow_move_constructible/assignable` 1→0、`noexcept(ctor/assign rval)` 1→0）；4 行 `MoveOnly`（move_constructible/nothrow_move/constructible_rval/move_assignable 0→1）；1 行运行期 `mt_move copy/move`（std=1/0 → cxx=0/1）；`NoMove` 全部一致；`std_dur_trivially_copyable=1`、`std_dur_nothrow_move=1` |

关键矩阵结论（std 与 cxx14，除列明外均相同）：
- duration：`count`、`+ - * / %`、`++ -- += -=`、比较、`duration_cast`、rep/转换构造 → 0；`zero/min/max` 与 `duration_values` 仅 cxx14 侧为 false（标准未规定项，§6.3）；B-1 边界见 §6.1；
- time_point：默认/转换构造、`time_since_epoch`、`+ - += -=`、比较、`time_point_cast` → 0；`min/max` cxx14 为 false（标准未规定项）；隐式 copy/move/dtor trait 两侧均为 1；
- clock：`system_clock::now`、`to_time_t`、`from_time_t`、`steady_clock::now` 两侧 **均为 1**（cxx14 经宏窗口 `throw()`，C++14 模式 `noexcept(...)` 真实 true）；`high_resolution_clock == system_clock`（别名断言）；
- ratio：无函数；类型 traits 全 1 一致。

探针仅作审计证据；最终测试布局见 §2/§7：C++14 对拍统一在 `tests/cxx14/chrono/`，标准强制项严格 `std::` 对拍/断言，标准未规定项统一 cxx14 直接断言并登记契约选择（§6.3）。

## 6. B 登记与契约选择

### 6.1 B-1（既有；#11 / 1.1.2 P2③ / 1.1.3 P2①）：`duration()` 默认构造 nothrow 差异

- **现象**：GCC 6.4/N4140 `duration() = default` → C++14 模式下 `is_nothrow_default_constructible<duration<NothrowDefaultRep>>` 为 true，`noexcept(seconds())` 为 true；本库 `duration() : __r()` 用户提供零初始化 → 恒 false（C++98 不能 `= default`，且 `= default` 会丢零初始化，契约 #11/1.0.8 已复核保留零初始化）。
- **证据**：`probe_noexcept.cpp` d01/d02、T01/T02/T25/T26、H01、X01；`probe_noexcept2.cpp` u01/U01/U06；`probe98.cpp` P01/P10/P12；测试 `chrono_cxx14_noexcept_parity_test.cpp:TEST(ChronoNoexceptCxx14, B11DefaultCtorNothrowBoundary)`（std true / cxx false，且 nothrow-default rep 同样）与 `noexcept_throw_test.cpp:TEST(ChronoNoexceptCxx98, MachineGeneratedTraitsAndB11)`。
- **处置**：保留现状，不改源码；契约 §12 与测试登记。

### 6.2 B-2（1.1.2 P2③ / 1.1.3 P2② 已登记隐式 move 形态；本轮补异常规范证据）

- **现象**：GCC 6.4/N4140 `[time.duration]` 类概要要求 `~duration() = default; duration(const duration&) = default; duration& operator=(const duration&) = default;` → **抑制隐式 move**，rvalue 绑定到拷贝构造/赋值；本库 C++98 源码不能写 `= default`（用户声明拷贝会破坏 `is_trivially_copyable` 等 #10/#11 边界），全仓禁止 `__cplusplus` 分支 → C++14 模式下 `duration` 有隐式 move（且标准算术 rep 上 move 与拷贝同为 nothrow，普通用法无差异）。
- **可观察范围（仅奇异 rep）**：
  - nothrow-copy + throwing-move rep：`is_nothrow_move_constructible`/`is_nothrow_move_assignable`/`noexcept(D(declval<D&&>()))`/`noexcept(declval<D&>() = declval<D&&>())`：GCC 6.4/std = 1，本库 = 0；运行期 std 拷贝、本库搬移；
  - move-only rep（拷贝删除、move noexcept）：GCC 6.4/std 不可移动（`is_move_constructible=0`），本库可移动（=1）；
  - deleted move + nothrow copy（`NoMove`）：两侧一致（均可移动、走拷贝）；
  - 标准算术 rep（`seconds`/`duration<double>` 等）与 `time_point`：两侧一致（均 nothrow move）。
- **证据**：`probe_weird.cpp`（9 行差异，见 §5）；测试 `chrono_cxx14_noexcept_parity_test.cpp:TEST(ChronoNoexceptCxx14, ImplicitMoveBoundaryForExoticReps)`（trait + 运行期 copy/move 计数 + 赋值计数）。
- **处置**：保留现状（C++98 载体限制，与 1.1.2/1.1.3 登记一致）；不引入 `__cplusplus` 分支；契约 §12 与测试登记。若未来平台层允许语言模式分支，可在 C++14 模式用 `= default` 拷贝/析构/赋值消除该差异（同时需评估 `is_trivially_copyable` 与 #11 的交互）。

### 6.3 标准未规定项（契约选择）：`duration_values`/`duration` 的 `zero/min/max` 与 `time_point::min/max`

- **事实**：GCC 6.4 与 N4140 `[time.duration.special]`/`[time.duration.values]`/`[time.point.special]` 均无 noexcept 规范；libstdc++ 13 在 `duration_values::zero/min/max`、`duration::zero/min/max`、`time_point::min/max` 上标 `noexcept`（`bits/chrono.h:498/502/506/523/673/677/681/993/997`），属**标准未规定、实现可变**项（证据，非基准）。
- **契约选择**：按 C++14 原文与 GCC 6.4（唯一基准）**不标 `throw()`/`noexcept`**，保持 `noexcept(zero()/min()/max())` 为 false、`noexcept(duration_values<T>::zero())` 为 false；`tests/cxx14/chrono/chrono_cxx14_noexcept_parity_test.cpp` 对这些项**直接断言 cxx14 侧**（`EXPECT_FALSE(noexcept(...))`），不写 `std::` 对拍（标准未规定，无唯一真值）。
- **影响**：不影响任何标准强制项的 noexcept 契约；`std::chrono` 与 cxx14 在本项上的取值差异为契约选择结果（探针 d20–d31、t11/t12 共 14 对，§5）。
- 相关内部细节：`_S_gcd` 为本库未提供的 `detail` 静态实现，不在公开面。

## 7. 最终验证证据（2026-12-19，g++ 13.3.0 / clang++ 18.1.3）

- **构建**（`iron-g2`）：`cmake -S . -B /home/honor/桌面/tmp/cxx14-115-builds/iron-g2 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON`；35 个目标 0 错误 0 告警（`iron-g2.build.log`、`iron-g2.build2.log`）。
- **ctest（chrono）**：`ctest -R "cxx14_test_(cxx14_chrono|unit_chrono|integration_chrono)" --output-on-failure` → **17/17 PASS**（12 unit + 2 integration + 3 cxx14；2 个 integration 为 `cxx14_timing` 标签，串行）。合并 chrono+concurrency：非 timing **36/36** + timing **4/4**（串行）= **40/40**（`iron-g2.ctest.log`、`iron-g2.ctest_timing.log`）。
- **负向**：`python3 tools/run_negative_tests.py --module chrono --jobs 2` → **18/18 PASS**（`iron-g2.neg_chrono.log`）。
- **严格档**：8/8 公开头组合（g++/clang++ × `-std=c++98`/`-std=c++14` × chrono/concurrency 聚合头）+ 22 个 unit TU（`-std=c++98 -pedantic-errors -Wall -Wextra -Werror`）+ 5 个 cxx14 TU（`-std=c++14` 同旗标）全部 rc=0（`iron-g2.strict_rc.txt`=0）。gtest 头在严格档自身告警以 `-isystem` 隔离，与库/测试代码无关。
- **门禁**：`python3 tools/test_purity.py` 全仓 FAIL 0；`tools/check_license_headers.py` bad=0；`tools/check_test_includes.py` PASS；`tools/check_contract_refs.py --module chrono` FAIL 0。
- **探针**（§5）：本模块无源码改动，结论不变（B-1 11 对、B-2 2 对、标准未规定项 14 对登记）。
- **库缺陷**：**无**（`include/**` 未改）。

## 8. 跨模块发现与后续建议

1. **move（已闭环/更新）**：`move` 1.1.5 已为 `cxx14::move`/`move_if_noexcept`/`fwd`/`forward` 与 3 处 tag 载体构造补齐无条件 noexcept（`include/cxx14/move/move.hpp`；`docs/验证/1.1.5/move.md`）；`cxx14::swap<T>` 的条件 noexcept 因 C++98 载体不可表达而省略（move 报告 B-1）。对 chrono：`std::swap(seconds&, seconds&)`/`time_point` 为 `noexcept(true)`，`noexcept(cxx14::swap(...))` 为 false；`using std::swap; swap(a,b)` 对 chrono 类型存在二义（`std::swap` 与 ADL `cxx14::swap` 均可用），建议调用方显式 `cxx14::swap`，该二义已回报 lead、建议在 move 模块后续登记。
2. **契约 §3.1 TU 名单不一致（P2，文档历史遗留）**：老契约/报告提到的部分 TU（如 `odr_test.cpp`、`headers_hygiene_test.cpp`、`oracle_contract_test.cpp`）与实际文件不符；当前 `tests/unit/chrono/` 为 12 个 `*_test.cpp` + 2 个 ODR 辅助 TU（`clock_test_odr_tu.cpp`、`ratio_test_odr_tu.cpp`）+ `support_chrono_shared.hpp`。例行契约同步时一并更新。
3. **B-2（隐式 move 形态）**：仅奇异 rep 可观察；若未来允许 C++14 专用实现可消除，但须同时评估 `is_trivially_copyable`/零初始化契约（#10/#11）；当前 C++98 载体限制，不修。
4. **标准未规定项（契约选择）**：`zero/min/max` 等不标 noexcept 是按 C++14 原文/GCC 6.4 的显式选择（§6.3）；若未来 lead 统一改按较新标准/实现口径（如 libstdc++ 13 把上述函数标 `noexcept`），须同步改库、`tests/cxx14/chrono/` 与契约 §12，并重跑探针与回归。当前契约选择不影响任何标准强制约束。

## 9. 复现与最终状态

- **提交链**：审计基线 `84acc17ae`（`ver115/chrono`）→ 铁面整改 `b81b27b5f`（`ver115/iron-g2`）→ 提交 `2768b57d1`（chrono+concurrency 测试整改、契约 §12 与本报告；集成到 `ver115/integration` 同哈希）。
- **复跑命令**：
```sh
ctest -R "cxx14_test_(cxx14_chrono|unit_chrono|integration_chrono)" -j1 --output-on-failure   # 17/17
python3 tools/run_negative_tests.py --module chrono --jobs 2                                   # 18/18
python3 tools/check_contract_refs.py --module chrono                                           # PASS
```
- **探针**：`/home/honor/桌面/tmp/cxx14-115-probes/chrono/`；**构建**：`/home/honor/桌面/tmp/cxx14-115-builds/{chrono,iron-g2}`。
- **文件**：`include/cxx14/chrono/**` 0 改动；`tests/unit/chrono/` 修改 10 文件 + 新增 `user_macro_test.cpp`；`tests/cxx14/chrono/` 新增 3 文件；`tests/negative/chrono/` 删除 `neg_steady_clock_absent.cpp`、修改 `neg_numeric_limits_not_exported.cpp`（仅注释中性化）；`docs/test-contract/chrono.md`（lead 定稿）与本报告。
- **任务板**：`task-50`（审计）、`task-64`（G2 铁面整改）完成。

## 10. 整改记录（G2）

10.1 仅存档铁面整改前的旧测试方案与旧报告写法，**已废止并被 §1–§9 取代**，不构成现行测试/契约/验证依据；10.2/10.3 为 G2 整改落地与提交信息（现行记录）。

### 10.1 整改历史（已废止）

- 平台/能力/分档测试（已删除）：`tests/unit/chrono/hooks_test.cpp`（POSIX 钩子 `CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY` 与 `CXX14_CHRONO_HAS_*` 能力宏断言）、`tests/unit/chrono/steady_disabled_test.cpp`（`#define` 关闭 steady 的裁剪档测试）、`tests/negative/chrono/neg_steady_clock_absent.cpp`（`#define CXX14_CHRONO_HAS_STEADY_CLOCK 0` 负向）。
- `clock_test.cpp` 的 `CapabilityMacroValue` TEST 与 `// CONTRACT: chrono:39` 标记、`#if` 分支已删除；`clock_test_odr_tu.cpp` 与 `support_chrono_shared.hpp` 的 `#if` 分支，`clock_test.cpp`/`const_test.cpp`/`conversions_test.cpp`/`noexcept_throw_test.cpp`/`ref_test.cpp`/`special_members_test.cpp` 的 `support/cxx14_trait_exact.hpp` 包含与 `CXX14_EXPECT_TRAIT_*`/`CXX14_TT_EXACT_OR` 闸门已移除；trait 断言迁 `tests/cxx14/chrono/chrono_cxx14_traits_test.cpp` 并以 `::std` 对拍。
- `chrono_cxx14_noexcept_parity_test.cpp` 的 `#if CXX14_CHRONO_HAS_STEADY_CLOCK` 分支已删除（`SteadyClockNoexceptTrue` 无条件）；`SteadyClockMonotonicAndOdr`、`SteadyFlagIsOdrUsable` 改为无条件断言保留。
- 旧报告末尾「跨机汇总轮补充」两段（含跳过/放宽、删除 `std` 对拍、强对拍改仅本库侧断言等旧口径）已删除并废止。

### 10.2 整改落地（G2 最终状态）

- 删除 3 旧 TU；新增 3 个 `tests/cxx14/chrono/` TU（13 TEST / 137 EXPECT / 1 static_assert）与 `tests/unit/chrono/user_macro_test.cpp`（1 TEST / 8 EXPECT）；修改 unit 10 文件：trait 断言迁出 17 条（`const_test` 2、`conversions_test` 6、`noexcept_throw_test` 1、`special_members_test` 8）；`std::time_t` 断言改整型期望（`to_time_t` 返回值仅作输入/类型）；`std::numeric_limits` 期望改无 `std` 推导（`int` 上界 `~(0u>>1)`、double `>1e308`/`<-1e308` 等）；`std::size_t` 迭代变量改 `unsigned`；steady 块无条件化；测试注释中性化；`tests/negative/chrono/neg_numeric_limits_not_exported.cpp` 仅注释中性化（负向表达式/期望不变）。
- 计数：修改文件内 110 行旧闸门/`#if` 等删除 + 删除 TU 内 21 行 + `support/cxx14_trait_exact.hpp` 包含 4 处移除；修改文件断言/TEST 行 -41/+27；新增 TU 计数见 §2；最终 `include/**` 未改、库缺陷 0。
- 门禁收尾：`neg_steady_clock_absent.cpp` 删除后 `check_contract_refs` 对 row 39 只识别新 TU `chrono_cxx14_steady_contract_test.cpp`；`docs/test-contract/chrono.md` row 39/40 由 lead 定稿（row 40 移除）。

### 10.3 G2 提交信息

- worktree `/home/honor/桌面/tmp/cxx14-iron-worktrees/g2`，分支 `ver115/iron-g2`，基线 `b81b27b5f`；提交 `2768b57d1`（chrono 测试整改、契约 §12、本报告；集成到本仓同哈希）与 `99a6c5084`（门禁收尾，仅 concurrency 侧）；未动 `tests/CMakeLists.txt`、`tests/support/**`、`tools/**`、`include/**`。
- 本仓集成记录：`git log -- docs/验证/1.1.5/chrono.md` → `2768b57d1`。
