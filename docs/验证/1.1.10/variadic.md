# variadic 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.10（类型 / 成员 / 模板属性：成员与嵌套类型、类型成员/元查询、类型属性 `is_*`/空/平凡/标准布局/聚合、模板参数/偏特化/SFINAE/显式实例化、TLS 与对齐属性面） |
| 模块 | variadic（公开头 2 个：`include/cxx14/variadic/variadic.hpp` 928 行、`typelist.hpp` 376 行；细粒度 `detail/variadic_pp_include.hpp` 属 `detail/variadic/**`；**库实现头 0 改动**，行数与 1.1.5–1.1.9 基线一致） |
| 任务 | `task-255`（1.1.10 模块队列；owner `w118b-7`，承 w118-7 失败轮；本任务只改本模块写域） |
| 分支 / 基线提交 | `ver1110/integration` @ `c64f4bf7`（含暂停快照 `02d60606`、T1 文档 `c5450a44`；工作树含 lead 与其它 worker 未提交改动，本任务只读其它模块）；未 commit / 未切分支 / 未 push / 未 ssh |
| 审查日期 / 环境 | 2026-12-24；Linux x86_64，`g++ 15.2.0`、`clang++ 22.1.2`（Ubuntu 26.04.1 LTS） |
| 基准 | 唯一基准 `third_party/gcc-6.4/include/c++/6/`（`utility`、`tuple`、`bits/stl_pair.h`、`type_traits`、`bits/functexcept.h` 等）；宿主 `std::` 仅作 C++14 标准强制可观察语义补充；实现定义项锁 GCC 6.4 |
| 结论 | **P0 = 0**（库实现头 0 改动）；**P1 / B 类边界新增 3 条**（§1.6 B8–B10）；**P2 = 3**（①新增 C++14 类型/成员/模板对拍测试 1 组 2 TU、C++98 单元测试 1 TU、负向 2 条；②`docs/test-contract/variadic.md` §0/§1.6/§3/§7/§8/§12 同步；③本报告）；1.1.6–1.1.9 结论不回退 |
| 测试 | `tests/cxx14/variadic/` 6 测试 TU / **24 TEST**（1.1.9 基线 5/18；本轮新增 `variadic_cxx14_type_member_template_test.cpp` 6 TEST + `_test_tu2.cpp` + `_shared.hpp`）；`tests/unit/variadic/` 15 TU / **82 TEST**（基线 14/79；新增 `type_member_test.cpp` 3 TEST）；`tests/negative/variadic/` 12→**14** 条（新增 2 条 `NEG-STD: c++14`）；契约 360 行（A/B 接口契约行 32 + C 2 + B 边界行 10 = 逻辑 44 行；契约标记 261 个/20 文件） |
| 验证 | g++ / clang++ 严格档 `-std=c++14|-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`：cxx14 6 主 TU 逐 TU 运行 **24/24 PASS**、unit 合并可执行 **82/82 PASS**（16 test cases）、负向 **14/14 PASS**（FAIL 0）、契约 **5/5 PASS**、纯度 **16/16 PASS**（R1–R16 全 0）、`check_test_includes.py` PASS（1644 条/21 头，0 违规）、`check_license_headers.py` `total=1320 derived=68 self=1252 bad=0`、`git diff --check` rc=0；独立 CMake/Ninja 重新 configure + 构建 22 个 variadic 目标 + `ctest -R variadic` **22/22 PASS**（0.25 s） |
| 文件清单 | 改：`docs/test-contract/variadic.md`（309→360 行）；新增：`tests/cxx14/variadic/variadic_cxx14_type_member_template_test.cpp`（708 行）、`variadic_cxx14_type_member_template_test_tu2.cpp`（123 行）、`variadic_cxx14_type_member_template_shared.hpp`（85 行）、`tests/unit/variadic/type_member_test.cpp`（249 行）、`tests/negative/variadic/neg_variadic_tuple_size_value_type_absent.cpp`（27 行）、`neg_variadic_tuple_size_value_const_assign.cpp`（26 行）、本报告；**未改** `include/cxx14/variadic/**`、`include/cxx14/detail/**`、`detail/platform/**`、其它模块、`tests/CMakeLists.txt`、根文档、CMake、version |
| 独立构建/验证目录 | `/tmp/w118b7-10/verify/`（12 个 cxx14 二进制、`unit_all_{g++,clang++}`、`final_positive.log`、`final_neg_{g++,clang++}.log`、`out_*.txt`）；探针 `/tmp/w118b7-10/probe_agg_cv.cpp`（`__is_aggregate` 与 cv 转发继承/派生）；独立构建 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b-7`（CMake/Ninja，Release，`BUILD_TESTING=ON`，`CXX14_ENABLE_CXX14_TESTS=AUTO`；未复用其它 worker 构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 库实现头 0 改动；公开类型/成员/模板面逐项对照 GCC 6.4 与 C++14 强制语义一致，无缺陷可修；不伪造修复 |
| **P1 / B 类边界** | 新增 **3** 条（B8–B10） | **B8** `tuple_size`/`contains`/`index_of` 为 value-only 常量载体（不派生 `integral_constant`、无 `value_type`/`type`/调用符/转换；12 个 cv 转发形态因公开继承非聚合）；**B9** `extern template`/显式实例化 C++98 不可用（C++14 双 TU 共享实体，已正试）；**B10** 内部 `detail::same`/`is_convertible_lvalue_ref::value` 无类外定义（仅常量表达式读取；链接期内部边界） |
| **C / D** | 不变 | C：裸模板逗号、变参宏/完美转发（2 条，1.1.6 登记）；D：0；TLS 不适用（两公开头 0 TLS 载体，无缺口） |
| **P2** | **3**（均已闭环） | ①新增 C++14 类型/成员/模板对拍测试（+2 TU/6 TEST/43 标记）、C++98 单元测试（+1 TU/3 TEST/20 标记）、负向 2 条（12→14）；②契约 §0/§1.6/§3/§7/§8/§12 同步；③本报告 |
| **回退检查** | 无回退 | 1.1.6 P0=0（`apply`/`in_place` 不可 constexpr、`tuple_size<null_type>` 只读属 B4/B 边界）、1.1.7 final/override 私有判定器负向保持 9 条中 2 条、1.1.8 attr/align/TLS 结论保持、1.1.9 声明/链接 B4–B7 保持；本模块 0 库改动 |
| 验证概览 | 全 PASS | cxx14 24/24、unit 82/82、负向 14/14（两编译器）；契约 5/5（32 A/B + 10 B 边界、261 标记/20 文件）；purity 16/16；includes 1644/21 PASS；license bad=0；`git diff --check` 0；独立 Ninja/ctest 22/22 |

## 1. 范围、口径与 P 级定义

- **依据**：`接口属性审查范围.md` §7（1.1.10 类型 / 成员 / 模板属性专章）、`docs/1.1.10计划书.md`（variadic 行）、`docs/铁面测试规范.md` R1–R16、`tests/cxx14/README.md`、`docs/test-contract/variadic.md`（1.1.9 基线 309 行）、`docs/验证/1.1.6/variadic.md`–`docs/验证/1.1.9/variadic.md`。
- **C++14 参照基准**：`third_party/gcc-6.4/include/c++/6/utility`（`tuple_size`/`tuple_element` cv 转发，`integral_constant` 形状）、`tuple`、`bits/stl_pair.h`、`type_traits`（`is_*`/`add_const`/`add_volatile`/`add_cv`/`is_aggregate` 相关）、`bits/functexcept.h`；宿主 `std::tuple`/`std::tuple_size`/`std::tuple_element` 仅作 C++14 强制可观察语义对拍，不作实现定义 oracle。
- **P 级**：P0 = 公开契约/标准强制语义缺陷，本模块修复+正负测试；P1 = 标准未强制或 C++98 载体不可表达的边界，登记 B；P2 = 测试/契约/报告同步。本轮无 P0；B8–B10 登记；P2 三项。
- **写域**：`include/cxx14/variadic/**`、`tests/{cxx14,unit,negative}/variadic/**`、`docs/test-contract/variadic.md`、`docs/验证/1.1.10/variadic.md`；`docs/验证/1.1.10/README.md` 为 T1/lead 维护（本轮仅按 lead 要求核对/协助索引）。未改其它模块。

## 2. 审计：类型 / 成员 / 模板属性（方法与原始证据）

审计方法：① 源码逐行通读两公开头与 `detail/variadic_pp_include.hpp`；② 对照 GCC 6.4 基准与 C++14 条款；③ 探针矩阵（`/tmp/w118b7-10/probe_surface.cpp`、`probe_agg_cv.cpp`、`cvarr.cpp`、`ei/` 等）在 g++/clang++ 双编译器运行；④ 新增 2-TU 正试 + C++98 单元 + 2 条负向固化边界；⑤ 门禁命令实跑。结论按主题：

| 主题 | C++14 要求 / GCC 6.4 基准 | 本库现状（1.1.10 审查） | 判定 |
|---|---|---|---|
| `typelist` 成员与变换（`head`/`tail`/`push_front`/`push_back`/`concat`） | 类型成员结果正确、空表基例边界明确；`std::tuple` 无直接对应（本库 scoped 契约 §1 #4–#6/#12–#14） | 0/1/4/8 元与深表结果类型逐项对拍 `EXPECT_TRUE(is_same...)`；空表 `head`/`tail` 无定义（SFINAE 不可用，负向/单元锁定）；8+8=16 元、64 元深表变换正确；cv 表转发 `head`/`tail` 不改元素类型 | 符合 |
| `tuple_size<TL>::value` | [tuple.helper] 20.4.2.5：`tuple_size` 为 UnaryTypeTrait（GCC 6.4 `utility:84–125` 对 cv `tuple_size` 公开继承 `integral_constant<size_t, tuple_size<Tp>::value>`，LWG2313） | `tuple_size<typelist<...>>::value` 精确为 0/1/4/8；value 类型 `const size_t`；**不派生 `integral_constant`、无 `value_type`/`type`/`operator()`/转换**；cv 转发类公开继承 `tuple_size<TL>`（12 个 cv 形态非聚合）→ **B8** | B8 登记（value 语义正确；成员面小于 std 形状） |
| `tuple_element<I, TL>::type` | [tuple.helper] 20.4.2.5；GCC 6.4 cv 转发经 `add_const`/`add_volatile`/`add_cv` 计算 `type` | 逐元 `type` 正确；cv 表逐元叠加/并集（`const int`、`volatile int`、`const volatile int` 幂等）；数组/函数/引用/成员指针元素形状保持（函数类型不做 cv 属 C++98 限制，见 §6）；`tuple_element<I, cv TL>` 为独立类型计算（不派生），cv/非 cv 均可聚合 | 符合 |
| `contains<TL, T>::value` / cv 转发 | 本库 scoped（§1 #7–#8）；恒等匹配，不忽略 cv | 命中/未命中、重复类型、cv 表转发、空表均对拍；`value` 类型 `const bool`；不派生 `integral_constant`、无 `value_type` | 符合（同 B8 载体形状） |
| `index_of<TL, T>::value` / `npos` / cv 转发 | 本库 scoped（§1 #9–#11）；首次出现下标；未命中 = 表长（非 -1）；`npos` 恒等表长、延迟定义 | 命中首元 O(1) 不实例化 `tuple_size`；重复取首；未命中 `value==npos==表长`；空表 0；`npos` 类型 `const size_t`、`value` 类型 `const size_t`；cv 转发类公开继承 `index_of<TL, T>`（非聚合，同 B8） | 符合 |
| 载体类型属性 | 聚合/平凡/标准布局/空/字面类型/非多态/非 final；cv 转发继承规则 | 非 cv `tuple_size`/`contains`/`index_of`、`typelist` 载体：`is_empty`/`is_trivial`/`is_standard_layout`/`is_literal_type`/`is_polymorphic=false`/`is_final=false`；探针 `__is_aggregate`：非 cv 载体 =1；`tuple_size<const/volatile/cv TL>` 3 + `<const/volatile/cv null_type>` 3 + `contains<...cv TL>` 3 + `index_of<...cv TL>` 3 = **12 个 cv 转发形态 =0**（公开继承的 C++14 聚合规则）；`tuple_element` cv 形态不派生（聚合保持） | B8（12 个 cv 非聚合登记） |
| `construct<T, TL>` 成员面与元数 | 0~8 元特化（`[temp.variadic]` 的 C++98 编码）；9 元+ 无特化编译失败（诚实不可用）；成员 typedef/枚举与运行期一致 | `value_type`/`typelist_type`/`arity`（匿名 enum，4 字节）/`paramN`（`const _T&` 族）/`lparamN`（`_T&` 族）逐元对拍；`apply`/`in_place` 0/4/8 元返回 `T*` 与实参传递结果（含 bool 末元、`tag`/引用/数组/函数/cv/成员指针元素）与运行期一致；0 元 `apply()` 对目标默认构造；`construct` 无静态成员、无虚函数 | 符合 |
| 模板层：偏特化/SFINAE/显式实例化 | 偏特化分派正确；`extern template` 自 C++11（C++98 不可用）；显式实例化定义仅一处、跨 TU 共享实体（[temp.explicit] 14.7.2） | 偏特化分派（首元命中/尾递归/空表）经类型与值锁定；`_M_lvalue_ok` 私有访问由 1.1.7 两条负向保持；C++14 双 TU：`_tu2.cpp` 显式实例化 `tuple_size`×5、`contains`×3、`index_of`×4、`construct<target4,tl4>`，主 TU `extern template` 后取址/调用同一实体（`EI-OK=1`，双编译器）→ **B9**；C++98 档不表达 `extern template`，等价面由头文件模板自然 ODR 链接承担 | 符合（B9 登记） |
| 内部 `detail` 静态常量 | 类模板静态数据成员 odr-use 须有定义（[basic.def.odr] 3.2）；仅常量表达式读取不 odr-use | `typelist.hpp:58/64` `detail::same<...>::value`、`variadic.hpp:213` `detail::is_convertible_lvalue_ref<...>::value` 无类外定义，仅内部常量表达式使用 → **B10**；公开 `tuple_size<TL>`/`contains`/`index_of` 部分特化 `value`/`npos` 有类外定义（`typelist.hpp:225/236–237/247–249/354–373`）；`tuple_size<null_type>::value` 只读仅可常量表达式读取（B4 保持） | 符合（B10 登记；B4 不回退） |
| `alignas`/`alignof`/对齐属性面 | 元载体对齐与聚合布局；无 over-aligned 包装 | 两公开头 `alignas`/`alignof`/`thread_local`/`__thread`/`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`/`CXX14_NORETURN`/`CXX14_ALIGN*` 代码消费 0 命中（1.1.8 结论保持；`noexcept` 仅头文件路径/注释）；`typelist`/`tuple_size`/`contains`/`index_of` 空类自然对齐 1；`construct` 不改变目标对齐（`in_place` 按调用方 storage 对齐、`apply` 目标自然对齐）；TLS 公开 API 缺口 0（无 TLS 载体，不适用） | 符合（1.1.8 不回退） |

原始证据要点：
- **源码行**：`typelist.hpp:58,64`（`detail::same` 两个 `static const bool value` 仅声明）；`typelist.hpp:225`（`index_of` 命中特化 `npos` 类外定义）、`:236–237`/`:247–249`（未命中/空表 `npos`/`value` 类外定义）、`:343–373`（`tuple_size<null_type>` 全特化 `value` 无类外定义 + `tuple_size<typelist<...>>` 偏特化定义）；`variadic.hpp:213`（`detail::is_convertible_lvalue_ref` 的 `static const bool value`）；`variadic.hpp` 9 元上限宏 `CXX14_TYPELIST_1..8` 与 0~8 元 `construct` 特化。
- **GCC 6.4 对照**：`third_party/gcc-6.4/include/c++/6/utility:84–125`（cv `tuple_size`/`tuple_element`：cv `tuple_size` 公开继承 `integral_constant<size_t, tuple_size<Tp>::value>`）；`tuple:1242` 附近 `tuple_size`/`tuple_element` 特化；`bits/stl_pair.h:194`（pair 元素无 `alignas`）。`std::tuple_size<std::tuple<...>>` 形状与 `cxx14::tuple_size<typelist<...>>` 的差异即 B8。
- **探针**：`probe_agg_cv.cpp`（g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：非 cv 载体 `__is_aggregate=1`；cv 转发 12 形态 `=0`；`is_base_of<tuple_size<TL>, tuple_size<const TL>>=1`；`tuple_element` cv 形态 `is_base_of<...>=0`（不派生）、`is_same<tuple_element<0,const tl4>::type, const int>=1`。`probe_surface.cpp`：`value_type`/`type`/`operator()` 成员探针在 cxx14 载体全 0、在 `std::tuple_size` 全 1；`decltype(tuple_size<tl4>::value)=const size_t`、`const bool`、`npos` `const size_t`、`arity` enum 大小 4。`ei/`：跨 TU `extern template` 实例化一致性 `EI-OK=1`。

## 3. B / C 类边界登记（§1.6 B8–B10）

| 边界 | 类 | 语义 / 为什么不是 P0 | 证据 |
|---|---|---|---|
| **B8** `tuple_size`/`contains`/`index_of` value-only 载体；cv 转发非聚合 | B | 三者是"最小常量载体"：`value`（及 `npos`）语义与 GCC 6.4/C++14 一致，但**不派生 `integral_constant`**、无 `value_type`/`type`/`operator value_type()`/`operator()`；这是库的 scoped 设计选择（§1 已把 `contains`/`index_of` 标 B 类 scoped 承诺，`tuple_size` 仅承诺 value 语义），不属于语义错误；成员面差异以负向固化（引用 `value_type`/赋值 `value` 必编译失败）。cv 转发的 12 个形态因公开继承（`: tuple_size<TL>` 等）在 C++14 聚合规则下非聚合，同属该载体形状边界，不影响值/类型语义 | 正试 `TupleSizeMemberSurfaceIsValueOnlyBoundary`（value-only/非 `integral_constant`/std 对拍探针）；负向 #13/#14；探针 `probe_agg_cv.cpp`；契约 §1.6 B8、报告 §2 |
| **B9** `extern template` / 显式实例化 C++98 不可用 | B | `extern template` 与显式实例化定义是 C++11 起语言特性（[temp.explicit] 14.7.2）；C++98 档不能关闭隐式实例化，等价面由"头文件模板跨 TU 自然共享实体/ODR 链接"承担（1.1.9 已正试 2-TU 链接）。C++14 档已用双 TU 验证显式实例化定义与 `extern template` 声明共享同一实体；非缺陷，仅平台档差别 | 正试 `ExplicitInstantiationSharesEntityAcrossTus` + `_test_tu2.cpp`/`_shared.hpp`；探针 `ei/`；契约 §1.6 B9、报告 §2 |
| **B10** 内部 `detail::same`/`is_convertible_lvalue_ref::value` 无类外定义 | B | 内部 `detail` 实现细节（非公开契约、不承诺取址）；仅常量表达式读取时不 odr-use，行为正确；若被 odr-use（取址/绑引用）在 C++98 `-O0`/多 TU 下会 undefined reference。公开偏特化 `value`/`npos` 均有类外定义，仅 `tuple_size<null_type>::value` 归既有 B4（不回退）。链接期内部边界，不设负向（runner 不覆盖链接期） | 源码 `typelist.hpp:58,64`、`variadic.hpp:213`、`typelist.hpp:343–373`；契约 §1.6 B10、报告 §2/§7 |

C 类保持 2 条（#32 裸模板逗号、#33 可变参数模板/完美转发，1.1.6 登记）；D 类 0；TLS 不适用（无 TLS 载体，未新增公开 TLS API）。`tuple_size<null_type>::value` 仅可常量表达式读取沿用 B4，不重开。

## 4. 测试与负向用例

### 4.1 新增 C++14 类型/成员/模板对拍测试（2 TU + 共享头）

- `tests/cxx14/variadic/variadic_cxx14_type_member_template_shared.hpp`（85 行，无 gtest 依赖）：定义 `variadic_type_member` 命名空间内 `tl0`/`tl1`/`tl2`/`tl4`/`dup_tl3`/`tl8`、`target4`、`target8`（`sum` 虚函数 = 1+2+3+4+5+6+7+bool(1)=29`）、`construct_apply4_sig`/`construct_in_place4_sig` 函数指针 typedef、18 个跨 TU 地址导出函数、`std_tuple4`/`std_tuple8`、`std::tuple` 对拍辅助与 `has_value_type`/`has_nested_type`/`has_call_operator` 成员探针。
- `..._test_tu2.cpp`（123 行）：对 `tuple_size`×5（`tl4`/`const tl4`/`volatile tl4`/`cv tl4`/`tl8`）、`contains`×3（`tl4<4>`、`tl4`、`tl4` 的 cv 转发）、`index_of`×4（重复首命中、未命中、空表、cv）与 `construct<target4, tl4>` 的 `apply`/`in_place` 给出**显式实例化定义**并导出取址函数。
- `..._test.cpp`（708 行 / 6 TEST / 43 `// CONTRACT:` 标记 / 46 处期望断言 + 165 条 `static_assert`）：
  1. `TypelistHeadTailAndTransformMemberTypes`：`head`/`tail`/`push_front`/`push_back`/`concat` 逐元类型、空表/深表/多次变换（`tl8`、重复表）、`std::tuple` 对拍；
  2. `TupleQueriesMatchStdTupleAnalogs`：`tuple_size`/`tuple_element`（0/1/4/8 元、cv 转发/并集/幂等、重复/空表/深表）、`contains`/`index_of`（命中/未命中/重复/空表/cv）与 `std::tuple` 对拍；
  3. `CarrierTraitsAndStaticConstantTypes`：`is_empty`/`is_trivial`/`is_standard_layout`/`is_literal_type`/`is_polymorphic=false`/`is_final=false`；`value`/`npos`/`arity` 声明类型（`const size_t`/`const bool`/enum）与 `sizeof(arity)`；`construct` 成员面；
  4. `ConstructMemberTypedefsAndArities`：`construct` 0/4/8 元 `value_type`/`typelist_type`/`arity`/`paramN`/`lparamN` 逐元与 `apply`/`in_place` 运行期结果（bool 末元、`tag`、引用/数组/函数/cv/成员指针元素形状、`target8::sum==29`）；
  5. `ExplicitInstantiationSharesEntityAcrossTus`：主 TU `extern template` + `_tu2.cpp` 显式实例化，跨 TU 取址/调用一致（B9）；
  6. `TupleSizeMemberSurfaceIsValueOnlyBoundary`：B8 — value-only 成员面（无 `value_type`/`type`/调用符/转换、不派生 `integral_constant`）、std 对拍证明探针有效、cv 转发可默认/平凡默认构造、`contains`/`index_of` 同形状。

`tests/cxx14/variadic/` 合计 **6 TU / 24 TEST**（attr_align_tls 5、constexpr_auto 3、final 4、noexcept 1、link_odr 5、type_member_template 6）。

### 4.2 新增 C++98 单元测试

- `tests/unit/variadic/type_member_test.cpp`（254 行 / 3 TEST / 20 `// CONTRACT:` 标记 / 90 处期望断言）：复用 `tests/unit/variadic/support_variadic_types.hpp` 的 `vtest::meta_value`/`meta_bool` 与 gtest，C++98 严格档下同语义覆盖 `typelist` 成员/变换、`tuple_size`/`tuple_element`/`contains`/`index_of`/`npos`（含 cv、重复、空表、深表）、`construct` 成员面（0/4/8 元、`arity`/`paramN`/`lparamN`、`apply`/`in_place`）与载体属性。**final3 可移植性修订**：`unit_target8` 的 8 个形参改为与 `tl8`（`int, char, double, short, long, float, unsigned, bool`）逐元对齐并显式转换 `in_place` 实参，避免 MSVC `/W4` 在 `construct::in_place` 内 `const float&`/`const double& → int` 隐式收窄触发 C4244（期望和 29 与全部断言不变；见 §6）。`tests/unit/variadic/` 合计 **15 TU / 82 TEST**（16 test cases）。

### 4.3 新增负向 2 条（`tests/negative/variadic/`，`NEG-STD: c++14`）

| # | 文件 | 被拒用法 | NEG-EXPECT（措辞无关） | 实测 |
|---|---|---|---|---|
| 13 | `neg_variadic_tuple_size_value_type_absent.cpp` | `cxx14::tuple_size<tl>::value_type`（B8：value-only 载体无嵌套 `value_type`） | `(does not name a type\|no type named 'value_type')` | g++ `does not name a type` / clang++ `no type named 'value_type'`，PASS |
| 14 | `neg_variadic_tuple_size_value_const_assign.cpp` | `cxx14::tuple_size<tl>::value = 1`（`static const` 只读） | `(assignment of read-only variable\|cannot assign to variable)` | g++ `assignment of read-only variable` / clang++ `cannot assign to variable 'value' with const-qualified type`，PASS |

负向合计 12→**14** 条（8 条 C++98 + 6 条 C++14 档）；B9/B10 不设负向（语言不可用/链接期内部边界，见 §3、§7）。

## 5. 契约与文档同步

- `docs/test-contract/variadic.md`（309→**360** 行）：
  - 表头 §0：测试目录计数（unit 15/82、cxx14 6/24、负向 14）、完成状态 1.1.10 段、`A/B/C/D 计数` 与逻辑 44 行（34 + B 边界 10）；
  - 新增 **§1.6 1.1.10 B 类边界**：B8/B9/B10 三行（契约点/类/标准条款/语义边界/测试证据/覆盖）；
  - §3：负向表新增 #13/#14，标题 12→14，runner 实测 14/14；
  - §7：新增第 11 项（B8–B10 边界说明）；
  - §8：1.1.10 轮更新说明 + 清单新增 1.1.10 项，并更新 unit/负向计数；
  - 新增 **§12 1.1.10 审查**（结论表、审计证据、测试变更与实测结果，含未执行声明）。
- 契约对账：`python3 tools/check_contract_refs.py --repo . --module variadic` → **5/5 PASS**（A/B 接口契约行 32 条、B 边界行 10 条、契约标记 261 个/20 文件、无幽灵标记）。
- 本报告 `docs/验证/1.1.10/variadic.md`（新建）；`docs/验证/1.1.10/README.md` 索引按 lead 要求核对并收口（见 §6/§9）。

## 6. 跨模块协作与风险

- **无跨模块 P0/写域冲突**：本轮库实现头 0 改动，不触碰其它模块、`detail/platform/**`、`tests/CMakeLists.txt`、根文档、CMake、version。既有未提交改动（其它模块）未纳入本模块改动清单。
- **与 1.1.6–1.1.9 的关系**：1.1.6 的 `apply`/`in_place` 不可 constexpr、`tuple_size<null_type>::value` 只读（B4）保持；1.1.7 私有判定器 2 条负向保持；1.1.8 attr/align/TLS 结论保持（本模块无相关库改动）；1.1.9 声明/链接 B4–B7 保持。未发现回归。
- **风险/边界**：B8 是"值语义与标准一致、成员面小于 std 形状"的 scoped 边界，若后续版本希望与 `std::tuple_size` 的 UnaryTypeTrait 面完全一致，需单独立项（非本轮 P0）；B10 仅内部使用，不承诺 odr-use。
- **无阻塞**：所有交付项均在会话内完成并实跑验证。
- **final3 可移植性修订（`ebea6440`，C4244 口径）**：`tests/unit/variadic/type_member_test.cpp` 的 `unit_target8` 原以 8 个全 `int` 形参承接 `tl8` 实参，`construct::in_place` 内 `const float&`/`const double& → int` 隐式收窄，在 MSVC `/W4` 下会触发 C4244（不得用 `/WX` 压掉而掩盖其它告警；非库头缺陷——按目标形参转换是 `construct` 的 C++14 契约行为）。修订为目标形参逐一为 `int, char, double, short, long, float, unsigned, bool`、`in_place` 实参显式 `static_cast`，期望和 29 与全部断言不变；库头 0 改动、TEST 数 3 不变、无 `#if`。final3 终验：本机 g++/clang++ 严格档 3/3，centos6 GCC 4.4.7/Clang 3.4.2 全量 **350/350 PASS**（final3 归档 `94a27b07f73c3ede4f7ac4c265a66614`，源码 `ebea6440`；见 `docs/验证/1.1.10-three-machine.md`）。

## 7. 验证命令与结果（真实执行，2026-12-24，本机）

环境：`g++ 15.2.0`、`clang++ 22.1.2`（x86_64 Linux），仓库 `/home/wpx/桌面/tmp/cxx14-111-base`（`ver1110/integration` @ `c64f4bf7` + 未提交改动；final3 归档源码 `ebea6440`，见 §6）。严格档：C++14 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`；C++98 `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`。

| 验证 | 命令 / 配置 | 结果 |
|---|---|---|
| C++14 新测试（type_member） | `g++/clang++ ... -Iinclude -isystem third_party/googletest/include -Itests/cxx14/variadic tests/.../variadic_cxx14_type_member_template_test.cpp ..._test_tu2.cpp /tmp/w118b7-10/libs14.o /tmp/w118b7-10/gt/gtest-all.o /tmp/w118b7-10/gt/gtest_main.o` | 双编译器 **6/6 PASS**（`final_positive.log`、`out_variadic_cxx14_type_member_template_test_*.txt`） |
| C++14 全 6 主 TU 复跑 | `/tmp/w118b7-10/verify/{attr_align_tls,constexpr_auto,final,noexcept,link_odr,type_member_template}_test_{g++,clang++}`（已逐 TU 严格档编译链接产物） | 双编译器 **24/24 PASS**（5+3+4+1+5+6；`final_positive.log`） |
| C++98 单元回归（15 TU） | 逐 TU `-std=c++98 ... -Iinclude -isystem third_party/googletest/include` 编译 `.o`，合并链接 `/tmp/w118b7-10/verify/unit_all_{g++,clang++}`（gtest + `libs98.o`） | 双编译器 **82/82 PASS**（16 test cases；`out_unit_*.txt`） |
| 负向（14 条） | `python3 tools/run_negative_tests.py --repo . --module variadic --cxx g++` 与 `--cxx clang++` | 各 **14 项，FAIL 0**（`final_neg_*.log`；新增 #13/#14 PASS） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module variadic` | **5/5 PASS**（32 A/B + 10 B 边界行、261 标记/20 文件、无幽灵标记） |
| 纯度（铁面 R1–R16） | `python3 tools/test_purity.py --repo . --module variadic --gate` | **16/16 PASS**，R1–R16 违规计数全 0 |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | **PASS**（1644 条 cxx14 include、21 头、0 条细粒度/detail include、0 个 detail 测试目录） |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1320 derived=68 self=1252 bad=0` |
| 差异卫生 | `git diff --check` | **rc=0，0 告警** |
| 独立 CMake/Ninja + ctest | `cd /home/wpx/桌面/tmp/cxx14-1110-build-w118b-7 && cmake -S /home/wpx/桌面/tmp/cxx14-111-base -B . -G Ninja -DCMAKE_BUILD_TYPE=Release`（rc=0）→ `ninja -j4 <22 个 variadic 测试目标>`（rc=0）→ `ctest -R variadic --output-on-failure` | **22/22 PASS**（21 个 `cxx14_module_variadic` + 1 个 `xintegration_utility_traits_variadic_test`；`cxx14_std14` 6 个；0.25 s） |
| 探针（B8/B9 支撑） | `/tmp/w118b7-10/probe_agg_cv.cpp`（`__is_aggregate`、`is_base_of`）；`probe_surface.cpp`；`ei/` 双 TU | 非 cv 载体 `__is_aggregate=1`；12 个 cv 转发形态 `=0`；`tuple_element` cv 不派生；`EI-OK=1`（双编译器） |

## 8. 未执行声明

- **未执行（本报告范围）**：本机全量构建/全部模块 `ctest`（只跑本模块 22 个 variadic 目标与既有 `xintegration_utility_traits_variadic_test`；centos6 final3 由 lead 统一做全量 make + ctest 350/350，见 `docs/验证/1.1.10-three-machine.md`）；其它模块/其它 worker 改动的构建与测试（本机）；`-O0`、`-m32`（i386）、`-fsanitize=*`（含 TSan）档下的 variadic 1.1.10 新测试（时间未投入；1.1.9 及以前三档结果仅作历史，不冒充本轮执行）；GCC 4.4.7（centos6）/Clang 3.4.2 实机验证由 lead 统一组织并记录于 `docs/验证/1.1.10-three-machine.md`（本报告不重复记录三机结果；final3 修订见 §6）；覆盖率/mutation 工具；`tests/regression/variadic/**` 未重跑（本轮未独立运行，1.1.9 历史结果不作本轮结论）。
- **未改动**：`include/cxx14/variadic/**`、`include/cxx14/detail/**`、`detail/platform/**`、`tests/CMakeLists.txt`、其它模块文件、根文档、CMake、version；`docs/验证/1.1.10/README.md` 只读核对（T1/lead 维护）。
- 所有上表结果均为本机真实执行输出摘要；日志与二进制位于 `/tmp/w118b7-10/verify/` 与 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b7`（前者为 scratch，不在仓库内）。

## 9. 结论与遗留

- **结论**：variadic 1.1.10 类型 / 成员 / 模板属性审查 **P0 = 0**，库实现头 0 改动；新增 B 边界 3 条（B8–B10）已登记契约 §1.6；新增 C++14 2-TU 对拍 6 TEST、C++98 单元 3 TEST、负向 2 条（12→14），双编译器严格档全 PASS；契约/报告/门禁/独立 ctest 全通过；1.1.6–1.1.9 结论不回退。
- **遗留**：① 无 P0/P1 待修；B8 载体成员面若未来要对齐 `std::tuple_size`（UnaryTypeTrait）需另立项（非本轮缺陷）；② B10 仅内部边界，不承诺 odr-use；③ 三机矩阵/centos6 由 lead 统一汇总记录于 `docs/验证/1.1.10-three-machine.md`（final3 350/350）；覆盖率等不在本轮范围；④ `docs/验证/1.1.10/README.md` 索引收口见 lead 协作记录（T1 维护）；⑤ 自检：报告与契约数值（44 行、32 A/B + 10 B 边界、261 标记/20 文件、14 负向、24/82 TEST）均以最终命令输出为准。
