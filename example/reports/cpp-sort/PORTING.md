# cpp-sort 1.17.3 → cxx14_on_cxx98 全量移植验证报告（port-v5：type_traits 标准版本分支后复验 / 绕行移除）

- 项目：**cpp-sort 1.17.3**（上游 pin `54a0587bb87d5345a94b207479ee8e5e026d9966`）
- 工作树：`main-project/cxx14-ex-cppsort`（分支 `example/cpp-sort`；当前 HEAD 为合并 main 的
  `fc599f8e`，父基线 `9b062289`）
- **本次复验基线：main `9b062289`（2026-12-11）**；前次复验基线：`7fd6b228`（port-v4）、
  `fbe61649`（port-v3）；初版报告（port-v2）基线：`eaa82dc`（2026-12-10）
- 移植位置：`example/cpp-sort/**` **就地**修改；本报告：`example/reports/cpp-sort/PORTING.md`
- 本库：`cxx14_on_cxx98`（头文件 `<repo>/include`，C++98 实现；`type_traits` 模块按政策裁决允许
  C++11/14 标准版本分支，其余模块/层面保持纯 C++98、零语言标准分支）
- 验证口径：**消费方（cpp-sort 自身 + 测试）保持 `-std=gnu++14` 编译**；只把 cpp-sort 库头与测试中
  本库覆盖的 std 设施成套替换为 `cxx14::`；同一设施不 std/cxx14 混用；移动语义用语言级 cast；
  本库不提供/无法等价表达的设施整组保留宿主 std。
- 纪律：未修改本库 `include/`、`tests/`、`tools/`、顶层 CMake 与共享顶层文档
  （`example/README.md`、`example/移植报告.md`、`example/移植问题发现.md`）；除
  `example/cpp-sort/**`（本轮**移除 5 组旧绕行**，7 文件，+11/−33 行）与本报告外未改动任何文件。

> **版本沿革**：port-v2（`eaa82dc`）完成初版移植；port-v3（`fbe61649`）复验发现 N1 并新增 A21 绕行；
> port-v4（`7fd6b228`）N1 修复后回退 A21，确认 B9/B6 修复。**本版（port-v5）**基线 `9b062289`：
> 本库已交付 **A5 mem_fn SFINAE**（`8b444ebc`/`4555bb56`）、**B13 公开 `<cxx14/cstdint.hpp>`/
> `<cxx14/cstddef.hpp>`**（`e0257c88`/`bf85b955`）、**B8 emplace 非 const 左值引用**（`fc2e6373`/
> `6d8abb29`）、**type_traits 内建化/标准版本分支**（`e8f13a01`/`9b062289`：C++14 标准模式下
> A1 `T&&` 形态、A2 `char16_t/char32_t`、A3 noexcept 析构、A4 move 族、B5 `constexpr` 与 std
> 精确一致）。据此**复核并移除**因库修复而不再需要的移植侧绕行（A1/A2/A3/A4 四条规则 + A15 的
> B9 typedef 兜底），每条移除均经全量 1356 ctest 验证。

## 0. 结论摘要

| 指标 | port-v4（`7fd6b228`） | 本次（`9b062289`，port-v5） |
|---|---|---|
| 移植侧源码 | 零改动（A21 已回退） | **移除 5 组旧绕行**：7 文件，+11/−33 行；0 新增 |
| 手工适配规则 | 33 条 | **29 条**（A1/A2/A3/A4 四条完整移除；A15 收窄） |
| 配置 | 0.71 s | **通过**（0.70 s） |
| 构建（`-j3`，全新目录） | 0 error / 21 warning（277.19 s） | **0 error / 21 warning**（196.65 s；21 条全部来自系统注入头，cpp-sort 源码 0 条） |
| `ctest -j1` | 1356/1356（10.98 s） | **1356/1356 通过（100%，0 失败）**（15.73 s） |
| 严格档（`-Werror`） | — | **126 编译单元 0 error**；21 条告警全在系统注入头（`cxx14/functional/invoke.hpp` 19 × `-Warray-bounds`、libstdc++ 2 × `-Wnonnull`），**cpp-sort 源码 0 告警**；严格档 ctest 仍 **1356/1356** |
| clang++ 抽查 | — | 16 复现结论与 g++ 一致；4 个代表 TU（`probes/spear.cpp`、`stable_adapter_every_sorter.cpp`、`ska_sorter.cpp`、`utility/iter_swap.cpp`）编译 **0 warning / 0 error** |
| 替换规模 | 391 改 + 2 增 / 4732 处 | **不变**（本轮仅移除绕行，见 §3） |
| 最小复现（16 个） | 12 FAIL / 4 PASS | **7 PASS / 9 FAIL**（A1/A2/A5/B5/B8/B9 相关复现转 PASS/前提消失，见 §6.4） |
| 原始 A 类缺陷（A1–A5） | 全部存在（A1/A2/A3/A4 契约登记，A5 未修） | **全部已修复**（§6.6） |

**结论要点**

1. **当前库下移植版全量重建 + ctest 全绿**：`g++ 15.2.0`、`-std=gnu++14`、Release，
   `ctest 1356/1356 PASS`；**严格档 `-Werror` 构建 0 error**、cpp-sort 源码 0 告警（21 条
   系统注入头告警与基线同源同类，见 §2.2）；clang++ 抽查 0 warning / 0 error。
2. **原始 A 类缺陷全部修复**：A1（`T&&` 形态 trait，r01 PASS）、A2（`char16_t/char32_t`，r02 PASS）、
   A3（`is_nothrow_destructible`，探针 cxx14=std）、A4（move 族，探针 cxx14=std；`cxx14::unique_ptr`
   的 0/0/0 与 std 对同类类型一致，属 smart_ptr tag 模型边界而非 trait 缺陷）、A5（`mem_fn`
   SFINAE，r03 的 false-positive 断言现失败=前提消失，探针 cxx14=0/std=0）。均来自
   type_traits 内建化（`e8f13a01`）与 mem_fn SFINAE（`8b444ebc`）。
3. **5 组旧绕行已安全移除**（每条移除后全量 1356 ctest 仍绿，见 §4.2）：
   A1（`detail/type_traits.h` 的 `std::is_integral/is_signed/is_unsigned` → `cxx14::*`）、
   A2（`checkers.h`/`raw_checkers.h` 恢复 `Trait{}()`）、
   A3（`as_function.h` 的 `std::mem_fn` → `cxx14::mem_fn`）、
   A4（`detail/iterator_traits.h` 私有 `normalize_iterator_tag` → 公开 `cxx14::iterator_category_t`）、
   A15 的 B9 部分（`span.h`/`sized_range.h` 嵌套 typedef 兜底删除）。
   保留未移除的：A14（移除会重新引入 5 处 `-Wnarrowing`，见 §4.3）、A19（`cxx14::less` 非
   constexpr，探针编译失败）、A5/A6/A7/A8–A13/A16–A20（对应边界仍存在）。
4. **其他随库修复转绿**：B5（`integral_constant` constexpr，r13 PASS）、B8（emplace 非 const
   左值引用，r11 PASS）、B9（成员-only range，r07 PASS）、B13（公开 `cstdint/cstddef`，探针 PASS）、
   N1（port-v4 已闭环）。
5. **仍存在的边界**：B1/B2/B3/B4、B6（iter_swap 语义差异；公开归一入口已提供）、B7、B10（chrono
   非字面/不互通；`iterator_traits` 仍原样返回宿主 tag）、B11/B12/B14、C1/C2/C4/C5；B8 残余
   （≤8 元上限、实参含临时量时退回 `const&` 档）。详见 §6。

## 1. 环境与依赖

| 项 | 值 |
|---|---|
| OS | Linux x86_64（Ubuntu，16 逻辑核；本任务 `-j3` 串行，任一时刻单构建/测试） |
| 编译器（构建/测试） | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| 编译器（交叉核对） | `Ubuntu clang version 22.1.2 (1ubuntu1)`（16 复现 + 4 个代表 TU 抽查） |
| CMake | 4.2.3 |
| 标准 | `-std=gnu++14`（`CMAKE_CXX_STANDARD=14` + `CMAKE_CXX_STANDARD_REQUIRED=ON`） |
| 构建类型 | `CMAKE_BUILD_TYPE=Release` |
| 测试框架 | Catch2 **v3.10.0** + RapidCheck（沿用初版轮独立 prefix；本次未重新下载） |
| 本库注入 | `-DCMAKE_CXX_FLAGS="-isystem <repo>/include"`（第三方/系统头处理） |
| 构建产物目录 | 仓库外 `/home/wpx/桌面/tmp/.comment-clean/ex-cppsort/**`（`TMPDIR` 指该目录；禁系统 `/tmp`） |

依赖获取（环境限制，非项目变更）：沿用初版轮已构建的 Catch2/RapidCheck 独立 prefix
（`.../.comment-clean/deps`，Catch2 3.10.0），配置走 `find_package` 分支。

**唯一的项目 CMake 适配（1 行，初版已存在、基线同改）**：`example/cpp-sort/tests/CMakeLists.txt`
中 `-fuse-ld=gold` → `-fuse-ld=bfd`（本机无 gold/lld）。

## 2. 验证命令与结果

### 2.1 最终态（移除绕行后，全新构建目录）

```bash
OUT=/home/wpx/桌面/tmp/.comment-clean/ex-cppsort
REPO=/home/wpx/桌面/tmp/main-project/cxx14-ex-cppsort
TMPDIR=$OUT/tmp

cmake -S $REPO/example/cpp-sort -B $OUT/port-v5-final \
      -DCMAKE_CXX_STANDARD=14 -DCMAKE_CXX_STANDARD_REQUIRED=ON \
      -DCPPSORT_BUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH=/home/wpx/桌面/tmp/.comment-clean/deps \
      -DCMAKE_CXX_FLAGS="-isystem $REPO/include"
cmake --build $OUT/port-v5-final -j3
ctest --test-dir $OUT/port-v5-final -j1 --output-on-failure
```

结果（日志：`$OUT/configure-v5final.log`、`build-v5final.log`、`ctest-v5final.log`）：

- 配置：**通过**（`CONFIG_ELAPSED 0.70 s`）。
- 构建：**rc=0，0 error / 21 warning，`BUILD_ELAPSED 196.65 s`**；126 个编译单元全部编译、
  两个测试可执行目标全部链接。21 条 warning 全部位于**系统注入头**：
  `include/cxx14/functional/invoke.hpp` 19 × `-Warray-bounds`（库头以 `-isystem` 注入，
  成员指针比较器 + `-O3` 内联触发，与 port-v4 的宿主 `bits/invoke.h` 同源同类）+
  `bits/stl_algobase.h` 2 × `-Wnonnull`；**cpp-sort 源码 0 条**。
- 测试：**`100% tests passed, 0 tests failed out of 1356`（`Total Test time (real) = 15.73 sec`）**，
  无 `DISABLED`/静默跳过；ctest 注册用例数与初版一致。

### 2.2 严格档（`-Werror`，126 编译单元）

```bash
cmake -S $REPO/example/cpp-sort -B $OUT/port-v5-strict ... \
      -DCMAKE_CXX_FLAGS="-isystem $REPO/include -Werror \
        -Wno-error=array-bounds -Wno-error=nonnull"
cmake --build $OUT/port-v5-strict -j3
ctest --test-dir $OUT/port-v5-strict -j1 --output-on-failure
```

结果（日志 `configure-v5strict.log` / `build-v5strict.log` / `ctest-v5strict.log`）：
- 构建：**0 error**（126 编译单元，`BUILD_ELAPSED 140.30 s`）；21 条 warning 全部在系统注入头
  （`cxx14/functional/invoke.hpp` 19 + libstdc++ 2，已知基线类，用 `-Wno-error=array-bounds/
  -Wno-error=nonnull` 保留为告警），**cpp-sort 源码 0 告警**。
- 测试：**1356/1356 PASS**（`Total Test time = 8.58 sec`）。
- clang++ 抽查：16 复现结论与 g++ 逐项一致；4 个代表 TU（`tests/probes/spear.cpp`、
  `tests/adapters/stable_adapter_every_sorter.cpp`、`tests/sorters/ska_sorter.cpp`、
  `tests/utility/iter_swap.cpp`）以项目告警集编译 **0 warning / 0 error**。

### 2.3 与 port-v4 对照

| 项 | port-v4（`7fd6b228`） | port-v5（`9b062289`） |
|---|---|---|
| 移植侧源码 | 0 改动 | −4 条适配规则、−1 组 B9 typedef 兜底（7 文件 +11/−33） |
| 配置 | 0.71 s | 0.70 s |
| 构建 | 0 error / 21 warning（277.19 s，共享负载） | 0 error / 21 warning（196.65 s） |
| ctest | 1356/1356（10.98 s） | 1356/1356（15.73 s） |
| 严格档 | 未跑 | `-Werror` 0 error；源码 0 告警；1356/1356 |
| 16 复现 | 12 FAIL / 4 PASS | **7 PASS / 9 FAIL**（修复项转 PASS/前提消失） |

## 3. 替换规模（按模块，含口径修正）

统计来源：`example/reports/cpp-sort/scripts/replace-stats.json`（逐文件/逐设施明细）。
**口径**：初版「387 文件」是**发生机械替换**的文件数；相对 `third_party/example/cpp-sort`
逐文件 diff 的实际差异是 **391 改 + 2 增 = 393 个文件**：

- 391 个修改文件 = **257 个库头** + **134 个测试侧文件**（其中 130 个有机械替换，
  另 4 个仅手工适配：`tests/CMakeLists.txt`（`-fuse-ld=bfd`）、
  `tests/testing-tools/{distributions.h,internal_compare.h,span.h}`）；
- 2 个新增测试辅助头：`tests/testing-tools/cxx14_init.h`、`tests/testing-tools/rapidcheck_cxx14.h`；
- 机械替换总量 **4732 处**；`std::move` 1220、`std::forward` 404 改为语言级 cast（源文件 0 次）；
  387 行伞头 `#include <cxx14/cxx14.hpp>`。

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

> **本轮状态**：替换规模与 393 差异文件口径不变；`example/cpp-sort` 相对初版 port（`eaa82dc`）
> 的净差异 = 本轮移除的 5 组绕行（7 文件，+11/−33 行，`git diff eaa82dc -- example/cpp-sort`
> 即该增量）。

## 4. 手工源码适配（项目侧，非机械改名）

### 4.1 现存适配（29 条；原编号保留）

初版 33 条脚本化规则中，**A1/A2/A3/A4 四条已随库修复移除**，其余保留；A15 收窄。逐条对应
本库边界（编号见 §6）：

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
| A14 | `detail/longest_non_descending_subsequence.h` | `vector::size()` 显式 cast 到 `difference_type`（消除 brace-init narrowing 告警；**本轮实测不可移除**，见 §4.3） | C2 |
| A15 | `tests/testing-tools/*` | `move_only`/`internal_compare`/`throw_on_move`/`generic_wrapper`/`generic_stable_wrapper` 补 tag 入口；`test_vector` 补 `push_back(const T&)`；自定义迭代器补五件套 typedef（**B9 的 `span`/`sized_range` typedef 兜底已移除**） | B2/B8 |
| A16 | `tests/testing-tools/cxx14_init.h`（新增） | `cppsort_test::make<Container>({...})` / `init<Container>` 适配 82 处 brace-init | C2 |
| A17 | `tests/testing-tools/rapidcheck_cxx14.h`（新增） | RapidCheck `Arbitrary` 经 `std::vector<int>` 桥接到 cxx14 容器 | C2 |
| A18 | `tests/testing-tools/random.h` | `assign_out(out, v)`：`back/front_insert_iterator` 用「构造元素 + tag 赋值」 | B2 |
| A19 | `sorter_facade_constexpr.cpp`、`testing-tools/algorithm.h` | constexpr 语境的默认比较器保留宿主 `std::less<>`（**本轮实测不可移除**，见 §4.3） | B5 |
| A20 | `tests/probes/spear.cpp` | lambda 形参用 `cppsort_test::init<cxx14::vector<int>>` 以接受 brace 实参 | C2 |

> 历史：port-v3 曾因 N1 新增 A21（tag-aware 值交换），已在 port-v4 随库 `19702b9f` 回退；
> 本轮无新增规则。

### 4.2 本轮移除的绕行（每条移除后全量构建 + ctest 1356 均绿）

| # | 文件 | 移除内容 | 依据（库修复） | 移除后验证 |
|---|---|---|---|---|
| A1 | `detail/type_traits.h` | `is_integral/is_signed/is_unsigned` 包装基类由宿主 `std::*` 改回 `cxx14::*`（保留 `__int128` 特化） | type_traits A1/A2 精确（`e8f13a01`/`9b062289`；C++14 模式 `char16_t/char32_t`、`T&&` 精确） | 增量构建 141.71 s，0 error，ctest **1356/1356** |
| A2 | `detail/checkers.h`、`detail/raw_checkers.h` | `all(...is_always_stable::value...)` 恢复上游 `all(...is_always_stable{}()...)` | B5 `integral_constant` constexpr（`e8f13a01`/`9b062289`） | 148.23 s，0 error，ctest **1356/1356** |
| A3 | `utility/as_function.h` | 成员指针分支 `std::mem_fn` → `cxx14::mem_fn`（3 处） | A5 mem_fn SFINAE 友好化（`8b444ebc`/`4555bb56`） | 157.47 s，0 error，ctest **1356/1356** |
| A4 | `detail/iterator_traits.h` | 删除项目私有 `normalize_iterator_tag`（6 个特化），`iterator_category_t` 改用公开 `cxx14::iterator_category_t<Iterator>::type` | B6 公开归一 API（`5700aa09`/`7fd6b228`） | 140.21 s，0 error，ctest **1356/1356** |
| A15(B9) | `tests/testing-tools/span.h`、`detail/sized_range.h` | 删除为 `cxx14::begin/end` 补的 `iterator`/`const_iterator` 嵌套 typedef | B9 range access 成员兜底（`5700aa09`/`7fd6b228`） | 125.19 s，0 error，ctest **1356/1356** |

最终态另起全新目录复核（§2.1）：0 error / 21 系统头 warning、ctest **1356/1356**。

### 4.3 评估后**不**移除的绕行（实测仍需要）

| 绕行 | 移除试验 | 结论 |
|---|---|---|
| A14（narrowing cast） | 恢复上游 `return { stack_tops.size(), size };` 后编译 `tests/probes/rem.cpp` | **不可移除**：重新出现 5 处 `-Wnarrowing`（`size_type` → `difference_type`），破坏「cpp-sort 源码 0 warning」口径 → 已回退保留 |
| A19（constexpr 宿主 `std::less`） | 探针 `constexpr bool b = cxx14::less<>{}(1,2);` | **不可移除**：`cxx14::less::operator()` 非 constexpr（B5 只修 `integral_constant`）→ 编译失败；constexpr 语境仍需宿主 `std::less` |
| A3/A4/A6/A7 以外的旧绕行 | port-v3/v4 实验（单点/全量） | A5/A6/A7/A8–A13/A16–A20 对应边界仍存在（B1/B2/B4/B6/B7/C1/C2），维持原状 |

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
| `std::begin`/`std::end` | B9 已由库修复（成员-only range 可用），移植侧 `span`/`sized_range` typedef 兜底已移除；代码中剩余调用用于宿主 std 容器/数组等宿主类型，属保留宿主设施而非 B9 绕行 |
| `std::remove_reference`（语言级 move-cast 表达式内） | 仅用于移植的 `static_cast<remove_reference<decltype((x))>::type&&>` 移动语义改写（B1 的 C++14 语言级 cast 模式），**不再是 A1 绕行**（A1 已修复；全量替换为 cxx14 trait 属下一轮机械清理机会） |
| `std::mem_fn` | **已移除**（A3 改用 `cxx14::mem_fn`，A5 修复后 SFINAE 语义与 std 一致） |
| `std::is_integral/is_signed/is_unsigned` 包装 | **已移除**（A1/A2 修复后改用 `cxx14::*`，见 §4.2） |
| `std::less`（constexpr 语境） | A19：`cxx14::less` 非 constexpr（B5 只修 `integral_constant`），constexpr 测试仍保留宿主 `std::less` |
| `std::move` 三参算法 / `std::move_backward` 算法 | 本库 3 参 move 要求元素有 tag 赋值（B2） |

## 6. 问题复测与状态（旧 → 新）

复现目录：`example/reports/cpp-sort/repros/`（16 个，`outcomes.txt` 为初版逐文件编译结果；
编译命令 `g++ -std=c++14 -I<repo>/include -fsyntax-only rXX.cpp`）。本轮用**当前库**重编 16 个文件
（g++ 15.2 与 clang++ 22.1 结果一致）；另补充仓库外最小探针（路径见 §8）。

### 6.1 A 类（初版编号；**全部已修复**）

| # | 复现/探针 | 本次状态 | 实测证据 | 修复来源 |
|---|---|---|---|---|
| A1 | `r01_remove_reference_rvalue.cpp`、探针 `a1_traits_rvalue` | **✅ 已修复（C++14 标准模式）** | `r01` **FAIL→PASS**；`remove_reference<int&&>`/`is_reference<int&&>`/`is_rvalue_reference<int&&>`/`decay<int&&>`/`add_rvalue_reference<int>` 全部与 std 一致 | type_traits A1 内建化/标准版本分支（`e8f13a01`，merge `9b062289`）；C++98 档保持原语义（契约 `type_traits.md` §1.1¹） |
| A2 | `r02_is_integral_char16_32.cpp`、探针 `a2_integral_char` | **✅ 已修复（C++14 标准模式）** | `r02` **FAIL→PASS**；`is_integral<char16_t/char32_t>` 与 std 一致；移植侧 A1 包装已改用 `cxx14::*`（§4.2） | type_traits A2（同上）；C++98 档类型不可拼写、不回归 |
| A3 | 探针 `a3_nothrow_destructible`（《移植问题发现》A3） | **✅ 已修复** | `S`（非平凡 noexcept 析构）：cxx14=**1**/std=1；`N`（throwing 析构）：0/0（GCC 无析构内建时用 `decltype/noexcept` 表达式探针精确） | type_traits A3（`e8f13a01`） |
| A4 | 探针 `a4_move_traits2`（《移植问题发现》A4） | **✅ 已修复** | `Movable`（真实 noexcept move ctor）cxx14=**1/1/1** std=1/1/1；`std::unique_ptr<int>` cxx14=**1/1/1** std=1/1/1；`CopyOnly` 1/0/1 同 std；`cxx14::unique_ptr<int>` 0/0/0 与 std 对同类类型一致（该类型无语言级 move ctor，属 smart_ptr tag 模型边界而非 trait 缺陷）；`is_constructible<Movable,Movable&&>` 1/1 | type_traits A4（`e8f13a01`） |
| A5 | `r03_mem_fn_not_sfinae.cpp`（《移植问题发现》A5） | **✅ 已修复** | `r03` **PASS→FAIL**：其 `static_assert(has_call0<cxx14::mem_fn 结果>)` 现失败（false positive 前提消失）；探针 cxx14=**0**/std=0（detection idiom 一致）；移植侧 A3 已改用 `cxx14::mem_fn`（§4.2） | mem_fn SFINAE 友好化（`8b444ebc`，merge `4555bb56`；契约 `functional.md` #57） |

> 结论：初版 A 类 5 项（A1/A2/A3/A4/A5）在当前 C++14 标准模式（cpp-sort 的编译模式）下**全部与
> std 精确一致**；C++98 档的语义由契约锁定（`type_traits.md` §1.1 ¹/§7；回归
> `tests/regression/type_traits/hunt_r4_tt_01_test.cpp`）。

### 6.2 B 类（初版编号；本轮复测）

| # | 复现/探针 | 初版边界 | 本次状态 | 实测证据/证据文件 | 修订说明 |
|---|---|---|---|---|---|
| B1 | `r05_move_tag_cannot_forward.cpp` | tag 载体无法穿完美转发 | **仍存在** | 复现仍 FAIL：`X&& r = cxx14::move(x)` 无法初始化 | 未改 tag 模型；语言级 cast 方案继续 |
| B2 | `r08_algorithm_requires_tag_assign.cpp` | 3 参 move 要求元素 tag 赋值 | **仍存在** | 复现仍 FAIL：`cxx14::move(vector<string>::iterator...)` 处 `no operator=` | 未改 |
| B3 | 探针 `b3_index_sequence.cpp` | `integer_sequence` 惰性编码、`make_index_sequence` 是类 | **仍存在** | 探针 FAIL：`index_sequence<Is...>` 报 `expected a type, got 'Is'` | 未改 |
| B4 | `r06_tuple_not_variadic.cpp`、探针 `b4_tuple_refs.cpp`/`b4_forward_as_tuple_rvalue.cpp` | tuple 定长 8 参 + null_type；引用/右值 tuple 不可用 | **部分收窄**：变参与右值形态仍存在；引用元素已修复（R2） | `r06` 仍 FAIL（`arity<tuple<int>>`=8）；`forward_as_tuple(42)` 仍无匹配；`b4_tuple_refs` PASS（`tuple<int&>` 写穿） | A11/A12 仍必须 |
| B5 | `r13_integral_constant_not_constexpr.cpp` | `integral_constant::operator()` 非 constexpr | **✅ 已修复** | `r13` **FAIL→PASS**（常量表达式语境可用）；`Trait{}()` 恢复后全量 ctest 绿（§4.2 A2） | type_traits B5（`e8f13a01`） |
| B6 | `r04_iter_swap_tag_semantics.cpp`、探针 `b6_iter_swap_adl_swap_only.cpp`/`b6_iter_swap_proxy.cpp`/`b6_public_entry.cpp` | `iter_swap` tag 语义对代理/句柄类型与 std 不同；消费方缺 tag 归一入口 | **iter_swap 语义差异仍存在；归一公开入口已修复** | ① `r04` 仍 FAIL（其 handle 删除拷贝/移动，std 同样不可用；修正探针：ADL swap+不可拷贝 → std 可用、cxx14 硬错误，差异真实）；② `vector<bool>` 代理路径正确（v=0 1 1）；③ 公开归一入口三探针均归一（`normalize_iterator_tag`/`iterator_category_t`/`normalize_iterator_category`） | R1 收窄代理差异；`5700aa09` 提供公开 API（`iterator.md` #39/#40）；移植侧 A4 已改用公开 API（§4.2） |
| B7 | 探针 `b7b_adl_swap_iterator.cpp` | `using std::swap; swap(a,b)` 双名字空间二义 | **仍存在（范围收窄）** | 探针 FAIL：cxx14 迭代器 `swap` ambiguous | A6/A7 仍必须 |
| B8 | `r11_emplace_takes_const_refs.cpp`、探针 `b8_emplace_nonconst` | 容器 `emplace` 仅 const& 定长 | **✅ 核心已修复**（残余：≤8 元上限；实参含临时量时退回 const& 档） | `r11` **FAIL→PASS**；探针 `emplace_back(pool&)` 编译并构造成功（`v[0].v=7`） | 容器 `fc2e6373`（B8，234 入口非 const 左值引用重载；契约 `container-sequences.md` #40/#43/#63/#78/#102） |
| B9 | `r07_begin_requires_typedefs.cpp`、探针 `b9_member_only.cpp` | `begin/end` 要求嵌套 typedef | **✅ 已修复** | `r07` **FAIL→PASS**；探针输出 `begin/end ok: 1 3`；`span`/`sized_range` typedef 兜底已移除（§4.2） | `5700aa09`（`iterator.md` #28–31 B→A） |
| B10 | `r14_iterator_tag_two_sets.cpp`、`r15_chrono_not_literal.cpp`、探针 `b10_host_interop.cpp`/`b10_iterator_category.cpp` | ① 迭代器 tag 两套类型；② chrono 非字面/不互通 | **① 公共 traits 面仍存在（公开归一入口已提供）；② 仍存在** | ① `r14` 仍 PASS（`iterator_traits<std::string::iterator>::iterator_category` 仍宿主 std tag）；但库内算法可吃宿主迭代器（`sorted 1 2 3; dist=3`）且公开 API 可归一；② `r15` 仍 FAIL | C++98 无法让同一 typedef 同时是两套 tag（`iterator.md` §6-1/#10/#38）；chrono 字面量/互通未修 |
| B13（共享文档编号） | 探针 `b13_cstdint` | 定宽整型无公开路径 | **✅ 已修复** | `#include <cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` 可用，`uint32_t/int64_t/size_t` 运行正确（`u=42 i=-7 s=4`） | `e0257c88`/`bf85b955`（B13） |

### 6.3 C 类（初版编号；本轮复测）

| # | 复现 | 初版缺口 | 本次状态 | 实测证据 |
|---|---|---|---|---|
| C1 | `r09_make_unique_returns_carrier.cpp`、`r10_swap_scalar.cpp` | `make_unique` 返回 `rvalue<unique_ptr<T>>` 载体；`swap` 只对类类型启用 | **仍存在** | r09 FAIL：`*p` 无匹配（类型是 `cxx14::rvalue<...>`）；r10 FAIL：`cxx14::swap(int&,int&)` 无匹配 |
| C2 | `r12_initializer_list_absent.cpp` | 无 `initializer_list` 构造 | **仍存在** | r12 FAIL：`could not convert '{1, 2, 3}'`；A16/A17 仍必须 |
| C3 | `r13_integral_constant_not_constexpr.cpp` | `integral_constant::operator()` 非 constexpr | **✅ 已修复（=B5）** | r13 **FAIL→PASS**；A2/A19 中 A2 已移除、A19 仍必须（`cxx14::less` 非 constexpr） |
| C4 | 探针 `c4_missing_api.cpp` | 不提供 `is_invocable*` 等 | **仍存在** | 探针 FAIL：`'is_invocable' is not a member of 'cxx14'` |
| C5 | `r16_string_not_covered.cpp` | 不提供 `std::string` 实现，且不向 cxx14 注入 `std::string` | **仍存在（说明性 PASS；1.0.3 起 `cxx14::string` 已删除）** | r16 PASS：字符串路径直接使用宿主 `std::string` |

### 6.4 复现总表（16 个，当前库 `9b062289`；g++ 与 clang++ 一致）

| 文件 | 初版 `outcomes.txt` | port-v4（`7fd6b228`） | port-v5（`9b062289`） | 说明 |
|---|---|---|---|---|
| r01 / r02 | FAIL / FAIL | FAIL / FAIL | **PASS / PASS** | **A1/A2 已修复** |
| r03 | PASS | PASS | **FAIL** | **A5 已修复**（false-positive 断言前提消失 → 复现文件按原意编译失败） |
| r04 / r05 / r06 | FAIL / FAIL / FAIL | 同 | 同 | B6（iter_swap 语义）/B1/B4 仍存在 |
| r07 | FAIL | PASS | **PASS** | **B9 已修复**（port-v4 起） |
| r08 | FAIL | FAIL | FAIL | B2 仍存在 |
| r09 / r10 | FAIL / FAIL | FAIL / FAIL | FAIL / FAIL | C1 仍存在 |
| r11 | FAIL | FAIL | **PASS** | **B8 已修复** |
| r12 | FAIL | FAIL | FAIL | C2 仍存在 |
| r13 | FAIL | PASS | **PASS** | **B5/C3 已修复**（port-v4 起） |
| r14 | PASS | PASS | PASS | 说明性（`iterator_traits` 仍宿主 tag；公开归一入口见 B6） |
| r15 | FAIL | FAIL | FAIL | B10② chrono 仍存在 |
| r16 | PASS | PASS | PASS | 说明性（C5） |

> 统计：**7 PASS / 9 FAIL**。其中 PASS 包含「修复证据」（r01/r02/r07/r11/r13）与「说明性」
> （r14/r16）；FAIL 包含「边界仍存在」（r04–r06/r08–r10/r12/r15）与「修复后复现前提消失」
> （r03）。g++ 15.2 与 clang++ 22.1 逐项一致。

### 6.5 历史：N1（R1 pair/tuple swap 回归，已修复 `19702b9f`）

port-v3 在 `fbe61649` 上发现 R1 `f0f1875f` 引入的 `cxx14::pair<iterator, T>::swap` 双名字空间
二义（cpp-sort `probe::spear` 首轮构建 3 error），port-v3 临时新增 A21 绕行；库 `19702b9f`
（merge `f7fca533`，HUNT-EX-N1）把 pair/tuple 元素 swap 的「无定制入口」兜底改为限定
`::std::swap` 后修复，port-v4 已回退 A21。本轮复核：`n1_pair_swap` 探针在 g++ C++14/C++98 与
clang++ C++14 下均 PASS（旧基线 `eaa82dc` PASS、回归窗口 `fbe61649` FAIL、现基线 PASS）；
库侧回归 `tests/regression/utility/hunt_example_n1_pair_swap_test.cpp`、契约 `utility.md` §7.1、
`tuple.md` §7.1.1。该回归已闭环，不再列入剩余风险。

### 6.6 本轮验证方法说明

- 16 个最小复现：`g++ -std=c++14 -I<repo>/include -fsyntax-only rXX_*.cpp`（逐文件独立），
  g++ 与 clang++ 双跑；结果见 §6.4（`$OUT/probe/repro-v5-gcc.txt`/`repro-v5-clang.txt`）。
- 补充探针（仓库外 `$OUT/probe/`）：A1/A2 逐 trait、A3 析构、A4 move 族（`a4_move_traits2`）、
  A5 mem_fn、B3、B4、B6（含公开归一入口）、B7、B8（`b8_emplace_nonconst`）、B9、B10、
  B13（`b13_cstdint`）、C4、N1。
- 绕行移除实验：逐条「改 → 增量构建 → 全量 ctest」，绿则保留、红则回退（§4.2/§4.3）；
  最终态另起全新构建目录复核（§2.1）。
- 严格档：`-Werror` 全量构建 + ctest（§2.2）；clang++ 抽查 4 个代表 TU。

## 7. 遗留边界与风险

1. **仍存在的 B 类边界**：B1（tag 移动/完美转发）、B2（tag 赋值要求）、B3（integer_sequence
   惰性编码）、B4（tuple 定长 8 参、`forward_as_tuple(rvalue)`）、B6（`iter_swap` 语义差异；
   公开归一入口已提供）、B7（ADL 双名字空间二义）、B10（chrono 非字面/不互通；`iterator_traits`
   仍原样返回宿主 tag）、B11/B12/B14（chrono/atomic/转发语言特性）。
2. **B8 残余**：emplace 非 const 左值转发已修复，但 0~8 元定长上限、实参混入临时量时整组退回
   `const&` 档仍在（契约 `container-sequences.md` #40/#43/#63/#78/#102）。
3. **C 类缺口**：C1（`make_unique` 载体、标量 swap）、C2（`initializer_list`）、C4（`is_invocable`
   族等）、C5（字符串/流）。
4. **A14/A19 保留**：A14 移除会重新引入 `-Wnarrowing`；A19 因 `cxx14::less` 非 constexpr
   （B5 只修 `integral_constant`）仍保留宿主 `std::less`。
5. **下一轮可评估的机械清理**（本轮未做，避免无必要改动）：
   - 移植的 1624 处语言级 move-cast 中 `std::remove_reference` 可替换为 `cxx14::remove_reference`
     （A1 修复后语义等价，属机械清理）；
   - 代码中剩余的宿主 `std::begin/end` 调用可评估切换 `cxx14::begin/end`（B9 修复后）；
   - A11/A12 需待 tuple 变参形态变化（B4）；A5/A6/A7 需待 tag/iter_swap 语义变化（B1/B6/B7）。
6. **未验证面**：本机 g++ 15.2 全量 + clang++ 抽查；MSVC、macOS/libc++、32 位、旧 GCC、ASan/UBSan、
   覆盖率门禁未在本任务范围。

## 8. 可重放与产物

| 产物 | 路径 |
|---|---|
| 机械替换脚本（std→cxx14，含 move/forward cast 模式） | `example/reports/cpp-sort/scripts/transform.py` |
| 手工适配批 1 | `example/reports/cpp-sort/scripts/adapt.py` |
| brace-init 改写（82 处） | `example/reports/cpp-sort/scripts/initlist.py` |
| 手工适配批 2 | `example/reports/cpp-sort/scripts/fixups.py` |
| 替换统计 | `example/reports/cpp-sort/scripts/replace-stats.json` |
| 最小复现 + 编译结果（初版） | `example/reports/cpp-sort/repros/`（16 个，`outcomes.txt`） |
| 初版构建/测试日志 | `example/reports/cpp-sort/logs/`（4 份，旧基线） |
| **本轮**最终构建/测试/严格档日志 | 仓库外 `$OUT/{configure-v5final,build-v5final,ctest-v5final,configure-v5strict,build-v5strict,ctest-v5strict}.log` |
| **本轮**移除实验日志（逐条） | 仓库外 `$OUT/{build-e1..build-e5,ctest-e1..ctest-e5}.log` |
| **本轮**补充探针 | 仓库外 `$OUT/probe/`（`repro-v5-gcc.txt`/`repro-v5-clang.txt`、`a4_move_traits2`、`b8_emplace_nonconst`、`b13_cstdint`、`n1_pair_swap` 等） |
| 移植后源码 | `example/cpp-sort/**`（相对原版 391 改 + 2 增；相对初版 port 的净差异 = 本轮移除的 7 文件 +11/−33） |

重放方式（在基线树上）：

```bash
cd example/cpp-sort
python3 <reports>/scripts/transform.py . --move-mode=cast
python3 <reports>/scripts/adapt.py       .
python3 <reports>/scripts/initlist.py    .
python3 <reports>/scripts/fixups.py      .
# 项目 CMake 的最小构建适配（本机无 gold/lld）：
sed -i 's/-fuse-ld=gold/-fuse-ld=bfd/' tests/CMakeLists.txt
# 再应用本轮 7 文件的绕行移除（git diff eaa82dc -- example/cpp-sort 即该增量）
```

> 注意：四个脚本重放出的仍是**初版（`eaa82dc` 口径）**移植树；配当前 `include/` 可直接构建
> （N1 已修复），但会带上本轮已移除的 5 组绕行（A1/A2/A3/A4/A15-B9）；复验态 =
> 脚本输出 + 本轮 7 文件移除（`git diff eaa82dc -- example/cpp-sort`）。

## 9. 与共享顶层文档的关系及修订建议（供 lead 统一修订时执行）

本报告是 cpp-sort 移植的**逐项目详细报告**；共享顶层三份文档
（`example/README.md`、`example/移植报告.md`、`example/移植问题发现.md`）中与本项目相关的
说法在本次复验后需要按下述条目修订（本轮按任务约束**未直接改**共享文档；`原文 → 建议原文`
供逐段替换，行号为当前基线 `9b062289` 的行号）。

### 9.1 `example/README.md` —— **无需改**

内嵌三项目的 pin/版本表与「原版基线」说明均与本次复验事实一致。
可选（若希望 README 承载复验时序，非必须）：在「移植工作建议」段末补一句
「三项目移植已于 2026-12-11 在 main `9b062289` 上复验；cpp-sort 侧移除 5 组旧绕行（A1/A2/A3/A4/B9），
详见 `example/reports/cpp-sort/PORTING.md`」。

### 9.2 `example/移植报告.md` —— 6 处修订

**(1) 第 3 行（开头 blockquote）**

原文：

```text
> 整理时间：2026-12-10 · 基线：main `eaa82dc`（本库 v8.3.1 纯 C++98，零语言标准分支）
```

建议：

```text
> 整理时间：2026-12-10（2026-12-11 于 main `9b062289` 复验） · 初版基线：main `eaa82dc`（本库 v8.3.1 纯 C++98，零语言标准分支）
```

**(2) §3 结果总览表 cpp-sort 行（第 36 行）**

原文：

```text
| cpp-sort | 0 error（移植版 warning 全在系统头） | **ctest 1356/1356 PASS**（无静默跳过） | 387 文件 / 4732 处 | 33 条适配规则全部脚本化，可从基线重放（diff 0） |
```

建议：

```text
| cpp-sort | 0 error（移植版 warning 全在系统头；2026-12-11 于 `9b062289` 复验同值，严格档 `-Werror` 0 error） | **ctest 1356/1356 PASS**（无静默跳过；复验同值） | 391 改文件（257 库头 + 134 测试侧；其中 130 个含 4732 处机械替换，4 个仅手工适配）+ 2 个新增测试辅助头 | 29 条适配规则脚本化（A1/A2/A3/A4 随库修复移除、A15 收窄；port-v4 起 A21 已回退）；当前 include 下可重放 |
```

**(3) §4.1 cpp-sort 小节「替换」条（第 44 行）**

原文：

```text
- **替换**：387 文件（257 库头 + 130 测试），4732 处 std→cxx14 替换 + 387 行伞头 include。
```

建议：

```text
- **替换**：391 个修改文件（257 库头 + 134 测试侧；其中 130 个测试侧文件含 4732 处机械替换，另 4 个仅手工适配），387 行伞头 include，另新增 2 个测试辅助头。
```

**(4) §4.1 cpp-sort 小节「报告」条（第 52 行）**

原文：

```text
- **报告**：`example/reports/cpp-sort/PORTING.md`；16 个最小复现在 `repros/`。
```

建议：

```text
- **复验（2026-12-11，main `9b062289`）**：全量重建 0 error / 21 warning（全系统注入头）、ctest 1356/1356 PASS、严格档 `-Werror` 0 error；**移除 5 组旧绕行**（A1/A2/A3/A4/B9，7 文件 +11/−33，逐条全量 ctest 验证）；A1–A5 原始缺陷已全部修复，16 个最小复现 7 PASS / 9 FAIL（见报告 §4/§6）。
- **报告**：`example/reports/cpp-sort/PORTING.md`（port-v5 复验/修订版）；16 个最小复现在 `repros/`。
```

**(5) §5 保留清单调整**：删除 `std::mem_fn` 行（A3 已改用 `cxx14::mem_fn`）、删除
`std::is_integral/is_signed/is_unsigned` 包装行（A1/A2 已修复）；把 `std::begin/end` 行改为
「B9 已由库 `5700aa09` 修复，成员-only range 可用；移植侧 `span`/`sized_range` typedef 兜底已移除」；
新增一行：

```text
| `std::remove_reference`（仅语言级 move-cast 表达式内） | B1 的 C++14 语言级 cast 模式（非 A1 绕行；A1 已修复，全量换 cxx14 trait 属下一轮机械清理） |
```

**(6) §7 局限补一条**

```text
- 2026-12-11 于 main `9b062289` 复验：type_traits 标准版本分支使 A1/A2/A3/A4/B5 在 C++14 模式与 std 精确一致；A5 mem_fn、B8 emplace、B9 range access、B13 cstdint/cstddef 已修复；N1 已于 `19702b9f` 修复。详见 `example/reports/cpp-sort/PORTING.md` §6。
```

### 9.3 `example/移植问题发现.md` —— 9 处修订

**(1) 第 6 行（结论计数）**

原文：

```text
> 共整理 **A 类真实缺陷 5 项、B 类边界 14 项、C 类缺口 7 类**，最小复现共 29 个。
```

建议：

```text
> 共整理 **A 类真实缺陷 5 项（已全部修复：A1/A2/A3/A4 由 type_traits 内建化/标准版本分支 `e8f13a01`，A5 由 mem_fn SFINAE `8b444ebc`）、B 类边界 14 项（其中 B5/B8/B9/B13 已修复、B6/B10 部分修复）、C 类缺口 7 类（C3 已随 B5 修复）**，最小复现共 29 个；N1（R1 pair/tuple swap 二义）已于 `19702b9f` 修复。
```

**(2) §1 标题（第 15 行）**

原文：

```text
## 1. A 类：真实缺陷（5 项）
```

建议：

```text
## 1. A 类：真实缺陷（5 项，均已修复）
```

**(3) §1 表格五行「状态」标注**

（在「缺陷」列后追加状态；原文列不变，括号内为建议追加文本）

```text
A1：「**`T&&` 形态 trait 全部错误**」                 → 追加「（**已修复**：`e8f13a01`，C++14 模式精确）」
A2：「**`is_integral<char16_t/char32_t>` = false**」 → 追加「（**已修复**：`e8f13a01`）」
A3：「**`is_nothrow_destructible` 对“非平凡但 noexcept”析构判 false**」
                                                    → 追加「（**已修复**：`e8f13a01`，表达式探针）」
A4：「**`is_move_constructible` / `is_nothrow_move_constructible` 是“移动即拷贝”近似**」
                                                    → 追加「（**已修复**：`e8f13a01`，按 T&& 语义）」
A5：「**`mem_fn` 非 SFINAE 友好**」                 → 追加「（**已修复**：`8b444ebc`，detection idiom 与 std 一致）」
```

**(4) §1 表后「修复前置条件提示」段（第 25–28 行）**

原文：

```text
**修复前置条件提示**：A1/A2/A3/A4 的等价修复基本需要 `#if __cplusplus >= 201103L` 语言守卫
（`T&&` 偏特化、`char16_t/char32_t` 名字、按 `T&&` 判定 move、noexcept 析构探针），与本库
「纯 C++98、零语言标准分支」的仓库政策冲突；A5 的 SFINAE 友好化在 C++98 内可尝试。
在当前政策下，这些 A 类项继续作为**已文档化缺陷**存在（消费方须绕行）。
```

建议：

```text
**修复状态**：A1/A2/A3/A4 已由 type_traits 内建化/标准版本分支修复（`e8f13a01`，merge
`9b062289`）：政策裁决允许 type_traits 的 platform 层按语言标准版本分支（C++11/14 标准模式精确、
C++98 档零回归，见 `docs/test-contract/type_traits.md` §0/§1.1 ¹）；A5 已由 `8b444ebc` 修复
（`functional.md` #57）。**A 类缺陷全部闭环**，消费方不再需要为这 5 项绕行。
```

**(5) §2 B 类表状态更新（B5/B6/B8/B9/B13 行）**

```text
B5 行「消费方绕行方式」列：改为「**已修复（`e8f13a01`）**：`integral_constant` 转换/`operator()` 在
  C++14 模式为 constexpr，`Trait{}()` 可参与常量表达式；C++98 档语义不变」。
B6 行「消费方绕行方式」列：追加「；**`5700aa09` 已提供公开入口** `cxx14::normalize_iterator_tag`/
  `iterator_category_t`/`normalize_iterator_category`（HUNT-EX-B6，升 A），消费方可改用公开 API」。
B8 行「消费方绕行方式」列：改为「**核心已修复（`fc2e6373`）**：emplace 族非 const 左值实参按非
  const 引用转发（234 入口）；残余边界=0~8 元定长上限、实参含临时量时退回 `const&` 档」。
B9 行整行改为：「| B9 | **`begin/end` 要求嵌套 typedef** | 成员-only range 不满足 `begin(R&)` 要求 |
  **已修复（`5700aa09`，HUNT-EX-B9）**：容器泛型 begin/end 增加成员兜底，成员-only range 可用；
  保留边界=成员集合不完整（只有 begin 缺 end） | — |」。
B13 行整行改为：「| B13 | **定宽整型无公开路径** | ... | **已修复（`e0257c88`/`bf85b955`）**：
  公开 `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>` 可用，CQ/cpp-sort 可直接迁移 | — |」。
```

**(6) §4 横向观察第 3 条（第 67–68 行）**

原文：

```text
3. **严格档下的告警对比**：cpp-sort 移植版 0 项目源码 warning（21 条全在系统头）；range-v3 5 条与基线
   同源同文；CQ 三公开头严格档 0 告警——说明“消费方适配”本身没有引入新的告警面。
```

建议：

```text
3. **严格档下的告警对比**：cpp-sort 移植版 0 项目源码 warning（21 条全在系统注入头；2026-12-11 于
   main `9b062289` 复验同源同数，严格档 `-Werror` 构建 0 error）；range-v3 5 条与基线同源同文；
   CQ 三公开头严格档 0 告警——说明“消费方适配”本身没有引入新的告警面。
```

**(7) §5 建议第一条（第 74–76 行）**

原文：

```text
- **优先修 A 类**：A1/A4（右值 trait 与 move trait）对 C++11/14 消费方影响最大；A2/A3 为单点判断；
  A5 可尝试 C++98 SFINAE 化。注意 A1/A2/A3/A4 需 `#if __cplusplus >= 201103L` 守卫，**与当前
  “零语言标准分支”政策冲突，需先裁决政策**。
```

建议：

```text
- **A 类已全部修复**（A1/A2/A3/A4 由 type_traits 标准版本分支 `e8f13a01`，A5 由 `8b444ebc`）；
  剩余工作集中在 B/C 类：B1/B2/B3/B4/B7/B10/B11/B12/B14（语言模型/API 边界）、C1/C2/C4/C5
  （`initializer_list`、`make_unique` 载体、`is_invocable` 族、字符串/流）。B8 残余（≤8 元上限、
  临时量退回 const& 档）与 B6 的 `iter_swap` 语义差异仍可评估。
```

**(8) 在 §1 之后（§2 之前）插入「已修复项与验证」小节**

建议原文：

```text
### 1.1 A 类修复与 N1/B5/B8/B9/B13 闭环（2026-12-11，main `9b062289`）

- A1/A2/A3/A4：type_traits 内建化 + 标准版本分支（`e8f13a01`，merge `9b062289`）。C++14 标准模式下
  `remove_reference<int&&>`、`is_integral<char16_t/char32_t>`、`is_nothrow_destructible<noexcept 非平凡析构>`、
  `is_move_constructible<move-only>` 与 std 逐值一致；C++98 档语义不变（回归
  `tests/regression/type_traits/hunt_r4_tt_01_test.cpp`）。cpp-sort 复现 r01/r02 转 PASS，A3/A4 探针
  cxx14=std。
- A5：mem_fn/_Mem_fn operator() SFINAE 友好化（`8b444ebc`，merge `4555bb56`）。detection idiom 与
  std::mem_fn 一致；cpp-sort r03 的 false-positive 前提消失（复现文件按原意编译失败）。
- B5：integral_constant 转换/operator() 在 C++14 模式 constexpr（同 `e8f13a01`）；cpp-sort r13 转 PASS。
- B8：emplace 族非 const 左值引用重载（`fc2e6373`，merge `6d8abb29`）；cpp-sort r11 转 PASS。
- B9：range access 成员兜底（`5700aa09`）；cpp-sort r07 转 PASS。
- B13：公开 `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>`（`e0257c88`，merge `bf85b955`）。
- N1：pair/tuple 元素 swap 兜底二义（`19702b9f`，merge `f7fca533`）已修复；cpp-sort 侧 A21 已回退。
- cpp-sort 侧同步移除 5 组旧绕行（A1/A2/A3/A4/B9 typedef 兜底），逐条全量 ctest 1356/1356 验证，
  详见 `example/reports/cpp-sort/PORTING.md` §4.2。
```

**(9) §6 证据索引 cpp-sort 行（第 87 行）**

原文：

```text
| cpp-sort | `example/reports/cpp-sort/PORTING.md` §6/§7 | `example/reports/cpp-sort/repros/`（16 个，`outcomes.txt`） |
```

建议：

```text
| cpp-sort | `example/reports/cpp-sort/PORTING.md` §4/§6（port-v5：绕行移除 + A 类全部修复） | `example/reports/cpp-sort/repros/`（16 个，`outcomes.txt`；本轮仓库外补充探针见 PORTING.md §8） |
```

可选：若 lead 决定把 N1 最小复现入库，建议在 `example/reports/cpp-sort/repros/` 新增
`r17_pair_swap_class_element.cpp` 并在 `outcomes.txt`/`repros/README.md` 登记（本轮按
「reports 侧只改 PORTING.md」的约束未添加）。

## 10. 交付状态

- `example/cpp-sort/**`：本轮**移除 5 组旧绕行**（7 文件，+11/−33 行）：
  `detail/type_traits.h`（A1）、`detail/checkers.h` + `detail/raw_checkers.h`（A2）、
  `utility/as_function.h`（A3）、`detail/iterator_traits.h`（A4）、
  `tests/testing-tools/span.h` + `detail/sized_range.h`（B9 typedef 兜底）。
  移除后全新目录构建 0 error / 21 系统头 warning、ctest **1356/1356**；严格档 `-Werror` 0 error、
  ctest **1356/1356**。
- `example/reports/cpp-sort/PORTING.md`：本报告（port-v5 复验/修订版）。
- 其余文件（本库 `include/`、`tests/`、`tools/`、共享顶层三份文档、其它 example 项目）**未改动**。
- 提交：分支 `example/cpp-sort` 本地 commit（**不 push**）：先 `git merge main`（merge commit
  `fc599f8e`）合入 `9b062289`，再提交本轮绕行移除 + 报告修订。
