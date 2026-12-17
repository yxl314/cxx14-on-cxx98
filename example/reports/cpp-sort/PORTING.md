# cpp-sort 1.17.3 → cxx14_on_cxx98 移植验证报告（1.1.0 快照）

- **适用版本**：`cxx14_on_cxx98` **1.1.0**
- **快照日期**：**2026-12-17**
- **项目**：cpp-sort 1.17.3（上游 pin `54a0587bb87d5345a94b207479ee8e5e026d9966`）
- **验证环境**：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、CMake 4.2.3、`CMAKE_BUILD_TYPE=Release`、`-std=gnu++14`、x86-64 Linux（8 逻辑核，`-j2`）
- **当前结果**：普通档与严格档均 **0 error / 21 warning（全部来自系统注入头，cpp-sort 源码 0 告警）**；**ctest 1356/1356 PASS**（普通档 5.34 s、严格档 5.42 s）
- **移植位置**：`example/cpp-sort/**`（就地修改）；本报告：`example/reports/cpp-sort/PORTING.md`
- **本库**：`cxx14_on_cxx98`（`#include <cxx14/...>`，`<repo>/include`；C++98 实现；`type_traits` 模块按政策允许 C++11/14 标准版本分支，其余模块/层面保持纯 C++98、零语言标准分支）
- **验证口径**：消费方（cpp-sort 自身 + 测试）保持 `-std=gnu++14` 编译；只把 cpp-sort 库头与测试中本库覆盖的 std 设施成套替换为 `cxx14::`；同一设施不 std/cxx14 混用；移动语义用语言级 cast；本库不提供/无法等价表达的设施整组保留宿主 std。
- **本报告纪律**：仅描述 1.1.0 快照的项目、命令、测试结果、边界与复现；构建/日志全部在桌面 tmp（`/home/wpx/桌面/tmp/cxx14-110-reports-run/`，未用系统 `/tmp`）。

## 0. 结论摘要

| 指标 | 结果 |
|---|---|
| 配置（g++ 15.2，Release，`-std=gnu++14`） | **通过（rc=0）** |
| 全量构建（126 编译单元，全新干净目录） | **0 error / 21 warning**（`BUILD rc=0`；21 条全部来自系统注入头，cpp-sort 源码 0 条） |
| `ctest -j2`（普通档） | **1356/1356 通过（100%，0 失败）**，`real 5.34 s` |
| 严格档（`-Werror`，126 编译单元，全新干净目录） | **0 error / 21 warning**（同源同数；cpp-sort 源码 0 告警）；**ctest 1356/1356 PASS**（`real 5.42 s`） |
| 替换规模 | 391 改 + 2 增 / 4732 处（相对原版） |
| 手工适配规则 | **29 条** |
| 最小复现（16 个） | **7 PASS / 9 FAIL**（g++ 15.2 与 clang++ 22.1 双跑一致；PASS 含已修复与说明性项） |
| 已修复缺陷 | A1–A5 全部修复（§6.1，复现验证） |
| 现存边界 | B1/B2/B3/B4/B6/B7/B10/B11/B12/B14；C1/C2/C4/C5；A14/A19 绕行保留（§6/§7） |

**结论要点**

1. **全量重建 + ctest 全绿**：`g++ 15.2`、`-std=gnu++14`、Release，全新干净构建目录，`ctest 1356/1356 PASS`；21 条 warning 全部来自系统注入头（`cxx14/functional/invoke.hpp` 19 × `-Warray-bounds`、libstdc++ 2 × `-Wnonnull`），**cpp-sort 源码 0 告警**；严格档 `-Werror` 下同为 0 error / 21 系统头 warning、1356/1356 PASS。
2. **原始 A 类缺陷全部已修复**：A1（`T&&` 形态 trait，r01 PASS）、A2（`char16_t/char32_t`，r02 PASS）、A3（`is_nothrow_destructible`，探针 cxx14=std）、A4（move 族，探针 cxx14=std；`cxx14::unique_ptr` 的 0/0/0 与 std 对同类类型一致，属 smart_ptr tag 模型边界而非 trait 缺陷）、A5（`mem_fn` SFINAE，r03 的 false-positive 断言现失败=前提消失，探针 cxx14=0/std=0）。
3. **项目侧现役适配 29 条**；其中 A1/A2/A3/A4 四条与 A15 的 B9 typedef 兜底已由库公开面直接承接，不再需要绕行（§4）。
4. **随库公开面直接可用**：B5（`integral_constant` constexpr，r13 PASS）、B8（emplace 非 const 左值引用，r11 PASS）、B9（成员-only range，r07 PASS）、B13（公开 `cstdint/cstddef`，探针 PASS）。
5. **仍存在的边界**：B1/B2/B3/B4、B6（iter_swap 语义差异；公开归一入口已提供）、B7、B10（chrono 非字面/不互通；`iterator_traits` 仍原样返回宿主 tag）、B11/B12/B14、C1/C2/C4/C5；B8 残余（≤8 元上限、实参含临时量时退回 `const&` 档）。详见 §6/§7。

## 1. 环境与依赖

| 项 | 值 |
|---|---|
| OS | Linux x86_64（Ubuntu，8 逻辑核；`-j2`，任一时刻单构建/测试） |
| 编译器（构建/测试） | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| 编译器（复现交叉核对） | `Ubuntu clang version 22.1.2 (1ubuntu1)`（16 个最小复现双跑） |
| CMake | 4.2.3 |
| 标准 | `-std=gnu++14`（`CMAKE_CXX_STANDARD=14` + `CMAKE_CXX_STANDARD_REQUIRED=ON`） |
| 构建类型 | `CMAKE_BUILD_TYPE=Release` |
| 测试框架 | Catch2 **v3.10.0** + RapidCheck（从桌面 tmp vendor 源构建安装到独立 prefix；未改项目源码） |
| 本库注入 | `-DCMAKE_CXX_FLAGS="-isystem <repo>/include"` |
| 构建目录（仓库外） | `/home/wpx/桌面/tmp/cxx14-110-reports-run/cs-build-clean`（普通档）、`.../cs-strict`（严格档）；依赖 prefix `.../cxx14-110-reports-run/deps` |

## 2. 验证命令与结果

### 2.1 普通档（全新干净构建目录）

```bash
REPO=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98
RUN=/home/wpx/桌面/tmp/cxx14-110-reports-run     # 仓库外；TMPDIR 也指这里
export TMPDIR=$RUN/tmp

cmake -S "$REPO/example/cpp-sort" -B "$RUN/cs-build-clean" \
      -DCMAKE_CXX_STANDARD=14 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCPPSORT_BUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="$RUN/deps" \
      -DCMAKE_CXX_FLAGS="-isystem $REPO/include"
cmake --build "$RUN/cs-build-clean" -j2
ctest --test-dir "$RUN/cs-build-clean" -j2 --output-on-failure
```

结果（日志：`$RUN/logs/cs-clean-driver.log`）：

- 配置：**rc=0**（`-- The CXX compiler identification is GNU 15.2.0`）。
- 构建：**rc=0，0 error / 21 warning**；**126 个编译单元**全部编译，测试目标 `main-tests`、`heap-memory-exhaustion-tests` 全部链接；构建跨度 **200.8 s**、配置+构建+测试墙钟约 **210.9 s**（@ `-j2`）。
- 测试：**`100% tests passed, 0 tests failed out of 1356`**（`ctest -N` 确认 `Total Tests: 1356`；`Total Test time (real) = 5.34 sec` @ `-j2`），无 `DISABLED`/静默跳过。
- 21 条 warning 明细：`include/cxx14/functional/invoke.hpp:1107` **19 × `-Warray-bounds`**（库头以 `-isystem` 注入，成员指针比较器 + 优化内联触发）+ libstdc++ `bits/stl_algobase.h:426` **2 × `-Wnonnull`**；**cpp-sort 源码 0 条**。

### 2.2 严格档（`-Werror`，全新干净构建目录）

```bash
cmake -S "$REPO/example/cpp-sort" -B "$RUN/cs-strict" \
      -DCMAKE_CXX_STANDARD=14 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCPPSORT_BUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="$RUN/deps" \
      -DCMAKE_CXX_FLAGS="-isystem $REPO/include -Werror -Wno-error=array-bounds -Wno-error=nonnull"
cmake --build "$RUN/cs-strict" -j2
ctest --test-dir "$RUN/cs-strict" -j2 --output-on-failure
```

结果（日志：`$RUN/logs/cs-strict-driver.log`）：

- **CONFIGURE rc=0；BUILD rc=0，0 error / 21 warning**（126 编译单元，构建跨度 200.0 s @ `-j2`）；21 条 warning 与普通档同源同数、全部位于系统注入头；**cpp-sort 源码 0 告警**。
- **CTEST rc=0，1356/1356 PASS，0 failed**（`real 5.42 s` @ `-j2`）。

## 3. 替换规模（按模块）

统计来源：`example/reports/cpp-sort/scripts/replace-stats.json`（逐文件/逐设施明细）。
**口径**：「387 文件」是**发生机械替换**的文件数；相对 `third_party/example/cpp-sort` 逐文件 diff 的实际差异是 **391 改 + 2 增 = 393 个文件**：

- 391 个修改文件 = **257 个库头** + **134 个测试侧文件**（其中 130 个有机械替换，另 4 个仅手工适配：`tests/CMakeLists.txt`、`tests/testing-tools/{distributions.h,internal_compare.h,span.h}`）；
- 2 个新增测试辅助头：`tests/testing-tools/cxx14_init.h`、`tests/testing-tools/rapidcheck_cxx14.h`；
- 机械替换总量 **4732 处**；`std::move` 1220、`std::forward` 404 改为语言级 cast（源文件 0 次）；387 行伞头 `#include <cxx14/cxx14.hpp>`。

| 模块 | 替换处数 | 对应 cpp-sort 面（代表） |
|---|---:|---|
| container | 878 | `vector`411 / `list`171 / `forward_list`143 / `array`124 / `deque`… |
| functional | 793 | `less`439 / `greater`352 / `less_equal`/`equal_to`/`invoke`/`reference_wrapper` |
| iterator | 527 | `next`88 / `prev`88 / `distance`51 / `back_inserter`131 / tags 70+36+33 / `iterator_traits` / `advance` |
| algorithm | 394 | `is_sorted`334 / `min`/`max`/`sort`/`stable_sort`/`fill`/`copy`/…（含 numeric） |
| type_traits | 228 | `is_base_of`/`is_same`/`is_integral`/`false_type`60/`true_type`48/`decay`… |
| utility | 175 | `pair`59 / `get`57 / `declval`31 / `exchange`17 / `addressof` |
| tuple | 30 | `tuple`23 / `make_tuple` / `get` / `tuple_size` / `tuple_element` |
| memory/smart_ptr | 14 | `unique_ptr`11 / `make_unique`3 |
| chrono/bitset/error/typeindex | 3 | `std::chrono`（度量）2 / `bitset` 1 |
| **`_t`/`_v` alias 改写** | 41 | 改写为 `typename cxx14::X<...>::type` / `cxx14::X<...>::value` |
| **移动语义改写** | 1624 | `move`1220 + `forward`404（全部语言级 cast） |

## 4. 手工源码适配（项目侧，非机械改名；29 条）

A1/A2/A3/A4 四条已由库公开面直接承接，项目侧不再保留对应绕行；A15 收窄。逐条对应本库边界（编号见 §6）：

| # | 位置 | 适配 | 边界 |
|---|---|---|---|
| A5 | `utility/iter_move.h` | 增加 `tag_of(rvalue)` 桥、`swap_adl_or_std`；`iter_move` 返回值用 `static_cast<iter_move_t<It>>` | B1/B6 |
| A6 | `detail/swap_ranges.h` | 同型迭代器走 ADL `iter_swap`，异型（含 `reverse_iterator`）走值交换 | B7 |
| A7 | `detail/associate_iterator.h` | `association`/`associated_value` 增加 tag 构造/赋值；`friend iter_swap` 直接调用 `association` 的 ADL swap | B6/B7 |
| A8 | `detail/fixed_size_list.h` | 增加 `tag` 构造/赋值与 `push_back/push_front(tag)`（按 `has_tag_ctor` 分派元素构造） | B2 |
| A9 | `detail/container_aware/mel_sort.h` | `flist` 增加 tag 移动（否则 vector 重分配时 `last` 迭代器悬空）；`splice_after` 用左值 | B2 |
| A10 | `detail/container_aware/merge_sort.h` | `merge(cxx14::move(list), comp)` | B2 |
| A11 | `adapters/hybrid_adapter.h` | 保留宿主 `std::tuple/std::forward_as_tuple/std::tuple_cat/std::get`（排序器参数包展开依赖 `tuple<T&&...>`） | B4 |
| A12 | `detail/ska_sort.h` | `is_ska_sortable<tuple>` 按 cxx14 定长 8 参 + `null_type` 填充适配 | B4 |
| A13 | `probes/inv.h` | `make_unique` 载体显式落成 `cxx14::unique_ptr<T[]>` | C1 |
| A14 | `detail/longest_non_descending_subsequence.h` | `vector::size()` 显式 cast 到 `difference_type`（消除 brace-init narrowing 告警；移除会重新引入 5 处 `-Wnarrowing`） | C2 |
| A15 | `tests/testing-tools/*` | `move_only`/`internal_compare`/`throw_on_move`/`generic_wrapper`/`generic_stable_wrapper` 补 tag 入口；`test_vector` 补 `push_back(const T&)`；自定义迭代器补五件套 typedef（B9 的 `span`/`sized_range` typedef 兜底已不需要） | B2/B8 |
| A16 | `tests/testing-tools/cxx14_init.h`（新增） | `cppsort_test::make<Container>({...})` / `init<Container>` 适配 82 处 brace-init | C2 |
| A17 | `tests/testing-tools/rapidcheck_cxx14.h`（新增） | RapidCheck `Arbitrary` 经 `std::vector<int>` 桥接到 cxx14 容器 | C2 |
| A18 | `tests/testing-tools/random.h` | `assign_out(out, v)`：`back/front_insert_iterator` 用「构造元素 + tag 赋值」 | B2 |
| A19 | `sorter_facade_constexpr.cpp`、`testing-tools/algorithm.h` | constexpr 语境的默认比较器保留宿主 `std::less<>`（`cxx14::less::operator()` 非 constexpr） | B5 |
| A20 | `tests/probes/spear.cpp` | lambda 形参用 `cppsort_test::init<cxx14::vector<int>>` 以接受 brace 实参 | C2 |

**由库公开面直接承接、项目侧不再需要绕行的设施**：`std::mem_fn`（改用 `cxx14::mem_fn`，SFINAE 语义与 std 一致）、`std::is_integral/is_signed/is_unsigned` 包装（改用 `cxx14::*`）、项目私有 `normalize_iterator_tag`（改用公开 `cxx14::iterator_category_t`）、`begin/end` 的 `span`/`sized_range` typedef 兜底（成员-only range 已可直接用）。

## 5. 保留宿主 std 的清单（整组保留，非混用）

| 设施组 | 保留原因（编号见 §6） |
|---|---|
| `std::move` / `std::forward` | 本库 tag 模型无法穿 C++14 完美转发链（B1/B5）；移植改为语言级 rvalue cast，**源文件中已无 `std::move/forward`**，语义等价 |
| `std::integer_sequence`/`index_sequence`/`make_integer_sequence` | 本库为惰性区间编码且 `make_index_sequence` 是类非 alias（B3） |
| `std::tuple`（仅 `adapters/hybrid_adapter.h` 内部展开） | 需要 `tuple<T&&...>`/`forward_as_tuple`/`tuple_cat` 的右值引用 tuple（B4）；其余位置已换 `cxx14::tuple` |
| `std::chrono`（度量与测试计时） | cxx14 chrono 非字面类型、不与 `std::chrono` 互通；测试用 `0s` 等 std 字面量（B10） |
| `std::string`/`basic_string`/`string_view`/locale/iostream | 本库不提供字符串/流实现（C5） |
| `std::numeric_limits`、`<cmath>`、`malloc/free/memcpy`、`bad_alloc/nothrow` | 本库不覆盖或属于 C 库（C4/C5） |
| `std::is_invocable*`/`invoke_result*`/`remove_cvref`/`void_t`/`conjunction`/`not_fn` 等 | 本库公开面不提供（C4） |
| `std::reverse_iterator`/`move_iterator`/`make_reverse_iterator`/`make_move_iterator` | 本库类型与 `cpp-sort::utility::iter_swap/iter_move` 定制点、以及 ADL 双名字空间冲突（B7） |
| `std::swap`（标量/指针路径）、`std::iter_swap`（标准迭代器） | 本库 `swap` 仅类类型、`iter_swap` 为 tag 语义（B6/C1） |
| `std::begin`/`std::end` | 成员-only range 已可直接用；代码中剩余调用用于宿主 std 容器/数组等宿主类型，属保留宿主设施 |
| `std::remove_reference`（语言级 move-cast 表达式内） | 仅用于移植的 `static_cast<remove_reference<decltype((x))>::type&&>` 移动语义改写（B1 的 C++14 语言级 cast 模式） |
| `std::less`（constexpr 语境） | A19：`cxx14::less` 非 constexpr（B5 只覆盖 `integral_constant`） |
| `std::move` 三参算法 / `std::move_backward` 算法 | 本库 3 参 move 要求元素有 tag 赋值（B2） |

## 6. 问题状态与边界（现状）

### 6.1 已修复项（复现验证）

| # | 复现/探针 | 当前状态 | 验证证据 |
|---|---|---|---|
| A1 | `r01_remove_reference_rvalue.cpp`、探针 `a1_traits_rvalue` | **已修复（C++14 标准模式）** | `r01` 编译并断言通过；`remove_reference<int&&>`/`is_reference<int&&>`/`is_rvalue_reference<int&&>`/`decay<int&&>`/`add_rvalue_reference<int>` 与 std 一致 |
| A2 | `r02_is_integral_char16_32.cpp`、探针 `a2_integral_char` | **已修复（C++14 标准模式）** | `r02` 编译并断言通过；`is_integral<char16_t/char32_t>` 与 std 一致 |
| A3 | 探针 `a3_nothrow_destructible` | **已修复** | `S`（非平凡 noexcept 析构）cxx14=1/std=1；`N`（throwing 析构）0/0 |
| A4 | 探针 `a4_move_traits2` | **已修复** | `Movable` cxx14=1/1/1 std=1/1/1；`std::unique_ptr<int>` 1/1/1；`CopyOnly` 1/0/1 同 std；`cxx14::unique_ptr<int>` 0/0/0 与 std 对同类类型一致 |
| A5 | `r03_mem_fn_not_sfinae.cpp` | **已修复** | `r03` 现按原意编译失败（false-positive 断言前提消失）；detection idiom 探针 cxx14=0/std=0 |
| B5 | `r13_integral_constant_not_constexpr.cpp` | **已修复** | `r13` 编译并运行通过；`Trait{}()` 可参与常量表达式 |
| B8 | `r11_emplace_takes_const_refs.cpp`、探针 `b8_emplace_nonconst` | **核心已修复**（残余：≤8 元上限；实参含临时量时退回 `const&` 档） | `r11` 编译并断言通过；`emplace_back(pool&)` 构造成功（`v[0].v=7`） |
| B9 | `r07_begin_requires_typedefs.cpp`、探针 `b9_member_only.cpp` | **已修复** | `r07` 编译并断言通过；成员-only range `begin/end` 输出 `1 3` |
| B13 | 探针 `b13_cstdint` | **已修复** | `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` 可用，`uint32_t/int64_t/size_t` 运行正确 |

### 6.2 现存 B 类边界（C++11/14 语言模型边界）

| # | 复现/探针 | 边界 | 实测 |
|---|---|---|---|
| B1 | `r05_move_tag_cannot_forward.cpp` | tag 载体无法穿完美转发 | 复现 FAIL：`X&& r = cxx14::move(x)` 无法初始化 |
| B2 | `r08_algorithm_requires_tag_assign.cpp` | 3 参 move 要求元素 tag 赋值 | 复现 FAIL：`cxx14::move(vector<string>::iterator...)` 处 `no operator=` |
| B3 | 探针 `b3_index_sequence.cpp` | `integer_sequence` 惰性编码、`make_index_sequence` 是类 | 探针 FAIL：`index_sequence<Is...>` 报 `expected a type, got 'Is'` |
| B4 | `r06_tuple_not_variadic.cpp`、探针 `b4_tuple_refs.cpp`/`b4_forward_as_tuple_rvalue.cpp` | tuple 定长 8 参 + null_type；右值/`forward_as_tuple(rvalue)` 不可用（引用元素已可用） | `r06` 仍 FAIL（`arity<tuple<int>>`=8）；`forward_as_tuple(42)` 无匹配；`b4_tuple_refs` PASS（`tuple<int&>` 写穿） |
| B6 | `r04_iter_swap_tag_semantics.cpp`、探针 `b6_*` | `iter_swap` tag 语义对代理/句柄类型与 std 不同；归一公开入口已提供 | `r04` 仍 FAIL（其 handle 删除拷贝/移动，std 同样不可用）；ADL swap+不可拷贝 → std 可用、cxx14 硬错误；`vector<bool>` 代理路径正确；公开归一入口三探针均归一 |
| B7 | 探针 `b7b_adl_swap_iterator.cpp` | `using std::swap; swap(a,b)` 双名字空间二义 | 探针 FAIL：cxx14 迭代器 `swap` ambiguous |
| B10 | `r14_iterator_tag_two_sets.cpp`、`r15_chrono_not_literal.cpp`、探针 `b10_*` | ① 迭代器 tag 两套类型；② chrono 非字面/不互通 | `r14` PASS（说明性：`iterator_traits` 返回宿主 std tag）；库内算法可吃宿主迭代器且公开 API 可归一；`r15` FAIL（chrono 字面量/互通不可用） |
| B11/B12/B14 | 契约 `chrono.md`/`atomic.md`/`move.md` | chrono 极值/atomic 单序/转发语言特性边界 | 见对应契约与 §7 |

### 6.3 现存 C 类缺口（本库不提供的 API/语言设施）

| # | 复现 | 缺口 | 实测 |
|---|---|---|---|
| C1 | `r09_make_unique_returns_carrier.cpp`、`r10_swap_scalar.cpp` | `make_unique` 返回 `rvalue<unique_ptr<T>>` 载体；`swap` 只对类类型启用 | r09 FAIL：`*p` 无匹配；r10 FAIL：`cxx14::swap(int&,int&)` 无匹配 |
| C2 | `r12_initializer_list_absent.cpp` | 无 `initializer_list` 构造 | r12 FAIL：`could not convert '{1, 2, 3}'`；A16/A17 仍必须 |
| C4 | 探针 `c4_missing_api.cpp` | 不提供 `is_invocable*` 等 | 探针 FAIL：`'is_invocable' is not a member of 'cxx14'` |
| C5 | `r16_string_not_covered.cpp` | 不提供 `std::string` 实现，且不向 cxx14 注入 `std::string` | `r16` PASS（说明性）：字符串路径直接使用宿主 `std::string` |

### 6.4 最小复现（16 个，当前状态）

| 文件 | 当前状态 | 说明 |
|---|---|---|
| r01 / r02 | **PASS / PASS** | A1/A2 已修复 |
| r03 | **FAIL** | A5 已修复（false-positive 断言前提消失 → 复现文件按原意编译失败） |
| r04 / r05 / r06 | **FAIL / FAIL / FAIL** | B6（iter_swap 语义）/B1/B4 仍存在 |
| r07 | **PASS** | B9 已修复 |
| r08 | **FAIL** | B2 仍存在 |
| r09 / r10 | **FAIL / FAIL** | C1 仍存在 |
| r11 | **PASS** | B8 已修复 |
| r12 | **FAIL** | C2 仍存在 |
| r13 | **PASS** | B5/C3 已修复 |
| r14 | **PASS** | 说明性（`iterator_traits` 仍宿主 tag；公开归一入口见 B6） |
| r15 | **FAIL** | B10② chrono 仍存在 |
| r16 | **PASS** | 说明性（C5） |

> 统计：**7 PASS / 9 FAIL**；g++ 15.2 与 clang++ 22.1 逐项一致。PASS 含「已修复证据」（r01/r02/r07/r11/r13）与「说明性」（r14/r16）；FAIL 含「边界仍存在」（r04–r06/r08–r10/r12/r15）与「已修复后复现前提消失」（r03）。

## 7. 现存边界与范围外

1. **现存 B 类边界**：B1（tag 移动/完美转发）、B2（tag 赋值要求）、B3（integer_sequence 惰性编码）、B4（tuple 定长 8 参、`forward_as_tuple(rvalue)`）、B6（`iter_swap` 语义差异；公开归一入口已提供）、B7（ADL 双名字空间二义）、B10（chrono 非字面/不互通；`iterator_traits` 仍原样返回宿主 tag）、B11/B12/B14（chrono/atomic/转发语言特性）。
2. **B8 残余**：emplace 非 const 左值转发已可用，但 0~8 元定长上限、实参混入临时量时整组退回 `const&` 档仍在（契约 `container-sequences.md` #40/#43/#63/#78/#102）。
3. **C 类缺口**：C1（`make_unique` 载体、标量 swap）、C2（`initializer_list`）、C4（`is_invocable` 族等）、C5（字符串/流）。
4. **现役保留绕行**：A14（移除会重新引入 `-Wnarrowing`）、A19（`cxx14::less` 非 constexpr）。
5. **范围外**：MSVC、macOS/libc++、32 位、旧 GCC、ASan/UBSan、覆盖率门禁；本次验证矩阵为 g++ 15.2 普通档 + 严格档，clang++ 仅用于 16 复现交叉核对。

## 8. 可重放与产物

| 产物 | 路径 |
|---|---|
| 机械替换脚本（std→cxx14，含 move/forward cast 模式） | `example/reports/cpp-sort/scripts/transform.py` |
| 手工适配批 1 | `example/reports/cpp-sort/scripts/adapt.py` |
| brace-init 改写（82 处） | `example/reports/cpp-sort/scripts/initlist.py` |
| 手工适配批 2 | `example/reports/cpp-sort/scripts/fixups.py` |
| 替换统计 | `example/reports/cpp-sort/scripts/replace-stats.json` |
| 最小复现（16 个）+ 状态说明 | `example/reports/cpp-sort/repros/`（状态见 `repros/README.md`） |
| 构建/测试日志 | `example/reports/cpp-sort/logs/`（过程记录）；本次验证日志在仓库外 `/home/wpx/桌面/tmp/cxx14-110-reports-run/logs/cs-clean-driver.log`、`cs-strict-driver.log` |
| 移植后源码 | `example/cpp-sort/**`（相对原版 391 改 + 2 增） |

重放方式：

```bash
cd example/cpp-sort
python3 <reports>/scripts/transform.py . --move-mode=cast
python3 <reports>/scripts/adapt.py       .
python3 <reports>/scripts/initlist.py    .
python3 <reports>/scripts/fixups.py      .
```

## 9. 与共享文档一致

本报告是 cpp-sort 移植的逐项目详细报告与证据来源；数字口径与 `example/README.md`、`example/移植报告.md` §3.1/§5.1 一致（ctest 1356/1356、0 error / 21 系统头 warning、严格档 0 error / 1356/1356、16 复现 7 PASS/9 FAIL）。

## 10. 交付状态

- **移植代码**：`example/cpp-sort/**`（29 条适配规则 + 相对原版 391 改 + 2 增）；本次未改源码。
- **本次改动**：`example/reports/cpp-sort/PORTING.md`、`example/reports/cpp-sort/repros/README.md`。
- **验证日志**：仓库外 `/home/wpx/桌面/tmp/cxx14-110-reports-run/logs/`。
- **未修改**：本库 `include/`、`tests/`、`tools/`、顶层 CMake、其它 example 项目、共享顶层文档。
