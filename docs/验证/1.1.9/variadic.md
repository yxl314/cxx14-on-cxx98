# variadic 模块 1.1.9 审查报告（声明与链接）

| 项 | 内容 |
|---|---|
| 模块 / 任务 | `variadic`（聚合头 `include/cxx14/variadic/variadic.hpp`，细头 `typelist.hpp`）/ **task-235**（worker w118b-3，承 1.1.8 task-205 / w118b-8） |
| 分支 / 基线 | `ver119/integration`；基线 `main` `1df01f22`（1.1.8 发布后）；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`；本模块改动未提交（铁律：不 commit） |
| 日期 / 环境 | 2026-12-23；Linux x86_64，`g++ (Ubuntu 15.2.0-…) 15.2.0`、`clang++ 22.1.2`；`-m32`（i386，g++/clang++ 均可用） |
| 基准 | 唯一基准：本地 GCC 6.4 源码 `third_party/gcc-6.4/include/c++/6/`（`type_traits`、`tuple`、`utility`、`bits/stl_pair.h` 等）；宿主 `::std` 仅作标准强制可观察语义补充，不作实现定义/oracle |
| 写域 | `include/cxx14/variadic/**`、`include/cxx14/detail/variadic/**`、`tests/{unit,cxx14,negative}/variadic/**`、`docs/test-contract/variadic.md`、`docs/验证/1.1.9/variadic.md` |

## 0. 结论摘要

| 项 | 结论 |
|---|---|
| P0 | **0 项**：两公开头 0 改动（`variadic.hpp` 928 行、`typelist.hpp` 376 行不变）；无声明/链接/ODR 缺陷 |
| P1 / B 类边界 | **4 项**（§1.5 B4–B7）：B4 全特化 `tuple_size<null_type>::value` 不可 odr-use；B5 `typelist` 尾参数默认实参；B6 `tag<X>` 前向声明/包含顺序；B7 `construct::apply`/`in_place` 重载族取址消歧 |
| P2 | **5 项（均已闭环）**：① 新增 2-TU 链接/ODR 测试 1 TU / 5 TEST（+ `_tu2.cpp`、`_shared.hpp`）；② 新增负向 1 条（#12）；③ 1.1.8 既有 attr 测试潜伏 odr-use 修复；④ 契约 `variadic.md` §0/§1/§1.5/§3/§7/§8/§11 同步；⑤ 本报告 |
| C / D / TLS | C 保持 2 条（#32 裸模板逗号、#33 可变参数模板/参数包/完美转发）；D 0；TLS 不适用（公开/内部均无 `thread_local`/`__thread` 载体，无缺口） |
| 既有结论 | 1.1.8 P0=0、B1–B3 边界保持；1.1.7 P0=0（`_M_lvalue_ok` 私有访问负向保持）；1.1.6 P0=0；无回退 |
| 验证概览 | cxx14 5 TU / 18 TEST 在 g++/clang++ 的 x64 `-O2`/`-O0`、`-m32 -O2` 三档均 18/18 PASS；unit 14 TU / 79 TEST（C++98）两编译器 79/79 PASS；负向 12/12（两编译器）；purity 16/16；contract 5/5（32 A/B 行 + 7 B 边界行，199 标记/18 文件）；`nm` 强符号 0；独立 cmake/ninja `ctest -R variadic` **20/20 PASS**；include 1492/21 PASS；license total=1193 bad=0；`git diff --check` 0 |

## 1. 范围、口径与 P 级定义

- **范围**：2 个公开头（`variadic.hpp` 928 行、`typelist.hpp` 376 行，合计 1304 行）与 14 个单元测试 TU / 79 TEST、5 个 cxx14 TU / 18 TEST、12 条负向；34 条 A/B 接口契约行（A10/B22/C2/D0）与 7 条 B 边界行（1.1.8 B1–B3、1.1.9 B4–B7）。
- **审查维度**（`接口属性审查范围.md` §6.1）：`static`/`inline`/`friend`/`using`/默认实参、类外定义与 ODR-use、`extern "C"`、`extern template`/显式实例化、匿名命名空间、内部链接与重复强符号、静态数据成员、友元/重载取址、命名空间与可见性；重点 C++14 类模板静态成员/constexpr 成员 ODR-use 与 C++98 模拟载体边界。
- **P 级定义**（§6.3）：**P0** = 公开 API 声明/链接/ODR 与 C++14 或 GCC 6.4 可观察语义不符（默认实参改变值初始化、inline 函数引用内部链接实体、可 odr-use 成员缺类外定义导致链接失败、重复强符号、`extern` 声明无定义、hidden friend 不可见、`using` 泄漏可观察名等）；**P1** = C++98/旧编译器/平台/链接期负向等无法在本套件可靠表达者 → 登记 B；**P2** = 测试/契约/报告同步。
- **负向框架限制**：`tools/run_negative_tests.py` 仅 `-c` 编译，不链接；链接期负向不伪造。本模块以 2-TU 正向下游链接运行 + `nm` 符号表佐证 ODR；B4 的"取址链接失败"以 scratch 链接探针与 1.1.8 测试潜伏缺陷实证（见 §3、§5）。
- **本机简化验证**：独立 build 目录 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-3/cmake-build`，仅构建并运行 variadic 相关 ctest（20 项）；全量 `build-1.1.9` / 三机矩阵由 lead 收口。

## 2. C++14 规范清单与对照表

| 主题 | C++14 要求 / GCC 6.4 基准 | 本库 1.1.9 状态 | 判定 |
|---|---|---|---|
| 类模板静态成员可 odr-use | C++14 [basic.def.odr]/3、[temp.inst]：类模板静态数据成员一旦 odr-use（取地址/绑引用）须有定义；GCC 6.4 `std::tuple_size`/`tuple_element` 对 `std::tuple`/`pair`/`array` 提供类外定义 | `typelist.hpp` 偏特化 `tuple_size<typelist<...>>::value`、`contains<...>::value`、`index_of<...>::value`/`npos` 均有类外定义（`:225–:249`、`:354–:373`）；2-TU 取址链接运行通过 | 符合（B4 为全特化边界） |
| 全特化静态成员无类外定义 | 全特化类非模板，header-only 给类外定义会多 TU 多重定义；`value` 只可作常量表达式读取（[basic.def.odr] 不 odr-use） | `tuple_size<null_type>::value` 仅类内初始化（`typelist.hpp` 全特化处），注释 `:346–:352` 明确边界；取址在 `-O0` 链接失败（B4）；1.1.8 attr 测试已改为一元 `+` 值读取 | 既有 B4（登记 + 测试固化） |
| 类模板默认实参 | C++14 [temp.param]/9：默认实参在类模板尾参数仅一处；C++98/14 语义一致；跨 TU 写法等价 | 两公开头唯一默认实参 `typelist.hpp:42` `template <typename H, typename T = null_type>`；`typelist<int>` 与 `typelist<int, null_type>` 跨 TU 取址/类型一致；`construct` 无默认实参 | B5（登记） |
| 前向声明与包含顺序 | 仅以前向声明使用类型模板参数合法（[temp.param] 14.1；`tag<X>` 作为 ctor 形参类型不要求完整）；完整定义仅在 `get()` 调用处需要 | `variadic.hpp` 对 `cxx14::tag` 仅前向声明、不包含 `move.hpp`；先 `variadic.hpp` 后 `move.hpp` 及反向均可行；目标 ctor 消费 `tag::get()` 时由定义方提供完整定义 | B6（登记） |
| 重载集取址消歧 | [over.over] 13.4：取重载函数地址须目标类型唯一确定；`auto` 不可用于重载集 | `construct` 1~8 元每特化 `apply`/`in_place` 各有 const&/值转发族与左值族两族同名重载；`auto p = &...::apply` 两编译器均编译失败（负向 #12）；typedef 函数指针取址跨 TU 可寻址可调用 | B7（登记 + 负向） |
| 非内联/强符号/重复定义 | 头文件库全部函数/成员定义须 inline 或模板（[basic.def.odr]）；不得产生非弱强符号 | 两公开头无 `inline` 关键字、无非模板函数定义；`static` 成员函数均为模板/类内定义；`nm -C` 全头 TU 的 `cxx14::` `T/D/B/R` 强符号 **0**（g++/clang++） | 符合 |
| `using`/`friend`/`extern`/匿名命名空间 | 公开头不得 `using` 泄漏可见名、不得有可观察 `extern "C"`/`extern template`、匿名命名空间类型不得进公开签名 | 两公开头 `using` 0、`extern` 0、`friend` 0、匿名命名空间 0、`extern "C"` 0、`extern template` 0；`operator` 4 处均为注释 | 符合 |
| `static` 局部量 / 内部链接实体取址 | inline 函数内 `static` 局部量跨 TU 唯一；内部链接实体不得被 inline 函数/模板取址（[basic.def.odr]/6） | 两公开头无函数内 `static` 局部量；`_S_test` 等 `static` 成员函数仅声明用于 `sizeof`（不求值、不取址，无 ODR-use）；无内部链接外部可见实体 | 符合 |
| 类外定义形态（C++98 兼容） | C++98 起类模板静态成员类外定义语法 `template <...> T C<...>::m;`；偏特化成员可定义；全特化不可在头内定义 | 10 处类外定义均为模板偏特化/主模板形态；C++98 `-std=c++98 -pedantic-errors` 编译通过（unit 79/79） | 符合 |
| 负向/链接期边界 | 链接错误无法以 `-c` 负向套件表达 | 以 2-TU 正试 + `nm` + scratch 链接探针佐证；B4 取址链接失败不写成负向 | 说明（§5 B4） |

## 3. 审计方法与原始证据

1. **grep 全头扫描**（`include/cxx14/variadic/*.hpp`，1.1.9 时点）：
   - `using ` 0、`\bextern\b` 0、`\bfriend\b` 0、`\binline\b` 0、`namespace {` 0、`virtual`/`override`/`final` 0、`thread_local`/`__thread` 0、`alignas`/`alignof`/`[[` 0。
   - `\boperator\b` 4 处均为注释（`variadic.hpp:30/203/205` 说明函数对象/左值引用；`:282` "operator new 抛异常"），无运算符声明。
   - `CXX14_NORETURN|CXX14_ALIGN|CXX14_ALIGNOF|CXX14_DETAIL_NOEXCEPT` 1 处为 `variadic.hpp:40` 注释（1.1.8 已登记）。
   - 默认实参：`= *null_type` 1 处（`typelist.hpp:42`）；无其他类模板/函数默认实参（`construct` 的 `paramN`/`lparamN` 为显式 typedef）。
2. **静态数据成员与类外定义**：
   - `variadic.hpp` 无静态数据成员；`construct` 0~8 元特化含 `enum { arity = N }`、`typedef` 与 `static` 成员函数（`apply`/`in_place`），无类外定义需求；`_M_lvalue_ok` 为私有静态成员函数声明（仅用于 SFINAE `decltype`，不求值不取址）。
   - `typelist.hpp` 静态数据成员 10 个 `value` + 3 个 `npos` 声明（含 cv 转发特化）；类外定义：`index_of<null_type, T>::npos` :225–:226、`index_of<typelist<H, Tail>, T>::npos` :236–:237、`index_of<typelist<T, Tail>, T>::npos` :247–:249、`tuple_size<typelist<H, T>>::value` :354–:355、`contains<null_type, T>::value` :357–:358、`contains<typelist<H, Tail>, T>::value` :360–:361、`contains<typelist<T, Tail>, T>::value` :363–:364、`index_of<null_type, T>::value` :366–:367、`index_of<typelist<H, Tail>, T>::value` :369–:370、`index_of<typelist<T, Tail>, T>::value` :372–:373（共 10 处、覆盖全部偏特化/主模板成员）。
   - 唯一无类外定义者为全特化 `tuple_size<null_type>::value`（`typelist.hpp` :346–:352 注释明示）→ B4。
3. **GCC 6.4 基准对照**：`third_party/gcc-6.4/include/c++/6/type_traits`（`tuple_size`/`tuple_element` 主模板 + 偏特化；`value` 定义模式）与 `tuple`/`bits/stl_pair.h`/`utility`（std 类型表的类外定义）；GCC 无 `null_type`/`typelist` 对应设施，B4 为本库 C++98 载体自定边界。GCC 6.4 `ratio`（`ratio` 的 `num`/`den`）与 `chrono` 等不属于本模块，不在本条登记。
4. **scratch 探针**（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-3/varprobe`，非入库；g++/clang++，x64 与 `-m32`）：
   - (`a`) 偏特化 `value`/`npos` 跨 TU 取址（`const bool*`/`const std::size_t*`）在 `-O0`/`-O2` 链接通过并地址一致（2-TU 运行实证）。
   - (`b`) `&tuple_size<null_type>::value` 编译通过，但 `-O0` 链接报 `undefined reference to cxx14::tuple_size<cxx14::null_type>::value`（g++ 与 clang++ 同样）；`-O2` 常量折叠后不取址（编译器行为，不可依赖）→ 实证 B4 语义为"只可常量表达式读取、不可 odr-use"。
   - (`c`) `auto p = &cxx14::variadic::construct<t, typelist<int>>::apply;`：g++ `error: unable to deduce 'auto' from '& cxx14::variadic::construct<t, cxx14::typelist<int> >::apply'`；clang++ `error: variable 'p' with type 'auto' has incompatible initializer of type '<overloaded function type>'` → 负向 #12。
   - (`d`) `tag<X>` 包含顺序：`variadic.hpp` 先于/后于 `move.hpp`、以及经伞头均编译通过；跨 TU 传递 `tag<X>` 并由另一 TU 的目标 ctor `get()` 消费通过（2-TU 用例）。
5. **符号表探针**：`printf '#include <cxx14/variadic/variadic.hpp>\nint main(){return 0;}\n' > nm_tu.cpp && g++ -std=c++14 -O0 -fkeep-inline-functions -Iinclude -c nm_tu.cpp` → `nm -C | grep -E ' [TDBR] ' | grep 'cxx14::'` 计数 g++ 0、clang++ 0（clang++ 忽略 `-fkeep-inline-functions` 警告，仍 0）。
6. **负向诊断探针**：`neg_variadic_apply_address_ambiguous.cpp` 两编译器均按 `NEG-EXPECT` 命中且 `NEG-LINE` 指向 `auto p = &...::apply;` 行；runner 12/12。
7. **框架命令**：`run_negative_tests.py --module variadic --cxx g++/clang++`、`test_purity.py --module variadic --gate`、`check_contract_refs.py --module variadic`、独立 cmake/ninja + `ctest -R variadic`、`check_test_includes.py`、`check_license_headers.py`、`git diff --check`（结果见 §7）。

## 4. P0 判定与修复

**P0 = 0 项**，库实现头 0 改动。逐项排除：

- **可 odr-use 成员缺定义**：偏特化 `tuple_size`/`contains`/`index_of` 的 `value`/`npos` 均有类外定义（§3.2），跨 TU 取址链接运行通过；全特化 `tuple_size<null_type>::value` 按设计不可 odr-use，登记 B4 而非 P0。
- **默认实参**：唯一默认实参 `typelist` 尾参数，C++98/14 与 GCC 6.4 语义一致，跨 TU 等价；无"默认实参改变值初始化"类缺陷。
- **内部链接/ODR**：无 `static` 自由函数、无函数内 `static` 局部量、无内部链接实体被 inline/模板取址；`_S_test` 仅 `sizeof` 不求值；`nm` 强符号 0。
- **重复强符号/多重定义**：全部定义在类内或模板；类外定义均为模板；2-TU 链接无重复定义。
- **可见性/友元**：两公开头无 `friend`、无 hidden friend；`tag` 为公开类模板（前向声明），无"限定名不可见"问题；`using` 0、匿名命名空间 0、`extern "C"` 0。
- **既有结论**：1.1.8 P0=0、1.1.7 P0=0、1.1.6 P0=0 未回退（unit 与 cxx14 全量回归 PASS）。

## 5. P1 / B 类边界与 C 类（登记，不改）

| 边界 | 类 | 语义 / 为什么不是 P0 | 证据 |
|---|---|---|---|
| B4 `tuple_size<null_type>::value` 不可 odr-use | B | 全特化类静态成员在 header-only C++98 下无法给类外定义（多 TU 会多重定义）；作为常量表达式读取完全可用，仅取地址/绑引用需定义 → 链接失败。非公开 API 缺陷，属 C++98 载体边界（GCC 6.4 `std::tuple_size` 有类外定义，但本库 C++98 载体无法对全特化这样做） | 探针 (`b`)：`-O0` 两编译器 `undefined reference`；2-TU 用例 `NullTypeTupleSizeIsValueOnlyBoundary`（`// CONTRACT: variadic:B4`）；1.1.8 attr 测试潜伏 odr-use 已修（§6.3）；契约 §1.5 B4/§7.10 |
| B5 `typelist<H, T = null_type>` 尾默认实参 | B | C++14 标准语义（默认实参在类模板尾参数）在 C++98 语法下等价；跨 TU 两写法一致；不是缺陷 | 2-TU 用例 `DefaultedTailAndMacroExpansionsAgreeAcrossTus`（`// CONTRACT: variadic:B5`）；契约 §1.5 B5 |
| B6 `tag<X>` 前向声明/包含顺序 | B | `variadic.hpp` 只前向声明 `tag`，不依赖 `move.hpp`；若目标 ctor 不解引用 `tag`（只透传）则无需完整定义；包含顺序无关 | 2-TU 用例 `TagForwardingComposesAcrossTusAndUsesForwardDeclaration`（`// CONTRACT: variadic:B6`）；探针 (`d`)；契约 §1.5 B6 |
| B7 `construct::apply`/`in_place` 重载族取址消歧 | B | 1~8 元特化各有 const&/值转发族与左值族两族同名重载（C++98 无转发引用，用两族近似）；成员函数取址须显式函数指针类型，`auto`/裸取址不可推导；这是重载面事实而非缺陷 | 负向 `neg_variadic_apply_address_ambiguous.cpp`（#12）；2-TU 用例以 typedef 函数指针跨 TU 取址；探针 (`c`)；契约 §1.5 B7 |

- **C 类**（不变，2 条）：#32 含裸模板逗号的类型实参必须 typedef 中转（VARIADIC-001）；#33 可变参数模板语法/参数包/引用折叠/完美转发不提供。
- **D 类**（不变，0 条）。
- **TLS**：两头 `thread_local`/`__thread` 0 命中，无公开 TLS API、无内部载体；1.1.8 B3（TLS 不豁免 0 元默认构造）负向 #11 保持 PASS。

## 6. P2 与测试补充

### 6.1 新增 2-TU 跨 TU 链接/ODR 测试

- 新增 `tests/cxx14/variadic/variadic_cxx14_link_odr_test.cpp`（306 行 / 5 TEST / 27 条 `// CONTRACT:` 标记）+ `variadic_cxx14_link_odr_test_tu2.cpp`（112 行）+ `variadic_cxx14_link_shared.hpp`（101 行；本地 helper 头，经 `"variadic_cxx14_link_shared.hpp"` 相对包含；无 gtest/内部宏依赖）。
- 用例：
  1. `TypelistQueriesAndTransformsAreOdrUsableAcrossTus`：跨 TU 取址 `tuple_size<typelist<...>>::value`、`contains<...>::value`、`index_of<...>::value`/`npos`，比对两 TU 地址相等与值；`tuple_element`/`push_front`/`push_back`/`concat` 类型一致。
  2. `ConstructEntryPointsAreOdrUsableAcrossTus`：1~8 元 `apply`/`in_place` 两族各以目标函数指针 typedef 在第二 TU 取址、本 TU 调用，返回类型/值一致。
  3. `TagForwardingComposesAcrossTusAndUsesForwardDeclaration`：两 TU 在不同包含顺序下转发 `tag<X>` 并由目标 ctor 消费，值/所有权正确。
  4. `DefaultedTailAndMacroExpansionsAgreeAcrossTus`：`typelist<int>` 与 `typelist<int, null_type>` 跨 TU 类型/值一致；`CXX14_TYPELIST` 宏族展开与显式表一致。
  5. `NullTypeTupleSizeIsValueOnlyBoundary`：B4 边界锁定，`tuple_size<null_type>::value == 0` 仅作一元 `+`/值读取（`// CONTRACT: variadic:B4`）。
- 契约标记覆盖行：1–14、16–20、27、28、29、31 及 B4/B5/B6（共 27 条）。

### 6.2 新增负向 1 条（`tests/negative/variadic/`，`NEG-STD: c++14`）

- `neg_variadic_apply_address_ambiguous.cpp`（§3 第 12 项）：`auto p = &cxx14::variadic::construct<target_probe, typelist<int>>::apply;` 裸取址重载族必须编译失败；`NEG-EXPECT: unable to deduce|overloaded function type|couldn.t deduce|incompatible initializer|unable to resolve`，`NEG-LINE` 指向取址行。理由：B7 声明面锁定，防未来合并/改名重载使 `auto` 可推导（声明面回归）。
- 负向清单合计 **12 条**（8 条 C++98 + 4 条 C++14：1.1.7 复核 1 + 1.1.8 2 + 1.1.9 1）；同时修正 1.1.8 契约"9 条 C++98 + 2 条"的笔误为"8 条 C++98 + 4 条 C++14"。

### 6.3 既有测试同步（潜伏 ODR-use 修复）

- `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp:487` 原 `EXPECT_EQ(0u, (::cxx14::tuple_size<::cxx14::null_type>::value));`：gtest `EXPECT_EQ` 以 const 引用比较，绑定全特化静态成员即 odr-use；x64 `-O2` 被常量折叠掩盖，x64 `-O0` 与 `-m32 -O2` 链接报 `undefined reference to cxx14::tuple_size<cxx14::null_type>::value`（g++/clang++ 均复现）。
- 修复：改为 `EXPECT_EQ(0u, (+::cxx14::tuple_size<::cxx14::null_type>::value));` 并加注释（按 B4 值读取）；三档复测 PASS。此修复仅 1 处断言改写，不改变测试语义，属 P2（1.1.8 测试当时只跑 `-O2` 未暴露）。

### 6.4 契约同步 `docs/test-contract/variadic.md`（255 → 309 行；`+83 / −29`）

- §0：测试目录（cxx14 4/13 → **5 TU / 18 TEST**；负向 11 → **12 条**）、A/B 计数（新增 §1.5 B 边界 4 条，B 边界行 7 条，逻辑总计 41 行）、完成状态前置 1.1.9 段。
- §1：行 1–14、16–20、27、28、29、31 证据追加 2-TU 用例；新增 **§1.5 1.1.9 声明与链接 B 类边界**（B4–B7 表，表头含"契约点"）。
- §3：标题 11 → **12 个 TU**，新增第 12 行；运行器段落 11 → **12**（1.1.9 实测 2026-12-23）。
- §7：新增第 10 条"1.1.9 声明/链接边界"；§8：1.1.9 更新说明 + 验收条目（负向 12、2-TU 用例、cxx14 5 TU/18 TEST）；§11：新增"1.1.9 声明与链接审查（task-235）"（11.1–11.3）。
- 未改 `docs/test-contract/cxx14.md`（由 lead/task-236 汇总）。

## 7. 验证命令与结果（真实执行，2026-12-23，本机）

| 验证 | 命令 / 配置 | 结果 |
|---|---|---|
| cxx14 正向（x64 `-O2`） | g++ / clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -Ithird_party/googletest/include`，5 TU（含 2-TU link）链接 gtest | 各 18/18 PASS，0 告警 |
| cxx14 正向（x64 `-O0`） | 同上 `-O0`（暴露 B4 取址链接） | 各 18/18 PASS |
| cxx14 正向（`-m32 -O2`） | 同上 `-m32 -O2`（`i386`），`-m32` gtest 库 | 各 18/18 PASS |
| unit C++98 回归 | g++ / clang++ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`，14 TU | 各 79/79 PASS（15 test cases） |
| 负向 | `python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++` / `clang++` | 各 12/12 PASS、FAIL 0 |
| 纯净度 | `python3 tools/test_purity.py --repo . --module variadic --gate` | 16/16 PASS、FAIL 0（R1–R16 均 0；初跑 R1 报本地 helper 相对包含形式，已改 `"variadic_cxx14_link_shared.hpp"` 通过） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module variadic` | 5/5 PASS（32 A/B 行 + 7 B 边界行；199 标记/18 文件） |
| include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1492 条 cxx14 include，21 个头，0 细粒度/detail） |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1193 derived=68 self=1125 bad=0` |
| 独立 CMake/Ninja + ctest | 重新 configure（`cmake -S . -B /home/wpx/桌面/tmp/cxx14-119-build-w118b-3/cmake-build -G Ninja -DCMAKE_BUILD_TYPE=Release`）→ 构建 20 个 variadic 测试目标（rc=0）→ `ctest -R variadic --output-on-failure` | **20/20 PASS**（19 个 `cxx14_module_variadic` + 1 个 `xintegration_utility_traits_variadic_test`），0.15 s |
| 强符号探针 | `nm -C` 全 `variadic.hpp` TU | `cxx14::` `T/D/B/R` 强符号 0（g++/clang++） |
| 差异卫生 | `git diff --check` | 0 告警 |
| 刷新后重跑 | 新增/修改后重跑 negative×2、purity、contract、includes、license、ctest、三档正试 | 全部 PASS（上表为最终结果） |

- scratch/构建产物：`/home/wpx/桌面/tmp/cxx14-119-build-w118b-3/{varprobe,varbuild,varbuild2,cmake-build}`（非入库）。
- 本模块改动文件：M `docs/test-contract/variadic.md`、M `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp`；新增 `tests/cxx14/variadic/variadic_cxx14_link_odr_test.cpp`、`variadic_cxx14_link_odr_test_tu2.cpp`、`variadic_cxx14_link_shared.hpp`、`tests/negative/variadic/neg_variadic_apply_address_ambiguous.cpp`、`docs/验证/1.1.9/variadic.md`；库头 0 改动。

## 8. 跨模块登记、风险与遗留

- **库头 0 改动**：`include/cxx14/variadic/**` 未改，其他模块（`functional/bind`、`utility/index_sequence` 等使用 `typelist`/`construct`）无 ABI/行为变化；`typelist`/`tag` 互操作仅按既有前向声明约定（B6），未增依赖。
- **跨模块注意（B4）**：任何模块的 `tests/cxx14/**` 若以 `EXPECT_EQ`/`const&` 绑定 `tuple_size<null_type>::value`，在 `-O0`/`-m32` 下可能链接失败；本轮 grep 全仓测试仅 variadic 存在该模式（1.1.8 attr 测试已修），其他模块使用 `vtest::meta_value` 或 `==` 比较，无 odr-use；建议 lead 在 umbrella/全量 `-O0` 复核时留意。`tuple_size<null_type>::value` 的可 odr-use 边界由 B4 登记，不改库。
- **跨模块 `tag`**：`cxx14::tag` 定义归 `move` 模块所有，本模块仅前向声明；2-TU 用例验证两包含顺序，不要求 move 改动；若未来 `move.hpp` 改变 `tag` 可见性需同步 B6。
- **契约汇总**：`docs/test-contract/cxx14.md` 与 `docs/cxx14.md` 的 variadic 行计数（cxx14 5 TU / 18 TEST、负向 12 条、b 边界 B4–B7）由 lead/task-236 汇总，本任务不编辑。
- **残余风险**：本机仅 GCC 15.2 / Clang 22.1；C++14 严格档与 `-m32` 已测，GCC 4.4.7 / Clang 3.4 等老编译器未复核；链接期负向无法入负向套件（以 2-TU/`nm`/探针佐证）；B4 在 `-O2` 下随常量折叠表现不同（不可依赖，边界以 `-O0` 行为为准）；覆盖率/mutation 工具本轮不重跑（历史记录见契约 §4/§5）。

## 9. 未执行声明与结论

- **未执行**：全量 `build-1.1.9` 构建与三机矩阵（由 lead 汇总）；老编译器（GCC 4.4.7 / Clang 3.4 等）实测；覆盖率 `coverage_report.py` / mutation 工具重跑；链接期负向（框架不支持，未伪造）；全仓 `ctest`（仅构建并运行 variadic 相关 20 项）；未 commit / 未 push / 未切分支。
- **结论**：variadic 模块 1.1.9 声明与链接审查 **P0 = 0**、库实现头 0 改动；登记 B 类边界 4 项（B4–B7）、C 类 2 条不变、D 类 0；新增 2-TU 链接/ODR 测试 1 TU / 5 TEST、负向 1 条并修复 1.1.8 测试 1 处潜伏 ODR-use；cxx14 5 TU / 18 TEST 三档 × 两编译器全 PASS，unit 79/79 PASS，负向 12/12，purity 16/16，contract 5/5，ctest 20/20；契约与报告已同步，待 lead 汇总 `cxx14.md`/`cxx14 兼容说明` 计数。
