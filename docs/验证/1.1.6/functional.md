# functional 模块 1.1.6 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | functional（聚合头 `include/cxx14/functional/functional.hpp` + 7 个细头 + `functional/detail/` 2 个内部头；另审计本模块写域内的 `include/cxx14/detail/container/functional_hash.hpp`，并联动校验跨写域的 `include/cxx14/detail/container/functional.hpp`） |
| 任务 / 分支 | `task-107`（owner worker-1，1.1.6 审查线程池）；`ver116/integration` @ `2874aec40b58312245180798fcce5c66e794d1f5`（只读基线，未 commit / 未切分支） |
| 修改文件 | `include/cxx14/functional/function_objects.hpp`（+11/−0：1 个 include + 10 处 `CXX14_DETAIL_CONSTEXPR`）；**跨写域** `include/cxx14/detail/container/functional.hpp`（+22/−20，由 worker-7 按 lead 协调落地：1 个 include + 20 处 `CXX14_DETAIL_CONSTEXPR`，其中 18 个公开非透明函数对象 + 非标准 `identity` + detail 内部 `less<T>`）；新增 `tests/cxx14/functional/functional_cxx14_constexpr_test.cpp`（421 行）、`tests/cxx14/functional/functional_cxx14_return_type_test.cpp`（744 行）；新增本报告。`functional_hash.hpp`、`reference_wrapper.hpp`、`invoke.hpp`、`mem_fn.hpp`、`bind.hpp`、`function.hpp`、`result_of.hpp`、`functional.hpp` **未改** |
| 参考 | C++14 N4140 [comparisons]、[arithmetic.operations]、[logical.operations]、[bitwise.operations]、[refwrap]、[func.memfn]、[func.invoke]、[func.bind]、[func.wrap.func]、[meta.trans.other] `result_of`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/stl_function.h`、`functional`、`bits/functional_hash.h`（只读源码对照，未在本机运行）；宿主 `g++ 15.2.0` / `clang++ 22.1.2` 的 libstdc++ / libc++ 作 C++14 对拍 |
| 结论 | **P0 = 1 类**：28 个标准函数对象的 `operator()` constexpr 被静默去掉（9 个透明 + 19 个非透明；functional 写域 10 处 + 跨写域 `detail/container/functional.hpp` 20 处，均已修复并通过常量求值探针）；其余公开头无 P0。**P1-B 新增 3 条**（透明比较/逻辑代理返回 bool、透明算术/位运算 `<void>` 缺失、PMD 临时对象返回 `const&`），既有 B 边界复核 7 条；**P2 7 条**（契约 #21 文案、透明算术/位运算 B/C 登记、旧计数、死代码交 1.1.7、MSVC `is_transparent` 探测修正等）。无 auto / 尾置返回类型可观察错误 |
| 测试 | 新增 2 TU / 9 TEST / 133 `static_assert` / 25 个 `// CONTRACT:` 标记；`tests/cxx14/functional/` 合计 6 TU / 29 TEST；全套 functional 回归 24 个二进制 / 153 TEST；MSVC x64 预验证（2026-12-21）该 TU 编译通过（此前 `has_is_transparent` 探测实现差异，见 P2-7） |
| 验证 | 宿主 Ubuntu 26.04.1 LTS x86_64，`g++ 15.2.0`、`clang++ 22.1.2`：新测试 g++/clang++ 均 PASS 且严格告警 0；全套 functional 24/24 二进制 PASS（g++）、cxx14 6/6 二进制 PASS（clang++）；修复前探针 30/30 失败 → 修复后 0 失败；C++98/11/14 语法探针、constexpr 对象探针、7 项仓库门禁全 PASS（§6）。**未运行**全量 cmake/ctest（由 lead 统一构建）、负向用例（未改）与 GCC 6.4 实机 |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` / `Ubuntu clang version 22.1.2`）；GCC 6.4 仅作仓库内只读源码对照（`third_party/gcc-6.4/`），未在本机运行；1.1.5 报告中的五机数据不在本轮复测范围。所有结论只基于本轮真实执行过的命令（§6）；未执行项已明示。

## 1. 审计口径与范围

### 1.1 模块文件与 API 清单

- 公开头：`functional.hpp`（49 行，聚合头）、`function_objects.hpp`（221 行，透明比较/逻辑 `<void>` 与 `cxx14::less<T>/less<void>`）、`reference_wrapper.hpp`（436 行）、`invoke.hpp`（1425 行）、`mem_fn.hpp`（1825 行）、`bind.hpp`（8783 行）、`function.hpp`（5674 行）、`result_of.hpp`（865 行）；内部头：`functional/detail/arity_macros.hpp`（71 行）、`functional/detail/callable_store_include.hpp`（11 行）。
- 联动/本模块写域关联头：`detail/container/functional_hash.hpp`（258 行，task-107 写域）；`detail/container/functional.hpp`（375 行，container 写域，经 `using detail::container::...` 导出 18 个非透明标准函数对象 + `identity` 到 `cxx14::`，`cxx14::less<T>` 实体在 `function_objects.hpp`）。
- 审计口径：`接口属性审查范围.md` §0–§9；P0/P1/B/C/P2 分级；本版 brief 的 P0/P1/P2 判定（`docs/1.1.6计划书.md`）。C++14 能力统一经共享宏 `CXX14_DETAIL_CONSTEXPR`（C++14+ 展开 `constexpr`，C++98/11 展开为空；见 `include/cxx14/detail/platform/compiler/constexpr_spec.hpp`；未修改共享平台头）。

### 1.2 C++14 属性基线（逐族）

| API 族 | C++14 / GCC 6.4 要求 | 本库载体与现状 | 1.1.6 处置 |
|---|---|---|---|
| 非透明函数对象 `plus/minus/multiplies/divides/modulus/negate/less/greater/equal_to/not_equal_to/greater_equal/less_equal/logical_and/logical_or/logical_not/bit_and/bit_or/bit_xor/bit_not`（[arithmetic.operations]/[comparisons]/[logical.operations]/[bitwise.operations]） | `operator()` 全部为 `constexpr`（GCC 6.4 `bits/stl_function.h` 用 `_GLIBCXX14_CONSTEXPR`：169/179/189/199/209/219、353/363/373/383/393/403、526/536/546、619/628/637/646） | 19 个标准实体全部无 `constexpr`（1.1.5 只做 noexcept，未补 constexpr）；`identity` 亦无 | **P0 修复**：`detail/container/functional.hpp` 20 处（18 公开标准 + `less<T>` 内部副本 + `identity`）；`cxx14::less<T>` 在 `function_objects.hpp` 另补 1 处 |
| 透明比较/逻辑 `<void>`（`less<void>`、`greater/equal_to/not_equal_to/less_equal/greater_equal<void>`、`logical_and/or/not<void>`；[comparisons] p2/p3、[logical.operations]） | `operator()` 为 `constexpr`；泛型实参；GCC 6.4 `bits/stl_function.h:415/430/445/460/475/490/558/573/588` | 9 个均无 `constexpr`（`function_objects.hpp`） | **P0 修复**：`function_objects.hpp` 9 处；签名仍为 `const _Tp&` 形参、`bool` 返回（见 B-1） |
| 透明算术/位运算 `<void>`（`plus<void>` 等 10 个；[arithmetic.operations] p2、[bitwise.operations] p2/p3/p4） | `operator()` `constexpr`，返回 `decltype` 推导类型；GCC 6.4 `bits/stl_function.h:230–311/654–704` | **未提供**：`plus<>`/`plus<void>` 等不存在（主模板无 `=void`，`void` 实例化硬错）；`bit_not<void>` 为 1.1.5 已登记 C 类（契约 #58） | **不修，登记 B-2**（C++98 无 `decltype`/`auto` 返回类型推导，无法诚实模拟泛化返回类型；与 1.1.5 `bit_not<void>` C 类同因） |
| `reference_wrapper<T>` 构造/`get`/`operator T&`/`ref`/`cref`/`operator()`（[refwrap]） | C++14 标准**无** `constexpr`（`constexpr` 最早 C++20）；GCC 6.4 `functional` 仅 `noexcept`，无 `constexpr` | 无 `constexpr`，与标准/GCC 6.4 一致；1.1.5 的 `CXX14_DETAIL_NOEXCEPT` 保持 | 无 P0；返回类型核对见 §2.2（`_Refwrap_result` 与 std 的上下文转换语义差异归 B-5/弱结果类型） |
| `invoke` / `__invoke`（TR1/C++17 扩展，C++14 无公开 `std::invoke`） | C++14 无 `invoke` 条款；GCC 6.4 `__invoke` 无 `constexpr`；结果类型为弱结果类型（非 C++14 `decltype`） | 无 `constexpr`（正确，不强行标注）；`_Invoke_weak_return` 按 `_Res` 分派 void/非 void | 无 P0；B-5 复核 |
| `mem_fn` / `_Mem_fn` / `_Mem_fn_base`（[func.memfn]） | `mem_fn` 非 `constexpr`；C++14 无 `constexpr` 要求。GCC 6.4 内部 `_Mem_fn_base` 构造 `explicit constexpr`（`functional:595/620`），数据分支/`_Mem_fn` 构造（`functional:1746/1798`）、`mem_fn` 工厂（`functional:1818`）非 constexpr | `mem_fn`/`_Mem_fn`/`_Mem_fn_base` 均非 constexpr（与 GCC 6.4 公开工厂一致）；成员函数指针构造 `mem_fn.hpp:1260` 保持 `CXX14_DETAIL_NOEXCEPT` | 无 P0；B-10 登记不追随参考实现内部实现细节 |
| `bind` / `_Bind` / `_Maybe_wrap_member_pointer`（[func.bind]） | `bind` 非 `constexpr`；GCC 6.4 `_Maybe_wrap_member_pointer::__do_wrap` 三个重载为 `static constexpr`（`functional:865/869/884`），但公开 `bind`（`functional:1200` 一带）非 constexpr | `bind` 非 constexpr（正确）；`bind.hpp:182-209` 的 `__do_wrap` 无 constexpr（内部细节，公开工厂不可用于常量表达式，见 B-10）；1.1.5 的 noexcept 保持 | 无 P0；B-10 登记 |
| `function` 9 档、`bad_function_call`、`functional_hash`（[func.wrap.func]、[unord.hash]） | 均非 `constexpr`；GCC 6.4 `function` / `bits/functional_hash.h` 无 `constexpr` | 无 `constexpr`（正确）；1.1.5 的 noexcept 面保持 | 无 P0（审计覆盖：`grep -n constexpr` 全模块仅注释命中，`functional_hash.hpp` 无 constexpr 需求） |
| `result_of` / `functional_contract::result_of` / `_Weak_has` | 编译期 trait，非函数；C++14 `result_of` 按 INVOKE | 弱结果类型口径（TR1），已登记 B（契约 #51/#52/#53） | 无 P0；B-4 复核并补强测试（PMD 实参 cv） |

**auto / 尾置返回 / 顶层 const**：全模块公开头无 `auto`、`decltype(auto)`、尾置返回类型；所有公开函数/仿函数返回类型均显式声明。`invoke` 族返回 `_Invoke_weak_return` / `_Invoke_weak_result` 的显式弱结果类型；`reference_wrapper::operator()` 返回 `_Refwrap_result<...>::type`；`mem_fn` 返回 `_Mem_fn_traits` 推导的显式类型；`result_of` 为 `::type`。逐项与 C++14/GCC 6.4/std 对拍见 §2.2 与 §5。

## 2. P0 判定与修复

### 2.1 P0-1：函数对象 `operator()` 的 `constexpr` 被静默去掉（已修复）

- **现象**：C++14 模式下，`static_assert(cxx14::plus<int>()(2, 3) == 5)`、`static_assert(cxx14::less<int>()(3, 5))`、`static_assert(cxx14::less<void>()(3, 5L))`、`static_assert(cxx14::logical_and<void>()(true, 1))` 等常量求值全部失败；`constexpr cxx14::less<int> l;` 之后的调用不能用于常量表达式；`constexpr cxx14::less<void> lv = ...;` 对象本身可默认构造但 `operator()` 非 constexpr。修复前探针 `/tmp/cxx14-116-worker1/probe_function_objects.cpp`（g++ 15.2.0 `-std=c++14 -I<HEAD前缀> -Iinclude -fsyntax-only`）：**60 行 error**（30 条 `error: non-constant condition for static assertion` + 30 条 `error: call to non-'constexpr' function`），全部 30 个 cxx14 常量求值断言失败（std 侧 30 条全过）。
- **根因**：函数对象实现来自 GCC 6.4 的 C++98 兼容分支（`function_objects.hpp` / `detail/container/functional.hpp` 均为 C++98 载体，`_GLIBCXX14_CONSTEXPR` 在移植时被去掉）；1.1.5 只按 noexcept 属性族补齐 `CXX14_DETAIL_NOEXCEPT`，未处理 constexpr；1.1.6 新增的 `CXX14_DETAIL_CONSTEXPR` 共享宏当时尚未接入这两个头。
- **修法**：
  1. `include/cxx14/functional/function_objects.hpp`（本 worker 写域）：新增 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`；为 9 个透明 `<void>` 特化（`greater/equal_to/not_equal_to/less_equal/greater_equal/logical_and/logical_or/logical_not`）与 `less<T>` 的 `operator()` 加 `CXX14_DETAIL_CONSTEXPR`（共 10 处，`less<void>` 的第 10 处包含在 9 个透明内）。形参/返回类型/成员**均未改签名**。
  2. `include/cxx14/detail/container/functional.hpp`（**跨写域，container 写域**）：本 worker 只读审计后于 m00231 通过 `send_message` 通知 lead 与 worker-7，由 worker-7 按 lead 协调落地：新增同款 include，为 18 个公开非透明标准函数对象（plus/minus/multiplies/divides/modulus/negate/greater/equal_to/not_equal_to/greater_equal/less_equal/logical_and/logical_or/logical_not/bit_and/bit_or/bit_xor/bit_not）、detail 内部 `less<T>`、非标准 `identity<T>` 的 `operator()` 加 `CXX14_DETAIL_CONSTEXPR`（共 20 处）。本 worker 未编辑该文件；功能验证在本报告中复测（见 §6 diff 证据：`git diff` 22 插入/20 删除，全部为上述宏与 include）。
- **修复前后可观察差异**（代表项，g++ 15.2.0 / clang++ 22.1.2 一致）：

| 表达式（C++14） | 修复前 | 修复后 | std 对拍 |
|---|---|---|---|
| `static_assert(cxx14::plus<int>()(2, 3) == 5)` | `call to non-constexpr function` 硬失败 | 通过 | `std::plus<int>` 通过 |
| `static_assert(cxx14::less<int>()(3, 5))` | 硬失败（`cxx14::less` 来自 `function_objects.hpp`） | 通过 | `std::less<int>` 通过 |
| `static_assert(cxx14::less<void>()(3, 5L))` / `(3L, 5)` | 硬失败 | 通过 | 通过 |
| `static_assert(cxx14::logical_and<void>()(true, 1))` | 硬失败 | 通过 | 通过 |
| `static_assert(cxx14::bit_and<int>()(6, 3) == 2)` | 硬失败 | 通过 | 通过 |
| `static_assert(cxx14::identity<int>()(42) == 42)` | 硬失败 | 通过 | （非标准，无 std） |
| 探针总计（30 个 cxx14 断言 + 30 个 std 断言） | cxx14 30/30 失败、60 error 行 | **0 失败** | std 30/30 通过 |

- **C++98/11 回归**：`CXX14_DETAIL_CONSTEXPR` 在 C++98/11 展开为空；`probe_function_objects_cxx98.cpp` 以 `-std=c++98`、`-std=c++11`、`-std=c++14` 均通过；`probe_legacy.cpp` 以 `-std=c++98`/`-std=c++11` 加 `-O2 -Wall -Wextra -Werror -pedantic-errors` 通过；全套 unit/regression functional（C++98 模式）全部 PASS（§5）。
- **未误标**：`function`、`bind`、`mem_fn`、`reference_wrapper`、`invoke`、`hash` 均无 C++14 constexpr 要求，未加 `CXX14_DETAIL_CONSTEXPR`；透明 `<void>`/非透明函数对象在 GCC 6.4 的条件 `noexcept` 仍不追标（沿用 1.1.5 B-1：用户 `operator<`/`operator()` 可抛，不能无条件 `CXX14_DETAIL_NOEXCEPT`）；`constexpr` 函数体内未引入异常/非字面类型操作，C++14 严格编译无告警（§6）。

### 2.2 返回类型 / auto / 尾置返回审计（无 P0，边界登记见 §3）

对拍探针：`/tmp/cxx14-116-worker1/observe_diffs.cpp`（g++ 15.2.0 `-std=c++14`）与 `probe_return_common.cpp`、`probe_refret.cpp`、`probe_memfn_rt.cpp`、`probe_bind_types.cpp`、`probe_resultof.cpp` / `probe_resultof2.cpp`、`probe_array_member.cpp`；新测试 `functional_cxx14_return_type_test.cpp` 用 68 个 `static_assert` + 运行期断言双向锁定 cxx14 与 std 各自类型。观察结果：

| 场景 | `std` 返回类型 | `cxx14` 返回类型 | 判定 |
|---|---|---|---|
| `ref(lambda-like)(1)`（无 `result_type` 目标） | 目标真实结果（`int`） | `void`（弱结果类型，仍执行调用） | 既有 B（契约 #13/#17/#51/#53）→ B-5 |
| `ref(WithRT)(1)` | `int` | `int` | 一致 |
| `invoke(lambda-like, 1)` / `invoke(NoRT&, int&)` | 真实结果（`int`） | `void`（执行、丢弃结果） | 既有 B（#13）→ B-5 |
| `mem_fn(&C::value)(C())`（临时对象） | `int&&` | `const int&` | 新登记 B-3（contract #21 文案“按值”与实际不符） |
| `mem_fn(&C::value)(const C&)` | `const int&` | `const int&` | 一致（cv 合并正确） |
| `result_of<WithRT(int)>` / `<PMF(C&, int)>` / `<FP(int)>` / `<IntUnary(int)>` | `int` | `int` | 一致 |
| `result_of<pmd_t(C&)>` | `int&` | `int&` | 一致 |
| `result_of<pmd_t(const C&)>` | `const int&` | `int&` | 既有 B（#51/#53 实参不参与推导）→ B-4 |
| `result_of<pmd_t(C&&)>` | `int&&` | `int&` | 同上 → B-4 |
| `result_of<no-result-type-callable(int)>` | 有 `::type`（真实结果） | 无 `::type`（SFINAE 干净失败） | 既有 B（#51/#53）→ B-5 |
| `less<void>()(Proxy)` / `logical_not<void>()(Proxy)` | 代理类型（`Proxy`） | `bool` | 新登记 B-1 |
| `ref(int&).get()` / `cref(int&).get()` / `ref(F&).get()` / `cref(F&).get()` | `int&` / `const int&` / `F&` / `const F&` | 同左 | 一致（修复了测试侧错误假设，见 §5.3） |
| `reference_wrapper<F>::operator()` / `invoke(&C::rf, c)` / `invoke(&C::crf, cc)` / `invoke(&C::value, ...)` | 引用/值/void 按 INVOKE | 同左（`int&`/`const int&`/`int&`/`void`） | 一致 |
| `bind(&C::f, ref(c), _1)(arg)` / `bind(&C::value, ref(c))()` / `bind(&C::rf/crf, ...)` | 值/引用/身份一致 | 同左 | 一致（与 std 对拍） |

- **`auto`/尾置返回/顶层 const**：模块公开面无 `auto`/`decltype(auto)`/尾置返回（`grep` 证据：`include/cxx14/functional/**` 无 `auto` 返回声明）；`invoke`/`refwrap`/`mem_fn`/`bind` 的返回类型由模板别名/宏显式给出，不存在错误推导或顶层 const 丢失；唯一可观察差异均集中于“C++98 载体无 `decltype`/转发引用”导致的弱结果类型与代理返回（§3），无额外 P0。
- **`functional_hash.hpp`**：`hash` 主模板与各特化 `operator()` 返回 `std::size_t`/size 类型，C++14 不要求 `constexpr`，GCC 6.4 `bits/functional_hash.h` 无 `constexpr`；本库一致，未改。

## 3. P1 / B 类边界登记

> 说明：B 类 = C++98 载体无法表达（`auto`/`decltype` 返回类型推导、转发引用、右值引用等）；**不把 B 写成 A**。以下 B-1/B-2/B-3/B-10 为 1.1.6 新登记或新发现；B-4–B-9 为既有 B 行在新测试中的固化确认。

| 编号 | 形态 | 标准 / GCC 6.4 要求 | 本库处置与边界 | 替代写法 / 影响 | 证据 |
|---|---|---|---|---|---|
| B-1（新） | 透明比较/逻辑 `<void>` 对返回代理类型的操作数返回 `bool` | C++14 [comparisons] p2/p3、[logical.operations]：`operator()` 返回表达式结果（GCC 6.4 用 `decltype(forward<T>(t) < forward<U>(u))`，`bits/stl_function.h:415-490/558-588`）；代理类型返回代理 | 本实现为 `const _Tp&` 形参 + 显式 `bool` 返回；C++98 无 `decltype`/`auto` 返回类型推导、无完美转发，无法复现代理返回类型；**值语义（按 bool 解释）与 std 一致**；仅当操作数运算符返回代理且调用方依赖代理类型时可见差异 | 需要 std 代理类型时在 C++14 模式用 `std::less<void>` 等；本库 `<void>` 特化保证 `bool` 结果可作条件/赋值。测试双方锁定 | `functional_cxx14_return_type_test.cpp`：`TransparentProxyReturnBoundary` 与 `decltype` 断言（cxx14=bool、std=Proxy/NotProxy）；`observe_diffs` 两行 `less<void> proxy` / `logical_not<void> notproxy` |
| B-2（新） | 透明算术/位运算 `<void>` 特化缺失：`plus<void>`、`minus<void>`、`multiplies<void>`、`divides<void>`、`modulus<void>`、`negate<void>`、`bit_and<void>`、`bit_or<void>`、`bit_xor<void>`、`bit_not<void>` | C++14 [arithmetic.operations] p2、[bitwise.operations] p2/p3/p4：各提供 `template<class T = void>` 主模板与透明 `<void>` 特化，返回 `decltype` 推导类型（GCC 6.4 `bits/stl_function.h:230–311/654–704`） | **未提供**（主模板无 `= void`；`plus<>`/`plus<void>` 实例化硬错；`bit_not<void>` 1.1.5 已按 C 类登记于契约 #58）。C++98 无 `decltype`/`auto` 返回类型推导，无法诚实模拟“不同操作数类型 → 不同结果类型”；强行实现只能退化为同型 `_Tp`，反而不符合泛化语义 | 写具体类型 `cxx14::plus<int>`、`bit_and<unsigned>` 等（已 constexpr）；泛化算术/位运算在 C++14 模式用 `std::plus<>` 等。建议契约补一行 B/C 登记并在 1.1.11 增负向用例 | 探针 `/tmp/cxx14-116-worker1/probe_void_arith.cpp`：`cxx14::plus<void>` 在 `detail/container/functional.hpp:57` 实例化硬错；`grep "struct .*<void>"` 仅 9 个比较/逻辑 + `less<void>`；契约 #58 |
| B-3（新；契约 #21 文案待修） | `mem_fn(&C::member_data)(临时对象)` 返回 `const int&`，std 返回 `int&&` | C++14 [func.memfn]/[func.require] INVOKE：对象为右值时成员数据返回 `R&&`（GCC 6.4 `functional:626` 一带 `__invoke` 结果）；`std::mem_fn(&C::m)(C())` 为 `int&&` | C++98 无右值引用，无法返回 `R&&`；实现按 `const _Obj&` 形态返回 `const _Res&`（cv 合并规则对 const 对象正确）。**值读取语义与 std 一致**；`decltype` 不同且绑定到引用时同 std 一样受临时对象生命周期限制（均为完整表达式末销毁） | 需要 `int&&`/移动语义时避免对临时对象 `mem_fn` 取引用，或在 C++14 模式用 `std::mem_fn`；本库按实际 `const&` 行为锁定测试；契约 #21 现写“R2 临时对象返回按值”，与实际 `const&` 不符，建议改为“返回 cv 合并后的 `const R&`”（P2-1） | `functional_cxx14_return_type_test.cpp` `WeakResultAndExtensionBoundaries` 与 `MemFnReturnTypesMatchStd`（cxx14=`const int&`、std=`int&&`，运行期值 10 一致）；`observe_diffs` 行 `mem_fn(&C::value)(C())` |
| B-4（既有 #51/#53 确认） | `result_of<PMD(const Obj&)>` / `result_of<PMD(Obj&&)>` 恒为 `_Res&`，忽略对象 cv/值类别 | C++14 INVOKE：`const Obj&` → `const R&`，`Obj&&` → `R&&`；GCC 6.4 同类 `result_of` 依 decltype/INVOKE | TR1 弱结果类型口径（契约 #51 明示“实参类型不参与推导”；C++98 无 `decltype`）；`result_of<PMD(Obj&)>` 与 std 同为 `R&`。运行期 `invoke`/`mem_fn` 的 cv 传播正确（`invoke(&C::value, const C&)` 为 `const int&`） | 需要精确 cv/值类别时使用 `invoke(&C::value, obj)` 的 `decltype`（C++14 模式）或显式 `const int&`；不要用 `result_of<PMD(const Obj&)>` 推断 const 引用 | `functional_cxx14_return_type_test.cpp` 顶部 `result_of` 断言（cxx14 与 std 两侧均断言）；`probe_resultof2.cpp` |
| B-5（既有 #13/#17/#51/#53 确认） | 弱结果类型：无 `result_type` 的可调用体经 `ref`/`cref`/`invoke` 调用返回 `void`（std 返回真实结果）；`result_of` 无 `::type` | C++14 `decltype` 推导真实结果 | 契约 #13/#17/#51/#53 已登记 B：C++98 无 `decltype`，弱结果类型仅识别 `result_type`；1.0.8 已保证 void 返回路径仍执行调用（不硬错），结果丢弃 | 需要真实结果时给可调用体加 `typedef ... result_type`、用 `function`/`bind<R>` 显式结果类型，或 C++14 模式直接用 std/`invoke`；`result_of` 不可用于无 `result_type` 对象（SFINAE 干净失败） | `functional_cxx14_return_type_test.cpp`：`WeakResultAndExtensionBoundaries`、`decltype` 断言（cxx14=void / std=int）；`observe_diffs` 行 `ref(lambda-like)(1)` |
| B-6（既有 §7-4 确认） | `refwrap`/`invoke`/`mem_fn`/`bind` 的调用实参须左值（C++98 无转发引用/右值引用） | C++14 [func.require]/[refwrap]/[func.bind] 接受右值实参并按值/转发 | 契约 §7-4 已登记；`invoke(&C::f, c, 1)` 等字面量实参在 C++14 模式下报 `cannot bind non-const lvalue reference of type 'int&' to an rvalue`；`bind` 可绑定右值 `_1` 占位符实参在调用时仍须左值 | 调用前把实参存入具名左值变量；或使用 `bind` 绑定值（`bind(f, 1, _1)` 内部保存值） | 编译探针：字面量实参硬错；`functional_cxx14_return_type_test.cpp` 全部以左值实参调用 `invoke`/`mem_fn`/`refwrap`（注释注明 §8-4） |
| B-7（既有 #20/#21/#22/#23 确认） | `mem_fn` 上限：对象 + 7 实参（8 元调用）；8 参成员函数需 9 元 dump 不可用；`_Mem_fn` 成员数据分支暴露 `result_type`（std 无） | C++14 变参 `mem_fn` 无固定上限；GCC 6.4 上限由宏档位决定（`CXX14_MEMFN_DIRECT_8` 对应 `_Memfn_callable_7`） | 契约 #22/#23 已登记 B；成员函数 0~7 实参（`object+7`）可用，`C::f7` + `EightF`（8 元普通可调用体）分别验证；数据分支 `result_type` 为 BUG-FUNCTIONAL-009 兼容保留 | 8 参以上成员函数改用 lambda/`bind`/普通可调用体；不依赖 `_Mem_fn` 数据分支 `result_type` | `functional_cxx14_return_type_test.cpp`：`MemFnReturnTypesMatchStd`、`WeakResultAndExtensionBoundaries`（`has_result_type` 对拍）；编译探针 `f8` 失败、`f7` 成功 |
| B-8（既有 #24/#29/#33 确认） | `bind` 最多 8 个绑定实参；`placeholders::_1.._29` 仅 trait 可判；`bind<R>` 为 TR1 扩展；`function` 0~8 元 9 档 | C++14 变参 `bind`/`function` | 契约 #24/#29/#33 已登记；本次未改；新增测试只验证 0~2 元 `bind` 返回类型与 std 对拍 | 超 8 元用 lambda/自写适配器；9 元以上 `function` 在 1.1.11 负向用例已固化 | 既有 `unit/functional/bind_test.cpp`、`function_lifecycle_test.cpp`；`functional_cxx14_return_type_test.cpp::BindReturnTypesMatchStd` |
| B-9（既有 #43 确认） | `function` safe-bool 以隐式 `operator bool` 近似 `explicit operator bool` | C++14 [func.wrap.func.cap] `explicit operator bool` | C++98 无 `explicit operator bool`；1.1.5 已登记 B；本次未改 | 判空用 `!f`/`static_cast<bool>(f)` | 既有 `unit/functional/explicit_safe_bool_test.cpp`、`function_lifecycle_test.cpp` |
| B-10（新，参考实现内部细节） | GCC 6.4 内部 `_Mem_fn_base` 构造与 `_Maybe_wrap_member_pointer::__do_wrap` 为 `constexpr`，本库未标 | GCC 6.4 `functional:595/620`（`explicit constexpr` 构造）、`functional:865/869/884`（`static constexpr __do_wrap`）；C++14 标准未命名这些内部实体；公开工厂 `mem_fn`（`functional:1818`）与 `bind`（`functional:1200` 一带）本身非 constexpr | 不追随内部实现细节：把 `_Mem_fn_base`/`__do_wrap` 标成 `constexpr` 也不能让 `constexpr auto m = mem_fn(...)`/`bind(...)` 合法（工厂非 constexpr），且这些类型位于 `detail::functional`，不属于公开 API；若强行把工厂改 constexpr 将偏离 GCC 6.4 且需重写调用分级，超出 1.1.6 范围 | 无需替代；`mem_fn`/`bind` 结果对象在 C++14 标准下本就不是常量表达式可用 | 对照 `third_party/gcc-6.4/include/c++/6/functional`：全文件仅 7 处 `constexpr`（上述 5 处 + `_Mem_fn_base` 2 构造），公开 `mem_fn` 无；本库 `mem_fn.hpp:1260`、`bind.hpp:187/202` 保持无 constexpr |

**1.1.5 B-1 条件 noexcept 保持不变**：透明 `<void>`（GCC 6.4 算术 230–311、比较 412–493、逻辑 555–591、位运算 654–704）与 `_Mem_fn_base::operator()`（601/626）的条件 `noexcept` 在 C++98 载体不可表达，继续不标；`constexpr` 与 `noexcept` 独立，本轮只补 `constexpr`，未引入无条件 `CXX14_DETAIL_NOEXCEPT`（避免用户可抛 `operator<`/`operator()` 触发 `terminate`）。

## 4. P2（测试 / 契约 / 文档）

| 编号 | 事项 | 处置 |
|---|---|---|
| P2-1 | `docs/test-contract/functional.md` #21 写“R2 临时对象返回按值（`std::mem_fn(&C::m)(C())` 语义）”，实际实现（也并非 std 语义）为 `const R&`（对临时对象为 `const int&`） | **已由 worker-7 task-124 契约同步**：契约 #21 已改为“R2 临时对象返回 cv 合并后的 `const R&`（C++98 无右值引用，std 为 `R&&`，见 B-3 / §8 #14）”，`check_contract_refs` PASS；测试已双向锁定实际行为 |
| P2-2 | 透明算术/位运算 `<void>`（`plus<void>` 等 10 个）未提供，既未在契约 A/B/C 行逐项登记，1.1.5 报告 B-1 也只按 noexcept 提及 | 本报告 B-2 登记；建议契约补一行（与 #58 `bit_not<void>` C 类并列，或统一记 B/C 边界），并在 1.1.11 增负向用例（`neg_functional_transparent_arithmetic_absent.cpp` 之类）固化；本轮未新增负向（brief：1.1.6 原则上不改负向） |
| P2-3 | 旧计数：`docs/test-contract/functional.md` 头部“`tests/unit/functional/` 8 个 TU / 69 TEST”已过期；当前 unit 14 TU / 111 TEST，regression 4 TU / 13 TEST，cxx14 6 TU / 29 TEST | **已由 worker-7 task-124 契约同步**：契约头部现为 unit 14 TU / 111 TEST、cxx14 6 TU / 29 TEST、regression 4 TU / 13 TEST（58 行 A 38/B 16/C 2/D 2）；1.1.5 报告历史计数不回改 |
| P2-4 | 1.1.6 新测试文件登记：`functional_cxx14_constexpr_test.cpp`（3 TEST / 65 `static_assert` / 6 契约标记）、`functional_cxx14_return_type_test.cpp`（6 TEST / 68 `static_assert` / 19 契约标记） | 已新增；CMake 由 `tests/CMakeLists.txt` 的 GLOB 自动注册（未改构建文件）；`tests/cxx14/README.md` 无需改。新标记对应契约行：1-5、6-13、15-17、20-23、28-31、48、53 |
| P2-5 | `function.hpp:2780` 的 `_Ref_manager` 为未使用死代码（1.1.5 遗留） | 不在 1.1.6 属性族范围，未改；交 1.1.7 收口（与契约 #19/#39 同步） |
| P2-7 | `has_is_transparent` 用 `sizeof(typename T::is_transparent)` 探测，隐式假设标记类型完整；GCC/Clang 的 `__is_transparent` 为不完整类型（0），MSVC 为 `int`（1），导致 MSVC 预验证 static_assert 失败 | 改为按成员存在性探测 `decltype(void(static_cast<typename T::is_transparent*>(nullptr)))`，对不完整类型与 `int` 均成立；语义仍锁“有 is_transparent 标记”，不锁标记类型；`functional_cxx14_constexpr_test.cpp` 421 行 / 3 TEST / 65 static_assert 不变 |
| P2-6 | 1.1.5 报告 §验证 的探针命令/行号引用（`functional:230–311` 等）为 GCC 6.4 源码事实；新报告行号已按 `third_party/gcc-6.4/include/c++/6/bits/stl_function.h` 与 `functional` 重新核对 | 仅文档；本报告 §1.2/§3 已给出精确文件名与行号 |

## 5. 测试清单与结果

### 5.1 新增测试

**（1）`tests/cxx14/functional/functional_cxx14_constexpr_test.cpp`**（421 行；3 TEST；65 `static_assert`；6 个 `// CONTRACT:` 标记；SPDX `GPL-3.0-or-later WITH GCC-exception-3.1`；仅含公开头 `<cxx14/functional/functional.hpp>` 与 std 对拍头；无 `#if`/无 `CXX14_*` 宏/无 `cxx14::detail`）。

- `FunctionalCxx14Constexpr.FunctionObjectsConstantEvaluationMatchesStd`：19 个非透明标准函数对象（`plus/minus/multiplies/divides/modulus/negate/less/greater/equal_to/not_equal_to/greater_equal/less_equal/logical_and/logical_or/logical_not/bit_and/bit_or/bit_xor/bit_not`）+ `identity` 的 `constexpr` 对象与 `static_assert` 调用；9 个透明 `<void>` 的混合类型 `static_assert`；每条 cxx14 断言均有 std 基线；`is_transparent` 对拍。
- `FunctionalCxx14Constexpr.TransparentLogicalShortCircuitMatchesStd`：`FalseProbe`/`TrueProbe` 验证透明 `logical_and<void>`/`logical_or<void>` 短路语义与 std 一致（右操作数不被求值）。
- `FunctionalCxx14Constexpr.ConstexprObjectsUsableAtRuntime`：`constexpr` 函数对象作为运行期对象使用；值结果与 std 对拍。

**（2）`tests/cxx14/functional/functional_cxx14_return_type_test.cpp`**（744 行；6 TEST；68 `static_assert`；19 个 `// CONTRACT:` 标记；同上包含约束；只含公开头 + std 对拍）。

- `FunctionalCxx14ReturnType.ReferenceWrapperReturnTypes`：`ref`/`cref` 的 `get()`、`operator T&`、`operator()`（0/1/2/8 元；`result_type` 引用/值/void；PMD 目标 cv 合并）返回类型 `static_assert`（cxx14 与 std 各自断言）。
- `FunctionalCxx14ReturnType.MemFnReturnTypesMatchStd`：`mem_fn` 成员函数（值/引用/const 引用/void/对象+7 实参）与成员数据（左值/const/指针/refwrap/临时对象）返回类型与运行期值对拍；锁定 B-3（cxx14 `const int&` vs std `int&&`）与 B-7。
- `FunctionalCxx14ReturnType.InvokeReturnTypesMatchStdSemantics`：`invoke` 成员函数/成员数据/普通可调用体/函数指针/8 元/void；左值实参；`NoResultType` 弱结果（B-5）；返回引用身份（`&c.value`）。
- `FunctionalCxx14ReturnType.BindReturnTypesMatchStd`：`bind` 自由可调用体/成员函数/成员数据（ref/cref/指针）/占位符绑定的返回类型与引用身份对拍 std。
- `FunctionalCxx14ReturnType.WeakResultAndExtensionBoundaries`：弱结果 void 路径（`ref`/`invoke` 执行且丢弃结果）、`mem_fn` 临时 PMD `const&`（B-3）、`_Mem_fn` 数据分支 `result_type` 扩展（B-7）、`result_of` 无 `::type`（B-5）。
- `FunctionalCxx14ReturnType.TransparentProxyReturnBoundary`：代理类型上透明比较/逻辑返回 `bool`（cxx14）vs 代理（std）（B-1），并验证按 bool 解释的值语义一致。

### 5.2 既有测试（全部重跑，未跳过/未删/未弱化）

- `tests/unit/functional/`：14 个 `*_test.cpp`（`bind_test` 10、`const_test` 7、`explicit_safe_bool_test` 8、`function_call_test` 4、`function_hash_test` 3、`function_lifecycle_test` 19、`function_objects_test` 6、`invoke_test` 11、`mem_fn_test` 6、`noexcept_runtime_test` 6、`reference_wrapper_test` 7、`result_of_test` 6、`rvalue_call_test` 13、`special_members_test` 5）= **111 TEST**。
- `tests/regression/functional/`：4 个 TU（`hunt_ex_a5_mem_fn_sfinae_test` 4、`hunt_r1_c6_01_test` 4、`hunt_r1_c6_02_test` 3、`hunt_r1_c6_03_test` 2）= **13 TEST**。
- `tests/cxx14/functional/`：6 个 TU（既有 `a_review` 7、`lvalue_ref_result` 3、`trait_parity` 2、`noexcept` 8；新增 `constexpr` 3、`return_type` 6）= **29 TEST**。

### 5.3 测试编写中修正的测试侧误设（非库缺陷，均已修正并复跑）

1. `ref(T&).get()` 返回 `T&`（`RefUnary&`/`const RefUnary&`），不是 `result_type`；改为断言 `get()` 身份并补 `int&`/`const int&`。
2. `mem_fn` 上限为对象 + 7 实参（`C::f7`）；8 参成员函数需 9 元 dump（B-7），普通可调用体 `EightF` 支持 8 个调用实参；分别验证，不误判为库缺陷。
3. `invoke` 调用实参必须是左值（§7-4/B-6）：字面量实参报 `cannot bind non-const lvalue reference`；测试改为具名左值变量。
4. `NoResultType(&calls)(arg);` 触发 most vexing parse（`conflicting declaration 'NoResultType& calls'`），改为具名对象 `nrt(arg)`。
5. `result_of<int (*)(int)>` 因函数类型不完整不可用；改为 `typedef int (*fp_t)(int); result_of<fp_t(int)>`。
6. 代理类型的 `operator bool` 必须**非 explicit**：cxx14 透明比较返回 `bool` 时对 `Proxy` 做复制初始化（explicit 转换不参与，报 `cannot convert 'Proxy' to 'bool' in return`）；std 侧返回 `Proxy`（自定义 `operator<`/`operator!`）。测试据此同时锁定 B-1 两侧类型与值语义。

### 5.4 测试结果

| 项 | 命令摘要 | 结果 |
|---|---|---|
| 新测试（g++，C++14） | `g++ -std=c++14 -O0 -Iinclude -Ithird_party/googletest/include <test>.cpp libgtest116w1.a -lpthread` | `constexpr` 3/3 PASS；`return_type` 6/6 PASS |
| 新测试（clang++，C++14） | 同上，`clang++` | `constexpr` 3/3 PASS；`return_type` 6/6 PASS |
| 严格告警（g++/clang++） | `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -fsyntax-only` | 两新 TU 两编译器均 0 告警通过 |
| 全套 functional（g++） | 见 §6 `run_functional_suite.sh`（unit/regression `-std=c++98`，cxx14 `-std=c++14`） | **24/24 二进制 PASS**；111+13+29 = **153/153 TEST PASS** |
| cxx14 functional（clang++） | 6 个 TU 逐一编译运行 | **6/6 二进制 PASS**；29/29 TEST PASS |
| 修复前/后 constexpr 探针 | `probe_function_objects.cpp`（HEAD 前缀 vs 当前 include） | 30/30 cxx14 断言失败（60 error 行）→ **0 失败** |
| C++98/11 回归探针 | `probe_function_objects_cxx98.cpp` `-std=c++98/11/14`；`probe_legacy.cpp` `-std=c++98/11` 严格告警 | 全部 rc=0 |
| constexpr 对象探针 | `probe_constexpr_obj.cpp`（g++/clang++ 严格告警） | 通过（空函数对象为字面类型、默认构造 + 调用可用于常量表达式） |

## 6. 变更文件与验证证据

### 6.1 最终变更（本 worker 真实 diff；不包含他人文件）

```
$ git diff --numstat -- include/cxx14/functional/function_objects.hpp include/cxx14/detail/container/functional.hpp
22	20	include/cxx14/detail/container/functional.hpp   # worker-7 按协调落地（跨写域）
11	0	include/cxx14/functional/function_objects.hpp   # 本 worker
$ git status --short -- include/cxx14/functional include/cxx14/detail/container/functional.hpp tests/cxx14/functional docs/验证/1.1.6/functional.md
 M include/cxx14/detail/container/functional.hpp
 M include/cxx14/functional/function_objects.hpp
?? tests/cxx14/functional/functional_cxx14_constexpr_test.cpp
?? tests/cxx14/functional/functional_cxx14_return_type_test.cpp
?? docs/验证/1.1.6/functional.md
```

- `include/cxx14/functional/function_objects.hpp`：+11 行（`#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`；9 个透明 `<void>` + `less<T>` 的 `operator()` 前加 `CXX14_DETAIL_CONSTEXPR`）。
- `include/cxx14/detail/container/functional.hpp`（跨写域）：+22/−20（同款 include；20 个 `CXX14_DETAIL_CONSTEXPR`，覆盖 18 个公开非透明标准函数对象 + 内部 `less<T>` + `identity`）；未改任何返回类型/形参/基类/别名/`using` 导出。
- 未改动：`functional.hpp`、`result_of.hpp`、`invoke.hpp`、`reference_wrapper.hpp`、`mem_fn.hpp`、`bind.hpp`、`function.hpp`、`functional_hash.hpp`、共享平台头、根文档、`tests/CMakeLists.txt`、契约文件、负向用例、版本头。

### 6.2 真实执行命令与输出摘要

```text
# 1) 独立 gtest 静态库（自建，不复用 build-1.1.6）
$ g++ -std=c++14 -O0 -Ithird_party/googletest/include -Ithird_party/googletest -c third_party/googletest/src/gtest-all.cc -o /tmp/cxx14-116-worker1/gtest/gtest-all.o
$ g++ -std=c++14 -O0 -Ithird_party/googletest/include -Ithird_party/googletest -c third_party/googletest/src/gtest_main.cc -o /tmp/cxx14-116-worker1/gtest/gtest_main.o
$ ar rcs /tmp/cxx14-116-worker1/libgtest116w1.a /tmp/cxx14-116-worker1/gtest/gtest-all.o /tmp/cxx14-116-worker1/gtest/gtest_main.o

# 2) 全套 functional 回归（unit/regression C++98，cxx14 C++14；脚本 /tmp/cxx14-116-worker1/run_functional_suite.sh）
$ /tmp/cxx14-116-worker1/run_functional_suite.sh
PASS unit_*（14 个二进制，111 tests）...
PASS reg_*（4 个二进制，13 tests）...
PASS cxx14_*（6 个二进制，29 tests）...
SUMMARY pass=24 fail=0

# 3) clang++ cxx14 functional 6 个 TU
PASS clang functional_cxx14_a_review_test [ PASSED ] 7 tests
PASS clang functional_cxx14_constexpr_test [ PASSED ] 3 tests
PASS clang functional_cxx14_lvalue_ref_result_test [ PASSED ] 3 tests
PASS clang functional_cxx14_return_type_test [ PASSED ] 6 tests
PASS clang functional_cxx14_trait_parity_test [ PASSED ] 2 tests
PASS clang functional_noexcept_test [ PASSED ] 8 tests
clang summary ok=6 bad=0

# 4) 修复前/后 constexpr 探针（前后对比）
$ g++ -std=c++14 -I/tmp/cxx14-116-worker1/prefix -Iinclude -fsyntax-only /tmp/cxx14-116-worker1/probe_function_objects.cpp 2>before.err
before_rc=1 errors=60（non-constant condition 30 + call to non-constexpr 30）
$ g++ -std=c++14 -Iinclude -fsyntax-only /tmp/cxx14-116-worker1/probe_function_objects.cpp
after_rc=0
$ for std in c++98 c++11 c++14; do g++ -std=$std -Iinclude -fsyntax-only /tmp/cxx14-116-worker1/probe_function_objects_cxx98.cpp; done
全部 rc=0

# 5) 严格告警 C++14 新测试（g++/clang++）与 C++98/11 探针
$ g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -fsyntax-only tests/cxx14/functional/functional_cxx14_constexpr_test.cpp
$ g++ ... functional_cxx14_return_type_test.cpp     # 均 OK
$ clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors ...  # 均 OK
$ g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only /tmp/cxx14-116-worker1/probe_legacy.cpp
$ g++ -std=c++11 ...  # 均 OK

# 6) 仓库门禁（全量/单模块，真实输出）
$ python3 tools/test_purity.py --module functional
  规则计数：R1=0 ... R16=0；小结：16 项，FAIL 0 项
$ python3 tools/check_contract_refs.py --module functional
  functional A/B 接口契约行覆盖 PASS；契约标记 187 个（20 个文件）；5 项 FAIL 0
$ python3 tools/check_license_headers.py
  license headers: total=923 derived=68 self=855 bad=0
$ python3 tools/check_test_includes.py
  PASS（1203 条 cxx14 include，0 条 detail include，0 个 detail 测试目录）
$ python3 tools/check_layout.py
  布局合规：伞头 → 模块聚合头 → 细头/detail 的两级公开面保持完整（160 个头，763 个消费者文件）
$ python3 tools/platform_guard.py
  小结：10 项，FAIL 0 项
$ python3 tools/layer_guard.py
  PASS（头文件 160，include 边 636，违规 0，悬空 0）
```

### 6.3 未执行项（如实声明）

- 全量 `cmake -S . -B build-1.1.6` / `ninja` / `ctest`：按 brief 由 lead 统一构建，本 worker 未运行，也未触碰 `build-1.1.6`。
- 负向用例（`tests/negative/functional/`）：本轮未修改、未重跑（1.1.6 不改负向；1.1.11 专项）。
- 覆盖率门禁 `tools/coverage_report.py --gate`：未运行（需全量测试构建与覆盖率数据）。
- GCC 6.4 实机 / 三机严格验证：未运行；仅作仓库内源码对照。
- 既有 unit/regression 的 clang++ 重跑：仅 cxx14 functional 6 TU 用 clang++ 重跑；unit/regression 用 g++ C++98 模式重跑。

## 7. 跨模块发现、风险与 1.1.7 交接

1. **跨写域 P0 协作（已闭环）**：`cxx14::plus/minus/.../bit_*/identity` 的 `operator()` 定义在 `include/cxx14/detail/container/functional.hpp`（container 写域），而它们经 `using` 导出为 functional 公开面；本 worker 只读审计发现后未越界修改，登记并 `send_message` 通知 lead 与 worker-7；worker-7 按 lead 协调补齐 20 处 `CXX14_DETAIL_CONSTEXPR` 后，本 worker 已在当前工作树复测通过（§6）。lead 提交时请将该文件改动与 container 报告一并归档；若需拆分归属，以 worker-7 的 container 提交为主、functional 报告引用其 diff 即可。
2. **1.1.6 新增 B 登记（需 lead/契约 owner 收口）**：
   - B-1 透明比较/逻辑代理返回 `bool`（C++14 std 返回代理类型）；
   - B-2 透明算术/位运算 `<void>` 10 个特化缺失（`plus<void>` 等硬错，`bit_not<void>` 为既有 C）；
   - B-3 `mem_fn` 临时 PMD 返回 `const R&` vs std `R&&`，且契约 #21 文案“按值”需更正；
   - B-4 `result_of<PMD(const Obj&)>`/`<PMD(Obj&&)>` 弱结果 `_Res&`（既有 #51/#53 具体化）；
   - B-10 GCC 6.4 内部 `_Mem_fn_base`/`__do_wrap` 的 constexpr 不追随（公开工厂非 constexpr）。
3. **风险**：B-1 仅在代理返回类型场景可观察（值语义一致）；B-3 引用绑定生命周期与 std 相同（完整表达式末销毁），但 `decltype` 为 `const int&`（不能移动）；B-4 在 `result_of` 上不能区分 const 对象/右值对象，调用方需以 `invoke` 的 `decltype` 或显式类型替代；B-2 的缺失会让从 std 迁移的 `plus<>` 用户编译失败（替代：写具体类型或 C++14 模式用 std）。
4. **1.1.7 交接**：① 透明算术/位运算 B/C 行（B-1/B-2/B-4 等新 B 登记）与 1.1.11 负向用例；② 1.1.5 报告历史计数不回改（契约头部旧计数与 #21 措辞已由 worker-7 task-124 同步）；③ `function.hpp:2780` `_Ref_manager` 死代码；④ 如需将 `_Mem_fn_base` 等内部构造改为 constexpr，须整体评估 `mem_fn`/`bind` 工厂常量求值语义（C++14 标准不要求，优先级低）。
5. **未发现**：`function` 9 档、`hash`、`bind` 0~8 元、`reference_wrapper`、`invoke` 的返回类型/auto/顶层 const 无新增 P0；C++98 模式未被破坏（unit/regression 全绿、C++98 严格探针通过）；无共享平台头/根文档改动需求。
