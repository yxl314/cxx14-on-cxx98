# variadic —— 1.1.3 特殊成员 / delete / default / 访问控制 审查与验证

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.3 / 第一轮（属性族：**特殊成员 / delete / default / 访问控制**） |
| 模块 | `variadic`（`include/cxx14/variadic/**`、`tests/unit/variadic/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-113-worktrees/variadic`，分支 `ver113/variadic`，基线 `53e99d18`（1.1.2 集成，tag `1.1.2`） |
| 审查清单 | `接口属性审查范围.md` §2.3（特殊成员）/§2.8（访问控制）/§5；`docs/1.1.3计划书.md` 风险项：“删除接口公开可调用；move-only 可拷贝；default 改变 trivial/aggregate；访问控制失效” |
| C++14 参照 | C++14 `[temp.variadic]`（本模块是变参模板的 C++98 编码，`typelist`/`construct` 均为本库扩展名，**C++14 无同名对象类型** → 特殊成员/平凡/聚合/访问口径按项目契约 #1/#2/#16/#20 + 1.1.3 判级规则定义）；`tag`/`rvalue` 载体属 move 模块（本模块仅前向声明 `tag`） |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`；C++14 模式探针用于 trivial/standard-layout/empty/aggregate 对拍 |
| 结论 | **P0 = 0**：全部载体（`null_type`/`typelist`/查询与变换模板/`construct`/`construct_param*`）为无状态空类型，隐式特殊成员齐全且平凡、standard-layout、empty、非多态；模块内无 `=delete`/move-only/私有拷贝面（C++14 对应面亦无）；**P2 访问收紧 1 项已修**：1.1.2 左值族 SFINAE 判定器 `construct::_M_lvalue_ok`（8 个元数特化）原在 public 段，移入 private（外部命名 → `is private`），公开左值族调用面不变。P1/B 5 项、P2 3 项登记。 |

---

## 0. 参照与判级口径

- 本模块不是 C++14 标准类型的 C++98 近似，而是 **C++14 变参模板语法**（`[temp.variadic]`）的 C++98 类型表编码：`typelist`/`null_type`/`tuple_size`/`tuple_element`/`contains`/`index_of`/`push_front`/`push_back`/`concat`/`variadic::construct` 均为本库 scoped 扩展名，C++14 标准无同名对象类型。
- 因此 1.1.3 的四个风险项映射为：
  1. **删除接口公开可调用**：本模块无 `=delete`/私有拷贝面；C++14 侧亦无对应删除接口 → N/A（确认无遗漏）；
  2. **move-only 可拷贝**：本模块无 move-only 类型 → N/A；
  3. **default 改变 trivial/aggregate**：全部载体必须保持「无状态空类型」——隐式默认/拷贝/赋值/析构平凡、standard-layout、empty、聚合初始化可用；不得因用户声明特殊成员/数据成员破坏；
  4. **访问控制失效**：公开面只应是契约 #1~#20 列出的载体与 `construct` 公开成员；实现细节（`detail::*`、`_M_lvalue_ok` 等）不得可被外部命名。
- 载体分三类：
  - **类型表载体**：`null_type`、`typelist<H,T>`、`push_front/push_back/concat/reverse`（`::type` 别名，无对象语义）；
  - **查询载体**：`tuple_size`、`tuple_element`、`contains`、`index_of`（静态常量成员 + cv 转发特化）；
  - **分派载体**：`variadic::construct<T, TL>` 0~8 元偏特化（静态 `apply`/`in_place` 两族 + 元数据 typedef）、`variadic::detail::construct_param` / `construct_param_lvalue`。

## 1. 载体特殊成员 / trivial / aggregate 矩阵

探针 `/home/wpx/桌面/tmp/variadic-113-probes/probe1.cpp`（C++14 模式，g++ 15.2），全部载体逐项一致：

| 载体 | def | copyC | copyA | moveC | moveA | trivCopy | trivDtor | trivDefCtor | empty | stdlayout | poly | abs | size |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `null_type` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `typelist<int>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `typelist<int, typelist<double>>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `construct<T, null_type>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `construct<T, typelist<int,double>>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `tuple_size<TL>` / `tuple_element<0,TL>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `contains<TL,T>` / `index_of<TL,T>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `detail::construct_param<int>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `detail::construct_param_lvalue<int>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |
| `detail::construct_param_lvalue<const int>` | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | 1 |

- **聚合性**：`null_type n = {}; typelist<int> t = {}; construct<...> c = {}; tuple_size<...> s = {};` 均编译通过（无用户构造/无私有非静态数据/无基类/无虚函数）。
- **拷贝/赋值语义**：空载体拷贝/赋值/自赋值可用（新增 `TypelistCarrierCopyAssign`、`ConstructCarrierStateless`）。
- **cv 查询载体**：`tuple_size<const/volatile/const volatile TL>`、`contains<const TL,T>`、`index_of<const TL,T>` 经继承基类实现 cv 转发 → 仍为空/平凡/standard-layout 载体，但**非聚合**（有基类；C++14 无同名设施，属实现结构；查询值正确：size=2、contains=true、index=1）。
- **静态 const 载体**：`index_of<...>::npos` 与 `tuple_size<typelist<...>>::value` 有类外定义 → 可 ODR-use（取地址/绑引用，新增 `IndexNposOdrUse`）；`tuple_size<null_type>::value` 仅常量表达式读取（1.1.1 P1/B 既有边界，见 §4）。

## 2. `=delete` / default / 访问控制

| # | 项 | 判定 | 现状与证据 | 判级 |
|---|---|---|---|---|
| 1 | 模块内 `=delete` / 私有拷贝面 | 无（C++14 无同名类型，无对应删除接口） | 声明级检查：`variadic.hpp`/`typelist.hpp` 无 `=delete`、无 private 拷贝声明；载体全部可平凡拷贝（§1） | N/A |
| 2 | move-only 类型 | 无 | 无 move-only 载体；`tag`/`rvalue` 载体属 move 模块 | N/A |
| 3 | `construct` 公开元数据 | 公开 | `value_type`/`typelist_type`/`arity`/`param1..paramN`/`lparam1..lparamN` 外部可命名；`apply`/`in_place` 两族外部可调用 | — |
| 4 | **`construct::_M_lvalue_ok`（左值族 SFINAE 判定器）** | 实现细节，应私有 | **1.1.2 原在 public 段**（8 个元数特化）；探针修复前：`construct<...>::_M_lvalue_ok<int>::value` 外部可命名（编译通过）；**1.1.3 移入 private**：修复后探针 → `error: … _M_lvalue_ok … is private within this context`（`is private`） | **P2→已修（访问收紧）** |
| 5 | `lparam1..lparamN` | 1.1.2 新增公开 typedef（与 `paramN` 对称；契约 #20 未列） | 公开可命名（`lparam1=int&` 等）；`lvalue_forward_test.cpp:ParamTypedefs` 与新增 `ConstructCarrierStateless` 锁定 | P2（契约更新） |
| 6 | `detail::*` 内部设施（`variadic::detail::construct_param*`、`same/remove_ref/enable_if`；`cxx14::detail::*` 类型表辅助） | 内部命名空间 | 位于 `detail` 命名空间（项目统一内部面）；契约 §6/§2 已声明 `detail` 不承诺 | — |
| 7 | `tag` 前向声明 | 与 move 模块一致 | `variadic.hpp:49` `template <typename T> class tag;` ≡ `move.hpp:77` 同模板头/class-key；载体定义与特殊成员归 move 模块（见 §4-2） | — |
| 8 | 9 元以上元数 | 无特化（诚实拒绝） | 契约 #16；负向 `neg_variadic_construct_nine_args.cpp` PASS | B（既有） |
| 9 | `tuple_size<null_type>::value` ODR-use | 空表全特化不可 ODR-use | 1.1.1 P1/B 已登记（header-only C++98 无法类外定义全特化静态成员）；新增测试只用常量表达式读取 | P1（既有） |

**访问收紧验证**（探针 `/home/wpx/桌面/tmp/variadic-113-probes/probe_access.cpp`）：

```text
                      修复前(1.1.2)            修复后(1.1.3)
construct::_M_lvalue_ok  public（编译通过，0）    is private（编译失败，1）
construct::lparam1       public（0）              public（0）
construct::param1        public（0）              public（0）
detail::construct_param  public（0）              public（0）
```

修复后公开左值族调用面不变：`construct_ref::apply(lvalue)` / `in_place(storage, lvalue)` 仍可外部调用并写穿原对象（新增 `ConstructLvalueFamilyPublicInterface`）；1.1.2 的 15 case 对拍矩阵结果不变（仅剩 2 项已登记混合左右值 B 差异）。

## 3. 与 1.1.2 左值族的关系（回归核对）

- 1.1.2 在 8 个元数特化各新增：`lparam1..N` 公开 typedef、private `_M_lvalue_ok`（1.1.3 起）、公开 `apply/in_place` 左值族模板；C 族（`const A&`/引用元素）保持非模板。
- 1.1.3 只调整 `_M_lvalue_ok` 访问段（public → private），未改任何重载/语义：
  - `variadic` 既有 10 TU / 59 TEST（含 `lvalue_forward_test` 11 TEST、`variadic_forward_test`、`const_volatile_test`）全 PASS；
  - 探针 `variadic-112-probes/ref_matrix.py`（C++14 `fwd` 参照 vs cxx14）：差异仍为 2 项（`lv_int_ref2`/`mix_int_ref`，混合左右值实参 B）；
  - 1.1.2 报告的 P1/B（混合左右值 2^N 族、右值→`A&&`、volatile 元素非 volatile 左值、cv 表 construct/变换）与 P2（契约 #18/#20/#21 文字、`lparamN` 登记）保持登记，本版不重复修改。

## 4. P1 登记（B 类边界，本版不修）

1. **`tuple_size<null_type>::value` 不可 ODR-use**（含 cv 继承面同一符号）：空表全特化类的 `static const` 成员在 header-only C++98 无法类外定义（多 TU 多重定义）；常量表达式读取（数组边界/枚举/比较）可用。1.1.1 P1 既有登记；`typelist.hpp:383` 注记 + `odr_probe.cpp` 证据。
2. **`tag`/`rvalue` 载体特殊成员**：本模块只前向声明 `tag` 并按其 `const tag<X>&` 接收/透传；载体自身定义在 `move.hpp`（`tag<T>`：private 成员 + explicit 构造 + protected 存储构造 + `tag<void>` 私有默认构造占位；`rvalue<T>`：复制即转移的所有权语义）。其特殊成员/访问审计归 move 模块（本任务写作用域外），本模块核对前向声明一致（`class tag`）。
3. **cv 限定类型表**：`construct`/变换（`push_front` 等）不支持 cv 表（incomplete 硬错误，1.1.1 B）；查询（`tuple_size`/`tuple_element`/`contains`/`index_of`）支持 cv 转发。
4. **`construct` 元数上限 8**：9 元以上无特化（编译失败，契约 #16 B）。
5. **混合左右值实参**：1.1.2 B（2^N 族不可行）；本版不涉特殊成员。

## 5. P2

1. **测试入库**：新增 `tests/unit/variadic/special_members_test.cpp`（6 TEST）：
   - `CarrierTrivialAndAggregate`：12 类载体平凡/空/standard-layout/聚合初始化/拷贝赋值；
   - `TypelistCarrierCopyAssign`：类型表载体拷贝/赋值/自赋值 + 静态查询；
   - `ConstructCarrierStateless`：`construct` 空载体、`arity`/元数据 typedef（含 `paramN`/`lparamN`）、C 族 `apply`/`in_place`（0/1/2 元）；
   - `ConstructLvalueFamilyPublicInterface`：`_M_lvalue_ok` 私有化后左值族公开调用仍可用（`RefTarget` 写穿 + `in_place`）；
   - `CvQueryCarriers`：cv 查询载体平凡/空与查询值；
   - `IndexNposOdrUse`：`index_of::npos`、非空表 `tuple_size::value` 的 ODR-use 与空表常量表达式面。
   variadic 单元测试由 **11 TU / 59 TEST** 增至 **12 TU / 65 TEST**。
2. **契约/文档建议（契约文件不在本轮写作用域）**：`docs/test-contract/variadic.md` #20 公开元数据类型补 `lparam1..lparamN`（1.1.2 新增公开扩展）；#18/#21 的「实参按 `const A&`」应更新为左右值两族（1.1.2 P2 遗留）；#20 可注明 `_M_lvalue_ok` 为 private 实现细节。
3. **跨模块注记**：`tag`/`rvalue` 载体特殊成员属 move 模块；`variadic` 前向声明已核对一致，无本模块侧改动。

## 6. 文件与验证

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/variadic/variadic.hpp` | 修改 | 8 个元数特化的 `_M_lvalue_ok` 从 public 移入 private（访问收紧；无重载/语义改动） |
| `tests/unit/variadic/special_members_test.cpp` | 新增 | 载体特殊成员/trivial/聚合/访问/ODR 回归（6 TEST） |
| `docs/验证/1.1.3/variadic.md` | 新增 | 本报告 |

验证（Ubuntu26 / GCC 15.2，`-j3` 串行）：

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j3
ctest --test-dir build -j3
python3 tools/check_contract_refs.py --repo . --module variadic   # 5 项 PASS
python3 tools/test_purity.py --repo . --module variadic --gate    # 8 项 PASS
python3 tools/run_negative_tests.py --repo . --module variadic --jobs 3   # 7/7 PASS
```

### 验证记录（2026-12-18，本机实际输出）

```text
$ cmake --build build -j3
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j3
100% tests passed, 0 tests failed out of 288
（含新增 cxx14_test_unit_variadic_special_members_test #211）

$ ctest --test-dir build -R variadic -j3
100% tests passed, 0 tests failed out of 13

$ python3 tools/check_contract_refs.py --repo . --module variadic
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module variadic --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/run_negative_tests.py --repo . --module variadic --jobs 3
小结：7 项，FAIL 0 项

# 访问控制探针（probe_access.cpp，C++98）
construct::_M_lvalue_ok : 修复前可编译（public）→ 修复后 is private（编译失败）
construct::lparam1 / param1 / detail::construct_param : 公开（编译通过）

# 1.1.2 左右值对拍回归（variadic-112-probes/ref_matrix.py，CXX14_INC 指向本 worktree）
差异 2 项（均为已登记混合左右值 B）：lv_int_ref2 / mix_int_ref；其余 13 项一致
```

variadic 单元测试面：**12 TU / 65 TEST 全 PASS**（基线 1.1.2 为 11 TU / 59 TEST + 新增 `special_members_test.cpp` 6 TEST）；全库 ctest 288/288 通过；负向 7/7 PASS。
