# cxx14 1.1.5 chrono 模块审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 主题 | 1.1.5 · 20 模块滚动审计：noexcept / throw / 异常规范（task-50） |
| 模块 | chrono（公开头 2 个：`include/cxx14/chrono/chrono.hpp` 1271 行、`include/cxx14/chrono/ratio.hpp` 726 行） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/chrono` / `ver115/chrono`（基线 `84acc17ae`，1.1.4 集成后） |
| 源码改动 | **无**（`include/cxx14/chrono/**` 零改动；仅新增测试、契约 §12 与本报告） |
| 参考真值 | GCC 6.4 `third_party/gcc-6.4/include/c++/6/chrono`（890 行）、`.../ratio`（538 行）；C++14 N4140 `[time.*]`/`[ratio]`；宿主 libstdc++ 13（g++ 13.3.0）仅作漂移旁证，不跟随 |
| 审计口径 | 声明层异常规范（含宏窗口展开后）× C++14 标准/GCC 6.4；`noexcept(expr)` 可观察矩阵；`is_nothrow_*` trait；四类规范（无条件 noexcept / 条件 / 可抛 / 动态）逐项对照；空/稀疏声明面（`ratio.hpp` 无函数） |
| 探针目录 | `/home/honor/桌面/tmp/cxx14-115-probes/chrono/`（不入库） |
| 构建目录 | `/home/honor/桌面/tmp/cxx14-115-builds/chrono`（Ninja；`-DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_API_GUARD=OFF`） |
| 验证环境 | 本机 g++ 13.3.0、clang++ 18.1.3；未 ssh 三机、未跑全量 327 测试（按任务约束只做本模块构建/探针） |
| 结论 | **P0 = 0**；P1 = 0；B 登记 **2 项**（#11 既有 + 隐式 move 形态补 noexcept/trait 证据）+ 宿主漂移 1 项（不跟）；P2 = 3；探针 6 组共 242 行（另 probe98_traits 9 行 + 运行期 caught）（对拍差异仅 B 项与宿主漂移）；回归 16/16、负向 19/19 全绿 |

## 1. 结论摘要

| 类别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 声明面与 GCC 6.4/N4140 完全一致：4 个无条件 noexcept（`system_clock::now`/`to_time_t`/`from_time_t`、`steady_clock::now`）经宏窗口以 `throw()` 落地，C++98/C++14 两档均为 nothrow；duration/time_point/ratio 其余函数标准与 GCC 6.4 均无 noexcept，本库亦无（不误写 `throw()` 掩盖可抛）；无「条件 noexcept 被无条件写成 throw()」、无「trait 声称 nothrow 但实现可抛」、无「合法用法因异常规范编译失败/terminate」 |
| **P1** | 0 | 条件 noexcept 仅在透明比较/函数对象等模块出现（functional 已审），chrono 无条件 noexcept 声明 |
| **B** | 2 | ① **B-1（既有 #11/1.1.3 P2①）**：`duration()` 用户提供零初始化 → C++14 模式下 `is_nothrow_default_constructible` 恒 false，GCC 6.4 `= default` 对 nothrow rep 为 true；保留零初始化不改；② **B-2（1.1.2 P2③/1.1.3 P2② 已登记「隐式 move 特殊成员」，本轮补异常规范可观察差异）**：GCC 6.4/N4140 `duration` 显式 `= default` 拷贝/析构/赋值抑制隐式 move；C++98 不能写 `= default` 且全仓禁 `__cplusplus` 分支 → C++14 模式下本库 duration 含隐式 move，仅奇异 rep 的 `is_nothrow_move_*`/`noexcept(...)`/运行期选择可观察 |
| 宿主漂移 | 1（不跟） | libstdc++ 13 给 `duration_values::zero/min/max`、`duration::zero/min/max`、`time_point::min/max` 补了 `noexcept`（GCC 6.4 与 N4140 均无）；本库按参照不标；探针不断言宿主侧值 |
| **P2** | 3 | ① 契约原文无 chrono 异常规范维度（本轮补 §12；契约 #1–#41 的「异常保证」多为 `—`）；② 契约 §3.1 的旧 TU 名单与实际 14 文件不符（历史漂移，未改例行）；③ `docs/验证/1.1.4/chrono.md` 已提隐式 move 形态但未给 noexcept/trait 可观察证据与本轮探针（本报告补齐） |
| 探针对拍 | 6 组 / 242 行 | `probe_noexcept` 126 行（差异 22 行 = 11 对，全部 B-1 或宿主漂移）；`probe_noexcept2` 40 行（差异 6 行 = 3 对，全部 B-1 的 nothrow-default rep）；`probe_traits`(probe3) 20 行（0 差异）；`probe98` 25 行（0 差异）；`probe98_traits` 9 行 + 运行期 caught=3（0 差异）；`probe_weird` 22 行（9 行差异 = B-2 奇异 rep） |
| 回归 | 全绿 | ctest chrono **16/16**（12 既有 unit + 2 新增 + 2 integration）；负向 chrono **19/19**；严格档编译 **0 告警**；purity 8/8、license bad=0、includes PASS、contract PASS |

## 2. 变更文件表

| 文件 | 变更 | 说明 |
|---|---|---|
| `include/cxx14/chrono/chrono.hpp` | 无 | 审计确认 4 处源 `noexcept`（6 个源码位点）经宏窗口正确展开；未增删异常规范 |
| `include/cxx14/chrono/ratio.hpp` | 无 | 无函数/无 noexcept（纯类模板与静态 const 数据）；GCC 6.4 `ratio` 亦无 noexcept |
| `tests/unit/chrono/noexcept_throw_test.cpp` | 新增（155 行，3 TEST，C++98） | C++98 档：机器生成成员 trait、clock/ratio、B-1、throwing rep 诚实性与传播 |
| `tests/cxx14/chrono/chrono_cxx14_noexcept_parity_test.cpp` | 新增（362 行，6 TEST，C++14 标准模式） | `noexcept(expr)` 与 trait 对拍、clock matrix、B-1/B-2 复现、宿主漂移不跟断言 |
| `docs/test-contract/chrono.md` | +13 行（315 → 328 行） | 追加 `## 12. 1.1.5 noexcept/throw 异常规范审查（task-50）`；checker 5 项 PASS |
| `docs/验证/1.1.5/chrono.md` | 新增（本报告） | — |

## 3. P0 修复清单

**无 P0，无源码改动。** 四类异常规范逐项对照：

| 类 | 参照（GCC 6.4 / N4140） | 本库声明（展开后） | 对应位置 | 判定 |
|---|---|---|---|---|
| 无条件 noexcept | `system_clock::now`（chrono:731 声明/893 定义）、`to_time_t`（735/895）、`from_time_t`（742/896）、`steady_clock::now`（766 声明/934 定义）为 `noexcept` | 源文 888/892/899/929 声明、959/968 定义写 `noexcept`，经 90–95 宏窗口 → `throw()`；C++98 与 C++14 模式均可观察 nothrow | `chrono.hpp:84-95, 888, 892, 899, 929, 959, 968, 1261-1269` | A（正确） |
| 条件 noexcept(expr) | chrono/ratio 无 | 无 | — | N/A |
| 可抛函数 | duration/time_point/ratio 的构造、观察、算术、比较、cast、zero/min/max、time_point::min/max 均**无** noexcept；GCC 6.4 仅上述 4 个函数带 noexcept | 本库同（不写 `throw()`/`noexcept`），`noexcept(expr)` 探针与 std 一致（除 B 与漂移） | 见 §5 | A（正确） |
| 动态异常规范 | 无 | 无 | — | N/A |

**为什么不把 duration 成员/zero/min/max 补 `throw()` 或 `noexcept`**：
- 补 `noexcept` 会落成 C++98 下的 `throw()`，而 GCC 6.4/N4140 对这些函数无规范（宿主 13 的 `noexcept` 是 C++11 后漂移）；`throw()` 会使 `noexcept(zero())` 等由 false 变 true，偏离参照并被探针捕获 → 属「条件/漂移误标」，不做；
- 补 `throw()` 到可抛用户操作（如 rep 构造/算术调用）会造成 terminate 风险（red line），不做；
- duration/time_point 的机器生成成员（拷贝/搬移/析构）在 C++14 模式下由编译器按成员隐式推导 noexcept，与 std 对同一 rep 一致（`probe_traits`、`probe98`/`probe98_traits` 验证）。

## 4. 审计范围与方法

### 4.1 宏窗口（审查以展开后声明为准）

`chrono.hpp:84-95`：`#if CXX14_COMPILER_KNOWN` 内 `push_macro("constexpr")`/`push_macro("noexcept")`，随后无条件 `#undef constexpr`/`#undef noexcept`、`#define constexpr`/`#define noexcept throw()`；`1261-1269` 恢复。即：
- C++98 档：`noexcept` 源文 → `throw()`（标准 C++98 支持）；
- C++14 标准模式：`noexcept` 源文先被 `#undef`（此时为关键字，未定义宏可安全 undef）再 `#define noexcept throw()` → 声明为 `throw()`，C++14 下 `throw()` 等价 `noexcept(true)`，`noexcept(expr)` 真实可观察。

**展开后源码位点**（`grep -n "noexcept" include/cxx14/chrono/chrono.hpp`）：888（`system_clock::now` 声明）、892（`to_time_t`）、899（`from_time_t`）、929（`steady_clock::now` 声明）、959/968（对应定义）；`ratio.hpp` 0 处。

### 4.2 声明清单与对照方法

1. `grep -n "noexcept\|throw("` 扫描两个公开头（含 `detail/` 间接头）；`jq`/人工列 GCC 6.4 `chrono`/`ratio` 中所有 `noexcept` 与 `throw`；
2. 逐函数手工对照 GCC 6.4 行号与 N4140 条款（`[time.duration.*]`、`[time.point.*]`、`[time.clock.*]`、`[ratio]`）；
3. 建立 `noexcept(expr)` 探针对（std 13 vs cxx14 同 TU/同表达式），覆盖 duration 构造/观察/算术/比较/cast/zero/min/max、time_point 全套、clock 4 函数、ratio、trait 矩阵、swap；
4. 对奇异 rep（nothrow/throwing copy/move/assign/dtor）做 traits + 运行期行为探针（C++14 模式）与 C++98 档 trait 探针；
5. C++98 严格档（`-std=c++98 -pedantic-errors -Wall -Wextra -Werror`）与 C++14 严格档确认头/测试无告警。

### 4.3 参照真值要点

- GCC 6.4 `functional` 外的 `chrono` 仅 4 个函数带 `noexcept`（731/735/742/766；对应定义未重复写）；`ratio` 无函数；`duration_values`/`duration::zero/min/max`/`time_point::min/max` 均无 noexcept；duration 类概要 `duration() = default; ~duration() = default; duration(const duration&) = default; duration& operator=(const duration&) = default;`（显式 defaulted 拷贝/析构/赋值抑制隐式 move）。
- N4140 同：`[time.duration]` 类概要强制四行 `= default`；`[time.duration.cons]`、`[time.duration.observer]`、`[time.duration.arithmetic]`、`[time.duration.special]`、`[time.duration.cast]`、`[time.point.special]` 无 noexcept；`[time.clock.system]`/`[time.clock.steady]` 的 `now`/`to_time_t`/`from_time_t` noexcept。
- 宿主 libstdc++ 13（仅旁证）：`bits/chrono.h:498/502/506`（duration_values）、`523`（`_S_gcd`）、`673/677/681`（duration zero/max/min）、`993/997`（time_point min/max）新增 noexcept；`system_clock`/`steady_clock` 4 函数与 GCC 6.4 同。
- 标准定义 `duration() = default` 对 `is_nothrow_default_constructible` 的条件性：std 对 nothrow-default rep 为 true、对 throwing-default rep 为 false；cxx14 用户 ctor 无规范 → 恒 false。

## 5. 探针对拍结果

探针均位于 `/home/honor/桌面/tmp/cxx14-115-probes/chrono/`；C++14 档 `g++ -std=c++14 -I include -DUSE_CXX14`（std13 对照不加 `-DUSE_CXX14`），C++98 档 `g++ -std=c++98 -I include`。**本模块无源码改动，修前 = 修后**；下表「差异」为 std13 与 cxx14 输出不同行数。

| 探针 | 覆盖 | 行数 | 差异 | 差异归属 |
|---|---|---:|---:|---|
| `probe_noexcept.cpp`（`std_before.txt`/`cxx_before.txt`，`diff_before.txt`） | duration 构造/观察/算术/比较/cast/zero/min/max（d01–d31）、time_point 全套（t01–t12）、clock（c01–c05）、traits（T01–T26）、`__has_nothrow_*`（H01–H05）、cxx14 traits（X01–X11） | 126 | 22 行（11 对） | 2 对 d01/d02 + 5 对 T01/T02/T25/T26/H01 + 1 对 X01 = 8 对 **B-1**；12 对 d20–d31 + 2 对 t11/t12 = 14 对**宿主漂移（不跟）** |
| `probe_noexcept2.cpp`（`std2_before.txt`/`cxx2_before.txt`，`diff2_before.txt`） | clock/ratio traits（T27–T37）、自定义 rep（u01–u05、U01–U06）、swap（s01–s04）、cast/now/tp（x01–x07）、time_point traits（X20–X25） | 40 | 6 行（3 对） | u01/U01/U06 = **B-1**（NothrowDefault rep）；其余 0 差异（含 `T27–T37` 全 1、swap s01–s04、x01–x07、X20–X25） |
| `probe_traits.cpp`（`std3.txt`/`cxx3.txt`） | throwing copy / throwing assign / throwing dtor rep 的 std 与 cxx14 双套 trait + 运行期 caught | 20 | 0 | 全部一致：throwing copy rep 的 copy/move/assign=0；throwing assign rep 的 copy ctor=1、assign=0；throwing dtor rep 的 dtor=0；`caught 3` 两侧相同 |
| `probe98.cpp`（`probe98_out.txt`，C++98 档） | C++98 宏展开模式下 25 个 trait/可观察面（P01–P25） | 25 | 0 | 25/25：copy/move/assign/dtor=1；rep ctor=0；def 非 nothrow；clock/ratio=1；B-1 预期 0 |
| `probe98_traits.cpp`（`probe98_traits_out.txt`，C++98 档） | throwing rep 的 cxx14 trait + 运行期 caught（9 行 + caught） | 9+1 | 0 | c01–c03=0、a01=1、a02/a03=0、d01/d02=0、`caught 3` |
| `probe_weird.cpp`（`weird_std.txt`/`weird_cxx.txt`） | 奇异 rep 的 move/copy/assign/dtor 语义（move 抑制 vs 隐式 move） | 22 | 9 行 | 4 行 `MoveThrow`（`is_nothrow_move_constructible/assignable` 1→0、`noexcept(ctor/assign rval)` 1→0）；4 行 `MoveOnly`（move_constructible/nothrow_move/constructible_rval/move_assignable 0→1）；1 行运行期 `mt_move copy/move`（std=1/0 → cxx=0/1）；`NoMove` 全部一致；`std_dur_trivially_copyable=1`、`std_dur_nothrow_move=1` |

关键矩阵结论（std13 vs cxx14，除列明外均相同）：
- duration：`count`、`+ - * / %`、`++ -- += -=`、比较、`duration_cast`、rep/转换构造、`zero/min/max`、`duration_values` → 除 B-1 与宿主漂移外全部 0（false），与 GCC 6.4/N4140 一致；
- time_point：默认/转换构造、`time_since_epoch`、`+ - += -=`、比较、`time_point_cast` → 全部 0；`min/max` cxx14 0（宿主 13 为 1，不跟）；隐式 copy/move/dtor trait 两侧均为 1；
- clock：`system_clock::now`、`to_time_t`、`from_time_t`、`steady_clock::now` 在 std13 与 cxx14 **均为 1**（cxx14 经宏窗口 `throw()`，C++14 模式 `noexcept(...)` 真实 true）；`high_resolution_clock == system_clock`（别名断言）；
- ratio：无函数；类型 traits 全 1 一致。

## 6. B 登记与边界

### 6.1 B-1（既有；#11 / 1.1.2 P2③ / 1.1.3 P2①）：`duration()` 默认构造 nothrow 差异

- **现象**：GCC 6.4/N4140 `duration() = default` → C++14 模式下 `is_nothrow_default_constructible<duration<NothrowDefaultRep>>` 为 true，`noexcept(seconds())` 为 true；本库 `duration() : __r()` 用户提供零初始化 → 恒 false（C++98 不能 `= default`，且 `= default` 会丢零初始化，契约 #11/1.0.8 已复核保留零初始化）。
- **证据**：`probe_noexcept.cpp` d01/d02、T01/T02/T25/T26、H01、X01；`probe_noexcept2.cpp` u01/U01/U06；`probe98.cpp` P01/P10/P12；测试 `chrono_cxx14_noexcept_parity_test.cpp:TEST(ChronoNoexceptCxx14, B11DefaultCtorNothrowBoundary)`（std true / cxx false，且 nothrow-default rep 同样）与 `noexcept_throw_test.cpp:TEST(ChronoNoexceptCxx98, MachineGeneratedTraitsAndB11)`。
- **处置**：保留现状，不改源码；报告与契约 §12 登记。

### 6.2 B-2（1.1.2 P2③ / 1.1.3 P2② 已登记隐式 move 形态；本轮补异常规范证据）

- **现象**：GCC 6.4/N4140 `[time.duration]` 类概要要求 `~duration() = default; duration(const duration&) = default; duration& operator=(const duration&) = default;` → **抑制隐式 move**，rvalue 绑定到拷贝构造/赋值；本库 C++98 源码不能写 `= default`（用户声明拷贝会破坏 `is_trivially_copyable` 等 #10/#11 边界），全仓禁止 `__cplusplus` 分支 → C++14 模式下 `duration` 有隐式 move（且标准算术 rep 上 move 与拷贝同为 nothrow，普通用法无差异）。
- **可观察范围（仅奇异 rep）**：
  - nothrow-copy + throwing-move rep：`is_nothrow_move_constructible`/`is_nothrow_move_assignable`/`noexcept(D(declval<D&&>()))`/`noexcept(declval<D&>() = declval<D&&>())`：GCC 6.4/std = 1，本库 = 0；运行期 std 拷贝、本库搬移；
  - move-only rep（拷贝删除、move noexcept）：GCC 6.4/std 不可移动（`is_move_constructible=0`），本库可移动（=1）；
  - deleted move + nothrow copy（`NoMove`）：两侧一致（均可移动、走拷贝）；
  - 标准算术 rep（`seconds`/`duration<double>` 等）与 `time_point`：两侧一致（均 nothrow move）。
- **证据**：`probe_weird.cpp`（9 行差异，见 §5）；测试 `chrono_cxx14_noexcept_parity_test.cpp:TEST(ChronoNoexceptCxx14, ImplicitMoveBoundaryForExoticReps)`（trait + 运行期 copy/move 计数 + 赋值计数）。
- **处置**：保留现状（C++98 载体限制，与 1.1.2/1.1.3 登记一致）；不引入 `__cplusplus` 分支（平台层 README 零容忍）；契约 §12 与报告登记。若未来平台层允许语言模式分支，可在 C++14 模式用 `= default` 拷贝/析构/赋值消除该差异（同时需评估 `is_trivially_copyable` 与 #11 的交互）。

### 6.3 宿主漂移（不跟随）

libstdc++ 13 在 `duration_values::zero/min/max`、`duration::zero/min/max`、`time_point::min/max` 加 `noexcept`（`bits/chrono.h:498/502/506/523/673/677/681/993/997`）；GCC 6.4 与 N4140 `[time.duration.special]/[time.duration.values]/[time.point.special]` 均无。本库不标 `throw()`，与参照一致；C++14 测试对这些行只断言 cxx14 为 false，不断言宿主值（避免跨 libstdc++ 版本测试脆裂）。`_S_gcd` 为本库未提供的内部实现细节（`detail` 静态），不在公开面。

## 7. 验证证据

### 7.1 构建与测试

```
# 配置（增量，日志 chrono.configure2.log）
cmake -S /home/honor/桌面/tmp/cxx14-115-worktrees/chrono \
      -B /home/honor/桌面/tmp/cxx14-115-builds/chrono -G Ninja \
      -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON \
      -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_API_GUARD=OFF
# → Configuring done (1.6s) / Generating done (4.7s)，rc=0

# 构建新测试 + 2 个 chrono 集成测试（-j2，日志 chrono.new_build.log）
ninja -j2 cxx14_test_unit_chrono_noexcept_throw_test \
          cxx14_test_cxx14_chrono_chrono_cxx14_noexcept_parity_test \
          cxx14_test_integration_chrono_thread_test \
          cxx14_test_integration_xintegration_chrono_atomic_test
# → rc=0，8 步完成

# 全量 chrono 过滤（日志 chrono.ctest_after.log）
ctest -R chrono -j2 --output-on-failure
# → 100% tests passed, 0 tests failed out of 16（rc=0）
#   cxx14_module_chrono = 14（12 既有 unit + 2 新增）
#   cxx14_integration = 2（chrono_thread_test、xintegration_chrono_atomic_test）
```

首次运行发现 1 处新测试断言错误（`ChronoNoexceptCxx14.TraitLayerMatchesStd` 误把 `is_nothrow_copy_constructible<duration<MoveThrow>>` 期望为 false——rep 拷贝 `noexcept`，duration 拷贝是 nothrow；正确应为 true，而 move 为 false）；已修正并重跑 16/16 全绿。原 12 unit 测试与 2 integration 均未受影响。

### 7.2 负向测试

```
python3 tools/run_negative_tests.py --repo . --module chrono --jobs 2
# → 19 项，FAIL 0 项（日志 chrono.neg.log）
```

### 7.3 严格档编译

```
g++     -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include -c <仅 include chrono.hpp 的 TU>
clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include -c <同上>
g++     -std=c++14 -pedantic-errors -Wall -Wextra -Werror -I include -c <同上>
# → 三者 rc=0，stderr 0 字节
```

新测试本身在严格档单编译通过：
- `g++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include -isystem third_party/googletest/include -isystem third_party/googletest -c tests/unit/chrono/noexcept_throw_test.cpp` → rc=0；
- `g++` / `clang++ -std=c++14 -pedantic-errors -Wall -Wextra -Werror ... chrono_cxx14_noexcept_parity_test.cpp` → 均 rc=0。
- 探针 C++14 严格档：g++ 编译 `probe_noexcept.cpp` 无告警；clang++ 只因探针自身使用已弃用 `__has_nothrow_*` 内建报 deprecated（非头文件问题），头文件经 clang++ 18.1.3 严格档验证 0 告警。

### 7.4 质量门

```
python3 tools/test_purity.py --repo . --module chrono      # 8 项 FAIL 0，R1–R8 全 0（含新 cxx14 测试）
python3 tools/check_license_headers.py --repo .            # total=854 bad=0
python3 tools/check_test_includes.py --repo .              # PASS（1052 条 include，允许 21 头）
python3 tools/check_contract_refs.py --repo . --module chrono  # 5 项 PASS
```

## 8. 跨模块发现与后续建议

1. **move 模块 `swap` 无 `noexcept`（未在本 worktree 修改）**：`cxx14::swap<T>`（`include/cxx14/move/move.hpp:1181-1189`）为普通函数、无 `throw()`；GCC 6.4/宿主 `std::swap` 对 `seconds`、`time_point` 为 `noexcept(true)`（经 move 的 nothrow 推导）。探针：`s01_std_swap_sec=1`、`s02_std_swap_tp=1`、`s03_cxx14_swap_sec=0`、`s04_cxx14_swap_tp=0`（std/cxx14 两侧同值）。对 chrono 影响：`noexcept(swap(seconds&, seconds&))` 与 std 不同；且 C++14 模式下 `using std::swap; swap(sa, sb);` 会因 `std::swap`（using 引入）与 ADL 找到的 `cxx14::swap` 二义而编译失败（`swap_check.log`/`probe_noexcept2` 实测）——属 1.1.5 move 模块 noexcept 审查项，建议 lead 转交 move owner。
2. **契约 §3.1 旧 TU 名单漂移**（chrono 侧 P2，未改例行）：列出的 `odr_test.cpp`/`user_macro_test.cpp`/`headers_hygiene_test.cpp`/`oracle_contract_test.cpp` 不在实际 14 文件列表中（实际含 `ratio_test_odr_tu.cpp`、`clock_test_odr_tu.cpp`、`special_members_test.cpp`、`steady_disabled_test.cpp` 等）。
3. **C++14 隐式 move 形态（B-2）** 为 1.1.2/1.1.3 已登记的 C++98 载体边界，本轮仅补异常规范证据；无需代码改动。
4. **宿主 libstdc++ 13 漂移**（zero/min/max noexcept）不跟随；若未来 CI 采用 g++ 13+ 且直接对 std 侧做 `static_assert`，应改用 GCC 6.4 参照或跳过这些行（本库测试已回避）。

## 9. 复现与状态

- 基线：`84acc17ae`；分支 `ver115/chrono`；提交内容：2 个测试文件 + 契约 §12 + 本报告（`include/**` 未改）。
- 探针目录（不入库）：`/home/honor/桌面/tmp/cxx14-115-probes/chrono/`（`probe_noexcept.cpp`、`probe_noexcept2.cpp`、`probe_traits.cpp`、`probe98.cpp`、`probe98_traits.cpp`、`probe_weird.cpp` 及输出/日志）。
- 构建目录：`/home/honor/桌面/tmp/cxx14-115-builds/chrono`；日志：`chrono.configure2.log`、`chrono.new_build.log`、`chrono.ctest_after.log`、`chrono.neg.log`、`chrono.purity.log`、`chrono.license.log`、`chrono.includes.log`、`chrono.contract.log`。
- 复跑命令见 §7；`ctest -R chrono -j2` 预期 16/16；`python3 tools/run_negative_tests.py --repo . --module chrono --jobs 2` 预期 19/19。
- 任务板：`task-50`（claim 后完成、`complete`）；本报告与提交同批交付。

> 说明：新增测试代码行数不含本报告；`ctest` 中 `cxx14_module_chrono` 14 = 12 既有 unit + 2 新增；`cxx14_std14` 1 为 C++14 标准模式新增测试。

## 10. 铁面测试整改（G2，2026-12-19）

按 `docs/铁面测试规范.md` 与 lead 定稿的 `docs/test-contract/chrono.md` row 39/40 口径整改（契约文档由 lead/G0 同步）：删除能力/分档/钩子测试与全部 `#if`/trait 闸门；`std` 对拍统一迁 `tests/cxx14/chrono/`（C++14 标准模式，五机同源同断言）；C++98 仅保留可无条件判定的本库契约断言；标准强制项恢复严格 `std::` 对拍；标准未规定项统一 cxx14 直接断言并登记为契约选择。**`include/**` 未改，无库缺陷**。

### 10.1 删除 / 新增 / 修改测试文件

- **删除（3）**：`tests/unit/chrono/hooks_test.cpp`（108 行，2 TEST：POSIX 钩子 `CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY` 与 `CXX14_CHRONO_HAS_*` 能力宏断言）、`tests/unit/chrono/steady_disabled_test.cpp`（44 行，1 TEST：源码 `#define` 关闭 steady 裁剪档）、`tests/negative/chrono/neg_steady_clock_absent.cpp`（18 行：`#define CXX14_CHRONO_HAS_STEADY_CLOCK 0` 负向）。
- **新增（2）**：
  - `tests/cxx14/chrono/chrono_cxx14_steady_contract_test.cpp`（117 行，2 TEST，28 EXPECT）：`// CONTRACT: chrono:39` 位于 `TEST(ChronoSteadyContract, DefaultSteadyClockAvailableAndMonotonic)` 上方；无条件断言 `is_steady == true`、`now()` 两次采样非递减、`now()` 的 `noexcept` 为真并与 `std::chrono::steady_clock::now()` 对拍（标准强制项）、`time_point`/`duration` 运算与 `std::chrono` 对拍；`SteadyFlagIsOdrUsable` 取址后再断言；全 TU 无 `#if`/能力宏。
  - `tests/cxx14/chrono/chrono_cxx14_traits_test.cpp`（155 行，5 TEST，30 EXPECT）：`ConstObjectConstructibility`、`ConstructionMatrix`、`TrivialityAndLayout`、`SteadyClockNothrowTraits`、`ThrowingDestructorRepIsHonest`；承接 §10.2 迁移的 trait 断言并与 `::std::chrono` 对拍；`DurThrowDtor` 用 `noexcept(false)` 析构 rep（严格档 `-Wdeprecated` 无告警）。
- **修改 unit（10）**：`clock_test.cpp`（删除 `CapabilityMacroValue` TEST 及其 `// CONTRACT: chrono:39`、`#if`/能力宏；`SteadyClockMonotonicAndOdr`/`SteadyFlagIsOdrUsable` 无条件保留并保留 `CONTRACT: chrono:36/38`；断言中 `std::time_t` 强转改为整型直接期望，`sizeof` 改 `1u, static_cast<unsigned>(...)`）；`clock_test_odr_tu.cpp`（ODR steady 取址函数无条件定义）；`const_test.cpp`、`conversions_test.cpp`、`noexcept_throw_test.cpp`、`special_members_test.cpp`（删 `support/cxx14_trait_exact.hpp` 与 17 条 `CXX14_EXPECT_TRAIT_*` 闸门，见 §10.2；时间断言整型化）；`ref_test.cpp`（`std::time_t` 断言改 `cxx14::int64_t` 直接期望；steady 块去 `#if` 无条件）；`duration_test.cpp`（`SpecialValues`/`DurationValues` 去 `std::numeric_limits`：`int` max/min、`unsigned` max、`int64` max 用无 std 整型推导，`double` max/min 用 `> 1e308`/`-max` 直接契约）；`ratio_test.cpp`（`std::size_t`→`unsigned`/`16u`）；`support_chrono_shared.hpp`（去能力宏注释；steady 取址函数无条件声明）。
- **新增 unit（1）**：`tests/unit/chrono/user_macro_test.cpp`（68 行，1 TEST `ChronoUserMacros.UserMacrosPreservedAcrossInclude`，8 EXPECT，`// CONTRACT: chrono:41`）：include 前定义普通用户宏（值、函数式、字符串化），include 后快照一致、语义仍可用（`cxx14::chrono::milliseconds`）；不宏化关键字、不引用能力宏/`#if`。
- **修改 cxx14（1）**：`chrono_cxx14_noexcept_parity_test.cpp`（删除 `#if CXX14_CHRONO_HAS_STEADY_CLOCK`，`SteadyClockNoexceptTrue` 无条件执行；注释中性化；标准强制项 `std::` 对拍保留，标准未规定项保持 cxx14 侧直接断言）。

### 10.2 断言迁移与计数

- **闸门删除**：修改文件内 110 行（`CXX14_EXPECT_TRAIT_*`/`CXX14_TT_EXACT_OR`/`CXX14_CHRONO_HAS_*`/`#if` 等）+ 删除 TU 内 21 行 + `support/cxx14_trait_exact.hpp` 包含 4 处；**新增 0**。
- **trait 断言迁移（17 条，全部改 `EXPECT_TRUE/FALSE` 进入 `chrono_cxx14_traits_test.cpp`，标准强制项同时与 `std::chrono` trait 对拍）**：`const_test.cpp` 2、`conversions_test.cpp` 6、`noexcept_throw_test.cpp` 1（`DurThrowDtor` nothrow-copy）、`special_members_test.cpp` 8。
- **断言/TEST 行计数**：修改文件删 41 行、加 27 行；删除 TU 内 23 行；新增 TU 7 TEST / 58 EXPECT（chrono traits 5/30 + steady 2/28）；`user_macro_test.cpp` 1 TEST / 8 EXPECT。
- **直接断言 + 契约选择（标准未规定/实现可变项，不再写成 `std` 对拍）**：duration 常规操作（`count`/算术/比较/自增/`duration_cast`）按 C++14 原文与参照实现均无 noexcept，cxx14 侧统一 `EXPECT_FALSE/TRUE` 直接断言；奇异 rep 隐式 move 边界仅 cxx14 侧断言（B-2）；`duration()` 默认构造 nothrow 差异（B-1）保留；`steady_clock` 的 `is_steady`/单调/`now()` noexcept 为 C++14 标准强制项，已在 cxx14 无条件对拍；row 40（POSIX 钩子）与裁剪档按契约移除，不再有测试。

### 10.3 验证证据（pad，2026-12-19；GCC 13.3.0 / Clang 18.1.3）

- 构建：`cmake -S . -B /home/honor/桌面/tmp/cxx14-115-builds/iron-g2 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON`；G2 相关 35 目标 0 错误 0 告警（`iron-g2.build.log`、`iron-g2.build2.log`）。
- `ctest`（chrono + concurrency 相关，含 `-L cxx14_timing` 串行）：非 timing **36/36 PASS**，timing **4/4 PASS**，合计 40/40（其中 chrono 17 = 12 unit + 2 integration + 3 cxx14）。
- 负向：`tools/run_negative_tests.py --module chrono --jobs 2` **18/18 PASS**（原 19，删 1）。
- 严格档：8/8 头文件组合（g++/clang++ × `-std=c++98`/`-std=c++14` × chrono/concurrency 聚合头）0 告警；22 个改动/新增 unit TU（两编译器 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror`）与 5 个 cxx14 TU（两编译器 `-std=c++14` 同旗标）全部 rc=0。
- 门禁：`tools/test_purity.py --module chrono` **FAIL 0**；`tools/check_license_headers.py` bad=0；`tools/check_test_includes.py` PASS；`tools/check_contract_refs.py --module chrono` 仅剩「未覆盖 1 行：40」（row 40 已由 lead 从公开契约移除，g2 上 `docs/test-contract/chrono.md` 仍为旧版，待 lead/G0 同步；row 39 由新 steady TU 覆盖、row 41 由 `user_macro_test.cpp` 覆盖）。
- 复跑命令：`ctest -R "cxx14_test_(cxx14_chrono|cxx14_concurrency|unit_chrono|unit_concurrency|integration_chrono|regression_concurrency)"`（非 timing 36、timing 4）。
- 报告旧段落处置：删除本报告末尾两段「五机汇总轮补充」（旧档跳过与宿主删对拍背书），事实改由本节按契约选择登记；本报告 §5/§6 的历史参考对照保留作真值依据。

### 10.4 G2 提交信息

- worktree `/home/honor/桌面/tmp/cxx14-iron-worktrees/g2`，分支 `ver115/iron-g2`，基线 `b81b27b5f`；提交含 `tests/unit/chrono/**`、`tests/unit/concurrency/**`、`tests/cxx14/chrono/**`、`tests/cxx14/concurrency/**`、`tests/negative/chrono/neg_steady_clock_absent.cpp`（删）、`tests/regression/concurrency/hunt_r2_d_02_test.cpp`、本报告与 `docs/验证/1.1.5/concurrency.md`；未动 `tests/CMakeLists.txt`、`tests/support/**`、`tools/**`、`include/**`。
