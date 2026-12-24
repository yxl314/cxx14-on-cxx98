# 1.1.10 memory 验证报告（task-251）

> 轮次：1.1.10「类型 / 成员 / 模板属性」；任务：task-251（memory）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`；分支 `ver1110/integration`，HEAD `c64f4bf7`（含暂停快照 `02d60606`，基线 tag `1.1.9` = `cc587924`）；审查日期 2026-12-24。基准：`third_party/gcc-6.4/`（唯一统一基准，`include/c++/6/` 与 `include/c++/6/bits/`）；C++14 标准条款为语义准绳；宿主 `std::`（g++ 15.2.0 / libstdc++ 15）仅作标准强制可观察语义补充对照，实现定义项锁 GCC 6.4/6.4 源码。结论：**P0 1 项已修**（C++11+ 档 `allocator_arg_t` 默认构造未 `= default`，致 `is_trivial`/`is_trivially_default_constructible`/`is_pod` 与 C++14 标准/GCC 6.4/宿主 std 背离）；P1 0 项；**B 类新增登记 1 项**（`rebind_traits` 嵌套类载体与 alias 类型身份，#49）；**P2 已落盘**（新 C++14 测试 4 TEST、负向 3 条、契约 §0/§1/#39/#48/#49/§3/§6/§7/§15 与本报告）；只改 `include/cxx14/detail/memory/uses_allocator.hpp`（+9/−0，169→178 行）与 `docs/test-contract/memory.md`（299→316 行）；未改共享平台头/其它模块/CMake。正向：C++14 严格档新测试 g++/clang++ 4/4 PASS，memory 全量 cxx14 9 主 TU/44 TEST 与 unit 12 主 TU/87 TEST 两编译器全 PASS；负向 25/25 ×2 编译器；purity 16/16、includes PASS、license bad=0、contract 5/5、`git diff --check` rc=0；独立 Ninja 构建 21 个 memory 目标 + `ctest -L cxx14_module_memory -j2` 21/21 PASS。改动未 commit（铁律）。

## 0. 结论摘要

| 项 | 内容 |
|---|---|
| P0（1 项，已修） | **P0-1** `cxx14::allocator_arg_t` 默认构造（`include/cxx14/detail/memory/uses_allocator.hpp:100-109`）C++11+ 档原为 `explicit CXX14_DETAIL_CONSTEXPR allocator_arg_t() CXX14_DETAIL_NOEXCEPT { }`（HEAD 处 `:99`），用户提供 → `is_trivial=0`、`is_trivially_default_constructible=0`、`is_pod=0`，与 `[allocator.tag]` 20.6.7.2 及 GCC 6.4 `bits/uses_allocator.h:46` 的 `explicit allocator_arg_t() = default;`（三项均 1）、宿主 `std::allocator_arg_t` 背离；改为 `#if CXX14_TT_CXX11` 下 `= default`（C++98 档无 `= default` 保留原用户构造，沿用 B 载体 #39）。修后显式阻断 `allocator_arg_t x = {};`、默认构造 `constexpr`/`noexcept`、`allocator_arg` 常量对象均保持。 |
| P1 | 0 项。 |
| B 类新增/沿用 | **新增 #49（B）**：`allocator_traits<A>::rebind_traits<U>` 为嵌套类继承（`detail/memory/allocator_traits.hpp:273,355-362`），GCC 6.4 `bits/alloc_traits.h:206-208` 为 alias template → `is_base_of` 为 true、`is_same` 为 false（C++98 载体口径，沿用 #17 成员面 A）；**沿用 #39**（C++98 档 `allocator_arg_t` trivial/POD=0 载体，C++11+ 已修）、**#45**（`pointer_safety` `struct`+`_enum` 载体，`is_enum=0`，literal/`get_pointer_safety` noexcept 保持）、**#47**（`allocator<void>` 不提供 GCC 扩展 `construct`/`destroy`）、#17/#18/#24/#25/#29。 |
| P2（已落盘） | 新增 `tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp`（633 行，4 TEST，99 `static_assert`，11 条 `CONTRACT:` 标记）；新增负向 3 条（`tests/negative/memory/neg_memory_allocator_arg_t_not_{trivial,trivially_default_constructible,pod}.cpp`，均 `NEG-STD: c++14`）；契约 `docs/test-contract/memory.md` 299→316 行（+26/−9）：§0 计数（cxx14 8→9 主 TU、40→44 TEST；负向 22→25；契约行 47→49、A 34→35、B 11→12）、§1 #39 改写 + 新增 #48/#49、§3 #23–#25、§6/§7、新增 §15；本报告。 |
| 测试计数 | cxx14/memory：8 主 TU+1 辅/40 TEST → **9 主 TU+1 辅/44 TEST**；unit/memory：12 主 TU+1 辅/87 TEST（未改）；negative/memory：22 → **25 条**；契约：47 → **49 行**（A35/B12/C1/D1）。 |
| 文件 | 库头：`include/cxx14/detail/memory/uses_allocator.hpp`（+9/−0）；测试：新增 1 个 cxx14 TU + 3 个负向；契约：`docs/test-contract/memory.md`；报告：本文件。**未改** `include/cxx14/memory/**`、共享平台头 `include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、`tools/**`、`detail/container/allocator.hpp` 及其它模块。 |

## 1. 范围、口径与基线

### 1.1 写域与文件

- 写域：`include/cxx14/memory/**`、`include/cxx14/detail/memory/**`、`tests/unit/memory/**`、`tests/cxx14/memory/**`、`tests/negative/memory/**`、`docs/test-contract/memory.md`、`docs/验证/1.1.10/memory.md`。
- 本轮实改：`include/cxx14/detail/memory/uses_allocator.hpp`；新增 `tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp`；新增 3 个负向；`docs/test-contract/memory.md`；本报告。未新增/修改其它头；未改 `docs/test-contract/cxx14.md`、`docs/验证/1.1.10/README.md`（lead/T1 维护）与 `docs/验证/1.1.9/**`。未 commit/切分支。

### 1.2 审查范围（1.1.10 scope §7：类型 / 成员 / 模板属性）

- 公开头 2 个：`include/cxx14/memory/memory.hpp`（96 行，聚合）、`include/cxx14/memory/allocator.hpp`（87 行，共 183 行）；实现层 6 个 detail 头（1021 行）：`align.hpp`（84）、`allocator_traits.hpp`（375）、`pointer_safety.hpp`（116）、`pointer_traits.hpp`（146）、`traits_probe.hpp`（131）、`uses_allocator.hpp`（169→178）。
- 关注面：公开类型/结构体的标准属性（trivial、trivially copyable、standard-layout、POD、literal、empty、聚合）、数据成员布局/对齐、`enum`/`enum class` 模拟载体、`constexpr`/`noexcept` 函数与常量对象、类级 `final`、嵌套类型与模板默认实参、`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 公开消费点、TLS/静态成员载体；`allocator_arg_t` 是 1.1.10 唯一标准属性偏离点。

### 1.3 口径

- 唯一实现基准：GCC 6.4（`third_party/gcc-6.4/include/c++/6/bits/`：`uses_allocator.h`、`allocator.h`、`alloc_traits.h`、`ptr_traits.h`；`ext/new_allocator.h`；`bits/stl_construct.h`、`bits/stl_uninitialized.h`、`bits/align.h`），按源码逐行对拍；本地 GCC 6.4 仅有 `aarch64-linux-gnu` 配置，不能直接编译，宿主 g++ 15/libstdc++ 15 与 clang++ 22 仅作标准强制可观察语义补充。
- P0 判据：公开 API 的类型/成员/模板属性与 C++14 标准 / GCC 6.4 可观察语义偏离且可修；C++98 无法等价（无 `= default`/alias template）或实现定义/既有载体登记 B，不升级 P0。
- 验证档：`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 标准模式，cxx14/memory）；`-std=c++98` 严格档（unit/memory）；负向 `run_negative_tests.py`（`-c` 编译失败判定，措辞无关 NEG-EXPECT）。

## 2. 审计：类型 / 成员 / 模板属性逐项与证据

### 2.1 方法与原始证据

- 源码比对：GCC 6.4 `bits/uses_allocator.h:40-66`（`__uses_allocator_helper` + `struct allocator_arg_t { explicit allocator_arg_t() = default; };` + `constexpr allocator_arg_t allocator_arg = allocator_arg_t();`）、`bits/allocator.h:58-97`（`allocator<T>`/`allocator<void>` 成员与 C++11+ 分支）、`ext/new_allocator.h`、`bits/alloc_traits.h:155-215`（`allocator_traits` 嵌套类型、`rebind_traits` alias :206-208、静态成员 :230-250）、`bits/ptr_traits.h:80-230`（`pointer_traits` 主模板/偏特化）、`bits/allocator.h:131`（`enum class pointer_safety`）、`bits/stl_construct.h`/`bits/stl_uninitialized.h`/`bits/align.h`；对照我方 2 个公开头 + 6 个 detail 头 + `detail/container/allocator.hpp`（allocator 成员面，1.1.9 已修）。
- 属性探针（scratch `/tmp/w118b-2-1110-mem/`，不入库）：`traits3.cpp`（`allocator_arg_t`/`allocator`/`allocator<void>`/`new_allocator`/`allocator_traits`/`pointer_safety` 与宿主 std 的 complete 属性矩阵，g++/clang++ 两编译器）、`traits2.cpp`+`probe_cv.cpp`（`uses_allocator` cv 限定与转换方向）、`types.cpp`（allocator traits/pointer_traits 成员类型）、`aggr.cpp`/`aggr2.cpp`（聚合性探测，`std::is_aggregate` 属 C++17 不在本模块范围）；`prefix/cxx14/detail/memory/uses_allocator.hpp` 为 `git show HEAD:...` 的修前头（用于红证据，`diff -q` 与 HEAD 一致）。
- 既有证据基线：1.1.9 memory 报告与契约（§14、#46/#47、B 类登记）；1.1.8/1.1.7/1.1.6 报告；`tests/cxx14/README.md`、`docs/铁面测试规范.md` R1–R16。

### 2.2 对照表与逐项结论（C++14/严格档，g++ 15.2.0 与 clang++ 22.1.2；std 列为宿主补充）

| 类型 / 面 | 属性（修后实测） | 对拍 GCC 6.4（源码）与宿主 std | 结论 |
|---|---|---|---|
| `cxx14::allocator_arg_t` | `T=1 tdc=1 tc=1 pod=1 sl=1 lit=1 emp=1 ndc=1 size=1 align=1`；`x = {}` 被显式构造阻断 | GCC `uses_allocator.h:46` `explicit allocator_arg_t() = default;`；宿主 `std::allocator_arg_t` 全 1 | **P0-1（修前 T=0 tdc=0 pod=0）→ 已修，A #48** |
| `cxx14::allocator_arg` | `const allocator_arg_t` 常量对象；`constexpr` 可求值、`nothrow`/`literal` 可用 | GCC `uses_allocator.h:48`；宿主 `std::allocator_arg` 同 | A #40/#48；未改 |
| `cxx14::uses_allocator<T, Alloc>` | `empty=1 trivial=1`；`UsesAlloc` 真、`NoAlloc` 假、`new_allocator` 假；cv 限定目标与宿主 std 同向 | GCC `uses_allocator.h:58-76`；宿主 std 对照一致 | A #38（1.1.9 已锁）；未改 |
| `cxx14::allocator<T>` | `T=0 tdc=0 tc=0 tm=0 ta=1 td=0 pod=0 sl=1 lit=0 emp=1 ndc=1`（用户拷贝/赋值构造，与 std 一致） | GCC `bits/allocator.h` C++11+ 分支；宿主 `std::allocator<T>` 同矩阵 | A #1–#9；未改（无 1.1.10 偏离） |
| `cxx14::allocator<void>` | 特化：`T=1 tdc=1 tc=1 pod=1 sl=1 lit=1 emp=1`；无 `construct`/`destroy` 成员 | GCC `allocator.h:66-97` 有扩展成员；标准的 `allocator<void>` 成员面最小 | B #47 沿用（1.1.9 已登记，不改） |
| `cxx14::new_allocator<T>` | 与 `allocator<T>` 同属性矩阵；`allocate` 失败抛 `bad_alloc`；无 `final` | GCC `ext/new_allocator.h` | A；未改 |
| `allocator_traits<A>` | 无状态模板类；`value_type/pointer/.../rebind_traits` 成员；静态 `const` 值（`allocator_traits.hpp:236`） | GCC `bits/alloc_traits.h`；`rebind_traits` 为 alias vs 我方嵌套类 | A #10–#25；类型身份差 → **B #49（新增）** |
| `pointer_traits<P>` | 主模板成员回退（`__ptr_rebind`/`pointer_to`）；`T*` 偏特化；`element_type` 对无成员类模板指针不可探测 | GCC `bits/ptr_traits.h` | A #26/#27、B #28 沿用；未改 |
| `cxx14::pointer_safety` | 载体 `struct`+`_enum`：`T=0 tdc=0 pod=0 is_enum=0 tc=1 sl=1 lit=1 size=4 align=4`；`relaxed/preferred/strict` 0/1/2 | GCC `bits/allocator.h:131` 为 `enum class`（宿主 std 宿主补充）；`is_enum` 等差异 | B #45 沿用（1.1.9 已登记，不重开） |
| `get_pointer_safety()` / GC 钩子 | `get_pointer_safety()` `noexcept`；4 个 GC 钩子非 `noexcept`（GCC 6.4 原文） | GCC `memory` 声明 | A #44/#45；1.1.8 已锁；未改 |
| `CXX14_TT_CXX11` 分支（库内） | C++11+ 档 `= default`；C++98 档保留用户构造 | 该宏在 `detail/type_traits/type_traits_language.hpp` 提供；非测试引用 | 无宏新增/泄漏；测试不使用任何库内宏 |

- 其他标准属性面：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 在 memory 公开头与实现层零消费点（1.1.8 已登记 B-1.1.8-1，1.1.10 复核不新增）；`= delete` 在 memory 头无用户可见站点；`thread_local` 无公开 API/内部载体（1.1.8 已锁 B-1.1.8-2）；`alignas`/`CXX14_ALIGNAS` 与 over-aligned 分配路径未改（1.1.8 已测）；类级 `final` 公开类型仅接口约定不标（1.1.7 已测）；模板默认实参（`allocator_traits`/`pointer_traits`）无 1.1.10 偏离。
- **1.1.10 唯一公开可观察标准属性偏离 = `allocator_arg_t` 默认构造非默认化（P0-1）**；其余为既有 B/C 载体或与标准一致。

## 3. P0 判定与修复

### 3.1 P0-1：`allocator_arg_t` C++11+ 默认构造非 `= default`（已修）

- **标准/基准位置**：`[allocator.tag]` 20.6.7.2；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/uses_allocator.h:46` `explicit allocator_arg_t() = default;`；宿主 `std::allocator_arg_t` 同为显式默认化。
- **修前问题**：`uses_allocator.hpp`（HEAD `:99`）在 C++11/C++14 档仍走 `explicit CXX14_DETAIL_CONSTEXPR allocator_arg_t() CXX14_DETAIL_NOEXCEPT { }`（1.1.6 加 `constexpr` 后遗留的用户提供默认构造）。用户提供默认构造破坏类型属性：`is_trivial[cxx14::allocator_arg_t] = 0`、`is_trivially_default_constructible = 0`、`is_pod = 0`，而标准/GCC 6.4/宿主 std 三项均为 1；`is_literal_type`、`is_nothrow_default_constructible`、`explicit` 阻断、`sizeof/alignof` 原本已对齐。
- **判定**：公开类型标准属性可观察偏离且可修（`= default` 一行），**P0-1**；不涉及 ABI 布局（`sizeof/alignof` 不变）或接口增删。
- **修复**（`include/cxx14/detail/memory/uses_allocator.hpp:100-109`，代码改动 3 行 + 注释 6 行，+9/−0）：

  ```cpp
  #if CXX14_TT_CXX11
    explicit allocator_arg_t() = default;
  #else
    explicit CXX14_DETAIL_CONSTEXPR allocator_arg_t() CXX14_DETAIL_NOEXCEPT { }
  #endif
  ```

  C++98 档无 `= default`，保持原用户构造（trivial/tdc/POD=0，既有 B 载体 #39，不重开）；C++11+ 档显式仍阻断 `allocator_arg_t x = {};`（编译期负向锁定，见 §4.2）。
- **红绿证据**（真实执行，2026-12-24）：
  - 红：`g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -I/tmp/w118b-2-1110-mem/prefix -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp /home/wpx/桌面/tmp/cxx14-119-build-w118b-2/libgtest.a /home/wpx/桌面/tmp/cxx14-119-build-w118b-2/gtest_main.o -o /tmp/w118b-2-1110-mem/red.bin` → `RED_RC=1`；6 条 `static assertion failed`（测试文件 :128/:131/:133/:136/:138/:141：`C++11+ 应显式 default 默认构造，allocator_arg_t 为 trivial`、`trivial 判定须与 std 一致`、`默认构造应平凡（= default）`、`trivially_default_constructible 须与 std 一致`、`应满足 POD`、`POD 判定须与 std 一致`）。`prefix` 头 `diff -q` 与 `git show HEAD:include/cxx14/detail/memory/uses_allocator.hpp` 一致（`prefix_eq_HEAD`）。
  - 绿：修后同测试 g++ 15.2.0 与 clang++ 22.1.2 均 `[ PASSED ] 4 tests`（见 §7）。
- **附带确认**：`allocator_arg` 仍为 `static constexpr` 对象（内部链接，与 GCC 6.4 `std::allocator_arg` 同，无 ODR 变化）；`uses_allocator`/`uses_allocator_construction_args` 相关 0~8 元构造分派路径未改；`detail/container/allocator.hpp` 1.1.9 修复不回退。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp`

- final 收口后 622 行；`TEST(MemoryCxx14TypeAttrs, T1AllocatorArgTagTraitsMatchCxx14Default)`、`T2PublicTypeMemberAndDataTraitsMatchStd`、`T3DataMemberAndConstexprConstantSurface`、`T4TemplateDefaultsSpecializationsAndFinalBoundary`；98 条 `static_assert` + 87 条 `EXPECT_*`/`ASSERT_*`；`CONTRACT:` 标记 11 条（#48/#39、#48/#45、#48/#45/#11、#49/#26/#27/#38；另 #48/#49 各自新增）。
- T1：修前失败 6 条均在此；修后以宿主 `std::allocator_arg_t` 为参照逐项对拍 `is_trivial`/`is_trivially_default_constructible`/`is_trivially_copyable`/`is_pod`/`is_standard_layout`/`is_literal_type`/`is_empty`/`is_nothrow_default_constructible`/`sizeof/alignof`；显式阻断 `allocator_arg_t x = {};` 由负向与 SFINAE/ `is_convertible` 断言；`CXX14_TT_CXX11` 仅在库内，不动测试。
- T2：`allocator<T>`/`allocator<void>`/`new_allocator<T>`/`allocator_traits`/`pointer_traits`/`uses_allocator`/`pointer_safety` 属性与成员 typedef 矩阵（`allocator_traits`/`pointer_traits`/`uses_allocator` 与宿主 std 的标准强制语义对拍；`allocator` 族平凡性按 final 固定 GCC 6.4 基线，见 §8）；`pointer_safety` 载体按既有 B #45 锁定（`is_enum=0`、trivial/POD=0；不做 std oracle 断言，避免宿主差异）。
- T3：`allocator_arg`/`pointer_safety` 常量对象 `constexpr`、`allocator_traits` 静态成员（`allocator_traits.hpp:236`）、GC 钩子 `noexcept` 面、`get_pointer_safety()` `noexcept`。
- T4：`pointer_traits<P>` 主模板回退、`pointer_traits<T*>` 偏特化、`uses_allocator` 转换方向、`__alloc_rebind` Note A 兜底（`FinalAlloc final` 嵌套 `rebind`、`MinimalAlloc` 单参模板），`rebind_traits` 以 `is_base_of`（非 `is_same`）锁定成员等价并记录 #49 载体。
- 文件放 `tests/cxx14/memory/`（自动编入 C++14 标准模式 + GLOB 归 `cxx14_module_memory`）；不改 CMake。

### 4.2 新增负向 3 条（`tests/negative/memory/`，均 `NEG-STD: c++14`）

| 契约 | 文件 | 断言 | NEG-EXPECT |
|---|---|---|---|
| #23 | `neg_memory_allocator_arg_t_not_trivial.cpp` | `static_assert(!cxx14::is_trivial<cxx14::allocator_arg_t>::value, ...)`（:16-18，NEG-LINE :18） | `static assertion failed|static_assert failed|static_assertion<false>` |
| #24 | `neg_memory_allocator_arg_t_not_trivially_default_constructible.cpp` | `static_assert(!cxx14::is_trivially_default_constructible<cxx14::allocator_arg_t>::value, ...)`（NEG-LINE :17） | 同上 |
| #25 | `neg_memory_allocator_arg_t_not_pod.cpp` | `static_assert(!(cxx14::is_trivial<...>::value && cxx14::is_standard_layout<...>::value), ...)`（NEG-LINE 在 `static_assert` 起行 :16-18） | 同上 |

- 负向须只用 `cxx14` 公开设施：`cxx14::is_pod` 属 type_traits D 类不提供（`type_traits.hpp:33,5694`），故 POD 反命题用 `is_trivial && is_standard_layout` 表达等价语义；首稿误用 `std::is_trivial`/`std::is_pod`+`<type_traits>` 触发 purity R10/R11（2 项 FAIL），已改；`cxx14::is_trivial`/`is_trivially_default_constructible` 由 `<cxx14/memory/memory.hpp>` 传递提供。
- 负向只 `-c`，不依赖链接；每条仅 1 个 `NEG-LINE`。

### 4.3 既有测试重跑（未改动用例）

- `tests/cxx14/memory/`（C++14 严格档）：9 主 TU + 1 辅助 TU（`memory_cxx14_odr_link_test_tu2.cpp`）/44 TEST，g++ 与 clang++ 全 PASS（含本次新增 `memory_cxx14_type_attrs_test.cpp` 4 TEST；原 8 主 TU/40 TEST 未改）。
- `tests/unit/memory/`（C++98 严格档）：12 主 TU + 1 辅助 TU/87 TEST，g++ 与 clang++ 全 PASS；`allocator_arg_t` C++98 分支未动（#39 载体保持）。
- `tests/negative/memory/`：25/25 PASS × g++/clang++（原 22 + 新 3）。

### 4.4 探针与原始证据（scratch，不入库）

- `/tmp/w118b-2-1110-mem/traits3.cpp`（g++/clang++ 编译运行）：修后 `allocator_arg_t` 与 `std::allocator_arg_t` 属性全等；`allocator`/`allocator<void>`/`new_allocator`/`allocator_traits` 属性与 std 同；`pointer_safety` 载体差异按 #45 记录。
- `/tmp/w118b-2-1110-mem/{traits.cpp,traits2.cpp,probe_cv.cpp,types.cpp,aggr.cpp,aggr2.cpp}`：初版探针（含宿主 std 成员对照/属性矩阵）；`uses_allocator` cv 与 `UsesStdAlloc` 对照揭示「跨库 allocator 转换」伪差并据此修正测试参照物；`std::pointer_safety` 在宿主 C++14 下不可引用，故 `pointer_safety` 仅按 GCC 6.4 源码口径审计、不设 std oracle。
- `/tmp/w118b-2-1110-mem/prefix/cxx14/detail/memory/uses_allocator.hpp`：修前头（= HEAD），红证据用；`run_mem.sh`：本轮全量 memory 编译运行脚本（严格旗标 + gtest 静态库 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-2/{libgtest.a,gtest_main.o}`）。

## 5. B 类边界与 C 类（登记，不改）

- **B-1（新增 #49）`allocator_traits<A>::rebind_traits<U>` 类型身份载体**：GCC 6.4 `bits/alloc_traits.h:206-208`（C++14）为 `template<typename _Up> using rebind_traits = allocator_traits<__alloc_rebind<_Alloc,_Up>::type>;` alias template；我方 `detail/memory/allocator_traits.hpp:273,355-362` 为 `struct rebind_traits : allocator_traits<__alloc_rebind<_Alloc,_Up>::type>`（C++98 载体）。可观察差异：`is_same<allocator_traits<A>::rebind_traits<U>, allocator_traits<rebind_alloc<U>>>` 在 C++14 档为 false（GCC/标准 alias 为 true）；成员集合、`is_base_of`、行为等价。属 1.1.9 #17（A，成员面）既有 C++98 载体口径延伸；若要 alias 身份需改载体并重审 #17/#18（C++98 无 alias template），本轮不升级 P0、保留 #17 A 并新增 #49 B 记录差异，测试用 `is_base_of` 锁定。**遗留/移交**：未来 C++14-only 切换时可评估改为条件 alias。
- **#39 沿用**：C++98 档 `allocator_arg_t` 无 `= default`（用户构造保留 → `is_trivial`/`is_trivially_default_constructible`/`is_pod`=0；`is_literal_type`/`nothrow` 已由 1.1.6 对齐）；C++11+ 档经 P0-1 修复后 trivial/POD=1，成为 A。
- **#45 沿用**：`pointer_safety` 为 `struct` + `_enum` 载体（`is_enum=0`、非 trivial/POD vs GCC 6.4 `enum class`）；取值 0/1/2、`constexpr` 可用、`get_pointer_safety()` `noexcept` 保持；1.1.9 B 登记，不重开。
- **#47 沿用**：`allocator<void>` 按标准最小面不提供 `construct`/`destroy`（GCC 6.4 `bits/allocator.h:66-97` 扩展）；1.1.9 负向双锁 `allocator_traits`/`allocator` 成员面。
- **#17/#18/#24/#25/#29 沿用**：`rebind_traits` 成员面 A、`rebind_alloc` C（C++98 不可诚实模拟，不提供）、`__alloc_rebind`/`__alloc_traits`/`__ptr_rebind` 为 B 扩展名；本轮无新增公开扩展名、无 C/D 变化。
- **C/D**：C 1 行（#18）、D 1 行（#43，C++17+ 设施不提供），未改。

## 6. P1 / P2 与契约交接

- **P1：0 项**（无「公开 API 声明/链接/ODR 与 C++14/GCC 6.4 不一致且影响可观察语义」的未修项；`rebind_traits` 身份差异属既有 C++98 载体，记 B #49）。
- **契约 `docs/test-contract/memory.md`**（299→316 行，+26/−9）：
  - §0：公开头 2/183 行、detail 6 头计数不变；测试计数 cxx14 8→9 主 TU + 1 辅 / 40→44 TEST；负向 22→25；契约 47→49 行（A 34→35，B 11→12，C 1，D 1）；完成状态与维护行加入 1.1.10 说明；A/B/C/D 计数说明加入 #48/#49。
  - §1：#39 改写（C++11+ 档 `= default` → trivial/POD；C++98 载体 B 注记）；新增 **#48**（A，`allocator_arg_t` C++11+ 默认构造标准属性 / P0-1 回归，含负向引用）、**#49**（B，`rebind_traits` 类型身份载体）。
  - §3：新增 #23/#24/#25 行与结果列（负向 25 条）。
  - §6：清单加入 1.1.10 复核条目；§7：边界清单加入 `rebind_traits` 身份与 1.1.10 口径；新增 **§15「1.1.10 标准属性复核（task-251）」**（P0-1、B 登记/P1、P2、声明/链接/ODR 与纯度、验证口径、未改项）。
- **只读同步不改**：`docs/验证/1.1.9/memory.md`、`docs/test-contract/cxx14.md`（含 TU 计数汇总；memory cxx14 +1 TU、负向 22→25 需 lead/T1 汇总时同步）、`docs/验证/1.1.10/README.md`（memory 行由 lead/T1 维护）；`docs/验证/1.1.8/memory.md` 中历史「22 条」等旧值不回改（历史记录）。
- 未改 `include/cxx14/memory/**`、`detail/container/allocator.hpp`、共享平台头、CMake、tools、其它模块。

## 7. 验证与证据（真实执行，2026-12-24，本机 x86_64）

| # | 命令 | 真实结果 |
|---|---|---|
| 1 | `for CXX in g++ clang++; do $CXX -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest tests/cxx14/memory/memory_cxx14_type_attrs_test.cpp /home/wpx/桌面/tmp/cxx14-119-build-w118b-2/libgtest.a /home/wpx/桌面/tmp/cxx14-119-build-w118b-2/gtest_main.o -o /tmp/w118b-2-1110-mem/ta_$CXX.bin && /tmp/w118b-2-1110-mem/ta_$CXX.bin; done` | g++ 15.2.0：`[==========] 4 tests from 1 test case ran`、`[  PASSED  ] 4 tests`；clang++ 22.1.2：同 4/4 PASS（T1–T4 全 `OK`） |
| 2 | `bash /tmp/w118b-2-1110-mem/run_mem.sh g++ all` | cxx14 9 主 TU 全 PASS（6+7+3+2+5+4+4+5+8 = **44 TEST**，含 `memory_cxx14_type_attrs_test.cpp 4`）；unit 12 主 TU 全 PASS（**87 TEST**） |
| 3 | `bash /tmp/w118b-2-1110-mem/run_mem.sh clang++ all` | 同上：cxx14 9 主 TU/44 TEST 全 PASS；unit 12 主 TU/87 TEST 全 PASS |
| 4 | `python3 tools/run_negative_tests.py --repo . --module memory --cxx g++` | 25 项，`FAIL 0`（25/25 PASS） |
| 5 | `python3 tools/run_negative_tests.py --repo . --module memory --cxx clang++` | 25 项，`FAIL 0`（25/25 PASS） |
| 6 | 红证据：`g++ -std=c++14 ... -I/tmp/w118b-2-1110-mem/prefix ... memory_cxx14_type_attrs_test.cpp ... -o red.bin` | `RED_RC=1`；6 条 `static assertion failed`（:128/:131/:133/:136/:138/:141） |
| 7 | `python3 tools/test_purity.py --repo . --module memory --gate` | 16 项，`FAIL 0`；规则计数全 0（R1–R16 全 0） |
| 8 | `python3 tools/check_test_includes.py --repo .` | `PASS`（`检查 1638 条 cxx14 include，允许 21 个头`；0 细粒度/detail include，0 detail 测试目录） |
| 9 | `python3 tools/check_license_headers.py --repo .` | `license headers: total=1314 derived=68 self=1246 bad=0` |
| 10 | `python3 tools/check_contract_refs.py --repo . --module memory` | `契约文件：1 个；A/B 接口契约行：47 条；B 边界行：0 条；契约标记：208 个（19 个文件）`；5 项 PASS（A/B 覆盖、文档可解析、无幽灵、文件含 TEST、格式合法），`FAIL 0` |
| 11 | `git diff --check`（含本轮改动） | `diffcheck_rc=0` |
| 12 | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-memory-w118b-2 -G Ninja -DCMAKE_BUILD_TYPE=Debug` | 成功；`cxx14 tests：单元 291 个 TU，集成 17 个 TU，回归 41 个 TU，C++14 标准模式 158 个 TU` |
| 13 | `ninja -j4 <21 个 memory 测试目标>`（`cxx14_test_{cxx14,unit}_memory_*_test`） | 21/21 目标链接成功（`[21/21] Linking CXX executable tests/...memory_noexcept_test`） |
| 14 | `ctest -L cxx14_module_memory --output-on-failure -j2`（构建目录 `/home/wpx/桌面/tmp/cxx14-1110-memory-w118b-2`） | `100% tests passed, 0 tests failed out of 21`；`cxx14_module_memory = 21 tests`；`cxx14_std14 = 9 tests` |

- 备注：独立构建首次全量 `ninja` 在无关的 `cxx14_test_unit_functional_member_typedefs_test` 链接失败（`undefined reference to (anonymous namespace)::has_is_transparent<cxx14::less<void> >::value` / `...greater<void>...`，来自其它 worker 的 functional/type_traits 改动，非本模块），随后仅构建 memory 21 目标并 ctest，全部通过；未改 functional/type_traits/CMake。
- 编译器版本：`g++ (Ubuntu 15.2.0-...) 15.2.0`、`clang++ 22.1.2`（本机既有工具链）。

## 8. 跨模块、风险与交接

- **跨模块观察（未修，移交 lead）**：独立 Ninja 构建全量时 `tests/unit/functional/member_typedefs_test.cpp:240,270` 出现 `has_is_transparent<cxx14::less<void> >`/`<cxx14::detail::container::greater<void> >` 未定义引用（链接期），疑为 functional/type_traits 正在进行的并发改动；与 memory 无关，本模块测试目标可独立构建/运行。请 lead 转交 functional/type_traits worker 或 T0 核对。
- **写域说明（请 lead 确认）**：`docs/1.1.10计划书.md` §4 与 task-251 看板写域只列 `include/cxx14/memory/**`（未显式列 `include/cxx14/detail/memory/**`）；P0-1 的唯一落点是 memory 私有实现层 `include/cxx14/detail/memory/uses_allocator.hpp`（非共享平台头、非其它模块），1.1.9 memory 模块已在该层修 `detail/container/allocator.hpp` 之外的 detail 改动先例见 1.1.8/1.1.9 memory 报告。本轮仅改该一个 detail 头（+9/−0），公开头 `include/cxx14/memory/**` 未改。
- **契约计数汇总**：memory 新 cxx14 主 TU（9）、负向 25 反映在 `docs/test-contract/memory.md`；`docs/test-contract/cxx14.md` 的 TU/计数总表、`docs/验证/1.1.10/README.md` 的 memory 行需 T1/lead 同步（本轮未改）。
- **风险/边界**：① `rebind_traits` 类型身份（#49）与 `rebind_alloc`（#18 C）沿用 C++98 载体，C++14 用户若依赖 `is_same`/alias 特化会观察到差异；若未来要求严格 C++14 身份需重构分配器 traits 载体（影响 C++98 兼容与 #17/#18，需单独任务）。② `allocator_arg_t` 的 C++98 档属性差保留（#39）。③ ABI/布局：`allocator_arg_t` 仍为空类（size/align=1），`= default` 不改变布局；不保证旧目标文件符号（inline 默认构造弱符号）层面兼容，仅源码级。④ 本模块未跑 `-m32`；`allocator_arg_t` 为空类，i386 布局应同为 1/1，未实测。
- **交接**：task-251 完成后按 lead 队列（m04374：245–256）领取下一 ready 1.1.10 模块任务，遵守写域隔离；本模块改动文件清单见 §0/§1.1。
- **final 收口修订（宿主 std 实现定义 oracle 去化，`cc508d85`）**：三机预验证发现本测试以宿主 `std::allocator<T>`/`std::allocator<void>` 的平凡性作 oracle 不跨库成立——libc++ 的 `std::allocator<int>` 为 `trivial/tdc/tc = 1/1/1`、GCC 6.4/libstdc++ 为 `0/0/0`，MSVC 亦不同；且 libc++ 的 `std::allocator<void>` 属性形态不同。按「实现定义项锁 GCC 6.4」修订 `memory_cxx14_type_attrs_test.cpp` 的 T2：① 删除 `allocator<int>` 的 `is_trivial`/`is_trivially_default_constructible`/`is_trivially_copyable`/`is_trivially_destructible`/`is_pod`/`is_literal_type` 与 `std::allocator<int>` 的等值对拍及 `sizeof == sizeof(std::allocator<int>)`，改为固定断言 GCC 6.4 值：`!trivial`、`!tdc`、`!trivially_copyable`、`!trivially_destructible`、`!POD`、`!literal`、`standard_layout`、`empty`、`sizeof==1`、默认构造 `noexcept`；② `allocator<void>` 保留 `trivial`/`POD`/`literal`/`empty`/`standard_layout` 固定断言，删除与 `std::allocator<void>` 的等值对拍；③ `new_allocator<int>` 以固定 GCC 6.4 断言（`!trivial`、`!tdc`、`!trivially_copyable`、`!trivially_destructible`、`!POD`、`!literal`、`empty`、`standard_layout`）替代与宿主 `std::allocator` 同口径断言；④ `allocator_traits`/`pointer_traits`/`uses_allocator`/`allocator_arg_t` 的标准强制对拍保留。库头 0 改动，测试计数不变（4 TEST）；本机 g++/clang++ 严格档复验 4/4 TEST PASS；三机结果见 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告）。

## 9. 结论与未执行声明

### 9.1 结论

- memory 1.1.10 类型/成员/模板属性审计：唯一 P0 为 C++11+ 档 `allocator_arg_t` 默认构造未 `= default`（`is_trivial`/`is_trivially_default_constructible`/`is_pod` 与标准/GCC 6.4/宿主 std 背离）；已按 `bits/uses_allocator.h:46` 修复并经红绿证据、正负向测试与门禁验证。P1=0；B 新增 #49（`rebind_traits` 类型身份 C++98 载体），其余 B/C/D 沿用。新正向 4 TEST/44 TEST cxx14 全量、25 条负向、契约 49 行/§15、独立 ctest 21/21 与全部门禁 PASS。

### 9.2 未执行声明

- 未在本机运行三机/九机验证（`九机验证报告.md` 与历史验证报告未更新）；三机/八配置由 lead 统一执行并记录于 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告），本报告不重复记录三机结果；本报告仅本机 x86_64 实证。
- 未运行 `-m32`（i386）编译/运行；未运行覆盖率 `coverage_report.py`；未运行全仓 `ctest`/全量 `check_contract_refs.py --repo .`（仅 memory 模块范围与 21 个 memory 目标）。
- 未修改/未验证 `docs/test-contract/cxx14.md` 与 `docs/验证/1.1.10/README.md` 汇总（lead/T1 维护）；未修复 §8 所述 functional 链接失败（其它模块）。
- 未 commit、未切分支、未 push、未动共享平台头与其它模块写域。
