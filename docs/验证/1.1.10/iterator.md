# iterator 模块 1.1.10 审查报告（类型 / 成员 / 模板属性）

> 轮次：1.1.10（类型、成员与模板属性复核）；任务：**task-242**（owner: `w118b-6`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver1110/integration`（HEAD `c64f4bf7`，pause snapshot `02d60606`；基线 `main` `b591ff97`，T1 文档 `c5450a44`，1.1.9 已发布源码 `cc587924`）。
> 唯一参考基准：`third_party/gcc-6.4`（`include/c++/6/bits/` 与 `include/c++/6/`，下称 GCC 6.4）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
> 结论：**P0 = 1（已修）、P1 = 0 新增 B、P2 = 2 契约行 + 3 正向测试文件 + 2 条负向 + 契约/报告同步**；`include/cxx14/iterator/iterator.hpp` 2250 行（较 1.1.9 的 2232 行 +18 行净增；64 行 `git diff` 变更）；cxx14 8 TU/28 TEST → **10 TU/34 TEST**；unit 15 TU/80 TEST → **16 TU/82 TEST**；regression 2 TU/6 TEST 不变；负向 15 → **17**；契约 44 行（A 38/B 3/C 2/D 1）→ **46 行（A 40/B 3/C 2/D 1）**，标记 193 个/15 文件 → **208 个/18 文件**；本机 g++ 15.2.0 / clang++ 22.1.2 严格档、负向、独立 CMake/Ninja ctest **28/28** 全过。

## 0. 结论摘要

- **范围**：`include/cxx14/iterator/iterator.hpp`（2250 行；公开头，另有内部 `include/cxx14/detail/iterator/addressof.hpp` 只读）；1.1.10 审计维度=类型/成员/模板属性：数据成员属性（`mutable`/对齐/访问控制）、trivial/standard-layout/aggregate/`final`/literal、变量模板、模板参数/默认实参/SFINAE/偏特化/静/动态实例化与链接。既有 1.1.6–1.1.9 结论不回退。
- **P0 = 1（已修）**：成员-only range 的 8 个访问器（`begin/end/cbegin/cend/rbegin/rend/crbegin/crend`）在 C++98 档对成员返回 `void` 的 `sizeof((_expr, 0))` 探针报 `invalid use of void expression`，使**合法调用**直接硬错误（与 GCC 6.4/C++14 `[iterator.range]` 不符）；C++11+ 旧实现用 `CXX14_TYPEOF`（`__typeof__`）剥引用，且成员按值返回不完整类型时偏离 `decltype(c.begin())`。修复：C++11+ 档（含 MSVC）探针改尾置 `decltype(_expr)` + `__range_probe_yes_of`、结果类型 `decltype(成员调用)`；C++98 档探针改 `sizeof((_expr, 0))` 逗号改写（void 合法），结果类型仍 `CXX14_TYPEOF`（剥引用/按值不完整不支持的 B 边界登记）。修复后：成员返回 void 的 8 访问器可调用且回 `void`；成员返回引用保留引用；成员按值返回不完整类型在 decltype/SFINAE 探针中不硬错误（实际调用仍需完整类型）；缺成员/typedef 继续 SFINAE 失败；嵌套 typedef 优先规则不变（§15.3 实测）。
- **P1 = 0 新增 B**：复核确认既有 2 项 B 边界并写入契约注记（不新增 B 行、不改实现）：①主模板 `iterator_traits<T>` 纯转发（DR2408 非 SFINAE-friendly；GCC 6.4 C++14 继承 `__iterator_traits`）→ 仅 C++17 `is_aggregate<iterator_traits<vector::iterator>>` 可观察（我方 1/GCC 0），C++14 目标不承诺；②`istream_iterator` 拷贝构造为隐式平凡/noexcept（GCC 6.4 用户提供非平凡，1.1.6 结论）。`is_literal_type`/`is_final` 等 C 类保持 1.1.6/1.1.7 既有口径。
- **P2 = 2**：①契约新增 #45（range 成员返回类型精确化，A + C++98 B 边界）、#46（类型/成员/数据成员属性，A + B 边界注记），§0/§1/§3/§6/§7/§15 同步；②新增 C++14 用例 2 文件 6 TEST（`iterator_cxx14_range_access_member_types_test.cpp`、`iterator_cxx14_type_attributes_test.cpp`）+ C++98 unit 用例 1 文件 2 TEST（`range_access_member_void_ref_test.cpp`）+ 2 条 C++14 负向（#16/#17）；③本报告。
- **测试**：cxx14 10 TU/34 TEST；unit 16 TU/82 TEST；regression 2 TU/6 TEST；负向 17；新增 `// CONTRACT` 标记 15 个（标记总数 208 个/18 文件）。
- **验证**：严格档两编译器 56/56 TU PASS（0 告警）；负向 17/17 PASS（g++/clang++）；契约对账 5/5 PASS；纯度 16/16 PASS；`check_test_includes.py`、`check_license_headers.py`（total=1248 bad=0）、`layer_guard.py`、`platform_guard.py` 全 PASS；独立 CMake/Ninja `ctest -L cxx14_module_iterator` **28/28 PASS**；头矩阵 10/10 PASS；nm 全局强符号 0；GCC 6.4 探针对拍通过。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §7（1.1.10 专章：类型、成员与模板属性；P 级定义与写域）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md`（R1–R16）；`tests/cxx14/README.md`；`docs/test-contract/iterator.md`。1.1.10 不重做 1.1.8/1.1.9 既有审计域（除直接回归）。
- **基线**：HEAD `c64f4bf7`（docs: 1.1.10 暂停快照与复工入口）；`02d60606` 1.1.10 各模块进行中快照；`c5450a44` T1 文档；`b591ff97` 1.1.9 发布源码；1.1.9 报告 P0=1（`reverse_iterator`/`ostream_iterator` 拷贝赋值 `= default`）已收口。
- **写域**：`include/cxx14/iterator/**`、`tests/{unit,cxx14,negative}/iterator/**`、`docs/test-contract/iterator.md`、`docs/验证/1.1.10/iterator.md`。未改 `include/cxx14/detail/platform/**`、其它模块头、CMake、`docs/验证/1.1.10/README.md`；未 commit/未切分支/未 push。
- **基准口径**：GCC 6.4 唯一统一参考（`bits/stl_iterator.h`、`bits/stl_iterator_base_types.h`、`bits/stl_iterator_base_funcs.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h`、`bits/range_access.h`、`bits/stl_tempbuf.h` 等）；宿主 std（libstdc++ 15 / libc++ 对照）仅用于标准强制可观察语义；实现定义项锁 GCC 6.4。
- **基线测试**（改动前，取自 1.1.9 报告并在本轮复跑确认）：cxx14 8 TU/28 TEST、unit 15 TU/80 TEST、regression 2 TU/6 TEST、负向 15/15、契约 44 行（A 38/B 3/C 2/D 1）、标记 193 个/15 文件、纯度 16 项 PASS。

## 2. 审计：类型 / 成员 / 模板属性

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头扫描**：`wc -l include/cxx14/iterator/iterator.hpp` → 2250（改动后）；1.1.9 基线 2232；全头唯一公开命名空间 `cxx14`，内部实现位于 `cxx14::detail::iterator_impl` 与 `cxx14::detail::iterator_range`；头文件无 `using namespace`（除 `std::` 两处 using 声明 `size_t`/`ptrdiff_t`）；无 `extern "C"`、`extern template`、显式实例化、变量模板、静态数据成员定义、`friend` 声明、匿名命名空间、命名空间级 `static` 函数、类级 `final`、`alignas`。
2. **类型清单**：5 个迭代器标签（`input/output/forward/bidirectional/random_access_iterator_tag`）；`iterator_traits` 主模板 + `T*`/`const T*` 偏特化；9 个适配器：`reverse_iterator`、`move_iterator`、`back_insert_iterator`、`front_insert_iterator`、`insert_iterator`、`istream_iterator`、`ostream_iterator`、`istreambuf_iterator`、`ostreambuf_iterator`。
3. **数据成员/访问控制/对齐核对**（`iterator.hpp` 行号与 GCC 6.4 对照）：
   - `reverse_iterator`：`protected: _Iterator current;`（`iterator.hpp:617`；GCC 6.4 `bits/stl_iterator.h:97` 同），单成员 → `sizeof`/`alignof` 等于所存迭代器（`int*`：8/8）；
   - `move_iterator`：`protected: _Iterator current;`（同形）；`operator[]` 返回 `reference`（`tag<T>`/`T`，既有 1.1.6 边界，GCC 6.4 为 `T&&`/`T`）；
   - `istream_iterator`：`private: istream_type* _M_stream; _Tp _M_value; bool _M_ok;`（GCC 6.4 `bits/stream_iterator.h` 同形）；
   - `ostream_iterator`：`private: ostream_type* _M_stream; const _CharT* _M_string;`（GCC 6.4 同形）；
   - `istreambuf_iterator`：`private: mutable streambuf_type* _M_sbuf; mutable int_type _M_c;`（GCC 6.4 `bits/streambuf_iterator.h:89/97/98` 同形；`_M_get() const` 写 `_M_c`、`operator*() const`/`equal() const` 依赖此 mutable 缓存，const 迭代器可运行使用）；
   - `back/front/insert_iterator`：`private: Container* container;` + 流迭代器/插入器均无 over-aligned 成员、无 `alignas`。
4. **属性探针（对拍 GCC 6.4 头；`/home/wpx/桌面/tmp/cxx14-110-audit-iter/`）**：
   - `trait_probe.cpp`：5 项属性（`is_trivially_copyable`/`is_trivially_constructible`/`is_nothrow_copy_constructible`/`is_standard_layout`/`is_empty` 等组合）× 全部公开类型，逐类打印并与 GCC 6.4 头编译结果对比：唯一差异为 `istream_iterator` 拷贝构造平凡性/noexcept（我方隐式平凡、GCC 6.4 用户提供非平凡 → 既有 B）；标签/适配器其余属性一致。
   - `aggr_probe2.cpp`（`-std=c++17`，GCC 6.4 头缺 `is_aggregate`，以 `__is_aggregate` 内置探针对拍）：C++14 语义下 5 个标签=聚合、`iterator_traits<int*>`/`<const int*>`=聚合、9 个适配器=非聚合；我方 `iterator_traits<vector<int>::iterator>`（主模板）为聚合（纯 typedef 空类）而 GCC 6.4 为 0（继承 `__iterator_traits` 非聚合）——仅 C++17 可观察，作 B 注记。
   - `trait_probe`/`aggr_probe2` 另核：`is_final`/`is_polymorphic`/`has_virtual_destructor` 全 0（C++14）；无虚成员/无虚基类；适配器可拷贝构造/赋值。
   - `edge_probe.cpp`、`edge98.cpp`、`g64_edge.cpp`：成员-only range 的 void/引用/不完整按值返回对照（修复前后、两编译器、C++98/C++14、GCC 6.4 头）：
     - 修复前：C++98 档 `VoidB` 成员探针硬错误（`invalid use of void expression`）；C++11/14 档 `RefB` 返回类型被 `__typeof__` 剥成 `int*` 而非 `int*&`；`IncB` 在旧 `sizeof`+`typeof` 组合下行为与 GCC 6.4 偏离；
     - 修复后（`edge_probe`/`edge98`/`g64_edge` 实测）：`cxx14::begin(VoidB&)`/`end`/`rbegin`/`rend` 及 const 版本对 void 成员均返回 `void` 且可调用；`RefB`（成员 `int*&`/`int* const&` 返回）得 `int*&`/`int* const&`（保留引用，与 GCC 6.4 `bits/range_access.h` 的 `decltype` 一致）；`PtrB` 成员返回 `int*` 得 `int*`；`IncB`（成员按值返回不完整 `Inc`）实际调用仍不可编译（标准要求完整类型；GCC 6.4 同），但 `decltype(cxx14::begin(IncB&))` 求值可用、不硬错误；缺成员/缺 typedef/无嵌套类型仍无匹配 SFINAE。
   - `edge98.cpp` C++98 档：`sizeof((_expr,0))` 对返回 `void` 的成员给出合法探针（`void` 可调用）；返回引用时 `CXX14_TYPEOF`（`__typeof__`）按 C 语义剥引用（`int*` 而非 `int*&`）——B 边界如实登记，C++98 目标仅承诺标准 C++98 可编译调用（与 1.1.9 对齐，不回退）。
5. **成员/模板/默认实参/实例化**：默认实参仅 `advance/next/prev/distance` 第二参 `__n=1` 等既有（GCC 6.4 同）；无公开默认模板实参；`iterator_traits` 偏特化仅 `T*`/`const T*`（GCC 6.4 指针/const 偏特化一致，无 `void` 特化差异）；`reverse_iterator`/`move_iterator` 模板参数 `_Iterator`、`back/front/insert` 的 `Container`+`_Container` 约束既有；迭代器类别标签派生链（`forward→input`、`bidirectional→forward`、`random_access→bidirectional`）与 GCC 6.4 一致。
6. **聚合体/trivial/standard-layout 对 C++98**：标签类型 C++98 为空类（空基类优化不改变 `sizeof=1`）；适配器在 C++98 仍为单/双指针成员（`is_standard_layout`/`trivial` 在 C++11+ 下成立，C++98 无对应 trait 可观察）；C++98 严格档 `-pedantic-errors` 通过。

### 2.2 逐项结论（对照 1.1.10 审计维度）

| 审计维度 | 结论 | 处置 |
|---|---|---|
| 数据成员属性（访问控制/`mutable`/对齐/`alignas`） | 与 GCC 6.4 同形；`istreambuf_iterator` mutable 缓存为 const 可用所必需；无 over-aligned/`alignas`；protected `current` 受负向 #9/#10 锁定 | 无问题；#46 增测试锁定 |
| trivial / standard-layout / aggregate / literal / `final` / 多态 | 5 标签空/trivial/standard-layout/literal/非 final/非多态/无虚析构；9 适配器 standard-layout/可拷贝构造赋值/非 final/非多态/无虚析构；聚合性见 §2.1-4（C++17 主模板差异仅 B 注记） | 无问题（#46） |
| 变量模板 | 公开头 0 个变量模板、0 静态数据成员定义（全文件排查） | 无问题；不加 |
| 模板参数/默认实参/SFINAE/偏特化/实例化 | 默认实参仅既有算法函数（GCC 6.4 同）；偏特化仅指针/const 指针；SFINAE 仅 range 访问器与既有；2-TU 链接/ODR 由 1.1.9 用例保持；本轮新增 range 成员返回类型 SFINAE/精确类型用例 | 无问题；#45 增测试锁定 |
| 成员-only range 返回类型 | **P0-1**（见 §3） | 已修 + 正负测试 |
| 既有 B 边界 | 主模板 `iterator_traits` DR2408（#6/负向 #3）与 `istream_iterator` 拷贝构造（1.1.6） | 不回归；契约 §6-16/#46 边界注记 |

## 3. P0 判定与修复

**P0-1：成员-only range 在成员仅成员访问器（无嵌套 `iterator`/`const_iterator` typedef）时，C++98 档 `void` 成员硬错误、C++11+ 档引用/不完整返回类型偏离 `decltype(c.begin())`。**

- **复现（修复前，g++/clang++ 严格档实测）**：
  - C++98：`struct VoidB { void begin() {} ... }` 上 `cxx14::begin(v)` 应合法（`void`），但旧 `sizeof((_expr, 0))` 探针在 `sizeof` 内调用 `begin()` 报 `error: invalid use of void expression`（两编译器一致）→ 合法 range 不可用；
  - C++11/14：`struct RefB { int *& begin(); ... }`，旧结果宏 `CXX14_TYPEOF`（GNU `__typeof__`）按 C 语义剥引用 → `cxx14::begin(r)` 得到 `int*`（不再是左值），与 [iterator.range] 的 `decltype(c.begin())`（`int*&`）不符，也与 GCC 6.4 `bits/range_access.h` 的 `decltype` 实现不符；
  - 成员按值返回不完整类型：旧探针/返回类型路径在 `sizeof`/返回类型处行为与 GCC 6.4 `decltype` 不同（GCC 6.4 仅在实际调用时要求完整类型）。
- **根因**：range 访问器自 1.1.4 起以 `sizeof((_expr, 0))` 表达式探针（GNU/Clang 另用 `char (*)[sizeof((_expr))]`）判定成员存在，并统一用 `CXX14_TYPEOF`（GNU/Clang `__typeof__`）求返回类型；C++98 无 `decltype` 导致 `sizeof(void)` 硬错误，C++11+ 未利用 `decltype` 致引用/不完整语义偏差。
- **修复（`include/cxx14/iterator/iterator.hpp`）**：
  - 新增 `struct __range_probe_yes_of`（`iterator.hpp:1907` 起）作为 SFINAE 成功返回类型；
  - C++11+ 档（`#if CXX14_TT_CXX11`，含 MSVC；`iterator.hpp:1923–1940`）`CXX14_ITERATOR_RANGE_PROBE(_name, _expr)` 用 `static typename __range_probe_yes_of<decltype(_expr)>::type test(int);` 对 `_expr` 做**直接操作数** `decltype`（任意类型——`void`/引用/不完整——恒等命中；非法表达式触发 SFINAE 落 `test(...)` 重载），`CXX14_ITERATOR_RANGE_RESULT_TYPE(_expr)` 为 `decltype(_expr)`（`iterator.hpp:1934`），成员存在的 8 个访问器与数组/`valarray` 分支结果类型改用该宏（`iterator.hpp:1995`）；
  - C++98 档（`#else`，`iterator.hpp:1936–1946`）探针保持 `sizeof` 参数 SFINAE 形态但表达式改 `sizeof((_expr, 0))` 逗号改写（`void` 合法），结果类型仍 `CXX14_TYPEOF(_expr)`（`__typeof__`）；C++11+ 之外不改变任何 C++98 语义（除修正 `void` 硬错误）；
  - 8 个 `CXX14_ITERATOR_RANGE_PROBE` 调用点（`iterator.hpp:1950–1972`）与嵌套 typedef 优先分支、指针/数组/`valarray` 分支逻辑保持；文件 2232 → 2250 行（+18 净增）。
- **修复后行为**（实测 4 个正向 TU + 探针）：成员返回 `void` 时 8 访问器全部可调用并回 `void`（C++98 与 C++14）；成员返回 `int*&`/`int* const&` 时返回类型保留引用；成员返回不完整类型时 `decltype`/SFINAE 探针可用、实际调用仍不可编译（与 GCC 6.4 一致）；缺少成员/typedef 仍无匹配（SFINAE，`is_detected` 类探针返回 false）；嵌套 `iterator`/`const_iterator` typedef 优先规则不变（#28–#31/B9 回归通过）。
- **负向锁定**：#16 `neg_range_access_member_incomplete_begin.cpp`、#17 `neg_range_access_member_incomplete_rbegin.cpp`（C++14，`NEG-EXPECT: incomplete`，`NEG-LINE` 精确到调用行，g++/clang++ 均 rc=1）。

## 4. 测试变更

### 4.1 新增 C++14 用例

- `tests/cxx14/iterator/iterator_cxx14_range_access_member_types_test.cpp`（367 行，3 TEST，标记 #45/#28）：
  - `VoidMemberReturnsAreCallableAndVoid`：成员-only range 的 `begin/end/rbegin/rend` 与 const `cbegin/cend/crbegin/crend` 返回 `void`（`static_assert(std::is_same<decltype(...), void>::value)`）且运行可调用、const 计数正确；
  - `ReferenceMemberReturnsKeepReferenceAndValue`：成员返回 `int*&` / `int* const&` 时返回类型保留引用（`is_same<decltype(cxx14::begin(r)), int*&>` 等）且解引用取值正确；
  - `NonRangeAndMissingMembersStaySfinaeFriendly`：无成员/无嵌套 typedef 保持 SFINAE 失败；嵌套 `iterator` typedef 优先于成员 `begin` 返回类型（B9）。
- `tests/cxx14/iterator/iterator_cxx14_type_attributes_test.cpp`（132 行，3 TEST，标记 #46/#37/#26）：
  - `TagsAreEmptyTrivialStandardLayoutLiteral`：5 个标签 `is_empty`/`is_trivial`/`is_standard_layout`/`is_literal_type` 为真、非 `final`/非多态/无虚析构；
  - `AdaptersKeepValueSemanticsTraits`：9 个适配器 standard-layout/可拷贝构造赋值/非 final/非多态/无虚析构；`iterator_traits<int*>`、`<const int*>` 属性；`reverse_iterator`/`move_iterator` `sizeof`/`alignof` 等于 `int*`（无 over-aligned）；
  - `MutableCacheMembersKeepConstStreambufIteratorUsable`：`const istreambuf_iterator<char>` 在 const 限定下 `*it`/`++it` 可运行（`mutable _M_sbuf`/`_M_c` 缓存 + `_M_get() const`），并核对 `istream_iterator`/`ostream_iterator` 成员私有（负向 #9/#10 保持）。

### 4.2 新增 C++98 用例

- `tests/unit/iterator/range_access_member_void_ref_test.cpp`（142 行，2 TEST，标记 #45/#28）：
  - `VoidMemberReturnsAreCallableInCxx98`：C++98 档成员-only range 返回 `void` 时 8 访问器（含 const 重载）可调用并返回 `void`（旧实现硬错误）；
  - `ReferenceMemberReturnsAreValueUsableInCxx98`：成员返回 `int*&`/`int* const&` 时 C++98 档可调用并解引用正确（返回类型按 B 边界为 `int*`，不承诺保留引用）。

### 4.3 负向用例

均位于 `tests/negative/iterator/`，带 `// NEG-STD: c++14` + `// NEG-EXPECT: incomplete` + `// NEG-LINE`（指向实际调用行），两编译器实际编译失败且原因正确：

| # | 文件 | 期望（NEG-EXPECT） | 实测 |
|---|---|---|---|
| 16 | `neg_range_access_member_incomplete_begin.cpp` | `incomplete` | g++/clang++ rc=1，报错行=NEG-LINE（`cxx14::begin` 对成员按值返回不完整类型的调用非法） |
| 17 | `neg_range_access_member_incomplete_rbegin.cpp` | `incomplete` | g++/clang++ rc=1，报错行=NEG-LINE（`cxx14::rbegin` 对称） |

### 4.4 契约标记

- 新增 15 个 `// CONTRACT` 标记（`range_access_member_types` 6 个、`range_access_member_void_ref` 4 个、`type_attributes` 5 个），标记指向 #45/#46/#28/#37/#26（均为真实 A 行；原误标 #13/#5/#2 已纠正）；标记总数 193 → **208 个/18 文件**。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **新增 B 行**：0。既有边界复核并写入 §6-16 与 #46 边界列：
  1. 主模板 `iterator_traits<T>` 纯转发无基类 vs GCC 6.4 继承 `__iterator_traits`（DR2408）；仅 C++17 `is_aggregate` 可观察（我方 1/GCC 6.4 0），C++14 目标不承诺；负向 #3 锁定非 SFINAE-friendly 的旧边界（§6-4）。
  2. `istream_iterator` 拷贝构造为隐式平凡/noexcept（GCC 6.4 用户提供非平凡），1.1.6 既有 B；1.1.10 不回退。
  3. 成员-only range 的 C++98 档 B 边界：返回引用时 `CXX14_TYPEOF` 剥引用；成员按值返回不完整类型时 `sizeof((_expr,0))` 探针不成立；C++14 目标不受影响。
  4. `CXX14_TT_CXX11` 为平台层宏，测试不直接使用（纯度 R14=0）。
- **C 类**：`is_literal_type`/`is_final` 等宿主方言口径按 1.1.6/1.1.7 既有结论；本机未跑 MSVC，MSVC C++11+ 走 `decltype` 分支（静态核对 `CXX14_TT_CXX11` 在 VS2015+ 恒 1，`iterator.hpp:1923` 分支）。
- **未改**：GCC 6.4 的 `std::iterator` 基类（1.1.9 D 记录，1.1.10 不复刻废基类）；`move_iterator::operator[]` 返回 `tag<T>`/`T` 的 1.1.6 既有边界不变。

## 6. P2 与契约/报告同步

- **契约 `docs/test-contract/iterator.md`**（424 → 475 行）：
  - §0：公开头 2250 行、cxx14 10 TU/34 TEST、unit 16 TU/82 TEST、负向 17、A/B/C/D=40/3/2/1（46 行）、契约维护+1.1.10、完成状态+1.1.10 行（P0 1 项、2 契约行、3 正向测试文件、2 负向）；
  - §1：新增 #45、#46（A 类，各附 B 类边界注记）与 1.1.10 复核注；
  - §3：负向清单 15 → 17 条（#16/#17）；
  - §6：新增第 15、16 条（P0 详情、类型/成员/模板属性复核与 B 注记）；
  - §7：验收清单更新（46 行计数、16 TU/82、10 TU/34、17/17、1.1.10 复核项）；
  - §15：新增 1.1.10 复核章节（§15.1–§15.5）。
- **报告**：本文件 `docs/验证/1.1.10/iterator.md`（9 节：0–9）。
- **`docs/验证/1.1.10/README.md`**：模块表由 T1/lead 维护，本轮未改（写域外）；iterator 行待 T1 按本报告更新为完成。

## 7. 验证命令与结果（真实执行）

环境：Linux 宿主机，g++ 15.2.0（`/usr/bin/g++`）、clang++ 22.1.2；仓库 `/home/wpx/桌面/tmp/cxx14-111-base`（HEAD `c64f4bf7`）；独立路径 `/home/wpx/桌面/tmp/cxx14-110-audit-iter`（测试二进制/gtest 库）与 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b6`（CMake/Ninja）。

| 项 | 命令 | 结果 |
|---|---|---|
| 严格档直编+运行 | `verify_iter.sh`：cxx14 TU `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include` + `$B/libgtest.a`；unit TU `-std=c++98` 同严格档；g++/clang++ | **56/56 TU PASS**（cxx14 10 TU/34 TEST、unit 16 TU/82 TEST、regression 2 TU/6 TEST；新增 4 GTEST TU 全绿，0 告警） |
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module iterator --cxx g++` | **17/17 PASS** |
| 负向（clang++） | `python3 tools/run_negative_tests.py --repo . --module iterator --cxx clang++` | **17/17 PASS** |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module iterator` | **5/5 PASS**（A/B 契约行 43 条：A 40/B 3；标记 208 个/18 文件；无幽灵标记） |
| 纯度 | `python3 tools/test_purity.py --repo . --module iterator --gate` | **16/16 PASS**（R1–R16=0） |
| 测试包含 | `python3 tools/check_test_includes.py --repo .` | **PASS**（1555 条 cxx14 include，0 条 detail/细粒度） |
| 许可 | `python3 tools/check_license_headers.py --repo .` | total=1248 derived=68 self=1180 **bad=0** |
| 层叠 | `python3 tools/layer_guard.py --repo . --gate` | **PASS**（头 162，违规 0，悬空 0） |
| 平台边界 | `python3 tools/platform_guard.py --repo . --gate` | **10/10 PASS** |
| 独立 CMake/Ninja | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-build-w118b6 -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCXX14_ENABLE_API_GUARD=ON -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=AUTO`；构建 iterator 目标；`ctest -L cxx14_module_iterator -j2` | configure rc=0；构建 28 目标 63 steps rc=0；**100% tests passed, 0 failed out of 28**（10 cxx14 + 16 unit + 2 regression） |
| 头矩阵 | 最小 TU `#include <cxx14/iterator/iterator.hpp>`，`-std=c++98/11/14/17/20 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -fsyntax-only` × g++/clang++ | **10/10 PASS** |
| 符号探针 | `nm -C --defined-only` 新增测试二进制；`-O0` 最小 TU 调 `cxx14::begin` | 新测试二进制 `cxx14::` 全局强符号（`T/D/B`）=0（g++ `type_attributes` 仅 8 个匿名命名空间测试辅助函数局部 `t` 符号）；`-O0` 探针 `cxx14::begin` 为弱符号（每编译器 1） |
| GCC 6.4 探针对拍 | `trait_probe.cpp`、`aggr_probe2.cpp`、`edge_probe.cpp`、`edge98.cpp`、`g64_edge.cpp`（`-nostdinc++ -isystem third_party/gcc-6.4/include/c++/6` + 宿主 c++config） | 属性仅 `istream_iterator` 既有 B 差异；void/引用/不完整返回修复后与 GCC 6.4 可编译性一致（详见 §2.1-4） |
| 空白检查 | `git diff --check`（本模块文件） | rc=0 |

> 说明：`ctest` 标签 `cxx14_module_iterator` 实际含 28 个测试（10 cxx14 + 16 unit + 2 regression）；`-R 'cxx14_test_(unit\|cxx14)_iterator'` 时回归目标名不同（`cxx14_test_regression_iterator_*`），以 `-L` 标签为准。

## 8. 跨模块风险与遗留

- **共享头并发**：本模块严格档/ctest 结果基于快照 HEAD `c64f4bf7` 的共享头；工作树同时含其它 1.1.10 worker 的改动（`concurrency/mutex.hpp`、`functional/function.hpp`/`mem_fn.hpp`/`reference_wrapper.hpp`、`detail/container/adaptor_ctor_pass.hpp`、`type_traits` 测试、`container`/`smart_ptr`/`algorithm`/`error` 测试与契约等），本模块未改这些文件；若他模块后续改动引入编译问题，与本模块无关。
- **未越界**：未改 `include/cxx14/detail/platform/**`、`include/cxx14/iterator/**` 之外任何库头、未改 `docs/验证/1.1.10/README.md`、未触碰 `detail/iterator/addressof.hpp`（只读引用）。
- **遗留观察（非本模块缺陷）**：`iterator_traits` 主模板 DR2408 与 `istream_iterator` 拷贝构造差异为既有 B（1.1.6 起）；1.1.10 不回退。若后续版本把 C++17 `is_aggregate` 纳入承诺，需重新评估主模板继承 `__iterator_traits` 的 B 边界。
- **任务队列**：完成后按 lead 指示 `team_task_list(status=pending, ready=true)` 领下一个 ready 未归属的 1.1.10 模块任务（一次一个），并回报本任务结果。

## 9. 未执行声明与结论

- **未执行**：
  1. 三机真实环境（Win11/MSVC x64/x86、macOS clang、CentOS 6 GCC 4.8）编译/运行/ctest——本轮本机简单验证，按 README 口径到 tag 前三机 8 配置验证；
  2. GCC 6.4 实机编译/运行——仅源码对照 + 本机编译器编 GCC 6.4 头探针对拍；
  3. 覆盖率门禁（`coverage_report.py`）——本轮无新增库接口、仅头内探针/返回类型修正，未跑覆盖率；由 lead 全量轮执行；
  4. 全量 ctest（仅 `-L cxx14_module_iterator` 28 项；全仓 400+ 目标由并发 worker/lead 验证）；
  5. MSVC 本地编译（`CXX14_TT_CXX11` 分支静态核对，未实机跑 MSVC）。
- **结论**：1.1.10 iterator 模块审计完成；P0 1 项已修并由 C++98/C++14 正负测试与 GCC 6.4 对拍锁定；类型/成员/模板属性无新增缺陷（既有 B 边界 2 项写入注记、不回退）；契约（46 行/17 负向/208 标记）与本报告同步；严格档、负向、契约、纯度、许可、测试包含、层叠、平台边界、独立 ctest、头矩阵、nm 探针全部实跑通过；无遗留 P0/P1 阻塞。
