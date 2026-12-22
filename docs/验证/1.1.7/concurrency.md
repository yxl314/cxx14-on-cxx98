# concurrency 模块 1.1.7 审查报告（virtual / override / final）

- 模块：concurrency（公开聚合头 `include/cxx14/concurrency/concurrency.hpp`，6 个公开头：`concurrency.hpp` 54 行、`condition_variable.hpp` 547 行、`future.hpp` 4833 行、`mutex.hpp` 1544 行、`shared_mutex.hpp` 475 行、`thread.hpp` 690 行，合计 8143 行）
- 任务：`task-165`（owner worker-4，1.1.7 审查线程池；本任务为 1.1.6 task-110/111/119/130/148/159 之后的 concurrency 重模块复核）
- 分支 / 基线提交：`ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree）
- 审查日期：2026-12-21
- 工作树基线：`git status --short` 显示 1.1.7 启动后 T0/T1（`override_spec.hpp`、`platform.hpp`、`run_negative_tests.py`）与其它 worker 模块已有并发改动；本任务仅改/新增下列 8 个文件（写域 `cxx14-111-base/include/cxx14/concurrency/**`、`cxx14-111-base/tests/**`、`cxx14-111-base/docs/验证/1.1.7/concurrency.md`、`cxx14-111-base/docs/test-contract/concurrency.md`）：
  - `include/cxx14/concurrency/future.hpp`（+42 / −42；改动前 4833 行，改动后 4833 行，含 31 处 `CXX14_DETAIL_OVERRIDE`、11 处 `CXX14_DETAIL_FINAL` 与 2 行审计注释）
  - `include/cxx14/concurrency/mutex.hpp`（+12 / −9；1541 → 1544 行，9 处 `CXX14_DETAIL_OVERRIDE` + 3 行审计注释）
  - `include/cxx14/concurrency/thread.hpp`（+1 / −1；690 行，1 处 `CXX14_DETAIL_OVERRIDE`）
  - `tests/cxx14/concurrency/concurrency_cxx14_override_final_test.cpp`（新增，442 行，5 TEST / 47 `EXPECT_` / 52 处 `static_assert` / 4 个 `CONTRACT: concurrency:20` 标记）
  - `tests/unit/concurrency/future_polymorphism_test.cpp`（新增 C++98 单测，258 行，5 TEST / 5 个 `CONTRACT: concurrency:20` 标记）
  - `docs/test-contract/concurrency.md`（+43 / −4；409 → 448 行；头部行数/TU/TEST 计数、`#20` 测试列、完成状态、追加 §13）
  - `docs/验证/1.1.7/concurrency.md`（新增，本报告）
- 独立构建/验证目录：`/tmp/cxx14-117-worker4`（未使用共享 `build-1.1.6`/`build-1.1.7`）；探针与全部日志在 `/home/wpx/桌面/tmp/cxx14-117-worker4-probes/`（含 `before/include/cxx14/concurrency/` 修前头快照、`logs/*.log`）。gtest 1.8.1 以 `-isystem third_party/googletest/include` 引入；严格档统一 `-O2 -Wall -Wextra -Werror -pedantic-errors`。

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **2 项（均已修复）**：① 41 个 `override` 站点缺失 `CXX14_DETAIL_OVERRIDE`（future 31 + mutex 9 + thread 1），C++14 下覆盖签名/返回型/异常规范无编译期校验；`-Wsuggest-override` 基线实测 **110 条 warning / 36 告警站点**；② 11 个内部多态实现类缺失 `CXX14_DETAIL_FINAL`（`_Task_state` 9 元数特化、`_Deferred_state`、`_Async_state_impl`） | 已修复：按 T0 `override_spec.hpp` 补 `CXX14_DETAIL_OVERRIDE` / `CXX14_DETAIL_FINAL`（仅标注，不改行为/布局/ABI/异常规范）；修后 g++ `-Wsuggest-override` 0 warning、clang++ `-Winconsistent-missing-override` 0 warning；260 余个既有 concurrency TEST 全绿；证据见 §3、§7 |
| **P1 / P1-B** | **0** | 无「C++98 可近似但未做」项；`_Callable_base` 等 C++98 载体沿用 1.1.5 B 口径，未做降级处理 |
| **P2** | 文档/测试同步（随本任务完成） | 新增 cxx14 5 TEST + C++98 5 TEST；契约头计数（19 TU/224 TEST、4 TU/29 TEST、8143 行）、`#20` 测试列、完成状态与 §13；本报告；`docs/验证/1.1.6/concurrency.md` 为历史快照不回改 |
| **P2 跨平台测试适配** | 2026-12-22，win11 MSVC `/W4 /WX` 预验证发现 | `PublicPolymorphicSurfaceMatchesStd` 中 `typeid(cxx14::future_error(make_error_code(...)))` 触发 MSVC C4238（class rvalue used as lvalue，警告视为错误）；改为先构造命名对象 `const cxx14::future_error fe(...)` 再 `typeid(fe)`，语义/断言不变；不改库 API/行为 |
| **B 类边界** | 5 项登记（1 新增 + 4 沿用，见 §4） | B-1 C++98/C++11 无 `override`/`final` 编译期检查（宏空）；B-2 `-Wsuggest-override` 不告警析构覆写与 `system_header` 头；B-3 `_Callable_base` C++98 状态包装模拟（1.1.5 B-6 沿用）；B-4 `thread::_State` 为 `thread` public 段历史嵌套实现名；B-5 1.1.6 B#31 平台/标准边界保持（`mutex`/`once_flag` 字面类型；`future`/`shared_future` 非字面） |
| **C 类（明确不提供）** | 0 新增 | 未新增公开 `is_final` 类接口；concurrency 无此类需求 |
| **override / final 站点** | 41 override（future 31 / mutex 9 / thread 1）+ 11 final（均 future） | 全部显式标注；`future` 11 final 均为内部实现类（`_Task_state` 9 特化、`_Deferred_state`、`_Async_state_impl`）；`_Result` / `_Async_state_commonV2` / `_Callable_base` / `_State` 保持多态基类；公开类（`future_error`、`error_category`、`mutex` 族、`thread`、`future`、`shared_future` 等）均未 final |

- **1.1.6 B#31 保持**：`mutex()`/`once_flag()` C++14 字面类型 + 平凡析构（`is_literal_type` 真、可 `constexpr cxx14::mutex m;`/`constexpr cxx14::once_flag f;`）；`future()`/`shared_future()` 标准未要求 constexpr 且析构非平凡（`constexpr cxx14::future<int>`/`shared_future<int>` 仍被拒绝）——探针与 1.1.6 结论一致，未改动（见 §5）。
- **公开多态面/访问控制审计**：公开多态类 `future_error`（虚析构 `CXX14_DETAIL_NOEXCEPT`，`what()` 覆写 `std::exception`，非 final）与 `error_category`（`future_category()` 返回引用；error 模块审计范围）虚析构均 public+noexcept、`error_category` 保持抽象且拷贝私有；23 个公开类型 `!is_polymorphic`；未发现缺失虚析构/访问控制错误/纯虚未实现。
- **验证概览**：新 cxx14 TU 5/5 PASS（g++ 与 clang++ 严格档编译+运行）；新 C++98 单测 5/5 PASS（两编译器）；concurrency 全量 **26 个测试二进制 / 264 个 gtest 用例全绿**（unit 19 TU/224 TEST、regression 3 TU/11 TEST、cxx14 4 TU/29 TEST；ctest 100%，Total 5.05s）；负向 concurrency **26/26 PASS**（g++ 与 clang++）；6 模式运行探针 6/6；聚合头自足编译 c++98/c++11/c++14 两编译器 6/6；门禁 `test_purity` 16/16、`check_contract_refs --module concurrency` 5/5（29 A/B 行、289 标记/29 文件）、`check_test_includes` PASS（1263 条/21 头）、`check_license_headers` bad=0（total=978）、`check_layout` PASS（161 头）、`platform_guard` 10/10、`api_guard` PASS；本任务写域 `git diff --check` rc=0。**未执行**全量 `ctest`、覆盖率与 Windows/macOS 实机（由 lead 合并后统一跑/三机矩阵）。

## 1. 范围、口径与基线

- 依据：`接口属性审查范围.md` §4（1.1.7 属性族 `virtual`/`override`/`final`；§4.2 公开多态类清单、§4.3 P0 专项、§4.4 T0 `override_spec.hpp`/`CXX14_DETAIL_IS_FINAL`、§4.5 task-165）、`docs/1.1.7计划书.md` §0/§1/§2/§5（P0/P1/B/P2 口径、严格档、负向 `NEG-STD`、不写宿主 std/MSVC 实现差异断言）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/验证/1.1.6/concurrency.md`。
- 口径：**P0** = 公开多态类虚析构缺失/异常规范错误、纯虚未实现、公开虚函数覆盖签名/返回型/异常规范可观察错误、`override` 未生效（C++14 可观察）、`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或破坏 C++98/严格档、用户 final 类型触发库头硬错误、C++98/严格档回归；**P1** = C++98 可近似但未做；**B** = C++98/平台载体边界（登记不冒充 A）；**P2** = 测试/契约/文档。
- 基线环境：`Linux 7.0.0-31-generic` x86_64，Ubuntu 26.04.1 LTS；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`（cxx14 用 `-std=c++14`，unit 用 `-std=c++98`）。
- T0/T1 依赖（lead/其它 worker 已完成，本任务只读引用）：`include/cxx14/detail/platform/compiler/override_spec.hpp`（`CXX14_DETAIL_OVERRIDE` = C++14+ `override`、`CXX14_DETAIL_FINAL` = C++14+ `final`、`CXX14_DETAIL_IS_FINAL` = C++14 可用内建，C++98/C++11 空/回退；经 `platform.hpp` 传递）、`tests/cxx14/README.md`（C++14 标准对拍测试规则）、`tools/run_negative_tests.py`（T1 `NEG-STD: c++14` 支持）。
- 参考对照：GCC 6.4 参考源码 `third_party/gcc-6.4/include/c++/6/{future,thread,mutex,shared_mutex,condition_variable,bits/std_mutex.h}`（无 `override` 关键字；`final` 仅 5 处：`future:259` `_Result_alloc`、`future:566` `_Make_ready`、`future:1394` `_Task_state`、`future:1589` `_Deferred_state`、`future:1654` `_Async_state_impl`）；宿主 libstdc++ 15 仅作标准强制可观察语义/差异补充对照，不作实现定义 oracle。
- 审计方法：`grep -n "virtual\|override\|final\|CXX14_DETAIL_OVERRIDE\|CXX14_DETAIL_FINAL"` 全量清点 6 头 + 逐处读代码；trait 探针与运行期探针（`w4_conc_probe.cpp`/`t_traits_probe.cpp`/`t_exc_spec*.cpp`/`t_throwdtor_all.cpp`/`t_b31_probe.cpp`）；`-Wsuggest-override`（g++）/`-Winconsistent-missing-override`（clang++）基线-修复对比；独立 CMake 构建 + ctest；严格档两编译器编译/运行；门禁脚本。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构 / 访问控制

### 2.1 公开多态类（2 个可达）

| 类型 | 位置 | 虚析构 | 纯虚/覆写 | final | 结论 |
|---|---|---|---|---|---|
| `cxx14::future_error`（派生 `std::logic_error` → `std::exception`） | `future.hpp:180-196` | `virtual ~future_error() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE`（public） | `what() const noexcept override`（`std::exception` 覆写，public） | 否（允许用户派生） | 虚析构/异常规范/访问控制正确；1.1.7 补 `override`，修前 `-Wsuggest-override` 对 `what()` 告警（`future.hpp:192`） |
| `cxx14::error_category`（`future_category()` 返回 `const error_category&`；实现属 error 模块） | `future.hpp:135-148` 处 `__future_category` 派生 | 基类 `error_category` 虚析构 public `CXX14_DETAIL_NOEXCEPT`（`error/system_error.hpp:261`） | `name() const noexcept override`、`message(int) const override`（纯虚实现） | 否 | 1.1.7 补 `override`（`future.hpp:143/145`，修前 2 站点告警）；error 模块报告已审计基类本身 |

- `future_category()` 返回类型为 `const error_category&`（trait 探针 `decltype(future_category())` 断言）；`future_error` 拷贝可构造/可赋值（对拍 `std::future_error`），`std::is_final<future_error>` 为假（对拍）。
- 运行期虚派发经 `future_error&`/`logic_error&`/`exception&`/`std::exception*` 与 `error_category&` 验证（what 前缀、broken_promise、多态删除、用户派生类）。

### 2.2 公开非多态类型与布局（trait 对拍）

- 23 个公开类型 `!is_polymorphic`：`mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`once_flag`/`condition_variable`/`condition_variable_any`/`shared_timed_mutex`/`lock_guard<mutex>`/`unique_lock<mutex>`/`shared_lock<shared_timed_mutex>`/`thread`/`promise<int>`/`future<int>`/`shared_future<int>`/`packaged_task<int()>`/`launch`/`future_errc`/`future_status`/`cv_status`/`defer_lock_t`/`try_to_lock_t`/`adopt_lock_t`（g++/clang++ C++14 严格档 rc=0）。
- `is_standard_layout`：`mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`condition_variable` 为真（对拍 `std` 同类）；`future`/`shared_future`/`thread` 等标准亦非标准布局，保持。
- 拷贝封印与访问控制：`mutex` 族/`condition_variable`/`once_flag`/`thread`/`promise`/`packaged_task`/`unique_lock`/`shared_lock` 拷贝私有未定义（既有负向用例覆盖，本轮未动）；`future`/`shared_future` 公开 auto_ptr 风格拷贝转移（1.0.8 边界，未动）。

### 2.3 内部多态层次（不进入公开 API）

- `future.hpp`：`__future_base::_Result_base`（虚析构 protected；`_M_destroy` 纯虚）→ `_Result<_Res>`（`~_Result`、`_M_destroy` override；非 final，供 `_Result<_Res&>`/`_Result<void>` 派生）→ `_Result<_Res&>`/`_Result<void>`（`_M_destroy` override）；`__future_base::_State_baseV2`（虚析构；`_M_complete_async`/`_M_is_deferred_future` 纯虚/虚）→ `_Deferred_state`（final）、`_Async_state_commonV2`（非 final，供 `_Async_state_impl` 派生）→ `_Async_state_impl`（final）；`_Task_state_base<_Res(...)>` → 9 个 `_Task_state` 元数特化（`_M_run`/`_M_reset` override，全部 final）。
- `thread.hpp`：`thread::_State`（`virtual ~_State()`、`virtual void _M_run() = 0`；历史 public 嵌套名，见 B-4）→ `_State_impl<_Bound>`（`_M_run` override）。
- `mutex.hpp`：`cxx14::__once_detail`（内部命名空间）`_Callable_base`（`virtual ~_Callable_base()`；C++98 `call_once` 状态包装模拟，基类析构非 override 站点）→ `_Call0`..`_Call8`（`_M_run` override，9 处）。
- `condition_variable.hpp`/`shared_mutex.hpp`/`concurrency.hpp`：0 个虚函数；无 override/final 缺口。

### 2.4 虚析构 / 异常规范复核

- 所有公开多态类及内部多态基类析构均显式 `virtual` 且 `CXX14_DETAIL_NOEXCEPT`（C++14 档 `noexcept`；C++98 `throw()`；`_State`/`_Result`/`_Task_state_base` 等内部析构按 GCC 6.4 同口径 `noexcept`）；`error_category` 析构 `CXX14_DETAIL_NOEXCEPT`（error 模块）。
- 1.1.7 未新增/删除虚函数，未改变任何成员函数异常规范、成员布局、对象大小、ABI 或控制流；`CXX14_DETAIL_OVERRIDE`/`FINAL` 在 C++14 档展开为 `override`/`final`，C++98/C++11 档为空（严格档 `-pedantic-errors -Werror` 下 C++98/C++11 无泄漏）。

### 2.5 Gcc 6.4 / 宿主差异（登记 B，不冒充 A）

- GCC 6.4 无 `override` 标注（全模块 0 处），本库补 `CXX14_DETAIL_OVERRIDE` 属于 1.1.7 质量加固（C++14 编译器校验，不改变 API/ABI）；GCC 6.4 的 5 处 `final` 与本库 11 处为内部实现结构差异（本库 `_Result_alloc`/`_Make_ready` 不存在、`_Task_state` 为 9 元数定长特化；`_Async_state_commonV2` 同 GCC 6.4 非 final），不构成公开面差异。
- 宿主 `std::future_error`/`error_category` 仅作标准强制可观察语义（虚析构、抽象性、返回类型、trait 关系）对拍；不写宿主实现定义差异断言。

## 3. P0 判定与修复

### 3.1 P0-1：`override` 缺口 41 站点（C++14 覆盖签名编译期校验缺失）

- **现象/根因**：C++14 下 `override` 关键字可让编译器校验覆写签名/返回型/异常规范；本库 41 个覆写站点全部缺失 `CXX14_DETAIL_OVERRIDE`（1.1.5/1.1.6 未纳入该属性族；`CXX14_DETAIL_OVERRIDE` 为 T0 新增）。修复前严格档 `-Wsuggest-override` 探针（`w4_suggest_probe.cpp`，含聚合头+全部多态路径覆盖）实测：concurrency **110 条 warning / 36 告警站点**（future 27 站点：143/145/192/664/875/884/2158 各 1；`_Task_state` 18 站点各 2；2142/2150 各 9；mutex 9 站点：HEAD 行号 1218×33、1227/1238/1250/1264/1281/1299/1319/1341 各 2，即当前树 +3 行后的 `_Call0.._Call8::_M_run`；thread 0，因 `thread.hpp:18-20` `#pragma GCC system_header` 屏蔽）。`override` 类似地也未被 C++14 编译器校验（缺 `override` 时签名漂移不会报错）→ P0。
- **修复**（仅加标注，不改逻辑）：
  - `future.hpp`（31 处 override）：`__future_category::name/message`（143/145）、`future_error` 析构/`what`（190/192）、`~_Result`（633）、`_Result<_Res>::_M_destroy`（664）、`_Result<_Res&>::_M_destroy`（875）、`_Result<void>::_M_destroy`（884）、9 个 `_Task_state` 特化的 `_M_run`/`_M_reset`（1388/1402、1469/1483、1550/1564、1631/1645、1712/1726、1793/1807、1874/1888、1955/1969、2036/2050）、`_Deferred_state::_M_complete_async`/`_M_is_deferred_future`（2142/2150）、`~_Async_state_commonV2`/`_M_complete_async`（2156/2158）、`~_Async_state_impl`（2294）。
  - `mutex.hpp`（9 处）：`_Call0.._Call8::_M_run`（1221/1230/1241/1253/1267/1284/1302/1322/1344）；`_Callable_base`（`__once_detail`）为基类、其虚析构 `virtual ~_Callable_base()`（1176）非 override 站点，不作标注；`mutex.hpp:1173-1175` 为 3 行 C++98 析构规范审计注释（+3 行，1541→1544）。
  - `thread.hpp`（1 处）：`_State_impl::_M_run`（462）。
  - 合计 41 站点 = future 31 + mutex 9 + thread 1；另在 `mutex.hpp:1173-1175` 加 3 行 C++98 `_Callable_base` 析构规范说明注释（+3 行，1541 → 1544）。
- **红→绿证据**：
  - 修前基线（`logs/suggest-baseline-gcc.log`，18:58 修前采集）：总 warning 253（含当时其它模块未修告警），concurrency 110 条 / 36 站点。
  - 修前复现（当前树回退 3 头到 HEAD 快照 `before/include/cxx14/concurrency/`，future 4833/mutex 1541/thread 690 行）：`g++ -std=c++14 -O2 -Wall -Wextra -Wsuggest-override -pedantic-errors -Ibefore/include -Iinclude -pthread -fsyntax-only w4_suggest_probe.cpp` → concurrency 110 条 / 36 站点（`logs/suggest-baseline-rerun-gcc.log`；告警行号为 HEAD 行号，future/thread 与当前一致，mutex 较当前少 3 行）。
  - 修后：g++ 同命令 **0 warning**（concurrency 0；`logs/suggest-fixed-gcc.log`）；clang++ `-Winconsistent-missing-override` 同探针 **0 warning**（`logs/suggest-fixed-clang.log`）。
  - 36 vs 41：41 个 override 站点中 5 个不会被 `-Wsuggest-override` 告警——future 4 个析构覆写（190/633/2156/2294，g++/clang 不对析构发该告警，由 `override` 关键字校验）+ thread 1 个（`system_header` 屏蔽）；已在 §4 B-2 如实登记，不把告警数当唯一证据。
- **说明**：未执行「故意改错签名」的变异编译；覆盖校验机制即 C++14 `override` 关键字（严格档 `-Werror -pedantic-errors` 下任何不匹配直接编译失败），由编译器保证。

### 3.2 P0-2：内部多态实现类缺 `final`（11 站点）

- **现象/根因**：GCC 6.4 对内部多态实现类以 `final` 封闭（`_Task_state`/`_Deferred_state`/`_Async_state_impl`），本库仅有 `CXX14_DETAIL_FINAL` 设施（T0）但 concurrency 未使用；内部类可被错误派生/继续扩展，与 GCC 6.4 设计契约不一致（内部实现保护，非公开 API 可观察）→ 归 P0 专项（`override/final` 属性族审计要求清点 `final` 缺口）。
- **修复**（仅加标注）：`future.hpp` 11 处 `CXX14_DETAIL_FINAL`——`_Task_state<_Fn,_Alloc,_Res()>`（1351）、`_Res(_A0)`（1438）、`_Res(_A0,_A1)`（1519）、`_Res(_A0,_A1,_A2)`（1600）、`_Res(_A0.._A3)`（1681）、`_Res(_A0.._A4)`（1762）、`_Res(_A0.._A5)`（1843）、`_Res(_A0.._A6)`（1924）、`_Res(_A0.._A7)`（2005）；`_Deferred_state`（2073）；`_Async_state_impl`（2172）。
- **边界核验**：`_Result`（`_Result<_Res&>`/`_Result<void>` 派生）、`_Async_state_commonV2`（`_Async_state_impl` 基类）、`_Callable_base`、`_Task_state_base`、`thread::_State` 均未 final；`grep` 确认全部 11 个 final 类在库内无派生（`_Task_state` 仅被 `_Task_state_base` 的 shared_ptr 持有；`_Deferred_state`/`_Async_state_impl` 经 `_State_base` 使用）；公开类 0 final。全部既有/新增测试编译通过即为「无内部派生破坏」的运行验证。
- **差异登记**：GCC 6.4 的 `_Task_state` 为单类（`future:1394`）、另有 `_Result_alloc`/`_Make_ready` final；本库 9 元数定长特化 + 无 `_Result_alloc`/`_Make_ready`，属 1.1.5 已有实现结构差异（B 类，不冒充 A，未改结构）。

## 4. 测试变更

| 文件 | 语言/档 | TEST | 覆盖要点 |
|---|---:|---:|---|
| `tests/cxx14/concurrency/concurrency_cxx14_override_final_test.cpp`（新增，442 行，47 `EXPECT_`，52 `static_assert`，4 个 `CONTRACT: concurrency:20`） | C++14 | 5 | ① `PublicPolymorphicSurfaceMatchesStd`：公开多态面 trait 对拍（`future_error`/`error_category` 虚析构、多态、抽象性、非 final、基类关系、拷贝性；23 个公开非多态类型；5 个标准布局类型）；② `FutureErrorVirtualDispatchAndBrokenPromise`：`future_error::what()` 经 `future_error&`/`logic_error&`/`exception&` 派发、`future_category().name()`、broken_promise 触发、`what()` 前缀与 `code()`；③ `UserDerivedFutureErrorFinalDispatchAndDeletion`：用户 `final` 派生 `future_error`（`~() noexcept override`、`what() const noexcept override`）经基类引用派发与 `std::exception*`/`future_error*` 多态删除、析构计数；④ `UserErrorCategoryFinalDispatchAndDeletion`：用户 `final` 派生 `error_category`（`name() const noexcept override`、`message(int) const override`）经 `error_category&`/`const error_category*` 派发与删除、`error_code` 经用户 category 派发、`virtual`/`final` 访问控制；⑤ `FinalCallablesAcrossConcurrencyPaths`：用户 `final` 调用对象（普通函数对象 + 带 `result_type` / 多态 `callable_base` + `final_poly_callable`）经 `thread`/`call_once`/`packaged_task`/`async` 路径 |
| `tests/unit/concurrency/future_polymorphism_test.cpp`（新增，258 行，5 个 `CONTRACT: concurrency:20`） | C++98 | 5 | `FutureErrorBaseReferenceDispatch`（`what()`/`code()`/`logic_error&`/`exception&` 派发）；`BrokenPromiseThrowsFutureError`（broken_promise + 异常捕获为 `future_error`/`logic_error`/`exception`）；`UserDerivedFutureErrorVirtualDispatchAndDeletion`（C++98 `throw()` 覆写 + 多态删除 + dtor 计数）；`UserErrorCategoryVirtualDispatchAndDeletion`（用户派生 `error_category` 经基类引用派发/删除/`error_code`）；`FutureCategoryVirtualDispatch`（`future_category()` 虚派发 + `name()=="future"`） |
| 既有 26 条负向 | C++98/C++14 | — | 未改、未删、未弱化；本轮未新增 neg（理由见下） |

- **未新增负向用例的理由**：本模块 1.1.7 P0 为「标注缺失/内部 final 缺失」，不产生新的标准拒绝路径（`override` 关键字是正向编译期校验；内部 `final` 类不暴露名字给用户，无法写「派生内部 final 类」的负向）；T1 `NEG-STD: c++14` 基础设施已由 error/container/... 等模块负向覆盖；concurrency 既有 26 条负向（arity/tag/enum/安全 bool/公开面收缩/copy 封印）全部保留并通过。**此为如实登记，不为凑数新增弱负向**。
- 既有 cxx14 concurrency 3 TU（constexpr 5 / noexcept 9 / traits 10 = 24 TEST）与 unit 18 TU（219 TEST）、regression 3 TU（11 TEST）均未改动；新增后 cxx14 4 TU/29 TEST、unit 19 TU/224 TEST、regression 3 TU/11 TEST。
- 运行结果：26 二进制/264 gtest 用例全绿（ctest 100%，5.05s）；per-binary 明细见 `logs/ctest-verbose.log`。

## 5. 1.1.6 B#31 结论保持（未改）

- 探针 `t_b31_probe.cpp`：`static_assert(is_literal_type<cxx14::mutex>)`、`is_literal_type<cxx14::once_flag>`、`!is_literal_type<cxx14::future<int>>`、`!is_literal_type<cxx14::shared_future<int>>` + `constexpr cxx14::mutex g_m; constexpr cxx14::once_flag g_o;` 在 g++/clang++ `-std=c++14` 严格档 **rc=0**；`t_b31_future_negative.cpp`（`constexpr cxx14::future<int>`/`shared_future<int>`）两编译器 **rc=1**（g++ 报 `not literal ... has a non-trivial destructor`，`future.hpp:2460`；clang++ 报 `non-literal type`）。
- 结论：mutex/once_flag 1.1.6 静态初始化 + 平凡析构路径未受影响（本轮零改动 `mutex.hpp` C++14 分支/平台层）；future/shared_future 非字面边界保持，未强行标 constexpr。
- 1.1.6 常量求值/返回类型测试 `concurrency_cxx14_constexpr_test.cpp` 5/5 仍 PASS；6 模式运行探针（`w4_conc_probe.cpp`，覆盖 mutex/once_flag/lock/cv/thread/future/promise/packaged_task/async/call_once 基本语义）g++/clang++ × c++98/c++11/c++14 全部 `build_rc=0 run_rc=0 run=fails=0`。

## 6. 异常规范与 C++98 载体边界探针

- `t_exc_spec.cpp`（`call_once` 基类/派生异常规范推导）：`noexcept(~_Callable_base)=1`、`noexcept(_Call0<SafeDtor>::_M_run)=0`、`typeid ok=0`、`ok=2`（g++/clang++ C++14 严格档）。
- `t_exc_spec2.cpp`：`cxx14::thread` 接收「析构 `throw`」的调用对象在 C++14 下编译失败（`looser exception specification on overriding virtual function ... ~_State_impl() noexcept(false) ... overridden ~_State() noexcept`，`thread.hpp:388/575`）；GCC 6.4 无 `_State_impl` 虚析构链差异属实现结构差异；宿主 libstdc++ 15 `std::thread` 对同调用对象同样编译失败（`bits/std_thread.h:245`），行为一致。
- `t_throwdtor_all.cpp`：`cxx14::call_once` 接收「析构 `throw`」调用对象在 C++14 下编译失败（`looser exception specification ... _Call0<ThrowDtor>::~_Call0() noexcept(false)`，`mutex.hpp:1214`）；GCC 6.4 无 `_Callable_base` 状态包装（`__once_proxy` + `__gthread_once` 路径），对应用例不会触发该诊断 → 登记 B-3（1.1.5 B-6 沿用）：`_Callable_base` 为 C++98 `call_once` 状态包装模拟载体，C++14 隐式 `noexcept` 对齐 std/宿主、C++98 显式的宏边界保持，不改。
- C++98 析构异常规范探针：C++98 下派生类析构可写 `throw(int)` 而不被编译器拒绝（无隐式异常规范），故不能以「加 `throw()`」改变 C++98 语义；保持现实现（`CXX14_DETAIL_NOEXCEPT` 展开 `throw()` 于 C++98，与既有实现一致）。
- 本模块未发现除上述 B 登记外的新异常规范/访问控制缺陷。

## 7. 验证命令与真实结果

> 所有命令在本机实跑；日志位于 `/home/wpx/桌面/tmp/cxx14-117-worker4-probes/logs/`；独立构建目录 `/tmp/cxx14-117-worker4`。

```bash
# 0) 环境 / 基线
git rev-parse HEAD   # e282d19b5fba33c2fce4a8ba4a09daaf740e40f1
git branch --show-current   # ver117/integration

# 1) 严格档语法检查（新 TU，两编译器）
g++     -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -fsyntax-only tests/cxx14/concurrency/concurrency_cxx14_override_final_test.cpp   # rc=0
clang++ -std=c++14 ... 同上 ...   # rc=0
g++     -std=c++98  -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -fsyntax-only tests/unit/concurrency/future_polymorphism_test.cpp   # rc=0
clang++ -std=c++98  ... 同上 ...   # rc=0

# 2) 独立构建 + concurrency 全量 ctest（26 二进制）
cmake -S . -B /tmp/cxx14-117-worker4 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON   # rc=0（/tmp/cxx14-117-worker4-configure.log）
ninja -C /tmp/cxx14-117-worker4 -j1 <26 concurrency targets>   # rc=0（logs/build-concurrency-all.log）
cd /tmp/cxx14-117-worker4 && ctest -R "^cxx14_test_(unit|regression|cxx14)_concurrency_" -j1 --output-on-failure   # 100% tests passed, 0 failed out of 26; Total 5.05s（logs/ctest-concurrency.log）
#   26 二进制 = unit 19 TU/224 TEST + regression 3 TU/11 TEST + cxx14 4 TU/29 TEST = 264 gtest 用例（ctest -V 解析，logs/ctest-verbose.log）
#   新增：cxx14_test_cxx14_concurrency_concurrency_cxx14_override_final_test 5/5；cxx14_test_unit_concurrency_future_polymorphism_test 5/5

# 3) clang++ 严格档编译+链接+运行新 TU（跨编译器运行证据）
clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include tests/cxx14/concurrency/concurrency_cxx14_override_final_test.cpp /tmp/cxx14-117-worker4/tests/libcxx14_gtest_main.a /tmp/cxx14-117-worker4/tests/libcxx14_gtest.a -lpthread -o clang-cxx14-override-final   # rc=0; run: [ PASSED ] 5 tests
clang++ -std=c++98 ... tests/unit/concurrency/future_polymorphism_test.cpp ... -o clang-unit-future-poly   # rc=0; run: [ PASSED ] 5 tests

# 4) 6 模式运行探针（w4_conc_probe.cpp）
for cxx in g++ clang++; do for std in c++98 c++11 c++14; do $cxx -std=$std -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -pthread w4_conc_probe.cpp -o ... && run; done; done
# -> 6/6 build_rc=0 run_rc=0 run=fails=0（logs/probe-matrix.log）

# 5) 1.1.6 B#31 保持探针
g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only t_b31_probe.cpp   # 两编译器 rc=0
g++/clang++ -std=c++14 ... -fsyntax-only t_b31_future_negative.cpp   # 两编译器 rc=1（预期；not literal）
# logs/b31-probe.log

# 6) -Wsuggest-override / -Winconsistent-missing-override（修前→修后）
#   修前基线采集（18:58，HEAD 头）：logs/suggest-baseline-gcc.log -> concurrency 110 warning / 36 站点（总 253）
#   修前复现（HEAD 快照 before/include + 当前树）：g++ -std=c++14 -O2 -Wall -Wextra -Wsuggest-override -pedantic-errors -Ibefore/include -Iinclude -pthread -fsyntax-only w4_suggest_probe.cpp
#   -> concurrency 110 warning / 36 站点（logs/suggest-baseline-rerun-gcc.log）
#   修后：g++ 同命令 -> 0 warning（concurrency 0；logs/suggest-fixed-gcc.log）
#   修后：clang++ -std=c++14 -O2 -Wall -Wextra -Winconsistent-missing-override ... -> 0 warning（logs/suggest-fixed-clang.log）

# 7) 聚合头自足编译（6 组合）
for cxx in g++ clang++; do for std in c++98 c++11 c++14; do $cxx -std=$std -Wall -Wextra -Werror -pedantic-errors -Iinclude -fsyntax-only t_hdr_self.cpp; done; done   # 6/6 rc=0（logs/hdr-self.log）

# 8) 负向 concurrency（两编译器）
python3 tools/run_negative_tests.py --repo . --cxx g++     --jobs 2 --module concurrency --gate   # 26 项 PASS，FAIL 0（logs/negative.log）
python3 tools/run_negative_tests.py --repo . --cxx clang++ --jobs 2 --module concurrency --gate   # 26 项 PASS，FAIL 0（logs/negative-clang.log）

# 9) 门禁
python3 tools/test_purity.py --repo . --module concurrency --gate          # 16 项，FAIL 0（logs/purity.log）
python3 tools/check_contract_refs.py --repo . --module concurrency         # 5/5 PASS；29 A/B 行；289 标记/29 文件（logs/contract-refs.log）
python3 tools/check_test_includes.py --repo .                              # PASS；1263 条/21 头（logs/includes.log）
python3 tools/check_license_headers.py --repo .                           # total=978 derived=68 self=910 bad=0（logs/license.log）
python3 tools/check_layout.py --repo .                                    # PASS；161 头（logs/layout.log）
python3 tools/platform_guard.py --repo . --gate                           # 10 项，FAIL 0（R9 仅 win32 3 文件建议级）（logs/platform_guard.log）
python3 tools/api_guard.py --repo . --gate                                # PASS（0 违规）（logs/api_guard.log）

# 10) 写域差异卫生
git diff --check -- include/cxx14/concurrency/ docs/test-contract/concurrency.md   # rc=0（无输出）
git diff --stat -- include/cxx14/concurrency/ docs/test-contract/concurrency.md   # 4 files changed, 98 insertions(+), 56 deletions(-)
```

- 修前/修后对比要点：`-Wsuggest-override` 110→0（36 告警站点全部消除）；新测试从无到 5+5 PASS；全部既有 concurrency 套件保持全绿；负向 26→26 不变且全绿；1.1.6 B#31 两类边界维持不变。
- `platform_guard` R9 建议级仍列出 `win32/gthread.hpp`、`win32/clock.hpp`、`win32/wait_address.hpp` 的 `!defined(_WIN32) || defined(__CYGWIN__)`（既有 T0 win32 头口径，非本任务写域，报 lead 知晓）。
- 未执行项：全量 `ctest`/`coverage_report.py`（lead 合并后统一跑）；Windows/macOS 实机（本机仅 Linux POSIX；Win32 编译推理沿用 1.1.6 结论）；未做 TSAN/ASAN 压测（非本属性族范围）。

## 8. 跨模块登记与残余风险

- **写域合规**：仅改 3 个 concurrency 头 + 本模块测试 + `docs/test-contract/concurrency.md` + 本报告；未改共享平台头、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、根文档、tools、`tests/README.md`（`tests/README.md` 当前 `git diff` 有 3 行新增，非本任务所为，系 lead/T1 既有改动）。
- **error 模块交叉**：`error_category` 基类在 `include/cxx14/error/system_error.hpp`（error 模块 1.1.7 已审计并修 override，见 `docs/验证/1.1.7/error.md`）；本任务只在 concurrency 侧验证经 `future_category()` 的 `__future_category` 覆写与 `error_code` 派发，未改 error 文件。
- **残余风险**：
  1. `thread.hpp` 带 `#pragma GCC system_header`（`thread.hpp:18-20`），其内部 `_State_impl::_M_run` 缺少 `override` 时 `-Wsuggest-override` 不会告警；本轮已显式补 1 处 `CXX14_DETAIL_OVERRIDE`，但该头内未来新增覆写仍可能漏告警 → 入口说明/门禁建议（可选 P2，报 lead，不在本轮改宏/头策略）。
  2. `-Wsuggest-override` 不告警析构覆写（4 处 future 析构）；由显式 `override` 关键字与严格档编译保证；如未来门禁要求「零漏标」需另加静态检查（本轮按基线 110→0 口径，如实区分 36 告警站点与 41 标注站点）。
  3. 仅两编译器 Linux 实机（g++ 15.2.0 / clang++ 22.1.2）；MSVC 的 `override`/`final` 宏展开按 T0 设计为 C++14+ 可用，未实机；Win32 平台行为未实机（沿 1.1.6 三机矩阵项）。
  4. 内部 `final` 站点（11）为编译期保护，公开 API 不可观察；若后续维护需内部派生 `_Task_state`/`_Deferred_state`/`_Async_state_impl` 需先评估（当前库内无派生）。
  5. B-3 `_Callable_base` 的 C++14 `noexcept(true)` 使 `call_once` 对「析构 `throw`」调用对象在 C++14 编译拒绝（宿主 libstdc++ 15 同因 `_Callable_base` 同构；GCC 6.4 因无状态包装不拒绝）——属 C++98 载体模拟的固有边界，1.1.5 已登记 B-6，本轮未改，不作 P0。
  6. 1.1.6 B#31 结论保持：`mutex`/`once_flag` 字面类型与 `future`/`shared_future` 非字面边界均未改；若后续标准/需求变更须走新任务。
- **需 lead 处理/知晓**：`tests/README.md` 的并发改动（T1 既有）与本任务无关；Win32 平台验证与全量 ctest/覆盖率由 lead 合并后统一执行；`check_contract_refs` 本轮新增 9 个 `concurrency:20` 标记（289/29 文件）已过门禁。

## 9. 结论与残余风险

- 结论：concurrency 1.1.7 `virtual`/`override`/`final` 审查完成；P0 2 项（41 override + 11 final 标注缺口）已修复并由两编译器严格档、`-Wsuggest-override` 红→绿、26 二进制/264 TEST 全绿、26 负向两编译器、6 模式运行探针与全部门禁验证；公开多态类虚析构/异常规范/访问控制审计未发现缺陷；1.1.6 B#31 边界保持不变。P1/P1-B=0，C 类新增=0，B 类登记 5 项（均不冒充 A）。
- 残余风险见 §8；不阻塞 1.1.7 交付，需 lead 在合并后跑全量 ctest/覆盖率与三机矩阵。
