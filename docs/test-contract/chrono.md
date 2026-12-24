# 契约文件 · chrono

> 测试体系同步：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；§2/§4/§5 历史 oracle/mutation/覆盖率叙述已改为存档。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `chrono`（聚合头 `#include <cxx14/chrono/chrono.hpp>`；公开头共 2 个） |
| 公开头文件 | `include/cxx14/chrono/chrono.hpp`（1292 行）、`include/cxx14/chrono/ratio.hpp`（729 行）；共 **2** 个公开头（排除 `detail/`；合计 2021 行） |
| 标准依据 | C++14 `[time]` 20.11：`[time.duration]` 20.11.5、`[time.duration.arithmetic]` 20.11.5.3、`[time.duration.cast]` 20.11.5.7、`[time.duration.values]` 20.11.5.9、`[time.point]` 20.11.6、`[time.point.cast]` 20.11.6.9、`[time.clock]` 20.11.7（system_clock/steady_clock/high_resolution_clock）、`[time.ratio]` 20.11.4 与 `[ratio]` 20.4；多实参 `common_type` 见 `[meta.trans.other]`；cppreference `<chrono>`/`<ratio>` C++14 页面 |
| 兼容性分类来源 | `docs/API分析/04-chrono.md`（57 项：A43/B12/C2/D0）、`docs/cxx14兼容说明.md` §10 |
| 测试目录 | `tests/unit/chrono/`（13 个主 TU + 2 个辅助 TU / 98 个 TEST）；`tests/cxx14/chrono/`（8 个 TU / 36 个 TEST）；`tests/negative/chrono/`（29 条负向用例；1.1.11 删除 1 条 N3 后由 30→29）；跨模块断言见 `tests/integration/`（2 个 TU / 6 个 TEST） |
| 契约维护 | 本轮测试重写同步 + 1.1.6 属性族复核（counts 同步；task-160 按当前树实测同步测试行号/计数与 GCC 6.4 基准口径）+ 1.1.7 virtual/override/final 属性审查（task-171 同步 cxx14 5 TU / 21 TEST、负向 20 条，见 §14）+ 1.1.8 标准属性/对齐/TLS 审查（task-189 同步 cxx14 6 TU / 26 TEST、负向 23 条、契约 59 行 A40/B9/C9/D1，见 §15）+ 1.1.9 声明与链接审查（task-225 同步 cxx14 7 TU / 30 TEST、负向 28 条、B-1..B-3 边界，见 §16）+ 1.1.10 标准属性域审查（task-245 同步 cxx14 8 TU / 36 TEST、unit 13 主 TU / 98 TEST、负向 30 条、契约 61 行 A41/B10/C9/D1，见 §17）：§1「测试用例/测试证据」列由 `tests/` 中的 `// CONTRACT: <契约文件 stem>:<行号>` 标记回填（格式 `<相对 tests/ 路径>:TEST(Suite, Name)`）；1.1.6/1.1.7/1.1.8/1.1.9/1.1.10 复核报告见 `docs/验证/1.1.6/chrono.md`、`docs/验证/1.1.7/chrono.md`、`docs/验证/1.1.8/chrono.md`、`docs/验证/1.1.9/chrono.md`、`docs/验证/1.1.10/chrono.md` |
| 完成状态 | **1.1.6 constexpr/auto/返回类型交付（§13）+ 1.1.7 virtual/override/final 属性审查（§14；task-171，P0=0、库文件 0 改动）+ 1.1.8 标准属性/对齐/TLS 审查（§15；task-189，P0=0、库文件 0 改动）+ 1.1.9 声明与链接审查（§16；task-225，P0=0、库文件 0 改动；新增 cxx14 1 TU / 4 TEST、负向 5 条、B-1..B-3 登记）+ 1.1.10 标准属性域审查（§17；task-245，P0=0、库文件 0 改动；新增 cxx14 1 TU / 6 TEST、unit 1 主 TU / 5 TEST、负向 2 条、B-1..B-3 登记）**：契约 61 行（A 41 / B 10 / C 9 / D 1）；公开头 `chrono.hpp` 1292 行 / `ratio.hpp` 729 行；`tests/unit/chrono/` 13 个主 TU + 2 个辅助 TU / 98 TEST；`tests/cxx14/chrono/` 8 个 TU / 36 TEST；负向 30 条；契约对账 `python3 tools/check_contract_refs.py --repo . --module chrono`（以命令输出为准）；覆盖率以 `tools/coverage_report.py --module chrono --gate` 输出为准 |

**A/B/C/D 计数**：A 类 41 行（含 #62）、B 类 10 行（#9、#11、#36 为 B/C 按 B 计、#51、#56、#57–#61）、C 类 9 行（#45–#50、#52–#54）、D 类 1 行（#55），共 **61 行**（§1 编号沿用上游清单，跳号 #40；#57–#60 为 1.1.8 标准属性/对齐/TLS 边界登记；#61/#62 为 1.1.10 类型/成员/模板属性审查的 B 边界与 A 矩阵）。

**模块性质（覆盖率口径关键）**：chrono 是「模板 + 少量运行期时钟」混合模块。公开头里的
`ratio` 四则/比较、`duration`/`time_point` 算术、`common_type` 特化全部是编译期模板；
`system_clock::now()`/`steady_clock::now()`/`to_time_t`/`from_time_t` 是运行期代码。
gcov 只统计真实编译出的行/分支（模板实例化才进分母），因此两条线必须同时做：
①用**穷举式实例化矩阵**把模板公开头编译到（`ratio` 大整数路径、`duration_cast` 四路分派、
`common_type` 1~8 元、比较/算术各 rep 组合）；②用**运行期断言**覆盖时钟后端与 ODR 路径。
时钟测试**不依赖真实时间**：只用「同一进程内的差值/单调性/往返误差上界」，不比较绝对时刻。

**标准勘误（以标准为准）**：曾有描述写「`duration<short>+duration<short>` 必须是
`duration<int>`（整型提升）」与 C++14 标准不符。[meta.trans.other] 规定
`common_type<T,T>` = `decay<T>`（同类型**不做**整型提升），属标准强制可观察语义，cppreference 与 GCC 6.4/标准一致（宿主 libstdc++/libc++/MSVC STL 亦一致）；实测（本机 g++ 15.2 `-std=c++14`）：
`sizeof(std::chrono::duration<short>(2)+std::chrono::duration<short>(3)) == 2`，
`std::common_type<short,short>::type == short`。本契约按**标准**写：
`duration<short>+duration<short>` → `duration<short>`；`duration<unsigned char>+…` →
`duration<unsigned char>`（值 44，不是 300）；`duration<bool>+…` → `duration<bool>`（值 1）。
本契约按标准语义交付。

## 1. 接口契约表

> 分类：**A** 语义等价；**B** 有边界近似（边界写明并测试）；**C** C++98 不可诚实模拟
> （显式不提供，负向用例证明）；**D** C++11/14 后废弃（不提供）。
> 「测试用例」列由 `tests/` 中的 `// CONTRACT:` 标记回填（格式 `<相对 tests 路径>:TEST(Suite, Name)`）；「已覆盖」有标记即 `[x]`。

### 1.1 `<ratio>`（`[time.ratio]`/`[ratio]`，全部 A 类）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 1 | `ratio<N, D=1>`：`num`/`den`/`type` | A | [ratio] 20.4/1 | 编译期最简有理数；`num/den` 既约、`den>0`、符号在 `num`；`type` = 归一化自身 | `D<0` 由 `num` 携带符号；`\|N\|,\|D\|` 超出 `intmax_t` 为编译错误；`D==0` 为编译错误 | 编译期（不抛） | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, NormalizationSignAndType)`；`unit/chrono/ratio_test.cpp:TEST(ChronoRatio, NormalizationAtIntmaxBoundary)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, QualifiedOperatorsAndRatioAliasesResolveAtNamespaceScope)` | `[x]` |
| 2 | `ratio<N,D>::num/den` 的**类外定义（ODR）** | A | [ratio] 20.4/2-3；[basic.def.odr] | 取地址/绑定引用（ODR-use）在 `-O0` 下必须链接成功 | C++98 无 `constexpr`；实现以 `static const CXX14_DETAIL_CONSTEXPR` + 类外 `const CXX14_DETAIL_CONSTEXPR` 定义 + `push_macro` 保留原文（C++98/C++11 档展开为 `const`，C++14 档展开为 `constexpr`；历史 BUG-CHRONO-002 回归面；1.1.6 §13） | — | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, StaticMemberDefinitionsAreOdrUsable)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, RatioStaticMembersAreOdrUsableAcrossTus)` | `[x]` |
| 3 | SI 前缀别名 16 个：`atto…exa` | A | [ratio.si] 20.4/2 | `num`/`den` 与标准表逐项一致（10^-18…10^18） | 超长整型字面量在 LLP64/-pedantic 下的写法由实现按平台分档，**不改变值** | — | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, SiPrefixes)` | `[x]` |
| 4 | `ratio_add<R1,R2>`（`type`/`num`/`den`） | A | [ratio.arithmetic] 20.4/3 | 精确和（或差）并约分；接受集合 = 最终结果可表示者 | **中间量任意精度**：中间乘积超 `intmax_t` 但最终可表示时必须接受（`max/1 + -max/2 = max/2`）；C++14 里 `ratio_add` 是 alias template，本库为类模板，需经 `::type`/`::num`/`::den`（等价用法已测） | 最终不可表示为编译错误 | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, Add)` | `[x]` |
| 5 | `ratio_subtract<R1,R2>` | A | 同上 | 同上 | 同上 | 同上 | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, Subtract)` | `[x]` |
| 6 | `ratio_multiply<R1,R2>` | A | 同上 | 精确积并约分；溢出为编译错误 | 中间量约分后仍不可表示 → 编译错误（负向用例） | 溢出 → 诊断 | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, Multiply)` | `[x]` |
| 7 | `ratio_divide<R1,R2>` | A | 同上 | 精确商并约分；除数为 0 → 编译错误 | 同上 | 除零 → 诊断 | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, Divide)` | `[x]` |
| 8 | `ratio_equal/not_equal/less/less_equal/greater/greater_equal` | A | [ratio.comparison] 20.4/4 | `integral_constant<bool,…>`；跨符号/大数精确比较 | 比较走任意精度中间量（不因乘法溢出误判） | — | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, Comparisons)` | `[x]` |
| 9 | `intmax_t`/`uintmax_t`/`int64_t`/`uint64_t` 公开别名 | B | [cstdint] 18.4（C++98 无该头） | 提供与标准同宽度的公开类型名，供 `ratio` 实参使用 | C++98 无 `<cstdint>`；由平台层给出 64 位定宽类型（A/B 平台近似，宽度断言锁定 8 字节） | — | O(1) | `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, IntmaxWidths)` | `[x]` |

### 1.2 `duration`（`[time.duration]` 20.11.5，全部 A 类，另有登记边界）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 10 | `duration<Rep, Period=ratio<1>>`：`rep`/`period` | A | [time.duration] 20.11.5/1 | `rep` 为算术类型（非 duration）；`period` 为正的 `ratio`；类型别名精确 | 非法 `Rep`/`Period` 编译期拒绝（负向） | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, RepPeriodTypes)` | `[x]` |
| 11 | `duration()` 默认构造 | B | [time.duration.cons] 20.11.5.1 | `= default`（内建 rep 默认初始化=值不确定） | **1.0.8 复核保留 B（含 value-init 语义）**：`= default` 在 C++14 使 `duration<int>` 为**平凡默认构造**——`duration<int> d;` 默认初始化不写值（不确定），而 `duration<int> d{};`/`duration<int>()` 值初始化先零初始化（`count()==0`）。C++98 无法写 `= default` 且 converting 构造模板会抑制隐式默认构造（g++ `-std=c++98` 实测），任何用户构造只能二选一：本库零初始化 → value-init 与 std 一致、default-init 比 std 更确定（本 B 边界）；若删零初始化则 default-init 一致但 value-init 不再保证 0。**不得以任一近似冒充 A**，故保留 B | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, DefaultConstructZeroInitializes)` | `[x]` |
| 12 | `explicit duration(const Rep2&)` | A | 同上 | `is_convertible<Rep2,rep>` 且 `treat_as_floating_point<rep>` 或 `!treat_as_floating_point<Rep2>` 才参与；否则编译错误（负向） | 浮点 rep 有损转换约束 | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, ExplicitRepConstruction)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, ConstructorConstraintMatrixMatchesGcc64AndStandard)` | `[x]` |
| 13 | 转换构造 `duration(const duration<Rep2,Period2>&)` | A | 同上 | `treat_as_floating_point<rep>` 或 `ratio_divide<Period2,period>::den==1`；且非浮点→整形的截断必须显式 | 有损方向只能 `duration_cast`（负向） | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, ConversionConstruction)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, ConstructorConstraintMatrixMatchesGcc64AndStandard)` | `[x]` |
| 14 | `count()` | A | [time.duration.observer] 20.11.5.2 | 返回 `rep` 计数值 | — | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, CountObserver)` | `[x]` |
| 15 | 算术：`+ -`（一元/二元）、`++ -- ++(int) --(int)`、`+= -= *= /= %=` | A | [time.duration.arithmetic] 20.11.5.3 | 二元 `+ -` 结果类型 = `common_type<duration,duration>::type`；`*= /= %=` 右操作数为 `rep`（`duration` 版本为 `%` 的 `duration` 重载）；返回类型精确 | **窄 rep 类型契约（历史 BUG-CHRONO-001 回归面）**：同 rep 的公共类型 = `decay<Rep>`，**不做整型提升** → `duration<short>+duration<short>` 是 `duration<short>`、`duration<unsigned char>+…` 值回绕 44、`duration<bool>+…` 值 1；`%=(rep)` 对浮点 rep 在标准里是 SFINAE 无此重载，本库是实例化错误（B，见 #36）；**整数 rep 算术溢出 = 有符号 UB**（标准不承诺饱和/回绕；`duration::max()+duration(1)` 等极端值在 UBSan 下报 signed integer overflow，`HUNT-R3-B-S3`，见 §1.6 补充登记） | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, MemberArithmetic)`；`unit/chrono/duration_test.cpp:TEST(ChronoDuration, NarrowRepTypeContract)` | `[x]` |
| 16 | `duration::zero()/min()/max()` | A | [time.duration.special] 20.11.5.9 | `zero()`=0；`max()`=`numeric_limits<rep>::max()`；`min()`=`numeric_limits<rep>::lowest()`（C++14 语义：整型=min、浮点=-max） | `duration_values` 提供同值 | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, SpecialValues)` | `[x]` |
| 17 | `duration_values<Rep>::zero/max/min` | A | [time.duration.values] 20.11.5.9 | 同上（`lowest()` 的 C++98 等价物） | 浮点 rep 的 `min` 是 `-max` | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, DurationValues)` | `[x]` |
| 18 | `treat_as_floating_point<Rep>` | A | [time.trait] 20.11.5.10 | `integral_constant<bool, is_floating_point<Rep>::value>` | — | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, TreatAsFloatingPoint)` | `[x]` |
| 19 | `duration_cast<ToDur>(d)` | A | [time.duration.cast] 20.11.5.7 | 公共 rep 上 `count()*CF::num/CF::den`，整数除法**向零截断**；`ToDur` 非 duration → 无重载（负向） | 截断方向例：`-1500ms → -1s`；`1999ns→1us`；浮点 rep 保留小数 | — | O(1) | `unit/chrono/duration_cast_test.cpp:TEST(ChronoDurationCast, ConversionMatrix)`；`unit/chrono/duration_cast_test.cpp:TEST(ChronoDurationCast, TruncationTowardZero)`；`unit/chrono/duration_cast_test.cpp:TEST(ChronoDurationCast, FloatingRep)`；`unit/chrono/duration_cast_test.cpp:TEST(ChronoDurationCast, ResultTypeAndDispatchBranches)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, DurationAliasesFeedThreadSleep)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, FutureWaitForUsesChronoDuration)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, ConditionVariableWaitForTimeoutAndNotification)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, DurationAndTimePointArithmetic)` | `[x]` |
| 20 | 单位别名：`nanoseconds/microseconds/milliseconds/seconds/minutes/hours` | A | [time.duration.aliases] 20.11.5.11 | `rep=int64_t`；period 分别为 `nano/micro/milli/ratio<1>/ratio<60>/ratio<3600>`；`sizeof(rep)==8` | `int64_t` 来自平台定宽类型 | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, StandardAliases)`；`integration/chrono_thread_test.cpp:TEST(ChronoConcurrencyChain, DurationAliasesFeedThreadSleep)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, DurationAndTimePointArithmetic)` | `[x]` |
| 21 | 自由 `operator+/-`（duration,duration） | A | [time.duration.arithmetic] 20.11.5.3 | 结果 = `common_type`；精度不丢（秒+毫秒→毫秒） | 窄 rep 见 #15 | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, FreeAddSubtract)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, QualifiedOperatorsAndRatioAliasesResolveAtNamespaceScope)` | `[x]` |
| 22 | 自由 `operator*`（duration×rep、rep×duration） | A | 同上 | 结果 rep = 公共 rep，period 不变 | 浮点标量参与时公共 rep 为浮点 | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, FreeMultiply)` | `[x]` |
| 23 | 自由 `operator/`（duration/rep、duration/duration） | A | 同上 | duration/rep 保 period；duration/duration 返回公共 rep 的比值（`common_type<rep1,rep2>`） | — | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, FreeDivide)` | `[x]` |
| 24 | 自由 `operator%`（duration%rep、duration%duration） | A | 同上 | 结果类型同 `+`/`-` 的公共类型；`%duration` 的右操作数不能是 duration 时 SFINAE 质量见 §1.6 边界 | — | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, FreeModulo)` | `[x]` |
| 25 | 比较 `== != < <= > >=` | A | [time.duration.comparisons] 20.11.5.8 | 转公共类型后比较；跨单位语义正确（`1s == 1000ms`） | 窄 rep 的公共类型同 #15 | — | O(1) | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, Comparisons)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, DurationAndTimePointArithmetic)` | `[x]` |

### 1.3 `time_point`（`[time.point]` 20.11.6）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 26 | `time_point<Clock,Dur=Clock::duration>`：`clock`/`duration`/`rep`/`period` | A | [time.point] 20.11.6/1 | 类型别名精确；`Clock` 需有 `duration` | 非法 Clock 编译期拒绝（负向） | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, TypeAliases)` | `[x]` |
| 27 | `time_point()` / `explicit time_point(const duration&)` | A | [time.point.cons] 20.11.6.1 | 默认 = `duration::zero()`（epoch）；duration 构造必须 explicit | 隐式转换不允许（负向） | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, ConstructAndObserve)` | `[x]` |
| 28 | 转换构造 `time_point(const time_point<Clock,Dur2>&)` | A | 同上 | 仅当 `is_convertible<Dur2,Dur>` 才参与（非同 Clock 不允许） | 跨 clock 转换编译错误（负向） | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, ConvertingConstruction)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, ConstructorConstraintMatrixMatchesGcc64AndStandard)` | `[x]` |
| 29 | `time_since_epoch()` | A | [time.point.observer] 20.11.6.2 | 返回 `duration` | — | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, TimeSinceEpoch)` | `[x]` |
| 30 | `operator+=/-=(duration)` | A | [time.point.arithmetic] 20.11.6.3 | 就地加减 | — | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, MemberArithmetic)` | `[x]` |
| 31 | `time_point::min()/max()` | A | [time.point.special] 20.11.6.9 | `time_point(duration::min()/max())`；`min()<max()` | — | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, SpecialValues)` | `[x]` |
| 32 | `time_point_cast<ToDur>(tp)` | A | [time.point.cast] 20.11.6.10 | 结果 `time_point<Clock,ToDur>`，内部 `duration_cast` 截断 | `ToDur` 非 duration → 无重载（负向） | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, Cast)` | `[x]` |
| 33 | 自由 `tp+duration`、`duration+tp`、`tp-duration`、`tp-tp` | A | [time.point.arithmetic] 20.11.6.3 | 结果 time_point 的 duration = 公共类型；`tp-tp` 返回公共 duration（同 clock 才可减） | 不同 clock 的 `tp-tp` 编译错误（负向） | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, FreeArithmetic)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, DurationAndTimePointArithmetic)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, QualifiedOperatorsAndRatioAliasesResolveAtNamespaceScope)` | `[x]` |
| 34 | `time_point` 比较 `== != < <= > >=` | A | [time.point.comparisons] 20.11.6.6 | 同 clock，转公共 duration 后比较 | 跨 clock 比较编译错误（负向） | — | O(1) | `unit/chrono/time_point_test.cpp:TEST(ChronoTimePoint, Comparisons)` | `[x]` |

### 1.4 时钟（`[time.clock]` 20.11.7）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 35 | `system_clock`：`duration/rep/period/time_point`、`is_steady`、`now()`、`to_time_t`、`from_time_t` | A | [time.clock.system] 20.11.7.1 | 墙钟；`is_steady==false`；`now()` 返回当前墙钟；`to_time_t` 秒级截断、`from_time_t` 往返误差 ≤1s（同一时刻）；`duration=nanoseconds`、`rep=int64_t` | 时钟源实现定义（posix gettimeofday/clock_gettime、win FILETIME、其它 time()）；**POSIX 实际用 `gettimeofday` → 微秒粒度（纳秒字段低 3 位十进制恒 0，狩猎实测最小 tick ≈1026ns；libstdc++ Linux 的 std::chrono 为 ns）**；win32 为 FILETIME（100ns 源）；single 后端为 `time()`（秒）；epoch=Unix 纪元（B 类平台前提）；**测试不断言绝对时刻**，只用往返差值/单调性 | `noexcept`（`throw()`） | O(1) | `unit/chrono/clock_test.cpp:TEST(ChronoClock, SystemClockTypeAndTimeConversion)`；`integration/xintegration_chrono_atomic_test.cpp:TEST(IntegrationChronoAtomic, DurationAndTimePointArithmetic)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, ClockIsSteadyAndNowLinkAcrossTus)` | `[x]` |
| 36 | `steady_clock`（条件提供）：`duration/rep/period/time_point`、`is_steady`、`now()` | B/C | [time.clock.steady] 20.11.7.2 | 单调不倒退；`is_steady==true`；`now()` 单调 | **B**：仅在有单调时钟源平台提供；无源平台 **C 类不提供**（`CXX14_CHRONO_HAS_STEADY_CLOCK==0`，显式 `#error` 拒绝假实现）；epoch 未指定；不保证跨 suspend/重启连续；**单调源取时失败时 fail-fast（POSIX `abort()`、win32 QPC 频率异常同样 abort），不静默返回 0/不倒退**（BUG-CHRONO-005） | `noexcept` | O(1) | `unit/chrono/clock_test.cpp:TEST(ChronoClock, SteadyClockMonotonicAndOdr)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, ClockIsSteadyAndNowLinkAcrossTus)` | `[x]` |
| 37 | `high_resolution_clock` | A | [time.clock.hires] 20.11.7.3 | 最短 tick 时钟；标准允许 alias | 本库 = `system_clock`（libstdc++ 同款；实现定义，登记为 B 边界：允许为 system 或 steady） | — | O(1) | `unit/chrono/clock_test.cpp:TEST(ChronoClock, HighResolutionClock)` | `[x]` |
| 38 | `is_steady` 的 **ODR 定义**（类模板基类方案） | A | [time.clock.general] 20.11.7/2；[basic.def.odr] | `&system_clock::is_steady`、`&steady_clock::is_steady` 在 `-O0` 多 TU 下必须链接通过且值正确；`sizeof/is_empty` 不变 | 历史 BUG-CHRONO-002 回归面：非模板 static 成员在 MinGW PE/COFF 上 weak 不可靠 → 用类模板基类 COMDAT；取址类型仍 `const bool*` | — | O(1) | `unit/chrono/clock_test.cpp:TEST(ChronoClock, SteadyFlagIsOdrUsable)`；`unit/chrono/clock_test.cpp:TEST(ChronoClock, SteadyClockMonotonicAndOdr)`；`cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, ClockIsSteadyAndNowLinkAcrossTus)` | `[x]` |
| 39 | `steady_clock` 默认能力档（`CXX14_CHRONO_HAS_STEADY_CLOCK` 默认 1） | A | [time.clock.steady] 20.11.7.2；—（实现提供） | 默认测试矩阵中 `steady_clock` 可用且 `is_steady==true`、`now()` 单调不倒退；`CXX14_CHRONO_HAS_STEADY_CLOCK` 默认 1（无单调源平台不伪装，平台层 `#error` 诚实拒绝） | 特性宏的可配置关闭档（`#define ... 0` 复现无源平台）属**平台/构建配置边界**，不属跨平台测试契约；测试矩阵不引用该能力宏（默认宏存在性由 API 清单/宏残留门禁锁定，行为由 C++14 测试直接断言 `steady_clock`） | — | O(1) | `tests/cxx14/chrono/chrono_cxx14_steady_contract_test.cpp:TEST(ChronoSteadyContract, DefaultSteadyClockAvailableAndMonotonic)` | `[x]` |
| 41 | 用户宏保留（`push_macro/pop_macro`） | A | [cpp.replace] 16.3 | `#include <cxx14/chrono/chrono.hpp>` 前后用户自定义的 `constexpr`/`noexcept` 宏状态不变（库头临时覆盖后恢复，无语言模式分支；1.1.6 起 C++14 档 `constexpr` 映射为自指 `constexpr`、`noexcept` 映射为 `CXX14_DETAIL_NOEXCEPT`，不改变用户定义宏） | 历史 BUG-CXX14-002（chrono 部分）回归面：禁止公共头无条件 `#undef` 用户宏；跨平台测试锁**正向可移植子集**（普通用户宏快照 + 语义，`const_test.cpp` 等），关键字宏形态依赖宿主 STL 包含顺序与语言模式，不属跨平台测试契约（平台边界由库头 push/pop 实现评审保证） | — | O(1) | `unit/chrono/const_test.cpp`（用户宏普通快照/语义）；原 `hooks_test.cpp` 已随铁面测试整改移除 | `[x]` |

### 1.5 `common_type` 特化（`[time.duration]` 20.11.5.1 / `[meta.trans.other]`）

| # | 接口签名 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| 42 | `common_type<duration<R1,P1>, duration<R2,P2>>`（2 元） | A | [time.duration] 20.11.4.3；[meta.trans.other] | `duration<common_type<R1,R2>::type, ratio<gcd(num1,num2), (den1/gcd)*den2>>` | 无公共 rep 时为硬错误（C++98 无表达式 SFINAE，见 §1.6 #44） | — | O(1) | `unit/chrono/common_type_test.cpp:TEST(ChronoCommonType, DurationBinary)` | `[x]` |
| 43 | `common_type<time_point<C,D1>, time_point<C,D2>>`（2 元） | A | 同上 | `time_point<C, common_type<D1,D2>::type>`；不同 Clock 无特化 | 不同 clock 属无可比类型（不做） | — | O(1) | `unit/chrono/common_type_test.cpp:TEST(ChronoCommonType, TimePointBinary)` | `[x]` |
| 44 | `common_type<T1..TN>` 3~8 元（全 duration / 全 time_point） | A | [meta.trans.other]/3（递归定义） | 逐元递归等价：`common_type<common_type<T1,T2>::type,T3,…>`；**不得截断**（历史 BUG-CHRONO-004 回归面：3 元 `1e6s,1/3000s` 的 3e9 计数不得变 `-1294967296`） | C++98 无变参模板 → 3~8 元逐级展开；duration/time_point 混合形态在标准下也无公共类型（不做） | — | O(1) | `unit/chrono/common_type_test.cpp:TEST(ChronoCommonType, DurationTernaryToOctal)`；`unit/chrono/common_type_test.cpp:TEST(ChronoCommonType, TimePointTernaryToOctal)` | `[x]` |

### 1.6 边界 / 近似 / C / D 分类汇总

| # | 接口/行为 | 类 | 标准条款 | 语义要求与边界 | 测试/负向用例 | 已覆盖 |
|---|---|---|---|---|---|---|
| 45 | `duration<duration<…>,…>` / `duration<T, 非ratio>` / `duration<T, ratio<非正>>` | C（拒绝） | [time.duration]/1,2 | 标准要求 `Rep` 非 duration、`Period` 为正 ratio；本库编译期拒绝（`__chrono_assert_*`） | `neg_duration_rep_duration.cpp`、`neg_duration_period_not_ratio.cpp`、`neg_duration_period_nonpositive.cpp` | [x] |
| 46 | `duration` 有损隐式转换（浮点→整型 rep 或 小单位→大单位） | C（拒绝） | [time.duration.cons] 20.11.5.1 | 有损方向只能显式 `duration_cast`；隐式 copy-init 必须编译失败 | `neg_duration_implicit_narrow.cpp` | [x] |
| 47 | `duration_cast<非duration>` | C（拒绝） | [time.duration.cast] 20.11.5.7 | `enable_if<is_duration>` 使非 duration 目标无重载 | `neg_duration_cast_to_nonduration.cpp` | [x] |
| 48 | `time_point` 隐式 duration 构造 / 跨 clock 转换、算术、比较 | C（拒绝） | [time.point.cons]/20.11.6.1、[time.point.arithmetic] | duration 构造 explicit；跨 clock 无运算/比较 | `neg_time_point_implicit_from_duration.cpp`、`neg_time_point_cross_clock_ops.cpp` | [x] |
| 49 | `time_point_cast<非duration>` | C（拒绝） | [time.point.cast] | 同 #47 | `neg_time_point_cast_to_nonduration.cpp` | [x] |
| 50 | `ratio<…,0>` / `ratio_add`/`subtract`/`multiply`/`divide` 溢出 / `ratio_divide` 除零 | C（拒绝） | [ratio] 20.4/1、[ratio.arithmetic] 20.4/3 | 编译期诊断（标准要求 ill-formed） | `neg_ratio_zero_den.cpp`、`neg_ratio_add_overflow.cpp`、`neg_ratio_multiply_overflow.cpp`、`neg_ratio_divide_zero.cpp` | [x] |
| 51 | `duration<Rep>::operator%=(rep)` 对浮点 rep | B | [time.duration.arithmetic] DR 934 | 标准：SFINAE 无此重载（软失败）；本库：普通成员，调用时函数体实例化错误（硬错误） | `unit/chrono/duration_test.cpp:TEST(ChronoDuration, ModAssignRepBoundary)` | `[x]` |
| 52 | 无单调时钟平台上的 `steady_clock` | C（不提供） | [time.clock.steady] 20.11.7.2 | 平台无单调源时不提供该类型（`CXX14_CHRONO_HAS_STEADY_CLOCK=0`），不拿墙钟冒充 | 平台/构建配置边界，不属跨平台测试矩阵（不写能力宏/负向用例）；默认档行为由 #39 C++14 测试覆盖 | [x] |
| 53 | `chrono_literals`（`operator""ns/s/ms…`） | C（不提供） | [time.suffix] 20.11.8 | C++98 无用户定义字面量语法 → 不提供 | `neg_chrono_literals_absent.cpp` | [x] |
| 54 | `common_type` 无公共 rep / 9 元以上 | C（不提供） | [meta.trans.other]/3 | 无公共 rep 时标准为无 `type` 成员（SFINAE）；本库为硬错误；9 元超出实现上限（C++98 模拟面） | `neg_common_type_no_common_rep.cpp`、`neg_common_type_nine_durations.cpp` | [x] |
| 55 | C++17 及以后：`floor/ceil/round`、calendar、tzdb、`duration::rep` 转换函数、`time_of_day` 等 | D（不提供） | C++17 [time] | 不在 C++14 口径内，**不实现**（本库只承诺 C++98、按 C++14 设施移植；不提供即 D 类“明确不模拟”） | `tests/negative/chrono/neg_cpp17_chrono_absent.cpp`（NEG-EXPECT：floor/calendar/tzdb 等未声明） | [x] |
| 56 | `chrono` 时钟源与精度、epoch、`now()` 绝对值、`high_resolution_clock` 具体别名 | B | [time.clock] 20.11.7 | 实现定义：system_clock 墙钟（epoch=Unix 纪元）、steady epoch 未指定、精度 ns 字段（低位数可能恒 0）、high_resolution_clock 允许为 system 或 steady（本库=system；GCC 6.4 `chrono:777` 为 system_clock 别名，实现定义项以 GCC 6.4 为统一基准） | `unit/chrono/clock_test.cpp:TEST(ChronoClock, PrecisionAndEpochBoundaries)` | `[x]` |
| 57 | 标准属性消费点：`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]` | B（无消费点登记） | [dcl.attr.noreturn]/[dcl.attr.deprecated]/[dcl.attr.dep] | chrono 公开面无可观察的永不返回入口、无废弃接口、无原子/consume 依赖链（GCC 6.4 同样未用）：不引入三者任何属性；公开时钟入口 `now()`/`to_time_t`/`from_time_t` 的 `noexcept` 规格为标准强制（#35/#36），不属于 `[[noreturn]]` 消费面；include 之后用户 `[[noreturn]]`/`[[deprecated]]`/`alignas`/`alignof` 仍生效（宏窗口成对恢复、T0 属性宏不干扰） | `tests/cxx14/chrono/chrono_cxx14_attr_align_tls_test.cpp:TEST(ChronoAttrAlignTlsCxx14, ClockNoexceptSpecification)`、`...:TEST(ChronoAttrAlignTlsCxx14, UserStandardAttributesAfterInclude)`；负向 `neg_chrono_clock_noexcept_spec.cpp` | `[x]` |
| 58 | `chrono` 的公开 TLS API 与内部 TLS 载体 | B（不提供/无载体） | [time.clock]；[basic.link] | 标准 `[time]` 未要求任何 TLS 公开接口 → 本库不提供公开 TLS API（公开头无 `thread_local` 声明）；内部无 TLS 载体（`chrono.hpp`/`ratio.hpp` 零 `thread_local`/`pthread_key`/`FlsAlloc` 引用；时钟为无状态空类型，见 #60）；用户 `thread_local` 可正常承载 chrono 对象：逐线程隔离、布局不变 | `...:TEST(ChronoAttrAlignTlsCxx14, ThreadLocalChronoObjectsArePerThread)`；负向 `neg_chrono_clock_stateless_empty.cpp` | `[x]` |
| 59 | `duration`/`time_point` 布局与对齐（含 over-aligned rep 与 i386 ABI） | B（实现定义，锁 GCC 6.4） | [time.duration]/[time.point]；[basic.align] | 单数据成员直存：`alignof(duration<R>)==alignof(R)`、`sizeof(duration<long long>)==sizeof(long long)`，`time_point<Clock,D>` 同理；over-aligned rep（32/64/128）对齐自然传播、无对齐桶上限；i386 `alignof(long long)==4`、`sizeof(long long)==8`（与宿主 std 对拍一致）；`duration`/`time_point` 标准布局且可平凡复制 | `...:TEST(ChronoAttrAlignTlsCxx14, DurationTimePointAlignmentPropagation)`；负向 `neg_chrono_duration_natural_align.cpp` | `[x]` |
| 60 | `system_clock`/`steady_clock`/`high_resolution_clock`/`ratio` 空类型布局与无状态 | B（实现定义，锁 GCC 6.4） | [time.clock]；[ratio] | 均为空类型（`is_empty`，`size==1`/`align==1`）：无数据成员、无内部同步/TLS 状态；`high_resolution_clock` 别名 `system_clock`（GCC 6.4 `chrono:777`）；`ratio<N,D>` 同为单空类型 | `...:TEST(ChronoAttrAlignTlsCxx14, StatelessEmptyClocksAndRatio)`；负向 `neg_chrono_clock_stateless_empty.cpp` | `[x]` |
| 61 | 类型属性/构造性/布局边界（1.1.10）：`duration` 默认构造保持用户提供；cv 限定 rep 的 `duration` 可默认构造；时钟与 `ratio*` 类均非聚合（1.1.10 新增 B 边界，继承 #11/#59/#60） | B（实现定义/已登记，锁 GCC 6.4 与 std 强制面） | [time.duration]/[time.point]/[time.clock]/[ratio]；[meta.unary.prop] | ① `duration` 默认构造为用户提供 `duration() : __r()`（B #11 兼容 C++98 零初始化 rep）→ `is_trivial`/`is_trivially_default_constructible`/`is_nothrow_default_constructible` 为 false，GCC 6.4（`constexpr duration() = default;`）与宿主 std C++14 为 true；② `duration<const int>`/`<const volatile int>`/`<const double>` 于本库 `is_default_constructible` 为 true（rep 仅用于成员/算术，未收紧 cv 限定），宿主 std 为 false；`duration<volatile int>` 两者皆 true；③ `system_clock`/`steady_clock`/`high_resolution_clock` 继承 `__clock_steady_flag`、`ratio_add/subtract/multiply/divide` 与 `ratio_equal/not_equal/less/...` 继承 `integral_constant` 或 `__ratio_*` 基类 → 非聚合（GCC 6.4 C++14 为聚合）；C++14 标准无 `is_aggregate` 可观察面，仅内置探针登记；④ 其余 700 项类型属性矩阵（trivial/standard-layout/literal/empty/polymorphic/final/constructible/assignable/noexcept/sizeof/alignof）与宿主 std 一致 | `tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp:TEST(ChronoTypeAttrCxx14, DurationDefaultCtorTrivialityBoundary)`、`...:TEST(ChronoTypeAttrCxx14, CvRepConstructibilityBoundary)`、`...:TEST(ChronoTypeAttrCxx14, ClockAndRatioLayoutBoundary)`；负向 `neg_chrono_duration_triviality_boundary.cpp`、`neg_chrono_duration_cv_rep_std_boundary.cpp`（§3.2 #29/#30） | `[x]` |
| 62 | 公开类型属性、成员 typedef/常量、默认模板实参与 SFINAE 边界矩阵（1.1.10） | A（语义等价；除 #61 三项边界） | [time.duration]/[time.point]/[time.clock]/[ratio]/[meta.trans.other]；[temp.arg]/[temp.deduct] | 700 项类型属性矩阵 + 成员/默认实参/转换边界与 GCC 6.4 及宿主 std（g++ 15.2 / clang++ 22.1，C++14）穷举对拍一致：`duration`/`time_point`/时钟/`ratio`/`ratio_*`/`duration_values`/`treat_as_floating_point` 的 trivial/standard-layout/literal/empty/polymorphic/final/sizeof/alignof、成员 typedef（`rep`/`period`/`duration`/`time_point`/`clock`/`duration_type` 等）、静态成员（`is_steady` 的 `const bool` 类型、`num`/`den`）、默认模板实参（`duration<_Rep, ratio<1>>`、`time_point<_Clock, typename _Clock::duration>`、各时钟默认 duration、`ratio_add` 等）、`common_type` 2 元 duration/time_point、构造/转换/赋值 `is_constructible`/`is_convertible` 边界（非等价 rep、不同 period、跨时钟 time_point）、`declval` 可用性 | `tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp:TEST(ChronoTypeAttrCxx14, PublicTypeAttributeMatrix)`、`...:TEST(ChronoTypeAttrCxx14, DefaultTemplateArgumentsAndMemberTypes)`、`...:TEST(ChronoTypeAttrCxx14, SfinaeAndConversionBoundaries)`；`tests/unit/chrono/type_member_test.cpp:TEST(ChronoTypeMemberCxx98, DefaultTemplateArguments)`、`...:TEST(ChronoTypeMemberCxx98, RatioMembersAndArithmetic)`、`...:TEST(ChronoTypeMemberCxx98, DurationTimePointMembers)`、`...:TEST(ChronoTypeMemberCxx98, ClockMembersAndSteadyConstants)`、`...:TEST(ChronoTypeMemberCxx98, HelperTraitsAndLayout)` | `[x]` |

**task-21（chrono 狩猎修复，2026-12-07）补充登记**（不改标准语义，仅显式化/防御）：
- **#35/#56 精度口径显式化（B 类实现定义，不改实现）**：POSIX `system_clock::now()`
  固定走 `gettimeofday`（µs 粒度，低 3 位十进制恒 0；与本库并发层既有墙钟口径一致，
  避免接线时改变可观察精度），而 Linux libstdc++ 的 `std::chrono::system_clock` 为
  `clock_gettime(CLOCK_REALTIME)`（ns）；标准未规定精度，**需要 ns 计时请用
  `steady_clock`**。win32 为 FILETIME（100ns 源）、single 后端为 `time()`（秒）。
- **#36 fail-fast（BUG-CHRONO-005）**：POSIX `now_monotonic_ns()` 在
  `CLOCK_MONOTONIC` 取时失败时改为 `abort()`（原先静默 `return 0` 会让
  `steady_clock` 倒退到 epoch、违反 `is_steady==true` 承诺）；win32 QPC 频率
  `<=0` 或 `>9.22GHz`（余数乘 1e9 的 int64 溢出上界）同样 fail-fast / long double
  防御换算。故障注入钩子 `CXX14_DETAIL_POSIX_CLOCK_TEST_MONOTONIC_FAIL`（仅测试），
  回归用例 `clock_fail_test.cpp:MonotonicFailureAborts`（EXPECT_DEATH）。

**R3-B-S3 补充登记（标准边界，非缺陷，不改实现）**：`duration` 的整数 `rep` 算术
（`+ - * / %`、`++ --`、`time_point` 加减、`duration_cast` 内部乘除）在结果超出 `rep`
表示范围时为**有符号整数溢出 UB**；标准（`[time.duration.arithmetic]` /
`[time.duration.cast]`）不承诺饱和或回绕，本库与 std 一致（`duration::max() + duration(1)`
在 UBSan 下报 signed integer overflow，落在 `chrono.hpp` 的 `operator+`）。R2-D-01/02 修复的
只是 **concurrency 层换算的 int64 溢出钳制**，不改变 `duration` 自身语义；消费方需自行
避免越界运算（需要饱和语义时改用浮点 rep 或自行钳制）。证据：R3 异常/极值注入
（`HUNT-R3-B-S3`，`r3-b-exceptions.md` §2）。

**32 位 `time_t`（m32/ILP32）平台边界（`R3-A-S2`/`R3-A-S4` 复验）**：
`system_clock::to_time_t/from_time_t` 的可表示范围受 `time_t` 位宽限制（2038 边界），
属平台实现边界而非库缺陷；极值等待（`wait_until`/`wait_for`）语义见 `concurrency.md`
§7.2，且 32 位下**宿主 std 的极值等待行为不是合格差分 oracle**（同报告 §3-S2）。

> A 类 41 行 / B 类 10 行（#9、#11、#36 为 B/C 按 B 计、#51、#56、#57–#61）/ C 类 9 行 / D 类 1 行；
> 合计 **61** 条接口行（§1 编号沿用上游清单，跳号 #40；#57–#60 为 1.1.8 标准属性/对齐/TLS 边界登记；#61/#62 为 1.1.10 类型/成员/模板属性审查）。与 `docs/API分析/04-chrono.md` 的 57 项矩阵一一对应（另加本库实现提供项：
> ODR 定义、能力宏、用户宏保留），C++17 项单列为 D 行。
>
> **平台层内部注记（不属公开契约/跨平台测试矩阵）**：`CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY`
> 为 POSIX 平台层内部 detail 钩子（BUG-CHRONO-003 历史回归面），非公开接口；按铁面测试规范
> 不进入 `tests/`（无平台/能力宏测试），由平台层实现评审保证。`CXX14_CHRONO_HAS_STEADY_CLOCK=0`
> 的裁剪档同理属平台/构建配置边界，不属跨平台测试矩阵。

## 2. oracle 双标准差分清单

> **历史记录**：旧 `tests/unit/chrono/oracle/` 双标准差分资产已随测试重写移除；
> 本轮契约证据见 §1「测试用例」列的 `// CONTRACT:` 标记对账（`python3 tools/check_contract_refs.py --repo . --module chrono`）。

## 3. 测试与负向用例清单

### 3.1 gtest TU（`tests/unit/chrono/`，全部黑盒：只 include `<cxx14/chrono/chrono.hpp>`）

| TU | 覆盖契约簇 | 关键断言 |
|---|---|---|
| `ratio_test.cpp` | #1~#9 | 归一化/符号/`type`、16 个 SI 前缀、6 个比较、四则精确值与约分、`ratio_*::type` 身份、大整数接受集合（中间量超宽、最终可表示）、`intmax_t` 宽度 |
| `duration_test.cpp` | #10~#18、#20、#25 | rep/period 类型、构造约束、count、全部算术/复合赋值/自增自减/取模、混合单位公共类型、窄 rep **类型与值**契约、`duration_values`、特殊值、6 个标准别名、比较 |
| `duration_cast_test.cpp` | #19、#21~#24 | 6×6 换算表（含负值向零截断）、浮点 rep 转换/目标、`duration/rep`、`duration/duration`、`rep*duration`、`%` 两形态、随即截断上界断言 |
| `time_point_test.cpp` | #26~#34 | 类型别名、默认/duration/转换构造、`time_since_epoch`、`+=/-=`、`±` 自由算符（四种参数顺序）、`tp-tp`、比较六种、`time_point_cast`、`min/max` |
| `clock_test.cpp` | #35~#37 | 类型面、`is_steady`、`now()` 的**非时间依赖**断言（`now() >= epoch`、多次 `now()` 差值 ≥0、`to_time_t/from_time_t` 往返 ≤1s、`duration_cast` 差值界）、steady 单调采样（条件编译）、hires 别名 |
| `common_type_test.cpp` | #42~#44 | 2 元 duration/time_point 类型、3~8 元逐级类型与**值不截断**（1e6s vs 1/3000s 的 3e9 计数）、窄 rep 2/3 元、time_point 3 元 |
| `odr_test.cpp` | #2、#36、#38 | 取 `&ratio<1,2>::num/den`、`&ratio_add<…>::num`、`&system_clock::is_steady`、`&steady_clock::is_steady`、绑定 const 引用、多 TU 链接（本 TU 即多 TU 链接面之一）；`-O0` 证据见 §5 |
| `user_macro_test.cpp` | #41 | 用户 `#define noexcept throw()`/`#define constexpr const` → include 聚合头后宏仍可用（`#ifdef` 断言 + 宏语义可用性编译）；未定义时 include 后不残留 |
| `headers_hygiene_test.cpp` | #41（无用户宏分支）+ 聚合头自足性 | 先 include 聚合头再 include gtest；`constexpr`/`noexcept` 无残留；ratio/duration/time_point/clock 公开面单头可用 |
| `type_member_test.cpp` | #62、#61（C++98 侧成员/默认实参/布局） | 默认模板实参、ratio 成员与四则别名 `::type/::num/::den` 用法、duration/time_point 成员与默认/转换构造约束、时钟成员与 `is_steady` 静态常量、`treat_as_floating_point`/`duration_values`/`common_type` 最小集（5 TEST；C++98 严格档） |
| `oracle_contract_test.cpp` | §2 组 1（跨契约） | 124 项 oracle 逐项名/值比对（表规模哨兵 ≥100）+ 4 个关键点显式双向核对 |

### 3.2 负向用例（`tests/negative/chrono/`，必须编译失败 + NEG-EXPECT 措辞无关正则）

| # | 契约点 | 文件 | NEG-EXPECT（措辞无关） |
|---|---|---|---|
| 1 | `Rep` 不能是 duration（#45） | `neg_duration_rep_duration.cpp` | `incomplete type\|invalid use of incomplete` |
| 2 | `Period` 必须是 `ratio`（#45） | `neg_duration_period_not_ratio.cpp` | `incomplete type\|invalid use of incomplete` |
| 3 | `Period` 必须正（#45） | `neg_duration_period_nonpositive.cpp` | `incomplete type\|invalid use of incomplete` |
| 4 | 有损隐式转换（#46） | `neg_duration_implicit_narrow.cpp` | `no matching function\|no viable conversion\|cannot convert` |
| 5 | `duration_cast` 目标非 duration（#47） | `neg_duration_cast_to_nonduration.cpp` | `no matching function\|no match for` |
| 6 | `time_point` 隐式 duration 构造（#48） | `neg_time_point_implicit_from_duration.cpp` | `no matching function\|no viable conversion\|conversion from .* to non-scalar` |
| 7 | 跨 clock 运算/比较（#48） | `neg_time_point_cross_clock_ops.cpp` | `no match for\|no matching function\|no operator` |
| 8 | `time_point_cast` 目标非 duration（#49） | `neg_time_point_cast_to_nonduration.cpp` | `no matching function\|no match for` |
| 9 | `ratio` 分母 0（#50） | `neg_ratio_zero_den.cpp` | `incomplete type\|invalid use of incomplete` |
| 10 | `ratio_add` 溢出（#50） | `neg_ratio_add_overflow.cpp` | `incomplete type\|invalid use of incomplete` |
| 10b | `ratio_add` 分母溢出（#50） | `neg_ratio_add_den_overflow.cpp` | `incomplete type\|invalid use of incomplete` |
| 11 | `ratio_multiply` 溢出（#50） | `neg_ratio_multiply_overflow.cpp` | `overflow in multiplication\|incomplete type\|invalid use of incomplete` |
| 12 | `ratio_divide` 除零（#50） | `neg_ratio_divide_zero.cpp` | `division by zero\|incomplete type\|invalid use of incomplete` |
| 13 | 浮点 rep `%=`（#51，B 类边界） | `neg_duration_mod_float_rep.cpp` | `invalid operands\|no match for .*%\|no member named` |
| 15 | `chrono_literals` 不提供（#53） | `neg_chrono_literals_absent.cpp` | `no type named\|not a member\|has not been declared` |
| 16 | `common_type` 9 元 duration（#54） | `neg_common_type_nine_durations.cpp` | `no type named .type.\|has no member\|incomplete` |
| 17 | 1.1.7 无多态证据（C++14）：`duration` 非多态，`dynamic_cast` 源类型必须多态（`[expr.dynamic.cast]`） | `neg_chrono_duration_not_polymorphic.cpp` | `not polymorphic` |
| 18 | 1.1.7 无多态证据（C++14）：`system_clock` 非多态 | `neg_chrono_clock_not_polymorphic.cpp` | `not polymorphic` |
| 19 | 1.1.8 属性证据（C++14）：公开时钟入口 `noexcept` 规格不可削弱（#35/#36/#57） | `neg_chrono_clock_noexcept_spec.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` |
| 20 | 1.1.8 对齐/TLS 证据（C++14）：时钟无状态空类型，不得携带数据成员/TLS/同步载体（#58/#60） | `neg_chrono_clock_stateless_empty.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` |
| 21 | 1.1.8 对齐证据（C++14）：`duration`/`time_point` 自然对齐传播，无隐藏过度对齐（#59） | `neg_chrono_duration_natural_align.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` |

| 24 | 1.1.9 声明边界：`ratio` 位于 `cxx14` 命名空间，`cxx14::chrono::ratio` 不存在（#1） | `neg_chrono_ratio_not_in_chrono_namespace.cpp` | `is not a member of\|no template named\|has not been declared\|does not name a type` |
| 25 | 1.1.9 声明边界（B-1）：`duration` 无 `(int, int)` 两实参构造（#12/#13） | `neg_chrono_duration_ctor_second_arg_int.cpp` | `no matching function\|no matching constructor\|no viable constructor\|cannot convert` |
| 26 | 1.1.9 声明边界（B-1）：`time_point` 无 `(time_point, int)` 构造（#28） | `neg_chrono_time_point_ctor_second_arg_int.cpp` | `no matching function\|no matching constructor\|no viable constructor\|cannot convert` |
| 27 | 1.1.9 声明边界：跨 clock `time_point` 转换构造拒绝（#28/#48） | `neg_chrono_time_point_cross_clock_ctor.cpp` | `no matching function\|no matching constructor\|no viable constructor\|cannot convert\|conversion from` |
| 28 | 1.1.9 声明边界：`duration_cast` 无目标类型调用不存在（#19/#47） | `neg_chrono_duration_cast_without_target.cpp` | `no matching function\|no match for\|candidate template ignored\|requires explicit template arguments` |
| 29 | 1.1.10 类型属性边界（B #61 / B-3）：`duration` 默认构造保持用户提供（非平凡）；若平凡化（`= default`）则本用例编译通过而失败 | `neg_chrono_duration_triviality_boundary.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` |
| 30 | 1.1.10 类型属性边界（B #61 / B-1）：`duration<const int>` 在本库可默认构造（区别于宿主 std 收紧）；若收紧为拒绝 cv rep 则本用例编译通过而失败 | `neg_chrono_duration_cv_rep_std_boundary.cpp` | `static assertion failed\|static_assert failed\|static_assertion<false>` |

> `neg_duration_mod_float_rep.cpp` 与 `neg_common_type_*` 属登记边界（B/C），拒绝原因不是
> “本库没实现”，而是 C++98 的 SFINAE/硬错误差异；正则同时接受诊断路径。
> 1.1.6/1.1.7/1.1.8 复核时 `tests/negative/chrono/` 共 **23 条**负向用例（既有 18 条 + 1.1.7 新增 2 条无多态证据 + 1.1.8 新增 3 条属性/对齐/TLS 证据，见上表 #17/#18、#19–#21）；1.1.9 新增 5 条声明边界（#24–#28），共 **28 条**；1.1.10 新增 2 条类型属性边界（#29/#30），共 **30 条**；1.1.11 删除 1 条 N3（`neg_numeric_limits_not_exported.cpp`）后共 **29 条**，全部 `run_negative_tests.py --module chrono` PASS（两编译器，见 §9、§14、§15、§16、§17、§18）。
> `CXX14_CHRONO_HAS_STEADY_CLOCK=0` 裁剪档、`#error` 型拒绝（`=1` 且无单调源）与
> `CXX14_DETAIL_POSIX_CLOCK_FORCE_GETTIMEOFDAY` 钩子均属平台/构建配置边界，按铁面测试规范
> 不进入 `tests/`（不写能力宏/平台宏测试）；`#error` 文本由平台层实现评审保证。

### 3.3 先红后绿（mutation）证据

见 §5.2；每条契约簇至少 1 条 `MUTATION KILLED`。

## 4. 覆盖率记录（公开接口口径）

> **历史记录**：以下为测试重写前的覆盖率数字（旧测试体系），已失效、不再维护。
> 本轮重写后的实测以 `python3 tools/coverage_report.py --module chrono --gate` 输出为准；本文件不固化新数字。

## 5. `-O0` 链接证据与 mutation

> **历史记录**：旧先红后绿（mutation）证据由已移除的变异工具采集，仅存档、不再执行；
> 本轮测试有效性由契约标记对账（§1）与覆盖率门禁（§4）承担。

## 6. 完成核对清单

- [x] 公开头逐接口列尽（`chrono.hpp`+`ratio.hpp`，61 行契约：A41/B10/C9/D1；`check_contract_refs.py --module chrono` A/B 行 51 PASS）
- [x] A 类全部等价验证；B 类边界与已知差异登记并测试；C/D 类负向用例（1.1.11 后 29 条，`run_negative_tests --module chrono --gate` 29/29 PASS）
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include —— `test_purity --module chrono --gate` PASS）
- [x] oracle 双标准差分：历史记录见 §2（测试重写后已移除，当前证据以契约标记对账承担）
- [x] 负向用例 1.1.11 后 29 条编译失败且 NEG-EXPECT 命中（29/29 PASS）
- [ ] `coverage_report.py --module chrono --gate` PASS（历史基线；1.1.6 复核未重跑覆盖率，以 lead 集成门禁为准）
- [x] mutation KILLED 证据（§5.2 历史存档）
- [x] 六机 ≥4 机编译+运行全绿（§9 历史记录；1.1.6 未重跑六机）
- [x] `ctest -R chrono` 全绿（1.1.10 复核 23/23 PASS：13 unit + 2 integration + 8 cxx14；`-L cxx14_module_chrono` 含其中 21 个 unit+cxx14，2 个 integration 标签为 `cxx14_integration`/`cxx14_timing`；历史 1.1.8 为 21 个：12 unit + 2 integration + 7 cxx14）；`test_purity` 全绿 —— 1.1.8 复核（worker w118b-7 独立构建 `/tmp/w118b-7/cmake-build`）：chrono 20/20 PASS；`test_purity` PASS；全量 ctest 以 lead 集成为准

## 9. 六机验证记录（被测提交 `43d694c`；库内容与 `feat/test-rewrite` `eafcdaa` 同一）

> 验证方式：把重构前的头文件目录（`git archive` 自 `43d694c`）+ 12 个测试 TU + oracle 参考侧 +
> vendored gtest 1.8.1 打包，逐机编译并**运行**；oracle 参考侧按各机 C++14 编译器独立编译
> 链接（centos6 的 g++ 4.4.7 无 C++14，参考侧借用 `/usr/local/bin/g++-9`，与 type_traits
> 模块同一已登记口径）。每机均验证：12 TU RUN_PASS、**-O0 ODR 链接 PASS**、0 warning
> （被测 TU `-std=c++98 -Wall -Wextra -pedantic`；参考侧/gtest 用 `-isystem` 隔离告警）。

| # | 机器 / 工具链 | 语言模式 | 优化 | 结果 |
|---|---|---|---|---|
| 1 | ubuntu26（本机）g++ 15.2.0 | 被测 C++98 / 参考 C++14 | -O2 | **12/12 RUN_PASS，0 warning，ODR -O0 PASS** |
| 2 | ubuntu26（本机）g++ 15.2.0 | 同上 | -O0 | **12/12 RUN_PASS，0 warning** |
| 3 | ubuntu26（本机）clang++ 22.1 | 同上 | -O2 | **12/12 RUN_PASS，0 warning** |
| 4 | ubuntu26（本机）clang++ 22.1 | 同上 | -O0 | **12/12 RUN_PASS，0 warning** |
| 5 | ubuntu16 g++ 5.4.0 | C++98 / C++14 | -O2 | **12/12 RUN_PASS，0 warning** |
| 6 | ubuntu16 g++ 5.4.0 | C++98 / C++14 | -O0 | **12/12 RUN_PASS，0 warning** |
| 7 | ubuntu16 clang++ 3.8.0 | C++98 / C++14 | -O2 | **12/12 RUN_PASS，0 warning** |
| 8 | ubuntu22 g++ 11.4.0 | C++98 / C++14 | -O2 | **12/12 RUN_PASS，0 warning** |
| 9 | ubuntu22 clang++ 14.0.0 | C++98 / C++14 | -O2 | **12/12 RUN_PASS，0 warning** |
| 10 | **centos6 g++ 4.4.7**（参考侧 g++ 9.1.1） | C++98 / C++14 | -O2 | **12/12 RUN_PASS，0 warning，ODR -O0 PASS** |
| 11 | **macOS Apple clang 17.0.0** | C++98（`-std=c++98`）/ 参考 C++14 | -O2 | **12/12 RUN_PASS，0 warning，ODR -O0 PASS** |

> 汇总：**6 台机器 / 11 个配置全部 PASS**（本机、ubuntu16、ubuntu22、centos6、macOS；
> 本机为双编译器 × 双优化级别）。每台机器均跑独立 `-O0` ODR 链接（脚本 `ODR_O0_LINK PASS`）。
> 测试避免 C++98 `-pedantic` 下超长字面量（边界值用 `cxx14::intmax_t` 表达式构造），
> centos6 的 LLP64/32 位数据模型未触发告警或失败。
> 环境限制登记：centos6 无 C++14 编译器（参考侧借 g++-9，与 type_traits 模块同口径）；
> MSVC/MinGW 不在本任务 ≥4 机验收范围内（已交付 6 机）。

---

## 10. 1.0.3 公开面收缩（task-4）

- 删除 `using ::std::numeric_limits;`：`cxx14::numeric_limits` 不再是公开名（本库没有 `<limits>` 模块）；`duration_values` 等内部实现改 `::std::numeric_limits` 限定，语义/布局不变。
- 负向锁定：`tests/negative/chrono/neg_numeric_limits_not_exported.cpp`（NEG-LINE：`cxx14::numeric_limits<int>` 必须编译失败）。
- 对账：`docs/API分析/api-surface/prune-report.md`。

## 11. 1.0.5 B 类处置（task-27，runtime 组）

> 输入：`docs/API分析/api-surface/classification/runtime.csv` 的 chrono **B 14 行**；逐行 disposition
> 见 `docs/API分析/api-surface/b-actions/runtime.csv`（`family=chrono-*`），摘要见 `b-actions/runtime.md`
> §2/§3.2/§4.2。

| 族 | 行数 | 处置 | 可复现边界（C++98 / platform） | 契约/测试锚点 |
|---|---:|---|---|---|
| ratio 四则 alias-template | 4 | 保留 B | C++14 `ratio_add/subtract/multiply/divide` 是 **alias template**（类型身份 = 归一化 `ratio`）；C++98 只能类模板 → `::type/num/den` 用法等价，但 `is_same<ratio_add<A,B>, ratio<...>>` 为 **false**（类型身份不可复现） | #4–#7（类列按 1.0.3 分类复核为 B，见 `classification-summary.md` §7.1）；`unit/chrono/ratio_test.cpp:TEST(ChronoRatio, AliasTemplateIdentityBoundary)` |
| `duration::operator%=(rep/duration)` | 2 | 保留 B（**复核不升级**） | GCC 6.4 用 `template<typename _Rep2 = rep> enable_if<!treat_as_floating_point<_Rep2>::value>` 在浮点 `rep` 时制造 SFINAE 软失败；**C++98 禁止函数模板默认实参**（C++11 起才允许），普通成员在浮点 rep 调用时为函数体硬错误（合法程序行为一致，拒绝形态不同）；改成 `const _Rep2&` 会改变 `duration<int> %= 3.7` 语义、类级策略基类会改公开基类/API——均不采用 | #51；正向后向 `unit/chrono/duration_test.cpp:TEST(ChronoDuration, ModAssignRepBoundary)`（`%= static_cast<int>(3.7)` 显式转换；MSVC /W4 的 C4244 规避）；负向 `tests/negative/chrono/neg_duration_mod_float_rep.cpp` |
| 能力/时钟源宏 `CXX14_CHRONO_HAS_*` / `CXX14_CLOCK_SOURCE_*` | 8 | 保留 B | 非标准公开名；C++98 无平台能力探测设施，能力宏是条件编译唯一通道；值随 OS 后端（POSIX gettimeofday/clock_gettime、win32 QPC、single time()）变化 | #52/#56；`unit/chrono/clock_test.cpp:TEST(ChronoClock, PrecisionAndEpochBoundaries)` |

- 闭合：chrono B `14 = 4 + 2 + 8`。
- 1.0.5 **无新增实现**；未把别名身份/浮点 rep 的拒绝形态近似冒充 A。

## 1.0.7 A 类复审（runtime 组，task-33）

- 复审范围：`classification/runtime.csv` chrono 模块 A 行 84 条；逐条核对命名/用法/参数/返回/运行时效果/异常规范与 C++14 std 一致。
- 结论：83 条 **PASS**（语义等价），1 条 **降 B**：`std::chrono::duration::duration() = default` 行（a-review runtime.csv row 1025）——std 默认构造不初始化 `rep`，本库 `duration() : __r()` 零初始化（更确定但非等价），与本契约 **#11 已登记 B** 口径一致，按「不得近似标 A」降 B。
- 对拍证据（本次复审探针，位于 `/home/wpx/桌面/tmp/107a-probes/`，不入库）：
  - `p_chrono_diff.cpp`：同一 TU 内 `std::chrono` vs `cxx14::chrono` 逐值对拍——同 period 加减/标量乘除/`%`/比较/一元负 8 组类型；混合 period 的 `common_type` rep/period 与加法/比较/取模/相除 6 组；`duration_cast` 正负截断 7 组；`ratio` 四则归一化；`time_point` 加减/比较/`time_point_cast`：**全部一致 PASS**。
  - `p_chrono_tmpl.cpp`（C++98/C++14 双编译，54 行输出 diff 为空）、`p_odr.cpp`（`ratio::num/den` 与 `clock::is_steady` 取地址 ODR 链接）。
- 既有测试：`tests/unit/chrono/` 8 TU、`tests/integration/chrono_thread_test.cpp` 全绿；负向 18 条全 PASS。
- **无代码改动**（未发现实现 bug）。

## 1.0.8 B 类收口（runtime 组，task-36）

> 输入：1.0.5 `b-actions/runtime.csv` 的 chrono B 14 行 + 1.0.7 降 B 1 行（row 1025 `duration()`）；
> 逐行处置见 `docs/API分析/api-surface/b-review/runtime.csv`（runtime 组 516 行）与 `b-review/runtime.md`。

| 项 | 行数 | 1.0.8 处置 | 证据 |
|---|---:|---|---|
| `duration()` 默认构造（row 1025，1.0.7 降 B） | 1 | **保留 B（复核不升级；原 a-review 建议的“删零初始化”经复核不可升级）** | 1.0.8 探针 `b-review/probes/probe_runtime_boundary.cpp` 双编译（`-DPROBE_CXX14` / `-DPROBE_STD`）实测：std `duration<int>` default-init 不写存储（`writes=0`）而 value-init 写零（`count()==0`）；本库零初始化 ctor 使两者均得 0。C++98 不能写 `= default`，且 converting 构造模板抑制隐式默认构造（`struct D { template<class T> explicit D(const T&, int* = 0); int r; }; D d;` 在 g++ `-std=c++98 -pedantic-errors` 下 `no matching function for call to D::D()`）→ 保留零初始化（value-init 等价），default-init 差异登记 B |
| ratio 四则 alias-template（4 行） | 4 | **保留 B** | C++98 无 alias template → 类型身份不可复现；`unit/chrono/ratio_test.cpp:TEST(ChronoRatio, AliasTemplateIdentityBoundary)`；探针 `ratio.add.type-usable` 两侧 PASS（`::type` 可用） |
| `duration::operator%=(rep/duration)`（2 行） | 2 | **保留 B（原因复述修正）** | GCC 6.4 成员模板 `template<typename _Rep2 = rep> enable_if<!treat_as_floating_point<_Rep2>::value>` 只为**类级 SFINAE**（浮点 rep 时该成员整体不存在）；C++98 禁止函数模板默认实参。本库普通成员在内建侧接受集合/语义与 std 一致（探针 `duration.mod-assign.int-rep-float-rhs`：`duration<int> d; d %= 3.7` 两侧均得 1）；唯一差异是浮点 rep 调用的**拒绝形态**（std=无匹配软失败 / 本库=函数体硬错误）；负向 `neg_duration_mod_float_rep.cpp` |
| 能力/时钟源宏（8 行） | 8 | **保留 B** | 非标准公开名；平台后端值随 OS 变化（契约 #52/#56） |

- 闭合：chrono B（1.0.7 口径）= **15 = 0 升级 + 15 保留 B**（14 行 1.0.5 keep-B + 1 行 1.0.7 降 B）。
- **不冒充 A**：`duration()` 的 value-init/default-init 二选一约束不可在 C++98 同时消除 → 保留 B；ratio 类型身份/`%=` 拒绝形态同理。
- 1.0.8 chrono **无代码改动**（原拟改 `duration() { }` 经复核撤回：会破坏 value-init 等价）。

## 12. 1.1.5 noexcept/throw 异常规范审查（task-50）

> 参照：GCC 6.4 `<chrono>`（`third_party/gcc-6.4/include/c++/6/chrono`，890 行；`[time.*]` 对齐 C++14 N4140）为唯一统一基准；宿主 libstdc++ 仅作标准强制可观察语义补充对照/漂移观察，不跟随、不把宿主实现定义值当基准。探针：`/home/honor/桌面/tmp/cxx14-115-probes/chrono/`（不入库）；报告：`docs/验证/1.1.5/chrono.md`。

- **声明面**：`chrono.hpp` 源文本含 6 处 `noexcept`（888/892/899/929 声明、959/968 定义；即 `system_clock::now`、`to_time_t`、`from_time_t` 与 `steady_clock::now`），经 90–95 宏窗口映射为 `throw()`（C++98 等价；C++14 标准模式下 `throw()` 亦等价 `noexcept(true)`，`noexcept(...)` 真实可观察）；`ratio.hpp` 无函数。未新增/删改任何声明。
- **对照结论**：**P0 = 0**。duration / time_point / ratio 的构造、观察、算术、比较、`swap`/`hash`（本库未定义 chrono 自由 swap/hash）在 GCC 6.4 与 N4140 均无 noexcept，本库不写 `throw()`，与参照一致；coverage 探针 `probe_noexcept.cpp` 126 行、`probe_noexcept2.cpp` 含 clock/custom-rep/swap trait、`probe_traits.cpp`、`probe98.cpp`、`probe98_traits.cpp` 均无「声明误标可抛/漏标」的 P0。
- **B 项补充**：
  - **B #11（既有登记：1.0.8 B、1.1.3 P2①）**：`duration()` 用户提供零初始化（C++98 不能 `= default`）→ C++14 模式下 nothrow-default 恒 false；GCC 6.4 `constexpr duration() = default` 对 nothrow-default rep 为 true。保留零初始化不改（契约 #11 口径）；探针 `probe_noexcept.cpp` d01/d02、`probe_noexcept2.cpp` u01/U01/U06；测试 `cxx14/chrono/chrono_cxx14_noexcept_parity_test.cpp:TEST(ChronoNoexceptCxx14, B11DefaultCtorNothrowBoundary)`。
  - **B（1.1.2 P2③ / 1.1.3 P2② 已登记「C++14 模式隐式 move 特殊成员」；本轮补 noexcept/trait 可观察差异与探针/测试）**：GCC 6.4/N4140 `[time.duration]` 类概要要求 `constexpr duration() = default; ~duration() = default; duration(const duration&) = default; duration& operator=(const duration&) = default;`（显式 defaulted 拷贝/析构/赋值抑制隐式 move）。C++98 不能写 `= default`（用户拷贝会破坏 `is_trivially_copyable`，见 §1.2 #10/#11 边界），且全仓禁止 `__cplusplus` 分支 → 本库 C++14 模式下 `duration` 含隐式 move。仅奇异 rep 可观察：nothrow-copy + throwing-move rep 的 `is_nothrow_move_constructible/assignable`（std=1 / 本库=0，运行期 std 拷贝 / 本库搬移）；move-only rep（std 不可移动 / 本库可移动）；`NoMove`（deleted move + nothrow copy）两侧均可拷贝移动。标准算术 rep 与 `time_point`（两方均隐式 move）两侧一致。测试 `cxx14/chrono/chrono_cxx14_noexcept_parity_test.cpp:TEST(ChronoNoexceptCxx14, ImplicitMoveBoundaryForExoticReps)`；探针 `probe_weird.cpp`。
  - **宿主漂移（不跟）**：libstdc++ 13 给 `duration_values::zero/min/max`、`duration::zero/min/max`、`time_point::min/max` 加了 `noexcept`；GCC 6.4 与 N4140 `[time.duration.special]`/`[time.duration.values]`/`[time.point.special]` 均无 → 本库不标（`probe_noexcept.cpp` d20–d31、t11/t12；测试仅断言本库 false，不断言宿主值，防平台差异）。
- **clock noexcept**：4 个函数的 `noexcept` 与 N4140/GCC 6.4 一致，经宏窗口在 C++14 模式为 `throw()`→`noexcept(true)`；`system_clock::now`/`to_time_t`/`from_time_t` 与 `steady_clock::now` 均有 `noexcept(...)` 探针与 `static_assert`/`EXPECT_TRUE`；高分辨率时钟恒为 `system_clock` 别名（`static_assert(is_same)`）。
- **测试**：新增 `tests/unit/chrono/noexcept_throw_test.cpp`（C++98 档：机器生成成员 trait、throwing rep 诚实性、异常传播）与 `tests/cxx14/chrono/chrono_cxx14_noexcept_parity_test.cpp`（C++14 标准模式：`noexcept(expr)` 与 trait 对拍、clock matrix、B 边界复现）。

## 13. 1.1.6 constexpr / auto / 返回类型审查（task-110，worker-4）

审查对象：`include/cxx14/chrono/chrono.hpp`、`include/cxx14/chrono/ratio.hpp`；参照 GCC 6.4 `chrono`/`ratio`（`third_party/gcc-6.4/include/c++/6/`）与 N4140（`[time]`/`[ratio]`）；方法为逐接口 `static_assert`/`decltype` 对拍 + 编译探针（详见 `docs/验证/1.1.6/chrono.md`）。

### 13.1 P0（2 文件、1 类根因）

- **现象**：两个公开头的 `push_macro("constexpr")` 窗口内写 `#define constexpr`（空）／`#define constexpr const`，把 GCC 6.4 原文的 `constexpr` 在**所有语言模式**静默剥离；C++14 模式下 `constexpr seconds z(3);`、`duration_values<int64_t>::zero()`、`duration_cast<...>` 等均无法常量求值（基线探针报 `call to non-'constexpr' function` / `not literal`）。
- **修复**：窗口内 `constexpr` 映射改为自指（`chrono.hpp`、`ratio.hpp` 均为 `#define constexpr constexpr`），公开面恢复 GCC 6.4 的 `constexpr` 标注并改用平台宏 `CXX14_DETAIL_CONSTEXPR`（C++14+/MSVC → `constexpr`；C++98/C++11 → 空；模式判定集中于 `detail/platform/compiler/constexpr_spec.hpp`，公共头无 `#if __cplusplus`）。
- **恢复范围（与 GCC 6.4 一致）**：
  - `duration`：`__duration_cast_impl::__cast`（4 特化）、`duration_cast`、`__rep_lowest::get`、`duration_values::zero/max/min`、`duration()` 默认构造、显式 rep 构造、转换构造、`count()`、一元 `+`/`-`、`zero/min/max`、自由 `+ - * / %` 与比较 `== != < <= > >=`；
  - `time_point`：默认构造、`explicit time_point(const duration&)`、转换构造、`time_since_epoch()`、`min/max`、`time_point_cast`、自由 `+ -`（4 形态）与比较 6 个；
  - 时钟：`__clock_steady_flag<_IsSteady>::is_steady`（`static const CXX14_DETAIL_CONSTEXPR bool` + 类外 `const CXX14_DETAIL_CONSTEXPR bool ...::is_steady;`，保持 ODR 可取址）；
  - `ratio`：全部 `static constexpr` 数据成员（`ratio::num/den`、内部 `__ratio_multiply/divide/add/subtract`、`__big_add/__big_sub/__big_mul/__big_div_impl/__big_div` 的 `static constexpr` 成员、`__clz` 的 `__shift`）改为 `static const CXX14_DETAIL_CONSTEXPR`，类外定义改为 `const CXX14_DETAIL_CONSTEXPR intmax_t ...;`。
- **明确保持非 constexpr（与 GCC 6.4 相同）**：`duration` 的 `++/--/+=/-=/ *=/ /=/%=` 与 `operator%=`、`time_point` 的 `+=/-=`、时钟 `now()/to_time_t/from_time_t`；`duration_values`/`duration::zero/min/max`/`time_point::min/max` 的 `noexcept` 维持 1.1.5 B-1 契约（`noexcept(seconds())==false` 等测试继续锁定）。
- **非字面 rep / 显式特殊化**：`duration<int>` 等仍为字面类型；`duration<std::string>` 等非字面 rep 不可常量求值但实例化合法（C++14 允许类模板 constexpr 成员函数特化不满足常量求值条件，仅影响 usable in constant expressions）。1.1.5 B-1/B-2 契约、`is_trivial<system_clock>` 等 trait 测试均未变化。
- **返回类型 / auto**：公开头 0 处 `auto`/尾置返回；`duration_cast`/`time_point_cast`/算术/比较/`common_type` 的返回类型与 GCC 6.4/N4140 一致（新增 17 条 `decltype`/`is_same` static_assert 对拍，属标准强制可观察语义；宿主 std 仅补充对照）；`common_type` 2..8 元特化未改动。

### 13.2 边界（B 类，不变）

- B 类登记沿用 §12（B-1/B-2 及 `_IsSteady` 常量形式）；1.1.6 不新增 B 行。
- C++98/C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空：C++11 档无 constexpr 对齐（1.1.6 计划书口径以 GCC 6.4 的 C++14 模式/标准模式为对照；C++11 不承诺 constexpr 常量表达式契约）。

### 13.3 测试与验证（摘要，详情见 `docs/验证/1.1.6/chrono.md`）

- 新增 `tests/cxx14/chrono/chrono_cxx14_constexpr_test.cpp`（471 行 / 5 TEST，TEST 位于 `:368/:389/:413/:431/:446`：duration/time_point/ratio 常量求值、时钟 `is_steady` constexpr + ODR 取址、返回类型对拍；109 条可执行 `static_assert`，源文件 111 处含 `:11`/`:355` 注释；49 `EXPECT_*`；8 个 `constexpr` 变量 `:356-363`）。`tests/cxx14/chrono/` 合计 4 TU / 18 TEST。
- 基线（修复前）C++14 探针失败 → 修复后 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 均通过；C++98/C++11 头文件语法（`-fsyntax-only`）两编译器通过。`is_steady` 与 `high_resolution_clock` 别名锁 GCC 6.4 常量（`chrono:728/763/777`：system=false、steady=true、high_resolution=false、alias system_clock；测试 `:284-290`），宿主 std 的别名选择/`is_steady` 实现不作基准。
- 自有构建 `/home/wpx/桌面/tmp/cxx14-116-worker4`（task-148 复跑；原 `/tmp/cxx14-116-worker4` 与 `/tmp/w4_*` 探针约 15:00 被 tmpfs 清理，构建/ctest 已在持久路径重跑）：chrono 18/18 测试全通过（12 unit + 2 integration + 4 cxx14）；unit 93 TEST、负向 18 条、门禁（purity/contract/includes/license/layout/platform/api_guard）均 PASS；三机/六机待重跑/待验证。
- 审查方式限制：GCC 6.4 仅有仓库源码对照（唯一统一基准），未实机运行；跨平台 6 机矩阵未重跑、三机待重跑/待验证（仅本机 x86_64 Linux，g++ 15.2.0 / clang++ 22.1.2）；C++11 模式未做 constexpr 对拍（1.1.6 口径外）。
- 1.1.6 未改负向用例、未改共享平台头；旧 1.1.5 报告所述“契约头部计数历史遗留”已在本轮修正公开头行数与测试计数（HEAD 契约文本记 1251/723/1974 行与 56 行 A40/B6 已滞后于实际 1276/726/2002 行与 55 行 A40/B5/C9/D1；现按实测统一为 1292/729/2021 行与 55 行 A40/B5/C9/D1）。
- **task-160 口径同步（2026-12-21，worker-2）**：按当前树实测同步 §13 测试计数与行号（471 行 / 5 TEST / 109 条可执行 `static_assert`（源文件 111 处含注释）/ 49 `EXPECT_*` / 8 个 `constexpr` 变量；TEST `:368/:389/:413/:431/:446`）；`is_steady`/`high_resolution_clock` 别名口径改为 GCC 6.4 唯一基准（`chrono:728/763/777`：system=false、steady=true、high_resolution=false、alias system_clock），不再表述为与 std 对拍/同构；未改任何代码/测试。

## 14. 1.1.7 virtual/override/final 属性审查（task-171，worker-7）

- **范围与基线**：`include/cxx14/chrono/{chrono,ratio}.hpp`（1292 + 729 行）无公开多态类、无虚函数、无虚析构（C++14 `[time]` 与 GCC 6.4 均未要求 chrono 类型多态）；派生关系仅 `system_clock`/`steady_clock` 继承内部 `__clock_steady_flag<false/true>`（无虚函数、非 final）；`chrono.hpp` 的 `constexpr`/`noexcept` 宏窗口为 push/pop 成对（`:99-104` / `:1285-1288`）；T0 `override_spec.hpp` 仅经 `platform.hpp` 聚合，chrono 头无 `override`/`final` 标注位点，无库内待修 P0。
- **结论**：**P0 = 0；P1 = 0**（公开头 0 行改动）；**P2 = 2**（本契约计数/负向同步；新增 1 个 C++14 正例 TU + 2 个负向用例）；残余风险：`is_steady`/`high_resolution_clock` 别名等实现定义项保持 GCC 6.4 唯一基准，宿主 std 仅作共同可观察 trait 对照。
- **新增测试**：`tests/cxx14/chrono/chrono_cxx14_virtual_final_test.cpp`（231 行 / 3 TEST `:154/:186/:212` / 源文件 34 处 `static_assert`（可执行 33 条）/ 36 条 `EXPECT_*`）：`duration`/`time_point`/`system_clock`/`steady_clock`/`ratio`/`duration_values`/`treat_as_floating_point` 非多态、无虚析构、非抽象、非 final、析构公开且 `noexcept`；`is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 std 对拍；公开类型可派生与公开成员/静态常量/别名访问证据（锁 GCC 6.4 常量）；include 后用户 `override`/`final`/`constexpr`/`noexcept` 仍有效（宏窗口与 T0 宏不干扰用户代码）。负向 2 条：`neg_chrono_duration_not_polymorphic.cpp`（20 行）、`neg_chrono_clock_not_polymorphic.cpp`（21 行），均 `NEG-STD: c++14`、`NEG-EXPECT: not polymorphic`（`dynamic_cast` 源类型必须多态）。
- **验证**：g++ 15.2.0 / clang++ 22.1.2 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override`）新 TU 各 **3/3 PASS**、0 告警；既有 cxx14 4 TU（clang++ 严格档）**18/18 PASS**；负向 **20/20 PASS**（两编译器，`run_negative_tests.py --module chrono --gate`）；独立 CMake `/tmp/cxx14-117-worker7/cmake` 下 chrono **19 目标 19/19 PASS**（12 unit + 2 integration + 5 cxx14）；聚合头语法探针 C++98/C++11/C++14 两编译器 **6/6** 通过；门禁 `check_contract_refs --module chrono`（5 FAIL 0）、`test_purity`（16 FAIL 0）、`check_test_includes`、`check_license_headers`（bad=0）、`check_layout`、`platform_guard`、`api_guard` 均 PASS。GCC 6.4 仅源码对照未实机运行；三机/六机未重跑。
- **报告**：`docs/验证/1.1.7/chrono.md`。

## 15. 1.1.8 标准属性/对齐/TLS 审查（task-189，w118b-7）

- **范围与基线**：`include/cxx14/chrono/{chrono,ratio}.hpp`（1292 + 729 行）+ `include/cxx14/detail/platform/compiler/{attributes,noexcept_spec,constexpr_spec}.hpp`（只读）；唯一基准 `third_party/gcc-6.4/include/c++/6/{chrono,ratio}`（`high_resolution_clock` 别名见 `chrono:777`，`is_steady` 常量见 `chrono:728/763`），宿主 std 仅作标准强制可观察语义（noexcept、空类型、自然对齐）补充对拍。`chrono`/`ratio` 公开面与测试对 `CXX14_NORETURN`/`CXX14_DEPRECATED`/`CXX14_CARRIES`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_THREAD` 零命中；T0 `attributes.hpp` 无 `DEPRECATED`/`CARRIES_DEPENDENCY` 宏定义。
- **结论**：**P0 = 0；P1 = 0（公开头 0 行改动）**；**P2**：新增 1 个 C++14 正例 TU（`tests/cxx14/chrono/chrono_cxx14_attr_align_tls_test.cpp`，248 行 / 5 TEST `:118/:133/:156/:192/:217` / 29 处 `static_assert` / 61 条 `EXPECT_*`；4 个 `// CONTRACT: chrono:57/58/59/60` 标记）+ 3 条 C++14 负向用例；本契约新增 B 类边界行 #57–#60（A/B/C/D = 40/9/9/1，共 59 行；A/B 行 49）。
- **标准属性**：chrono 无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点（无永不返回入口、无废弃接口、无原子/consume 依赖链；GCC 6.4 同样未用）→ 登记 B（#57），不新增属性；公开时钟 `now()`/`to_time_t`/`from_time_t` 的 `noexcept` 规格为标准强制（#35/#36），正例静态断言 + 负向 `neg_chrono_clock_noexcept_spec.cpp` 锁定；include 后用户 `[[noreturn]]`/`[[deprecated]]`/`alignas`/`alignof` 仍生效（宏窗口成对恢复、T0 属性宏不干扰）。`[[carries_dependency]]` 在无原子消费点的非原子 TU 中 g++ 报 `-Werror=attributes`（attribute ignored），故仅作审计登记，不纳入严格编译 TU。
- **对齐 / 布局（B，锁 GCC 6.4）**：`duration`/`time_point` 单数据成员直存 → `alignof`/`sizeof` 随 rep 自然传播；over-aligned rep（32/64/128）对齐=32/64/128、无对齐桶上限（不依赖 `aligned_buffer`）；`system_clock`/`steady_clock`/`high_resolution_clock`/`ratio` 为空类型 `is_empty`、`size=1`/`align=1`，零内部同步/TLS 状态（#58–#60）；i386（`-m32`）：`alignof(long long)==4`、`sizeof(long long)==8`、`long double=12/4`、rep32/rep64=32/32、64/64，与宿主 std 一致；`duration`/`time_point` 为 standard-layout、trivially-copyable。
- **TLS**：标准 `[time]` 无公开 TLS 要求 → 本库不提供公开 TLS API；`chrono.hpp`/`ratio.hpp` 零 `thread_local`/`pthread_key`/`FlsAlloc` 引用，无内部 TLS 载体；用户 `thread_local` 可承载 chrono 对象（子线程写入不泄漏回主线程、TLS 内 `sizeof(clock)==1` 布局不变）→ 登记 B（#58）。
- **新增测试**：正例 `tests/cxx14/chrono/chrono_cxx14_attr_align_tls_test.cpp`（5 TEST：`ClockNoexceptSpecification` / `UserStandardAttributesAfterInclude` / `DurationTimePointAlignmentPropagation` / `StatelessEmptyClocksAndRatio` / `ThreadLocalChronoObjectsArePerThread`，含 `std::thread` TLS 隔离）；负向 3 条（均 `NEG-STD: c++14`、`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`，单行 `NEG-LINE`）：`neg_chrono_clock_noexcept_spec.cpp`（24 行）、`neg_chrono_clock_stateless_empty.cpp`（20 行）、`neg_chrono_duration_natural_align.cpp`（20 行）。`tests/negative/chrono/` 合计 **23 条**。
- **验证**：g++ 15.2.0 / clang++ 22.1.2 严格档（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）新 TU 各 **5/5 PASS**、0 告警；独立 CMake/Ninja 构建 `/tmp/w118b-7/cmake-build` 下 `ctest -R chrono` **20/20 PASS**（12 unit + 2 integration + 6 cxx14）；负向 **23/23 PASS**（两编译器，`run_negative_tests.py --module chrono`）；聚合头小 TU C++98/C++11/C++14 × 两编译器 **6/6** 编译运行通过；新正例 `-m32`（i386，gtest 以 `-m32` 重编）两编译器各 **5/5 PASS**；g++ `-fsanitize=thread` 下新 TU **5/5 PASS** 无 TSan 报告；`check_contract_refs.py --module chrono` PASS（A/B 行 49、B 边界行 0、5 项 PASS 0 FAIL）；`test_purity.py --module chrono --gate` **16 项 FAIL 0**。
- **审查方式限制**：GCC 6.4 仅仓库源码对照、未实机运行；三机/六机未重跑（仅本机 x86_64 Linux；i386 为宿主 `-m32` 模拟）；`[[deprecated]]` 用户诊断仅在探针验证、未纳入严格 TU（避免 `-Werror=deprecated-declarations` 与 gtest 打印函数类型的兼容问题）；`ratio` 无 over-aligned 模板参数，对齐审计聚焦 `duration`/`time_point` 与 rep。
- **报告**：`docs/验证/1.1.8/chrono.md`。

## 16. 1.1.9 声明与链接审查（task-225，worker w118b-3）

审计范围：chrono 2 个公开头（`include/cxx14/chrono/chrono.hpp` 1292 行、`include/cxx14/chrono/ratio.hpp` 729 行），基准为本地 GCC 6.4（`third_party/gcc-6.4/include/c++/6/{chrono,ratio}`），宿主 `::std` 仅作标准强制可观察语义补充；审计维度为声明形式（默认实参/默认构造/`explicit`/`constexpr` 位置）、ODR 与类外定义、链接（inline/模板/内部链接常量）、自由运算符命名空间可见性、`operator<<`/`hash` 声明。

### 16.1 结论（P0 = 0）

- **P0 = 0**：公开头零改动；无声明/链接/ODR 缺陷。`ratio` 的 `num/den` 及四则别名 `num/den` 均有类外 `CXX14_DETAIL_CONSTEXPR` 定义（`ratio.hpp:421-424/447-450/473-476/644-647/667-670`），`&ratio<1,2>::num`、`&nano::den` 在 `-O0` 跨 TU 链接可用；`is_steady` 经 `__clock_steady_flag<_IsSteady>` 基类模板 + 类外定义在 `-O0` 跨 TU 取址链接可用；`now()`/`to_time_t`/`from_time_t` 为类内声明 + 头内 `inline` 定义，跨 TU 调用链接通过；`duration_cast`/`time_point_cast` 与自由运算符为命名空间作用域模板/自由函数，无强符号泄漏（nm 探针：TU 仅 `W` 弱符号，无强 `T/D/B/R` 符号）。
- **P1 = 0**；**P2 = 3**（① 新增 2-TU 正测 1 目标 / 4 TEST + 负向 5 条 #24–#28；② 契约同步；③ 报告 `docs/验证/1.1.9/chrono.md`）。

### 16.2 声明与链接证据（对照 GCC 6.4）

- 构造默认实参：本库 `duration` 显式/转换构造与 `time_point` 转换构造以尾随默认实参 `__chrono_ctor_pass = __chrono_ctor_pass()` + `enable_if<...>::type* = 0`（`chrono.hpp:425-443`、`:733-738`）模拟 C++14 函数模板默认实参；GCC 6.4 用 `template<typename _Rep2, typename = enable_if<...>>` 模板默认实参。标准强制矩阵（`is_constructible`/`is_convertible`）与 GCC 6.4/宿主 `::std` 一致；额外接受 `{}` 标签与第三实参 `0` 形态属 B 边界（B-1），标准强制拒绝的 `(1, 0)` 由负向 #25–#28 锁定。
- `ratio` 常量/ODR：`ratio<N,D>::num/den`、`ratio_add/subtract/multiply/divide` 的 `num/den` 类外定义在 `ratio.hpp:421-424`、`:447-450`、`:473-476`、`:644-647`、`:667-670`，与 GCC 6.4 `ratio:279-283/306-309/329-332/482-485/503-506` 同形；命名空间作用域 `static const` 内部常量 `__ratio_max`/`__ratio_umax`/`__ratio_min`（`:94-96`）仅常量表达式使用、无 ODR-use（B-2）；`__ratio_min` 当前无引用（死常量保留，不影响可观察语义）。
- 时钟 ODR：`__clock_steady_flag<_IsSteady>` 提供类模板静态成员 + 类外定义（`chrono.hpp:875-887`）；`system_clock`/`steady_clock` 继承 `false/true`（`:906`/`:947`）；`high_resolution_clock` 别名 `system_clock`（`:962`）；与 GCC 6.4 `chrono:777` 一致。
- 自由运算符：`duration`/`time_point` 比较与算术为命名空间作用域自由函数模板；`operator<<`/`hash` 不提供（标准未要求，GCC 6.4 亦无）；`cxx14::chrono::ratio` 不注入（负向 #24），按 B-3 以限定名/ADL 双路径锁定。
- `common_type`：本库提供 2–8 元 `duration`/`time_point` 特化（`chrono.hpp:1030-1266`）；9 元由负向 `neg_common_type_nine_durations.cpp` 锁定；GCC 6.4 头内仅 2 元（3–8 元为 libstdc++ 内部实现）。属既有 #44/#54/#55，不变。

### 16.3 B 类边界登记（3 项；C/D 不新增，维持 C 9 / D 1）

| 编号 | 类别 | 边界 | 处置/证据 |
|---|---|---|---|
| B-1 | B | 构造约束以尾随默认实参（`__chrono_ctor_pass` 标签 + `enable_if* = 0`）模拟 C++14 函数模板默认实参：额外接受 `{}` 与第三实参 `0` 的非标准形态 | 标准强制矩阵（`is_constructible`/`is_convertible`）与 GCC 6.4/宿主 `::std` 一致；拒绝形态由负向 #25–#28 锁定 |
| B-2 | B | `ratio` 内部常量 `__ratio_max`/`__ratio_umax`/`__ratio_min` 为命名空间作用域 `static const`（内部链接、仅常量表达式、无 ODR-use；GCC 6.4 无同类内部常量）；`__ratio_min` 无引用 | 2-TU 链接测试（`ChronoLinkOdr.RatioStaticMembersAreOdrUsableAcrossTus`）验证公开常量 ODR 可用；内部常量不进入公开面 |
| B-3 | B | 自由运算符/`duration_cast`/`time_point_cast` 为命名空间作用域函数（非 hidden friend）：限定名 `cxx14::chrono::operator==` 等可用，与 GCC 6.4 自由函数模板同形 | `ChronoLinkOdr.QualifiedOperatorsAndRatioAliasesResolveAtNamespaceScope` 锁定；`cxx14::chrono::ratio` 不注入由负向 #24 锁定 |

### 16.4 测试、负向与契约同步

- 新增 `tests/cxx14/chrono/chrono_cxx14_link_odr_test.cpp`（304 行 / 4 TEST / 97 条 `EXPECT_*` / 10 个 `CONTRACT: chrono:` 标记）+ `chrono_cxx14_link_odr_test_tu2.cpp`（113 行，辅助 TU 不单独注册）：2-TU 跨 TU 链接/ODR。
- 新增负向 5 条（`tests/negative/chrono/`，`NEG-STD: c++14`）：`neg_chrono_ratio_not_in_chrono_namespace.cpp`、`neg_chrono_duration_ctor_second_arg_int.cpp`、`neg_chrono_time_point_ctor_second_arg_int.cpp`、`neg_chrono_time_point_cross_clock_ctor.cpp`、`neg_chrono_duration_cast_without_target.cpp`（§3.2 #24–#28）。
- 契约同步：§0 计数（cxx14 7 TU / 30 TEST、负向 28 条、完成状态/契约维护）；§1 行 #1/#2/#12/#13/#21/#28/#33/#35/#36/#38 证据补新测试；§3.2 新增 #24–#28 并更新计数说明；§6 完成清单计数；§16（本节）。

### 16.5 门禁与验证

- 以报告 `docs/验证/1.1.9/chrono.md` §7 的真实命令输出为准（负向 28/28 两编译器；cxx14 7 TU / 30 TEST 两编译器严格档；`-m32` 抽测；`test_purity --module chrono --gate`；`check_contract_refs --module chrono`；独立 CMake/Ninja `ctest -R chrono`）。

## 17. 1.1.10 标准属性域（类型 / 成员 / 模板属性）审查（task-245，worker w118b-4）

审计范围：chrono 2 个公开头（`include/cxx14/chrono/chrono.hpp` 1292 行、`include/cxx14/chrono/ratio.hpp` 729 行），
按 `接口属性审查范围.md` §7 的 1.1.10「类型 / 成员 / 模板属性」口径：公开类型属性（trivial / standard-layout /
aggregate / literal / empty / polymorphic / final / constructible / assignable / noexcept / sizeof / alignof）、
成员 typedef 与成员常量、默认模板实参与偏特化、构造/转换 SFINAE 边界。基准为本地 GCC 6.4
（`third_party/gcc-6.4/include/c++/6/{chrono,ratio}` 与 `bits/`），宿主 `::std`（g++ 15.2 / clang++ 22.1，`-std=c++14`）
仅作标准强制可观察语义补充，实现定义项锁 GCC 6.4；1.1.6–1.1.9 既有结论不重开（B 边界沿用 #11 / #26 / #36 / #57–#60）。

### 17.1 结论（P0 = 0；P1 = 0；P2 = 3）

- **P0 = 0**：公开头零改动（`chrono.hpp` / `ratio.hpp` / `detail/platform/**` 均未改）。外部探针 700 项类型/成员/模板属性
  矩阵与宿主 std 对拍（g++ 15.2 与 clang++ 22.1 独立编译运行；仓库内矩阵测试 592 项运行时对拍）仅 3 类差异，
  全部为已登记或本轮新登记 B 边界：
  ① `duration` 默认构造用户提供 → 非平凡/非平凡默认构造/非 noexcept 默认构造（沿用 #11，B-3）；
  ② cv 限定 rep 的 `duration<const int>` / `<const volatile int>` / `<const double>` 仍可默认构造（GCC 6.4 同为本库行为，
  宿主 std 收紧为 false；新登记 B-1，见 #61）；③ 时钟与 `ratio*` 类因继承基类而非聚合（GCC 6.4 C++14 为聚合；
  C++14 标准无 `is_aggregate` 可观察面，仅内置探针登记；B-2）。
- **P1 = 0**：无公开 API 增删改、无声明/链接/ODR 变化、无标准属性/TLS/对齐新消费点（1.1.8 结论不变）。
- **P2 = 3**：① 新增正测 2 目标（`tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp` 6 TEST / 522 行 / 173 处 `EXPECT_*`；
  `tests/unit/chrono/type_member_test.cpp` 5 TEST / 203 行 / 76 处 `EXPECT_*`，C++98 严格档）与负向 2 条（§3.2 #29/#30）；
  ② 契约同步（§0 计数、#61/#62、§3.1/§3.2、§6、本节）；③ 报告 `docs/验证/1.1.10/chrono.md`（9 节）。

### 17.2 类型 / 成员 / 模板属性证据（对照 GCC 6.4 与宿主 std）

- **类型属性矩阵**（`PublicTypeAttributeMatrix`，592 项运行时对拍（EXPECT）；外部探针另有 700 项含 sizeof/alignof/
  `__is_aggregate` 等）：32 个公开类型 × 17 项 trait（16 项公共：`is_empty`、`is_trivially_copyable`、
  `is_trivially_copy_constructible`、`is_trivially_move_constructible`、`is_trivially_destructible`、
  `is_standard_layout`、`is_polymorphic`、`is_abstract`、`has_virtual_destructor`、`is_copy_constructible`、
  `is_move_constructible`、`is_nothrow_copy_constructible`、`is_nothrow_destructible`、`is_destructible`、
  `is_signed`、`is_unsigned`，加 `is_default_constructible`）+ 3 个 cv-rep `duration` 只对拍 16 项公共 trait；
  另 `DurationDefaultCtorTrivialityBoundary` 显式锁定 `is_trivial` / `is_trivially_default_constructible` /
  `is_nothrow_default_constructible` 三项 B #11 差异。cxx14 与宿主 std 逐项对拍，cxx14 值在
  g++ 15.2 与 clang++ 22.1 一致，差异仅 #61 三类。
- **成员 typedef / 静态成员**（`DefaultTemplateArgumentsAndMemberTypes`）：`duration<Rep,Period>::rep/period`、
  `time_point<Clock,Dur>::clock/duration/duration_type`、`system_clock`/`steady_clock`/`high_resolution_clock`
  的 `rep`/`period`/`duration`/`time_point`、`ratio` 的 `type` 与 `num`/`den`（`intmax_t`）、`ratio_*` 的
  `type`/`num`/`den`（本库四则与比较为类模板，`::type/::num/::den` 可用，B 沿用 1.0.5 登记）、
  `is_steady` 类型为 `const bool`、`treat_as_floating_point` 与 `duration_values` 派生关系——均与 GCC 6.4 一致。
- **默认模板实参与偏特化**（`DefaultTemplateArguments` 与矩阵段）：`duration<Rep, ratio<1>>`、
  `time_point<Clock, typename Clock::duration>` 默认实参在 GCC 6.4 与本库等价可用；`common_type` 2 元
  duration/time_point 特化与 GCC 6.4 同形（3–8 元为既有 #44 范围）；显式实例化/偏特化边界无差异。
- **SFINAE / 构造约束**（`SfinaeAndConversionBoundaries`）：非等价 rep、不同 period、跨时钟 `time_point`、
  duration→time_point、`duration_cast` 显式目标等边界与 std 一致（`is_constructible` / `is_convertible` /
  负向 #24–#28 双向锁定）；GCC 6.4 采用 C++14 函数模板默认实参、本库以尾随标签参数模拟（1.1.9 B-1），
  标准强制面一致。
- **GCC 6.4 基准要点**：`duration` `constexpr duration() = default;` 等默认化成员（`chrono:252-273`）、
  `time_point` 用户提供 `constexpr time_point() : __d(duration::zero())`（`chrono:553`）、
  `system_clock`/`steady_clock` 为无基类 `struct`（`chrono:717/756`）、`ratio_add` 等为别名模板
  （`ratio:313/489` 等）——本库对应为 `duration() : __r()`（`chrono.hpp:422`）、`time_point()` 用户提供
  （`:725`）、`__clock_steady_flag` 基类（`:880-886`）、`ratio_*` 类模板（`ratio.hpp`）。
- 内置探针证据（不进入 `tests/`，仅报告）：g++ 15.2 `-std=c++14` 下 std 时钟/`ratio*` 聚合为 true、
  本库为 false（基类）；宿主 clang++ 对 cv-rep duration 的 `is_trivial` 为 true（g++ 为 false），
  本库两编译器均为 false，仍属 B-1/#61 边界。

### 17.3 B 类边界登记（3 项；C/D 不新增，维持 C 9 / D 1）

| 编号 | 类别 | 边界 | 处置/证据 |
|---|---|---|---|
| B-1 | B（#61） | cv 限定 rep 的 `duration`（`const int` / `const volatile int` / `const double`）在本库 `is_default_constructible` 为 true，宿主 std 为 false（GCC 6.4 语义同本库：rep 仅作成员/算术，未对构造加 cv 约束） | 正测 `CvRepConstructibilityBoundary` 锁定当前行为；负向 #30 `neg_chrono_duration_cv_rep_std_boundary.cpp` 作反向 tripwire（未来收紧为 std 语义则 FAIL） |
| B-2 | B（#61） | 时钟与 `ratio_*` 类因继承 `__clock_steady_flag` / `integral_constant` / `__ratio_*` 基类而非聚合（GCC 6.4 C++14 为聚合）；C++14 无 `is_aggregate` 标准 trait，仅内置 `__is_aggregate` 探针可观察，不影响标准强制属性（trivial/standard-layout/literal/empty/sizeof/alignof 对拍一致） | 正测 `ClockAndRatioLayoutBoundary` 锁定布局/属性对拍；报告记录内置探针值；不新增公开 API |
| B-3 | B（#61，沿用 #11） | `duration` 默认构造为用户提供 `duration() : __r()`（兼容 C++98 零初始化 rep）→ `is_trivial` / `is_trivially_default_constructible` / `is_nothrow_default_constructible` 为 false，GCC 6.4/宿主 std C++14 为 true | 正测 `DurationDefaultCtorTrivialityBoundary` 与既有 `special_members_test.cpp` / `noexcept_parity_test.cpp` 一致；负向 #29 `neg_chrono_duration_triviality_boundary.cpp` 作 tripwire |

### 17.4 测试、负向与契约同步

- 新增 `tests/cxx14/chrono/chrono_cxx14_type_attr_matrix_test.cpp`（522 行 / 6 TEST / 173 处 `EXPECT_*`）+ 负向
  `tests/negative/chrono/neg_chrono_duration_triviality_boundary.cpp`、`neg_chrono_duration_cv_rep_std_boundary.cpp`
  （`NEG-STD: c++14`，§3.2 #29/#30）。
- 新增 `tests/unit/chrono/type_member_test.cpp`（203 行 / 5 TEST / 76 处 `EXPECT_*`，`-std=c++98` 严格档）。
- 契约同步：§0 计数（unit 13 主 TU / 98 TEST、cxx14 8 TU / 36 TEST、负向 30 条、完成状态/契约维护/计数行）；
  §1.6 新增 #61（B）/ #62（A）；§3.1 新增 `type_member_test.cpp` 行；§3.2 新增 #29/#30 并更新计数说明；
  §6 完成清单计数；§17（本节）。
- 新增 CONTRACT 标记：`chrono:61`（3 处，cxx14 矩阵边界 TEST）与 `chrono:62`（8 处：cxx14 矩阵 3 处 + unit 成员 5 处）；共 11 处。

### 17.5 门禁与验证

- 以报告 `docs/验证/1.1.10/chrono.md` §7 的真实命令输出为准（cxx14 8 TU / 36 TEST 两编译器严格档 6/6；
  unit 13+2 TU / 98 TEST 两编译器 `-std=c++98` 严格档 5/5；负向 30/30 两编译器；`test_purity --module chrono --gate`
  16/16 PASS；`check_contract_refs --module chrono` 5/5 PASS（51 A/B 行、113 标记/15 文件）；独立 CMake/Ninja
  `ctest -R chrono` **23/23 PASS**；`-m32` 探针 156 项 0 失配（两编译器））。

## 18. 1.1.11 负向测试修订（lead 接续）

> 输入：`docs/1.1.11计划书.md` §2/§3、`接口属性审查范围.md` §8、1.1.10 基线 30 条。详细分类/依据/验证见 `docs/验证/1.1.11/chrono.md`。

- **结论**：30 条 → **29 条**；分类 **N1 24 / N2 5 / N3 1（删除）**；N3 清零。库源码、正测、CMake 0 改动。
- **N3 删除 1 条**：`neg_numeric_limits_not_exported.cpp`（锁 `cxx14::numeric_limits` 不导出，公开面收缩/政策项，非 C++14 要求；§10 公开面事实保留，取消负向锁定）。
- **N2 5 条**：`neg_chrono_literals_absent.cpp`（C++14 UDL 设施，C++98 不可表达）、`neg_common_type_nine_durations.cpp`（C++98 变参上限 8）、`neg_cpp17_chrono_absent.cpp`（C++17 扩展不提供）、`neg_chrono_duration_cv_rep_std_boundary.cpp`（B #61）、`neg_duration_mod_float_rep.cpp`（B #51）。
- **N1 24 条**：时钟 noexcept、非多态/无状态/自然对齐/平凡性形状证据、duration/time_point 构造与转换约束、`duration_cast`/`time_point_cast` 目标约束、ratio 溢出/除零/负分母、跨 clock 运算、隐式窄化、浮点 rep 等；均有 C++14 条款/GCC 6.4 锚点。
- **验证**：`run_negative_tests.py --module chrono --cxx g++` **29/29 PASS**、clang++ **29/29 PASS**；`check_contract_refs.py --module chrono` 5/5 PASS；`test_purity.py --module chrono --gate` 16/16 PASS；`ctest -R chrono` **23/23 PASS**；`git diff --check` rc=0。
- **未执行**：独立三机（发布口径统一）；1.1.0–1.1.10 历史轮次；库源码/正测/CMake 零改动。
