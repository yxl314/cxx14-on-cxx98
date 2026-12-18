# 1.1.1 tuple：const-volatile-mutable 属性审计与验证

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（const-volatile-mutable） |
| 模块 | tuple（公开头 1 个：`include/cxx14/tuple/tuple.hpp` 3316 行；pair 的 tuple 接口按契约 #27 交叉复核，pair 本体属 utility 模块） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/tuple` / `ver111/tuple`（基于 1.1.0 `11c465f3` 新建独立 worktree） |
| 基线 | `11c465f3`（cxx14_on_cxx98 1.1.0） |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/tuple`（1600 行）及其 `bits/stl_pair.h`、`utility`；另以宿主 C++14 标准库（g++-15）作 C++14 语义 oracle |
| 审计维度 | const tuple/pair 对象 API、const get（`get<I>` / `get<T>`）、元素 cv、const/volatile/cv 的 `tuple_size`/`tuple_element` 转发、const 成员与重载、volatile/mutable、ref 限定、值语义（const 源拷贝/转换/赋值）、访问控制、`= default`/特殊成员、explicit、noexcept/`throw()`、constexpr、trivial/聚合 |
| 结论 | **P0 = 0 类**（const 面与 GCC 6.4 / C++14 逐项一致：34 个编译接受度 case × 5 配置零偏离、29 项 cv 类型对拍全同、12 条 TEST 全绿）；P1 = 3 项（noexcept 缺、constexpr 缺、const 元素 tuple 拷贝赋值的参与约束缺失——B 类近似，登记不改）；P2 = 3 项（const 专项测试缺口→本轮补；契约无 const 维度；cv `tuple_element/tuple_size` 为基线增强） |
| 测试 | 新增 `tests/unit/tuple/const_test.cpp`（12 TEST / 358 行，全部黑盒、纯 C++98） |
| 源码改动 | **无**（const 族未发现 P0；不引入与 C++14 语义无对应关系的伪修复） |
| 结果 | tuple 单元 + 回归 **13/13 PASS**；全量 ctest **248/248 PASS**；负向 tuple **21/21 PASS**；测试纯净度 **8/8 PASS**；新 TU 在 g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 自身告警** |

## 1. 审计口径

- **P 级定义（本轮，与其他模块一致）**
  - **P0**：C++14 合法用法在 cxx14 不可用（**const 对象 / const API 不可用一律 P0**）、可编译但 const 传播/语义错误、const 重载缺失、非 const 误暴露、trait 与声明矛盾。
  - **P1**：属性差异影响异常规格、常量求值、重载参与等可观察行为，但 C++98 不可精确表达或影响面受限 → 登记。
  - **P2**：文档化边界、诊断差异、测试/契约缺口、仅影响元数据。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记的 C++98 近似边界；N/A = C++14 tuple 公开面本来不存在该属性。
- **对照方式（三轨）**
  1. **C++14 语言模式逐类型对拍**：同一探针分别以 `g++-15 -std=c++14`（`std::tuple/std::pair` oracle）与 `g++-15 -std=c++14 -I include`（cxx14，宿主宏窗口不改变 const 语义）编译，比较 `decltype`/`is_same` 结果（§3.2，26 + 29 + 5 行 + 8 项运行时）；
  2. **C++98 目标档编译接受度矩阵**：同一 case 以 `g++-4.8 / g++-15 / clang++-22 -std=c++98 -I include` 与 cxx14 C++14 模式编译，与 std14 oracle 比较 ACCEPT/REJECT（§3.3，34 case）；
  3. **声明级逐条对照**：GCC 6.4 原文行号 ↔ cxx14 对应行号（§2 表），并核对 `const`/`volatile`/`mutable`/ref 限定/访问控制。
- **探针位置**（只读审计资产，按约定放桌面 tmp、不入库）：
  - `/home/wpx/桌面/tmp/tuple-111-probe/tuple_const_probe.cpp`、`tuple_const_types.cpp`、`bytype_const.cpp`（C++14 类型/行为对拍）
  - `/home/wpx/桌面/tmp/tuple-111-probe/pair_tuple_const.cpp`（const pair ↔ tuple 互操作运行时对拍）
  - `/home/wpx/桌面/tmp/tuple-111-probe/const_matrix.py` + `out/const_matrix.txt`（34 case 接受度矩阵）
  - `/home/wpx/桌面/tmp/tuple-111-probe/tuple_traits*.cpp`（assignable/constructible trait 对拍）

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现「C++14 要求 const 可用而 cxx14 不可用」「const 传播错误」「const 重载缺失」类问题；const tuple/pair 对象、`get<I>`/`get<T>` const 重载、cv `tuple_size`/`tuple_element`、const 源的拷贝/转换/赋值/tie/tuple_cat/比较全部可用且语义一致 |
| P1 | 3 | ① tuple 头**无任何 noexcept/`throw()`**（GCC 6.4 参考 35 处：`get`/`__get_helper`/`_M_head`/`_M_tail`/`swap`/`tie`/`forward_as_tuple` 等）；② 无任何 constexpr（参考 104 处；cxx14 头内 11 处 `constexpr` 仅出现在注释）；③ `tuple<const T>` / `tuple<const T&>` 的隐式拷贝赋值未按元素可赋值性参与约束（trait 与 C++14 不同，B 类近似，见 §5-B2）——均属其它属性族，按 1.1.1 分族计划登记不改 |
| P2 | 3 | ① const/volatile 专项测试缺口（本轮补 12 TEST）；② 契约 `docs/test-contract/tuple.md` 无 const/cv 审计维度（写范围外，本报告承载）；③ cv `tuple_element`/`tuple_size` 转发由 cxx14 variadic 通用 cv 特化提供，**比 GCC 6.4 基线多支持**（与宿主 C++14 std 的 C++23 P2165 行为一致），属正向增强/基线差异，不判缺陷 |
| B 边界（保持） | 3 类 | B1 `get` 的 const 右值形态（C++14 `get(const tuple&&)` 返回 `const T&&`，C++98 不可表达；GCC 6.4 基线同样无该重载，cxx14 经 const 左值重载返回 `const T&`）；B2 const 元素 tuple 的拷贝赋值参与约束（见 §5）；B3 `forward_as_tuple`/`tuple_cat` 右值源（既有契约 K1/K2，非 const 维度） |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**P1/P2** = 登记项；**B** = 已登记 C++98 近似；**N/A** = C++14 公开面无此属性。

### 3.1 const 成员 / const 对象 / const 重载（本族核心）

| # | 维度 | API / 位置（cxx14 ← GCC 6.4） | C++14（GCC 6.4 参考） | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | const 对象 → `get<I>` | `get<I>(const tuple<...>&)`：cxx14 `tuple.hpp:1605-1611`（声明）、`2589-2602`（定义）← REF `tuple:1264-1267` | 返回 `const tuple_element_t<I,...>&` | 返回 `tuple_cref<tuple_element<I,...>::type>` = `const T&`（引用元素折叠为 `T&`） | A | `TupleConst.ConstObjectGetByIndex`；探针 26/26；矩阵 `pos_get_const_tuple` |
| 2 | const 对象 → 值元素地址归属 | 同上 | 元素地址为 `const T*` | 一致 | A | 测试 `const int *p = &get<0>(const_value)`；编译矩阵 |
| 3 | const 对象 → `get<T>`（按类型） | `get<T>(const tuple<...>&)`：cxx14 `1631-1638`、`2608-2637` ← REF `tuple:1305-1306` | 返回唯一元素的 `const T&` | 一致 | A | `TupleConst.ConstObjectGetByType`；矩阵 `pos_get_by_type_const` |
| 4 | const 对象 → 引用元素写穿 | `tuple<int&>` 的 `get<0>` const 重载 | 返回 `int&`（对象 const 不使引用元素变 const） | 一致（写穿可观察） | A | `TupleConst.ConstReferenceElementWriteThrough`；矩阵 `pos_const_tuple_ref_write_through` |
| 5 | 元素类型 cv | `tuple<const T>` / `tuple<const T&>` / `tuple<volatile T>` / `tuple<const volatile T>` | `get` 返回对应 `const T&` / `const T&` / `const volatile T&` / `const volatile T&` | 一致 | A | `TupleConst.ConstElementTypes`；`tuple_const_types.cpp` 29/29（含混合 cv 元素） |
| 6 | 高位下标 const get | `get<7>(const tuple<int,...,int>&)` | 同 #1 | 一致（1~8 元每层 `_M_head(const)`/`_M_tail(const)` 齐全：8/8、7/7） | A | `TupleConst.ConstObjectGetByIndex`；矩阵 `pos_const_tuple_high_index` |
| 7 | 嵌套 tuple / EBO 空元素 | `get<0>(const tuple<tuple<int>,...>&)`、`get<0>(const tuple<empty>&)` | 返回 const 子对象引用 | 一致 | A | `TupleConst.ConstNestedAndEbo`；`tuple_const_types.cpp`（nested/empty 行） |
| 8 | const 源值语义 | 隐式拷贝构造、转换构造、从 const 左值拷贝赋值：cxx14 `1766-2240`（转换构造/赋值）← REF `tuple:241-274`/`552-860` | 从 const tuple/pair 拷贝/转换合法 | 一致 | A | `TupleConst.ConstTupleValueSemantics`；矩阵 `pos_const_tuple_copy/convert/assign` |
| 9 | const 源 → `tie` 赋值 | `tie(...) = const tuple`：cxx14 `2453-2508` + 转换赋值 enable_if ← REF `tuple:1544` | 合法（逐元素复制） | 一致 | A | `TupleConst.ConstTupleValueSemantics`；矩阵 `pos_tie_assign_from_const_tuple` |
| 10 | const 源 → `tuple_cat` | `tuple_cat(const tuple<...>&, ...)`：cxx14 `2777-3316`（1~2 源 / 0~8 元定长矩阵）← REF `tuple:1410-1538` | 结果元素类型 = 源 `tuple_element`（不 decay，引用/const 保留） | 一致（含引用元素写穿、const 元素保留） | A | `TupleConst.ConstTupleCat`；矩阵 `pos_const_tuple_cat` |
| 11 | const 源 → 比较六件套 | `operator==/!=/</<=/>/>=` 均为 const 引用形参：cxx14 `2684+` ← REF `tuple:1341+` | 同 | 一致 | A | `TupleConst.ConstTupleValueSemantics`；矩阵 `pos_const_tuple_compare` |
| 12 | const `pair` 对象（tuple 接口） | `get<0/1>(const pair<...>&)`、`first/second`、引用元素写穿、const 源拷贝/转换 | 返回 `const T&` / 引用元素 `T&`；可写穿 | 一致（pair 本体在 utility 模块；本模块契约 #27 交叉复核） | A | `TupleConst.ConstPairObject`；`pair_tuple_const.cpp` 8/8；`tuple_traits2.cpp` |
| 13 | cv `tuple_size` / `tuple_element` 转发 | `tuple_size<const/volatile/cv tuple>`、`tuple_element<I, const tuple<...>>`（含引用元素） | C++14 需要可用（宿主 C++14 标准库提供） | 可用（经 `variadic/typelist.hpp` 的通用 cv 特化转发，`add_const/add_volatile` 语义正确） | A（增强；GCC 6.4 基线未提供 → P2-③） | `TupleConst.CvTupleTraits`；`tuple_const_types.cpp` 29/29；矩阵 `x_cv_tuple_element_*` |
| 14 | const get 不复制类元素 | `get` 返回引用 | 不复制 | 一致（拷贝计数 0、返回同一子对象） | A | `TupleConst.ConstGetDoesNotCopyClassElement` |
| 15 | const 错误形态 | const tuple 赋值/swap、`volatile`/`const volatile` tuple 的 `get`、重复类型 `get<T>` 歧义 | 拒绝 | 同样拒绝（4 组一致） | A | 矩阵 `neg_const_tuple_mutate_elem/assign/swap/volatile_tuple_get/const_volatile_tuple_get/get_ambiguous`、`neg_const_pair_mutate`（8/8） |
| 16 | const 对象 traits | const tuple 可拷贝构造/默认构造、不可赋值；const 引用不可写 | 同 | 一致 | A | `TupleConst.ConstObjectTraitMatrix`；`tuple_traits2.cpp`（非 B 族行全同） |
| 17 | `make_tuple` / `forward_as_tuple` / `tie` / `ignore` 的 const 实参 | const 左值作实参 | `make_tuple(const&)` 拷贝、`forward_as_tuple(const&)` → `tuple<const T&>`、`tie(const&)` → `tuple<const T&>`、`ignore` 是 const 对象且 `operator=` 为 const 成员 | 一致 | A | `TupleConst.MakeTieForwardAsTupleConst`；矩阵 `pos_const_*` |
| 18 | 访问控制 | `_Tuple_impl` 递归经 public 继承链、`_Head_base` private 继承、元素私有存储 | 同结构（GCC 内部名同域） | 一致（新测试全黑盒只经公开 API） | A | 源码对照 `tuple.hpp:793-1568`；测试仅公开头 |

### 3.2 本族其余属性（逐项核查）

| # | 维度 | C++14（GCC 6.4）事实 | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 19 | volatile 成员函数 | tuple 0 处 `volatile` 成员函数 | 0 处 | N/A | 源码对照；`volatile tuple` 的 get 拒绝矩阵（同 std） |
| 20 | mutable 成员 | 无 | 无 | N/A | 源码对照 |
| 21 | const/non-const 成员重载对 | tuple 无成员 observer（访问全部经自由 `get`）；`get` 的 const/non-const 对齐全 | 一致 | A | #1~#3；矩阵正/负例 |
| 22 | ref 限定 `&`/`&&` | tuple 成员无 ref 限定 | 无（C++98 不可表达，且无需模拟） | N/A | 源码对照 |
| 23 | `const`/`volatile` 数据成员 | tuple 元素成员按元素类型存储；无 cv 数据成员声明 | 一致 | A | 源码对照 |
| 24 | explicit | 逐元素构造 `explicit`（REF 20.4.2.1/2）；转换构造非 explicit（条件 explicit 为 C++14 语义，cxx14 B 近似，既有 K6） | 逐元素 `explicit`；转换构造非 explicit | A（const 面）/ B（条件 explicit，既有登记） | 既有 `tuple_construct_test.cpp`；本轮 const 源转换测试 |
| 25 | `= default` 特殊成员 | 拷贝/移动特殊成员 `= default` | 拷贝构造/赋值隐式；移动/转换走 tag 载体（既有契约 #7/#8 B） | A（const 源合法形态）/ B（tag 载体） | `TupleConst.ConstTupleValueSemantics`；`tuple_traits2.cpp` |
| 26 | noexcept / `throw()` | GCC 6.4 `<tuple>` 35 处 `noexcept`（`get`、`__get_helper`、`_M_head/_M_tail`、`tie`、`forward_as_tuple`、swap/move 的条件 noexcept） | cxx14 头 **0 处** `noexcept`/`throw()` | **P1-①** | `grep -c noexcept`：REF 35 / cxx14 0；`grep -c throw()`：cxx14 0 |
| 27 | constexpr / literal | GCC 6.4 `<tuple>` 104 处 `constexpr`（构造、get、tuple_size 等） | cxx14 头 **0 处实际 constexpr**（11 处出现均为注释文本）；tuple 非 literal type、常量求值不可用 | **P1-②** | `grep -n constexpr`：cxx14 11 行全部为注释；既有契约 C 类「元素 constexpr 求值不承诺」 |
| 28 | 聚合 / trivial | tuple 非聚合（有用户构造）；triviality 随元素 | 一致形态（非聚合、用户构造） | A | 源码对照；既有 `tuple_layout_test.cpp` |
| 29 | 辅助名公开 | GCC 内部名在 `std` 域（`_Tuple_impl` 等） | `cxx14::_Tuple_impl` 等位于公开命名空间（既有契约 #29 B：不承诺稳定） | P2（既有） | 源码对照；契约 §1 #29 |
| 30 | 测试/契约缺口 | — | 1.1.0 无 const/volatile 专项测试；契约无 const 维度 | P2（本轮补测试 + 本文档；契约属其它写范围未改） | 本文件 §4 |

## 4. 测试与门禁（本 worktree 实测）

### 4.1 新增测试 `tests/unit/tuple/const_test.cpp`（12 TEST / 358 行）

| TEST | 覆盖 |
|---|---|
| `TupleConst.ConstObjectGetByIndex` | const tuple 的 `get<0..2>`、元素地址 const 归属、非 const 可写、拷贝、8 元 `get<7>` |
| `TupleConst.ConstObjectGetByType` | const tuple 的 `get<T>`、`get<int&>` 引用元素写穿 |
| `TupleConst.ConstElementTypes` | `tuple<const T>` / `tuple<const T&>` / `tuple<volatile T>` / `tuple<const volatile T>` 元素类型与读取 |
| `TupleConst.ConstReferenceElementWriteThrough` | const `tuple<int&,int&>` 写穿 referent |
| `TupleConst.ConstTupleValueSemantics` | const 源拷贝/转换构造与赋值、tie 赋值接受 const 源、比较六件套 |
| `TupleConst.ConstTupleCat` | const 源 tuple_cat：值/引用/const 元素类型保留 + 引用写穿 |
| `TupleConst.ConstPairObject` | const pair 成员/get、引用元素写穿、const 源拷贝/转换 |
| `TupleConst.CvTupleTraits` | const/volatile/cv 的 `tuple_size`/`tuple_element` 转发（tuple + pair，含引用元素） |
| `TupleConst.ConstObjectTraitMatrix` | const 对象可构造/不可赋值、引用元素可赋值、元素 const 可拷贝构造 |
| `TupleConst.ConstGetDoesNotCopyClassElement` | const get 引用语义（拷贝计数 0、同子对象） |
| `TupleConst.ConstNestedAndEbo` | 嵌套 tuple 与 EBO 空元素的 const 子对象引用 |
| `TupleConst.MakeTieForwardAsTupleConst` | `make_tuple`/`forward_as_tuple`/`tie` 的 const 实参、const `ignore` 的 const `operator=` |

### 4.2 命令与结果（桌面 tmp 构建目录，串行执行）

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-111-worktrees/tuple \
      -B /home/wpx/桌面/tmp/tuple-111-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/tuple-111-build -j4
ctest -L cxx14_module_tuple          # tuple 单元 9 + 回归 4 = 13/13 PASS
ctest                                # 248/248 PASS
python3 tools/run_negative_tests.py --repo . --module tuple    # 21/21 PASS
python3 tools/test_purity.py --repo . --module tuple --gate    # 8/8 PASS
```

| 项 | 结果 |
|---|---|
| tuple 单元 + 回归（`ctest -L cxx14_module_tuple`） | **13/13 PASS**（含新增 `cxx14_test_unit_tuple_const_test`） |
| 全量 `ctest` | **248/248 PASS** |
| 负向用例（module tuple） | **21/21 PASS** |
| 测试纯净度门禁（module tuple） | **8/8 PASS**（新 TU 经 GLOB 自动注册） |
| 新 TU 自身告警 | g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 条自身告警**（gtest 头告警按项目 `-isystem` 隔离） |

## 5. 证据：const 对拍明细

### 5.1 C++14 逐类型对拍（std oracle vs cxx14）

| 探针 | 行数 | 结果 |
|---|---:|---|
| `tuple_const_probe.cpp`（get const 类型矩阵、const tuple<int&> 写穿、pair const、tuple_size/element、volatile tuple 拒绝、const tuple 读取） | 26 | **26/26 一致** |
| `tuple_const_types.cpp`（cv `tuple_element/tuple_size` 转发、混合 cv 元素、嵌套/EBO、get 类型、常量性归属） | 29 | **29/29 一致** |
| `bytype_const.cpp`（`get<T>` / `get<T&>` / `get<const T>` 的 const 形态与写穿） | 5 | **5/5 一致** |
| `pair_tuple_const.cpp`（const pair → tuple 值/引用元素构造与赋值、tuple 赋值自 const pair） | 8 项运行时 | **8/8 一致** |

### 5.2 C++98 目标档编译接受度矩阵（34 case × 5 配置）

`const_matrix.py`：std14 oracle（`g++-15 -std=c++14`）vs cxx14（`g++-4.8 / g++-15 / clang++-22 -std=c++98 -I include` + `g++-15 -std=c++14`）。

```text
cases=34 deviations=0
```

| 组 | case 数 | 结果 |
|---|---:|---|
| const 正向（const tuple/pair 的 get/观察/比较/拷贝/转换/赋值/tuple_cat/common 能力） | 22 | std 与全部 cxx14 配置 ACCEPT，0 偏离 |
| const 错误形态（const 对象赋值/swap、volatile 与 const volatile tuple 的 get、重复类型 `get<T>` 歧义、const pair 赋值） | 8 | 一律 REJECT，0 偏离 |
| 宿主较新 std 能力参考（cv `tuple_element/tuple_size`、const 右值 get） | 4 | cv 转发两侧一致；`get(const tuple&&)` 在 C++98 不可表达（B1，GCC 6.4 基线同样无） |

完整逐行结果：`/home/wpx/桌面/tmp/tuple-111-probe/out/const_matrix.txt`。

### 5.3 trait 对拍（`tuple_traits2.cpp`，17 行）

17 行中 **9 行与 std 一致、8 行差异全部集中在 B2 族**（见 §5-B2），无其它 const 相关 trait 偏离：

- 一致：`is_assignable<tuple<int,int>&, ...>`、`is_assignable<tuple<int&>&, ...>`（引用元素）、`is_copy_assignable<tuple<int&>>`、`is_constructible/copy_constructible` 的 const 形态、`is_default_constructible<const tuple>`、`is_assignable<const tuple&, ...> = false` 等；
- 差异（B2）：`is_copy_assignable<tuple<const int>>` = **1 vs std 0**、`is_assignable<tuple<const int>&, const tuple<const int>&>` = **1 vs 0**、`is_assignable<tuple<const int&>&, const tuple<const int&>&>` = **1 vs 0**、`is_assignable<tuple<const int>&, tuple<const int>>`（右值源）等。

## 6. P1 / P2 / B 登记（本轮不修）

| # | 项 | 等级 | 说明 |
|---|---|---|---|
| P1-① | tuple 头无 noexcept/`throw()` | P1 | GCC 6.4 参考 35 处 `noexcept`（`get`、`__get_helper`、`_M_head/_M_tail`、`tie`、`forward_as_tuple`、swap/move 条件 noexcept）；`grep -c noexcept` cxx14 = 0、`throw()` = 0。异常规格属性族，按 1.1.1 分族计划不在本轮（1.1.3）回改 |
| P1-② | tuple 头无 constexpr | P1 | 参考 104 处 constexpr；cxx14 实际 0 处（11 处出现均在注释）。`tuple` 非 literal type，C++14 常量求值不可用；契约既有 C 类口径「元素 constexpr 求值不承诺」，属 constexpr 族（1.1.4） |
| P1-③ / B2 | const 元素 tuple 的隐式拷贝赋值未按元素可赋值性约束 | P1（B 类近似） | C++14 `tuple` 拷贝赋值 `= default` 在元素不可赋值时被删除（`std::is_copy_assignable<tuple<const int>>` = 0）；cxx14 为隐式拷贝赋值（无参与约束）→ trait 报 1，实际赋值仍编译失败（函数体硬错）。属既有契约 K7 类「特殊成员参与约束/SFINAE 近似」B 边界（同族：pair 已用条件形参修法、tuple 未用；pair 对 const 源已按条件形参修正）。**本轮为 const 维度审计，不引入特殊成员族改动**，留 1.1.2 special-member 族统一处置；消费者不应依赖该 trait 做重载分派 |
| P2-① | const/volatile 专项测试缺口 | P2 | 1.1.0 无 const 专项 TU；本轮补 `const_test.cpp`（12 TEST） |
| P2-② | 契约无 const 维度 | P2 | `docs/test-contract/tuple.md` 未登记 const/cv 审计行；写范围限定 `docs/验证/1.1.1/tuple.md`，契约未改 |
| P2-③ | cv `tuple_element/tuple_size` 为基线增强 | P2 | cxx14 经 `variadic/typelist.hpp` 通用 cv 特化支持 `tuple_element<I, const tuple>` 等；GCC 6.4 基线未提供（grep 无 cv 特化），宿主 C++14 std 提供（P2165）。行为与宿主一致、不影响既有契约，登记为正向差异 |
| B1 | `get` 的 const 右值形态 | B（C++98 不可表达） | C++14 `get(const tuple&&)` 返回 `const T&&`；cxx14 由 const 左值重载返回 `const T&`（C++98 无右值引用）；GCC 6.4 参考同样无 const&& 重载 → 与基线一致 |
| B3 | `forward_as_tuple`/`tuple_cat` 右值源 | B（既有契约 K1/K2） | 非 const 维度，既有负向用例锁定（`neg_forward_as_tuple_rvalue.cpp`、`neg_tuple_cat_rvalue_source.cpp`） |

**明确不列 P0 的理由**：C++14 要求 const 可用的接口（const tuple/pair 对象上的 `get<I>`/`get<T>`、cv `tuple_size`/`tuple_element`、const 源的拷贝/转换/赋值/tie/tuple_cat/比较/时钟无关值语义）在 cxx14 全部可用且类型/语义与 std 一致；C++14 禁止的 const 用法（const 对象赋值/swap、volatile tuple 的 get）在 cxx14 全部同样被拒。不存在「非 const 可用而 const 不可用」「const 传播错误」的接口，故无 P0 可修。

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/tuple/const_test.cpp` | **新增**：12 TEST / 358 行，const tuple/pair 对象、const get、元素 cv、cv tuple traits、const 源值语义、const 错误形态（traits 层）、const get 不复制、嵌套/EBO、make/tie/forward_as_tuple/ignore const 实参 |
| `docs/验证/1.1.1/tuple.md` | **新增**：本验证报告 |
| `include/cxx14/tuple/*` | **无改动**（const 族 P0 = 0，无可诚实修复项） |

基线 `11c465f3`；分支 `ver111/tuple`；不 push。

### 复现命令（探针，桌面 tmp）

```sh
# C++14 类型对拍（std oracle vs cxx14）
g++-15 -std=c++14 -I /home/wpx/桌面/tmp/cxx14-111-worktrees/tuple/include -DSTD_SIDE  tuple_const_types.cpp -o a && ./a
g++-15 -std=c++14 -I /home/wpx/桌面/tmp/cxx14-111-worktrees/tuple/include -DCXX14_SIDE tuple_const_types.cpp -o b && ./b
# C++98 接受度矩阵（34 case × 5 配置）
python3 /home/wpx/桌面/tmp/tuple-111-probe/const_matrix.py
```
