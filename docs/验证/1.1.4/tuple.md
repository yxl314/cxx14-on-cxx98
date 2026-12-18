# 1.1.4 tuple：explicit / safe-bool / 隐式转换 / move-only 属性审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（explicit / safe-bool / 隐式转换 / move-only） |
| 模块 | tuple（公开头 1 个：`include/cxx14/tuple/tuple.hpp`；pair 的 tuple 互操作按契约 #27 交叉复核，pair 本体属 utility 模块） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/tuple` / `ver114/tuple`（基于 1.1.3） |
| 基线 | `4a0f6002`（1.1.3 集成合并；tag `1.1.3`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/tuple`（条件 explicit 的 `_TC`/`_TMC` 双分支实现）；宿主 C++14 标准库（g++-15）作语义 oracle |
| 审计维度 | 逐元素/转发/转换 copy/转换 tag/pair 互操作构造的条件 explicit（C++14 [tuple.cnstr]/2-13）、隐式转换方向与引用元素绑定、列表初始化、元数严格性、safe-bool（转换运算符缺失）、move-only（tag 载体）元素语义、explicit 元素直接初始化 |
| 结论 | **P0 × 2 类（已修复）**：① **条件 explicit 缺失**——转换 copy/tag 构造、pair 构造、逐元素/转发构造全部按「恒非 explicit / 恒 explicit」近似，导致 C++14 非法隐式转换可编译（`tuple<E> t = make_tuple(1)`、`= make_pair(1,2)`、`= 1`、`= cxx14::move(a)` 等 19 例）且 C++14 合法直接初始化不可用（`tuple<E> t(make_tuple(1))`、`t(1)`、`tuple<E,E> t(1,2)`、`t(pair)`）；② **引用元素隐式绑定/列表初始化缺陷**——`tuple<int&> t = x` 被拒、`tuple<const int&> t = x` 绑定到按值形参副本（悬垂）、`tuple<int,int> t = {1,2}` 等 C++14 列表初始化被拒（elementwise explicit 竞争）。修复：条件 explicit 双分支 + hybrid 逐元素构造 + 通用 `_Head_base` 直接初始化 + tag 透传；**同时修复 K7-C**（`is_constructible<tuple<int,int>, int>` 1→0）。P1 = 0；P2 = 4（混合「非 const 引用元素 + 仅显式可转换元素」直接/列表初始化残留；tag 拷贝初始化 move-only；std-like move-only C++14 模式 + K7-B 默认构造 trait；额外公开内部名 + 契约/负向同步） |
| 测试 | 新增 `tests/unit/tuple/conversions_test.cpp`（10 TEST / 435 行，纯 C++98 黑盒）；更新负向 `neg_tuple_explicit_element_ctor_not_provided.cpp`（直接初始化 → 拷贝初始化，仍锁定 C++14 非法面） |
| 源码改动 | `include/cxx14/tuple/tuple.hpp` **+1133 / −200 行**：条件 explicit 双分支（转换 copy/tag 1~8 元 + pair copy/tag）、hybrid 逐元素构造（首实参左值/const 引用 + 其余 `tuple_param`，1~8 元 × 2）、all-templated 转发构造隐式/explicit 双分支（1~8 元 × 2）、通用 `_Head_base` 直接初始化构造（EBO/非 EBO）、`__tuple_forward_arg_get` 与条件 explicit 判据 helpers；删除原「恒 explicit 逐元素构造」8 个与「恒非 explicit 转发构造」8 个 |
| 结果 | tuple 单元 + 回归 **16/16 PASS**；全量 ctest **308/308 PASS**；负向 tuple **21/21 PASS**；测试纯净度 **8/8 PASS**；新 TU 在 g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 自身告警** |

## 1. 审计口径

- **P 级定义（本轮，与 1.1.4 各模块一致）**
  - **P0**：C++14 明确禁止但 cxx14 可调用/可转换；C++14 合法构造/转换/初始化不可用或语义错误（含悬垂）；explicit 失效或过度；safe-bool 漏洞；move-only 语义错误。
  - **P1**：属性差异影响重载参与/异常规格等，但 C++98 不可精确表达或影响面受限 → 登记。
  - **P2**：既有 B 边界、诊断差异、仅保留名/元数据差异、测试/契约缺口。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 近似边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨 + 前后对照）**
  1. **C++14 模式 traits 对拍**：60 行 explicit/隐式转换/条件 explicit/safe-bool/move-only traits，`std::` oracle（g++-15 `-std=c++14`）vs cxx14（`-std=c++14 -I include`），并与 1.1.3 基线头对比；
  2. **编译接受度矩阵**：75 case（逐元素/转发/转换 copy/tag/pair 构造直接与拷贝初始化、列表初始化、引用元素、safe-bool、move-only），std14 oracle vs cxx14 `g++-4.8 / g++-15 / clang++-22 -std=c++98` + cxx14 C++14 模式，并与 1.1.3 基线头对比；
  3. **目标档压测**：C++98 五编译器告警 + 全量/负向/纯净度门禁。
- **探针位置**（只读审计资产，按桌面 tmp 约定、不入库）：
  - `/home/wpx/桌面/tmp/tuple-114-probe/explicit_traits.cpp` + `out/explicit_traits_{std,base,cxx14}.txt`（60 行）
  - `/home/wpx/桌面/tmp/tuple-114-probe/explicit_matrix.py` + `out/explicit_matrix{_base,_new}.txt`（75 case）
  - 基线头：`git archive 1.1.3 include/cxx14` 解到 `/tmp/tuple113-base/include`

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0①** | **1 类（已修复）** | **条件 explicit 缺失**（T-01/T-02/T-04/K6 升级）：1.1.3 的转换 copy/tag、pair 构造恒非 explicit，逐元素构造恒 explicit、转发构造恒非 explicit。后果：C++14 非法隐式转换可编译（`tuple<E> t = make_tuple(1)`、`tuple<E,int> t = make_pair(1,2)`、`tuple<E> t = 1`、`tuple<E> t = cxx14::move(a)`、`tuple<EE> t = 1`、`tuple<E,E> t = {1,2}` 等）；C++14 合法直接初始化不可用（`tuple<E> t(make_tuple(1))`、`tuple<E> t(1)`、`tuple<E,E> t(1,2)`、`tuple<E,int> t(pair)`、`tuple<E,E> t{1,2}`）。修复：按 GCC 6.4 `_TC` 双分支实现条件 explicit（隐式分支 = 全部元素 `is_convertible`；explicit 分支 = 可构造但非全部隐式）；`_Head_base` 增加通用直接初始化构造使 explicit 元素可直接初始化 |
| **P0②** | **1 类（已修复）** | **引用元素隐式绑定 / 列表初始化**：1.1.3 `tuple<int&> t = x` 被拒（转发按值丢引用）、`tuple<const int&> t = x` 绑定到按值形参副本（悬垂：`x` 改值后 tuple 仍见旧值）、`tuple<int,int> t = {1,2}` / `tuple<int&,int&> t = {x,y}` / `tuple<int> t = {1}` 等 C++14 列表初始化被拒（显式逐元素构造在重载中胜出）。修复：hybrid 逐元素构造（首实参按 `_A&`/`const _A&` 绑定，其余按 `tuple_param` 绑定，左值引用保留 referent）+ `__tuple_forward_arg_get` 引用转换 + all-templated 分支让位；修复后 `tuple<const int&> t = x` 绑定 x 本身、`= {1,2}` 等与 std 一致 |
| P1 | 0 | 本族无「C++98 可近似而缺失」项 |
| P2 | 4 | ① 混合「非 const 引用元素 + 仅显式可转换元素」的直接/列表初始化残留（`tuple<int&, E> t(x, 1)`、`tuple<E, int&> t(1, y)`、`tuple<E&, E> t(e, 1)`；std 直接初始化可用，拷贝初始化 std 本身也拒绝）；② tag 拷贝初始化 move-only（`tuple<move_only> b = cxx14::move(a)`：C++98 从不同类型拷贝初始化需可访问拷贝构造 → 拒绝；std move-init 可用；直接初始化可用）；③ std-like move-only（C++14 模式，无 tag 入口）+ K7-B 默认构造 trait（1.1.3 已登记）；④ 额外公开内部名（`__tuple_hybrid_*`、`__tuple_*implicitly_convertible*`、`__tuple_forward_arg_get` 等保留名）+ 契约/负向同步（K6/T-04 升级、T-01/T-02 关闭、K7-C 修复；契约未改） |

## 3. P0 详情与修复

### 3.1 P0① 条件 explicit（C++14 [tuple.cnstr]/2-13）

**GCC 6.4 参考实现**：每个逐元素/转发/转换/pair 构造都拆成**两套重载**（`_TC::_ConstructibleTuple && _ImplicitlyConvertibleTuple` 非 explicit；`_ConstructibleTuple && !_ImplicitlyConvertibleTuple` 显式）：

| 构造族 | 非 explicit 条件（GCC 6.4） | 1.1.3 cxx14 | 1.1.4 cxx14 |
|---|---|---|---|
| 逐元素 `const _Elements&...` | 元素可拷贝且隐式拷贝 | 恒 explicit | hybrid 隐式 / all-templated explicit |
| 转发 `_UElements&&...` | 全部 `is_convertible<Ui&&, Ti>` | 恒非 explicit | 隐式分支 / explicit 分支 |
| 转换 copy `const tuple<U...>&` | 全部 `is_convertible<const Ui&, Ti>` | 恒非 explicit | 隐式分支 / explicit 分支 |
| 转换 move `tuple<U...>&&` | 全部 `is_convertible<Ui&&, Ti>` | 恒非 explicit | 隐式分支 / explicit 分支（tag） |
| pair copy `const pair<U1,U2>&` | 两元素 `is_convertible<const Ui&, Ti>` | 恒非 explicit | 隐式分支 / explicit 分支 |
| pair move `pair<U1,U2>&&` | 两元素 `is_convertible<Ui&&, Ti>` | 恒非 explicit | 隐式分支 / explicit 分支（tag） |

**1.1.3 基线实测偏差**（`explicit_matrix.py`，75 case 中 19 处 DEVIATION；`explicit_traits.cpp` 60 行中 11 处差异）：

| 形态（C++14 语义） | std | 1.1.3 基线 | 1.1.4 修复后 |
|---|---|---|---|
| `tuple<E> t = make_tuple(1);`（拷贝初始化，显式元素） | REJECT | **ACCEPT** | REJECT |
| `tuple<E,int> t = make_pair(1,2);` | REJECT | **ACCEPT** | REJECT |
| `tuple<E> t = cxx14::move(a);`（tag 拷贝初始化） | REJECT | **ACCEPT** | REJECT |
| `tuple<E,int> t = cxx14::move(pair);` | REJECT | **ACCEPT** | REJECT |
| `tuple<E> t = 1;` | REJECT | REJECT（函数体硬错） | REJECT（重载排除） |
| `tuple<E> t(1);` / `tuple<E,E> t(1,2);` / `tuple<E,E> t{1,2};` | ACCEPT | **REJECT** | ACCEPT |
| `tuple<E> t(make_tuple(1));` / `tuple<E> t(a);` / `tuple<E,E> t(a);` | ACCEPT | **REJECT** | ACCEPT |
| `tuple<E,int> t(pair);` / `tuple<E,int> t(cxx14::move(pair));` | ACCEPT | **REJECT** | ACCEPT |
| `tuple<E,E> t(1,2);`（转发 explicit） | ACCEPT | **REJECT** | ACCEPT |
| traits：`is_convertible<int, tuple<E>>` / `<tuple<int>, tuple<E>>` / `<pair<int,int>, tuple<E,int>>` 等 8 项 | 0 | **1** | 0 |
| traits：`is_constructible<tuple<E>, const tuple<int>&>` / `<tuple<E>, int>` | 1 | 1（声明可行、实体硬错） | 1（实体可用） |

**修复机制**（`tuple.hpp` +1133/−200）：

1. **条件 explicit 双分支**：转换 copy/tag 1~8 元、pair copy/tag 各拆成「隐式」与「explicit」两个模板构造，条件互补（`__tuple_constructible_list && __tuple_implicitly_convertible_list` vs `&& !__tuple_implicitly_convertible_list`）；tag 版本用 `__tuple_tag_constructible_list` / `__tuple_tag_implicitly_convertible_list`。
2. **逐元素构造 hybrid 化**：删除原 8 个恒 explicit 逐元素构造，改为每元数 2 个 hybrid 模板：`tuple(_A0& __a0, tuple_param<_T1>::type __a1, ...)`（左值首实参，保留引用绑定）与 `tuple(const _A0& __a0, tuple_param<_T1>::type __a1, ...)`（const/右值首实参），约束为首元素可构造且隐式可转换、其余元素按 `tuple_param` 可构造且隐式可转换。hybrid 覆盖的形态优先；未覆盖形态（tag 载体、move-only、其余位置显式转换）由 all-templated 分支承担。
3. **all-templated 转发构造双分支**：1~8 元各拆成隐式（`forward_constructible_list && forward_implicitly_convertible_list`，且 hybrid 不可覆盖时参与以避免二义）与 explicit（`forward_constructible_list && !forward_implicitly_convertible_list`）两分支，承担 `tuple<E,E> t(1,2)`、tag 载体、move-only 等形态。
4. **通用 `_Head_base` 直接初始化构造**：EBO/非 EBO 两个 `_Head_base` 各增加 `template <typename _UHead> _Head_base(const _UHead&)`（直接初始化元素，支持 explicit 构造），使 explicit 分支实体可用（`tuple<E> t(1)`、`tuple<E> t(make_tuple(1))`、`tuple<E,int> t(pair)` 等）。
5. **判据复用 pair 探针**：隐式判据统一走 `__pair_implicitly_convertible_from` / `__pair_tag_constructible`（惰性二段分派、tag 载体特判），构造判据走 `__tuple_direct_init`，与既有 K7 约束同源，老编译器档近似口径不变。

### 3.2 P0② 引用元素隐式绑定与列表初始化

**现象（1.1.3 基线）**：

| 形态 | std / C++14 | 1.1.3 基线 | 1.1.4 修复后 |
|---|---|---|---|
| `int x; tuple<int&> t = x;`（拷贝初始化绑定左值） | ACCEPT（绑定 x） | **REJECT**（转发按值丢引用；逐元素 explicit 不参与拷贝初始化） | ACCEPT（绑定 x，可写穿） |
| `int x; tuple<const int&> t = x;` | ACCEPT（绑定 x） | **ACCEPT 但悬垂**：转发按值形参拷贝 x 后绑定到形参副本（`x` 改值后 tuple 仍见旧值） | ACCEPT（绑定 x 本身） |
| `tuple<int&,int> t(x, 2)` / `tuple<int,int&> t(1, y)`（直接初始化混合引用/右值） | ACCEPT | REJECT（逐元素 explicit 存在但转发/逐元素混合失败） | ACCEPT |
| `tuple<int,int> t = {1,2};` / `tuple<int&,int&> t = {x,y};` / `tuple<int> t = {1};`（C++14 列表初始化） | ACCEPT | **REJECT**（显式逐元素构造胜出） | ACCEPT |
| `tuple<int&> t(1);` / `tuple<int,int> t = 1;`（应拒） | REJECT | REJECT | REJECT |

**根因与修复**：1.1.3 转发构造形参为按值 `_A0 __a0`，对引用元素既丢左值绑定（`tuple<int&> t = x` 约束失败）又让 `const T&` 目标绑定到形参副本（悬垂）；同时逐元素构造恒 explicit 在列表初始化重载中击败非 explicit 转发。修复：hybrid 首实参 `_A0&`（左值）/`const _A0&`（const/右值）保留引用，其余元素按 `tuple_param`（值元素 `const Ti&`、引用元素 `Ti&`）绑定；引用目标经 `__tuple_forward_arg_get` 的 `static_cast<tuple_param<To>::type>` 直接绑定 referent（非按值转发），tag 实参原样透传。`tuple<const int&> t = x` 的悬垂由 `tests/unit/tuple/conversions_test.cpp` 的 `ReferenceElementImplicitBinding`（改 `y` 后读回）锁定。

### 3.3 顺带修复：K7-C 同型短路 trait

1.1.3 的 `is_constructible<tuple<int,int>, int>` 为 1（std 0，K7-C B 登记），根因是 8 个恒声明的逐元素构造中 arity-1 构造对任意元数 tuple 都可见。删除逐元素构造、改由带 `tuple_arity == k` 约束的 hybrid/all-templated 模板承担后，`is_constructible<tuple<int,int>, int>` = 0、`is_convertible<int, tuple<int,int>>` = 0（与 std 一致）；`tuple<int,int> t = 1` 从函数体硬错变为干净的重载排除。`tuple<int,int> t(1)` 同样干净拒绝（负向 `neg_elementwise_ctor_not_implicit.cpp` 仍 PASS）。

## 4. 审计矩阵

> 等级：A = 与 C++14/GCC 6.4 一致；**P0** = 已修复缺陷；P2 = 登记项；B = 既有 B 边界；N/A = C++14 无此属性。

| # | 维度 | C++14（GCC 6.4 参考） | cxx14 1.1.3 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | 逐元素构造 explicit（元素级） | 元素隐式拷贝 → 非 explicit；否则 explicit；仅元素可拷贝时参与 | 恒 explicit；`tuple<int> t = 1` 靠转发侥幸可用、`{1,2}` 列表初始化被拒 | **P0①（已修复）** | §3.1；`ExplicitElementConstruction`；`explicit_matrix` `cxx11_listinit_*` |
| 2 | 转发构造 explicit（实参级） | 全部 `is_convertible<Ui&&,Ti>` → 非 explicit；否则 explicit | 恒非 explicit：`tuple<E> t = 1` 声明可行（实体硬错）、`is_convertible<int,tuple<E>>` 误报 1 | **P0①（已修复）** | §3.1；`ExplicitElementConstruction`/`CopyInitializationBoundaries`；`explicit_traits` |
| 3 | 转换 copy 构造条件 explicit | 全部 `is_convertible<const Ui&,Ti>` → 非 explicit；否则 explicit | 恒非 explicit：`tuple<E> t = make_tuple(1)` 误接受；`tuple<E> t(make_tuple(1))` 硬错 | **P0①（已修复）** | §3.1；`ExplicitElementConstruction`；`explicit_matrix` `pos_conv_*_direct`/`neg_conv_ti_te` |
| 4 | 转换 tag（移动）构造条件 explicit | 全部 `is_convertible<Ui&&,Ti>` → 非 explicit；否则 explicit | 恒非 explicit：`tuple<E> t = cxx14::move(a)` 误接受 | **P0①（已修复）** | §3.1；`TagMoveExplicitBoundaries`；`explicit_matrix` `neg_conv_tag_ti_te` |
| 5 | pair 互操作构造条件 explicit | 两元素 `is_convertible` 全真 → 非 explicit；否则 explicit | 恒非 explicit：`tuple<E,int> t = make_pair(1,2)` / `= cxx14::move(pair)` 误接受；直接初始化硬错 | **P0①（已修复）** | §3.1；`PairInteropExplicitBoundaries`；`explicit_matrix` `neg_pair_*`/`pos_pair_*_direct` |
| 6 | 转换 copy/tag 赋值 | 按 `is_assignable` 参与，无 explicit | 已约束（1.1.3）；行为一致 | A | `ConversionRegressionWithExistingSemantics`；既有 `tuple_construct_test` |
| 7 | pair 赋值 | 按 `is_assignable` 参与 | 已约束（1.1.3）；行为一致 | A | `ConversionRegressionWithExistingSemantics`（`tie = make_pair`） |
| 8 | 引用元素隐式绑定 | 左值绑定 referent；非 const 引用拒右值；const 引用接受右值与转换临时量 | `tuple<int&> t = x` 拒绝；`tuple<const int&> t = x` 绑定按值副本（悬垂）；混合直接初始化失败 | **P0②（已修复）** | §3.2；`ReferenceElementImplicitBinding`；`explicit_matrix` `pos_elem_copyinit_ref`/`pos_direct_ref_mixed` 等 |
| 9 | 列表初始化（C++14 模式） | `= {1,2}`、`= {x,y}`、`= {1}`、`t{1,2}` 等按条件 explicit 参与 | 逐元素恒 explicit 胜出 → 全部拒绝 | **P0②（已修复）** | §3.2；`explicit_matrix` `cxx11_*` 组（10 例） |
| 10 | 元数严格性 | `tuple<int,int>` 不能由 1 实参构造/转换 | `is_constructible<tuple<int,int>, int>` = 1（K7-C 假阳性）；实际硬错 | **顺带修复** | §3.3；`ArityStrictness`；`explicit_traits` `construct_TII_int` 0/0 |
| 11 | 默认构造参与约束 | 仅元素全可默认构造时参与 | 无约束默认构造（K7-B，1.1.3 登记） | B（未改） | 既有 `hunt_r2_e_02_test`；1.1.3 报告 |
| 12 | safe-bool / 转换运算符 | tuple/pair 无转换运算符；无 bool/整型/浮点隐式转换 | 一致（头文件 0 个转换运算符；`is_convertible<tuple<int>, bool/int/long/double>` 全 0；`is_constructible<bool, tuple>` 0） | A / N/A（无 safe-bool 类型） | `NoBoolOrArithmeticConversions`；`explicit_traits` 5 行；`explicit_matrix` 6 负例 |
| 13 | move-only 元素（tag 载体） | C++14 move-only 元素可移动构造/赋值/跨类型转换，不可拷贝 | tag 直接移动构造/赋值/跨类型 tag 转换可用；拷贝赋值拒绝 | A（tag 载体） | `MoveOnlyElementSemantics`；`explicit_matrix` `pos_moveonly_*` |
| 14 | move-only tag 拷贝初始化 | `tuple<move_only> b = std::move(a);` 可用（move 构造） | `tuple<move_only> b = cxx14::move(a);` 拒绝（C++98 从不同类型拷贝初始化需可访问拷贝构造；直接初始化可用）；`is_convertible<const tag<tuple<move_only>>&, tuple<move_only>>` 0/1 | B（P2②） | §5.2；`MoveOnlyElementSemantics`；`explicit_matrix` `x_moveonly_*` |
| 15 | std-like move-only（C++14 模式） | 移动构造/赋值可用 | 0/1（tag 载体；1.1.3 已登记） | B（P2③） | 1.1.3 报告；`explicit_traits` |
| 16 | const 元素 / 显式拷贝元素 | `tuple<const int> = 1` 可用；`tuple<const E> t(1)` 直接可用、拷贝初始化拒绝；`tuple<EE> t = EE(1)` 可用、`= 1` 拒绝 | 与 std 一致 | A | `ConstAndExplicitCopyElements`；`explicit_matrix` `pos_const_elem_*`/`pos_ee_*` |
| 17 | 派生类 → 基类 const 引用隐式绑定 | `tuple<const Base&> t = derived;` 可用 | 与 std 一致 | A | `ReferenceElementImplicitBinding`；`explicit_matrix` `pos_derived_to_base_ref*` |
| 18 | 访问控制 | 私有继承存储，仅 `get`/`swap` 公开 | 未改动（1.1.3 已审） | A | 1.1.3 报告；既有 `special_members_test` |
| 19 | 额外公开内部名 / 契约同步 | — | 新增保留名（`__tuple_hybrid_*` 等）；契约 T-01/T-02/T-04/K6/K7-C 状态需更新；负向用例语义更新 | P2④（契约未改） | 源码对照；本文件 §7 |

## 5. 证据与结果

### 5.1 编译接受度矩阵（75 case × 5 配置）

`explicit_matrix.py`：std14 oracle（`g++-15 -std=c++14`）vs cxx14（`g++-4.8 / g++-15 / clang++-22 -std=c++98` + cxx14 C++14 模式）：

```text
1.1.3 基线：cases=75 deviations=19   （C++14 合法构造被拒 17 例 + 越权隐式转换 2 例）
1.1.4 修复：cases=75 deviations=0
```

覆盖：逐元素/转发/转换 copy/tag/pair 构造直接与拷贝初始化、列表初始化与窄化、引用元素绑定、元数严格性、safe-bool、move-only（共 75 例：正向/cxx11 51、负向 23、B 边界 x 类 1）。

### 5.2 traits 对拍（60 行）

`explicit_traits.cpp`（C++14 模式，std traits on cxx14 类型 vs std oracle）：

```text
1.1.3 基线：11 处差异（条件 explicit 8 项 + K7-C 1 项 + 引用绑定 1 项 + tag move-only 1 项）
1.1.4 修复：1 处差异 = convert_tag_TUPI_to_TUPI（std=1 / cxx14=0，tag 拷贝初始化 move-only，B 登记）
```

修复前后对照：`convert_int_to_TE` 1→0、`convert_TI_to_TE` 1→0、`convert_TI_ref_to_TE` 1→0、`convert_TI_rv_to_TE` 1→0、`convert_TII_to_TEE` 1→0、`convert_TII_to_TEI` 1→0、`convert_PII_to_tuple_E_int`（两行）1→0、`convert_PII_rv_to_tuple_E_int` 1→0、`construct_TII_int` 1→0、`convert_TIR_from_intref` 0→1。

### 5.3 新增测试 `tests/unit/tuple/conversions_test.cpp`（10 TEST / 435 行）

| TEST | 覆盖 |
|---|---|
| `TupleConv.ExplicitElementConstruction` | 逐元素/转发/转换 copy/pair 直接初始化 explicit 元素可用；仅显式可转换元素 `is_constructible` 1 / `is_convertible` 0；隐式元素非 explicit |
| `TupleConv.CopyInitializationBoundaries` | 拷贝初始化安全方向（tuple/pair/tag）；显式元素与混合元素拷贝初始化拒绝（traits） |
| `TupleConv.ReferenceElementImplicitBinding` | `tuple<int&> t = x` 写穿；`tuple<const int&> t = y` 绑定 y（改 y 后读回，防悬垂）；混合引用/右值直接初始化；派生类→基类 const 引用 |
| `TupleConv.ArityStrictness` | `tuple<int,int>` 单实参不可构造/转换（K7-C 修复）；`tuple<int>` 单实参合法 |
| `TupleConv.NoBoolOrArithmeticConversions` | tuple/pair 无 bool/整型/浮点隐式转换与构造 |
| `TupleConv.TagMoveExplicitBoundaries` | tag 转换构造隐式（安全方向/隐式元素）与 explicit（仅显式元素）；`is_convertible`/`is_constructible` 边界 |
| `TupleConv.PairInteropExplicitBoundaries` | pair→tuple 隐式（全隐式元素）/ explicit（含显式元素）；直接初始化可用 |
| `TupleConv.ConstAndExplicitCopyElements` | `tuple<const int> = 1`、`tuple<const E> t(1)`、`tuple<EE> t(1)`/`= EE(1)`、`tuple<EE,EE> t(1,2)` |
| `TupleConv.MoveOnlyElementSemantics` | 私有拷贝 + tag 移动元素：tag 直接移动构造/赋值、跨类型 tag 转换；拷贝赋值拒绝 |
| `TupleConv.ConversionRegressionWithExistingSemantics` | 转换构造/赋值、`tie = make_pair`、引用混合、`get` 回归 |

### 5.4 负向用例更新

`tests/negative/tuple/neg_tuple_explicit_element_ctor_not_provided.cpp`：

- 1.1.3：`tuple<ExplicitOnly> t(make_tuple(1));`（直接初始化）—— 锁定 K6/T-04「仅显式可转换元素不可直接构造」的 B 边界。
- 1.1.4：直接初始化已按 C++14 修复可用；负向用例改为**拷贝初始化** `tuple<ExplicitOnly> t = make_tuple(1);`（C++14 同样非法：转换构造为 explicit 分支，不参与拷贝初始化），`NEG-EXPECT` 增加 `conversion from`（GCC 诊断「conversion from ... requested」）。
- 结果：负向 tuple **21/21 PASS**（其余 20 条未改动，全部不回归；`neg_elementwise_ctor_not_implicit`、`neg_reference_element_from_rvalue`、`neg_initializer_list_ctor_not_provided` 等继续 PASS）。

### 5.5 命令与结果（桌面 tmp 构建目录，串行 `-j3`）

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-114-worktrees/tuple \
      -B /home/wpx/桌面/tmp/tuple-114-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/tuple-114-build -j3
ctest -L cxx14_module_tuple        # 16/16 PASS（含新增 conversions_test）
ctest                               # 308/308 PASS
python3 tools/run_negative_tests.py --repo . --module tuple    # 21/21 PASS
python3 tools/test_purity.py --repo . --module tuple --gate    # 8/8 PASS
```

| 项 | 结果 |
|---|---|
| tuple 单元 + 回归（`ctest -L cxx14_module_tuple`） | **16/16 PASS**（新增 `cxx14_test_unit_tuple_conversions_test`） |
| 全量 `ctest` | **308/308 PASS** |
| 负向用例（module tuple） | **21/21 PASS**（1 条按 C++14 语义更新，其余不回归） |
| 测试纯净度门禁（module tuple） | **8/8 PASS** |
| 新 TU 自身告警 | g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 条自身告警** |
| 头文件冒烟 | `tuple.hpp` 在 g++4.8/15、clang22 C++98 档 `-Wall -Wextra -pedantic` 下 0 告警 |

## 6. P2 / B 登记（本轮未改或仅补测试）

| # | 项 | 等级 | 说明 |
|---|---|---|---|
| ① | 混合「非 const 引用元素 + 仅显式可转换元素」直接/列表初始化 | B（P2） | `tuple<int&, E> t(x, 1)`、`tuple<E, int&> t(1, y)`、`tuple<E&, E> t(e, 1)` 等：std 直接初始化可用；本库因 C++98 无法在按实参位置区分左值/右值的同时支持显式转换（需 2^k 组合重载），残留不可用。纯隐式/纯显式/纯引用组合均可用；拷贝初始化形态 std 本身也拒绝 |
| ② | tag 拷贝初始化 move-only | B（P2） | `tuple<move_only> b = cxx14::move(a);`：C++98 拷贝初始化从不同类型（tag）需可访问拷贝构造，move-only 目标不可访问 → 拒绝；直接初始化 `b(cxx14::move(a))` 可用；`is_convertible<const tag<tuple<move_only>>&, tuple<move_only>>` 0 vs std 1。tag 载体 + C++98 copy-init 规则边界（非本轮引入） |
| ③ | std-like move-only（C++14 模式）与 K7-B 默认构造 trait | B（P2，1.1.3 已登记） | 无 tag 入口的标准 move-only 类型在 C++14 模式下的 tuple 移动；`is_default_constructible<tuple<NoDef>>` = 1/0。本轮未改 |
| ④ | 额外公开内部名 + 契约/负向同步 | P2 | 新增保留名：`__tuple_implicitly_convertible_from/_list`、`__tuple_tag_implicitly_convertible_elem/_list`、`__tuple_forward_arg_implicitly_convertible`、`__tuple_forward_implicitly_convertible_list`、`__tuple_hybrid_first_ok`、`__tuple_hybrid_rest_ok`、`__tuple_forward_arg_get`。契约需同步：T-01/T-02（条件 explicit 已实现，关闭）、T-04/K6（直接初始化已修复）、K7-C（已修复）、负向 20 语义（直接→拷贝初始化）；契约 `docs/test-contract/tuple.md` 不在本轮写范围，未改，需下一轮契约同步 |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/tuple/tuple.hpp` | **修复（+1133 / −200 行）**：条件 explicit 双分支（转换 copy/tag 1~8 元 + pair copy/tag）；hybrid 逐元素构造（1~8 元 × 2）；all-templated 转发构造隐式/explicit 双分支（1~8 元 × 2）；通用 `_Head_base` 直接初始化构造；`__tuple_forward_arg_get`；条件 explicit 判据 helpers；删除原逐元素 explicit 8 个与转发 8 个 |
| `tests/unit/tuple/conversions_test.cpp` | **新增**：10 TEST / 435 行（explicit 条件分支、引用绑定/防悬垂、K7-C、safe-bool、tag move、pair 互操作、const/显式拷贝元素、move-only、回归） |
| `tests/negative/tuple/neg_tuple_explicit_element_ctor_not_provided.cpp` | **更新**：直接初始化（已按 C++14 修复）→ 拷贝初始化（C++14 仍非法）；`NEG-EXPECT` 增补 `conversion from`；注释同步 |
| `docs/验证/1.1.4/tuple.md` | **新增**：本验证报告 |

基线 `4a0f6002`（1.1.3）；分支 `ver114/tuple`；不 push。

### 复现命令（探针，桌面 tmp）

```sh
# traits 对拍（C++14 模式；CXX14_INC 可指向 1.1.3 基线头对比）
g++-15 -std=c++14 -DSTD_SIDE explicit_traits.cpp -o et_std && ./et_std > out/explicit_traits_std.txt
g++-15 -std=c++14 -I <worktree>/include -DCXX14_SIDE explicit_traits.cpp -o et_cxx && ./et_cxx > out/explicit_traits_cxx14.txt
# 编译接受度矩阵（CXX14_INC 可指向基线头）
python3 /home/wpx/桌面/tmp/tuple-114-probe/explicit_matrix.py
```
