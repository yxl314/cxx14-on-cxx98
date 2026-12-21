# 1.1.6 chrono 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | chrono（`include/cxx14/chrono/chrono.hpp` 1292 行、`include/cxx14/chrono/ratio.hpp` 729 行，共 2 个公开头；**本轮两文件均修改**） |
| 参考 | C++14 N4140 [time] 20.11 / [ratio] 20.4；GCC 6.4 `third_party/gcc-6.4/include/c++/6/chrono`、`ratio`（**唯一统一基准**，逐行对照）；宿主 libstdc++ 15 `/usr/include/c++/15/{chrono,ratio}` 仅用于标准强制且各实现必须一致的可观察语义（返回类型、`is_same`、`noexcept` 规格、定义良好运行期语义）补充对照；实现定义项（`is_steady`、`high_resolution_clock` 别名、时钟表示）以 GCC 6.4 为准，不把宿主 std 当基准 |
| 结论 | **P0 = 1 类（2 个公开头同源）**：宏窗口 `#define constexpr` 在全部语言模式静默清空 `constexpr`，C++14 模式公开 API 无法常量求值 → 已修复（自指宏 + `CXX14_DETAIL_CONSTEXPR` 恢复 GCC 6.4 常量表达式能力）；P1-B 无新增修复（沿用 1.1.5 B-1/B-2 等，本轮登记 B3 C++11 档边界）；P2：新增 C++14 对拍 TU、契约计数同步与 §13、本报告 |
| 测试 | 新增 `tests/cxx14/chrono/chrono_cxx14_constexpr_test.cpp`（471 行 / 5 TEST / 109 条可执行 `static_assert`（源文件 111 处含 `:11`/`:355` 注释）/ 49 `EXPECT_*` / 8 个命名空间级 `constexpr` 变量）；`tests/cxx14/chrono/` 合计 4 TU / 18 TEST；unit 12 主 TU + 2 辅助 / 93 TEST、负向 18、integration 2 TU / 6 TEST 未改 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：基线 C++14 探针失败 → 修复后双编译器通过；新 TU 5/5 PASS（双编译器 0 告警）；自有构建 `/home/wpx/桌面/tmp/cxx14-116-worker4`（持久路径，task-148 复跑）chrono 18/18 ctest PASS；C++98/C++11 语法探针 4/4 PASS；负向 18/18 PASS；purity/contract/include/license/layout/platform/api_guard 七项门禁 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`；g++ 15.2.0 / clang++ 22.1.2）；GCC 6.4 源码（`third_party/gcc-6.4/`）为唯一统一基准，未在本机执行；宿主 `::std` 仅用于标准强制且各实现必须一致的可观察语义补充对照，实现定义项（`is_steady`、`high_resolution_clock` 别名、时钟表示等）锁 GCC 6.4、不把宿主 std 当基准；跨平台六机矩阵不在本轮 worker 复测范围，三机待重跑/待验证；本轮结论只基于本机真实执行的命令；证据路径与 `/tmp` 清理说明见 §6 开头。

## 1. 审计口径与范围

- 审计对象：`include/cxx14/chrono/chrono.hpp`（1292 行）与 `include/cxx14/chrono/ratio.hpp`（729 行）；`include/cxx14/chrono/CMakeLists.txt` 为构建清单、无 API，不在属性族审查面。
- 公开面清单（`ratio.hpp`）：`ratio<N,D>`（`num`/`den`/`type`）、`ratio_multiply`/`ratio_divide`/`ratio_add`/`ratio_subtract`、`ratio_equal`/`not_equal`/`less`/`less_equal`/`greater`/`greater_equal`、SI 前缀 alias（`atto`..`exa`）、`intmax_t`/`uintmax_t`/`int64_t`/`uint64_t` 转发；内部辅助 `__static_*`/`__big_*`/`__clz`/`__ratio_*` 不在公开面，但其常量求值能力是公开 `ratio_*` 的必要条件，一并审计。
- 公开面清单（`chrono.hpp`）：`duration`、`duration_cast`、`duration_values`、`treat_as_floating_point`/`__is_duration`/`__is_ratio`、`time_point`、`time_point_cast`、自由算术与比较运算符、`system_clock`/`steady_clock`/`high_resolution_clock`、`common_type` 特化（2..8 元）。
- 判定口径（1.1.6 brief）：
  - **P0**：公开 API 在 C++14 标准中要求或本可 `constexpr`，却被静默去掉 / 常量求值失败；返回类型相对 C++14/GCC 6.4 可观察错误；`auto`/尾置返回推导错误；C++98 模式回归。
  - **P1-B**：C++98 无法表达或标准档位差异（如 C++11 的 constexpr 函数体限制、C++98 无 `constexpr`/`auto`），写清标准要求、本库边界、替代写法与证据。
  - **P2**：测试/契约/文档补充。
- 标准与参考实现事实：
  - **GCC 6.4 `chrono`**：`constexpr` 出现在 `__duration_cast_impl::__cast` 及 3 个特化（`chrono:129-190`）、`duration_cast`（`:192`）、`duration_values::zero/max/min`（`:216-225`）、`duration()` 默认构造 `= default`（`:252`）、显式 rep 构造（`:260` 附近）、转换构造、`count()`（`:277`）、一元 `+`/`-`、`zero/min/max`（`:361-370`）、自由 `+ - * / %` 与比较、`time_point` 默认构造（`:553`）/`explicit time_point(const duration&)`/转换构造、`time_since_epoch()`（`:569`）、`min/max`（`:589-594`）、`time_point_cast`（`:602`）、自由 `+ -`（`:620-653`）与比较（`:659-...`）、`is_steady`（`:728`、`:763`）、`high_resolution_clock` 别名（`:777` `using high_resolution_clock = system_clock;`）。**非** constexpr：`/`、`++/--/+=/-=/ *=/ /=/%=` 等修改器、`operator%=`、`now()/to_time_t/from_time_t`。
  - **GCC 6.4 `ratio`**：**无 constexpr 函数**；constexpr 只用于静态数据成员——`ratio::num/den`（`:270-283`）、`__ratio_multiply`/`__ratio_divide`/`__ratio_add`/`__ratio_subtract` 的 `num/den`（`:301-309`、`:324-332`、`:477-485`、`:498-506`）、`__big_add/__big_sub/__big_mul/__big_div_impl/__big_div` 的 `static constexpr` 成员（`:122-230` 附近）、`__clz` 的 `__shift`（`:218` 起）。
  - **C++14 规则**：类模板的 constexpr 成员函数特化若其类型不是字面类型，仍允许实例化（仅不能用于常量表达式），GCC 6.4 即以此方式给 `duration() = default` 标 `constexpr`（[dcl.constexpr]/6）。`ratio` 的 `num/den` 在 C++14 下为带类内初始化的 `static constexpr` 数据成员，类外定义不带初始化式（[dcl.constexpr]/1、[class.static.data]）。
  - **本库 1.1.5 既有契约**：`duration()` 为用户提供零初始化构造 `: __r()`（B-1 边界：`is_nothrow_default_constructible<seconds>` 为 false、`noexcept(seconds())` 为 false）；`duration` 拷贝/移动/析构保持隐式（B-2）；`duration_values`/`duration::zero/min/max`/`time_point::min/max` **不标 `noexcept`**（1.1.5 与 GCC 6.4/N4140 对齐的契约选择）；`is_steady` 由模板基类 `__clock_steady_flag<_IsSteady>` 提供以修正 ODR（1.1.5 交付）。本轮不改变上述契约。
  - `auto`/`decltype`/尾置返回：两公开头均 **0 处**（`grep -cE "\bauto\b"` 均为 0；`decltype`/`->` 为 0 处）；公开返回类型均为显式书写。
- 审计方法：① 逐接口对照 GCC 6.4/N4140 的 constexpr/返回类型/异常规范；② 修复前基线探针（真实失败）→ 修复后同探针（真实通过）；③ 新增 C++14 对拍 TU，以 `static_assert`/`constexpr` 变量/`decltype`/`is_same` 锁定；④ 独立 CMake 构建目录只构建/运行 chrono 相关 18 个目标；⑤ 负向用例与七项仓库门禁复核；⑥ 复核 `git diff` 仅含预期改动。

## 2. 规范清单与 API 矩阵

行号为当前（修复后）文件行号；"GCC 6.4" 列为 `third_party/gcc-6.4/include/c++/6/` 中位置；`CXX14_DETAIL_CONSTEXPR` 在 C++14+ 展开为 `constexpr`、C++98/C++11 为空（`include/cxx14/detail/platform/compiler/constexpr_spec.hpp:19-24`）。

### 2.1 `duration` / 转换 / 数值（`chrono.hpp`）

| 接口（契约行） | GCC 6.4 形式 | 当前实现行 | constexpr 适用性 | 返回类型 / auto | 结论 |
|---|---|---|---|---|---|
| `__duration_cast_impl::__cast` 4 特化（A19 内部实现） | `static constexpr _ToDur __cast(...)`（`chrono:129-190`） | `:274-331`（`:277,291,303,316`） | 是：纯乘除/截断 | 返回 `_ToDur`，无 auto | 一致 |
| `duration_cast<_ToDur>`（A19） | `constexpr enable_if<__is_duration<...>, _ToDur>::type`（`:192`） | `:335-352`（`:337`） | 是 | `enable_if` 结果类型；非 duration 参数无重载（C 类负向不变） | 一致 |
| `__rep_lowest::get`（内部） | `static constexpr _Rep min()`（`:224-225`） | `:359-372`（`:362,370`） | 是：整型 `numeric_limits::min()`；浮点 `-max()` | `_Rep` | 一致 |
| `duration_values::zero/max/min`（A17） | `static constexpr _Rep`（`:216-225`） | `:377-390`（`:379,383,387`） | 是：`_Rep(0)` / `(numeric_limits::max)()` / `__rep_lowest`；浮点 `min` = `-max()`（`lowest()`） | `_Rep`；**无 `noexcept`**（1.1.5 B-1 契约，测试断言 false） | 一致 |
| `duration()` 默认构造（A11） | `constexpr duration() = default`（`:252`） | `:421-422` `CXX14_DETAIL_CONSTEXPR duration() : __r() { }` | 是：零初始化推出 `__r()==0`，常量求值确定 | 无返回；B-1/B-2 形态不变 | 一致（B-1 边界：非 nothrow、非 trivial 形态由 1.1.5 锁定） |
| `explicit duration(const _Rep2&)`（A12） | `constexpr explicit duration(const _Rep2&)`（`:260` 附近） | `:426-430` | 是（rep 为字面类型且转换 constexpr 时） | 无返回；SFINAE 条件不变 | 一致 |
| 转换构造 `duration(const duration<_Rep2,_Period2>&)`（A13） | `constexpr`（`:268` 附近） | `:435-438` | 是 | 无返回；`is_convertible`/`__duration_dur_convert_ok` 约束不变 | 一致 |
| `count()`（A14） | `constexpr rep count() const`（`:277`） | `:444-446` | 是 | `rep`（`const` 成员） | 一致 |
| 一元 `+`/`-`（A15） | `constexpr duration operator@() const` | `:449-456` | 是 | `duration`（`const`） | 一致 |
| `++/--/+=/-=/ *=/ /=/%=`（A15） | 非 constexpr | `:459-510` | 否（GCC 6.4 亦非 constexpr） | 引用/值形态不变 | 一致（不标 constexpr） |
| `duration::zero/min/max`（A16） | `static constexpr duration`（`:361-370`） | `:527-537` | 是 | `duration`；无 noexcept（1.1.5 契约） | 一致 |
| 自由 `+`/`-`（A21） | `constexpr`（`:380-...`） | `:545-574` | 是 | `common_type<...>::type`，返回 duration | 一致 |
| `rep * duration` / `duration * rep`（A22） | `constexpr` | `:582-600` | 是 | `duration<_Rep1,_Period>`（公共 rep） | 一致 |
| `duration / rep`、`duration / duration`（A23） | `constexpr` | `:601-625` | 是 | 前者 `duration<common rep, period>`；后者 `common rep` | 一致 |
| `duration % rep`、`duration % duration`（A24） | `constexpr` | `:626-646` | 是 | 前者 `duration<common rep, period>`；后者 `common_type<...>::type`（duration）；浮点 rep 硬错误 B #51 不变 | 一致 |
| 比较 `== != < <= > >=`（A25） | `constexpr bool` | `:652-703` | 是 | `bool` | 一致 |

### 2.2 `time_point`（`chrono.hpp`）

| 接口（契约行） | GCC 6.4 形式 | 当前实现行 | constexpr 适用性 | 返回类型 / auto | 结论 |
|---|---|---|---|---|---|
| `time_point()` 默认构造（A27） | `constexpr time_point() : __d(duration::zero())`（`:553`） | `:724-726` | 是：`__d(duration::zero())` | 无返回 | 一致（默认值 0，B-1 边界） |
| `explicit time_point(const duration&)` | `constexpr explicit`（`:558` 附近） | `:728-730` | 是 | 无返回 | 一致 |
| 转换构造 `time_point(const time_point<clock,_Dur2>&)` | `constexpr`，`is_convertible` 限制 | `:733-738` | 是 | 无返回 | 一致 |
| `time_since_epoch()`（A29） | `constexpr duration time_since_epoch() const`（`:569`） | `:740-742` | 是 | `duration` | 一致 |
| `time_point::min/max`（A31） | `static constexpr time_point`（`:589-594`） | `:761-768` | 是 | `time_point`；无 noexcept（1.1.5 契约） | 一致 |
| `time_point_cast<_ToDur>`（A32） | `constexpr enable_if<__is_duration<...>, time_point<_Clock,_ToDur>>::type`（`:602`） | `:772-779` | 是 | `enable_if` 结果类型 | 一致 |
| 自由 `tp + dur`、`dur + tp`、`tp - dur`、`tp - tp` | `constexpr`（`:620-653`） | `:782-830` | 是 | 前三个 `time_point<_Clock, common duration>`；`tp - tp` 为 `common duration` | 一致 |
| `tp` 比较 6 个（A34） | `constexpr bool` | `:832-865` | 是 | `bool` | 一致 |

### 2.3 时钟与常量（`chrono.hpp`）

| 接口（契约行） | GCC 6.4 形式 | 当前实现行 | constexpr 适用性 | 结论 |
|---|---|---|---|---|
| `system_clock::is_steady` / `steady_clock::is_steady`（A35/A36/A38） | `static constexpr bool is_steady`（`:728`、`:763`） | `:882`（`template<bool _IsSteady> struct __clock_steady_flag { static const CXX14_DETAIL_CONSTEXPR bool is_steady = _IsSteady; };`）；类外定义 `:886` | 是：常量表达式 + 可取址（`const bool*`）；模板基类方案保持 1.1.5 ODR 修正；测试锁 GCC 6.4 常量（system=false、steady=true，`chrono:728/763`） | 一致 |
| `system_clock::now()` / `to_time_t` / `from_time_t`、`steady_clock::now()` | 非 constexpr，`noexcept` | `:909-925`、`:950`、`:979-996` | 否（GCC 6.4 亦非 constexpr；需运行时时钟/`time_t` 转换） | 一致（1.1.5 noexcept 契约不变） |
| `high_resolution_clock` | `using high_resolution_clock = system_clock;`（`:777`） | `:962` | 沿用 alias；实现定义项以 GCC 6.4 为唯一基准（本库同为 system_clock 别名，测试以 `std::is_same` 锁定），不拿宿主 std 的别名选择当基准 | 一致 |

### 2.4 `ratio`（`ratio.hpp`）

| 接口（契约行） | GCC 6.4 形式 | 当前实现行 | constexpr 适用性 | 结论 |
|---|---|---|---|---|
| `ratio<N,D>::num/den`（A1/A2） | `static constexpr intmax_t`（`ratio:270-273`），类外 `constexpr intmax_t ...::num/den;`（`:280-283`） | `:404-408`；类外 `:421-424` | 是：常量表达式可用；类外定义为 `const CXX14_DETAIL_CONSTEXPR intmax_t ...;`（C++14 下即 constexpr，不带初始化式） | 一致（1.1.5 ODR 回归面保持） |
| `ratio_multiply` / `ratio_divide`（`__ratio_*`） | `num/den` `static constexpr` + 类外定义（`:301-309`、`:324-332`） | `:442-450`、`:468-476` | 是（修复前 `#define constexpr const` → 仅 `static const`，仍可用作常量表达式但非 constexpr 声明） | 一致 |
| `ratio_add` / `ratio_subtract`（`__ratio_*`） | `num/den` `static constexpr`（`:477-506`） | `:575-647`、`:652-676` 附近 | 是 | 一致 |
| `ratio_equal/not_equal/less/less_equal/greater/greater_equal` | `integral_constant<bool, ...>` 派生，无 constexpr 函数 | `:486-547` 附近 | `value` 经 `cxx14::integral_constant` 为常量表达式（C++14 下 `CXX14_TT_CXX11_CONSTEXPR`） | 一致 |
| 内部 `__big_add/__big_sub/__big_mul/__big_div_impl/__big_div`、`__clz` 的 `__shift` | `static constexpr`（`ratio:122-230`） | `:216-362`（`__shift` `:347`） | 是：`static const CXX14_DETAIL_CONSTEXPR` | 一致 |
| 内部 `__ratio_max`/`__ratio_umax`/`__ratio_min`、`__safe_multiply::__c/...`、`__ratio_multiply::__gcd*` | GCC 6.4 无 `__ratio_*` 三常量；其余为 `static const` | `:94-96`、`:179-197` 等 | 否（保持 `static const`；整型常量表达式仍可用，非公开 API） | 一致（不误标） |

补充核对：

- `ratio` 无 constexpr 函数，故无"函数 constexpr"改动；其常量求值能力由静态成员恢复。`__ratio_max` 等是 cxx14 为 C++98 范围检查自设的 `static const intmax_t`，GCC 6.4 无对应符号，不属于公开面。
- `duration`/`time_point` 的 `common_type` 特化（`chrono.hpp:1030-1279`，2..8 元）本轮未改；新 TU 以 `decltype`/`is_same` 对拍常用表达式返回类型，既有 `unit/chrono/common_type_test.cpp` 覆盖 2..8 元形状。
- 公开头无 `auto`/`decltype`/尾置返回；`duration_cast`/`time_point_cast` 的返回类型经 `enable_if` 保持显式，未引入代理类型或引用/const 偏差。

## 3. P0 判定与修复

### 3.1 现象（修复前，真实失败）

`chrono.hpp:84-95`（fix 前行号）与 `ratio.hpp:85-89`（fix 前行号）各有一个 `push_macro("constexpr")` 窗口：

- `chrono.hpp`：`#define constexpr`（空）→ 窗口中所有 `constexpr` 被预处理为空；`ratio.hpp`：`#define constexpr const` → 窗口中的 `constexpr` 被映射成 `const`。
- 结果：GUI/GCC 6.4 原文中所有 `constexpr` 语义在**所有语言模式**被剥离；C++14 模式下公开 API 全部无法用于常量表达式。
- 基线探针（`/tmp/w4_probe_constexpr.cpp`，独立于库头；以 `/tmp/w4_before/include` 的修复前头副本 + `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）真实输出：**105 条 error，rc=1**，其中 48 条 `call to non-‘constexpr’ function`、13 条 `... is not literal`。代表性原始错误：
  - `error: call to non-‘constexpr’ function ‘static _Rep cxx14::chrono::duration_values<_Rep>::zero() [with _Rep = long int]’`
  - `error: the type ‘const cxx14::chrono::seconds’ {aka ‘const cxx14::chrono::duration<long int>’} of ‘constexpr’ variable ‘z’ is not literal`
  - 48 条 `call to non-‘constexpr’ function` 覆盖 `duration_values::zero/max/min`、`duration` 构造/`count`、`duration_cast`、duration/time_point 全部自由比较与算术、`time_point` 构造/`time_since_epoch`/`time_point_cast` 等；`ratio` 的 `num/den` 因被映射为 `const` 仍可作整型常量表达式，但声明非 constexpr（`ratio.hpp` 窗口是 `const` 而非空，故未产生 "not literal" 报错）。

### 3.2 根因

1.1.5 为兼容用户自定义 `constexpr`/`noexcept` 宏并保留 GCC 6.4 原文，采用了"窗口内 `#define constexpr`（空）/`#define constexpr const`"的做法；该做法把所有语言模式下的 constexpr 一并剥离，未区分"原文关键字在 C++14 可用"与"C++14 需要 `constexpr` 属性"。

### 3.3 修法

- `chrono.hpp:98-104`、`ratio.hpp:88-91`：窗口内 `constexpr` 改为自指映射 `#define constexpr constexpr`（仍 `push_macro`/`#undef`/自指/`pop_macro`，用户 TU 的 `constexpr`/`noexcept` 宏状态在 include 前后不变；C++14 下 `CXX14_DETAIL_CONSTEXPR` 展开出的 `constexpr` 是关键字而非空串，不会被用户宏劫持）。
- 公开面恢复 GCC 6.4 的 `constexpr` 标注并统一改用平台宏 `CXX14_DETAIL_CONSTEXPR`（`constexpr_spec.hpp`；业务头无 `#if __cplusplus` / `_MSVC_LANG` 分支）：
  - `chrono.hpp`：`__duration_cast_impl::__cast` ×4、`__rep_lowest::get` ×2、`duration_values::zero/max/min`、`duration()`/显式 rep 构造/转换构造、`count()`、一元 `+`/`-`、`zero/min/max`、自由 duration 算术 8 个与比较 6 个、`time_point` 默认/显式/转换构造、`time_since_epoch()`、`min/max`、`__clock_steady_flag::is_steady` 声明与类外定义、`time_point_cast`、自由 tp 算术 4 个与比较 6 个。
  - `ratio.hpp`：`ratio::num/den` 及类外定义、`__ratio_multiply`/`__ratio_divide`/`__ratio_add`/`__ratio_subtract` 的 `num/den` 及类外定义、`__big_add/__big_sub/__big_mul/__big_div_impl/__big_div` 的 `static constexpr` 成员、`__clz` 链路 `__shift`→`__rem` 等 `static constexpr` 成员；类外定义用 `const CXX14_DETAIL_CONSTEXPR intmax_t ...;` 形式（C++14 规则允许 constexpr 静态数据成员类外定义不带初始化式）。
- **故意不标 constexpr**（与 GCC 6.4 一致，不越界）：`duration` 的 `++/--/+=/-=/ *=/ /=/%=`、`operator%=`、`time_point` 的 `+=/-=`、时钟 `now()/to_time_t/from_time_t`、`__ratio_max` 等内部仅需整型常量表达式的 `static const`。
- **noexcept 不变**：未新增任何 `noexcept`；`duration()`、`duration_values`、`duration::zero/min/max`、`time_point::min/max` 的异常规范沿用 1.1.5 契约（`noexcept(seconds())`、`is_nothrow_default_constructible` 测试继续断言 false）；`is_trivial<system_clock>`、`is_standard_layout` 等 trait 测试不变。
- **非字面 rep / 显式特殊化的合法性**：`duration() : __r()` 标 constexpr 后，`duration<std::string>` 等非字面 rep 实例化仍合法（C++14 允许类模板 constexpr 成员函数特化不满足常量求值条件）；库既有 `unit/chrono/special_members_test.cpp` 中 throwing-dtor rep 与非常量构造 rep 用例全部通过（§5）。非字面 rep 的 `duration` 不作为常量表达式使用，不承诺常量求值——这是语言规则而非本库 B 边界。
- 为什么不是 `#if __cplusplus` 分支或裸 `constexpr`：brief 明确业务头禁止新增标准版本分支，统一走平台宏；为什么 `ratio.hpp` 原为 `#define constexpr const` 也要改：C++14 下 `static const CXX14_DETAIL_CONSTEXPR` 若映射为 `const` 仍只是 `static const`（非 constexpr 声明），且与自指方案不一致。

### 3.4 修复前后可观察差异（代表项）

| 表达式（C++14 模式） | 修复前 | 修复后 |
|---|---|---|
| `constexpr ch::seconds z(3); static_assert(z.count() == 3, "");` | 编译错误：`seconds` 不是字面类型 / `count()` 非 constexpr | 通过 |
| `static_assert(ch::duration_values<cxx14::int64_t>::zero() == 0, "");` | 编译错误：`call to non-constexpr function` | 通过 |
| `static_assert(ch::duration_cast<ch::milliseconds>(ch::seconds(1)).count() == 1000, "");` | 编译错误（`duration_cast` 非 constexpr） | 通过 |
| `static_assert(ch::seconds(1) + ch::milliseconds(500) == ch::milliseconds(1500), "");` | 编译错误（构造/算术/比较非 constexpr） | 通过 |
| `static_assert(ch::time_point_cast<ch::milliseconds>(tp).time_since_epoch().count() == 3000, "");` | 编译错误 | 通过 |
| `static_assert(ch::steady_clock::is_steady, ""); const bool* p = &ch::steady_clock::is_steady;` | `is_steady` 非 constexpr | 通过（且可取址 ODR 使用） |
| `static_assert(cxx14::ratio<7, -21>::num == -1, "");` | `num` 仅 `static const`（非 constexpr 声明；值常量可用） | 通过（真正 constexpr 静态成员） |
| `constexpr auto`/`decltype` 返回类型对拍（17 条） | 类型本身不变，但表达式不可常量求值 | 全部通过且与 GCC 6.4/N4140 一致（返回类型属标准强制可观察语义，宿主 `::std::chrono` 仅作补充对照） |

修复后探针：`g++`、`clang++` 均 `rc=0`（无输出，全部 static_assert 编译期通过，程序运行 exit 0）。

## 4. P1-B 登记

| 编号 | 形态 | 标准要求 | 本库处置 / 边界 | 替代写法 | 证据 |
|---|---|---|---|---|---|
| B-1（沿用 1.1.5） | `duration` 默认构造的异常规范/构造形态 | C++14 [time.duration.cons] 未要求默认构造 `noexcept`；GCC 6.4 `duration() = default`（隐式 noexcept 取决于 rep） | 本库 `duration() : __r()` 零初始化（行为确定、B-2 隐式 move 形态不变）；`noexcept(seconds())` 为 false，`is_nothrow_default_constructible<seconds>` 为 false，1.1.5 起为契约选择，本轮不改为 `=default`、不加 `noexcept` | 需要 nothrow 默认构造时用 `duration(rep(0))`（本库显式 rep 构造同样不标 noexcept，按契约） | `chrono_cxx14_noexcept_parity_test.cpp`（B11）；`unit/chrono/special_members_test.cpp`；本轮新增 `constexpr` 变量 `kEpoch`/`kZero` 证明零值可常量求值 |
| B-2（沿用 1.1.5） | `duration` 隐式 move/copy 形态 | C++14 要求隐式移动；C++98 无移动语义、无法写 `=default` 语法 | 保持 C++98 可解析的隐式成员；C++14 下语义等价（1.1.5 已锁定） | — | `tests/cxx14/chrono/` traits/noexcept 用例；本轮未改 |
| B3（本轮新增登记） | C++11 档 constexpr 能力 | C++14 才有宽松 constexpr（多语句/循环/变量）；C++11 constexpr 函数体仅允许 return 表达式，且平台宏设计不承诺 C++11 常量表达式 | `CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 为空（`constexpr_spec.hpp:19-24`）：C++98/C++11 档 chrono/ratio 保证语法可解析与运行期语义一致，**不承诺** `constexpr` 常量求值；1.1.6 对拍基线为 C++14 标准模式（本库 C++98 语法面 + 源文件级 C++14 测试） | C++11 用户若需编译期 duration/ratio 常量，可用 `static const` 整型常量（`ratio::num/den` 在 C++98/11 为 `static const` 整型，仍可作整型常量表达式）或升级到 C++14 模式；函数常量求值需 C++14 | `ratio.hpp:88-96`、`constexpr_spec.hpp:19-24`；C++98/C++11 语法探针 4/4（§6） |
| B #51（沿用，1.1.5） | `duration::operator%=(rep)` 浮点 rep 硬错误 | DR 934：SFINAE 无此重载（软失败） | 延续普通成员、调用时函数体实例化错误（硬错误）；本轮改 constexpr 未改变此点 | 用 `duration_cast` 或整数 rep | `tests/negative/chrono/neg_duration_mod_float_rep.cpp`（18/18 仍 PASS） |

- 说明：B-1/B-2 的完整登记与证据见 `docs/验证/1.1.5/chrono.md` §6；本轮仅确认 1.1.6 修改（加 constexpr）未破坏它们。B3 属"标准档位/平台宏设计"边界，非新缺陷。
- 标准未规定 / 契约选择（`duration_values`/`duration::zero/min/max`/`time_point::min/max` 不标 noexcept；`duration` 默认构造零初始化与不标 noexcept；`is_steady` 模板基类 ODR 方案；`common_type` 2..8 元上限与硬错误行为）**沿用 1.1.5 §6**，本轮无新增。

## 5. P2 与测试整改

- **P2-1 新增 C++14 属性族对拍 TU**：`tests/cxx14/chrono/chrono_cxx14_constexpr_test.cpp`（471 行；GLOB 自动注册，未改 `tests/CMakeLists.txt`；标签 `cxx14_public;cxx14_module_chrono;cxx14_std14`）。只 include 公开头 `<cxx14/chrono/chrono.hpp>`、`<cxx14/type_traits/type_traits.hpp>`、`<gtest/gtest.h>` 与标准 oracle（`<chrono>`/`<cstdint>`/`<limits>`/`<type_traits>`）；无 `#if/#ifdef`、无 `tests/support`/`CXX14_TEST_*`/`GTEST_SKIP`/`using namespace`。
  - 结构：5 个 `TEST(ChronoConstexpr, ...)` 位于 `:368`、`:389`、`:413`、`:431`、`:446`；109 条可执行 `static_assert`（源文件 111 处含 `:11`/`:355` 注释）+ 49 条 `EXPECT_*` + 8 个命名空间级 `constexpr` 变量（`:356-363`）：
    1. `DurationConstantEvaluationMatchesStd`（`:368-387`）：运行期比对 `kZero/kMin/kMax/kMixed`、`duration_values`、负值截断 `duration_cast`，与 `::std::chrono` 同表达式对拍。
    2. `TimePointConstantEvaluationMatchesStd`（`:389-411`）：`kEpoch/kThree/kFive`、`time_point_cast`、min/max 与 std 对拍，默认构造零值。
    3. `RatioConstantEvaluationMatchesStd`（`:413-429`）：`ratio`/`ratio_add/multiply/divide`、`ratio<INT64_MAX,1>` 边界与 std 对拍。
    4. `ClockIsSteadyConstexprAndOdrUsable`（`:431-444`）：`kSteadyFlag` 常量求值；`&steady_clock::is_steady`/`&system_clock::is_steady` 取址（`const bool*`）与非 ODR 读取一致。
    5. `ReturnTypesMatchStd`（`:446-471`）：`decltype`+`is_same` 与 std 表达式返回类型同构；截断/跨周期比较运行期对拍；默认构造/极值运行期可用。
  - 编译期断言分组（`static_assert`，实测 109 条）：ratio 归一化/四则/比较/极值（`:40-114`，25 条）；`duration_values`（`:119-139`，9 条）；duration 构造/观察/一元/二元算术/混合周期/比较/`duration_cast`（`:146-181` + `:185-208`，25+10 条，含负值向零截断与浮点 rep 缩放）；time_point 构造/算术/比较/转换/`time_point_cast`/默认构造（`:220-275`，19 条）；时钟 `is_steady` 锁 GCC 6.4 常量（`:284-290`，4 条：`system_clock::is_steady == false`、`steady_clock::is_steady == true`、`high_resolution_clock::is_steady == false`，以及 `std::is_same<high_resolution_clock, system_clock>` 锁定别名契约——实现定义项以 GCC 6.4 `chrono:728/763/777` 为唯一基准，宿主 std 的别名选择或 `is_steady` 实现不作基准，运行期亦不与宿主 std 比对）；返回类型（`:297-347`，17 条，与 GCC 6.4/N4140 一致；返回类型属标准强制可观察语义，宿主 std 仅补充对照）。
  - 测试侧修正登记（不弱化断言）：首次编译 gtest 宏 `EXPECT_EQ/EXPECT_TRUE` 把模板实参中逗号当作宏参数分隔（如 `EXPECT_EQ(ch::duration_values<cxx14::int64_t>::zero(), 0)` 报 `macro "EXPECT_EQ" passed 3 arguments`），已将含模板逗号的实参加括号包裹；混合周期加法比较改为 `.count()` 值比较以匹配整数类型。断言强度不变。
- **P2-2 契约同步（已在本模块契约文件内完成）**：`docs/test-contract/chrono.md` 头部"公开头文件"行（**HEAD 契约文本记 `chrono.hpp` 1251 行 / `ratio.hpp` 723 行 / 合计 1974 行，该文本本身已滞后于 HEAD 实测 1276/726/2002 行；本轮按实测更新为 1292/729/2021 行**）、"测试目录"行（unit 8 主 TU/53 TEST→12 主 TU+2 辅助/93 TEST；新增 `tests/cxx14/chrono/` 4 TU/18 TEST；负向 19→18；integration 2 TU/6 TEST）、"完成状态"行同步为 1.1.6 交付（HEAD 头部误记"契约 56 行（A40/B6/C9/D1）"，§1 实际始终为 55 行 A40/B5/C9/D1，本轮已按实测校正为 55 行）；row #2、#41 的边界说明同步为 `static const CXX14_DETAIL_CONSTEXPR`/自指宏机制（语义不变）；文末新增 **§13 1.1.6 constexpr/auto/返回类型审查**。`check_contract_refs.py --module chrono` 保持 PASS（A/B 行 45、契约标记 88 个/11 文件；task-148 复跑一致）。
- **P2-3 负向用例**：按 brief 1.1.6 原则上不改负向用例；`tests/negative/chrono/` 18 条未改，重跑 18/18 PASS（加 constexpr 不改变任何拒绝/接受集合；若 constexpr 标注误放宽会导致负向中"有损隐式转换"等被 SFINAE 行为变化，实际未发生）。
- **P2-4 契约/报告文档债**：1.1.5 报告指出的"契约 §3.1 TU 名单/计数历史遗留"已在本轮 P2-2 修正；剩余：`docs/1.1.6计划书.md` 等根文档由 lead 维护，本轮不改。新增测试目标经 GLOB 自动注册（独立构建中已出现并运行），无需修改共享 `tests/CMakeLists.txt`。
- **P2-5 本报告**：`docs/验证/1.1.6/chrono.md`。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS` x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；`Python 3.14.4`。独立路径：原直接编译/探针目录 `/tmp/w4_build/`、原自有 CMake 构建 `/tmp/cxx14-116-worker4/`（均位于 `/tmp` tmpfs），未触碰共享 `build-1.1.6`，未与其它 worker 并发跑全量构建。
- **证据路径说明（task-148 收尾）**：约 15:00 本机 `/tmp`（tmpfs）被清理，原 `/tmp/w4_*` 探针/基线头副本与 `/tmp/w4_build/`、`/tmp/cxx14-116-worker4/` 已不在。§6 第 1–4 项的 `/tmp/...` 命令为清理前真实执行记录（原样保留为历史命令，探针文件与 `w4_build` 产物未重建）；§6 第 5 项的构建/ctest 已在持久目录 `/home/wpx/桌面/tmp/cxx14-116-worker4` 重新配置、构建并复跑，结论一致（见第 5 项及 §8）。

1. **基线探针（修复前，真实失败）**：
   `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -I/tmp/w4_before/include -Iinclude -fsyntax-only /tmp/w4_probe_constexpr.cpp` → **rc=1，105 条 error**（48 条 `call to non-‘constexpr’ function`、13 条 `is not literal`；含 `duration_values::zero/max/min`、`seconds`/`time_point` 非字面、`duration_cast`、比较/算术等；引用见 §3.1）。
2. **修复后探针（同文件、同旗标，双编译器）**：
   - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude /tmp/w4_probe_constexpr.cpp -o /tmp/w4_probe_constexpr_gcc` → 编译 rc=0，运行 → **exit 0**；
   - `clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude /tmp/w4_probe_constexpr.cpp -o /tmp/w4_probe_constexpr_clang` → 编译 rc=0，运行 → **exit 0**。
3. **头文件 C++98/C++11 语法探针**：`/tmp/w4_probe_include.cpp`（含两公开头；C++98/11 档 `CXX14_DETAIL_CONSTEXPR` 为空）以 `-std=c++98`、`-std=c++11` 分别加 `-O0 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only` 对 g++/clang++ → **4/4 PASS**（g++/clang++ c++98 OK、c++11 OK）。
4. **新 TU 直接编译/链接/运行**：
   - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include -Ithird_party/googletest -c tests/cxx14/chrono/chrono_cxx14_constexpr_test.cpp -o /tmp/w4_build/chrono_cxx14_constexpr_test.o` → rc=0（0 告警）；链接 `/tmp/w4_build/gtest-all.o`、`gtest_main.o` → 运行 `/tmp/w4_build/chrono_cxx14_constexpr_test` → **`[  PASSED  ] 5 tests.`**（`5 tests from 1 test case ran`，exit 0）。
   - `clang++` 同旗标：编译 rc=0、链接 rc=0 → 运行 `/tmp/w4_build/chrono_cxx14_constexpr_test_clang_bin` → **`[  PASSED  ] 5 tests.`**（exit 0）。
5. **自建 CMake 构建与 chrono 全量测试**：
   - `cmake -S . -B /home/wpx/桌面/tmp/cxx14-116-worker4 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON` → **rc=0**（task-110 时注册 C++14 模式 59 TU、单元 269 TU、集成 17 TU、回归 41 TU；task-148 复跑时随其它模块新增 TU 为 C++14 模式 76 TU，其余计数不变；`cxx14 版本 1.1.5`）。
   - `ninja -j1 <chrono 18 个 + bitset 16 个目标>`（由 `ctest -N` 枚举；task-148 复跑）→ **rc=0，70 步构建成功**（含 gtest 对象与 18 个 chrono + 16 个 bitset 测试可执行文件；task-110 当时 chrono 18 目标为 30 步）。
   - `ctest -R "cxx14_test_[a-z0-9_]*chrono[a-z0-9_]*" -j1` → **`100% tests passed, 0 tests failed out of 18`**（task-148 复跑同：18/18 PASS；`ctest -L cxx14_module_chrono` 只选中其中 16 个 unit+cxx14，2 个 integration 标签为 `cxx14_integration`/`cxx14_timing`）：
     - unit 12 个（93 TEST）：`clock`、`common_type`、`const`、`conversions`、`duration_cast`、`duration`、`noexcept_throw`、`ratio`、`ref`、`special_members`、`time_point`、`user_macro`；
     - integration 2 个（6 TEST）：`chrono_thread_test`、`xintegration_chrono_atomic_test`；
     - cxx14 4 个（18 TEST）：`chrono_cxx14_noexcept_parity_test`（6）、`chrono_cxx14_steady_contract_test`（2）、`chrono_cxx14_traits_test`（5）、**新增 `cxx14_test_cxx14_chrono_chrono_cxx14_constexpr_test`**（5，当前 ctest 编号 `#338`；task-110 初次构建时为 `#335`，随其它模块新增 TU 后移；标签 `cxx14_module_chrono;cxx14_public;cxx14_std14`，自动 GLOB 注册成功）。
6. **负向用例（未改，重跑）**：`python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 3 --module chrono --gate` → **18/18 PASS，FAIL 0**（task-148 收尾以 `--jobs 2` 复跑同 PASS，见第 7 项末条）。
7. **仓库门禁（真实执行；门禁值为 task-148 收尾复核值）**：
   - `python3 tools/test_purity.py --repo . --module chrono --gate` → 16 项，**FAIL 0**；
   - `python3 tools/check_contract_refs.py --repo . --module chrono` → 5 项，**FAIL 0**（A/B 行 45、契约标记 88 个/11 文件）；
   - `python3 tools/check_test_includes.py --repo .` → **PASS**（1219 条 cxx14 include、21 个允许头、0 条细粒度/detail include、0 个 detail 测试目录）；
   - `python3 tools/check_license_headers.py --repo .` → `total=935 derived=68 self=867 bad=0`（其它 worker 新增文件使总数上升；本模块新增 TU 头部合规）；
   - `python3 tools/check_layout.py --repo .` → rc=0（775 消费者文件、160 头文件，两级公开面完整）；
   - `python3 tools/platform_guard.py --repo . --gate` → 10 项，**FAIL 0**（仅列既有 `!defined(_WIN32)` 3 文件信息，非本轮引入）；
   - `python3 tools/api_guard.py --repo . --gate` → **PASS**（违规 0、未覆盖平台规则 0、查询错误 0）；
   - `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --module chrono --gate` → 18 项，**PASS，FAIL 0**（task-148 复跑；与第 6 项 `--jobs 3` 为同一测试集）。
8. **变更核对**：`git diff --check` → rc=0；`git diff --stat`：`include/cxx14/chrono/chrono.hpp`（122 行变更）、`include/cxx14/chrono/ratio.hpp`（183 行变更）、`docs/test-contract/chrono.md`（1.1.6 交付 +48/−18，另含 task-148 说明修订）+ §13 新增；新增 `tests/cxx14/chrono/chrono_cxx14_constexpr_test.cpp`、`docs/验证/1.1.6/chrono.md`。逐行复核 diff：仅宏窗口/constexpr 标注/注释/契约文档变化，**无逻辑、签名、异常规范、类布局改动**；无共享平台头/根文档/`tests/CMakeLists.txt` 改动。
- **未执行 / 限制**：未跑全量构建与全量 `ctest`（留给 lead 在 `build-1.1.6` 集成，避免与并发 worker 争用）；未在 GCC 6.4 实机、MSVC、32 位或其它五机运行（三机/六机待重跑/待验证）；未对 C++11 档做 constexpr 对拍（1.1.6 口径以 C++14 标准模式为基线，B3 已登记）；`-O0` 全矩阵/`-O3`/链接器组合未重跑（1.1.5 已覆盖，本轮仅 Debug CMake 与 `-O2` 直接编译）；基线探针仅以修复前头副本 + 单编译器（g++）复现，修复后双编译器通过；原 `/tmp` 探针/直接编译产物已随 tmpfs 清理未重建（见 §6 路径说明；§6 第 5 项构建/ctest 已在持久路径复跑）。

## 7. 跨模块、风险与交接

- **无共享文件改动**：未触碰 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、根文档；未改动其它模块文件。本模块公开头只新增对平台宏 `CXX14_DETAIL_CONSTEXPR` 的使用。
- **集成依赖（重要）**：`chrono.hpp`/`ratio.hpp` 的 C++14 常量表达式依赖 lead 的 1.1.6 平台改动：未跟踪的 `include/cxx14/detail/platform/compiler/constexpr_spec.hpp` 以及 `include/cxx14/detail/platform/compiler/noexcept_spec.hpp:24`、`include/cxx14/detail/platform/platform.hpp:50` 对它的包含；若集成时漏掉这些平台文件，`CXX14_DETAIL_CONSTEXPR` 未定义会导致两公开头（含 C++98 档）解析失败。集成提交必须一并带上平台文件。
- **C++98 兼容**：C++98/C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空；两公开头 C++98 语法（`-fsyntax-only`）双编译器通过；1.1.5 的 `const_test.cpp`/`user_macro_test.cpp` 契约（用户宏快照保持、ODR 取址）继续通过。`CXX14_DETAIL_CONSTEXPR` 仅出现在声明说明符位置，C++98 下展开为空不产生多余 token。
- **合并注意**：
  1. 新 TU 依赖 `tests/CMakeLists.txt` 的 GLOB 自动注册；集成前重新 configure 即可出现 `cxx14_test_cxx14_chrono_chrono_cxx14_constexpr_test` 目标（本 worker 已在独立构建验证注册/构建/运行）；若 lead 固定目标清单，需确认包含该目标。
  2. 新增 TU 对拍返回类型与常量值：`duration_cast` 负值截断、混合周期结果类型等标准强制可观察语义由标准保证、GCC 6.4 为统一基准；`is_steady`、`high_resolution_clock` 别名等实现定义项锁 GCC 6.4 常量（`chrono:728/763/777`：system=false、steady=true、high_resolution=false、alias system_clock），不依赖宿主 std 的实现定义值；`duration_values<double>::min()==lowest()` 按 C++14 标准（`-ffast-math` 非标准档不承诺，测试构建默认不含）。
  3. `is_steady` 在 `__clock_steady_flag` 中由 `static const` 变为 `static const CXX14_DETAIL_CONSTEXPR`：C++14 下为带类内初始化的 constexpr 静态数据成员 + 类外定义；已以 cxx14 steady_contract（取址 ODR、多 TU 链接）与 noexcept_parity（`high_resolution_clock` alias）回归验证，`&steady_clock::is_steady` 类型仍为 `const bool*`。
  4. 用户宏语义：`chrono.hpp:98-104` 与 `ratio.hpp:88-91` 仍 `push_macro` 后恢复；C++14 下自指宏保证用户若在 include 前定义了 `constexpr` 宏（非标准用法）不会被库展开链劫持为错误 token；但用户若在 include 前 `#define constexpr` 为非关键字，C++14 内含 `<chrono>` 标准头本身也不保证可编译，不属契约（沿用 1.1.5 `const_test.cpp` 口径：普通用户宏快照 + 语义）。
- **契约/文档债**：无遗留（本模块契约头部计数、row #2/#41、§13 已同步）。根文档 `docs/1.1.6计划书.md`、总览报告由 lead 处理。
- **1.1.7 线索**：chrono/ratio 的 constexpr 面已闭合到 GCC 6.4 C++14 口径（P0 修复后 0 残留）；遗留仅 B-1/B-2/B3/B#51 与标准未规定项。若 1.1.7 引入 C++17 设施（`floor/ceil/round`、calendar、tzdb 等），按 C++17 constexpr 口径重新审计；若未来平台宏把 C++11 纳入 constexpr 基线，需重新评估 B3 并补 C++11 对拍。

## 8. 整改历史

- 本轮（1.1.6，task-110，worker-4）首次交付：审计 2 个公开头（2021 行）与 GCC 6.4/N4140 逐接口对照；确认并修复 P0=1 类（两处宏窗口静默清空 constexpr）；修复前基线探针 105 条 error → 修复后双编译器 rc=0；新增 C++14 constexpr/返回类型对拍 TU（5 TEST / 109 条可执行 static_assert，源文件 111 处含注释 / 49 EXPECT）；独立 CMake 构建与 chrono 18/18 ctest PASS、负向 18/18 PASS、七项门禁 PASS；契约计数与 §13 同步；上述命令均在本机真实执行。
- 2026-12-21，worker-4（task-148 收尾复核）：修正本报告与契约的 Ubuntu 版本标签（24.04→26.04.1 LTS）、`ctest` 标签口径（`-R chrono` 18 个；`-L cxx14_module_chrono` 仅 16 个）、HEAD 契约旧行数/旧行计数说明、`/tmp` 证据路径说明与当前测试编号；在持久构建 `/home/wpx/桌面/tmp/cxx14-116-worker4` 重新构建 34 目标并复跑 chrono 18/18、bitset 16/16、concurrency 24/24，三模块 purity/contract/negative 及 repo-wide 门禁全 PASS，`git diff --check` rc=0。本轮同时同步 15:34 并发更新后的测试行号（471→474 行；`:354`→`:357`；TEST `:367/:388/:412/:430/:446`→`:370/:391/:415/:433/:449`；`high_resolution_clock` 别名契约断言 `:289-294`），复验 g++/clang++ 严格编译且 g++ ctest 5/5、clang++ 5/5、三模块合计 58/58 PASS。（该行是 15:34 时点的历史记录；当前树实测以 task-160 行为准：471 行 / TEST `:368/:389/:413/:431/:446` / 别名断言 `:284-290`。）
- 2026-12-21，worker-2（task-160 口径同步）：按当前树实测同步本报告计数与行号——测试 471 行 / 5 TEST（`:368/:389/:413/:431/:446`）/ 109 条可执行 `static_assert`（源文件 111 处含 `:11`/`:355` 注释）/ 49 `EXPECT_*` / 8 个 `constexpr` 变量（`:356-363`）；`is_steady` 与 `high_resolution_clock` 别名口径改为 GCC 6.4 唯一基准（`chrono:728/763/777`：system=false、steady=true、high_resolution=false、alias system_clock），宿主 std 仅作标准强制可观察语义补充对照，不再表述为与 std 对拍/同构；三机/六机结果标注待重跑/待验证；未改任何代码/测试。
