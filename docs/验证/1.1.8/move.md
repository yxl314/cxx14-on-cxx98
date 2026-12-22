# move 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/over-aligned/`max_align_t`；`thread_local`） |
| 模块 | move（公开头 `include/cxx14/move/move.hpp` 1343 行；`detail/` 3 个头仅路径转发/薄转发；worker 审查期**库文件 0 功能改动**；lead 收口仅更正注释，见 §10） |
| 任务 | `task-198`（owner `w118b-6`，接替失败 worker `w118-6`；复核并复用其已落盘的测试/负向用例，纠正其草稿口径中“Clang 由 `CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW()` 压住”等与实测不符的描述） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（只读基线；未 commit / 未切分支 / 未 push / 未触发 checkout/restore/stash/clean） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0**（无库内缺陷/修复；1.1.6 constexpr 与 1.1.7 多态结论保持）；**P1 = 0**；**P2 = 4**（新增 cxx14 对齐/TLS 证据 TU、新增负向 #16/#17、契约同步、本报告）；**B 类 4 项、C 类 3 项**登记；不新增无消费点宏、不新增公开 TLS API |
| 测试 | 新增 `tests/cxx14/move/move_cxx14_align_tls_test.cpp`（562 行 / 5 TEST / 48 条可执行 `static_assert`（含 1 条 C++14 模式自检）/ 73 `EXPECT_EQ` + 34 `EXPECT_TRUE` + 4 `EXPECT_NE` + 1 `ASSERT_TRUE`）；新增负向 `tests/negative/move/neg_move_rvalue_align_over_256_bucket.cpp`（30 行）、`neg_move_tls_const_not_movable.cpp`（44 行，均 `NEG-STD: c++14`）；`tests/cxx14/move/` 合计 6 TU / 23 TEST；`tests/unit/move/` 12 主 TU + 1 辅助 TU / 113 TEST 未改动并重跑；负向 17 条 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新增 TU 严格档 **5/5 PASS**（两编译器，0 告警）；cxx14 move 6 TU + integration 1 TU 严格档 **7/7 PASS**（两编译器，0 告警）；独立 CMake `ctest` move 精确子集 **19/19 PASS**（cxx14 6 + unit_move 12 + integration 1）；负向 **17/17 PASS**（两编译器）；`check_contract_refs --module move` PASS（5/5，133 标记/17 文件）；`test_purity --module move --gate` 16/16 PASS；头文件 C++98/11/14/17 冒烟 8/8；i386 `-m32` 对齐探针通过；`git diff --check` rc=0 |
| 文件清单 | 新增：`tests/cxx14/move/move_cxx14_align_tls_test.cpp`、`tests/negative/move/neg_move_rvalue_align_over_256_bucket.cpp`、`tests/negative/move/neg_move_tls_const_not_movable.cpp`、本报告；修改：`docs/test-contract/move.md`（§0 计数、#33 边界说明、§3 负向 17 条、§6.5 与 §6.11、§7、新增 §12）；worker 审查期**未改**库头/共享平台头/CMake/工具/版本/根文档（lead 收口仅注释更正 `move.hpp`/`attributes.hpp`，见 §10） |
| 独立验证目录 | `/tmp/cxx14-118b-worker6`（`gtest/` 独立 gtest 静态库、`cmake/` 独立 CMake/Ninja 构建、`evidence/` 探针源码与二进制、`final/` 最终验证日志；均不入库） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 无库内修复：worker 审查期 `include/cxx14/move/move.hpp` 0 功能改动；lead 收口仅注释更正（§10）；C++14 档标准拼写（`alignas`/`alignof`/`noexcept`/`[[noreturn]]`）经 T0 映射真实生效，载体对齐/桶边界/over-256 拒绝/TLS 语义均与标准及 1.1.6/1.1.7 既有结论一致；无“静默错位/静默截断/属性写错” |
| **P1** | **0** | 无 C++98 可近似但未做项 |
| **P2** | **4** | ①新增 `move_cxx14_align_tls_test.cpp`（5 TEST，对齐桶/载体就地对齐/swap·exchange·move_if_noexcept over-aligned 保持/堆路径/TLS 组合）；②新增负向 `#16`（over-256 实例化拒绝）、`#17`（`thread_local const T` 不可被载体窃取）；③契约 `docs/test-contract/move.md` 同步（本模块写域内，已完成）；④本报告 |
| **B 类边界** | **4 项** | B-1 标准属性 C++98 拼写边界/T0 回退扩展（move 0 消费点）；B-2 对齐桶 256 上限（跨模块 `type_traits`，over-256 实例化拒绝）；B-3 over-aligned 堆路径环境限制 + GCC `-Waligned-new`；B-4 TLS：move 无内部 TLS 载体 / C++98 无 `thread_local` |
| **C 类（明确不提供）** | **3 项** | C-1 `[[deprecated]]`（无废弃 API/无消费点，不新增宏）；C-2 `[[carries_dependency]]`（无依赖链/原子转发，不新增宏）；C-3 公开 TLS API（move 公开面 0 个，不新增/不伪造） |

- **一句话结论**：1.1.8 对 move 的审查结论是“**无适用 P0、标准属性 0 消费点、对齐在桶内为 A / 桶上限与堆路径为 B、TLS 不属 move 公开面**”；1.1.6（constexpr/返回类型/noexcept 保留）与 1.1.7（无多态/继承/访问控制）的既有结论全部保持，本轮只新增证据测试、负向用例与文档，库实现功能零改动（lead 收口仅注释更正，§10）。
- **仓库层背景**：本轮开始前 worktree 已有 w118-6 留下的未跟踪文件（新 cxx14 TU 与 2 条负向，权限 600）。复核后：测试内容与断言经两编译器严格档、门禁与负向工具验证通过；本次将 3 个测试文件权限修为 644，并纠正报告/契约措辞（`static_assert` 实际 48 条而非 49；`[[noreturn]]` 在 `move.hpp` 仅注释提及；clang++ 22.1.2 **没有** `-Waligned-new` 选项，T0 诊断窗口在其上为空展开）。
- **基线保持**：worker 完成时 `git status --short include/cxx14/move/` 为空、`git diff --stat -- include/cxx14/move/` 为空；未 touch `include/cxx14/detail/platform/**`（`attributes.hpp` 由 lead/T0 维护，仅只读引用）及其它模块文件；lead 收口后仅 `move.hpp`/`attributes.hpp` 注释 diff（§10）。

## 1. 范围、口径与 P 级定义

- **依据**：`docs/接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS）、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`（R1–R16）、`tests/cxx14/README.md`、`docs/test-contract/move.md`、`docs/验证/1.1.6/move.md`、`docs/验证/1.1.7/move.md`（报告格式基线）、`third_party/gcc-6.4/include/c++/6/bits/move.h` 与 `utility`/`type_traits`。
- **基准口径**：C++14 参照唯一基准为 `third_party/gcc-6.4/`；宿主 `std`（libstdc++/libc++）仅作标准强制可观察语义的补充（`std::alignment_of`/`std::max_align_t`/`alignof`）；实现定义项锁 GCC 6.4。
- **P 级定义（范围 §5.3）**：**P0** = 公开 API 的标准属性/对齐/TLS 行为错误、C++14 标准拼写未生效、静默错位/静默截断、跨编译器/跨 ABI 可观察错误、严格档回归；**P1** = C++98 可近似但本轮未做；**B** = C++98 语言/平台/实现定义/资源边界（登记不改，不伪装成 A）；**C** = 明确不提供（负向/证据）；**P2** = 测试/契约/文档补充。
- **写域**：`include/cxx14/move/move.hpp`、`tests/cxx14/move/**`、`tests/unit/move/**`、`tests/negative/move/**`、`docs/test-contract/move.md`、`docs/验证/1.1.8/move.md`。本任务未越界。
- **基线环境**：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`。严格档统一 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）+ `-Iinclude -Itests -isystem third_party/googletest/include`；C++98 既有 unit 由独立 CMake 构建覆盖。
- **T0 依赖（lead/T0 维护，只读引用）**：`include/cxx14/detail/platform/compiler/attributes.hpp` 提供 `CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_ALIGNED_TYPE`/`CXX14_NORETURN`/`CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW` 等；`noexcept_spec.hpp` 提供 `CXX14_DETAIL_NOEXCEPT`。move 经 `platform.hpp`/`noexcept_spec.hpp` 间接使用，不直接 include 平台头。
- **既有结论保持**：1.1.6（`move`/`move_if_noexcept`/`fwd`/`forward` constexpr、返回类型与 `CXX14_DETAIL_NOEXCEPT`）、1.1.7（0 多态类/虚函数/`virtual`/`override`/`final`、`tag<void>` 私有构造占位、仅 `rvalue<T> : public tag<T>`）均不回退。

## 2. C++14 规范清单与对照表

| # | 审计项 | C++14 标准 / GCC 6.4 依据 | 本库现状与证据 | 结论 |
|---|---|---|---|---|
| 1 | `[[noreturn]]` 适用性 | `[dcl.attr.noreturn]`：仅用于永不返回的函数；GCC 6.4 `bits/move.h`/`utility` 的 move 族 0 处（`grep` 0 命中） | move 公开函数中 0 个“永不返回/终止”点：`move`/`fwd`/`forward`/`move_if_noexcept` 为纯转换；`swap`/`exchange` 允许抛异常（元素移动/拷贝/赋值异常透传）；载体析构/回收吞下析构违约；`tag<void>` 私有默认构造非 `noreturn`。`grep -rnE '\[\[|noreturn|...' include/cxx14/move/` 仅 1 行注释（`move.hpp:51`） | **不适用（0 消费点）**；C++98 边界见 B-1 |
| 2 | `[[deprecated]]` 适用性 | `[dcl.attr.deprecated]`：标记将废弃接口；GCC 6.4 move 族 0 处 | move 无废弃公开 API（35 行契约全部 `[x]`，无 D 类）；`CXX14_DEPRECATED` 类宏不存在于本库，move 0 消费点；不新增无消费点宏 | **C-1 不提供**（0 消费点） |
| 3 | `[[carries_dependency]]` 适用性 | `[dcl.attr.dep]`：仅影响 `memory_order_consume` 依赖链；GCC 6.4 move 族 0 处 | move 无原子/依赖链转发接口；`fwd`/`forward` 是单跳载体标记/转发，不参与内存序；不新增宏 | **C-2 不提供**（0 消费点） |
| 4 | `alignas`/`alignof` 标准拼写生效 | `[dcl.align]` `[expr.alignof]`；C++14 档应为 `alignas(n)`/`alignof(T)` | C++14 档预处理实测：`CXX14_ALIGNAS(n)`→`alignas(n)`、`CXX14_ALIGNOF(T)`→`alignof(T)`、`CXX14_TT_CXX14=1`（g++/clang++ 一致）；`move.hpp` 不直接写对齐说明符，经 `type_traits` 的 `alignment_of`/`aligned_storage` 消费；C++98 档回退 `__attribute__((aligned(n)))`/`__alignof__(T)`（扩展，T0 既有映射） | **A（C++14 档标准拼写生效）**；C++98 回退属 T0 既有 B 边界，非本模块 |
| 5 | `tag<T>` 载体对齐 | 不存储 T，仅 `T*` 借用凭证 | `tag<T>` 存 `mutable T* _M_ptr`；`alignof(tag<A64>)=8`（x86_64）/`4`（i386），`sizeof(tag<A64>)=8`/`4`；无对象就地存储，无对齐义务 | **A**（无对齐要求/无错位面） |
| 6 | `rvalue<T>` 就地存储对齐（桶 1..256） | 载体须保证 `alignof(rvalue<T>) >= alignof(T)`、`sizeof` 为对齐整倍、`get()` 返回地址满足 `alignof(T)`；GCC 6.4 `std::aligned_storage` 用 `__attribute__((__aligned__((_Align))))` | 经 `aligned_buffer<T>`→`platform/support/aligned_buffer.hpp:33-36`→`cxx14::aligned_storage<sizeof(T), alignment_of<T>::value>`；对 `alignas(16/32/64/128/256)` 类型实测 `alignof(rvalue<T>) == alignof(T)`、`sizeof(rvalue<T>)` = 48/192/384/768（x86_64；A64 i386 = 192）；桶 1/2/4/8（char/short/int/double）与 16/32/64/128/256 的 `get()` 地址 `% alignof(T) == 0`，且 `&get() != &源`（就地存储非共享堆壳）；载体构造/snor`sizeof(T)` 向上取整到桶 | **A（桶内）** |
| 7 | over-256 对齐（如 `alignas(512)`） | GCC 6.4 `std::aligned_storage` 支持任意 2 的幂 `_Align`；本库 `type_traits` 对齐桶上限 256（`aligned_storage_impl` 主模板仅声明） | `alignof(Over512)=512`、`cxx14::alignment_of<Over512>=512`、`std::alignment_of<Over512>=512`（**如实报告，不封顶**）；实例化 `rvalue<Over512>` 在 `type_traits.hpp:5559` 因 `aligned_storage_impl<512,512>` 不完整硬错（g++：`invalid use of incomplete type`；clang++：`implicit instantiation of undefined template`），负向 #16 锁定；载体不静默降级 | **B-2 跨模块边界**（桶上限在 `type_traits`；move 载体只继承） |
| 8 | over-aligned 堆路径（`release()`/`make_rvalue_copy`/`make_rvalue`） | C++14 全局 `operator new` 仅保证 `alignof(std::max_align_t)`；over-aligned 分配是 C++17（`-faligned-new`）能力 | `move_traits_base::move_to_heap`/`heap_dispatch` 的 `new T`（`move.hpp:365/:372`，由 `release()` 实例化）与 `make_rvalue_copy` 的 `new T`（`:707`）在 over-aligned 类型上按 C++14 全局 new 语义；实测 g++ 15.2.0：`new A64 ptr%64=48`、`new A256 ptr%256=128`（错位），`release A64%64=48`、`release A256%256=128`；clang++ 22.1.2 恰好 0/0（实现行为，非标准保证）；两编译器载体就地地址 `%align=0`。GCC `-Wall` 隐含 `-Waligned-new=`，`-Werror` 下在 `new T` 实例化点报错（见 B-3）；Clang 22.1.2 无 `-Waligned-new` 选项，严格档下不告警 | **B-3 环境级边界**（C++17 前全局 new；跨编译器实现差异） |
| 9 | `max_align_t` 级堆路径 | C++14 全局 new 保证 `alignof(std::max_align_t)` 对齐；`alignas(alignof(std::max_align_t))` 类型属基本对齐 | `FundamentalAligned`（`alignas(alignof(std::max_align_t))`）经 `rvalue(T&)`、`make_rvalue_copy`、`release()`、`make_rvalue(new T)` 的地址按对齐检查通过（x86_64 `max_align_t` 对齐 16）；`HeapPathWithinMaxAlign` 断言；负向/正向均不要求 over-`max_align_t` 堆对齐 | **A（max_align_t 级）**；over 部分归 B-3 |
| 10 | `thread_local` 公开 API | `[dcl.stc]`：`thread_local` 指定线程存储期；标准库无 move 相关 TLS 接口 | `include/cxx14/move/` 内 `thread_local`/`__thread`/`pthread_key*`/`FlsAlloc`/`TlsAlloc` 0 命中；公开面 0 个 TLS API；内部 TLS 载体不在 move（`concurrency/thread.hpp`、`os/posix/gthread.hpp`、`os/win32/gthread.hpp` 的 `pthread_key_t`/`FlsAlloc`，属 concurrency/platform 层） | **C-3 不提供**；B-4 登记 |
| 11 | `thread_local` 对象与 move/swap/exchange | `thread_local` 只影响存储期，不改变 cv 限定/可移动性；`thread_local const T` 仍是 const 对象，不可被窃取修改 | `thread_local TlsRecord`：主线程 `swap`→`exchange`→`rvalue` 结果正确；子线程独立实例（初值 0，不读写主线程实例，join 后主线程仍 11）；`thread_local const TlsRecord` 传给 `move()` 返回 `const T&`，`rvalue<T>` 窃取入口拒绝 const（负向 #17：g++ `binding reference of type 'TlsRecord&' to 'const TlsRecord' discards qualifiers`；clang++ `no matching constructor ... would lose const qualifier`） | **A**（语义一致；const 保护同标准） |
| 12 | `noexcept`/`throw()` 属性交互（补充） | C++11 起 `throw()` 弃用、C++14 `noexcept` 语义；C++98 档 `CXX14_DETAIL_NOEXCEPT`→`throw()` | C++14 档 `CXX14_DETAIL_NOEXCEPT`→`noexcept`、C++98 档→`throw()`（预处理实测）；`move.hpp` 内 `throw()` 字面量 0 处、`CXX14_DETAIL_NOEXCEPT` 29 处；新 TU 以 4 条 `static_assert(noexcept(...))` 锁定 `tag<T>(T&)`/`move(T&)`/`fwd(const tag<T>&)`/`move_if_noexcept(T&)` 无条件 `noexcept` | **A**（1.1.6 结论保持） |

## 3. 审计方法与原始证据

1. **静态 grep（全部只读）**
   - `grep -rnE '\[\[|noreturn|deprecated|carries_dependency|CXX14_NORETURN|CXX14_DEPRECATED' include/cxx14/move/` → 仅 `move.hpp:51` 注释（“对齐/noreturn/builtin 的跨后端写法”）1 行；公开面无属性消费点。
   - `grep -nE 'alignas|alignof|ALIGNAS|ALIGNOF|aligned_storage|aligned_buffer|max_align' include/cxx14/move/move.hpp` → 8 行：`#include <.../aligned_buffer_include.hpp>`（`:54`）、`:233/:235/:236` 注释、`:238` `using ::cxx14::detail::aligned_buffer;`、`:350` over-aligned 注释、`:677` `move_detail::aligned_buffer<T> _M_buf;`；**无直接 `alignas`/`alignof` 记号**（由 T0/`type_traits` 提供）。
   - `grep -rnE 'thread_local|__thread|pthread_key|FlsAlloc|TlsAlloc' include/cxx14/move/` → **0 命中**。
   - `grep -rnE 'thread_local|__thread|pthread_key_t|FlsAlloc|TlsAlloc' include/cxx14/`（排除 `concurrency/thread.hpp`/`condition_variable.hpp` 注释）→ `detail/platform/os/win32/gthread.hpp:30/415-448/...`、`detail/platform/os/posix/gthread.hpp:61`（内部 TLS 载体，属 concurrency/platform 层）。
   - `grep -nE 'throw\s*\(\s*\)' include/cxx14/move/move.hpp` → 0 命中；`grep -c CXX14_DETAIL_NOEXCEPT include/cxx14/move/move.hpp` → 29。
   - `grep -nE 'carries_dependency|deprecated|noreturn|alignas|alignof|thread_local' third_party/gcc-6.4/include/c++/6/bits/move.h third_party/gcc-6.4/include/c++/6/utility` → 两文件均 0 命中；`third_party/gcc-6.4/include/c++/6/type_traits:2048-2059` `std::aligned_storage` 以 `__attribute__((__aligned__((_Align))))` 支持任意 2 的幂。
2. **预处理宏对拍**（`g++/clang++ -std=c++98|c++14 -Iinclude -dM -E` + `#include <cxx14/move/move.hpp>`）
   - C++14：`CXX14_ALIGNAS(n)→alignas(n)`、`CXX14_ALIGNOF(T)→alignof(T)`、`CXX14_ALIGNOF_DIRECT(T)→alignof(T)`、`CXX14_TT_CXX14→1`、`CXX14_NORETURN→[[noreturn]]`、`CXX14_DETAIL_NOEXCEPT→noexcept`；`CXX14_ALIGNED_TYPE(T,n)` 仍为 `T __attribute__((aligned(n)))`（类型定义用途，T0 既有映射）。
   - C++98：`CXX14_ALIGNOF(T)→__alignof__(T)`、`CXX14_ALIGNAS(n)→__attribute__((aligned(n)))`、`CXX14_NORETURN→__attribute__((noreturn))`、`CXX14_DETAIL_NOEXCEPT→throw()`。
   - `CXX14_DIAGNOSTIC_PUSH/IGNORE_ALIGNED_NEW()` 在 g++ 与 clang++ 22.1.2 上均空展开（g++ 无该诊断；clang++ 22.1.2 `__has_warning("-Waligned-new")` 为假，且 `-Waligned-new` 报 `unknown warning option`）。
3. **严格档运行**（新增/既有 cxx14 TU；命令与结果见 §7）：6 个 `tests/cxx14/move/move_cxx14_*_test.cpp` + `tests/integration/xintegration_move_chain_test.cpp`，g++/clang++ 各 7/7 PASS、0 告警；新增 TU 5/5 PASS。
4. **负向对拍**：`tests/negative/move/` 17 条，g++/clang++ 各 17/17 PASS；#16/#17 手工复核真实失败原因（§6.2）。
5. **探针（不入库，`/tmp/cxx14-118b-worker6/evidence/`，基于当前头重新编译运行）**
   - `probe_heap_align.cpp`（g++/clang++ `-std=c++14 -O2 -Iinclude`）：
     - g++：`new A64 ptr%64=48`、`new A256 ptr%256=128`、`mrc A64: carrier_addr%64=0 val=5`、`release A64 ptr%64=48`、`mrc A256: carrier_addr%256=0 val=6`、`release A256 ptr%256=128`、`tag<A64>: sizeof=8 align=8`。
     - clang++：`new A64 ptr%64=0`、`new A256 ptr%256=0`、`mrc A64: carrier_addr%64=0 val=5`、`release A64 ptr%64=0`、`mrc A256: carrier_addr%256=0 val=6`、`release A256 ptr%256=0`、`tag<A64>: sizeof=8 align=8`。
   - `probe_m32_run.cpp`（`g++ -m32 -Wno-aligned-new` / `clang++ -m32`，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude`，compile rc=0、run rc=0）：
     - g++ -m32：`sizeof(void*)=4 alignof(max_align_t)=16 alignof(long double)=4 alignof(long long)=4`；`carrier A16%16=0 A64%64=0 A256%256=0; alignof(rvalue<A64>)=64 sizeof=192`；`new A64 ptr%64=48`、`new A256 ptr%256=80`；`make_rvalue_copy carrier%64=0 release%64=48 val=6`。
     - clang++ -m32：`sizeof(void*)=4 alignof(max_align_t)=8`；`carrier A16%16=0 A64%64=0 A256%256=0; alignof(rvalue<A64>)=64 sizeof=192`；`new A64 ptr%64=0`、`new A256 ptr%256=0`；`make_rvalue_copy carrier%64=0 release%64=0 val=6`。
     - 注：`probe_m32_run.cpp` 中 g++ -m32 若带 `-Wall -Werror` 且不加 `-Wno-aligned-new`，在 `new A64` 处即被 `-Werror=aligned-new=` 拒绝（与 B-3 一致）；加 `-Wno-aligned-new` 后编译运行通过。i386 的 `std::max_align_t` 对齐（g++ 16 / clang++ 8）属宿主标准库口径，与本库 `cxx14::max_align_t`/type_traits 关系另属 cstddef/type_traits 模块，不在 move 结论内。
   - `overnew.cpp`：`g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` → `error: 'new' of type 'A' with extended alignment 64 [-Werror=aligned-new=]`；`-O2` / `-O2 -Werror` → rc=0；`-O2 -Wall -Wno-aligned-new` → rc=0 0 告警；`#pragma GCC diagnostic ignored "-Waligned-new"` → `error: '-Waligned-new' is not an option that controls warnings [-Werror=pragmas]`；`clang++` 同严格档 → rc=0，`-Waligned-new`/`-Wno-aligned-new` 均 `unknown warning option`。
6. **契约/门禁/构建**：`check_contract_refs` 5/5、`test_purity` 16/16、独立 CMake `ctest` 19/19、头文件冒烟 8/8（命令与摘要见 §7）。

## 4. P0 判定与修复

| 潜在 P0 假设 | 核查证据 | 判定 |
|---|---|---|
| 标准属性拼写未生效（`[[noreturn]]` 等被清空/写错） | C++14 档 `CXX14_NORETURN→[[noreturn]]`、`CXX14_ALIGNAS→alignas`、`CXX14_ALIGNOF→alignof`；move 本身 0 个 `[[noreturn]]` 适用点（无永不返回函数），故无“属性被清空/漏标”可观察错误；`noexcept` 映射正确（§2 #12） | **非 P0**（0 适用点） |
| 对齐被静默截断/静默错位 | `alignment_of<Over512>=512`（不封顶）；`rvalue<Over512>` 实例化硬错；桶 1..256 载体 `alignof==alignof(T)`、地址 `%align==0`（x86_64/i386 双编译器） | **非 P0**（A 桶内 + B-2 边界） |
| over-aligned 堆路径错位被误报为库缺陷 | C++14 全局 new 仅保证 `max_align_t`；实测 g++ 错位、clang 恰对齐；载体就地原样对齐；GCC 严格档在实例化点报 `-Waligned-new=`（环境级）；负向/正向不要求 over-max_align 堆对齐 | **非 P0 → B-3 登记** |
| TLS 缺失/错误 | move 公开面 0 TLS API（不属公开面）；`thread_local T` 与 move/swap/exchange 正常；`thread_local const T` 不被窃取（负向 #17）；不新增公开 TLS API | **非 P0 → B-4/C-3 登记** |
| 1.1.6/1.1.7 回归 | 库头 0 改动；既有 cxx14 5 TU/18 TEST、unit 12+1/113 TEST、integration 1/2 全部重跑 PASS | **无回归** |

**修复**：worker 审查期**无库内修改**（`include/cxx14/move/move.hpp` 0 行 diff）；lead 收口仅更正 `attributes.hpp`/`move.hpp` 注释（§10）。P2 测试/契约/报告见 §6/§7。

## 5. P1 / B 类边界与 C 类（登记，不改）

**P1**：无。

| 编号 | 边界 | 依据/证据 | 处置 |
|---|---|---|---|
| B-1 | 标准属性在 C++98/C++11 档的拼写边界 | C++98 无 `[[...]]`/`alignas`/`alignof` 关键字；T0 回退扩展（`CXX14_NORETURN→__attribute__((noreturn))`/`__declspec(noreturn)`、`CXX14_ALIGNAS→__attribute__((aligned(n)))`、`CXX14_ALIGNOF→__alignof__`）；move 0 引用 `CXX14_NORETURN`，标准属性在 C++98 档不可观察 | 登记 B；不新增回退宏/不伪造属性 |
| B-2 | 对齐桶上限 256（跨模块 `type_traits`） | GCC 6.4 `std::aligned_storage` 支持任意 2 的幂，本库 `aligned_storage` 只实例化 1/2/4/8/16/32/64/128/256（`aligned_storage_impl` 主模板仅声明）；`alignof`/`alignment_of` 对 over-256 如实报值；`rvalue<T>` 实例化期硬错（负向 #16）；载体 `aligned_buffer<T>` 直接转发 `aligned_storage` | 登记 B（跨模块）；若 `type_traits` 未来扩桶，move 载体自动受益（无需改 move）；不静默截断 |
| B-3 | over-aligned 堆路径环境限制 + GCC `-Waligned-new` | C++14 全局 new 仅 `max_align_t`（over-aligned 为 C++17 `-faligned-new`）；实测 g++ `new A64%64=48`/`A256%256=128`、clang 恰 0；GCC `-Wall` 隐含 `-Waligned-new=`，`-Werror` 下 `release()`/`make_rvalue_copy` 实例化点（`move.hpp:365/:372`、`:707`）报错，`#pragma GCC diagnostic ignored "-Waligned-new"` 被 GCC 拒绝（`-Werror=pragmas`）；Clang 22.1.2 无 `-Waligned-new`（T0 能力探测为空展开、无告警）；MSVC C4316 由业务头窗口处理（T0 既有） | 登记 B（环境级/跨编译器）；契约 §6.5/§6.11；测试不写可移植回归断言（只做探针，报告记录）；载体就地不受影响 |
| B-4 | TLS：move 无内部 TLS 载体 / C++98 无 `thread_local` | move 目录 0 个 `thread_local`/`__thread`/`pthread_key*`/`FlsAlloc`；内部 TLS 载体在 concurrency/platform（`os/posix/gthread.hpp:61` `pthread_key_t`、`os/win32/gthread.hpp:424/448` `FlsAlloc`），不属 move 写域；C++98 无 `thread_local` 关键字、本库无 TLS 抽象宏 | 登记 B（跨模块）；不新增载体/不改平台层 |

| 编号 | C 类（明确不提供） | 依据/证据 | 处置 |
|---|---|---|---|
| C-1 | `[[deprecated]]` 属性/宏 | move 无废弃 API；`CXX14_DEPRECATED` 类宏本库不存在；0 消费点 | 不新增宏；报告登记；不写“伪造 deprecated”用例 |
| C-2 | `[[carries_dependency]]` 属性/宏 | move 无依赖链/原子转发语义；0 消费点 | 不新增宏；报告登记 |
| C-3 | 公开 TLS API（`thread_local` 封装/线程本地载体） | move 公开面 0 个；内部载体不在 move；不属 1.1.8 要求 | 不新增公开 TLS API/不伪造；`thread_local` 关键字由标准/编译器直接提供（§2 #11 验证与 move 组合） |

## 6. P2 与测试补充

### 6.1 新增 `tests/cxx14/move/move_cxx14_align_tls_test.cpp`（562 行 / 5 TEST / 48 `static_assert` / 112 gtest 断言）

- 仅 include `<cxx14/move/move.hpp>` + gtest + 标准头 `<cstddef><thread><type_traits><utility>`；无平台/编译器/标准宏、无条件编译、无 detail include（`test_purity` R1–R16 全 0）；C++14 模式自检 `cxx14_std_mode_selfcheck::sum_to_six()`（`:38-50`，循环 constexpr 为 C++14 新增）。
- 测试夹具类型：`Align16`/`Align32`（纯拷贝）、`Align64`/`Align256`（tag 窃取）、`Align128`（纯拷贝）、`Over512`（`alignas(512)`，仅取 `alignment_of` 对拍，不进载体）、`FundamentalAligned`（`alignas(alignof(std::max_align_t))`）、`TagCtorNoTagAssign`（tag 构造 + 拷贝赋值回退）、`TlsRecord`、`thread_local TlsRecord g_tls_record`（`:201`）。
- 48 条 `static_assert`：桶 1/2/4/8 基本类型 + 16/32/64/128/256 + Over512=512；`alignment_of` 与 `alignof`/`std::alignment_of` 逐桶一致；`alignof(rvalue<T>) >= alignof(T)`、`sizeof` 为对齐整倍；`FundamentalAligned` 对齐 == `std::max_align_t`；4 条 `noexcept` 断言（§2 #12）。
- 5 个 TEST：
  1. `AlignmentBucketsMatchAlignofAndStd`（`:279`）——char/short/int/double 对齐 1/2/4/8；16/32/64/128/256 桶三方对拍；Over512 仍报 512（不封顶）；`max_align_t` 口径。
  2. `InPlaceCarrierMeetsBucketAlignment`（`:319`）——1/2/4/8/16/32/64/128/256 桶载体 `get()` 地址对齐；纯拷贝源不变、tag 窃取源搬空；`tag<Align256>` 直接构造载体；`&get() != &源`。
  3. `SwapAndExchangePreserveOverAlignedStorage`（`:398`）——over-aligned 64/256 的 `swap` 三交换/exchange tag 入口、纯拷贝 128 的 `swap`、`TagCtorNoTagAssign` 回退、`exchange(const T&)`、`move_if_noexcept` 两分支；载体地址在搬运后仍对齐。
  4. `HeapPathWithinMaxAlign`（`:472`）——`rvalue(T&)`、`make_rvalue_copy`、`release()`、`make_rvalue(new T)` 在 `FundamentalAligned`（对齐 == `max_align_t`）上的地址对齐与值正确；不要求 over-`max_align_t` 堆对齐（B-3）。
  5. `ThreadLocalObjectComposesWithMoveAndSwap`（`:509`）——主线程 `thread_local` 对象 `swap`/`exchange`/`rvalue`；子线程独立 TLS 实例（初值 0→swap 得 22→rvalue 22，不动主线程）；join 后主线程值保持 11。
- 未添加 `// CONTRACT:` 标记：新接口契约行未新增（35 行不变），既有 cxx14 1.1.6/1.1.7 新 TU 亦无标记；契约标记对账维持 133 个/17 文件（§7）。

### 6.2 新增负向 2 条（`tests/negative/move/`，均 `NEG-STD: c++14`）

| # | 文件（行数） | NEG-EXPECT | 实际失败原因（两编译器手工复核） |
|---|---|---|---|
| 16 | `neg_move_rvalue_align_over_256_bucket.cpp`（30 行） | `incomplete type\|implicit instantiation of undefined template\|undefined template` | g++：`type_traits.hpp:5559: error: invalid use of incomplete type 'struct cxx14::detail::aligned_storage_impl<512, 512>'` + `aligned_buffer.hpp:36: no type named 'type'`；clang++：`type_traits.hpp:5559: error: implicit instantiation of undefined template`，实例化链 `rvalue<Over512>`→`aligned_buffer<Over512>`→`aligned_storage<512,512>`（`move.hpp:677`） |
| 17 | `neg_move_tls_const_not_movable.cpp`（44 行） | `discards qualifiers\|no matching constructor\|no matching function\|cannot bind\|would lose const qualifier` | g++：`neg_...cpp:42:52: error: binding reference of type 'TlsRecord&' to 'const TlsRecord' discards qualifiers`（候选 `rvalue<T>::rvalue(T&)` `move.hpp:533`）；clang++：`neg_...cpp:42:27: error: no matching constructor for initialization of 'cxx14::rvalue<TlsRecord>'`，候选 `rvalue(T&)` 报 `would lose const qualifier` |

- 两条均恰 1 条 `NEG-EXPECT` + `NEG-LINE`（`NEG-LINE` 指向真实出错行 `:28`/`:42`），`run_negative_tests.py --module move` 两编译器 17/17 PASS；不做 `const_cast` 窃取、不伪造 TLS 对象。

### 6.3 既有测试回归（未改动）

- `tests/cxx14/move/` 其余 5 TU（a_review 2、constexpr 5、noexcept 7、std_swap 1、virtual_final 3 = 18 TEST）严格档 g++/clang++ 全 PASS；`tests/integration/xintegration_move_chain_test.cpp` 2 TEST 全 PASS。
- `tests/unit/move/` 12 个测试 TU + 1 个辅助 TU（113 TEST）未改动，独立 CMake `ctest` move 子集全部 PASS。
- `tests/negative/move/` 既有 15 条未改动，17 条合计两编译器 17/17 PASS。

### 6.4 契约同步 `docs/test-contract/move.md`

- §0：`tests/cxx14/move/` 5 TU/18 TEST → **6 TU/23 TEST**；`tests/negative/move/` 15 → **17 条**；契约维护/完成状态加入 1.1.8（task-198）与报告链接。
- §1 #33：边界说明补“桶 1..256 与 over-256 实例化拒绝由 1.1.8 测试锁定（负向 #16）；over-aligned 堆路径属既有 B 环境边界（§6.5）”；35 行计数与分类不变。
- §3：标题 15 → **17 条**；运行行 17/17；新增 #16/#17 两行；表后注更新为 1.1.8 复核（17 = 既有 15 + #16/#17；#13–#17 为 C++14 口径）。
- §6.5：修正为“对齐桶 1..256 + over-256 实例化拒绝（负向 #16）；B 环境边界覆盖 `release()`/`make_rvalue_copy` 的 `new T`、GCC `-Waligned-new` 细节、Clang 22 无该选项与 T0 空展开”；新增 §6.11 汇总 1.1.8 标准属性/对齐/TLS 边界。
- §7：追加 1.1.8 验收勾选行；§12：新增 1.1.8 审查记录（任务、P0/P1/P2、B/C、测试与验证）。§10/§11 历史内容未改。

## 7. 验证命令与结果（真实执行）

> 独立目录 `/tmp/cxx14-118b-worker6`；日志在 `final/`。以下命令均在仓库根 `cxx14-111-base` 执行；未修改共享 `build-*` 目录，未触发三机/六机。

1. **新/改 C++14 TU 严格档（g++ 15.2.0 / clang++ 22.1.2）**
   ```
   for cxx in g++ clang++; do
     for f in tests/cxx14/move/move_cxx14_*_test.cpp tests/integration/xintegration_move_chain_test.cpp; do
       $cxx -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread \
            -Iinclude -Itests -isystem third_party/googletest/include -c $f -o out.o
       $cxx -pthread out.o /tmp/cxx14-118b-worker6/gtest/libgtest.a \
            /tmp/cxx14-118b-worker6/gtest/libgtest_main.a -o bin && ./bin
     done
   done
   ```
   结果：g++ **7/7 PASS**、clang++ **7/7 PASS**、告警 **0**；其中 `move_cxx14_align_tls_test` 各 **5/5 PASS**（TEST 列表数：align_tls 5、a_review 2、constexpr 5、noexcept 7、std_swap 1、virtual_final 3 → cxx14 合计 23），integration 2。
2. **负向（两编译器）**
   ```
   python3 tools/run_negative_tests.py --repo . --module move --cxx g++
   python3 tools/run_negative_tests.py --repo . --module move --cxx clang++
   ```
   结果：两编译器均 **17 项 PASS / FAIL 0**（`neg_move_rvalue_align_over_256_bucket.cpp`、`neg_move_tls_const_not_movable.cpp` 在列），rc=0。
3. **契约对账**
   ```
   python3 tools/check_contract_refs.py --repo . --module move
   ```
   结果：5 项全 PASS（`move A/B 接口契约行覆盖`、`契约文档可解析`、`契约标记指向真实 A/B 行`、`契约标记所在文件含 TEST()`、`契约标记格式合法`）；契约文件 1 个、A/B 行 30 条、B 边界行 0、契约标记 **133 个（17 文件）**，rc=0。
4. **纯净度门禁**
   ```
   python3 tools/test_purity.py --repo . --module move --gate
   ```
   结果：16 项全 PASS（R1–R16 违规计数全 0；扫描 gtest TU 18 个、辅助 TU 1 个、负向 17 个、helper 头 3 个，C++14 标准模式目录 6 TU），rc=0。
5. **独立 CMake / Ninja 构建 + ctest（本机）**
   ```
   cmake -S . -B /tmp/cxx14-118b-worker6/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
         -DBUILD_TESTING=ON -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_INFRA_TESTS=OFF \
         -DCMAKE_CXX_COMPILER=g++
   cmake --build /tmp/cxx14-118b-worker6/cmake --target <19 move 相关目标>
   ctest --test-dir /tmp/cxx14-118b-worker6/cmake \
         -R 'cxx14_test_(cxx14_move_|unit_move_|integration_xintegration_move_chain)' --output-on-failure
   ```
   结果：**100% tests passed, 0 tests failed out of 19**（cxx14 move 6：23 TEST；unit_move 12：113 TEST；integration 1：2 TEST；labels `cxx14_module_move` 18、`cxx14_public` 18、`cxx14_std14` 6、`cxx14_integration` 1）。
6. **头文件冒烟（g++/clang++ × C++98/11/14/17）**：`#include <cxx14/move/move.hpp>` + `tag`/`move`/`rvalue`/`swap` 最小消费者，8/8 compile+run rc=0、0 告警。
7. **探针**：`probe_heap_align.cpp`、`probe_m32_run.cpp`、`overnew.cpp`（§3.5）；`#pragma` 拒绝与 `-Wno-aligned-new` 实测（§3.5/§5 B-3）。
8. **仓库卫生**：`git diff --check` rc=0；worker 完成时 `git status --short include/cxx14/move/` 空；module 文件变更仅契约（M）+ 3 个测试文件（新）+ 报告（新）；`git diff --stat -- include/cxx14/move/` 空（lead 收口后 `move.hpp` 仅注释 diff，§10）。
9. **未执行**：`coverage_report.py` 未跑（1.1.8 不改既有覆盖口径/无库改动，历史覆盖率以契约 §4 说明为准）；三机/六机未跑；`-fsanitize` 未跑（本轮无库改动；1.1.6 已有 ASan/UBSan 记录）；Windows/MSVC 未实机。

## 8. 跨模块登记、风险与遗留

| 项 | 内容 | 归属/建议 |
|---|---|---|
| 对齐桶上限 256 | `rvalue<T>` 的 1..256 桶由 `include/cxx14/type_traits/type_traits.hpp:5510` `aligned_storage_impl` 主模板 + `:5559` `aligned_storage` 决定；over-256（`alignas(512)` 等）实例化硬错；`GCC 6.4 std::aligned_storage` 支持任意 2 的幂 | 跨模块登记给 type_traits 审查；move 无需改；若扩桶则 move 自动受益 |
| GCC `-Waligned-new` 与 T0 注释差异 | `include/cxx14/detail/platform/compiler/attributes.hpp:160-191`（lead/T0 维护）注释原称“新 Clang 在 `new T` 处报 -Waligned-new”；本机 clang++ 22.1.2 实测 `-Waligned-new` 为 **unknown warning option**、`__has_warning` 假、T0 窗口空展开、严格档无告警；**GCC 15.2.0** 才实际触发 `-Waligned-new=`（`-Wall` 隐含，`-Werror` 下报错，`#pragma GCC diagnostic ignored` 被拒绝，仅 `-Wno-aligned-new` 可关）；MSVC C4316 属 T0 注释 | **已由 lead 收口修正**（2026-12-22 11:57–11:58，仅注释，§10）；move 契约 §6.5/§6.11 已按实测登记 |
| over-aligned 堆路径 | `release()`/`make_rvalue_copy`/用户 `new T` 的 over-`max_align_t` 对齐在 C++14 是环境级限制；g++ 错位、clang 恰对齐；GCC 严格档会编译失败 | 已登记 B-3；若上游将来要求 over-aligned 堆对齐，需 C++17 `-faligned-new` 或定制 `operator new(size_t, align_val_t)`（超出 C++98/C++14 目标） |
| 内部 TLS 载体 | `os/posix/gthread.hpp:61`（`pthread_key_t`）、`os/win32/gthread.hpp:424/448`（`FlsAlloc`）、`concurrency/thread.hpp:72` 注释 | 属 concurrency/platform 1.1.8 审查；move 无 TLS 载体，不新增公开 TLS API |
| i386 `std::max_align_t` 口径 | g++ -m32 `alignof(max_align_t)=16`、clang++ -m32 `=8`；move 测试仅在 x86_64 严格档运行；`FundamentalAligned` 以宿主 `std::max_align_t` 为参照 | 属 cstddef/type_traits 对齐口径（非 move）；move 的载体对齐对两编译器 i386 探针均通过 |
| 测试文件权限 | w118-6 留下的 3 个新测试文件原为 600；已修为 644（与仓库其它测试一致） | 已处理 |
| w118-6 草稿口径 | 草稿报告/注释若称 `static_assert` 49 条、“Clang 由 `CXX14_DIAGNOSTIC_PUSH_ALIGNED_NEW()` 压住”、`[[noreturn]]` 有 2 处引用等，均以本报告实测为准（48 条；Clang 22 无该告警/窗口空展开；move 仅 `move.hpp:51` 注释提及 noreturn） | 已在本报告与契约纠正 |

**遗留问题**：无未决 P0/P1；B-2/B-3 为已登记边界，T0 注释差异已回报 lead 处理；1.1.8 全仓 20 模块收口、版本 bump/发布不在本任务。

## 9. 未执行声明与结论

- **未执行**：三机/六机验收与 Windows/MSVC 实机；GCC 6.4 实机运行（仅源码/宏对照）；全仓 `ctest`（只跑 move 相关 19 目标）；`coverage_report.py`/ASan/UBSan/valgrind 复跑（本轮无库改动、无新库路径）；全量构建 `build-*` 共享目录；`git commit`/切分支/push/checkout/restore/stash/clean（全程未执行）。
- **本机真实执行**：严格档编译运行（g++/clang++）、负向（g++/clang++）、契约对账、纯净度门禁、独立 CMake 构建 + ctest move 子集、头文件冒烟、对齐/TLS/over-new/`-m32` 探针、预处理宏对拍、`git diff --check`。
- **结论**：move 模块 1.1.8 **P0 = 0、P1 = 0、P2 = 4、B-2 类 4 项、C 类 3 项**；`include/cxx14/move/move.hpp` 功能 0 改动（lead 收口仅注释更正，§10）；1.1.6/1.1.7 结论保持；新增测试/负向/契约/报告已落盘并通过全部门禁与两编译器严格档。建议 lead 收口：接受本报告，并在全仓 1.1.8 收口时更新 `docs/test-contract/cxx14.md` 的 cxx14 计数（move：6 TU / 23 TEST；负向 17 条）。

## 10. lead 收口附记（2026-12-22 11:57–11:58，仅注释更正）

- 依据 w118b-6 的 T0 实测回报，lead 复核后更正两处**仅注释**内容（无代码/语义改动）：
  - `include/cxx14/detail/platform/compiler/attributes.hpp` 1c 段：改为 GCC 15.2.0 `-Wall` 隐含 `-Waligned-new=`、`-Werror` 下报错、`#pragma GCC diagnostic ignored "-Waligned-new"` 被拒（`-Werror=pragmas`）、仅 `-Wno-aligned-new` 可关；Clang 22.1.2（本机）与 Clang 23.1.8（win11）实测无该选项（`__has_warning("-Waligned-new")` 假），窗口空展开、严格档不告警，保留探测供支持该选项的未来 Clang；MSVC C4316 由 `move.hpp` 既有窗口关闭。
  - `include/cxx14/move/move.hpp:350-355` R2 注释：由“新 Clang 触发 -Waligned-new”改为 GCC 触发 `-Waligned-new=`、Clang 22.1.2/23.1.8 无该选项、窗口空展开。
- lead 复核命令与结果：`clang++ -Waligned-new` → `unknown warning option`；`__has_warning("-Waligned-new")` 空；`g++ -std=c++14 -Wall -Wextra -Werror` → `error: ... [-Werror=aligned-new=]`；`-Wno-aligned-new` rc=0；pragma → `'-Waligned-new' is not an option that controls warnings [-Werror=pragmas]`；win11 Clang 23.1.8 预处理无 `HAS`。
- 注释更正后 lead 重编译 `tests/cxx14/move/move_cxx14_align_tls_test.cpp`（g++ 15.2.0 / clang++ 22.1.2，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：均 PASS、0 告警。

---

生成时间：2026-12-22；工作区：`/home/wpx/桌面/tmp/cxx14-111-base`（`ver118/integration` @ `069fe61a`）；独立验证目录：`/tmp/cxx14-118b-worker6`。
