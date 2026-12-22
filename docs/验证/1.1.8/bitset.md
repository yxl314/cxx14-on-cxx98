# bitset 模块 1.1.8 审查报告（标准属性 / 对齐 / TLS）

- 任务：task-188（`1.1.8` 标准属性 / 对齐 / TLS 审查 · bitset）
- worker：`w118b-3`（lead 指派；原 worker 遗留的 task-192/cstddef 已先完成并另报）
- 工作区：`/home/wpx/桌面/tmp/cxx14-111-base`（分支 `ver118/integration` @ `069fe61a`，含 lead 与并行 worker 未提交改动）
- 独立工作目录：`/tmp/w118b-3/`（`bsprobe/` 探针、`gtest/`+`gtest32/` 自建 gtest 静态库、`build-bitset/` 独立 Ninja 构建）
- 日期：2026-12-22
- 写域：`include/cxx14/bitset/**`（本轮未改）、`tests/cxx14/bitset/**`、`tests/unit/bitset/**`（未改）、`tests/negative/bitset/**`、`docs/test-contract/bitset.md`、`docs/验证/1.1.8/bitset.md`。未触碰其它模块、共享平台头、根文档、`tools/`、`tests/CMakeLists.txt`；未 commit/切分支/push/ssh。

## 0. 结论摘要

| 项 | 结论 |
|---|---|
| P0 | **0**（bitset 在标准属性 / 对齐 / TLS 三族均无应修而未修的公开面；`include/cxx14/bitset/**` **0 改动**） |
| P1 | **0**（C++98 可近似未做项：无；不伪造 `alignas`/`alignof`/`thread_local`/标准属性） |
| P2 | **2**：① 新增 C++14 正/负向测试（§4）；② `docs/test-contract/bitset.md` 同步与本文报告（§6） |
| B 类 | 新增边界 **B1 对齐与布局 / B2 标准属性零消费点 / B3 TLS 载体**（契约 §1.2，共 3 行，独立于 56 行接口行）；既有接口 B 行 #3/#29/#53/#54/#56 不变 |
| C/D 类 | 不变：C=0、D=0（1.1.8 无新增） |
| 正/负向 | 新增 `tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp`（558 行 / 5 TEST / 40 `static_assert` / 140 `EXPECT_*`）；新增负向 3 条（`tests/negative/bitset/` 5→8）；`tests/cxx14/bitset/` 6 TU/23 TEST → **7 TU/28 TEST** |
| 验证 | 新 TU g++/clang++ × x64/`-m32` 四档各 **5/5 PASS**；7 个 cxx14 TU 严格档两编译器各 **28/28 PASS**；负向两编译器各 **8/8 PASS**；独立 Ninja `ctest -R bitset` **18/18 PASS**；purity 全量与 bitset 模块 **16/16 PASS**；`check_contract_refs --repo .` **23/23 PASS**；includes/license/layer PASS；platform 唯一 FAIL 属 `error/exception.hpp`（非本模块，§8） |

## 1. 范围、口径与基线

- **必读与依据**：`接口属性审查范围.md` §5、`docs/1.1.8计划书.md`、`docs/铁面测试规范.md`（R1–R16）、`tests/cxx14/README.md`、`docs/test-contract/bitset.md`、`docs/验证/1.1.7/bitset.md`（9 节格式基线）、`docs/验证/1.1.6/bitset.md`、源码与既有测试。
- **基准**：C++14 参照唯一基准 `third_party/gcc-6.4/`（`include/c++/6/bitset` 与 libstdc++-v3 源）；宿主 `std::bitset` 仅作标准强制可观察语义的有界旁证（本报告仅对 N≥1 的自然对齐/大小作本机 ABI 旁证，**不**作为布局基准；GCC 6.4 源为布局/对齐唯一权威）；实现定义项锁 GCC 6.4。
- **审查对象**：`include/cxx14/bitset/bitset.hpp`（1494 行；`cxx14` 伞头 `include/cxx14/cxx14.hpp:38` include；`include/cxx14/bitset/` 仅 `CMakeLists.txt` + `bitset.hpp`）。
- **契约口径**：bitset 有独立契约文件 `docs/test-contract/bitset.md`（属本任务写域，可直接编辑）；`docs/test-contract/cxx14.md` 为伞头契约（**未编辑**，bitset 接口不在其中）。本任务不新建 `docs/test-contract/cstddef.md` 一类文件。

## 2. 审计：标准属性 / 对齐 / TLS

### 2.1 方法与原始证据（全部本机真实执行）

**E1 源码穷举（grep 计数，`include/cxx14/bitset/bitset.hpp`）**

| 模式 | 计数 | 模式 | 计数 |
|---|---|---|---|
| `\[\[` | **0** | `alignas` | **0** |
| `CXX14_NORETURN` | **0** | `alignof` | **0** |
| `CXX14_DEPRECATED` | **0** | `thread_local` | **0** |
| `CXX14_ALIGNAS` | **0** | `__thread` | **0** |
| `CXX14_ALIGNOF` / `_DIRECT` | **0** / **0** | `CXX14_THREAD` | **0** |
| `CXX14_ALIGNED_TYPE` | **0** | `mutable` | **0** |
| `virtual` / `override` / `final` | **0** / **0** / **0** | `CXX14_DETAIL_OVERRIDE` / `_FINAL` | **0** / **0** |
| `static` | 42（全为静态成员函数/静态常量；静态数据成员正则复查 **0 行**） | `noexcept` | 2（C++98 兼容文档化，`CXX14_DETAIL_NOEXCEPT` 127 处） |
| `CXX14_DETAIL_CONSTEXPR` | 33（既有 1.1.6，未改） | — | — |

**E2 GCC 6.4 基线（`third_party/gcc-6.4/include/c++/6/bitset`，逐行核对）**

- `:71-76` `template<size_t _Nw> struct _Base_bitset { typedef unsigned long _WordT; _WordT _M_w[_Nw]; ... }`；
- `:371-375` `template<> struct _Base_bitset<1> { typedef unsigned long _WordT; _WordT _M_w; ... }`（恰 1 个存储字，无填充/额外成员）；
- `:517-520` `template<> struct _Base_bitset<0> { typedef unsigned long _WordT; ... }`（无数据成员，空类）；
- `:746-750` `template<size_t _Nb> class bitset : private _Base_bitset<_GLIBCXX_BITSET_WORDS(_Nb)> { ... typedef unsigned long _WordT; }`（私有继承、自身无数据成员）；
- `:798-803` `class reference { friend class bitset; _WordT* _M_wp; size_t _M_bpos; ... }`；
- `:1561-1567` `template<size_t _Nb> struct hash<bitset<_Nb>> : public __hash_base<size_t, bitset<_Nb>> { ... }`（空基类 + 成员函数，无数据成员）；`:1573-1580` `hash<bitset<0>>`。

本库公开面与上述结构一一对应：`bitset.hpp` 私有继承 `_Base_bitset<CXX14_BITSET_WORDS(_Nb)>`、存储 `unsigned long`、`reference` 两成员、`hash` 空继承 `container::__hash_base`（`functional_hash.hpp:78-82`）。

**E3 对齐/布局探针**（`/tmp/w118b-3/bsprobe/probe_align.cpp`；`g++`/`clang++` × x64/`-m32` 四档均真实运行）

| N | x64 cxx14 al/sz | x64 std al/sz | i386 cxx14 al/sz | i386 std al/sz | `reference` x64 / i386 | `hash` |
|---|---|---|---|---|---|---|
| 0 | 1 / 1 | 1 / 1 | 1 / 1 | 1 / 1 | 8/16 ｜ 4/8 | 1/1 |
| 1 | 8 / 8 | 8 / 8 | 4 / 4 | 4 / 4 | 8/16 ｜ 4/8 | 1/1 |
| 33 | 8 / 8 | 8 / 8 | 4 / 8 | 4 / 8 | 8/16 ｜ 4/8 | 1/1 |
| 64 | 8 / 8 | 8 / 8 | 4 / 8 | 4 / 8 | 8/16 ｜ 4/8 | 1/1 |
| 65 | 8 / 16 | 8 / 16 | 4 / 12 | 4 / 12 | 8/16 ｜ 4/8 | 1/1 |
| 100 | 8 / 16 | 8 / 16 | 4 / 16 | 4 / 16 | 8/16 ｜ 4/8 | 1/1 |

（`unsigned long`：x64 8/8、i386 4/4；`void*`：8/8、4/4；`long double`：x64 16/16、i386 4/12。g++ 与 clang++ 输出一致；完整 11 档 N=0/1/8/31/32/33/63/64/65/100/128 探针均运行。）

**E4 标准属性/对齐诊断探针**（`-std=c++14 -fsyntax-only -Iinclude`，`/tmp/w118b-3/bsprobe/{n2,n3,t1,t2,t3}.cpp` 与 `carries_probe.cpp`）

| 探针 | g++ 15.2.0 | clang++ 22.1.2 | 用途 |
|---|---|---|---|
| `[[noreturn]] cxx14::bitset<64> obj;` | warning `'noreturn' attribute ignored [-Wattributes]`，**rc=0** | error `'noreturn' attribute only applies to functions`，rc=1 | g++ 不失败 → **不可作负向** |
| `alignas(1) cxx14::bitset<64> obj;`（弱化对齐） | 无诊断 rc=0 | 无诊断 rc=0 | 不可作负向 |
| `alignas(8) int f();` | 无诊断 rc=0 | error `'alignas' attribute only applies to variables, data members and tag types` | 不可用（g++ 宽松） |
| `thread_local int f();` | error `storage class 'thread_local' invalid for function 'f'` | error `'thread_local' is only allowed on variable declarations` | 两编译器均失败（候选，未选用） |
| 静态断言失败（三条负向见 E6） | `error: static assertion failed: ...` | `error: static assertion failed due to requirement '...': ...` | **选用**：两者均编译失败且措辞无关正则可命中 |
| 用户 `[[carries_dependency]]` 函数（`-Werror`） | error `'carries_dependency' attribute ignored [-Werror=attributes]` | rc=0（无诊断） | 编译器差异；**不放入 `-Werror` TU**，仅登记 |

**E5 公开面 `-Werror` 哨兵**：新 TU 第 4 个 TEST 在 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 下完整调用公开面（构造族、代理、运算符族、`to_ulong`/`to_ullong`/`to_string`、`_Find_first`/`_Find_next`、流 I/O、`hash`、异常、N=0），并验证 include 后用户侧 `[[noreturn]]`（实际 throw，`EXPECT_THROW`）与 `[[deprecated]]` 声明（仅解析、不调用/不取址）仍可用：两编译器均 rc=0、0 告警。若未来给公开 API 加 `[[deprecated]]` 或误加 `[[noreturn]]`，本 TU 会编译失败。

**E6 负向静态断言哨兵（实测诊断）**

| 负向文件 | g++ 诊断 | clang++ 诊断 |
|---|---|---|
| `neg_bitset_align_not_weaker_than_word.cpp` | `static assertion failed: bitset<N> alignment must not be weaker than its storage word` | `static assertion failed due to requirement 'alignof(cxx14::bitset<64>) < alignof(unsigned long)': ...` |
| `neg_bitset_not_overaligned.cpp` | `static assertion failed: bitset<N> must not be over-aligned beyond max_align_t` | `static assertion failed due to requirement 'alignof(cxx14::bitset<64>) > alignof(cxx14::detail::max_align_t)': ...` |
| `neg_bitset_reference_align_not_weaker_than_pointer.cpp` | `static assertion failed: bitset<N>::reference alignment must equal pointer alignment` | `static assertion failed due to requirement 'alignof(cxx14::bitset<64>::reference) < alignof(unsigned long *)': ...` |

**E7 TLS 探针/测试**：新 TU 第 5 个 TEST（`-pthread`）在主线程与两个 `std::thread` 中实测：`thread_local bitset<65>` 默认零初始化、每线程地址互异（主/worker_a/worker_b 三地址两两不等）、主线程置位不被子线程改写；`thread_local bitset<8>(0xAB)` 每线程首次调用初始化一次（同线程第二次传 `0x00` 仍保留 `0xAB` 的 5 个置位）、子线程 A 首次 `0x0F`（4 位置位）与子线程 B 首次 `0xAB`（5 位置位）互不串扰；`thread_local int` 计数器主/子线程隔离（主 7、子 11/22）；容器地址按 `alignof(bitset<65>)` 对齐。两编译器均 PASS。

### 2.2 逐项结论

#### 2.2.1 标准属性（`[[noreturn]]` / `[[deprecated]]` / `[[carries_dependency]]`）——**B2**

- 公开头 `bitset.hpp` 三属性 **0 消费点**（E1）；bitset 是纯值/代理容器，无「不返回」函数声明点（异常路径经 `detail::error::__throw_*`，其 `[[noreturn]]` 属错误层 `cxx14/error/`，不属 bitset 公开面）；标准 [template.bitset] 无 deprecated 成员、无 `[[carries_dependency]]` 消费接口。**不增补、不伪造可选设施**，库 0 改动。
- `CXX14_DETAIL_NOEXCEPT`（127 处）表达不抛保证（既有 A 口径），"不抛"不等于"不返回"，不构成 `[[noreturn]]` 站点；`CXX14_ALIGNAS`/`CXX14_ALIGNOF` 由 T0 平台层与其它模块消费，bitset 不引用。
- 编译期哨兵见 E5；用户侧 `[[carries_dependency]]` 的 g++/clang 诊断差异见 E4（不写断言、登记 B2）。**结论：无适用项，B2 登记，P0=0。**

#### 2.2.2 对齐（`bitset<N>` / `reference` / `hash` / `alignas` / `aligned_storage` / over-aligned / `operator new`）——**B1**

- **标准拼写**：`alignof(bitset<N>)`、`alignas(32/64)`、`std::alignment_of` 与 `std::aligned_storage<sizeof, alignof>` 在 C++14 下均可用（新 TU 静态断言 + 运行时校验）；include 后用户侧 `alignas`/`alignof` 正常（头内无关键字宏窗口）。
- **GCC 6.4 布局基线**：`_Base_bitset<WORDS(N)>` 唯一数据成员 `unsigned long _M_w[]`；N≥1 时 `alignof == alignof(unsigned long)`、`sizeof == ceil(N/字宽)*sizeof(unsigned long)`；`N=0` 空类 1/1；`reference` 对齐 == 指针对齐、大小 == 指针 + `size_t`；`hash` 空类 1/1（E2/E3；静态断言锁定公式，`-m32` 实跑验证 ILP32 的 4 字节字与 12 字节 `bitset<65>`）。
- **非 over-aligned**：`alignof(bitset<64/65>) <= alignof(max_align_t)`（x64 8≤16、i386 4≤4/8 视 ABI 而成立；本机两档实测成立）→ 普通 `operator new`/`new` 表达式满足对齐（新 TU 实测 `operator new(sizeof(bitset<64>))` 地址按 `alignof` 对齐、堆 `new bitset<64/65>` 对齐且位语义正确）。
- **`alignas` 容器与 `aligned_storage`**：栈/文件作用域静态 `alignas(32/64)` 容器与含 `bitset<65>[3]` 的 `alignas(64)` 结构体地址按 32/64 对齐；`std::aligned_storage<sizeof, alignof>` 及 `aligned_storage<sizeof,64>` 放置 new 后位语义正确。
- **边界**：C++14 无 aligned operator new（C++17 才有）；over-aligned 堆分配不由库保证/提供，不承诺（B1 登记）。`bitset<0>`/`reference`/`hash` 的布局属实现定义，**不与宿主 std 对拍**，只锁 GCC 6.4；MSVC 复验表明宿主 `std::bitset` 布局随 STL 实现而异（N=65：对齐 8/16 字节，而 GCC 6.4 的 `unsigned long` 口径在 LLP64 下为 4/12 字节），故 MSVC 收尾时删除宿主 std 布局旁证断言，只保留 GCC 6.4 公式。**结论：布局/对齐正确且与 GCC 6.4 同构，P0=0。**

#### 2.2.3 TLS（`thread_local` / `__thread` / 内部载体 / 公开 API 缺口）——**B3**

- 公开头 `thread_local`/`__thread`/`CXX14_THREAD` **0 命中**；无静态数据成员、无函数局部 static 缓存、无内部 TLS 载体（E1）；标准 [template.bitset] 无 TLS 公开 API → **无公开 API 缺口，维持不新增公开 TLS API**（库 0 改动）。
- 用户侧 `thread_local cxx14::bitset<N>` 在 C++11+ 可用且每线程独立（E7 两编译器实测）；默认零初始化、带初值构造每线程一次、线程间互不串扰、主线程状态不被子线程改写。
- **C++98 无 `thread_local`**（语言级缺口，B3 登记；范围 §5 D）；`__thread` 不能承载带动态初始化的 `bitset` 等对象，不伪造。**结论：无公开改动，B3 登记，P0=0。**

#### 2.2.4 C++98

- bitset 公开头 `CXX14_DETAIL_CONSTEXPR`/`CXX14_DETAIL_NOEXCEPT` 双档映射保持既有口径（1.1.6/1.1.7 已验）；本轮未改库头，C++98 语法/语义不受影响。新 TU 为 `tests/cxx14/` 标准模式测试（C++14），负向 3 条均 `NEG-STD: c++14`；未新增 C++98 负向。

#### 2.2.5 与 GCC 6.4 对照

- 布局/对齐/大小/`reference` 成员/`hash` 基类均与 GCC 6.4 `include/c++/6/bitset` 源一致（E2）；`bitset<0>` 空类、`_Base_bitset<1>` 单字特化、`_Base_bitset<_Nw>` 泛型三者同构。
- 与 GCC 6.4 的差异仅在既有约定（A #52 hash 具体数值载体不同、B #3/#29 `detail::uint64_t` 载体、#53/#54 SGI `_Find_*`、#56 constexpr 子集），本轮均未触碰。

## 3. P0 判定与修复

- **P0 = 0，未改任何库实现文件**：`git diff -- include/cxx14/bitset` 为空；`bitset.hpp` 1494 行 0 改动。
- 标准属性无适用/消费点（不伪造）；布局/对齐已与 GCC 6.4 同构且无非 over-aligned 问题；TLS 无公开 API/内部载体缺口 → 无 P0 可修。
- 新增测试、负向、契约与报告属 P2（§6）。

## 4. 测试变更

### 4.1 新增 C++14 正向 TU

`tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp`（558 行；5 TEST；40 条 `static_assert`；140 条 `EXPECT_*`；头注释含 `// CONTRACT: bitset:B1/B2/B3`；只 include 公开聚合头、标准头与 gtest，不引用内部宏/`cxx14::detail::`）：

1. `LayoutAndAlignmentMatchGcc64Baseline`（B1）：GCC 6.4 公式静态断言 + N=0/1/33/64/65/100/128 复核 + 非 over-aligned/位语义（不使用宿主 std 布局作旁证）。
2. `ReferenceAndHashLayoutFollowGcc64Baseline`（B1）：`reference` 对齐/大小、`hash` 空类 1/1、`hash` 相等对象同值与 `bitset<0>` 恒 0（不比较具体数值）。
3. `AlignasAlignedStorageAndOperatorNewKeepAlignment`（B1）：栈/静态 `alignas(32/64)` 容器、`alignas(64)` 含 `bitset<65>[3]` 结构体、`std::aligned_storage` 自然/64 两档放置 new、`operator new`/`new` 堆分配对齐。
4. `PublicSurfaceIsFullyUsableWithoutStandardAttributeConsumption`（B2）：`-Werror` 完整公开面调用（含异常、N=0、流 I/O、hash、SGI `_Find_*`）；用户侧 `[[noreturn]]` 抛异常、`[[deprecated]]` 声明解析；`[[deprecated]]` 仅声明不调用/不取址。
5. `ThreadLocalBitsetInstancesArePerThreadAndIsolated`（B3）：主线程 + 两 `std::thread` 的默认零初始化、地址互异、带初值构造每线程一次、计数器隔离、主线程不变。

### 4.2 新增 C++14 负向（`tests/negative/bitset/`，5 → 8 条）

| # | 文件 | 断言（正确实现下恒假） | 用途 |
|---|---|---|---|
| 6 | `neg_bitset_align_not_weaker_than_word.cpp` | `alignof(bitset<64>) < alignof(unsigned long)` | 锁 N≥1 对齐不弱于存储字（布局退化则用例失效） |
| 7 | `neg_bitset_not_overaligned.cpp` | `alignof(bitset<64>) > alignof(cxx14::max_align_t)` | 锁非 over-aligned（普通 `operator new` 对齐保证）；用本库 `cxx14::max_align_t` 避免非 C++14 目录的 std oracle（R10） |
| 8 | `neg_bitset_reference_align_not_weaker_than_pointer.cpp` | `alignof(bitset<64>::reference) < alignof(unsigned long *)` | 锁 `reference` 对齐 == 指针对齐（代理退化则用例失效） |

三者均 `NEG-STD: c++14`、`NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>`、`NEG-LINE` 位于 `static_assert` 行；只 include 公开聚合头。

### 4.3 既有测试重跑（未改动）

- 既有 6 个 cxx14 bitset TU（`a_review`、`constexpr`、`conversion`、`noexcept`、`special_members`、`virtual_final`）严格档两编译器全 PASS（与新 TU 合计 28/28）；11 个 unit TU 经独立 Ninja 构建 + ctest 18/18 PASS。
- 既有 5 条负向未改动，运行器 8/8 全 PASS（含新 3 条）。

### 4.4 旧 worker scratch 复用与纠正

- `/tmp/w118b-3/bsprobe/` 既有探针（`probe_align.cpp`、`n2/n3/t1/t2/t3.cpp`、`probe_attr.cpp`、`probe_extra.cpp`）全部重新执行核对；其中早期 `probe_extra` 暴露两个问题并已纠正：① 用户 `[[carries_dependency]]` 在 g++ 严格档触发 `-Werror=attributes` → 不放入 `-Werror` TU；② gtest 自写 main 探针只链 `gtest-all.o`（带 `gtest_main.o` 会重定义 main），实际测试 TU 链 `gtest-all.o + gtest_main.o`。
- 新 TU 初稿三处测试自身缺陷在首轮编译/运行暴露并修正（非库缺陷）：`aligned_holder32` 成员访问误写 `value[0]`、匿名命名空间内的 `[[deprecated]]` 仅声明被 `-Wunused-function` 报警（改为外部链接声明且不取址）、`r.flip()` 全翻转后 `all()` 断言逻辑写反（改为 `set()` 后 `all()`、`flip()` 后 `none()`）。修正后两编译器四档 5/5 PASS。

## 5. B/C/D 边界

| # | 边界/残留 | 类别 | 证据 | 处理 |
|---|---|---|---|---|
| B1 | 对齐与布局：标准不规定 `bitset` 布局；GCC 6.4 源为唯一基准（`unsigned long` 字、`_Base_bitset<0>` 空类、`reference` 指针+`size_t`、`hash` 空类）；自然对齐 ≤ `max_align_t` 非 over-aligned；C++14 无 aligned-new，over-aligned 堆不承诺；`bitset<0>`/`reference`/`hash` 不与宿主 std 对拍 | B 类（实现定义/标准边界） | E2/E3/E6；新 TU 40 条静态断言 + 3 个对齐 TEST；负向 #6/#7/#8 | 契约 §1.2 B1；不新增宏/API；不承诺 over-aligned 堆 |
| B2 | 标准属性零消费点：公开头对 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 与 `CXX14_*` 对齐/属性宏均 0 消费；不伪造；`-Werror` 下完整调用公开面作编译期哨兵；用户 `[[carries_dependency]]` 在 g++ `-Werror=attributes`、clang 接受属编译器差异（不写断言） | B 类（无适用项 + 编译器边界） | E1/E4/E5；新 TU 第 4 TEST；探针诊断 | 契约 §1.2 B2；不新增宏/API；若公开面新增属性消费点须重审 |
| B3 | TLS：公开头 `thread_local`/`__thread`/`CXX14_THREAD` 0 命中、无静态数据成员/内部 TLS 载体；标准无 TLS 公开 API → 无缺口、不新增公开 TLS API；C++11+ 用户可自建每线程 `bitset<N>`（独立、默认零、带初值一次）；C++98 无 `thread_local`（`__thread` 不能承载动态初始化对象） | B 类（语言级缺口；不新增公开 TLS API） | E1/E7；新 TU 第 5 TEST；`-pthread` 两编译器实跑 | 契约 §1.2 B3；维持不新增公开 TLS API |
| C（不变） | C=0（C++14 bitset 接口全部提供）；1.1.8 无新增 C | — | §0 既有记载 | 不变 |
| D（不变） | D=0；1.1.8 无新增 D；C++98 无 `thread_local` 按 B3 登记而非 C/D | — | 范围 §5 | 不变 |

## 6. P1/P2 与契约增量交付清单

### 6.1 P1 / P2

- **P1：0**。无「C++98 可近似但未做」项（C++98 无 `alignas`/`alignof`/`thread_local`/标准属性，不伪造；库头未改）。
- **P2：2**：① 正/负向测试（§4）；② 契约同步（`docs/test-contract/bitset.md`，属本任务写域，已直接编辑）+ 本报告。

### 6.2 契约增量（已在 `docs/test-contract/bitset.md` 落地；lead 汇总用）

> bitset 契约是独立文件（`docs/test-contract/bitset.md`，非 `docs/test-contract/cxx14.md`），在本任务写域内，已直接编辑完成；**`docs/test-contract/cxx14.md` 未编辑**（bitset 接口不在该伞头契约中）。以下为已落地的增量清单，供 lead 汇总 1.1.8 总览与门禁口径：

**(a) 行变更**

- **A/B/C/D 接口行**：不变（A 51 / B 5 / C 0 / D 0，共 56 行）。
- **新增 §1.2「B 类边界（标准属性 / 对齐 / TLS；1.1.8 登记，不计入 56 行接口行）」**，3 行：`B1` 对齐与布局、`B2` 标准属性零消费点、`B3` TLS 载体（表头 `| # | 契约点 | 类 | 标准条款 | 边界说明（原因） | 测试/登记 |`，与 typeindex 契约 §1.4 同构）。
- **§0 计数说明**：追加「1.1.8 B 类边界（3 行，不计入 56 行接口行）」一句；`check_contract_refs.py --module bitset` 输出「A/B 接口契约行：56 条；B 边界行：3 条；契约标记：178 个（15 个文件）」。

**(b) 计数同步**

- `tests/cxx14/bitset/`：**6 TU / 23 TEST → 7 TU / 28 TEST**（+`bitset_cxx14_align_attr_tls_test.cpp`，5 TEST）。
- `tests/negative/bitset/`：**5 条 → 8 条**（+3 条 1.1.8 C++14 静态断言哨兵）。
- `tests/unit/bitset/`：11 TU / 95 TEST 不变。
- 全量 `tests/cxx14/` 总数 1.1.8 由各模块完成报告汇总，本任务不锁总数（当前工作树含多个并行 worker 新增 TU）。

**(c) 负向清单（§3 表追加 #6–#8）**

| # | 被拒绝用法 | 文件 | NEG-EXPECT（措辞无关） | 期望 |
|---|---|---|---|---|
| 6 | `bitset<N>` 对齐弱于存储字 `unsigned long` | `neg_bitset_align_not_weaker_than_word.cpp`（`NEG-STD: c++14`） | `(static assertion failed\|static_assert failed\|static_assertion<false>)` | 编译失败 |
| 7 | `bitset<N>` over-aligned（超过 `cxx14::max_align_t`） | `neg_bitset_not_overaligned.cpp`（`NEG-STD: c++14`） | 同上 | 编译失败 |
| 8 | `bitset<N>::reference` 对齐弱于存储字指针 `unsigned long*` | `neg_bitset_reference_align_not_weaker_than_pointer.cpp`（`NEG-STD: c++14`） | 同上 | 编译失败 |

**(d) § 内容建议/已加内容**

- §7 新增第 11 条（B1–B3 边界摘要与测试指向）；§8 新增 1.1.8 验收清单条；新增 `## 12. 1.1.8 标准属性 / 对齐 / TLS 审查`（12.1 结论、12.2 对齐矩阵、12.3 测试与负向、12.4 验证与门禁、12.5 边界与残余风险、12.6 文件清单）。
- 本任务未新增/重命名任何宏（bitset 贡献 0 个宏）；未改 `docs/test-contract/cxx14.md`；未新建 `cxx14.md` 内 bitset 行。

## 7. 验证与证据（真实执行）

环境：Ubuntu 26.04.1 LTS x86_64；g++ 15.2.0；clang++ 22.1.2；分支 `ver118/integration` @ `069fe61a`；独立目录 `/tmp/w118b-3/`；gtest 对象 `gtest/{gtest-all.o,gtest_main.o}`（x64）与 `gtest32/{gtest-all.o,gtest_main.o}`（`-m32`，自建）。

| 项 | 命令 | 结果 |
|---|---|---|
| 新 TU 严格档（四档） | `g++/clang++ [-m32] -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Ithird_party/googletest/include tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp /tmp/w118b-3/gtest{32}/gtest-all.o gtest_main.o -o ... && ...` | 四档 compile rc=0、0 告警；各 `[  PASSED  ] 5 tests.`（exit 0） |
| 7 个 cxx14 bitset TU 严格档 | 对 `tests/cxx14/bitset/*.cpp` 逐个按上行（`-Iinclude -Itests -I…/gtest/include`，两编译器） | g++ **28/28 PASS**；clang++ **28/28 PASS**（7 TU 全部 compile rc=0、run rc=0） |
| 负向（两编译器） | `python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++`；`--cxx clang++` | 均 **8 项，FAIL 0 项**（含新 3 条与既有 5 条） |
| 探针 | `/tmp/w118b-3/bsprobe/probe_align.cpp` 四档；`n2/n3/t1/t2/t3.cpp` 与 `carries_probe.cpp` 两编译器 `-fsyntax-only`/严格档 | 输出见 §2.1 E3/E4；诊断按预期（见 E4 表） |
| 独立 CMake/Ninja 构建 | `cmake -S . -B /tmp/w118b-3/build-bitset -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON`；`ninja -C /tmp/w118b-3/build-bitset -j4 <18 个 bitset 目标>`；`ctest --test-dir /tmp/w118b-3/build-bitset -R bitset --output-on-failure` | configure rc=0（C++14 标准模式 106 个 TU）；build rc=0（42 步，0 warning）；`100% tests passed, 0 tests failed out of 18`（`cxx14_std14` 7 个；0.23s） |
| 纯度 | `python3 tools/test_purity.py --repo . --module bitset --gate`；`python3 tools/test_purity.py --repo . --gate` | 模块与全量均 **16 项 FAIL 0**（R1–R16 全 0；12:16 首次因负向 `std::max_align_t` 触发 R10，改为 `cxx14::max_align_t` 后复跑全绿） |
| 契约引用 | `python3 tools/check_contract_refs.py --repo . --module bitset`；`--repo .` | bitset **5 项 FAIL 0**（接口行 56、B 边界 3、标记 178 / 15 文件）；全仓 **23 项 FAIL 0**（12:14 全仓曾因本任务未落 B 行报 3 个幽灵标记，落 §1.2 后消除） |
| 其它门禁 | `check_test_includes.py --repo .`、`check_license_headers.py --repo .`、`layer_guard.py --repo .`、`platform_guard.py --repo .`、`git diff --check` | includes PASS（1342 条 cxx14 include，0 细粒度/detail include）；license total=1050 derived=68 self=982 bad=0；layer PASS（161 头/647 include 边/0 违规）；**platform FAIL 1 项，属 `error/exception.hpp`（非 bitset，§8）**；`git diff --check` rc=0 |
| 变更范围核对 | `git status --porcelain -- include/cxx14/bitset tests/cxx14/bitset tests/negative/bitset tests/unit/bitset docs/test-contract/bitset.md docs/验证/1.1.8/bitset.md`；`git diff --stat -- include/cxx14/bitset` | 本任务：`M docs/test-contract/bitset.md`、`?? tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp`、`?? tests/negative/bitset/neg_bitset_align_not_weaker_than_word.cpp`、`?? tests/negative/bitset/neg_bitset_not_overaligned.cpp`、`?? tests/negative/bitset/neg_bitset_reference_align_not_weaker_than_pointer.cpp`、`?? docs/验证/1.1.8/bitset.md`；库 `git diff -- include/cxx14/bitset` 为空 |

> **未执行声明**：① MSVC x64/x86 已实机复验（见文末「MSVC 复验修订」）；GCC 6.4 仅 `third_party/gcc-6.4/` 源码逐行对照、未实机；ARM 未运行；② 未执行三机/全量 ctest 与全量构建（仅独立构建 `/tmp/w118b-3/build-bitset` 的 bitset 18 个目标 + 负向/purity/契约/其它门禁；全量验收留 lead 集成冻结后复跑）；③ `-m32` 仅跑新 TU（5/5，两编译器）与对齐探针，未跑完整 `-m32` ctest 或既有 6 个 cxx14 TU 的 `-m32` 复跑；④ 未对新 TU 做覆盖率门禁（`coverage_report.py`；本轮无库实现改动，未新增覆盖口径）；⑤ 未运行全量负向套件（仅 `--module bitset` 8 项两编译器）；⑥ 未在 C++98 模式下编译新 TU（其为 `tests/cxx14/` C++14 标准模式测试；负向 3 条均 `NEG-STD: c++14`）；⑦ `platform_guard.py` 的 FAIL 为 `error/exception.hpp` 既有/并行改动，非本任务写域，未修复；⑧ 未做 over-aligned 堆分配承诺测试（C++14 无 aligned-new，按 B1 不承诺）。

## 8. 跨模块、风险与交接

1. **写域遵守**：仅修改 `docs/test-contract/bitset.md`，新增 `tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp`、`tests/negative/bitset/neg_bitset_*.cpp`（3 个）与 `docs/验证/1.1.8/bitset.md`；未改 `include/cxx14/bitset/**`、其它模块头、共享平台头、根文档、`tools/`、`tests/CMakeLists.txt`；未 commit/切分支/restore/stash/clean/push/ssh。
2. **跨模块风险（交 lead/owner）**：`platform_guard.py --repo .` 报 `R5+` FAIL：`include/cxx14/error/exception.hpp:419` 与 `:548` 的 `#if CXX14_COMPILER_CLANG`（业务头直接按编译器身份分支，应迁到 `detail/platform/` 或登记例外表）。非 bitset 模块，本任务未改；请 lead 转 error 模块 owner 或统一收口（该文件在 12:16 门禁已存在该 DIFF，属并行 worker 改动面）。
3. **测试注册**：`tests/cxx14/bitset/` 由 `tests/CMakeLists.txt` GLOB 自动发现，新 TU 在独立构建自动注册为 `cxx14_test_cxx14_bitset_bitset_cxx14_align_attr_tls_test`（ctest 18/18 实测）；`tests/negative/bitset/` 既有目录，`run_negative_tests.py --module bitset` 自动纳入新 3 条（8/8 实测）。
4. **并行 worker 计数**：当前工作树含多个 1.1.8 新 TU（写域外，未触碰）；bitset 自身 7 TU/28 TEST、负向 8 条为确定值；全仓 `check_contract_refs` 在 12:14 快照 23/23 PASS、12:16 仍为 23/23（含并行 worker 的 atomic/typeindex/cstddef 等契约落地），集成冻结后由 lead 复跑。
5. **残余风险**：① `max_align_t` 对齐为 ABI 约定（x64 16、i386 4–16 视编译器/宿主头；本机 g++/clang i386 下 `bitset<64>` 对齐 4 ≤ max_align_t）；over-aligned 堆不承诺（B1）；② `reference` 取址/类型为既有实现定义（§7 #6），本任务只锁 GCC 6.4 成员布局；③ 用户 `[[carries_dependency]]` 的 g++ 告警/诊断属编译器差异，不写断言；④ `-m32` 未跑既有 6 个 cxx14 TU 与完整 ctest；⑤ 宿主 std 布局不构成基准；MSVC `std::bitset` 与 GCC 6.4 的 `unsigned long` 布局不同属 STL 实现差异。
6. **交接 lead**：task-188 完成后按 lead 指示用 `team_task_list(status=pending, ready=true)` 领取下一个 ready 且 unowned 的 1.1.8 模块任务（若 owner 仍为旧 `w118-*` 等 lead reassign；不 claim 他人任务）。

## 9. 结论

- **P0 = 0，P1 = 0，P2 = 2**；`include/cxx14/bitset/**` 库实现 **0 改动**。
- **B 类**：新增 §1.2 边界 B1（对齐与布局）、B2（标准属性零消费点）、B3（TLS 载体）；接口 B 行 5 条与 C/D 类不变。
- **测试**：新增 `tests/cxx14/bitset/bitset_cxx14_align_attr_tls_test.cpp`（5 TEST / 40 `static_assert` / 140 `EXPECT_*`）与 3 条 C++14 负向；`tests/cxx14/bitset/` 7 TU/28 TEST；`tests/negative/bitset/` 8 条。
- **验证摘要**（真实执行，g++ 15.2.0 / clang++ 22.1.2）：新 TU 四档各 5/5 PASS；7 个 cxx14 TU 严格档两编译器各 28/28 PASS；负向两编译器各 8/8 PASS；独立 Ninja `ctest -R bitset` 18/18 PASS；purity 全量与模块 16/16 PASS；`check_contract_refs --repo .` 23/23 PASS；includes/license/layer PASS；platform 唯一 FAIL 属 `error/exception.hpp`（非 bitset，已上报）；`git diff --check` rc=0。
- **契约增量**：已在 `docs/test-contract/bitset.md` 落地（§0 计数/状态、§1.2 B1–B3、§3 #6–#8、§7 #11、§8、§12；56 接口行 + 3 B 边界行；标记 178/15 文件），清单见 §6.2；`docs/test-contract/cxx14.md` 未改。
- **未执行项**见 §7 声明；跨模块风险与交接见 §8。


## MSVC 复验修订（1.1.8 集成收尾）

- **触发**：MSVC x64 首轮全量 ctest 中 `LayoutAndAlignmentMatchGcc64Baseline` 失败——本库 `bitset<65>` 对齐 4/大小 12，而 MSVC `std::bitset<65>` 对齐 8/大小 16。根因是测试把宿主 `std::bitset` 布局当作「同 ABI 旁证」，但 MSVC STL 的字宽/对齐策略不同于 GCC 6.4（`unsigned long` 在 LLP64 为 4 字节）。
- **修订**：删除该测试中的宿主 `std::bitset` 布局/大小对拍断言（测试文件 257–268 行改为口径注释）；保留并复核 GCC 6.4 公式：`alignof(bitset<N>) == alignof(unsigned long)`、`sizeof == bitset_words(N)*sizeof(unsigned long)`、`bitset<0>` 为 1/1、`reference`/`hash` 布局。无库实现改动。
- **结果**：MSVC x64 / x86 严格档全量 ctest 均 **447/447 PASS**；新 TU 5/5 PASS；本报告 §2.2/§7 的 GCC 6.4 结论不变。
- **证据**：`/tmp/msvc118-x64-ctest.log`（首轮失败与修订后复跑）；三机报告 `docs/验证/1.1.8-three-machine.md`。


## macOS Homebrew GCC 14 TLS 槽位复用复验修订（1.1.8 最终源码 `7efd3b55`）

- **触发**：Homebrew GCC 14 增量复跑中 `BitsetCxx14AlignAttrTls.ThreadLocalBitsetInstancesArePerThreadAndIsolated` 失败：`worker_a_addr == worker_b_addr`（`105553181933736`）。两工作线程顺序结束，OS 复用已结束线程的 TLS/栈槽位；标准不要求非重叠线程的 TLS 地址互异，这是测试调度假设。
- **修订**：测试加入 `<atomic>` 就绪计数屏障，两个工作线程同时存活后再快照地址并比较；每线程初始零值、独立初值/计数、主线程不串扰的全部断言保留；库实现不变。
- **结果**：Homebrew GCC 14 **447/447 PASS**（6.25 s），AppleClang 17 **447/447 PASS**（4.53 s）；macOS 两编译器上该用例连续 30 次运行均 PASS（无槽位复用误报）。见 `docs/验证/1.1.8-three-machine.md` §3.1 #12。
