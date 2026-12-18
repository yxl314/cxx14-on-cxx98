# 1.1.3 chrono：特殊成员 / `=default` / `=delete` / 访问控制 属性审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（特殊成员、`=default`、`=delete`、访问控制、默认实参） |
| 模块 | chrono（公开头 2 个：`include/cxx14/chrono/chrono.hpp`、`include/cxx14/chrono/ratio.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/chrono-atomic-tuple` / `ver113/chrono-atomic-tuple` |
| 基线 | `53e99d18`（1.1.2 集成合并；tag `1.1.2`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/chrono`、`.../6/ratio`；宿主 C++14 标准库（g++-15）作语义 oracle |
| 审计维度 | duration/time_point/ratio/clock 的隐式与显式特殊成员、`=default` 等价面（trivial/POD/nothrow）、`=delete` 缺失面、访问控制（私有数据/公开 typedef/公开基类）、默认实参（构造 arity 严格性）、explicit 边界、派生/聚合、私有状态封装 |
| 结论 | **P0 × 1 类（已修复）**：`duration`/`time_point` 的构造函数以「默认 `void*` 形参」落地 C++98 SFINAE，但该默认实参使 C++14 明确禁止的 2/3 参调用（`duration<int>(1, 0)`、`milliseconds(seconds(1), 0)`、`time_point(t, 0)` 等）在 1.1.2 可编译并运行（越权可调用，且与 cxx14 自身 `is_constructible` 报 false 矛盾）；修复后与 std 一致拒绝。P1 = 0；P2 = 4（默认构造零初始化/triviality 既有 B #11；额外公开内部名与 clock 公开基类；C++14 模式隐式 move 成员形态；测试/契约缺口→本轮补测试） |
| 测试 | 新增 `tests/unit/chrono/special_members_test.cpp`（10 TEST / 282 行，纯 C++98 黑盒） |
| 源码改动 | `include/cxx14/chrono/chrono.hpp` **+17 行**（`__chrono_ctor_pass` 防护形参 + 3 个模板构造的形参顺序调整；合法单参调用零改动） |
| 结果 | chrono 单元 **11/11 PASS**；全量 ctest **288/288 PASS**；负向 chrono **19/19 PASS**；测试纯净度 **8/8 PASS**；新 TU 在 g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 自身告警** |

## 1. 审计口径

- **P 级定义（本轮，与 1.1.3 各模块一致）**
  - **P0**：C++14 明确禁止但 cxx14 可调用/可构造；C++14 合法特殊成员用法不可用；`=delete` 失效；trait 与可调用性矛盾；访问控制越权（非标准公开面导致标准外行为）。
  - **P1**：属性差异影响重载参与/异常规格/常量求值等，但 C++98 不可精确表达或影响面受限 → 登记。
  - **P2**：既有 B 边界、诊断差异、仅保留名/元数据差异、测试/契约缺口。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 近似边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨 + 前后对照）**
  1. **C++14 模式 traits 对拍**：56 行特殊成员/trivial/POD/空类 traits + 10 行构造 arity traits，`std::` oracle（g++-15 `-std=c++14`）vs cxx14（`-std=c++14 -I include`）；
  2. **编译接受度矩阵**：38 case（特殊成员/访问控制/构造 arity），std14 oracle vs cxx14 `g++-4.8 / g++-15 / clang++-22 -std=c++98` + cxx14 C++14 模式；
  3. **P0 前后对照**：同一越权调用探针分别对 1.1.2 tag 头与修复后头编译运行；
  4. **目标档压测**：C++98 三编译器 + 新 TU 多编译器告警检查。
- **探针位置**（只读审计资产，按桌面 tmp 约定、不入库）：
  - `/home/wpx/桌面/tmp/chrono-113-probe/special_traits.cpp` + `out/special_traits_{std,cxx14}.txt`（56 行）
  - `/home/wpx/桌面/tmp/chrono-113-probe/ctor_traits.cpp` + `out/ctor_traits_{std,cxx14}.txt`（10 行）
  - `/home/wpx/桌面/tmp/chrono-113-probe/sm_matrix.py` + `out/sm_matrix.txt`（38 case）
  - `/home/wpx/桌面/tmp/chrono-113-probe/p0_extra_arg.cpp`（P0 最小复现）
  - 基线头：`git archive 1.1.2 include/cxx14` 解到 `/tmp/chrono112-base/include`

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **1 类（已修复）** | **构造函数默认实参越权**：`duration` rep 构造 / converting 构造 / `time_point` converting 构造的 C++98 SFINAE 形参（`enable_if<...>::type* = 0`）接受字面量 `0`，使 C++14 明确禁止的 2/3 参调用可编译运行（1.1.2 实测 `seconds a(1,0); seconds b(1,(void*)0); milliseconds c(seconds(1),0); TP e(d,0);` 全部编译并输出值）；修复：在 enable_if 形参前加默认构造空类形参 `__chrono_ctor_pass`，合法调用用默认实参填充，越权调用的 `0` 无法转换 → 拒绝（与 std 一致），约束失败仍由后续 enable_if 形参 SFINAE |
| P1 | 0 | 本族无「C++98 可近似而缺失」项：`=delete` 基线为 0（无需模拟）、拷贝/移动/析构特殊成员与 std 等价、私有数据封装一致 |
| P2 | 4 | ① 默认构造零初始化/triviality（契约 #11 B，既有）：`is_trivial`/`is_pod`/`is_trivially_default_constructible`/`is_nothrow_default_constructible` 与 std 不同；② 额外公开内部名与 clock 公开基类（`__rep_check` 等检查 typedef、`__clock_steady_flag` 公开基类、`__chrono_ctor_pass`、`__ratio_max` 等；GCC 6.4 用 static_assert 无这些名字）；③ C++14 语言模式下隐式 move ctor/assign（GCC 6.4 显式 `=default` 拷贝特殊成员抑制 move；1.1.2 已登记）；④ 测试/契约缺口（本轮补测试 + 本文档；契约未改） |
| B 边界（保持） | 2 类 | ① `duration()` 默认构造零初始化（契约 #11 B）；② 既有 K1–K7（tuple/ref 边界不在本模块；chrono 侧无新增） |

## 3. 审计矩阵

> 等级：A = 与 C++14/GCC 6.4 一致；**P0** = 已修复缺陷；P2 = 登记项；B = 既有 B 边界；N/A = C++14 无此属性。

| # | 维度 | C++14（GCC 6.4 参考） | cxx14 1.1.2 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `duration()` 默认构造 | `constexpr duration() = default`（平凡；default-init 不确定、value-init 零） | 用户提供 `duration() : __r() {}`（恒零初始化；非平凡、非 nothrow） | B（契约 #11）/ P2① | `DefaultConstructionContract`；`special_traits`：`trivially_default_ctor` 1/0、`trivial` 1/0、`pod` 1/0、`nothrow_default_ctor` 1/0 |
| 2 | duration 拷贝构造 / 拷贝赋值 / 析构 | `= default`（平凡） | 隐式成员（平凡） | A | `special_traits`：`trivially_copyable`/`trivially_copy_ctor`/`trivially_copy_assign`/`trivially_destructible`/`nothrow_copy_ctor` 均 1/1；`CopyAndDestructorSemantics` |
| 3 | 拷贝赋值签名 | `duration& operator=(const duration&)` | 隐式，签名一致 | A | `SpecialMemberSignatures`（成员指针精确类型） |
| 4 | 自赋值 / const 源 / 转换赋值 | 合法 | 一致 | A | `CopyAndDestructorSemantics`（指针间接自赋值、const 源、`duration<int> = duration<long>`） |
| 5 | **duration rep 构造 arity** | 仅 1 参（约束在模板默认实参） | **2/3 参调用可编译**（`seconds(1,0)`、`(1,(void*)0)`、`(1,0,0)`） | **P0（已修复）** | §4；`sm_matrix` `x_duration_rep_ctor_extra_*`；`ConstructorArityStrictness` |
| 6 | **duration converting 构造 arity** | 仅 1 参 | **2 参调用可编译**（`milliseconds(seconds(1),0)`、`(...,(void*)0)`） | **P0（同族，已修复）** | 同上；`x_duration_converting_ctor_extra_*` |
| 7 | **time_point converting 构造 arity** | 仅 1 参 | **2 参调用可编译**（`TP b(a,0)`、`(a,(void*)0)`） | **P0（同族，已修复）** | 同上；`x_tp_converting_ctor_extra_*` |
| 8 | time_point 默认/拷贝/赋值/析构 | 默认构造用户提供（`duration::zero()`）；拷贝平凡 | 一致（`trivially_copyable` 1/1、`trivially_default_ctor` 0/0、`nothrow_default_ctor` 0/0） | A | `special_traits`；`DefaultConstructionContract`/`CopyAndDestructorSemantics` |
| 9 | explicit 构造 / 隐式转换边界 | rep 构造与 `time_point(duration)` 为 explicit；安全方向 duration 转换非 explicit；浮点→整型不隐式 | 一致 | A | `ExplicitConstructionBoundaries`；`sm_matrix` 正/负 7 例 |
| 10 | `= delete` 成员 | GCC 6.4 chrono/ratio **0 处** `= delete`；类型均可拷贝 | 0 处；copy/move constructible/assignable 均 true | N/A（一致） | 静态扫描；`special_traits`；`sm_matrix` |
| 11 | 访问控制：数据封装 | `duration::__r`、`time_point::__d` private；`ratio::num/den`、clock `is_steady` public static const | 一致（同名 private 数据；外部访问两侧同样拒绝） | A | `sm_matrix` `neg_duration_private_rep` / `neg_time_point_private_duration` / `neg_ratio_num_*` / `neg_clock_is_steady_assign`；`PrivateStateEncapsulation`（sizeof 等价） |
| 12 | 访问控制：额外公开内部面 | GCC 6.4 用 static_assert，无检查 typedef/无 clock 基类 | 公开检查 typedef（`__rep_check`/`__period_check`/`__period_positive_check`、`__min_check`、`__den_nonzero_check`/`__range_check`）、公开基类 `__clock_steady_flag`、`__chrono_assert_*`/`__chrono_ctor_pass`、`cxx14::__ratio_max` 等 | P2②（保留名；标准合法程序不受影响） | 源码对照 + `git diff` |
| 13 | clock 特殊成员 | 空 struct：隐式默认/拷贝/赋值/析构、trivial、空、无多态、非 final | 一致（`is_empty` 1/1、`is_trivial` 1/1、`sizeof` 1/1、`is_polymorphic` 0/0、`is_final` 0/0） | A（另见 #12 基类） | `special_traits`；`ClockSpecialMembers` |
| 14 | ratio 特殊成员 | 无用户特殊成员：平凡、空、`sizeof` 1；静态成员 public const | 一致；静态成员类外 ODR 定义既有 | A | `special_traits`（`ratio_empty/trivial/standard_layout/sizeof`）；`RatioSpecialMembers` |
| 15 | 派生 / final | chrono 类型未 final，可派生 | 一致（派生 duration/time_point/clock 特殊成员正常） | A | `DerivationAndAggregateBoundaries`；`sm_matrix` `pos_derived_*` |
| 16 | 聚合性 | duration/time_point 非聚合（用户构造）；`system_clock` 为聚合（无用户成员） | duration/time_point 同；`system_clock` 因公开基类非聚合——C++14 无可观察差异（`system_clock sc{};` 两侧均可） | N/A（C++14 口径） | `special_traits`；`sm_matrix` `pos_clock_default` |
| 17 | 默认构造零初始化行为 | default-init 不写存储；value-init 零 | 两者均零（B #11） | B（既有） | `DefaultConstructionContract`；`special_traits` |
| 18 | C++14 模式隐式 move 成员 | GCC 6.4 显式 `=default` 拷贝 ctor/assign/dtor → 无隐式 move | cxx14 仅用户默认 ctor → C++14 模式生成隐式 move ctor/assign（值语义等价） | P2③（1.1.2 已登记） | `special_traits`（move traits 1/1）；源码对照 |
| 19 | C++11 语法形态 `T t = {};` | 合法 | C++98 档不可拼写（C++14 模式 ACCEPT 与 std 一致） | N/A（C++98 语法） | `sm_matrix` `pos_default_braced`（cxx11 类） |
| 20 | 测试/契约缺口 | — | 1.1.2 无特殊成员/访问控制专项测试；契约无 arity/访问维度 | P2④（本轮补） | 本文件 §5 |

## 4. P0 详情与修复

### 4.1 现象（1.1.2 基线）

GCC 6.4 的构造约束写在**模板默认实参**上（C++11 特性）：

```cpp
// GCC 6.4 <chrono>
template<typename _Rep2, typename = typename
           enable_if<is_convertible<_Rep2, rep>::value && (...)>::type>
  constexpr explicit duration(const _Rep2& __rep);
```

C++98 禁止函数模板默认模板实参，cxx14 用「`enable_if<...>::type* = 0` 形参」落地。但该 `void*` 形参接受字面量 `0`，于是 C++14 明确禁止的多参调用在 1.1.2 可编译并运行（`p0_extra_arg.cpp`，`g++-15 -std=c++98 -I <1.1.2>/include`）：

```text
baseline_compile=0
trait 0 0 0            # 连 cxx14 自身 is_constructible 都报 false
1 1 1000 0             # 但四类越权调用全部编译并产出值
```

| 越权调用（C++14 均 ill-formed） | 1.1.2 基线 | 1.1.3 修复后 |
|---|---|---|
| `seconds a(1, 0);` | 编译并运行（a.count()==1） | `no matching function`（拒绝） |
| `seconds b(1, static_cast<void*>(0));` | 编译并运行 | 拒绝 |
| `milliseconds c(seconds(1), 0);` | 编译并运行（c.count()==1000） | 拒绝 |
| `TP d; TP e(d, 0);` | 编译并运行 | 拒绝 |

且 1.1.2 存在 **trait 与可调用性矛盾**：`cxx14::is_constructible<seconds,int,int>` 报 0，但 `seconds(1,0)` 实际可构造（C++14 模式 std traits 则报 0 且确实不可构造）。

### 4.2 根因

三处模板构造（`duration` rep 构造、`duration` converting 构造、`time_point` converting 构造）把 SFINAE 约束放在 `void*` 默认形参上；`0` 是空指针常量，可隐式转换为任意对象指针，导致 C++14 的 1 参构造在 cxx14 变成可接受 2 参（`void*` 默认实参填充）。

### 4.3 修复（1.1.3）

在 `enable_if` 形参**之前**插入一个默认构造的空类形参 `__chrono_ctor_pass`（`chrono.hpp` +17 行）：

```cpp
struct __chrono_ctor_pass { };

template<typename _Rep2>
  explicit duration(const _Rep2& __rep,
    __chrono_ctor_pass = __chrono_ctor_pass(),              // 新增：阻断越权多参调用
    typename enable_if<...>::value>::type* = 0)             // 约束 SFINAE 仍在模板实参替换阶段
```

- 合法调用（1 参）：两个默认实参依次填充 → 与原先完全一致；
- 越权调用（2/3 参）：`0`/`void*` 不能转换为空类 `__chrono_ctor_pass` → 重载不可行，与 std 同样拒绝；
- 约束不满足的形态（如 `seconds(1.0)`）：仍由后面的 `enable_if<...>::type*` 形参在模板实参替换阶段 SFINAE 掉（不变成硬错）。

**替代方案实测不可行**：把 `enable_if` 条件本身放进类类型形参（`pass<cond>` 默认实参）时，约束为假会变成缺省实参实例化硬错（`could not convert 'pass<true>()' from 'pass<true>' to 'pass<false>'` / `implicit instantiation of undefined template 'pass<false>'`，g++4.8/15、clang22 均硬错），不是 SFINAE；故采用「空类防护形参 + 原 enable_if 形参」组合。GCC 4.8/15、Clang 22 的 C++98 档实测通过（`sm_matrix` 38/38 与 std 一致）。

### 4.4 语义与影响面

- 所有 **C++14 合法**的 1 参构造 / 隐式转换构造 / 拷贝构造保持可用（`sm_matrix` 正向 19 例、chrono 既有 10 个测试 TU 全绿）；
- C++14 禁止的 2/3 参构造改为编译失败（与 std 一致）；`is_constructible` 与实际可构造性恢复一致（`ctor_traits` 10/10 与 std 相同）；
- 新增内部名 `__chrono_ctor_pass`（保留名，`cxx14::chrono` 域，不承诺稳定；见 P2②）；
- 不改变任何运行期语义、布局、ODR；`duration`/`time_point` 默认构造零初始化 B 边界不变。

## 5. 证据与结果

### 5.1 traits 对拍

- `special_traits.cpp`（56 行）：**50 行与 std 相同**；6 行差异全部属已知契约 #11 B（`trivially_default_ctor`/`trivial`/`pod`/`nothrow_default_ctor` 的 duration 家族）——见 §3 #1。
- `ctor_traits.cpp`（10 行）：**10/10 与 std 相同**（修复后；2 参/3 参 `is_constructible` 全部 0，单参形态全部 1）。

### 5.2 编译接受度矩阵（38 case × 5 配置）

`sm_matrix.py`：std14 oracle（`g++-15 -std=c++14`）vs cxx14（`g++-4.8 / g++-15 / clang++-22 -std=c++98` + `g++-15 -std=c++14`）。

```text
cases=38 deviations=0
```

| 组 | case 数 | 结果 |
|---|---:|---|
| 特殊成员正向（默认/值初始化/拷贝/自赋值/转换赋值/派生/clock/ratio/显式构造） | 19 | 全部一致 ACCEPT |
| 否定形态（explicit 拒绝、窄化拒绝、私有数据访问、静态 const 赋值、`= rep` 赋值） | 11 | 全部一致 REJECT |
| 构造 arity 越权（2/3 参，含 `int`/`void*` 第二参） | 7 | 修复后全部一致 REJECT（修复前该组 7 例全部可编译 = DEVIATION） |
| C++11 语法形态（`= {}`） | 1 | cxx14 C++14 模式与 std 一致 ACCEPT（C++98 档不可拼写，n/a） |

### 5.3 新增测试 `tests/unit/chrono/special_members_test.cpp`（10 TEST / 282 行）

| TEST | 覆盖 |
|---|---|
| `ChronoSpecial.CopyAndDestructorSemantics` | 拷贝构造/拷贝赋值/自赋值/const 源/转换赋值/time_point 拷贝/析构 traits |
| `ChronoSpecial.DefaultConstructionContract` | 默认/值初始化零（契约 #11 B）、time_point epoch、clock/ratio 默认构造 |
| `ChronoSpecial.TrivialityAndSpecialMemberTraits` | trivially copyable/copy ctor/assign/dtor 平凡（A）；`is_trivial`/nothrow-default 差异（B 登记）；clock/ratio 平凡性 |
| `ChronoSpecial.ConstructorArityStrictness` | **P0 回归**：1 参合法形态 true；2/3 参（`int`/`void*`/`int,int`）及 converting/time_point 多参 false |
| `ChronoSpecial.ExplicitConstructionBoundaries` | rep/time_point 构造 explicit；安全转换隐式；浮点→整型不隐式 |
| `ChronoSpecial.SpecialMemberSignatures` | 拷贝赋值成员指针精确签名（`duration& (D::*)(const D&)`） |
| `ChronoSpecial.ClockSpecialMembers` | 空类/trivial/sizeof/无多态/拷贝/`is_steady` 取址/`high_resolution_clock` 同型 |
| `ChronoSpecial.RatioSpecialMembers` | ratio 平凡/空/sizeof、静态成员 const 左值与取址、ratio_add 类型 |
| `ChronoSpecial.DerivationAndAggregateBoundaries` | 派生 duration/clock 的特殊成员正常（未 final） |
| `ChronoSpecial.PrivateStateEncapsulation` | 私有单成员布局等价（sizeof）、standard-layout |

### 5.4 命令与结果（桌面 tmp 构建目录，串行 `-j3`）

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/chrono-atomic-tuple \
      -B /home/wpx/桌面/tmp/chrono-113-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/chrono-113-build -j3
ctest -L cxx14_module_chrono        # 11/11 PASS（含新增 special_members_test）
ctest                               # 288/288 PASS
python3 tools/run_negative_tests.py --repo . --module chrono   # 19/19 PASS
python3 tools/test_purity.py --repo . --module chrono --gate   # 8/8 PASS
```

| 项 | 结果 |
|---|---|
| chrono 单元（`ctest -L cxx14_module_chrono`） | **11/11 PASS**（新增 `cxx14_test_unit_chrono_special_members_test`） |
| 全量 `ctest` | **288/288 PASS** |
| 负向用例（module chrono） | **19/19 PASS**（既有锁定负向不回归） |
| 测试纯净度门禁（module chrono） | **8/8 PASS** |
| 新 TU 自身告警 | g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 条自身告警** |

## 6. P2 / B 登记（本轮未改或仅补测试）

| # | 项 | 等级 | 说明 |
|---|---|---|---|
| ① | `duration()` 默认构造零初始化 / triviality | B（契约 #11，既有） | `= default` 在 C++98 不可写；用户提供零初始化 ctor 使 `is_trivial`/`is_pod`/`is_trivially_default_constructible`/`is_nothrow_default_constructible` 与 std 不同（value-init 与 std 一致、default-init 更确定）。1.0.7/1.0.8 已定档保留 B，本轮未改 |
| ② | 额外公开内部名与 clock 公开基类 | P2 | 检查 typedef（`__rep_check` 等）、`__clock_steady_flag` 公开基类、`__chrono_ctor_pass`、`__chrono_assert_*`、`cxx14::__ratio_max` 等保留名；GCC 6.4 用 static_assert、无 clock 基类。标准合法程序不受影响；若后续做公开面收缩可迁 `detail`（会改内部名/ABI，非本轮） |
| ③ | C++14 模式隐式 move 特殊成员 | P2（1.1.2 已登记） | GCC 6.4 显式 `=default` 拷贝特殊成员抑制隐式 move；cxx14 仅用户默认 ctor → C++14 语言模式生成隐式 move ctor/assign。值语义等价、traits 对拍一致；C++98 目标档无隐式 move |
| ④ | 测试/契约缺口 | P2 | 1.1.2 无特殊成员/访问控制专项测试；本轮补 10 TEST。`docs/test-contract/chrono.md` 未登记 arity 严格性/访问维度；写范围限定 `docs/验证/1.1.3/chrono.md`，契约未改（建议下一轮契约同步时补登记） |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/chrono/chrono.hpp` | **修复（+17 行）**：新增 `__chrono_ctor_pass` 防护形参；`duration` rep 构造、`duration` converting 构造、`time_point` converting 构造的形参列表前插默认空类形参（合法单参调用零改动；约束 SFINAE 仍在原 enable_if 形参） |
| `tests/unit/chrono/special_members_test.cpp` | **新增**：10 TEST / 282 行，拷贝/赋值/析构/默认构造/triviality/构造 arity P0 回归/explicit 边界/特殊成员签名/clock/ratio/派生/私有封装 |
| `docs/验证/1.1.3/chrono.md` | **新增**：本验证报告 |

基线 `53e99d18`（1.1.2）；分支 `ver113/chrono-atomic-tuple`；不 push。

### 复现命令（探针，桌面 tmp）

```sh
# P0 前后对照（基线头来自 git archive 1.1.2）
g++-15 -std=c++98 -I /tmp/chrono112-base/include p0_extra_arg.cpp -o base && ./base   # 1.1.2：编译并输出 1 1 1000 0
g++-15 -std=c++98 -I /home/wpx/桌面/tmp/cxx14-113-worktrees/chrono-atomic-tuple/include p0_extra_arg.cpp -c   # 1.1.3：no matching function
# traits / 接受度矩阵
python3 /home/wpx/桌面/tmp/chrono-113-probe/sm_matrix.py
```
