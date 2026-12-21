# 1.1.6 typeindex 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | typeindex（`include/cxx14/typeindex/typeindex.hpp`，唯一公开头，133 行，**本轮未修改**） |
| 参考 | C++14 N4140 [type.index] / [type.index.hash]；GCC 6.4 `third_party/gcc-6.4/include/c++/6/typeindex:52-105`；libstdc++ 15 `/usr/include/c++/15/typeindex:63-123`；libc++ 21 `/usr/lib/llvm-21/include/c++/v1/typeindex:65-90` |
| 结论 | **P0 = 0**（无 constexpr 漏标/多标，无 `auto`/尾置返回类型偏离）；P1-B 无新增（沿用 B1/B2/B3）；P2：新增 C++14 对拍 TU、契约同步、本报告 |
| 测试 | 新增 `tests/cxx14/typeindex/typeindex_cxx14_return_type_test.cpp`（1 TU / 3 TEST / 38 条可执行 `static_assert`（源文件 39 处含 `:226` 注释）/ 10 个契约标记）；`tests/cxx14/typeindex/` 合计 2 TU / 6 TEST |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 3/3 PASS（两编译器 0 告警）；既有 spec TU 3/3 PASS；C++98 探针 PASS；contract/purity/include/license/negative 五项门禁全 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`；g++ 15.2.0 / clang++ 22.1.2）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机运行；1.1.5 报告中的五机数据不在本轮复测范围，本轮结论只基于本机真实执行的命令。

## 1. 审计口径与范围

- 审计对象：`include/cxx14/typeindex/typeindex.hpp`（公开头 1 个；`detail/` 不在公开面）。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准要求 `constexpr`（或实现本可常量求值）却缺失/被静默去掉；标准无 `constexpr` 而实现多标；`auto`/尾置返回类型使公开返回类型与标准/GCC 6.4 不一致；返回类型被简化/改变但不影响 ABI 或语义。
  - **P1-B**：标准无 `constexpr`，但实现依赖宿主扩展或标准档位行为，需登记边界。
  - **P2**：文档（契约/报告）与测试缺口。
- 标准与参考实现事实：
  - C++14 [type.index] 摘要：`type_index(const type_info&) noexcept`；六个比较 `bool operator@(const type_index&) const noexcept`；`size_t hash_code() const noexcept`；`const char* name() const noexcept`；`hash<type_index>` 特化，`size_t operator()(const type_index&) const noexcept`（C++14 标准参数为 `const type_index&`；libc++ 取值 `type_index`，属实现差异，本模块测试不比较该参数签名）。
  - GCC 6.4（`third_party/gcc-6.4/include/c++/6/typeindex:52-105`）：与标准逐项一致，**0 处 `constexpr`、0 处 `auto`/尾置返回类型**；构造非 `explicit`，成员 `const type_info* _M_target`。
  - libstdc++ 15（`/usr/include/c++/15/typeindex`）：同样无 `constexpr`；libc++ 21（`/usr/lib/llvm-21/include/c++/v1/typeindex:65-90`）：C++14 档同样无 `constexpr`，`type_index` 存 `const type_info*`。
- 属性族基线：`type_index` 存 `const type_info*`，构造需 `typeid`（非常量表达式），**不是字面类型**，C++14 标准也不要求其任何成员 `constexpr`；`hash_code()` 还需调用宿主 `type_info::name()` 并循环求长，无法常量求值。故本模块没有 `constexpr` 适配点，未引入 1.1.6 新增平台宏 `CXX14_DETAIL_CONSTEXPR`（`include/cxx14/detail/platform/compiler/constexpr_spec.hpp`），公开头保持 0 改动。

## 2. 规范清单与 API 矩阵

逐接口对照（行号为当前 `include/cxx14/typeindex/typeindex.hpp` 行号；"C++14 档表达" 指 `CXX14_DETAIL_NOEXCEPT` 在 C++14 标准模式展开为 `noexcept`，C++98 档为 `throw()`，见 1.1.5 报告）：

| 接口（契约行） | C++14 标准 / GCC 6.4 形式 | 当前实现 | constexpr 适用性 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|
| `type_index::type_index(const type_info&)`（A1） | 非 `explicit` 构造，`noexcept`，无 `constexpr` | `:65-66` `type_index(const ::std::type_info& __rhs) CXX14_DETAIL_NOEXCEPT : _M_target(&__rhs) { }` | 否：非字面类型，`typeid` 非常量表达式 | 隐式返回 `type_index`；无 `auto`/尾置返回 | 一致 |
| `operator==`（A4） | `bool ...(const type_index&) const noexcept` | `:68-70` | 否 | `bool`，与 GCC 6.4 `:57-59` 一致 | 一致 |
| `operator!=`（A5） | 同上 | `:72-74` | 否 | `bool`，GCC 6.4 `:61-63` | 一致 |
| `operator<`（A6） | 同上 | `:76-78` | 否 | `bool`，GCC 6.4 `:65-67` | 一致 |
| `operator<=`（A7） | 同上 | `:80-82` | 否 | `bool`，GCC 6.4 `:69-71` | 一致 |
| `operator>`（A8） | 同上 | `:84-86` | 否 | `bool`，GCC 6.4 `:73-75` | 一致 |
| `operator>=`（A9） | 同上 | `:88-90` | 否 | `bool`，GCC 6.4 `:77-79` | 一致 |
| `hash_code()`（A10） | `size_t hash_code() const noexcept`，无 `constexpr` | `:92-107`（`::std::size_t`；实现为 `name()` 字节哈希） | 否：标准无要求，且需运行时调用 `type_info::name()` + 循环 | `::std::size_t`，GCC 6.4 `:81-83` | 一致（数值不承诺，B2） |
| `name()`（A11） | `const char* name() const noexcept`，无 `constexpr` | `:109-111` | 否 | `const char*`，GCC 6.4 `:85-87` | 一致 |
| `hash<type_index>::result_type` / `argument_type` | `size_t` / `type_index` | `:123-124`（`::std::size_t` / `type_index`） | — | 与 GCC 6.4 `typeindex:99-100` 一致 | 一致 |
| `hash<type_index>::operator()`（A12） | `size_t operator()(const type_index&) const noexcept` | `:126-128` | 否 | `::std::size_t`，与 GCC 6.4 `typeindex:102-104` 一致 | 一致（参数签名不跨库比较） |

补充核对：

- 公开头全文检索 `auto` / `constexpr` / `decltype` 均为 0 处；`->` 仅出现在 `_M_target->...` 成员访问（`:78,82,86,90,102,111`），无尾置返回类型。
- 六比较、`hash_code()`、`name()` 的 `const` 限定与构造、`hash` 函子的 `const` 限定全部保留；成员指针绑定（无异常规范，精确返回类型）见新 TU 的 `ConstMembersAndHashFunctorBindByExactReturnTypes`。
- `hash<type_index>` 的 `result_type`/`argument_type` 由 C++98 unit 测试覆盖（`tests/unit/typeindex/explicit_implicit_test.cpp:211-212`、`tests/unit/typeindex/special_member_access_test.cpp:196-199`、`tests/unit/typeindex/typeindex_value_category_test.cpp:170-173`、`tests/unit/typeindex/typeindex_test.cpp:179-180`；注意 `tests/unit/type_traits/special_member_access_test.cpp` 仅 73 行、非本处所指）；1.1.6 新 TU 只断言 cxx14 侧 typedef 精确值，不与 `std::hash<type_index>` 的 typedef 比较（跨标准库实现不承诺）。
- 调用侧 `auto` / `decltype(auto)` 推导结果与标准一致：比较→`bool`，`name()`→`const char*`，`hash_code()`→`std::size_t`，`hash<type_index>::operator()`→`std::size_t`（见新 TU 三个 TEST）。
- 标准/GCC 6.4 基线存在、本库未提供的成员（`type_index` 无 `before()`、无 `raw_name()`、无流输出、无默认构造）由负向用例 4/4 锁定，本轮未改动。

## 3. P0 判定与修复

- **P0 = 0，公开头未修改**。逐项理由：
  1. `constexpr`：C++14 标准、GCC 6.4、libstdc++ 15、libc++ 21 均未给 `type_index`/`hash<type_index>` 任何成员 `constexpr`；`type_index` 非字面类型且依赖 `typeid`，无合法常量表达式用法。不存在"标准要求/可常量求值却被静默去掉"的接口；也不存在"标准无而实现多标"的项（当前头 0 处 `constexpr`）。
  2. `auto`/尾置返回：当前头 0 处；所有公开返回类型均显式写出且与标准/GCC 6.4 一致（见 §2）。
  3. 返回类型/`const` 限定：`type_index` 构造、六比较 `bool`、`hash_code()` 与 `hash` 函子 `std::size_t`、`name()` `const char*`，与标准及 GCC 6.4 完全一致；无任何返回类型简化或签名漂移。
- 排除项：`hash_code()` 在 1.1.5 已由"委托宿主 `type_info::hash_code()`"改为 name 字节哈希（BUG-TYPEINDEX-002，混合标准 ODR 修复）；该算法本身不是 constexpr，也不影响返回类型（`std::size_t`），属既有 B2 边界，非 1.1.6 改动。

## 4. P1-B 登记

- **无新增 P1-B**。沿用契约既有边界：
  - B1：内部链接/函数局部类跨 TU 身份由宿主 ABI 决定，本库与宿主 `std::type_info` 行为一致。
  - B2：`hash_code()` 具体数值不承诺与宿主相同，只保证"相等值同 hash、进程内稳定、与 `hash<type_index>` 一致"；新 TU 遵守该口径，不比较 cxx14 与 std 的 hash 数值。
  - B3：`-fno-rtti` 下构造 `type_index` 依赖宿主（GCC/Clang 报错，MSVC 可静态 `typeid`）；与本轮属性族无关，未改动。
- 说明：`CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 档为空、C++14+ 为 `constexpr`（见 `constexpr_spec.hpp`，lead 1.1.6 平台改动）；本模块无适用 API，不构成依赖。

## 5. P2 与测试整改

- 新增 `tests/cxx14/typeindex/typeindex_cxx14_return_type_test.cpp`（352 行，GLOB 自动注册，标签沿用 `cxx14_public;cxx14_std14;cxx14_module_typeindex`）：
  - `static_assert` 38 条可执行（源文件 39 处含 `:226` 注释）：`is_literal_type` 对拍（cxx14 与 std 均非字面类型）、`is_trivially_copyable`/`is_trivially_destructible` 对拍、构造 `is_convertible<const type_info&, type_index>` 对拍、A1/A4–A11 返回类型与 `const` 限定对拍、`hash<type_index>` typedef 与函子返回类型、调用侧 `auto`/`decltype(auto)` 推导类型。
  - 3 个 TEST（10 个 `CONTRACT: typeindex:A*` 标记）：
    - `TypeIndexCxx14ReturnType.ComparisonsDeduceBoolAndMatchStd`（A1/A4–A9）：`auto`/`decltype(auto)` 推导、值与 std 对拍、比较公理/对偶性。
    - `TypeIndexCxx14ReturnType.NameAndHashCodeDeduceValueTypesAndMatchStd`（A10/A11）：`decltype(auto)`/`auto` 推导、`name()` 与宿主 `type_info::name()`/std 对拍、hash 关系不变量（不比较数值，B2）。
    - `TypeIndexCxx14ReturnType.ConstMembersAndHashFunctorBindByExactReturnTypes`（A12）：9 个成员/函子指针精确绑定（无异常规范）并调用；`const` 对象调用、`result_type`/`argument_type` 使用。
  - 自检：`constexpr decltype(auto) selfcheck_ref(int&)` 与 `constexpr bool selfcheck()` + `static_assert(selfcheck())`，证明 C++14 档确实启用 `decltype(auto)`；此前仅 `decltype(selfcheck_ref(declval<int&>()))` 会被 clang 报 `-Wunneeded-internal-declaration`，已改为求值形式。
  - 不比较项（避免不可移植断言）：cxx14 与 std 的 hash 具体数值（B2）；`hash<type_index>::operator()` 参数按 `const&`（libstdc++/标准）还是按值（libc++）不比较；`std::hash<type_index>` 的 `result_type`/`argument_type` typedef 不比较。
- 契约同步 `docs/test-contract/typeindex.md`（P2 文档；同步 A/B 行标记与完成状态）：
  - 公开头行数 130→133（与实际 `wc -l` 对齐）；
  - 测试目录：`tests/cxx14/typeindex/` 改为 2 TU / 6 TEST；
  - 完成状态新增 1.1.6 交付摘要；§1 新增 1.1.6 属性族审计说明；§7 清单新增 1.1.6 条目。
- 本报告：`docs/验证/1.1.6/typeindex.md`。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认使用 libstdc++ 15）。独立构建路径 `/tmp/cxx14-116-worker2/`，未触碰 `build-1.1.6`（只读复用其中已构建的 gtest 静态库 `libcxx14_gtest_main.a`/`libcxx14_gtest.a`），未与其它 worker 并发跑全量构建。
- 新 TU（g++）：`g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include -Ithird_party/googletest tests/cxx14/typeindex/typeindex_cxx14_return_type_test.cpp build-1.1.6/tests/libcxx14_gtest_main.a build-1.1.6/tests/libcxx14_gtest.a -lpthread -o /tmp/cxx14-116-worker2/rt_g++ && /tmp/cxx14-116-worker2/rt_g++` → **3/3 PASS**（exit 0，0 告警）。
- 新 TU（clang++）：同命令换 `clang++` → **3/3 PASS**（exit 0，0 告警）。
- 既有 `tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp`：g++ / clang++ 同严格档 → 各 **3/3 PASS**（未跳过、未弱化）。
- C++98 兼容回归：`/tmp/cxx14-116-worker2/probe98.cpp`（构造/比较/hash/name）以 `g++`、`clang++` 的 `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` 编译并运行 → exit 0；公开头未改，C++98 面不受属性族审计影响。
- 门禁（仓库工具真实执行）：
  - `python3 tools/check_contract_refs.py --repo . --module typeindex` → 5 项 PASS、0 FAIL；契约标记 79 个（6 文件），其中新 TU 10 个。
  - `python3 tools/test_purity.py --repo . --module typeindex --gate` → 16 项 PASS、0 FAIL（R1..R16 均 0）；另手工模式确认 C++14 目录 2 个 TU 纳入。
  - `python3 tools/check_test_includes.py --repo .` → PASS（1194 include，0 detail）。
  - `python3 tools/check_license_headers.py --repo .` → `total=915 derived=68 self=847 bad=0`。
  - `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++` → 4/4 PASS、0 FAIL。
- **未执行**：全量 ctest / 全量构建（留给 lead 统一集成，避免与其它 worker 争用 `build-1.1.6`）；MSVC/五机验证不在本轮 worker 范围；GCC 6.4 源码对照未实机编译运行。
- 变更文件：新增 `tests/cxx14/typeindex/typeindex_cxx14_return_type_test.cpp`、`docs/验证/1.1.6/typeindex.md`；修改 `docs/test-contract/typeindex.md`；**`include/cxx14/typeindex/typeindex.hpp` 0 改动**。

## 7. 跨模块、风险与交接

- 无共享平台头/根文档改动；未触碰 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG。
- 合并注意：
  1. 新 TU 依赖 GLOB（`tests/CMakeLists.txt` 自动注册），集成前重新 configure 即可出现 `cxx14_test_cxx14_typeindex_typeindex_cxx14_return_type_test` 目标；若 lead 固定目标清单，需在集成时确认。
  2. 本模块无 `constexpr` 适配点，不随 `constexpr_spec.hpp` 改动；勿因 1.1.6 流水线而给 `type_index`/`hash` 误加 `constexpr`（`type_index` 非字面类型，`hash_code()` 非常量可求值）。
  3. 测试不比较 cxx14 与 std 的 hash 数值（B2）及 hash 函子参数签名（libc++ 差异）；未来跨标准库验证不要收紧这两项。
- 1.1.7 线索：`typeindex` 的 constexpr/auto 面已闭合（P0=0）；遗留仅既有 B1/B2/B3 宿主 ABI 边界，无新增待办。

## 8. 整改历史

- 本轮（1.1.6）首次交付：审计完成、P0=0、公开头未改；新增 C++14 返回类型对拍 TU（1 TU/3 TEST/38 条可执行 `static_assert`，源文件 39 处含 `:226` 注释/10 契约标记）、契约同步、本报告；上述命令全部在本机真实执行。
