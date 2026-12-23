# iterator 模块 1.1.9 审查报告（声明与链接）

> 轮次：1.1.9（声明/链接/ODR）；任务：**task-222**（owner: `w118b-6`）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver119/integration`（重建后 HEAD `966ce70c`，自 `main` `1df01f22` 分叉；1.1.9 基线提交 `966ce70c`）。
> 唯一参考基准：`third_party/gcc-6.4`（`libstdc++-v3/include/bits/` 与 `include/c++/6/`，下称 GCC 6.4）；宿主 std 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4。
> 结论：**P0 = 1（已修）、P1 = 0、P2 = 4（契约/2-TU 用例/负向/报告）**；库实现 +24 行（`iterator.hpp` 2208→2232 行）；契约 40→44 行（A 38/B 3/C 2/D 1）；负向 13→15 条；新增 2-TU 链接/ODR 用例与 C++14 拷贝赋值用例；本机 g++ 15.2.0 / clang++ 22.1.2 严格档与独立 CMake/Ninja ctest 25/25 全过。

## 0. 结论摘要

- **范围**：`include/cxx14/iterator/iterator.hpp`（唯一公开头，2232 行）；公开面声明修饰/链接/ODR（[basic.def.odr]、[iterator.operations]、[iterator.range]、[reverse.iterator]、[iterator.stream]、[iterator.insert] 等）；既有 1.1.5/1.1.6/1.1.7/1.1.8 结论不回退。
- **P0-1（已修）**：`reverse_iterator` 与 `ostream_iterator` 保留用户提供的同型拷贝构造（1.1.5：拷贝构造非 noexcept、非平凡；GCC 6.4 `bits/stl_iterator.h:132`、`bits/stream_iterator.h:187` 同形），C++14 档沿用隐式拷贝赋值；宿主 GCC>=9 / Clang 对「用户提供拷贝构造 + 隐式拷贝赋值」报 `-Wdeprecated-copy` / `-Wdeprecated-copy-with-user-provided-copy`，消费方在 `-Werror` 下 `a = b` 编译失败（现代 libstdc++ 15 已显式 `operator=(const T&) = default`：`stl_iterator.h:205`、`stream_iterator.h:239`）。修复：在 `#if CXX14_TT_CXX11` 下显式默认化同型拷贝赋值（`iterator.hpp:657-660`、`:1605-1608`），保持平凡/noexcept/逐成员语义；C++98 不声明（隐式赋值等价、无该诊断）。证伪/实证：修前 C++14 消费方 `a = b` 严格档失败；修后两编译器严格档 rc=0。
- **P1 = 0**：无新增 P1；边界登记见 §5（C++98 隐式赋值载体、宿主诊断差异、链接期负向不可表达、模板默认实参按标准/GCC 同形）。
- **P2 = 4**：新增/扩展测试、负向 2 条、契约 §14 与计数/行号/映射同步、本报告；契约标记 185（13 文件）→ 193（15 文件）。
- **审计要点**：`iterator.hpp` 无 `extern`/`extern "C"`/`friend`/匿名命名空间/`extern template`/显式实例化/静态数据成员类外定义；`using` 仅 `using ::std::size_t; using ::std::ptrdiff_t;`（:84-85）；83 行 `inline` 覆盖公开自由函数模板与运算符模板；跨 TU 取 33 个公开模板特化地址逐项相等；`-O0 nm` 两编译器 `cxx14::` 强符号 0（弱符号 g++ 22 / clang++ 19）。
- **验证**：严格档直编 cxx14 8 TU / 28 TEST PASS、C++98 unit 15 TU / 80 TEST PASS（g++/clang++）；负向 15/15 PASS（两编译器）；契约 5/5 PASS；纯度 16/16 PASS；多标准头 10/10；CMake/Ninja ctest `-L iterator` **25/25 PASS**。

## 1. 范围、口径与基线

- **轮次口径**：`接口属性审查范围.md` §6（1.1.9 专章：A 声明修饰与可见性；B 链接/ODR/跨 TU 地址一致/头文件非 inline 强符号；C 边界登记；P 级定义）；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`。
- **基线**：`ver119/integration` HEAD `966ce70c`（feat(1.1.9): placeholders external linkage, less unification and 1.1.9 baseline docs）；1.1.8 基线 `1df01f22`。2026-12-23 工作区被外部清空后由 lead 从 GitHub 1.1.8 重建（`1df01f22`）并重放 1.1.9 基线，本模块交付按会话日志重放并在重建工作区重跑全部验证（首轮 2026-12-22 17:50–18:20 结果一致）。
- **写域**：`include/cxx14/iterator/**`、`tests/{unit,cxx14,negative}/iterator/**`、`docs/test-contract/iterator.md`、`docs/验证/1.1.9/iterator.md`。未改 `include/cxx14/detail/platform/**`、未改其它模块、未改 CMake、未 commit/未切分支。
- **基准口径**：GCC 6.4 为唯一统一参考（`bits/stl_iterator.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h`、`bits/stl_iterator_base_funcs.h`、`iosfwd`）；宿主 std（libstdc++ 15）只用于标准强制可观察语义（平凡性/noexcept/赋值可用性）对拍，实现定义项锁 GCC 6.4（隐式赋值、模板默认实参位置、无 hidden friend 等）。
- **基线测试**（改动前已实测）：cxx14 `tests/cxx14/iterator/` 6 TU / 21 TEST PASS；unit 15 TU / 80 TEST PASS；负向 13/13 PASS；契约 40 行、A 34/B 3/C 2/D 1；纯度 16 项 PASS。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头扫描**（`include/cxx14/iterator/iterator.hpp`，2232 行；`wc -l`）：
   - `extern ` 0、`extern "C"` 0、`friend ` 0、`using namespace` 0、`CXX14_NORETURN` 0、`throw` 0、匿名命名空间 0；`static ` 仅 4 处（:1914/:1916/:1925/:1927，均在 `CXX14_ITERATOR_RANGE_PROBE` 宏内的局部探测类成员函数声明 `static ... test(...)`，非命名空间级静态实体/静态数据成员）；`using ` 3 处（:84-85 两条指定 using 声明 + :1610 注释）；`= default` 6 处（代码 2 处：:659/:1607；注释 4 处：:648/:655/:1481/:1601）；83 行 `inline` 声明（`grep -cE '^[[:space:]]*inline '`）。
   - 命名空间仅 `cxx14`（:81）与 `detail`/`detail::iterator`（:96/:98，:254/:1890 续开）；无 `extern template`、无显式实例化、无命名空间级静态数据成员、无类外定义。
   - 平台宏使用（全部来自只读的 `detail/platform/**`）：`CXX14_TT_CXX11` 2 处（:657/:1605，1.1.9 新增守卫）、`CXX14_HAS_MSVC_X86_BACK_INSERT_ALIAS_BUG`（:977 守卫 + 注释）、`CXX14_TYPEOF`（:1978 代码 + 注释）、`CXX14_DETAIL_CONSTEXPR` 10 行、`CXX14_DETAIL_NOEXCEPT` 10 行（grep 行级计数含注释）。测试文件不使用任何内部宏/平台宏（纯度 R14=0）。
2. **GCC 6.4 逐项对照**：
   - `bits/stl_iterator.h:97` `class reverse_iterator`；`:132` 用户提供同型拷贝构造；`:140` 转换构造；无 `operator=(const reverse_iterator&)` 声明（隐式赋值）。
   - `bits/stream_iterator.h:49` `istream_iterator`（`:72` 拷贝构造）；`:154` `ostream_iterator`（`:187` 拷贝构造；`:193` `operator=(const _Tp&)` 元素赋值，非拷贝赋值）；无同型 `operator=(const ostream_iterator&)`。
   - `bits/stl_iterator_base_funcs.h:194` `advance(_InputIterator&, _Distance)` 无默认实参；`:205-206` `next(..., __n = 1)`；`:217-218` `prev(..., __n = 1)`。
   - 流迭代器模板默认实参：`bits/stream_iterator.h:47-49`（istream：`char`、`char_traits<char>`、`ptrdiff_t`）与 `:152-154`（ostream：`char`、`char_traits<char>`）；`bits/streambuf_iterator.h:50`/`:216` 定义处省略 `_Traits` 默认，由 `iosfwd:125-128` 前向声明 `_Traits = char_traits<_CharT>` 提供（默认实参只能在一处声明，GCC 6.4 合标准）。
   - 宿主对照：libstdc++ 15 `bits/stl_iterator.h:205` `reverse_iterator& operator=(const reverse_iterator&) = default;`；`bits/stream_iterator.h:239` `ostream_iterator& operator=(const ostream_iterator&) = default;`（istream 在 `:100` 亦显式默认）。
3. **2-TU 证据**（`tests/cxx14/iterator/iterator_cxx14_linkage_test.cpp` + `_tu2.cpp` + `iterator_cxx14_linkage_shared.hpp`；`<stem>_test_*.cpp` 自动链接，不改 CMake）：
   - 共享 `AddressTable` 33 个精确函数指针字段：`next`/`prev`/`advance`/`distance`（4）、`make_reverse_iterator`/`make_move_iterator`（2）、数组 range 8、`std::vector` range 8、`std::valarray` range 4、`back_inserter`/`front_inserter`/`inserter`（3）、4 个非成员 `operator==` 模板（reverse/move/istream/istreambuf）。主 TU 逐项 `EXPECT_EQ(host_addr, tu2_addr)`（同一特化跨 TU 同一实体）。
   - 默认实参/模板默认实参跨 TU：`tu2_next_default`/`tu2_prev_default`（`__n=1`）、`tu2_distance`、`tu2_read_istream_default`/`tu2_copy_streambuf_default`（默认 `char`/`char_traits<char>` 模板实参）、`tu2_find_streambuf_default`；主 TU 与自身调用结果一致。
   - 仅公开接口：`tu2_find_streambuf_default`/`tu2_copy_streambuf_default` 用 `cxx14::find`/`cxx14::copy` 经 `istreambuf_iterator` 公开成员与自由运算符工作，验证无隐藏友元依赖。
4. **符号/ODR 探针**（`/tmp/w118b6-recover/iter/nm_probe.cpp`，`-O0 -c`）：对 10 个公开实体取函数指针强制实例化，`nm -C` 过滤 `cxx14::`：g++ 22 个 `W`、clang++ 19 个 `W`；强符号 `T/t/D/B` **0**（g++ 另 3 个 `n` 为调试局部符号，非外部强符号）。即所有公开模板特化为弱符号/合并语义，头文件不产生库级强符号。
5. **负向**（`tests/negative/iterator/`，`run_negative_tests.py`，仅 `-c`）：#14 锁定 `advance` 无默认实参（不得为单参调用开后门）；#15 锁定无 std 命名空间泄漏（非限定 `iterator_traits` 不得解析）。两条均 `// NEG-STD: c++14` + `NEG-EXPECT`/`NEG-LINE`，双编译器实测失败原因正确（#14 `no matching function / too few arguments / candidate expects`；#15 `no template named / was not declared ...`）。

### 2.2 逐项结论（A–D 对照 §6）

| 审查项 | 结果 | 证据/说明 |
|---|---|---|
| 公开自由函数模板/运算符模板 `inline` | 通过 | 83 行 `inline` 声明；2-TU 33 项地址一致（`InlineFunctionTemplatesShareOneAddressAcrossTUs`、`ComparisonOperatorTemplatesAreInlineAcrossTUs`）；GCC 6.4 同为 `inline` 自由模板 |
| 命名空间级 `static`/`extern`/`extern "C"` | 通过（无） | `static` 仅局部探测类成员声明；`extern`/`extern "C"` 0；无 `extern template`/显式实例化/静态数据成员类外定义 |
| 命名空间与可见性（`using`） | 通过 | 仅 `using ::std::size_t; using ::std::ptrdiff_t;`（:84-85，同实体）；无 `using namespace std`；无其它 std 名泄漏（负向 #15） |
| 默认实参/模板默认实参 | 通过但需锁定 | `next`/`prev` 默认 `__n=1`（:569/:580，与 GCC 6.4 `:205-206/:217-218` 同形）；`advance` 无默认（:555，与 `:194` 同形；负向 #14）；流迭代器默认实参与 GCC 6.4/标准一致（2-TU 用例） |
| 隐藏友元/ADL 依赖 | 通过（无 hidden friend） | `friend` 0；比较/距离/范围操作均为公开命名空间作用域 inline 模板；2-TU `GenericAlgorithmsUseOnlyPublicIteratorInterface` 仅经公开成员/自由运算符 |
| 匿名命名空间/内部链接副本 | 通过（无） | 无匿名命名空间；33 项跨 TU 地址相等证明无各自内部链接副本 |
| 跨 TU 符号合并/无强符号 | 通过 | `nm -C`：强符号 `T/t/D/B` 0；弱符号 `W` g++ 22 / clang++ 19（`-O0`） |
| 适配器拷贝赋值声明（1.1.9 新增） | **P0-1 已修** | `reverse_iterator`/`ostream_iterator` C++11+ 显式 `= default`（:659/:1607）；C++98 隐式等价（见 §3、§5） |
| 既有结论保持（1.1.5/1.1.6/1.1.7/1.1.8） | 通过 | 拷贝构造非 noexcept/非平凡（reverse、ostream）；`istream_iterator` 平凡拷贝构造/默认构造 constexpr；over-aligned/TLS/属性结论不变；`iterator_cxx14_copy_assign_test` 以 `static_assert` 复锁 |
| 负向边界 | 通过（2 条新增） | #14 `advance` 无默认实参；#15 `using` 不泄漏 std 名；双编译器 FAIL 0 |

## 3. P0 判定与修复

### P0-1 `reverse_iterator` / `ostream_iterator` 隐式拷贝赋值在宿主严格档被弃用（C++14 消费方可观察编译失败）

- **判定依据（P0）**：`reverse_iterator`/`ostream_iterator` 保留用户提供的同型拷贝构造（1.1.5 结论，GCC 6.4 `bits/stl_iterator.h:132`、`bits/stream_iterator.h:187` 同形），C++14 档不声明拷贝赋值 → 隐式声明且被弃用。宿主 GCC>=9 报 `-Wdeprecated-copy`，Clang 报 `-Wdeprecated-copy-with-user-provided-copy`；消费方在严格档（`-Werror`）执行 `cxx14::reverse_iterator<int*> a = ..., b = ...; a = b;` 或 `ostream_iterator` 赋值即编译失败。标准强制可观察语义（同型赋值应可用、平凡、noexcept）被宿主诊断破坏；现代 libstdc++ 15 已显式默认化（`stl_iterator.h:205`、`stream_iterator.h:239`）。
- **修前实证**：C++14 消费方 `a = b` 在两编译器严格档触发弃用告警并在 `-Werror` 下失败；trait 检查显示两适配器赋值侧 `is_copy_assignable=1`、`is_trivially_copy_assignable=1`、`is_nothrow_copy_assignable=1`（隐式赋值语义本已正确，问题在声明/诊断）。
- **修复**（`include/cxx14/iterator/iterator.hpp`，+24 行，2208→2232 行）：
  - `reverse_iterator`（:657-660）：`#if CXX14_TT_CXX11` / `reverse_iterator& operator=(const reverse_iterator&) = default;` / `#endif`；
  - `ostream_iterator`（:1605-1608）：同型 `ostream_iterator& operator=(const ostream_iterator&) = default;`。
  - 语义等价说明：显式默认化后与隐式逐成员赋值一致——平凡、noexcept、逐成员复制（底层迭代器 / 流指针 + 分隔符串）；不改变 1.1.5（拷贝构造非 noexcept/非平凡）与 1.1.6（`istream_iterator` 平凡拷贝构造、非 constexpr 面）任何结论。C++98 不声明：隐式逐成员赋值天然平凡/noexcept/无该诊断；`CXX14_TT_CXX11` 为 `detail/platform` 只读宏，与容器既有先例同型。
- **修后验证**：
  - 消费方严格档 C++14：g++/clang++ `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 编译运行 rc=0、0 告警；`reverse_iterator` 链式赋值 `(at_third = at_end) = at_begin`、跨 const 转换赋值正确（解引用值 20/40 等）；`ostream_iterator` 分隔符随对象复制（输出 `"7,8,9,10,"`）。
  - 新增 `tests/cxx14/iterator/iterator_cxx14_copy_assign_test.cpp`（152 行 / 3 TEST）：3/3 PASS ×2 编译器（严格档、0 告警）；`static_assert` 锁定两适配器赋值三 trait、拷贝构造非平凡/非 noexcept、`istream_iterator` 平凡拷贝构造，以及宿主 std 同型赋值对拍。
  - C++98：`tests/unit/iterator/special_members_test.cpp` 增 ostream 同型赋值运行用例（`output_first = output_delimited; *output_first = 6;` 期望 `"56,"`）与 front_insert/ostream/ostreambuf `is_copy_assignable` 断言；unit 15 TU / 80 TEST PASS ×2。
- **不改项**：`istream_iterator` 为隐式拷贝构造（1.1.6 删除手写拷贝以保平凡），无 `-Wdeprecated-copy` 问题，不补 `= default`；`istreambuf_iterator` 拷贝赋值隐式可用（GCC 6.4 无显式声明），保持；不新增接口/宏/成员。

### 非 P0 的声明边界（已锁定，不改实现）

- `next`/`prev` 默认 `__n = 1`（`iterator.hpp:569/:580`）与 GCC 6.4 `bits/stl_iterator_base_funcs.h:205-206/:217-218` 一致；`advance` **无**默认实参（`:555` vs `:194`）——负向 #14 锁定不得擅自添加；2-TU 用例验证默认实参跨 TU 行为一致。
- 流迭代器模板默认实参（`istream_iterator<T, char, char_traits<char>, ptrdiff_t>` :1451-1452、`ostream_iterator<T, char, char_traits<char>>` :1559-1560、`istreambuf_iterator<CharT, char_traits<CharT>>` :1636-1637、`ostreambuf_iterator<CharT, char_traits<CharT>>` :1772-1773）与 GCC 6.4 `bits/stream_iterator.h:47-49/:152-154`、`iosfwd:125-128` + `bits/streambuf_iterator.h:50/:216` 一致；2-TU 用例覆盖默认模板实参。
- 公开面 `using` 仅 2 条指定声明（:84-85），与 GCC 6.4 的 `std` 命名空间内声明不同域（库自身命名空间 `cxx14`），不引入 `using namespace std`；负向 #15 锁定。

## 4. 测试变更

| 文件 | 变更 | 内容/计数 |
|---|---|---|
| `tests/cxx14/iterator/iterator_cxx14_copy_assign_test.cpp` | 新增 | 152 行 / 3 TEST / 3 `// CONTRACT: iterator:44`：`ReverseIteratorAssignmentIsTrivialAndUsable`、`OstreamIteratorAssignmentCopiesStreamAndDelimiter`、`AllAdaptersAreCopyAssignableAndNothrow` |
| `tests/cxx14/iterator/iterator_cxx14_linkage_shared.hpp` | 新增 | 96 行；`AddressTable` 33 字段 + tu2 调用声明 |
| `tests/cxx14/iterator/iterator_cxx14_linkage_test.cpp` | 新增 | 259 行 / 4 TEST / 5 标记（#41×2、#42、#43×2）：`InlineFunctionTemplatesShareOneAddressAcrossTUs`、`ComparisonOperatorTemplatesAreInlineAcrossTUs`、`DefaultArgumentsAndTemplateDefaultsAcrossTUs`、`GenericAlgorithmsUseOnlyPublicIteratorInterface` |
| `tests/cxx14/iterator/iterator_cxx14_linkage_test_tu2.cpp` | 新增 | 104 行；第二 TU 地址表/默认实参/泛型调用实现（`<stem>_test_*.cpp` 自动链接，不改 CMake） |
| `tests/unit/iterator/special_members_test.cpp` | 扩展 | +14 行：`StreamIteratorCopySemantics` 增 ostream 同型赋值运行用例；`CopyableNoDeletedMembers` 补 front_insert/ostream/ostreambuf `is_copy_assignable` |
| `tests/negative/iterator/neg_iterator_advance_requires_count.cpp` | 新增 | 22 行；`// NEG-STD: c++14`；`cxx14::advance(__p)` 单参须失败；`NEG-LINE` 定位 |
| `tests/negative/iterator/neg_iterator_global_std_leak.cpp` | 新增 | 22 行；`// NEG-STD: c++14`；非限定 `iterator_traits<int*>` 须失败；`NEG-LINE` 定位 |

- cxx14：6 TU/21 TEST → **8 TU/28 TEST**；unit：15 TU/80 TEST（不变，内部 +14 行断言）；regression：2 TU（未改，ctest 全过）；负向：13 → **15** 条。
- 新测试到契约行映射（与契约 §14.3 一致）：#41 → 链接地址一致（函数模板/运算符模板）；#42 → 默认实参/模板默认实参；#43 → 可见性/无隐藏友元；#44 → 适配器拷贝赋值。
- 负向语义：`run_negative_tests.py` 只做 `-c` 编译；链接期问题（重复符号/跨 TU 地址不等）无法用该工具表达，改以 2-TU 正向测试 + `nm` 符号探针锁定（见 §5）。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **P1 = 0**：无需要修复或新登记的 P1 实现缺陷；以下为边界登记（B/C）。
- **B-1（C++98 语言边界）**：C++98 无 `= default`/`inline` 变量/`extern template` 等语法。适配器拷贝赋值在 C++98 不声明（隐式逐成员赋值等价：平凡/noexcept/无 `-Wdeprecated-copy`）；`CXX14_TT_CXX11` 守卫（`detail/platform` 只读宏）与容器先例同型。C++98 目标下 15 unit TU/80 TEST 全过。
- **B-2（宿主诊断差异，非标准语义）**：GCC>=9 / Clang 的 `-Wdeprecated-copy`/`-Wdeprecated-copy-with-user-provided-copy` 是宿主实现诊断，GCC 6.4 无该告警且隐式赋值语义相同；显式默认化后两编译器严格档 0 告警。其它编译器/平台未实机，留待三机矩阵；本模块不声称已跨编译器全覆盖。
- **B-3（链接期负向的不可表达性）**：`run_negative_tests.py` 仅 `-c`（无链接步骤），无法把「强符号重复定义 / 跨 TU 地址不等」写成负向；改以 2-TU 地址一致（33 字段）+ `-O0 nm` 强/弱符号计数作为正向锁定，并登记该覆盖边界。
- **B-4（模板默认实参的声明位置）**：GCC 6.4 `bits/streambuf_iterator.h:50/:216` 定义处不写 `_Traits` 默认，由 `iosfwd:125-128` 前向声明提供；我方单头内联定义直接带默认（同标准/GCC 有效语义），无需 `iosfwd` 前置；2-TU 用例锁定类型与调用一致。
- **C 类**：C++98 不支持 `[[...]]`/`= default` 等 1.1.9 新语法（已由 `CXX14_TT_CXX11` 与既有宏口径覆盖，不新增公开 API）；`std::iterator` 基类缺失（既有 D 类，1.1.8 负向 #1 锁定）不变；无 `thread_local`/对齐相关新项（1.1.8 §13 结论保持）。
- **既有结论不回退**：1.1.5（拷贝构造非 noexcept/非平凡）、1.1.6（`istream_iterator` 平凡拷贝构造/constexpr 面）、1.1.7（virtual/override/final）、1.1.8（over-aligned/TLS/属性；无库改动）均保持；新增用例以 `static_assert` 复核。

## 6. P2 与契约/报告同步

- **契约** `docs/test-contract/iterator.md`（355 → 414 行；`+59/−10` 量级，以 diff 为准）：
  - §0：公开头 2208→2232 行；测试目录 cxx14 6 TU/21 TEST→8 TU/28 TEST、负向 13→15；契约维护/完成状态行加 1.1.9（P0 1 项已修、44 行、2-TU、新负向、报告链接）；A/B/C/D 计数 **A 38 / B 3 / C 2 / D 1（44 行）**。
  - §1：新增 **#41–#44**（均 A 类；#44 附 B 类边界注记）：#41 inline/链接与 ODR、#42 默认实参/模板默认实参、#43 using 声明与无隐藏友元依赖、#44 迭代器适配器拷贝赋值（C++11+ 显式默认化）；并加 1.1.9 复核注记。
  - §3：标题 13→15 条；新增 #14 `advance` 无默认实参（C 类边界锁定）、#15 无 std 命名空间泄漏（A 类可见性）；运行行 15/15。
  - §6：第 14 条登记 `-Wdeprecated-copy` 修复（A + B 边界）。
  - §7：验收清单计数/新增 1.1.9 项更新。
  - §14：新增 1.1.9 声明/链接/ODR 章节（审计结论、改动、测试映射、真实验证、未执行）；§13 1.1.8 历史记录保留不动。
  - 契约标记：185 个/13 文件 → **193 个/15 文件**；A/B 接口契约行 41（44 − C 2 − D 1）。
- **报告**：本文件（`docs/验证/1.1.9/iterator.md`，新增）。
- **1.1.9 README/索引** 由 lead/收口 worker 维护，本轮未改；未改 CMake（2-TU 自动收拢规则已由 `tests/CMakeLists.txt` 支持，链接 ctest 已实测）。

## 7. 验证命令与结果（真实执行）

环境：g++ 15.2.0（Ubuntu 15.2.0-16ubuntu1）、clang++ 22.1.2（Ubuntu clang 22.1.2）、CMake（Ninja 生成器）、x86_64 Linux；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`；独立路径 `/tmp/w118b6-recover/iter`（证据）与 `/tmp/w118b6-recover/iter/cmake-build`（独立构建）。执行时间 2026-12-23 09:05–09:10（+08:00；重建工作区复测，首轮 2026-12-22 17:50–18:20 结果一致）。

| 验证 | 命令 | 结果 |
|---|---|---|
| 严格档 cxx14（g++） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include <TU(s)> <gtest14.a> -o <bin> && <bin>` | 8 TU / 28 TEST 全 PASS、0 告警（旧 6 TU/21 + copy_assign 3/3 + linkage 4/4 各自复跑） |
| 严格档 cxx14（clang++） | 同上 `clang++` | 8 TU / 28 TEST 全 PASS、0 告警 |
| 严格档 unit C++98（g++/clang++） | `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`，15 TU 链接 gtest98 运行 | g++ **15/15 TU / 80 TEST PASS**；clang++ **15/15 TU / 80 TEST PASS**（含 `special_members_test` 7/7） |
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module iterator --cxx g++` | **15/15 PASS**（FAIL 0；#14/#15 实测失败原因正确） |
| 负向（clang++） | `python3 tools/run_negative_tests.py --repo . --module iterator --cxx clang++` | **15/15 PASS**（FAIL 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module iterator` | **5/5 PASS**（FAIL 0；A/B 契约行 41、B 边界行 0、标记 193 个/15 文件） |
| 测试纯度 | `python3 tools/test_purity.py --repo . --module iterator --gate` | **16/16 PASS**（FAIL 0；R1–R16 全 0） |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1130 derived=68 self=1062 bad=0`（重建后全仓快照；首轮为 1120） |
| 独立 CMake/Ninja | `cmake -S . -B /tmp/w118b6-recover/iter/cmake-build -G Ninja -DCMAKE_BUILD_TYPE=`；`ninja -j4 <25 iterator 目标>`；`ctest -L iterator --output-on-failure` | configure rc=0；构建 rc=0；**25/25 PASS**（8 cxx14 + 15 unit + 2 regression；0.24 s） |
| 多标准头 | `-std=c++98/11/14/17/20` × g++/clang++，`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -c` 编译 `#include <cxx14/iterator/iterator.hpp>` | **10/10 rc=0** |
| 符号/ODR 探针 | `-std=c++14 -O0 -c` 10 个公开实体取函数指针；`nm -C` 过滤 `cxx14::` | 强符号 `T/t/D/B` **0**；弱符号 `W` g++ 22 / clang++ 19 |
| 格式 | `git diff --check -- include/cxx14/iterator tests/cxx14/iterator tests/unit/iterator tests/negative/iterator docs/test-contract/iterator.md docs/验证/1.1.9/iterator.md` | rc=0 |

- 关键原始输出摘录：`g++/clang++` 严格档新测试 `[  PASSED  ] 3 tests.`（copy_assign）、`[  PASSED  ] 4 tests.`（linkage）；ctest `100% tests passed, 0 tests failed out of 25`；`check_contract_refs`: `契约文件：1 个；A/B 接口契约行：41 条；B 边界行：0 条；契约标记：193 个（15 个文件）`；负向 `小结：15 项，FAIL 0 项`；纯度 `小结：16 项，FAIL 0 项`。

## 8. 跨模块风险与遗留

- **MSVC 测试可移植性（非库 P0）**：2-TU 用例原用 `&cxx14::operator==<int*, int*>` / `<char, std::char_traits<char>>` 取址；MSVC 下这些显式模板实参同时匹配 `queue<_Tp,_Seq>::operator==`，实例化 `queue<int*, int*>` 触发 `queue.hpp:103` C2825 等硬错（GCC/Clang 容忍）。改为 `&cxx14::operator==`，由 `AddressTable` 字段函数指针类型消歧；库 `iterator.hpp` 不改。
- **并发编辑（已消解）**：首轮（2026-12-22）期间其它 worker 并发修改 `concurrency`、`container`、`functional`、`smart_ptr` 等；`detail/container/functional_hash.hpp` 一度在 C++98 严格档因 `__hash_primary(__hash_primary &&)` 缺 `CXX14_TT_CXX11` 守卫而失败（非本模块写域，本模块未碰）；对方于 18:07:40 修复后本模块 15/15 unit TU 重跑通过。2026-12-23 工作区重建后全量重跑：15/15 unit TU 一次通过，无并发失败；最终 ctest 25/25 通过。该文件归属 `container`/`functional` worker，登记供 lead 复核。
- **跨模块依赖**：无新增。iterator 仅经公开头依赖宿主 `<iterator>/<iosfwd>/<ostream>/<istream>/<valarray>` 等；2-TU 测试使用宿主 `std::vector`/`std::valarray`/`std::istringstream`/`std::ostringstream` 只作容器/流环境。
- **遗留/交接**：三机矩阵（Win11/MSVC、macOS/Clang、CentOS 6/GCC 4.4）与 GCC 6.4 实机由 lead 收口时统一执行；本机未跑全量 ctest（仅 iterator 标签 25 项）；覆盖率门禁未跑（本轮不改库接口面，新增行为由 trait `static_assert` + 运行用例覆盖）；`docs/验证/1.1.9/README.md` 索引项由 lead/收口 worker 更新。
- **风险等级**：低。唯一库改动为 C++11+ 档两行 `= default`（带 `CXX14_TT_CXX11` 守卫），对 C++98 零行为变化，对 C++14 仅消除宿主弃用诊断并维持原有平凡/noexcept 语义。

## 9. 未执行声明与结论

- **未执行**：Win11/MSVC、macOS、CentOS 6 / GCC 4.4 三机实机与 GCC 6.4 实机编译运行；全模块/全量 ctest 与集成、回归大矩阵（仅 iterator 标签 25 项在本机独立构建中跑过；regression 2 项包含在 25 项内）；`coverage_report.py` 覆盖率门禁；链接期负向用例（工具仅 `-c`，以 2-TU + `nm` 正向替代）；libc++ 对照；`iosfwd` 与 `<valarray>` 之外的宿主实现差异。
- **已执行声明**：本报告所有数字与结论均来自上述本机真实命令输出（2026-12-23 重建工作区复测；2026-12-22 首轮结果一致）；未执行项不虚构结果，均列为交接/三机收口范围。
- **结论**：iterator 1.1.9 声明/链接/ODR 审查通过——**P0 = 1（P0-1 已修并验证）、P1 = 0、P2 = 4**；公开面声明/链接与 GCC 6.4 及标准强制语义一致；契约 44 行、cxx14 8 TU/28 TEST、unit 15 TU/80 TEST、负向 15 条、ctest 25/25、严格档双编译器全绿；无新增跨模块风险，遗留仅为三机/GCC 6.4 实机与覆盖率/全量矩阵收口。
