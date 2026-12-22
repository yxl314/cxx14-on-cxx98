# cstdint 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`；TLS `thread_local`） |
| 模块 | cstdint（公开头 `include/cxx14/cstdint.hpp` 100 行；编译轴 `include/cxx14/detail/platform/compiler/stdint.hpp` 98 行、`stdint_limits.hpp` 439 行，**只读引用、本轮未改**；**库文件 0 改动**） |
| 任务 | `task-193`（1.1.8 审查线程池；owner `w118b-3`，接续 task-188 完成后的队列任务；此前无 cstdint 失败 worker 遗留，未复用旧 scratch） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0（结构性：标准属性 / 对齐 / TLS 三族在 cstdint 公开面均无适用/消费点，库实现 0 改动）**；P1 = 0；P2 = 2（新增 C++14 正向证据 TU；新增 3 条 C++14 负向 + 契约增量交付给 lead）；**cstdint 沿用 1.1.8 族级 B 类边界 B-10（标准属性零消费点）、B-11（对齐与 over-aligned/编译器边界）、B-12（TLS 无公开 API/无内部载体）并补充 cstdint 证据**；C 类不变（`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供；极老无 C99 `<stdint.h>` 平台为结构性 C），D 类不变 |
| 测试 | 新增 `tests/cxx14/cstdint/cstdint_cxx14_align_attr_tls_test.cpp`（690 行 / 5 TEST / 124 `static_assert` / 121 `EXPECT_*`〔100 `EXPECT_EQ`、6 `EXPECT_TRUE`、1 `EXPECT_FALSE`、6 `EXPECT_LE`、8 `EXPECT_GE`〕/ 1 个 `CONTRACT: cxx14:18` 标记）与 3 条 C++14 负向 `tests/negative/cstdint/neg_cstdint_int64_t_not_weaker_than_int32_t.cpp`、`neg_cstdint_intptr_t_not_weaker_than_pointer.cpp`、`neg_cstdint_intmax_t_not_overaligned.cpp`（23–28 行，均带 `NEG-STD: c++14`、`NEG-EXPECT`、`NEG-LINE`）；既有 `tests/cxx14/cstdint/` 4 TU（14 TEST）、`tests/unit/cxx14/cstdint*` 5 个主 TU（21 TEST）+ 2 个辅助 TU、既有 cstdint 负向 1 条未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：5 个 cstdint C++14 TU 严格档 **19/19 PASS**（每编译器，x64）；`-m32` **19/19 PASS**（每编译器）；负向 `--module cstdint` **4/4 PASS**（每编译器）；独立 Ninja 构建 + `ctest -R cstdint` **10/10 PASS**；C++98 头探针 4 配置（两编译器 x64/-m32）compile rc=0；全量 purity 16/16 PASS（12:29 快照 913 测试源文件，R1–R16 全 0）；`check_contract_refs --module cxx14` 5/5 PASS（124 标记/31 文件）；includes/license/layer/platform 门禁 PASS；`git diff --check` rc=0、库头 `git diff` 为空 |
| 文件清单 | 新增 1 个 C++14 测试 TU + 3 条 C++14 负向 + 本报告；**未改** `include/cxx14/cstdint.hpp`、`include/cxx14/detail/platform/compiler/stdint.hpp`、`stdint_limits.hpp`、既有测试、共享平台头（`attributes.hpp` 仅只读引用）、`docs/test-contract/cxx14.md`、根文档、CMake、tools、version |
| 独立构建/验证目录 | `/tmp/w118b-3/`（`gtest/` 自建 `libgtest14.a`；`gtest32/` 自建 `libgtest32.a`；`csprobe/` 探针与产物；`build/` 为 bitset 阶段目录；`build-cstdint/` 本任务独立 CMake/Ninja 构建目录；未使用共享 `build-1.1.6-lead`，未做并发全量构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：`cstdint.hpp` 100 行中仅有 2 个 detail include + 28 个 `using detail::…` + 注释；三平台头中 `[[noreturn`/`[[deprecated`/`[[carries_dependency`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF*`/`alignas`/`alignof`/`thread_local`/`__thread` 全 0 命中，`noexcept`/`constexpr`/`static_assert`/`class`/`struct`/`template`/`operator new|delete` 亦全 0；公开面只有 28 个宿主定宽整型 `using` 转发 + 55 个宿主宏；0 个函数/类/模板声明点、0 个标准属性消费点、无对齐缺陷、无 TLS 公开 API/内部载体；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；三族结构性 N/A/边界登记为 B-10/B-11/B-12（与 cstddef 报告同族级边界，附 cstdint 证据），不新增宏/API、不伪造可选设施 |
| **P2** | **2** | ①新增 C++14 正/负向证据（1 TU + 3 负向）；②报告 + 契约增量交付（#18 证据追加、B-10–B-12 证据、负向 #16–#18、计数、§ 内容建议；`cxx14.md` 由 lead 汇总，本任务未编辑） |
| **B 类边界** | cstdint 并入族级 3 项（B-10–B-12，附 cstdint 证据） | **B-10** 标准属性零消费点（28 别名 + 55 宏无适用对象；`-Werror` 编译期哨兵）；**B-11** 28 别名对齐取宿主 ABI 自然对齐、无过对齐，C++14 无 aligned-new、over-aligned 堆分配不承诺；**B-12** TLS 无公开 API/内部载体（C++11+ 用户自建 `thread_local` 定宽整型；C++98 无 `thread_local`；不新增公开 TLS API） |
| **C 类（明确不提供）** | 不变 | cstdint 相关 C 类不变：`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供（wchar/信号原子域，非定宽整型，[cstdint.syn] 的 C 类）；极老平台无 C99 `<stdint.h>` 时不满足「C++98 + 定宽整型」支持面（结构性 C 类）；`nullptr_t`/`byte`/`is_final` 不属 cstdint。`thread_local` 不豁免 C 类 |
| **D 类** | 不变 | 无新增 |

- **P0 = 0 判定依据**（范围 §5）：① 标准属性：cstdint 公开面为 28 个标量整型别名（宿主整型 typedef 的 `using` 转发）+ 55 个宿主宏；C++14 [cstdint.syn] 对定宽整型别名与宏**不要求**任何属性，无 deprecated 名字、无函数声明点、无顺序依赖/`carries_dependency` 消费点；`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 均无适用对象；新增即伪造。② 对齐：`cxx14::intN_t` 等 28 个别名与宿主 `<stdint.h>` 类型**同一类型**（实测 `std::is_same` 28/28 为真），对齐/`sizeof` 由目标 ABI 自然提供，无库层人为 over-align/弱化；x64 与 i386 矩阵与 GCC 6.4/libstdc++ 基线一致（§2.1 E3）；`intptr_t` 对齐 == `void*`、`intmax_t` 对齐 <= `max_align_t` 由 `static_assert` 与负向锁定；`alignas` 类型/表达式标准拼写、`std::aligned_storage`、基础对齐 `operator new` 成立；C++14 无 aligned operator new，over-aligned 堆分配不由库保证（g++ 严格档 `-Werror=aligned-new=` 拒绝，clang 走基础 `operator new`；真实边界在标准/编译器层，按 B-11 登记而非伪造承诺）。③ TLS：标准 [cstdint.syn] 无 TLS 接口，库无缺口可补，不新增公开 TLS API；C++11+ 用户可自建 `thread_local cxx14::int64_t/intptr_t/int32_t`（新 TU 以真实线程锁定逐线程独立、地址稳定、对齐保持、动态初始化一次），C++98 无该设施（B-12）。
- **范围对照**：`接口属性审查范围.md` §5 的三族（标准属性、对齐、TLS）逐项落实；`docs/1.1.8计划书.md` 的 cstdint 审查任务（审计 + 正/负证据 + 契约增量/报告 + 本机验证）完成；`docs/铁面测试规范.md` R1–R16 与 `tests/cxx14/README.md` 约束全部遵守（§7）。
- **1.1.6 / 1.1.7 语义保持**：库头 0 改动（三头 `git diff --stat` 为空）；1.1.6/1.1.7 的 cstdint 结论（28 别名/55 宏取宿主 `typedef`/宏、宏展开告警与宿主逐条同形、B13-AUDIT-01/02/03 修正）原样保持；既有 4 个 C++14 TU 14 TEST、5 个 unit 目标 21 TEST、1 条既有负向未改动并重跑通过（§4.3）。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/cxx14.md`（cstdint 契约行 = 行 62 的 #18，维护者为 lead/umbrella-version task-203；`docs/test-contract/cstdint.md` 不存在，lead 已裁定不新建）；`docs/验证/1.1.6/cstdint.md`、`docs/验证/1.1.7/cstdint.md`（前序基线）。
- **口径**：**P0** = 公开面/库头中标准属性误用或伪消费、对齐错误或 over-aligned 假承诺、TLS 语义错误/未登记缺口、破坏 C++98/严格档兼容；**P1** = C++98 可近似但本轮未做；**B** = 标准/编译器/平台边界或本模块无适用项（不写成 A、不伪造）；**P2** = 测试/契约/文档；**C/D** = 明确不提供/内部名义项。
- **基线基准**：C++14 参照唯一基准 `third_party/gcc-6.4/`（`include/c++/6/cstdint`：`#include <stdint.h>` + `namespace std { using ::int8_t; … }`；`align`/`attribute`/`thread`/`noreturn`/`deprecated` 0 命中）；GCC 6.4 的 `max_align_t` 在 `<cstddef>`（`include/c++/6/cstddef:54-56`）而非 cstdint。宿主 `std` 仅作标准强制可观察语义补充；实现定义项锁 GCC 6.4 口径（定宽整型宽度/对齐/宏值）。
- **环境**：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；`cmake 4.2.3`、`ninja 1.13.2`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）/ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 探针）。GCC 6.4 仅作仓库源码参照，未实机运行；MSVC x64/x86 已实机复验（见文末修订）；ARM 未实机。
- **T0/T1 只读依赖**（未改共享平台头）：
  - `include/cxx14/detail/platform/compiler/stdint.hpp`（98 行）：`#include <cstddef>` 后按 C++98 宏门控临时定义 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 并 include 宿主 `<stdint.h>`，随后恢复（`:38-54`）；提供 `cxx14::detail::int8_t…uintmax_t`（宿主 typedef）。
  - `include/cxx14/detail/platform/compiler/stdint_limits.hpp`（439 行）：`#pragma GCC system_header`（`:38-40`，既有白名单）+ 55 个宿主 limit/常量宏转发与兜底；**本任务未改**。
  - `include/cxx14/detail/platform/compiler/attributes.hpp`（lead/T0 维护）：本模块公开头与测试 **0 引用**；仅探针（§2.1 E4/E5）只读验证其 `CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF*` 映射语义（CXX14 档 `alignas(n)`/`alignof(T)`/`[[noreturn]]`；旧编译器档 `__attribute__`/`__alignof__`）。
- **前序基线事实**（未改，摘录）：`cxx14/cstdint.hpp` 公开面 = `using detail::` 28 个定宽/least/fast/ptr/max 别名（`:61-96`）+ 55 个 `INT*_MIN/MAX`、`UINT*_MAX`、`INT_LEAST*`/`INT_FAST*`、`INTPTR_*`、`INTMAX_*`、`PTRDIFF_*`、`SIZE_MAX`、`*_C` 常量宏；`tests/cxx14/cstdint/` 1.1.7 后 4 TU / 14 TEST；`tests/unit/cxx14/cstdint*` 5 主 TU / 21 TEST + 2 辅助 TU；`tests/negative/cstdint/` 1 条既有（`neg_cstdint_int32_t_not_polymorphic.cpp`）。

## 2. 审计过程与逐项结论

### 2.1 方法与原始证据

所有命令在 `/home/wpx/桌面/tmp/cxx14-111-base` 执行；探针与日志在 `/tmp/w118b-3/csprobe/`。

| 证据 | 内容 | 结果 |
|---|---|---|
| **E1** 三平台头 grep | `grep -nE "\[\[|__attribute__|alignas|alignof|CXX14_(ALIGN|NORETURN|DEPRECATED|CARRIES|THREAD)|thread_local|__thread|noexcept|static_assert|constexpr|class |struct |template |operator new|operator delete|aligned_storage|max_align_t" include/cxx14/cstdint.hpp include/cxx14/detail/platform/compiler/stdint*.hpp` | **全 0 命中**；仅 `typedef` 32 处、`using detail::` 28 处；`CXX14_` 仅 include guard 与 `CXX14_DETAIL_STDINT_{LIMIT,CONSTANT}_MACROS_DEFINED`（stdint.hpp:38/42/48/50/52/54） |
| **E2** GCC 6.4 基线 | `third_party/gcc-6.4/include/c++/6/cstdint` | `#include <stdint.h>` + `namespace std { using ::intN_t; … }`；`grep -nE "align|attribute|thread|noreturn|deprecated"` 0 命中；`max_align_t` 在 `<cstddef>` 非 cstdint |
| **E3** 对齐探针 | `/tmp/w118b-3/csprobe/probe_cstdint.cpp`（28 别名 `sizeof`/`alignof` + `std::is_same` + 关系断言），四配置输出 `out_{g++,clang++}_{x64,m32}.txt` | x64 两编译器一致：exact/least 宽 1/2/4/8 对齐 1/2/4/8；fast 宽 1/8/8/8 对齐 1/8/8/8；ptr 8/8；max 8/8；`void*` 8；`max_align_t` 16（std 16）。i386：exact/least 宽 1/2/4/8 对齐 1/2/4/4；fast 宽 1/4/4/8 对齐 1/4/4/4；ptr 4/4；max 8/4；`void*` 4；`max_align_t` 16（g++ std 16，clang std 8）；**28 别名 `std::is_same` 全部 1**；`alignof(intptr)==alignof(void*)`、`alignof(intmax)<=alignof(max_align_t)` 均 1 |
| **E4** 属性/诊断探针 | `/tmp/w118b-3/csprobe/probe_attr.cpp`、`probe_diag{,2,3,4}.cpp` | `[[carries_dependency]]` 函数：g++ 报 `'carries_dependency' attribute ignored [-Werror=attributes]`、clang 接受；`[[noreturn]]` 非函数：g++ `'noreturn' attribute ignored [-Werror=attributes]`、clang `'noreturn' attribute only applies to functions`；`thread_local` 函数：g++ `storage class 'thread_local' invalid for function 'bad_fn'`、clang `'thread_local' is only allowed on variable declarations`；弱化 `alignas(1)` 全局变量：g++ 静默 rc=0、clang `requested alignment is less than minimum alignment of 4 for type 'cxx14::int32_t' (aka 'int')`；over-aligned `new over32()`（`struct alignas(32)`）：g++ 严格档报 `'new' of type 'over32' with extended alignment 32 [-Werror=aligned-new=]`（uses `void* operator new(std::size_t)`）、clang 严格档 rc=0 放行；`[[deprecated]]` 函数被调用触发 `-Werror=deprecated-declarations`（两编译器），只声明不调用则干净 |
| **E5** 用户侧对齐/TLS 探针 | `/tmp/w118b-3/csprobe/probe_attr.cpp`、`probe_diag*.cpp` 扩展 | g++/clang 严格档 rc=0：`alignas(类型)`/`alignas(表达式)`/over-aligned 栈对象/成员/放置 new/`::operator new`/`new int64_t`/`new int32_t[4]`/`std::aligned_storage<sizeof(intmax_t),alignof(intmax_t)>` 全部成立；`tls_int_record` 动态初始化主线程+子线程共 2 次；`thread_local cxx14::int64_t` 主线程 42、子线程 7、join 后主线程仍 42；`thread_local` 默认零初始化；输出 `aligns: save=8 align_type=4 align_expr=32 over32=8`、`new intmax: mod_align=0 mod_void=0` |
| **E6** 宏/告警面 | 55 宏（`INT*_MIN/MAX`、`UINT*_MAX`、`INT_LEAST*`/`INT_FAST*`、`INTPTR_*`、`INTMAX_*`、`PTRDIFF_*`、`SIZE_MAX` + `*_C`）；C++98 宿主基线对照 `/tmp/w118b-3/csprobe/lltest.cpp` | `INT64_C(7)`/`INTMAX_MAX` 在 C++98 `-Werror -pedantic-errors` 下的 `-Wlong-long`/`-Wc++11-long-long` 诊断与宿主 `<stdint.h>` **逐条同形**：x64 两编译器 rc=0；g++ -m32 `INT64_C` rc=1（`-Wlong-long`）而 `INTMAX_MAX` rc=0；clang++ -m32 两者 rc=1；`<cxx14/cstdint.hpp>` 与 `<stdint.h>` 结果一致（B13-AUDIT-03 保持） |
| **E7** C++98 头探针 | `/tmp/w118b-3/csprobe/probe_cstdint98.cpp`（`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -c`），两编译器 × x64/-m32 | **4 配置 compile rc=0**；验证 28 别名可用、`sizeof`/有符号性/`INT32_MAX`/`UINT32_MAX`/`INT32_C`/`UINT32_C`/`PTRDIFF_MAX`；64 位 LL 宏在 ILP32 `-pedantic-errors` 的告警见 E6（宿主同形，不写断言） |
| **E8** 门禁 | 见 §7（purity、contract_refs、includes、license、layer、platform、diff-check） | 全 PASS（12:31 快照） |
| **E9** 静态/关键断言 | 新 TU `static_assert` 124 处 | 对齐关系、`std::is_same`、`is_integral`/`is_signed`/`is_standard_layout`、`alignas` 目标对齐、`offsetof`、TLS 类型/对齐 |

### 2.2 逐项结论

#### 2.2.1 标准属性（`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`）——**B-10**

- cstdint 公开面 0 个函数/类/模板/命名空间声明点；28 个别名均为宿主整型 `typedef` 的 `using` 转发，55 个宏为宿主宏转发；C++14 [cstdint.syn] 不要求属性，亦无 deprecated 名字。三属性 0 适用/消费点（E1 全 0 命中）。
- 不新增属性/宏/API（范围 §5：无适用项登记 B/C，不伪造）。
- 新 TU 以 `-Werror` 下的全公开面使用充当 `[[deprecated]]` 编译期哨兵：任何公开别名/宏被加弃用属性会触发 `-Werror=deprecated-declarations`；文件作用域外部链接 `[[deprecated]]` 声明仅声明不调用保持干净（教训：放匿名 namespace 会触发 `-Wunused-function` 而被 `-Werror` 拒绝）。
- 用户侧 `[[noreturn]]` 函数 + 定宽整型别名的组合可用（`[[noreturn]] void throw_int32_code(cxx14::int32_t)` 抛 `int32_t`）。
- `[[carries_dependency]]` 在 g++ 为 ignored 告警、clang 接受（编译器差异，E4）；cstdint 无原子/顺序依赖消费面，不做正/负向断言。

#### 2.2.2 对齐（`alignof` / `alignas` / `aligned_storage` / `max_align_t` / over-aligned / `operator new`）——**B-11**

- 对齐来源：28 别名即宿主定宽整型 `typedef`（E3 `std::is_same` 28/28），对齐/布局由目标 ABI 自然提供；库层无 `alignas`/包装结构/人为过对齐，不存在「整数别名过对齐」或「弱化为 chars 载体」。
- GCC 6.4/libstdc++ 基线：x64 exact/least 对齐 1/2/4/8、fast8=1、fast16/32/64≥4、ptr==void*=8、intmax=8<=max_align_t=16；i386 对齐 1/2/4/4、fast 1/4/4/4、ptr=4、intmax=4<=max_align_t=16。本库 Linux g++/clang++ 实测与之一致（E3）；差异仅 `std::max_align_t` 归属 `<cstddef>`（i386 clang 宿主 8，本库 16，过对齐安全，B-11 已登记于 cstddef 报告）。
- macOS AppleClang 17 三机验证补记（`docs/验证/1.1.8-three-machine.md`）：宿主 `int_fast16_t` = `short`、对齐 2（实现定义，非库层弱化；仍 ≥ `int16_t` 对齐 2 且与 `std::int_fast16_t` 同型），`int_fast32_t`/`int_fast64_t` 与宿主一致；新 TU 原硬编码 `fast16/32/64 ≥ 4` 断言假设 Linux/GCC 6.4 口径，已改为与宿主 `std::int_fast*` 同型断言（`124 static_assert`），运行时 TE 断言不变。
- `alignof`/`alignas` 标准拼写：新 TU 以 `alignas(alignof(cx14::int32_t))` 类型形式与 `alignas(32)` 表达式形式、成员/栈对象/放置 new、over-aligned 栈对象与 `std::aligned_storage<sizeof(intmax_t), alignof(intmax_t)>` 锁定。C++14 标准模式未启用 `-faligned-new` 扩展，`new int64_t`/`new int32_t[4]` 走基础 `operator new`，地址对齐 == `alignof` 保持。
- over-aligned 堆分配（C++14 无 aligned operator new）：用户 `alignas(32)` 类型 `new` 在 g++ 严格档被 `-Werror=aligned-new=` 拒绝（走 `void* operator new(size_t)`），clang 严格档放行但标准不保证对齐全；库不伪造 aligned-new 承诺，登记 B-11。
- 弱化 `alignas` 的编译差异：g++ 对全局 `alignas(1)` 静默接受（按 1 对齐），clang 拒绝（E4）；该差异属编译器，不影响本库（库不写 `alignas`），不写负向/正断言（与 cstddef 报告口径一致）。
- 负向锁定下界：`int64_t` 不弱于 `int32_t`、`intptr_t` 不弱于 `void*`、`intmax_t` 不过对齐超出 `max_align_t`（§4.2）。

#### 2.2.3 TLS（`thread_local`）——**B-12**

- cstdint 公开面/实现 0 处 `thread_local`/`__thread`/`CXX14_THREAD`/TLS API（E1）；[cstdint.syn] 无 TLS 接口，标准无缺口可补；不新增公开 TLS API。
- C++11+ 用户可自建 `thread_local cxx14::int64_t`/`uintptr_t`/`int32_t`/`intmax_t`：新 TU 用两个真实线程（主线程 + `std::thread`）锁定逐线程独立、`tls_int_record` 动态初始化每线程一次（主+子 count==2）、主线程值不被子线程污染、地址稳定、对齐 == `alignof`、块作用域 `static thread_local` 独立、`offsetof` 不变。
- C++98 无 `thread_local`；`__thread` 不能承载动态初始化对象且非本库公开设施；C++98 下 TLS 不承诺，C 类不豁免。
- cstdint 头未使用任何内部 TLS 载体（`stdint*.hpp` 0 相关 token）；B-12 登记不新增 API。

#### 2.2.4 i386 / C++98

- i386（`-m32`）：5 个 cstdint C++14 TU 严格档 **19/19 PASS**（每编译器）；E3 对齐矩阵覆盖 i386；3 条负向断言在 i386 同样为假（`int64_t` 对齐 4 不弱于 `int32_t` 4；`intptr_t` 4 不弱于 `void*` 4；`intmax_t` 4 不超 `max_align_t` 16），故负向在 ILP32 亦编译失败，无 ABI 反转。
- C++98：cstdint 头与宏是 C++98 兼容面（B13）；E7 四配置 strict compile rc=0；E6 确认 64 位 LL 宏在 ILP32 C++98 `-pedantic-errors` 下与宿主 `<stdint.h>` 逐条同形（不新增告警、不修复宿主告警）。
- `max_align_t` 是 cstddef 面（非 cstdint），cstdint 负向仅以 `[cstddef.syn]` 上界关系引用它；cstdint 头自身不依赖 cstddef 公开面（`cstdint.hpp` 不 include `cstddef.hpp`；`stdint.hpp` 仅 include 宿主 `<cstddef>` 供 `size_t`/`PTRDIFF` 类宏）；新负向 `neg_cstdint_intmax_t_not_overaligned.cpp` 显式 include 两公开头，符合「只 include 公开聚合头」。

#### 2.2.5 与 GCC 6.4 对照

- GCC 6.4 `cstdint` 为 `#include <stdint.h>` + `using ::…`（E2），与本库 `using detail::…` 转发宿主 typedef 的结构等价；28 别名对齐/宽度/x64 与 i386 关系一致（E3）。
- GCC 6.4 无 cstdint 属性/对齐/TLS 实现；本库亦无，0 差异。
- 库头 0 改动，1.1.7 已锁的 B13-AUDIT-01/02/03 结论（fast 族同型、旧 glibc C++98 宏门控、宏告警同宿主）保持（E6）。

## 3. P0 判定与修复

- **P0 = 0**：cstdint 公开面三族均无应修而未修的公开面缺陷；**库文件 0 改动**：
  - `include/cxx14/cstdint.hpp`：100 行，0 改动；
  - `include/cxx14/detail/platform/compiler/stdint.hpp`：98 行，**未改**（无需 P0 修复；未触及共享平台头）；
  - `include/cxx14/detail/platform/compiler/stdint_limits.hpp`：439 行，**未改**；
  - `include/cxx14/detail/platform/compiler/attributes.hpp`、`stddef.hpp`：**只读引用、未改**。
- 判定理由见 §0/§2.2：标准属性无适用对象、整型别名对齐由宿主 ABI 保证且无过对齐、TLS 无公开面。没有「为满足检查清单而新增属性/对齐/TLS 设施」的伪造改动。

## 4. 测试变更

### 4.1 新增 C++14 正向 TU

`tests/cxx14/cstdint/cstdint_cxx14_align_attr_tls_test.cpp`（690 行，5 TEST，124 `static_assert`，121 `EXPECT_*`，1 个 `// CONTRACT: cxx14:18` 标记；只 include `<cxx14/cstdint.hpp>`、`<cxx14/cstddef.hpp>` 两公开头 + 宿主标准头 `<cstddef>`/`<cstdint>`/`<cstddef>`/`<new>`/`<thread>`/`<type_traits>` + gtest，0/internal macro 引用）：

| TEST | 锁定内容 |
|---|---|
| `ExactAndLeastAliasesMatchGcc64Alignment` | 8 个 exact + 8 个 least 别名：`sizeof`/`alignof`/`std::is_same` 宿主同型/`is_integral`/`is_signed`/有符号与无符号对应、GCC 6.4 关系（宽 1/2/4/8 对齐 1/2/4/8；64 位对齐 == `std::int64_t`；least==exact；有/无符号对齐一致） |
| `FastPointerAndMaxAliasesMatchGcc64Alignment` | 8 个 fast + ptr + max 别名：fast8 对齐 1、fast16/32/64 不弱于对应 exact 且与宿主 `std::int_fast*`/`std::uint_fast*` 同型（Linux/GCC 6.4 为 ≥4；Apple `int_fast16_t`=short 对齐 2）；`intptr_t` 对齐 == `void*`；`intmax_t` 对齐 <= `max_align_t` 且 == `std::intmax_t`；`intmax_t`/`uintmax_t` 同对齐；`ptr`/`max` 宽度与 GCC 6.4 一致 |
| `AlignasAlignedStorageAndOperatorNewHonorIntegerAlignment` | `alignas(alignof(cx::int32_t))` 类型形式、`alignas(32)` 表达式形式成员/栈对象/放置 new；`std::aligned_storage<sizeof(intmax_t), alignof(intmax_t)>`；`::operator new(sizeof(intmax_t))` 与 `::operator new(sizeof(int32_t)*4)` 的地址对齐 == `alignof`；`new cx::int64_t`/`new cx::int32_t[4]` 基础对齐；over-aligned 放置 new 成员值/对齐保持 |
| `PublicIntegerSurfaceWorksWithUserAttributes` | 用户侧 `[[noreturn]]` 函数（抛 `int32_t` 并由 TEST 捕获）；文件作用域 `[[deprecated]]` 声明仅声明不调用（`-Werror` 干净）；全部 28 别名与 55 宏在 `-Werror` 下使用（`[[deprecated]]` 误加哨兵）；`[[noreturn]]` 函数返回路径不可达、无告警 |
| `ThreadLocalIntegerAliasesArePerThreadAndAligned` | `thread_local tls_int_record` 动态初始化计数（主+子==2，主线程地址/值恒定）；`thread_local int64_t/intptr_t/int32_t` 逐线程独立（子线程改值，主线程保持）；块作用域 `static thread_local int32_t`；TLS 地址稳定、对齐 == `alignof`；`offsetof` 字段关系；`intptr_t` 与指针互转保真（`g_tls_value` 地址经 `intptr_t` 往返） |

- 静态断言经 `alias_alignment_contract<T>` 模板对每个别名锁定「对齐 >0、对齐 <= sizeof、sizeof 整除对齐、对齐 <= `alignof(max_align_t)`、`std::alignment_of` 等价、非类类型」；再对 28 别名逐一锁定 GCC 6.4 关系（§2.1 E3/E9）。
- `[[deprecated]]` 声明放在匿名 namespace 外文件作用域（外部链接）以避免 `-Wunused-function`；前面先出现过一次内部/匿名声明导致 `-Werror=unused-function`，已修正。
- 调试中修正 1 处子线程指针断言（`child_pointer_assigned` 与子线程记录的 `&g_tls_value` 地址比较；初版误与 `&child_value_address` 比较），修正后 4 配置全绿。

### 4.2 新增 C++14 负向

| 文件（`tests/negative/cstdint/`） | 断言行 | NEG-EXPECT | 覆盖契约/语义 |
|---|---|---|---|
| `neg_cstdint_int64_t_not_weaker_than_int32_t.cpp`（25 行） | `static_assert(alignof(cxx14::int64_t) < alignof(cxx14::int32_t), …)` | `static assertion failed|static_assert failed|static_assertion<false>` | `int64_t` 不得弱对齐于 `int32_t`（若退化 packed/chars 载体则变为真→COMPILED） |
| `neg_cstdint_intptr_t_not_weaker_than_pointer.cpp`（23 行） | `static_assert(alignof(cxx14::intptr_t) < alignof(void *), …)` | 同上 | 指针宽度别名与 `void*` 同/更强对齐（[cstdint.syn] 往返语义的前置布局条件） |
| `neg_cstdint_intmax_t_not_overaligned.cpp`（28 行） | `static_assert(alignof(cxx14::intmax_t) > alignof(cxx14::max_align_t), …)`（include cstddef+cstdint） | 同上 | 最大宽度别名不得人为过对齐超出 `max_align_t` 上界（或 `max_align_t` 上界失效） |

- 三条均 `// NEG-STD: c++14`、`// NEG-EXPECT: …`、断言行 `// NEG-LINE:`；只 include 公开头；正确实现下断言恒假（x64/i386 均验证），故编译失败 PASS；若实现回归为真则编译通过并被判 COMPILED 失败。
- 0 条既有负向改动；新目录 `tests/negative/cstdint/` 由 `--module cstdint` 识别（4 项：1 既有 + 3 新）。

### 4.3 既有测试重跑（未改动）

- `tests/cxx14/cstdint/` 4 个既有 TU（14 TEST）：严格档两编译器 x64 与 `-m32` 全部 compile rc=0、PASS（6+1+4+3）；ctest 一并通过。
- `tests/unit/cxx14/cstdint*` 5 主 TU / 21 TEST + 2 辅助 TU：ctest `cxx14_test_unit_cxx14_cstdint_{const,conv,ref,special_members,test}_test` 5/5 Passed。
- 既有负向 `neg_cstdint_int32_t_not_polymorphic.cpp`：`--module cstdint` PASS（两编译器）。
- 既有测试文件 0 修改；未改 `tests/CMakeLists.txt`（GLOB 自动注册新 TU，ctest 已自动出现 `cxx14_test_cxx14_cstdint_cstdint_cxx14_align_attr_tls_test`）。

### 4.4 旧 worker scratch 复用与纠正

- 本任务无失败 worker 遗留 scratch 可复用（task-193 由此前队列状态接续；`/tmp/w118b-3/csprobe/` 为本 worker 本任务自建）。未复制任何未审阅的旧文件入仓库；新 TU/负向为本任务原创并经两编译器 + 双 ABI 实跑。

## 5. B/C/D 边界

| 编号 | 边界/结论 | 类别 | cstdint 证据 | 处理 |
|---|---|---|---|---|
| **B-10**（与 cstddef 报告同族级） | **标准属性零消费点（1.1.8）**：cstdint 公开面为 28 个宿主整型 `using` 转发 + 55 个宿主宏，0 个函数/类/模板声明点；`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 均无适用/消费点；C++14 [cstdint.syn] 不要求属性；不伪造；`-Werror` 下全公开名使用作 deprecated 哨兵；`[[carries_dependency]]` g++ ignored/clang 接受属编译器差异 | B 类（无适用项 + 编译器边界） | E1 三头 grep 0 命中；E4 属性探针；新 TU `PublicIntegerSurfaceWorksWithUserAttributes`（用户 `[[noreturn]]` + `[[deprecated]]` 声明 + 28 别名/55 宏 `-Werror` 哨兵） | 不新增宏/API/属性；若公开面新增函数/声明点须重审；见本报告 B-10 |
| **B-11**（同族级） | **对齐口径与边界（1.1.8）**：28 别名取宿主 `<stdint.h>` typedef 自然对齐（无库层 over-align/弱化）；x64 对齐 1/2/4/8、fast8=1、fast16/32/64≥4、ptr==void*=8、intmax=8<=max_align_t=16；i386 1/2/4/4、fast 1/4/4/4、ptr=4、intmax=4<=16；`max_align_t` 属 cstddef（i386 clang 宿主 std 8 而本库 16 属过对齐，安全）；C++14 无 aligned `operator new`（over-aligned `new`：g++ 严格档 `-Werror=aligned-new=` 拒绝，clang 走基础 `operator new`）；弱化 `alignas` g++ 宽松/clang 拒绝；C++98 ILP32 `INT64_C`/`INTMAX_MAX` 的 `-Wlong-long` 与宿主同形 | B 类（实现定义/标准/编译器边界） | E3 探针对齐矩阵（四配置）；E4/E5 诊断与用户探针；E6 宿主对照；新 TU 124 `static_assert`；负向 `int64_t`/`intptr_t`/`intmax_t` 三条 | 不承诺 over-aligned 堆分配、不承诺弱化 `alignas`；不新增对齐设施；见本报告 B-11 |
| **B-12**（同族级） | **TLS（1.1.8）**：cstdint 无公开 TLS API/内部载体（`thread_local`/`__thread`/`CXX14_THREAD` 0 命中）；[cstdint.syn] 无 TLS 接口；C++11+ 用户可自建 `thread_local` 定宽整型（逐线程独立、地址稳定、动态初始化一次、对齐保持）；C++98 无 `thread_local`；`__thread` 不承载动态初始化对象；不新增公开 TLS API；`thread_local` 不豁免 C 类 | B 类（语言级缺口；不新增公开 TLS API） | E1 grep；新 TU `ThreadLocalIntegerAliasesArePerThreadAndAligned`（主+`std::thread`）；探针 E5 `tls_int_record` count=2 / 主 42 子 7 | 不新增公开 TLS API；见本报告 B-12 |
| **C-1**（不变） | `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供（四宏属 wchar/信号原子域，非定宽整型；[cstdint.syn] C 类） | C 类 | cxx14.md #18 备注；cstdint 头无此四宏（E6 宏集合不含） | 不变，不新增；无新负向（既有契约已记） |
| **C-2**（不变） | 极老平台无 C99 `<stdint.h>` 时不满足「C++98 + 定宽整型」支持面（结构性 C 类） | C 类（结构） | cxx14.md #18 备注；本任务新 TU/负向均要求 C99 宿主头 | 不变 |
| **D** | 无新增 D 类 | — | — | — |

- C 类说明：`nullptr_t`/`byte`/`is_final` 属 cstddef/cxx14 契约面，不在 cstdint 公开面出现；不重复登记为 cstdint C。cstdint 的 C 类仍为上述 2 项，`thread_local` 不豁免。

## 6. P1/P2 与契约增量交付清单

### 6.1 P1 / P2

- **P1：0**。无 C++98 可近似未做项：cstdint 的 C++98 面（28 别名 + 55 宏）已由既有 unit 目标与 E6/E7 探针覆盖；C++14 的 `alignof`/`alignas`/`thread_local`/标准属性在 cstdint 无适用消费点，不伪造近似。
- **P2：2**：①正/负向测试（§4.1/§4.2）；②本报告 + 契约增量（§6.2，交 lead 写入 `docs/test-contract/cxx14.md`，本任务未编辑该文件；不新建 `docs/test-contract/cstdint.md`）。另：`--module cstdint` 在纯度/契约门禁不存在（cstdint 无独立契约文件，属 cxx14 伞头契约），已在 §7 说明；请 lead 汇总结论时采用全量 purity + `--module cxx14` 口径，并把 `--module cstdint` 纳入负向模块列表。

### 6.2 契约增量（交付 lead 汇总，本任务不编辑 `docs/test-contract/cxx14.md`）

> 以下为**建议文本**，行号以当前工作树 `docs/test-contract/cxx14.md` 为基准（§0 行 13、§1 行 62、§4 负向表 #13 之后、§7 B-8 之后）；由 lead/umbrella-version 决定最终措辞、编号与是否新增 A 行。若 `cxx14.md` 已被并行修改，请按内容匹配。本任务未写 `cxx14.md`、未建 `docs/test-contract/cstdint.md`；与 cstddef 报告的增量（#19 证据、B-10–B-12、负向 #14/#15、计数 4 TU/18 TEST）合并时请去重。

**(a) A/B/C/D 行变更**

- **#18（行 62，A 行）「测试用例/测试证据」列末尾追加 5 个 TEST**：
  `cxx14/cstdint/cstdint_cxx14_align_attr_tls_test.cpp:TEST(CstdintCxx14AlignAttrTls, ExactAndLeastAliasesMatchGcc64Alignment)`；`...:TEST(CstdintCxx14AlignAttrTls, FastPointerAndMaxAliasesMatchGcc64Alignment)`；`...:TEST(CstdintCxx14AlignAttrTls, AlignasAlignedStorageAndOperatorNewHonorIntegerAlignment)`；`...:TEST(CstdintCxx14AlignAttrTls, PublicIntegerSurfaceWorksWithUserAttributes)`；`...:TEST(CstdintCxx14AlignAttrTls, ThreadLocalIntegerAliasesArePerThreadAndAligned)`。
- **#18 备注列末尾追加**：`1.1.8 属性审查：公开面 0 个标准属性消费点（不伪造）；28 别名取宿主 typedef 自然对齐、无过对齐（B-11），C++14 无 aligned operator new；TLS 无公开 API/内部载体（B-12）；x64/i386 对齐矩阵与 GCC 6.4 基线由新 TU 锁定`。若 lead 选择新增 A 行（如 cstddef 报告备选 #22），则把上述 5 TEST 与 B 证据放新行，并把新 TU 标记改为 `// CONTRACT: cxx14:22`（当前为 `// CONTRACT: cxx14:18`）；两方案任选其一，本报告默认「扩 #18」。
- **B 行**：**建议沿用 cstddef 报告提出的族级 B-10/B-11/B-12，并在各行追加 cstdint 证据列**（三族是 1.1.8 全库族级边界，按族编号可避免每模块重复编号；cstdint 证据见 §5 表与 §2.2）。若 lead 改为按模块独立编号，则 cstdint 为 B-12（标准属性零消费点）/B-13（对齐口径与 over-aligned/编译器边界）/B-14（TLS 无公开 API/无内部载体），语义与证据同 §5。
- **C/D 类不变**：cstdint 相关 C 类仍为 `WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供与极老宿主无 C99 `<stdint.h>` 结构性 C；D 类无新增。

**(b) 计数同步（§0 行 13 与「完成状态」行）**

- `tests/cxx14/cstdint/`：**4 TU / 14 TEST → 5 TU / 19 TEST**（+`cstdint_cxx14_align_attr_tls_test.cpp`，5 TEST）。
- cxx14 模块自有目录合计：若同时采纳 cstddef 报告（`tests/cxx14/cstddef/` 3 TU/13 TEST → 4 TU/18 TEST），则 **9 TU / 34 TEST → 11 TU / 44 TEST**（cxx14 2/7、cstdint 5/19、cstddef 4/18）；若仅本任务，**9/34 → 10 TU/39 TEST**。请 lead 按最终合并结果取数；全量 `tests/cxx14/` 1.1.7 冻结 96 TU，1.1.8 新增由各模块报告汇总，本任务不锁总数。
- 负向：`tests/negative/cstdint/` **1 → 4 条**（新增 3 条，`NEG-STD: c++14`）；`tests/negative/cxx14/` 保持 13 条。若把 cstddef/cstdint 负向并入 `cxx14.md` §4 全局编号：cstddef 报告建议 #14/#15，本任务建议 cstdint 为 **#16/#17/#18**，负向清单总数 **13 → 18**；若 §4 只列 `tests/negative/cxx14/`，则另行在 §0/§4 注明「cstddef 目录 2 条、cstdint 目录 4 条（含 1 条 1.1.7 既有），分别以 `--module cstddef`/`--module cstdint` 运行」。
- 契约标记：新增 TU 含 1 个 `// CONTRACT: cxx14:18`；12:31 实测 `check_contract_refs --module cxx14` 为 **124 个标记 / 31 个文件**（含本 TU 与并行 worker 新增，无幽灵标记；cstddef 12:02 为 123/30）；若并行 worker 后续另有新增，以命令输出为准。

**(c) 负向清单（§4 负向表，紧接 cstddef 建议的 #14/#15 后追加；若 lead 仅取全局表则如下）**

| # | 用例 | 文件 | NEG-EXPECT | 期望 |
|---|---|---|---|---|
| 16 | `int64_t` 对齐弱于 `int32_t`（`alignof(cxx14::int64_t) < alignof(cxx14::int32_t)`） | `tests/negative/cstdint/neg_cstdint_int64_t_not_weaker_than_int32_t.cpp`（`NEG-STD: c++14`） | `static assertion failed\|static_assert failed\|static_assertion<false>` | 编译失败 |
| 17 | `intptr_t` 对齐弱于 `void*`（`alignof(cxx14::intptr_t) < alignof(void *)`） | `tests/negative/cstdint/neg_cstdint_intptr_t_not_weaker_than_pointer.cpp`（`NEG-STD: c++14`） | 同上 | 编译失败 |
| 18 | `intmax_t` 过对齐超出 `max_align_t`（`alignof(cxx14::intmax_t) > alignof(cxx14::max_align_t)`） | `tests/negative/cstdint/neg_cstdint_intmax_t_not_overaligned.cpp`（`NEG-STD: c++14`） | 同上 | 编译失败 |

并在 §0 负向计数处注明「+ `tests/negative/cstdint/` 4 条（1 既有 + 3 新；`--module cstdint` 可跑）」。

**(d) § 内容建议（新增或并入现有节，供 lead 写入伞头契约）**

- §1 表 #18 备注：追加 1.1.8 实测对齐矩阵（x64 `int64_t` 8、fast16/32/64≥4、`intptr_t`=8、`intmax_t`=8 ≤ `max_align_t` 16；i386 `int64_t` 4、fast 1/4/4/4、`intptr_t`=4、`intmax_t`=4 ≤ 16；两编译器 `std::is_same` 28/28）。
- §7 B-8 宏白名单：本轮**未新增/重命名任何宏**（cstdint 55 宏已在 B-8 ⑤ 计数内，cstdint 0 新宏；若 lead 汇总 1.1.8 全模块宏增量，cstdint 贡献 **0**）。
- §9 或新增「1.1.8 属性族（cstdint）」小节正文建议：写明三族结构性 N/A、B-10–B-12 的 cstdint 证据、新 TU 5 TEST、负向 #16–#18、C 类 2 项不变、验证命令与结果、未执行声明（引本报告 §7）、`--module cstdint` 不存在 → 用全量 purity + `--module cxx14`；不新建 `docs/test-contract/cstdint.md`。
- 提醒：`docs/验证/1.1.8/cstdint.md`（本报告）为 cstdint 唯一新增文档；cstdint 契约行在 `cxx14.md`。

## 7. 验证与证据（真实执行）

环境：Ubuntu 26.04.1 LTS x86_64；g++ 15.2.0；clang++ 22.1.2；分支 `ver118/integration` @ `069fe61a`；独立目录 `/tmp/w118b-3/`；gtest 静态库 `/tmp/w118b-3/gtest/{gtest-all.o,gtest_main.o,libgtest14.a}`（自建，`-std=c++14`）与 `/tmp/w118b-3/gtest32/{gtest-all.o,gtest_main.o,libgtest32.a}`（自建，`-m32`）。

| 项 | 命令 | 结果 |
|---|---|---|
| 新 TU x64 严格档 | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -Ithird_party/googletest/include tests/cxx14/cstdint/cstdint_cxx14_align_attr_tls_test.cpp /tmp/w118b-3/gtest/gtest-all.o /tmp/w118b-3/gtest/gtest_main.o -o /tmp/w118b-3/csprobe/bin/g++_cstdint_cxx14_align_attr_tls_test && …`；clang++ 同 | compile rc=0、0 告警；`[  PASSED  ] 5 tests.`（每编译器） |
| 新 TU `-m32` | 同上加 `-m32`（gtest32 对象） | compile rc=0；`[  PASSED  ] 5 tests.`（g++ 与 clang++） |
| cstdint 全部 C++14 TU 严格档 | 对 `tests/cxx14/cstdint/*.cpp` 5 个 TU 分别按上行编译运行（两编译器，x64 与 `-m32`） | x64：每编译器 **19/19 PASS**（6+5+1+4+3），compile rc=0 全 0 告警；`-m32`：每编译器 **19/19 PASS** |
| C++98 头探针 | `g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -c /tmp/w118b-3/csprobe/probe_cstdint98.cpp -o …`；clang++ 同；各加 `-m32` | **4 配置 compile rc=0**；64 位 LL 宏告警面与宿主 `<stdint.h>` 逐条同形（E6：g++ -m32 `INT64_C` rc=1/`INTMAX_MAX` rc=0；clang++ -m32 两者 rc=1；x64 两编译器 rc=0；cstdint 与宿主一致） |
| 探针（对齐/属性/TLS） | `/tmp/w118b-3/csprobe/probe_cstdint.cpp`、`probe_attr.cpp`、`probe_diag{,2,3,4}.cpp`、`lltest.cpp`、`base_stdint98.cpp`、`probe_cstdint98.cpp` | 输出见 §2.1 E3–E7（全部真实执行；诊断探针按预期报错/通过） |
| C++14 负向 | `python3 tools/run_negative_tests.py --repo . --module cstdint --cxx g++`；`--cxx clang++` | **4 项 PASS、FAIL 0**（1 既有 + 3 新；两编译器） |
| 独立 CMake/Ninja 构建 | `cmake -S . -B /tmp/w118b-3/build-cstdint -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_COVERAGE=OFF`；`ninja -C /tmp/w118b-3/build-cstdint`（10 个 cstdint 目标：5 cxx14 + 5 unit） | configure rc=0、build rc=0（0 warning）；`ctest --test-dir /tmp/w118b-3/build-cstdint -R cstdint --output-on-failure` → **10/10 passed**（0.06s；含新 TU `cxx14_test_cxx14_cstdint_cstdint_cxx14_align_attr_tls_test`） |
| 纯度（全量） | `python3 tools/test_purity.py --repo . --gate`；`python3 tools/test_purity.py --repo . --module cxx14 --gate` | **PASS，16 项 FAIL 0（R1–R16 全 0）**；12:29 快照 **913 个测试源文件**（gtest TU 443、辅助 TU 35、负向 400、helper 头 35；C++14 标准模式目录 112；含本任务 3 条负向与新 TU）；`--module cstdint` 为未知模块（§6.1）；`--module cxx14` 16/16 PASS（R1–R16 全 0） |
| 契约引用 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | **5 项 FAIL 0**（A/B 接口契约行 14 条；B 边界行 0 条；契约标记 **124 个 / 31 个文件**；新 TU 的 1 个标记已纳入） |
| 其它门禁（12:31 快照） | `check_test_includes.py --repo .`、`check_license_headers.py --repo .`、`layer_guard.py --repo . --gate`、`platform_guard.py --repo . --gate`、`git diff --check` | includes PASS（1370 条 cxx14 include，允许 21 头，0 细粒度/detail include）；license total=1075 derived=68 self=1007 bad=0；layer PASS（161 头/648 边/0 违规）；platform 10 项 FAIL 0；`git diff --check` rc=0 |
| 变更范围核对 | `git status --porcelain -- include/cxx14/cstdint.hpp include/cxx14/detail/platform/compiler/stdint.hpp include/cxx14/detail/platform/compiler/stdint_limits.hpp tests/cxx14/cstdint tests/negative/cstdint docs/验证/1.1.8/cstdint.md docs/test-contract/cxx14.md`；`git diff --stat -- include/cxx14/cstdint.hpp include/cxx14/detail/platform/compiler/stdint.hpp include/cxx14/detail/platform/compiler/stdint_limits.hpp` | 本任务新增：`?? tests/cxx14/cstdint/cstdint_cxx14_align_attr_tls_test.cpp`、`?? tests/negative/cstdint/neg_cstdint_int64_t_not_weaker_than_int32_t.cpp`、`?? tests/negative/cstdint/neg_cstdint_intmax_t_not_overaligned.cpp`、`?? tests/negative/cstdint/neg_cstdint_intptr_t_not_weaker_than_pointer.cpp`；三库头 `git diff` 为空（库 0 改动）；`git diff --check` rc=0；未 commit/切分支/恢复/清理 |

> **未执行声明**：① MSVC x64/x86 已实机复验；GCC 6.4 仅 `third_party/gcc-6.4/` 源码对照、未实机；ARM 或其它架构未运行；② 未执行三机/全量 ctest 与全量构建（仅 `build-cstdint` 的 10 个 cstdint 目标 + 负向/purity 门禁；全量验收留给 lead 集成冻结后复跑）；③ `-m32` 跑了 5 个 cstdint C++14 TU 与 C++98 探针，未跑完整 `-m32` ctest/负向套件（负向工具为 x64 编译）；④ 未对既有 5 个 unit 目标逐 TU 以 C++98 严格档手工重编（经 ctest 默认旗标通过；1.1.7 已严格验、本轮未改）；⑤ 全量 purity/门禁为 12:31 工作树快照（并行 worker 持续新增文件），集成冻结后由 lead 重跑；⑥ 未运行 `--module cxx14`/`--module cstddef` 负向集合（仅 `--module cstdint` 4 项；cxx14/cstddef 由各自报告覆盖）；⑦ Windows/MSVC 上定宽整型对齐与 `alignas` 表示已在 x64/x86 复验（见文末修订）；⑧ 未做 `-faligned-new` 路径（C++14 标准模式外，按 B-11 不承诺）；⑨ 未对 `[[carries_dependency]]` 做正/负向断言（g++/clang 诊断不同，按 B-10 登记）。

## 8. 跨模块、风险与交接

1. **共享平台头只读**：未改 `include/cxx14/detail/platform/**`（`attributes.hpp` 只读、`stddef.hpp` 只读；`stdint.hpp`/`stdint_limits.hpp` 未改）；未改 `cxx14.hpp`/`version.hpp`/`tests/CMakeLists.txt`/根文档/tools/其它模块；未 commit/切分支/push/ssh。
2. **契约文件边界**：未编辑 `docs/test-contract/cxx14.md`；未新建 `docs/test-contract/cstdint.md`（lead 已裁定）；契约增量全部在 §6.2，供 lead/umbrella-version task-203 汇总。若 lead 采纳 cstddef 的 B-10–B-12，则 cstdint 证据直接并入同三行；若按模块编号，则顺延 B-12–B-14。
3. **`-m32` C++98 long long 告警**：`INT64_C`/`INTMAX_MAX` 在 ILP32 C++98 `-pedantic-errors` 触发 `-Wlong-long`/`-Wc++11-long-long`，与宿主 `<stdint.h>` 逐条同形（E6 实测）；不是本库新增告警面，不属 P0；C++98 用户按宿主惯例处理或避开 `-pedantic-errors` 的 LL 展开。若 lead 的 1.1.8 验收含 `-m32 -std=c++98 -pedantic-errors` 全量，请知悉该既有口径（cxx14.md #18 已记 B13-AUDIT-03）。
4. **合并注意**：`tests/cxx14/cstdint/` 由 CMake GLOB 自动发现，新 TU 已自动注册（ctest 10/10 实测）；`tests/negative/cstdint/` 已有既有 1 条 + 新增 3 条，`run_negative_tests.py --module cstdint` 识别并 4/4 PASS；`docs/验证/1.1.8/cstdint.md` 为本任务唯一新增文档。
5. **并行 worker 计数**：当前 `tests/cxx14/` 有多个 1.1.8 新 TU（本任务写域外，未触碰），§0/§6.2 的全量计数为 12:31 快照；cstdint 自身 5 TU/19 TEST、负向 4 条为确定值。
6. **残余风险**：28 别名对齐完全随宿主 ABI（GCC 6.4/glibc 口径已锁）；若未来工具链把 `int_fast16_t` 等改成非自然对齐（如 1 字节）或 `intmax_t` 过对齐，负向/正断言会报警；C++14 无 aligned-new 属标准缺口，不承诺 over-aligned 堆分配；`max_align_t` 对齐归 cstddef（B-11 已由 cstddef 报告主责）。
7. **交接 lead**：完成 task-193（本文、测试、负向、报告）后按 lead 指示从 `team_task_list(status=pending, ready=true)` 领取下一个 ready 且 unowned 的 1.1.8 模块任务（若 owner 仍为旧 `w118-*` 等 lead reassign；不 claim 他人任务）。

## 9. 结论

- **P0 = 0**：cstdint 在 1.1.8 标准属性 / 对齐 / TLS 三族均无应修而未修的公开面；库头（`cstdint.hpp` 100 行、`stdint.hpp` 98 行、`stdint_limits.hpp` 439 行）**0 改动**，1.1.6/1.1.7 语义（28 别名/55 宏宿主转发、B13-AUDIT-01/02/03）保持。
- **P1 = 0**；**P2 = 2**（新增 1 个 C++14 TU 5 TEST / 124 `static_assert` / 121 `EXPECT_*` + 3 条 C++14 负向；本报告与 §6.2 契约增量交付）。
- **B 类**：并入族级 B-10（标准属性零消费点）、B-11（对齐与 over-aligned/编译器边界）、B-12（TLS 无公开 API/内部载体）并补 cstdint 证据；C 类 2 项不变（`WCHAR_MIN/MAX`、`SIG_ATOMIC_MIN/MAX` 不提供；极老无 C99 `<stdint.h>` 结构性 C），D 类不变。
- **验证摘要**（真实执行，g++ 15.2.0 / clang++ 22.1.2）：cstdint 全部 C++14 TU 严格档每编译器 **19/19 PASS**（x64 与 `-m32`）；负向 `cstdint` **4/4 PASS**（两编译器）；C++98 头探针 4 配置 compile rc=0；独立 Ninja `ctest -R cstdint` **10/10 PASS**；全量 purity **16/16 PASS**（12:29 快照 913 测试源文件）；`check_contract_refs --module cxx14` 5/5（124 标记/31 文件）；includes/license/layer/platform 门禁 PASS（12:31 快照）；`git diff --check` rc=0。
- **契约增量**：#18 证据/备注追加（或新 A 行备选）、B-10–B-12 cstdint 证据（或 B-12–B-14）、负向 #16–#18、计数（cstdint 5 TU/19 TEST；负向 cstdint 1→4、全局 13→18；cxx14 自有 9/34→11/44 含 cstddef）、§ 内容建议——全部见 §6.2，待 lead 写入 `docs/test-contract/cxx14.md`；不新建 `docs/test-contract/cstdint.md`。
- **未执行项**见 §7 声明；跨模块风险与交接见 §8。


## MSVC 复验修订（1.1.8 集成收尾）

- **触发**：MSVC x64 首轮全量 ctest 中 `ThreadLocalIntegerAliasesArePerThreadAndAligned` 的绝对构造计数断言失败（期望 1/1/2，实际 3/3/5）。根因同 cstddef：MSVC 对动态初始化 `thread_local` 每线程可构造 2 次（隔离探针确认），绝对计数不可移植。
- **修订**：测试改为相对断言——首次访问后 `record_ctor_count_after_init >= 1`；同线程写后计数不变；子线程看到初值 `77/3`、独立写入，结束后主线程值保持；全局计数 `> record_ctor_count_after_init`。不修改库实现。
- **结果**：MSVC x64 / x86 严格档全量 ctest 均 **447/447 PASS**；新 TU 5/5 PASS；GCC/Clang 本地继续 PASS。
- **说明**：`g_tls_record_ctor_count` 为普通 `int`，断言阶段仅主线程写；子线程写各自 TLS 值，无共享写竞争。见 `docs/验证/1.1.8-three-machine.md`。
