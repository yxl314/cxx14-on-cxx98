# 1.1.1 chrono：const-volatile-mutable 属性审计与验证

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（const-volatile-mutable） |
| 模块 | chrono（公开头 2 个：`include/cxx14/chrono/chrono.hpp` 1254 行、`include/cxx14/chrono/ratio.hpp` 726 行） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/chrono-atomic-tuple` / `ver111/chrono-atomic-tuple` |
| 基线 | `11c465f3`（cxx14_on_cxx98 1.1.0） |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/chrono`（890 行）、`.../6/ratio`（538 行） |
| 审计维度 | const 对象 / const 引用 / const 指针上的 const 成员（`count()`、`time_since_epoch()`）、const/non-const 重载、volatile 成员、mutable、ref 限定、形参与返回类型 const、访问控制、`= delete` / `= default` / 隐式特殊成员、explicit、noexcept/`throw()`、constexpr/literal、聚合/trivial |
| 结论 | **P0 = 0 类**（const 面与 GCC 6.4 逐项一致，30 个 const 正/负用例 × 5 配置零偏离，16 项签名级对拍全同）；P1 = 1 项（constexpr/literal 交叉族，登记不改）；P2 = 4 项（const 专项测试缺口→本轮补；其余登记） |
| 测试 | 新增 `tests/unit/chrono/const_test.cpp`（11 TEST / 全部黑盒，仅 include 模块聚合头） |
| 源码改动 | **无**（const 族不存在 P0；不改源码，避免与 C++14 语义无对应关系的伪修复） |
| 结果 | chrono 单元 9/9 PASS；全量 ctest **248/248 PASS**；测试纯净度门禁 8/8 PASS；负向 chrono 19/19 PASS；新 TU 在 g++ 4.8/5/9/15、clang++ 22 的 C++98 档 0 自身告警（`-Wall -Wextra -pedantic`） |

## 1. 审计口径

- **P 级定义（本轮，与 1.1.1 其他模块一致）**
  - **P0**：C++14 合法用法在 cxx14 不可用（**const 对象或 const API 不可用一律 P0**）、可编译但 const 传播/语义错误、const 成员缺失或非 const 误暴露。
  - **P1**：属性差异影响可观察行为（常量求值、异常规格、重载参与等），但 C++98 不可精确表达或影响面受限，登记不改。
  - **P2**：文档化边界、诊断差异、测试/契约缺口、仅影响元数据（trivial/literal 等）。
  - **A / B / N/A**：A = 与 C++14 一致；B = 已登记的 C++98 近似边界；N/A = 该维度在 C++14 chrono 公开面本来不存在（无需模拟）。
- **对照方式（声明级 + 编译级双轨）**
  1. 声明级逐条对照 GCC 6.4 原文行号与 cxx14 对应行号（§2 表）；
  2. 编译对拍：同一组 const 表达式分别以
     - **std14 oracle**：`g++-15 -std=c++14`（宿主 C++14 标准库）；
     - **cxx14 目标档**：`g++-4.8 / g++-5 / g++-9 / g++-15 / clang++-22 -std=c++98 -I include`；
     - **cxx14 C++14 语言模式**：`g++-15 -std=c++14 -I include`（确认宏窗口不破坏 const 语义）。
     共 30 个 case（19 个 const 正向 + 11 个 const 错误形态），比较 ACCEPT/REJECT：**std 与 5 个 cxx14 配置全部一致，偏离 0**（§3.2）。
  3. 签名级对拍：成员函数指针 / 自由函数指针精确类型（cv 限定、返回类型、无 ref 限定）在 std 与 cxx14 两侧逐项 `is_same`，**16/16 相同**（§3.3）。
  4. const API 压测：`const` 对象 / `const` 引用 / `const` 指针覆盖全部公开 observer、算术、比较、cast、时钟转换、`common_type`、隐式转换，8 个「编译器 × 语言档」组合编译通过（§3.4）。
- **探针位置**（只读审计资产，按约定放在桌面 tmp、不入库）：
  - `/home/wpx/桌面/tmp/chrono-111-probe/const_api.cpp`（const API 压测 TU）
  - `/home/wpx/桌面/tmp/chrono-111-probe/const_matrix.py` + `out/const_matrix.txt`（30 case 对拍矩阵）
  - `/home/wpx/桌面/tmp/chrono-111-probe/member_ptr_probe.cpp` + `out/member_ptr_{std,cxx14}.txt`（签名级对拍）
  - `/home/wpx/桌面/tmp/chrono-111-probe/traits_const.cpp`（const 相关 traits 边界）

## 2. 审计矩阵

> 等级列：**P0** = 已修复缺陷；**A** = 与 C++14/GCC 6.4 一致；**P1/P2** = 登记项；**N/A** = C++14 公开面无此属性。

### 2.1 const 成员与 const 对象（本族核心）

| # | 维度 | API / 位置（cxx14 ← GCC 6.4） | C++14（GCC 6.4 参考） | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | const 成员 / const 对象 | `duration::count()`：cxx14 `chrono.hpp:418-420` ← REF `chrono:277-280` | `constexpr rep count() const` | `rep count() const`（宏窗口内 `constexpr` 为空，const 保留） | A | `ChronoConst.DurationObserversOnConstObject`；矩阵 `pos_const_duration_count` |
| 2 | const 对象 → const 成员 | 同上，`duration<int>` / `duration<double>` / `seconds` / `milliseconds` | const 对象可调用 | 一致 | A | 同上；矩阵 `pos_const_duration_int_rep` |
| 3 | const 引用 / const 指针 | 同上 | const 引用、const 指针均可调用 | 一致 | A | `pos_const_duration_ref` / `pos_const_duration_ptr`；`DurationObserversOnConstObject` |
| 4 | const 成员 / const 对象 | `time_point::time_since_epoch()`：cxx14 `chrono.hpp:705-707` ← REF `chrono:567-571` | `constexpr duration time_since_epoch() const` | `duration time_since_epoch() const` | A | `ChronoConst.TimePointObserversOnConstObject`；矩阵 `pos_const_time_point_tse` |
| 5 | const 对象 → 一元算术 | `duration::operator+()/operator-() const`：cxx14 `423-430` ← REF `282-289` | `constexpr duration operator+()/operator-() const` | `duration operator±() const` | A | `pos_const_unary`；`DurationArithmeticOnConstObject` |
| 6 | const 对象 → 二元算术 | 自由 `operator+ - * / %`：cxx14 `516-613` ← REF `380-474` | 参数为 `const duration<...>&` / `const _Rep2&` | 一致 | A | `pos_const_binary`；`DurationArithmeticOnConstObject` |
| 7 | const 对象 → 比较 | 自由 `operator== != < <= > >=`：cxx14 `616-668` ← REF `477-524` | 参数为 const 引用 | 一致 | A | `pos_const_compare`；`DurationArithmeticOnConstObject` |
| 8 | const time_point 算术/比较 | 自由 `operator±`、比较：cxx14 `746-828` ← REF `614-689` | 参数为 const 引用 | 一致 | A | `pos_const_time_point_arith`；`TimePointArithmeticOnConstObject` |
| 9 | const 实参 → cast | `duration_cast(const duration<...>&)`：cxx14 `313-326` ← REF `chrono:194` | 取 const 引用 | 一致 | A | `pos_const_duration_cast`；`DurationConversionsFromConstObject` |
| 10 | const 实参 → cast | `time_point_cast(const time_point<...>&)`：cxx14 `737-744` ← REF `chrono:604` | 取 const 引用 | 一致 | A | `pos_const_time_point_cast`；`TimePointArithmeticOnConstObject` |
| 11 | const time_point → 时钟转换 | `system_clock::to_time_t(const time_point&)`：cxx14 `874-879` ← REF `chrono:735` | `noexcept`，取 const 引用 | `throw()`，取 const 引用 | A | `pos_const_to_time_t`；`ClockConversionAcceptsConstTimePoint` |
| 12 | const 对象 → 隐式安全转换 | duration/time_point 转换构造（取 const 引用）：cxx14 `409-415`、`698-702` ← REF `270`、`563` | 隐式、const 引用形参 | 一致 | A | `pos_const_implicit_duration` / `pos_const_implicit_time_point` |
| 13 | const 对象 → 拷贝/赋值 | 隐式拷贝构造、拷贝赋值（`const duration&` 形参） | `= default` 的拷贝 ctor/assign | 隐式成员，const 形参一致 | A | `pos_const_copy`；`ConstObjectTraitMatrix` |
| 14 | const 对象 → `common_type` | chrono 的 `common_type` 特化（cxx14 `990-1241`） | const 对象可作转换源 | 一致 | A | `pos_const_common_type`；`CommonTypeAcceptsConstObject` |
| 15 | const 结果 ← 静态值 | `duration/time_point::zero/min/max`：cxx14 `500-510`、`725-731` ← REF `360-374`、`590-600` | 返回 `constexpr duration/time_point` | 返回 `duration/time_point`（无 `constexpr`，见 P1） | A（const 面） | `pos_const_min_max`；`TimePointObserversOnConstObject` |
| 16 | const 静态成员 | `ratio::num/den`：cxx14 `ratio.hpp:402-408`、类外定义 `418-421` ← REF `ratio:270-283` | `static constexpr intmax_t num/den` | `static const intmax_t num/den` + 类外 const 定义 | A（const 面） | `pos_const_ratio_num`；签名对拍 `ratio_num_addr_type` / `ratio_num_is_const_lvalue` |
| 17 | const 错误形态（const 对象不可变） | `duration/time_point` 的 mutator | C++14 拒绝 | 同样拒绝 | A | 矩阵 `neg_const_assign / neg_const_plus_assign / neg_const_increment / neg_const_decrement / neg_const_ref_mutate / neg_const_tp_assign`（6/6 REJECT 一致） |
| 18 | 无隐式转 rep/bool/int | `duration` 无转换运算符 | C++14 拒绝 | 同样拒绝 | A | 矩阵 `neg_const_to_rep / neg_const_to_bool / neg_const_to_int / neg_const_cast_rep`（4/4 REJECT 一致） |
| 19 | volatile 对象调用 const 成员 | `count()` 非 volatile | C++14 拒绝（std 也无 volatile 成员） | 同样拒绝 | A（N/A 语义） | 矩阵 `neg_volatile_count` |

### 2.2 本族其余属性（逐项核查；C++14 chrono 公开面本来没有的维度登记 N/A）

| # | 维度 | C++14（GCC 6.4）事实 | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 20 | volatile 成员函数 | `<chrono>`/`<ratio>` 0 处 `volatile` 成员（`grep -E '\bvolatile\b'` 命中 0） | 0 处 | N/A | 源码对照；矩阵 `neg_volatile_count` 锁错误形态 |
| 21 | const/non-const 重载对 | chrono 无成对重载：`count()`/`time_since_epoch()` 只有唯一 const 版本 | 同（成员指针精确类型可编译 ⇒ 无第二重载） | N/A | `ChronoConst.MemberFunctionCvAndReturnTypes` |
| 22 | ref 限定 `&` / `&&` | C++14 chrono 成员无 ref 限定 | 无（C++98 不能表达，且无需要） | N/A | 成员指针期望类型不含 ref 限定仍 `is_same` 为真（§3.3） |
| 23 | `mutable` 成员 | 无 | 无 | N/A | 源码对照 |
| 24 | 访问控制 | `duration::__r` / `time_point::__d` private；API public | 一致（private 数据 + public 接口） | A | 源码对照；新测试全黑盒仅经公开 API |
| 25 | `= delete` / private 未定义特殊成员 | chrono/ratio 0 处 `= delete`；类型均可拷贝 | 无删除成员，隐式可拷贝 | N/A（一致） | `grep -E '= delete'` 命中 0；`ConstObjectTraitMatrix` 拷贝 traits |
| 26 | move-only / 私有拷贝 | 无（`duration`/`time_point` 均可拷贝） | 一致 | N/A | `is_copy_constructible` / `is_nothrow_copy_constructible` 为 true |
| 27 | `= default` / 隐式特殊成员 | 显式 `= default`：default ctor、copy ctor、copy assign、dtor（REF `chrono:252/257/273/274`） | 无用户声明 ⇒ 隐式 copy ctor/assign/dtor 与 `= default` 等价；default ctor 为用户提供（P2-3） | P2（元数据） | 签名对拍；`is_trivially_copyable` 一致 1 |
| 28 | virtual / override / final / 纯虚 | chrono 无继承/虚函数/类级 final | 无 | N/A | 源码对照（`grep -E 'virtual\|final\|override'` 命中 0） |
| 29 | safe-bool / `explicit operator bool` | chrono 无 bool 转换 | 无 | N/A | 矩阵 `neg_const_to_bool` REJECT 一致 |
| 30 | explicit 构造 | rep 构造 `explicit`（REF `263`）、time_point duration 构造 `explicit`（REF `556`）；转换构造非 explicit | 与 REF 同（cxx14 `401-407`、`693-695`） | A（非 const 族，仍核对） | 既有 `duration_test.cpp`/`time_point_test.cpp`；本轮矩阵正/负例覆盖 |
| 31 | noexcept / `throw()` | `now()`（REF `731/766`）、`to_time_t`/`from_time_t`（REF `735/742`）共 4 处 `noexcept` | 4 处均以 `throw()` 保留（cxx14 `871/875/882/912/942/951`）；C++14 模式下 `noexcept(now())`/`noexcept(to_time_t(...))`/`noexcept(from_time_t(0))` 均为 true | A（C++98 近似） | 签名对拍 `to_time_t_fnptr`/`from_time_t_fnptr`/`now_fnptr` 全同 |
| 32 | constexpr / literal / trivial | 参考 `<chrono>` 66 处、`<ratio>` 76 处 `constexpr`；`duration`/`time_point` 是 literal type | `constexpr` 宏展开为空（chrono）/`const`（ratio）；`is_literal_type` 0、`is_nothrow_default_constructible` 0、`is_trivially_default_constructible` 0（交叉族） | **P1**（constexpr 交叉族）+ P2（trivial 元数据） | `out/member_ptr_*.txt` 末 4 行；见 §4 |
| 33 | 测试/契约缺口 | — | 1.1.0 无 const 专项回归测试；契约文件无 const 维度 | P2（本轮补测试 + 本文档；契约属其它写范围未改） | 本文件 §5 |

## 3. 证据与结果

### 3.1 结论先行

chrono 的 const 面**没有 P0**：C++14 对 `const duration` / `const time_point` 提供的全部合法用法（17 个观察/算术/cast/转换/比较方向 + 错误形态），在 cxx14 的 C++98 目标档与 C++14 语言模式下全部可用且错误形态一致。与 iterator 等模块不同，chrono 的 const 成员在 1.1.0 即已完整（`count()`/`time_since_epoch()` 单 const 重载、所有 const 引用形参、mutator 正确非 const），不存在「const 对象不可用」类缺陷，因此**不改源码**。

### 3.2 const 编译对拍矩阵（30 case × 5 配置）

命令：`python3 /home/wpx/桌面/tmp/chrono-111-probe/const_matrix.py`（std14 oracle = `g++-15 -std=c++14`；cxx14 = 3 个 C++98 编译器 + g++-15 C++14 模式）。

```text
cases=30 deviations=0
```

摘要：

| 组 | case 数 | 结果 |
|---|---:|---|
| const 正向（const 对象/引用/指针上的 observer、算术、比较、cast、时钟转换、隐式转换、common_type、ratio 静态成员） | 19 | std14 与 cxx98 ×3 + cxx14mode 全部 ACCEPT，0 偏离 |
| const 错误形态（const 对象赋值/复合赋值/自增减、const 引用改写、const time_point 复合赋值、隐式转 rep/bool/int、volatile 调用 const 成员） | 11 | std14 与全部 cxx14 配置一律 REJECT，0 偏离 |

完整逐行结果：`/home/wpx/桌面/tmp/chrono-111-probe/out/const_matrix.txt`。

### 3.3 签名级对拍（cv / 返回类型 / 无 ref 限定）

命令：`g++-15 -std=c++14 (-DSTD_SIDE|-DCXX14_SIDE) member_ptr_probe.cpp`；两侧均为 `is_same<decltype(&成员或函数), 期望类型>::value`：

```text
count_mf_is_rep_D_const                 1 | 1
count_mf_not_ref_qualified              1 | 1
unary_plus_mf_const                     1 | 1
unary_minus_mf_const                    1 | 1
plus_assign_mf_ret_ref                  1 | 1
minus_assign_mf_ret_ref                 1 | 1
tse_mf_is_duration_const                1 | 1
tp_plus_assign_mf                       1 | 1
to_time_t_fnptr                         1 | 1
from_time_t_fnptr                       1 | 1
now_fnptr                               1 | 1
duration_cast_sig                       1 | 1
time_point_cast_sig                     1 | 1
is_steady_addr_type                     1 | 1
ratio_num_addr_type                     1 | 1
ratio_num_is_const_lvalue               1 | 1
```

16/16 相同：`count()` 的严格类型为 `rep (duration::*)() const`（无 ref 限定、无第二重载）、`time_since_epoch()` 为 `duration (time_point::*)() const`、一元 `+/-` 为 const、复合赋值返回左值引用、`to_time_t`/`from_time_t`/`now` 的函数指针形参 cv 与 std 一致、`&system_clock::is_steady` 为 `const bool*`、`&ratio<1,2>::num` 为 `const intmax_t*`、`ratio::num` 表达式为 const 左值。

### 3.4 const API 压测（8 个编译组合）

`const_api.cpp` 在 `g++-4.8 / g++-5 / g++-9 / g++-15 / clang++-22` × `-std=c++98`，及 `g++-5/9/15`、`clang++-22` × `-std=c++14` 下 9 个组合全部编译通过（g++-4.8 不支持 `-std=c++14`，该组合不适用）。覆盖：

- `const duration`（int/double/int64 rep）的 `count()`；`const time_point` 的 `time_since_epoch()`；
- const 对象上的 `+ - * / %`、一元 `±`、6 类比较（含跨周期）、`duration_cast`/`time_point_cast`、`to_time_t`/`from_time_t`；
- const 对象的安全方向隐式转换、拷贝构造、从 const 左值拷贝赋值、`common_type`；
- `const` 引用绑定临时量、const 指针 → `->count()`、`const system_clock` 对象、`min/max/zero` 结果绑定 const。

### 3.5 测试与门禁（本 worktree 实测）

新增 `tests/unit/chrono/const_test.cpp`（11 个 TEST，黑盒，仅 include `<cxx14/chrono/chrono.hpp>` / `<cxx14/type_traits/type_traits.hpp>`）：

| TEST | 覆盖 |
|---|---|
| `ChronoConst.DurationObserversOnConstObject` | const 对象/引用/指针 → `count()`（4 种 rep） |
| `ChronoConst.DurationArithmeticOnConstObject` | const 对象一元/二元算术、比较（含跨周期） |
| `ChronoConst.DurationConversionsFromConstObject` | const 实参 cast/隐式转换/拷贝构造/const 左值赋值 |
| `ChronoConst.TimePointObserversOnConstObject` | const time_point → `time_since_epoch()`、min/max |
| `ChronoConst.TimePointArithmeticOnConstObject` | const time_point 加减/比较/cast/安全隐式转换 |
| `ChronoConst.ClockConversionAcceptsConstTimePoint` | `to_time_t(const time_point&)`、`now()` 结果绑定 const（含 steady 能力宏守卫） |
| `ChronoConst.MemberFunctionCvAndReturnTypes` | 成员函数指针精确签名（const/返回/无 ref 限定、单 const 重载） |
| `ChronoConst.FreeAndClockFunctionConstParameters` | 自由运算符/cast/时钟函数的 const 引用形参函数指针精确签名 |
| `ChronoConst.ConstObjectTraitMatrix` | const 对象可构造/可赋值边界（const 左值不可赋值） |
| `ChronoConst.CommonTypeAcceptsConstObject` | const 对象进 `common_type`（2 元/3 元） |

命令（桌面 tmp 构建目录，串行执行）：

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/chrono-atomic-tuple \
      -B /home/wpx/桌面/tmp/chrono-111-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/chrono-111-build -j4
ctest -L cxx14_module_chrono           # 9/9 PASS（新增 const_test 在内）
ctest                                  # 248/248 PASS
python3 tools/test_purity.py --repo . --module chrono --gate   # 8/8 PASS
python3 tools/run_negative_tests.py --repo . --module chrono   # 19/19 PASS
```

| 项 | 结果 |
|---|---|
| 构建 | 全量目标构建 PASS |
| `ctest -L cxx14_module_chrono` | **9/9 PASS**（含新增 `cxx14_test_unit_chrono_const_test`） |
| 全量 `ctest` | **248/248 PASS** |
| 测试纯净度门禁（module chrono） | **8/8 PASS**（新增 TU 走 GLOB 自动注册：gtest TU 9 个、负向 19 个） |
| 负向用例（module chrono） | **19/19 PASS** |
| 新 TU 自身告警 | g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 条自身告警**（gtest 头告警由项目 `-isystem` 隔离） |

## 4. P1 / P2 登记（本轮不修）

| # | 项 | 等级 | 说明 / 依据 |
|---|---|---|---|
| 1 | `constexpr` / literal type 缺失（交叉族） | **P1** | 参考 `<chrono>` 66 处、`<ratio>` 76 处 `constexpr`；cxx14 宏展开为空/`const`。影响：`const seconds g(1)` 不能常量初始化、`constexpr auto d = seconds(1)` 不可用、`is_literal_type<duration<int>>` 为 false（std 为 true）。属 **constexpr 属性族**，按 1.1.1 分族计划不在本轮回改；`ratio::num/den` 因是 `static const` 整型常量表达式，常量用法（数组界、`static_assert`）仍可用（矩阵 `pos_const_ratio_num`） |
| 2 | const 专项回归测试缺口 | P2 | 1.1.0 无 const 对象/const 成员的专项测试；本轮新增 `const_test.cpp` 固化（**已修**） |
| 3 | 契约文件未登记 const 维度 | P2 | `docs/test-contract/chrono.md` 无 const 审计行；本轮以本文档承载，未改契约（写范围限定 `docs/验证/1.1.1/chrono.md`） |
| 4 | `duration` 默认构造的 trivial / nothrow 元数据 | P2 | 参考 `constexpr duration() = default`（REF `chrono:252`）；cxx14 为用户提供零初始化 ctor（B 类、契约 #11 已登记）⇒ `is_trivially_default_constructible` / `is_nothrow_default_constructible` / `is_literal_type` 与 std 不同；**不影响 const 调用面**，属 trivial/constexpr 交叉族，登记 |
| 5 | `is_steady` 的继承形态 | P2 | 参考为 direct `static constexpr bool`（REF `chrono:728/763`），cxx14 经 `__clock_steady_flag<bool>` 模板基类提供 `static const bool`（历史 ODR 修复，契约 #38）；取址类型 `const bool*`、值、`sizeof`/`is_empty`/`is_standard_layout` 均一致（签名对拍 `is_steady_addr_type`），仅不是 constexpr 且多一个公开空基类 |

**明确不列 P0 的理由**：C++14 要求 const 可用的接口（`count()`、`time_since_epoch()`、全部 const 引用形参的算术/比较/cast/时钟转换）在 cxx14 全部可用；C++14 禁止的 const 用法（const 对象改写、隐式转 rep/bool/int、volatile 调用非 volatile 成员）在 cxx14 全部同样被拒。不存在「非 const 可用而 const 不可用」的接口，故无 P0 可修。

## 5. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/chrono/const_test.cpp` | **新增**：11 个 TEST，const 成员/const 对象/const 引用/const 指针/const 形参签名/const 错误边界/traits/common_type 回归 |
| `docs/验证/1.1.1/chrono.md` | **新增**：本验证报告 |
| `include/cxx14/chrono/*` | **无改动**（const 族 P0 = 0，无可诚实修复项） |

基线 `11c465f3`；分支 `ver111/chrono-atomic-tuple`；不 push。
