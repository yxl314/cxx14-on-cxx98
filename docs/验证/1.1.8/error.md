# error 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/over-aligned/`max_align_t`；`thread_local`） |
| 模块 | error（公开头 `include/cxx14/error/{error,exception,system_error}.hpp` 40 + 630 + 681 = 1351 行；`detail/error/` 2 个头 18 + 92 行；worker 审查期**库文件 0 改动**；工作区已有 w118b-3/lead 的 `exception.hpp` R23 告警窗口 R5+ 修复，仅复核未改） |
| 任务 | `task-194`（owner `w118b-6`；先置 `in_progress`，完成后 `complete`） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（只读基线；未 commit / 未切分支 / 未 push / 未触发 checkout/restore/stash/clean） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0**（无库内缺陷/修复；1.1.5/1.1.6/1.1.7 既有结论保持）；**P1 = 0**；**P2 = 4**（新增 cxx14 标准属性/对齐/TLS 证据 TU、新增负向 3 条、契约同步、本报告）；**B 类 6 项、C 类 4 项**登记；不新增无消费点宏、不新增公开 TLS API |
| 测试 | 新增 `tests/cxx14/error/error_cxx14_attr_align_tls_test.cpp`（640 行 / 5 TEST / 19 `static_assert` / 79 gtest 断言 / 5 `// CONTRACT:` 标记）；新增负向 `tests/negative/error/neg_error_noreturn_not_noexcept.cpp`、`neg_error_code_alignment_not_weakened.cpp`、`neg_error_thread_local_abstract_category.cpp`（均 `NEG-STD: c++14`）；既有 error 测试未改动（仅 lead 全局 SPDX 注释改动） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 严格档 **5/5 PASS**（两编译器，0 告警）；cxx14 error 4 TU **23/23 PASS**；unit error 12 TU **106/106 PASS**（C++98）；负向 error **23/23 PASS**（两编译器）；独立 CMake `ctest -L cxx14_module_error` **17/17 PASS**；`check_contract_refs.py --module error` 5/5 PASS；`test_purity.py --module error --gate` 16/16 PASS；`platform_guard.py` 10/10 PASS；`check_license_headers.py` bad=0 |
| 文件清单 | 新增：`tests/cxx14/error/error_cxx14_attr_align_tls_test.cpp`、`tests/negative/error/neg_error_noreturn_not_noexcept.cpp`、`tests/negative/error/neg_error_code_alignment_not_weakened.cpp`、`tests/negative/error/neg_error_thread_local_abstract_category.cpp`、本报告；修改：`docs/test-contract/error.md`（§0 行数/计数、§3 新增 #21–#23、§6 清单、§7 1.1.8 边界、§16 新章）。库头 `include/cxx14/error/*.hpp`/`detail/error/*.hpp` 本轮 **0 改动**（工作区 `exception.hpp` 的 M 为 w118b-3 的 R5+ 修复，非本任务改动）；未改 `detail/platform/**` |
| 独立验证目录 | `/tmp/cxx14-118b-worker6/error/`（`gtest/` 独立 gtest 静态库、`probe/` 探针源码、`final/` 最终验证日志 `evidence.log`、`cmake_error/` 独立 CMake/Ninja 构建；均不入库） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 无库内修复：`include/cxx14/error/**` 与 `include/cxx14/detail/error/**` 0 改动；公开 `CXX14_NORETURN` 12 处声明在 C++14 档经 T0 `attributes.hpp` 展开 `[[noreturn]]`、C++98/11 保留扩展拼写；`[[noreturn]]` 与 `noexcept` 正交（`rethrow_exception` 等保持非 `noexcept`，GCC 6.4 `bits/exception_ptr.h:67`）；公开类自然对齐/大小与宿主 std 一致（含 `-m32`），无 over-aligned 存储；error 无公开/内部 TLS 载体；`-fno-exceptions` 降级承诺不回退 |
| **P1** | **0** | 无 C++98 可近似但本轮未做项 |
| **P2** | **4** | ①新增 `error_cxx14_attr_align_tls_test.cpp`（5 TEST：12 处 noreturn 探针动态类型、自然/over-aligned 对象、公开面编译、throw helpers、TLS 每线程）；②新增负向 #21（`rethrow_exception` 非 `noexcept`）、#22（`error_code` 对齐不弱化）、#23（抽象 `error_category` 不可 `thread_local`）；③契约 `docs/test-contract/error.md` 同步（§0/§3/§6/§7/§16）；④本报告 |
| **B 类边界** | **6 项** | B-1 `[[noreturn]]` 经 T0 `attributes.hpp` 映射与 C++98/11 扩展拼写（GCC 6.4 同语义）；B-2 `noexcept`/`throw()` 交互：自由 `swap(exception_ptr&, exception_ptr&)` 非 `noexcept`（GCC 6.4 `bits/exception_ptr.h:162-163` 与宿主 libstdc++ 15 一致），`-fno-exceptions` 下无标准异常语义；B-3 `errc` struct 模拟（align 1/size 1）vs `std::errc` enum class（4/4）为既有 C++98 B 边界；B-4 over-aligned 异常对象（`alignof(T) > 16`）Itanium ABI 上限（GCC 6.4 同），Clang 22 经 R23/R5+ 窗口库头 0 告警、用户直 throw 仍告警；B-5 TLS：error 无公开/内部 TLS 载体、C++98 无 `thread_local`、内部 TLS 载体属 concurrency/platform；B-6 `-fno-exceptions` 降级边界（C++98/14 × 两编译器可编译运行、`__throw_*` 退化 `abort()`、`exception_ptr` 族不提供） |
| **C 类（明确不提供）** | **4 项** | C-1 `[[deprecated]]`（无废弃 API/无公开消费点，不新增宏）；C-2 `[[carries_dependency]]`（无依赖链/原子转发，不新增宏）；C-3 公开 TLS API（error 公开面 0 个，不新增/不伪造）；C-4 aligned `operator new` / over-aligned 分配设施（C++14 无 aligned new，不新增） |

- **一句话结论**：1.1.8 对 error 的审查结论是“**P0 0 项；标准属性 1 类真实消费（`[[noreturn]]` 12 处）且经 T0 映射正确；对齐自然一致、over-aligned 异常对象为 ABI 边界；TLS 不属 error 公开面**”；1.1.5/1.1.6/1.1.7 的既有结论全部保持，本轮只新增证据测试、负向用例与文档，库实现零改动。
- **基线保持**：worker 完成时 `include/cxx14/error/**`、`include/cxx14/detail/error/**` 相对审查起点 0 改动；`git status --short` 中 error 写域的 30 个 `M` 文件均为 lead 的全局 SPDX/许可措辞修复（注释），`include/cxx14/error/exception.hpp` 的 M 为 w118b-3 的 R23/R5+ 告警窗口（注释+`#pragma clang diagnostic` 守卫，非功能语义改动），已复核通过。
- **跨模块**：`docs/验证/1.1.8/error.md` 与 `docs/test-contract/error.md` 为本任务写域；`include/cxx14/detail/platform/**` 只读引用未改；R23 告警窗口 R5+ 由 w118b-3/lead 落盘，本任务实测验证（`platform_guard.py` 10/10 PASS）并记入 §3.5。

## 1. 范围、口径与 P 级定义

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS）、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`（R1–R16）、`tests/cxx14/README.md`、`docs/test-contract/error.md`、`docs/验证/1.1.7/error.md`（报告格式基线）、`docs/验证/1.1.6/error.md`、`third_party/gcc-6.4/` 基准源码。
- **基准口径**：C++14 参照唯一基准为 `third_party/gcc-6.4/`（`include/c++/6/{exception,system_error}`、`include/c++/6/bits/{exception_ptr,nested_exception,functexcept}.h`，aarch64 目标目录 `include/aarch64-linux-gnu/c++/6/bits/error_constants.h`）；宿主 `std`（libstdc++ 15）仅作标准强制可观察语义补充；实现定义项（属性拼写、对齐数值、TLS 载体）锁 GCC 6.4 / 标准强制语义，不按宿主差异写断言。
- **P 级定义（范围 §5.3）**：**P0** = 公开 API 的标准属性/对齐/TLS 行为错误、C++14 标准拼写未生效、静默错位、跨编译器可观察错误；**P1** = C++98 可近似但本轮未做；**B** = C++98 语言/平台/实现定义/资源边界（登记不改，不伪装成 A）；**C** = 明确不提供（负向/证据）；**P2** = 测试/契约/文档补充。
- **写域**：`include/cxx14/error/**`、`include/cxx14/detail/error/**`、`tests/cxx14/error/**`、`tests/unit/error/**`、`tests/negative/error/**`、`docs/test-contract/error.md`、`docs/验证/1.1.8/error.md`。本任务未越界。
- **基线环境**：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`。严格档统一 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）+ `-Iinclude -Itests -Ithird_party/googletest/include`；C++98 unit TU 为 `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`。
- **T0 依赖（lead/T0 维护，只读引用）**：`include/cxx14/detail/platform/compiler/attributes.hpp` 的 `CXX14_NORETURN` —— C++14 档（GNU/Clang C++14、MSVC C++14）展开 `[[noreturn]]`，C++98/11 档展开 `__attribute__((__noreturn__))`（GNU/Clang）或 `__declspec(noreturn)`（MSVC）；`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT` 在 C++14 档展开 `alignas`/`alignof`。本轮 `detail/platform/**` 0 改动。
- **既有结论保持**：1.1.5（error B 类处置）、1.1.6（`error_category()` `constexpr` 修复）、1.1.7（`throw_with_nested` `final` 分支修复 + 10 处 `override`/虚析构/多态面）均不回退，见 §7 回归。

## 2. C++14 规范清单与对照表

| 维度 | C++14 标准/基准（GCC 6.4） | error 公开面落点 | 本轮判定 |
|---|---|---|---|
| `[[noreturn]]` | `[[noreturn]]` 标准属性（GCC 6.4 以 `__attribute__((__noreturn__))` 实现，语义同）：`bits/exception_ptr.h:67` `rethrow_exception`、`bits/nested_exception.h:69/114` `rethrow_nested`/`throw_with_nested`、`bits/functexcept.h:48-105` 全部 `__throw_*`、`exception:104/116` `terminate`/`unexpected` | 12 处 `CXX14_NORETURN`：`exception.hpp:144` `rethrow_exception`、`:478` `rethrow_nested`、`:531` `throw_with_nested`；`system_error.hpp:657` `__throw_system_error`；`detail/error/throw_helpers.hpp:45/49/53/57/61/65/69/75` 8 个 `__throw_*` | **A（C++14 档）**：经 T0 展开真实 `[[noreturn]]`；C++98/11 扩展拼写为 B-1 |
| `noexcept` 交互 | `[[noreturn]]` 不蕴含 `noexcept`：`rethrow_exception`/`rethrow_nested`/`throw_with_nested` 非 `noexcept`；`exception_ptr` 成员、`current_exception`、`nested_exception` 成员 `noexcept`（`bits/nested_exception.h:61-79`）；成员 `swap` noexcept（`bits/exception_ptr.h:128`）、自由 `swap` 非 noexcept（`:162-163`） | 12 处 noreturn 声明均无 `CXX14_DETAIL_NOEXCEPT`；`exception_ptr` 成员/`current_exception`/`nested_exception` 成员均 `CXX14_DETAIL_NOEXCEPT`；自由 `swap` 非 noexcept | **A**：负向 #21 锁定 `rethrow_exception` 非 `noexcept`；自由 `swap` 非 noexcept 与 GCC 6.4/宿主一致（B-2 登记，不改） |
| `[[deprecated]]` | C++14 标准属性（GCC 6.4 无对应公开弃用 API；`copy_exception` 废弃且 C++14 起不提供，本库 1.0.x 已不提供） | error 公开 API 0 消费点；仅 `system_error.hpp:547` 注释提及 MSVC `strerror` 的 deprecated | **C-1**：不新增无消费点宏/API；既有负向 `neg_exception_copy_exception.cpp` 锁不提供 |
| `[[carries_dependency]]` | C++14 标准属性（GCC 6.4 实现为 `[[carries_dependency]]`，用于 `memory_order_consume` 依赖链） | error 公开/实现头 0 命中；无原子/consume 依赖链转发 | **C-2**：不新增无消费点宏/API |
| `alignas`/`alignof` 公开类型 | 标准强制自然对齐；GCC 6.4 `exception_ptr` 8/8、`nested_exception` 8/16、`error_code` 8/16、`error_condition` 8/16、`error_category` 8/8、`system_error` 8/32（x86_64） | 与宿主 `std` 逐项相等（§3.2）；error 头无 `alignas`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF*`/`aligned_storage`/`max_align_t`/`operator new` 声明 | **A**：自然对齐一致；无 over-aligned 内部存储 |
| over-aligned 异常对象 | Itanium ABI `__cxa_allocate_exception` 仅保证 16 字节（`max_align_t`）对齐；GCC 6.4 不保证 `alignof(T) > 16` 的异常对象对齐；Clang 22 以 `-Wunderaligned-exception-object` 告警 | `make_exception_ptr`/`__throw_with_nested_impl` 的 3 处 `throw` 站点（`exception.hpp:450/518/525`）位于库头；R23/R5+ 窗口内 Clang 告警抑制 | **B-4**：不承诺 >16 异常对象对齐；库头 0 告警，用户直 throw 用户侧告警 |
| `thread_local` | C++14 `thread_local` 关键字（C++98 无）；error 公开 API 无 TLS 载体 | `thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 在 error 头 grep **0**；无公开 TLS API | **B-5 / C-3**：不新增公开 TLS API；用户 C++14 `thread_local` 承载 error 对象每线程独立；抽象 `error_category` 不可 TLS 定义（负向 #23） |
| `-fno-exceptions` 降级 | 非标准开关，`docs/cxx14兼容说明.md:50` 承诺；BUG-ERROR-007 已修 | `CXX14_COMPILER_HAS_EXCEPTIONS` 守卫 `throw`；`__throw_*` 守卫退化为 `CXX14_BUILTIN_ABORT()` | **B-6**：C++98/14 两编译器实测不回退（§3.6） |

## 3. 审计方法与原始证据

> 目录 `/tmp/cxx14-118b-worker6/error/`：`probe/` 探针源码与二进制、`final/evidence.log` 汇总日志、`gtest/` 独立 gtest 静态库、`cmake_error/` 独立 CMake/Ninja 构建。以下命令均在仓库根 `cxx14-111-base` 执行。

### 3.1 标准属性：12 处 `CXX14_NORETURN` 声明与有效性探针

```text
$ grep -n 'CXX14_NORETURN' include/cxx14/error/*.hpp include/cxx14/detail/error/*.hpp
exception.hpp:144:  CXX14_NORETURN void rethrow_exception(exception_ptr);
exception.hpp:478:  CXX14_NORETURN void rethrow_nested() const { ... }
exception.hpp:531:  CXX14_NORETURN inline void throw_with_nested(...)
system_error.hpp:657:  CXX14_NORETURN inline void __throw_system_error(int __ev)
throw_helpers.hpp:45/49/53/57/61/65/69/75: 8 个 CXX14_NORETURN inline void __throw_*
  （length_error/out_of_range/logic_error/invalid_argument/overflow_error/runtime_error/bad_alloc/out_of_range_fmt）
```

- `probe/noreturn.cpp` 用 **12 个非 void 函数**各直调一处 noreturn API（`rethrow_exception`、`throw_with_nested`、`rethrow_nested`、`__throw_runtime_error`、`__throw_system_error`、`__throw_logic_error`、`__throw_invalid_argument`、`__throw_out_of_range`、`detail::error::__throw_length_error`、`__throw_out_of_range_fmt`、`__throw_overflow_error`、`__throw_bad_alloc`），在 `-Wall -Wextra -Werror -pedantic-errors` 下若属性未生效会触发 `-Wreturn-type`；实测：
  - C++14 严格档：g++ `compile rc=0`、clang++ `compile rc=0`（无任何告警/错误）；
  - C++98 严格档：g++ `compile rc=0`、clang++ `compile rc=0`（旧档 `__attribute__((noreturn))` 拼写有效不破）。
- `[[deprecated]]`/`[[carries_dependency]]` grep：error 头 `deprecated` 仅 1 处注释（`system_error.hpp:547`，描述 MSVC CRT 的 `::std::strerror`），无属性声明；`carries_dependency` 0 命中；无新增宏。

### 3.2 对齐：公开类型对齐/大小对拍（C++14 严格档，两编译器）

```text
$ for c in g++ clang++; do $c -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude probe/align_probe.cpp -o align_$c && ./align_$c; done
exception_ptr     cxx14 align= 8 size=  8 | std align= 8 size=  8
nested_exception  cxx14 align= 8 size= 16 | std align= 8 size= 16
error_code        cxx14 align= 8 size= 16 | std align= 8 size= 16
error_condition   cxx14 align= 8 size= 16 | std align= 8 size= 16
error_category    cxx14 align= 8 size=  8 | std align= 8 size=  8
system_error      cxx14 align= 8 size= 32 | std align= 8 size= 32
errc align=1 size=1
```

- g++ 与 clang++ **输出逐字节一致**，公开类对齐/大小与宿主 `std` 相等。
- i386 `-m32` 探针（两编译器均编译运行 rc=0）：`exception_ptr` 4/4、`nested_exception` 4/8、`error_code` 4/8、`error_condition` 4/8、`error_category` 4/4、`system_error` 4/16，`cxx14` 与宿主 `std` 逐项一致；`errc` 1/1（`-m32`/`-m64` 均为 struct 模拟）。
- `errc` struct（1/1）vs `std::errc` enum class（4/4）是 1.0.5 起的既有 C++98 模拟 B 边界（契约 §12 #17），非对齐缺陷；`error_code`/`error_condition` 的 `_M_cat` 指针决定自然对齐为 8（x86_64）/4（i386）。
- error 头内 `alignas`/`CXX14_ALIGNAS`/`alignof`/`CXX14_ALIGNOF*`/`aligned_storage`/`max_align_t`/`aligned_alloc`/`operator new` 仅出现在 `exception.hpp:404-415` 的 R23 注释，无任何声明；无 over-aligned 内部存储。

### 3.3 over-aligned 异常对象与 `-Wunderaligned-exception-object` 边界

```text
$ clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wunderaligned-exception-object -Iinclude probe/over_sites.cpp -o over_sites_clang && ./over_sites_clang
make=1
clang rc=0                       # 库头 3 处 throw（make_exception_ptr/throw_with_nested 的 3 分支）0 告警
$ g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude probe/over_sites.cpp -o over_sites_gcc && ./over_sites_gcc
make=1                           # 仅 ABI note（exception.hpp:446 “the ABI for passing parameters with 64-byte alignment has changed in GCC 4.6”），非 error，rc=0
$ clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wunderaligned-exception-object -Iinclude probe/user_direct_over.cpp
probe/user_direct_over.cpp:4:30: error: underaligned exception object thrown [-Werror,-Wunderaligned-exception-object]
  ... required alignment of type 'Over64' (64 bytes) is larger than the supported alignment of C++ exception objects on this target (16 bytes)
user_direct rc=1                 # 用户自己 `throw Over64()` 仍在用户侧告警（预期边界，本库不接管）
```

- 探针覆盖 `alignas(64) Over64`、`alignas(64) Final64 : cxx14::nested_exception`、`alignas(64) Nested64 : cxx14::nested_exception` 经 `make_exception_ptr`/`throw_with_nested`（final 原样抛 与 非 final 包装路径）后 `rethrow_exception` 重抛；运行 `make=1`、rc=0（仅证明不崩/可重抛；**不**断言异常对象地址对齐 >16）。
- 该边界由 R23 告警窗口（`exception.hpp:401-437`/`:554-562`，外层 `CXX14_COMPILER_KNOWN` + `__has_warning("-Wunderaligned-exception-object")`，R5+ 修复）定点关闭；修复前 clang 在库头 `exception.hpp:417/485/492` 报 3 条 `-Werror`，修复后 0 条（两编译器）。GCC 无该告警选项；旧 Clang 无 `__has_warning` 匹配时不展开 pragma。
- 依据：x86-64 Itanium `__cxa_allocate_exception` 仅保证 `max_align_t`(16) 对齐；GCC 6.4 同。B-4 登记，不伪造 >16 对齐保证。

### 3.4 负向 3 条（C++14 标准模式；手工编译与 runner 双证）

```text
#22 error_code 对齐不弱化（g++ / clang++）：static_assert(alignof(cxx14::error_code) < alignof(void*)) 必失败
neg_error_code_alignment_not_weakened.cpp:20:42: error: static assertion failed: error_code natural alignment must be at least pointer alignment   (g++)
neg_error_code_alignment_not_weakened.cpp:20:15: error: static assertion failed due to requirement 'alignof(cxx14::error_code) < alignof(void *)': ... (clang++)
#21 rethrow_exception 非 noexcept（两编译器）：static_assert(noexcept(cxx14::rethrow_exception(cxx14::exception_ptr()))) 必失败
neg_error_noreturn_not_noexcept.cpp:22:15: error: static assertion failed: rethrow_exception must remain [[noreturn]] without noexcept (GCC 6.4 bits/exception_ptr.h:67) (g++)
neg_error_noreturn_not_noexcept.cpp:22:15: error: static assertion failed due to requirement 'noexcept(cxx14::rethrow_exception(cxx14::__exception_ptr::exception_ptr()))': ... (clang++)
#23 抽象 error_category 不可 thread_local 定义（两编译器）
neg_error_thread_local_abstract_category.cpp:25:38: error: cannot declare variable 'category' to be of abstract type 'cxx14::error_category' (g++)
neg_error_thread_local_abstract_category.cpp:25:38: error: variable type 'cxx14::error_category' is an abstract class (clang++)
```

- 三条均 `NEG-STD: c++14`、恰一条 `NEG-EXPECT`（措辞无关，只描述语言语义）、`NEG-LINE` 位于出错语句行；`python3 tools/run_negative_tests.py --repo . --module error --cxx g++` 与 `--cxx clang++` 均实测 **23 项 PASS / FAIL 0**（含这 3 条）。

### 3.5 TLS：公开面审计与每线程探针

```text
$ grep -rn 'thread_local\|__thread\|pthread_key\|FlsAlloc' include/cxx14/error include/cxx14/detail/error
（无输出：0 命中 —— error 无公开 TLS API、无内部 TLS 载体）
$ g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude probe/tls_probe.cpp -o tls && ./tls
worker: value=22 hits=5
main: value=1 hits=0 null=0       # 两编译器输出一致
```

- 探针：主线程置 `thread_local error_code = operation_not_permitted(1)`，子线程置 `invalid_argument(22)` + `thread_local int hits=5`；主线程读回 `value=1 hits=0`，`thread_local exception_ptr` 默认空；证明 C++14 用户态 `thread_local` 承载 error 对象每线程独立。新 TU 第 5 个 TEST 以 4 线程（`tls_worker_seed`）验证 `thread_local error_code`/`exception_ptr`/计数器每线程独立、`current_exception()` 每线程独立。
- 抽象性：`error_category` 有纯虚 `name()`/`message()`（GCC 6.4 `<system_error>` 同），`thread_local` 不能改变抽象性（负向 #23）；不新增公开 TLS API、不伪造可实例化载体。
- C++98 无 `thread_local` 关键字：负向以 `NEG-STD: c++14` 限定；B-5 登记。内部 TLS 载体（`pthread_key_t`/`FlsAlloc`）位于 platform/concurrency 写域，非 error 模块，记入 §8。

### 3.6 `-fno-exceptions` 降级回归（C++98 / C++14）

```text
$ for c in g++ clang++; do for std in c++98 c++14; do $c -std=$std -fno-exceptions -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude probe/noexc.cpp -o noexc && ./noexc; done; done
noexc ok: No such file or directory | ctx: No such file or directory     # 4/4 组合 rc=0，0 告警
$ 加 -DCHECK_NO_THROW_HELPER 编译运行（调用 cxx14::__throw_runtime_error("forced")）
g++ rc=134 ; clang++ rc=134      # SIGABRT 退化（两编译器、C++14 档；C++98 同）
$ printf '#include <cxx14/error/error.hpp>\nint main(){ cxx14::exception_ptr p; return 0; }\n' | -fsyntax-only -fno-exceptions
g++: error: 'exception_ptr' is not a member of 'cxx14'        (c++98/c++14 同)
clang++: error: no type named 'exception_ptr' in namespace 'cxx14'  (c++98/c++14 同)
```

- 结论：既有契约 §8 承诺（`<cxx14/error/error.hpp>` 可编译、`error_code`/`error_condition`/`system_error` 运行可用、`__throw_*` 退化 `abort()`、`exception_ptr`/`nested_exception` 族不提供）在 C++14 档与 clang++ 上同样成立，不回退；C++14 档 `CXX14_NORETURN` 仍映 `[[noreturn]]` 不影响降级编译（B-6 登记）。

### 3.7 既有回归（1.1.5/1.1.6/1.1.7 不回退）

- cxx14 error 4 TU：`error_cxx14_attr_align_tls_test`（新，5 TEST）、`error_cxx14_constexpr_return_test`（4）、`error_cxx14_override_final_test`（9）、`error_exception_spec_cxx14_test`（5）→ **23/23 PASS**（g++/clang++ 严格档各一遍）。
- unit error 12 TU（C++98 严格档）：`const_api_test`、`error_category_test`、`error_code_condition_test`、`error_exception_ptr_test`、`error_nested_test`、`error_polymorphism_test`、`error_smoke_test`、`error_std_exception_hierarchy_test`、`error_system_error_test`、`explicit_safe_bool_test`、`special_members_test`、`value_category_test` → **106/106 PASS**（g++/clang++ 各一遍）。
- 1.1.7 的 `final` 类型 `throw_with_nested` 原样抛 / `override` 10 处 / 虚析构多态删除 / `what()` 覆写在两编译器回归通过（见上 cxx14 override_final 9/9 与 unit 106/106）。

## 4. P0 判定与修复

- **P0 = 0 项**，`include/cxx14/error/**` 与 `include/cxx14/detail/error/**` 本轮 0 改动。
- 判定依据：
  1. `[[noreturn]]`：12 处声明在 C++14 严格档经 T0 展开有效（12 个非 void 探针 0 告警）、旧档扩展拼写有效；无“属性静默失效”。
  2. `noexcept` 交互：未因 `[[noreturn]]` 误加/误删 `noexcept`；`rethrow_exception` 等保持非 `noexcept`（负向 #21），`exception_ptr` 成员/`current_exception`/`nested_exception` 成员保持 `noexcept`。
  3. 对齐：公开类自然对齐 == 宿主 std（x86_64 与 `-m32` 逐项一致），`error_code` 自然对齐 8/4 未被弱化（负向 #22）；无 over-aligned 内部存储。
  4. TLS：error 无公开/内部 TLS 载体；不新增公开 TLS API；`thread_local` 用户组合每线程独立；抽象 `error_category` 不可 TLS 定义（负向 #23）。
  5. over-aligned 异常对象：属 Itanium ABI 实现定义边界（GCC 6.4 同），非本模块可修 P0；库头告警窗口 R5+ 修复后 0 告警。
- **非 P0 的工作区既有改动（非本任务）**：lead 全局 SPDX/许可措辞修复（123 文件，注释）；w118b-3/lead 的 `exception.hpp` R23 告警窗口 R5+ 修复（`CXX14_COMPILER_KNOWN`+`__has_warning`，替换违反 platform_guard R5 的 `CXX14_COMPILER_CLANG`）；均由对应 owner 落盘，本任务只读/复核。

## 5. P1 / B 类边界与 C 类（登记，不改）

| 编号 | 类别 | 内容 | 依据/证据 | 处置 |
|---|---|---|---|---|
| B-1 | 标准属性 | `CXX14_NORETURN` 经 T0 `attributes.hpp` 映射：C++14 档 `[[noreturn]]`；C++98/11 档 GNU `__attribute__((__noreturn__))` / MSVC `__declspec(noreturn)`（GCC 6.4 同语义）；error 模块不自带属性宏 | `attributes.hpp` `CXX14_NORETURN` 映射；`noreturn.cpp` C++14/C++98 两编译器 rc=0 | 登记；经 T0 统一，不私改 |
| B-2 | `noexcept` 交互 | 自由 `swap(exception_ptr&, exception_ptr&)` 非 `noexcept`（成员 `swap` 为 `noexcept`）；与 GCC 6.4 `bits/exception_ptr.h:128/162-163`、宿主 libstdc++ 15 `bits/exception_ptr.h:150/229-230` 一致；`-fno-exceptions` 下无标准异常语义 | `noexcept` 静态对拍探针（~70 断言仅此一项“失败”= 与 GCC 6.4/宿主一致，非缺陷）；负向 #21 锁 `rethrow_exception` 非 noexcept | 登记，不改 |
| B-3 | 对齐 | `cxx14::errc` 为 struct 模拟（align 1/size 1）而 `std::errc` 为 enum class（4/4），1.0.5 起既有 C++98 模拟 B 边界；`error_code`/`error_condition` 自然对齐由指针成员决定（8/4）与宿主一致 | `align_probe`（x86_64/-m32）逐项对拍输出；契约 §12 #17 | 登记，不改 |
| B-4 | 对齐（over-aligned） | Itanium ABI 异常对象仅 16 字节对齐；`alignof(T) > 16` 的 `make_exception_ptr`/`throw_with_nested` 不保证地址对齐（GCC 6.4 同）；Clang 22 库头经 R23/R5+ 窗口 0 告警，用户直 throw 用户侧告警；GCC 仅 ABI note | `over_sites.cpp` clang `-Werror` rc=0 / g++ rc=0（note）；`user_direct_over.cpp` clang `-Werror` rc=1；§3.3 | 登记；不承诺 >16 对齐、不伪造保证 |
| B-5 | TLS | error 无公开 TLS API、无内部 TLS 载体；C++98 无 `thread_local`；C++14 用户 `thread_local` 承载 error 对象为语言能力（非库 API）；库内部 TLS 载体（`pthread_key_t`/`FlsAlloc`）属 platform/concurrency 写域 | grep 0；`tls_probe` 两编译器输出一致；负向 #23 | 登记；不新增公开 TLS API |
| B-6 | `-fno-exceptions` | 非标准开关降级：C++98/14 × g++/clang++ 可编译运行、`__throw_*` 退化 `abort()`（SIGABRT rc=134）、`exception_ptr` 族不提供；`[[noreturn]]` 映射不影响降级 | §3.6 探针输出；契约 §8 | 登记，不改 |
| C-1 | 不提供 | `[[deprecated]]` 无公开消费点、无废弃 API，不新增无消费点宏 | grep：仅 `system_error.hpp:547` 注释；`copy_exception` 负向锁不提供 | 不新增 |
| C-2 | 不提供 | `[[carries_dependency]]` 无公开消费点、无原子/consume 依赖链转发，不新增无消费点宏 | grep 0 命中 | 不新增 |
| C-3 | 不提供 | 公开 TLS API 不提供（error 无 TLS 公开面） | grep 0；task-194 约束 | 不新增/不伪造 |
| C-4 | 不提供 | aligned `operator new` / over-aligned 分配设施不提供（C++14 无 aligned new；error 不提供 allocator/自定义 new） | C++14 标准与 GCC 6.4 无 aligned new；error 无 `operator new` 声明 | 不新增/不伪造 |

- **P1 = 0**：无“C++98 可近似但本轮未做”的 error 模块项。
- **B/C 总数**：B 6 + C 4 = 10 项，其中 B-1/B-2/B-6 为跨编译器/语言档/开关边界，B-3 为既有 C++98 `errc` 模拟边界，B-4 为 ABI/环境边界，B-5 为 TLS 归属边界；均不伪装成 A、不新增可选设施。

## 6. P2 与测试补充

### 6.1 新增 `tests/cxx14/error/error_cxx14_attr_align_tls_test.cpp`

- 640 行 / 5 TEST / 19 `static_assert` / 79 gtest 断言 / 5 `// CONTRACT:` 标记；只 include `<cxx14/error/error.hpp>`、`<gtest/gtest.h>` 与标准头；**无** `CXX14_DETAIL_*`/`cxx14::detail::`/内部宏/平台宏/条件编译/`main`（`gtest_main` 提供）；`// CONTRACT: error:` 标记指向 §1 契约行。
- 5 个 TEST（suite `ErrorCxx14AttrAlignTls`）：
  1. `NoreturnPublicDeclarationsDoNotReturnAndThrowExpectedDynamicTypes`：12 个非 void 探针函数直调 12 处 noreturn API 且 `EXPECT_THROW` 校验动态类型（`rethrow_exception` → `std::runtime_error`/`std::exception`，`rethrow_nested` → 派生异常，`throw_with_nested` 类/非类类型，`__throw_system_error(2)` → `cxx14::system_error` 且 `code().value()==2`，5 个 `using` 导出的 `__throw_*` 校验标准异常层级）。
  2. `NaturalAndOverAlignedErrorObjectsRespectAlignment`：`static_assert` 锁自然对齐/大小/`error_code`/`error_condition`/`exception_ptr`/`nested_exception`/`error_category` 与 `std::max_align_t`；`aligned_storage<...,alignof(...)>` 载体、`operator new` 堆对象、`alignas(64)` 用户 `error_category` 派生类、`alignas(32)` over-aligned error 对象经 `make_exception_ptr` 运行期重抛、`throw_with_nested` 模板实例化哨兵；不伪造 >16 异常对象对齐。
  3. `PublicSurfaceCompilesCleanAndPreservesExceptionSemantics`：公开面编译/运行（`current_exception` 空/非空、`make_exception_ptr` 动态类型、`nested_exception` 默认/拷贝/赋值、`rethrow_nested`、`throw_with_nested`+`rethrow_if_nested`、非类 `int` 原样抛、已派生 `nested_exception` 原样抛）。
  4. `ThrowHelpersThrowExpectedStandardExceptionPayloads`：5 个 `using` 导出 helper（`__throw_record` 类）动态类型检查，异常安全（try/catch 全部捕获，不 terminate）。
  5. `ThreadLocalErrorObjectsAndExceptionPtrArePerThread`：4 线程 `thread_local error_code`/`exception_ptr`/计数器每线程独立；`current_exception()` 每线程独立；主线程值不被子线程污染。
- 两编译器严格档编/跑：**5/5 PASS，0 告警**。

### 6.2 新增负向 3 条（`tests/negative/error/`，均 `NEG-STD: c++14`）

| # | 文件 | 契约点 | `NEG-EXPECT`（措辞无关） | 实测（两编译器） |
|---|---|---|---|---|
| 21 | `neg_error_noreturn_not_noexcept.cpp` | `rethrow_exception` 为 `[[noreturn]]` 但**非** `noexcept`（GCC 6.4 `bits/exception_ptr.h:67`） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 均按预期 static assertion 失败（§3.4） |
| 22 | `neg_error_code_alignment_not_weakened.cpp` | `error_code` 自然对齐不得弱于指针对齐（GCC 6.4 `<system_error>` 成员 `const error_category*` + `int`） | 同上 | 均按预期 static assertion 失败（§3.4） |
| 23 | `neg_error_thread_local_abstract_category.cpp` | 抽象 `error_category` 不可 `thread_local` 定义（GCC 6.4 `<system_error>` 纯虚 `name`/`message`） | `abstract type\|abstract class\|cannot declare variable` | 均按预期抽象类型错误（§3.4） |

- 三条只 include 公开聚合头 `<cxx14/error/error.hpp>`；文件头 SPDX 用 lead 修复后措辞（`未改造自 GCC 源码` + `GCC Runtime Library Exception`），不绑定编译器/驱动文案；`run_negative_tests.py` 均 PASS。

### 6.3 既有测试回归（未改动）

- `tests/cxx14/error/` 原有 3 TU / 18 TEST + `tests/unit/error/` 12 TU / 106 TEST，在 lead SPDX 修复后两编译器严格档全绿（§3.7）；未改动任何既有测试断言。
- `tests/negative/error/` 原 20 条 + 新增 3 条 = 23 条，两编译器 runner 全 PASS（§7）。

### 6.4 契约同步 `docs/test-contract/error.md`

- §0 公开头行数：`exception.hpp` 589 → **630** 行（R23/R5+ 窗口后）；公开头合计 1310 → **1351** 行。
- §0 测试目录/完成状态：`tests/cxx14/error/` 3 TU/18 TEST → **4 TU/23 TEST**；负向 20 → **23 条**；补 1.1.8 §16 记录。
- §3 标题与清单：20 条 → **23 条**，新增 #21–#23；运行结果补 1.1.8 `23/23 PASS`（两编译器）。
- §6 完成核对：负向 23 条（含 7 条 `NEG-STD: c++14`）、`ctest -L cxx14_module_error` 独立构建 17/17 绿。
- §7 新增「1.1.8 标准属性 / 对齐 / TLS 边界（task-194，登记 B/C，不改实现）」5 条。
- 新增 §16「1.1.8 标准属性 / 对齐 / TLS 审查（worker-w118b-6，task-194）」；契约 53 行（A 39 / B 6 / C 4 / D 4）结构不变，`check_contract_refs.py` 5/5 PASS。

## 7. 验证命令与结果（真实执行）

> 均在仓库根 `cxx14-111-base` 执行；独立目录 `/tmp/cxx14-118b-worker6/error/`；未修改共享 `build-*`，未触发三机/六机。

1. **新 TU 严格档（g++ 15.2.0 / clang++ 22.1.2）**
   ```
   g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread \
       -Iinclude -Itests -Ithird_party/googletest/include \
       tests/cxx14/error/error_cxx14_attr_align_tls_test.cpp \
       /tmp/cxx14-118b-worker6/error/gtest/libtgtest.a ... -o attr_align_tls && ./attr_align_tls
   ```
   结果：g++ **5/5 PASS**、clang++ **5/5 PASS**，0 告警，rc=0（`[  PASSED  ] 5 tests.`）。
2. **cxx14 error 全量（4 TU）**
   ```
   for f in tests/cxx14/error/*.cpp; do $cxx -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests \
       -Ithird_party/googletest/include "$f" $GT -o bin && ./bin --gtest_brief=1; done
   ```
   结果：g++ 4/4 TU rc=0、clang++ 4/4 TU rc=0；TEST 总数 **23/23 PASS**（5+4+9+5）。
3. **unit error 全量（12 TU，C++98 严格档）**：`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -Ithird_party/googletest/include`；结果：g++ 12/12 TU rc=0、clang++ 12/12 TU rc=0；**106/106 PASS**。
4. **负向（两编译器）**
   ```
   python3 tools/run_negative_tests.py --repo . --module error --cxx g++
   python3 tools/run_negative_tests.py --repo . --module error --cxx clang++
   ```
   结果：g++ **23 项 PASS / FAIL 0**；clang++ **23 项 PASS / FAIL 0**；rc=0（含 `neg_error_noreturn_not_noexcept.cpp`、`neg_error_code_alignment_not_weakened.cpp`、`neg_error_thread_local_abstract_category.cpp`）。
5. **契约对账**：`python3 tools/check_contract_refs.py --repo . --module error` → 5 项全 PASS、FAIL 0（契约文件可解析、A/B 行全覆盖、契约标记指向真实 A/B 行、标记所在文件含 TEST()、标记格式合法），rc=0。
6. **纯净度门禁**：`python3 tools/test_purity.py --repo . --module error --gate` → 16 项全 PASS（R1–R16 违规计数全 0），rc=0。
7. **平台/许可门禁**：`python3 tools/platform_guard.py --repo .` → 10 项 PASS / FAIL 0；`python3 tools/check_license_headers.py --repo .` → total=1079 derived=68 self=1011 bad=0。
8. **独立 CMake / Ninja 构建 + ctest（本机）**
   ```
   cmake -S . -B /tmp/cxx14-118b-worker6/cmake_error -G Ninja -DCMAKE_BUILD_TYPE=Release \
         -DBUILD_TESTING=ON -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON \
         -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_COVERAGE=OFF
   ninja -C /tmp/cxx14-118b-worker6/cmake_error -j$(nproc) <17 error 目标>
   ctest --test-dir /tmp/cxx14-118b-worker6/cmake_error -L cxx14_module_error --output-on-failure
   ```
   结果：配置 rc=0；构建 rc=0（40 步）；**100% tests passed, 0 tests failed out of 17**（unit error 12 + regression 1 + cxx14 error 4，含 `cxx14_test_cxx14_error_error_cxx14_attr_align_tls_test` #374）。
9. **探针与冒烟**：`noreturn.cpp`（C++14/C++98 两编译器严格档 rc=0）、`align_probe`（x86_64/-m32 两编译器，与 std 逐项相等）、`tls_probe`（两编译器）、`over_sites.cpp`（clang `-Werror` rc=0 / g++ rc=0 note）、`user_direct_over.cpp`（clang `-Werror` rc=1，预期边界）、`noexc.cpp`（C++98/14 × 两编译器 rc=0；`CHECK_NO_THROW_HELPER` rc=134；`exception_ptr` 语法探针 4/4 失败预期）。
10. **仓库卫生**：`git diff --check`（error 写域文件）无输出；`git status --short` 中本任务新增 4 个测试文件 + 1 个报告 + 契约 M；库头与本任务写域未改（`exception.hpp` M 为 w118b-3/lead R5+ 修复；30 个 M 均为 lead 全局 SPDX 注释修复）。

## 8. 跨模块登记、风险与遗留

| 项 | 内容 | 归属/建议 |
|---|---|---|
| R23/R5+ 告警窗口 | `include/cxx14/error/exception.hpp` 的 `#pragma clang diagnostic ignored "-Wunderaligned-exception-object"` 由 w118b-3/lead 落盘（外层 `CXX14_COMPILER_KNOWN`+`__has_warning`，替换 `CXX14_COMPILER_CLANG` 身份宏）；本任务复核 `platform_guard.py` 10/10 PASS、clang `-Werror` 0 告警、`user_direct_over` 仍告警 | 已闭环；不再改动 |
| over-aligned 异常对象 ABI 上限 | `make_exception_ptr`/`throw_with_nested` 对 `alignof(T)>16` 不保证异常对象地址对齐（GCC 6.4 同）；`-Wunderaligned-exception-object` 仅 Clang 22 有；用户直 throw 归用户 | B-4 已登记；若上游将来要求 >16 异常对象对齐，需 ABI/编译器支持，不在 1.1.8 |
| 内部 TLS 载体 | `os/posix/gthread.hpp:61`（`pthread_key_t`）、`os/win32/gthread.hpp`（`FlsAlloc`）等属 concurrency/platform 1.1.8 审查；error 无 TLS 载体 | 跨模块；不属 error |
| `[[noreturn]]` 映射 | `attributes.hpp` 由 lead/T0 维护；C++14 档 `[[noreturn]]`、C++98/11 扩展拼写；MSVC `__declspec(noreturn)` 未实机 | 经 T0 统一；Windows 未实机（§9） |
| `-fno-exceptions` | 非标准开关；`CXX14_COMPILER_HAS_EXCEPTIONS` 降级路径既有承诺已实测不回退；无 ctest 用例（按测试纯度 R 禁止条件编译/标准宏） | 保持手工探针证据（契约 §8） |
| 测试文件权限 | 新增测试/负向/契约/报告均 644 与仓库一致 | 已处理 |
| 工作区并发改动 | lead SPDX 全局修复（123 文件）+ 其它 worker 改动并存；本任务只改 error 写域内文件，未覆盖他人改动；`git status` 中无关模块 M 未触碰 | 已确认 |

**遗留问题**：无未决 P0/P1；B-4（over-aligned 异常对象 ABI 上限）、B-2（自由 `swap` 非 noexcept）、B-3（`errc` struct 模拟）为已登记边界；Windows/MSVC 未实机；1.1.8 全仓 20 模块收口、版本 bump/发布不在本任务。

## 9. 未执行声明与结论

- **未执行**：三机/六机验收与 Windows/MSVC 实机；GCC 6.4 实机运行（仅源码/宏对照）；全仓 `ctest`（只跑 error 相关 17 目标）；`coverage_report.py`（1.1.8 无库改动、不改覆盖口径）；ASan/UBSan/valgrind 复跑（无库改动）；`build-*` 共享构建目录；`git commit`/切分支/push/checkout/restore/stash/clean（全程未执行）；i386 仅做 `-m32` 对齐探针（未跑 `-m32` 全套 unit/负向）。
- **本机真实执行**：严格档编译运行（g++/clang++，cxx14 4 TU + unit 12 TU + 新 TU）、负向 runner（两编译器 23/23）、契约对账、纯净度门禁、platform/license 门禁、独立 CMake/Ninja 构建 + ctest error 子集（17/17）、12 处 noreturn/对齐/TLS/over-aligned/`-fno-exceptions` 探针、`-m32` 对齐探针、`git diff --check`。
- **结论**：error 模块 1.1.8 **P0 = 0、P1 = 0、P2 = 4、B 类 6 项、C 类 4 项**；`include/cxx14/error/**` 与 `include/cxx14/detail/error/**` 本轮 0 改动；1.1.5/1.1.6/1.1.7 结论保持；新增测试/负向/契约/报告已落盘并通过全部门禁与两编译器严格档。建议 lead 收口：接受本报告，并在全仓 1.1.8 收口时更新 `docs/test-contract/cxx14.md`/总表与 `docs/验证/1.1.8/README.md`（不在本任务写域）。

---

生成时间：2026-12-22；工作区：`/home/wpx/桌面/tmp/cxx14-111-base`（`ver118/integration` @ `069fe61a`）；独立验证目录：`/tmp/cxx14-118b-worker6/error`。
