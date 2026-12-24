# algorithm 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

> 轮次：1.1.10（类型、成员与模板属性复核）；任务：**task-241**（owner: `w118b-5`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver1110/integration`（HEAD `c64f4bf7`，pause snapshot `02d60606`；基线 `main` `b591ff97`，T1 文档 `c5450a44`，1.1.9 已发布源码 `cc587924`）。
> 唯一参考基准：`third_party/gcc-6.4`（`include/c++/6/bits/` 与 `include/c++/6/`，下称 GCC 6.4）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
> 结论：**P0 = 0、P1 = 0、P2 = 3（类型/成员/模板属性用例与 4 条负向、契约 §15 与计数/§1 证据回填、本报告）**；库实现**零改动**（`include/cxx14/algorithm/**` 与 `detail/container/algorithm.hpp` 无 diff；`algorithm.hpp` 2896 行、`numeric.hpp` 181 行）；cxx14 6 TU/31 TEST → **9 TU（7 测试 + 2 辅助）/ 38 TEST**；unit 22 测试 TU + 1 辅助/266 TEST → **23 测试 TU + 1 辅助/270 TEST**；负向 17 → **21**；契约仍 102 行（A 90 / B 3 / C 8 / D 1），标记 459 个/29 文件 → **485 个/31 文件**；本机 g++ 15.2.0 / clang++ 22.1.2 严格档、负向、独立 CMake/Ninja ctest **30/30** 全过。

## 0. 结论摘要

- **范围**：`include/cxx14/algorithm/algorithm.hpp`（2896 行）、`include/cxx14/algorithm/numeric.hpp`（181 行）、`include/cxx14/detail/container/algorithm.hpp`（753 行，只读）；复核公开头与内部辅助项的类型、成员、模板属性（访问控制、成员函数 cv 限定、`final`/可聚合性/标准布局/平凡性、默认模板实参、显式实例化与偏特化、通用 lambda 推导），既有 1.1.6/1.1.7/1.1.8/1.1.9 结论不回退。
- **P0 = 0（证伪尝试未发现库缺陷）**：公开面只有函数模板与 `inline` 函数，无真实公开类型/成员；唯一类模板 `_Temporary_buffer` 为内部缓冲类，其类型成员/访问控制/成员函数限定与 GCC 6.4 `bits/stl_tempbuf.h` 逐项同形；差异仅私有 `operator=` 返回 `_Temporary_buffer&`（GCC 6.4 `void`），private 不可观察；无默认模板实参、无静态数据成员、无公开 `final` 类、无默认实参；模板实例化/显式实例化/2-TU 地址一致与通用 lambda 推导实测正确。
- **P1 = 0**：无新增 P1；`__lg` 非 `constexpr` 等沿用 1.1.9 B 行，本轮不改。
- **P2 = 3**：①新增 C++14 用例 2 个（`algorithm_cxx14_type_member_test.cpp`、`algorithm_cxx14_template_instantiation_test.cpp`＋`_tu2`＋`_shared`）与 C++98 用例 1 个（`tests/unit/algorithm/type_member_test.cpp`）；②负向 4 条（拷贝赋值私有、空花括号非聚合/无默认构造、protected 成员、非 const `begin()/end()`）；③契约 §15/§0/§1/§3/§7/§8 与本报告。
- **测试**：cxx14 **9 TU（7 测试 + 2 辅助）/ 38 TEST**（7+5+3+12+4+3+4）；unit **23 测试 TU + 1 辅助 TU / 270 TEST**；负向 **21**；新增 26 个 `// CONTRACT` 标记（unit 10 + template_instantiation 16；标记总数 485 个/31 文件）。
- **验证**：严格档两编译器 unit 23 二进制/270 TEST、cxx14 7 二进制/38 TEST 全 PASS；负向 21/21 PASS（g++/clang++）；契约对账 5/5 PASS；纯度 16/16 PASS；`check_test_includes.py --repo .` PASS（1554 条 include/允许 21 头/0 违规）；独立 CMake/Ninja ctest `-R 'cxx14_test_(unit\|cxx14)_algorithm'` **30/30 PASS**；i386/x86-64 ABI 探针 8/8 exit 0；头矩阵 20/20 PASS；license bad=0；`git diff --check` rc=0。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §7（1.1.10 专章：类型、成员与模板属性；P 级定义与写域）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/algorithm.md`。1.1.10 不重做 1.1.8/1.1.9 既有审计域（除直接回归），本轮只读复核 + 补类型/成员/模板测试与负向。
- **基线**：HEAD `c64f4bf7`（docs: 记录 1.1.10 暂停快照与复工入口，工作树干净）；`02d60606` 为 1.1.10 各模块进行中快照；`c5450a44` 为 T1 文档；`b591ff97` 为 1.1.9 发布源码；1.1.9 报告结论 P0=0/P1=0 且算法库无 diff。
- **写域**：`include/cxx14/algorithm/**`、`tests/{unit,cxx14,negative}/algorithm/**`、`docs/test-contract/algorithm.md`、`docs/验证/1.1.10/algorithm.md`。`include/cxx14/detail/container/algorithm.hpp` 与 container（task-237）共享：本轮只读审计、未改动；未改 `include/cxx14/detail/platform/**`、`numeric.hpp`、其它模块、CMake、`docs/验证/1.1.10/README.md`；未 commit/未切分支/未 push。
- **基准口径**：GCC 6.4 为唯一统一参考（`bits/stl_tempbuf.h`、`bits/stl_algobase.h`、`bits/stl_algo.h`、`bits/stl_iterator_base_types.h` 等）；宿主 std（libstdc++ 15 / libc++ 对照）仅用于标准强制可观察语义（`_Temporary_buffer` 标准布局/大小、`__lg` 值域、通用 lambda 行为）对拍；实现定义项锁 GCC 6.4。
- **基线测试**（改动前，取自 1.1.9 报告并在本轮复跑确认）：cxx14 `tests/cxx14/algorithm/` 6 TU/31 TEST PASS（align_tls 7、constexpr_return 5、linkage 3、noexcept 12、virtual_final 4）；unit 22 测试 TU + 1 辅助 TU/266 TEST PASS；负向 17/17 PASS；契约 102 行（A 90/B 3/C 8/D 1）、标记 459 个/29 文件；纯度 16 项 PASS。

## 2. 审计：类型 / 成员 / 模板属性

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头扫描**（`wc -l`：`algorithm.hpp` 2896、`numeric.hpp` 181；仓库根）：
   - 属性/扩展语法：`CXX14_NORETURN`=0、`[[`=0、`__attribute__`=0、`alignas`=0、`thread_local`=0、`__thread`=0、`__declspec`=0、`__asm__`=0、`__extension__`=0（两公开头合计）。
   - 声明/可见性：行首 `static`=0、行首 `extern`=0、`extern "C"`=0、`extern template`=0、`friend`=0、`using namespace`=0、`static const`=0；`^namespace` 各 1（`namespace cxx14`：`algorithm.hpp:79`、`numeric.hpp:40`）；`^inline`：`algorithm.hpp` 60 行、`numeric.hpp` 0（9 个公开函数全为函数模板：`accumulate`×2、`inner_product`×2、`partial_sum`×2、`adjacent_difference`×2、`iota`）。
   - 类型/成员：`^class`=1（`algorithm.hpp:391 class _Temporary_buffer`）、`^struct`=0、`^enum`=2（`:1675 enum { _S_threshold = 16 }`、`:2197 enum { _S_chunk_size = 7 }`）；默认模板实参 0（`template <...=...>` 正则 0 命中）；类内静态数据成员 0。
   - 公开头宏：`CXX14_DETAIL_CONSTEXPR` 11 处（`min/max` 等 1.1.6 既有 `constexpr` 设施）、`CXX14_ALIGNOF` 3 处（1.1.8 既有 over-aligned 判定）、`CXX14_BUILTIN_CLZL/CLZ`、`CXX14_DIAGNOSTIC_IGNORE_MSVC(4702/4244/4121/4290)` 4 处（既有 MSVC 告警抑制）；无新增宏，无 `CXX14_NORETURN` 等属性宏。
2. **源码逐项读核**（对照 GCC 6.4）：
   - `_Temporary_buffer`（`algorithm.hpp:391-427`，实现 `:460-493`）：类型成员 `value_type=_Tp`、`pointer=value_type*`、`iterator=pointer`、`size_type=ptrdiff_t`（`:393-397`）；protected `_M_original_len`/`_M_len`/`_M_buffer`（`:400-402`）；`size() const`（`:406-407`）、`requested_size() const`（`:410-411`）、非 const `begin()`（`:414-415`）与 `end()`（`:418-419`）；公开 ctor `:421`/dtor `:422`；private 拷贝 ctor `:425`、private `_Temporary_buffer& operator=(const _Temporary_buffer&)` `:426`；`_Temporary_buffer` ctor `:460`、dtor `:486`。GCC 6.4：`bits/stl_tempbuf.h:122` class、`:134-136` 成员、`:141-142` `size()`、`:146-147` `requested_size()`、`:151-152` `begin()`、`:156-157` `end()`、`:167-168` dtor 销毁+归还、`:175-176` 私有 `void operator=`、`:245-253` ctor（`std::get_temporary_buffer` + `_M_len`）。结论：逐项同形；差异仅私有 `operator=` 返回类型（private 不可观察）与 1.1.8 over-aligned 分配路径；异常安全同 GCC（ctor 中 `__uninitialized_construct_buf` 抛出时析构已构造元素并归还缓冲；dtor 析构全部元素后归还）。
   - `numeric.hpp`：仅 9 个公开函数模板 + 内部 `__gcd` 辅助（`numeric.hpp:78` 的 `__extension__` 为 1.1.9 已登记既有语法）；无类/成员/默认实参/属性。
   - `detail/container/algorithm.hpp`（753 行，只读；`namespace cxx14` 内、非 `detail`）：`__less_hetero`（`:81`，空 struct + 成员模板 `operator()(const _Tp1&, const _Tp2&) const`）、`__is_proxy_reference`（`:116`，`integral_constant<bool, !is_reference<_Reference>::value>`）、`__move_value_result` 主模板（`:156`）与偏特化 `<It,true>`（`:159`）/`<It,false>`（`:163`，`conditional<move_traits<_ValueType>::nothrow_move != 0, tag<_ValueType>, const _ValueType&>`）、`__move_value_impl`（`:177/:181`）、`__move_value`（`:188`）；`(min)/(max)` 四个 `CXX14_DETAIL_CONSTEXPR inline` 重载（`:378/385/392/399`）；`move`/`iter_swap`/`swap_ranges`/`__move_assign`/`__construct_move` 的代理引用重载使用 `enable_if` 派发。无默认模板实参、无静态数据成员、无 `final`、无属性。
   - `__lg`：`algorithm.hpp:147`（int）/`:151`（long）两个 `inline` 非 constexpr 重载 + `:160` 模板兜底（`:160-165`，`while (__n > 1) { __n >>= 1; ++__k; }`，0 返回 0）；GCC 6.4 为 `bits/stl_algobase.h:999-1022` 六个 `constexpr` 重载（含 `long long`/`unsigned long long`）；沿用 1.1.9 B 登记，不新增契约行。
3. **类型属性探针**（`/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/probe_types.cpp`；g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）：
   - `cxx14::_Temporary_buffer<int*, int>` vs 宿主 `std::_Temporary_buffer<int*, int>`（`<memory>`）：`sizeof` 24/24、`alignof` 8/8；`is_standard_layout` 1/1、`is_trivial` 0/0、`is_trivially_copyable` 0/0、`is_trivially_destructible` 0/0、`__is_aggregate` 0/0、`is_literal_type` 0/0、`is_empty` 0/0、`is_final` 0/0、default/copy/move ctor 与 assign 均 0/0、`is_nothrow_destructible` 1/1；类型成员 `value_type/pointer/iterator/size_type` 对齐候选 4 项均 1。
   - `__less_hetero`：`is_empty=1`、`is_standard_layout=1`、`is_trivially_copyable=1`、`__is_aggregate=1`、`is_final=0`；`__is_proxy_reference<int&>=0`、`<int>=1`；`__move_value_result<int*, false>::type` 为 `const int&`（`move_traits<int>::nothrow_move == 0`）、`<int*, true>::type` 为 `int&`。
4. **ABI/布局探针**（`/home/wpx/桌面/tmp/cxx14-1110-probe-w118b-5/abi_probe.cpp`，g++/clang++ × c++98/c++14 × `-m32/-m64` 严格档编译）：**8/8 exit 0**；输出 `i386: ptr=4 size=12 align_ld=4`、`x86-64: ptr=8 size=24 align_ld=16`；`sl=1 triv=0 def=0 copy=0 empty=0 tmsize=1 requested=3 size=3 begin_eq_buf=1 end_minus_begin=3 const_size=3`（`requested_size`=3、`size`=3、`end()-begin()`=3、`begin()` 等于缓冲首址、const 对象可调用 `size()`）。
5. **模板实例化/显式实例化/通用 lambda**：`template_instantiation_{test,test_tu2,shared}` 以 9 个 `extern template` 在 TU2 显式实例化、TU1 `extern template` + 地址比对：`sort<int*>`、`sort<int*, Descending>`、`sort<int*, bool (*)(int, int)>`、`stable_sort<int*>`、`reverse<int*>`、`min<int>`、`max<int>`、`accumulate<int*, int>`、`transform<int*, int*, Square>`（`shuffle` 因引擎须非 const 左值不进 2-TU 实例化集合，见 B 行）；`GenericLambdaCallbacksDeduceTemplateArguments` 以 C++14 通用 lambda（`auto` 参数）作 `sort`/`transform`/`find_if`/`count_if`/`accumulate` 的比较器/谓词/操作，编译运行均通过。

### 2.2 逐项结论（对照 1.1.10 审计维度）

| 维度 | 证据 | 结论 |
|---|---|---|
| 公开类型/结构属性 | 公开头 `^class`=1（`_Temporary_buffer` 内部缓冲）、`^struct`=0、`^enum`=2（内部 tag 值）；无公开类 | 无公开类型属性缺口；`_Temporary_buffer` 与 GCC 6.4 同形（§2.1-2） |
| 成员访问控制 / 成员函数 cv | `_Temporary_buffer` protected 数据 3 项、`size()/requested_size() const`、`begin()/end()` 非 const、拷贝 ctor/赋值 private；探针 + 负向 #18–#21 | 与 GCC 6.4 一致；A 类锁定 |
| 非聚合 / 无默认构造 | `__is_aggregate=0`、default ctor=0、`= {}` 编译失败（负向 #19） | 与 GCC 6.4 一致（用户 ctor + protected 数据） |
| 标准布局/平凡性/字面类型/final | 探针 24/8、sl=1、trivial=0、trivially_copyable=0、literal=0、final=0；`_Temporary_buffer` 无 `final`、无 `constexpr` 标记 | 与 GCC 6.4 一致；内部类不承诺 ABI |
| 模板参数/默认实参/偏特化 | 默认模板实参 0；公开函数模板参数全部显式声明；内部 `__move_value_result` 偏特化按代理引用布尔分派；`__is_proxy_reference` 单参数 | 无缺口；内部辅助按实现定义处理 |
| 显式实例化 / `extern template` | 9 组 `extern template` + TU2 显式实例化 + 2-TU 地址一致；`nm` 无强符号冲突 | 正常；不新增库设施 |
| 通用 lambda / 通用可调用推导 | 通用 lambda 作比较器/谓词/操作；C++14 严格档两编译器 PASS | 正常 |
| 属性/扩展语法 | `CXX14_NORETURN`/`[[...]]`/`__attribute__`/`alignas`/TLS/`__declspec`/`__asm__`/`__extension__` 公开头 0 命中；宏均为既有设施（1.1.6/1.1.8/MSVC 告警） | 无属性消费点、无新增宏；无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 公开项 |
| 模板/成员默认实参 | `template <...=...>` 0；函数参数默认实参 0（1.1.9 已核） | 无缺口 |
| 静态成员/静态数据 | 类内静态数据 0；`_S_threshold`/`_S_chunk_size` 为命名空间级 enum（`:1675`/`:2197`，同 GCC 6.4 `stl_algo.h:1872/2698`） | 与 GCC 6.4 一致 |

## 3. P0 判定与修复

- **P0 = 0**：本轮为只读复核 + 补测试/负向/契约；未发现类型/成员/模板属性库缺陷，库零改动（`git diff --numstat -- include/cxx14/algorithm include/cxx14/detail/container/algorithm.hpp` 空）。
- 既有 1.1.8 over-aligned 临时缓冲修复与 1.1.9 声明/链接结论经复跑不回退（§7）。
- 内部 `_Temporary_buffer` 私有 `operator=` 返回类型的差异判定为非缺陷（private 不可观察，GCC 6.4 与 C++ 标准均只要求可访问性；不构成 ABI 承诺），记录于 §8 残留风险。

## 4. 测试变更

### 4.1 新增 C++14 用例

| 文件 | 行数 | 内容 |
|---|---|---|
| `tests/cxx14/algorithm/algorithm_cxx14_type_member_test.cpp` | 233 | 4 TEST：`TemporaryBufferTypeMembersAndTraits`（类型成员 + 标准布局/平凡性/大小对齐）、`TemporaryBufferProtectedMembersAndRuntimeShape`（派生类探针读 protected + requested/size/begin/end + 空区间/单元素/第二实例化 `long*`）、`TemporaryBufferMemberFunctionsKeepCvQualification`（`size()/requested_size()` 为 const 可调用、`begin()/end()` 非 const 的成员函数指针/cv 分派）、`TemporaryBufferEmptyAndSingleElementRanges`；10 个 `// CONTRACT` 标记 |
| `tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test.cpp` | 214 | 3 TEST：`ExplicitInstantiationSharesSingleAddressAcrossTUs`（9 组 `extern template` 地址）、`ExplicitSpecializationsRunAcrossTUs`（跨 TU 结果与流水线）、`GenericLambdaCallbacksDeduceTemplateArguments`（通用 lambda 比较器/谓词/操作）；16 个 `// CONTRACT` 标记（含 #55/#56/#42/#79/#80/#88/#46/#84 等） |
| `tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_test_tu2.cpp` | 60 | 辅助 TU（无 TEST；CMake `<stem>_test_*.cpp` 自动链接）：9 个显式实例化定义 + 地址函数 |
| `tests/cxx14/algorithm/algorithm_cxx14_template_instantiation_shared.hpp` | 47 | 共享 typedef（`Descending`/`Square`/`ascending`）与 9 个 `tu2_*_address` 声明；仅标准头，无 detail/内部宏 |

### 4.2 新增 C++98 用例

| 文件 | 行数 | 内容 |
|---|---|---|
| `tests/unit/algorithm/type_member_test.cpp` | 270 | 4 TEST：`TemporaryBufferTypeMembersAndTraitsInCxx98Mode`（旧 C++98 编译器可保证的 trait + 运行期构造/首元素填充/输入不变/析构行为断言；精确标准布局/拷贝移动/2 参 `is_constructible` 矩阵移入 C++14 档，见 §8 final3 收口）、`TemporaryBufferProtectedMembersAndRuntimeShape`、`ExplicitTemplateArgumentsUseDeducedAndNamedParameters`（显式模板实参 `sort/stable_sort/reverse/min/max/minmax/find/count/accumulate/transform` 与对象/函数指针）、`InternalLgOverloadsAndTemplateFallback`（`__lg` 重载/模板兜底值）；10 个 `// CONTRACT` 标记 |

### 4.3 负向用例（均带 `NEG-EXPECT` 措辞无关正则 + `NEG-LINE`；C++14 档带 `NEG-STD: c++14`）

| # | 文件 | 行数 | 契约点 | 期望 |
|---|---|---|---|---|
| 18 | `tests/negative/algorithm/neg_algorithm_temporary_buffer_copy_assign.cpp` | 22 | `_Temporary_buffer` 拷贝赋值 private/未定义（C++98） | 编译失败 |
| 19 | `tests/negative/algorithm/neg_algorithm_temporary_buffer_aggregate_init_cxx14.cpp` | 21 | 空花括号 `= {}` 非聚合且无默认构造（C++14） | 编译失败 |
| 20 | `tests/negative/algorithm/neg_algorithm_temporary_buffer_protected_access.cpp` | 26 | 自由函数访问 `_M_len` 被 protected 拒绝 | 编译失败 |
| 21 | `tests/negative/algorithm/neg_algorithm_temporary_buffer_const_begin_cxx14.cpp` | 21 | const 对象调用非 const `begin()` 被拒绝（C++14） | 编译失败 |

- 既有测试（1.1.6–1.1.9 的 5 个 cxx14 用例、22 个 unit 测试 TU、17 条负向）未改动；仅 3 个新文件因纯度 R1 从直连 `cxx14/algorithm/numeric.hpp` 改为经聚合入口 `algorithm.hpp`（`numeric.hpp` 由 `algorithm.hpp:2893` 包含），并已通过 `check_test_includes.py`。
- 负向首跑 1 项 FAIL（#19 初版 `= {data, data+2}` 实际调用 ctor、编译成功）→ 改为 `= {}` 后 21/21 PASS；此过程佐证 `_Temporary_buffer` 的用户构造可被括号初始化调用而非聚合初始化。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **P1 = 0**；**无新增 B 行**：A 90 / B 3 / C 8 / D 1 = 102 行不变（§1 契约行未增）。既有 B 行仍适用：`__lg` 非 `constexpr`（1.1.9 B 行）、`shuffle` 引擎须非 const 左值（1.0.5 起）、`min/max` 等实现定义项。
- **C 类**：无新增 C 边界；1.1.8/1.1.9 既有 C 项不回退。
- 内部辅助（`__less_hetero`、`__is_proxy_reference`、`__move_value_result`、`__move_value`、`__lg`、`_S_threshold`、`_S_chunk_size`、`_Temporary_buffer`）不登记为公开契约行；本轮以探针 + A 类负向锁定 `_Temporary_buffer` 的可观察访问控制/成员限定，不承诺其 ABI（§8）。

## 6. P2 与契约/报告同步

- `docs/test-contract/algorithm.md`（439 → 493 行）：§0 计数（unit `23 测试 TU + 1 辅助 TU / 270 TEST`、cxx14 `9 TU / 38 TEST`、负向 21、标记 485 个/31 文件）；§1 证据回填 11 行（行 5/11/28/42/46/55/56/79/80/84/88，无新 A/B 行）；§3 负向 21 条（新增 #18–#21、运行注 21/21）；§7 第 6 条（1.1.10 类型/成员/模板属性复核 P0=0/P1=0）；§8 计数与 checklist（23 unit/270、9 cxx14/38、ctest 30/30、负向 21/21、§15）；新增 §15（15.1 审计结论、15.2 改动、15.3 真实验证、15.4 残留风险与边界）。
- 新建 `docs/验证/1.1.10/algorithm.md`（本报告，9 节）。
- `docs/验证/1.1.10/README.md` 的 algorithm 行状态（待处理 → 完成、P0=0）由 T1/lead 统一更新；本 worker 未改 README、未改 `docs/1.1.10计划书.md`、`接口属性审查范围.md`。

## 7. 验证命令与结果（真实执行）

环境：g++ 15.2.0、clang++ 22.1.2、cmake 4.2.3、ninja 1.13.2；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`；gtest 库 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-5/gtest_own/libgtest{_main}_{g,clang}_c++{98,14}.a`；独立路径 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b-5/`（`final/` 存日志，`cmake/` 为构建目录）。

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 C++14 用例 | 严格档编译 `algorithm_cxx14_type_member_test.cpp`、`algorithm_cxx14_template_instantiation_{test,test_tu2}.cpp`，g++/clang++ 分别运行 | 两编译器：type_member **4/4**、template_instantiation **3/3** PASS |
| 新 C++98 用例 | 严格档 `-std=c++98` 编译 `tests/unit/algorithm/type_member_test.cpp`，g++/clang++ 分别运行 | 两编译器各 **4/4** PASS |
| 既有 cxx14 回归 | 严格档直编 5 个既有测试 TU | align_tls 7/7、constexpr_return 5/5、linkage 3/3、noexcept 12/12、virtual_final 4/4 |
| cxx14 全量 | `final/run.sh`：`tests/cxx14/algorithm/*_test.cpp`（7 测试 TU，自动链 `_tu2`）g++/clang++ | g++ **7 二进制 / 38 TEST PASS**；clang++ **7 二进制 / 38 TEST PASS**（fail=0） |
| C++98 unit 全量 | `final/run.sh`：`tests/unit/algorithm/*_test.cpp`（23 测试 TU，`exception_fallback_test` 自动链 `_allocation.cpp`）g++/clang++ | g++ **23 二进制 / 270 TEST PASS**；clang++ **23 二进制 / 270 TEST PASS**（fail=0） |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module algorithm --cxx g++`；`--cxx clang++` | **21/21 PASS**（A 违规 0）；**21/21 PASS** |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | **16/16 PASS** |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .`（无 `--gate` 参数） | **PASS**：1554 条 cxx14 include / 允许 21 头 / 0 条细粒度或 detail include |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | **5/5 PASS**（A/B 行 93、B 边界 0、标记 **485 个/31 文件**） |
| 独立 CMake/Ninja + ctest | `cmake -S . -B .../cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja` 30 个 algorithm 目标；`ctest --test-dir .../cmake -R 'cxx14_test_(unit\|cxx14)_algorithm' --output-on-failure` | configure rc=0；构建 rc=0（69 步）；**30/30 PASS**（100%，0.16 s；unit 23 + cxx14 7） |
| i386/x86-64 ABI 探针 | `probe_{g++,clang++}_{c++98,c++14}_{m32,m64}` 直接执行 | **8/8 exit 0**；i386 `ptr=4 size=12 align_ld=4`、x86-64 `8/24/16`；`sl=1 triv=0 def=0 copy=0 empty=0 tmsize=1 requested=3 size=3 begin_eq_buf=1 end_minus_begin=3 const_size=3` |
| 类型属性探针 | `probe_types.cpp` g++/clang++ C++14 严格档 | 全部比较 OK（见 §2.1-3） |
| 头矩阵 | `algorithm.hpp` + `numeric.hpp`，g++/clang++ × c++98/11/14/17/20，`-c` | **20/20 PASS**（10 组合 × 2 头） |
| license | `python3 tools/check_license_headers.py --repo .` | total=1247 derived=68 self=1179 bad=0 |
| diff 卫生 | `git diff --check` | rc=0 |

> 注：`check_test_includes.py` 无 `--gate` 参数（以 `--repo .` 直接执行）；`verify_alg.sh` 早前因 `exception_fallback` basename 判断漏链辅助 TU 造成一次假失败，已用 `final/run.sh` 重新全量实跑确认 270 TEST PASS。

## 8. 跨模块风险与遗留

- **共享文件**：`include/cxx14/detail/container/algorithm.hpp` 与 task-237（container）共享写域交集；本轮只读审计、零改动（`git diff --numstat` 空）。若 container 后续修改该文件，需复核本模块 `move`/`copy`/`iter_swap` 及代理引用/移动语义用例（#54/#55/#56/#67）不回归。
- **`numeric.hpp` 未改**：`__gcd`/`__lcm` 的 `__extension__` 语句表达式及 1.1.9 B 登记维持原状；1.1.10 未新增 `numeric` 公开改动。
- **契约行不增**：A 90/B 3/C 8/D 1 不变；新增证据全部回填到既有 §1 行，标记 459→485（+26：`tests/unit/algorithm/type_member_test.cpp` 10 个 + `algorithm_cxx14_template_instantiation_test.cpp` 16 个；文件 29→31），以 `check_contract_refs.py` 实测 485/31 为准。
- **README 索引**：`docs/验证/1.1.10/README.md` 中 algorithm 行仍为「待处理」；请 T1/lead 更新为完成、P0=0、报告 `docs/验证/1.1.10/algorithm.md`。本 worker 未越界改 README。
- **报告口径**：既有 1.1.6–1.1.9 结论（`__lg` 非 constexpr B、`shuffle` 左值引擎 B、over-aligned 临时缓冲、2-TU 地址一致等）均未回退；未发现跨模块共享平台问题。
- **`check_test_includes` 交接**：type_traits 收尾发现本模块 3 个新测试直连 `numeric.hpp`（Grep FAIL），已按规则删除直连、改经聚合入口；现 `check_test_includes.py --repo .` PASS（1554 条/21 头/0 违规）。此修复发生在报告定稿前，已验证。
- **final3 收口修订（C++98 旧编译器 trait 近似去化，`ebea6440`）**：centos6 final2 轮（GCC 4.4.7 / Clang 3.4.2，C++98 严格档）`#22 cxx14_test_unit_algorithm_type_member_test` 6 项断言失败——旧编译器 C++98 档无精确 `__is_standard_layout`/`__is_trivially_*`/constructible/assignable 内建：`standard_layout`/`trivial` 以 `__is_pod` 近似（非 POD 标准布局类/非 POD 平凡类假阴性）、2 参 `is_constructible` 回退 `false_type`、copy/assign 回退对同型类乐观判真。按「C++98 档只断言旧编译器可保证行为 + 精确矩阵移入 C++14 档」最小修订：`type_member_test.cpp` 移除 `IntBuffer` 的 `standard_layout`、copy/move constructible/assignable、`is_constructible<IntBuffer,int*,int*>` 精确断言，保留 trivial/trivially_*、非多态/非抽象/非空/大小、单参不可构造，新增运行期构造/首元素填充/输入不变/析构行为断言；TEST 数 4 不变、无 `#if`、无 TEST 删除。精确矩阵覆盖：`tests/cxx14/algorithm/algorithm_cxx14_type_member_test.cpp:79-105,140-152`（`static_assert` + 运行期 `EXPECT_*`，与宿主 std 对拍）。库头 0 改动；final3 终验：本机 g++/clang++ 严格档 4/4，centos6 GCC 4.4.7/Clang 3.4.2 全量 **350/350 PASS**（final3 归档 `94a27b07f73c3ede4f7ac4c265a66614`，源码 `ebea6440`；三机结果见 `docs/验证/1.1.10-three-machine.md`）。

## 9. 未执行声明与结论

- **未执行（本报告范围）**：三机 8 配置严格矩阵由 lead 统一执行并记录于 `docs/验证/1.1.10-three-machine.md`（final3 归档 `94a27b07f73c3ede4f7ac4c265a66614`，源码 `ebea6440`；本报告不重复记录三机结果；centos6 final3 全量 350/350 及本机修订后复验见 §8）；本机全量 `ctest`（本模块 30 项及 final3 修订后本机 4 项已跑，全量由 lead 统一跑）；`coverage_report.py`（本轮无库代码改动，未跑）；mutation/先红后绿（1.1.10 未要求，沿用 1.1.9 结论）；ASan/UBSan；Windows/MSVC 与 macOS 构建（仅 Linux x86-64 本机实测；centos6 由 lead 统一验证）；未更新 `九机验证报告.md`、未改 `docs/1.1.10计划书.md`、`接口属性审查范围.md`、`docs/验证/1.1.10/README.md`。
- **结论**：algorithm 模块 1.1.10 类型/成员/模板属性复核 **P0=0、P1=0、P2=3（已完成）**；库零改动；新增 C++14 用例 2 个（+2 辅助 TU/1 共享头）、C++98 用例 1 个、负向 4 条；契约 §15 与报告落盘；本机两编译器、负向、纯度、包含守卫、契约、i386/64 探针、头矩阵、独立 ctest 全部真实通过。无遗留 P0/P1；唯一待办为 README 索引由 T1/lead 更新。

---

生成时间：2026-12-24 12:14（Asia/Shanghai）；worker `w118b-5`；任务 task-241。
