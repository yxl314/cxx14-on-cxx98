# variadic —— 1.1.1 第一轮属性审查（const / volatile / mutable）

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.1 / 第一轮（属性族：**const · volatile · mutable**） |
| 模块 | `variadic`（`include/cxx14/variadic/**`、`tests/unit/variadic/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-111-worktrees/variadic`，分支 `ver111/variadic`，基线 `11c465f3`（1.1.0，tag `1.1.0`） |
| 审查清单 | `/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（§2.1/§2.11/§3/§5）+ `/home/wpx/桌面/tmp/cxx14-probe-reports/ATTRIBUTE-CHECKLIST.md` |
| C++14 语义参照 | **[meta] 20.15**（`tuple_size`/`tuple_element` 的 cv 转发）+ C++14 转发引用语义；本模块为**本库扩展**（std 无 `variadic` 模块 / 无 `typelist`） |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径）；探针另用 clang++ 17/21 交叉验证 |
| 结论 | **P0 = 0**；const/volatile 载体、cv 转发、const 调用面与契约/`[meta]` 参照一致；**本轮无库源码改动**；新增 9 条 const/volatile 回归 TEST |
| 探针 | `/home/wpx/桌面/tmp/variadic-111-probes/`（`cv_matrix.cpp`、`param_probe.cpp`、`odr_probe.cpp`、`cv_extra.cpp`、`neg_cv_transform.cpp`、`neg_cv_construct.cpp`） |

---

## 1. 范围与方法

`variadic` 是纯编译期/扩展模块：公开面为「类型表 + 固定元数构造分派 + 宏」，**没有成员函数、没有 mutable 数据成员、没有运行期对象 API**（`construct` 的 `apply`/`in_place` 为 static 成员函数）。因此本轮把审查面拆成四组：

1. **cv 载体（const/volatile 限定类型表）查询**：`tuple_size` / `tuple_element` / `contains` / `index_of` 的 cv 转发（契约 #4/#6/#8/#11；`[meta]` 20.15 参照）；
2. **静态 const 载体**：`tuple_size::value` / `contains::value` / `index_of::value`/`npos` 的常量表达式读取面与 ODR-use 面；
3. **转发形参 cv 矩阵**：`construct<T, TL>::paramN`（契约 #20~#26）与 const/volatile/cv 元素、引用/数组/函数/成员指针元素；
4. **const/volatile 调用面**：`construct::apply`/`in_place` 接受 const 左值、volatile 左值、const 引用元素、cv 元素；cv 表作为 transform/construct 输入的边界（契约 §6）。

判级沿用审查清单 §5：**P0** = C++14/契约要求 const 可用而 cxx14 不可用、const 重载缺失、const 返回类型丢失、move-only 变可拷贝、trait 与声明矛盾；**P1** = C++98 近似/属性边界；**P2** = 测试/文档/诊断缺口。**本轮只修 P0。**

复现命令（桌面 tmp，串行命令 + `-j4`）：

```bash
INC=/home/wpx/桌面/tmp/cxx14-111-worktrees/variadic/include
g++ -std=c++98 -Wall -Wextra -I $INC /home/wpx/桌面/tmp/variadic-111-probes/cv_matrix.cpp     -o /tmp/cv_matrix && /tmp/cv_matrix
g++ -std=c++98 -Wall -Wextra -I $INC /home/wpx/桌面/tmp/variadic-111-probes/param_probe.cpp   -o /tmp/param     && /tmp/param
g++ -std=c++98 -O0 -I $INC /home/wpx/桌面/tmp/variadic-111-probes/odr_probe.cpp               -o /tmp/odr
g++ -std=c++98 -O0 -DTRY_EMPTY_TABLE -I $INC /home/wpx/桌面/tmp/variadic-111-probes/odr_probe.cpp -o /tmp/odr_empty
# cv 表作为变换/construct 输入（契约 §6 B 边界，必须编译失败）
g++ -std=c++98 -I $INC -c /home/wpx/桌面/tmp/variadic-111-probes/neg_cv_transform.cpp
g++ -std=c++98 -I $INC -c /home/wpx/桌面/tmp/variadic-111-probes/neg_cv_construct.cpp
```

## 2. cv 载体矩阵（P0 专项）

### 2.1 限定类型表的查询载体（`typelist.hpp`）

| # | API（位置） | 参照语义 | cxx14 现状 | 判级 | 证据 |
|---|---|---|---|---|---|
| 1 | `tuple_size<const TL>::value` / `<volatile TL>` / `<const volatile TL>`（`typelist.hpp:143-158`） | `[meta]` 20.15.1 cv 转发：长度不变 | 三种 cv 均有偏特化继承无限定表；长度一致 | — | 探针 `cv_matrix.cpp` 4/4；新增测试 `CvTableTupleSize` |
| 2 | `tuple_element<I, const TL>::type`（`:176`） | cv 表元素加相同**顶层** cv | 一致（`add_const` 转发） | — | `CvTableTupleElement`：int→const int、double→const volatile double |
| 3 | `tuple_element<I, volatile TL>::type`（`:184`） | 加 `volatile` | 一致 | — | 同上 |
| 4 | `tuple_element<I, const volatile TL>::type`（`:192`） | 加 `const volatile` | 一致 | — | 同上 |
| 5 | cv 表 + 已带 cv 元素（幂等/合并） | `const(volatile T)` = `const volatile T` | 一致（`add_const<T volatile>` → `T const volatile`） | — | `CvTableTupleElement`（cv_elems 表） |
| 6 | cv 表 + **引用元素** | 引用无顶层 cv → 类型不变 | 一致（C++98 经 typedef 引入 cv 于引用被忽略） | — | `CvTableTupleElement`（int& / const int&） |
| 7 | cv 表 + **数组元素** | 顶层 cv 加在数组上 | 一致（`const int[3]` / `volatile int[3]`） | — | `CvTableTupleElement` + `cv_matrix.cpp` |
| 8 | cv 表 + **函数元素** | 函数类型不能加 cv（C++98 限制）→ 类型不变 | GCC/Clang 均按“typedef 引入的 cv 被忽略”保持函数类型 | — | `cv_matrix.cpp`（GCC 15 / Clang 17 / Clang 21 均编译通过）；契约 §6 已登记 |
| 9 | cv 表 + **成员指针/指针元素** | 顶层 cv 加在成员指针/指针自身上 | 一致（`int C::* const` / `int* const volatile`） | — | `CvTableTupleElement`、`cv_extra.cpp` |
| 10 | `contains<const/volatile/const volatile TL, T>::value`（`:224-238`） | 表级 cv 不改变恒等匹配结果 | 一致 | — | `CvTableContainsIndexOf` |
| 11 | `index_of<cv TL, T>::value` / `::npos`（`:288-302`） | 表级 cv 不改变下标/哨兵 | 一致（`npos` 继承基类定义） | — | 同上（命中 0/1 与未命中=表长） |

**小结：cv 载体查询 11 项全部契约/参照一致，无 P0。** 覆盖元素种类：普通/已 cv/引用/数组/函数/void/指针/成员指针。

### 2.2 静态 const 载体（const 数据成员的读取面）

| # | 载体 | 常量表达式读取 | ODR-use（绑引用/取地址） | 判级 | 证据 |
|---|---|---|---|---|---|
| 12 | `tuple_size<typelist<H,T>>::value` | 可用 | **可用**（header 内有类外定义，模板偏特化允许） | — | `odr_probe.cpp` 默认档链接通过；`StaticConstCarrierConstantExpression` |
| 13 | `contains<...>::value`（三种特化） | 可用 | **可用**（类外定义） | — | 同上 |
| 14 | `index_of<...>::value` / `::npos`（三种特化） | 可用 | **可用**（类外定义） | — | 同上 |
| 15 | `tuple_size<null_type>::value`（全特化，`typelist.hpp:130-135`） | 可用（数组边界/枚举） | **不可 ODR-use**：`-O0` 链接 `undefined reference to cxx14::tuple_size<cxx14::null_type>::value` | **P1（B，已登记）** | `odr_probe.cpp -DTRY_EMPTY_TABLE` 链接失败；`StaticConstCarrierConstantExpression` 锁定常量表达式面 |
| 16 | `tuple_size<const/volatile/const volatile null_type>::value` | 可用（经 cv 偏特化继承） | 同上（同一符号，不可 ODR-use） | P1（同上，注释未覆盖） | 同上（`n0c` 同符号 undefined） |

> 说明：全特化类（`null_type` 基例）的 `static const` 成员在 header-only C++98 中无法给出类外定义（多 TU 会多重定义），故 ODR-use 面不可用；`typelist.hpp:378-388` 已把该限制登记为 B 类边界。**本版按 P1 登记，不修**（P1 处置规则：写清 C++98 限制，不升 A）。

### 2.3 `construct` 转发形参 cv 矩阵（契约 #20~#26）

| # | 类型表元素 | `paramN` 期望 | cxx14 实测 | 判级 | 证据 |
|---|---|---|---|---|---|
| 17 | `int`（值元素 #21） | `const int&` | 一致 | — | `param_probe.cpp`、`CvElementForwardParams` |
| 18 | `const int` | `const int&` | 一致 | — | 同上 |
| 19 | `volatile int`（#25） | `const volatile int&` | 一致 | — | 同上；`VolatileElementConstruct` |
| 20 | `const volatile int` | `const volatile int&` | 一致 | — | 同上 |
| 21 | `int&`（引用元素 #22） | `int&` | 一致（避免 C++98 非法“引用的引用”） | — | 同上 |
| 22 | `const int&` / `volatile int&` / `const volatile int&` | 原样引用 | 一致 | — | 同上 |
| 23 | `int[4]`（数组元素 #24） | `const int(&)[4]` | 一致 | — | 同上；`ConstArgumentsConstruct`（in_place 路径） |
| 24 | `const int[4]` | `const int(&)[4]` | 一致 | — | `param_probe.cpp` |
| 25 | `int(&)[3]` | `int(&)[3]` | 一致 | — | `param_probe.cpp` |
| 26 | `int(int)`（函数元素 #23） | `int(&)(int)`（函数引用，不加 cv） | 一致 | — | 同上 |
| 27 | `int C::*`（#26） | `int C::* const&` | 一致 | — | 同上；`CvElementForwardParams` |
| 28 | `int*` | `int* const&` | 一致（顶层 const 加在指针自身） | — | `param_probe.cpp` |

**小结：转发形参 cv 矩阵 28 项全部一致，无 P0。**

## 3. const/volatile 调用面（construct 的实参类别）

| # | 场景 | 期望语义 | cxx14 现状 | 判级 | 证据 |
|---|---|---|---|---|---|
| 29 | `construct<T, typelist<const int>>::apply(const int lvalue)` | const 左值经 `const int&` 绑定 | 可用；`in_place` 同样可用 | — | `ConstArgumentsConstruct` |
| 30 | 值元素 + `const CopyCounter` 左值 | 恰好一次拷贝（const& 绑定，无额外拷贝） | 一致（1 次） | — | 同上（copy 计数） |
| 31 | `construct<T, typelist<const int&>>::apply(const int&)` | 只读绑定原对象，不写穿 | 一致（地址相等） | — | `ConstReferenceElementConstruct` |
| 32 | `construct<T, typelist<volatile int>>::apply(volatile int lvalue)` | `const volatile int&` 只读访问 volatile 原对象 | 一致 | — | `VolatileElementConstruct` |
| 33 | 同上，实参为普通 `int` 左值 | `const volatile int&` 可绑定 | 一致 | — | 同上 |
| 34 | `construct<T, typelist<const volatile int>>::apply(cv lvalue)` | 只读绑定 | 一致 | — | 同上 |
| 35 | `in_place(void*, const int&)` | 就地构造，返回 storage 地址 | 一致 | — | `ConstArgumentsConstruct` |
| 36 | cv 限定**类型表**作为 `construct` 输入 | 契约 §6：不承诺（只支持查询） | **无特化 → incomplete type 硬错误**（诚实拒绝，非静默） | B（P1-2） | `neg_cv_construct.cpp`：`incomplete type 'construct<T, const typelist<int>>'` |
| 37 | cv 限定**类型表**作为变换输入（`push_back` 等） | 契约 §6：不承诺 | 无特化 → `incomplete type 'push_back<const typelist<int>, char>'` | B（P1-2） | `neg_cv_transform.cpp` |
| 38 | cv 表作为模板实参/const、volatile 引用传递 | 查询载体仍可用 | 一致（`tuple_size<TL>` 正常） | — | `ConstTableAsTemplateArgument`（const 引用 / volatile 引用两条） |

## 4. P0 = 0 判定依据（逐条对照 §5）

- **「C++14 要求 const 可用而 cxx14 不可用」**：本模块无成员函数/const 对象 API（§2 说明）；cv 载体查询、cv 转发形参、const/volatile 调用面全部可用（§2/§3，38 项矩阵无失败），不存在 const 重载缺失或 const 返回类型丢失。
- **const 返回类型**：`tuple_element` 的 cv 传播、`construct::paramN` 的 cv 保留、`value_type`/`typelist_type` 均与契约一致（§2.1/§2.3）。
- **move-only 变可拷贝 / `=delete` 失效 / trait 与声明矛盾**：本模块无拷贝/移动特殊成员、无 `=delete`/trait 声明面（纯类型表 + static 构造分派），该三类 P0 不适用。
- 唯一“const 载体”缺口是 `tuple_size<null_type>::value` 的 **ODR-use**（P1，header 已登记 B），不属“常量表达式读取不可用”，按 P1 登记不修。

## 5. P1 登记（B 类边界，本版不修）

1. **`tuple_size<null_type>::value` 不可 ODR-use**（含 `tuple_size<const/volatile/const volatile null_type>::value` 继承面）：全特化类静态成员在 header-only C++98 无法类外定义；常量表达式读取（本文/数组边界/枚举）不受影响。探针：`odr_probe.cpp`（默认档链接 PASS，`-DTRY_EMPTY_TABLE` 档 `undefined reference`）。其余载体（`tuple_size<typelist>`/`contains`/`index_of` value+npos）有类外定义，ODR-use 可用。
2. **cv 限定类型表只支持查询**：`push_front`/`push_back`/`concat`/`detail::reverse`/`variadic::construct` 未提供 cv 表特化；使用处为 incomplete type 硬错误（诚实拒绝）。契约 §6/头注释已登记；C++14 无对应标准要求（本模块为扩展）。
3. **`volatile` 值元素转发为 `const volatile A&`**（契约 #25）：C++14 转发引用对 volatile 左值会得到 `volatile A&`（不附加 const）；cxx14 的 `const A&` 载体统一附加 const，属 C++98 载体近似（B，已测 `VolatileElementConstruct`/`CvElementForwardParams`）。

## 6. P2

1. **测试覆盖（已补）**：新增 `tests/unit/variadic/const_volatile_test.cpp`（9 TEST）——cv 表 tuple_size/tuple_element/contains/index_of、cv 元素转发形参矩阵、const 实参/const 引用元素/volatile 元素构造、静态 const 载体常量表达式、cv 表作为模板实参（const/volatile 引用）。variadic 单元测试由 9 TU/39 TEST 增至 **10 TU/48 TEST**。
2. **文档缺口（登记）**：`typelist.hpp:378-388` 的 ODR-use 注记只写 `tuple_size<null_type>::value`，未写其 cv 继承面（`tuple_size<const null_type>::value` 同一符号同样不可 ODR-use）；建议后续文档轮在注记中补一句（本轮按“只改模块 + 验证报告”口径不扩散改动）。
3. **契约措辞（登记）**：`docs/test-contract/variadic.md` #4/#6/#8/#11 未显式写“cv 表查询的常量表达式/ODR-use 边界”；契约文件不在本轮写作用域，交后续文档轮。

## 7. 验证

本机 Ubuntu26 / GCC 15.2，`-j4` 串行命令：

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j4
ctest --test-dir build -j4
python3 tools/check_contract_refs.py --repo . --module variadic     # 5 项 PASS
python3 tools/test_purity.py --repo . --module variadic --gate      # 8 项 PASS
```

关键结果：

| 项 | 结果 |
|---|---|
| 新增 `cxx14_test_unit_variadic_const_volatile_test` | 9/9 TEST PASS |
| variadic 既有单元测试（9 TU/39 TEST） | 全 PASS（无源码改动，无回归） |
| cv 载体检探针 `cv_matrix.cpp` | 22/22 项与期望一致（GCC 15 / Clang 17 / Clang 21 均编译通过） |
| 转发形参探针 `param_probe.cpp` | 19 项（15 个 `paramN` + 4 个静态载体读取）全部一致 |
| NDR/ODR 探针 `odr_probe.cpp` | 默认档链接 PASS；空表全特化档链接失败（P1 证据） |
| cv 表变换/construct 负向探针 | 均按契约 §6 硬错误拒绝（incomplete type） |
| 全量 ctest | 见文末验证记录 |

## 8. 改动文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/variadic/const_volatile_test.cpp` | 新增 | const/volatile 属性族专项测试（9 TEST） |
| `docs/验证/1.1.1/variadic.md` | 新增 | 本报告 |
| `include/cxx14/variadic/**` | **无改动** | 本轮 P0 = 0，无源码修复 |

### 验证记录（2026-12-18，本机实际输出）

```text
$ cmake --build build -j4
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j4
100% tests passed, 0 tests failed out of 248

$ python3 tools/check_contract_refs.py --repo . --module variadic
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module variadic --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
```

variadic 单元测试面：**10 TU / 48 TEST 全 PASS**（基线 9 TU / 39 TEST + 新增
`const_volatile_test.cpp` 9 TEST）；本轮无 `include/cxx14/variadic/**` 改动，无回归面。
