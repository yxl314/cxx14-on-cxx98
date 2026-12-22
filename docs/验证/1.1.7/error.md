# error 模块 1.1.7 审查报告（virtual / override / final）

- 模块：error（公开聚合头 `include/cxx14/error/error.hpp`：`exception_ptr`/`nested_exception`/`throw_with_nested`/`rethrow_if_nested`、`error_category`/`error_code`/`error_condition`/`system_error`/`errc`，以及 C++98 inherited/forwarding 的标准异常层级）
- 任务：`task-170`（owner worker-7，1.1.7 审查线程池；顺序 task-170 error → task-175 cstddef → task-171 chrono）
- 分支 / 基线提交：`ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree）
- 审查日期：2026-12-21
- 工作树基线：`git status --short` 显示 1.1.7 启动后 T0/T1（`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`）与其它 worker 模块已有并发改动；本任务仅改/新增下列 10 个文件：
  - `include/cxx14/error/exception.hpp`（+19 / −6；576 → 589 行）
  - `include/cxx14/error/system_error.hpp`（+14 / −8；675 → 681 行）
  - `tests/cxx14/error/error_cxx14_override_final_test.cpp`（新增，719 行，9 TEST / 11 个 `CONTRACT: error:` 标记）
  - `tests/unit/error/error_polymorphism_test.cpp`（新增，143 行，5 TEST）
  - `tests/negative/error/neg_error_override_missing_const.cpp`（新增，23 行，`NEG-STD: c++14`）
  - `tests/negative/error/neg_error_override_wrong_return.cpp`（新增，22 行，`NEG-STD: c++14`）
  - `tests/negative/error/neg_error_override_looser_noexcept.cpp`（新增，23 行，`NEG-STD: c++14`）
  - `tests/negative/error/neg_error_throw_with_nested_deleted_copy.cpp`（新增，28 行，`NEG-STD: c++14`）
  - `docs/test-contract/error.md`（+24 / −6；368 → 386 行）
  - `docs/验证/1.1.7/error.md`（新增，本报告）
- 独立构建/验证目录：`/tmp/cxx14-117-worker7`（未使用共享 `build-1.1.6`/`build-1.1.7`；gtest 1.8.1 以 `-isystem third_party/googletest/include` 引入，对象 `gtest-all.o`/`gtest_main.o`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`）。

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **1**：用户 `final` 类（含 `final` 派生 `nested_exception`）调用 `throw_with_nested` 时，库内部 `_Nested_exception<_Tp>` 直接继承该 final 类 → 库头硬错误 | 已修复：`exception.hpp:499-518` 不包装条件加 `CXX14_DETAIL_IS_FINAL(_Tp)`（T0 `override_spec.hpp:41`），final 类型原样 `throw __t;`；红→绿证据见 §3 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；无 B 级降级处理 |
| **P2** | **0** | 文档/测试同步随本任务完成（契约 §15 + 负向表 #16–#20 + §0 计数；本报告；新增 3 组测试）；`docs/验证/1.1.6/error.md` 为历史快照不回改 |
| **B 类边界** | **5 项登记（1 新增、4 沿用）** | 新增 B-1：C++98/C++11 无 `override`/`final` 编译期检查（宏展开空）；沿用/登记：B-2 GCC<4.7 `CXX14_DETAIL_IS_FINAL` 回退 0、B-3 `error_category::operator<` 裸指针序、B-4 `throw_with_nested` 的 `const _Tp&` 转发载体、B-5 `system_error` 析构未 `final`（为派生保留） |
| **C 类（明确不提供）** | 1 | `is_final` 维持 C 类不提供（范围 §4 已确认）；`__is_final` 仅经 T0 `CXX14_DETAIL_IS_FINAL` 内部使用；error 无公开 `is_final` 接口 |
| **override 站点** | 10 处 | `system_error.hpp` 9 处（`what()` + `_Generic`/`_System` 8 个覆写）、`exception.hpp` 1 处（`~_Nested_exception`）补 `CXX14_DETAIL_OVERRIDE`（C++14 编译器校验签名/返回型/异常规范；`-Wsuggest-override` 9 → 0） |

- **P0 判定依据**：C++14 `[except.nested]` 要求 `throw_with_nested` 对任意可拷贝类型工作；`final` 类本身必须可原样抛出（GCC 6.4 `bits/nested_exception.h` 以 `!__is_final(_Up)` 守卫，不包装 final 类型）。本库修复前 `struct F final { int v; }; cxx14::throw_with_nested(F(4));` 在 `-std=c++14` 严格档实测失败：g++ `error: cannot derive from 'final' base`（实例化点 `exception.hpp:457` 旧行号，`_Nested_exception : public _Except, public nested_exception`）、clang++ `error: base class ... is marked 'final'`；用户无法按标准使用该 API，属库头硬错误 → P0。`final F : nested_exception` 与标量 `int` 在同探针中一并校验（修复后均 rc=0）。
- **范围对照**：`接口属性审查范围.md` §4.2 公开多态类清单中 error 3 个（`nested_exception`、`error_category`、`system_error`）；§4.3 P0 专项「用户 final 类型被库内部派生硬错误」中 `throw_with_nested` 落点即 error；override 缺口预审登记 9 处（均 `system_error.hpp`）全部命中，另发现 `_Nested_exception` 显式析构覆写 1 处（`exception.hpp:475`，1.1.5/1.1.6 既有实现）一并补 `override` 纳入编译期校验。
- **验证概览**：新 cxx14 TU **9/9 PASS**（g++ 与 clang++ 严格档）；全 cxx14/error 3 TU **18/18 PASS**；unit/error 12 TU **106/106 PASS**（C++98 严格档）；负向 error **20/20 PASS**（g++ 与 clang++，含新增 4 条 `NEG-STD: c++14`）；final 探针与聚合头自足编译 c++98/c++11/c++14 全 OK；`-Wsuggest-override` 两编译器 0 warning；门禁 `test_purity` 16/16、`check_contract_refs --module error` 5/5、`check_test_includes` PASS（1238 条）、`check_license_headers` bad=0、`layer_guard` PASS（161 头/0 违规）、`platform_guard` 10/10；error 写域 `git diff --check` rc=0。全量 `ctest`/覆盖率由 lead 合并后统一跑。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（1.1.7 属性族 `virtual`/`override`/`final`；§4.2 error 3 公开多态类与 override 缺口、§4.3 P0 专项 `throw_with_nested` final、§4.4 T0 `override_spec.hpp`/`CXX14_DETAIL_IS_FINAL`、§4.5 task-170）、`docs/1.1.7计划书.md` §0/§1/§5（报告模板 · 严格档 · 负向 `NEG-STD` · 不写宿主 std 实现定义差异）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`。
- 审查口径（沿 brief）：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、公开虚函数覆盖签名/返回型/异常规范可观察错误、`override` 未生效（C++14 可观察）、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 final 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98/平台载体边界，不写 A；**P2** = 测试/契约/文档；**C** = 明确不提供。
- 基线环境：`Linux 7.0.0-31-generic` x86_64，Ubuntu 26.04.1 LTS；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 unit 用 `-std=c++98`，cxx14 用 `-std=c++14`）。GCC 6.4 仅仓库源码对照（`third_party/gcc-6.4/include/c++/6/bits/nested_exception.h`、`system_error`、`bits/system_error.h`），未实机。
- T0/T1 依赖（lead 已完成，task-161/162，本任务只读引用）：
  - `include/cxx14/detail/platform/compiler/override_spec.hpp`：`CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`（仅 C++14+ 展开为 `override`/`final`；C++98/C++11 空，B-1 宏口径）与 `CXX14_DETAIL_IS_FINAL(_Tp)`（`__is_final(_Tp)`；GCC<4.7 回退 0）；由 `platform.hpp:51` include，`exception.hpp:48`、`system_error.hpp:73` 已包含 `platform.hpp`。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（缺省 `c++98`），固定 `LC_ALL=C` 英文诊断，NEG-EXPECT 恰 1 条正则、NEG-LINE 恰 1 处。
- 1.1.6 已发布语义保持：`error_category()` 的 `CXX14_DETAIL_CONSTEXPR`（`system_error.hpp:259`）、`exception_ptr`/`nested_exception` 全族异常规范、C++98 inherited/forwarding `using` 名单与 `errc` 双特化均未改动；`error.md` §1 的 53 行 A/B/C/D 契约行与标记未动。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构

| 类别 | 对象（当前行号） | 审计结果 |
|---|---|---|
| 公开多态类 1 | `nested_exception`（`exception.hpp:428-462`） | `virtual ~nested_exception() CXX14_DETAIL_NOEXCEPT { }`（`:443`）public、虚、`noexcept`；无其它虚函数；拷贝/赋值默认（`exception_ptr` 成员，可拷贝）——与 GCC 6.4 一致，无缺口 |
| 公开多态类 2 | `error_category`（`system_error.hpp:253-293`） | 虚析构 `:261`（public、`CXX14_DETAIL_NOEXCEPT`）；纯虚 `name()` `:263`（`const noexcept = 0`）、`message(int)` `:266`（`const = 0`）；虚 `default_error_condition` `:269`、`equivalent(int,const error_condition&)` `:272`、`equivalent(const error_code&,int)` `:275`（均 `noexcept`）；拷贝私有 `:291-292`；全部与 GCC 6.4/标准一致，无缺口 |
| 公开多态类 3 | `system_error`（`system_error.hpp:498-537`） | 派生 `::std::runtime_error`；虚析构 `:525`（public、`CXX14_DETAIL_NOEXCEPT`）；`what()` `:536-537` 覆写（返回 `runtime_error::what()`，`noexcept` + `override`）；`code()` 为 `const error_code&` 非虚。`what()` 为本库显式覆写（MSVC STL `runtime_error::what()` 异常规范差异；std 的 `system_error` 声明成员 `what()`），补 `override` 不改变签名/语义 |
| 内部类 / final 候选 | `_Nested_exception<_Except>`（`exception.hpp:459-476`） | 私有实现（不进公开面）；显式析构 `:475` 原为 `~_Nested_exception() CXX14_DETAIL_NOEXCEPT`（覆写 `nested_exception` 虚析构），本轮补 `CXX14_DETAIL_OVERRIDE` 纳入 C++14 编译期校验；不标 `final`（保留实现灵活性，非公开面；无 `final` 带来的可观察差异） |
| override 站点 | `system_error.hpp` 9 处 + `exception.hpp` 1 处 | 见 §0；`-Wsuggest-override` 修复前 g++/clang++ 各 9 条 warning，修复后 0；C++98/C++11 宏空，无措辞/语法变化 |
| final 用户类型 | `final F`、`final FN : nested_exception`、标量 `int` | 修复前 `F`/`FN` 实例化 `_Nested_exception` 硬错误（P0，§3）；修复后 `F` 原样抛、`FN` 原样抛（已派生 `nested_exception`）、标量原样抛；非 final 普通类仍包装 `_Nested_exception` 且 `nested_ptr()`/重抛语义不变 |
| 访问控制 | 三公开类成员 | 公开：析构、`name`/`message`、`what`/`code`、`nested_ptr`/`rethrow_nested`；`error_category` 拷贝构造/赋值私有（A 类约束，负向锁定）；`error_category()` 构造公开；`_Nested_exception` 及其成员内部/实现细节；`r` 无 `protected` 非预期暴露 |
| 多态删除 / 虚派发 | 三类 | `delete` 经 `error_category*`/`nested_exception*`/`std::exception*` 调用派生析构（含用户派生类别/异常）；`system_error` 经 `std::runtime_error&`/`std::exception&` 调 `what()` 派发一致；新 cxx14 TU + unit C++98 TU 双重锁定 |

- 标准与 GCC 6.4 对照：`[class.virtual]`/`[class.derived]`/`[except.spec]`/`[class.dtor]`；`[except.nested]` `throw_with_nested`；`[syserr.errcat.*]`/`[syserr.errcode.*]`/`[syserr.syserr.*]`。GCC 6.4 `system_error:66-120` 派生类未标 `override`（C++14 允许不写）；`system_error:333-365` 的 `system_error` 未覆写 `what()`（文本直接继承 `runtime_error`），本库为兼容 MSVC STL `runtime_error::what()` 异常规范差异显式覆写。本库按 1.1.7 属性族补齐 `CXX14_DETAIL_OVERRIDE`，使 C++14 档由编译器校验覆盖签名/返回型/异常规范（`-Wsuggest-override` 0），语义与 GCC 6.4 等价（不改变虚表/签名/异常规范）。
- 不修改项：`error_category` 的 `operator<`（裸指针比较，既有 B-3）；`system_error::what()` 保留覆写（非删除）；`_Nested_exception` 不标 `final`；`nested_exception` 拷贝语义不变。

## 3. P0 修复：`throw_with_nested` 对用户 `final` 类型硬错误

- **问题**：`exception.hpp:499-518` 的 `throw_with_nested` 先决定是否包装：
  - 修复前：`__throw_with_nested_impl(__t, integral_constant<bool, !is_class<_Tp>::value || is_base_of<nested_exception, _Tp>::value>())`。
  - 对 `struct F final { int v; };`：`is_class` 真、非 `nested_exception` 派生 → 走 `false_type` → `throw _Nested_exception<F>(__t);`；实例化 `struct _Nested_exception : public _Except, public nested_exception`（`:459`）时 `_Except=F` 为 `final` → 编译错误。
  - 修复前探针（旧头 `git show HEAD:include/cxx14/error/exception.hpp` 快照 + `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：
    - g++：`error: cannot derive from 'final' base 'F' in derived type 'cxx14::_Nested_exception<F>'`（实例化栈含 `exception.hpp:457`/`throw_with_nested`）；
    - clang++：`error: base class 'F' is marked 'final'`（同上）。
- **修复**（`include/cxx14/error/exception.hpp:499-518`）：不包装条件改为
  `!is_class<_Tp>::value || is_base_of<nested_exception, _Tp>::value || CXX14_DETAIL_IS_FINAL(_Tp)`。
  - 与 GCC 6.4 等价性：GCC `__nest = is_class<_Up> && !__is_final(_Up) && !is_base_of<nested_exception,_Up>`，`__nest` 为真时包装；本实现 `true_type` 分支为「不包装、直接 `throw __t;`」，条件 `!is_class || is_base_of || __is_final` 恰为 `!__nest`——两分支语义与 GCC 一致（GCC true/false 命名相反但行为等价，注释已写明）。
  - `CXX14_DETAIL_IS_FINAL(_Tp)`：C++14 档经 T0 `override_spec.hpp:41` 展开 `__is_final(_Tp)`；C++98/C++11 档宏为空、该表达式仍为编译器内建 `__is_final`（本机 g++ 15/clang++ 22 在 C++98 模式可用；GCC<4.7 回退 0，见 B-2）。
  - 另补 `_Nested_exception::~_Nested_exception()`（`:475`）`CXX14_DETAIL_OVERRIDE`，纳入 C++14 覆盖校验（与 P0 同一症状面：`_Nested_exception` 覆盖 `nested_exception` 虚析构）。
- **修复后红→绿**：
  - Python 生成 `/tmp/cxx14-117-worker7/probe_final_after.cpp`：`F(4)` 原样抛、`FN(5)`（`final : nested_exception`）原样抛、`int 7` 原样抛；g++ 与 clang++ 严格 C++14 均编译 rc=0、运行 **rc=0**。
  - 新增 `tests/cxx14/error/error_cxx14_override_final_test.cpp` 9 TEST 覆盖：trait 对拍、`override` 关键字直接覆写 `error_category` 5 虚函数、final 派生类别/异常类/`nested_exception`、纯虚抽象性、虚析构/多态删除、`what()` 经 `std::runtime_error&`/`std::exception&` 派发、final 类型 `throw_with_nested` 原样抛 / 非 final 包装 / `rethrow_if_nested`（final 多态、非多态、nested 派生）。
  - 负向 `neg_error_throw_with_nested_deleted_copy.cpp`（`NEG-STD: c++14`）锁定「`final` 不可拷贝类型走原样抛出路径，错误应为拷贝被删除而非 `derive from final`」：若 P0 回退成包装路径，诊断变成 `cannot derive from 'final' base` / `base class ... marked 'final'`，与 NEG-EXPECT `use of deleted|call to deleted|deleted constructor|deleted function` 不符 → 负向失败，形成回归锁。
- **影响面**：仅 `final` 用户类型走新分支；非 final 普通类/`nested_exception` 派生类/非类类型路径与修复前完全一致；C++98/C++11 宏不影响既有编译/运行（聚合头 c++98/c++11/c++14 自足编译 rc=0；unit C++98 106/106 PASS）。

## 4. 测试变更

- **新增 C++14 对拍/属性 TU**：`tests/cxx14/error/error_cxx14_override_final_test.cpp`（719 行，9 TEST，11 个 `CONTRACT: error:` 标记指向 §1 #14/#15/#16/#19/#26，90 条 `static_assert`/`EXPECT_*`/`ASSERT_*` 断言；只 include `<cxx14/error/error.hpp>` + gtest + 标准头，无宏/无 `detail`/无 `using namespace std`）：
  - `PublicPolymorphicTraitsMatchStd`：`is_polymorphic`/`has_virtual_destructor`/`is_abstract` 与 std 对拍；`throw_with_nested` 签名可用性。
  - `ErrorCategoryOverridesDispatchThroughBase`：用户类别用 C++14 `override` 关键字覆写 5 个虚函数，经 `error_category&` 派发。
  - `ErrorCategoryVirtualDestructorRunsThroughBase`：`delete error_category*` 触发派生析构。
  - `SystemErrorWhatOverrideDispatchesThroughStandardBases`：`what()` 经 `std::runtime_error&`/`std::exception&` 派发且文本一致。
  - `SystemErrorSupportsUserOverrideAndPolymorphicDelete` / `NestedExceptionSupportsUserOverrideAndPolymorphicDelete`：用户派生 overrides + 多态删除。
  - `ThrowWithNestedFinalClassThrowsAsIs` / `ThrowWithNestedNonFinalSemanticsUnchanged` / `RethrowIfNestedFinalTypeSemantics`：final 原样抛、非 final 包装/`nested_ptr`/重抛、final 多态/非多态/`nested_exception` 派生的 `rethrow_if_nested`。
  - 编译：g++/clang++ `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 0 告警；运行 **9/9 PASS**（两编译器）。
- **新增 C++98 unit 多态 TU**：`tests/unit/error/error_polymorphism_test.cpp`（143 行，5 TEST）：`what()` 经标准基类派发、用户覆写派发、`error_category`/`nested_exception`/`system_error` 虚析构经基类调用；C++98 严格档 5/5 PASS；unit/error 合计 12 TU / **106 TEST** PASS（两编译器）。
- **新增负向 4 条**（`tests/negative/error/`，均 `// NEG-STD: c++14`、恰 1 条 NEG-EXPECT/1 处 NEG-LINE，只 include `<cxx14/error/error.hpp>`）：
  - `neg_error_override_missing_const.cpp`：缺 `const` 的 `override` → `marked .override|does not override|hides virtual member|did not override`；
  - `neg_error_override_wrong_return.cpp`：覆写返回型不匹配 → `conflicting return type|different return type|not covariant|return type.*differ`；
  - `neg_error_override_looser_noexcept.cpp`：覆写异常规范更松 → `looser exception specification|exception specification.*more lax|more lax than base`；
  - `neg_error_throw_with_nested_deleted_copy.cpp`：final 不可拷贝类型不被包装（拷贝删除而非 derive from final）→ `use of deleted|call to deleted|deleted constructor|deleted function`。
  - 负向 error 合计 **20/20 PASS**（g++ 与 clang++；既有 16 条未跳过/弱化）。
- **既有测试**：`tests/cxx14/error/` 既有 2 TU（noexcept 5 + constexpr 4）= 9 TEST 保留且 PASS；`tests/unit/error/` 既有 11 TU 全部 PASS；`tests/negative/error/` 既有 16 条 PASS；既有 cxx14 对拍断言未改。
- **契约同步**（`docs/test-contract/error.md`，+24/−6）：§0 头文件行数（exception 589、system_error 681、合计 1310）、测试计数（unit 12 TU/106 TEST、cxx14 3 TU/18 TEST、负向 20）；§3 增补 #16 `neg_string_not_exported`（既有文件补入表）与 #17–#20 四条 `NEG-STD: c++14`；§6 清单同步；新增 **§15 「1.1.7 virtual / override / final 复核」**（P0、override 10 处、多态/访问控制审计、B 边界、测试与验证、残余边界）；§1 53 行 A/B/C/D 契约行与 `CONTRACT` 标记未动。

## 5. B 类边界与 C 类

| 边界 | 内容 | 证据 / 处置 |
|---|---|---|
| **B-1** | C++98/C++11 档 `CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL` 展开为空 → 无编译器 `override`/`final` 校验（C++98 无关键字，语言边界） | `override_spec.hpp`；C++98 严格档全量 unit/负向/聚合头编译运行 PASS（`-std=c++98 -Werror -pedantic-errors`）；C++14 档由 4 条负向 C 组用例承担校验（§4） |
| **B-2** | GCC<4.7 无 `__is_final` 内建 → `CXX14_DETAIL_IS_FINAL` 回退 `0`，`throw_with_nested` 对 final 类型回到包装路径（旧编译器边界） | `override_spec.hpp` 回退分支；本机 g++ 15/clang++ 22 不触发；范围 §4.4 已登记 |
| **B-3** | `error_category::operator<` 用原始指针 `<`（GCC 6.4 用 `std::less<const error_category*>`；C++14 strict total order 语义差异，跨不相关对象比较非标准保证） | 既有 1.1.5/1.1.6 B 边界（契约 B 类 #19 说明），1.1.7 范围外，未改；不影响虚函数/多态/覆盖面 |
| **B-4** | `throw_with_nested` 的 `_Tp&&` → `const _Tp&`（C++98 无转发引用；数组实参衰变保留元素 cv） | 既有 §12/§13 B 边界，沿用；新增 final/非 final/标量用例锁定语义 |
| **B-5** | `system_error` 析构未显式 `final`（保留可派生性；`system_error` 本身可派生且标准不禁止） | 设计选择，记录；虚析构 `noexcept`/public 已校验；不影响 P0/P1 |
| **C 类** | `is_final` 不提供（范围 §4 已确认）；`__is_final` 仅 T0 内部入口；error 无公开 `is_final`/`is_finally` 接口 | `error` 三头无 `is_final`；契约 #53 行集合不变；负向无需新增（T0 已由 tuple smart_ptr 等覆盖） |

- P1（C++98 可近似、本轮未做）：**0 项**。

## 6. P1 / P2

- **P1**：0。
- **P2**：全部随本任务完成——契约 §15 + §0 计数 + §3 负向表 #16–#20；新增 3 组测试；本报告；`docs/验证/1.1.6/error.md` 保持历史快照不修改。无遗留 P2。
- **跨平台补充（2026-12-22，win11 MSVC x64/x86 最终验证）**：MSVC 对 try/catch 全覆盖探针的末尾不可达 `return` 报 C4702（`/WX` 下 C2220），已删除 5 行不可达 return（724→719 行；含 `throw_derived_payload_probe` 末尾 `return 4`；测试语义、断言、TEST 数不变）；g++/clang++ 严格档复编译通过。
- 交付物路径：`docs/验证/1.1.7/error.md`（本文件）、`docs/test-contract/error.md`、5 个新测试文件、2 个库头。

## 7. 验证命令与真实结果

独立性说明：以下均在本机用 `g++ 15.2.0` / `clang++ 22.1.2` 直接编译/运行或门禁脚本执行；gtest 1.8.1 对象由本 worker 自建于 `/tmp/cxx14-117-worker7/gtest_build/`（`-isystem` 引入 gtest 头以免严格档被 gtest C++98 头告警污染）；未使用共享 `build-1.1.6`；未伪造任何结果。

```bash
# 1) 新 cxx14 TU（两编译器，严格档）
g++   -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude \
  -isystem third_party/googletest/include \
  tests/cxx14/error/error_cxx14_override_final_test.cpp \
  /tmp/cxx14-117-worker7/gtest_build/gtest-all.o /tmp/cxx14-117-worker7/gtest_build/gtest_main.o \
  -lpthread -o /tmp/cxx14-117-worker7/error/g++_error_cxx14_override_final_test
# clang++ 同命令（换编译器与输出名）；运行：9/9 PASS（两编译器）

# 2) 全 cxx14/error（3 TU：spec 5 + constexpr 4 + override/final 9）
#    -> 18/18 PASS（g++ 与 clang++ 各一遍，严格档）
# 3) 全 unit/error（12 TU，-std=c++98 -O2 -Iinclude -I tests -isystem gtest）
#    -> 12 TU 全绿、106/106 PASS（g++ 与 clang++ 各一遍）
# 4) 负向 error（含新增 4 条 NEG-STD: c++14）
python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --module error
python3 tools/run_negative_tests.py --repo . --cxx clang++ --jobs 4 --module error
#    -> 20 项 PASS、FAIL 0（两编译器各一遍）
# 5) final P0 探针 + 聚合头自足编译
#    g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude probe_final_after.cpp
#    -> 编译/运行 rc=0（两编译器）
#    g++/clang++ -std={c++98,c++11,c++14} -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only hdr.cpp
#    -> 6/6 rc=0
# 6) -Wsuggest-override（C++14 严格档聚合头）
#    修复前：9 条 warning/C++ 编译器；修复后：0（g++ rc=0、clang++ rc=0）
# 7) 门禁
python3 tools/test_purity.py --repo . --module error --gate     # 16 项 FAIL 0
python3 tools/check_contract_refs.py --repo . --module error    # 5 项 FAIL 0（A/B 45、B 边界 0、215 标记/17 文件）
python3 tools/check_test_includes.py --repo .                   # PASS（1238 条 include，21 头）
python3 tools/check_license_headers.py --repo .                 # total=955 derived=68 self=887 bad=0
python3 tools/layer_guard.py --repo .                           # PASS（161 头，违规 0，悬空 0）
python3 tools/platform_guard.py --repo .                        # 10 项 FAIL 0
git diff --check -- include/cxx14/error tests/cxx14/error tests/unit/error \
  tests/negative/error docs/test-contract/error.md              # rc=0
```

- 真实结果汇总：cxx14/error 18/18 PASS；unit/error 106/106 PASS；negative/error 20/20 PASS（两编译器）；final 探针 rc=0；聚合头自足编译 6/6 rc=0；`-Wsuggest-override` 0 warning；门禁 6 项全 PASS（数字如上）；error 写域 `git diff --check` rc=0。
- **未执行项（如实登记）**：全量 `ctest`/`cmake`（共享构建由 lead 合并后统一跑）、`coverage_report.py`（本轮未采覆盖率）、GCC 6.4 实机（仅源码对照）、MSVC/Windows 实机、C++11 档运行测试（仅聚合头 `-fsyntax-only` 与 C++98/C++14 运行）、三机/九机矩阵。

## 8. 跨模块登记（需 lead 处理/知晓）

- **仓内他域告警**：`git diff --check`（全仓）报 `include/cxx14/smart_ptr/shared_ptr_base.hpp:289: trailing whitespace.`（`+   \`__alloc_rebind\` 直接作别名、不派生。*/ ` 行尾空格）——属 smart_ptr 写域，本任务未改；请 lead 转交 smart_ptr owner 或合并前清理。error 写域 `git diff --check` 无告警。
- **T0 使用**：error 是 `CXX14_DETAIL_OVERRIDE`（10 处）与 `CXX14_DETAIL_IS_FINAL`（`throw_with_nested` 守卫）的首个落地模块；`platform_guard` 当前 10/10 PASS（T0 宏引用状态已随其它 worker 落地），未见需 lead 处理的共享改动。
- **契约计数**：`docs/test-contract/error.md` 变更仅本模块；`check_contract_refs --repo .` 全仓（含 error §15 新增内容）需 lead 合并后复核；当前 `--module error` 5/5 PASS。
- **共享头/根文档/CMake/tools/version**：本任务零修改（未触碰 `tests/CMakeLists.txt`、`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`、`version.hpp`、1.1.7 计划书、范围文档、其它模块报告/契约/代码/测试）。`tests/cxx14` 与 `tests/unit` 新 TU 依赖既有 GLOB 注册，无需改共享 CMake。
- **1.1.6 基线差**：`docs/验证/1.1.6/error.md` 与 1.1.6 报告目录未改；若后续合并需刷新 1.1.6 历史计数，由 lead 统一决定。

## 9. 结论与残余风险

- **结论**：error 模块 1.1.7 属性族审查完成——P0 1 项（`throw_with_nested` 对用户 `final` 类型硬错误）已修复并经红→绿探针、C++14 对拍（9 TEST）、C++98 unit（5 TEST）、4 条 `NEG-STD: c++14` 负向与两编译器严格档验证；公开多态类虚析构/纯虚/覆盖/访问控制与 `-Wsuggest-override` 面 0 遗留；10 处 `override` 标注与 `__is_final` 守卫已落地；B 边界 5 项登记、C 类 `is_final` 维持不提供；P1=0、P2=0。
- **残余风险**：
  1. 仅本机 g++ 15.2.0 / clang++ 22.1.2（Linux x86_64）实测；MSVC 的 `override`/`noexcept` 语义（尤其 `system_error::what()` 覆写背景）与 GCC<4.7 的 `__is_final` 回退未在本轮实机验证，需三机（含 MSVC）与旧 GCC 配置在集成/发布前验证。
  2. `error_category::operator<` 裸指针序（B-3）与 `throw_with_nested` 的 `const _Tp&` 载体（B-4）为沿用既有 B 边界，跨编译器的严格全序/数组衰变可观察差异仍以既有契约边界为准。
  3. `tests/cxx14/error/error_cxx14_override_final_test.cpp` 依赖 `std::is_polymorphic`/`has_virtual_destructor`/`is_abstract`/`is_final` 对拍，宿主 std 实现差异仅用于能力参照（不写实现定义文本断言）；若宿主标准库有非标准行为，需以 GCC 6.4 口径复核（本机以 libstdc++ 15/clang libc++ 均 PASS）。
  4. 全量 `ctest`、覆盖率门禁、负向全仓计数由 lead 合并后统一跑；本报告计数未包含其它 worker 的并发改动。
