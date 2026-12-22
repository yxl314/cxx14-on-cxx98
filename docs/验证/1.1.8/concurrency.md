# concurrency 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

- 模块：concurrency（公开聚合头 `include/cxx14/concurrency/concurrency.hpp`，6 个公开头：`concurrency.hpp` 54 行、`condition_variable.hpp` 547 行、`future.hpp` 4915 行、`mutex.hpp` 1544 行、`shared_mutex.hpp` 475 行、`thread.hpp` 690 行，合计 8225 行；另有模块私有 detail：`detail/allocator_include.hpp` 与 `detail/concurrency/{gthread,abi_select_include,atomic_futex,...}`）
- 任务：`task-190`（1.1.8「标准属性 / 对齐 / TLS」审查；owner `w118b-7`，接替失败 worker `w118-7` 的既有改动并复核/补齐）；续作 `task-206`（1.1.8 覆盖率例外基线重建，owner `w118b-7`；写域：`docs/test-contract/concurrency.coverage-exceptions`、本报告覆盖附记，及经 lead 授权的 `tests/unit/concurrency/allocator_aware_test.cpp`）
- 分支 / 基线提交：`ver118/integration` @ `069fe61a3fb93df681981a213b009b0e8ef3dd27`（只读基线；未 commit / 未切分支 / 未 push）
- 审查日期：2026-12-22
- 工作树说明：启动时 `git status --short` 已有 lead 与其它 worker 的未提交改动；本任务写域内改动/新增文件：
  - `include/cxx14/concurrency/future.hpp`（`+148 / −66`；4833 → 4915 行；含 `CXX14_NORETURN`、`_Result` 改 `aligned_buffer`、`_Task_state_reset` 与 9 个 `_Task_state` 的 `_M_reset`/ctor 调整；继承自 w118-7 的改动，本任务逐项复核并补全 `_M_reset` 分配器保留路径与注释）
  - `tests/cxx14/concurrency/concurrency_cxx14_attributes_align_test.cpp`（新增，446 行，9 TEST / 32 处 `EXPECT_`/`ASSERT_` / 4 处 `static_assert` / 8 个 `// CONTRACT:` 标记）
  - `tests/negative/concurrency/neg_future_overaligned_result_512.cpp`（新增，31 行，`NEG-STD: c++14`）
  - `docs/test-contract/concurrency.md`（`+61 / −9`；491 → 500 行；§0 计数、§1 #28 与 #32–#35、§3 第 27 条、§7.4 `reset()` 口径、新增 §14）
  - `docs/test-contract/concurrency.coverage-exceptions`（task-206 重建：以当前源码逐条复核重写，**106 条**当前锚点；替换 1.0.8 遗留的 203 条/190 条失效基线，旧条目未沿用）
  - `tests/unit/concurrency/allocator_aware_test.cpp`（task-206，经 lead 授权：`ZeroToEightArities` 追加 t0..t8 各 `reset()+get_future()+调用+get()`，`+49` 行；不新增 TEST，unit 仍 19 TU/224 TEST）
  - `docs/验证/1.1.8/concurrency.md`（新增，本报告）
- 独立构建/验证目录：`/tmp/w118b7`（`cmake-build/`、`cov-build/`、`strict/`、`logs/`、`gtest_g`、`gtest_c`）；未使用共享构建目录，未改 `include/cxx14/detail/platform/**` 共享平台头及其它模块。
- 基线环境：`Linux 7.0.0-31-generic` x86_64，Ubuntu 26.04.1 LTS；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；本机 multilib `-m32` 可用；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`。

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **2 项（均已修复）**：① `future.hpp` 的 `cxx14::__throw_future_error(int)` 缺 `[[noreturn]]`（GCC 6.4 `bits/functexcept.h:101` 同名助手带 `__attribute__((__noreturn__))`；声明点缺属性时，严格档对其“不返回”语义无编译期检查）；② `__future_base::_Result<_Res>` 结果存储用手写 `union _Bulk { char[sizeof]; long double; void*; }`，对齐上限仅 `max(alignof(long double), alignof(void*))`（x86_64 16、**i386 仅 4**），对 over-aligned 结果（如 `alignas(64)`）静默错位；同时 `packaged_task::reset()` 走非 allocator 构造丢失原分配器，allocator-aware 路径的 over-aligned 结果在 reset 后失配（GCC 6.4 两处均正确） | 已修复：`__throw_future_error` 声明（`future.hpp:603`）与定义（`future.hpp:4907`）加 `CXX14_NORETURN`（C++14 档展开 `[[noreturn]]`，C++98/11 回退 `__attribute__((noreturn))`/`__declspec(noreturn)`）；`_Result<_Res>` 改 `::cxx14::detail::aligned_buffer<_Res>`（`future.hpp:633`，底层 `aligned_storage<sizeof, alignof>`，对齐 = `alignof(_Res)`，1..256 桶）；`_M_reset` 经 `_Task_state_reset<_Fn,_Alloc>` 保留原分配器（`_Alloc=void` 走 `new`），与 GCC 6.4 `future:1437-1460` 同口径。新增 cxx14 9 TEST + 负向 1 条；i386 `-m32`、allocator-aware over-aligned、reset 后对齐/分配计数实测通过；证据见 §3、§4、§7 |
| **P1** | **0** | 无「C++98 可近似但未做」项；C++98/C++11 档 `CXX14_NORETURN` 回退为平台属性（B-3），三组合实测通过 |
| **P2** | 文档/测试同步（随本任务完成） | 新增 cxx14 1 TU/9 TEST、负向 1 条；契约 §0 计数、#28 口径、#32–#35、§3 第 27 条、§7.4、§14；本报告 |
| **B 类边界** | **4 项登记**（B-1..B-4，见 §5） | 默认 `new` 路径 over-`max_align_t` 不保证对齐；`aligned_storage` 256 桶上限（负向 #27 锁定）；C++98/11 属性宏回退与 MSVC 仅编译推理；i386/Win32 ABI 差异（i386 实测，Win32 未实机） |
| **C 类（明确不提供）** | **3 项登记**（C-1..C-3，见 §5） | 公开 API 不提供 `thread_local` TLS 设施；`[[deprecated]]` 无消费点；`[[carries_dependency]]` 无消费点 |
| **既有结论不回退** | 1.1.6 B#31、1.1.7 override/final | B#31：`mutex`/`once_flag` C++14 字面类型 + 平凡析构、`future`/`shared_future` 非字面边界保持（探针两编译器 rc=0）；1.1.7：41 override / 11 final 标注与多态面测试全绿（ctest 27/27） |
| **TLS 审计** | 公开面 0 个 TLS API；内部载体仅 `notify_all_at_thread_exit` 每线程退出链 | POSIX `pthread_key_t` / Win32 `FlsAlloc` / `CXX14_GTHREAD_SINGLE` `int` 桩；不新增公开 TLS API；新增测试覆盖每线程退出链独立建立/释放 |

- **验证概览（真实执行，均本机）**：新/改 cxx14 TU 5 个 × 2 编译器严格档编译+运行全 PASS（38 TEST/编译器）；独立 CMake/Ninja 构建后 concurrency 全量 ctest **27/27 PASS（273 gtest 用例：unit 19 TU/224 + regression 3 TU/11 + cxx14 5 TU/38）**，5.02s；负向 concurrency **27/27 PASS**（g++ 与 clang++ 各 27/27，rc=0）；i386（`-m32`）新 TU 严格档 **9/9 PASS**（g++ 与 clang++）；TSan 3 次运行 **9/9 PASS、0 告警**；门禁 `test_purity --gate` **16/16 PASS**、`check_contract_refs --module concurrency` **5/5 PASS**（32 A/B 行、297 标记/30 文件）；6 模式聚合头运行探针 6/6 rc=0；B#31 探针 2/2 rc=0；`git diff --check` rc=0。覆盖率门禁在 task-190 时因**既有** `concurrency.coverage-exceptions` 锚点失配（历史基线债）未通过；**task-206 已重建基线**：补 32 行真实覆盖（allocator-aware `reset()` 路径，未登记例外）+ 按当前源码语义重登记 106 条例外，`coverage_report.py --module concurrency --gate` → **PASS（100.0%，2183/2183 行、267/267 分支，exit=0）**；改测后 ctest 28/28、负向 27/27（两编译器）、purity 16/16、contract 5/5 均复跑 PASS，详见 §7 附记。

## 1. 范围、口径与 P 级定义

- 依据：`接口属性审查范围.md` §5（1.1.8 标准属性 / 对齐 / TLS 审查范围：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`、`alignas`/`alignof`/`aligned_storage` 与结果存储/控制块/同步对象/ABI、`thread_local` 公开 API 与内部 TLS 载体）、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`（R1–R16）、`tests/cxx14/README.md`、`docs/test-contract/concurrency.md`、`docs/验证/1.1.7/concurrency.md`（9 节格式基线）、`docs/验证/1.1.6/concurrency.md`。
- 口径：**P0** = 标准属性缺失/错用导致可观察语义或严格档编译期检查失效、结果存储/对齐在 C++14 下错位或破坏标准对齐要求、over-aligned/allocator-aware 路径错误、1.1.6/1.1.7 结论直接回归；**P1** = C++98 可近似但未做；**B** = 平台/实现定义边界（登记不冒充 A）；**C** = 标准未要求或本库明确不提供的公开设施（只登记、不新增）；**P2** = 测试/契约/报告同步。
- 基准：**GCC 6.4 参考源码为唯一统一基准**（`third_party/gcc-6.4/include/c++/6/`，含 `future`、`bits/functexcept.h`、`bits/std_mutex.h`、`thread`、`condition_variable`）；宿主 `::std`（libstdc++ 15）仅作标准强制可观察语义的补充对照，不作枚举数值/实现定义表示 oracle。跨平台差异登记 B（不伪造实机；Win32/MSVC 为编译推理并显著标注）。
- 不可改：`include/cxx14/detail/platform/**` 共享平台头（`attributes.hpp` 由 lead/T0 维护，本模块只读引用）；其它模块；不新增无消费点宏；不伪造可选设施；测试禁止平台/编译器/标准宏、条件编译、`detail` include、内部宏（R1–R16）。

## 2. C++14 规范清单与对照表

| 主题 | 规范/基准 | 本库落点 | 结论 |
|---|---|---|---|
| `[[noreturn]]` | [dcl.attr.noreturn]；GCC 6.4 `bits/functexcept.h:101` `__throw_future_error` 带 `__attribute__((__noreturn__))` | `CXX14_NORETURN`（`platform/compiler/attributes.hpp`：C++14 档 GNU/Clang/MSVC 均 `[[noreturn]]`；C++98/11 回退 `__attribute__((noreturn))`/`__declspec(noreturn)`）；`future.hpp:603` 声明、`:4907` 定义同标 | A（#32）；C++98/11 回退为 B-3 |
| `[[deprecated]]` | [dcl.attr.deprecated] | concurrency 公开面 0 个废弃 API、源码 0 命中；无消费点，不新增宏 | C-2（不提供） |
| `[[carries_dependency]]` | [dcl.attr.deprecated]/[atomics.order]；`memory_order_consume`/`kill_dependency` | concurrency 无 consume 依赖链、0 命中；无消费点，不新增宏 | C-3（不提供） |
| `noexcept` / `throw()` 交互 | [except.spec]；`future_error` 析构/`what`/`code` 的 `CXX14_DETAIL_NOEXCEPT` | `__throw_future_error` 自身抛 `future_error`、非 `noexcept`；`[[noreturn]]` 不改变异常规范；`future_error` 三函数保持 1.1.7 结论 | 保持；无回归 |
| `alignof` / `alignment_of` | [expr.alignof]/[dcl.align]；GCC 6.4 `alignment_of` 走 `__alignof__` | 同步对象/公开类型 `alignof == cxx14::alignment_of`；x86_64=8、i386=4；不劣于 `::std` | A（#33）；i386 实测，Win32 推理 |
| 结果存储对齐 | [futures.state]/[futures.promise]/[futures.task]；GCC 6.4 `future:1099-1120` 结果就地存储、`__aligned_buffer`（`future:221`） | `_Result<_Res>` 经 `detail::aligned_buffer<_Res>` → `aligned_storage<sizeof(_Res), alignment_of<_Res>::value>`（对齐=1..256 桶）；`_Result<_Res&>`/`_Result<void>` 无值存储不受影响 | A（#33）；桶上限 B-2（#34） |
| 默认 `new` 路径 | C++14 全局 `operator new` 仅保证 `max_align_t` 对齐（无 over-aligned `operator new`） | 默认 `promise`/`packaged_task` 的 `new _Result/_Task_state` 只保证基础对齐（x86_64 16；i386 `max_align_t` g++=16 / clang std=8，本库 over-aligned 阈值按 `alignof(long double)`=4）；over-aligned 结果须 allocator-aware + 对齐分配器 | B-1（登记，标准不要求） |
| `packaged_task::reset()` 分配器 | [futures.task.members]/22（as-if 语义）；GCC 6.4 `future:1437-1460` `_M_reset` 以 `_M_alloc` 重建 | `_Task_state_reset<_Fn,_Alloc>::_M_make`：非 void 分配器走 `allocate_shared` 原分配器；`_Alloc=void` 走 `new`；与 GCC 6.4 同口径 | A（#33）；契约 #28/§7.4 已同步 |
| `aligned_storage` 桶 | C++14 `aligned_storage`；GCC 6.4 `std::aligned_storage` 支持任意 2 的幂 | 1..256 桶可承载；`alignas(512)` 实例化在 `type_traits.hpp:5559` 编译期拒绝（g++ `invalid use of incomplete type` / clang++ `implicit instantiation of undefined template`）；`alignment_of` 如实报告 512 不封顶 | B-2（#34）；负向 #27 |
| TLS 公开 API | [dcl.stc] `thread_local` 为语言设施；[thread.condition.nonmember] 仅要求线程退出通知 | concurrency 6 头 `thread_local`/`__thread`/`pthread_key`/`FlsAlloc`/`TlsAlloc` 0 命中（仅 `thread.hpp` 注释提及）；不新增公开 TLS API | C-1（不提供） |
| 内部 TLS 载体 | 标准未规定内部载体 | `notify_all_at_thread_exit` 退出链：POSIX `pthread_key_t`（`gthread.hpp:61`）、Win32 `FlsAlloc`（`gthread.hpp:416-475`）、SINGLE `int` 桩（`single/gthread.hpp:67,97-116`）；退出链 `condition_variable.hpp:500-545` 每线程独立建立/释放 | 登记（B-4 平台载体）；行为测试覆盖 |

## 3. 审计方法与原始证据

- **基线差异**：`git show HEAD:include/cxx14/concurrency/future.hpp` 对照当前树：旧 `union _Bulk`（`long double`/`void*` 对齐上限）、旧无属性声明 `inline void __throw_future_error(int __err);`、旧 `_Task_state::_M_reset()` 为 `return shared_ptr<_Base>(new _Task_state<_Fn,_Alloc,_Res()>(cxx14::move(_M_fn)));`。GCC 6.4 对照：`bits/functexcept.h:101`、`future:221` `__aligned_buffer`、`future:1099-1120`、`future:1437-1460`。
- **属性/关键字清点**：6 个公开头 grep `[[`、`CXX14_NORETURN`、`deprecated`、`carries_dependency`、`consume`、`kill_dependency`：除新增 `__throw_future_error` 的两处 `CXX14_NORETURN` 与注释外 0 命中；`thread_local`/`__thread`/`pthread_key`/`FlsAlloc`/`TlsAlloc` 在公开头 0 命中（`gthread.hpp`/`single/gthread.hpp` 为内部载体）。
- **ABI/对齐探针**：`/tmp/w118b7/abi_probe.cpp`（g++ x86_64 与 `-m32` 严格档）：同步对象对齐 x86_64=8/i386=4；allocator-aware `promise<Over64>`/`promise<Over16>`/`packaged_task<Over64>` 值正确；`/tmp/w118b7/abi_probe2.cpp` 对 `shared_future<T>::get()` 取地址：x86_64 与 i386 均 `addr % align == 0`（`Over64` `%64==0`、`Over16` `%16==0`、reset 后仍成立）。早期 i386 对照确认：旧 `_Result` union 在 `-m32` 下对齐仅 4，`alignas(16)` 结果即错位（P0 复现依据）。
- **TSan 排查**：`g++ -std=c++14 -O1 -g -fsanitize=thread`（链 `/tmp/w118b7/gtest_g/libgtest*.a`）首跑 9/9 PASS 但报 1 条 `lock-order-inversion`（测试主线程同时持 `m1`、`m2` 后 `cv1.wait(lk1)`，为测试自身嵌套锁序，非库缺陷）；将 `ThreadExitNotifyChainsArePerThread` 重写为**顺序两阶段**（每阶段主线程只持一把锁：持 `m` → gate 放行注册线程 → `cv.wait(lk)` → `EXPECT_TRUE(lk.owns_lock())` → join），验证前一线程退出链收尾后后一线程独立建立；重写后 TSan 3 次运行 0 告警。
- **探针/测试结果**：见 §6、§7 日志。gtest 1.8.1 头 `third_party/googletest/include`；gtest 静态库在 `/tmp/w118b7/gtest_g`（g++）、`/tmp/w118b7/gtest_c`（clang++）与 `/tmp/w118b-3/gtest32/libgtest32.a`（`-m32`）。

## 4. P0 判定与修复

### P0-1 `__throw_future_error` 缺 `[[noreturn]]`（A 类，行 #32）

- **问题**：`cxx14::__throw_future_error(int)` 是 future 异常唯一抛出助手；HEAD 声明/定义均无属性。GCC 6.4 `bits/functexcept.h:101` 带 `__attribute__((__noreturn__))`；缺属性时调用方（如 `_M_set_result` 等分支）的“不返回”语义无标准属性保障，严格档 `-Wreturn-type` 无法校验；C++14 标准属性 `[[noreturn]]` 未使用。
- **修复**：`future.hpp:603` 声明与 `:4907` 定义加 `CXX14_NORETURN`（两处同标，保持声明说明符前缀写法）。宏由共享平台头 `platform/compiler/attributes.hpp` 提供（本任务只读引用）：C++14 档 GNU/Clang/MSVC 为 `[[noreturn]]`；C++98/C++11 档 GNU/Clang 为 `__attribute__((noreturn))`、MSVC 为 `__declspec(noreturn)`（B-3）。函数主题不变：`throw future_error(error_code(__err, future_category()));`。
- **与 `noexcept`/`throw()` 交互**：助手自身抛异常、**不是** `noexcept`；`[[noreturn]]` 不改变异常规范、不给调用方 `noexcept` 承诺；`future_error` 析构/`what()`/`code()` 的 `CXX14_DETAIL_NOEXCEPT` 保持（1.1.7 结论不回退）。`[[deprecated]]`/`[[carries_dependency]]` 0 消费点，登记 C-2/C-3，不新增宏。
- **验证**：`NoreturnThrowFutureError`（`EXPECT_FALSE(noexcept(cxx14::__throw_future_error(0)))`、捕获 `future_error` 的 `code().value()`、`EXPECT_THROW(..., future_error)`）；同命名空间内 `int no_return_future_error()` 仅调用该助手，严格档 `-Werror` 下以 `-Wreturn-type` 守卫声明点属性（移除属性即编译失败）。

### P0-2 结果存储对齐 + `reset()` 分配器保留（A 类，行 #33；继承 w118-7 改动并复核补全）

- **问题**：
  1. 旧 `_Result<_Res>` 手写 `union _Bulk { char _M_bytes[sizeof(_Res)]; long double _M_align_ld; void *_M_align_p; }`：对齐上限 = `max(alignof(long double), alignof(void*))`，x86_64 为 16、**i386 仅 4**；`alignas(16)`（i386）/`alignas(64)`（两平台）结果静默错位；allocator-aware 路径虽由对齐分配器分配控制块，但 `_Result` 内偏移仍按旧 union 对齐，over-aligned 结果同样错位。
  2. 旧 `_Task_state::_M_reset()` 为 `new _Task_state<...>(cxx14::move(_M_fn))`，走非 allocator 构造：丢失原分配器（allocator-aware `packaged_task` reset 后不再走原分配器），over-aligned 结果经默认 `new` 失配；与 GCC 6.4 `future:1437-1460`（`_M_reset` 以 `_M_alloc` 重建）不一致。
- **修复**：
  - `future.hpp:633`：`_Result<_Res>` 的 `_M_storage` 改为 `::cxx14::detail::aligned_buffer<_Res>`；`_M_value()` 返回 `*_M_storage._M_ptr()`，`_M_set` 用 `_M_storage._M_addr()`；`_M_initialized` 逻辑与析构不变（异常安全：构造完成才置位，析构仅销毁已构造对象）。`aligned_buffer`（`include/cxx14/detail/platform/support/aligned_buffer.hpp`，经 `cxx14/move/move.hpp` 传递）底层为 `cxx14::aligned_storage<sizeof(_Tp), alignment_of<_Tp>::value>`：对齐 = `alignof(_Res)`，1/2/4/8/16/32/64/128/256 桶；over-256 在实例化 `::type` 时由 `aligned_storage` 主模板（只声明）编译期拒绝，不静默降级。
  - `future.hpp` 新增 `detail::_Task_state_reset<_Fn,_Alloc>`（非 void：`allocate_shared<_State>(_M_alloc, allocator_arg, _M_alloc, __t/__fn)`；`_Alloc=void` 特化：`shared_ptr<_Base>(new _State(...))`）；9 个 `_Task_state` 特化新增 `_M_alloc` 成员（默认构造 / `_M_alloc(__a)`），`_M_reset()` 改调 `_M_alloc.template _M_make<_Task_state, _Base>(cxx14::move(_M_fn))`。`_M_reset` 仍为虚函数 `CXX14_DETAIL_OVERRIDE`，返回类型/虚表/公开布局不变。
- **兼容性/边界**：`_Result<_Res&>`、`_Result<void>` 无值存储，未改；`_Alloc=void` 路径走默认 `new`，保持既有非 allocator 语义；默认 `new` 路径 over-`max_align_t` 不保证对齐（B-1，C++14 无 over-aligned `operator new`）；`aligned_storage` 256 桶上限（B-2）；`type_traits.hpp:5559` 的 `aligned_storage` 主模板属共享平台/type_traits 头，本任务不改（跨模块边界，见 §8）。
- **验证**：`PromiseStoresMaxAlignedResultAligned`、`DefaultPackagedTaskStoresMaxAlignedResultAligned`、`AllocatorAwarePromiseAlignsOverAlignedResult`、`AllocatorAwarePackagedTaskAlignsOverAlignedResult`（allocator-aware + 64 对齐分配器；reset 后结果仍 `%64==0` 且 alloc/dealloc 配平）、`AlignedStorageBucketsUpTo256`；负向 `neg_future_overaligned_result_512.cpp`（#27）；i386 `-m32` 实测。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **P1**：0 项。
- **B 类边界**（契约 #32/#33/#34/#35 与 §14.4）：
  - **B-1** 默认 `new` 路径 over-`max_align_t` 结果不保证对齐：C++14 无 over-aligned `operator new`，`new _Result<_Res>`/`new _Task_state` 仅保证基础对齐（x86_64 16；i386 `max_align_t` g++=16 / clang std=8，本库 over-aligned 阈值按 `alignof(long double)`=4；`operator new` 实测 16 对齐）；标准不要求默认路径支持 over-aligned；须走 allocator-aware + 对齐分配器。测试 `AllocatorAware*` 覆盖；不伪造默认路径保证。
  - **B-2** `aligned_storage` 对齐桶上限 256：1..256 可承载；`alignas(512)` 结果实例化编译期拒绝（负向 #27）；`alignment_of<Over512>` 如实报告 512 不封顶；`type_traits` 跨模块边界，本任务不改共享头。
  - **B-3** C++98/C++11 档 `CXX14_NORETURN` 回退 `__attribute__((noreturn))`/`__declspec(noreturn)`；GNU/Clang 实测，MSVC 仅编译推理（未实机）；C++14 档为标准 `[[noreturn]]`。
  - **B-4** ABI/平台差异：i386 `-m32` 实测（对齐 4、64 对齐结果 `%64==0`）；Win32 `FlsAlloc`/MSVC ABI 仅编译推理/既有登记，未实机。
- **C 类（明确不提供，只登记）**：
  - **C-1** 公开 TLS API：concurrency 公开面不提供 `thread_local` 库设施，不新增公开 TLS API；内部退出链载体保持 native（pthread key/FlsAlloc/SINGLE 桩）。
  - **C-2** `[[deprecated]]`：无废弃 API/消费点，不新增宏。
  - **C-3** `[[carries_dependency]]`：无 `memory_order_consume`/`kill_dependency` 依赖链/消费点，不新增宏。
- **TLS 审计明细**：公开 6 头无 `thread_local` 声明（`thread.hpp` 仅注释）；内部载体唯一在 `notify_all_at_thread_exit` 每线程退出链：POSIX `pthread_key_t`（`detail/concurrency/platform/gthread.hpp:61`；`pthread_key_create/setspecific/getspecific`）、Win32 `FlsAlloc`（`gthread.hpp:416-475`，带回调；`FlsFree` 不触发回调，由线程退出链约定触发）、`CXX14_GTHREAD_SINGLE` 的 `int` 桩（`single/gthread.hpp:67,97-116`）；退出链逻辑在 `condition_variable.hpp:500-545`（`__cv_at_exit_arg`/`__cv_at_exit_push`），每线程独立建立/释放。库内跨线程数据经 native handle/共享状态，不用 `__thread`/`thread_local`。行为由既有 `NotifyAllAtThreadExit` 2 项 + 新 `ThreadExitNotifyChainsArePerThread` 覆盖；退出链语义遵循 [thread.condition.nonmember]（等待方被唤醒后重新持有互斥量、通知在退出时发出）。
- **既有结论不回退**：
  - 1.1.6 B#31：`mutex`/`once_flag` C++14 字面类型 + 平凡析构、可 `constexpr` 对象；`future`/`shared_future` 非字面（标准未要求 constexpr、析构非平凡），探针 `/tmp/w118b7/strict/b31_probe.cpp` 两编译器严格档 rc=0；B#31 历史收口项不重新打开。
  - 1.1.7 override/final：41 override / 11 final 站点与公开多态面、访问控制结论保持；`concurrency_cxx14_override_final_test`、`future_polymorphism_test` 等全绿（ctest 27/27）；`_Result`/`_Task_state` 的 `CXX14_DETAIL_OVERRIDE`/`FINAL` 标注保留。

## 6. P2 与测试补充

### 6.1 新增 `tests/cxx14/concurrency/concurrency_cxx14_attributes_align_test.cpp`（446 行 / 9 TEST / 32 断言 / 4 `static_assert` / 8 `// CONTRACT:` 标记）

- 纯 C++14 公开接口测试（仅 `#include <cxx14/concurrency/concurrency.hpp>`、`<cxx14/type_traits/type_traits.hpp>`、`<cxx14/move/move.hpp>`、`<cxx14/utility/utility.hpp>`、`<cxx14/cstddef/cstddef.hpp>`、gtest；无平台/编译器/标准宏、无条件编译、无 `detail` include、无内部宏；`std` oracle 仅用于标准强制可观察语义 `max_align_t`/`is_literal_type`/`is_trivially_destructible` 补充对照）。类型：`Over64`（`alignas(64)`）、`Over256`（`alignas(256)`）、`MaxAligned`（`alignas(alignof(::std::max_align_t))`）、`AlignedAlloc`（64 对齐分配器，统计 alloc/dealloc）。
- TEST 与契约标记：
  - `AlignofMatchesAlignmentOfForPublicTypes`（:201，CONTRACT 33）——公开同步对象/句柄 `alignof` 与 `cxx14::alignment_of` 对拍、不劣于 `::std`；
  - `AlignedStorageCarriesPublicTypes`（:229，33）——`aligned_storage` 64/256 桶地址对齐；
  - `PromiseStoresMaxAlignedResultAligned`（:253，33）——默认 promise 结果 `&result % alignof == 0`；
  - `DefaultPackagedTaskStoresMaxAlignedResultAligned`（:269，33）——默认 packaged_task 含 reset 路径；
  - `AllocatorAwarePromiseAlignsOverAlignedResult`（:295，33）——allocator-aware promise + 64 对齐分配器；
  - `AllocatorAwarePackagedTaskAlignsOverAlignedResult`（:317，33）——allocator-aware packaged_task + reset 后仍 64 对齐、分配计数配平；
  - `AlignedStorageBucketsUpTo256`（:358，34）——1..256 桶对齐与 64/256 实例化；
  - `NoreturnThrowFutureError`（:373，32）——`[[noreturn]]` 助手不返回、非 `noexcept`、抛 `future_error` + `no_return_future_error()` `-Wreturn-type` 探针；
  - `ThreadExitNotifyChainsArePerThread`（:396，C 行 #35 不挂标记）——顺序两阶段、两线程各自持锁注册/退出、退出通知唤醒等待方且唤醒后持有锁；TSan 0 告警。
- 注：C 类行按 `check_contract_refs` 规则不挂 `CONTRACT` 标记（标记只能指向 A/B 行）；文件内以注释说明。

### 6.2 新增负向 1 条（`tests/negative/concurrency/`，`NEG-STD: c++14`）

- `neg_future_overaligned_result_512.cpp`（31 行）：`struct alignas(512) Over512`；`cxx14::promise<Over512> p; // NEG-LINE`；`NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template`。锁定 256 桶上限（不得静默降级/错位）。g++ 与 clang++ 均 PASS（命中预期）。原有 26 条保持 PASS → **27/27**。

### 6.3 既有测试回归（未改动）

- `tests/cxx14/concurrency/` 既有 4 TU（constexpr 5、noexcept 9、override_final 5、traits 10）全绿；`tests/unit/concurrency/` 19 TU/224 TEST、`tests/regression/concurrency/` 3 TU/11 TEST 全绿；新增后 concurrency 全量 **27 个测试二进制 / 273 gtest 用例**。测试文件未触碰其它模块写域。

### 6.4 契约同步 `docs/test-contract/concurrency.md`（`+61 / −9`，491 → 500 行）

- §0：`future.hpp` 4915 行、合计 8225 行；cxx14 5 TU/38 TEST；负向 27 条；完成状态增 1.1.8 交付；计数改 A 18 / B 14 / C 3 / D 0（35 行）。
- §1：更新 #28 的 `reset()` 口径（保留原分配器 = GCC 6.4 口径）并补 reset 后对齐测试证据；新增 #32（`[[noreturn]]` + `deprecated`/`carries_dependency` 无消费点，A）、#33（`alignof`/结果存储对齐/reset 保留分配器，A）、#34（`aligned_storage` 256 桶上限，B）、#35（TLS 公开面不提供 + 内部载体审计，C）。
- §3：标题改 27 条，新增第 27 条（`neg_future_overaligned_result_512.cpp`）。
- §7.4：`reset()` 口径更正为“按唯一基准 GCC 6.4 保留原分配器重建状态/结果存储（`_Alloc=void` 走默认 `new`）”，并如实记录 1.1.8 前曾按默认分配实现。
- 新增 §14（1.1.8 审查小节：标准属性、对齐、TLS、B/C 汇总、门禁与不回退）。

## 7. 验证命令与结果（真实执行）

> 全部在本机执行；日志在 `/tmp/w118b7/logs/`（`strict-cxx14.log`、`m32-tsan-final.log`、`tsan-final.log`、`ctest2.log`、`negative-final.log`、`b31-final.log`、`coverage.log` 等）。严格档统一 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -Ithird_party/googletest/include`。

1. **严格档编译+运行（cxx14 5 TU × 2 编译器，最终树）**：
   ```
   for cxx in g++ clang++; for f in tests/cxx14/concurrency/*_test.cpp; do
     $cxx -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread \
       -Iinclude -Itests -Ithird_party/googletest/include "$f" \
       /tmp/w118b7/gtest_{g|c}/libgtest.a .../libgtest_main.a -o bin && bin
   done
   ```
   结果：**10/10 编译运行 PASS**（每编译器 38 TEST：attributes_align 9 + constexpr 5 + noexcept 9 + override_final 5 + traits 10）；`strict_ok=1`。unit 19 TU/224 TEST 与 regression 3 TU/11 TEST 同树严格档两编译器亦全 PASS（`future.hpp` 自 11:48 未变）。
2. **独立 CMake/Ninja 构建 + concurrency ctest**：
   ```
   cmake -S . -B /tmp/w118b7/cmake-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
   ninja -C /tmp/w118b7/cmake-build
   ctest -R "^cxx14_test_(unit|regression|cxx14)_concurrency_" --output-on-failure
   ```
   结果：targets 27 个全构建；**27/27 PASS，0 failed，Total 5.02s**（unit 19 TU/224 + regression 3 TU/11 + cxx14 5 TU/38 = 273 用例）；`100% tests passed`。
3. **负向 concurrency（两只编译器）**：
   ```
   python3 tools/run_negative_tests.py --repo . --module concurrency --cxx g++
   python3 tools/run_negative_tests.py --repo . --module concurrency --cxx clang++
   ```
   结果：g++ **27/27 PASS，FAIL 0**（rc=0）；clang++ **27/27 PASS，FAIL 0**（rc=0）；新 `neg_future_overaligned_result_512.cpp` 两编译器命中 `NEG-EXPECT`。
4. **契约门禁**：`python3 tools/check_contract_refs.py --repo . --module concurrency` → **5/5 PASS**（A/B 接口契约行 **32** 条、B 边界行 0、契约标记 **297** 个/30 文件，`FAIL 0`，rc=0）。首跑暴露 C 类行 #35 不可挂标记（`幽灵标记`），已移除该标记并在测试注释说明；复核 PASS。
5. **纯净度门禁**：`python3 tools/test_purity.py --repo . --module concurrency --gate` → **16/16 PASS**（R1–R16 全 0 违规，rc=0）。
6. **i386（`-m32`）严格档**：新 TU 两编译器 `-m32 -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread ... /tmp/w118b-3/gtest32/libgtest32.a` → g++ **9/9 PASS**、clang++ **9/9 PASS**；`abi_probe2` 在 `-m32` 下 `&result % align == 0`（`Over64` `%64==0`、`Over16` `%16==0`）。
7. **TSan**：`g++ -std=c++14 -O1 -g -fsanitize=thread -pthread ...` → 编译通过，`TSAN_OPTIONS=halt_on_error=1` 连跑 3 次均 **9/9 PASS**、`WARNING: ThreadSanitizer` 计数 **0**（`tsan-final.log`）。首跑曾 1 条 `lock-order-inversion`（测试自身嵌套锁序），重写为顺序两阶段后消除。
8. **聚合头 6 模式运行探针**：`/tmp/w118b7/combos_{g++,clang++}_c++{98,11,14}` 6/6 rc=0（含 `promise`/`future`/`packaged_task`/`mutex`/`once_flag`/`condition_variable`/`thread`/`shared_timed_mutex`；`future.hpp` 11:48 之后构建）。
9. **B#31 不回退探针**：`/tmp/w118b7/strict/b31_probe.cpp`（`is_literal_type<mutex/once_flag>`、平凡析构、`constexpr cxx14::mutex/once_flag` 对象、`future`/`shared_future` 非字面）→ g++ rc=0、clang++ rc=0。
10. **写域检查**：`git diff --check -- include/cxx14/concurrency tests/cxx14/concurrency tests/negative/concurrency docs/test-contract/concurrency.md` → rc=0。
11. **覆盖率门禁（task-206 重建基线后 PASS）**：
    ```
    # 覆盖构建（Release + CXX14_ENABLE_COVERAGE=ON，/tmp/w118b7/cov-build）
    ctest -R "concurrency" -j4 --output-on-failure     # 28/28 PASS
    python3 tools/coverage_report.py --repo . --build-dir /tmp/w118b7/cov-build \
      --module concurrency --gate --backend lcov       # exit=0，100.0%/100.0%
    ```
    结果：**`覆盖率门禁 PASS：1 个模块 line/branch 均 100%`**（例外登记 106 条已从分母剔除；concurrency 行 **2183/2183**、分支 **267/267**，头文件有数据 5/6；`concurrency.hpp` 仅 nodata），exit=0，日志 `/tmp/w118b7/cov-gate-final.log`。旧 1.0.8 例外基线（203 条中 190 条锚点失效，task-190 时 rc=2）已按当前源码语义逐条重建为 106 条，并补 32 行真实覆盖；完整证据见下方 **§7 附记**。
12. **未执行**：全量 `ctest`（全仓库，非 concurrency 子集）；三机矩阵（Win11 MSVC / Windows / macOS 实机）；ASan/UBSan（本任务仅 TSan）；覆盖率跨平台/多编译器口径（仅本机 Linux x86_64 + g++15.2 + lcov 后端）。

### §7 附记（task-206）：覆盖率基线重建与 32 行新增覆盖证据

> 背景：`docs/test-contract/concurrency.coverage-exceptions` 自 1.0.8 起未随源码/测试演进更新（203 条中 190 条锚点失效），task-190 时覆盖率门禁因既有基线债失败；task-206 在最终 concurrency 源码上重跑覆盖、逐条核对语义并重建基线。以下为覆盖证据与真实命令/结果。

1. **覆盖构建与测试**（`/tmp/w118b7/cov-build`，CMake/Ninja，`-DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DCXX14_ENABLE_COVERAGE=ON`，g++ 15.2）：
   ```
   ninja -C /tmp/w118b7/cov-build
   ctest -R "concurrency" -j4 --output-on-failure
   ```
   结果：`100% tests passed, 0 tests failed out of 28`（Total 3.44s；concurrency 模块 27 个目标 + atomic 模块 `cxx14_test_unit_atomic_atomic_concurrency_test`；unit 19 TU/224 TEST + regression 3 TU/11 + cxx14 5 TU/38 = 273 gtest 用例；计数未变）。日志 `/tmp/w118b7/cov-ctest-final.log`。
2. **补测：32 行首次可达的 allocator-aware `reset()` 路径（不登记为例外）**：
   - 根因：1.1.8 将 `_M_reset()` 改为经 `_Task_state_reset` 的 tag 载体重载（保留原分配器，见 §4 P0-2），使 8 个 arity 特化的 allocator-aware `_Task_state(allocator_arg_t, const _Alloc&, const cxx14::tag<_Fn>&)` 构造路径（`future.hpp` 8 组 × 4 行：1513–1519、1597–1603、1681–1687、1765–1771、1849–1855、1933–1939、2017–2023、2101–2107）首次进入分母；旧测试仅对 0 元任务调用 `reset()`。
   - 修法（lead 授权，仅改 `tests/unit/concurrency/allocator_aware_test.cpp`）：`ZeroToEightArities` 对 t0..t8 各 `reset()` → 检查 `valid()` → `get_future()` → 调用 → `get()` 断言结果（0,7,5,6,10,15,21,28,36）；未新增 TEST 名，unit 仍 19 TU/224 TEST。
   - 覆盖证据（前后对比，同一 cov-build）：
     - 补测前 `/tmp/w118b7/cov-raw.json`（`--no-exceptions`）：line **2176/2289 = 95.06%**，未覆盖 220 项（113 行 + 106 分支项 + 1 nodata；`future.hpp` 79 行）。
     - 补测后 `/tmp/w118b7/cov-raw-final.json`（`--no-exceptions --format json --max-items 0`）：line **2208/2289 = 96.46%**（**+32 行**），未覆盖 188 项 = **81 行 + 106 分支项 + 1 nodata**；`future.hpp` 行 79 → **47**；分支 296/402 = 73.63% 不变。
     - 即 32 行全部由 t0..t8 真实执行覆盖（8 组 × 4 行），未以例外方式剔除；`allocator_aware_test` 11 tests PASS。
     - 改动 TU 严格档回归：g++/clang++ × `-std=c++98`/`-std=c++14`（`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，gtest 静态库 `/tmp/w118b7/gtest_{g,c}`）→ 4/4 编译 rc=0、每组 11/11 PASS。
3. **例外文件重建（106 条，逐条按当前源码语义）**：`docs/test-contract/concurrency.coverage-exceptions` 全量重写（旧 1.0.8 条目未沿用）：
   - 条数：**106 条** = 81 条未覆盖行 + 25 条仅分支行（行已覆盖、分支臂例外；cv 223/231/240、future 2148、mutex 138/208/299/367/622、shared_mutex 94/96/98/112/141/142/152/324/364/375/386/397/408、thread 342/348/613），与未覆盖清单的 106 个 `(file,line)` 去重键一一对应，无遗漏、无多余已覆盖行登记。
   - 分类计数：`[platform]` **59**、`[defensive]` **20**、`[EH]` **19**、`[measurement]` **8**；每行带 `sha=<12hex>`（`sha1(re.sub(r"\s+", " ", line.strip()))[:12]`，由 `coverage_report.py` 逐条校验）。口径与代表理由：
     - `platform`：OS 错误码非 0 臂与异步/条件变量 wait 的 catch 清理边（如 cv 223/224/231/232/240/241、future async 10 组 catch 与 `throw;`、thread 613–616、mutex 138/208/299/367、shared_mutex 94/96/98/112/141/142/152）；
     - `defensive`：合法前置条件下不可达的防御臂（`_M_lockable()`/`_M_owns` 已保证后仍判空，如 mutex 622、shared_mutex 324/364/375/386/397/408；future 2148 `_Join_thread::operator()` 的 `joinable()` 假臂；`terminate`/`abort` 之后等）；
     - `EH`：可抛函数签名行/块收尾 `}`/调用点异常清理边（如 future 160/4118、cv 439–447）；
     - `measurement`：死亡测试子进程不写 gcda 等测量伪影（thread 342–349、591–597）。
   - `concurrency.hpp` 仅 nodata（伞头不单独编译），不计入分母。
4. **最终门禁与回归（改测后复跑，真实执行）**：
   ```
   python3 tools/coverage_report.py --repo . --build-dir /tmp/w118b7/cov-build \
     --module concurrency --gate --backend lcov
   # exit=0
   # 例外登记：106 条（已从分母剔除）
   # concurrency    100.0%  2183/2183     100.0%    267/267  <- 头文件有数据 5/6
   # 覆盖率门禁 PASS：1 个模块 line/branch 均 100%
   ```
   - 常规构建 `/tmp/w118b7/cmake-build`：`ninja cxx14_test_unit_concurrency_allocator_aware_test` + `ctest -R "concurrency" -j4` → **`100% tests passed, 0 tests failed out of 28`**（`allocator_aware_test` 11 tests PASS）。
   - 负向：`python3 tools/run_negative_tests.py --repo . --module concurrency --cxx g++` 与 `--cxx clang++` → 各 **27/27 PASS，FAIL 0**（rc=0）。
   - `python3 tools/test_purity.py --repo . --module concurrency --gate` → **16/16 PASS**；`python3 tools/check_contract_refs.py --repo . --module concurrency` → **5/5 PASS**（32 A/B 行、297 标记/30 文件）。
   - 证据文件：`/tmp/w118b7/cov-gate-final.log`、`/tmp/w118b7/cov-raw-final.log`、`/tmp/w118b7/cov-raw-final.json`、`/tmp/w118b7/cov-raw.json`、`/tmp/w118b7/cov-ctest-final.log`；重建脚本 `/tmp/w118b7/gen_exceptions.py`。
   - 说明：`docs/test-contract/concurrency.md` §6 核对清单第 124 行仍为 1.0.8 历史记录（“覆盖率……未完成”），不在 task-206 写域内未改；§4 已声明历史数字以 `coverage_report.py --gate` 输出为准，建议 owner 同步契约时一并更新。

## 8. 跨模块登记、风险与遗留

- **覆盖率基线（task-206 已收口）**：旧 `docs/test-contract/concurrency.coverage-exceptions` 为 1.0.8 基线（203 条中 190 条锚点失效，1.1.8 期间因 `condition_variable.hpp`/`future.hpp`/测试集演进失配）；task-206 在最终源码上重跑覆盖、逐条按语义重建为 106 条（81 未覆盖行 + 25 仅分支行；platform 59 / defensive 20 / EH 19 / measurement 8），并对首次进入分母的 32 行 allocator-aware `reset()` 路径补真实测试覆盖（`ZeroToEightArities` t0..t8，未登记例外）；`--gate` 现 PASS（100.0% 行/分支）。后续维护约束：源码行变更会使 `sha` 锚点失效并显式 FAIL，须人工复核后重新登记（禁止只改行号）；跨平台/多编译器覆盖口径未测（仅本机 Linux x86_64/g++15.2/lcov）。
- **契约文档口径提示（非阻塞，未改）**：`docs/test-contract/concurrency.md` §6 核对清单第 124 行仍为 1.0.8 历史项“`coverage_report.py --module concurrency --gate` PASS —— 未完成（95.7%/65.8%，见 §4）”；该文件不在 task-206 写域内故未改动，建议 owner 同步契约时更新（§4 已声明历史数字以 `coverage_report.py --gate` 输出为准）。
- **跨模块/共享头**：`include/cxx14/detail/platform/support/aligned_buffer.hpp` 与 `type_traits.hpp`（`aligned_storage` 主模板 `:5559`）为共享平台/类型设施；本任务只读引用未改。`aligned_storage` 256 桶上限属 `type_traits` 实现边界（B-2），若后续要求 >256 对齐（如 `alignas(1024)`），需跨模块扩展桶或改用 `operator new(size, align_val_t)`（C++17 设施，C++14 不可用），非本模块可单方解决。
- **`reset()` 口径变更说明**：`packaged_task::reset()` 从“默认分配重建”改为“保留原分配器重建”（与 GCC 6.4 唯一基准一致，可观察：allocator 计数与 over-aligned 结果对齐）。标准 [futures.task.members]/22 的 as-if 文字未规定是否沿用分配器，本库按基准收口；契约 #28 与 §7.4 已同步。若 lead 认为应与标准字面“默认分配”对齐，可回退该子项并保留 `aligned_buffer`（但 allocator-aware reset 后 over-aligned 结果将退回 B-1 边界）。
- **残余风险**：① 默认 `new` 路径 over-`max_align_t` 结果不保证对齐（B-1，标准不要求；测试已锁定 allocator-aware 路径）；② Win32/MSVC 的 `FlsAlloc` 退出链、`__declspec(noreturn)`、MSVC ABI 对齐仅编译推理，未实机；③ `-m32` 仅本机 multilib 验证，未在真 32 位 Windows 验证；④ 同步对象对齐/大小未做 ABI 冻结（无跨版本二进制兼容承诺）；⑤ `future.hpp` 改动涉及 9 个 `_Task_state` 特化，已由 cxx14/unit/regression 27 二进制与严格档覆盖，但仍建议合并后跑一次全量 ctest。
- **未触碰**：`include/cxx14/detail/platform/**` 与 `attributes.hpp`（只读）；其它模块文件；`docs/验证/1.1.8/` 其它模块报告。

## 9. 未执行声明与结论

- **结论**：concurrency 1.1.8 标准属性 / 对齐 / TLS 审查完成；P0 2 项已修复（`__throw_future_error` 补 `[[noreturn]]`、`_Result` 改 `aligned_buffer` + `reset()` 保留分配器）；P1 0 项；B 4 项、C 3 项如实登记；1.1.6 B#31 与 1.1.7 override/final 结论不回退；测试、负向、契约、纯净度、i386、TSan、独立 ctest 均实测通过；覆盖率基线经 task-206 重建（106 条语义复核例外 + 32 行真实补测覆盖，`--gate` PASS：2183/2183 行、267/267 分支）。1.1.8 模块交付无剩余阻塞；仅余三机矩阵与全量 ctest 由 lead 合并后统一执行。
- **未执行项（如实声明）**：全量 `ctest`（仅 concurrency 子集：常规构建 28/28、覆盖构建 28/28）；覆盖率跨平台/多编译器口径（仅本机 Linux x86_64/g++15.2/lcov）；Windows（Win11 MSVC/`FlsAlloc`/`__declspec(noreturn)`/ABI）与 macOS 实机（仅本机 Linux x86_64 + `-m32`，Win32/MSVC 为编译推理）；ASan/UBSan；`-fno-exceptions` 组合；未改动文件不做审查结论。
