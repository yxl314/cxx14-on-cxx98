# 1.1.3 tuple：特殊成员 / `=default` / `=delete` / 访问控制 / 默认实参 属性审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（特殊成员、`=default`、`=delete`、访问控制、默认实参） |
| 模块 | tuple（公开头 1 个：`include/cxx14/tuple/tuple.hpp`；pair 的 tuple 接口按契约 #27 交叉复核，pair 本体属 utility 模块） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/tuple` / `ver113/tuple`（基于 1.1.2） |
| 基线 | `53e99d18`（1.1.2 集成合并；tag `1.1.2`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/tuple`（1600 行）、`bits/stl_pair.h`；宿主 C++14 标准库（g++-15）作语义 oracle |
| 审计维度 | tuple/pair 的隐式与显式特殊成员（拷贝/移动/析构/赋值）、`=default` 条件删除面、`=delete` 缺失面、访问控制（私有继承与元素存储）、默认实参（构造 arity / `tuple_cat` 多参越权）、explicit 边界、trivial/布局、派生/0 元 |
| 结论 | **P0 × 2 类（已修复）**：① **默认实参越权**——`enable_if<...,int>::type* = 0` 形参接受字面量 `0`，C++14 明确禁止的多参构造（`tuple<int>(1,0)`、`tuple<int,int>(1,2,0)`、拷贝/转换/pair/tag 多参）与 `tuple_cat(t,0)`/`tuple_cat(t0,t1,0)` 在 1.1.2 可编译并运行（7 类实测）；② **拷贝赋值参与约束缺失**——tuple 无条件拷贝赋值使 `is_copy_assignable<tuple<const int>>` 等 10 项 traits 报 true（std 为 false），实际赋值硬错。P1 = 0；P2 = 4（K7-B 默认构造 trait 含引用元素；K7-C 同型短路 trait；C++14 模式 std-like move-only 的 tag 载体边界；额外公开内部名/测试契约缺口→补测试） |
| 测试 | 新增 `tests/unit/tuple/special_members_test.cpp`（8 TEST / 333 行，纯 C++98 黑盒） |
| 源码改动 | `include/cxx14/tuple/tuple.hpp` **+107 / −79 行**：新增 `detail::__tuple_ctor_pass` 防护类；78 处默认 `enable_if` 形参由 `int* = 0` 改为类类型默认实参；tuple 拷贝赋值改为条件形参（`const tuple&` / `volatile tuple&`） |
| 结果 | tuple 单元 + 回归 **15/15 PASS**；全量 ctest **288/288 PASS**；负向 tuple **21/21 PASS**；测试纯净度 **8/8 PASS**；新 TU 在 g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 自身告警** |

## 1. 审计口径

- **P 级定义（本轮，与 1.1.3 各模块一致）**
  - **P0**：C++14 明确禁止但 cxx14 可调用/可构造；C++14 合法特殊成员用法不可用；`=delete` 失效；trait 与可调用性矛盾；访问控制越权导致标准外行为。
  - **P1**：属性差异影响重载参与/异常规格等，但 C++98 不可精确表达或影响面受限 → 登记。
  - **P2**：既有 B 边界、诊断差异、仅保留名/元数据差异、测试/契约缺口。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 近似边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨 + 前后对照）**
  1. **C++14 模式 traits 对拍**：64 行特殊成员/构造/赋值/trivial/布局 traits + 23 行构造 arity/赋值参与 traits，`std::` oracle（g++-15 `-std=c++14`）vs cxx14（`-std=c++14 -I include`；同时对比 1.1.2 基线头）；
  2. **编译接受度矩阵**：35 case（合法构造/赋值、构造 arity、多参越权、默认构造、赋值参与、访问控制），std14 oracle vs cxx14 `g++-4.8 / g++-15 / clang++-22 -std=c++98` + cxx14 C++14 模式；
  3. **P0 前后对照**：同一越权/赋值探针分别对 1.1.2 tag 头与修复后头编译运行；
  4. **目标档压测**：C++98 三编译器 + 新 TU 五编译器告警检查。
- **探针位置**（只读审计资产，按桌面 tmp 约定、不入库）：
  - `/home/wpx/桌面/tmp/tuple-113-probe/special_traits.cpp` + `out/special_traits_{std,cxx14}.txt`（64 行）
  - `/home/wpx/桌面/tmp/tuple-113-probe/ctor_traits.cpp` + `out/ctor_traits_{std,base,cxx14}.txt`（23 行）
  - `/home/wpx/桌面/tmp/tuple-113-probe/sm_matrix.py` + `out/sm_matrix{,_base}.txt`（35 case）
  - `/home/wpx/桌面/tmp/tuple-113-probe/p0_extra_arg.cpp`（P0 最小复现）
  - 基线头：`git archive 1.1.2 include/cxx14` 解到 `/tmp/tuple112-base/include`

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0①** | **1 类（已修复）** | **默认实参越权**：`enable_if<cond, int>::type* = 0` 形参的默认值 `0` 是空指针常量，令 C++14 禁止的多参调用可编译运行：`tuple<int>(1,0)`、`tuple<int,int>(1,2,0)`、`tuple<int>(a,0)`、`tuple<long>(a,0)`、`tuple<int,int>(pair,0)`、`tuple<int>(move(a),0)`、`tuple_cat(a,0)`、`tuple_cat(a,b,0)`（1.1.2 实测 7 类构造 + 2 类 tuple_cat 全部可编译）；修复：78 处改为**类类型默认实参** `detail::__tuple_ctor_pass = detail::__tuple_ctor_pass()`，合法调用零改动，越权 `0`/指针/整数不能转换 → 拒绝，约束失败仍 SFINAE |
| **P0②** | **1 类（已修复）** | **拷贝赋值参与约束缺失**：1.1.2 的 `tuple& operator=(const tuple&)` 无条件声明 → `is_copy_assignable<tuple<const int>>`、`<tuple<const int,int>>`、`<tuple<const int&>>`、`<tuple<no_assign>>`、`<tuple<no_assign,int>>` 等 10 项 traits 报 true（std 全 0），实际赋值在函数体硬错；修复：条件形参——元素全部可赋值时 `const tuple&`，否则 `volatile tuple&`（const/非 const 左值与右值均不可绑定 → 与 std 同样不可赋值），逐元素复用 `__tuple_assignable_list` |
| P1 | 0 | 本族无「C++98 可近似而缺失」项；`=delete` 基线 0 处（条件删除由 defaulted 特殊成员承担，已由 P0② 对齐） |
| P2 | 4 | ① K7-B 默认构造 trait：`is_default_constructible<tuple<no_default>>` / `<tuple<int&>>` / `<tuple<const int&>>` 本库 1 / std 0（实际默认构造拒绝；C++98 无法约束零参 ctor 的参与）；② K7-C 同型短路：`is_constructible<tuple<int,int>, int>` 本库 1 / std 0（实际调用拒绝）；③ C++14 语言模式 std-like move-only 的 tuple 移动（`is_move_constructible<tuple<move_only>>` 0/1、`is_move_assignable` 0/1）：C++98 用 tag 载体，需 tag 可移动类型，既有契约 #7/#8 B；④ 额外公开内部名（`_Tuple_impl`/`_Head_base`/`tuple_param`/`tuple_types`/`__tuple_ctor_pass` 等保留名）+ 测试/契约缺口（本轮补测试，契约未改） |
| B 边界（保持） | 3 类 | ① K7-B 默认构造参与（含引用元素）；② K7-C 同型短路构造；③ C++14 模式 std-like move-only 的移动语义（tag 载体，契约 #7/#8） |

## 3. P0 详情与修复

### 3.1 P0① 默认实参越权（多参构造 / `tuple_cat` 多参）

**现象（1.1.2 基线）**：`p0_extra_arg.cpp`（`g++-15 -std=c++98 -I <1.1.2>/include`）编译并运行：

```text
baseline_compile=0
extra 1 1 1 1 1 1 1      # b(1,0) c(1,2,0) d(a,0) e(a,0) f(pair,0) g(move(a),0) h=tuple_cat(a,0)
```

| 越权调用（C++14 均 ill-formed） | 1.1.2 基线 | 1.1.3 修复后 |
|---|---|---|
| `tuple<int> b(1, 0);` | 编译运行 | `no matching function` |
| `tuple<int,int> c(1, 2, 0);` | 编译运行 | 拒绝 |
| `tuple<int> d(a, 0);`（拷贝构造） | 编译运行 | 拒绝 |
| `tuple<long> e(a, 0);`（转换构造） | 编译运行 | 拒绝 |
| `tuple<int,int> f(pair, 0);`（pair 构造） | 编译运行 | 拒绝 |
| `tuple<int> g(cxx14::move(a), 0);`（tag 移动构造） | 编译运行 | 拒绝 |
| `tuple_cat(a, 0)` / `tuple_cat(a, b, 0)` | 编译运行 | 拒绝 |

**根因**：78 处 SFINAE 形参写成 `typename enable_if<..., int>::type* = 0`。`0` 是空指针常量，可转换为 `int*`，因此任何多出的 `0` 实参都被默认形参吸收。且该形态使「可调用性」与 traits 矛盾：`std::is_constructible<tuple<int>,int,int>` 在 std traits 下报 0（实参是 `int` 右值，不能转 `int*`），但源码里写 `0` 却能编译。

**修复**：新增 `detail::__tuple_ctor_pass`（空类），把 78 处形参统一改为**类类型默认实参**：

```cpp
// 原：typename cxx14::enable_if<cond, int>::type * = 0
// 新：typename cxx14::enable_if<cond, detail::__tuple_ctor_pass>::type
//       = detail::__tuple_ctor_pass()
```

- 合法调用：默认实参 `__tuple_ctor_pass()` 填充 → 零改动；
- 越权调用：`0`/`void*`/整数均不能转换为空类 → 重载不可行（与 std 同样拒绝）；
- 约束不满足：`enable_if<false, ...>::type` 缺失，仍在模板实参替换阶段 SFINAE（不硬错）。
- 覆盖：78 处 = tuple 构造 26 处（转发 1~8 元、转换 1~8 元、tag 移动 1~8 元、pair 拷贝/tag 构造）+ `tuple_cat` 重载 52 处。

**替代方案对比**：另加一个「空类防护形参 + 原 `int*` 形参」也可阻断（chrono 1.1.3 采用），但需在 78 处各插一行；类类型默认实参只改原形参的类型与默认值，侵入更小。两者在 g++4.8/15、clang22 的 C++98 档均实测通过（SFINAE 保持、越权拒绝）。

### 3.2 P0② 拷贝赋值参与约束

**现象（1.1.2 基线）**：`tuple& operator=(const tuple&)` 无条件声明；`is_copy_assignable<tuple<const int>>` 等 10 项 traits 报 1（std 0），而 `a = b` 实际在函数体硬错（trait 与可调用性矛盾）：

| trait（C++14 std traits on cxx14 类型） | std | 1.1.2 基线 | 1.1.3 修复后 |
|---|---:|---:|---:|
| `is_copy_assignable<tuple<const int>>` | 0 | **1** | 0 |
| `is_copy_assignable<tuple<const int,int>>` | 0 | **1** | 0 |
| `is_copy_assignable<tuple<const int&>>` | 0 | **1** | 0 |
| `is_copy_assignable<tuple<no_assign>>` | 0 | **1** | 0 |
| `is_assignable<tuple<const int>&, const tuple<const int>&>` | 0 | **1** | 0 |
| `is_assignable<tuple<const int>&, tuple<const int>>` | 0 | **1** | 0 |
| `is_assignable<tuple<const int&>&, const tuple<const int&>&>` | 0 | **1** | 0 |
| `is_assignable<tuple<no_assign>&, const tuple<no_assign>&>` | 0 | **1** | 0 |
| `is_assignable<tuple<const int,int>&, const pair<const int,int>&>` | 0 | **1** | 0 |
| `is_move_assignable<tuple<const int>>` | 0 | **1** | 0 |

（`tuple<int>`、`tuple<int,int>`、`tuple<int&>`、`tuple<>` 等可赋值形态修复前后均保持 true，与 std 一致。）

**根因**：C++14 tuple 的拷贝赋值是 `= default`，任一元素不可赋值时被隐式删除（const 元素、const 引用元素、私有/删除赋值、不可赋值的引用目标等）；cxx14 手写无条件 `operator=`，且元素级约束只加在转换赋值/pair 赋值上。

**修复**：把 `tuple& operator=(const tuple&)` 改为**条件形参**（同源判据复用 `__tuple_assignable_list`）：

```cpp
tuple &operator=(typename cxx14::conditional<
    detail::__tuple_assignable_list<types, types>::value,
    const tuple &, volatile tuple &>::type __other)
{
    static_cast<_Inherited &>(*this) = __other;
    return *this;
}
```

- 元素全部可赋值：形参 `const tuple&`，行为与原先完全一致；
- 否则：形参 `volatile tuple&`——const 左值、非 const 左值、右值均不能绑定，与 std 的 deleted 赋值同样不可赋值（比 pair 的 `pair&` 回退更严格：pair 的非 const 左值源仍可绑定 `pair&`）；
- 逐元素判据 `__tuple_assignable_from` 与转换赋值/pair 赋值同源，含引用元素折叠（`tuple<int&>` 可赋值、`tuple<const int&>` 不可）；
- 用户声明拷贝赋值同时抑制隐式移动赋值，与 GCC 6.4 显式 `= default` 拷贝赋值的形态一致；`tuple<int>` 的 `is_move_assignable` 经 `const tuple&` 绑定右值保持 true；
- pair 互操作赋值（`t = pair` / `t = move(pair)`）仍由精确匹配的 pair 赋值模板选中；转换赋值同理。

## 4. 审计矩阵

> 等级：A = 与 C++14/GCC 6.4 一致；**P0** = 已修复缺陷；P2 = 登记项；B = 既有 B 边界；N/A = C++14 无此属性。

| # | 维度 | C++14（GCC 6.4 参考） | cxx14 1.1.2 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | 拷贝构造（含 const 源） | 隐式；元素不可拷贝时条件删除 | 隐式；`tuple<int>`/`<const int>`/`<int&>` 等与 std 一致；`tuple<no_copy>` 实际拒绝 | A | `CopyAndAssignSemantics`；`special_traits`（`TNC_copy_ctor` 0/0） |
| 2 | **拷贝赋值参与** | 元素全部可赋值才可用（否则 deleted） | **无条件可赋值 → 10 项 traits 报 1** | **P0②（已修复）** | §3.2；`CopyAssignmentParticipation`；`ctor_traits`（10 行 baseline 差异→0） |
| 3 | 移动构造/赋值 | `= default`；move-only 元素可移动 | tag 载体（`tuple(tag<tuple>)` / `operator=(tag<tuple>)`），元素需 tag 可移动；std-like move-only 在 C++14 模式不支持 | A（cxx14 tag 类型）/ B（std-like move-only） | `TagMoveAndConvertingSpecialMembers`；`special_traits`（`TMO_move_ctor` 0/1 等 B） |
| 4 | 析构 | 隐式 | 隐式；`is_destructible` 一致 | A | `CopyAndAssignSemantics`；`special_traits` |
| 5 | 默认构造 | 仅元素全可默认构造时可用；引用元素不可默认构造（std trait 0） | 合法元素默认构造正常（零初始化）；`tuple<no_default>`/`<int&>`/`<const int&>` 实际构造拒绝，但 trait 报 1 | A（合法）/ B（K7-B trait） | `DefaultConstructionAndLayout`；`sm_matrix` `neg_default_*`；`special_traits`（TND/TIR/TCIR 差异） |
| 6 | 逐元素构造 arity | 仅恰好 k 参 | k 参合法；少参实际拒绝（trait 报 1 = K7-C） | A（实际）/ B（K7-C trait） | `sm_matrix` `neg_arity_short_*`；`special_traits` `construct_TI_from_pair_int` |
| 7 | **默认实参 / 多参越权** | 无多参构造；`tuple_cat` 无多参 | **多参构造与 `tuple_cat(t,0)` 可编译运行** | **P0①（已修复）** | §3.1；`sm_matrix` `neg_extra_arg_*`（baseline 6 差异→0）；`p0_extra_arg.cpp` |
| 8 | explicit 边界 | 逐元素构造 explicit；转换构造非 explicit；pair→tuple 隐式 | 一致 | A | `ConstructorArityStrictness`；`sm_matrix` 正/负例 |
| 9 | 转换构造/赋值 | 逐元素可构造/可赋值参与约束 | 已约束（`__tuple_constructible_list` / `__tuple_assignable_list`） | A | `TagMoveAndConvertingSpecialMembers`；`special_traits`（`construct_tuple_long_*` 1/1、`assign_tuple_long_const_TI` 1/1） |
| 10 | pair 互操作特殊成员 | 2 元 tuple 的 pair 构造/赋值（copy/tag） | 一致；含引用元素写穿 | A | `PairInteropSpecialMembers`；`special_traits`（`construct_TII_const_PII` 1/1、`assign_TII_const_PII` 1/1） |
| 11 | tag 移动构造/赋值 | （C++14 `tuple&&` 的 C++98 载体，契约 #7 B） | 值/引用/数组/函数引用元素均可用；多参越权已修 | A（载体）/ B（语法差异） | `TagMoveAndConvertingSpecialMembers`；既有 `tuple_construct_test` 等 15 个 TU |
| 12 | `tuple<>` 0 元特殊成员 | 默认/拷贝/赋值/比较/swap | 一致 | A | `CopyAndAssignSemantics`、`ComparisonAndZeroArityRegression`；`special_traits`（`T0` 行） |
| 13 | 派生类特殊成员 | tuple 未 final，可派生 | 一致 | A | `CopyAndAssignSemantics`（derived_tuple 拷贝/赋值） |
| 14 | 访问控制：元素存储 | 元素经私有基类存储，仅 `get`/`swap` 公开 | 一致（`tuple` 私有继承 `_Tuple_impl`；`_M_head_impl` 经 tuple 不可达，两库同样拒绝） | A | `sm_matrix` `neg_private_head`；`AccessControlAndEncapsulation` |
| 15 | 访问控制：内部公开名 | GCC 6.4 在 `std` 域公开 `_Tuple_impl`/`_Head_base`/`_Head_base::_M_head_impl` 等内部名 | `cxx14`/`detail` 域公开同类内部名 + 新增 `__tuple_ctor_pass`（保留名） | P2④（保留名；标准合法程序不受影响） | 源码对照 |
| 16 | `= delete` | tuple 无显式 `= delete`；条件删除由 defaulted 特殊成员承担 | 无显式 `= delete`；条件删除以 conditional 形参近似（P0②） | A/N/A（一致） | 静态扫描；§3.2 |
| 17 | trivial / 布局 | `tuple<int>`：trivially_copyable 0、trivial 0、standard-layout 1、sizeof 4；`tuple<int,int>` sizeof 8；`tuple<>` empty/sizeof 1 | 一致（`special_traits` 全部同行） | A | `DefaultConstructionAndLayout`；`special_traits` |
| 18 | 聚合性 | tuple 非聚合（用户构造） | 一致 | A | 源码对照；`sm_matrix` 构造形态 |
| 19 | 测试/契约缺口 | — | 1.1.2 无特殊成员/访问/默认实参专项测试；契约未登记多参越权与赋值参与维度 | P2④（本轮补测试；契约未改） | 本文件 §5 |

## 5. 证据与结果

### 5.1 编译接受度矩阵（35 case × 5 配置）

`sm_matrix.py`：std14 oracle（`g++-15 -std=c++14`）vs cxx14（`g++-4.8 / g++-15 / clang++-22 -std=c++98` + cxx14 C++14 模式）：

```text
1.1.2 基线：cases=35 deviations=6   （全部为 neg_extra_arg_* 多参越权：g++15/clang 接受）
1.1.3 修复：cases=35 deviations=0
```

覆盖：合法构造/赋值 15 例（默认、逐元素 1/2 元、拷贝、转换、pair 隐式/直接、tag 移动、拷贝/移动/引用/pair/转换赋值、make_tuple）、arity 与多参越权 10 例、默认构造 3 例、赋值参与 5 例、访问控制 2 例。

### 5.2 traits 对拍

- `special_traits.cpp`（64 行）：1.1.2 基线 **17 行差异** → 1.1.3 修复后 **8 行差异**，全部为已登记 B：
  - `TND_default`、`TIR_default`、`TCIR_default`（K7-B 默认构造参与；实际构造两侧均拒绝）；
  - `TMO_move_ctor`、`construct_TMO_TMO_rv`、`TMO_move_assign`、`assign_TMO_TMO_rv`（C++14 模式 std-like move-only；tag 载体 B）；
  - `construct_TI_from_pair_int`（K7-C 同型短路 trait；实际调用两侧均拒绝）。
  - 其余 56 行与 std 一致（含全部拷贝赋值参与、pair traits、trivial/布局、size/align/empty）。
- `ctor_traits.cpp`（23 行）：1.1.2 基线 10 行差异（9 项拷贝赋值参与 + K7-C）→ 修复后仅剩 `construct_TII_int`（K7-C，B）；拷贝赋值参与 9 行与 std 对齐。
- `p0_extra_arg.cpp`：1.1.2 基线编译运行输出 `extra 1 1 1 1 1 1 1`；1.1.3 报 `no matching function for call to 'cxx14::tuple<int>::tuple(int, int)'`（首处即拒）。

### 5.3 新增测试 `tests/unit/tuple/special_members_test.cpp`（8 TEST / 333 行）

| TEST | 覆盖 |
|---|---|
| `TupleSpecial.CopyAndAssignSemantics` | 拷贝构造/拷贝赋值/自赋值/const 源、pair 赋值（const/右值 tag）、转换赋值、引用元素写穿、`tuple<>`、派生类 |
| `TupleSpecial.ConstructorArityStrictness` | **P0① 回归**：合法 1/2 元/拷贝/转换/pair/tag 构造 true；多参（`int`/`void*`/`int,int`/转换/pair/tag 多参）全部 false |
| `TupleSpecial.CopyAssignmentParticipation` | **P0② 回归**：可赋值（普通/引用元素/`tuple<>`/右值）；不可赋值（const 元素、const 引用元素、no_assign、含 const 元素的 pair 源、move_assignable） |
| `TupleSpecial.DefaultConstructionAndLayout` | 合法默认构造值初始化零、`tuple<>`、trivial/standard-layout/sizeof/is_empty |
| `TupleSpecial.TagMoveAndConvertingSpecialMembers` | tag 移动构造/赋值（tag_movable 搬空语义）、转换 tag 构造、转换赋值 |
| `TupleSpecial.PairInteropSpecialMembers` | const pair 构造、pair 右值 tag 构造、pair 赋值、pair 引用元素 → tuple 引用元素写穿、隐式拷贝初始化 |
| `TupleSpecial.AccessControlAndEncapsulation` | 仅经 `get`/`swap`/比较/赋值访问；`tuple_element`/`tuple_size` 公开面 |
| `TupleSpecial.ComparisonAndZeroArityRegression` | 比较六件套、`tuple<>` 比较、const 元素比较回归 |

### 5.4 命令与结果（桌面 tmp 构建目录，串行 `-j3`）

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/tuple \
      -B /home/wpx/桌面/tmp/tuple-113-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/tuple-113-build -j3
ctest -L cxx14_module_tuple        # 15/15 PASS（含新增 special_members_test）
ctest                               # 288/288 PASS
python3 tools/run_negative_tests.py --repo . --module tuple    # 21/21 PASS
python3 tools/test_purity.py --repo . --module tuple --gate    # 8/8 PASS
```

| 项 | 结果 |
|---|---|
| tuple 单元 + 回归（`ctest -L cxx14_module_tuple`） | **15/15 PASS**（新增 `cxx14_test_unit_tuple_special_members_test`） |
| 全量 `ctest` | **288/288 PASS** |
| 负向用例（module tuple） | **21/21 PASS**（既有锁定负向不回归） |
| 测试纯净度门禁（module tuple） | **8/8 PASS** |
| 新 TU 自身告警 | g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 条自身告警** |
| 头文件冒烟 | `tuple.hpp` 在 g++4.8/15、clang22 的 C++98 档 `-Wall -Wextra -pedantic` 下 0 告警 |

## 6. P2 / B 登记（本轮未改或仅补测试）

| # | 项 | 等级 | 说明 |
|---|---|---|---|
| ① | K7-B 默认构造参与 trait（含引用元素） | B（既有，契约 §7.2 K7-B） | C++14 `tuple()` 用模板默认实参按元素 `is_default_constructible` 约束；C++98 无法对零参构造做 SFINAE（条件只依赖类模板参数，写在形参上会在类实例化时硬错，实测），故 `is_default_constructible<tuple<no_default>>`、`<tuple<int&>>`、`<tuple<const int&>>` 报 1 而 std 为 0；实际默认构造均被拒绝。本轮未改（契约已定档） |
| ② | K7-C 同型短路 trait | B（既有，契约 §7.2 K7-C） | `is_constructible<tuple<int,int>, int>` 报 1 而 std 0；逐元素 explicit 构造按 arity 约束需在非模板构造形参上用类参数条件，同样会在类实例化硬错，不可行；实际 `tuple<int,int> t(1)` 被拒（函数体硬错） |
| ③ | C++14 模式 std-like move-only | B（契约 #7/#8 tag 载体） | C++98 的移动语义由 `tag<tuple>` 载体表达，要求元素具备 tag 移动入口；标准 C++14 风格的 move-only 类型在 C++14 语言模式下的 `is_move_constructible`/`is_move_assignable` 与 std 不同（0/1）。cxx14 tag 可移动类型的移动构造/赋值正常（`TagMoveAndConvertingSpecialMembers`、既有回归） |
| ④ | 额外公开内部名 + 测试/契约缺口 | P2 | `_Tuple_impl`/`_Head_base`/`tuple_param`/`tuple_types`/`tuple_ref`/`tuple_cref`/`__tuple_ctor_pass` 等保留名在 `cxx14`/`detail` 域公开（GCC 同样在 `std` 域公开 `_Tuple_impl` 等）；新增 `__tuple_ctor_pass` 为保留名。1.1.2 无特殊成员/默认实参专项测试，本轮补 8 TEST；契约未登记多参越权/赋值参与维度（写范围外） |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/tuple/tuple.hpp` | **修复（+107 / −79 行）**：① 新增 `detail::__tuple_ctor_pass`；78 处 `enable_if<...,int>::type* = 0` 形参改为 `enable_if<...,detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass()`（tuple 构造 26 处：转发/转换/tag 构造 1~8 元、pair 拷贝/tag 构造；`tuple_cat` 重载 52 处）；② tuple 拷贝赋值改为条件形参（`const tuple&` / `volatile tuple&`，逐元素 `__tuple_assignable_list`） |
| `tests/unit/tuple/special_members_test.cpp` | **新增**：8 TEST / 333 行，拷贝/赋值/自赋值/const 源、构造 arity P0 回归、拷贝赋值参与 P0 回归、默认构造/布局、tag 移动/转换、pair 互操作、访问控制、比较/0 元回归 |
| `docs/验证/1.1.3/tuple.md` | **新增**：本验证报告 |

基线 `53e99d18`（1.1.2）；分支 `ver113/tuple`；不 push。

### 复现命令（探针，桌面 tmp）

```sh
# P0 前后对照（基线头来自 git archive 1.1.2）
g++-15 -std=c++98 -I /tmp/tuple112-base/include p0_extra_arg.cpp -o base && ./base   # 1.1.2：编译并输出 extra 1 1 1 1 1 1 1
g++-15 -std=c++98 -I /home/wpx/桌面/tmp/cxx14-113-worktrees/tuple/include p0_extra_arg.cpp -c  # 1.1.3：no matching function
# traits / 接受度矩阵（CXX14_INC 可指向基线头对比）
python3 /home/wpx/桌面/tmp/tuple-113-probe/sm_matrix.py
```
