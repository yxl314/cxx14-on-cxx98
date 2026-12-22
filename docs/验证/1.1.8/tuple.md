# tuple 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.8（标准属性 `[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`；对齐 `alignas` / `alignof` / `CXX14_ALIGNAS` / `CXX14_ALIGNOF` / `CXX14_ALIGNOF_DIRECT` / `CXX14_ALIGNED_TYPE` / over-aligned / `operator new`；TLS `thread_local` 载体与公开 API 缺口） |
| 模块 | `tuple`：公开聚合头 `include/cxx14/tuple/tuple.hpp`（4440 行）；**库实现 0 改动**（`include/cxx14/tuple/**` 未改） |
| 任务 | `task-200`（1.1.8 审查线程池，owner `w118b-2`） |
| worktree / 分支 / 基线 | `/home/wpx/桌面/tmp/cxx14-111-base` / `ver118/integration` @ `069fe61a3fb93df681981a213b009b0e8ef3dd27`（工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 参考 | `接口属性审查范围.md` §5；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md`；`docs/test-contract/tuple.md`（K1–K13）；`docs/验证/1.1.7/tuple.md`（报告 9 节基线）；`docs/验证/1.1.6/tuple.md`；GCC 6.4 基准 `third_party/gcc-6.4/include/c++/6/tuple`（`_Head_base` 52–56、`__empty_not_final` 168–171、`_Tuple_impl` 180–187）与 `include/cxx14/detail/platform/compiler/attributes.hpp`（T0，只读） |
| 审查日期 / 编译器 | 2026-12-22；本机 Ubuntu 26.04.1 LTS x86_64（Linux 7.0.0-31-generic），`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++98 unit/regression 用 `-std=c++98`；`-m32` 探针另加 `-m32`） |
| 结论 | **P0 = 0**（源码未改；未发现本范围模块缺陷）；**P1 = 0 / P1-B = 0**；**P2 = 2**（① 新增 1 个 C++14 正向 TU + 2 条 C++14 负向；② 契约计数/K10–K13/负向清单/§6/§7/§8/§13 与本报告同步）；**B 类边界 +4（K10 cv 空元素、K11 over-aligned/`operator new`、K12 标准属性零消费点、K13 TLS 载体）**；C/D 类不变（C 1 / D 2）；1.1.6 constexpr 与 1.1.7 final/EBO 修复保持未回退 |
| 测试 | 新增 `tests/cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp`（449 行、5 TEST、31 处 `static_assert`、84 处 `EXPECT_*`/`ASSERT_*`、4 个 `CONTRACT:` 标记 K10–K13）；新增负向 `tests/negative/tuple/neg_tuple_overaligned_not_weakened.cpp`（20 行）、`neg_tuple_ebo_regressed.cpp`（19 行，均 `NEG-STD: c++14` + `NEG-EXPECT` + `NEG-LINE`）；既有 7 个 cxx14 TU、unit 13 TU、regression 4 TU、负向 22 条未改动并回归通过 |
| 验证 | 两编译器严格档直接编译运行 25 TU × 2 = **50/50 PASS**（每编译器 136 TEST = unit 88 + cxx14 33 + regression 15）；负向 **24/24 PASS**（g++ 与 clang++）；独立 CMake/Ninja `/tmp/w118b-2-tuple/build` 构建 tuple 目标 rc=0，`ctest -L cxx14_module_tuple` **25/25 Passed**；`-m32` 对齐/尺寸探针 4 变体 rc=0 输出一致，新 TU `-m32 -fsyntax-only` 两编译器 rc=0；header-only 10/10；门禁 contract refs 5/5（43 A/B 行、101 标记/14 文件）、purity 16/16、includes PASS、license bad=0、layer PASS、layout PASS、platform 10/10、`git diff --check` rc=0 |
| 文件清单 | 新增：1 个 C++14 测试 TU、2 条 C++14 负向、本报告；修改：`docs/test-contract/tuple.md`（306 → 365 行，+70/−11）；**未改**：`include/cxx14/tuple/**`、`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、tools、根文档、version、既有测试 |
| 独立构建/验证目录 | `/tmp/w118b-2-tuple/`（`probes/` 对齐/尺寸/cv/over-aligned-new/C++98 探针、`bin/` 直跑产物、`gt/` 自建 gtest 静态库、`final_tests.out`/`final_neg_*.out`、`build/` 独立 CMake/Ninja 构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 未发现本范围真实缺陷：`include/cxx14/tuple/**` **未改**；1.1.6 constexpr（292 处）与 1.1.7 `__empty_not_final` final 守卫（`tuple.hpp:884`）保持；既有测试全绿 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；无 B 级降级处理 |
| **P2** | **2** | ① 新 TU + 2 条 C++14 负向；② 契约/报告同步（§0/§1/§3/§6/§7.2/§7.3/§8/§13；K10–K13） |
| **B 类边界** | **+4 新增** | K10 cv 空元素布局；K11 对齐/over-aligned/`operator new`；K12 标准属性零消费点；K13 TLS 载体与无公开 TLS API；详见 §5 与契约 §7.2 |
| **C / D 类** | 不变（C 1 / D 2） | `is_final` C 类不提供（与 tuple 无公开接口，1.1.7 结论不变）；`apply`/structured bindings 等 D 类不提供 |
| **跨模块** | 0 需改动 | T0 `attributes.hpp` 映射与 `override_spec.hpp` 仅只读参考/既有依赖；无新宏、无共享层/平台层修改、无跨模块写域触碰 |

- **审查结论**：tuple 公开面在本范围**无缺陷可修**：标准属性零适用点（K12）；对齐由元素自然传递（`alignas/alignof` 在 tuple 头 0 引用，K11）；over-aligned 堆分配受 C++14 无 aligned-new 限制（K11）；cv 空元素按成员存储是规避 GCC 6.4/cv 基类硬错的文档化布局边界（K10）；TLS 在 `[tuple]` 无公开 API、模块内 0 载体（K13）。
- **1.1.6/1.1.7 保持**：`tuple.hpp` 未被本轮修改；1.1.6 常量表达式形态、LWG 2773 `ignore`、1.1.7 final 空元素 EBO 守卫及既有 22 条负向全部回归通过。
- **方法学**：以 `third_party/gcc-6.4/include/c++/6/tuple` 为 C++14 参照；宿主 `std::tuple` 仅作标准强制可观察语义的对拍/探针，不写宿主 std 布局字节数为断言基准。MSVC 复验确认 `std::tuple` 不做与 GCC 6.4 等价的空元素 EBO（`std::tuple<Empty,int>` 为 8 字节），因此 EBO 尺寸只锁本库/GCC 6.4 口径。

## 1. 范围、口径与基线

- **范围**：`接口属性审查范围.md` §5 的 1.1.8 三个属性族（标准属性、对齐、TLS）在 tuple 模块的审查；`docs/1.1.8计划书.md` 的模块行与报告要求；`docs/铁面测试规范.md` R1–R16；`tests/cxx14/README.md` 的 C++14 对拍目录规则。
- **P 级口径**：**P0** = 模块内可修的真实缺陷/标准强制语义偏差（须修 + 正负测试）；**P1** = 本轮可做但未做的实现/近似项；**B** = 文档化边界（写清可复现边界并测试）；**C** = C++98 不可诚实模拟（明确不提供）；**P2** = 测试/契约/报告同步。
- **环境与严格档**：g++ 15.2.0 / clang++ 22.1.2；直跑严格档 `-std=c++14`（unit/regression 为 `-std=c++98`）`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread`；gtest 1.8.1（C++98 版）自建静态库，`-isystem third_party/googletest/include -isystem third_party/googletest` 引入避免告警污染。CMake/Ninja 构建用仓库唯一 `tests/CMakeLists.txt` GLOB 自动注册（未改）。
- **基准与只读依赖**：GCC 6.4 仅仓库源码对照（未实机运行 GCC 6.4）：`tuple:52-56` 的 `_Head_base<_Idx,_Head,true> : public _Head`（无 cv 排除）、`tuple:168-171` 的 `__empty_not_final = conditional<__is_final<_Tp>, false_type, __is_empty_non_tuple<_Tp>>`、`tuple:180-187` 的 `_Tuple_impl` 继承。T0 `attributes.hpp`（1.1.8 映射：C++14 档 `CXX14_ALIGNAS(n)→alignas(n)`、`CXX14_ALIGNOF(T)/CXX14_ALIGNOF_DIRECT(T)→alignof(T)`、`CXX14_NORETURN→[[noreturn]]`；C++98/C++11 走扩展）在 tuple 头 **0 引用**，本轮未读取/修改共享平台头内容之外的写操作。
- **既有基线**：1.1.7 交付时 tuple：契约 42 行（A28/B11/C1/D2）、cxx14 7 TU/28 TEST、unit 13 TU/88 TEST、regression 4 TU/15 TEST、负向 22 条；1.1.8 本轮新增 1 TU（5 TEST）/2 负向，契约 46 行（A28/B15/C1/D2）。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（本机真实执行）

1. **公开头静态 grep**（`include/cxx14/tuple/tuple.hpp`）：
   - `CXX14_ALIGNAS|CXX14_ALIGNOF|CXX14_ALIGNOF_DIRECT|CXX14_ALIGNED_TYPE` → **0 命中**；
   - `CXX14_NORETURN|CXX14_DEPRECATED|CXX14_CARRIES_DEPENDENCY|[[noreturn]]|[[deprecated]]|[[carries_dependency]]` → **0 命中**；
   - `thread_local|__thread|CXX14_THREAD_LOCAL|TLS` → **0 命中**；
   - `memory_order_consume|kill_dependency` → **0 命中**；`alignas|alignof|operator new` → **0 命中**。
2. **对齐探针** `probes/probe_align.cpp`（g++/clang++ × x86-64/`-m32`，严格档，4/4 rc=0）输出一致：
   - `tuple<Over32,int> sizeof=64 align=32 storage=64 addr_mod32=0`
   - `tuple<Empty,int> sizeof=4 int=4; tuple<Empty,Empty> sizeof=2`
   - `tuple<Over64,char> sizeof=128 align=64`
   即 `alignas` 元素对齐与尺寸取整自然传递、非 final 空元素 EBO 保持、栈/数组/`alignas` 缓冲 placement 对齐满足。
3. **cv 空元素探针** `probes/probe_cv_empty.cpp`（g++/clang++ x86-64、g++ `-m32`，3/3 rc=0）：
   - 本库 `tuple<const Empty,int>` / `tuple<volatile Empty,int>` 均 `sizeof=8 align=4`（成员存储）；`tuple<const NonEmpty,int>` `sizeof=8`；
   - 宿主 `std::tuple<const Empty,int>` / `<volatile Empty,int>` 均 `sizeof=4 align=4`（只作观测，不作断言基准）。
4. **over-aligned `operator new` 探针** `probes/probe_overaligned_new.cpp`：
   - g++ 严格档 rc=1：`error: 'new' of type 'cxx14::tuple<Over32, int>' with extended alignment 32 [-Werror=aligned-new=]`，note `uses 'void* operator new(std::size_t)', which does not have an alignment parameter` / `use '-faligned-new'`；去 `-Werror` 运行 `addr_mod32=16`（普通 new 仅保证 `max_align_t=16`，对齐未满足）；
   - clang++ 严格档 rc=0（无告警），运行 `addr_mod32=0`（偶然对齐，不构成库保证）。
5. **C++98 无 TLS 载体探针** `probes/probe_cxx98_no_tls.cpp`：g++/clang++ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors` 均 rc=0；tuple 不因 C++98 缺少 `thread_local` 而引入载体/宏。
6. **cv 限定基类合法性探针**（本机 `g++ -std=c++14 -pedantic-errors`）：`struct D : public const E` / `public volatile E` 均 rc=1（`error: expected class-name before 'const'/'volatile'`），支持"GCC 6.4 `_Head_base` 对 cv 空类按源码会硬错"的源码推断（未实机运行 GCC 6.4）。
7. **正向 TU 哨兵**：新 TU 以 `-Werror` 完整消费公开面；属性/对齐/TLS 结论逐项断言（§4.1）。
8. **header-only**：仅 `#include <cxx14/tuple/tuple.hpp>` 在 g++/clang++ × {c++98, c++11, c++14, c++17, c++20} 严格档 **10/10 PASS**（编译+运行）。

### 2.2 逐项结论

| # | 审计项 | tuple 现状与证据 | 结论 |
|---|---|---|---|
| 1 | `[[noreturn]]` 公开消费点 | 公开头 0 处；公开 API 全部正常返回（构造/赋值/`get`/`tie`/工厂/`tuple_cat`/比较/`swap`/`ignore`/traits），无适用声明点 | 无适用项；K12 登记，不伪造 |
| 2 | `[[deprecated]]` 公开名 | 0 处；无 deprecated 公开 API/名 | 无适用项；K12 |
| 3 | `[[carries_dependency]]` / consume 顺序 | 0 处；无 `memory_order_consume`/`kill_dependency`/依赖顺序消费点 | 无适用项；K12 |
| 4 | `CXX14_ALIGNAS`/`ALIGNOF`/`ALIGNOF_DIRECT`/`ALIGNED_TYPE` | 公开头 0 使用；T0 `attributes.hpp` 的 C++14 标准拼写映射不被 tuple 消费；对齐由成员/基类布局自然保证 | 无缺陷；K11 登记对齐边界 |
| 5 | `alignof`/`alignas` 元素传递 | 探针 4 变体：`Over32` → 32/64、`Over64,char` → 64/128；数组/placement 对齐满足；`tuple<>` 与宿主 std 一致 | A 语义正常（新 TU 断言） |
| 6 | over-aligned 堆分配 / `operator new` | C++14 无 aligned-new；g++ 严格档 `-Waligned-new=` 失败；普通 new 仅 `max_align_t`（实测 g++ 地址 mod 32=16、clang++ 偶然 0）；库不伪造 aligned new；自然对齐堆分配满足 | **B/K11 边界**（C++14 语言限制，负向锁定） |
| 7 | cv 空元素 EBO | 本库按成员存储不 EBO（`sizeof > sizeof(int)`，探针 8/4）；`tuple<const Empty,int>` 可构造/get/比较；`tuple<volatile Empty,int>` 类型/尺寸/traits 可用，逐元素构造因 `[tuple.cnstr]` 前置条件 `is_copy_constructible<volatile E>` 不成立被 SFINAE 拒绝；GCC 6.4 `_Head_base` 对 cv 空类源码上会因 cv 基类硬错（未实机），本库规避 | **B/K10 边界** |
| 8 | TLS 公开 API 缺口 | `[tuple]` 标准无 TLS 接口；公开头 0 个 `thread_local`/`__thread`/内部载体；无缺口故不新增公开 TLS API | 无缺口；K13 登记 |
| 9 | 用户侧 `thread_local tuple` | 新 TU 两 `std::thread` 实测：每线程独立值/地址互异/对齐满足/线程结束不串扰 | A 可观察语义成立（新 TU 断言） |
| 10 | C++98 TLS 载体 | 无 `thread_local` 语言特性；不新增/不伪造载体；C++98 严格档编译通过，probe 探针 rc=0 | C 类不提供，K13 登记 |
| 11 | 1.1.6/1.1.7 保持 | `include/cxx14/tuple/**` 未改；既有 25 TU（含 final/constexpr）与 22 条负向全绿 | 无回归 |
| 12 | 共享平台头 | 仅既有 `override_spec.hpp`（`CXX14_DETAIL_IS_FINAL`）依赖；本轮未改 `include/cxx14/detail/platform/**`、未新增宏 | 无跨模块写域触碰 |

## 3. P0 修复：无（0 项）

- **结论**：本轮 tuple 模块 **无 P0**。`include/cxx14/tuple/tuple.hpp` 未做任何修改（`git status` 仅见新增测试/负向与契约、报告）；1.1.6 常量表达式与 1.1.7 final 空元素 EBO 修复（`__empty_not_final` 增 `!CXX14_DETAIL_IS_FINAL(_Tp)`，`tuple.hpp:884`）均保持。
- **标准属性**：无适用声明点，不存在"漏标 `[[noreturn]]`/误加 `[[deprecated]]`"的真实缺陷；不伪造可选设施。
- **对齐**：tuple 不控制元素对齐，由 `_Head_base` 成员/递归基类自然布局保证（`alignas` 元素测试与探针均满足；`alignof(tuple<...>)` 与 std 对拍一致）。over-aligned 堆分配是 C++14 无 aligned-new 的语言级边界，非模块缺陷。
- **cv 空元素**：本库按成员存储是**保守且可移植**的选择（规避 GCC 6.4 式 cv 基类硬错），布局差异不可由标准强制（tuple 布局未规定），登记 B/K10；`volatile` 空元素逐元素构造被 SFINAE 拒绝符合 C++14 `[tuple.cnstr]` 前置条件，非硬错。
- **TLS**：无公开 TLS API 可补；无内部 TLS 载体需要清理。
- **测试首建问题（均属测试侧，非库缺陷）**：初版 `ASSERT_EQ(cx::tuple_size<...>::value, 2u)` 因宏参数未加括号逗号拆参编译失败，改为 `ASSERT_EQ((...), 2u)`；初版对 `tuple<volatile empty_type,int>` 调用逐元素构造无匹配（SFINAE 正常行为），改为只做类型/尺寸/traits 断言，探针 `cv_construct*.cpp` 验证 `tuple<const E,int>` 可构造、`tuple<volatile E,int>` 不可构造；clang `-Wunused-function` 对匿名命名空间未用 `operator==/operator<` 告警，改用具名命名空间 `tuple_attr_test` 后严格档 rc=0。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp`（449 行，5 TEST / 31 `static_assert` / 84 `EXPECT_*`+`ASSERT_*` / 4 标记）

- 仅 include 公开聚合头 `<cxx14/tuple/tuple.hpp>`、gtest、标准头（`<cstddef>`/`<cstdint>`/`<new>`/`<thread>`/`<tuple>`/`<type_traits>`/`<utility>`）；无 detail include、无条件编译宏、无平台/编译器/标准宏（R1–R16 PASS）。
- `CONTRACT: tuple:K10`–`K13` 四个标记（第 36–39 行），覆盖 4 条新 B 行。
- TEST 与断言：
  1. `StandardAttributeSurfaceIsClean`（K12）：完整消费 tuple 公开面（构造/赋值/`swap`/`get`/`tie`/`make_tuple`/`forward_as_tuple`/`tuple_cat`/比较/`ignore`/traits），`-Werror` 编译期哨兵；无 `[[deprecated]]`/`[[noreturn]]` 误用。
  2. `OverAlignedTupleLayoutAndPlacement`（K11）：`alignas(16/32/64)` 元素对齐传递、`sizeof` 整除、`tuple_element`/`tuple_size`/`make_tuple` 对齐保持、栈/数组/`alignas` 缓冲 placement new 地址对齐；自然对齐堆分配对齐满足；不写具体字节数/不拿宿主 std 布局当基准（仅对拍 `alignof`/`sizeof` 与 std 一致处）。
  3. `EboAndCvEmptyBoundary`（K10）：非 final 空元素 EBO 保持；final 空元素不 EBO（1.1.7 保持）；`tuple<Empty,Empty>` 只断两元素地址不等（MSVC 尺寸可为 1）；`tuple<const Empty,int>`/`tuple<volatile Empty,int>` `sizeof > sizeof(int)`、`tuple_element` 类型保持、`const` 形态可构造/get/比较；`volatile` 形态仅类型/尺寸/traits（不构造，符合 `[tuple.cnstr]` SFINAE）。
  4. `TlsPerThreadTupleIndependence`（K13）：两个 `std::thread` 各写各的 `thread_local cxx14::tuple<int,long long>`，断言值独立、地址互异、对齐满足、主线程初值不被串扰。
  5. `StdOracleParityForOverAlignedAndEbo`（K11/K10 对拍）：`tuple<int,double>`/`tuple<over32,int>`/`tuple<>` 的 `alignof`/`sizeof` 与宿主 `std::tuple` 对拍（仅标准强制可观察面，不把 std 的 EBO/cv 布局当本库基准）；空元素 EBO 尺寸只锁本库 `sizeof(tuple<Empty,int>)==sizeof(int)`，不与 MSVC `std::tuple` 的 8 字节布局对拍。
- 实跑：g++ 与 clang++ 严格档各 **5/5 PASS**（2 编译器 × 5 = 10 PASS）。

### 4.2 新增 2 条 C++14 负向（§3 #23–#24）

- `tests/negative/tuple/neg_tuple_overaligned_not_weakened.cpp`（20 行；`NEG-STD: c++14` L10、`NEG-EXPECT: static assertion failed|static_assert failed|over-aligned` L11、`NEG-LINE` L20）：`static_assert(!(alignof(cxx14::tuple<Over32,int>) >= 32), ...)`；若 tuple 弱化 over-aligned 元素对齐则断言失败。
- `tests/negative/tuple/neg_tuple_ebo_regressed.cpp`（19 行；`NEG-STD: c++14` L10、`NEG-EXPECT: static assertion failed|static_assert failed|EBO` L11、`NEG-LINE` L19）：`static_assert(!(sizeof(cxx14::tuple<Empty,int>) <= sizeof(int)), ...)`；若 1.1.8 对齐审查导致非 final 空元素 EBO 回退则断言失败。
- 诊断实测（两文件两编译器均按期望失败）：
  - g++：`neg_tuple_overaligned...cpp:19:15: error: static assertion failed: over-aligned 元素对齐不得被 tuple 弱化`（note `the comparison reduces to '(32 < 32)'`）；`neg_tuple_ebo...cpp:18:15: error: static assertion failed: 非 final 空元素 EBO 不得回退`（note `(4 > 4)`）。
  - clang++：`error: static assertion failed due to requirement '!(alignof(cxx14::tuple<Over32, int, ...>) >= 32)': ...`；`error: static assertion failed due to requirement '!(sizeof(cxx14::tuple<Empty, int, ...>) <= sizeof(int))': ...`。
  - 两编译器 rc=1（负向期望成立）；`run_negative_tests.py` 判 PASS。
- 说明：负向以"反转 `static_assert`"作回归守卫，不是正向功能缺失锁定；§3 清单已登记为 1.1.8 新增。

### 4.3 既有测试与基线

- 未改 `tests/unit/tuple/**`、`tests/regression/tuple/**`、既有 7 个 `tests/cxx14/tuple/*` 与 22 条负向；1.1.8 全量直跑：unit 13 TU/88 TEST + cxx14 8 TU/33 TEST + regression 4 TU/15 TEST = **25 TU/136 TEST/编译器，g++ 与 clang++ 各 50/50 PASS**；负向 24/24 PASS（两编译器）。

## 5. B 类边界（K10–K13）与 C/D 类

- **K10 cv 空元素布局边界**：`tuple<const Empty,int>` / `tuple<volatile Empty,int>` 按成员存储、不 EBO（`sizeof > sizeof(int)`，只断可移植形态；本机探针 x86-64/`-m32` 观察 `sizeof=8 align=4`，不写具体字节数、不拿宿主 std 4 字节当基准）。GCC 6.4 `_Head_base<Idx,_Head,true> : public _Head` 无 cv 排除，cv 空类作基类非法（本机 g++ 验证 cv 基类硬错；GCC 6.4 仅源码对照未实机）；本库规避该硬错；`volatile` 空元素逐元素构造因 `[tuple.cnstr]` 前置条件 `is_copy_constructible<volatile E>` 不成立被 SFINAE 拒绝；`tuple<const Empty,int>` 可构造/get/比较。C++98 同形态由探针确认可实例化。
- **K11 对齐 / over-aligned / `operator new` 边界**：`alignas(16/32/64)` 对齐自然传递（`alignof(tuple<Over32,int>) == 32`、`sizeof == 64`；`tuple<Over64,char>` 128/64；`alignof(tuple<Over32,Over64>) == 64`），栈/数组/`alignas` 缓冲 placement new 满足；自然对齐 tuple 堆分配满足；**C++14 无 aligned-new**：over-aligned tuple 普通 `operator new` 仅保证 `max_align_t`（g++ 严格档 `-Waligned-new=` 失败，去 `-Werror` 实测 `addr_mod32=16`；clang++ 无告警但 `addr_mod32=0` 为偶然、非保证）；库不伪造/不提供 aligned `operator new`；`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_ALIGNED_TYPE` 在 tuple 头 0 使用；不写具体布局字节数、不拿宿主 std 布局当基准。
- **K12 标准属性零消费点**：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 及内部拼写均 0 命中；tuple 公开 API 全正常返回、无适用声明点、无 deprecated 公开名、无 consume 依赖顺序消费点；不伪造可选设施；新 TU `-Werror` 完整消费公开面作哨兵；T0 `attributes.hpp` 映射由平台层/其它模块消费，tuple 不引用内部属性宏。
- **K13 TLS 载体边界**：公开头 0 个 `thread_local`/`__thread`/内部 TLS 载体；`[tuple]` 无 TLS 公开 API（无缺口，不新增）；C++11+ 用户可 `thread_local cxx14::tuple<...>` 自建每线程实例（新 TU 两线程实测独立/地址互异/对齐）；C++98 无 `thread_local` 不新增/不伪造载体（严格档通过；C++98 探针 rc=0）。
- **C 类**：`is_final` 维持不提供（1.1.7 结论；tuple 无公开接口）；**D 类**：`apply`/structured bindings 等不提供（既有 2 条 D 类负向保持通过）。

## 6. P1/P2

- **P1 = 0**：无"本轮可做但未做"的模块内项；K10–K13 属标准/语言/实现定义边界，按 B 登记。
- **P1-B = 0**：无 B 级降级处理。
- **P2 = 2**：
  1. 新增 `tests/cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp`（449 行、5 TEST、4 标记）与 2 条 C++14 负向；既有测试/负向未动并回归。
  2. `docs/test-contract/tuple.md` 同步（306 → 365 行，+70/−11）：§0 测试目录/完成状态/1.1.8 变更/计数（46 行 A28/B15/C1/D2；cxx14 8 TU/33 TEST；负向 24）；§1 追加 K10–K13 四行（B 类）；§3 标题 24 条/24 PASS + #23/#24；§6 平台证据（1.1.8 25 项口径）；§7.2 追加 K10–K13；§7.3 新增风险 10；§8 清单更新；文末新增 §13（1.1.8 审查章）。本报告 `docs/验证/1.1.8/tuple.md` 新增（9 节）。
- **未改**：`include/cxx14/tuple/**`、`tests/CMakeLists.txt`、`tools/**`、`include/cxx14/detail/platform/**`、根文档、version、既有测试；不新增宏/可选设施。

## 7. 验证命令与真实结果

| # | 项目 | 命令 | 结果 |
|---|---|---|---|
| 1 | 全量直跑（g++/clang++ 严格档） | `bash /tmp/w118b-2-tuple/run_tuple_tests.sh`（逐 TU 编译 `-std=c++14`/`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，gtest 静态库，运行 gtest 断言） | **50 PASS = 25 TU × 2 编译器**，`ALL_RC=0`；g++/clang++ 各 136 TEST（unit 13 TU/88；cxx14 8 TU/33；regression 4 TU/15）；日志 `/tmp/w118b-2-tuple/final_tests.out` |
| 2 | 新 TU 严格档编译/运行 | `g++`/`clang++` 同严格档编译 `tests/cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp` 并运行 | 两编译器编译 rc=0；各 `5 tests ... PASSED`（5/5） |
| 3 | 负向 g++ | `python3 tools/run_negative_tests.py --repo . --module tuple --cxx g++` | **24 项 PASS、FAIL 0**，rc=0（日志 `final_neg_g++.out`） |
| 4 | 负向 clang++ | `python3 tools/run_negative_tests.py --repo . --module tuple --cxx clang++` | **24 项 PASS、FAIL 0**，rc=0（日志 `final_neg_clang++.out`） |
| 5 | 新负向诊断 | 直接 `-std=c++14 -Iinclude -fsyntax-only` 两新负向 × 两编译器 | g++ 行 19/18 `static assertion failed` + note `(32 < 32)`/`(4 > 4)`；clang++ `static assertion failed due to requirement ...`；均 rc=1（期望失败） |
| 6 | 对齐探针 | `probes/probe_align.cpp` × {g++, clang++} × {x86-64, `-m32`} 严格档编译运行 | **4/4 rc=0**，输出一致：`Over32,int` 64/32/64/mod32=0；`Empty,int` 4；`Empty,Empty` 2；`Over64,char` 128/64（`probes_align_final.out`） |
| 7 | cv 空元素探针 | `probes/probe_cv_empty.cpp`（g++/clang++ x86-64、g++ `-m32`） | 3/3 rc=0：本库 const/volatile `sizeof=8 align=4`；宿主 std `4/4`；`const NonEmpty,int` 8 |
| 8 | over-aligned new 探针 | `probes/probe_overaligned_new.cpp`（g++ 严格档/去 `-Werror`；clang++ 严格档） | g++ 严格档 rc=1 `[-Werror=aligned-new=]`；去 `-Werror` 运行 `addr_mod32=16`；clang++ 严格档 rc=0，运行 `addr_mod32=0` |
| 9 | C++98 无 TLS 探针 | `probes/probe_cxx98_no_tls.cpp` g++/clang++ `-std=c++98` 严格档 | 2/2 rc=0 |
| 10 | 新 TU `-m32` 语法 | `g++ -m32`、`clang++ -m32` 严格档 `-fsyntax-only` 新 TU | 均 rc=0（未链接 32 位 gtest 运行） |
| 11 | header-only | `#include <cxx14/tuple/tuple.hpp>` × {g++, clang++} × {c++98, c++11, c++14, c++17, c++20} 严格档编译运行 | **10/10 PASS**（`header_only.out`） |
| 12 | 独立 CMake/Ninja 构建 | `cmake -S . -B /tmp/w118b-2-tuple/build -G Ninja -DCMAKE_BUILD_TYPE=Debug`；`ninja -C build -j4 <25 个 tuple 测试目标>`；`ctest --test-dir build -L cxx14_module_tuple --output-on-failure` | configure rc=0；build rc=0（56 步）；**25/25 Passed**，0 failed（unit 13 + regression 4 + cxx14 8；`Test time 0.13 sec`） |
| 13 | 契约对账 | `python3 tools/check_contract_refs.py --repo . --module tuple` | **5/5 PASS**：43 条 A/B 行、101 个标记/14 文件、幽灵 0、未知 0 |
| 14 | 测试纯度 | `python3 tools/test_purity.py --repo . --module tuple --gate` | **16/16 PASS**（扫描 25 gtest TU、24 负向、3 helper 头、52 文件；R1–R16 违规 0） |
| 15 | include/许可/分层/布局/平台 | `check_test_includes.py --repo .`；`check_license_headers.py --repo .`；`layer_guard.py --repo .`；`check_layout.py --repo .`；`platform_guard.py --repo .` | includes PASS（1378 条/21 允许头/0 细粒度）；license `bad=0`（1083 文件）；layer PASS（161 头/649 边/0 违规/0 悬空）；layout PASS（L4 57/L5 83/L6 922/L7 161）；platform **10/10 PASS**（R9 建议 3 文件均非 tuple） |
| 16 | diff 检查 | `git diff --check` | rc=0（写入文件无空白/冲突问题） |
| 17 | 交付状态 | `git status --short`（tuple 写域及 `/tmp` 外） | `M docs/test-contract/tuple.md`；`?? tests/cxx14/tuple/tuple_cxx14_attr_align_tls_test.cpp`；`?? tests/negative/tuple/neg_tuple_overaligned_not_weakened.cpp`；`?? tests/negative/tuple/neg_tuple_ebo_regressed.cpp`；`?? docs/验证/1.1.8/`（目录整体未跟踪，含本报告 `tuple.md` 与其它 worker 报告）；`include/cxx14/tuple/**` 0 改动 |

| 18 | lead 收口：macOS GCC 14 TLS 地址复用修正（测试可移植性） | 首轮三机验证 `TlsPerThreadTupleIndependence` 在 Homebrew GCC 14 失败：两个线程顺序执行，OS 复用已结束线程的栈/TLS 槽位，地址断言 `0x600000615368 == 0x600000615368`；给两线程加 `<atomic>` 就绪计数屏障，保证二者同时存活后再快照地址（值独立/地址互异/对齐/主线程不串扰断言均保留） | 本地 `build-1.1.8-lead` 目标重建 + 运行 PASS；macOS AppleClang 17 与 Homebrew GCC 14 最终全量 ctest 均 **447/447 PASS**（3.78 s / 3.40 s）；Win/Win MSVC 等其余配置在最终源码重跑 |

## 8. 跨模块登记（需 lead 处理 / 知晓）

1. **T0 共享头**：`include/cxx14/detail/platform/compiler/attributes.hpp` 的 1.1.8 C++14 标准拼写映射（`CXX14_ALIGNAS/ALIGNOF/ALIGNOF_DIRECT→alignas/alignof`、`CXX14_NORETURN→[[noreturn]]`）由平台层/其它模块消费；tuple 对其 **0 引用**，本轮未修改共享平台头；`CXX14_NORETURN` 在 tuple 无消费点（无 `[[noreturn]]` 适用项）。若后续要求 tuple 也使用 T0 对齐宏，属跨模块/共享头变更（不在本任务写域），当前自然布局已满足对齐语义。
2. **`CXX14_DETAIL_IS_FINAL`**：tuple 唯一 T0 依赖（`tuple.hpp:7` include `override_spec.hpp`；`tuple.hpp:884` 使用）保持 1.1.7 状态，本轮未动。
3. **无新宏/可选设施**：未新增 `CXX14_*` 宏、未新增公开 TLS API、未伪造 aligned-new/`carries_dependency`。
4. **覆盖率**：未重跑 `coverage_report.py --module tuple --gate`（历史 1.1.7 基线 line 641/641、branch 216/216、4 条 call-site EH 例外；本轮新增测试 TU 的行号未纳入旧覆盖率基线；覆盖率最终数由集成环境统一产出，不在本报告虚构）。
5. **跨模块残余**：`docs/验证/1.1.6/tuple.md` / `1.1.7/tuple.md` 为历史快照不回改；若 lead 要求统一 `CXX14_ALIGNOF_DIRECT` 行为或 cv 空元素 EBO 升级为 A 类，需另立任务并改 `include/cxx14/tuple/**`（本任务写域内但当前结论为 B 边界，不做）。

## 9. 结论与残余风险

- **结论**：tuple 模块 1.1.8 标准属性/对齐/TLS 审查 **P0=0、P1=0、P1-B=0**；`include/cxx14/tuple/**` 未改；新增 4 条 B 类边界（K10–K13）、1 个 C++14 正向 TU（5 TEST）、2 条 C++14 负向；契约 42→46 行、cxx14 7→8 TU/28→33 TEST、负向 22→24；既有 1.1.6/1.1.7 行为与测试全绿。
- **验证结论**：严格档直跑 50/50 PASS（g++/clang++，136 TEST/编译器）；负向 24/24（两编译器）；CMake/Ninja 独立构建 tuple 目标并 ctest **25/25 Passed**；`-m32` 探针 4 变体一致、新 TU 语法 rc=0；header-only 10/10；全部门禁 PASS、`git diff --check` rc=0。
- **残余风险 / 未执行**：
  - GCC 6.4 仅仓库源码对照（未实机运行）；cv 空类 `_Head_base` 硬错为源码推断 + 本机 cv 基类语法探针支持，未在 GCC 6.4 实机复现。
  - 新 TU `-m32` 仅 `-fsyntax-only`（未构建 32 位 gtest 链接运行）；`-m32` 全量 ctest 交 Wave-2 平台矩阵。
  - MSVC x64/x86 已实机复验（见文末修订）；macOS 已实机复验；ARM 未测；over-aligned `operator new` 的行为依赖编译器/运行时（本报告记录本机 g++15/clang22 实测）；MSVC 布局边界沿 K4。
  - `volatile` 空元素逐元素构造被 SFINAE 拒绝是 C++14 前置条件结果；若未来用户需要 `tuple<volatile E,...>` 构造，属 B/K10 边界而非缺陷。
  - 覆盖率基线未重采集（见 §8.4），集成需以新 TU 纳入后的实际覆盖为准。
- **交付物**：新 TU、2 负向、契约更新、本报告；无库源码改动。


## MSVC 复验修订（1.1.8 集成收尾）

- **触发**：MSVC x64 首轮全量 ctest 中 tuple 新 TU 两项失败：
  - `EboAndCvEmptyBoundary`：`sizeof(cx::tuple<Empty,Empty>) > 1` 在 MSVC 为 1（地址不等断言 `ASSERT_NE(&get<0>, &get<1>)` 已通过）。空类型 EBO 的字节大小随 ABI 策略而异，非标准强制可观察值。
  - `StdOracleParityForOverAlignedAndEbo`：`sizeof(cx::tuple<Empty,int>) == sizeof(std::tuple<Empty,int>)` 为 4 vs 8；MSVC STL 不做等价 EBO。
- **修订**：删除 `sizeof(tuple<Empty,Empty>) > 1`（保留地址不等）；删除与宿主 `std::tuple` 的 EBO 尺寸对拍（保留本库 `sizeof(tuple<Empty,int>) == sizeof(int)` 及值/对齐对拍）。库实现未改；1.1.7 final 空元素 EBO 守卫保持。
- **结果**：MSVC x64 / x86 严格档全量 ctest 均 **447/447 PASS**；新 TU 5/5 PASS；macOS AppleClang 17 / GCC 14 与本地 GCC/Clang 均 447 / 460 全量 PASS。
