# tuple 模块 1.1.9 审查报告（声明 / 链接 / ODR）

| 项目 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.9 声明与链接 / ODR（静态数据成员定义、内部链接、2-TU 链接一致、链接期边界） |
| 模块 | tuple（公开头 `include/cxx14/tuple/tuple.hpp` 1 个；`include/cxx14/detail/tuple/**` 无） |
| 任务 | task-226（worker w118b-4） |
| 分支 / 基线 | `ver119/integration` @ `1df01f22`（1.1.8 收口后；工作区 2026-12-23 重建后重放/复验） |
| 审查日期 | 2026-12-23 |
| 结论 | **P0 = 0；P1 = 1（`BUG-TUPLE-010`，模块内已修）；P2 = 2 类**；B 边界 K14/K15；C/D 不变 |
| 测试 | unit 14 主 TU（+1 辅助 TU）/ 92 TEST；cxx14 9 TU（+1 辅助 TU）/ 37 TEST；负向 26；回归 4 TU |
| 验证 | 新测试 g++ 15.2.0 / clang++ 22.1.2 严格档 4/4 PASS；负向 26/26 × 2 编译器 PASS；`ctest -L cxx14_module_tuple` 27/27 PASS；契约/purity/platform/layer/api/install 门禁 PASS；2-TU 探针矩阵（外部） |
| 文件清单 | `include/cxx14/tuple/tuple.hpp`（+10 行）；`docs/test-contract/tuple.md`；`tests/cxx14/tuple/tuple_cxx14_odr_link_test.cpp` + `_tu2.cpp`；`tests/unit/tuple/odr_link_test.cpp` + `_tu2.cpp`；`tests/negative/tuple/neg_cxx14_tuple_size_value_read_only.cpp`、`neg_cxx14_piecewise_construct_read_only.cpp`；本报告 |
| 独立构建 / 验证目录 | 构建 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/build`；gtest `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/gtest_gcc`、`gtest_clang`；探针 `.../scratch/probes`（工作区外） |

## 0. 结论摘要

| 等级 | 数量 | 内容 |
|---|---|---|
| P0 | 0 | 公开 API 无声明/链接/ODR 缺陷：公开 2-TU ODR 探针 16/16 PASS（修复前已通过），无重复强符号、无缺定义公开实体、无 `using` 泄漏/hidden friend/`extern` 残留 |
| P1 | 1 | `BUG-TUPLE-010`：`cxx14::detail::__tuple_occurrences<...>::value` 两特化缺类外定义，直接 odr-use 链接失败（pre 8/8 LINKFAIL → post 8/8 PASS）；模块内补 2 条定义（+10 行），按既有 `BUG-TT-016` 口径修复 |
| P1-B | 1 | K14：detail 内部名不属公开契约面（R14 禁测试引用；detail 链接行为仅外部探针/报告锁定）；链接期负向不可表达（负向脚本仅 `-c` 编译失败）；`__tuple_occurrences` 属实现细节，不承诺跨工具链/跨版本 ODR 稳定性 |
| P2 | 2 类 | ① 新增 2-TU ODR 正向测试（cxx14 4 TEST + unit 4 TEST，共 20+20 标记）；② 新增 C++14 负向 2 条（#25/#26 只读静态成员赋值）；契约计数/§14 与报告同步 |
| C | 0 | 无新增 C 类未验证项（GCC 6.4 实机/`-m32` 运行等列 §7 未执行声明，均非本轮新增契约承诺） |
| D | 0 | 无新增 D 类 |

一句话：**公开面 ODR 零缺陷；唯一 P1 是内部探针 `__tuple_occurrences::value` 的类外定义缺失（已修并登记 K14 边界）。**

## 1. 范围、口径与基线

- **审查范围**：`include/cxx14/tuple/tuple.hpp`（4450 行；`include/cxx14/detail/tuple/**` 不存在）。按「接口属性审查范围.md §6」逐项：静态数据成员类外定义（公开 `integral_constant` 载体 + `ignore`/`piecewise_construct` + 内部探针）、`value`/`npos` 等 ODR、`using` 别名模板/泄漏、hidden friend、`extern`/`extern "C"`/`extern template`/显式实例化、匿名 namespace、默认实参、`inline`/`constexpr` 函数、C++14 属性消费点、`tuple_size`/`tuple_element` cv 特化、与 GCC 6.4 对照。
- **基线**：`ver119/integration` @ `1df01f22`（1.1.8 收口）；期间工作区于 2026-12-23 08:39 被外部重置为 1.1.8 干净树，本模块按上下文重放后全部复验（详见 §9）。
- **口径**：`interface_audit_scope §6` P 分级；GCC 6.4 为唯一参照（`third_party/gcc-6.4/`）；宿主 std 仅作标准强制可观察语义补充；`docs/铁面测试规范.md` R1–R16（R14 禁止测试引用 `cxx14::detail`）。
- **基线事实（1.1.8）**：`tuple.md` 46 行矩阵（A28/B15/C1/D2）；unit 13 TU/88 TEST；cxx14 8 TU/33 TEST；负向 24；报告 `docs/验证/1.1.8/tuple.md`。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据

1. **静态成员与环境扫描**（grep + 逐行核对，`tuple.hpp` 4440 行基线）：
   - 静态数据成员：`__tuple_occurrences<null_type, _Tp>::value` 与 `<typelist<_H,_Tail>, _Tp>::value`（`cxx14::detail`，:794 / :800，仅类内声明）；`piecewise_construct`（:118-121，`static CXX14_DETAIL_CONSTEXPR const piecewise_construct_t`，内部链接）；`ignore`（:3475，`static CXX14_DETAIL_CONSTEXPR const _Swallow_assign`，内部链接）；无其它公开 static data member（`tuple_size::value` 经 `integral_constant` 载体，定义在 `type_traits/type_traits.hpp`）。
   - `friend` 0、`inline` 0、`extern` 0、`extern "C"` 0、`extern template` 0、匿名 namespace 0、公开 `using` 0、`CXX14_ALIGNAS`/`CXX14_ALIGNOF` 0、`thread_local`/`__thread` 0。
   - 匿名 enum 0；`CXX14_DETAIL_*` 仅头内消费；`tuple_cat` 0~8 元上限与 `get` 越界 SFINAE/`static_assert` 既有限制不变（K5/K6）。
2. **公开 2-TU ODR 探针**（外部探针 `scratch/probes/pub_tu1.cpp` + `pub_tu2.cpp`，不落仓内测试——R14 禁 `cxx14::detail` 引用，公开面则可以放仓内，见 §4）：对 `tuple_size<tuple<int,char,long>>::value`（取址 + `const&` 绑定）、0 元 `tuple_size<tuple<>>::value`、`cxx14::get<0>` 实例化、`make_tuple<int,char>` 实例、以及 `ignore`/`piecewise_construct` 同 TU 同址与跨 TU 互异做链接与运行断言。
   - 矩阵：g++ 15.2.0 / clang++ 22.1.2 × `-std=c++98`/`-std=c++14` × `-O0`/`-O2` × 修复前/后 = **16/16 PASS**（修复前已全绿 → 公开面无 ODR 缺口）。
3. **内部 detail 2-TU 探针**（外部探针 `scratch/probes/det_tu1.cpp` + `det_tu2.cpp`；`__tuple_occurrences<typelist<int,char,long>, int>::value == 2`、`<null_type, int>::value == 0` 取址/`const&` 绑定）：
   - 修复前：g++/clang++ × c++98/c++14 × -O0/-O2 = **8/8 链接失败**，每链接 2 个 `undefined reference to cxx14::detail::__tuple_occurrences<...>::value`（两 TU 各一份）。
   - 修复后：**8/8 PASS**（输出 `det=20 bad=0`）。
4. **宿主 std 形状对照**（`std_tu1/std_tu2`，g++/clang++ `-std=c++14 -O2`）：`ignore`/`piecewise_construct` 跨 TU 地址不同（`ignore_same_tu=0 piecewise_same_tu=0`），与本库内部链接常量一致；`std::tuple_size<std::tuple<int,char,long>>::value` 经 `std::integral_constant` 同址跨 TU。
5. **GCC 6.4 对照**：
   - `tuple_size<tuple<_Elements...>> : public integral_constant<std::size_t, sizeof...(_Elements)>`（`tuple:1242-1244`）→ 本库经 `variadic/typelist.hpp` 的 `tuple_size<tuple<...>> : integral_constant<size_t, ...>` 同载体；
   - `const _Swallow_assign ignore{};`（`tuple:1564`）与 `constexpr piecewise_construct_t piecewise_construct = piecewise_construct_t();`（`bits/stl_pair.h:75-79`）→ 内部链接常量，与本库 `static const` 同形；
   - GCC 内部无公开 `value` 可 odr-use 缺口；本库唯一缺口在 detail 探针（非公开面）。
6. **cv 特化**：`tuple_size<const/volatile/cv TL>` 与 `tuple_element<I, const/volatile/cv TL>` 由 `variadic/typelist.hpp:108-160` 泛化偏特化转发（`tuple_size<const tuple<...>>` 命中 `tuple_size<const TL>` → `tuple_size<tuple<...>>`）；`tuple_element` 越界负向既有。

### 2.2 逐项结论

| 审计项 | 结论 | 证据 |
|---|---|---|
| 公开 `value` / `tuple_size` ODR | 无缺陷 | 公开 2-TU 探针 16/16 PASS（pre/post） |
| 公开 `value` 实体唯一性 | 跨 TU 同址（integral_constant 载体） | 2-TU 探针 + 仓内 `PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs`、`ConstReferenceBindingsLinkToSingleDefinition` |
| 内部探针 `__tuple_occurrences::value` | **P1：缺类外定义（已修）** | detail 2-TU 探针 pre 8/8 LINKFAIL → post 8/8 PASS；`BUG-TUPLE-010` |
| `ignore` / `piecewise_construct` | 内部链接（每 TU 独立），符合标准/GCC 6.4 | 2-TU 探针（同 TU 同址、跨 TU 互异）+ 宿主 std 对照 |
| `using` 别名 / hidden friend / `extern` 等 | 0 处 | grep 扫描（§2.1） |
| 默认实参 / 属性 / TLS 消费点 | 无新增；1.1.8 K10–K13 保持 | grep + 既有 1.1.8 测试 |
| 重复强符号 | 无 | 单 TU 编译目标符号表仅 `f()`；2-TU 链接无重复定义 |

## 3. P1 判定与修复

### 3.1 P0 判定 = 0

公开 API 在声明/链接/ODR 三面均无缺陷：2-TU 公开探针 16/16 修复前即通过；`tuple_size`/`tuple_element` 的 `value`/`type` 实体由标准载体提供；无重复强符号、无公开缺定义；`using`/friend/`extern`/匿名 namespace 扫描为 0。因此公开面不构成 P0。内部 detail 名的直接 odr-use 虽可链接失败，但 detail 不属公开契约面（R14 禁止测试引用；§6.4 约束）且公开 API 当前均经 `integral_constant` 中转/常量表达式消费 —— 定为 P1 而非 P0，与 1.1.8 `BUG-TT-016` 同口径。

### 3.2 P1 = 1：`BUG-TUPLE-010`（已修）与 K14 边界

- **缺陷**：`cxx14::detail::__tuple_occurrences<null_type, _Tp>::value`（:794）与 `<typelist<_H, _Tail>, _Tp>::value`（:800）为 `static const ::std::size_t value = ...;`，无类外定义；对它们取址/绑定 `const&`/以非常量表达式上下文 odr-use 时链接期未定义（GCC 6.4 同型探针若仅常量表达式使用不触发；本库 1.1.8 起补了 `is_pointer_formable` 等同类定义，本处漏补）。
- **修复**（`tuple.hpp:826-832`，+10 行）：补 `const ::std::size_t __tuple_occurrences<null_type, _Tp>::value;` 与 `const ::std::size_t __tuple_occurrences<typelist<_H, _Tail>, _Tp>::value;` 两条类外定义（含 4 行注释），不改变公开布局/ABI/行为。
- **验证**：detail 2-TU 探针 pre 8/8 LINKFAIL → post 8/8 PASS（`det=20 bad=0`）；公开 2-TU 探针 16/16（post 保持）；新仓内 2-TU 测试 4 目标 4/4 PASS。
- **K14 边界**：detail 内部名不属公开契约面，R14 禁止 tests 引用，故仓内 2-TU 测试只锁公开面，detail 链接行为由外部探针与本报告锁定；链接期负向不可表达（负向脚本只跑 `-c` 编译失败）；`__tuple_occurrences` 为实现细节，不承诺跨工具链/跨版本 ODR 稳定性。

## 4. 测试变更

- **新增 C++14 2-TU ODR 测试**（`tests/cxx14/tuple/`，源文件级 `-std=c++14`）：
  - `tuple_cxx14_odr_link_test.cpp`（301 行；4 TEST；2 个 tuple-first 平凡/可默认构造 `static_assert`（1.1.9 F1）；20 标记 K14/K15；79 EXPECT/ASSERT）；`tuple_cxx14_odr_link_test_tu2.cpp`（122 行，辅助 TU，gtest 自动链接）。
  - TEST：`PublicStaticMembersAndHelperAddressesAreSingleAcrossTUs`、`ConstReferenceBindingsLinkToSingleDefinition`、`FactoryAccessCompareAndSwapWorkAcrossTUs`、`DistinctEntitiesAndInternalLinkageObjectsStayDistinct`。
- **新增 C++98 单元 2-TU ODR 测试**（`tests/unit/tuple/`，`-std=c++98`，无 std oracle）：
  - `odr_link_test.cpp`（276 行；4 TEST；20 标记 K14/K15；77 EXPECT/ASSERT）+ `odr_link_test_tu2.cpp`（118 行；辅助 TU，命名 `<stem>_test_*.cpp` 自动链接，不改 CMake）。
  - TEST 同名四件：跨 TU 取址/`const&` 绑定同址、内部链接对象跨 TU 互异、工厂/访问/比较/交换实例跨 TU 可用、`tuple<>` 0 元 `value==0`。
- **新增负向 2 条**（`tests/negative/tuple/`，均 `NEG-STD: c++14`）：
  - `neg_cxx14_tuple_size_value_read_only.cpp`（#25）：`cxx14::tuple_size<cxx14::tuple<int,char> >::value = 5;` → g++ `assignment of read-only variable ...` / clang++ `cannot assign to variable 'value' with const-qualified type ...`；
  - `neg_cxx14_piecewise_construct_read_only.cpp`（#26）：`cxx14::piecewise_construct = cxx14::piecewise_construct_t();` → g++ `assignment of read-only variable ...` / clang++ `cannot assign to variable 'piecewise_construct' with const-qualified type ...`。
- **兼容性修正**：unit 主 TU 的 `static_cast<::std::size_t>` 在 C++98 触发 `<::` digraph 错误 → 改为 `static_cast< ::std::size_t>`（7 处），g++/clang++ C++98 均通过。
- 计数：unit 13→14 主 TU（+1 辅助 TU）/ 88→92 TEST；cxx14 8→9 TU（+1 辅助 TU）/ 33→37 TEST；负向 24→26。历史测试零改动。

## 5. B 类边界登记

| 编号 | 边界 | 登记位置 |
|---|---|---|
| K14 | detail 内部名（`__tuple_occurrences`）不属公开契约面：R14 禁 tests 引用；detail 链接行为仅外部探针/报告锁定；链接期负向不可表达；`BUG-TUPLE-010` 已模块内修复（类外定义），不承诺跨工具链/跨版本 ODR 稳定 | `tuple.md` §1 K14、§7.2、§14.2 |
| K15 | `ignore`/`piecewise_construct` 为内部链接常量，每 TU 各一份（跨 TU 地址不同，GCC 6.4 同形）；`tuple_size::value` 经 `integral_constant` 跨 TU 同址；`tuple_element` cv 转发由 `variadic/typelist.hpp` 提供 | `tuple.md` §1 K15、§7.2、§14.3 |

## 6. P1/P2 与文档交接

- **P1**：`BUG-TUPLE-010` 已修；K14 边界登记。**P2**：2-TU 测试（cxx14+unit）、2 条 C++14 负向；契约 `tuple.md` 更新（§0 计数、§1 行与 K14/K15、§3 #25/#26、§6 1.1.9 平台行、§7.2/§7.3、§8 清单、§14 新增 1.1.9 章节）；报告即本文件。
- 契约计数：`48` 行（A28 / B17 / C1 / D2；A/B 45；K10–K15）；契约标记 141 个 / 16 文件；负向 26；`ctest -L cxx14_module_tuple` 27 项（unit 14 + regression 4 + cxx14 9）。
- **跨模块交接**：`check_test_includes.py --repo .` 全仓报 2 条 FAIL，均在 `tests/cxx14/functional/functional_cxx14_decl_link_test_tu4.cpp:15`（`cxx14/functional/result_of.hpp`）与 `tu5.cpp:15`（`cxx14/functional/reference_wrapper.hpp`），非 tuple 写域；已回报 lead（functional 写域）。tuple 相关 0 违规。`docs/验证/1.1.9/README.md` 暂缺（T1/lead 维护）；`docs/验证/1.1.9/type_traits.md` 已存在。
- 环境注意：本轮工作区 2026-12-23 08:39 被外部重置（旧 `ver119/integration` 树未提交改动丢失），本模块全部改动已重放并复验；`/tmp` 在两次会话间被清空，故 gtest/构建/探针统一放在 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/`（工作区外）；同机命令用 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、`-j2`。

## 7. 验证命令与结果（真实执行）

| 项 | 命令 | 结果 |
|---|---|---|
| 新 2-TU 测试（C++14） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -Ithird_party/googletest/include tests/cxx14/tuple/tuple_cxx14_odr_link_test.cpp tests/cxx14/tuple/tuple_cxx14_odr_link_test_tu2.cpp -L<gtest_gcc> -lgtest_main -lgtest -o out/tt_cxx14_g`（clang++ 同） | 编译 rc=0、0 告警；运行 **4/4 PASS**（g++）；**4/4 PASS**（clang++） |
| 新 2-TU 测试（C++98 unit） | `g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/unit/tuple/odr_link_test.cpp tests/unit/tuple/odr_link_test_tu2.cpp -L<gtest_gcc> -lgtest_main -lgtest`（clang++ 同） | 编译 rc=0、0 告警；运行 **4/4 PASS** × 2 编译器 |
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module tuple --cxx g++` | **26 项 PASS、FAIL 0**（1.1.8 历史 24） |
| 负向（clang++） | 同上 `--cxx clang++` | **26 项 PASS、FAIL 0** |
| 独立 CMake/ctest | `cmake`（Debug，集成树）+ 只构建 tuple 27 目标（`-j2`，0 warning/0 error）+ `ctest -L cxx14_module_tuple -j2` | **27/27 PASS**（unit 14 + regression 4 + cxx14 9）；日志 `.../build.tuple_build.log`、`.../ctest_tuple.log` |
| 2-TU ODR 探针矩阵 | 外部探针（`scratch/probes/`）：公开 16 配置 / detail 8 配置 / 宿主 std 4 配置 | 公开 **16/16 PASS**（pre/post）；detail pre **8/8 LINKFAIL** → post **8/8 PASS**（`det=20 bad=0`）；std `ignore_same_tu=0 piecewise_same_tu=0` |
| 契约门禁 | `flock ... -c 'python3 tools/check_contract_refs.py --repo . --module tuple'` | **5/5 PASS**；A/B 行 **45**；标记 **141 个 / 16 文件**（修复前幽灵标记 K14/K15 已消除） |
| 纯净度 | `python3 tools/test_purity.py --repo . --module tuple --gate` | **16/16 PASS**（R1–R16 全 0） |
| 测试 include 门禁 | `python3 tools/check_test_includes.py --repo .` | tuple **0 违规**；全仓 FAIL 2 条（functional 写域，见 §6） |
| 平台/层/API/安装 | `platform_guard.py --repo .`；`layer_guard.py --repo .`；`api_guard.py --repo .`；`install_export_guard.py --repo .` | platform **10 项 FAIL 0**；layer **PASS（162 头，0 违规）**；api **PASS**；install **PASS** |
| 许可头 / 空白 | `check_license_headers.py --repo .`；`git diff --check` | license `total=1149 derived=68 self=1081 bad=0`；rc=0 |
| 32 位语法 | `g++/clang++ -m32 -std=c++14 -fsyntax-only`（cxx14 主测试）与 `-m32 -std=c++98 -fsyntax-only`（unit 主测试） | 4/4 **rc=0**（未链接 32 位 gtest） |

**未执行声明**：
- GCC 6.4 实机编译/运行、MSVC/macOS/ARM/其它 32 位平台实机（仅 GCC 6.4 头对照 + 本机 `-m32 -fsyntax-only`）。
- `-m32` 链接与运行（缺 32 位 gtest 静态库；只做 `-fsyntax-only`）。
- coverage 门禁重跑（需覆盖率构建；本轮仅 +10 行类外定义、无新增分支；历史 1.1.8 基线 line 641/641、branch 216/216）。
- 全量 ctest（本机只跑 `cxx14_module_tuple` 27 项；全量以集成实际输出为准）。
- TSan/ASan（本轮无并发/库内存语义改动；2-TU 不涉及线程）。
- 1.1.8 旧报告重跑（`docs/验证/1.1.8/tuple.md` 保持历史记录）。

## 8. 跨模块风险与遗留

1. **functional 写域 include 违规**：`tests/cxx14/functional/functional_cxx14_decl_link_test_tu4.cpp:15` 与 `tu5.cpp:15` 直接 include `cxx14/functional/result_of.hpp` / `reference_wrapper.hpp`（门禁只允许伞头或模块聚合头）→ `check_test_includes.py --repo .` FAIL 2 条；已回报 lead，非 tuple 写域，未改动。
2. **`docs/验证/1.1.9/README.md` 缺失**：T1/lead 文档收口项；`type_traits.md` 已存在。
3. **内部探针 ODR 的仓内覆盖边界**：R14 禁止 tests 引用 `cxx14::detail`，`__tuple_occurrences::value` 只能在外部 2-TU 探针锁定；K14 已登记，后续如需仓内锁定需 lead/T0 调整 R14 或提供公开等价入口。
4. **`ignore`/`piecewise_construct` 跨 TU 地址**：内部链接，属标准/GCC 6.4 语义；若未来有用户把两 TU 的 `&cxx14::ignore` 作同一对象比较会不相等（与 std 一致），已登记 K15。
5. **历史 1.1.8 报告未重跑**：覆盖率/三机口径保持历史记录，本轮只做本机声明/链接复核。
6. **`-m32` 平台矩阵**：只做语法检查；27 项 ctest 未在 32 位机器运行。
7. 旧工作区被外部重置导致 1.1.8 未提交改动丢失（非本模块引入）；本模块改动均已重放，无遗留。
8. **1.1.9 复核 F1（发布前补充）**：`include/cxx14/tuple/tuple.hpp:111-124` 的 `piecewise_construct_t` C++11+ 默认构造由条件形参载体改为 `explicit piecewise_construct_t() = default`，与 utility 侧同口径（C++98 两边仍 `{}`，B4/B5 不变）；`tuple_cxx14_odr_link_test.cpp` 先包含 tuple 后新增 tuple-first `is_trivially_default_constructible`/`is_default_constructible` `static_assert` 2 个（291→301 行），消除“先包含 tuple 再包含 utility”时默认构造非平凡的口径分型；不新增 TU/目标/TEST，负向/契约行数/标记数不变；本机严格档 g++ 15.2.0 / clang++ 22.1.2 2-TU 4/4 PASS（compile/run rc=0）。

## 9. 结论

- tuple 模块 1.1.9 审查收口：**P0 = 0；P1 = 1（`BUG-TUPLE-010`，已修）；P2 = 2 类（已交付）；B 边界 K14/K15；C/D 不变。** 发布前复核 F1：`piecewise_construct_t` C++11+ 默认构造与 utility 同口径改 `= default`，tuple-first `static_assert` 2 个锁定（301 行，计数不变，2-TU 4/4 通过）。
- 公开面（`tuple_size`/`tuple_element`/`value` 实体/`ignore`/`piecewise_construct`）经 16 配置 2-TU 探针与宿主 std 对照确认无 ODR/链接缺陷；唯一缺陷为 detail 探针 `__tuple_occurrences::value` 缺类外定义，已按 `BUG-TT-016` 口径补定义并登记 K14。
- 测试与契约均已同步：unit 14 TU/92 TEST、cxx14 9 TU/37 TEST、负向 26、契约 48 行（A28/B17/C1/D2）/K10–K15、141 标记/16 文件；本机严格档、负向、ctest 27/27、契约/purity/platform/layer/api/install 门禁全绿；未执行项已按 §7 逐条声明。
- 工作区于 2026-12-23 08:39 被外部重置后本模块按上下文重放并全部复验；`/tmp` 易失，后续构建/探针请统一放 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-4/` 并用 `flock`/`-j2`。
