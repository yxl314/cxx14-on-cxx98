# 1.1.10 / move 审查与修复报告（task-252）

> 轮次：1.1.10（2026-12-24）｜任务：task-252｜owner：w118b-8（1.1.10 move 模块）
> 基线：`third_party/gcc-6.4/`（GCC 6.4 libstdc++ 头，`bits/move.h`、`utility`）
> 验证命令与日志：`/home/wpx/桌面/tmp/cxx14-110b-move/`（构建/探针/日志；仓库外）

## 0. 结论摘要

- **P0 = 1（已修复）**：`cxx14::exchange` 仅提供 `exchange(T&, const T&)` 入口，不接受 C++14 泛型转发形式——异型赋值、指针/`nullptr`、显式模板实参等均无法调用（对照 GCC 6.4 `utility:249-256` 的 `exchange(_Tp&, _Up&&)`）。规范化为 `template<typename T, typename U = T> T exchange(T&, U&&)`（保留 `#if !CXX14_TT_CXX11` 的 C++98 入口），`U = T` 默认实参与 `U&&` 转发、值返回稳定、自交换保护保留。
- **P1 = 0**。
- **P2 = 3**：① 契约 `docs/test-contract/move.md` §0/§1/§1.4/§3/§6/§7/§14 同步（1457 行、36 行契约、B4 登记、新测试/负向证据）；② 测试证据新增 C++14 类型/成员/模板属性与 `tag<void>` 事实测试、3 条负向；③ 文档行号锚点以 1457 行版更新（§13 保留 1.1.9 历史不动，当前锚点写 §14）。
- **B 类边界 4 条**：B1 `__tag_ctor_pass` 私有默认构造 + 公开拷贝构造（AppleClang 兼容；C++98/C++14 同源）与配对 `__tag_ctor_pass()=__tag_ctor_pass()`；B2 B-3 carrier/`using` 别名血缘；B3 tag 入口返回 `rvalue<T>`、泛型入口无 `noexcept` 标注；B4（新增）默认模板实参 `U = T` 与 `U&&` 转发：`0` 不冒充空指针（与 C++14 一致），`{}` 值初始化指针；tag 新值路径仍由负向 #24 承担。
- **验证**：严格档（g++/clang++，`-std=c++98`/`c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`）21 TU × 2 编译器 = **150/150 TEST PASS/编译器**（unit 117 + cxx14 33）；负向 **24/24 PASS**（g++/clang++ 各）；ctest `-L cxx14_module_move` **21/21 PASS**；契约 **5/5 PASS**（A/B 31、B 边界 4、标记 148/20 文件）；purity **16/16 PASS**；includes 1621 条/21 允许头/0 违规；license total=1298 bad=0；layer 162 头/654 边/0 违规；platform 10/10 PASS；`git diff --check` rc=0。

## 1. 范围、口径与基线

- 写域：`include/cxx14/move/**`、`tests/cxx14/move/**`、`tests/negative/move/**`、`docs/test-contract/move.md`、`docs/验证/1.1.10/move.md`（另含 unit 既有测试只读）。
- 基准：`third_party/gcc-6.4/include/c++/6/utility`、`bits/move.h` 为唯一标准实现参照；宿主 `std::exchange` 仅作 C++14 强制语义补充（实测 `std::exchange(p, 0)` 同样不可编译，`std::exchange(p, nullptr)` 可编译）。
- 审查维度（`接口属性审查范围.md` §6.1）：类型/成员/模板属性——返回类型、cv/ref/数组/函数类型、模板形参默认实参、自交换/转发、`tag<void>` 占位、`tag`/`rvalue`/`move_traits` 类型属性与运行期行为；既有 1.1.9 B1–B3 不回退。
- 工作树：`/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver1110/integration`，HEAD `c64f4bf7`（含暂停快照 `02d60606`）；本任务起始 error 的 1.1.10 改动已提交于快照，move 为独立写域。

## 2. 审计：类型 / 成员 / 模板属性

### 2.1 方法与原始证据

- 探针目录：`/home/wpx/桌面/tmp/cxx14-110b-move/probe/`（`full.cpp`、`ok.cpp`、`std_probe.cpp`、`tagvoid_traits.cpp` 等），严格档 g++/clang++ 运行；只读仓库源码/基准。
- 源码审计：`include/cxx14/move/move.hpp`（1457 行）逐段读 §move 入口/`tag`/`rvalue`/`move_detail`/`swap`/`exchange`；`python tools/check_contract_refs.py` 与 `docs/test-contract/move.md`（300 行）对账。
- 类型事实探针（g++/clang++ 一致）：`tag<int>` 非空、非 final/非 polymorphic、`is_trivially_copyable=1`、`is_standard_layout=1`、非 literal、不可默认构造、大小 8/对齐 8；`rvalue<M>` 非空、`is_trivially_copyable=0`、大小 16/对齐 8；`tag<void>` 空、大小 1、对齐 1、不可默认构造/拷贝/移动/赋值、可析构、`is_trivially_copyable=0`；`move_traits<T>` 空、trivially copyable、`is_base_of<move_traits_base<T>, move_traits<T>>=1`、默认构造；`exchange` 返回类型 `AssignOnly&`、`Target&`、`int&`、`rvalue<T>` 等与转发类别一致；`noexcept(exchange)` 实测为 0（无异常规范标注，保留 1.1.9 B3 口径），`noexcept(tag ctor)` 为 1。
- 运行期：新测试覆盖异型 `exchange(l, v)`、`exchange<int, long>`、`exchange<int, int&>`、`exchange<int, const int&>`、`{}`、继承切片、指针+`nullptr`、`0` 负向、自交换（同型左值拷贝赋值；同型右值 `static_cast<T&&>` 自交换跳过赋值）；tag 入口自交换只搬旧值（`tag_ctor=1`、无赋值、源置 0）；`rvalue`/`tag`/carrier 生命周期与 `move_traits` 协议。

### 2.2 P0 判定（1 项）

- **P0-1 泛型 `exchange` 缺失**：1.1.9 版 `exchange(T&, const T&)` 在 C++14 对照下拒绝：
  - 异型赋值（`AssignOnly`/`Target` 仅 `operator=(int)` 或 `operator=(const U&)`），
  - 指针/`nullptr`（`int* p; exchange(p, nullptr)`），
  - 显式模板实参（`exchange<int, long>(i, l)`）。
  预修探针 `full.cpp` g++/clang++ 均 rc=1；GCC 6.4 `utility:249-256` 为 `template<typename _Tp, typename _Up> _Tp exchange(_Tp&, _Up&&)` 委托 `std::__exchange`（`bits/move.h:138-148`），C++14 标准语义为泛型转发模板（含默认 `U = T` 等价行为）。判定 P0：可观察公开 API 缺口。

## 3. P0 判定与修复

- 修复（`include/cxx14/move/move.hpp` 1457 行版）：
  - `#if !CXX14_TT_CXX11` 保留 1.1.9 的 `exchange(T&, const T&)` 入口（C++98 档）；
  - C++11+ 入口：`template<typename T, typename U = T> enable_if<move_detail::exchange_forward_enable<T, U>::value != 0, T>::type exchange(T& obj, U&& new_value)`（`:1438-1450`），内部 `move_detail::exchange_should_assign<T, U>` 同型地址自交换保护 + `static_cast<U&&>` 赋值，并以 `move_if_noexcept(obj)` 取旧值；
  - `exchange_is_tag_arg`/`exchange_should_assign`/`exchange_forward_enable` 约束：tag 载体作为新值时拒绝（由 `rvalue`/`tag` 入口处理），异型不可赋值在重载解析中 SFINAE 失败，返回类型 `T` 与 C++14 值返回一致。
- 实测：`probe/full.cpp` 修复前 g++/clang++ rc=1；修复后 rc=0 且输出 `OK`（异型/显式实参/指针/`{}`/派生/自交换）；`probe/ok.cpp` `int* old = exchange(p, nullptr)` rc=0；`std` 对照 `std::exchange(p, 0)` 不可编译（与 C++14 `0` 非空指针常量一致）。
- 回退风险：C++98 档入口不变（`#if !CXX14_TT_CXX11`）；既有 1.1.9 的 `exchange` 调用点（tag 入口 `:1419`、载体 `rvalue`）走各自入口，回归测试全绿；`exchange` 无 `noexcept` 标注避免 1.1.9 B3 口径回退。

## 4. 测试变更

- 新增 **`tests/cxx14/move/move_cxx14_type_member_attrs_test.cpp`**（456 行；GPL 头；仅公开聚合头 `<cxx14/move/move.hpp>` + 标准头/gtest；零平台/标准宏/条件编译/detail）：
  - 5 个 TEST（`:294 GenericExchangeForwardsHeterogeneousValue`、`:353 GenericExchangeSameTypeCopyAndSelfGuard`、`:400 TagEntryStillOwnsTagArguments`、`:418 CarrierAndTraitRuntimeSurface`、`:445 TagVoidPlaceholderTraitFacts`）；
  - 58 个 `static_assert`（类型属性/返回类型矩阵、P0 模板默认实参/转发、`tag<void>`/carrier 契约、B4 边界）；61 条 gtest 断言（47 `EXPECT_EQ` + 14 `EXPECT_TRUE`）；10 个 `// CONTRACT:` 标记（`move:36`×2、`move:B4`×2、`move:23`、`move:B3`、`move:4`、`move:8`、`move:9`×2）。
- 新增 3 条负向（`tests/negative/move/`，均 `// NEG-STD: c++14`、恰 1 条 `NEG-EXPECT` + `NEG-LINE`）：
  - `neg_exchange_null_pointer_literal.cpp`（23 行，`exchange(pointer, 0)`）；
  - `neg_exchange_heterogeneous_not_assignable.cpp`（30 行，`exchange(target, 5)` 无 `operator=(int)`）；
  - `neg_exchange_mismatched_tag_rejected.cpp`（33 行，tag 新值类型不匹配拒绝）。
- 既有测试回归：`tests/unit/move/` 13 TU + 2 helper（117 TEST）、`tests/cxx14/move/` 其他 7 TU（28 TEST）；无测试删改；`docs/test-contract/move.md` §0 更新为 cxx14 8 TU/33 TEST、负向 24、契约 36 行（A20/B11/C5/D0）。

## 5. B 类边界与 C 类

- **B1**：`__tag_ctor_pass` 私有默认构造（`move.hpp:126`）、公开拷贝构造（`:123`，AppleClang 兼容，status 保持）；默认实参 `__tag_ctor_pass() = __tag_ctor_pass()`（`:119-120`）与 `static_assert` 约束；转换入口 `:483-490`。C++98/C++14 同源。
- **B2**：B-3 载体/`using` 别名血缘：minimal 别名 `:97-103`、`aligned_buffer` 转发 `:259`、`using allocator_traits` 7 项 `:1103-1104`、`friend tag` `:127`、`tag_address_of` `:183`、`has_adl_swap_impl` `:1128`、`tag<void>` 占位 `:513-520`。
- **B3**：tag 入口返回 `rvalue<T>`（非原始引用）；泛型入口 `exchange` 无 `noexcept` 标注（`:1438-1450`），不擅自承诺 `noexcept`；C++98 入口 `:1258` 保留。
- **B4（新增）**：默认模板实参 `U = T` 与 `U&&` 转发，及空指针字面量语义：
  - `0` 不冒充空指针（与 C++14 一致：`exchange(p, 0)` 拒绝，负向 #22）；
  - `{}` 对指针参数作值初始化（与 `std::exchange(p, {})` 一致），非空指针实参需显式 `nullptr`；
  - tag 新值拒收（负向 #24：`tag<Base>` 作为 `exchange` 新值仍被 tag 重载/约束拒绝，B4 不替代 #24；负向 #23 锁异型不可赋值）。
- C 类：0 项（无未验证客观项）。

## 6. P1/P2 与文档交接

- P1 = 0：未发现 1.1.10 新维度内可复现的功能/ABI 回归；1.1.9 的 B1–B3 语义保持。
- P2-1：`docs/test-contract/move.md` 同步——§0（1457 行、36 行契约行、cxx14 8 TU/33 TEST、负向 24、边界 B1–B4）、§1 行 9 证据、新增行 36（模板签名/基准/测试证据）、§1.4 B1–B3 行号更新 + B4 行、§3 24 条说明与行 22–24、§7 checklist、§14 1.1.10 验证。
- P2-2：测试证据补强（新 C++14 测试 + 3 负向 + 类型事实矩阵）。
- P2-3：行号锚点以 1457 行版更新；§13 保留 1.1.9 历史行号（1342/1343 行版）不篡改，1.1.10 当前锚点统一写 §14。
- README 表（别人写域）中 move 行不必由本任务改；契约与报告为 owner 写域。
- 备注：`include/cxx14/detail/error/platform`、`smart_ptr`、`container` 等非本任务修改项未触碰；`include/cxx14/move/move.hpp` 仅本任务改动（git status 仅见 move.hpp + 新增测试/负向 + 契约/报告）。

## 7. 验证与证据（真实执行）

构建/探针环境：`/home/wpx/桌面/tmp/cxx14-110b-move/`（自有构建目录，日志 `logs/`）。所有编译/构建/测试/门禁在 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 下串行执行（`-j2`）。

1. **严格档直接编译+运行**（`probe/strict_move.sh`；g++ 15.2.0 与 clang++ 22.1.2；`-std=c++98` unit / `-std=c++14` cxx14，`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`，链 CMake 生成的 `libcxx14_gtest_main.a`/`libcxx14_gtest.a`）：
   - unit 13 TU + 2 helper：**117/117 PASS**（`strict_gcc.log`/`strict_clang.log` 各 13 行 `run_rc=0`）；
   - cxx14 8 TU + 1 helper：**33/33 PASS**（含新测试 5/5）；合计 **150/150 PASS/编译器**，`STRICT_FAIL=0`；编译告警 0（`-Werror`）。
2. **负向**：`python3 tools/run_negative_tests.py --repo . --module move --cxx g++` → `24 项，FAIL 0 项`（24/24 PASS）；`--cxx clang++` → `24/24 PASS`；日志 `logs/neg_move_g++.log`、`logs/neg_move_clang++.log`。新增 3 条经 g++/clang++ 均按预期诊断失败（`0`→`invalid conversion from 'int' to 'int*'`/`incompatible integer to pointer conversion`；异型→`no match for 'operator='`/`no viable overloaded '='`；tag 新值→`no matching function for call to 'exchange'`）。
3. **独立 CMake + Ninja + ctest**（新目录 `/home/wpx/桌面/tmp/cxx14-110b-move/cmake`，`-G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_COVERAGE=OFF -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_INSTALL=ON`）：构建 21 个 move 测试目标 rc=0；`ctest --test-dir cmake -L cxx14_module_move` → **21/21 PASS**（总用时 0.17s，日志 `logs/ctest_move.log`）。
4. **契约**：`python3 tools/check_contract_refs.py --repo . --module move` → **5/5 PASS**（`A/B 接口契约行：31 条；B 边界行：4 条；契约标记：148 个（20 个文件）`；A/B 覆盖、可解析、无幽灵标记、含 TEST、格式全 PASS）。
5. **纯净度**：`python3 tools/test_purity.py --repo . --module move --gate` → **16/16 PASS**（R1–R16 违规全 0）。
6. **其他门禁**（全仓口径）：`check_test_includes.py --repo .` → 1621 条 cxx14 include / 允许 21 头 / **0 违规 PASS**；`check_license_headers.py --repo .` → `total=1298 derived=68 self=1230 bad=0`；`layer_guard.py --repo .` → 162 头 / 654 边 / 0 违规 / 0 悬空 PASS；`platform_guard.py --repo .` → **10/10 PASS**（R9 建议级仅 3 文件 win32 既有重复条件，非本任务）；`git diff --check` rc=0。日志 `logs/gates.log`。

## 8. 跨模块风险交接

- 无跨模块 P0。`exchange` 为 move 独占公开 API，修改仅 `include/cxx14/move/move.hpp`（无 detail/platform/共享头变更）。
- 契约中 move B4 新增行 36 与 §1.4 B4 仅影响 move；`tests/cxx14/move/` 新测试与负向仅 move 目录；其他模块（error/functional/container/smart_ptr 等）未触碰。
- AppleClang 兼容：未新增 `= delete`/默认实参非法写法；`__tag_ctor_pass` 拷贝构造保持公开；C++98 档走 `#if !CXX14_TT_CXX11` 旧入口。跨机器/AppleClang 未实机验证（未执行声明见 §9）。

## 9. 未执行声明与结论

- **未执行**：AppleClang/真实 macOS SDK、Windows/MSVC 编排、GCC 6.4 实机运行（仅以 `third_party/gcc-6.4/` 源码为基准）；三机全量构建/全量 ctest（仅本机独立 CMake move 21 目标）；`--ASAN/UBSAN` 未做（沿用 1.1.9 口径）。
- **结论**：move 在 1.1.10 维度 P0=1 已修复，P1=0，P2=3 已同步；B1–B4 已登记；严格档/负向/ctest/契约/purity/门禁全部实测通过；1.1.9 结论与 B1–B3 不回退。可交发布前复核。
