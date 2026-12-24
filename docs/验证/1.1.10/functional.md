# functional 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.10（类型 / 成员 / 模板属性：成员 typedef 与嵌套类型、数据成员属性、类属性 `final`/空/平凡/标准布局/字面类型、模板参数/默认实参/SFINAE/偏特化、透明特化与 `= void` 默认实参、弱结果类型、占位符 traits） |
| 模块 | functional（公开头 8 个 = **19564** 行：`functional.hpp` 49、`bind.hpp` 8786、`function.hpp` 5776、`function_objects.hpp` 68、`invoke.hpp` 1425、`mem_fn.hpp` 1898、`reference_wrapper.hpp` 690、`result_of.hpp` 872；本模块写域内部头 `detail/container/functional_hash.hpp` 299 行未改；`detail/container/functional.hpp` 530 行属 container 写域，只读未改）。**库改动 3 头 +327/−5**：`function.hpp` +9、`mem_fn.hpp` +74/−1、`reference_wrapper.hpp` +244/−4；`function_objects.hpp` 206→68（删除 9 个 `<void>` 透明特化，迁入 container 侧，跨模块 P0，已随暂停快照 `02d60606` 落盘）；新增 C++14 正向 1 TU/5 TEST、C++98 unit 正向 1 TU/5 TEST、`NEG-STD: c++14` 负向 5 条；契约 482→**551** 行（+86/−17）；新增本报告；共享平台头未改 |
| 任务 | `task-243`（1.1.10 模块队列；owner `w118b-7`）；跨模块 P0 由 lead m05187 协调，container owner `w118b-1` 迁移 `detail/container/functional.hpp` |
| 分支 / 基线提交 | `ver1110/integration` @ `c64f4bf7`（含暂停快照 `02d60606`、T1 文档 `c5450a44`；1.1.9 发布基线 `b591ff97`/`50d048ef`）；只读基线，未 commit / 未切分支 / 未 push / 未 ssh |
| 审查日期 | 2026-12-24 |
| 结论 | **P0 = 3**（已修：`function<R(Args...)>`、`reference_wrapper<T>`、`mem_fn(pmf)` 成员 typedef 与 GCC 6.4/C++14 不符）；**跨模块 P0 = 1**（`<cxx14/container/map.hpp>` 单头下 `cxx14::less<>` 不可用；container 侧迁 9 个 `<void>` 特化，本模块删 `function_objects.hpp` 中对应定义并验证 4 路径 × 3 标准 × 2 编译器）；**P1 = 0**；**P2 = 2**（①新增 C++14 正向 1 TU/5 TEST、C++98 unit 1 TU/5 TEST、负向 5 条；②契约 §0/§1/§3/§7/§8/§14 与本报告同步）；**B 新增 2 行**：`#64`（透明算术/位运算 `<void>` 特化与 `= void` 默认实参缺席，1.1.6 P1-B-2 契约化）、`#65`（成员 typedef 已知边界：PMD `result_type=R&`、`function` 移动非 `noexcept`、未指定实现类型 traits）；C 2 / D 2 不变；1.1.6–1.1.9 既有结论不回退 |
| 测试 | `tests/cxx14/functional/` 10 测试 TU（14 文件，含 4 个 2–5-TU 辅助）/ **50 TEST**（1.1.9 基线 9/45）；`tests/unit/functional/` 16 测试 TU（18 文件，含 1 个 2-TU 辅助 + 1 helper）/ **118 TEST**（基线 15/113）；`tests/regression/functional/` 4 TU/13 TEST；`tests/integration/` 2 TU/4 TEST（`tuple_invoke_test`、`xintegration_functional_tuple_test`）；`tests/negative/functional/` 29→**34** 条（新增 #30–#34，均 `NEG-STD: c++14`）；契约 65 行（A 43 / B 18 / C 2 / D 2）、标记 208 个/24 文件（新增 5 个标记指向 #61–#65） |
| 验证 | g++ 15.2.0 / clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64），严格档 `-std=c++14|-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`：逐 TU 编译运行 cxx14 **10/10**、unit **16/16**、regression **4/4**、integration **2/2** 两编译器全 PASS（0 告警）；负向 **34/34** 两编译器 PASS；迁移/单头探针 4 路径 × 2 编译器 × 3 标准 **24/24** + 2-TU 链接 **2/2** PASS；类型/成员属性对拍探针 `probe_1110` 仅 6 行 DIFF（均为既有 `function` 移动非 `noexcept`，1.1.5 B-1 子面）；独立 CMake/Ninja `ctest -L cxx14_module_functional` **30/30 PASS** + 2 个 integration 测试 **2/2 PASS**；契约对账 5/5 PASS（65 行 A/B、208 标记/24 文件、无幽灵标记）；纯度 16/16 PASS；`check_test_includes.py` PASS（1598 条/21 头，0 违规）；`check_license_headers.py` bad=0（total=1279）；`git diff --check` rc=0 |
| 文件清单 | 工作树改动：`include/cxx14/functional/function.hpp`、`mem_fn.hpp`、`reference_wrapper.hpp`、`docs/test-contract/functional.md`；新增 `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp`（883 行/5 TEST）、`tests/unit/functional/member_typedefs_test.cpp`（327 行/5 TEST）、`tests/negative/functional/neg_functional_{function,refwrap,mem_fn}_typedef_absent.cpp`、`neg_functional_transparent_{arithmetic,bitwise}_absent.cpp`（各 20–25 行）、本报告；`include/cxx14/functional/function_objects.hpp`（跨模块迁移，已在快照 `02d60606` 落盘）；**未改** `functional_hash.hpp`、`detail/container/functional.hpp`、`detail/platform/**`、其它模块、`tests/CMakeLists.txt`、`tests/regression/functional/**`、根文档、CMake、version |
| 独立构建/验证目录 | `/tmp/w118b7-10/`（`probe_1110.cpp`、`probe_members2.cpp`、`probe_members98.cpp`、`pmd2.cpp`、`chk_pmd*.cpp`、`mig/`（4 路径 + 2-TU 探针）、`logs/`（严格档逐 TU、负向、ctest、迁移/探针日志）；独立构建 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b7`（CMake/Ninja，Release，`BUILD_TESTING=ON`，`CXX14_ENABLE_API_GUARD=ON`，`CXX14_ENABLE_INFRA_TESTS=ON`，`CXX14_ENABLE_CXX14_TESTS=AUTO`；未用其它 worker 构建目录） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **3**（已修） | **P0-1** `function<R(Args...)>` 成员 typedef：9 档偏特化仅 `result_type`，缺 GCC 6.4/`[func.wrap.func]` 的 1 元 `argument_type`、2 元 `first_argument_type`/`second_argument_type` → 在 1 元/2 元偏特化补别名（+9）；**P0-2** `reference_wrapper<T>` 成员 typedef 与类嵌套 typedef 探测缺失：`_Reference_wrapper_base<Tp>` 仅继承 `_Weak_result_type<Tp>`，缺 1/2 元 `argument_type`/`first_argument_type`/`second_argument_type`、函数/函数指针/成员函数指针 × cv 显式特化与类嵌套 typedef 探测 → 重写 `_Reference_wrapper_base`（+244/−4）；**P0-3** `mem_fn(pmf)` 结果对象成员 typedef：`_Mem_fn_base<PMF>` 仅 `result_type`，缺 0 元 `argument_type=cv T*`、1 元 `first_argument_type=cv T*`/`second_argument_type=T1` → 增 `_Memfn_class_pointer`/`_Memfn_public_typedefs`/`_Memfn_typedefs_holder` 并改基类（+74/−1）。修复后与宿主 std 类型/成员 typedef 逐形态对拍一致；C++98/C++11/C++14 三档同源 |
| **跨模块 P0** | **1**（协作完成；container 写域实现） | `<cxx14/container/map.hpp>` 单头 `map<int,int,cxx14::less<>>` 失败（9 个透明 `<void>` 特化只在 `function_objects.hpp`；GCC 6.4 `<map>` 单头可用 `std::less<>`）。w118b-1 将 `less<void>`+8 个透明比较/逻辑特化迁入 `detail/container/functional.hpp`（行 381–507）；本任务删除 `function_objects.hpp` 对应定义（206→68 行，保留 `#include` 与空 `namespace cxx14` 兼容入口及迁移注释）。验证：4 路径（`<map.hpp>`/`<functional.hpp>`/`<cxx14/cxx14.hpp>`/`<function_objects.hpp>`）× 2 编译器 × C++98/11/14 **24/24 PASS**；2-TU 双含 `map.hpp` 链接无重复定义 **2/2 PASS**；9 个特化定义唯一位于 `detail/container/functional.hpp`（grep 9 命中，`function_objects.hpp` 0 命中） |
| **P1 / P1-B** | **0**（新增 B 2 行） | `#64` 透明算术/位运算特化与 `= void` 默认实参缺席（1.1.6 P1-B-2 契约化；9 族：`plus/minus/multiplies/divides/modulus/negate/bit_and/bit_or/bit_xor/bit_not` 的 `<void>` 特化与算术/位运算主模板 `= void`；C++98 载体无 `decltype`/完美转发/`auto` 返回，不能诚实模拟混合类型泛化 `operator()`；缺失而非错误结果；负向 2 条锁定）；`#65` 成员 typedef 已知边界（PMD 弱结果类型扩展 `result_type=R&`；`function` 移动非 `noexcept`；`_Bind`/`_Mem_fn` 未指定实现类型整体 traits 不承诺逐项同 GCC 6.4） |
| **P2** | **2** | ①新增 C++14 正向 1 TU/5 TEST、C++98 unit 1 TU/5 TEST、负向 5 条（#30–#34）；②契约 §0/§1/§3/§7/§8/§14 与本报告同步（65 行 / 34 负向 / 208 标记） |
| **B 类边界** | 新增 2 行（#64、#65） | 见上；既有 B 16 行不变（#21–#60 区域） |
| **C 类（明确不提供）** | 2 行不变 | C：`__invoke` 公开别名等、`not_fn`/`searcher` 等 C++17 设施；D 2：`function` allocator 扩展、`not_fn`/`searcher` |
| **D 类** | 2 行不变 | 本轮无新增 D |

## 1. 范围、口径与 P 级定义

- **依据**：`接口属性审查范围.md` §7（1.1.10 类型/成员/模板属性专章）、`docs/1.1.10计划书.md`、`docs/铁面测试规范.md` R1–R16、`tests/cxx14/README.md`、`docs/test-contract/functional.md`（1.1.9 基线 482 行）。
- **C++14 参照基准**：`third_party/gcc-6.4/` 为唯一实现定义基准，本轮比对：`include/c++/6/bits/stl_function.h:144/230-311/409-511/654-704`（函数对象/透明特化/`= void` 默认实参）、`include/c++/6/bits/functional_hash.h`、`include/c++/6/functional:425-515`（`_Reference_wrapper_base`）、`:734/1323-1335`（`mem_fn`/`_Mem_fn_base`）、`:1835`（`function` 基类 `_Maybe_unary_or_binary_function<_Res, _ArgTypes...>`）、`bits/functexcept.h:105`；宿主 `std`（GCC 15.2 头 / libc++）仅作 C++14 标准强制可观察语义补充；实现定义项锁 GCC 6.4。
- **写域**：`include/cxx14/functional/**`、`include/cxx14/detail/container/functional_hash.hpp`、`tests/{cxx14,unit,negative}/functional/**`、`docs/test-contract/functional.md`、`docs/验证/1.1.10/functional.md`；`detail/container/functional.hpp` 只读（归 container）；跨模块 P0 的 `function_objects.hpp` 删除由 lead 裁决在本模块写域内（该文件属 `functional/**`），迁移文本/行号与 w118b-1 对齐。
- **P 级定义**：P0 = 违反 C++14 标准强制可观察接口（声明面/成员 typedef/属性/traits/链接）或 GCC 6.4 已实现的标准强制语义；P1/B = C++98 载体无法等价实现或仅实现定义差异（登记 B 不回退）；P2 = 测试/契约/报告。
- **铁面约束**：测试不按平台/编译器/标准宏分支、无 `#if`、无 detail include；std 仅 `tests/cxx14/` 作 C++14 oracle；C++98 unit 用本库 traits + 自建检测器；负向每文件恰 1 条 `NEG-EXPECT`+`NEG-LINE`、`NEG-STD: c++14`。

## 2. 审计：类型 / 成员 / 模板属性（方法与原始证据）

### 2.1 探针与对拍（全部本机真实执行）

1. **成员 typedef 探针** `/tmp/w118b7-10/probe_members2.cpp`（g++/clang++ 严格档 C++14；TAGS 宏分组 `has_x<T>` 检测 + std 逐形态对拍；输出 `/tmp/w118b7-10/logs/member_*` 或终端记录）：修复前 DIFF 覆盖 `function<int(int)>`（缺 `argument_type`）、`function<int(int,long)>`（缺 first/second）、`reference_wrapper` 的 1/2 元/函数/FP/PMF 形态（缺 argument/first/second，类嵌套 typedef 未探测）、`mem_fn` 的 0/1 元 PMF（缺 argument/first/second）；修复后全部与 std 一致（仅 PMD 弱结果类型扩展按 B-65 保留）。
2. **C++98 成员探针** `probe_members98.cpp`（g++/clang++ `-std=c++98` 严格档）：`function`/`reference_wrapper`/`mem_fn`/`_Bind`/functor typedef 可用性确认；C++98 档 `reference_wrapper<int(int)>` 等以 `_Weak_result_type` 及新增探测路径可拼写。
3. **类型/类属性对拍** `/tmp/w118b7-10/probe_1110.cpp` → `logs/probe_1110.log`（g++ C++14 严格档；106 行输出）：比较 `is_empty`/`is_trivial`/`is_trivially_copyable`/`is_standard_layout`/`is_polymorphic`/`is_final`/`is_literal_type`/`is_nothrow_*`/`is_trivially_*_constructible|assignable` 等，对象含 `less<int>`/`less<void>`/`plus<int>`/`equal_to<int>`/`logical_and<void>`/`bad_function_call`/`function<void(int,double)>`/`function<int(int)>`/`function<int(int,long)>`/`function<int(int,int,int)>`/`reference_wrapper<int>`（含函数/PMF/PMD 形态）/`_Placeholder<1>`/`hash<int>`/`mem_fn` 结果；**仅 6 行 DIFF**（`is_nothrow_move_constructible`/`is_nothrow_move_assignable` 对 `function` 3 形态：std=1 cxx=0，均既有 1.1.5 B-1 子面），其余全部一致。
4. **PMD 弱结果类型探针** `/tmp/w118b7-10/pmd2.cpp` → `logs/pmd2.log`：`mem_fn(PMD).result_type` cxx=1/std=0；`reference_wrapper<PMD>.result_type` cxx=1/std=0；`argument_type` 双端 0；`result_of<PMD(S*)>::type` 双端存在且为 `int&`（旧契约 §8 #6 文字“无 `::type`”已过时，已更正）。
5. **单头/迁移探针** `/tmp/w118b7-10/mig/{p_map,p_func,p_umb,p_fo}.cpp` + `two_tu_{a,b}.cpp` → `logs/mig.log`：`<cxx14/container/map.hpp>`、`<cxx14/functional/functional.hpp>`、`<cxx14/cxx14.hpp>`、`<cxx14/functional/function_objects.hpp>` 4 路径 × g++/clang++ × C++98/11/14 = **24/24 PASS**；双 TU 同含 `map.hpp` 链接 **2/2 PASS**。
6. **GCC 6.4 源码对照**（只读）：`stl_function.h:144` `template<class _Tp = void> struct plus;` 与 409–511 透明特化；`functional:425-515` `_Reference_wrapper_base_impl<__has_argument_type<T>, __has_first && __has_second, T>` 与函数/FP/PMF×cv 显式特化 + `_Maybe_unary_or_binary_function`；`functional:734/1323-1335` `_Mem_fn_base<_MemFunPtr,true>` 继承 `_Mem_fn_traits::__maybe_type`；`:1835` `function : _Maybe_unary_or_binary_function<_Res, _ArgTypes...>`。

### 2.2 P0 审计结论

| P0 | 缺陷（修复前） | 标准 / GCC 6.4 依据 | 修复（1.1.10） |
|---|---|---|---|
| P0-1 | `function<R(Args...)>` 1/2 元偏特化只有 `result_type`，`function<int(int)>::argument_type`、`function<int(int,long)>::first/second_argument_type` 不存在 | `[func.wrap.func]` p2（`argument_type` 仅 1 元；`first_argument_type`/`second_argument_type` 仅 2 元）；GCC 6.4 `functional:1835` 基类按 `sizeof...(ArgTypes)==1/2` 供别名；0 元/≥3 元不供 | `function.hpp` +9：`_A1` 1 元特化补 `argument_type`；2 元补 `first_argument_type`/`second_argument_type`；不改签名/布局/存储 |
| P0-2 | `reference_wrapper<T>` 仅 `result_type`（且仅当 `_Weak_result_type` 可得）；缺 `argument_type`/`first_argument_type`/`second_argument_type`（1/2 元函数、函数指针、成员函数指针 × cv）；类内嵌套 typedef（`T::argument_type`/`first_argument_type`/`second_argument_type`/`result_type`）不被探测；无 `unary_function`/`binary_function` 形态 | `[refwrap]` p2–p4；GCC 6.4 `functional:425-515` `_Reference_wrapper_base_impl` 条件继承 `_Weak_result_type<T>` 并探测嵌套 typedef，函数/FP/PMF×cv 显式特化；仅 1 元供 `argument_type`、仅 2 元供 first/second | `reference_wrapper.hpp` +244/−4：`_Refwrap_has_{argument,first_argument,second_argument}_type`（sizeof/`_Wrap_type` 探测，C++98 可用）、`_Reference_wrapper_base_impl<_Unary,_Binary,_Tp>` 四形态条件继承、`_Reference_wrapper_base<T>` 走该实现、函数/函数指针/PMF×cv 显式特化（直接给 typedef，不继承空 `unary_function`/`binary_function`，与 C++14 枚举式别名等价） |
| P0-3 | `mem_fn(pmf)` 结果对象只有 `result_type`：`mem_fn(&S::f0)` 缺 `argument_type=const S*`（非 const 为 `S*`）；1 元缺 `first_argument_type=...`/`second_argument_type=T1`；0/1 元成员函数指针形态错误 | `[func.memfn]` p2–p3；GCC 6.4 `functional:1323-1335` `_Mem_fn_base<PMF,true> : __maybe_type`（0 元 `unary_function<R, cv T*>`、1 元 `binary_function<R, cv T*, T1>`，≥2 元无基类）；PMD 形态无 argument 族（`_Mem_fn_base<PMD,false>` 无基类） | `mem_fn.hpp` +74/−1：`typedef _Class __class`、`_Memfn_class_pointer<_Class,cv>`、`_Memfn_public_typedefs<_Class,arity,cv,_Args...>`（arity 0/1/其余空）、`_Memfn_typedefs_holder<_MemFunPtr>`，`_Mem_fn_base<_MemFunPtr,true>` 改继承 holder；`result_type` 仍为 `R`（原语义）；PMD 分支不变（`result_type=R&` 见 B-65） |

**修复后对拍**：`function<int(int)>` 有 `argument_type=int` 无 first/second；`function<int(int,long)>` 有 `first=int, second=long` 无 `argument_type`；`function<void()>`、3 元形态无 argument 族；`reference_wrapper<int(int)>` `result_type=int`、`argument_type=int`；`reference_wrapper<int(int,int,int)>` 无 first/second；函数/FP/PMF×cv 形态与 std 逐项一致；`NestedAll`（`argument_type`/`first_argument_type`/`second_argument_type`/`result_type` 全嵌套）全暴露；`mem_fn(&S::f0)` `argument_type=const S*`、`mem_fn(&S::f1)` `first_argument_type=const S*`/`second_argument_type=int`、`mem_fn(&S::f0v)` 0 元 void 亦 `argument_type=const S*`；`mem_fn(&S::f2)`（2 元）无 argument 族；`mem_fn(&Sample::data)`（PMD）无 argument 族、额外 `result_type=int&`（B-65）。

### 2.3 其它审计维度（无新增 P0）

- **数据成员属性**：`function` 数据成员 `_Any_data _M_functor`、`_Manager_type _M_manager`、`_Invoker_type _M_invoker`（`function.hpp:2921` 等）与静态 `static const std::size_t _M_max_size/_M_max_align`（`:2746-2747`，`_M_max_align` 用 `CXX14_ALIGNOF`）未改；`reference_wrapper` 仅 `_Tp* _M_data`；`mem_fn` PMF 持有 `_MemFunPtr _M_pmf`、PMD 持有 `_MemObjPtr _M_pm`；无 `mutable` 公开数据成员。`function` 的 `is_trivially_copyable`/`is_standard_layout`/`is_empty`/拷贝/移动可用性与 std 一致（`probe_1110` + 新测试 `CXX14_CHECK_TRAIT` 对拍）；`reference_wrapper` 平凡可拷贝/标准布局与 std 一致；`bad_function_call` 多态/非空/`noexcept` 移动（1.1.7 不回退）；`_Placeholder`/`hash<int>` 空/平凡/literal/标准布局一致。
- **成员 typedef 之外的类型/成员属性**：`is_transparent` 仅 8 个透明特化存在（`less<int>` 无；`less<void>` 有）；`_Placeholder<N>` 与 `is_placeholder`/`is_bind_expression` 探测与 GCC 6.4 一致（`is_placeholder<const _Placeholder<2>>==2`、`is_placeholder<volatile _Placeholder<2>>==0`、`is_bind_expression` 的 8 个 cv 特化，见 `bind.hpp:8479-8521`）；透明比较/逻辑转发与透明特化可调用性冒烟通过（`less<>`/`greater<>`/`logical_and<>`）。
- **透明算术/位运算族（B-64）**：GCC 6.4 `stl_function.h:144` 起主模板带 `= void` 默认实参，409–511 起 `plus<void>` 等透明特化（`decltype` 返回/参数泛化）；本库主模板无 `= void`（与 1.1.6 已补 `= void` 的比较/逻辑族不同），无 9 族透明特化；`cxx14::plus<>`/`cxx14::bit_and<>` 不可拼写（负向 2 条）；`plus<int>`/`bit_not<int>` 非透明形态与问题 1 结论不回退。**判定 B 而非 P0**：1.1.6 已登记 P1-B-2（C++98 载体能力边界，缺失而非错误结果），本轮仅契约化 + 负向锁定；不伪造 `decltype`/完美转发设施。
- **模板参数/默认实参/SFINAE/偏特化/显式实例化**：1.1.7–1.1.9 既有负向（`function` 构造 SFINAE、`mem_fn` SFINAE、`hash` 禁用面、`bind` 0–8 元、`ref`/`cref` 右值 deleted、`result_of`）全部保持 PASS（29 旧 + 5 新 = 34/34）；本轮未改这些声明面。
- **属性/对齐/TLS（1.1.8 结论）**：`[[noreturn]]`（`bad_function_call`/`__throw_bad_function_call` 等）、`deprecated`/`carries_dependency` 无消费点登记、对齐/over-aligned 未改；1.1.8 结论不回退。

## 3. B / C 类边界登记（§8 #18/#19；§1 #64/#65）

- **#64 透明算术/位运算缺席（B）**：`plus<void>`/`minus<void>`/`multiplies<void>`/`divides<void>`/`modulus<void>`/`negate<void>`/`bit_and<void>`/`bit_or<void>`/`bit_xor<void>`/`bit_not<void>` 与算术/位运算主模板 `= void` 默认实参均不提供；C++98 载体无 `decltype`/完美转发/`auto` 返回，不能诚实模拟混合类型泛化；比照 1.1.6 P1-B-2 登记（当时只列 10 特化，未契约化）；需透明算术/位运算的 C++14 代码用宿主 `std` 函数对象；负向 `neg_functional_transparent_{arithmetic,bitwise}_absent.cpp` 锁定；`bit_not<void>` 仍按 1.0.4 C 类负向。
- **#65 成员 typedef 已知 B 边界**：①PMD 弱结果类型扩展：`mem_fn(PMD)`/`reference_wrapper<PMD>` 本库暴露 `result_type=R&`，GCC 6.4/host std 无（既有 BUG-FUNCTIONAL-009 弱结果类型扩展/#23/#51 语义；`result_of<PMD(Obj*)>::type` 本库与 std 同为 `R&`）；②`function` 移动构造/赋值经 `tag<function>` 载体、未标 `noexcept`（1.1.5 B-1 子面，ABI 语义不回退）；③`_Bind`/`_Mem_fn`/`_Bind_result` 为未指定实现类型，整体 traits 不承诺逐项同 GCC 6.4；④`map.hpp` 单头可达性由 1.1.10 迁移解决，`tests/` 因不含细粒度头由 out-of-tree 探针验证（报告 §5/§6）。
- **C/D**：C 2、D 2 不变（契约 §1 末列）；本轮无新增 C/D。

## 4. 测试与负向用例

- **新增正向 C++14** `tests/cxx14/functional/functional_cxx14_type_member_attrs_test.cpp`（final 收口后 945 行，5 TEST，5 `CONTRACT:` 标记指向 #61–#65）：`FunctionMemberTypedefsMatchStd`（0/1/2/3/void/引用实参形态 `member_typedefs_match<std, cxx14>` 双向存在性+类型相等；别名实际用于 `cxx14::function<int(int,long)>` 调用返回 42）、`ReferenceWrapperMemberTypedefsMatchStd`（函数/FP/PMF 0/1/2/3 元 × cv、`NestedAll` 嵌套探测、普通类无 typedef；`get()` 地址相等 + 别名构造；成员 typedef 期望按 final 固定 GCC 6.4，见 §6）、`MemFnMemberTypedefsMatchStd`（PMF 0/1/2/3 元 × cv/void/引用返回；`mem_fn` 运行冒烟 0/1/2 元调用）、`PlaceholderAndTransparentAttributes`（`is_placeholder`/`is_bind_expression` 值；`less<>`/`greater<>`/`logical_and<>`；`plus<int>`/`bit_not<int>` 成员别名与调用）、`KnownBoundariesLocked`（B-65：PMD `result_type=int&` cxx 有/std 无、无 `argument_type`；`function` 移动非 `noexcept` vs std `noexcept`）。另有大量编译期 `static_assert` 与 `CXX14_CHECK_TRAIT` 对拍（类属性见 §2.3）。
- **新增 C++98 unit** `tests/unit/functional/member_typedefs_test.cpp`（327 行，5 TEST）：`FunctionTypedefsInCxx98Mode`（`has_x` 检测器 + 本库 `is_same`/`conditional`，不依赖 std：1 元 A / 2 元 F+S / 0 元与 3 元无 argument 族、`result_type`）、`ReferenceWrapperTypedefsInCxx98Mode`（1/2 元函数、FP、PMF×cv、嵌套 typedef 类、普通类；别名可用于声明变量）、`FunctorTypedefsAndTransparentInCxx98Mode`（`less<`默认 `void` 语义/`plus<int>`/`bit_not<int>` classic 别名、`is_transparent` 探测）、`PlaceholderAndBindExpressionTraits`（`_Placeholder<1>` 空/literal、`is_placeholder` 常量）、`TypedefAliasesUsableInCxx98Mode`（以成员别名声明参数/返回类型并调用）。
- **新增负向 5 条**（契约 §3 #30–#34，均 `NEG-STD: c++14`；`neg_functional_{function,refwrap,mem_fn}_typedef_absent.cpp` 分别取 2 元 `function`/2 元 `reference_wrapper`/1 元 `mem_fn` 结果上不存在的 `argument_type`（前两者按“不得多暴露”）/PMF 1 元 `argument_type`；`neg_functional_transparent_arithmetic_absent.cpp` 拼写 `cxx14::plus<>`；`neg_functional_transparent_bitwise_absent.cpp` 拼写 `cxx14::bit_and<>`；期望 `too few template arguments|wrong number of template arguments`）。
- 既有 29 条负向、既有正向测试全部保持（无修改）；`tests/regression/functional/` 4 TU/13 TEST、`tests/integration/` 2 TU/4 TEST 均 PASS。

## 5. 契约与文档同步

- `docs/test-contract/functional.md` 482→**552** 行（+86/−17；含 §8/§14.2 与维护行的 C++98 Debug 类外定义集成说明 +1）：§0 行数/计数/契约维护行更新（公开 8 头 19564 行、unit 16/118、cxx14 10/50、负向 34、A/B/C/D 65=43/18/2/2）；§1 新增 #61–#65（#23 旧注更正）；§3 标题 29→34、新增 #30–#34、runner 证据追加 1.1.10 34/34 双编译器（日志 `/tmp/w118b7-10/logs/neg_{g++,clang++}.log`）；§7 checklist 更新；§8 #6 更正、新增 #18/#19；新增 §14 1.1.10 复核。迁移注：§1 #1/#2/#3 已注明 1.1.10 P0 跨模块迁移（`function_objects.hpp` 68 行、`detail/container/functional.hpp` 530 行、9 特化迁入），与本报告 §6 对齐。
- 本报告 `docs/验证/1.1.10/functional.md` 与 §0/§14 一致；`docs/验证/README.md`/`docs/验证/1.1.10/README.md` 由 lead/T1 维护，未改。

## 6. 跨模块协作与风险

- **container 迁移**：w118b-1 落盘 `detail/container/functional.hpp` 9 个透明特化（行 381–507）；本模块删除 `function_objects.hpp` 中 9 个定义，保留 `#include <cxx14/container/container.hpp>` 与 `namespace cxx14 {}` 兼容入口。4 路径 × 2 编译器 × 3 标准 + 2-TU 无重复定义 + 9 特化唯一定位已实证（§2.1/§0）。
- **其它 worker 同时改动**（未触碰）：`include/cxx14/detail/container/adaptor_ctor_pass.hpp`、`container/*`、`tuple/*`、`error/*`、`concurrency/mutex.hpp`、`move/move.hpp`、`iterator/iterator.hpp`、`type_traits` 测试等；本模块严格档/ctest 在共享工作树 HEAD `c64f4bf7` + 未提交改动上运行，若其它模块后续改动引入编译问题与本模块无关。
- **文件行数/计数**为 1.1.10 复核后实测（19564 公开头合计）；后续合并/其它 worker 改 `container/functional.hpp` 或 `function_objects.hpp` 需同步契约 §0 计数与 #1/#2/#3 注。
- **`functional_hash.hpp`**：1.1.9 结论（启用/禁用、cv、typedef、`-Wparentheses` 修复）未改；`hash<PlainClass>` 在 GCC 4.4.7 的告警修复保持。
- **final 收口修订（宿主 std 实现定义 oracle 去化，`cc508d85`）**：三机预验证发现本测试有三处依赖宿主 `std::` 实现细节的 oracle 不跨库成立：① `reference_wrapper` 的成员 typedef 传播（`_Reference_wrapper_base`）中类类型嵌套 typedef（`NestedAll` 等）与 1 元/2 元 `argument_type`/`first_argument_type`/`second_argument_type` 是 GCC 6.4 的扩展形态（C++14 标准只规定 `reference_wrapper` 的 `result_type` 等有限成员），libc++ 仅提供 `result_type`；② `std::_Placeholder<N>` 是宿主内部名（libc++ 不提供），且 `volatile`/cv 的 `is_placeholder` 取值为实现定义（libstdc++=0、libc++=3）；③ `std::function` 的 `is_standard_layout` 为宿主实现细节（libc++=1、libstdc++（含 GCC 6.4）=0，因 `_Function_base` 含数据成员）。修订：① 新增 `rw_typedefs_are<...>` 固定期望检查，逐形态锁定 `cxx14::reference_wrapper` 的 typedef 存在性与类型（int 函数/函数指针/成员函数指针 × cv；`NestedAll` 透出 4 个 typedef、`NestedArgumentOnly` 仅 `argument_type`、`NestedFirstOnly`/`NestedSecondOnly` 因缺 pair 不产生、`NestedResultOnly` 仅 `result_type`、普通类无 typedef），不再用 `CXX14_CHECK_TYPEDEFS` 对拍宿主 `std::reference_wrapper`；② 删除 `std::_Placeholder` 对拍，改为固定 `_Placeholder<1>` 空/平凡可拷贝/literal/标准布局，`const _Placeholder<3>` 数值与 `std::placeholders::_3` 对拍，删除 `volatile` 对拍（GCC 6.4 仅特化 `_Placeholder<N>` 与 `const _Placeholder<N>`）；③ `function` 的 `is_standard_layout` 固定为 `false`（GCC 6.4），不再与宿主对拍；其余标准强制项（`member_typedefs_match`、`mem_fn` 成员 typedef、`function`/`reference_wrapper` 可调用性等）保持对拍。库头 0 改动，测试计数不变（5 TEST）；本机 g++/clang++ 严格档复验 5/5 TEST PASS；三机结果见 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告）。

## 7. 验证命令与结果（真实执行）

| 项 | 命令 | 结果 |
|---|---|---|
| 严格档逐 TU（cxx14/unit/reg/integ） | 自建 gtest 1.8.1 静态库 + `src/libs.cpp`（`libs98.o`/`libs14.o`）；`g++`/`clang++`，`-std=c++14\|c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`；链接 `gtest-all.o gtest_main.o libs*.o -pthread`；日志 `/tmp/w118b7-10/logs/{cxx14,unit,reg,integ,integ2}_{g++,clang++}.log` | cxx14 **10/10** ×2 编译器（50 TEST）；unit **16/16** ×2（118 TEST）；regression **4/4** ×2（13 TEST）；integration **2/2** ×2（4 TEST）；0 告警 |
| 负向 | `python3 tools/run_negative_tests.py --repo . --module functional --cxx g++` 与 `--cxx clang++` | **34/34 PASS，FAIL 0**（两编译器；`logs/neg_{g++,clang++}.log`） |
| 迁移/单头探针 | `mig/{p_map,p_func,p_umb,p_fo}` × {g++,clang++} × {c++98,c++11,c++14}；`mig/two_tu.{g++,clang++}` | **24/24 PASS**；2-TU **2/2 PASS**（`logs/mig.log`） |
| 独立 CMake/Ninja 构建 + ctest | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-build-w118b7 -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCXX14_ENABLE_API_GUARD=ON -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=AUTO`（configure rc=0）；`ninja -j3 <30 个 functional 目标>`（rc=0，71 steps）；`ctest -L cxx14_module_functional --output-on-failure -j2`；另构建 2 integration 目标并 `ctest -R` | **100% tests passed, 0 failed out of 30**（10 cxx14 + 16 unit + 4 regression；`logs/ctest_functional.log`）；integration **2/2 PASS**（`logs/ctest_integ.log`） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module functional` | 5/5 PASS（A/B 契约行 **61** 条〔=A43+B18〕、标记 208 个/24 文件、无幽灵标记） |
| 纯度 | `python3 tools/test_purity.py --repo . --module functional --gate` | 16/16 PASS（R1–R16 违规 0） |
| 包含守卫 | `python3 tools/check_test_includes.py --repo .` | PASS（1598 条 cxx14 include / 21 允许头，0 违规） |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | bad=0（total=1279 derived=68 self=1211） |
| diff 洁净 | `git diff --check` | rc=0 |
| 属性对拍探针 | `/tmp/w118b7-10/probe_1110_g`（g++ C++14 严格档）；`pmd2` | 106 行输出仅 6 DIFF（`function` 移动非 `noexcept`，既有 B-1）；PMD 弱结果类型按 B-65 实测（`logs/probe_1110.log`、`logs/pmd2.log`） |

## 8. 未执行声明

1. **未跑全量 cmake/ctest**：仅本模块标签 30 项 + 2 个 integration 测试；全仓 400+ 目标由 lead/其它 worker 统一全量验证。
2. **未做三机/跨平台实机（本报告范围）**：Win11/MSVC x64/x86、macOS clang、CentOS 6 GCC 4.4.7/Clang 3.4 未在本机跑；三机/八配置由 lead 统一执行并记录于 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告），本报告不重复记录三机结果；本机仅 g++ 15.2/clang++ 22.1。
3. **GCC 6.4 为源码参照**：仅静态对照头文件，未在 GCC 6.4 实机编译运行（无 aarch64 基线环境）。
4. **coverage_report 未重跑**：未改覆盖率口径/未新增例外（1.1.8 基线 39 条例外；本轮仅新增测试/负向/头修复与契约）。
5. **ASan/LSan/TSan 未跑**：本轮未改堆/生命周期/同步；`function`/`reference_wrapper`/`mem_fn` 存储与调用路径回归测试覆盖。
6. **`-m32`/i386 ABI 未跑**：本轮无布局/对齐/ABI 改动。
7. **C++11 档严格编译未单独逐 TU 跑**：全部测试在 C++98（unit/regression/integration）与 C++14（cxx14）严格档；C++11 语义由 `#if CXX14_TT_CXX11` 路径与 C++14 同源覆盖（探针另以 C++11 档验证 `mig` 行）。
8. **同轮其它模块/契约未复核**：仅本模块写域；root docs/README/version/CMake 未改（由 lead/T1 处理）。
9. **C++98 调试构建集成说明**：`tests/unit/functional/member_typedefs_test.cpp` 的 5 个匿名命名空间 trait（`has_result_type`/`has_argument_type`/`has_first_argument_type`/`has_second_argument_type`/`has_is_transparent`）以 `static const bool value` 存储探测结果；在 `-O0`/Debug（C++98）下 gtest 断言会 odr-use 这些成员，若缺类外定义则链接失败（本报告 §7 的 `-O2` 严格档运行未触发）。**1.1.10 集成已由 lead 在该文件补 5 条类外定义**（`const bool <trait>::value;`），Debug 集成链接通过。

## 9. 结论与遗留

- **结论**：functional 模块 1.1.10 类型/成员/模板属性审查完成。P0 = 3（`function`/`reference_wrapper`/`mem_fn` 成员 typedef 与类嵌套探测）全部修复并与 GCC 6.4/C++14 对拍；跨模块 P0（`map.hpp` 单头 `less<>`）经 container 迁移 + 本模块删除 `function_objects.hpp` 对应 9 特化解决并 4 路径/2-TU 实证；B 新增 2 行（#64 透明算术/位运算缺席契约化、#65 成员 typedef 已知边界）、C/D 不变；既有 1.1.6–1.1.9 结论不回退；测试/负向/契约/门禁/独立 ctest 全绿。
- **遗留**：无 P0/P1 阻塞。待 lead 统一：全量构建/ctest、三机与 GCC 4.4.7/Clang 3.4 实机、version bump、最终合并提交；`function_objects.hpp` 新行数 68 与 `detail/container/functional.hpp` 530 已写入契约 §0/§14（合并时如有再变需同步）；PMD 弱结果类型扩展（B-65）、`function` 移动非 `noexcept`（1.1.5 B-1）、透明算术/位运算缺席（B-64）为已登记设计边界，非缺陷。
