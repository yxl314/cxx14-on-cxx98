# type_traits 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.8（标准属性 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`；对齐 `alignas`/`alignof`/`CXX14_ALIGNAS`/`CXX14_ALIGNOF*`/`aligned_storage`/`aligned_union`/`alignment_of`/`max_align_t`/over-aligned；TLS `thread_local`） |
| 模块 | type_traits（公开头 1 个 `include/cxx14/type_traits/type_traits.hpp`，5719 行；**库改动 1 处 +10 行**：BUG-TT-016 P0 修复；新增 C++14 测试 TU 1 个、`NEG-STD: c++14` 负向 5 条；更新契约 `docs/test-contract/type_traits.md`；新增本报告；平台共享头只读未改） |
| 任务 | `task-201`（1.1.8 审查线程池；owner `w118b-1`） |
| 分支 / 基线提交 | `ver118/integration` @ `069fe61a`（起点；共享工作区 `/home/wpx/桌面/tmp/cxx14-111-base` 含 lead 与其它 worker 未提交改动；只读基线，未 commit / 未切分支 / 未 push / 未 ssh） |
| 审查日期 | 2026-12-22 |
| 结论 | **P0 = 1**（已修复：BUG-TT-016 `aligned_union::alignment_value` 缺类外定义，`-O0` odr-use 链接失败）；**P1 = 0**；**P2 = 2**（①新增 C++14 正向 TU 8 TEST + 5 条 C++14 负向；②契约 §0/§1/§3/§6/§7/§10/§13 与本报告同步）；**B 类边界新增登记 3 项**：§7 #22（对齐桶 256 上限 / 默认对齐 `long double` 口径 / 0 元 `aligned_union` 拒绝）、#23（标准属性 0 消费面）、#24（TLS 无公开 API/载体）；C/D 行不变（C28 / D6） |
| 测试 | 新增 `tests/cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp`（470 行 / 8 TEST / 68 处 `EXPECT_*/ASSERT_*` / 1 条 `static_assert` / 14 个 `// CONTRACT:` 标记）；新增 `neg_cxx14_aligned_storage_zero_length.cpp`、`neg_cxx14_aligned_union_zero_arguments.cpp`、`neg_cxx14_aligned_storage_over_256_align.cpp`、`neg_cxx14_aligned_union_over_256_align.cpp`、`neg_cxx14_alignment_of_void_rejected.cpp`（均 `NEG-STD: c++14`）；`tests/cxx14/type_traits/` 15→16 TU / 47→55 TEST；`tests/negative/type_traits/` 50→55 条；`tests/unit/type_traits/` 14+1 TU / 97 TEST、`tests/regression/type_traits/` 2 TU / 8 TEST 未改；契约 123→125 行（A 53 / B 38 / C 28 / D 6） |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64 / Linux 7.0.0-31-generic）：新 TU 8/8 PASS（`-O2` 与 `-O0`，两编译器）；`tests/cxx14/type_traits/` 16 TU 55/55 PASS（经 ctest 32/32 含 unit/regression）；负向 55/55 PASS（两编译器）；独立 Ninja 构建 + `ctest -R 'cxx14_test_(cxx14\|unit\|regression)_type_traits_'` 32/32 PASS；i386（`-m32`）ABI 探针实测；`test_purity` 16 项 0 FAIL；`check_contract_refs` 5 项 PASS（91 A/B 行、182 标记/22 文件）；includes PASS（1370 条/0 detail）；license bad=0（total=1075）；platform_guard 10 项 FAIL 0；layer_guard PASS（161 头/648 边/0 违规）；`git diff --check` rc=0 |
| 文件清单 | 修改 `include/cxx14/type_traits/type_traits.hpp`（+10 行，5709→5719）、`docs/test-contract/type_traits.md`（+65/−11 行）；新增 `tests/cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp` 与 5 条 `tests/negative/type_traits/neg_cxx14_*`、本报告；**未改** `tests/unit/type_traits/**`、`tests/regression/type_traits/**`、`include/cxx14/detail/platform/**`、`docs/test-contract/` 其它文件、根文档、CMake、tools、version |
| 独立构建/验证目录 | `/tmp/cxx14-118b-1/`（`gt/` 自建两编译器 `libgtest.a`/`libgtest_main.a`；`build/` 独立 CMake/Ninja 构建目录；未使用共享 `build-1.1.6*`，未并发全量构建）、`/tmp/cxx14-118b-1-tt/`（本轮探针与中间产物：`tt_align_*`、`i386_check`、`i386_*`、`tt_targets.txt`、`cmake_reconf.log`） |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **1**（已修复） | BUG-TT-016：`aligned_union<Len, T1..T8>::alignment_value` 仅有类内 `static const` 初始化、缺类外定义；`-O0` 下 odr-use 链接 `undefined reference`（g++ 15.2.0 / clang++ 22.1.2 均复现；`-O2` 内联掩盖）。按 GCC 6.4 `type_traits:2105-2106` 补类外定义（+10 行），`-O0`/`-O2` 两编译器 8/8 PASS |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；三族不适用/边界均登记为 B（§7 #22–#24），不新增/不伪造公开属性、TLS 或对齐设施 |
| **P2** | **2** | ①新增 C++14 正/负向证据（1 TU / 8 TEST + 5 负向）；②契约计数、B 边界行、负向清单、§13 与本报告同步（`docs/test-contract/type_traits.md` 与本报告，本任务写域内） |
| **B 类边界** | 3 项新增（§7 #22–#24） | #22 对齐存储桶与默认对齐（B31/B32）；#23 标准属性消费面（B37）；#24 TLS 面（B38） |
| **C 类（明确不提供）** | 不变 | 28 行；本轮无新增 C 项（`is_final`/`_t` 别名等维持 C25/C01–C23） |
| **D 类（内部/名义）** | 不变 | 6 行；本轮无新增 D 项 |

- **P0 = 1 判定依据**（范围 §5）：① 标准属性：`type_traits.hpp` 对 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`/`CXX14_NORETURN`/`CXX14_DEPRECATED` **0 消费点**（grep 0 命中）；全库公开头对 `[[deprecated]]`/`[[carries_dependency]]` 0 消费（不伪造可选设施）；公开 `noexcept` 仅 1.1.6 B-3 已登记的 3 处（`integral_constant` 两成员 + `declval`）。② 对齐：C++14 档由共享平台头 `attributes.hpp` 映射为标准 `alignas`/`alignof`/`[[noreturn]]`（`-E -dM` 实测；C++98 走扩展）；`alignment_of`/`aligned_storage`（桶 1..256）/`aligned_union`（1~8 元）在 C++14 严格档实测正确，`alignas(512)` 超桶按 B31 边界实例化期拒绝；唯一真实缺陷是 `aligned_union::alignment_value` 缺类外定义导致 odr-use 链接失败（BUG-TT-016，P0，已修）。③ TLS：无公开 TLS API、`type_traits.hpp` 无内部 TLS 载体（grep 0 命中）；不新增公开 TLS API；C++11+ 用户可自建 `thread_local cxx14::aligned_storage` 槽（两线程实测每线程独立）。
- **1.1.7 不回退**：1.1.7 复核结论（P0=0、源码 0 改动、C++14 virtual/final 1 TU/6 TEST + 4 条 C++14 负向）未改；`type_traits_cxx14_virtual_final_test` 6/6 PASS（ctest 32/32 之一）；既有 unit 14 TU/97 TEST 与 regression 2 TU/8 TEST 全绿；1.1.6 `constexpr`/`noexcept` 语义未动（`integral_constant` 类外定义与 `value` 声明未改）。
- **未改 `tests/cxx14/README.md`**：该 README 不含按模块的 TU/TEST 计数，新增 TU 由 `tests/CMakeLists.txt` GLOB 自动注册，无需改（且不在本任务写域）。

## 1. 范围、口径与基线

- **依据**：`接口属性审查范围.md` §5（1.1.8 标准属性/对齐/TLS 专章）；`docs/1.1.8计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`；`docs/test-contract/type_traits.md`；`docs/验证/1.1.7/type_traits.md`、`docs/验证/1.1.6/type_traits.md`。
- **写域**：`include/cxx14/type_traits/**`、`tests/cxx14/type_traits/**`、`tests/unit/type_traits/**`、`tests/negative/type_traits/**`、`docs/test-contract/type_traits.md`、`docs/验证/1.1.8/type_traits.md`。本轮实际改动只落在 `include/cxx14/type_traits/type_traits.hpp`、`tests/cxx14/type_traits/`、`tests/negative/type_traits/`、本契约与本报告。
- **口径**：**P0** = 标准属性误用或伪消费、对齐错误/over-aligned 假承诺、可观察的 odr-use/链接缺陷、TLS 语义错误/未登记缺口、破坏 C++98/严格档兼容；**P1** = C++98 可近似但本轮未做；**B** = 标准/编译器/平台/实现继承边界或本模块无适用项（不写成 A、不伪造）；**P2** = 测试/契约/文档；**C/D** = 明确不提供/内部名义项。
- **环境**：Ubuntu 26.04.1 LTS x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（默认 libstdc++ 15）；`cmake 4.2.3`、`ninja 1.13.2`；严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`（C++14 TU）/ `-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 既有 TU，由 CMake/既有构建覆盖）。GCC 6.4 仅作仓库内源码参照（`third_party/gcc-6.4/`），未实机编译；MSVC/三机不在本轮 worker 范围，1.1.8 尚未发布，未做三机严格验证。
- **参考基线**：
  - **GCC 6.4**：`third_party/gcc-6.4/include/c++/6/type_traits:2031-2052` `aligned_storage` 经 `__attribute__((__aligned__(_Align)))` 支持任意对齐（`__aligned_storage_msa` 取最大对齐、无 Len=0 拒绝）；`:2090-2106` `aligned_union`：`static_assert(sizeof...(_Types) != 0, "At least one type is required")`、`_S_len = max(Len, sizeof...)`、`alignment_value = max align`、`type = aligned_storage<_S_len, alignment_value>::type`，并有 `:2105-2106` 类外定义 `template<...> const size_t aligned_union<...>::alignment_value;`。`alignment_of` 以 `__alignof__` 实现。
  - **宿主 libstdc++ 15 / libc++ 参照**：`std::aligned_storage<L, A>` 任意对齐（`struct type { alignas(_Align) unsigned char __data[_Len]; }`，Len=0 为扩展）；默认对齐 16（x86-64/i386 均 16，`__aligned_storage_msa`）；`std::alignment_of<void>` 硬错误；`aligned_union` 0 元硬错误。
  - **T0（只读引用）**：`include/cxx14/detail/platform/compiler/attributes.hpp` 由 lead/T0 维护，本轮未改；`-E -dM` 实测见 §2.1 证据 2。`type_traits.hpp` 对齐只消费 `CXX14_ALIGNAS`（`:5532`）、`CXX14_ALIGNOF`（`:5446/:5459/:5558`）、`CXX14_ALIGNOF_DIRECT`（`:5452`）；不消费 `CXX14_NORETURN`/`CXX14_ALIGNED_TYPE`。
  - **前序基线事实**（未改，摘录）：唯一公开头 `type_traits.hpp` 5709 行（1.1.8 仅 +10 行类外定义 → 5719 行）；`tests/cxx14/type_traits/` 1.1.7 后 15 TU / 47 TEST + helper `support_strict_checks.hpp`；`tests/unit/type_traits/` 14 主 TU + 1 辅助 TU / 97 TEST；`tests/regression/type_traits/` 2 TU / 8 TEST；`tests/negative/type_traits/` 50 条；契约 123 行（A53/B36/C28/D6）。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

1. **标准属性 grep**（`type_traits.hpp` 与全库公开头）：
   - `grep -nE '\[\[noreturn\]\]|\[\[deprecated\]\]|\[\[carries_dependency\]\]|CXX14_NORETURN|CXX14_DEPRECATED|CXX14_CARRIES_DEPENDENCY' include/cxx14/type_traits/type_traits.hpp` → **0 命中**。
   - `grep -rnE '\[\[deprecated\]\]|\[\[carries_dependency\]\]|CXX14_DEPRECATED|CXX14_CARRIES_DEPENDENCY' include/cxx14/` → **0 命中**（全库无 `[[deprecated]]` 声明点、无 `[[carries_dependency]]` 消费点）。
   - `grep -rn 'CXX14_NORETURN\|\[\[noreturn\]\]' include/cxx14/`（排除 `attributes.hpp` 定义）→ 消费点：`error/system_error.hpp:657`、`error/exception.hpp:144/:478/:531`、`concurrency/future.hpp:603/:4907`、`detail/error/throw_helpers.hpp:45/49/53/57/61/65/69/75`；**type_traits 0 处**。
   - 公开 `noexcept`：`grep -n 'CXX14_TT_CXX11_NOEXCEPT' include/cxx14/type_traits/type_traits.hpp` → 定义 `:112/:114`、使用 `:139`（`operator value_type()`）、`:146`（`operator()()`）；`declval` `:2131` 用 `CXX14_DETAIL_NOEXCEPT`（C++11+ → `noexcept`）；内部探针 `detail::nothrow_declval` `:3713`。均为 1.1.6 B-3 既有登记，1.1.8 未改。
2. **平台层 C++14 映射探针**（`echo '#include <cxx14/detail/platform/compiler/attributes.hpp>' | $cxx -std=$std -Iinclude -E -dM -x c++ -`）：
   - `-std=c++14`（g++ 与 clang++ 一致）：`CXX14_ALIGNAS(n)→alignas(n)`、`CXX14_ALIGNOF(T)→alignof(T)`、`CXX14_ALIGNOF_DIRECT(T)→alignof(T)`、`CXX14_NORETURN→[[noreturn]]`、`CXX14_ALIGNED_TYPE(T,n)→T __attribute__((aligned(n)))`。
   - `-std=c++98`（g++ 与 clang++ 一致）：`CXX14_ALIGNAS(n)→__attribute__((aligned(n)))`、`CXX14_ALIGNOF(T)`/`CXX14_ALIGNOF_DIRECT(T)→__alignof__(T)`（i386 另有 ABI 探针分支）、`CXX14_NORETURN→__attribute__((noreturn))`、`CXX14_ALIGNED_TYPE(T,n)→T __attribute__((aligned(n)))`。
3. **对齐实现读源**（`type_traits.hpp`）：`alignment_of` `:5445-5499`（`alignment_of_abstract` 走 `CXX14_ALIGNOF_DIRECT` `:5452`，`alignment_of_impl` 走 `CXX14_ALIGNOF` `:5459`，`void`/cv 空特化 `:5482-5498` 无 `value`）；`aligned_storage` `:5510-5560`（`CXX14_DETAIL_ALIGNED_STORAGE_SPEC` 桶 1..256，`_cxx14_size_check[(Len > 0) ? 1 : -1]`，`union` 成员 `data[Len > ALIGN ? Len : ALIGN]` + `CXX14_ALIGNAS(ALIGN) aligner`，默认 `Align = CXX14_ALIGNOF(long double)` `:5558`）；`aligned_union` `:5563-5651`（1~8 元固定形态，`_M_size_value`、`alignment_value`、`type`；0 元只声明不定义）。
4. **i386 ABI 探针**（`/tmp/cxx14-118b-1-tt/i386_check.cpp`，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -m32/-m64 -Iinclude`，g++ 与 clang++ 各跑）：
   - `-m64` 两编译器：`ptr=8 alignof(long double)=16 alignof(double)=8 max_align_t=16`；`cxx14::aligned_storage<8>::type` 默认对齐=16=std；`alignment_of<long double>`=16=std；`alignment_of<Over512>`=512=std。
   - `-m32` g++：`ptr=4 alignof(long double)=4 alignof(double)=4 max_align_t=16`；默认对齐 cxx14=4 vs std=16；`alignment_of<long double>`=4=std；`alignment_of<Over512>`=512=std。
   - `-m32` clang++：`ptr=4 alignof(long double)=4 alignof(double)=4 max_align_t=8`；默认对齐 cxx14=4 vs std=16；`alignment_of<long double>`=4=std；`alignment_of<Over512>`=512=std。
5. **P0 复现与修复验证**：
   - 修复前：最小探针在 `-O0` 下对 `cxx14::aligned_union<0, int, long double>::alignment_value` 取址并写入 `volatile` 全局指针，g++/clang++ 链接均报 `undefined reference to cxx14::aligned_union<...>::alignment_value`（`-O2` 被内联，不报）。
   - 修复后：新 TU `AlignedUnionAlignmentValueOdrUsable` 在 `-O0` 与 `-O2` 两编译器均链接并 PASS；`nm -C` 在目标文件可见 `cxx14::aligned_union<...>::alignment_value` 的 `u`/`r` 定义符号（多个不同实参/对齐实例），证明 odr-use 检查点真实生效。
6. **TLS grep**：`grep -nE 'thread_local|__thread|CXX14_THREAD_LOCAL|pthread_key|FlsAlloc|TlsAlloc' include/cxx14/type_traits/type_traits.hpp` → **0 命中**；本模块无公开/内部 TLS 载体。

### 2.2 逐项结论

- **标准属性（B37）**：三标准属性在 `include/cxx14/type_traits/**` **零消费点**；`[[deprecated]]`/`[[carries_dependency]]` 全库公开头零消费（不伪造废弃接口或依赖顺序语义）；`CXX14_NORETURN` 消费点在 error/concurrency 模块（只读观察）；公开 `noexcept` 仅 1.1.6 B-3 已登记的 3 处。`-Werror -Wall -Wextra -pedantic-errors` 严格档下公开面空消费哨兵 TU 0 告警。
- **对齐（B31/B32/B33）**：平台层 C++14 标准拼写生效（`-E -dM` 证据 2）；`alignment_of` 与 `alignof`/std 逐值一致（23 类型，含抽象类、`int[7]`、`OverAligned<64>[3]`，`-m32` 下抽象类/数组与 std 同值）；`aligned_storage` 桶 1..256 的 size/align/trivial/standard_layout/地址对齐全部满足（19 组 + `OverAlignedStorageBucketsUpTo256` 的 1..256 全档）；默认对齐 x86-64=16 与 std 同、i386=4（`CXX14_ALIGNOF(long double)`）与 libstdc++ 16 不同（既有 B 边界，§0 (a)）；`aligned_union` 1/2/8 元的 size/align/`alignment_value`/`type` 与 GCC 6.4 语义一致，`alignas(512)` 实参超 256 桶按 B31 拒绝（负向 #54）；`alignment_of<void>` 拒绝（负向 #55，与 C++14 std 硬错误同）；`aligned_storage<0, Align>` 与 0 元 `aligned_union` 拒绝（负向 #51/#52）。**唯一缺陷为 BUG-TT-016（odr-use 链接失败），已修复**。
- **TLS（B38）**：无公开 TLS API、无内部载体，无需/不新增公开 TLS API；C++11+ 用户自建 `thread_local cxx14::aligned_storage` 槽在双线程并发下每线程独立、互不串扰、地址对齐（`ThreadLocalStoragePerThread`）；C++98 档无 `thread_local` 关键字（语言边界）。
- **over-aligned/`max_align_t`**：`alignment_of`/`aligned_storage`/`aligned_union` 对 `alignas(16/32/64/128/256)` 类型按真实对齐工作（x86-64 与 i386）；`alignof(max_align_t)` 记录为 16（g++ x86-64/i386）与 8（clang++ i386），本模块不依赖 `max_align_t` 具体值，仅大小/对齐语义。

## 3. P0 判定与修复

- **BUG-TT-016（P0，已修复）**：`include/cxx14/type_traits/type_traits.hpp`（`+10` 行，5709→5719）在 `aligned_union` 主模板 `};` 之后插入类外定义：
  `template < ::std::size_t Len, typename T1, ..., typename T8> const ::std::size_t aligned_union<Len, T1, ..., T8>::alignment_value;`
  （类内 `static const ::std::size_t alignment_value = ...;` 与全部值/可见性不变）。依据：C++14 [meta.trans.other] 与 GCC 6.4 `type_traits:2105-2106` 同形；类外定义使 `alignment_value` 可 odr-use（取址/绑定常量引用/`volatile` 指针），且 C++14 下 `static const` 与 `constexpr` 的类外定义等价，选 `static const` 与 GCC 6.4 逐字一致并兼容 C++98 档语法。影响面：仅 `aligned_union` 实例化体的符号定义；未改 `type`/`_M_size_value`/其它公开面；未改平台层/根文档/CMake/tools/version。
- **未发现其它 P0**：无标准属性误用；无对齐假承诺（over-aligned 存储/联合/对齐查询均按真实对齐，超 256 桶按 B 边界拒绝而非静默截断）；无 TLS 语义错误或未登记缺口。
- **修复回滚检查**：`git diff -- include/cxx14/type_traits/type_traits.hpp` 只有上述 `+10` 行块；`git diff --check` rc=0。

## 4. 测试变更

- **新增正向 TU**：`tests/cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp`（470 行；8 TEST；68 处 `EXPECT_*/ASSERT_*`；1 条 `static_assert`；14 个 `CONTRACT` 标记：`:34-38` 文件头 B31/B32/B33/B37/B38，各 TEST 前 9 个）：
  - `PublicSurfaceStrictDiagnostics`（B37；严格档公开面消费哨兵）
  - `AlignmentOfMatchesAlignof`（B33；23 类型对拍 `alignof`/`std::alignment_of`）
  - `AlignedStorageBucketsSatisfySizeAndAlignment`（B31；19 组桶 1..256）
  - `AlignedStorageDefaultAlignmentFollowsLongDouble`（B31；默认对齐 = `CXX14_ALIGNOF(long double)`，x86-64 与 std 同）
  - `AlignedUnionSizeAlignmentAndValue`（B32；1/2/8 元 size/align/`alignment_value`/`type`）
  - `AlignedUnionAlignmentValueOdrUsable`（B32 P0 回归；6 个取址/odr-use 观察点）
  - `OverAlignedStorageBucketsUpTo256`（B31/B32；16..256 档 `alignas` 类型就地构造）
  - `ThreadLocalStoragePerThread`（B38；双线程并发 `thread_local aligned_storage` 槽 + `std::atomic` 屏障）
- **新增 C++14 负向**（`NEG-STD: c++14`；§3 #51–55）：`neg_cxx14_aligned_storage_zero_length.cpp`（16 行）、`neg_cxx14_aligned_union_zero_arguments.cpp`（16 行）、`neg_cxx14_aligned_storage_over_256_align.cpp`（22 行）、`neg_cxx14_aligned_union_over_256_align.cpp`（21 行）、`neg_cxx14_alignment_of_void_rejected.cpp`（16 行）。
- **测试夹具说明**：`aligned_storage` 块统一值初始化 `storage_type block = storage_type();`（g++ `-O0 -Werror` 曾对未初始化块取址报 `-Wmaybe-uninitialized`，值初始化后 `-O0`/`-O2` 均 0 告警）；无平台/编译器/标准宏、无 `#if`、无 detail include、无恒真断言、无 `GTEST_SKIP`/`DISABLED_`/早退（`test_purity` 16 项 0 FAIL）。
- **既有测试未改**：`tests/unit/type_traits/`、`tests/regression/type_traits/`、既有 `tests/cxx14/type_traits/` 15 TU 与 `tests/negative/type_traits/` 50 条均未改，全部通过（见 §7）。

## 5. B 类边界登记（P1/B；本轮不修，正向/负向锁定）

| 契约 §7 # | 边界 | 处理与证据 |
|---|---|---|
| #22 | 对齐存储桶上限 256 与默认对齐口径（B31/B32）：`aligned_storage` 桶 1..256；`alignas(512)` 类型对齐如实报告 512，但存储/联合超桶实例化期拒绝（GCC 6.4 任意对齐；libstdc++ 亦任意对齐）；`aligned_union` 0 元拒绝（GCC 6.4 为 `static_assert`）；默认对齐 `CXX14_ALIGNOF(long double)`（x86-64 16=std；i386 4 vs libstdc++ 16，§0 (a) 既有边界） | C++14 负向 #51–54 + 正向 19 组桶/`OverAlignedStorageBucketsUpTo256` + i386 探针；**不判缺陷** |
| #23 | 标准属性消费面（B37）：三标准属性 0 消费点；`[[deprecated]]`/`[[carries_dependency]]` 全库 0 消费（不伪造）；`CXX14_NORETURN` 消费点在 error/concurrency 模块；公开 `noexcept` 3 处（1.1.6 B-3） | grep 证据 + `PublicSurfaceStrictDiagnostics`；**不判缺陷** |
| #24 | TLS 面（B38）：无公开 TLS API、无内部载体；不新增公开 TLS API；C++11+ 用户自建 `thread_local aligned_storage` 槽；C++98 无 `thread_local`（语言边界） | grep 证据 + `ThreadLocalStoragePerThread`；**不判缺陷** |

## 6. P1/P2 与文档交接

- **P1**：0 项。
- **P2-1（测试）**：新增 C++14 正向 TU 1 个（8 TEST）+ C++14 负向 5 条（见 §4）。
- **P2-2（契约与报告）**：`docs/test-contract/type_traits.md`（+65/−11 行；123→125 行、A53/B38/C28/D6）：
  - §0：公开头 5709→5719 行；cxx14 15→16 TU / 47→55 TEST；负向 50→55；完成状态与契约维护加 1.1.8 行；A/B/C/D 计数 123→125。
  - §1：B36 后新增 B37（标准属性公开消费点）、B38（TLS）；B31/B32/B33 行文本未改（值/语义未变）。
  - §3：标题 50→55 条；结果 55/55（两编译器）；追加 #51–55（C++14 对齐边界负向）。
  - §6：公开名 125 行；负向 46→55 条；追加 1.1.8 复核清单项。
  - §7：追加 #22–#24 三行 B 边界。
  - §10：缺陷表追加 BUG-TT-016（P0，已修复）。
  - 新增 §13「1.1.8 标准属性 / 对齐 / TLS 复核（task-201）」（13.1–13.4）。
  - 历史段落（§9/§11/§12 等）未改。
- **本报告**：`docs/验证/1.1.8/type_traits.md`。
- **交接**：`task-201` complete 后回报 lead（P0=1 已修 / P1=0 / P2=2 / B 3 项 / 文件清单 / 命令结果 / 遗留）。

## 7. 验证命令与结果（真实执行）

| # | 命令 | 结果 |
|---|---|---|
| 1 | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Ithird_party/googletest/include -c tests/cxx14/type_traits/type_traits_cxx14_align_attr_tls_test.cpp` + 链接 `/tmp/cxx14-118b-1/gt/libgtest*.a` + 运行 | compile/link rc=0；**8/8 PASS**（g++ 15.2.0） |
| 2 | 同 #1，`clang++` | compile/link rc=0；**8/8 PASS**（clang++ 22.1.2） |
| 3 | 同 #1/#2，`-O0` | 两编译器 compile/link rc=0；**8/8 PASS**（BUG-TT-016 回归在 `-O0` 与 `-O2` 均生效） |
| 4 | `nm -C /tmp/cxx14-118b-1-tt/tt_align_O2_g++.o \| grep alignment_value` | 输出 `u`/`r` 定义符号（`aligned_union<...>::alignment_value` 多个实参实例） |
| 5 | `python3 tools/run_negative_tests.py --repo . --module type_traits --cxx g++` | **55 项，FAIL 0**（含 5 条新增 C++14 负向 PASS） |
| 6 | `python3 tools/run_negative_tests.py --repo . --module type_traits --cxx clang++` | **55 项，FAIL 0**（同上） |
| 7 | `python3 tools/test_purity.py --repo . --module type_traits --gate` | **16 项，FAIL 0**（R1–R16 全 0） |
| 8 | `python3 tools/check_contract_refs.py --repo . --module type_traits` | **5 项 PASS**：A/B 接口契约行 **91 条**（= A53+B38）；标记 **182 个（22 文件）**；无幽灵标记 |
| 9 | `python3 tools/check_license_headers.py --repo .` | `total=1075 derived=68 self=1007 bad=0` |
| 10 | `python3 tools/check_test_includes.py --repo .` | PASS（1370 条 cxx14 include、21 允许头、0 条 detail include） |
| 11 | `python3 tools/platform_guard.py --repo . --gate` | 10 项，FAIL 0 |
| 12 | `python3 tools/layer_guard.py --repo .` | PASS（161 头 / 648 include 边 / 0 违规） |
| 13 | `cmake -S . -B /tmp/cxx14-118b-1/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON` + 构建 32 个 type_traits 测试目标 + `ctest -R 'cxx14_test_(cxx14\|unit\|regression)_type_traits_' --output-on-failure` | 新 TU 目标已注册并构建；**32/32 PASS**（cxx14 16 + unit 14 + regression 2；`100% tests passed`） |
| 14 | i386/ABI 探针（§2.1 证据 4） | `-m64` 与 `-m32` × g++/clang++ 实测值记录于 §2.1；`alignment_of<Over512>`=512=std；cxx14 默认对齐 `-m32`=4 vs std=16 |
| 15 | `git diff --check` | rc=0；`git diff --stat -- include/cxx14/type_traits/type_traits.hpp docs/test-contract/type_traits.md` → `+10` 与 `+65/−11` |

- **未执行**：MSVC、GCC 6.4、GCC 4.4/5.4 实机（GCC 6.4 仅源码对照）；三机/六机复验（lead 统一执行）；全量库构建与其它模块 ctest；C++11 档单独构建（新 TU 为 C++14 严格档，按 `tests/cxx14` 规则仅 `-std=c++14` 构建）。

## 8. 跨模块风险与遗留

- **共享平台头（只读核查，未改）**：`include/cxx14/detail/platform/compiler/attributes.hpp`（lead/T0 维护）在 C++14 档映射正确（§2.1 证据 2）；`CXX14_ALIGNED_TYPE(T,n)` 保持扩展属性（GNU `T __attribute__((aligned(n)))` / MSVC `T`），type_traits 不消费。`CXX14_NORETURN` 的公开消费点在 error/concurrency 模块（`error/exception.hpp`、`error/system_error.hpp`、`concurrency/future.hpp`、`detail/error/throw_helpers.hpp`），其 C++14 标准拼写生效性由对应模块复核确认；type_traits 0 消费点。
- **遗留（非本模块写域，报 lead）**：`docs/API分析/17-type_traits.md:15/:17/:28/:36` 口径漂移（称 C++14 新增公开 `is_final`、称 cxx14 9 个 TU，实际 C25 不提供 且现为 16 TU）——1.1.7 已报告，1.1.8 未改该文档，仍待 lead/文档线处理。
- `<cxx14/type_traits/type_traits.hpp>` 的 `aligned_union` 0 元拒绝方式（incomplete type）与 GCC 6.4 `static_assert` 措辞不同但同为编译期硬错误，属 B32 既有形态（未变）；负向 #52 的 NEG-EXPECT 覆盖两编译器措辞。
- 无共享平台/根文档/CMake/tools/version 改动；无需要 lead 处理的 P0 共享改动。`tests/negative/` 目前 55 条均本机两编译器通过，三机复验待 lead 统一执行。

## 9. 结论

- **P0 = 1（BUG-TT-016，已修复并回归）**：`aligned_union::alignment_value` 补类外定义（+10 行），`-O0` odr-use 链接失败消除；`-O0`/`-O2` × g++/clang++ 8/8 PASS。
- **P1 = 0**；**P2 = 2**（测试证据 + 契约/报告同步）；**B 类新增 3 项**（§7 #22–#24），均为 ABI/语言/标准库近似边界，不判缺陷。
- 三族结论：标准属性零消费、不伪造；对齐经平台层标准拼写 + 有限桶 1..256（超桶拒绝）与默认对齐 `long double` 口径，实测与 GCC 6.4 语义对齐（i386 默认对齐差异为既有 B 边界）；TLS 无公开 API/载体、不新增，用户自建 `thread_local` 槽每线程独立。
- 测试/门禁全绿（55/55 负向、32/32 ctest、16/16 purity、5/5 contract refs、includes/license/platform/layer）；未执行项见 §7。
- `task-201` 交付：① P0 修复 + 正/负测试；② 契约更新；③ 本报告；④ 已 complete 并回报 lead。
