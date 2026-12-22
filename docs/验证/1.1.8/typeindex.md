# typeindex 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`aligned_storage`/`max_align_t`/over-aligned/`operator new`；TLS `thread_local`） |
| 模块 | typeindex（公开头 `include/cxx14/typeindex/typeindex.hpp` 133 行；**库文件 0 改动**；模块内无 `detail/` 头） |
| 任务 | `task-202`（1.1.8 审查线程池；原 owner worker-8 失败后由 lead 重派 worker-8b 接续完成） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；工作区含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未建 worktree） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 0（结构性：标准属性 / 对齐 / TLS 三族在 typeindex 公开面均无适用/消费点，库实现 0 改动）**；P1 = 0；P2 = 2（新增 C++14 正向证据 TU；新增 2 条 C++14 负向 + 契约计数/B4–B6/负向清单/§9 与本报告同步）；**B 类边界由 3 项扩为 6 项**（B1–B3 沿用；B4 TLS 载体、B5 标准属性零消费点、B6 对齐与 over-aligned）；C 类 2 项、D 类 2 项不变 |
| 测试 | 新增 `tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp`（239 行 / 5 TEST / 13 `static_assert` / 49 `EXPECT_*` / 3 `CONTRACT:` 标记 B4–B6）与 2 条 C++14 负向 `tests/negative/typeindex/neg_typeindex_not_overaligned.cpp`（28 行）、`neg_typeindex_thread_local_no_default_ctor.cpp`（23 行，均带 `NEG-STD: c++14`、`NEG-EXPECT`、`NEG-LINE`）；既有 `tests/cxx14/typeindex/` 3 TU（10 TEST）、`tests/unit/typeindex/` 5 个 gtest TU + 2 个辅助 TU / 37 TEST、既有 6 条负向未改动并重跑通过 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64 / Linux 7.0.0-31-generic）：新 TU 5/5 PASS；全套 9/9 目标 PASS（每编译器 52 TEST = cxx14 15 + unit 37）、0 告警；负向 8/8 PASS（两编译器）；独立 Ninja 构建 + `ctest -R typeindex` 9/9 PASS；purity 16/16、contract refs 5/5、includes PASS、license bad=0、layer PASS、platform 10 项 FAIL 0；`git diff --check` rc=0、库头 `git diff` 为空 |
| 文件清单 | 新增 1 个 C++14 测试 TU + 2 条 C++14 负向 + 本报告；修改 `docs/test-contract/typeindex.md`（B6 行号 `:113→:114`、§9 探针/验证路径与结果、§7 ctest 复核行、计数与 §9 正文）；**未改** `include/cxx14/typeindex/typeindex.hpp`、既有测试、共享平台头、根文档、CMake、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-118b-worker8/`（`gtest/` 自建 `libgtest.a`/`libgtest_main.a`；`typeindex/` 探针与产物；`run_typeindex.sh`；`build/` 独立 CMake/Ninja 构建目录；未使用共享 `build-1.1.6-lead`，未与其它 worker 并发全量构建） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 结构性 N/A：公开头 133 行中 `[[noreturn]]`/`[[deprecated`/`[[carries_dependency`/`CXX14_NORETURN`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`alignas`/`alignof`/`thread_local`/`__thread` 均 0 命中；`type_index` 为单指针（`_M_target`，`:114`）薄封装，自然对齐 8 == 指针 == 宿主，非 over-aligned；模块无 TLS 公开 API/内部载体；修复 0 行 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；三族不适用/边界均登记为 B4–B6，不用 `private`/空实现伪造可选设施 |
| **P2** | **2** | ①新增 C++14 正/负向证据测试（1 TU + 2 负向）；②契约计数、B4–B6 登记、负向清单、§9 正文与报告同步（`docs/test-contract/typeindex.md`、`docs/验证/1.1.8/typeindex.md`，本任务写域内） |
| **B 类边界** | 6 项（B1–B3 沿用 + B4–B6 新增） | B1 动态对拍宿主 `type_info`；B2 `hash_code()` 数值不承诺；B3 `-fno-rtti` 构造；**B4** `thread_local` TLS 载体（无公开 API/内部载体；C++11+ 用户自建；C++98 无载体）；**B5** 标准属性零消费点（不伪造；编译期哨兵）；**B6** 对齐与 over-aligned（自然对齐非 over-aligned；C++14 无 aligned-new，over-aligned 堆分配不承诺） |
| **C 类（明确不提供）** | 2 项 | C1 `type_index::before()`；C2 `operator<<`（1.1.5 既有） |
| **D 类（内部/名义）** | 2 项 | D1 `raw_name()`；D2 默认构造（1.1.6 既有；1.1.8 新增 `thread_local` 负向 #7 复核其不被 TLS 豁免） |

- **P0 = 0 判定依据**（范围 §5）：本模块对三族均无应修而未修的公开面——① 标准属性：`type_index` 全部成员是普通不抛成员（C++14 `noexcept` / C++98 `throw()`），不是 `[[noreturn]]` 声明点；C++14 [type.index] 无 deprecated 成员；`hash<type_index>` 无 `[[carries_dependency]]`/顺序依赖消费点；② 对齐：`type_index` 仅 1 个 `const ::std::type_info*` 成员（无 vptr/无对齐指示符），自然对齐 == 指针 == 宿主（本机 8）≤ `max_align_t`（16），非 over-aligned；`alignas`/`aligned_storage`/普通 `new` 均满足；C++14 标准无 aligned-new，over-aligned 堆分配不由库保证（真实缺口在标准/编译器层，按 B6 登记而非伪造库承诺）；③ TLS：标准 [type.index] 无 TLS 接口，库无缺口可补，不新增公开 TLS API；C++11+ 用户可自建 `thread_local cxx14::type_index`（新 TU 锁定），C++98 无此设施（探针证据 B4）。
- **范围对照**：`接口属性审查范围.md` §5 的 1.1.8 三族（标准属性、对齐、TLS）逐项落实；`docs/1.1.8计划书.md` 的 typeindex 审查任务（审计 + 正/负证据 + 契约/报告 + 本机验证）完成；`docs/铁面测试规范.md` 与 `tests/cxx14/README.md` 约束全部遵守（§4/§7）。
- **1.1.6 / 1.1.7 语义保持**：库头 0 改动（`git diff --stat -- include/cxx14/typeindex` 为空）；1.1.6 属性族（constexpr/auto/返回类型）与 1.1.7 virtual/override/final 结论原样保持（`tests/cxx14/typeindex/` 既有 3 TU 10 TEST 未改动并重跑通过；负向 6 条既有全部保持 PASS）；既有 `noexcept`/`throw()` 契约（1.1.5）不变。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/typeindex.md`；`docs/验证/1.1.6/typeindex.md`、`docs/验证/1.1.7/typeindex.md`（前序基线）。
- **口径**：**P0** = 公开面/库头中标准属性误用或伪消费、对齐错误或 over-aligned 假承诺、TLS 语义错误/未登记缺口、破坏 C++98/严格档兼容；**P1** = C++98 可近似但本轮未做；**B** = 标准/编译器/平台边界或本模块无适用项（不写成 A、不伪造）；**P2** = 测试/契约/文档；**C/D** = 明确不提供/内部名义项。
- **环境**：Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）/ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors`（unit TU）；`cmake 4.2.3`、`ninja 1.13.2`。GCC 6.4 仅作仓库源码参照（`third_party/gcc-6.4/`），未实机运行。
- **T0/T1 依赖**（只读引用，未改共享平台头）：
  - `include/cxx14/detail/platform/compiler/attributes.hpp`（由 lead/T0 维护）：实测 C++14 将 `CXX14_ALIGNAS(n)`→`alignas(n)`、`CXX14_ALIGNOF(T)`/`CXX14_ALIGNOF_DIRECT(T)`→`alignof(T)`、`CXX14_NORETURN`→`[[noreturn]]`；C++98 → `__attribute__((aligned(n)))`/`__alignof__(T)`/`__attribute__((noreturn))`（§2.1 探针 3）。**typeindex 公开头与测试 0 引用 `CXX14_DETAIL_*` 宏或 `cxx14::detail::`**（§2.1 探针 1/2；purity R14=0）。
  - `tools/run_negative_tests.py`：支持 `NEG-STD: c++14`（两条新负向使用）；`NEG-LINE` 行内诊断、措辞无关 `NEG-EXPECT` 正则（§2.1 探针 8）。
- **前序基线事实**（未改，摘录）：公开头 133 行；`type_index` 仅 1 个 private 数据成员 `const ::std::type_info* _M_target`（`:114`）与 9 个非虚成员函数；`hash_code()` 为 `name()` 字节哈希（无状态、无静态缓存/TLS 计数器）；`tests/cxx14/typeindex/` 1.1.7 后 3 TU / 10 TEST（spec 3 + return_type 3 + virtual_final 4）；`tests/unit/typeindex/` 5 gtest TU + 2 辅助 TU / 37 TEST；`tests/negative/typeindex/` 1.1.7 后 6 条（4 C++98 + 2 C++14）。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头关键词 grep**（`include/cxx14/typeindex/typeindex.hpp`，133 行）：`[[noreturn]]`=0、`[[deprecated`=0、`[[carries_dependency`=0、`CXX14_NORETURN`=0、`CXX14_ALIGNAS`=0、`CXX14_ALIGNOF`=0、`CXX14_ALIGNOF_DIRECT`=0、`alignas`=0、`alignof`=0、`thread_local`=0、`__thread`=0、`static`=0、`throw`=0。`CXX14_DETAIL_NOEXCEPT` 12 行（注释 2 行 `:37/:40` + 代码 10 处：构造 `:65`、六比较 `:69/:73/:77/:81/:85/:89`、`hash_code` `:93`、`name` `:110`、`hash<type_index>::operator()` `:127`）；`noexcept` 仅 `:31`（include 路径）/`:37/:40`（注释）3 行。**全仓 `include/cxx14` 搜索 `[[deprecated`、`[[carries_dependency`、`[[nodiscard`、`[[maybe_unused` 均 0 命中**（typeindex 无废弃/依赖属性消费点；平台层宏映射不构成本模块消费）。
2. **测试目录 grep**（既有 `tests/unit/typeindex/`、`tests/negative/typeindex/` 除 2 条新负向；以及既有 `tests/cxx14/typeindex/` 3 TU）：`[[noreturn]]`/`[[deprecated`/`[[carries_dependency`/`alignas`/`alignof`/`thread_local`/`__thread` 0 命中（仅新 TU 含对齐/TLS 正向用例）；`CXX14_DETAIL_*` 在测试中 0 实际引用（purity R14=0）。
3. **T0 宏展开探针**（`/tmp/cxx14-118b-worker8/typeindex/probe_t0_14.cpp`、`probe_t0_98.cpp`，g++/clang++ 严格档 `-Iinclude`）：`-E -dM` dump 确认 C++14 `CXX14_ALIGNAS(n)`→`alignas(n)`、`CXX14_ALIGNOF(T)`/`CXX14_ALIGNOF_DIRECT(T)`→`alignof(T)`、`CXX14_NORETURN`→`[[noreturn]]`；C++98 → `__attribute__((aligned(n)))`/`__alignof__(T)`/`__attribute__((noreturn))`。`probe_t0_14.cpp`/`probe_t0_98.cpp` 两编译器 **4/4 rc=0**；`-E` 文本确认 C++14 `struct alignas(32) aligned_probe { int value; };`、`[[noreturn]] void t0_die() noexcept;`，C++98 `struct __attribute__((aligned(32))) aligned_probe { int value; };`、`__attribute__((noreturn)) void t0_die() throw();`。
4. **`[[noreturn]]` 诊断探针**（`probe_noreturn_diag.cpp`：`CXX14_NORETURN void bad_noreturn() { return; }`）：g++ 严格档报 `function declared ‘noreturn’ has a ‘return’ statement [-Werror]`（并有 `‘noreturn’ function does return [-Werror]`），clang++ 报 `function 'bad_noreturn' declared 'noreturn' should not return [-Werror,-Winvalid-noreturn]`；**2/2 rc=1**。说明标准属性诊断生效、typeindex 公开面无此类声明点（不抛 `noexcept`/`throw()` ≠ 不返回）。
5. **对齐探针**（`probe_align.cpp`，两编译器 C++14 严格档 compile+run rc=0，输出一致）：
   ```
   alignof(type_index)=8 alignof(const type_info*)=8 alignof(std::type_index)=8
   sizeof(type_index)=8 sizeof(pointer)=8 alignof(hash)=1 alignof(std::hash)=1
   alignof(max_align_t)=16 alignof(aligned_storage<sizeof,alignof>)=8
   alignof(aligned_holder)=32 alignof(aligned_holder64)=64 offsetof(holder,value)=0
   PROBE-OK (align)
   ```
   即：自然对齐 == 指针对齐 == 宿主 `std::type_index` 对齐（8）== `alignment_of`（新 TU 锁定）；`sizeof` == 指针大小 8；`<= alignof(std::max_align_t)`=16 → 非 over-aligned；`hash<type_index>` 空类对齐 1 == `std::hash`；`aligned_storage<sizeof, alignof>` 满足 8；栈 `alignas(32)`/静态 `alignas(64)` 容器对齐 32/64。
6. **over-aligned 堆 `new` 探针**（`probe_overaligned_new.cpp`：`struct alignas(32) aligned_holder { cxx14::type_index value; }; new aligned_holder{...}`，C++14）：g++ 严格档 **rc=1**（`error: ‘new’ of type ‘aligned_holder’ with extended alignment 32 [-Werror=aligned-new=]` + `note: uses ‘void* operator new(std::size_t)’, which does not have an alignment parameter` + `note: use ‘-faligned-new’ to enable C++17 over-aligned new support`）；g++ 非 `-Werror` 档告警并运行 **rc=0**（`warning: ‘new’ of type ‘aligned_holder’ with extended alignment 32 [-Waligned-new=]`）；clang++ 严格/非严格档 **rc=0、无告警**；运行输出 `new aligned_holder{32} -> <addr> align32=1`（本次指针恰好 32 对齐，取决于分配器，非库保证）。→ C++14 无 aligned new，over-aligned 堆分配不由库保证（B6 登记；不写该断言）。
7. **TLS 探针**（`probe_tls.cpp`，C++14 `-pthread` 严格档 compile+run rc=0）：两编译器输出 `PROBE-OK (tls) main_addr=... other_addr=...`（地址不同；如 g++ `main_addr=0x7f2601f860b8 other_addr=0x7f26007ff6b8`、clang++ `main_addr=0x70c0b91ab3b0 other_addr=0x70c0b79ff6b0`）；探针内断言：主/worker `&thread_local type_index` 地址不同、worker 读 `thread_local int` 计数器为 0 且主线程保持 7（隔离）、worker 内 `type_index == typeid(int)` 且 `name()` 一致、主线程 `name()` 一致。**C++98**：`probe_tls_98.cpp`（`thread_local`）g++ 报 `identifier ‘thread_local’ is a keyword in C++11 [-Werror=c++11-compat]` + `‘thread_local’ does not name a type`，clang++ 报 `unknown type name 'thread_local'`；`probe_tls_98_gnu.cpp`（`__thread` 承载含动态初始化 `type_index` 的静态对象）g++ 报 `non-local variable ‘tl_type’ declared ‘__thread’ needs dynamic initialization`、clang++ 报 `initializer for thread-local variable must be a constant expression`（均 rc=1）→ C++98 无 TLS 载体（B4 证据）。
8. **负向（新增 2 条 C++14）**：`neg_typeindex_not_overaligned.cpp`（`NEG-STD: c++14`；第 27 行 `static_assert(alignof(cxx14::type_index) > alignof(aligned_probe_32), // NEG-LINE`；`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`）与 `neg_typeindex_thread_local_no_default_ctor.cpp`（`NEG-STD: c++14`；第 21 行 `thread_local cxx14::type_index value; // NEG-LINE`；`NEG-EXPECT: no matching function for call|no matching constructor|cannot be default-constructed|no default constructor`）。实测诊断命中：g++ `error: static assertion failed: type_index must not be over-aligned: natural pointer alignment only` / clang++ `static assertion failed due to requirement 'alignof(cxx14::type_index) > alignof(aligned_probe_32)'`；g++ `error: no matching function for call to ‘cxx14::type_index::type_index()’` / clang++ `error: no matching constructor for initialization of 'cxx14::type_index'`。
9. **回归**：库头 0 改动（`git diff --stat -- include/cxx14/typeindex` 为空）；既有 `tests/cxx14/typeindex/` 3 TU（10 TEST）与 `tests/unit/typeindex/` 5 目标 / 37 TEST 两编译器严格档全 PASS，既有负向 6 条 PASS（见 §7）。

### 2.2 逐项结论

- **标准属性（B5）**：公开头 0 消费点；`type_index` 10 处 `CXX14_DETAIL_NOEXCEPT`（C++14 `noexcept` / C++98 `throw()`）全部是“不抛”而非 noreturn，声明点均正常返回（新 TU 以 `-Werror` 完整调用公开面）；`hash<type_index>::operator()` 同样不抛并返回 `hash_code()`；[type.index] 无 deprecated 成员；`hash<type_index>` 无 `[[carries_dependency]]`/order-dependency 消费点。**不新增公开 API、不伪造可选设施**；以“-Werror 下完整调用公开面”作编译期哨兵（未来给公开 API 加 `[[deprecated]]` 触发默认 deprecated 告警、误加 `[[noreturn]]` 触发 noreturn 诊断即编译失败）。T0 的 C++14 标准拼写映射由平台层与其它模块消费，typeindex 不引用内部宏。
- **对齐（B6）**：`type_index` = `const ::std::type_info* _M_target`（`:114`）单指针薄封装，无 vptr/额外成员；自然对齐 8 == `alignof(const type_info*)` == `alignof(std::type_index)` == `alignment_of`，cv 不改变，`sizeof` 8；`<= alignof(max_align_t)`=16 → 非 over-aligned；`alignas(type_index)` 缓冲 + 放置 new、`std::aligned_storage<sizeof, alignof>`、普通 `operator new` 全部满足对齐（新 TU 实测/断言）；`alignas(32)`/`alignas(64)` 容器栈/静态存储对齐由编译器保证（32/64/值对齐/值相等/name 一致）；`hash<type_index>` 空类对齐 1 == `std::hash` 对齐。**边界**：C++14 无 aligned-new（C++17 引入）；over-aligned 堆 `new` 走非对齐 `operator new`（g++ 告警、严格档 `-Werror` 下编译失败；clang 无告警），库不提供/不承诺 over-aligned 堆分配。
- **TLS（B4）**：公开头 `thread_local`/`__thread`/`static` 0 命中；模块内无函数局部/静态/类静态 TLS 载体（`hash_code()` 仅局部变量 + 调无状态 `container::_Hash_impl::hash(name,len)`）；标准 [type.index] 无 TLS 公开接口 → 无缺口需补、不新增公开 TLS API。用户侧 C++11+ 可 `thread_local cxx14::type_index value(typeid(T))` 自建每线程节点（新 TU 锁定：地址不同、值/`name()` 正确、计数器隔离）；`thread_local` 不豁免 D2「无默认构造」——`thread_local cxx14::type_index value;` 无初始化器不可编译（负向 #7）；C++98 无 `thread_local`，`__thread` 无法承载动态初始化 `type_index`（探针 7）→ 登记 B4。
- **废弃/依赖属性**：全仓 `include/cxx14` 对 `[[deprecated`/`[[carries_dependency`/`[[nodiscard`/`[[maybe_unused` 0 命中；本模块不伪造。
- **负向边界**：对齐负向（#8）与 TLS 无默认构造负向（#7）两编译器 `NEG-STD: c++14` 生效并 PASS；其余 6 条既有负向保持 PASS。

## 3. P0 判定与修复

- **P0 = 0**：三族在 `include/cxx14/typeindex/typeindex.hpp` 公开面均无适用/消费点，无错误属性标注、无对齐错误、无 TLS 语义错误，**库修复 0 行**。
- **为何不是 P0**：
  1. `type_index` 成员带 `noexcept`/`throw()` 不是 `[[noreturn]]`；调用方可正常返回并继续（新 TU 运行期全部返回并通过）。
  2. C++14 标准无 aligned-new 与 `operator new(size_t, align_val_t)`；over-aligned 堆分配不由库保证，本模块不提供 over-aligned 分配器亦不承诺（B6 边界，不是库缺陷；测试仅断言栈/静态 over-aligned 容器与自然对齐对齐；新负向 #8 锁定“type_index 非 over-aligned”）。
  3. TLS 无公开 API/内部载体，不存在需修复的 TLS 缺陷；模块不伪造 TLS 接口（B4 边界）。
- **未新增宏/API/可选设施**：库头 `git diff` 为空；工具/CMake/平台头未改。

## 4. 测试变更

- **新增正测**：`tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp`（239 行 / 5 TEST / 13 `static_assert` / 49 `EXPECT_*` / 3 `CONTRACT:` 标记 B4–B6；只 include 公开聚合头 + 标准头 + gtest；标准许可头；无 usings/detail/内部宏/条件编译）：
  - `TypeIndexCxx14AttrAlignTls.NaturalAlignmentMatchesPointerHostAndIsNotOveraligned`：`alignof(type_index)` == 指针 == 宿主 `std::type_index` <= `max_align_t`、`sizeof` == 指针 == 宿主、`alignment_of`、cv 不改变、`hash` 空类对齐 1 == 宿主 `std::hash`、over-aligned 容器中 `offsetof(value) % alignof(type_index) == 0`；
  - `...AlignedStorageAlignasAndOperatorNewRespectAlignment`：`alignas(type_index)` 缓冲 + 放置 new、`std::aligned_storage<sizeof, alignof>`、普通 `operator new`/`delete` 对齐与类型值/name 验证；
  - `...OverAlignedContainerPreservesAlignmentOnStackAndStaticStorage`：栈 `alignas(32)` 缓冲、静态 `alignas(64)` 缓冲上的容器对齐与 `type_index` 值/name；
  - `...ThreadLocalStorageCarriesIndependentTypeIndexPerThread`：`thread_local` 每线程独立 `type_index` 与计数器（地址不同、worker 读 0 / 主线程 7、值/name 与线程内 `typeid` 一致、主线程值不变）；
  - `...PublicSurfaceIsUsableWithoutStandardAttributeConsumption`：`-Werror` 下完整调用公开面 + 六比较/`hash_code`/`name`/`hash<type_index>` 与宿主 `std::type_index` 对拍（B5 编译期哨兵）。
- **新增负向（2 条，C++14）**：
  - `tests/negative/typeindex/neg_typeindex_not_overaligned.cpp`（28 行）：`NEG-STD: c++14`、`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`、第 27 行 `static_assert(alignof(cxx14::type_index) > alignof(aligned_probe_32), ...)` + `NEG-LINE`；
  - `tests/negative/typeindex/neg_typeindex_thread_local_no_default_ctor.cpp`（23 行）：`NEG-STD: c++14`、`NEG-EXPECT: no matching function for call|no matching constructor|cannot be default-constructed|no default constructor`、第 21 行 `thread_local cxx14::type_index value;` + `NEG-LINE`。
- **既有测试未改动**：`tests/cxx14/typeindex/` 3 TU（10 TEST）、`tests/unit/typeindex/` 5 gtest TU + 2 辅助 TU / 37 TEST、既有 6 条负向保持原样并重跑通过。
- **许可头**：3 个新文件使用仓库标准许可头（`Copyright (C) 2026 yxl` + `GPL-3.0-or-later WITH GCC-exception-3.1` + 原创声明）；`check_license_headers.py` bad=0。
- **测试数量（同步契约 §0）**：`tests/cxx14/typeindex/` 4 TU / 15 TEST；`tests/negative/typeindex/` 8 条（4 C++98 + 4 C++14）；`tests/unit/typeindex/` 5 gtest TU + 2 辅助 TU / 37 TEST 不变。

## 5. B 类边界与 C 类

- **B1（沿用）**：比较/名称/动态类型委托宿主 `std::type_info`；只对拍关系与宿主语义，不锁实现细节。
- **B2（沿用）**：`hash_code()` 数值不承诺；只对拍相等/稳定/与 `hash<type_index>` 一致。
- **B3（沿用）**：`-fno-rtti` 下构造受限；纯消费 TU 可编译；MSVC `/GR-` 行为未实机复核。
- **B4（新增）**：`thread_local` TLS 载体——模块无公开 TLS API、无内部 TLS 载体；C++11+ 用户可用 `thread_local cxx14::type_index` 自建；C++98 无 `thread_local`、`__thread` 不能承载动态初始化 `type_index`；`thread_local` 不豁免无默认构造（D2）。
- **B5（新增）**：标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 零消费点——不伪造可选设施；T0 标准拼写映射由平台层消费；编译期哨兵防未来误加。
- **B6（新增）**：对齐与 over-aligned——本模块自然对齐、非 over-aligned、栈/静态对齐由编译器保证；C++14 无 aligned-new，over-aligned 堆分配不由库保证、不承诺。
- **C1/C2（不变）**：`before()`、`operator<<` 不提供（1.1.5 负向维持）。
- **D1/D2（不变）**：`raw_name()`、默认构造不提供（1.1.6 负向维持；1.1.8 负向 #7 复核 D2 在 `thread_local` 上下文仍成立）。

## 6. P1/P2 与文档交接

- **P1 = 0**：三族均无 C++98 可近似未做项；over-aligned 堆 new / C++98 TLS 为语言/平台边界（B4/B6），不伪造近似。
- **P2-1（已做）**：新增 `tests/cxx14/typeindex/typeindex_cxx14_attr_align_tls_test.cpp`（5 TEST / 3 `CONTRACT:` 标记）与 2 条 C++14 负向（§4）；两编译器严格档与负向 runner 真实通过（§7）。
- **P2-2（已做）**：`docs/test-contract/typeindex.md` 复核并同步：§0 测试目录/契约维护/完成状态计数（cxx14 4 TU / 15 TEST、负向 8 条、A16/B6/C2/D2 共 26 行）；§1.4 新增 B4/B5/B6 行；§3 负向清单 6→8 条（#7/#8 + `NEG-STD: c++14` 说明）；§7 清单新增 1.1.8 项并更新 ctest 复核行（独立路径 `/tmp/cxx14-118b-worker8/`、9/9 目标 / 52 TEST、负向 8/8、独立 Ninja 构建相关 ctest 9/9）；文末新增 §9 1.1.8 审查章节（§9.1/§9.2/§9.3，路径与结果均改成本次实测 `/tmp/cxx14-118b-worker8/`）；修正 B6/§9.1 数据成员行号 `:113→:114`、补充 over-aligned new 严格档 `-Werror` 下 g++ rc=1 的精确说明。本报告新建 `docs/验证/1.1.8/typeindex.md`。
- **交接**：`cxx14.md` 中 typeindex 相关计数（cxx14 4 TU / 15 TEST、负向 8 条）由 umbrella-version 任务统一同步，本任务未改 `cxx14.md` 与根文档；`docs/验证/1.1.8/` 其它模块报告与 README（若由 lead 统一生成）可引用本报告。

## 7. 验证与证据

环境：g++ 15.2.0、clang++ 22.1.2（`Linux 7.0.0-31-generic`）；独立路径 `/tmp/cxx14-118b-worker8/`；`libgtest.a`/`libgtest_main.a` 在 `/tmp/cxx14-118b-worker8/gtest/` 自建（`third_party/googletest/src` 源码 g++ `-std=c++98 -O2` 编译）；独立构建目录 `/tmp/cxx14-118b-worker8/build`；未使用共享 `build-1.1.6-lead`。

| 命令 / 项 | 结果 |
|---|---|
| `bash /tmp/cxx14-118b-worker8/run_typeindex.sh g++ gcc`（cxx14 4 TU 严格档 C++14 + unit 5 目标严格档 C++98） | **SUMMARY gcc total_tests=52 failed_targets=0**：attr_align_tls 5、return_type 3、spec 3、virtual_final 4、explicit_implicit 6、special_member_access 4、typeindex_const 6、typeindex 15、value_category 6；0 告警（无 WARN-STDERR） |
| `bash /tmp/cxx14-118b-worker8/run_typeindex.sh clang++ clang` | **SUMMARY clang total_tests=52 failed_targets=0**：同 9 目标同 TEST 数；0 告警 |
| `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++` | **8 项，FAIL 0**（4 既有 C++98 + 2 1.1.7 + 2 新 1.1.8 全部 PASS） |
| `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx clang++` | **8 项，FAIL 0** |
| 新负向独立诊断核对（`g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -c`） | 4/4 rc=1，错误诊断命中 `NEG-EXPECT` 且位于 `NEG-LINE` 行（not_overaligned 第 27 行 `static assertion failed`；TLS 第 21 行 `no matching function for call`/`no matching constructor`） |
| `python3 tools/check_contract_refs.py --repo . --module typeindex` | **5 项，FAIL 0**（契约文件 1 个；A/B 接口契约行 16 条；B 边界行 6 条；契约标记 94 个 / 8 个文件） |
| `python3 tools/test_purity.py --repo . --module typeindex --gate` | **16 项，FAIL 0**（扫描 gtest TU 9、辅助 TU 2、负向 8、helper 3，共 22 文件，其中 C++14 目录 4；R1–R16 计数全 0） |
| `cmake -S . -B /tmp/cxx14-118b-worker8/build -G Ninja -DCMAKE_BUILD_TYPE=Release` + `ninja` 9 个 typeindex 目标 | configure rc=0（C++14 标准模式注册 101 个 TU）；构建 **BUILD_RC=0、0 warning/error**，gtest 库与 9 目标链接成功 |
| `ctest --test-dir /tmp/cxx14-118b-worker8/build -R typeindex --output-on-failure` | **9/9 Passed**（4 cxx14 + 5 unit；标签 `cxx14_module_typeindex`/`cxx14_public`/`cxx14_std14`） |
| 探针：T0 宏展开/`-E`（2 文件 × 2 编译器） | **4/4 rc=0**；映射与 `-E` 文本见 §2.1(3) |
| 探针：`noreturn` 诊断 | **2/2 rc=1**，诊断见 §2.1(4) |
| 探针：对齐（`probe_align.cpp`，两编译器严格档） | **2/2 rc=0，`PROBE-OK (align)`**，数值见 §2.1(5) |
| 探针：over-aligned 堆 new | g++ 严格档 **rc=1**（`[-Werror=aligned-new=]`）；g++ 非 `-Werror` 档 **rc=0**（告警）；clang++ 严格/非严格档 **rc=0** 无告警；运行 `align32=1` |
| 探针：TLS（`probe_tls.cpp`，两编译器 C++14 `-pthread`） | **2/2 rc=0，`PROBE-OK (tls)`**，地址不同、计数器隔离/值/name 断言通过 |
| 探针：C++98 TLS（`probe_tls_98.cpp`/`probe_tls_98_gnu.cpp`，两编译器） | **4/4 rc=1**，诊断见 §2.1(7) |
| `python3 tools/check_test_includes.py --repo .` | **PASS**（1315 条 cxx14 include，0 条细粒度/detail include，0 detail 测试目录） |
| `python3 tools/check_license_headers.py --repo .` | **bad=0**（total=1025 derived=68 self=957） |
| `python3 tools/layer_guard.py --repo . --gate` | **PASS**（头文件 161、include 边 647、违规 0、悬空 0） |
| `python3 tools/platform_guard.py --repo . --gate` | **10 项，FAIL 0** |
| `git diff --check -- docs/test-contract/typeindex.md` | **rc=0** |
| `git diff --stat -- include/cxx14/typeindex` | **空**（库文件 0 改动） |
| `git status --porcelain -- <写域>` | `M docs/test-contract/typeindex.md`；`??` 1 cxx14 TU + 2 负向 + `docs/验证/1.1.8/typeindex.md`（本报告） |

> **未执行声明**：三机严格验证（centos6/win11/macos）未执行，由 lead 在打 tag 前统一执行；全量 `ctest` 未执行（仅运行 typeindex 相关 9 项，全量留给 lead 集成）；`coverage_report.py --module typeindex --gate` 未运行；GCC 6.4 未实机运行（仅 `third_party/gcc-6.4/` 源码对照）；MSVC / macOS / Windows 未实机；原失败 worker-8 的中间日志未作为本报告结论依据（所有结果均为本次在 `/tmp/cxx14-118b-worker8/` 实际执行）。

## 8. 跨模块风险交接

1. **计数同步**：`cxx14.md` / umbrella 汇总中 typeindex 测试计数（`tests/cxx14/typeindex/` 4 TU / 15 TEST、`tests/negative/typeindex/` 8 条）由 umbrella-version 任务同步；本任务只改 `typeindex.md` 与 `docs/验证/1.1.8/typeindex.md`。
2. **T0 映射依赖**：`attributes.hpp` 的 C++14 标准拼写映射（`CXX14_ALIGNAS`/`CXX14_ALIGNOF`/`CXX14_ALIGNOF_DIRECT`/`CXX14_NORETURN` → `alignas`/`alignof`/`[[noreturn]]`）经本次探针实测；若 lead/T0 后续改动该平台头，需重跑 T0 探针（`probe_t0_14.cpp`/`probe_t0_98.cpp`）确认。typeindex 头/测试不引用内部宏，不受映射实现细节影响。
3. **over-aligned 堆分配**：C++14 无 aligned-new；g++ 在 `-Werror` 下对 over-aligned `new` 直接编译失败（`-Waligned-new`），clang 静默但同样走非对齐 `operator new`。其它含 over-aligned 容器的模块若在堆上 `new`，不得依赖库/分配器保证对齐；该边界属标准/编译器，不是 typeindex 库缺陷（B6）。
4. **C++98 TLS**：`type_index` 无默认构造且含动态初始化，`__thread` 无法承载；C++98 需每线程类型索引时只能用显式传参/容器方案，不提供 TLS 公开 API（B4）。三机 centos6 GCC 4.4.7 / Clang 3.4.2 上 `thread_local` 相关正向 TU 由构建层 C++14 标准模式开关注册（AUTO/探测），C++98 档不注册；负向 `NEG-STD: c++14` 与 1.1.7 同机制，三机行为由 lead 复核。
5. **属性哨兵覆盖**：`-Werror` 完整调用公开面的编译期哨兵可捕获未来误加 `[[deprecated]]` 或 `[[noreturn]]`；`[[carries_dependency]]` 无对应默认编译器诊断，仅靠全仓 grep（当前 0 命中）证据；若未来在公开面引入依赖顺序属性需人工评审并补登记。
6. **负向正则跨平台**：两条新负向 `NEG-EXPECT` 已覆盖 g++/clang++ 诊断措辞并集；MSVC 三机复跑时若措辞不同由 lead 按 `NEG-EXPECT` 并集调整或复核。
7. **报告占位**：`docs/验证/1.1.8/` 目录由本报告首次创建；其它模块报告/README 由 lead 汇总。

## 9. 结论

- **P0 = 0**、**P1 = 0**、**P2 = 2（已完成）**；B 类边界由 3 项扩为 6 项（B4 TLS / B5 标准属性零消费点 / B6 对齐与 over-aligned）；C/D 各 2 项不变；**库文件 0 改动**。
- 1.1.8 标准属性 / 对齐 / TLS 审计对 typeindex 的结论是**结构性 N/A + 边界登记**：公开面无标准属性消费点（grep 0 命中 + `-Werror` 哨兵 + noreturn 诊断探针）；对齐为自然 8、非 over-aligned（探针 + 新 TU 13 项 `static_assert` + 负向 #8）；无公开 TLS API/内部载体，用户侧 `thread_local` 可用且不豁免无默认构造（TLS 探针 + 新 TU + C++98 探针 + 负向 #7）。全部以“关键词 grep + 探针 + 正/负向 C++14 证据 + 契约登记”锁定，不伪造可选设施、不新增公开 API/宏。
- 验证全部在本机独立路径真实执行通过：g++/clang++ 各 9/9 目标 / 52 TEST、0 告警；负向 8/8；独立 Ninja 构建相关 `ctest -R typeindex` 9/9；门禁 purity 16/16、contract refs 5/5、includes PASS、license bad=0、layer PASS、platform 10 项 FAIL 0；`git diff --check` rc=0、库头 `git diff` 为空。
- 未 commit、未切分支、未改共享平台头/version/根文档/CMake/tools/其它模块；遗留交接与未执行项见 §7、§8。
