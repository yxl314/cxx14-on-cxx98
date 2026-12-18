# 1.1.4 utility：explicit / safe-bool / 隐式转换 / move-only 审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（explicit / safe-bool / 隐式转换 / move-only） |
| 模块 | utility（公开头 `include/cxx14/utility/utility.hpp`、`index_sequence.hpp`；`pair`/`make_pair` 实体在容器支撑层 `include/cxx14/detail/container/pair.hpp`，公开入口为 utility，见契约「实现归属说明」） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/utility` / `ver114/utility`（基于 1.1.3 `4a0f6002`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`<utility>`、`bits/stl_pair.h`、`bits/stl_iterator_base_types.h` |
| 审计维度 | 构造 arity / 默认实参越权、explicit 与隐式转换构造/赋值、std::pair 互操作、safe-bool（无隐式 bool/int/指针转换）、move-only 元素经 tag 载体的构造/移动/解引用/交换/互操作、make_pair 推导与载体边界、C++14 花括号/`nullptr` 显式性 |
| 结论 | **P0 × 1 类（已修复）**：**pair 构造 SFINAE 默认实参越权**——6 处 `enable_if<...,int>::type* = 0` 形参的默认值 `0` 是空指针常量，令 C++14 明确禁止的多参调用（`pair<movable,movable>(tag,tag,(int*)0/0)`、`pair<movable,int>(tag,5,(int*)0)`、`pair<int,movable>(5,tag,(int*)0)`、`pair<long,long>(pair<short,short>,0/(int*)0)`、`pair<long,long>(std::pair<short,short>,0/(int*)0)`）在 1.1.3 可编译（8 形态实测）；修复：改为类类型默认实参 `detail::__pair_ctor_pass = detail::__pair_ctor_pass()`（与 tuple 1.1.3 同因同治），合法调用零改动、越权全部拒绝。P1/B = 4 类（转发显式元素构造、pair 显式 tag 移动/C++98 copy-init、pair 右值转换构造、互操作统一隐式与 make_pair tag 结果）；P2 = 2（测试缺口→本轮补；契约 B 注记待同步） |
| 源码改动 | `include/cxx14/detail/container/pair.hpp` **+28 / −6 行**：新增 `detail::__pair_ctor_pass`；6 处构造 SFINAE 形参由 `int* = 0` 改为类类型默认实参（`include/cxx14/utility/**` 本体无改动） |
| 测试 | 新增 `tests/unit/utility/conversion_safety_test.cpp`（6 TEST，纯 C++98，GLOB 自动注册；g++-4.4/4.8/5/7/9/15 + clang++-22 语法通过） |
| 结果 | utility 单元 11/11 PASS（新增 TU 6/6）；全量 ctest **308/308 PASS**；utility 负向 12/12 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 明确禁止的 explicit/隐式转换/多参构造在 cxx14 可编译；C++14 合法的 explicit/隐式转换/move-only 用法在 cxx14 不可用；trait 与可调用性矛盾。**默认实参越权**（`enable_if<...,int>::type* = 0` 接受尾随 `0`/指针）按 1.1.3 tuple/chrono 先例判 P0：C++14 标准与参考实现均无多参构造，多参调用属「明确禁止却可调用」。
  - **P1/B**：已登记的 C++98 载体边界（pair 转发入口以 tag 三形态覆盖、`不伪造 T&&`、显式 tag 移动、C++98 copy-init 需可访问拷贝构造、互操作统一隐式、make_pair 按值形参 K2）。
  - **P2**：文档化边界/测试/契约缺口、C++14 语言模式下才出现的语法差异。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记载体边界；C = C++98 不提供（pair piecewise 构造）；N/A = 无此维度（utility 公开类型无 safe-bool 转换运算符）。
- **对照方式（四轨）**
  1. **C++98 目标档编译矩阵**：52 用例 ×（std g++-15 + vendored GCC 6.4 oracle vs cxx14 g++-4.4/4.8/15/clang++-22 + cxx14 C++14 模式 g++-15）；P0 越权 8 用例另测 g++-5/7/9 与 1.1.3 基线前后对照；
  2. **C++14 语法矩阵**：27 用例（花括号/`nullptr`/列表初始化 narrowing）×（g++-15、clang++-17、clang++-22）vs GCC 6.4 oracle；
  3. **转换 trait 探针**：`is_constructible`/`is_convertible`（构造 arity、隐式/显式转换、safe-bool、tag 显式移动）；
  4. **C++98 运行期压测**：新增测试 TU 6 TEST（构造/转换/`get`/比较/移动/交换/互操作）。
- **探针位置**（桌面 tmp、不入库）：
  - `/tmp/util114/matrix/matrix_final.txt`：C++98 矩阵 52 用例（F=8 P0 修复、B=8 文档化 B、P=36 parity）；
  - `/tmp/util114/matrix14/matrix14.txt`：C++14 花括号/`nullptr` 矩阵 27 用例；
  - `/tmp/util114/p0/case_*.cpp`：P0 越权 7 形态前后对照（另一形态 `interop_zero` 由矩阵 BASE 校验覆盖）；
  - `/tmp/util114/traits98.cpp`：cxx14 目标档转换 trait 值。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **1 类（已修复）** | **pair 构造默认实参越权**：tag 转发构造（tag+tag / tag+值 / 值+tag）的 `int* = 0` SFINAE 形参、隐式/显式转换构造的二参 `int* = 0`、std::pair 互操作构造的二参 `int* = 0`，共 6 处；越权 `0`/`(int*)0` 尾随实参可编译（1.1.3 基线 8 形态 ACCEPT）。修复后 8 形态在 g++-4.4/4.8/5/7/9/15 + clang-22 与 C++14 模式全部 REJECT（与 std 同拒）；合法 2 参/1 参构造与 SFINAE 保持 |
| P1/B | 4 类（7 行） | ① 转发构造的显式元素转换：`pair<explicit_elem,int> p(1,2)`、`pair<movable,explicit_elem>(tag,2)` 等（C++14 转发 explicit 分支）→ cxx14 经二参 `const T1&` 构造不可显式转换；② pair `tag<pair>` 显式移动：`pair<...> q = cxx14::move(p)` 拷贝初始化拒绝（C++14 `pair(pair&&)` 隐式；直接初始化可用）；③ C++98 copy-init 边界：`pair<mo,int> p = cxx14::make_pair(cxx14::move(m),5)`、`= std::pair<tag<mo>,int>`（移动语义，直接初始化可用）；④ pair 右值转换构造：`pair<mo,long> q(cxx14::move(pair<mo,int>))` / `pair<const mo,int>`（C++14 `pair(pair<U1,U2>&&)`）→ 不可用；另互操作统一隐式（#12）与 make_pair(tag) 返回 `pair<tag<T>,U>` 载体（#21/K2）、C++14 花括号 narrowing |
| P2 | 2 | ① 1.1.4 专项测试缺口 → **本轮补** `conversion_safety_test.cpp`（6 TEST）；② 契约/文档需同步：pair 构造 arity 防护（与 tuple 1.1.3 同类）、#3/#5/#6/#9-#11/#12/#21/#25 的 B 注记（转发显式转换、显式 tag 移动、右值转换、互操作隐式、make_pair tag 结果） |
| C / N/A | 2 | C：pair 的 piecewise 构造不提供（分类 C，既有负向 `pair_piecewise_ctor_not_provided.cpp`）；N/A：utility 公开类型（pair / piecewise_construct_t / integer_sequence）无 `operator bool`/safe-bool 转换（按「不得有隐式 bool」审计） |

## 3. P0 详情与修复

### 3.1 现象（1.1.3 基线 `4a0f6002`）

`pair` 的 SFINAE 约束形参写成 `typename enable_if<cond, int>::type * = 0`（6 处）。默认值 `0` 是空指针常量，调用方可额外传入 `0`、`(int*)0` 等满足 `int*` 形参，于是 C++14 明确不存在的多参构造被接受：

| 越权调用（C++14 均 ill-formed） | std GCC 6.4 | 1.1.3 基线 | 1.1.4 修复后 |
|---|---|---|---|
| `pair<movable,movable> p(cxx14::move(a), cxx14::move(b), (int*)0)` | REJECT | **ACCEPT** | REJECT |
| `pair<movable,movable> p(cxx14::move(a), cxx14::move(b), 0)` | REJECT | **ACCEPT** | REJECT |
| `pair<movable,int> p(cxx14::move(a), 5, (int*)0)` | REJECT | **ACCEPT** | REJECT |
| `pair<int,movable> p(5, cxx14::move(a), (int*)0)` | REJECT | **ACCEPT** | REJECT |
| `pair<long,long> p(pair<short,short>(1,2), (int*)0)` | REJECT | **ACCEPT** | REJECT |
| `pair<long,long> p(pair<short,short>(1,2), 0)` | REJECT | **ACCEPT** | REJECT |
| `pair<long,long> p(std::pair<short,short>(1,2), (int*)0)` | REJECT | **ACCEPT** | REJECT |
| `pair<long,long> p(std::pair<short,short>(1,2), 0)` | REJECT | **ACCEPT** | REJECT |

（C++14 花括号形态同样越权：`pair<long,long> p = {pair<short,short>(1,2), (int*)0}`、`pair<movable,movable> p{MOV(a), MOV(b), 0}` 等，见 §4.2。）

### 3.2 修复（1.1.4）

`include/cxx14/detail/container/pair.hpp`：

- 新增 `detail::__pair_ctor_pass`（空类，与 tuple 1.1.3 `detail::__tuple_ctor_pass` 同因同治，注释说明原因与覆盖编译器档）；
- 6 处构造 SFINAE 形参 `typename enable_if<cond,int>::type* = 0` 改为 `typename enable_if<cond, detail::__pair_ctor_pass>::type = detail::__pair_ctor_pass()`：
  1. `pair(const tag<U1>&, const tag<U2>&)`；
  2. `pair(const tag<U1>&, param(T2))`；
  3. `pair(param(T1), const tag<U2>&)`；
  4. 隐式转换 `pair(const pair<U1,U2>&)`；
  5. 显式转换 `explicit pair(const pair<U1,U2>&)`；
  6. `pair(const std::pair<U1,U2>&)` 互操作构造。

**为何有效**：合法调用由默认实参 `__pair_ctor_pass()` 填充（零改动）；越权调用中的 `0`/`(int*)0`/整数均不能转换为空类 → 重载不可行（与 std 同拒）；约束不满足时 `enable_if<false, __pair_ctor_pass>::type` 仍缺失 → 在模板实参替换阶段 SFINAE 掉（保持 `pair<NonCopy,int>` 等既有约束）。`__pair_ctor_pass` 是 detail 内部名（保留名约定），普通用户调用无法命名。

### 3.3 语义与证据

- **越权 8 形态**：1.1.3 基线全部 ACCEPT（`/tmp/util114/p0/` 直接对照 7 形态 + 矩阵 BASE 校验第 8 形态）；修复后 std 同拒，且 g++-4.4/4.8/5/7/9/15 + clang-22 + cxx14 模式全部 REJECT；C++14 花括号越权 4 形态（`pl_extra_*`）全部 REJECT。
- **合法调用零回归**：tag 两参 / tag+值 / 值+tag、隐式/显式转换构造、std::pair 互操作、二参标准转换、`make_pair`、`get`、move-only tag 构造/移动/交换/互操作全部 ACCEPT（矩阵 36 项 parity + 新增 TU 6/6）。
- **SFINAE 保持**：既有 `pair_test`/`pair_tag_test`/`exchange_test`/`make_pair_test` 在 g++-4.4/4.8 语法通过、g++-15 运行通过（`pair<NonCopy,int>` 拷贝/赋值不可用等约束不变）；`is_constructible` 否证探针（3 参 tag/转换/互操作）均为 0，合法构造为 1。
- **C++14 模式**：`-std=c++14` 下 8 越权形态与 4 列表越权形态同样拒绝，合法花括号构造（`pair<int,int> p = {1,2}`、`get` 等）保持。

## 4. 审计矩阵

### 4.1 C++98 目标档（52 用例；std GCC 6.4 oracle vs 4 编译器 + cxx14m）

| 类别 | 用例数 | 结果 | 说明 |
|---|---|---|---|
| **F：P0 默认实参越权（已修复）** | 8 | 修复后 std/cxx 全 REJECT；1.1.3 基线全 ACCEPT（7 编译器） | `f_tagtag_*`/`f_tagval_*`/`f_valtag_*`/`f_conv_*`/`f_interop_*` |
| **B：文档化 tag 载体边界** | 8 | std ACCEPT / cxx REJECT（全编译器一致） | §6.2 |
| **P：parity** | 36 | 与 std 逐项一致（含 4 参/3 参天然拒绝、make_pair 显式转换 parity） | 合法构造/转换/`get`/safe-bool/move-only 直接形态/互操作 |

**关键 parity 用例（节选）**：

| # | 用例 | std GCC 6.4 | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `pair<short,short>`→`pair<long,long>` 隐式转换（`=` 与直接） | ACC | ACC | A | `l_conv_implicit_copyinit`/`l_conv_direct`；`PairImplicitAndExplicitConversions` |
| 2 | `pair<int,int>`→`pair<explicit_elem,int>` 直接/拷贝初始化 | ACC / REJ | ACC / REJ | A | `l_conv_explicit_*`；trait `is_convertible=0`、`is_constructible=1` |
| 3 | `std::pair<short,short>`→`pair<long,long>` 直接/拷贝初始化 | ACC | ACC | A（B 扩展 #12） | `l_interop_*`、`l_make_pair_conv_implicit` |
| 4 | 二参标准转换 `pair<int,int>(1.5, 2.5)` | ACC | ACC | A | `l_2arg_conv` |
| 5 | `make_pair(1, 2.5)` / const decay / 隐式转换成 `pair<long,long>` | ACC | ACC | A | `l_make_pair`、`l_make_pair_conv_implicit`、`m_mk_tag_copyable` |
| 6 | `get` 左值/const/右值 tag/按类型（含写穿与 rvalue） | ACC | ACC | A | `g_get0_*`/`g_get_bytype`；`PiecewiseAndTupleAccessConversions` |
| 7 | pair safe-bool：`pair→bool`、`pair→int`、`if (pair)`、`piecewise←int` | 全 REJ | 全 REJ | A（否定） | `r_pair_*`、`r_pw_from_int`；`NoImplicitBoolOrValueConversions` |
| 8 | `piecewise_construct_t = piecewise_construct` 拷贝 | ACC | ACC | A | `r_pw_copy` |
| 9 | 4 参 `pair(tag,tag,0,0)`、3 参 `pair<int,int>(1,2,0)` | REJ | REJ | A（否定） | `f_four_args`/`f_three_ints`（基线即拒，非越权面） |
| 10 | `make_pair` 显式元素直接构造 `pair<explicit_elem,int>(make_pair(1,2))` | ACC | ACC | A | `b_explicit_elem_make_pair`（两类均经显式转换直接初始化） |

### 4.2 C++14 语法矩阵（27 用例；g++-15 / clang++-17 / clang++-22 vs GCC 6.4）

| 类别 | 用例数 | 结果 |
|---|---|---|
| 花括号构造/列表初始化合法形态（`= {1,2}`、`{1,2}`、`= {}`、`= {s}`、显式转换列表、`= {nullptr,nullptr}`、`get`/piecewise 列表等） | 20 | **P：全 parity** |
| 花括号越权（`= {s, (int*)0}`、`= {s, 0}`、`= {MOV(a), MOV(b), 0}`、`{MOV(a), MOV(b), (int*)0}`） | 4 | **F：修复后全 REJECT**（std 同拒） |
| 显式转发直接列表：`pair<explicit_elem,int> p{1,2}` | 1 | **B**：std ACC / cxx REJ（§6.1） |
| 互操作统一隐式：`pair<explicit_elem,int> p = {std::pair<int,int>(1,2)}` | 1 | **B（反向）**：std REJ / cxx ACC（契约 #12 统一隐式） |
| 列表 narrowing：`pair<int,int> p = {1.5, 2}` / `pair<long,long> p = {1.5, 2}` | 2 | **B/P2**：std ACC；cxx g++-15/Clang-22 REJ（参数 `const int&` 列表窄化），Clang-17 ACC；C++98 目标 `(1.5, 2)` ACC 与 std 同 |

## 5. safe-bool 矩阵

| # | 项 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | `is_convertible<pair<int,int>, bool>` | false | false | A | `NoImplicitBoolOrValueConversions`；trait 探针 |
| 2 | `pair→int` / `const int&` / `int*` / `void*` | 全 false | 全 false | A | 同上 |
| 3 | `bool b = pair;` / `if (pair)` | 拒绝 | 拒绝（与 std 同） | A（否定） | 矩阵 `r_pair_to_bool`/`r_pair_if`/`r_pair_to_int` |
| 4 | `piecewise_construct_t → bool/int`、`is_constructible<piecewise_construct_t,int>` | false | false | A | 同上；`PiecewiseAndTupleAccessConversions` |
| 5 | `tag<T> → bool`（`tag<int>`/`tag<tag_movable>`） | —（cxx14 载体） | false | B（载体） | 同上 |
| 6 | 布尔语义：比较运算返回 `bool`，可 `if`/`bool b = a < b` | 一致 | 一致 | A | `NoImplicitBoolOrValueConversions` |
| 7 | 类型自身 `operator bool` / safe-bool 成员 | 无 | 无 | N/A（审计确认） | 源码对照（`pair.hpp`/`utility.hpp`/`index_sequence.hpp` 无转换运算符） |

## 6. move-only 矩阵

### 6.1 隐藏/显式转换与转发入口（B 类）

| # | 用例 | std GCC 6.4 | cxx14 | 等级 | 说明 |
|---|---|---|---|---|---|
| 1 | `pair<explicit_elem,int> p(1, 2)`（显式元素构造经转发构造） | ACC | REJ | **B/P1** | C++14 转发 `pair(U1&&,U2&&)` 的 explicit 分支；cxx14 非 tag 实参走 `param(T1)=const T1&` 二参构造（拷贝初始化形参不启用显式构造）。分类 `tuple-pair-rvalue-b`（转发入口以 tag 三形态覆盖、不伪造 `T&&`） |
| 2 | `pair<movable,explicit_elem> p(cxx14::move(m), 2)`（tag+显式转换值） | ACC | REJ | **B/P1** | 同 #1（值侧元素显式转换） |
| 3 | `pair<explicit_elem,int> p{1, 2}`（C++14 直接列表） | ACC | REJ | **B/P1** | 同 #1（列表直接初始化） |
| 4 | `pair<explicit_elem,int> p = {std::pair<int,int>(1,2)}`（C++14 列表） | REJ | ACC | **B（反向，#12）** | std::pair 互操作构造统一隐式（1.1.0 分类 #12 已登记「implicit/explicit 细分无法忠实表达」） |

### 6.2 move-only 元素经 pair 载体（正向 A / B 边界）

| # | 用例 | std GCC 6.4 | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 5 | `pair<move_only,int>` tag+值 / tag+tag / 值+tag 构造 | ACC（右值） | ACC（tag） | A（B 载体） | `m_mo_tagval`/`m_mo_tagtag`；`PairTagMoveAndMoveOnlyElements` |
| 6 | 直接初始化 tag 移动构造 `pair<mo,int> q(cxx14::move(p))`、tag 移动赋值 `q = cxx14::move(p)` | ACC | ACC | A（B 载体） | `m_mo_direct_move`/`m_mo_tag_assign` |
| 7 | 右值 `get`（索引/按类型）直接消费 move-only 元素 | ACC | ACC | A（B 载体） | `m_mo_get0_direct`/`m_mo_get_bytype_direct` |
| 8 | `pair<mo,int>` 成员/自由 `swap`、`exchange(pair&, tag)` | ACC | ACC | A（B 载体） | `m_mo_swap`；新 TU `PairTagMoveAndMoveOnlyElements` |
| 9 | `pair<const move_only,int>` 由 tag 就地构造（map value_type 形态） | ACC | ACC | A（B 载体） | `m_mo_const_elem` |
| 10 | `std::pair<tag<mo>,int>` 载体直接初始化 `pair<mo,int>`（#12） | ACC（同型） | ACC | A（B 载体） | `m_mo_interop_direct` |
| 11 | `pair<mo,int> p(cxx14::make_pair(cxx14::move(m), 7))`（直接初始化消费 tag 对） | ACC | ACC | A（B 载体） | `m_mo_make_pair_direct`；新 TU |
| 12 | make_pair(tag, value) 结果类型为 `pair<tag<T>, U>` 载体 | —（std 为 `pair<T,U>`） | `pair<tag<T>,U>` | **B（#21）** | `PairMoveOnlyCarrierBoundaries`（`same_type` 锁定）；可拷贝 tag 类型 copy-init 消费可用（`m_mk_tag_copyable`） |
| 13 | **copy-init** `pair<movable,int> q = cxx14::move(p)` / `pair<mo,int> q = cxx14::move(p)` | ACC | REJ | **B/P1** | pair `tag<pair>` 移动构造为显式（避免容器 `insert(pos, tag<value_type>)` 重载争抢，pair.hpp 注释；直接初始化/赋值可用） |
| 14 | **copy-init** `pair<mo,int> p = cxx14::make_pair(cxx14::move(m),5)`、`= std::pair<tag<mo>,int>` | ACC | REJ | **B/P1** | ① make_pair 返回 `pair<tag<mo>,…>` 为异型 → 转换构造产生临时量，C++98 拷贝初始化要求可访问拷贝构造（move-only 拷贝私有）；② C++98 同源 copy-init 限制（move 契约 #4）；直接初始化可用 |
| 15 | **右值转换构造** `pair<mo,long> q(cxx14::move(pair<mo,int>))`、`pair<const mo,int>` | ACC | REJ | **B/P1** | C++14 `pair(pair<U1,U2>&&)` 转换移动构造；cxx14 转换构造只接收 `const pair<U1,U2>&`（复制），move-only 元素不适用；同型移动由 tag 载体覆盖 |
| 16 | `pair<mo,int>` 拷贝特殊成员 / `is_move_constructible`/`is_move_assignable` | 拷贝不可用；move 可用 | 拷贝不可用；`is_move_*`=false（C++98 tag 载体） | A / B | 1.1.3 已登记 P1-5（2 项 mask）；1.1.4 复核不变 |
| 17 | `make_pair(move_only_lvalue)`（无 tag） | — | 拒绝 | B（K2） | 既有负向 `make_pair_move_only_rejected.cpp` 保持 PASS；tag 形式 `make_pair(cxx14::move(m),…)` 可用（#11/#12） |

## 7. P0 判定依据

- **C++14 明确禁止却可调用**：6 处 pair 构造 SFINAE 默认形参 `int* = 0` 接受 `0`/`(int*)0` 尾随实参，产生 8 类多参调用（C++98 档 8 形态 + C++14 花括号 4 形态），std 全部拒绝 → 符合 1.1.3 tuple/chrono「默认实参越权」P0 判据；已按既定类类型默认实参模式修复，越权全拒、合法零回归、SFINAE 与老编译器档保持。
- **explicit / 隐式转换**：转换构造的隐式/显式分支、二参标准转换、std::pair 互操作、`make_pair`、`piecewise_construct_t` explicit 默认构造均与 GCC 6.4 一致；差异仅落在已登记转发/tag/互操作载体（B/P1）。
- **safe-bool**：无任何隐式 bool/int/指针/元素转换；布尔语义仅经显式比较运算。
- **move-only**：move-only 元素在 pair 的 tag 载体正向路径（构造/直接移动/赋值/`get`/`swap`/`exchange`/互操作/make_pair 直接消费/`const` 元素）全部可用；与 C++14 的差异全部落在已登记 C++98 载体边界（显式 tag 移动、copy-init 需可访问拷贝构造、转发/右值转换未伪造、K2、#12 统一隐式），不构成新缺陷。
- **`include/cxx14/utility/**` 本体无 P0**（无转换运算符、无默认实参 SFINAE 形参）；本轮修复位于 pair 实现支撑层 `detail/container/pair.hpp`（契约「实现归属说明」：pair 公开入口属 utility）。

## 8. P1 / B 登记（本轮未改）

| # | 差异 | C++14（GCC 6.4） | cxx14 | 结论/原因 | 证据 |
|---|---|---|---|---|---|
| P1-1 | 转发构造的显式元素转换（`pair<explicit_elem,int>(1,2)`、tag+显式值、直接列表 `{1,2}`） | 接受（转发 ctor explicit 分支） | 拒绝（非 tag 实参走 `const T1&` 二参构造） | 分类 `tuple-pair-rvalue-b`：pair 右值/转发入口以 tag 三形态覆盖、不伪造 `T&&`；C++98 二参 `param(T1)` 形参拷贝初始化不启用显式构造 | `b_explicit_elem_forward`/`b_explicit_elem_mixed`；C++14 矩阵 `pl_explicit_elem_direct_list` |
| P1-2 | pair `tag<pair>` 移动构造显式：`pair<...> q = cxx14::move(p)` 拷贝初始化拒绝 | `pair(pair&&)` 隐式 → 拷贝初始化接受 | 拒绝（显式）；直接初始化/赋值可用 | pair.hpp 注释：显式避免容器 `insert(pos, tag<value_type>)` 与 `insert(pos, const value_type&)` 争抢；1.1.3 B（#9/#13/#25）；C++98 tag 移动以显式入口为约定 | `b_pair_move_copyinit`/`b_mo_move_copyinit`；新 TU `is_convertible<tag<pair>, pair>=0` |
| P1-3 | C++98 copy-init 边界：`pair<mo,int> p = cxx14::make_pair(cxx14::move(m),5)` / `= std::pair<tag<mo>,int>` | 接受 | 拒绝（直接初始化可用） | ① make_pair(tag) 返回 `pair<tag<T>,U>`，异型转换需临时量 → C++98 copy-init 需可访问拷贝构造（move 契约 #4）；② #12/#21 B | `b_mk_mo_copyinit`/`b_interop_mo_copyinit`；新 TU 直接形态正例 |
| P1-4 | 右值转换构造：`pair<mo,long> q(cxx14::move(pair<mo,int>))`、`pair<const mo,int>` | 接受（`pair(pair<U1,U2>&&)`） | 拒绝（转换构造仅 `const pair<U1,U2>&`；同型移动由 tag 覆盖） | 分类 `tuple-pair-rvalue-b`；契约 #5/#6 仅列 const& 转换；move-only 跨类型 pair 转换需 tag 感知入口（未伪造） | `b_conv_move_mo`/`b_conv_move_const_mo` |
| P1-5 | std::pair 互操作构造统一隐式（`pair<explicit_elem,int> p = {std::pair<int,int>(…)}`：std 拒 / cxx 接受；`= std::pair` 显式分支同） | 显式转换时拒绝 | 接受（统一隐式） | 契约 #12 B：C++98 无法忠实表达 implicit/explicit 细分（且 is_convertible 按值探针硬错） | C++14 矩阵 `pl_interop_explicit_list`（B 反向） |
| P1-6 | `make_pair` 对 tag 实参返回 `pair<tag<T>, U>`（按值形参 + decay 不剥 tag）；move-only 左值实参不可用 | `pair<T,U>`（转发引用） | `pair<tag<T>,U>`；左值 move-only 拒绝（K2） | 契约 #21 B/K2（C++98 无转发引用）；tag 结果可直接转换消费；负向 `make_pair_move_only_rejected.cpp` 保持 | `PairMoveOnlyCarrierBoundaries`；`b_mk_mo_copyinit` |
| P1-7 | C++14 列表 narrowing：`pair<int,int> p = {1.5, 2}` / `pair<long,long>` | 接受（转发 ctor 形参为 `double&&`） | g++-15/Clang-22 拒绝（实参→`const int&` 列表窄化）；Clang-17 接受；C++98 目标 `(1.5,2)` 接受 | 仅 C++14 语言模式语法；C++98 目标无列表初始化；编译器实现差异（Clang-17 vs 22） | C++14 矩阵 `pl_narrowing_list*` |

## 9. P2（本轮处置 / 登记）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 1.1.4 explicit/safe-bool/隐式转换/move-only 专项测试缺口（既有测试未覆盖构造 arity 防护、显式/隐式转换分支、safe-bool 缺失、move-only 元素经 pair 载体的直接形态与 B 边界、`get` 右值消费） | **本轮修复**：新增 `tests/unit/utility/conversion_safety_test.cpp`（6 TEST） |
| P2-2 | 契约/文档需同步：① pair 构造 arity 防护（与 tuple 1.1.3 P0① 同类）；② #3/#5/#6/#9-#11/#12/#21/#25 的 B 注记（转发显式转换、显式 tag 移动、右值转换、互操作统一隐式、make_pair tag 结果）；③ `pair<explicit_elem,int>(1,2)` 类转发显式转换应作为 B 边界明示 | 写范围外（`docs/test-contract/`、分类文档），记录于 §6/§8 供后续契约修订 |

## 10. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/detail/container/pair.hpp` | 修改 | 新增 `detail::__pair_ctor_pass`；6 处构造 SFINAE 形参改类类型默认实参（+28/−6） |
| `tests/unit/utility/conversion_safety_test.cpp` | 新增 | explicit/safe-bool/隐式转换/move-only 专项测试（6 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.4/utility.md` | 新增 | 本报告 |

`include/cxx14/utility/**`（utility.hpp / index_sequence.hpp）**无改动**。

## 11. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| utility 单元 | `ctest -R unit_utility`（构建 `-j3`、测试串行） | **11/11 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **308/308 PASS** |
| utility 负向 | `python3 tools/run_negative_tests.py --repo . --module utility` | 12/12 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module utility --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module utility` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=827 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |
| 新增测试/既有 pair 测试跨编译器语法 | g++-4.4/4.8/5/7/9/15、clang++-22 `-std=c++98 -fsyntax-only` | 全部 OK |
| C++98 编译矩阵 | `/tmp/util114/matrix/matrix_final.txt`（52 用例） | 0 非预期偏离（F=8 修复、B=8、P=36） |
| C++14 语法矩阵 | `/tmp/util114/matrix14/matrix14.txt`（27 用例 × g++-15/clang-17/22） | 0 非预期偏离（F=4、B=4、P=19） |
| P0 越权前后对照 | `/tmp/util114/p0/case_*.cpp` + 矩阵 BASE 校验 | 1.1.3 基线 8 形态 ACCEPT → 1.1.4 全 REJECT（7 编译器） |

构建目录：`/home/wpx/桌面/tmp/utility-114-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j3`，串行 ctest）。

## 12. 复现（关键探针）

```sh
WT=/home/wpx/桌面/tmp/cxx14-114-worktrees/utility
BASE=/home/wpx/桌面/tmp/cxx14-113-worktrees/utility/include   # 1.1.3 基线 pair.hpp
G64="-nostdinc++ -I $WT/third_party/gcc-6.4/include/c++/6 \
     -I $WT/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6"

# 1) P0 越权前后对照：8 形态 1.1.3 基线 ACCEPT → 1.1.4 REJECT（std 同拒）
for f in /tmp/util114/p0/case_*.cpp; do
  g++-15 -std=c++14 -I $BASE -c $f -o /tmp/x.o && echo "base ACCEPT: $f"
  g++-15 -std=c++14 -I $WT/include -c $f -o /tmp/x.o || echo "fixed REJECT: $f"
done

# 2) C++98 编译矩阵（52 用例；含 1.1.3 基线校验与 g++-4.4/4.8/5/7/9/15 + clang-22 + cxx14m）
python3 /tmp/util114/matrix.py    # 结果见 /tmp/util114/matrix/matrix_final.txt

# 3) C++14 花括号/nullptr 矩阵（27 用例 × g++-15/clang-17/22）
python3 /tmp/util114/matrix14.py  # 结果见 /tmp/util114/matrix14/matrix14.txt

# 4) 新增测试 + 既有 pair 测试老编译器语法检查
for CC in g++-4.4 g++-4.8 g++-5 g++-7 g++-9 g++-15 clang++-22; do
  $CC -std=c++98 -I $WT/include -I $WT/tests -I $WT/third_party/googletest/include \
      -fsyntax-only $WT/tests/unit/utility/conversion_safety_test.cpp
done
```
