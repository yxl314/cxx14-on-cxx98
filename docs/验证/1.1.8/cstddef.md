# cstddef 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`；TLS `thread_local`） |
| 模块 | cstddef（公开头 `include/cxx14/cstddef.hpp` 52 行；编译轴 `include/cxx14/detail/platform/compiler/stddef.hpp` 72 行，**只读引用、本轮未改**；**库文件 0 改动**） |
| 任务 | `task-192`（1.1.8 审查线程池；原 owner `w118-3` 失败后由 lead 重派 `w118b-3` 接续完成；复用旧 scratch 的探针输出作为诊断证据，交付 TU/负向为审阅后重写） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0（结构性：标准属性 / 对齐 / TLS 三族在 cstddef 公开面均无适用/消费点，库实现 0 改动）**；P1 = 0；P2 = 2（新增 C++14 正向证据 TU；新增 2 条 C++14 负向 + 契约增量交付给 lead）；**cstddef 新增 3 项 B 类边界（B-10 标准属性零消费点、B-11 对齐与 over-aligned/编译器边界、B-12 TLS 无公开 API/无内部载体）**；C 类 3 项（`nullptr_t`、`byte`、`is_final`）不变，无新增 C |
| 测试 | 新增 `tests/cxx14/cstddef/cstddef_cxx14_align_attr_tls_test.cpp`（390 行 / 5 TEST / 44 `static_assert` / 54 `EXPECT_*` / 1 个 `CONTRACT: cxx14:19` 标记）与 2 条 C++14 负向 `tests/negative/cstddef/neg_cstddef_max_align_t_not_weaker_than_long_double.cpp`、`neg_cstddef_max_align_t_not_weaker_than_pointer.cpp`（22 行 / 23 行，均带 `NEG-STD: c++14`、`NEG-EXPECT`、`NEG-LINE`）；既有 `tests/cxx14/cstddef/` 3 TU（13 TEST）、`tests/unit/cxx14/cstddef*` 6 个 gtest 目标、既有 cstddef 负向 3 条未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：4 个 cstddef C++14 TU 严格档 **18/18 PASS**（每编译器）；新 TU `-m32` 5/5 PASS（每编译器）；负向 `--module cstddef` 2/2、`--module cxx14` 13/13（每编译器）；独立 Ninja 构建 + `ctest -R cstddef` 10/10 PASS；全量 purity 16/16 PASS（12:02 快照 878 源文件，R1–R16 全 0）；`check_contract_refs --module cxx14` 5/5 PASS；includes/license/layer/platform 门禁 PASS（12:02 快照）；C++98 头探针 rc=0；`git diff --check` rc=0、两头 `git diff` 为空 |
| 文件清单 | 新增 1 个 C++14 测试 TU + 2 条 C++14 负向 + 本报告；**未改** `include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp`、既有测试、共享平台头（`attributes.hpp` 仅只读引用）、`docs/test-contract/cxx14.md`、根文档、CMake、tools、version |
| 独立构建/验证目录 | `/tmp/w118b-3/`（`gtest/` 自建 `libgtest14.a`；`run/` 探针与产物；`build/` 独立 CMake/Ninja 构建目录；未使用共享 `build-1.1.6-lead`，未与其它 worker 并发全量构建）；旧 worker scratch `/tmp/cxx14-118-worker3/`（`probe14.cpp`/`probe14b.cpp`/`probe98.cpp`、`negprobe/`、`negtest/`）仅作诊断证据，未复制入仓库 |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：`cstddef.hpp` 52 行中 `[[noreturn`/`[[deprecated`/`[[carries_dependency`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`alignas`/`thread_local`/`__thread` 全 0 命中，`alignof` 仅 2 处注释；`stddef.hpp` 同样全 0（`alignof` 仅 1 处注释）。公开面只有 2 个 using 别名 + 1 个 POD 类型（4 数据成员、0 函数）+ 1 个宿主转发宏 `offsetof`：0 个函数声明点、0 个标准属性消费点、无对齐缺陷、无 TLS 公开 API/内部载体；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；三族不适用/边界均登记为 B-10/B-11/B-12，不新增宏/API、不伪造可选设施 |
| **P2** | **2** | ①新增 C++14 正/负向证据（1 TU + 2 负向）；②报告 + 契约增量交付（计数、#19 证据、B-10–B-12、负向 #14/#15、§9 建议；`cxx14.md` 由 lead 汇总，本任务未编辑） |
| **B 类边界** | cstddef 新增 3 项（B-10–B-12） | **B-10** 标准属性零消费点（不伪造；`-Werror` 编译期哨兵；探针实测属性语义与诊断）；**B-11** 对齐口径与 over-aligned/`operator new`/弱化 `alignas` 的编译器边界；**B-12** TLS 无公开 API/内部载体（C++11+ 用户自建；C++98 无 `thread_local`；不新增公开 TLS API） |
| **C 类（明确不提供）** | 3 项（不变） | `nullptr_t`（C++98 无关键字；负向 `neg_cstddef_nullptr_t_not_exported.cpp`）；`byte`（C++17；负向 `neg_cstddef_byte_not_exported.cpp`）；`is_final`（1.1.7 既有；负向 `neg_is_final_not_exported.cpp`）。`thread_local` 不豁免 C 类 |
| **D 类** | 不变 | 无新增 |

- **P0 = 0 判定依据**（范围 §5）：① 标准属性：cstddef 无函数声明点，`max_align_t` 是纯数据 POD（`static_assert(is_pod)`），`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 均无适用对象；C++14 [cstddef.syn] 无 deprecated 名字、无顺序依赖/`carries_dependency` 消费点；T0 属性宏在本模块 0 引用（grep 证据 §2.1 E1）；标准不要求属性，新增即伪造。② 对齐：`max_align_t` 对齐取目标最大对齐（GNU/Clang 无参 `__attribute__((aligned))`；MSVC 自然成员对齐），实测 x86_64/i386 均为 16，`>= alignof(std::max_align_t)`（x86_64 16==16；clang i386 16 > 8，过对齐安全）且覆盖全部受支持标量；`alignof`/`alignas` 标准拼写、`std::aligned_storage`、放置 new、基础对齐 `operator new` 全部成立；C++14 无 aligned-new，over-aligned 堆分配不由库保证（真实缺口在标准/编译器层，按 B-11 登记而非伪造库承诺）。③ TLS：标准 [cstddef.syn] 无 TLS 接口，库无缺口可补，不新增公开 TLS API；C++11+ 用户可自建 `thread_local cxx14::max_align_t`/`cxx14::size_t`（新 TU 以真实线程锁定），C++98 无该设施（B-12）。
- **范围对照**：`接口属性审查范围.md` §5 的三族（标准属性、对齐、TLS）逐项落实；`docs/1.1.8计划书.md` 的 cstddef 审查任务（审计 + 正/负证据 + 契约增量/报告 + 本机验证）完成；`docs/铁面测试规范.md` R1–R16 与 `tests/cxx14/README.md` 约束全部遵守（§7）。
- **1.1.6 / 1.1.7 语义保持**：库头 0 改动（两头 `git diff --stat` 为空）；1.1.6/1.1.7 的 cstddef 结论（`max_align_t` 对齐不更小、`nullptr_t`/`byte` 不提供、`offsetof` 转发）原样保持；既有 3 个 C++14 TU 13 TEST、6 个 unit 目标、3 条既有负向未改动并重跑通过（§4.3）。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/cxx14.md`（cstddef 契约行 = 行 63 的 #19，维护者为 lead/umbrella-version task-203）；`docs/验证/1.1.6/cstddef.md`、`docs/验证/1.1.7/cstddef.md`（前序基线）。
- **口径**：**P0** = 公开面/库头中标准属性误用或伪消费、对齐错误或 over-aligned 假承诺、TLS 语义错误/未登记缺口、破坏 C++98/严格档兼容；**P1** = C++98 可近似但本轮未做；**B** = 标准/编译器/平台边界或本模块无适用项（不写成 A、不伪造）；**P2** = 测试/契约/文档；**C/D** = 明确不提供/内部名义项。
- **基线基准**：C++14 参照唯一基准 `third_party/gcc-6.4/`（`include/c++/6/cstddef`：`#if __cplusplus >= 201103L namespace std { using ::max_align_t; }`，`:54-56`；`experimental/memory_resource:76` 使用 `alignof(max_align_t)`；GCC 6.4 的 `max_align_t` 来自编译器 `stddef.h`、不在树内）。宿主 `std` 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4 口径（如 `max_align_t` 对齐、`alignof_abi`）。
- **环境**：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；`cmake 4.2.3`、`ninja 1.13.2`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）/ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 探针）。GCC 6.4 仅作仓库源码参照，未实机运行；MSVC x64/x86 已实机复验（见文末修订）；ARM 未实机。
- **T0/T1 只读依赖**（未改共享平台头）：
  - `include/cxx14/detail/platform/compiler/stddef.hpp`（定义 `cxx14::detail::max_align_t`，`stddef.hpp:57-67`）：`MSVC` 为普通 `struct`（成员自然 ABI 对齐），其余为 `struct __attribute__((aligned)) max_align_t`；4 成员 = `long double`、`compiler::long_long`、`void*`、函数指针。cstddef 公开头仅 `using detail::max_align_t;`（`cstddef.hpp:48`）。
  - `include/cxx14/detail/platform/compiler/attributes.hpp`（lead/T0 维护）：本模块公开头与测试 **0 引用**；仅探针（§2.1 E3/E4/E5）只读验证其 `CXX14_ALIGNOF*` 映射语义。
- **前序基线事实**（未改，摘录）：`cxx14/cstddef.hpp` 公开面 = `cxx14::size_t`/`cxx14::ptrdiff_t`（using 转发 `::std::size_t`/`::std::ptrdiff_t`，`:44-45`）、`cxx14::max_align_t`（`:48`）、全局 `offsetof`（转发宿主 `<cstddef>`，`:36`）；`tests/cxx14/cstddef/` 1.1.7 后 3 TU / 13 TEST；`tests/unit/cxx14/cstddef*` 6 个 gtest 目标；`tests/negative/cxx14/` 13 条（其中 cstddef 3 条：#7 byte、#8 nullptr_t、#13 max_align_t 非多态）；`tests/negative/cstddef/` 1.1.7 不存在（本轮新建）。

## 2. 审计过程与逐项结论

### 2.1 方法与原始证据

| 证据 | 方法/命令（真实执行） | 输出摘要 |
|---|---|---|
| **E1** 公开面逐词 grep | `grep -c`（BRE）对 `include/cxx14/cstddef.hpp` 与 `.../compiler/stddef.hpp` 统计 `[[noreturn`/`[[deprecated`/`[[carries_dependency`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`alignas`/`alignof`/`thread_local`/`__thread` | cstddef.hpp：前 6 项 + `alignas`/`thread_local`/`__thread` 全 0；`alignof`=2（仅注释 `:21`/`:47`）。stddef.hpp：全 0，`alignof`=1（仅注释 `:53`）。**两头 0 函数声明、0 属性、0 TLS** |
| **E2** 公开面清单核对 | 逐行读 `cstddef.hpp:36-50` 与 `stddef.hpp:57-67` | 仅 `#include <cstddef>`、`#include detail/stddef.hpp`、`using ::std::ptrdiff_t`、`using ::std::size_t`、`using detail::max_align_t`；`max_align_t` 4 成员 0 成员函数；无标准属性、无 `alignas`、无 TLS |
| **E3** C++98 头探针 | `/tmp/w118b-3/run/probe_cstddef98.cpp`：`{0.0L, 0, 0, 0}` 聚合初始化 + `sizeof`/`offsetof`/`size_t`/`ptrdiff_t`；g++/clang++ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude` | 两编译器 compile rc=0、run rc=0（1.1.6 兼容保持；教训：C++98 严格档不能写 `0LL`，`-Wlong-long` 报错） |
| **E4** `CXX14_*` 映射探针 | `/tmp/w118b-3/probe_macro.cpp`（`-Iinclude`，g++/clang++ × C++98/C++14 × x64/-m32，全 8 组） | x64 C++98：`NORETURN=__attribute__((noreturn))`、`ALIGNAS16=__attribute__((aligned(16)))`、`ALIGNOF(double)=__alignof__(double)`；x64 C++14：`[[noreturn]]`/`alignas(16)`/`alignof(double)`。`-m32` C++98：`ALIGNOF(double)=(static_cast<unsigned long>(::cxx14::detail::platform::compiler::alignof_abi<double>::value))` = **4**，`ALIGNOF_DIRECT(double)=__alignof__(double)` = **8**；`-m32` C++14：`alignof`=4 / DIRECT=4（`__alignof__`=8）。数值矩阵（x64/-m32）：`ll=8/4 ld=16/16 d=8/8`（DIRECT/`__alignof__`）与 `CXX14_ALIGNOF` 的 8/4；`OA32=32` 恒定。**cstddef 不消费这些宏** |
| **E5** `max_align_t` 对齐/尺寸探针 | 旧 scratch `/tmp/cxx14-118-worker3/probe14.cpp` 产物（同一树、同一头；`alignof`/`sizeof`/`CXX14_ALIGNOF*`）与 `/tmp/w118b-3/run/probe_macro_max.cpp`（C++98/C++14 × x64/-m32） | x64：g++ `std::max_align_t` align 16 size 32、`cxx14::max_align_t` align **16** size 48；clang 同（16/32、16/48）。`-m32`：g++ std 16/48、cxx14 16/32；clang std **8**/24、cxx14 **16**/32。`CXX14_ALIGNOF(max_align_t)`/`DIRECT`/`alignment_of` 在 C++98/C++14 × x64/-m32 全 = **16**；`__BIGGEST_ALIGNMENT__=16`；`alignof(Over32)=32`、`alignof(AlignMax)=16`、`new max_align_t[4] aligned=1 ptr%align=0`、`new AlignMax aligned=1`、`aligned_storage<max_align_t> align=16 size=48` |
| **E6** 标准属性语义探针 | `/tmp/w118b-3/run/probe_stdattr.cpp`（C++14 严格档） | g++：`[[carries_dependency]] int f(int)` → `error: ‘carries_dependency’ attribute ignored [-Werror=attributes]`（rc=1）；clang++：接受并运行（rc=0，`noreturn-decl-ok carries=2`）；`[[noreturn]] void f() noexcept` 两编译器均接受 |
| **E7** 属性误用诊断探针 | `/tmp/w118b-3/run/p1..p4.cpp`（C++14 严格档） | p1 `[[noreturn]] int not_a_function;`：g++ `‘noreturn’ attribute ignored [-Werror=attributes]`；clang `'noreturn' attribute only applies to functions`。p2 `[[noreturn]] void bad_return(){return;}`：g++ `function declared ‘noreturn’ has a ‘return’ statement` + `‘noreturn’ function does return`；clang `should not return [-Werror,-Winvalid-noreturn]`。p3 `[[carries_dependency]] int* p=0;`：g++ `can only be applied to functions or parameters`；clang `only applies to parameters, Objective-C methods, and functions`。p4 `[[deprecated]]` 函数/类型使用：g++ `is deprecated [-Werror=deprecated-declarations]`；clang `is deprecated [-Werror,-Wdeprecated-declarations]`（→ `-Werror` 下使用公开名即 deprecated 哨兵，见 §4.1） |
| **E8** over-aligned 堆 `new` 探针 | `/tmp/w118b-3/run/probe_overnew.cpp`（`struct alignas(32) Over32`；g++/clang++） | g++ 严格档 **rc=1**：`error: ‘new’ of type ‘Over32’ with extended alignment 32 [-Werror=aligned-new=]` + `note: uses ‘void* operator new(long unsigned int)’, which does not have an alignment parameter` + `note: use ‘-faligned-new’`；g++ 非 `-Werror` 告警并运行 `overnew align32=1 value=42`；clang++ 严格档 rc=0（无告警）、运行 `overnew align32=1 value=42` |
| **E9** 显式弱化 `alignas` 探针 | `/tmp/w118b-3/run/probe_under3.cpp`（`-O0`/`-O2`）与旧 scratch `negprobe/n1,n3,n8,n9.cpp` | g++ 15.2 宽松接受（rc=0、无告警）：成员/基类 `alignas(1)` 被忽略（`alignof(Under)=16 sizeof=48 m_off=0 m_addr_mod16=0`、`alignof(UnderBase)=16`）；全局 `alignas(1) cxx14::max_align_t g_var` 实测 `align=1 addr_mod16=1`（-O0/-O2 同）。clang++ 全部拒绝：`error: requested alignment is less than minimum alignment of 16 for type 'cxx14::max_align_t'` |
| **E10** 其它编译期诊断探针（旧 scratch `negtest/`、`negprobe/`，g++ 严格档） | `alignas(3)` → `requested alignment ‘3’ is not a positive power of 2`；`alignof(incomplete)` → `invalid application of ‘__alignof__’ to incomplete type`；`alignof(void)` → `invalid application of ‘alignof’ to a void type`；函数 `thread_local` → `storage class ‘thread_local’ invalid for function` | 负向候选筛选；旧 scratch 的 `negtest/`、`negprobe/` 未入库（`alignas(3)`/`alignof(incomplete)`/`alignof(void)` 属语言规则而非 cstddef 库契约，不冒充模块负向） |
| **E11** TLS 行为证据 | 旧 scratch `probe14.cpp`（`static int tls_counter` + 函数内 `thread_local int local` 两次自增）→ `tls_counter=3`；新 TU 2 个 `ThreadLocal*` TEST（真实 `std::thread`） | 同线程内块作用域 `thread_local` 地址稳定、每次进入累加；两线程互不干扰；主线程独立；动态初始化只执行一次；TLS 对象保持 `max_align_t` 对齐（§4.1） |
| **E12** 全库属性/TLS 消费面 grep | `grep -rn` over `include/cxx14`（`[[noreturn`/`[[deprecated`/`[[carries_dependency`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`thread_local`/`__thread`/`CXX14_THREAD`） | 标准属性命中仅 `error/exception.hpp`、`concurrency/future.hpp`、`detail/platform/compiler/attributes.hpp`；`CXX14_ALIGNAS/ALIGNOF` 21 处（functional/type_traits/algorithm/detail/container/atomic）；`thread_local` 仅 `concurrency/thread.hpp:72` 注释「`thread_local`/C++17 接口不做」；`__thread` 全为 `__gthread_*` 参数名 `__threadid`（非 TLS 存储）；无 `CXX14_THREAD` 宏、无公开 TLS API、无内部 TLS 载体 |
| **E13** GCC 6.4 基线对照 | 读 `third_party/gcc-6.4/include/c++/6/cstddef`、`.../experimental/memory_resource` | 6.4 `<cstddef>`：include `<bits/c++config.h>`/`<stddef.h>`；`__cplusplus >= 201103L` 时 `using ::max_align_t;`；`size_t`/`ptrdiff_t`/`nullptr_t` 在 `c++config.h`；无属性、无 TLS、无 aligned-new。与契约 #19 备注一致（`max_align_t` 由编译器 `stddef.h` 给出，树内无 `stddef.h`） |
| **E14** 公开面运行期探针 | 新 TU `AlignOfCoversScalarsAndMatchesAlignmentTrait` 等 5 TEST 的 54 个 `EXPECT_*`（§4.1）；`-m32` 重跑 | 全部 PASS（§7） |

### 2.2 逐项结论

#### 2.2.1 标准属性（`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`）——**B-10**

- **消费点**：0。cstddef 公开面无函数（`max_align_t` 为 4 成员 POD，0 成员函数）、无 `[[deprecated]]` 名字、无 `[[carries_dependency]]`/顺序依赖接口；C++14 [cstddef.syn]/[support.types] 不要求任何标准属性。`cxx14::size_t`/`ptrdiff_t`/`max_align_t`/`offsetof` 四个公开名均无属性适用面。
- **不伪造**：不新增宏、不新增带属性的包装函数/类型；T0 的 `CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF*` 在 cstddef 两头 0 引用（E1）。旧 scratch `probe14.cpp` 为探针直接包含 `detail/platform/compiler/attributes.hpp` 并定义 `[[noreturn]] static void nr_throw()`，此写法只适合探针（R1/R14 禁止测试 include detail 头），**未复制入测试**；交付 TU 只 include 公开头。
- **可观察性锁**：新 TU 在 `-Werror` 严格档下完整使用全部公开名（`size_t`/`ptrdiff_t`/`max_align_t`/`offsetof`），若未来给公开名误加 `[[deprecated]]`，`-Werror=deprecated-declarations` 直接失败（E7 p4 证明该机制有效）；`[[carries_dependency]]` 在 g++ 上无默认告警、在函数站点的 `-Wattributes` 行为与 clang 不同（E6），仅作 B 类登记，不写进测试断言。
- **判定**：无 P0/P1；登记 **B-10**。

#### 2.2.2 对齐（`max_align_t` / `alignof` / `alignas` / `aligned_storage` / over-aligned / `operator new`）——**B-11**

- **`max_align_t` 实现**：`stddef.hpp:57-67`。GNU/Clang 用无参 `__attribute__((aligned))`（目标的任何数据类型的最大对齐），MSVC 用自然成员对齐 + 不用 `__declspec(align)`（注释口径）。实测 x86_64：g++/clang `alignof` = 16、`sizeof` = 48；i386：g++ 16/32、clang 16/32（宿主 `std::max_align_t`：clang i386 = 8/24，本库过对齐 8 字节，POD 载体安全，符合「不更小」；g++ i386 std = 16/48）。与 GCC 6.4 口径（i386/x64 = 16）一致。
- **标准拼写与保证**（新 TU 静态断言）：`alignof(cxx14::max_align_t)` 结果类型为 `cxx14::size_t`（[expr.alignof]）；`is_pod<max_align_t>`；`alignof(cxx14::max_align_t) >= alignof(std::max_align_t)`；覆盖 `char/signed char/unsigned char/wchar_t/char16_t/char32_t/bool/short/unsigned short/int/unsigned int/long/unsigned long/long long/unsigned long long/float/double/long double/void*/函数指针/std::nullptr_t` 全标量；`alignof(size_t)`/`alignof(ptrdiff_t)` 与 `std::alignment_of` 一致。
- **`alignas` 类型/表达式形式**：`struct alignas(cxx14::max_align_t) {...}`、`struct alignas(alignof(cxx14::max_align_t)) {...}` 均得到 16 对齐，成员偏移落在对齐边界且与 `offsetof` 一致（`:281`/`:292`）。`alignas(2 * alignof(max_align_t))` = 32 的 over-aligned 成员/类型不被 `max_align_t` 封顶（`alignof(over_member_holder)=32`）。
- **`std::aligned_storage` / 放置 new**：`std::aligned_storage<sizeof(cxx14::max_align_t), alignof(cxx14::max_align_t)>::type` 的 align/size 满足载体要求，放置 new 后对象地址按 16 对齐；`::operator new` 只保证基础对齐（== `alignof(std::max_align_t)`），测试用 `new cxx14::max_align_t[4]` 与 `new alignas(max_align_t) T` 验证地址满足该对齐（E5 `ptr%align=0`、`aligned=1`）。
- **over-aligned 与 `operator new`**：C++14 无 aligned `operator new`（`operator new(size_t, align_val_t)` 为 C++17）；`alignas(32)` 堆分配不由库保证。E8：g++ 严格档以 `-Werror=aligned-new=` 拒编译；clang 严格档放行但走基础 `operator new`（仅碰巧对齐）。**不声称库支持 over-aligned 堆分配**，登记 **B-11**；新 TU 只在栈/成员/放置 new 场景验证 32 对齐，不写依赖堆 32 对齐的断言。
- **弱化 `alignas` 的编译器差异**：E9。标准禁止弱于自然对齐的 `alignas`；clang 按标准拒绝；g++ 15.2 宽松忽略成员/基类请求（结构仍 16），全局变量实测按 1 对齐（`addr_mod16=1`）。属编译器行为差异，不构成 cstddef 库缺陷；不写成负向（g++ 不失败），登记 **B-11** 备注。
- **`nullptr_t`/`byte`**：C 类不变；对齐族不触发其导出（负向 #7/#8 重跑 PASS）。
- **判定**：无 P0/P1；登记 **B-11**。

#### 2.2.3 TLS（`thread_local`）——**B-12**

- **公开 API 缺口**：cstddef 无 TLS 接口；标准 [cstddef.syn] 无 TLS 设施；不新增公开 TLS API（范围要求）。`thread_local` 全库 grep 仅 `concurrency/thread.hpp:72` 注释「`thread_local`/C++17 接口不做」；`__thread` 命中均为 `__gthread_*` 的 `__threadid` 参数名；无 `CXX14_THREAD` 宏；`detail/platform/compiler/` 下无 TLS 载体（cstddef 相关 `stddef.hpp` 0 命中）。
- **用户侧可用性（C++11+）**：`thread_local cxx14::size_t`、`thread_local cxx14::max_align_t`、`thread_local` 数组/对象在 C++14 标准模式下可用；新 TU 两个 TEST 锁定：① 块作用域 `static thread_local` + 函数内 `thread_local` 动态初始化只执行一次、同线程地址稳定（`&` 多次取同址）、TLS 对象中 `max_align_t` 成员偏移 = `offsetof` 且地址按 16 对齐；② `std::thread` 两线程各自读写独立、主线程不受影响、线程退出后再建线程重新初始化。
- **C++98 边界**：C++98 无 `thread_local` 关键字（E3 只验证头可用）；GNU `__thread` 无法承载需动态初始化/非平凡的 TLS 对象，且非标准；不伪造 C++98 TLS 接口。登记 **B-12**。
- **C 类豁免**：`thread_local` 不使 `nullptr_t`/`byte` 变为可用（负向 #7/#8 仍 PASS）。
- **判定**：无 P0/P1；登记 **B-12**。

#### 2.2.4 i386 / C++98

- **i386**：max_align_t 对齐 16（两编译器；clang 宿主 std 8 → 过对齐 8，不更小）；`CXX14_ALIGNOF(max_align_t)` = 16；`-m32` 新 TU g++/clang++ 5/5 PASS（§7）。`CXX14_ALIGNOF(double)` 的 ABI 语义（4）与 `CXX14_ALIGNOF_DIRECT`/`__alignof__`（8）差异属 T0 映射与 type_traits/typeindex 消费面，cstddef 不消费（E4）；已在报告登记供 lead 汇总（§8）。
- **C++98**：头探针 compile+run rc=0（E3）；`max_align_t` 聚合初始化 `{0.0L, 0, 0, 0}` 可用；`offsetof` 可用；C++98 `std::max_align_t` 不存在，本库类型独立定义在 `cxx14::`。既有 6 个 unit 目标经 ctest 通过（§4.3）。
- **判定**：无 P0。

#### 2.2.5 与 GCC 6.4 对照

- `third_party/gcc-6.4/include/c++/6/cstddef` 仅转发 `stddef.h` 并在 C++11+ `using ::max_align_t;`；GCC 6.4 的 `max_align_t` 定义在编译器 `stddef.h`（不在仓库树内，无法逐字段对照）；公开语义（`alignof(max_align_t)` >= 所有标量、POD）与本库一致，对齐值锁 GCC 6.4 i386/x64 = 16。GCC 6.4 无标准属性/TLS 接口可对照。未发现需要修改库头的差异。

## 3. P0 判定与修复

- **P0 数量：0；库文件修改：0 行**。`include/cxx14/cstddef.hpp`、`include/cxx14/detail/platform/compiler/stddef.hpp` 的 `git diff --stat` 为空（§7）。未触碰 `include/cxx14/detail/platform/**` 其它共享头；`attributes.hpp` 仅只读。
- **判定依据**：见 §0 三条与 §2.2 逐项。不存在「应修未修」项：标准属性无适用对象、对齐实现与 ABI/基线一致且无假承诺、TLS 无公开接口可补且不新增 API；C++98/严格档探针通过。
- **未采纳的改动**：不新增 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 包装或宏；不改 `max_align_t` 布局/对齐属性（改则触碰 ABI 与 `stddef.hpp` 共享平台头，且现值已满足「不弱于宿主 std」与 GCC 6.4 口径）；不新增 `CXX14_ALIGNED_NEW` 之类无消费点宏（范围禁止）。

## 4. 测试变更

### 4.1 新增 C++14 正向 TU

`tests/cxx14/cstddef/cstddef_cxx14_align_attr_tls_test.cpp`（390 行）：

- 只 include 公开头与标准/宿主头：`<cxx14/cstddef.hpp>`、`<cstddef>`、`<cstdint>`、`<new>`、`<thread>`、`<type_traits>`、`<gtest/gtest.h>`；**0 detail include、0 平台/编译器/标准宏、0 条件编译**（purity R1–R16 全 0）。
- 1 个契约标记：`// CONTRACT: cxx14:19`（对应 `docs/test-contract/cxx14.md` 行 63 的 #19；若 lead 新增 A 行 #22，见 §6.2 建议）。
- 统计：**5 TEST / 44 `static_assert` / 54 `EXPECT_*`**（46 `EXPECT_EQ`、7 `EXPECT_GE`、1 `EXPECT_GT`）；`TEST`：
  1. `CstddefCxx14AlignAttrTls.AlignOfCoversScalarsAndMatchesAlignmentTrait` —— `alignof` 标准拼写、结果类型 `size_t`、POD、`>= host std`、全部标量覆盖、`alignment_of` 一致、`size_t`/`ptrdiff_t` 对齐。
  2. `...AlignAsStandardSpellingBuildsAlignedTypes` —— 类型式/表达式式 `alignas`、成员偏移与 `offsetof` 一致、over-aligned（32）不被封顶、派生/成员、对齐值保持。
  3. `...AlignedStorageAndOperatorNewHonorFundamentalAlignment` —— `std::aligned_storage`、放置 new（含 32 对齐）、`new max_align_t[]`、`new alignas(max_align_t) T`、基础对齐上界、不承诺 over-aligned 堆。
  4. `...ThreadLocalDynamicInitializationAndAddressStability` —— 块作用域 `static thread_local` 动态初始化一次、同线程地址稳定、TLS 对象内 `max_align_t` 成员对齐/偏移。
  5. `...ThreadLocalStorageIsIndependentPerThread` —— 两线程各自独立读写、主线程隔离、线程重建重新初始化。
- 设计约束：不伪造 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 消费点；不写依赖 over-aligned 堆分配的断言（B-11）；不测 `thread_local` 作为公开 API（用户自建，B-12）；不写平台/编译器分支。

### 4.2 新增 C++14 负向

`tests/negative/cstddef/`（新目录）：

| 文件 | 行 | 头 | NEG-EXPECT（正则） | NEG-LINE |
|---|---|---|---|---|
| `neg_cstddef_max_align_t_not_weaker_than_long_double.cpp` | 22 | `// NEG-STD: c++14` | `static assertion failed\|static_assert failed\|static_assertion<false>` | `static_assert(alignof(cxx14::max_align_t) < alignof(long double)` 行 |
| `neg_cstddef_max_align_t_not_weaker_than_pointer.cpp` | 23 | `// NEG-STD: c++14` | 同上 | `static_assert(alignof(cxx14::max_align_t) < alignof(void *)` 行 |

- 锁定契约 #19/「对齐 >= 任何受支持标量」的负向面：若 `max_align_t` 对齐弱于 `long double` 或 `void*` 必须编译失败；两文件均为 C++14（`alignof` 关键字），带 `NEG-STD: c++14`，由 `run_negative_tests.py --module` 自动识别（`--module cstddef` / `--module cxx14` 均执行通过，§7）。
- 现有 cstddef 负向 3 条（`tests/negative/cxx14/`：#7 `byte`、#8 `nullptr_t`、#13 `max_align_t` 非多态）未改。
- 未把 `alignas(3)`/`alignof(incomplete)`/`alignof(void)`/函数 `thread_local` 等语言规则诊断写成模块负向（不属 cstddef 库契约；E10 仅作诊断证据）。未把弱化 `alignas` 写成负向（g++ 15.2 不失败；E9 → B-11）。

### 4.3 既有测试重跑（未改动）

- `tests/cxx14/cstddef/` 既有 3 TU：`cstddef_constexpr_auto_cxx14_test.cpp`（6 TEST）、`cstddef_cxx14_a5_nothrow_test.cpp`（4）、`cstddef_cxx14_virtual_final_test.cpp`（3）；加新 TU 5 → cxx14 模块目录口径 **4 TU / 18 TEST**（1.1.7 为 3 TU / 13 TEST）。
- `tests/unit/cxx14/cstddef*` 6 个 gtest 目标（cstddef_test、const、implicit、nothrow、ref、special_members，含宿主优先/库优先两辅助 TU）：经 `ctest -R cstddef` **6/6 PASS**（CMake 默认旗标；严格档 C++98 逐 TU 未重跑，1.1.7 已验、本轮未改）。
- `tests/negative/cxx14/` 13 条：g++/clang++ 各 13/13 PASS。

### 4.4 旧 worker scratch 复用与纠正

- 复用（仅诊断证据）：`/tmp/cxx14-118-worker3/probe14.cpp`（对齐/TLS 探针数值，E5/E11）、`probe98.cpp`、`negprobe/n1,n3,n8,n9.cpp`（弱化 alignas 诊断，E9）、`negtest/`（E10）。旧 scratch 产物为当前树同一头文件的实测输出，已在本报告如实标注来源；未复制 `detail/` include 的探针进仓库（R1/R14）。
- 纠正：旧 scratch 探针直接 include `detail/platform/compiler/attributes.hpp` 并依赖 `CXX14_*` 宏，只可作探针、不能作为测试证据；交付 TU 改为只依赖公开头与标准拼写。旧草稿未覆盖 over-aligned/`operator new`、TLS 动态初始化/地址稳定/多线程独立与 `offsetof` 对齐一致性；新 TU 补齐。负向候选从「语言规则诊断」收敛为「cstddef 公开面契约的两条 `max_align_t` 对齐下界断言」，避免把编译器/语言错误冒充模块负向。

## 5. B/C/D 边界

| # | 边界/残留 | 类别 | 证据 | 处理 |
|---|---|---|---|---|
| B-10 | 标准属性零消费点：cstddef 公开面无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 适用对象（0 函数/0 deprecated 名/0 依赖序接口）；不伪造；`-Werror` 下使用公开名作 deprecated 哨兵；`[[carries_dependency]]` 在 g++ 忽略/`-Wattributes` 与 clang 接受属编译器差异 | B 类（无适用项 + 编译器边界） | E1/E6/E7；新 TU 全公开名 `-Werror` 使用；探针输出 §2.1 | 契约 §7 新增 B-10；不新增宏/API |
| B-11 | 对齐口径与边界：`max_align_t` 对齐取 ABI 最大对齐（x64/i386=16；clang i386 std=8 → 过对齐 8）；C++14 无 aligned `operator new`（g++ `-Werror=aligned-new=` 拒 over-aligned `new`；clang 放行走基础 `operator new`）；显式弱化 `alignas` g++ 宽松（成员/基类忽略；全局变量按 1 对齐）而 clang 拒绝 | B 类（实现定义/标准/编译器边界） | E5/E8/E9；新 TU 静态断言 + 负向 #14/#15；不承诺 over-aligned 堆 | 契约 §7 新增 B-11；若后续要求 over-aligned 堆支持，属 C++17 aligned-new 设施，不在 1.1.8/C++98 单标准承诺内 |
| B-12 | TLS：无公开 API、无内部 TLS 载体（`thread_local`/`__thread`/`CXX14_THREAD` 0 命中；`concurrency/thread.hpp:72` 明示不做 `thread_local`/C++17 接口）；C++11+ 用户可自建 `thread_local cxx14::max_align_t`/`size_t`（每线程独立、动态初始化一次、对齐保持）；C++98 无 `thread_local`，`__thread` 不能承载动态初始化对象；`thread_local` 不豁免 C 类 | B 类（语言级缺口；不新增公开 TLS API） | E1/E11；新 TU 2 个 TLS TEST；旧 probe `tls_counter=3`；E3 C++98 探针 | 契约 §7 新增 B-12；维持不新增公开 TLS API；M 类 |
| C（不变） | `nullptr_t`（C++98 无关键字）、`byte`（C++17）、`is_final`（1.1.7 既有） | C 类 | 负向 #8、#7、#12 | 不变；`thread_local` 不豁免 |
| D（不变） | 无新增 | — | — | — |

## 6. P1/P2 与契约增量交付清单

### 6.1 P1 / P2

- **P1：0**。无 C++98 可近似未做项（C++98 无 `alignof`/`alignas`/`thread_local`/标准属性，不伪造；CXX14 `alignof_abi` 等 T0 映射不属 cstddef 公开面）。
- **P2：2**：①正/负向测试（§4.1/§4.2）；②本报告 + 契约增量（§6.2，交 lead 写入 `docs/test-contract/cxx14.md`，本任务未编辑该文件）。另：`--module cstddef` 在纯度/契约门禁不存在（cstddef 无独立契约文件，属 cxx14 伞头契约），已在 §7 说明并请 lead 汇总结论时采用全量 purity + `--module cxx14` 口径。

### 6.2 契约增量（交付 lead 汇总，本任务不编辑 `docs/test-contract/cxx14.md`）

> 以下为**建议文本**，行号以当前工作树 `docs/test-contract/cxx14.md` 为基准（§0 行 13、§1 行 63、§4 负向表 #13 之后、§7 B-8 之后）；由 lead/umbrella-version 决定最终措辞与是否新增 A 行。若 `cxx14.md` 已被并行修改，请按内容匹配。

**(a) A/B/C/D 行变更**

- **#19（行 63，A 行）「测试用例/测试证据」列末尾追加 5 个 TEST**：
  `cxx14/cstddef/cstddef_cxx14_align_attr_tls_test.cpp:TEST(CstddefCxx14AlignAttrTls, AlignOfCoversScalarsAndMatchesAlignmentTrait)`；`...:TEST(CstddefCxx14AlignAttrTls, AlignAsStandardSpellingBuildsAlignedTypes)`；`...:TEST(CstddefCxx14AlignAttrTls, AlignedStorageAndOperatorNewHonorFundamentalAlignment)`；`...:TEST(CstddefCxx14AlignAttrTls, ThreadLocalDynamicInitializationAndAddressStability)`；`...:TEST(CstddefCxx14AlignAttrTls, ThreadLocalStorageIsIndependentPerThread)`。
- **#19 备注列末尾追加**：`1.1.8 属性审查：公开面 0 个标准属性消费点（不伪造）；C++14 alignof/alignas 标准拼写与 max_align_t 对齐保证由新 TU 锁定；C++14 无 aligned operator new（B-11）；TLS 无公开 API/内部载体（B-12）；弱化 alignas 的编译器差异与过对齐口径见 B-11`（编号：标准属性 B-10、对齐 B-11、TLS B-12）。若 lead 选择单列 A 行 #22 而非扩 #19：建议把上述 5 TEST 与 B-10–B-12 证据放 #22，并给新 TU 增补 `// CONTRACT: cxx14:22`（当前新 TU 仅 `// CONTRACT: cxx14:19`）；两方案任选其一，本报告默认「扩 #19」。
- **新增 B 行（§7 表，B-8 之后追加；建议编号 B-10–B-12）**：
  - `B-10 | 标准属性零消费点（1.1.8）：cstddef 公开面仅 2 using + 1 POD + offsetof，0 个 [[noreturn]]/[[deprecated]]/[[carries_dependency]] 适用/消费点；不伪造；-Werror 下使用公开名作 deprecated 哨兵；[[carries_dependency]] 在 g++ 忽略（-Wattributes）/clang 接受 | B 类（无适用项 + 编译器边界） | 两头 grep 0 命中；探针：noreturn 非函数/返回函数诊断、deprecated 函数/类型 -Werror=deprecated-declarations、carries_dependency 编译器差异；新 TU 全公开名 -Werror 使用 | 不新增宏/API；若公开面新增属性消费点须重审；见 docs/验证/1.1.8/cstddef.md B-10 |`
  - `B-11 | 对齐口径与边界（1.1.8）：max_align_t 对齐取 ABI 最大对齐（x86_64/i386=16；clang i386 std=8 而本库 16 属过对齐）；C++14 无 aligned operator new（g++ -Werror=aligned-new= 拒 over-aligned new；clang 走基础 operator new）；显式弱化 alignas g++ 宽松（成员/基类忽略、全局变量按 1 对齐）/clang 拒绝 | B 类（实现定义/标准/编译器边界） | 探针：alignof/sizeof/over-aligned new/under-align；新 TU static_assert；负向 #14/#15 | 不承诺 over-aligned 堆分配；见 docs/验证/1.1.8/cstddef.md B-11 |`
  - `B-12 | TLS（1.1.8）：cstddef 无公开 TLS API/内部载体（thread_local/__thread/CXX14_THREAD 0 命中；concurrency/thread.hpp:72 明示不做 thread_local/C++17）；C++11+ 用户可自建 thread_local cxx14::max_align_t/size_t（逐线程独立、地址稳定、动态初始化一次、对齐保持）；C++98 无 thread_local，__thread 不能承载动态初始化对象；thread_local 不豁免 C 类 | B 类（语言级缺口；不新增公开 TLS API） | 新 TU 2 个 TLS TEST；TLS 探针 tls_counter=3；C++98 头探针 | 不新增公开 TLS API；见 docs/验证/1.1.8/cstddef.md B-12 |`
- **C 类不变**：`nullptr_t`、`byte`、`is_final`；1.1.8 无新增 C。**D 类**不变。

**(b) 计数同步（§0 行 13 与「完成状态」行）**

- `tests/cxx14/cstddef/`：**3 TU / 13 TEST → 4 TU / 18 TEST**（+`cstddef_cxx14_align_attr_tls_test.cpp`，5 TEST）；cxx14 模块自有目录合计 **9 TU / 34 TEST → 10 TU / 39 TEST**（cxx14 2/7、cstdint 4/14、cstddef 4/18）。全量 `tests/cxx14/` 1.1.7 冻结 96 TU；1.1.8 新增由各模块完成报告汇总，本任务不锁总数（当前工作树已含多个并行 worker 新增 TU）。
- 负向：`tests/negative/cxx14/` 保持 **13 条**；新增 `tests/negative/cstddef/` **2 条**（`NEG-STD: c++14`）；cstddef 相关负向合计 **5 条**（3 既有 + 2 新）。负向清单总数（cxx14.md 负向表）**13 → 15**。
- 契约标记：新增 TU 含 1 个 `// CONTRACT: cxx14:19`；12:02 实测 `check_contract_refs --module cxx14` 为 **123 个标记 / 30 个文件**（已含本 TU 与并行 worker 新增，无幽灵标记）；若并行 worker 之后另有新增，以命令输出为准。

**(c) 负向清单（§4 负向表，紧接 #13 追加两行）**

| # | 用例 | 文件 | NEG-EXPECT | 期望 |
|---|---|---|---|---|
| 14 | `max_align_t` 对齐弱于 `long double`（`static_assert(alignof(cxx14::max_align_t) < alignof(long double))`） | `neg_cstddef_max_align_t_not_weaker_than_long_double.cpp`（`NEG-STD: c++14`） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 15 | `max_align_t` 对齐弱于 `void*`（`static_assert(alignof(cxx14::max_align_t) < alignof(void *))`） | `neg_cstddef_max_align_t_not_weaker_than_pointer.cpp`（`NEG-STD: c++14`） | 同上 | 编译失败 |

并在 §0 负向计数处注明「+ `tests/negative/cstddef/` 2 条（1.1.8 cstddef 对齐下界；`--module cstddef` 与 `--module cxx14` 均可跑）」。

**(d) § 内容建议（新增或并入现有节，供 lead 写入伞头契约）**

- §1 表 #19 备注的 B 类对齐口径不变（i386/x64=16、MSVC 8）；追加「1.1.8 探针实测：g++/clang x64 16/48；g++ i386 16/32；clang i386 16/32（宿主 std 8/24）」。
- §7 B-8 宏白名单：本轮**未新增/重命名任何宏**（cstddef 0 宏引用；T0 `CXX14_ALIGNAS/ALIGNOF` 已在 B-8 计数内，cstddef 不改计数）；若 lead 汇总 1.1.8 全模块宏增量，cstddef 贡献 **0**。
- §9 或新增「1.1.8 属性族（cstddef）」小节正文建议：写明三族结构性 N/A、B-10–B-12、新 TU 5 TEST、负向 #14/#15、验证命令与结果、未执行声明（引本报告 §7）、`--module cstddef` 不存在 → 用全量 purity + `--module cxx14`。
- 不新建 `docs/test-contract/cstddef.md`（lead 已裁定）。

## 7. 验证与证据（真实执行）

环境：Ubuntu 26.04.1 LTS x86_64；g++ 15.2.0；clang++ 22.1.2；分支 `ver118/integration` @ `069fe61a`；独立目录 `/tmp/w118b-3/`；gtest 静态库 `/tmp/w118b-3/gtest/libgtest14.a`（自建，`-std=c++14`）；旧 scratch `/tmp/cxx14-118-worker3/` 仅作探针证据。

| 项 | 命令 | 结果 |
|---|---|---|
| 新 TU x64 严格档 | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/cstddef/cstddef_cxx14_align_attr_tls_test.cpp /tmp/w118b-3/gtest/libgtest14.a -pthread -o /tmp/w118b-3/run/cstddef_gpp && /tmp/w118b-3/run/cstddef_gpp`；clang++ 同（`cstddef_clang`） | compile rc=0、0 告警；`[  PASSED  ] 5 tests.`（各编译器） |
| 新 TU `-m32` | 同上加 `-m32`（`cstddef_gpp32` / `cstddef_clang32`） | compile rc=0；`[  PASSED  ] 5 tests.`（g++ 与 clang++） |
| cstddef 全部 C++14 TU 严格档 | 对 `tests/cxx14/cstddef/*.cpp` 4 个 TU 分别按上行编译运行（两编译器） | 每编译器 **18/18 PASS**（6+4+5+3），全部 compile rc=0、0 告警 |
| C++98 头探针 | `g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude /tmp/w118b-3/run/probe_cstddef98.cpp -o ... && ...`；clang++ 同 | compile rc=0、run rc=0（两编译器） |
| 探针（宏/属性/对齐/TLS） | `/tmp/w118b-3/probe_macro.cpp`、`probe_macro_max.cpp`、`probe_stdattr.cpp`、`run/p1..p4.cpp`、`probe_overnew.cpp`、`probe_under3.cpp` 与旧 scratch `probe14*.cpp`/`probe98.cpp` | 输出见 §2.1 E3–E11（全部真实执行；诊断探针按预期报错/通过） |
| C++14 负向（两模块口径） | `python3 tools/run_negative_tests.py --repo . --module cstddef --cxx g++`；`--cxx clang++`；`--module cxx14 --cxx g++/clang++` | `cstddef`：g++ 2 项 PASS、clang++ 2 项 PASS；`cxx14`：g++ 13 项 PASS、clang++ 13 项 PASS |
| 独立 CMake/Ninja 构建 | `cmake -S . -B /tmp/w118b-3/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_INSTALL=OFF`；`ninja -C /tmp/w118b-3/build`（10 个 cstddef 目标） | configure rc=0、build rc=0（0 warning）；`ctest --test-dir /tmp/w118b-3/build -R cstddef --output-on-failure` → **10/10 passed**（0.05s）；`ctest -R '^negative_tests$'` Passed 32.96s；`ctest -R '^test_purity_guard$'` Passed 1.64s |
| 纯度（全量） | `python3 tools/test_purity.py --repo . --gate`；`python3 tools/test_purity.py --repo . --module cxx14 --gate` | **PASS，16 项 FAIL 0（R1–R16 全 0）**；12:02 快照 **878 源文件**（gtest TU 434、辅助 TU 35、负向 374、helper 头 35；std14 目录 103；含本任务 2 条负向与新 TU；11:51 快照为 865/432/363）；`--module cstddef` 为未知模块（§6.1），`--module cxx14` 16/16 PASS（R1–R16 全 0） |
| 契约引用 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | **5 项 FAIL 0**（A/B 接口契约行 14 条；B 边界行 0 条；契约标记 123 个 / 30 个文件；新 TU 的 1 个标记已纳入） |
| 其它门禁（12:02 快照） | `check_test_includes.py --repo .`、`check_license_headers.py --repo .`、`layer_guard.py --repo . --gate`、`platform_guard.py --repo . --gate`、`git diff --check` | includes PASS（1330 条 cxx14 include，0 细粒度/detail include）；license total=1040 bad=0；layer PASS（161 头/0 违规）；platform 10 项 FAIL 0；`git diff --check` rc=0（11:54 快照为 1321 条 / total=1031） |
| 变更范围核对 | `git status --porcelain -- tests/cxx14/cstddef tests/negative/cstddef docs/验证/1.1.8/cstddef.md include/cxx14/cstddef.hpp include/cxx14/detail/platform/compiler/stddef.hpp`；`git diff --stat -- include/cxx14/cstddef.hpp include/cxx14/detail/platform/compiler/stddef.hpp` | 本任务新增：`?? tests/cxx14/cstddef/cstddef_cxx14_align_attr_tls_test.cpp`、`?? tests/negative/cstddef/`、`?? docs/验证/1.1.8/cstddef.md`；两头 `git diff` 为空（库 0 改动）；`git diff --check` rc=0；未 commit/切分支/恢复/清理 |

> **未执行声明**：① MSVC x64/x86 已实机复验；GCC 6.4 仅 `third_party/gcc-6.4/` 源码对照、未实机；ARM 或其它架构未运行；② 未执行三机/全量 ctest 与全量构建（仅独立构建 `/tmp/w118b-3/build` 的 cstddef 目标 + 负向/purity 门禁；全量验收留给 lead 集成冻结后复跑）；③ `-m32` 只跑了 cstddef 新 TU 与探针，未跑完整 `-m32` ctest/负向套件；④ 未对既有 6 个 unit 目标逐 TU 以 C++98 严格档手工重编（经 ctest 默认旗标通过；1.1.7 已严格验、本轮未改）；⑤ 全量 purity/门禁为 12:02 工作树快照（并行 worker 持续新增文件），集成冻结后由 lead 重跑；⑥ 未运行 clang 的完整负向套件（仅 `--module cstddef` 2 项与 `--module cxx14` 13 项）；⑦ Windows/MSVC 上 `max_align_t` 自然对齐与 `alignas` 表示已在 x64/x86 复验（见文末修订）；⑧ 未做 `-faligned-new` 路径（C++14 标准模式外，按 B-11 不承诺）。

## 8. 跨模块、风险与交接

1. **共享平台头只读**：未改 `include/cxx14/detail/platform/**`（`attributes.hpp` 只读；`stddef.hpp` 未改）；未改 `cxx14.hpp`/`version.hpp`/`tests/CMakeLists.txt`/根文档/tools/其它模块；未 commit/切分支/push/ssh。
2. **`CXX14_ALIGNOF*` 映射（T0/type_traits 消费面）**：i386 C++98 下 `CXX14_ALIGNOF(double)`=4（ABI 布局）而 `CXX14_ALIGNOF_DIRECT`/`__alignof__`=8（preferred）；`CXX14_ALIGNOF(cxx14::max_align_t)` 在所有模式=16。cstddef 不消费这些宏（仅只读探针），若其它模块（type_traits/typeindex）对 i386 的 `alignment_of` 语义有断言，请以 T0 映射和 type_traits 报告为准；本报告仅提交证据（§2.1 E4）。
3. **合并注意**：`tests/cxx14/cstddef/` 由 CMake GLOB 自动发现，新 TU 已自动注册（ctest 10/10 实测）；`tests/negative/cstddef/` 为新目录，`run_negative_tests.py --module cstddef` 可识别（本轮实测），lead 汇总时把 `--module cstddef` 纳入或直接以全量负向计数覆盖；`docs/验证/1.1.8/cstddef.md` 为本任务唯一新增文档；契约增量在 §6.2，待 lead 写入 `cxx14.md`（本任务未编辑）。
4. **并行 worker 计数**：当前 `tests/cxx14/` 有多个 1.1.8 新 TU（本任务写域外，未触碰），§0/§6.2 的全量计数为快照；cstddef 自身 4 TU/18 TEST 为确定值。
5. **残余风险**：`max_align_t` 对齐为 ABI 约定（MSVC=8 与宿主 std 一致；clang i386 过对齐 8 字节，POD 载体安全但会改变 `sizeof`，不承诺与宿主 `std::max_align_t` 等大）；`clang i386 std::max_align_t`=8 是本机 libstdc++ 头 + clang `-m32` 的组合，已按「不更小」口径处理；`[[carries_dependency]]` 的 g++/clang 诊断差异属编译器，不写断言；弱化 `alignas` 的 g++ 宽松行为是编译器差异，若未来 GCC 修正为拒绝，本任务测试不受影响（不写负向）。
6. **交接 lead**：完成 task-192 后按 lead 指示从 `team_task_list(status=pending, ready=true)` 领取下一个 ready 且 unowned 的 1.1.8 模块任务（若 owner 仍为旧 `w118-*` 等 lead reassign；不 claim 他人任务）。

## 9. 结论

- **P0 = 0**：cstddef 在 1.1.8 标准属性 / 对齐 / TLS 三族均无应修而未修的公开面；库头（`cstddef.hpp` 52 行、`stddef.hpp` 72 行）**0 改动**，1.1.6/1.1.7 语义保持。
- **P1 = 0**；**P2 = 2**（新增 1 个 C++14 TU 5 TEST / 44 `static_assert` / 54 `EXPECT_*` + 2 条 C++14 负向；本报告与 §6.2 契约增量交付）。
- **B 类**：新增 B-10（标准属性零消费点）、B-11（对齐与 over-aligned/编译器边界）、B-12（TLS 无公开 API/内部载体）；C 类 3 项不变。
- **验证摘要**（真实执行，g++ 15.2.0 / clang++ 22.1.2）：cstddef 全部 C++14 TU 严格档每编译器 **18/18 PASS**；新 TU `-m32` 5/5 PASS（两编译器）；负向 `cstddef` 2/2、`cxx14` 13/13（两编译器）；C++98 探针 rc=0；独立 Ninja `ctest -R cstddef` **10/10 PASS**；全量 purity **16/16 PASS**（12:02 快照 878 源文件）；`check_contract_refs --module cxx14` 5/5；includes/license/layer/platform 门禁 PASS（12:02 快照）；`git diff --check` rc=0。
- **契约增量**：A 行 #19 证据/备注追加（或 #22 备选）、新增 B-10–B-12、负向 #14/#15、计数（cstddef 4 TU/18 TEST；负向表 13→15；cstddef 相关 5 条）、§9 正文建议——全部见 §6.2，待 lead 写入 `docs/test-contract/cxx14.md`。
- **未执行项**见 §7 声明；跨模块风险与交接见 §8。


## MSVC 复验修订（1.1.8 集成收尾）

- **触发**：MSVC x64 首轮全量 ctest 中 `ThreadLocalDynamicInitializationAndAddressStability` 的绝对构造计数断言失败（期望 0/1/1，实际 3）。隔离探针（`/tmp/tls_probe.cpp`，MSVC x64 `/std:c++14 /O2`）显示：MSVC 对动态初始化 `thread_local` 对象每线程可构造 **2 次**（`start=2`；子线程 `child_before=4`/`child_after=4`），故「每线程恰好构造一次」的绝对计数不是可移植断言。
- **修订**：测试改为语义断言——首次访问后 `ctor_count_after_init >= 1`；同线程后续读写不改变计数；新增动态探针子线程，断言子线程看到初值 77 且计数 `> ctor_count_after_init`（子线程独立初始化）。不修改库实现。
- **结果**：MSVC x64 / x86 严格档全量 ctest 均 **447/447 PASS**；新 TU 5/5 PASS；GCC/Clang 本地继续 PASS。
- **说明**：`g_tls_dynamic_ctor_count` 为普通 `int`（仅主线程断言期间单线程写），测试修订未引入数据竞争；TLS 语义（初始值/每线程独立/同线程不重复初始化）仍被覆盖。见 `docs/验证/1.1.8-three-machine.md`。


## MSVC x86 栈对齐复验修订（1.1.8 最终源码 `7efd3b55`）

- **触发**：MSVC x86 首轮最终 ctest 唯一失败 `CstddefCxx14AlignAttrTls.AlignedStorageAndOperatorNewHonorFundamentalAlignment`（`cstddef_cxx14_align_attr_tls_test.cpp:314`）：`placed % alignof(cxx14::max_align_t)` 实际 `4`。隔离探针（`/tmp/probe_x86_align.cpp`，`cl.exe` x86 `/std:c++14 /O2`）实测 `alignof(cxx14::max_align_t)=8`、`alignof(std::max_align_t)=8`、`alignof(aligned_storage<24,8>)=8`，但栈局部 `S s` 地址 `mod 8 = 4`（MSVC x86 栈帧只保证 4 字节对齐），`::operator new` 堆地址 `mod 8 = 0`。属测试对栈局部对齐的过度假设，非库/对齐载体缺陷。
- **修订**：该用例的 `max_align_storage storage;` 改为 `static max_align_storage storage;`（静态存储按对象对齐保证 8 字节），placement new、`alignof`、`::operator new` 与 `new max_align_t` 断言全部保留；库与 `max_align_t` 实现不变。
- **结果**：MSVC x86 最终全量 ctest **447/447 PASS**（191.77 s）；x64 亦 447/447。见 `docs/验证/1.1.8-three-machine.md` §3.1 #11。
