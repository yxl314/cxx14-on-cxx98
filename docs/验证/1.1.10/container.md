# container 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.10（类型 / 成员 / 模板属性：`static`/`constexpr` 成员、变量模板、平凡/标准布局/聚合/字面类型、类级 `final`、成员类型别名、模板参数与默认实参、SFINAE/偏特化/显式实例化边界） |
| 模块 | container（公开头 17 个 `include/cxx14/container/*.hpp`，本半区改写 3 个：`map.hpp` 1260→**1267**、`multimap.hpp` 917→**924**、`vector.hpp` 4633→**4644**；detail 14 个，改写 2 个：`functional.hpp` 386→**530**、`adaptor_ctor_pass.hpp` 44→**74**（+30）；跨模块协作 `functional/function_objects.hpp` 206→68 由 functional 写域 w118b-7 删除旧 9 特化；新增 C++14 正向 1 TU/10 TEST、C++98 正向 1 TU/3 TEST、`NEG-STD: c++14` 负向 5 条；更新契约 `docs/test-contract/container-sequences.md` 419→**452** 行、`container-associative.md` 354→**409** 行；新增本报告；共享平台头只读未改） |
| 任务 | `task-237`（1.1.10 模块队列；owner `w118b-1`） |
| 分支 / 基线提交 | `ver1110/integration` @ `c64f4bf7`（暂停快照 `02d60606` 已含 `map.hpp`/`multimap.hpp`/`vector.hpp`/`detail/container/functional.hpp` 修改与 `function_objects.hpp` 9 特化删除；本轮工作树：3 个跟踪文件改动（2 契约 + `adaptor_ctor_pass.hpp`）+ 7 个新增测试文件 + 本报告；未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-23（暂停前）– 2026-12-24（复工完成验证） |
| 结论 | **P0 = 4**（全部已修复：P0-1 `map`/`multimap::value_compare` 缺三别名；P0-2 `vector<int>::iterator` 非字面类型；P0-3 9 个透明 `<void>` 特化单头不可达；P0-4 1.1.9 F2 残留：适配器分配器扩展构造被 `{}` 空花括号绕过）；**P1 = 0**；**P2 = 3**（①新增 C++14 正向 1 TU/10 TEST、C++98 正向 1 TU/3 TEST、`NEG-STD: c++14` 负向 5 条；②两半区契约同步（139+50 行 / 负向 55 / 标记 328）；③本报告）；**B 类新增 3 项**（seq #139、assoc #49、assoc #50）；**C/D 不变**（无新增 C/D 行） |
| 测试 | 新增 `tests/cxx14/container/container_cxx14_type_attrs_test.cpp`（966 行 / 10 TEST / 165 `static_assert` + 139 `EXPECT_*` / 11 个 `// CONTRACT:` 标记）；新增 `tests/unit/container/assoc_transparent_single_header_test.cpp`（117 行 / 3 TEST / 28 `EXPECT_*` / 1 标记，C++98 档）；新增 `tests/negative/container/neg_cxx14_map_value_compare_default_ctor.cpp`（23 行）、`neg_cxx14_map_value_compare_ctor_protected.cpp`（22 行）、`neg_cxx14_adapter_queue_empty_brace_pass_argument.cpp`（26 行）、`neg_cxx14_adapter_stack_empty_brace_pass_argument.cpp`（24 行）、`neg_cxx14_adapter_priority_queue_empty_brace_pass_argument.cpp`（25 行）；`tests/cxx14/container/` 6→7 TU / 32→42 TEST；`tests/unit/container/` 37→38 TU / 417→420 TEST；`tests/negative/container/` 50→55 条；契约 50 行→增量同步（seq 139 行 A108/B24/C7/D0、assoc 50 行 A36/B6/C4/D4） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：严格档 C++14 新测试 **10/10 PASS**（两编译器，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）；1.1.9 既有 cxx14 2-TU 6/6、C++98 单头 3/3（两编译器）；负向 **55/55 PASS**（两编译器）；探针修复前失败 → 修复后 0 失配（`p_less`/`p_vc2`/`p_ref`/`p_props`/`p_gcc64b`/`p_loc`/`p_ad`）；独立 Ninja 构建 + `ctest -R container` **59/59 PASS**；`test_purity` 16 项 0 FAIL；`check_contract_refs` 6 项 PASS（159 A/B 行、15 边界行、328 标记/36 文件）；`check_test_includes` PASS（1564 include/21 头）；`check_license_headers` bad=0（total=1256）；`layer_guard` PASS（162 头/0 违规）；`platform_guard` 10 项 FAIL 0；`git diff --check` rc=0 |
| 文件清单 | 工作树：修改 `docs/test-contract/container-associative.md`（+65/−10）、`docs/test-contract/container-sequences.md`（+39/−6）、`include/cxx14/detail/container/adaptor_ctor_pass.hpp`（+30）；新增 `tests/cxx14/container/container_cxx14_type_attrs_test.cpp`、`tests/unit/container/assoc_transparent_single_header_test.cpp`、5 条 `tests/negative/container/neg_cxx14_*.cpp`、本报告；暂停快照 `02d60606` 已含 `map.hpp`（+7）、`multimap.hpp`（+7）、`vector.hpp`（+19）、`detail/container/functional.hpp`（+152）、`functional/function_objects.hpp`（174 行删改，w118b-7 写域）；**未改** `set`/`multiset`/`unordered_*`/`deque`/`list`/`forward_list`/`array`/`queue`/`stack`/`priority_queue`/`container.hpp`、`detail/container/functional_hash.hpp`（functional 写域）、`detail/container/allocator.hpp`（memory 写域）、`detail/platform/**`、`tests/CMakeLists.txt`、`docs/API分析/**`、根文档、tools、version |
| 独立构建/验证目录 | `/home/wpx/桌面/tmp/cxx14-1110-w118b-1/`（探针 `p_gcc64b.cpp`/`p_ours.cpp`/`p_ref.cpp`/`p_ref64.cpp`/`p_props.cpp`/`p_vc2.cpp`/`p_less.cpp`/`p_loc.cpp`/`p_loc64.cpp`/`p_loc4.cpp`/`p_gcc64.cpp`/`p_ad*.cpp`/`f2_*.cpp` + `gt/` 自建 gtest 1.8.1 静态库 + 运行产物）；`/home/wpx/桌面/tmp/cxx14-1110-build-w118b-1/build/`（独立 CMake/Ninja 构建目录，59 个 container 目标；未使用其它 worker 构建目录；未写 `/tmp`） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **4**（全部已修复） | P0-1 `map`/`multimap::value_compare` 缺 GCC 6.4/`std` 的 `first_argument_type`/`second_argument_type`/`result_type` 三别名（1.1.9 报告残留）；P0-2 `vector<int>::iterator`/`const_iterator` 非字面类型（GCC 6.4 `__normal_iterator` 构造 `constexpr`）；P0-3 9 个透明 `<void>` 特化仅在 `functional/function_objects.hpp`，容器聚合头下 `cxx14::less<>` 实例化主模板硬错误；P0-4（1.1.9 F2 残留）适配器分配器扩展构造被 C++14 `{}` 空花括号吸收越权（9 形态被接受） |
| **P1 / P1-B** | **0**（新增 B 边界 3 项） | 无新增 P1 缺陷；实现定义属性差异登记 B：seq #139（`vector<bool>` 位迭代器/`reference`、`list` 标准布局）、assoc #49（宿主 libstdc++ 15 `standard_layout` 漂移）、assoc #50（`unordered_*::local_iterator` `is_trivially_copyable`：本库 `tc=1` vs GCC 6.4 `tc=0`，根因 cache 策略） |
| **P2** | **3** | ①新增 C++14 正向 1 TU/10 TEST、C++98 正向 1 TU/3 TEST、`NEG-STD: c++14` 负向 5 条；②两半区契约（seq §1.9 #137-#139、§3/§14、§0 计数；assoc §1.6 #46-#50、§3 #14-#16、§14、§0 计数）同步；③本报告（9 节） |
| **B 类边界** | 3 项新增 | seq #139、assoc #49、assoc #50（详见 §5 与两半区契约）；1.1.7/1.1.8/1.1.9 既有 B 全保留未回退 |
| **C 类（明确不提供）** | 0 项新增 | 既有 C 行不变（seq 7 行、assoc 4 行） |
| **D 类** | 不变 | 既有 D 行不变（seq 0 行、assoc 4 行） |

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §7（1.1.10 专章：类型/成员/模板属性、审计内容、P 级定义与共享基建约束）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/验证/1.1.10/README.md`；两半区契约 1.1.9 基线（`container-sequences.md` 419 行、`container-associative.md` 354 行）。
- **C++14 参照基准**：`third_party/gcc-6.4/`（`include/c++/6/bits/stl_map.h`、`stl_multimap.h`、`stl_tree.h`、`stl_set.h`、`stl_multiset.h`、`stl_vector.h`、`stl_bvector.h`、`stl_iterator.h`、`stl_list.h`、`stl_deque.h`、`stl_forward_list.h`、`stl_array.h`、`stl_queue.h`、`stl_stack.h`、`hashtable.h`、`hashtable_policy.h`、`stl_function.h`）为唯一实现定义基准；宿主 libstdc++ 15 仅作标准强制可观察语义补充与漂移对照；实机直测方法：`g++ -nostdinc++ -isystem third_party/gcc-6.4/include/c++/6 -isystem third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6` + 宿主 `/usr/include`（`p_gcc64b.cpp`）。C++98 档保持纯 C++98 可编译，C++11/14 设施按 `CXX14_TT_CXX11/CXX14_TT_CXX14` 分层。
- **写域**：`include/cxx14/container/**`、`include/cxx14/detail/container/**`（含 `functional.hpp`；`functional_hash.hpp` 归 functional 未改；`allocator.hpp` 归 memory 未改）、`tests/{cxx14,unit,negative}/container/**`、`docs/test-contract/container-sequences.md`、`docs/test-contract/container-associative.md`、`docs/验证/1.1.10/container.md`；未改 `detail/platform/**`、其它模块写域、根文档、CMake、tools。
- **P 级定义（§7.3）**：P0 = C++14 强制可观察属性错误（标准类型成员/别名缺失、字面类型/常量求值、公开 API 可达性、SFINAE 约束失效导致越权调用被接受、标准可观察语义错误）；P1/B = 实现定义属性（标准未强制的平凡性/布局/`sizeof`）或 C++98 近似；P2 = 测试/契约/报告缺口。
- **铁面约束**：测试不按平台/编译器/标准宏分支、无 `#if` 条件编译、无 detail include（R14）；`std` 仅 `tests/cxx14/` 作 C++14 对拍 oracle（R10–R12）；每 TEST 有断言（R6）；负向恰 1 条 `NEG-EXPECT`+`NEG-LINE`（R7）；C++14 负向文件头 `NEG-STD: c++14`；`tests/unit/` 按 C++98 编译（新增单头测试纯 C++98 可编译）。

## 2. 审计：类型 / 成员 / 模板属性与 C++14 规范对照

### 2.1 方法与原始证据（全部本机真实执行）

- **静态面扫描**（`include/cxx14/container/` 17 头 + `include/cxx14/detail/container/` 14 头）：
  - **变量模板**：0 处（`template<...> ... name =` 扫描无命中）；
  - **类级 `final`**：公开容器/适配器**无** `final` 类（GCC 6.4 同）；`detail/container/hashtable_policy.hpp:153` 仅注释提及，EBO 判定走 `CXX14_DETAIL_IS_FINAL`（1.1.7 修复，空 final hasher/key_equal/allocator 可用、非空 final 仍生硬错误，未回退）；
  - **公开 `static` 数据成员**：无（`_S_*` 为静态函数成员，`static constexpr` 仅 `array::__array_traits` 内部 `_S_ref`/`_S_ptr`；无序哈希策略的 `__fast_bkt`/`__prime_list` 为 `detail` 内部 `static const` 数组，GCC 6.4 同构）；
  - **`CXX14_DETAIL_CONSTEXPR`**：`detail/platform/compiler/constexpr_spec.hpp` 在 C++14 档展开 `constexpr`；审计 `vector.hpp:__normal_iterator`、`array.hpp` 全部 constexpr 成员、`functional.hpp` 19 个函数对象 `operator()`；
  - **函数默认实参**：容器 10 处默认实参与 GCC 6.4 C++14 一致（1.1.9 已核；本轮抽查 `vector` 构造/resize、`deque` 构造、`list`/`forward_list` 构造、`priority_queue` 分配器扩展构造）；适配器分配器扩展构造默认实参为本轮 P0-4 收口点；
  - **成员类型/模板参数/偏特化**：`map`/`multimap::value_compare`（P0-1）、适配器 `container_type`/`value_compare`、`array` 的 `__array_traits` N=0 偏特化、`__normal_iterator` const 偏特化（P0-2）、`unordered_*` local iterator、`functional.hpp` 主模板与 9 个 `<void>` 特化（P0-3）。
- **GCC 6.4 直测基线**（`p_gcc64b.cpp`，GCC 6.4 头直编；`p_ours.cpp` 本库；`p_props.cpp` 宿主 std 15）：
  - 容器属性表（triv/tc/sl/lit/empty/def/copy/sizeof）：`map`/`multimap`/`set`/`multiset` `0/0/1/0/0/1/1` 48；`unordered_map`/`unordered_multimap`/`unordered_set`/`unordered_multiset` `0/0/1/0/0/1/1` 56；`queue`/`stack` `0/0/1/0/0/1/1` 80；`priority_queue` `0/0/1/0/0/1/1` 32；`vector<int>` `0/0/1/0/0/1/1` 24；`vector<bool>` `0/0/1/0/0/1/1` 40；`deque<int>` `0/0/1/0/0/1/1` 80；`forward_list<int>` `0/0/1/0/0/1/1` 8；`array<int,3>` `1/1/1/1/0/1/1` 12；`array<int,0>` `1/1/1/1/0/1/1` 1；`list<int>` `0/0/0/0/0/1/1` 24（CXX11 ABI 节点带数据 → 非标准布局）；`vector<bool>::reference` `0/0/1/0/0/1/1` 16（默认构造=1）；`vector<bool>::iterator` `0/1/1/0/0/1/1` 16（非字面）；`vector<int>::iterator` `0/1/1/1/0/1/1` 8（字面）；`map::value_compare` `0/1/1/0/0/0/1` 1（`is_constructible<VC, less<int>>`=0、`is_default_constructible`=0、拷贝=1）。
  - 函数对象/透明比较器：`less<void>`/`greater<void>`/`equal_to<void>` 等 `<void>` 特化 `is_transparent` 存在、`is_empty`=1、可调用；`less<int>` 无 `is_transparent`；`map<long, int, less<>>::find(5L)` 异构命中；`map<const char*, int, less<>>::find("ab")` 命中；`set<int, greater<>>` 查找等价性；`unordered_set<int, hash<int>, equal_to<>>::find(3L)` 命中。
  - 本库 vs GCC 6.4：仅 **3 处实现定义差异**（均已登记 B 或修复）：`list<int>` sl=1/16B vs 0/24B（B，seq #139）；`vector<bool>::iterator`/`reference` 按 GCC 6.4（B，seq #139）；`unordered_*::local_iterator` `tc=1` vs `tc=0`（B，assoc #50）；其余全表一致（含 1.1.7 final 分配器、1.1.8 对齐 256 桶、1.1.9 适配器约束）。

### 2.2 类型属性矩阵（容器/迭代器/成员类型）

| 对象 | 关键属性（本库 / GCC 6.4 / 宿主 15） | 结论 |
|---|---|---|
| `vector`/`deque`/`forward_list`/`array`/`vector<bool>`、关联/无序容器、3 适配器 | 全表 `0/0/1/0/0/1/1`（`array` `1/1/1/1/0/1/1`）；`sizeof` 与 GCC 6.4 相同（48/56/80/32/24/80/8/12/1/40） | 一致（A，#138/#48） |
| `vector<int>::iterator`/`const_iterator` | 修复前 lit=0（GCC 6.4=1）→ 修复后 lit=1、`constexpr` 构造；triv=0/tc=1/sl=1 不变 | **P0-2 修复**（seq #137） |
| `vector<bool>::iterator`/`reference` | lit=0（GCC 6.4=0，宿主 15=1）；`reference` 默认构造=1（GCC 6.4=1，宿主 15=0）；`sizeof` 16 | B（seq #139，锁 GCC 6.4） |
| `list<int>` | sl=1/16B（GCC 6.4 CXX11 ABI=0/24B，宿主 15=0/24B）；其余 `0/0/...` 一致 | B（seq #139；不改为保持节点基类复用/EBO） |
| `map`/`multimap`/`set`/`multiset` | sl=1（GCC 6.4=1，宿主 15=0） | A 锁 GCC 6.4 + B 注记 #49 |
| `unordered_*::local_iterator`/`const_local_iterator` | triv=0/tc=**1**/sl=1/sizeof=24（GCC 6.4 与宿主 `tc=0`；`sl=1/24` 同） | B（assoc #50；根因 cache 策略） |
| `map`/`multimap::value_compare` | `first_argument_type`/`second_argument_type`/`result_type` 修复前缺失（std=1，本库=0）→ 修复后齐全；`is_constructible`=0、`is_default_constructible`=0、可拷贝、tc=1/sl=1/size=1 | **P0-1 修复**（assoc #46） |

### 2.3 函数对象与透明比较器（P0-3）

- 修复前：容器公开头（`map.hpp` 等）只包含 `detail/container/functional.hpp`，其中 `less` 主模板 `template<typename _Tp = void>` 无 `<void>` 特化；`p_less.cpp`（仅 `#include <cxx14/container/map.hpp>` + `cxx14::map<int,int,cxx14::less<>>`）编译失败：g++ `error: forming reference to void`（`less<void>::operator()` 实例化）、clang++ `error: cannot form a reference to 'void'`（`functional.hpp:68:23`）；`std::map` 同形态（含 `<map>`）编译通过。
- 根因：9 个透明特化（`less<void>` + 8 个）位于 `functional/function_objects.hpp`（仅 `functional/functional.hpp`/伞头 `cxx14.hpp` 可达）；GCC 6.4 `stl_map.h:52` 直接 `#include <bits/stl_function.h>` 提供 `less<void>`。
- 修复：9 个特化迁入 `detail/container/functional.hpp`（唯一实体；`less<void>` 在 `cxx14` 层、其余 8 个在 `detail::container` 层，与主模板同层）；`function_objects.hpp` 旧定义由 functional 写域 w118b-7 删除（206→68 行），并同步 functional 契约与报告。修复后三条包含路径（仅容器聚合头 / 仅 `functional/functional.hpp` / 伞头）均可用，`p_less.cpp` 与 `p_less_std.cpp` 两编译器 rc=0，无重复定义/ODR 冲突。详见 §3 P0-3。

### 2.4 成员类型 / 模板参数 / 默认实参 / SFINAE / 友元（P0-1、P0-4）

- **`value_compare`（P0-1）**：GCC 6.4 `stl_map.h:108-140`/`stl_multimap.h` 的 `value_compare : public binary_function<value_type, value_type, bool>` 经继承提供三别名；1.1.9 只读复核发现本库 `map.hpp:125-143`、`multimap.hpp:86-104` 缺三别名（`std`/GCC 6.4 可得）；1.1.10 直接内联 3 个 `typedef`（不引入 C++17 已移除的 `binary_function` 基类，语义等价），构造面保持 `protected value_compare(const key_compare&)`、不可默认构造、可拷贝；`p_vc2.cpp`（映射 `std::map`/本库 `map`/`multimap` 对拍）修复前 `static_assert` 失败、修复后 rc=0（两编译器）。
- **适配器 `{}` 空花括号越权（P0-4，1.1.9 F2 残留）**：1.1.9 把 `enable_if<...>::type* = 0` 旁路改为类类型默认实参 `__adaptor_ctor_pass`，当时默认构造仍为公开 → C++14 下 `queue<int>(alloc, {})` 等 9 种 `{}` 值初始化形态绕过默认实参直接传参被接受（C++98 无 `{}` 值初始化实参故 1.1.9 未暴露；`is_constructible<queue<int>, alloc, pass>`=true 是预期中间态）。1.1.10 把默认构造改私有、保留公开拷贝构造、并 `friend` 三个适配器模板（`__adaptor_ctor_pass()` 仅适配器可构造默认实参），10 种 C++14 `{}` 形态（`queue(alloc,{})`×2 形参、`stack`×2、`priority_queue` 的 cmp/alloc/seq 组合×6 等）全部被拒，12 种合法形态（C++14 与 C++98）仍通过（`p_ad`/`p_ad_gcc64` 探针 + 新负向 3 条）。
- **模板参数/偏特化/SFINAE/默认实参**：抽查 `array` `__array_traits<T,N>` 主模板与 `N=0` 偏特化（空数组 `sizeof`=1、`get` 不可编译、`fill`/迭代器语义不变）；`__normal_iterator` const 偏特化（P0-2 两处构造同补 `CXX14_DETAIL_CONSTEXPR`）；`unordered_*` 的 `__hash_cached`/`__constant_iterators` traits 与 `_Local_iterator` 偏特化；`priority_queue` 分配器扩展构造（`uses_allocator` 条件构造）；适配器 SFINAE 约束（1.1.9 4 条负向仍 50→52 通过）。
- **友元/可见性**：`value_compare` 保护构造（负向 #14/#15）；`__adaptor_ctor_pass` 私有默认构造 + 3 `friend`；未发现其它公开 API 依赖友元可达性；`_Hashtable_ebo_helper` 的 `CXX14_HASHTABLE_EBO_ACCESS`（MSVC 公开/其余私有）与 GCC 6.4 对齐。
- **显式实例化/`extern`/匿名命名空间**：容器头无 `extern "C"`、`extern template`、显式实例化、变量模板、匿名命名空间；`_S_*` 内联/模板静态成员与 1.1.9 结论一致；2-TU 链接/ODR 测试（1.1.9 新增 6 TEST）仍在且通过。

### 2.5 C++14 规范清单与对照

| 规范点 | 要求 | 本库 | 证据 |
|---|---|---|---|
| [associative.map] 23.4.4.1 `value_compare` 说明 | 二元谓词；类型别名由谓词约定/`binary_function` 可得（GCC 6.4 经 `binary_function`） | 修复后有 `first_argument_type`/`second_argument_type`/`result_type`；受保护构造/不可默认构造 | P0-1；`MapAndMultimapValueCompareArgumentTypes`/`TraitsAndCall`；负向 #14/#15 |
| [associative] / [unord] 透明比较器 | `is_transparent` 存在时异构查找生效；`less<>` 等透明函数对象可用 | 仅容器头下 `less<>` 等 9 个特化可用并启用异构 `find`/`count`/`lower_bound` 等 | P0-3；`TransparentSpecializationsHaveIsTransparentAndWork`/`TransparentComparatorsEnableHeterogeneousLookupFromSingleHeader`；C++98 单头 3 TEST |
| [vector.overview] 迭代器 | 满足随机访问迭代器要求；C++14 `constexpr` 迭代器为可选/实现定义（GCC 6.4 作 `constexpr` 构造） | 修复后 `vector<int>::iterator` 字面类型且 `constexpr` 构造；`vector<bool>::iterator` 保持非字面（GCC 6.4 口径） | P0-2（seq #137）；`VectorIteratorsAreLiteralAndConstexprConstructible` |
| [vector.bool] 23.3.7 | `reference` 代理；实现定义默认构造 | 默认构造（GCC 6.4 口径）；`vector<bool>` 迭代器非字面 | B（seq #139，锁 GCC 6.4） |
| [container.requirements] 可观察类型属性 | 标准仅强制语义/接口，平凡性/布局/`sizeof` 为实现定义 | 容器/适配器全表锁 GCC 6.4；差异登记 B | §2.2、§5 |
| [container.adaptors] 23.6 约束 | 分配器扩展构造仅接受合法实参；`{}` 不得冒充 `void*`/分配器 | 9 种 `{}` 形态被拒；12 种合法形态通过 | P0-4；负向 #16 三条 |
| [func.require]/[comparison] | 函数对象可调用、透明 `is_transparent` | 主模板与 9 个 `<void>` 特化属性/调用与 GCC 6.4 一致 | `p_props`、`p_ours`、§2.3 |

## 3. P0 判定与修复

### P0-1 `map`/`multimap::value_compare` 缺三别名（A-CONTAINER-1.1.10-001）

- **判据**：C++14 [associative.map] 的 `value_compare` 为 `BinaryPredicate`；GCC 6.4 经 `binary_function` 公开三别名，`std::map` 同；1.1.9 只读复核已报告为残留（P0）。
- **修复**：`include/cxx14/container/map.hpp:138-140`、`multimap.hpp:99-101`（快照 `02d60606`）：在 `value_compare` 内加 `typedef value_type first_argument_type; typedef value_type second_argument_type; typedef bool result_type;`（各 +7 行，含注释）。不引入 `binary_function` 基类（C++17 移除），不在 `value_compare` 上暴露其它成员。
- **验证**：`p_vc2.cpp` 修复前 `static_assert(std::is_same<...first_argument_type...>)` 失败（std=1，本库=0），修复后 g++/clang++ 均 rc=0；`MapAndMultimapValueCompareArgumentTypes`/`MapAndMultimapValueCompareTraitsAndCall`（含 `EXPR` 调用与 `std` 对拍）PASS；负向 `neg_cxx14_map_value_compare_default_ctor.cpp`、`neg_cxx14_map_value_compare_ctor_protected.cpp` 锁定构造面（`NEG-EXPECT` 见 §4）；`std` 同签名交叉检查：`is_constructible<VC, less<int>>`=0、`is_default_constructible`=0、拷贝=1、`sizeof`=1、调用=布尔比较，两编译器对拍通过。

### P0-2 `vector<int>::iterator`/`const_iterator` 非字面类型（A-CONTAINER-1.1.10-002）

- **判据**：GCC 6.4 `bits/stl_iterator.h:757+` 的 `__normal_iterator` 默认/显式/转换构造带 `_GLIBCXX_CONSTEXPR`（C++11+），其 `vector<int>::iterator` 为字面类型；本库 `vector.hpp:344` 的 `__normal_iterator` 四构造无 `constexpr`，`is_literal_type`=0（`p_ref` 探针对拍 GCC 6.4=1）。
- **修复**：`include/cxx14/container/vector.hpp`（快照 `02d60606`，+19 行）：`__normal_iterator()`（362）、`explicit __normal_iterator(const _Iterator&)`（364）及 const 偏特化对应两处（513/515）加 `CXX14_DETAIL_CONSTEXPR`，并补注释（引用 GCC 6.4 `stl_iterator.h:773-778`）；转换构造保持非 constexpr（GCC 6.4 同）。
- **验证**：`p_ref.cpp`/`p_ref64.cpp` 修复后 literal=1、`constexpr vector<int>::iterator it(v.begin())` 可常量求值；`VectorIteratorsAreLiteralAndConstexprConstructible` PASS；`vector<bool>::iterator` 保持非字面（`VectorBoolIteratorAndReferenceBoundaries`）；`vector.hpp` 行数 4633→4644（+11 本轮/快照）。

### P0-3 透明 `<void>` 特化容器头不可达（A-CONTAINER-1.1.10-003）

- **判据**：C++14 [associative]/[unord] 异构查找与 GCC 6.4 `stl_map.h:52`（含 `stl_function.h`）基线；仅 `#include <cxx14/container/container.hpp>` 时 `cxx14::less<>` 应可用（P0）。
- **修复**：`include/cxx14/detail/container/functional.hpp`（386→530 行，快照 `02d60606`，+152 行）：迁入 8 个透明特化（`greater<void>` 384、`equal_to<void>` 397、`not_equal_to<void>` 410、`less_equal<void>` 423、`greater_equal<void>` 436、`logical_and<void>` 449、`logical_or<void>` 461、`logical_not<void>` 475，均 `typedef __is_transparent is_transparent` + `template<typename _Tp, typename _Up> CXX14_DETAIL_CONSTEXPR bool operator()(_Tp&&, _Up&&) const`）与 `less<void>`（492-507）；文件 `__is_transparent` 前向声明 381（不完整类型，仅查嵌套 typedef）；注释说明迁移与 1.1.10 依据。`functional/function_objects.hpp`（206→68 行）由 w118b-7 删除 58-179/186-202 旧定义并同步 functional 契约（1.1.10 §14 / #1-#4 / 负向 #16）与报告；本模块未改 functional 写域。
- **验证**：`p_less.cpp`/`p_less_std.cpp` 修复前编译失败（`forming reference to void`）→ 修复后两编译器 rc=0，`map`/`set`/`unordered_set` 用 `less<>`/`equal_to<>` 均通过；`TransparentSpecializationsHaveIsTransparentAndWork`（9 特化 `is_transparent`/空/可调用，主模板非透明）、`TransparentComparatorsEnableHeterogeneousLookupFromSingleHeader`（含 `less<>`/`greater<>`/`equal_to<>` 异构查找与 `map<long,int,less<>>::find(5L)`，避免 C++14 无 `std::less<>` 跨编译器差异）、`assoc_transparent_single_header_test.cpp`（C++98 仅 `container.hpp` 下 `less<void>`/`greater<void>`/`equal_to<void>` 与 `map`/`unordered_set` 异构 `find` 3 TEST）全 PASS；三包含路径（容器聚合头 / `functional/functional.hpp` / `cxx14.hpp`）编译无重复定义（`functional.hpp` 仍 `#include function_objects.hpp`，`function_objects.hpp` 含 `container.hpp`，含保护宏防重）；伞头 2-TU 测试未变（`container_cxx14_linkage_test.cpp` 等 6/6）。

### P0-4 适配器 `{}` 空花括号绕过约束（A-CONTAINER-1.1.10-004，1.1.9 F2 收口）

- **判据**：C++14 [container.adaptors] 23.6 分配器扩展构造约束；`queue<int>(alloc, {})`、`stack<int>(alloc, {})`、`priority_queue<int>(alloc, {})` 等 9 形态在 GCC 6.4/`std` 均被拒；本库 1.1.9 修复后仍 9/9 被接受（`p_ad` 探针：`{}` 值初始化实参对类类型默认实参 `__adaptor_ctor_pass` 绑定 → 绕过默认实参；C++98 无此语法故 1.1.9 未暴露，属 1.1.9 报告 F2 明确转 1.1.10）。
- **修复**：`include/cxx14/detail/container/adaptor_ctor_pass.hpp`（44→74 行，本轮工作树 +30）：`__adaptor_ctor_pass()` 移入 `private`，公开拷贝构造 `__adaptor_ctor_pass(const __adaptor_ctor_pass&) {}`（`{}` 值初始化不调用默认构造）；`friend class ::cxx14::queue`/`stack`/`priority_queue`（模板）以允许适配器在默认实参处构造；`queue.hpp:148/160/172`、`stack.hpp:154/166/178`、`priority_queue.hpp:168/177/188/198` 的 10 处默认实参 `__adaptor_ctor_pass __p = __adaptor_ctor_pass()` 语法不变（适配器友元可调私有默认构造）。C++98 档路径不变（该头在 C++98 亦参与约束）。
- **验证**：`f2_*`/`p_ad` 探针：12 种合法形态（queue/stack/pq 分配器/比较器/容器构造）两编译器 C++14 与 C++98 均通过；10 种 `{}` 形态（`{}` 单参、`(alloc,{})`、`(cmp,{})`、`(cmp,alloc,{})`、`({},alloc)` 等）全部被拒；新增负向 3 条锁定 `queue`/`stack`/`priority_queue` 的 `(alloc, {})`（`NEG-EXPECT`：`no matching function|no matching constructor|no instance of constructor|no constructor`）；既有 `adapters_ctor_constraints_test.cpp` 12/12（C++14 手编 12/12、C++98 unit 12/12）保持通过；`adapters_ctor_constraints_test.cpp` 未改动（1.1.9 正向仍覆盖）；`A-CONTAINER-1.1.9-001` 修复（`void* = 0` 旁路移除）未回退。

## 4. 新增测试与测试变更

| 文件 | 行数 | 断言/标记 | 覆盖 |
|---|---|---|---|
| `tests/cxx14/container/container_cxx14_type_attrs_test.cpp`（新） | 966 | 165 `static_assert`、139 `EXPECT_*`、11 标记（seq #137/#138/#139、assoc #46/#47/#48/#49/#50） | 10 TEST：`VectorIteratorsAreLiteralAndConstexprConstructible`、`VectorBoolIteratorAndReferenceBoundaries`、`MapAndMultimapValueCompareArgumentTypes`、`MapAndMultimapValueCompareTraitsAndCall`、`TransparentSpecializationsHaveIsTransparentAndWork`、`TransparentComparatorsEnableHeterogeneousLookupFromSingleHeader`、`SequenceTypeAttributesMatchGcc64Baseline`、`AssociativeAndAdaptorTypeAttributesMatchGcc64Baseline`、`UnorderedLocalIteratorTriviallyCopyableBoundary`、`ListStandardLayoutBoundaryIsImplementationDefined` |
| `tests/unit/container/assoc_transparent_single_header_test.cpp`（新，C++98） | 117 | 28 `EXPECT_*`、1 标记（assoc #47） | 3 TEST：`MapLessVoidHeterogeneousFindInCxx98`、`SetGreaterVoidAndUnorderedEqualVoidInCxx98`、`TransparentObjectsUsableInCxx98`（仅 `#include <cxx14/container/container.hpp>`） |
| `tests/negative/container/neg_cxx14_map_value_compare_default_ctor.cpp`（新） | 23 | 1 `NEG-EXPECT`+`NEG-LINE`，`NEG-STD: c++14` | `value_compare` 不可默认构造（负向 #14） |
| `tests/negative/container/neg_cxx14_map_value_compare_ctor_protected.cpp`（新） | 22 | 同上 | 构造受保护、`is_constructible` 不可（负向 #15） |
| `tests/negative/container/neg_cxx14_adapter_queue_empty_brace_pass_argument.cpp`（新） | 26 | 同上 | `queue<int>(alloc, {})` 被拒（负向 #16） |
| `tests/negative/container/neg_cxx14_adapter_stack_empty_brace_pass_argument.cpp`（新） | 24 | 同上 | `stack<int>(alloc, {})` 被拒（负向 #16） |
| `tests/negative/container/neg_cxx14_adapter_priority_queue_empty_brace_pass_argument.cpp`（新） | 25 | 同上 | `priority_queue<int>(alloc, {})` 被拒（负向 #16） |

- **计数**：`tests/cxx14/container/` 6→7 TU、32→42 TEST（新增 10）；`tests/unit/container/` 37→38 TU、417→420 TEST（新增 3）；`tests/negative/container/` 50→55 条（新增 5）；contract refs 标记 316→328 个 / 34→36 文件；A/B 接口契约行 151→159、B 边界行 15（seq 6 + assoc 9，见契约）。
- **新增负向脚本清单（`NEG-EXPECT` 摘要，全文件见 `tests/negative/container/`）**：
  - `neg_cxx14_map_value_compare_default_ctor.cpp`：`NEG-EXPECT: no matching constructor|no matching function|no viable constructor|use of deleted function|is not default constructible|no default constructor`（`std::map<int,int>::value_compare vc;` 不可默认构造）；
  - `neg_cxx14_map_value_compare_ctor_protected.cpp`：`NEG-EXPECT: protected|is protected|within this context|inaccessible|cannot access`（`std::map<int,int>::value_compare vc(less);` 构造受保护不可访问）；
  - `neg_cxx14_adapter_{queue,stack,priority_queue}_empty_brace_pass_argument.cpp`：`NEG-EXPECT: no matching function|no matching constructor|no instance of constructor|no constructor`（`queue<int>(alloc, {})` 等）；
  - 均输出 `NEG-STD: c++14`，`NEG-LINE` 指向调用行（±3 行容差），g++ 15.2 / clang++ 22.1 均 PASS。
- **严格档编译/运行**：`g++|clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include tests/cxx14/container/...`（自建 gtest 1.8.1 静态库 `.../gt/libgtest-*.a`），0 warning；C++98 单头测试按 `-std=c++98 -Wall -Wextra -Werror -pedantic-errors` 链接运行 3/3。

## 5. B 类边界登记（P1/B）与 C/D 类

- **P1 = 0**；**C/D 无新增**；1.1.7 final EBO、1.1.8 对齐/属性/TLS 边界、1.1.9 适配器约束与 `static_assert` 边界全部保持通过（负向 46+4→50 既有均 PASS）。
- **B 新增 3 项**（均实现定义属性，锁 GCC 6.4 口径/记差异，不改标准可观察语义）：
  1. **seq #139**：`vector<bool>::iterator`/`const_iterator` 非字面类型（GCC 6.4=0、宿主 15=1）；`vector<bool>::reference` 默认构造=1（GCC 6.4=1、宿主 15=0）；`list<int>` `is_standard_layout`=1/`sizeof`=16（GCC 6.4 CXX11 ABI 节点带 `_List_node<size_t>` → SL=0/24）；本库 `list` 节点基类仅两指针（16B）以保持节点基类复用/EBO 与既有 ABI，不改为匹配 GCC 布局。证据：`p_gcc64b`/`p_ref64`/`p_ref`/`p_loc`；测试 `VectorBoolIteratorAndReferenceBoundaries`、`ListStandardLayoutBoundaryIsImplementationDefined`。
  2. **assoc #49**：宿主 libstdc++ 15 `map`/`multimap`/`set`/`multiset`/`unordered_*` 的 `is_standard_layout`=0 而 GCC 6.4/本库=1 → 锁 GCC 6.4，不随宿主漂移（`p_props` vs `p_gcc64b`）。
  3. **assoc #50**：`unordered_*::local_iterator`/`const_local_iterator` 的 `is_trivially_copyable`：本库 `tc=1`（`_Hashtable_traits<true,…>` 固定 cached → `_Local_iterator_base<true>` 全默认），GCC 6.4/宿主 `tc=0`（`std::hash<int>` 走 `__cache_default=false` → `_Local_iterator_base<false>` 带用户拷贝/赋值/析构）；`is_trivially_copyable` 非 [iterator.requirements] 强制，改 cache 会牵动节点布局与既有设计（`unordered_map.hpp:51`、`unordered_multimap.hpp:56` 已注明），登记不修；测试 `UnorderedLocalIteratorTriviallyCopyableBoundary` 锁 `tc=1`/`sl=1`/默认/拷贝及桶内遍历语义。
- **跨模块/其它**：`vector<bool>::reference`/`local_iterator` 等实现定义差异不升级 A；`__adaptor_ctor_pass` 从 1.1.9 "B/公开默认构造" 收口为私有默认构造（P0-4），契约 #43 注记与 §14 已更新；未把任何 B 改写成 A。

## 6. P2 与文档交接

- **契约**：`container-sequences.md` 419→452 行（+39/−6）：§1.9 #137-#139、§14（1.1.10 补记）、§3 计数/负向说明、§0 概览（139 行 A108/B24/C7/D0、7 TU/42 TEST、vector.hpp 行数/测试数）；`container-associative.md` 354→409 行（+65/−10）：§1.6 #46-#50、§3 #14-#16、§14、§0 概览（50 行 A36/B6/C4/D4、7 TU/42 TEST、负向 55、头文件行数）；两文件 1.1.6–1.1.9 既有行零删除（`git diff` 仅新增/注记/计数）。
- **分工**：`docs/test-contract/README.md` 索引/计数由 lead 统一收口（未改）；`docs/API分析/**` 未改（由 lead 统一核对，未越界）；`functional.md`/`functional` 报告由 w118b-7 同步；`container-adaptors.md` 不存在，适配器契约并入 `container-associative.md`（本轮延续，报告注明）；`docs/验证/1.1.10/README.md` 的 container 行由 lead/索引维护（未改）。
- **未新增**：未建 `container-adaptors.md`；未改 `tests/CMakeLists.txt`（新测试按既有 `*_test.cpp` GLOB 自动注册、负向按 `neg_*.cpp` 扫描）；未改版本/根文档。

## 7. 验证命令与结果（真实执行，2026-12-24 本机 g++ 15.2.0 / clang++ 22.1.2）

| # | 命令 | 结果 |
|---|---|---|
| 1 | 严格档 C++14 编译运行 `container_cxx14_type_attrs_test.cpp`（两编译器，`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，链接自建 `libgtest*.a`） | 0 warning；g++ **10/10 PASS**、clang++ **10/10 PASS** |
| 2 | 严格档 C++14 既有 2-TU 链接/ODR（`container_cxx14_linkage_test.cpp`+`_tu2.cpp`） | g++ 6/6、clang++ 6/6 PASS |
| 3 | 严格档 C++14 其余容器 cxx14 TU（align_attr_tls 11、constexpr 5、final 6、noexcept 4） | 32/32 PASS（1.1.9 基线保持） |
| 4 | 严格档 C++98 `assoc_transparent_single_header_test.cpp` | g++ 3/3、clang++ 3/3 PASS |
| 5 | `python3 tools/run_negative_tests.py --repo . --module container --cxx g++`（及 `clang++`） | 两编译器各 **55/55 PASS**（`小结：55 项，FAIL 0 项`） |
| 6 | `python3 tools/check_contract_refs.py --repo . --module container` | 6 项 PASS（2 文件；A/B 接口契约行 159；B 边界行 15；标记 328/36 文件） |
| 7 | `python3 tools/test_purity.py --repo . --module container --gate` | `小结：16 项，FAIL 0 项` |
| 8 | `python3 tools/check_test_includes.py --repo .` | `PASS（0 条细粒度/detail include，0 个 detail 测试目录）`（1564 include/21 头） |
| 9 | `python3 tools/check_license_headers.py --repo .` | `total=1256 derived=68 self=1188 bad=0` |
| 10 | `python3 tools/layer_guard.py --repo .` | `PASS（头文件 162，违规 0，悬空 0）` |
| 11 | `python3 tools/platform_guard.py --repo .` | `小结：10 项，FAIL 0 项` |
| 12 | `cmake --build /home/wpx/桌面/tmp/cxx14-1110-build-w118b-1/build -j4`（改测试后增量） | `BUILD3_RC=0`，994 步，0 warning / 0 error；`ctest -R container` → `100% tests passed, 0 tests failed out of 59`（59/59，`CTEST5_RC=0`） |
| 13 | `git diff --check` | rc=0（无空白/冲突标记问题） |
| 14 | 探针对拍（`p_gcc64b` GCC 6.4 直编 vs `p_ours` vs `p_props` 宿主 15；`p_less`/`p_less_std`、`p_vc2`、`p_ref`/`p_ref64`、`p_loc`/`p_loc64`/`p_loc3`/`p_loc4`、`p_ad`/`p_ad_gcc64`、`f2_*`） | 见 §2/§3：修复前失配项 → 修复后 0 失配；`p_less` 修复前两编译器失败 → 修复后 rc=0；`p_vc2` 修复前 static_assert 失败 → rc=0；`p_gcc64b`/`p_props`/`p_loc*` 用于锁定 B 边界与矩阵 |
| 15 | `wc -l` / `git diff --numstat` | 契约：assoc +65/−10（409 行）、seq +39/−6（452 行）；`adaptor_ctor_pass.hpp` +30（74 行）；测试 7 新文件（966+117+23+22+26+24+25 行）；`git show --stat 02d60606` 含 map +7/multimap +7/vector +19/functional +152/function_objects 删改 |

- 说明：第 12 项 `ctest -R container` 命中 59 个容器目标 = unit 38 + cxx14 6 + regression 15（由 CMake GLOB 自动注册；与 1.1.9 相比 unit+cxx14 由 42 增至 44，即新增 `assoc_transparent_single_header_test` 与 `container_cxx14_type_attrs_test` 两个目标，其余为 1.1.9 既有目标 + regression 15 个）；本报告仅对 container 目标负责。

## 8. 跨模块风险、遗留与未执行事项

- **跨模块**：`functional` 写域（w118b-7）：`function_objects.hpp` 删除 9 旧特化、`functional.md` 1.1.10 增量/负向 #16、`docs/验证/1.1.10/functional.md`；三条包含路径已交叉验证无重定义；`functional/functional.hpp`/`functional.hpp` 伞头未改。`vector.hpp` 的 constexpr 改动影响 `iterator` 写域对 `__normal_iterator` 的复用（`iterator` 1.1.10 报告另述）；未改 `iterator/` 头（`iterator` 模块若引用 `vector.hpp` 类型属性以本轮为准）。`priority_queue` 的 `value_compare`/`container_type` 别名在 GCC 6.4 无 `value_compare` 别名（本库有，1.1.9 已有设计，未在 1.1.10 改动，报告注明为既有差异、非本轮 P0）。
- **遗留**：①`__adaptor_ctor_pass` 收口后 `is_constructible<queue<int>, alloc, pass>` 变为 false（预期；无公开 API 依赖）；②`container-adaptors.md` 仍不存在（适配器并入 assoc 半区已是既有约定）；③`docs/API分析/**`、`docs/test-contract/README.md` 索引待 lead/伞头统一收口；④B #139/#49/#50 不修（实现定义属性/布局取舍）；⑤`vector` 的可常量求值面按 GCC 6.4 `constexpr` 构造扩展，未新增 C++14 `constexpr` 成员（`vector::data()` 等 C++17 接口不在范围）；⑥1.1.10 本轮未跑三机（按计划书在打 tag 前由 lead 统一跑），未跑 GCC 4.4.7/4.8/5.4 与 MSVC/mac/AppleClang/i386 探针（1.1.10 仅本机 g++/clang++ 严格档 + CMake/Ninja ctest）；⑦未 commit/未 push/未切分支（工作树改动留给 lead 收口快照）。
- **未执行声明**：本报告所有数字均来自 2026-12-24 本机真实命令输出（`/home/wpx/桌面/tmp/cxx14-1110-w118b-1/` 探针与 `.../cxx14-1110-build-w118b-1/build` 构建目录）；未执行三机/九机、未改 `version.hpp`、未跑覆盖率采集（`coverage_report.py` 未运行，契约注明的覆盖率以 lead 统一采集为准）；未执行 MSVC/i386 专项探针对拍（1.1.10 类型属性差异仅在宿主 libstdc++ 15 与 GCC 6.4 间对拍，i386 布局差异未测）；未运行 `tools/api_guard.py` 等全量门禁（仅运行 §7 所列与本模块相关门禁）。

## 9. 结论

- **P0 = 4 全部修复**：`value_compare` 三别名（P0-1）、`vector` 迭代器字面类型（P0-2）、透明 `<void>` 特化容器头可达（P0-3）、适配器 `{}` 空花括号越权（P0-4）；每项均有修复前失败探针、修复后探针与正/负向测试锁定。
- **P1 = 0**；**P2 = 3**（测试、契约、报告）；**B 新增 3**（seq #139、assoc #49/#50）均锁 GCC 6.4 口径并注记不修理由；**C/D 不变**。
- **回归面**：1.1.6–1.1.9 既有 A/B/C/D 行零删除、负向 50 条既有全过、1.1.9 2-TU/适配器约束/1.1.8 属性/1.1.7 final 均保持；严格档、负向、契约、纯度、includes、许可、层守卫、平台守卫、CMake/Ninja ctest 全部通过。
- **结论**：container 模块 1.1.10「类型/成员/模板属性」审查通过，可并入 1.1.10 发布收口。
