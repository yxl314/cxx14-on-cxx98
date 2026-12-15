# chrono API 对照表（1.0.6）

> **口径**：本表按 **1.0.5 API 分类口径**展开（全局 A/B/C/D = **1482 / 1570 / 297 / 652 = 4001**）；本模块
> **A 84 / B 14 / C 14 / D 2 = 114**（runtime 五模块合计 A 439 / B 502 / C 134 / D 127 = 1202）。
> 分类以 1.0.3 冻结 `classification/runtime.csv` 为唯一行集；1.0.5 的 B→A 升级 1 行在 `error`，不在本模块，
> 故本模块 1.0.5 与 1.0.3 修正后计数一致。**本表不在 1.0.6 重新分类**。
> 输入：[classification/runtime.csv](../api-surface/classification/runtime.csv)、[classification-1.0.5.md](../api-surface/classification-1.0.5.md)、
> [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)、[diff/differences.csv](../api-surface/diff/differences.csv)、
> [reference/chrono.md](../api-surface/reference/chrono.md)、[target/chrono.md](../api-surface/target/chrono.md)、[chrono 契约](../../test-contract/chrono.md)。

## 0. 模块范围与公开头

| 项 | 内容 |
|---|---|
| 模块 | `chrono` —— 编译期 `ratio`/`duration`/`time_point` 模板 + 少量运行期时钟，C++98 基线 + C++14 补丁 |
| 公开头 | `include/cxx14/chrono/chrono.hpp`（**1251** 行）、`include/cxx14/chrono/ratio.hpp`（**723** 行），共 **2** 个公开头、1974 行（`wc -l`，不含 `detail/chrono/`）；聚合入口 `#include <cxx14/chrono/chrono.hpp>` |
| 目标公开面 | `ratio<N,D>` 与四则/比较、SI 前缀；`duration<Rep,Period>` 算术/转换/字面值 traits；`duration_cast`；`time_point`/`time_point_cast`；`system_clock`/`steady_clock`（条件提供）/`high_resolution_clock`；2–8 元 `common_type` 展开；`CXX14_CHRONO_HAS_*`/`CXX14_CLOCK_SOURCE_*` 能力宏 |
| 参考实现 | GCC 6.4 libstdc++ C++14：`third_party/gcc-6.4/include/c++/6/chrono`、`ratio`（reference.csv 行数 162） |
| 标准条款 | C++14 **[time]** 20.11、**[time.duration]** 20.11.5（`.cons`/`.arithmetic`/`.cast`/`.values`）、**[time.point]** 20.11.6、**[time.clock.general]** 20.11.7、**[time.suffix]** 20.11.8（C 类不提供）、**[ratio]** 20.4、**[ratio.arithmetic]** 20.4/3、**[meta.trans.other]/3**（多实参 `common_type`） |
| 差异行 | 本模块 114 行（reference_only 38 / target_only 34 / signature_mismatch 36 / kind_mismatch 6） |
| 实现状态 | 1.0.4：**无 A 实现动作**（A 84 行全部「已等价/表示差异」）；`cxx14::numeric_limits` 注入删除（prune A1，D 类 1 行）。1.0.5：**无源码改动**，14 行 B 全部「保留 B」（能力宏/alias-template 身份/`%=` 浮点 rep；[b-actions/runtime.md](../api-surface/b-actions/runtime.md) §3.2、§4.2） |
| 契约 | [docs/test-contract/chrono.md](../../test-contract/chrono.md)（契约行 56：A 40 / B 6 / C 9 / D 1；契约计数与本表差分行数不同口径） |
| 测试 | `tests/unit/chrono/`（8 主 TU + 2 辅助 TU）、`tests/negative/chrono/`（19 条负向）、跨模块 `tests/integration/chrono_thread_test.cpp`、`xintegration_chrono_atomic_test.cpp` |

### 0.1 本模块统计与 1.0.5 口径对齐

| 指标 | 数值 | 说明 |
|---|---:|---|
| A 语义等价 | **84** | 表示差异 34 + `common_type` 3–8 元展开 25 + ratio ODR 18 + 默认成员 3 + `is_steady` ODR 2 + 2 元 `common_type` 配对 2 |
| B 可复现边界 | **14** | 能力宏 8 + `ratio_add/subtract/multiply/divide` alias-template 身份 4 + `duration::operator%=` 2 |
| C 不可诚实模拟 | **14** | `chrono_literals` UDL 12 + `std::literals` 命名空间 2 |
| D 废弃/政策不提供 | **2** | `__cpp_lib_chrono_udls` 特性测试宏 1 + `cxx14::numeric_limits` std 名注入 1（1.0.4 已删） |
| 合计 | **114** | A+B+C+D = 84+14+14+2 = 114（严格闭合） |
| inherited / delta | **0 / 114** | GCC 6.4 `-std=c++98` 参考面没有 `<chrono>`（C++11 头），全部为 C++14 delta |

## 1. A/B/C/D 分类表

> 列约定：「行数」= 差异行数；「数据行/差异行」= `classification/runtime.csv` 数据行 / `diff/differences.csv` 行号；同族 `reason`/`action` 一致。

### 1.1 A 类（84 行，语义等价）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| A1 `constexpr`/SFINAE 形参/返回类型拼写差异 | 34 | 1025–1058 / 3220–3253 | C++14 [time]；契约 #12–#13/#15–#19/#25/#27–#34 | 已等价（无动作） | `constexpr`（C++98 无该语法；进口 `constexpr` 编译期承诺不在 A 类定义内）、默认模板实参 vs `enable_if` 哑形参、`__duration_common_type`/`__rep_common_type` 返回类型拼写；运行期语义等价。证据：ref `constexpr duration() = default` vs 目标 `duration()` | 契约 #12–#34；`unit/chrono/duration_test.cpp`、`duration_cast_test.cpp`、`time_point_test.cpp` |
| A2 `common_type` 3–8 元逐级展开（duration/time_point） | 25 | 692–703,712–724 / 1454–1465,1474–1486 | C++14 [meta.trans.other]/3、[time.duration] 20.11.4.3；契约 #42–#44 | 已等价（C++98 无变参模板，逐级展开） | reference 仅 2 元偏特化、目标另加 3–8 元逐级展开；多重集配对错位但递归展开值不截断；9 元起不提供（负向锁定）。证据：目标 `template<… _Dur1…_Dur8> struct common_type<duration<…>>` | 契约 #42–#44；`unit/chrono/common_type_test.cpp:TEST(ChronoCommonType, DurationBinary/DurationTernaryToOctal/TimePointBinary/TimePointTernaryToOctal)`；负向 `neg_common_type_nine_durations.cpp` |
| A3 `ratio<N,D>::num/den` 类外 ODR 定义 | 18 | 222–239 / 270–287 | C++14 [ratio] 20.4/2-3；契约 #2 | 已等价（constexpr 不在 A 定义内） | reference 为 `constexpr` 定义；本库 `const` 定义 + `push_macro` 保留原文，取址/绑定引用在 `-O0` 多 TU 可链接（BUG-CHRONO-002 回归面） | 契约 #2；`unit/chrono/ratio_test.cpp:TEST(ChronoRatio, StaticMemberDefinitionsAreOdrUsable)`、`ratio_test_odr_tu.cpp` |
| A4 `duration` 拷贝构造/析构/拷贝赋值（`= default`→隐式/普通成员） | 3 | 202–203,217 / 250–251,265 | C++14 [time.duration.cons]/[time.duration]/[time.duration.arithmetic]；契约 #10/#11 | 已等价 | reference 为 `= default`，本库隐式成员；值语义等价；默认构造零初始化属已登记 B 边界（契约 #11） | 契约 #10/#11；`unit/chrono/duration_test.cpp:TEST(ChronoDuration, DefaultConstructZeroInitializes)` |
| A5 时钟 `is_steady` 类外 ODR 定义 | 2 | 220–221 / 268–269 | C++14 [time.clock.general] 20.11.7/2；契约 #38 | 已等价 | reference `static constexpr bool is_steady`，本库经类模板基类 COMDAT 提供并保持 `const bool*` 取址类型（BUG-CHRONO-002） | 契约 #38；`unit/chrono/clock_test.cpp:TEST(ChronoClock, SteadyFlagIsOdrUsable)` |
| A6 2 元 `common_type` 偏特化配对错位 | 2 | 1023–1024 / 3218–3219 | C++14 [meta.trans.other]/3；契约 #42–#44 | 已等价 | ref 2 元 `common_type<time_point<…>>` 与目标 3–8 元展开在配对时错位；2 元语义等价 | 契约 #42–#44；`unit/chrono/common_type_test.cpp` |

### 1.2 B 类（14 行，可复现边界；1.0.5 全部保留 B）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| B1 能力/时钟源宏 `CXX14_CHRONO_HAS_*` / `CXX14_CLOCK_SOURCE_*` | 8 | 704–711 / 1466–1473 | 非标准公开名（本库实现宏）；extra-audit §4.4.2 白名单 | 保留 B | 平台能力/时钟源探测唯一通道；值随 OS 后端（POSIX `gettimeofday`/`clock_gettime`、win32 QPC、single `time()`）与 `-D` 覆盖变化；无源码内不一致 | 契约 #52/#56（#39 记 A 待统一）；`unit/chrono/clock_test.cpp:TEST(ChronoClock, CapabilityMacroValue)`、`unit/chrono/steady_disabled_test.cpp:TEST(ChronoConfig, SteadyClockExplicitlyDisabled)` |
| B2 `ratio_add/subtract/multiply/divide` alias-template 身份 | 4 | 1180–1183 / 3943–3946 | C++14 [ratio.arithmetic] 20.4/3；契约 #4–#7（契约记 A） | 保留 B（1.0.5 登记边界） | C++14 是 alias template（类型身份 = 归一化 `ratio`），C++98 只能类模板 → `::type/num/den` 用法等价，但 `is_same<ratio_add<R1,R2>, ratio<…>>` 为 **false**、不能直接作类型。证据：ref `using ratio_add = typename __ratio_add<_R1,_R2>::type` vs 目标 `struct ratio_add : __ratio_add<…>` | 契约 #4–#7（**A→B 待 task-8 统一**）；`unit/chrono/ratio_test.cpp:TEST(ChronoRatio, AliasTemplateIdentityBoundary)`（1.0.5 新增） |
| B3 `duration::operator%=(rep/duration)` 浮点 rep | 2 | 1178–1179 / 3941–3942 | C++14 [time.duration.arithmetic] / [temp.deduct]（DR 934）；契约 #51 | 保留 B（1.0.5 复核**不升级**） | GCC 6.4 用 `template<typename _Rep2 = rep> enable_if<!treat_as_floating_point<_Rep2>::value>` 制造 SFINAE 软失败；**C++98 禁止函数模板默认实参**（C++11 起才允许），本库普通成员在浮点 rep 调用时为函数体硬错误——拒绝形态不同。改 `const _Rep2&` 会改变 `duration<int> %= 3.7` 语义，类级策略基类会改公开基类/API，均不采用 | 契约 #51；`unit/chrono/duration_test.cpp:TEST(ChronoDuration, ModAssignRepBoundary)`；负向 `tests/negative/chrono/neg_duration_mod_float_rep.cpp` |

> B 闭合：8 + 4 + 2 = 14；逐行 disposition 见 [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)（`family=chrono-*`，14 行全部「保留 B」）。
> **不升级依据**：B3 的 2 行是 [classification-1.0.5.md](../api-surface/classification-1.0.5.md) §2.5 明列的「不冒充 A」反例；B2 的类型身份差异是 C++98 无 alias template 的语言边界。

### 1.3 C 类（14 行，C++98 不可诚实模拟，显式不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| C1 用户定义字面量 `chrono_literals`（`operator""ns/s/ms/us/min/h`）与 `std::literals` 子命名空间 | 14 | 204–215,218–219 / 252–263,266–267 | C++14 [time.suffix] 20.11.8；契约 #53 | 不提供 | C++98 无用户定义字面量语法，无法提供同形字面量；`std::literals`/`std::literals::chrono_literals` 命名空间同属 C++11 设施。证据：ref `constexpr duration<long double, ratio<3600,1>> operator""h(long double)` | 契约 #53；负向 `tests/negative/chrono/neg_chrono_literals_absent.cpp` |

### 1.4 D 类（2 行，废弃/政策不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| D1 `__cpp_lib_chrono_udls` 特性测试宏 | 1 | 216 / 264 | 特性测试宏（SD-6；C++20 才把该机制标准化进标准正文），非 C++14 标准正文公开名 | 不提供（政策） | 对应 UDL 为 C 类不提供；定义该宏等于把不提供的能力声明为可用 → 谎报。证据：ref `#define __cpp_lib_chrono_udls 201304` | 契约 #53 相邻；`neg_cpp17_chrono_absent.cpp` |
| D2 `cxx14::numeric_limits` std 名注入 | 1 | 725 / 1487 | 政策：不注入 std 名；extra-audit A1 | **1.0.4 已删除 using**（内部改用 `::std::numeric_limits`） | 本库无 `<limits>` 模块，`cxx14::numeric_limits` 不应作为公开名；1.0.4 按 [prune-report.md](../api-surface/prune-report.md) §3.1 A1 删除，语义/布局不变 | [prune-report.md](../api-surface/prune-report.md) A1；负向 `tests/negative/chrono/neg_numeric_limits_not_exported.cpp` |

> D 闭合：1 + 1 = 2。D2 已由 1.0.4 `prune` 在源码面消除；D1 属政策不定义。

### 1.5 闭合校验

- 模块闭合：**84 + 14 + 14 + 2 = 114** = `diff/differences.csv` 中 `module=chrono` 差异行数（38 + 34 + 36 + 6）。
- 1.0.5 处置闭合：B `14 = 保留 B 14 + 升级 A 0`。
- 复算片段（仓库根）：

```bash
python3 - <<'PY'
import csv,collections
rows=[r for r in csv.DictReader(open('docs/API分析/api-surface/classification/runtime.csv',encoding='utf-8')) if r['module']=='chrono']
print(collections.Counter(r['class'] for r in rows), sum(1 for r in rows))
PY
# 期望：Counter({'A': 84, 'B': 14, 'C': 14, 'D': 2}) 114
```

## 2. GCC 6.4 差异摘要

| 指标 | reference（GCC 6.4 C++14） | target（本库 `cxx14`） | matched | reference_only | target_only | signature_mismatch | kind_mismatch |
|---|---:|---:|---:|---:|---:|---:|---:|
| chrono | 162 | 159 | 82 | 38 | 34 | 36 | 6 |

- **signature_mismatch 36** 与 **kind_mismatch 6** 是模块主差异：前者几乎全部是 `constexpr`/SFINAE 哑形参/返回类型拼写（A1 34）与 `%=(浮点 rep)`（B3 2）；后者是 `ratio_*` alias-template→类模板（B2 4）与 `common_type` 2 元/变参配对（A6 2）。
- **reference_only 38**：UDL 14（C1）+ ratio ODR 18（A3）+ 默认成员 3（A4）+ `is_steady` 2（A5）+ `%=(浮点 rep)` 1 行差异侧 = 38。
- **target_only 34**：`common_type` 3–8 元 25（A2）+ 能力宏 8（B1）+ `cxx14::numeric_limits` 注入 1（D2，1.0.4 已删）。
- **GCC 6.4 与标准的偏差**：GCC 6.4 的 `common_type` 只提供 2 元偏特化（C++14 标准允许任意元数），本库按标准递归展开 3–8 元并由 A2 登记；因此 reference 行数（162）少于 target（159）之外的「目标多出的 3–8 元展开」全部落在 target_only。
- 本模块抽取无 reference 漏采项；`__cpp_lib_chrono_udls` 是 GCC 6.4 参考头里的特性宏，本库按 D1 政策不提供。

## 3. C++98 inherited vs C++14 delta

| 类 | inherited | delta | 合计 | 说明 |
|---|---:|---:|---:|---|
| A | 0 | 84 | 84 | `<chrono>` 是 C++11 新增头，C++98 参考面无对应设施 |
| B | 0 | 14 | 14 | 能力宏/alias-template/`%=` 均为本库 C++14 载体 |
| C | 0 | 14 | 14 | UDL 语法在 C++98 不存在 |
| D | 0 | 2 | 2 | 特性宏/C++17+ 政策项 |
| **合计** | **0** | **114** | **114** | 本模块 1.0.4 A 实现 = **0 行** |

- 与 `cstdint`（85 inherited）不同，`chrono` 没有「C++98 宿主已直接提供、用 using 转发」的设施（`<chrono>` 本身是 C++11 头）；因此本模块 114 行全部是 C++14 delta，不能用 `using ::std::chrono::…` 转发。
- `common_type` 3–8 元展开属 C++14 标准的 C++98 实现载体（A 类，非近似）；`noexcept`/`constexpr` 缺失按项目 A 口径只算表示差异。

## 4. 契约/测试锚点与待统一项

- **契约锚点**：[chrono 契约](../../test-contract/chrono.md) §1（#1–#56；其中 #4–#7 ratio 四则、#36/#52 steady 条件提供、#51 浮点 `%=`、#53 UDL）、§11（1.0.5 B 类处置）、§10（1.0.3 公开面收缩：`cxx14::numeric_limits` 删除）。
- **测试锚点**：`tests/unit/chrono/{duration,duration_cast,ratio,clock,time_point,common_type,hooks,steady_disabled}_test.cpp`（含 `ratio_test_odr_tu.cpp`/`clock_test_odr_tu.cpp` 多 TU ODR）；负向 19 条（`tests/negative/chrono/`）；跨模块 `tests/integration/chrono_thread_test.cpp`。
- **待统一项（交 task-8/lead，本表不改契约）**：
  1. 契约 #4–#7 把 `ratio_add/subtract/multiply/divide` 记 **A**，1.0.3 分类判 **B**（alias-template 类型身份不可复现）——两处口径需统一（[classification/runtime.md](../api-surface/classification/runtime.md) §7-1）。
  2. 契约 #39 把 `CXX14_CHRONO_HAS_STEADY_CLOCK` 等能力宏记 **A**，分类判 **B**（非标准公开名）。
  3. 契约 #36 把 `steady_clock` 记 B/C（平台条件提供），与差量表按行分类口径不同；1.0.6 文档保留两套口径并注明来源。

## 5. 模块结论

- **核心语义全面等价**：`ratio`/`duration`/`time_point`/`clock`/`common_type` 的 A 84 行说明本模块没有语义缺面；差异几乎全是 C++98 表示法（`constexpr`/SFINAE/ODR）与参考面提取错位。
- **B 14 行的边界均可复现**：能力宏（平台）、alias-template 身份（语言）、浮点 `%=` 拒绝形态（语言），1.0.5 全部保留 B 并补了 `AliasTemplateIdentityBoundary`/`ModAssignRepBoundary` 与负向用例，未把近似冒充 A。
- **C/D 共 16 行小而清晰**：UDL（C++98 无该语法，14）+ 特性宏/`numeric_limits` 注入（政策，2），后者 1.0.4 已从源码面删除。
- **后续动作**：仅剩契约 #4–#7/#39 类列与分类口径统一（task-8 文档轮），不涉及本模块语义修复。
