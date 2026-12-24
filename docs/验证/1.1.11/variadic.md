# 1.1.11 负向测试修订 · variadic 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类；删除实现假设负向） |
| 模块 | `variadic`（`variadic.hpp` 928 行 + `typelist.hpp` 376 行） |
| 任务 | task-277（worker w118b-3） |
| 分支 / 基线 | `ver1111/integration`，HEAD `40de7fe5`；工作树 `/home/wpx/桌面/tmp/cxx14-111-base` |
| 参考 | C++14 N4140（[temp.arg.type] 14.3.1、[over.match] 13.3、[over.over] 13.4/1、[expr.new] 5.3.4、[class.static.data] 9.4.2、[dcl.type.cv]、[meta]、[tuple.helper] 20.4.2.5）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/type_traits:69-81`、`tuple:1240-1243` 与 `include/cxx14/variadic/**`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 仅作标准强制可观察语义补充 |
| 结论 | 负向 **14 条 → 10 条**；分类 **N1 6 / N2 4 / N3 4（删除）**；**N3 清零**；未发现需改库的“本应支持却被锁”接口（#13 记释放候选/待立项，本轮不改库、不列 P0）；库源码 `include/**`、正测、CMake **零改动** |
| 改动 | 删 4 条 N3（`tests/negative/variadic/` 4 文件）；保留 10 条仅补 1.1.11 分类注释；`docs/test-contract/variadic.md`（§0/§1.4–1.6/§3/§7/§8/§9/§12 注记 + 新增 §13）；本报告 |
| 状态 | **完成**（本机两编译器负向/契约/纯度/ctest 已实测并回填；三机 8 配置未执行，见 §9） |

## 0. 结论摘要

- 对 `tests/negative/variadic/` 全量 **14 条**逐条作 N1/N2/N3 判定（规则见 `docs/1.1.11计划书.md` §3、`接口属性审查范围.md` §7.6，与 `docs/验证/1.1.11/README.md` 口径一致）：**N1 = 6、N2 = 4、N3 = 4**。
- **N3 清零（删 4 条，全部删除，无改写）**：
  - 原 #8 `neg_variadic_private_lvalue_detector.cpp`、原 #9 `neg_variadic_private_lvalue_detector_cxx14.cpp`：锁内部判定器名 `_M_lvalue_ok` 的私有访问（`construct` 1~8 元特化私有左值族判定器）——内部名/实现细节，C++14 标准不要求该成员存在，非标准可观察面。
  - 原 #10 `neg_variadic_not_overaligned.cpp`：锁元载体自然对齐 1（`alignof(...) == 1`）——ABI/实现形状；C++14 只要求空类对齐 ≥1、不要求 ==1，属本库 ABI 选择；对齐回归由正测 `MetaCarriersHaveNaturalAlignmentAndNoOverAlignment` 的 `alignof(...) == 1` 继续锁定。
  - 原 #13 `neg_variadic_tuple_size_value_type_absent.cpp`：锁 B8 value-only 成员形状（`tuple_size` 无 `value_type`）——“无某成员”不属 C++14 禁止项，属实现成员面选择；按 lead 裁定（m05791）：**按 N3 删除；§5 记“释放候选/待立项（B8 value-only 形状；本轮不改库；1.1.12 再定是否立项，不列 P0）”**。
- **N1 保留 6 条并补 C++14 依据**（原 #3/#6/#7/#11/#12/#14 → 新 #3/#6/#7/#8/#9/#10）：括号不是合法 type-id（[temp.arg.type]）、`tuple_element` 越界（[tuple.helper]）、实参多于形参无可行函数（[over.match]）、`new T()` 默认构造要求不被 TLS 豁免（[expr.new]）、重载族裸取址无目标类型（[over.over]/1）、`static const` 成员赋值只读（[class.static.data]/[dcl.type.cv]）。每条以 C++14 条款 + 宿主 std 探针（§4）实证。
- **N2 保留 4 条并写替代写法**（原 #1/#2/#4/#5 → 新 #1/#2/#4/#5）：`construct` 9 元（0~8 定长 B 边界）、`CXX14_TYPELIST` 9 元（宏元数 1~8）、裸模板逗号（预处理逗号切分）、`CXX14_TYPELIST()` 空调用（C++98 预处理不区分零实参）；替代写法见 §5。
- 计数：负向 14 → **10**（7 条 C++98 档 + 3 条 `NEG-STD: c++14`）；正测未改：`tests/cxx14/variadic/` **6 TU / 24 TEST**、`tests/unit/variadic/` **15 TU / 82 TEST**；契约 `variadic.md` 360 → **410 行**（A/B 接口契约行 32 条 + B 边界行 10 条不变；标记 261 个/20 文件）；库实现头 0 改动。
- 验证（§7）：负向 runner g++ **10 项 PASS 10 / FAIL 0**、clang++ **10/10 PASS 0 FAIL**；`ctest -R variadic` **22/22 PASS**（0.14s；unit 15 + cxx14 6 + integration 1）；`check_contract_refs --module variadic` **5/5 PASS**；`test_purity --module variadic --gate` **16/16 PASS（R1–R16 全 0）**；license `total=1278 derived=68 self=1210 bad=0`；scoped `git diff --check` rc=0。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/无可行匹配/无此接口（ill-formed、overload resolution 无可行函数、const 只读等）；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款 + 宿主/GCC 6.4 依据 + 真实诊断 |
| N2 | C++14 合法但 C++98 语言/预处理/载体不可表达（无变长模板、无 0 元宏、预处理逗号切分、0~8 定长），且有替代写法 | 保留；写清替代写法（§5/§13） |
| N3 | 旧契约/旧分类/实现细节推导，非标准要求；锁内部名/实现形状/ABI 选择 | 删除（N3 清零）；确属接口缺口转“释放候选/待立项”另报，不列 P0、不改库 |

- `NEG-STD` 规则：10 条中 3 条显式 `// NEG-STD: c++14`（原 #11/#12/#14 → 新 #8/#9/#10），7 条无 `NEG-STD` 行（默认 C++98 档）；保留文件头零改动。
- 依据顺序：C++14 条款 → GCC 6.4 基线源码锚点 → 宿主 std/本库探针实测。
- 底线：不新增库 API、不改库源码（确需改库先回报 lead）；被删 N3 的公开面/ABI 回归由既有正测承担，不丢覆盖。

## 2. 14 条分类总表

> 旧 # = 1.1.10 基线编号（14 条）；新 # = 删除 4 条后的当前编号（10 条）：旧 #1–#7 → 新 #1–#7，旧 #8/#9/#10 删除，旧 #11 → 新 #8，旧 #12 → 新 #9，旧 #13 删除，旧 #14 → 新 #10。完整旧↔新↔类↔依据同步在契约 §3/§13。

| 旧 # | 新 # | 用例（`tests/negative/variadic/`） | 判定 | 依据 / 替代写法 |
|---|---|---|---|---|
| 1 | 1 | `neg_variadic_construct_nine_args.cpp` | **N2** | C++14 合法 9 参构造；C++98 无变长模板，`construct` 只特化 0~8（B 类元数边界）；替代：拆 ≤8 元分步构造/聚合包装后传入，或直接 `new T(...)`；类型表本身无元数上限（手写嵌套 `typelist<...>`） |
| 2 | 2 | `neg_variadic_macro_nine_args.cpp` | **N2** | C++14 合法 9 元列表，宏族 `CXX14_TYPELIST` 只支持 1~8 元（显式 `CXX14_TYPELIST_ARITY`）；替代：`CXX14_TYPELIST_8(前 8 元)` + 手写尾元 `typelist<尾元>`，或拆 ≤8 元构造 |
| 3 | 3 | `neg_variadic_paren_workaround.cpp` | **N1** | [temp.arg.type] 14.3.1：模板实参须为 type-id，`(T)` 不是合法 type-id（VARIADIC-001）；宿主探针 `X<(int)>` 两编译器均失败；替代：typedef 中转后传别名（`CXX14_TYPELIST(alias)`）或直接写 `typelist<...>` |
| 4 | 4 | `neg_variadic_bare_template_comma.cpp` | **N2** | 预处理按逗号切分宏实参，裸模板逗号 `T<int,int>` 被当作分隔符（C++14 亦不可直接传）；替代：先 `typedef` 起别名再 `CXX14_TYPELIST(alias)`，或直接写 `cxx14::typelist<...>` |
| 5 | 5 | `neg_variadic_empty_macro_call.cpp` | **N2** | C++98 预处理无法区分“零实参”与“一个空实参”，不提供 `CXX14_TYPELIST_0`/`CXX14_TYPELIST()`；替代：空类型表直接写 `cxx14::null_type`；1~8 元用 `CXX14_TYPELIST(...)` |
| 6 | 6 | `neg_variadic_tuple_element_oob.cpp` | **N1** | [meta]/[tuple.helper] 20.4.2.5：`tuple_element<I,T>` 要求 `I < tuple_size<T>::value`；宿主 `std::tuple_element<2, std::tuple<int,char>>` 两编译器 `static assertion failed: tuple index must be in range` |
| 7 | 7 | `neg_variadic_construct_arity_mismatch.cpp` | **N1** | [over.match] 13.3 / [expr.call]：实参多于可行函数形参且无默认实参 → 无可行函数；宿主 `std::pair<int,int> p(1,2,3)` 两编译器 no matching ctor/function |
| 8 | — | `neg_variadic_private_lvalue_detector.cpp` | **N3（删）** | 锁内部私有判定器名 `_M_lvalue_ok` 访问控制（C++98 档）；内部名/实现细节，非标准可观察面；公开面由正测/公开合约覆盖（§3） |
| 9 | — | `neg_variadic_private_lvalue_detector_cxx14.cpp` | **N3（删）** | 同上（C++14 档）；删除后不再以内部名作公开契约门禁（§3） |
| 10 | — | `neg_variadic_not_overaligned.cpp` | **N3（删）** | 锁元载体自然对齐 1（ABI 选择，C++14 只要求空类对齐 ≥1）；回归由正测 `alignof(...) == 1` 静态断言锁定（§3） |
| 11 | 8 | `neg_variadic_thread_local_no_default_ctor.cpp` | **N1** | [expr.new] 5.3.4：`new T()` 要求可访问默认构造；`thread_local` 存储/初始化上下文不改变该要求；宿主 `thread_local nd* p = new nd();`（`nd` 仅 `explicit nd(int)`）两编译器 no matching ctor/function |
| 12 | 9 | `neg_variadic_apply_address_ambiguous.cpp` | **N1** | [over.over] 13.4/1：重载函数名取址须由目标类型唯一确定，无目标类型上下文 ill-formed；宿主 `auto p = &std::vector<int>::begin;` g++ `unable to deduce 'auto'` / clang++ `incompatible initializer of type '<overloaded function type>'` |
| 13 | — | `neg_variadic_tuple_size_value_type_absent.cpp` | **N3（删）** | 锁 B8 value-only 成员形状（`tuple_size` 无 `value_type`）；“无某成员”非 C++14 禁止项，属实现成员面选择；**释放候选/待立项**（§3/§5；GCC 6.4 `std::tuple_size<tuple<...>> : public integral_constant<size_t, sizeof...>` 有 `value_type`/`type`/`operator()`）；本轮不改库、不列 P0 |
| 14 | 10 | `neg_variadic_tuple_size_value_const_assign.cpp` | **N1** | [class.static.data] 9.4.2 / [dcl.type.cv]：`static const` 成员只读，赋值 ill-formed；宿主 `std::tuple_size<std::tuple<int>>::value = 1` g++ `assignment of read-only variable` / clang++ `cannot assign to variable 'value' with const-qualified type` |

## 3. N3 删除清单（4 条，全部删除；无改写）

| 旧 # | 删除文件 | 原锁内容 | N3 理由 | 覆盖去向 / 释放登记 |
|---|---|---|---|---|
| 8 | `neg_variadic_private_lvalue_detector.cpp` | 外部访问 `construct` 1~8 元特化私有左值族判定器 `_M_lvalue_ok`（C++98 档，期望 `is private` 等） | 锁内部实现名 `_M_lvalue_ok` 与私有成员存在性；C++14 标准不承诺该名字/成员，属实现细节，非标准可观察面 | 公开 `construct` 成员面/返回类型/运行期由 `variadic_cxx14_constexpr_auto_test.cpp`、`variadic_cxx14_link_odr_test.cpp` 等正测锁定；内部名不再作契约门禁 |
| 9 | `neg_variadic_private_lvalue_detector_cxx14.cpp` | 同上（`NEG-STD: c++14` 档） | 同上；内部名访问控制不随标准档位变化而成为 C++14 标准属性 | 同上 |
| 10 | `neg_variadic_not_overaligned.cpp` | 静态断言 `alignof(typelist<int>) > alignof(alignas(32) 探针)` 不成立即编译失败（锁自然对齐 1） | `alignof == 1` 是本库元载体 ABI 选择；C++14 只要求对象对齐为 2 的幂且 ≥1，不要求空类对齐恰为 1；锁 ABI 实现形状属 N3 | `tests/cxx14/variadic/variadic_cxx14_attr_align_tls_test.cpp:TEST(VariadicCxx14AttrAlignTls, MetaCarriersHaveNaturalAlignmentAndNoOverAlignment)` 的 `alignof(null_type/typelist/tuple_size/...) == 1` 静态断言继续锁定 |
| 13 | `neg_variadic_tuple_size_value_type_absent.cpp` | `cxx14::tuple_size<tl>::value_type` 不存在（`does not name a type` / `no type named 'value_type'`） | 锁 B8 value-only 成员面形状（“无该成员”非 C++14 禁止项；标准 `std::tuple_size` 实际带 `value_type`，方向相反）；非 N1/N2，属实现成员面选择 → N3 | **释放候选/待立项（lead 裁定 m05791）**：B8 value-only 形状保留登记；GCC 6.4 `std::tuple_size<tuple<...>>` 派生 `integral_constant<size_t, sizeof...>` 提供 `value_type`/`type`/`operator value_type()`/`operator()`（`type_traits:69-81`、`tuple:1240-1243`；宿主 C7 探针 COMPILED）；若完全对齐需扩成员面（1.1.10 报告 §7 已记“需单独立项、非 P0”）；**本轮不改库、不列 P0，1.1.12 再定是否立项** |

- 4 条 N3 文件已从 `tests/negative/variadic/` 删除（`git status`：4 个 `D`）；无其它模块/共享契约改动。

## 4. N1 依据与宿主 std 探针（6 条）

探针源 `/home/wpx/桌面/tmp/cxx14-1111-w118b-3/std_probe.cpp`；命令 `g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -DCASE=<n> std_probe.cpp`（2026-12-24，g++ 15.2.0 / clang++ 22.1.2）：

| 用例 | 探针 | g++ 15.2.0 | clang++ 22.1.2 | 条款 |
|---|---|---|---|---|
| 新 #3 | C1 `X<(int)> x;` | rc=1 `template argument 1 is invalid` | rc=1 `expected expression` | [temp.arg.type] 14.3.1（模板实参须为 type-id） |
| 新 #6 | C2 `tuple_element<2, tuple<int,char>>::type` | rc=1 `static assertion failed: tuple index must be in range` | rc=1 `static assertion failed due to requirement '2UL < sizeof...(_Types)': tuple index must be in range` | [tuple.helper] 20.4.2.5 / [meta] |
| 新 #7 | C3 `pair<int,int> p(1,2,3);` | rc=1 `no matching function for call to 'std::pair<int, int>::pair(int, int, int)'` | rc=1 `no matching constructor for initialization of 'std::pair<int, int>'` | [over.match] 13.3 / [expr.call] 5.2.2 |
| 新 #8 | C6 `thread_local nd* p = new nd();`（`nd` 仅 `explicit nd(int)`） | rc=1 `no matching function for call to 'nd::nd()'` | rc=1 `no matching constructor for initialization of 'nd'` | [expr.new] 5.3.4（`new T()` 需可访问默认构造；TLS 不豁免） |
| 新 #9 | C4 `auto p = &std::vector<int>::begin;` | rc=1 `unable to deduce 'auto' from '& std::vector<int>::begin'` | rc=1 `variable 'p' with type 'auto' has incompatible initializer of type '<overloaded function type>'` | [over.over] 13.4/1（重载集取址须目标类型消歧） |
| 新 #10 | C5 `tuple_size<tuple<int>>::value = 1;` | rc=1 `assignment of read-only variable 'std::integral_constant<long unsigned int, 1>::value'` | rc=1 `cannot assign to variable 'value' with const-qualified type 'const unsigned long'` | [class.static.data] 9.4.2 / [dcl.type.cv] |

- C7 正向对照（两编译器 COMPILED rc=0）：`std::tuple_size<std::tuple<int>>` 派生 `integral_constant<size_t,1>` 且 `value_type`/`type`/`operator()` 可用——用于 N3 #13 释放候选依据（GCC 6.4 `type_traits:69-81`、`tuple:1240-1243` 同形状）。
- N1 #1/#2/#4/#5 不适用标准禁止条款（属 N2），#3/#6/#7/#8/#9/#10 均为与库实现无关的语言规则；库内同一拒绝行为见 §7 负向 runner 实测输出（runner 日志 `neg_g++.txt`/`neg_clang++.txt`）。
- 本库负向文件的新增 1.1.11 分类注释（`N1（...条款...）`）与上述逐条一致；NEG-EXPECT/NEG-LINE/断言未改。

## 5. N2 保留与替代写法（4 条）

| 新 # | 文件 | 边界 | 替代写法（可编译通过） |
|---|---|---|---|
| 1 | `neg_variadic_construct_nine_args.cpp` | `construct` 仅 0~8 元特化（C++98 无变长模板，B 类元数边界；9+ 元类型表本身合法且无上限） | ① 拆成 ≤8 元分步构造（先构造聚合/临时对象再传入，或 `new T(...)` 直接写 9 参）；② 类型表侧手写嵌套 `cxx14::typelist<...>`（本负向已如此构造 9 元表） |
| 2 | `neg_variadic_macro_nine_args.cpp` | `CXX14_TYPELIST(...)` 仅 1~8 元；9 元命中显式 `CXX14_TYPELIST_ARITY`（宏元数边界） | ① `CXX14_TYPELIST_8(前 8 元)` 后接手写尾元：`typedef cxx14::typelist<T1, ... , cxx14::typelist<T9> > nine;`；② 直接手写嵌套 `typelist<...>`；③ 拆 ≤8 元分步构造 |
| 4 | `neg_variadic_bare_template_comma.cpp` | 预处理按逗号切分，裸模板逗号被当作宏实参分隔符 | ① `typedef cxx14::typelist<int, cxx14::null_type> alias; CXX14_TYPELIST(alias)`（正测 `variadic_macro_test.cpp:CommaTypeViaTypedef` 已锁）；② 直接写 `cxx14::typelist<int, cxx14::null_type>` |
| 5 | `neg_variadic_empty_macro_call.cpp` | C++98 预处理无法区分零实参与空实参；不提供 `CXX14_TYPELIST_0`/`CXX14_TYPELIST()`（0 元） | 空类型表直接写 `cxx14::null_type`；1~8 元用 `CXX14_TYPELIST(...)` |

- 4 条 N2 均在负向文件头部补 `1.1.11 分类：N2（...；替代写法：...）` 注释；契约 §3 类列标 `N2`，§13 表登记替代。
- 未新增 B 类行：N2 边界均为既有 B 载体边界（0~8 定长、宏元数、预处理固有限制），契约行数 34 不变。

## 6. 契约与测试同步

- `docs/test-contract/variadic.md`（360 → 410 行；A/B 接口契约行 32 条、B 边界行 10 条不变）：
  - §0：测试目录负向 `14 条（8 C++98 + 6 C++14）` → `10 条（7 C++98 + 3 C++14；1.1.11 修订 14→10：N1 6 / N2 4 / N3 0，见 §13）`；完成状态首段新增 1.1.11 修订记录；
  - §1.4 B2：注明原 `neg_variadic_not_overaligned.cpp` 按 N3 删除、对齐回归由正测 `alignof(...) == 1` 承担；§1.6 B8：注明释放候选/待立项（本轮不改库、不列 P0），删除 `neg_variadic_tuple_size_value_type_absent.cpp` 引用，保留 `neg_variadic_tuple_size_value_const_assign.cpp`（重编号 #10）；
  - §3：重写为 10 行表（旧 1–7→新 1–7、旧 11→8、旧 12→9、旧 14→10；新增“类”列 N1/N2；每行补条款/说明；runner 记录 `总计 10 项：PASS 10`，历史 14/14、12/12、11/11 保留）；表后新增 1.1.11 修订注与旧→新编号映射；
  - §7：负向条目 14→10 并补 1.1.11 修订条目；§8/§9/§12：对引用已删负向处加“1.1.11 按 N3 删除，见 §13”注（历史记录保留原文）；
  - 新增 **§13 1.1.11 负向测试修订（task-277）**：13.1 分类总览 + 14 行逐条判定表（旧 #/保留文件/分类/依据/去向）；13.2 N1 标准依据与宿主探针；13.3 删除/保留与验证。
- 测试：`tests/negative/variadic/` 4 删除、10 保留（仅头部注释变更）；正测/单元/CMake 0 改动（`git status --short tests/cxx14/variadic tests/unit/variadic tests/CMakeLists.txt include/cxx14/variadic` 输出 0 行；`git diff --numstat -- include/cxx14/variadic include/cxx14/typeindex` 空）；`tests/negative/variadic/` 合计 10 文件（7 C++98 + 3 C++14）。
- 契约标记：261 个 / 20 文件（与改前一致）；B 边界行 10 条不变；无幽灵标记。
- 跨模块：未改共享 `cxx14.md`、未改其它模块文件；本报告即契约增量交付（§13 已落盘至 variadic.md）。

## 7. 验证（真实执行与输出摘要，2026-12-24）

- 环境：本机 g++ 15.2.0（Ubuntu 15.2.0-16ubuntu1）、clang++ 22.1.2；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`（`ver1111/integration` @ `40de7fe5`）；scratch `/home/wpx/桌面/tmp/cxx14-1111-w118b-3`；独立构建目录 `/home/wpx/桌面/tmp/cxx14-1111-build-w118b-3`。
- 负向 runner（默认参数：`-std=c++98 -c -o /dev/null -I include`，`NEG-STD: c++14` 覆盖为 C++14 档）：
  - `python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++` → 负向用例 **10 项**；`variadic/neg_variadic_*.cpp` 10 项全部 `PASS`；`小结：10 项，FAIL 0 项`，rc=0（日志 `scratch/logs/neg_g++.txt`）。
  - `--cxx clang++` → 同样 **10 项 PASS**、`FAIL 0 项`，rc=0（日志 `scratch/logs/neg_clang++.txt`）。
- 宿主 std 探针（§4）：C1–C6 两编译器均 rc=1 且诊断见上；C7 两编译器 rc=0（COMPILED）。
- 独立 CMake/Ninja 构建 + ctest：
  - `ninja -j2`（目录 `/home/wpx/桌面/tmp/cxx14-1111-build-w118b-3`）→ rc=0，`[1029/1029]` 完成（变基后重链接 cxx14/variadic 相关可执行；日志 `scratch/logs/ninja.log`）。
  - `ctest -R variadic --output-on-failure` → `100% tests passed, 0 tests failed out of 22`；Total Test time real **0.14s**（unit 15 + cxx14 6 + integration 1：`cxx14_test_unit_variadic_*` 15、`cxx14_test_cxx14_variadic_*` 6、`xintegration_utility_traits_variadic_test` 1）；日志 `scratch/logs/ctest_variadic.log`。
- 契约对账：`python3 tools/check_contract_refs.py --repo . --module variadic` → 契约文件 1 个；A/B 接口契约行 32 条；B 边界行 10 条；契约标记 261 个（20 个文件）；5 项 PASS、FAIL 0。
- 纯度门禁：`python3 tools/test_purity.py --repo . --module variadic --gate` → 16 项 PASS、FAIL 0（R1–R16 全 0；rule counts 全 0），rc=0。
- License：`python3 tools/check_license_headers.py --repo .` → `license headers: total=1278 derived=68 self=1210 bad=0`（新增/修改负向文件保留原文件头，未增删版权）。
- 洁净度：`git diff --check -- docs/test-contract/variadic.md tests/negative/variadic docs/验证/1.1.11` → rc=0。
- 库源码零改动：`git diff --numstat -- include/cxx14/variadic include/cxx14/typeindex` 空（0 行）；正测/CMake `git status` 0 行。

## 8. 跨模块登记 / 遗留

- **释放候选/待立项**：`cxx14::tuple_size`（及 `contains`/`index_of`）为 value-only 常量载体、不派生 `integral_constant`、无 `value_type`/`type`/`operator()`（B8）；GCC 6.4 `std::tuple_size<tuple<...>>` 提供全套（`type_traits:69-81`、`tuple:1240-1243`；C7 探针）。本轮按 lead 裁定不改库、不列 P0，1.1.12 再定是否单独立项（若立项需扩成员面并同步 B8/C 类调整与正测）。
- **内部名负向退场**：`_M_lvalue_ok` 私有判定器访问控制负向（原 #8/#9）删除；公开 `construct` 左值族行为仍由正测/ODR 用例覆盖，但不再以内部成员名作契约门禁（与 container/type_traits N3 删除同类）。
- 无其它跨模块问题；未触碰 `include/cxx14/detail/platform/**`、共享 `cxx14.md`、其它模块文件。

## 9. 未执行声明

- 未执行三机 8 配置矩阵（CentOS 6 GCC 4.4.7/Clang 3.4.2、Win11 MSYS2 GCC/Clang/MSVC x64/x86、macOS AppleClang/Homebrew GCC）与全量 ctest/全量负向：仅本机 g++/clang++ 负向 10/10 与 `ctest -R variadic` 22/22；三机由 lead 汇总。
- 未执行覆盖率/mutation 工具重跑（历史存档 §4/§5；本轮仅负向修订，无新增覆盖目标）。
- 未改库源码/正测/CMake；未 commit、未切分支、未 push。
