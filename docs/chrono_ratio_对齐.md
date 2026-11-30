# chrono / ratio 模块对齐 C++14 报告（cxx14::chrono / cxx14::ratio）

本文记录 `src/include/cxx14/chrono/{chrono.hpp,ratio.hpp}` 按
`docs/STL与并发_缺口盘点.md` **§0 硬性口径**（GCC 6.4 源码按
`__cplusplus == 201402L` 求值取 C++14 分支、逐段拷贝、只做 C++98 词汇替换）
改造的范围、逐段"保留 / 改写 / 跳过"矩阵、C++98 手法、测试覆盖与 el6 双编译器
实测数据。

参考源（只读，`src/third_party/gcc-6.4/include/c++/6/`）：

- `chrono`（890 行，C++14 分支：`#if __cplusplus < 201103L` 的 C++98 回退整体
  跳过，`#if __cplusplus > 201103L` 的 chrono_literals 子分支按任务口径跳过）；
- `ratio`（538 行，C++14 分支；`_GLIBCXX_USE_C99_STDINT_TR1` 在各平台均成立）。

交付物：

| 文件 | 行数 | 说明 |
|---|---|---|
| `src/include/cxx14/chrono/ratio.hpp` | 563 | 细头：`ratio` / `ratio_*` / SI 前缀 |
| `src/include/cxx14/chrono/chrono.hpp` | 963 | 模块聚合头：`duration` / `time_point` / `duration_cast` / `time_point_cast` / clocks |
| `src/tests/chrono_ratio_test.cpp` | 558 | 正向自测（C++98 模式 134 断言；C++14 模式含 std 差分 194 断言） |
| `src/tests/negative/neg_chrono_*.cpp` | 5 个 | 负向用例（ratio 0 分母/除零/加溢出、duration 隐式窄化、rep 为 duration） |
| `src/tools/port_audit_container.py` | MODULES 追加 2 项 | `ratio` / `chrono` 同源度审计入口 |

聚合头/伞头/`check_layout.py` 的注册由 lead 集成：本分支只新增模块文件与审计
映射（验收时临时把 `chrono` 加入 `cxx14.hpp` 与 `check_layout.py` 的 MODULES
跑门禁，提交内容不含这两处临时改动）。

---

## 1. 同源度（严格率，`port_audit_container.py`）

口径与容器模块一致：注释/空行/预处理行剥离后按 token 行与 GCC 参考 token 流
做**整行连续子序列**匹配（严格命中），并给出 4-token 窗口松命中率。

| 模块 | 有效代码行 | 严格命中 | 严格率 | 松命中 | 松命中率 |
|---|---|---|---|---|---|
| `ratio` | 231 | 151 | **65.4%** | 187 | 81.0% |
| `chrono` | 414 | 292 | **70.5%** | 360 | 87.0% |

复现：

```
python3 src/tools/port_audit_container.py --repo .
```

（容器基线参考：deque/tree/vector ≈ 70~76%；`chrono` 处于同一档。`ratio` 的
严格率低于该档的原因是可解释的：①C++98 基础设施行（`static_assert` 模拟模板、
长整型抑制/`system_header`、`__safe_add` 符号分派）约 60 行；②GCC 原文
`__big_div_impl`/`__big_div` 共约 120 行**跳过**（见 §2.1 第 4 条），本模块的
`__ratio_add_impl` 用 `__safe_multiply`+`__safe_add`+gcd 约分替代，属"必须改写"
而非重写实现——类名/成员名/注释/分派结构全部保留。改进前（初版）数据为
ratio 52.5%、chrono 69.6%；通过把 `constexpr` 关键字用空宏/`const` 宏逐字保留、
长整型抑制收敛到 `#pragma GCC system_header` 后达到上表数据。）

---

## 2. `<ratio>`：逐段矩阵（GCC 6.4 `ratio` 行号为锚点，可 grep 复核）

| GCC 6.4 段落（行号锚点） | 处理 | 说明 |
|---|---|---|
| L38 `#if __cplusplus < 201103L` 回退 | 跳过 | C++98 回退分支整体不取（§0 口径） |
| L56-80 `__static_sign` / `__static_abs` / `__static_gcd` | **保留（逐字）** | 基类改为本库 `cxx14::integral_constant`（同名同形） |
| L82-112 `__safe_multiply` | 改写 | 4 处 `static_assert(cond, "overflow in multiplication")` → `typedef typename __ratio_assert_no_overflow<cond>::type`（假特化未定义，实例化报 "invalid use of incomplete type"）；`static const uintmax_t` 逐字保留 |
| L114-118 `__big_less` | 保留（逐字） | |
| L120-127 `__big_add` | 保留 | `static constexpr uintmax_t __lo/__hi` 用 `constexpr→const` 宏逐字保留 |
| L129-138 `__big_sub` | 保留 | 同上；`static_assert(!__big_less...)` → `__ratio_assert_internal` |
| L140-163 `__big_mul` | 保留 | 14 处 `static constexpr` 用宏保留，算法逐字 |
| L165-208 `__big_div_impl` | **跳过** | 依赖 `__builtin_clzll` 出现在常量表达式；C++98 常量表达式不接受函数调用（el6 GCC 4.4.7 / GCC 9.1.1 实测均硬错误，见 §4）。它只服务 `__ratio_add_impl` 的大整数约分 |
| L210-257 `__big_div` | **跳过** | 同上（内部一致性 static_assert + `__builtin_clzll` 移位链） |
| L263-280 `ratio` | 改写 | `static_assert(_Den != 0)` / `static_assert(range)` → `__ratio_assert_denominator_nonzero` / `__ratio_assert_in_range` 断言模板；`num`/`den`/`type` 与注释逐字保留（`constexpr→const` 宏） |
| L282-284 `ratio::num/den` 类外定义 | 跳过 | C++98 `static const` 整型成员作为常量表达式使用无需类外定义 |
| L286-312 `__ratio_multiply` | 保留 | `__gcd1/__gcd2`、`__safe_multiply` 组合逐字 |
| L314 `ratio_multiply`（alias template） | 改写 | C++98 无 alias template → `struct ratio_multiply : __ratio_multiply<_R1,_R2> { };`（`::type`/`::num`/`::den` 语义保持；类型身份与 std 不同，见 §8） |
| L316-336 `__ratio_divide` | 改写 | `static_assert(_R2::num != 0, "division by 0")` → `__ratio_assert_divisor_nonzero`；其余逐字 |
| L338 `ratio_divide`（alias template） | 改写 | 同上一行手法 |
| L340-352 `ratio_equal` / `ratio_not_equal` | 保留（逐字） | |
| L354-363 `__ratio_less_impl_1` | 保留（逐字） | 继续用 `__big_mul`/`__big_less` 做**精确**比较（无溢出风险） |
| L365-406 `__ratio_less_impl` 三个特化 / `ratio_less(≤/>(≥)` | 保留（逐字） | 默认模板实参（类模板）C++98 合法 |
| L409-471 `__ratio_add_impl` 符号分派骨架 | 保留骨架 | 四个分支的模板结构/选择条件/`ratio<-num,den>` 变换逐字保留 |
| L421-443 正数加法分支内部（`__big_mul`/`__big_add`/`__big_div` 约分） | 改写 | 改为 `__safe_multiply` 交叉约分 + `__safe_add` + `gcd(分子,g)` 再约分（数学等价推导见源码注释）；`static_assert(...,"overflow in addition")` → `__ratio_assert_no_overflow`（`__safe_add` 的符号分派 `__safe_add_check` 避免中间溢出）；`__ratio_assert_internal` 保留整除/进位检查 |
| L451-471 非负数减法分支内部 | 改写 | 同上（`__x >= __y` 由特化选择条件保证，差值无溢出） |
| L474-490 `__ratio_add` / `ratio_add` | 保留 + 改写 | `num/den` 逐字；alias template → 同构类模板 |
| L492-511 `__ratio_subtract` / `ratio_subtract` | 保留 + 改写 | 同上 |
| L513-534 SI 前缀 16 个别名 | 保留（逐字） | 1e15/1e18 字面量在 LP64 上是 `long`、LLP64 上是 `long long`；`system_header` 抑制 `-Wlong-long`，无额外宏 |

### 2.1 C++98 词汇替换清单（`<ratio>`）

1. `static_assert(C, "msg")` → `typedef typename __ratio_assert_<语义名><C>::type`；
   负向用例用诊断中的模板名精确匹配（`incomplete type.*__ratio_assert_denominator_nonzero` 等）。
2. `static constexpr` → `static const`（`constexpr` 空/`const` 宏见 §5；**审计同源度
   按源码 token 计，保留 `constexpr` 字样**）。
3. `using ratio_* = typename __ratio_*::type`（alias template）→ 同构类模板（§8 边界）。
4. `__big_div_impl`/`__big_div` 跳过 + `__ratio_add_impl` 内部改用
   `__safe_multiply`/`__safe_add`/gcd 约分（§8 边界：极端中间溢出场景）。
5. `intmax_t`/`uintmax_t`/`int64_t`/`uint64_t`：C++98 无 `<cstdint>`，由本模块在
   `cxx14` 命名空间内提供 `__extension__ typedef long long ...`（LP64/LLP64 同型）。

---

## 3. `<chrono>`：逐段矩阵（GCC 6.4 `chrono` 行号为锚点）

| GCC 6.4 段落（行号锚点） | 处理 | 说明 |
|---|---|---|
| L38-42 `#include <ratio>/<type_traits>/<limits>/<ctime>/<bits/parse_numbers.h>` | 改写 | `<bits/parse_numbers.h>` 是 libstdc++ 内部头（只为 chrono_literals）→ 不引入；其余改 `cxx14/chrono/ratio.hpp` + `cxx14/type_traits/type_traits.hpp` + 标准头 |
| L57-66 `duration`/`time_point` 前向声明 | 保留（逐字，含默认模板实参） | `_Period = ratio<1>`、`_Dur = typename _Clock::duration` |
| L77-115 `__duration_common_type_wrapper` / `__timepoint_common_type_wrapper` + `common_type` 特化 | 改写 | C++98 无 `void_t`/表达式 SFINAE 的 `__success_type` 包装 → `__duration_common_type<_Dur1,_Dur2>` / `__timepoint_common_type<_Clock,_Dur1,_Dur2>`（周期公式逐字：`gcd(num1,num2)` / `(den1/gcd_den)*den2`）；rep 的公共类型用 `__typeof__(A()+B())`（本库 type_traits 已用同一编译器设施） |
| L129-190 `__duration_cast_impl` 主模板 + true,true/true,false/false,true 三个特化 | **保留（逐字）** | `constexpr→宏`，四路分派与整数先乘后除的截断语义逐字 |
| L192-206 `duration_cast` | 保留 | `enable_if` 返回类型逐字；`common_type<__to_rep,_Rep,intmax_t>` → `__cast_common_rep`（= 2 元 `__rep_common_type` 嵌套 `intmax_t`，与 std 的三元公共类型等价） |
| L208-212 `treat_as_floating_point` | 保留（逐字） | 基类 `is_floating_point` 来自本库 type_traits |
| L214-228 `duration_values` | 改写 | `numeric_limits<_Rep>::max()` 逐字；`lowest()`（C++11）→ `__rep_lowest<_Rep>`（浮点取 `-max()`、整型取 `min()`，C++14 `lowest` 等价） |
| L230-238 `__is_ratio` 主/偏特化 | 保留（逐字） | |
| L241-455 `duration` 定义 | 保留 | `rep/period` 与三个 `static_assert`（→ `__chrono_assert_rep_not_duration`/`__chrono_assert_period_is_ratio`/`__chrono_assert_period_positive`）、`count()`、一元/复合算术、`++/--`、`zero/min/max` 全部逐字（`constexpr`/`noexcept` 宏）；差异：①`duration() = default` → 零初始化默认构造（§8）；②两个转换构造的 `enable_if` 默认模板实参（C++11 起才允许函数模板默认实参）→ 追加带默认实参的 `enable_if<...>::type*` 形参（约束表达式与 SFINAE 行为等价）；③`template<typename _Rep2 = rep>` 的 `operator%=` 约束（C++98 函数模板无默认实参）→ 普通成员，浮点 rep 的拒绝从"无此重载"变为函数体实例化错误（§8） |
| L377-524 duration 自由运算符（+/-、*、/、%、六个比较） | 保留 | 函数体逐字；返回类型 `common_type<...>` → `__duration_common_type<...>` / `__rep_common_type<...>`；`__common_rep_type<_Rep1,_Rep2,bool>` 类模板默认实参保留（类模板 C++98 合法） |
| L527-540 duration 别名（nanoseconds…hours） | 保留（逐字） | rep 用模块内 `int64_t` |
| L546-598 `time_point` | 保留 | 构造/观察/算术/`min/max` 逐字；转换构造的 `_Require<is_convertible<_Dur2,_Dur>>`（C++14 void_t）→ 追加 `enable_if<is_convertible<_Dur2,_Dur>::value>::type* = 0` 默认形参 |
| L600-614 `time_point_cast` | 保留 | `enable_if` 返回类型逐字 |
| L616-700 time_point 自由运算符（+/-, 比较） | 保留 | 返回类型 `common_type<...>` → `__duration_common_type` |
| L705-710 `inline namespace _V2` | 跳过 | C++98 无 inline namespace；两个 clock 直接定义在 `cxx14::chrono`（ABI 版本化标注属 libstdc++ 实现细节） |
| L717-751 `system_clock` | 改写 | 类型面/`is_steady = false`/`to_time_t`/`from_time_t` 逐字；`now() noexcept;` 声明保留（定义见下）；`static_assert(duration::min() < duration::zero())` 是 constexpr 函数值比较，C++98 非法 → 用 `__chrono_assert_clock_min_check<is_signed<rep>::value>`（rep=int64_t ⇒ 断言成立） |
| L756-769 `steady_clock` | 保留（逐字） | `is_steady = true`；`now() noexcept;` |
| L777 `using high_resolution_clock = system_clock;` | 改写 | `typedef system_clock high_resolution_clock;` |
| L784-880 `#if __cplusplus > 201103L` chrono_literals（`operator""h/""min/""s/""ms/""us/""ns`） | **跳过** | C++98 无用户定义字面量与 `char...` 模板参数；文档说明用 `chrono::seconds(3)` 形式 |
| `now()` 定义（GCC 在 `src/c++11/chrono.cc`） | 改写为本头内 `inline` 定义 | 见 §6 后端表；保持"类内声明 + 类外定义"结构 |

### 3.1 C++98 词汇替换清单（`<chrono>`）

1. `constexpr`：函数/构造/静态成员上保留关键字，C++98 模式用空宏（数据成员用
   `constexpr→const` 宏）——与 `detail/ext_shim.hpp` 的 `nullptr→0`/`final→空`
   同一手法，源码行逐字保留，C++11+ 模式保留原生语义。
2. `noexcept` → C++98 宏 `throw()`（`now()`/`to_time_t`/`from_time_t` 的声明与定义）。
3. 函数模板默认模板实参（`typename = enable_if<...>::type`）→ 追加
   `enable_if<...>::type* = 0` 默认形参（C++98 合法且 SFINAE 等价）。
4. `= default`（拷贝/析构/默认构造）→ 隐式默认（默认构造显式零初始化，§8）。
5. `_Require<...>`（C++14 void_t）→ `enable_if<...>` 形参（同 3）。
6. `common_type<...>` → `__duration_common_type` / `__timepoint_common_type` /
   `__rep_common_type`（周期公式与 rep 提升规则逐字）。
7. `inline namespace _V2`、chrono_literals、`<bits/parse_numbers.h>`：跳过（§3/§8）。

---

## 4. long long / `-pedantic` 处置（el6 LP64 与 LLP64 双端）

C++98 模式下 `long long` 是扩展类型，`-std=c++98 -pedantic` 会告警。处置：

1. 两个公共头都在文件开头声明 `#pragma GCC system_header`（GCC 6.4 libstdc++
   每个公共头的同一行）：GCC ≥ 4.6 对**库头内**的 `-Wlong-long` 及模板相关
   `-Wparentheses` 等实现细节告警静默；
2. `intmax_t`/`uintmax_t`/`int64_t`/`uint64_t` 的 typedef 与依赖它的声明用
   `__extension__`（GCC 4.4.7 无 diagnostic push/pop，靠它抑制）；
3. 1e15/1e18 等字面量在 LP64 上是 `long`（无告警），LLP64 上是 `long long`
   （由 system_header 抑制）；不写 `LL` 后缀、不做 `(long long)` 强制转换；
4. 测试 TU 里所有大常量用乘法组合（`big_1e18()` 等）或 `uint64_t(-1) >> 1`
   构造，测试代码自身 0 告警。

**结论**：类型面统一为 64 位 `long long`（`int64_t`=long long），LP64/LLP64
语义一致（`sizeof(rep) == 8` 由测试钉死）；不再依赖编译器/版本分档宏。

---

## 5. 测试与负向用例

### 5.1 正向自测 `src/tests/chrono_ratio_test.cpp`

| 模式 | 断言数 | 说明 |
|---|---|---|
| C++98（el6 g++ 4.4.7 / g++-9） | **134** | 全部接口自测，0 失败 |
| C++14（el6 g++-9 `-std=c++14`） | **194** | 在 134 基础上启用 std 差分：`duration_cast` 6×6=36 组换算表、负值/截断、浮点 rep、混合 duration 算术（+/-/*//、%）、`time_point_cast`、ratio_* 结果、时钟 `is_steady`/墙钟时间戳、`max/min` 语义 |

覆盖点：ratio 约分/符号/SI 前缀/比较（含负数与 intmax 边界）/四则；duration
构造、算术、复合赋值、自增自减、`duration_cast` 截断（负数向零取整）与浮点
rep、隐式转换（无损允许/有损禁止）、`duration_values`/`treat_as_floating_point`；
time_point 算术/比较/cast/min/max；clocks 的 `now()` 墙钟合理性、
`to_time_t`/`from_time_t` 往返、`steady_clock` 2000 次采样单调性、
`high_resolution_clock` 别名。

### 5.2 负向用例（`src/tests/negative/`，el6 双编译器均 PASS）

| 用例 | 约束 | 期望诊断（NEG-EXPECT 锚点） |
|---|---|---|
| `neg_chrono_ratio_zero_den.cpp` | `ratio<1,0>` 分母为零 | `incomplete type.*__ratio_assert_denominator_nonzero` |
| `neg_chrono_ratio_divide_zero.cpp` | `ratio_divide<R1, ratio<0,1>>` | `incomplete type.*__ratio_assert_divisor_nonzero` |
| `neg_chrono_ratio_add_overflow.cpp` | `ratio_add<max/2, max/2>` 溢出 | `incomplete type.*__ratio_assert_no_overflow` |
| `neg_chrono_duration_implicit_narrow.cpp` | 毫秒→秒**隐式**转换 | `conversion from .* to non-scalar type|no matching function` |
| `neg_chrono_duration_rep_duration.cpp` | `duration<seconds>`（rep 是 duration） | `incomplete type.*__chrono_assert_rep_not_duration` |

负向总计随全库从 84 → **89** 项（el6 双编译器 89/89 PASS）。

---

## 6. clocks 后端（el6/POSIX 与 Windows）

| clock | Linux/POSIX | Windows | 说明 |
|---|---|---|---|
| `system_clock::now()` | `gettimeofday`（libc，无需 `-lrt`） | `GetSystemTimeAsFileTime`（1601 纪元，减去 116444736s 偏移） | 返回 Unix 纪元起的纳秒数 |
| `steady_clock::now()` | `syscall(SYS_clock_gettime, CLOCK_MONOTONIC)` | `QueryPerformanceCounter`/`QueryPerformanceFrequency`（先乘 1e9 再除频率，整数换算） | el6（CentOS 6.10，glibc 2.12）的 `clock_gettime` 在 **librt**，直接调用需 `-lrt`；`el6_ci.py` 编译参数不含 `-lrt`，故走 libc 的 `syscall()`（实测 GCC 4.4.7/9.1.1 均可用）。语义仍是 `CLOCK_MONOTONIC` |
| `high_resolution_clock` | `typedef system_clock`（对齐 GCC 6.4 选择） | 同左 | |

无 `CLOCK_MONOTONIC`/Windows 之外的 POSIX 平台回退为墙钟（`is_steady` 仍为
true 以保持 C++14 接口形状；§8 边界）。

---

## 7. el6 实测数据（CentOS 6.10）

### 7.1 模块自测（直接编译运行）

| 编译器 | 模式 | 结果 | 告警 |
|---|---|---|---|
| `g++` 4.4.7 | `-std=c++98 -O2 -pthread -Wall -Wextra -pedantic` | 134 checks / 0 failures | 0 |
| `g++-9` 9.1.1 | 同上 C++98 | 134 checks / 0 failures | 0 |
| `g++-9` 9.1.1 | `-std=c++14`（含 std 差分） | 194 checks / 0 failures | 0 |

### 7.2 全库门禁 `el6_ci.py`（临时注册 chrono 聚合头/module 后）

| 编译器 | 自测 | 警告 | 负向 | 布局守卫 | port_audit | 结论 |
|---|---|---|---|---|---|---|
| `g++` 4.4.7 | 55/55 | 0 | 89/89 | 通过 | 通过 | PASS |
| `g++-9` 9.1.1 | 55/55 | 0 | 89/89 | 通过 | 通过 | PASS |

（自测数 54 → 55：新增 `chrono_ratio_test.cpp` 自动被 el6_ci 的 `src/tests/*.cpp`
通配收入；负向 84 → 89。聚合头/`check_layout.py` 的 `chrono` 登记为验收时的临时
改动，提交内容不含。）

---

## 8. 已知边界（文档化差异，均不伪装等价）

1. **`ratio_add`/`ratio_subtract` 的极端中间溢出**：GCC 原文 `__big_div_impl`/
   `__big_div` 用 128 位整数 + `__builtin_clzll` 精确处理"未约分中间值超过
   intmax 但结果可表示"的场景（如 `ratio<INTMAX_MAX,2> + ratio<INTMAX_MAX,2>`）；
   C++98 常量表达式不接受 `__builtin_clzll`（el6 双编译器实测硬错误），本实现
   用 `__safe_multiply`/`__safe_add` + gcd 约分，该极端场景会正确报
   "overflow in addition"（保守拒绝，不产生错误结果）。常规 SI 前缀/工程量级
   组合（含 atto..exa）全部精确。
2. **ratio_* 的 alias template 模拟**：`ratio_multiply/divide/add/subtract` 是
   派生类模板而非 alias template（C++98 无此语法）。`::type`/`::num`/`::den`
   语义与 std 一致、可作模板实参使用；但 `is_same<ratio_add<A,B>, ratio<N,D>>`
   为假（std 为真）。差分测试对比的是数值结果与 `::type`，不依赖类型身份。
3. **`duration` 默认构造零初始化**：`duration() = default` 在 std 中对 rep 不做
   初始化；C++98 取确定性的零初始化（`__r()`）。唯一可观察差异是读取未赋值
   默认构造 duration 的 `count()`（std 为未指定值/UB）。
4. **`duration::operator%=` 的浮点 rep 约束**：C++14 用默认模板实参 + `enable_if`
   让该成员对浮点 rep **不存在**；C++98 函数模板无默认实参 → 保留为普通成员，
   浮点 rep 调用时在函数体实例化处报 "invalid operands to binary %"（拒绝行为
   一致，诊断位置/文案不同）。
5. **转换/重载的 SFINAE 包装**：`common_type` 的 `__success_type`/`__failure_type`
   包装与 `_Require` 在 C++98 无对应表达式 SFINAE 设施；非法 rep/period 组合的
   报错点从"重载决议失败"前移到实例化处（诊断差异，不改变合法程序行为）。
6. **无 chrono_literals**（C++14 `operator""ns` 等）：C++98 无用户定义字面量；
   请用 `cxx14::chrono::seconds(3)` / `duration` 显式构造。
7. **无 C++17+ `floor/ceil/round`/`utc_clock` 等**（任务口径明确不做）；
   未提供 `common_type` 对 duration/time_point 的公开特化（C++98 无该机制；
   内部 `__duration_common_type` 提供同等行为）。
8. **`steady_clock` 回退**：仅 Linux 用 `CLOCK_MONOTONIC`、Windows 用
   `QueryPerformanceCounter`；其它 POSIX 平台退化为墙钟（接口形状保持）。
9. **Windows 实测**：本分支在 el6 完成 C++98/C++14 全部验证；Windows MSYS2
   分支代码按 API 语义提供（`GetSystemTimeAsFileTime`/`QueryPerformanceCounter`），
   跨端编译验证由 lead 的 Windows 门禁统一执行（本报告不含 Windows 实测数据）。
10. **`time_t` 宽度**：Windows 32 位 `time_t` 下 `to_time_t/from_time_t` 的可表示
    范围受平台 C 库限制（std 同样如此）。

---

## 9. 复现命令

```
# 模块自测（el6）
g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include \
    src/tests/chrono_ratio_test.cpp -o t && ./t          # 134 checks
/usr/local/bin/g++-9 -std=c++14 -O2 -pthread -Wall -Wextra -pedantic \
    -I src/include src/tests/chrono_ratio_test.cpp -o t14 && ./t14   # 194 checks

# 负向
python3 src/tools/run_negative_tests.py --repo src
python3 src/tools/run_negative_tests.py --repo src --cxx /usr/local/bin/g++-9

# 同源度
python3 src/tools/port_audit_container.py --repo .

# 全库门禁（临时把 chrono 加入聚合头/check_layout 后）
python3 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
```
