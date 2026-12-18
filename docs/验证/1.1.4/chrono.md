# 1.1.4 chrono：explicit / safe-bool / 隐式转换 / move-only 属性审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（explicit / safe-bool / 隐式转换 / move-only） |
| 模块 | chrono（公开头 2 个：`include/cxx14/chrono/chrono.hpp`、`include/cxx14/chrono/ratio.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/chrono-atomic-tuple` / `ver114/chrono-atomic-tuple`（基于 1.1.3） |
| 基线 | `4a0f6002`（1.1.3 集成合并；tag `1.1.3`）；本轮**未改源码**，审计对象即 1.1.3 头 |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/chrono`、`.../6/ratio`；宿主 C++14 标准库（g++-15）作语义 oracle |
| 审计维度 | explicit 构造边界（rep 构造 / time_point(duration) / 转换构造）、隐式转换方向矩阵（duration/time_point/ratio 安全与有损方向）、safe-bool 与转换运算符缺失、move-only/可拷贝性、赋值/函数实参/返回值/三元条件/const 引用绑定中的隐式转换、比较与 cast 的转换边界 |
| 结论 | **P0 = 0**：84 行 traits 对拍 **84/84 与 std 相同**；86 case 编译接受度矩阵 **deviations = 0**；无 C++14 禁止但可调用的转换、无 C++14 合法转换缺失、无 safe-bool 漏洞、chrono 类型均可拷贝（非 move-only）。P1 = 0；P2 = 4（`cxx14::move` 对无 tag 入口的拷贝型 chrono 类型返回 tag<T>、C++14 模式隐式 move 成员形态、额外公开内部名、测试/契约缺口→本轮补测试） |
| 测试 | 新增 `tests/unit/chrono/conversions_test.cpp`（9 TEST / 324 行，纯 C++98 黑盒） |
| 源码改动 | **无**（`include/cxx14/chrono/*.hpp` 未改动；审计确认 1.1.3 修复未影响 explicit/隐式转换语义） |
| 结果 | chrono 单元 **12/12 PASS**；全量 ctest **308/308 PASS**；负向 chrono **19/19 PASS**；测试纯净度 **8/8 PASS**；新 TU 在 g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 自身告警** |

## 1. 审计口径

- **P 级定义（本轮，与 1.1.4 各模块一致）**
  - **P0**：C++14 明确禁止但 cxx14 可调用/可转换；C++14 合法转换/构造不可用；explicit 失效或过度；safe-bool 漏洞（bool/算术隐式转换）；move-only 类型被错误拷贝或可拷贝类型被错误限制；trait 与可调用性矛盾。
  - **P1**：属性差异影响重载参与/异常规格等，但 C++98 不可精确表达或影响面受限 → 登记。
  - **P2**：既有 B 边界、诊断差异、仅保留名/元数据差异、测试/契约缺口。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 近似边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨）**
  1. **C++14 模式 traits 对拍**：84 行 explicit/隐式转换/safe-bool/可拷贝性 traits，`std::` oracle（g++-15 `-std=c++14`）vs cxx14（`-std=c++14 -I include`）；
  2. **编译接受度矩阵**：86 case，std14 oracle vs cxx14 `g++-4.8 / g++-15 / clang++-22 -std=c++98` + cxx14 C++14 模式；
  3. **C++98 目标档 traits + 多编译器告警**：cxx14 自身 traits（`is_convertible`/`is_constructible`/`is_assignable`/`is_copy_*`）在 C++98 模式逐条核对，新 TU 五编译器 `-Wall -Wextra -pedantic`。
- **探针位置**（只读审计资产，按桌面 tmp 约定、不入库）：
  - `/home/wpx/桌面/tmp/chrono-114-probe/conv_traits.cpp` + `out/conv_traits_{std,cxx14}.txt`（84 行）
  - `/home/wpx/桌面/tmp/chrono-114-probe/conv_matrix.py` + `out/conv_matrix.txt`（86 case）
  - 移动载体边界：`cxx14::move(seconds)` 探针（见 §4.3）

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | explicit/隐式转换/safe-bool/move-only 四维度均与 C++14 一致：rep 构造与 `time_point(duration)` 显式（`is_convertible<int, seconds>` 0、`is_constructible<seconds, int>` 1）；转换构造/转换赋值按 C++14 安全方向隐式、有损与跨时钟方向拒绝；无任何转换运算符/bool 隐式转换；duration/time_point/ratio 均可拷贝、平凡可拷贝（非 move-only）；1.1.3 的构造防护形参未改变任何转换/显式边界 |
| P1 | 0 | 本族无「C++98 可近似而缺失」项 |
| P2 | 4 | ① `cxx14::move` 对无 tag 入口的拷贝型 chrono 类型返回 `tag<T>`（chrono 无 tag 构造/赋值，`seconds b(cxx14::move(a))` 不可用）——move 模块载体约定，bitset/error_code 等拷贝型类型同样如此；C++14 模式 `std::move` 经拷贝构造/赋值可用，C++98 目标档用拷贝；② C++14 模式隐式 move ctor/assign 形态（GCC 6.4 显式 `=default` 拷贝特殊成员抑制 move；1.1.2/1.1.3 已登记，未改）；③ 额外公开内部名（检查 typedef、`__clock_steady_flag` 公开基类、`__chrono_ctor_pass` 等，1.1.3 已登记）；④ 测试/契约缺口（本轮补 9 TEST；契约未登记 explicit/转换矩阵维度，写范围外） |
| B 边界（保持） | 3 类 | ① move 载体边界（`cxx14::move` ↔ tag，见 P2①）；② 契约 #11 默认构造零初始化 B（1.1.3 已登记，不影响转换语义）；③ 1.1.2 已登记的 C++14 模式隐式 move 成员形态 |

## 3. 审计矩阵

> 等级：A = 与 C++14/GCC 6.4 一致；P2 = 登记项；B = 既有 B 边界；N/A = C++14 无此属性。

| # | 维度 | C++14（GCC 6.4 参考） | cxx14 1.1.3 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | duration rep 构造 explicit | `explicit duration(const Rep2&)`；拷贝初始化拒绝 | 一致（`is_convertible<int, seconds>` 0、`is_constructible<seconds,int>` 1；`seconds s = 1;` 拒绝、`seconds s(1);` 可用） | A | `ExplicitRepConstruction`；`conv_traits`（`convert_int_to_SEC` 0/0）；`conv_matrix` 正/负例 |
| 2 | rep 构造 浮点→整型 | 约束拒绝（`seconds(1.5)` ill-formed） | 一致（`is_constructible<seconds,double>` 0；`duration<int>` from `double`/`float` 拒绝） | A | `ExplicitRepConstruction`；`conv_matrix` `neg_sec_direct_double`/`neg_di_ctor_from_double` |
| 3 | rep 构造 可转换 rep（short/bool/char） | 显式允许 | 一致（`seconds(short)`、`seconds(true)`、`duration<int>(char)` 可用；仍不可隐式） | A | `ExplicitRepConstruction`；`conv_matrix` `pos_sec_ctor_from_bool`/`pos_di_ctor_from_char` |
| 4 | duration 转换构造 安全方向 | 非 explicit；`treat_as_floating_point<rep> \|\| (ratio_divide<Period2,period>::den==1 && !treat_as_floating_point<Rep2>)` | 一致：秒→毫秒、int↔long、long long→int、int→double、浮点↔浮点、秒→半秒、两秒→秒、小时→分钟→秒→毫秒→微秒→纳秒 | A | `ImplicitDurationConversions`/`UnitAliasConversionRegression`；`conv_traits` 24 行；`conv_matrix` 正例 |
| 5 | duration 转换构造 有损方向 | 拒绝（毫秒→秒、浮点→整型、整型 ratio 反向、秒→两秒） | 一致（`is_convertible` 全 0；`duration<long> l = duration<double>(1.0)` 拒绝、`duration<int,ratio<1,2>>`→秒 拒绝） | A | 同上；`conv_matrix` 负例 |
| 6 | time_point(duration) 构造 explicit | `explicit time_point(const duration&)` | 一致（`TP t(seconds(1))` 可用、`TP t = seconds(1)` 拒绝；`is_convertible<seconds, TP>` 0、`is_constructible<TP, seconds>` 1） | A | `ExplicitTimePointBoundaries`；`conv_traits`（`construct_TP_SEC` 1/1、`convert_SEC_to_TP` 0/0） |
| 7 | time_point 转换构造 安全方向 | 非 explicit；`is_convertible<Dur2, Dur>` | 一致：秒→毫秒→纳秒、秒→duration<double> 隐式；`tp_ms`→`tp_ns`、`tp_s`→`tp_ms`/`tp_ns`/`tp_double` 可用 | A | `ImplicitTimePointConversions`；`conv_traits`（`convert_TPS_to_TPMS` 等）；`conv_matrix` 正例 |
| 8 | time_point 转换构造 有损/跨时钟 | 拒绝（纳秒→毫秒/秒、浮点 duration→整型 duration、跨 clock） | 一致（`is_convertible` 全 0；`tp_ns`→`tp_ms` 拒绝、跨 clock 拒绝） | A | 同上；`conv_matrix` `neg_tpms_from_tp`/`neg_cross_clock_tp` 等 |
| 9 | time_point ↔ duration 互转 | 无隐式转换 | 一致（`is_convertible<TP, duration>` 0、`<duration, TP>` 0；`tp = seconds(1)` 拒绝） | A | `ExplicitTimePointBoundaries`；`conv_matrix` `neg_tp_assign_from_duration` |
| 10 | 赋值隐式转换 | 安全方向经转换临时量 + 拷贝赋值；有损方向拒绝 | 一致（`m = seconds(2)` 可用、`s = milliseconds(1000)` 拒绝、`tp_ms = tp_s` 可用、`tp_s = tp_ms` 拒绝） | A | `AssignmentConversionBoundaries`；`conv_traits`（`assign_MS_SEC` 1/1、`assign_SEC_MS` 0/0） |
| 11 | 函数实参/返回值/三元/const 引用 | 安全方向隐式转换 | 一致（`accept_seconds(seconds(2))`→2000ms、`count_milliseconds(seconds(1)+ms(500))`→1500、三元 `sec:ms`→ms、`const milliseconds& = seconds(3)` 绑定临时量、`const tp_ms& = tp_s(seconds(4))`） | A | `FunctionAndTernaryBoundaries`；`conv_matrix` `pos_ternary_sec_ms`/`neg_ternary_ms_sec` |
| 12 | 比较/cast 的转换边界 | 比较按 common_type 隐式转换；`duration_cast`/`time_point_cast` 结果类型直接可用 | 一致（`seconds(1)==milliseconds(1000)`、`milliseconds(999)<seconds(1)`、跨 duration 的 time_point 比较；cast 结果赋给目标类型） | A | `ImplicitDurationConversions`/`ImplicitTimePointConversions`/`UnitAliasConversionRegression` |
| 13 | safe-bool / 转换运算符 | chrono 类型无转换运算符、无 `operator bool`；bool/整型/浮点隐式转换均不可用 | 一致（头文件 **0 个转换运算符**；`is_convertible<seconds,bool/int/int64_t/double>`、`<TP,bool/int>`、`<duration<double>,int>`、`<ratio,int/bool>` 全 0；`!seconds(1)`、`if (seconds(1))`、`&&`、`bool b(seconds(1))` 全部拒绝） | A / N/A（无 safe-bool 类型） | `NoBoolOrArithmeticConversions`；`conv_traits` 12 行；`conv_matrix` 11 负例；头文件 `operator` 扫描 |
| 14 | move-only / 可拷贝性 | duration/time_point/ratio 均可拷贝、可赋值、平凡可拷贝 | 一致（`is_copy_constructible/assignable` 1/1、`is_move_constructible/assignable` 1/1、`is_nothrow_copy_constructible` 1/1、`is_trivially_copyable` 1/1；无私有/删除拷贝） | A | `CopyableNotMoveOnly`；`conv_traits` 13 行；`conv_matrix` 拷贝/移动用例 |
| 15 | `cxx14::move` 拷贝型 chrono 类型 | C++14 `std::move(seconds)` 可经拷贝构造/赋值消费 | `cxx14::move` 对非平凡类返回 `tag<T>`；chrono 无 tag 构造/赋值 → `seconds b(cxx14::move(a))` 不可用；C++14 模式 `std::move` 可用（绑定 const&） | B / P2①（move 载体约定；非 chrono 专属） | §4.3；`conv_matrix` `cxx11_sec_move_copyable`（C++14 模式 ACCEPT）、`x_cxx14_move_copy_only`（cxx14 侧 REJECT） |
| 16 | C++14 模式隐式 move 成员 | GCC 6.4 显式 `=default` 拷贝特殊成员 → 无隐式 move | cxx14 仅用户默认构造 → C++14 模式生成隐式 move ctor/assign（值语义等价；traits 对拍一致） | P2②（1.1.2/1.1.3 已登记） | `conv_traits`（`move_ctor_SEC`/`move_assign_SEC` 1/1）；源码对照 |
| 17 | 额外公开内部名 | GCC 6.4 无检查 typedef / 无 clock 基类 | 公开检查 typedef、`__clock_steady_flag` 公开基类、`__chrono_ctor_pass`、`__ratio_max` 等保留名 | P2③（1.1.3 已登记） | 源码对照 |
| 18 | 测试/契约缺口 | — | 1.1.3 无 explicit/隐式转换/safe-bool 专项测试；契约未登记转换方向矩阵 | P2④（本轮补测试） | 本文件 §4 |

## 4. 证据与结果

### 4.1 traits 对拍（84 行）

`conv_traits.cpp`（C++14 模式，std traits on cxx14 类型 vs std oracle）：

```text
rows=84   same=84   diff=0
```

覆盖：explicit/隐式 rep 构造（12 行）、duration 转换方向（27 行）、time_point 转换（18 行）、safe-bool/无算术转换（12 行）、可拷贝性/平凡性（15 行），合计 84 行。C++98 目标档用 cxx14 自身 traits 复核（`is_convertible`/`is_constructible`/`is_assignable`/`is_copy_*` 逐条与预期一致）。

### 4.2 编译接受度矩阵（86 case × 5 配置）

`conv_matrix.py`：std14 oracle（`g++-15 -std=c++14`）vs cxx14（`g++-4.8 / g++-15 / clang++-22 -std=c++98` + cxx14 C++14 模式）：

```text
cases=86 deviations=0
```

| 组 | case 数 | 结果 |
|---|---:|---|
| 正向转换/构造（explicit 直构、安全方向转换、time_point 转换、赋值、函数/三元、拷贝） | 37 | 全部一致 ACCEPT |
| 负向（拷贝初始化被拒、有损/跨时钟方向、safe-bool 禁止形态、有损赋值） | 45 | 全部一致 REJECT |
| C++11 语法形态（`seconds s{1}`、`TP t{seconds(1)}`、C++14 模式 `std::move`） | 3 | 仅 C++14 模式比对，与 std 一致 ACCEPT（C++98 档不可拼写，n/a） |
| `cxx14::move` 拷贝型边界（x 类） | 1 | std 侧 ACCEPT（oracle 校验）；cxx14 侧 REJECT（登记 B，见 §4.3） |

### 4.3 `cxx14::move` 载体边界（B 登记，非 P0）

`cxx14::move` 对非平凡类左值返回 `tag<T>`（move.hpp 入口 ②）；chrono 类型没有 tag 构造/赋值（GCC 6.4 chrono 无 `T&&` API），因此：

```cpp
seconds a(1);
seconds b(cxx14::move(a));   // cxx14：tag<seconds> 无对应构造 → 拒绝
seconds c(std::move(a));     // C++14 模式：std::move 返回 seconds&&，拷贝构造 const& 绑定 → 可用
```

- **C++14 模式**：`std::move` 对 chrono 类型完全可用（`conv_matrix` `cxx11_sec_move_copyable`、`cxx11_tp_move_copyable` ACCEPT；`conv_traits` 的 move traits 1/1 与 std 相同）；
- **C++98 目标档**：移动语义由 `cxx14::move` + tag 载体表达，只有提供 tag 构造/赋值的类型（tuple/pair/vector/smart_ptr 等）参与；拷贝型类型（chrono、bitset、error_code 等）按拷贝使用，`cxx14::move` 返回的 tag 无消费者；
- 该行为属 **move 模块载体约定**（容器/`callable_store` 以 `is_constructible<T, const tag<T>&>` 探测，对无 tag 入口类型自动回退拷贝），不是 chrono 专属缺陷，登记为 B/P2①，本轮不改 chrono 源码（若后续 move 轮次调整拷贝型类型的 `move` 策略，chrono 无需改动）。

### 4.4 新增测试 `tests/unit/chrono/conversions_test.cpp`（9 TEST / 324 行）

| TEST | 覆盖 |
|---|---|
| `ChronoConv.ExplicitRepConstruction` | rep 构造显式（`is_convertible` 0 / `is_constructible` 1）、浮点→整型拒绝、可转换 rep（short/bool/char）显式允许 |
| `ChronoConv.ImplicitDurationConversions` | 安全方向运行时值（秒→毫秒、int↔long、long long→int、int→double、浮点↔浮点、ratio 半秒/两秒）、有损方向 traits、显式构造自 duration、比较隐式公共类型 |
| `ChronoConv.ImplicitTimePointConversions` | 秒→毫秒→纳秒、秒→浮点 duration、显式 `time_point(duration)`、有损/跨时钟拒绝、time_point 比较 |
| `ChronoConv.ExplicitTimePointBoundaries` | `is_constructible`/`is_convertible` 边界、多参越权拒绝、time_point↔duration 无转换 |
| `ChronoConv.NoBoolOrArithmeticConversions` | 无 bool/整型/浮点转换、无转换运算符、无 `bool(seconds)`/`int(seconds)` |
| `ChronoConv.AssignmentConversionBoundaries` | 赋值安全方向运行时值与 traits、有损赋值拒绝 |
| `ChronoConv.FunctionAndTernaryBoundaries` | 函数实参/返回值、三元条件、const 引用绑定临时量 |
| `ChronoConv.CopyableNotMoveOnly` | 拷贝构造/赋值运行时值、copy/move/nothrow/trivially-copyable traits |
| `ChronoConv.UnitAliasConversionRegression` | 小时/分钟/秒/毫秒/微秒/纳秒方向、`duration_cast`/`time_point_cast` 结果隐式使用 |

### 4.5 命令与结果（桌面 tmp 构建目录，串行 `-j3`）

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-114-worktrees/chrono-atomic-tuple \
      -B /home/wpx/桌面/tmp/chrono-114-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/chrono-114-build -j3
ctest -L cxx14_module_chrono        # 12/12 PASS（含新增 conversions_test）
ctest                               # 308/308 PASS
python3 tools/run_negative_tests.py --repo . --module chrono   # 19/19 PASS
python3 tools/test_purity.py --repo . --module chrono --gate   # 8/8 PASS
```

| 项 | 结果 |
|---|---|
| chrono 单元（`ctest -L cxx14_module_chrono`） | **12/12 PASS**（新增 `cxx14_test_unit_chrono_conversions_test`） |
| 全量 `ctest` | **308/308 PASS** |
| 负向用例（module chrono） | **19/19 PASS**（既有锁定负向不回归） |
| 测试纯净度门禁（module chrono） | **8/8 PASS** |
| 新 TU 自身告警 | g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 条自身告警** |

## 5. P2 / B 登记（本轮未改或仅补测试）

| # | 项 | 等级 | 说明 |
|---|---|---|---|
| ① | `cxx14::move` 拷贝型 chrono 类型 | B（move 载体约定）/ P2 | `cxx14::move` 对非平凡类返回 `tag<T>`；chrono 无 tag 构造/赋值，故 `cxx14::move(seconds)` 不可消费。C++14 模式 `std::move` 经拷贝构造/赋值可用；C++98 目标档拷贝即可；bitset/error_code 等拷贝型类型同此约定。非 chrono 缺陷，本轮未加 tag 构造（会新增 C++14 不存在的公开构造面） |
| ② | C++14 模式隐式 move 成员 | P2（1.1.2/1.1.3 已登记） | GCC 6.4 显式 `=default` 拷贝特殊成员抑制隐式 move；cxx14 仅用户默认构造 → C++14 模式生成隐式 move ctor/assign。值语义等价、traits 对拍一致；C++98 目标档无隐式 move |
| ③ | 额外公开内部名 | P2（1.1.3 已登记） | 检查 typedef、`__clock_steady_flag` 公开基类、`__chrono_ctor_pass`、`__ratio_max` 等保留名；标准合法程序不受影响 |
| ④ | 测试/契约缺口 | P2 | 1.1.3 无 explicit/隐式转换/safe-bool 专项测试；本轮补 9 TEST。`docs/test-contract/chrono.md` 未登记转换方向矩阵/显式边界维度（写范围限定 `docs/验证/1.1.4/chrono.md`，契约未改） |

## 6. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/chrono/conversions_test.cpp` | **新增**：9 TEST / 324 行，explicit 构造边界、duration/time_point 隐式转换方向、safe-bool 缺失、赋值/函数/三元/const 引用转换、可拷贝性、单位别名与 cast 回归 |
| `docs/验证/1.1.4/chrono.md` | **新增**：本验证报告 |
| `include/cxx14/chrono/*.hpp` | **未改**（P0 = 0；1.1.3 头直接通过全部对拍） |

基线 `4a0f6002`（1.1.3）；分支 `ver114/chrono-atomic-tuple`；不 push。

### 复现命令（探针，桌面 tmp）

```sh
# traits 对拍（C++14 模式）
g++-15 -std=c++14 -DSTD_SIDE conv_traits.cpp -o ct_std && ./ct_std > out/conv_traits_std.txt
g++-15 -std=c++14 -I <worktree>/include -DCXX14_SIDE conv_traits.cpp -o ct_cxx && ./ct_cxx > out/conv_traits_cxx14.txt
# 编译接受度矩阵
python3 /home/wpx/桌面/tmp/chrono-114-probe/conv_matrix.py
```
