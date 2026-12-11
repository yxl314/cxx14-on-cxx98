# range-v3 0.12.0 → cxx14 全量移植报告（worktree v5 · 复验/修订）

- 任务：**task-3**（`port-range-v3`；本轮为**复验/修订**），worktree
  `/home/wpx/桌面/tmp/main-project/cxx14-ex-rangev3`（分支 `example/range-v3`）
- 项目：**range-v3 0.12.0**（header-only，`test/` 245 个测试 TU / ctest 255 用例）
- 本库：`cxx14_on_cxx98`（`#include <cxx14/...>`，`<worktree>/include`）
- **当前基线：main `9b062289`**（R4 类型萃取内建化 / 标准版本分支：`e8f13a01`；含
  A5 `mem_fn`、B13 `cstdint/cstddef`、B9/B6 iterator、B8 emplace 等）。
  历史基线：`7fd6b228`（B9/B6 公开 API + N1）、`fbe61649`（R1–R3 收口）、`eaa82dc`
  （旧报告，worktree `cxx14-port-v2`）。本轮在最新 `include/` 上原样重建、复跑全部最小
  复现，并**简化 compat 适配层**（R4 已修复项整组删除，472 → 249 行）。
- 消费方标准：**保持 `-std=c++14`**（不强行 C++98）
- 工具链：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`、CMake 4.2.3
- 纪律：只改 `example/range-v3/**`、写 `example/reports/range-v3/**`；未改本库
  `include/`、`tests/`、`tools/`、`third_party/example/**`、其它 example 项目、共享顶层文档；
  未 push。
- 资源约束：全流程单核串行（`cmake --build -j1`、`ctest -j1`），构建/日志/探针均在
  `/home/wpx/桌面/tmp/.comment-clean/ex-rangev3/`（**未使用系统 /tmp**）。

## 0. 复验结论摘要

| 指标 | 历史基线（`eaa82dc`） | 当前基线（`9b062289`） |
|---|---|---|
| 配置（g++ 15.2，Release，`-std=c++14`） | 通过 | **通过**（rc=0） |
| 全量构建（245 测试 TU + 库目标 + examples） | 通过，0 error / **5 warning** | **通过，0 error / 5 warning（同源同文，`variant.hpp:325→327`）**；`real 475.54s` @ `-j1`（本轮机器 load avg ~5–8，与基线不同负载，仅记录） |
| `ctest -j1` | **255/255 通过** | **255/255 通过，0 failure，无静默跳过**；`real 3.01s`（compat 简化后无回归） |
| 交叉编译器（clang++ 22.1） | 未做（旧报告仅 g++） | **全量构建 0 error（`real 664.29s` @ `-j1`）/ ctest 255/255（`2.72s`）**；告警 52297 条全部来自上游旧代码（新 clang 的 `-Wunsafe-buffer-usage` 等），cxx14 头 **0** 告警 |
| 替换规模（库头未变；compat 已简化） | 102 库头 / 4 测试 / 843 处 | **库头不变**：101 个库头被改 + 1 个新增 compat 头（共 318 个 `.hpp`）、4 个测试文件 tag 改写；树内计数 **853 处**（`cxx14::` 353 + `ranges::cxx14_port::` 500，含 compat 简化后的内部引用变化） |
| 问题复现（r01–r06 + r04b） | 7/7 REPRODUCED（g++） | **r01/r02/r03 已修复（NOT-REPRODUCED）、r04 编译通过（已修复）、r04b 绕行仍可用；r05（B2）/r06（B3）仍复现**——g++ 与 clang++ 结论一致 |
| 正向探针（r07/r08/r09） | 旧报告引用但**文件缺失**（不可重放） | **补入并实测通过**（`cxx14::vector+sort`、`cxx14::unique_ptr+move`、B6/B9 公开 API，双编译器 rc=0） |
| B6/B9 新公开 API（`5700aa09`） | 未提供 | **range-v3 移植侧无需改动**：range-v3 无自写 `normalize_iterator_tag`、不经 `cxx14::begin/end`（自带 `ranges::begin/end` + 宿主 std tag 体系）；新 API 自身双编译器探针通过（r09），消费方是 cpp-sort（见 §8.1/§12） |
| compat 适配层（R4 后简化） | 472 行（A1/A2/A3/A4/B5 自实现绕行） | **249 行**（净删 223 行）：R4 已修复项整组改为 cxx14 别名；仅保留 copy 族 `T&&` 残余 4 项自实现 + B2 `tuple_size` 按值绕行 + alias 模板；**双编译器 255/255 全绿**（§7） |

**结论**：range-v3 0.12.0 在「消费方保持 C++14、库头设施整组换 cxx14」的口径下，**在当前
main `9b062289` 上可构建、可测试通过**：**g++ 15.2 与 clang++ 22.1 双编译器均 255/255
通过、0 error**，g++ 档 **5 条 warning 与基线同源同文**，行为与基线一致；example 树自
`eaa82dc` 起**上游代码逐字节未变**（本轮只简化 compat 适配层），R4 类型萃取内建化**修复了
range-v3 侧全部 A 类探针**（r01/r02/r03/r04），**未引入**新的移植接口问题。

**本轮复验要点（相对 worktree v4 / main `7fd6b228`）**：

1. **A1/A3/A4/B5 已由 R4 修复**（`e8f13a01`）：C++11/14 标准模式下 `T&&` 形态 trait、
   `char16_t/char32_t`、`noexcept` 析构、move 族、`integral_constant` constexpr 与 std
   逐值一致 → r01/r02/r03 **NOT-REPRODUCED**、r04 **编译通过**（§8）。
2. **compat 适配层简化**：旧版为 A1/A2/A3/A4/B5 自实现的 23 个精确 trait + constexpr 派生壳
   全部删除，改为 cxx14 别名（472 → 249 行，§7）；**双编译器 255/255 全绿**。
3. **剩余边界收窄为 2 项**：B2（`std::tuple_size` 派生自 std tag，r05 仍复现）、B3（cxx14 tag
   不能绑定 C++11 `T&&`，r06 仍编译失败）；trait 矩阵只剩 copy 族 `T&&` 实参 4 项残余差异。
4. **共享顶层文档**（`example/README.md` / `移植报告.md` / `移植问题发现.md`）range-v3 段落
   需按 §12 修订（新基线 commit、A1/A3/A4/B5 已修复、剩余边界、compat 简化、最小复现计数）。

**未完成项（阻塞/范围，见 §9）**：移动语义 tag 模型未全量落地（`std::move` 870 处 /
`std::forward` 6 处仍是宿主 std）、容器/iterator/tuple/smart_ptr 未换（tag 身份与宿主 std
交界）、C++11 变参模板与完美转发属语言特性。这些是**上报的阻塞项**，不是静默跳过。

## 1. 环境与基线

| 项 | 值 |
|---|---|
| 编译器（主） | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| 编译器（交叉验证） | `clang++ 22.1.2 (Ubuntu clang 22.1.2-1ubuntu1)` |
| CMake | 4.2.3 |
| 构建类型 | Release（range-v3 测试默认 `-O3 -Ofast -DNDEBUG -pedantic-errors`） |
| 标准 | `-std=c++14`（`RANGES_CXX_STD=14`） |
| 本库注入 | `-DCMAKE_CXX_FLAGS="-isystem <worktree>/include"` |
| 基线构建目录（原版树） | `/home/wpx/桌面/tmp/.comment-clean/ex-rangev3/build-baseline`（`third_party/example/range-v3`，宿主 std） |
| 移植构建目录 | `/home/wpx/桌面/tmp/.comment-clean/ex-rangev3/build`（g++）、`build-clang`（clang++） |

原版（宿主 std 树）实测：**0 error / 5 warning / ctest 255/255 PASS**（g++ 15.2，`-j1`）。
5 条 warning 全部为 `range/v3/detail/variant.hpp:325 -Wmaybe-uninitialized`（宿主 GCC 对
variant union 的既有告警，与移植无关）；移植树对应 `variant.hpp:327`。

## 2. 替换口径与实际实施（口径未变，复验确认）

用户裁决口径：用本仓 18 个模块**完全替换** range-v3 用到的相关设施，同一设施不得 std/cxx14
混用；移动语义用本仓 tag/rvalue 模型；本仓没有的（C++11 变参/完美转发语言特性、string/
iostream/initializer_list 等）允许保留宿主 std 并列明；库缺陷只报告不修。

实施方式（可重放，脚本见 `scripts/transform.py`；本轮未重跑、树未改）：
1. **词法遮蔽**（注释/字符串等长替换为空白）后整词替换 `std::X` → `cxx14::X`；
2. 跳过 `namespace std { ... }` 块（range-v3 对 `std::tuple_size/tuple_element/hash` 的偏特化
   必须留在宿主 std）；
3. `declval` **只替换单引用形式** `declval<T&>`（与 std 精确等价）；非引用/右值引用形式
   **50 处**保留宿主（返回 `T&` ≠ `T&&`，B 类边界，登记 §8）；
4. 每个被改头文件在 include guard 后插入 `#include <range/v3/detail/cxx14_compat.hpp>`
   （幂等；实测 **101 个**头文件含该 include），该适配层是**消费方 glue**（见 §7），
   不属于 cxx14 库；
5. 少量对象字面量常量语境（`npos()`、`reverse_find_index<Tags,T>()`、`single_pass_t<Adapt>()`）
   改为 `::value`（§8 B1 的消费方绕行）；
6. 测试树只做 **tag 身份改写**（4 个测试文件的 `std::true_type/false_type/integral_constant`
   → `ranges::cxx14_port::*`），测试逻辑未改、未跳过。

## 3. 替换规模（当前树实测）

统计口径：`include/` 树（318 个 `.hpp`，原版 317 + 新增 compat 1）中被替换的 std 限定名出现
次数；`cxx14::` = 本仓 facility，`ranges::cxx14_port::` = compat 层（精确 trait / tag 组）。

- **102 个库头文件涉及改动**（101 个被改 + 1 个新增 `cxx14_compat.hpp`，占 318 的 32.1%）；
  **4 个测试文件** tag 改写。
- 替换/适配出现总数 **853**：`cxx14::` **353** 处 + `ranges::cxx14_port::` **500** 处。
  说明：库头替换本身（101 个被改头）自 `eaa82dc` 起未变；compat 适配层本轮简化（472 → 249 行）
  使树内计数从旧版 843（344 + 499）变为 853（353 + 500），属 compat 内部引用变化。
- `declval`：`cxx14::declval` 128 处（compat 层已无 declval 探针）+ 保留宿主 `std::declval` **50** 处。
- 保留宿主：库头 `std::move` **870** 处、`std::forward` **6** 处；测试面 `std::move` 182 处、
  `std::forward` 13 处、`std::declval` 32 处。

| 设施 | 处数 | 设施 | 处数 |
|---|---:|---|---:|
| `declval`（引用形式） | 128 | `true_type` / `false_type` | 91 / 82 |
| `is_nothrow_constructible` | 66 | `integral_constant` | 41 |
| `addressof` | 28 | `is_reference` | 28 |
| `enable_if_t`（alias） | 24 | `is_nothrow_assignable` | 23 |
| `remove_reference` | 20 | `is_nothrow_move_constructible` | 19 |
| `is_object` | 18 | `is_lvalue_reference` | 14 |
| `allocator` | 13 | `is_integral` | 12 |
| `remove_cv` | 11 | `is_nothrow_default_constructible` | 12 |
| `is_void` | 11 | `is_nothrow_copy_constructible` / `is_assignable` | 10 / 11 |
| `less/equal_to/greater/plus…`（比较器） | 9 | `is_convertible` / `decay` / `is_function` / `add_*` | 其余 |

被替换文件分布（全量，按目录）：`range/v3/view` 43、`range/v3/utility` 15、
`range/v3/iterator` 9、`range/v3/algorithm` 6、`range/v3/action` 6、`range/v3/range` 5、
`range/v3/functional` 4、`range/v3/detail` 4、`range/v3`（顶层）3、`concepts` 3、`meta` 2、
`std/detail` 1、`range/v3/experimental/utility` 1（合计 102）。

## 4. 构建与测试（复验真实输出）

命令（单核串行）：

```bash
cmake -S example/range-v3 -B <build> -DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 \
  -DRANGES_ENABLE_WERROR=OFF -DRANGES_NATIVE=OFF -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-isystem <worktree>/include"
cmake --build <build> -j1
ctest --test-dir <build> -j1
```

结果（`9b062289`，g++ 15.2，清空构建目录后的全量构建）：

```
$ cmake --build <build> -j1
...
[100%] Built target range.v3.example.view.filter
real 475.54   user 374.32   sys 74.20
BUILD rc=0            # 0 error / 5 warning

$ ctest --test-dir <build> -j1
...
100% tests passed, 0 tests failed out of 255
Total Test time (real) =   3.01 sec
CTEST rc=0            # 255/255
```

- 覆盖：245 个测试 TU（algorithm/action/iterator/functional/numeric/range/utility/view/
  experimental + 回归/示例），255 个 ctest 用例；**无静默跳过**（没有改动任何 `#if 0`/disable/
  测试过滤；4 个测试文件只改 tag 类型名，测试断言与数据未变）。
- 移植版与基线（原版树）在同一工具链下**同为 255/255**；`ctest -j1` **3.01s vs 2.06s**
  （运行时无差异）。构建墙钟 **475.54s（移植）vs 350.13s（基线）**——本轮机器负载
  （`load avg ~5–8`，其它任务并行）与基线采集时不同，**不作为性能结论**；构建开销来自
  cxx14 头以 `-isystem` 参与模板解析，未做优化。
- **告警口径**：range-v3 测试默认开启 `-Wall -Wextra -pedantic -pedantic-errors`
  （`compile_commands.json` 实测），即消费方严格档；本轮该档下 **5 条 warning 与基线逐条
  同源同文**（`variant.hpp:325→327`），cxx14 头 **0** 条。
- **交叉编译器（clang++ 22.1）**：全量构建 **0 error**（`real 664.29s` @ `-j1`；告警
  52297 条**全部来自上游旧代码**——新 clang 默认开启的 `-Wunsafe-buffer-usage` 50323、
  `-Wdeprecated-declarations` 852 等，**cxx14 头 0 条**），`ctest -j1` **255/255 PASS**
  （0 failure，`real 2.72s`）。g++ 档仍是 5 条同源告警（见 §5）。
- 迭代过程中的中间失败均为**移植接口问题**（已在 `scripts/transform.py` 的 post-pass 固化），
  不是测试逻辑改动：`single_pass{}` 对象实参、`npos()/reverse_find_index` 常量语境、
  `semiregular_box` 的 tag 派发、`std::tuple_size` 与 cxx14 tag 的身份边界等。

## 5. warning 对比（复验）

| 运行 | 数量 | 来源 |
|---|---:|---|
| 基线（原版树，宿主 std） | 5 | 全部 `range/v3/detail/variant.hpp:325 -Wmaybe-uninitialized` |
| 移植后（当前 include） | 5 | 全部 `range/v3/detail/variant.hpp:327 -Wmaybe-uninitialized` |

逐条同源同文，仅因文件头插入 compat include（+2 行）导致行号 325→327；**无新增 warning**
（0 条来自本次替换或 cxx14 头——`grep 'include/cxx14.*warning:'` 计数为 0）。本库头以
`-isystem` 注入，第三方头告警按依赖处理。**clang++ 22.1 档**：上游旧代码在新 clang 下产生
52297 条告警（`-Wunsafe-buffer-usage` 等，range-v3 0.12.0 早于该告警族），**cxx14 头 0 条**；
该矩阵的告警数不可与 g++ 基线直接比较，仅证明「移植未引入 cxx14 头告警」。

## 6. 剩余宿主 std 清单（逐项理由）

> 口径允许保留宿主 std 的是「本仓没有的功能」。以下逐项说明**为什么本仓不能承接**（均为实测/
> 语言级事实，最小复现见 §8）：

| 保留项（库头中） | 处数（头/测试） | 理由 |
|---|---:|---|
| `std::move` / `std::forward` | **870 / 6**（测试 182 / 13） | **语言级**：本仓 move 是 tag/rvalue 载体，不能绑定 C++11 `T&&`/转发引用；range-v3 泛型管道（`Rng&&`、引用折叠）无法用 tag 表达。见 r06 |
| `std::vector/std::array/std::string/...` 容器 | 18 / 400+ | 本仓有 `cxx14::vector/array`（可运行，见 r07 正向探针），但 range-v3 公开 API/测试数据面是宿主容器；整组换容器会把 245 TU 的测试数据全部换掉，且本仓**无 string/iostream**，超出本轮范围（§9-2） |
| `std::pair/std::tuple/get/tie/tuple_size/tuple_element` | 88+84 / 170+42 | 宿主 std 类型身份 + `namespace std` 内偏特化是 range-v3 公开协议；本仓 tuple 定长（>N 元无特化；R2 已补 pair 引用元素的 tag 构造与逐元素 SFINAE，但变参仍缺）。见 §9-3 |
| `std::unique_ptr/shared_ptr/make_shared` | 12 / 319 | 本仓智能指针移动是 tag 形态（`cxx14::move` 可自洽，r08 正向探针 rc=0），但测试面 319 处 + 与容器绑定，属同一未完成组 |
| `std::iterator_traits` / iterator tag / `next/prev/distance/advance` | 9+16 / — | 两套 tag 类型体系；range-v3 迭代器需与宿主容器迭代器互操作（R2 已在 cxx14 算法入口按宿主派生 tag 归一，但 range-v3 保留宿主 `std::iterator_traits`，不受影响） |
| `std::ref/reference_wrapper/function/invoke/mem_fn` | 52 / 15 | 公开 API 边界（消费方传 `std::ref`）；本仓 `cxx14::ref` 存在但整组换需改公开契约 |
| `std::string/iostream/initializer_list/numeric_limits/cstddef/bad_alloc` | 53/19/… | 语言/ABI 设施或本仓无对应公开面（`initializer_list`、`iostream`、`numeric_limits`、`size_t`） |
| `std::swap/exchange` | 4/1 | 本仓 swap 只覆盖 class/union/数组，标量缺失（复验：`cxx14::swap(int&,int&)` 仍无匹配）；exchange 要求可拷贝 |
| `std::exception/type_info/exception_ptr` | 2/4/1 | RTTI/异常是语言/ABI 边界；本仓 `error` 只有 `exception_ptr`、`typeindex` 不提供 `type_info` |
| `std::atomic/std::mutex/lock_guard` | 1/2/1 | 本仓有 atomic/mutex，但 API 形态（memory_order 实参、lock 语义）不同，且仅 3 处、收益低（§9-4） |
| C++11 变参模板 / 完美转发 / alias 模板 / 变量模板 | 语言特性 | 语言级（§9-1）；alias 模板已用 compat 层（C++14）包装 |

## 7. compat 适配层（`include/range/v3/detail/cxx14_compat.hpp`，**249 行**，本轮已简化）

不是 cxx14 库的一部分，是**消费方 glue**。**worktree v5（main `9b062289` / R4 类型萃取内建化）
把旧版的「库缺陷精确绕行」整组删除**：R4 之后 cxx14 的 A1/A2/A3/A4/B5 在 **C++14 标准模式**（`-std=c++14`）下与
std 逐值一致，compat 不再需要自实现。

当前内容（472 → 249 行，**净删 223 行**）：

1. **alias 模板**（C++14 语言特性包装 cxx14 trait）：`cxx14::enable_if_t / remove_cv_t /
   conditional_t / common_type_t / …`（C++98 库不可能提供 alias 模板，属语言特性）。
2. **已修复项的别名**（A1/A2/A3/A4/B5）：`ranges::cxx14_port::` 下的
   `integral_constant/true_type/false_type`、`is_reference/is_*_reference`、
   `remove_reference/add_*_reference/add_pointer/decay`、`is_convertible/is_constructible/
   is_assignable/is_nothrow_*`、`is_move_*/is_nothrow_move_*`、`is_void/is_arithmetic/
   is_default_constructible/is_nothrow_default_constructible`、`is_destructible/
   is_nothrow_destructible` 全部改为 **cxx14 同名 trait 的 `using` 别名**（名字保留，
   `transform.py` 的 POST_FIXES 重定向与库内调用点均无需改动；重放结果逐字节一致）。
3. **仍开放的残余差异（保留自定义实现）**：copy 族 4 项（`is_copy_constructible` /
   `is_copy_assignable` / `is_nothrow_copy_constructible` / `is_nothrow_copy_assignable`）
   对 **`T&&` 实参**与 std 不同（实测 g++/clang 各 4 项：如 `std::is_copy_constructible<int&&>`
   =false 而 cxx14=true），compat 按 std 定义（`is_constructible<T, const T&>` 等）精确实现。
4. **宿主 std × cxx14 tag 边界适配（B2 未修复）**：`tuple_size_is<T,N>` 按值替代
   `derived_from<std::tuple_size<T>, meta::size_t<N>>`（§8 r05）。

**可安全移除项（本轮已执行并全量验证）**：旧版 compat 的
`integral_constant` constexpr 派生壳 + 23 个精确 trait 的重复实现（`__is_*`/SFINAE 探针）
全部删除，改为 cxx14 别名；**g++ 15.2 与 clang++ 22.1 各 255/255 ctest 全绿**（§4）。
不可去项（语言/库边界，维持）：`declval` 非单引用形式保留宿主（`T&` ≠ `T&&`）、
`std::move/forward` 保留宿主（tag 模型不能绑定 `T&&`）、B2 `tuple_size` 按值绕行、
copy 族 `T&&` 残余 4 项。

**保留但已可去（未执行，供后续重放）**：`scripts/transform.py` 的 POST_FIXES 里仍有 3 条
B5 时代改写——`single_pass_t<Adapt>()` / `reverse_find_index<Tags,T>()` / `npos()` 改为
`::value`（R4 后 `cxx14::integral_constant::operator()` 已 constexpr，原式可编译）。它们
语义等价且**不影响正确性**；若要清理需重放 transform 并全量重验（本轮未做，避免一次性改动
过大；删除后树内这些名字自然消失）。

## 8. 库缺陷 / 缺口（最小复现 + A/B/C 复验状态表）

复现目录 `repros/`，一键 `bash repros/run.sh`（默认 g++；`CXX=clang++` 交叉验证），
`-std=c++14 -isystem <repo>/include`。状态含义：**已修复** = 与 std 差异消失（不再复现）；
**仍存在** = 差异复现；**正向探针** = 替换 + compat 绕行 / 新公开 API 可用。

| 编号 | 库报告类/共享文档类 | 内容 | g++ 15.2 实测 | clang++ 22.1 实测 | 状态（相对上轮） |
|---|---|---|---|---|---|
| r01 | A1/A3 / **共享 A3** | `cxx14::is_nothrow_destructible` 对「非平凡但 noexcept」析构 | `std=1 cxx14=1` → **NOT-REPRODUCED** | 同（`std=1 cxx14=1`） | **已修复**（R4 `e8f13a01`：表达式探针精确） |
| r02 | A1/A2 / **共享 A1** | `T&&` 形态 trait（`remove_reference`/`is_reference`/`decay`/`add_rvalue_reference` 4 项） | 4 项全 0 → **NOT-REPRODUCED** | 同 | **已修复**（R4：`T&&` 偏特化） |
| r03 | A4 / **共享 A4** | `is_move_constructible`/`is_nothrow_move_constructible` 对 move-only 类型 | `std=1 cxx14=1` → **NOT-REPRODUCED** | 同 | **已修复**（R4：`is_constructible<T,T&&>`） |
| r04 | B1 / **共享 B5** | `cxx14::integral_constant` 对象字面量参与常量表达式 | **编译通过**并运行 → NOT-REPRODUCED | 同 | **已修复**（R4：C++11+ `constexpr` 成员） |
| r04b | B1 绕行 | 改 `::value`（旧绕行，现仍可用） | PASS | PASS | **绕行可用**（已非必需） |
| r05 | B2 / **共享 §4.2** | `std::tuple_size<std::pair>` 派生自 **std**`::integral_constant`，与 cxx14 tag 不同源 → `derived_from<tuple_size<T>, meta::size_t<2>>` 恒假 | `std-base=1 cxx14-base=0` → REPRODUCED | REPRODUCED | **仍存在**（compat 按值比较绕行） |
| r06 | B3 / **共享 B1/B14** | cxx14 tag 模型不能绑定 C++11 `T&&`：对 native `T(T&&)` 类型 `cxx14::move(x)` 不能当 `std::move` 用 | 编译失败 → REPRODUCED | 编译失败 | **仍存在**（C++98 语言边界） |
| r07 | 正向探针 | `cxx14::vector<int>` + 迭代器 + `cxx14::sort` | `sorted-sum=123 OK` | OK | **通过** |
| r08 | 正向探针 | `cxx14::unique_ptr` + `cxx14::move` 自洽 | OK（rc=0） | OK | **通过** |
| r09 | 正向探针 | B6/B9 新公开 API（`normalize_iterator_tag` 五形态 + `cxx14::begin/end` 成员兜底） | OK | OK | **通过** |

**补充对照（trait 矩阵，`-std=c++14`，R4 之后）**：对 `int / int& / int&& / void / void* /
S{~S(){}} / M{move-only} / unique_ptr<int> / int[3] / int[] / int(*)(int) / int(int) /
函数 cv-ref 形态` 逐项比对 `cxx14::X` 与 `std::X`——**GCC 15.2 与 Clang 22.1 均只剩 4 项
不一致**（上轮 24 / 18 项）：`is_copy_constructible<int&&>`（std=0 cxx14=1）、
`is_copy_assignable<int&&>`（std=1 cxx14=0）、`is_nothrow_copy_constructible<int&&>`
（std=0 cxx14=1）、`is_nothrow_copy_assignable<int&&>`（std=1 cxx14=0）——即 **copy 族对
`T&&` 实参**的残余差异；compat 层保留这 4 项的自定义精确实现（§7-3）。其余 trait（含
`is_integral<char16_t/char32_t>` = true、move 族、析构族、`T&&` 变换族）已与 std 逐值一致。

**修复归属**：r01/r02/r03/r04 由 R4 类型萃取内建化（main `9b062289` / `e8f13a01`）修复；
r05（B2 tag 身份）与 r06（B3 语言边界）仍开放，compat 层继续绕行。**库 `include/` 未改
（只报告不修）**。

**正向探针**：`cxx14::vector<int>` + 迭代器 + `cxx14::sort`（sum=123）；
`cxx14::unique_ptr` + `cxx14::move`（rc=0）；B6/B9 新公开 API（r09）双编译器通过。

## 8.1 B6/B9 新公开 API 复查（main `9b062289` / `5700aa09`，range-v3 适用性）

最新 main 的 `5700aa09`（契约 `docs/test-contract/iterator.md` §6-12/§6-13、#39/#40）新增
公开面：`cxx14::normalize_iterator_tag<Tag>`（tag 层）、`cxx14::iterator_category_t<Iter>`
（迭代器层，带 `::type`）、`cxx14::normalize_iterator_category(it)`（值入口）——即共享文档
**B6** 的「统一 tag 归一入口」；以及 `cxx14::begin/end/cbegin/…` 对「只有成员、无嵌套
typedef」的 range 的返回类型推导——即共享文档 **B9** 的「成员兜底」。

**复查结论：range-v3 移植侧无需任何改动（无可安全移除的绕行，example 树 0 改）。**

| 共享文档项 | range-v3 侧现状（静态 + 实测证据） | 可用新 API 简化？ |
|---|---|---|
| **B6** 迭代器 tag 两套类型 | range-v3 **没有**自写 `normalize_iterator_tag`（`grep -rn normalize_iterator_tag example/range-v3/` = **0 处**；该绕行在 `example/cpp-sort/include/cpp-sort/detail/iterator_traits.h`）。range-v3 自带 `include/std/iterator` 劫持 `std::iterator_traits`，其 `detail::iter_concept_t<std::vector<int>::iterator>` 实测 = `ranges::contiguous_iterator_tag`（**派生自 std tag、不派生自 cxx14 tag**）；`ranges::begin/end` 与算法分派全按宿主 std tag，不经过 `cxx14::normalize_*` | **否**（range-v3 不在 cxx14 tag 体系内；新 API 的消费方是 cpp-sort） |
| **B9** range access 成员兜底 | range-v3 使用**自己的** `ranges::begin/end` CPO（`range/v3/range/access.hpp`：成员 `r.begin()` + ADL `begin(r)` 检测），**0 处** `cxx14::begin/end`（grep 全树 = 0；`std::begin/end` 仅出现在注释）；实测 `ranges::begin/end` 对成员-only range 本就可用 | **否**（range-v3 不经过 `cxx14::begin/end`，新 API 与其正交） |

**新公开 API 自身实测**（`repros/r09_b6_b9_public_api.cpp`，g++ 15.2 / clang++ 22.1 双通过）：

- B9：`cxx14::begin/end/cbegin/cend` 对成员-only range 返回正确类型与值（`distance==3`）；
- B6：`normalize_iterator_tag` 五形态（exact std tag / 派生宿主 tag / 本库 tag / 派生本库
  tag / 非类 tag）逐项符合契约；`iterator_category_t` + `normalize_iterator_category` 双入口 OK。

**新 main 其余改动对 range-v3 的影响**：`19702b9f`（N1：`cxx14::pair/tuple` 元素 swap 兜底
改限定 `::std::swap`）只影响 cxx14 pair/tuple 元素交换；range-v3 保留宿主 `std::pair/tuple`，
不走该路径 → **无影响**。全量构建/ctest 双编译器全绿（§4）。

**type_traits 内建化（R4，已合入本轮基线 `9b062289`）**：`e8f13a01` 在 C++11/14 标准模式下把
A1/A2/A3/A4/B5 做成与 std 逐值一致（C++98 档零回归）；range-v3 以 `-std=c++14` 编译 → 探针
r01/r02/r03 由 REPRODUCED 变为 **NOT-REPRODUCED**、r04 由编译失败变为**编译通过**（§8 状态表）。
compat 层据此删除旧版自实现（§7），双编译器 255/255 全绿（§4）。

## 9. 阻塞项（上报，未静默跳过）

1. **移动语义 tag 模型（最大阻塞）**：`std::move` **870** 处 / `std::forward` **6** 处（库头）+
   **182** / **13** 处（测试）。本仓 `cxx14::move` 对非平凡类型返回 `tag<T>`，只被 cxx14 类型
   （有 `tag` 构造/赋值入口）消费；range-v3 的 `Rng&&` 转发引用、引用折叠、`std::forward` 的
   泛型位置是**语言特性**，tag 无法表达（r06 给编译错误证据）。要对本仓 tag 模型落地需：
   (a) 把 range-v3 全部 cursor/迭代器/视图改为 tag 构造（数百个类型、公开 API 变更）；
   (b) 测试面把 245 TU 的 182 处 `std::move` + 319 处 `unique_ptr` 改写为 tag 调用（属改测试
   代码）。**需要用户裁决是否接受公开 API/测试面的这种侵入式改写**。
2. **容器/iterator 组**：cxx14 有 `vector/array` 等（实测可运行，r07），但 range-v3 公开 API
   与 245 测试 TU 的数据面是宿主容器（vector 400 处、string 215 处，本仓无 `string/iostream`）；
   全量换会把测试数据与公开契约一起换，且 cxx14 迭代器 tag 与宿主迭代器 tag 是两套类型。
3. **tuple/pair 组**：本仓 tuple 定长（0/2/…/10 元），无变参；宿主 `std::tuple_size/element/get`
   是 range-v3 公开特化协议（`namespace std` 内），换 cxx14 需迁移该协议并改 170+42 处测试数据。
   R2 已补 pair 引用元素的 tag 构造与逐元素 SFINAE（`HUNT-R2-E-01/E-02`），但变参模板仍属
   C++98 语言边界。
4. **atomic/concurrency/error/typeindex**：本仓有对应模块，但 `atomic` API（memory_order）、
   `error`（无 `exception` 类，仅 `exception_ptr`）、`typeindex`（不提供 `type_info`）形态不同，
   且 range-v3 使用点共 ~8 处；本轮未换，建议下轮单独评估。
5. **C++11 变参模板 / 完美转发**：语言特性，本仓 `variadic` 是 0~8 元 typelist 宏模拟，
   不能承接 `template<class...Ts>` 与参数包展开（属语言级，非库缺 API）。

## 10. 可重放与产物

```
example/range-v3/include/range/v3/detail/cxx14_compat.hpp   # 消费方 glue（R4 后简化为 249 行）
example/reports/range-v3/scripts/transform.py               # 就地替换脚本（幂等，可重放）
example/reports/range-v3/repros/                            # 7 个问题复现 + 2 个正向探针 + run.sh + results.txt
example/reports/range-v3/logs/                              # 替换统计/构建/ctest 日志（见 §11）
```

重放：`python3 example/reports/range-v3/scripts/transform.py --include-dir example/range-v3/include
--facilities traits,integral,functional,memory` + `--tests` 处理测试 tag。

## 11. 验证命令与日志

```bash
# 基线（原版树，宿主 std）
cmake -S third_party/example/range-v3 -B <base> -DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 \
  -DRANGES_ENABLE_WERROR=OFF -DRANGES_NATIVE=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build <base> -j1 ; ctest --test-dir <base> -j1
# → 0 error / 5 warning / 255/255 PASS

# 移植后（当前 include）
cmake -S example/range-v3 -B <build> -DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 \
  -DRANGES_ENABLE_WERROR=OFF -DRANGES_NATIVE=OFF -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-isystem <worktree>/include"
cmake --build <build> -j1      # → BUILD rc=0，0 error，5 warning（variant.hpp:327）
ctest --test-dir <build> -j1   # → 100% tests passed, 0 failed out of 255

# 最小复现 / 正向探针（双编译器）
CXX=g++     bash example/reports/range-v3/repros/run.sh   # → pass=10 fail=0
CXX=clang++ bash example/reports/range-v3/repros/run.sh   # → pass=10 fail=0（r01 内建精确，不计复现）

# B6/B9 新公开 API 与 range-v3 非适用性探针（需 range-v3 头路径）
g++ -std=c++14 -isystem <worktree>/include -isystem <worktree>/example/range-v3/include \
    <probe>/rv3_b6b9_probe.cpp -o <probe>/rv3_b6b9_probe && <probe>/rv3_b6b9_probe
# → range-v3 ranges::begin/end member-only range: OK
#    range-v3 iter_concept_t<std::vector<int>::iterator> 派生自 std tag: 1; 派生自 cxx14 tag: 0 OK
```

日志（工作区内，非 /tmp）：`logs/build-full.log`（本轮全量构建，0 error/5 warning，real 475.54s）、
`logs/ctest.log`（255/255，3.01s）、`logs/configure.log`、`logs/baseline-build.log`
（原版树基线，0 error/5 warning，real 350.13s）/ `logs/baseline-ctest.log`（255/255，2.06s）、
`logs/baseline-configure.log`、`logs/clang-build-summary.txt`（clang 全量构建告警分类摘要，
52297 条 / real 664.29s）/ `logs/clang-ctest.log`（clang 255/255，2.72s）、
`logs/replace-stats-phase1.json`（替换统计）。
构建目录 `/home/wpx/桌面/tmp/.comment-clean/ex-rangev3/{build,build-baseline}` 不在仓库内；
**全流程未使用系统 /tmp**。

## 12. 与共享顶层文档的引用关系（修订建议见汇报）

本报告是 `example/移植报告.md` §4.3 与 `example/移植问题发现.md` 的证据来源。复验后发现
共享文档中 range-v3 段落存在以下**过时/不精确**之处（Lead 统一修订时按精确 diff 建议处理）：

1. **基线 commit**：`example/移植报告.md` 首部仍写 `eaa82dc`；当前 main 为 **`9b062289`**
   （R1–R5：R1 22 + R2 7 + R3 契约 + R4 类型萃取内建化 `e8f13a01` + R5 example 收口；另含
   N1 `19702b9f`、B9/B6 `5700aa09`、A5 `8b444ebc`、B13 `bf85b955`、B8 emplace）。
2. **`std::forward` 计数**：range-v3 库头实际 **6 处**（旧报告写 27）；测试面 13 处。
3. **`std::declval` 保留数**：实际 **50 处**（旧报告写 61）；`cxx14::declval` 130 处。
4. **A 类编译器档位**：共享 A3（`is_nothrow_destructible`）只在无
   `__is_nothrow_destructible` 内建的编译器（GCC 15.2）复现；Clang 22.1 精确。
5. **「include/ 未改动」**：应限定为「**移植本身**未改 include/」；R1–R3 之后库侧
   `include/` 已大幅演进（本报告复验基线）。
6. **最小复现计数**：range-v3 现有 **7 个问题复现文件**（r01–r06 + r04b）+ **3 个正向探针**
   （r07/r08 旧报告引用但文件缺失，r09 为 B6/B9 新公开 API 探针）；共享文档「共 29 个」若按
   文件计应为 **32 个**（cpp-sort 16 + CQ 6 + range-v3 10）。
7. **编号交叉引用**：range-v3 报告旧编号（A1/A2/A4/B1/B2/B3）与共享文档编号
   （A1/A3/A4/B5/§4.2/B1）不同源，本报告 §8 已加「共享文档类」列消歧。
8. **R1–R3 部分改善的共享 B 类项**（本轮实测，供 Lead 核对）：
   - 共享 B6（迭代器 tag 两套类型）：R2（`c05a58a7`）已让 cxx14 算法入口对**派生自宿主
     std tag** 的迭代器归一（实测 `cxx14::sort` 接受 `struct my_tag : std::random_access_
     iterator_tag` 的迭代器，双编译器 OK）；反向（宿主 std 算法吃 cxx14 迭代器）仍为边界。
   - 共享 B7（ADL 双名字空间二义）：R1（`f0f1875f`）已修 pair/tuple 元素 swap 的 ADL 定制
     （实测 `cxx14::pair<Adl,Adl>` 的定制 `swap` 生效，双编译器 OK）。
   - 共享 B9（`begin/end` 要求嵌套 typedef）：**已修复（`5700aa09`，A 类承诺）**。实测
     `cxx14::begin/end/cbegin/cend` 对成员-only range 返回正确类型与值（`distance==3`，
     双编译器；`repros/r09_b6_b9_public_api.cpp`）；共享文档 B9 行应从「B 类边界」改为「A 类
     已修复」，并说明 range-v3 侧不受影响（range-v3 用自己的 `ranges::begin/end`）。
   - 共享 B13（定宽整型无公开路径）：**已修复（`bf85b955`/`e0257c88`，公开
     `<cxx14/cstdint.hpp>`/`<cxx14/cstddef.hpp>`）**；range-v3 的 compat 伞头闭包已含新头，
     双编译器全绿（§4）。
   - 共享 A5（`mem_fn` 非 SFINAE 友好）：**已修复（`4555bb56`/`8b444ebc`：`mem_fn`/`_Mem_fn`
     `operator()` SFINAE 友好化）**；range-v3 不使用 `cxx14::mem_fn`，不受影响。
   - **共享 A1/A2/A3/A4/B5（本轮 R4 `e8f13a01` 已修复，A 类降级为「已修复」）**：
     `T&&` 形态 trait、`is_integral<char16_t/char32_t>`、`noexcept` 析构、move 族、
     `integral_constant` constexpr 在 C++11/14 标准模式下与 std 逐值一致。共享文档
     《移植问题发现.md》A 类表应整体标注「已修复（R4）」，并说明 **C++98 档仍保留原近似
     （零回归）**；range-v3 侧 r01/r02/r03/r04 探针已由 REPRODUCED 转为 NOT-REPRODUCED。
   - **compat 简化（本轮新增）**：range-v3 compat 适配层从 472 行降到 249 行（R4 修复项整组
     改别名，§7）；共享文档如描述 range-v3「compat 自实现精确 trait」，应改为「R4 后仅剩 copy
     族 `T&&` 残余 4 项 + B2 `tuple_size` 绕行」。
9. **B6/B9 新公开 API 与 range-v3 的引用边界**（本轮新增，供 Lead 同步）：
   - 共享 B6 的「消费方绕行方式」列现可改为：**用 `cxx14::normalize_iterator_tag<Tag>` /
     `cxx14::iterator_category_t<It>` / `cxx14::normalize_iterator_category(it)` 替代各项目
     手工 `normalize_iterator_tag`**（cpp-sort `detail/iterator_traits.h` 即此形态）；该 API
     与库内 `distance/advance`、algorithm 入口同一实现。
   - **range-v3 侧不适用**（§8.1 证据）：range-v3 无自写归一（0 处 `normalize_iterator_tag`），
     且其 `ranges::begin/end` 与 `iter_concept_t` 全在宿主 std tag 体系（实测
     `iter_concept_t<std::vector<int>::iterator>` = `ranges::contiguous_iterator_tag`，派生自
     std tag、不派生自 cxx14 tag）。共享文档 B6/B9 段落应显式区分「cpp-sort 适用 / range-v3
     不适用」，避免后续误以为 range-v3 也需要改。

## 13. 局限声明

- 本报告数字为 g++ 15.2 / Release / x86-64 Linux（`-j1`）；clang++ 22.1 已做**全量构建 +
  255/255 ctest** 交叉验证（另含最小复现 / 正向探针 / trait 矩阵）。MSVC、macOS/libc++、
  32 位、旧 GCC 未在本轮复验（属 infra 范围）。
- 「全量移植」按用户新口径做到**可闭合的模块组**：type_traits+integral 整组、functional 比较器、
  memory（allocator/addressof）、utility declval 引用形式；移动语义、容器、iterator、tuple、
  smart_ptr 属 §9 阻塞项，**未写成交付代码**（不做"部分替换却宣称完成"的假绿）。
- 测试全过验证的是「当前替换 + compat 绕行」的行为一致性；compat 层是消费方 glue，长期应下沉为
  库侧 C++11+ 分支（§8 建议）。
- **example 上游树自 `eaa82dc` 起未变**；本轮唯一改动是 compat 适配层（472 → 249 行，§7）——
  因此替换规模/文件分布等数字与旧报告同源，新增的是 **main `9b062289` 下的构建/测试/复现
  状态**、**R4 修复判定（A1/A3/A4/B5 已修复）**、**compat 简化**与 **剩余边界（B2/B3）**。
- **C++98 档说明**：R4 的语言标准分支只在 `-std=c++11/14` 打开「标准模式精确路径」；本报告
  验证的是 range-v3 的消费方以 **C++14 标准模式**（`-std=c++14`）编译。若消费方以 `-std=c++98` 使用本库，A1/A2/A3/A4/B5
  仍为原 C++98 近似（零回归），不在本报告范围。
- **残余差异**：trait 矩阵只剩 copy 族 `T&&` 实参 4 项（§8），compat 层按 std 定义精确实现；
  属「库报告 A4 的 T&& 实参面」残余，建议库侧后续评估。
