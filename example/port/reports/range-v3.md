# range-v3 0.12.0 → cxx14_on_cxx98 功能模块移植验证报告

- 任务：**task-5**（`port-range-v3`）
- 项目：**range-v3 0.12.0**（C++14 基线，header-only，`test/` 245 个测试 TU）
- 基线 pin：tag **0.12.0** / commit **a81477931**（基线为独立 clone，见 §1 的基线缺失说明）
- 移植副本：worktree `_wt/example-range-v3`（分支 `example/range-v3`）下的 `example/range-v3`
- 本库：`cxx14_on_cxx98`（`#include <cxx14/...>`；头文件 `/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/include`）
- 验证口径：**消费方（range-v3 自身 test/）继续用 `-std=c++14` 编译**；只把 range-v3 **库头**（`include/`，含 vendored 的 `meta/`、`concepts/`）里本库覆盖的**功能模块** std 设施替换为 `cxx14::`
- 纪律：未修改本库 `include/`（本报告发现的 A 类缺陷由 lead 在主仓修复，见 §7）、未修改测试逻辑、未 `git commit`、未改主工作树

## 0. 结论摘要

| 指标 | 基线（宿主 std） | 移植后（cxx14） |
|---|---|---|
| 配置 + 全量构建（g++ 15.2，`-std=c++14`，Release `-O3 -Ofast`） | 通过 | **通过** |
| 编译 error | 0 | **0** |
| 编译 warning（256 个构建目标 / 245 个测试 TU） | 5 | **5（与基线逐条同源同文，行号 325→327）** |
| `ctest` | **255/255 通过** | **255/255 通过**（0 失败、无静默跳过） |
| 替换规模 | — | **63 / 317 个头文件，414 处** std 设施 → `cxx14::`；63 行 `<cxx14/cxx14.hpp>` |
| patch | — | 63 文件 **+517 / −391**（3434 行）；`patch -p2` 从基线重放**逐字节一致** |

**结论**：range-v3 0.12.0 在「消费方继续 C++14 编译、只替换功能模块」的口径下移植成功——
`type_traits` 家族（含 `is_nothrow_*` 高频项）、`declval`（引用形式）、`addressof`、
`allocator`、`functional` 比较器等共 **414 处**替换为 `cxx14::`，**全量 255/255 测试通过、
0 编译 error、0 新增告警**，与基线行为一致。

本轮移植的**真实收获**（本库缺陷/缺口，全部附最小复现 `logs/range-v3/repros/`）：
1. **A 类，已修复**（本移植发现 → lead 主仓修复）：`cxx14::declval` 未声明 `noexcept`
   （commit `e2b5b94`）、`is_nothrow_move_constructible/assignable` 对 move-only 类型误判
   false（commit `5a3d849`）。前者直接导致 range-v3 `test/view/zip.cpp` 两条
   `static_assert(noexcept(iter_move(it)))` 失败。
2. **A 类，已修复（v8.3.1，commit `cadd60b`）**：`is_nothrow_destructible` 对
   「非平凡但 noexcept」析构判 false（r01）；**右值引用类型形态**（`T&&`）的 trait
   覆盖缺失（r02，8 条差异）。修复后 r01/r02 均 PASS；C++98 口径逐字不变。
3. 其余 9 项为 C++98/类型身份**语义边界（B）**与**缺 API（C）**，逐条见 §6/§7。

## 1. 基线、环境与一个风险事件

| 项 | 值 |
|---|---|
| 基线 | 独立 clone @ `a81477931`（release 0.12.0） |
| 主编译器 | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0` |
| CMake | 4.2.3 |
| 构建类型 | Release（range-v3 测试默认 `-O3 -Ofast -DNDEBUG -pedantic-errors`） |
| 标准 | `-std=c++14`（range-v3 测试 `RANGES_CXX_STD=14`） |
| 本库注入 | `-DCMAKE_CXX_FLAGS="-isystem <repo>/include"`（第三方头按系统头处理） |
| 构建目录 | `/tmp/rv3-range-v3-build`（不入库） |

**风险事件（已解决，记录备查）**：`example/range-v3` 是 `.gitignore` 的独立 clone，迁移到独立
worktree 后，主仓 `example/range-v3` 基线目录被**并发发布会话清理**（11:06 前后消失）。
本交付的 `transform.py` / `make-patch.sh` 已内置**基线自恢复**：移植副本自带 `range-v3/.git`
（HEAD=`a81477931`），脚本用 `git archive HEAD` 逐字节重建 0.12.0 基线，因此
`transform.py --clean` 与 patch 生成/重放**不依赖主仓基线目录**，可离线复现（已实测重放一致）。

基线数据（迁移前在主仓构建，日志 `logs/range-v3/rv3-baseline-*.log`）：
配置通过、**0 error / 5 warning**、`ctest` **255/255 PASS**。

## 2. 替换原则（用户口径）

- **替换**（本库覆盖的功能模块）：`type_traits` 家族（类别/变换/关系 trait）、`declval`、
  `addressof`、`allocator/allocator_traits`、`functional` 比较器/算术函数对象、
  以及 `integral_constant/true_type/false_type`（实际因边界回退，见 §6）。
- **保持宿主 std**（移动语义与语言设施）：`std::move/std::forward`（本库返回 tag 载体，
  C++14 的 `T&&` 不消费）、可变参数模板、`initializer_list`、`swap/exchange`、
  `string/iostream`、容器（测试数据）、`iterator tag/iterator_traits`、`pair/tuple/get`、
  `numeric_limits/bad_alloc`、`std::ref/reference_wrapper/function/invoke`。
- **允许的源码级改写**：`std::is_X<T>()`（函数式转换，常量表达式语境）→
  `cxx14::is_X<T>::value`；`std::declval<T&>()`（左值引用形式）→ `cxx14::declval<T&>()`；
  `*_t`/`*_v` alias **不做自动重写**（见 §6 D11）。
- 头文件在本库缺失/不收敛时**定向回退宿主 std**，逐条登记（§6），不做“静默跳过”。

## 3. 替换统计

统计口径：`include/**/*.hpp|*.h`（317 个），**代码区**（注释/字符串/字符字面量已遮蔽）
的整词 `std::<name>` 计数；`namespace std { ... }` 区（range-v3 对 `std::tuple_size` /
`std::tuple_element` / `std::hash` 的偏特化）不替换。逐文件明细见
`logs/range-v3/replace-stats.json`。

### 3.1 设施 → 替换处数（合计 414）

| 设施 | 处数 | 设施 | 处数 |
|---|---:|---|---:|
| `std::declval`（引用形式） | 128 | `std::is_nothrow_constructible` | 65 |
| `std::addressof` | 28 | `std::is_nothrow_assignable` | 22 |
| `std::is_object` | 18 | `std::allocator` | 13 |
| `std::is_integral` | 12 | `std::remove_cv` | 11 |
| `std::is_nothrow_default_constructible` | 11 | `std::is_assignable` | 10 |
| `std::is_signed` | 9 | `std::is_pointer` | 9 |
| `std::underlying_type` | 7 | `std::enable_if` | 5 |
| `std::less` | 5 | `std::common_type` | 4 |
| `std::is_same` | 4 | `std::equal_to` | 4 |
| `std::is_copy_assignable` | 4 | `std::is_convertible` | 3 |
| `std::is_trivially_destructible` | 3 | `std::make_unsigned` | 3 |
| `std::is_empty` | 3 | `std::conditional` | 2 |
| `std::is_base_of` | 2 | `std::is_array` | 2 |
| `std::remove_const` | 2 | `std::is_scalar` | 2 |
| `std::is_copy_constructible` | 2 | `std::is_nothrow_copy_assignable` | 2 |
| `std::is_nothrow_move_assignable` | 2 | `std::is_arithmetic` | 2 |
| `std::add_const` / `is_constructible` / `make_signed` / `remove_pointer` / `is_class` / `is_floating_point` / `is_move_assignable` | 各 1 | `is_trivially_*`（7 个名） | 各 1 |

- 另：**63 个被改头文件各插入 1 行** `#include <cxx14/cxx14.hpp>`（合计 63 行）。
- 回退/保留清单：12 个 trait 名称 + `integral_constant` 组（§6）；`TAG_HOST` 5 个 tag 身份 trait。

### 3.2 被替换文件分布（63）

| 目录 | 文件数 |
|---|---:|
| `include/range/v3/view/**` | 22 |
| `include/range/v3/utility/**` | 11 |
| `include/range/v3/iterator/**` | 9 |
| `include/range/v3/range/**` | 4 |
| `include/range/v3/detail/**` | 3 |
| `include/concepts/**` | 3 |
| `include/range/v3/functional/**` | 2 |
| `include/range/v3/action/**` | 2 |
| `include/range/v3`（`range_fwd.hpp` 等） | 2 |
| `include/meta/**`（vendored meta） | 2 |
| `include/std/detail` / `experimental/utility` / `algorithm` | 各 1 |
| **合计** | **63** |

替换最集中的文件：`view/adaptor.hpp`(62)、`utility/common_tuple.hpp`(55)、
`meta/meta.hpp`(31)、`detail/variant.hpp`(26)、`utility/optional.hpp`(25)、
`iterator/basic_iterator.hpp`(15)、`utility/semiregular_box.hpp`(15)。

### 3.3 可复现性

`logs/range-v3/replace-stats.json` 的 `rolled_back` / `tag_host` / `upstream_fixed` 字段
记录了每条回退原因。`transform.py --clean` 从基线（内置 git clone `HEAD`）重放后，
`include/` 树的 **md5 清单逐字节一致**（已实测：重放前后 319 个文件 md5 相同）。

## 4. 构建

```bash
# 一键（交付脚本）：
cd _wt/example-range-v3
bash example/port/scripts/range-v3/build.sh --clean -a
# 等价手动：
cmake -S example/range-v3 -B /tmp/rv3-range-v3-build \
  -DRANGE_V3_TESTS=ON -DRANGES_CXX_STD=14 -DRANGES_ENABLE_WERROR=OFF \
  -DRANGES_NATIVE=OFF -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-isystem /home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/include"
cmake --build /tmp/rv3-range-v3-build -j6
ctest --test-dir /tmp/rv3-range-v3-build -j8 --output-on-failure
```

结果（`logs/range-v3/{configure,build,ctest}.log`）：

- 配置：通过（Boost 缺失警告属 range-v3 可选依赖探测，不影响测试）。
- 构建：**256 个目标 / 245 个测试 TU 全部编译链接成功，0 error**；日志中
  `error:` 计数 **0**。
- 告警：**5 条**，与基线**逐条同源同文**——全部是
  `range/v3/detail/variant.hpp -Wmaybe-uninitialized`（基线 `:325`，移植后 `:327`，因文件头
  插入 1 行伞头 + 空行导致行号偏移 2）。**没有新增任何来自 range-v3 或本次替换的告警**。
  本库头以 `-isystem` 注入，其自身告警按第三方依赖处理（不计入消费方；与 cpp-sort 报告 §3.4 口径一致）。
- 构建耗时：clean 全量约 2 分钟（`-j6`；模板实例化较重）。

## 5. 测试

| 运行 | 命令 | 用例数 | 通过 | 失败 |
|---|---|---:|---:|---:|
| 基线（未改动） | `ctest --test-dir <baseline build> -j8` | 255 | 255 | 0 |
| 移植后 | `ctest --test-dir /tmp/rv3-range-v3-build -j8 --output-on-failure` | 255 | **255** | **0** |

- 移植日志：`logs/range-v3/ctest.log`（`100% tests passed, 0 tests failed out of 255`，0.74 s）；
  基线日志：`logs/range-v3/rv3-baseline-ctest.log`（255/255）。
- 覆盖：245 个测试 TU 包含 algorithm/action/iterator/functional/numeric/range/utility/view/
  experimental 全目录 + 10 个回归/示例测试；**没有“静默跳过”的用例**。
- 迭代过程中的唯一真实测试失败是 `test/view/zip.cpp` 的 2 条
  `static_assert(noexcept(iter_move(it)))`，根因为本库 `declval` 缺 `noexcept`（A 类，已由
  lead 修复 `e2b5b94` 后通过），不是移植引入的语义错误。

## 6. 替换尝试与失败归因（逐条）

“失败/回退”指：把该设施整体替换为 `cxx14::` 后，range-v3 测试 TU 编译失败或测试断言失败，
因而保留宿主 std（或改写为 `::value`）。最小复现见 `logs/range-v3/repros/`（`bash run.sh`）。

| # | 尝试替换 | 处置 | 归因 | 复现/证据 |
|---|---|---|---|---|
| 1 | `std::move` / `std::forward` | **保留宿主** | **B**：移动语义；`cxx14::move` 返回 `tag<T>` 载体，不能绑定 `T&&`。用户口径明确要求保留 | r09、cpp-sort 报告 D7 |
| 2 | `integral_constant/true_type/false_type`（209 处） | **整组回退** | **B**：cxx14 的转换运算符/`operator()` 非 constexpr；range-v3 的 `meta::bool_` 以其为基类并参与 `requires` 常量语境。实测 **2501 error / 102 个 TU** | r06、`trial-integral-group.summary.txt` |
| 3 | tag 派发类 trait（`is_void`、`is_lvalue_reference`、`is_default_constructible`、`is_nothrow_move_constructible`、`is_nothrow_copy_constructible`） | **保留宿主**（`TAG_HOST`） | **B（类型身份）**：range-v3 把 trait **实例**当 tag 传给只收 `std::true_type/std::false_type` 的私有重载；cxx14 trait 与 std tag 非同型 → 分派失配（`scope_exit`、`compose`、`semiregular_box`、`view/all`、`counted_iterator` 命中） | r07 |
| 4 | 右值引用形态 trait：`decay`、`remove_reference`、`is_reference`、`is_rvalue_reference`、`is_function`、`add_lvalue_reference`、`add_rvalue_reference`、`add_pointer` | **回退** | **A（本库缺陷）**：对 `T&&` 与 std 不一致（`decay<int&&>` 仍为 `int&&`、`is_reference<int&&>`=false、`is_function<int&&>`=true…），见 §7 A2 | r02 |
| 5 | `is_nothrow_destructible` | **回退** | **A（本库缺陷）**：非平凡但 noexcept 的析构判 false（GCC 无 `__is_nothrow_destructible` 内建，走 `__has_trivial_destructor` 近似）→ range-v3 `destructible` 概念判假 | r01 |
| 6 | `is_move_constructible` / `is_move_assignable` | **回退** | **B**：C++98“移动即拷贝”近似，对 move-only 类型判 false（range-v3 `movable<Int>` 概念断言失败） | r08 |
| 7 | `unique_ptr` / `make_unique` / `shared_ptr`（12+2 处） | **回退** | **B（移动 tag 边界）**：`cxx14::unique_ptr` 移动入口是 `tag` 载体，`std::move` 不消费；`make_unique` 返回 `rvalue<unique_ptr<T>>` 载体。实测 **86 error / 2 个 TU**（`view/any_view.cpp`、`view/conversion.cpp`） | r09、`trial-smartptr-group.summary.txt` |
| 8 | `pair` / `tuple` / `get` / `tuple_size` / `tuple_element`（约 210 处） | **保留宿主** | **B/C**：两套类型身份；range-v3 在 `namespace std` 里为自身类型特化 `tuple_size/tuple_element`、测试以 `std::pair/tuple` 为元素；`cxx14::get` 不接受 std 类型、无互操作偏特化 | r10、r14 |
| 9 | `iterator_traits` / 迭代器 tag / `next/prev/distance/advance` | **保留宿主** | **B（类型身份）**：`cxx14::iterator_traits<T*>::iterator_category` 是 cxx14 tag，与宿主 std tag 两套类型；range-v3 按 std tag 分派 | r12 |
| 10 | `ref` / `reference_wrapper` / `function` / `invoke` / `mem_fn` | **保留宿主** | **B（类型身份/边界）**：range-v3 的 invoke/reference_wrapper 是公开 API 边界（消费方传 `std::ref`），两套类型不互通 | — |
| 11 | alias 模板（`enable_if_t`/`is_same_v`/`decay_t`…，约 70 处） | **保留宿主**；**bool 谓词**的 `Trait<...>()` 改写为 `::value` | **C（缺 API）**：C++98 无 alias/变量模板。自动 alias 重写做过尝试但**灾难性失败**（145522 error：range-v3 的 `CPP_template` 宏把 `enable_if` 当宏实参拼接，插入 `typename ...::type` 破坏 requires 展开） | r11、`trial-alias-rewrite.summary.txt` |
| 12 | `allocator` / `allocator_traits`（13 处） | **已替换** | 通过（meta 的 `std_*` 容器别名默认分配器实参） | r13（正向） |
| 13 | `declval` 引用形式（128 处） | **已替换** | 精确等价（`T&` 返回类型相同）；曾因缺 noexcept 回退，A 类修复（e2b5b94）后启用 | r03 |
| 14 | `functional` 比较器（`less/equal_to` 等，9 处） | **已替换** | 通过；当前库 `less<>` 已有 `= void` 默认实参（早期 cpp-sort 报告的缺口已修复） | §6 D9 |
| 15 | `integer_sequence/index_sequence/make_index_sequence`（meta） | **保留宿主** | **B/C**：cxx14 无 `integer_sequence` 公开面（meta 的 C++11 辅助类型） | — |

## 7. 本库接口缺陷 / 缺口清单（A / B / C）

> 未修改本库 `include/`；以下均为消费方视角，最小复现见 `logs/range-v3/repros/`
> （编译命令：`g++ -std=c++14 -isystem <repo>/include -fsyntax-only <file>`）。
>
> **v8.3.1 收口状态**：A1–A5 已全部修复（`e2b5e94`/`5a3d849`/`cadd60b`），r01–r05
> 现 PASS；B/C 边界与筛选理由见 [`triage-v8.3.1.md`](triage-v8.3.1.md)。

### A 类：真实缺陷 / 覆盖缺口（行为与 std 不同）

**A1（已修复，v8.3.1，commit `cadd60b`）`is_nothrow_destructible` 对「非平凡但 noexcept」的析构判 false**（r01）
- 实测：`struct S { ~S() {} };` → `std::is_nothrow_destructible<S>::value = 1`，
  `cxx14::... = 0`。GCC 无 `__is_nothrow_destructible`，cxx14 走
  `__has_trivial_destructor` 近似。
- 影响：C++14 消费方的 `destructible` 类概念/异常安全分派失真；本次导致 range-v3
  `box` 构造 SFINAE 失败（`view/remove_if`）。
- 建议：`#if __cplusplus >= 201103L` 时用 `noexcept(declval<T&>().~T())` 探针（C++11+
  可直接写 noexcept 表达式）或探测内建；C++98 口径保持现近似。
- **修复（v8.3.1，`cadd60b`，A9）**：改为析构表达式 SFINAE 探针（非平凡但 noexcept
  判 true、私有析构判 false）；r01 现 PASS。

**A2（已修复，v8.3.1，commit `cadd60b`）右值引用类型形态的 trait 覆盖缺失**（r02）
- `remove_reference<int&&>` 返回 `int&&`（std: `int`）→ 连带 `decay<int&&>` 错误；
  `is_reference/is_rvalue_reference<int&&>` = false（std: true）；
  `is_function<int&&>` = true（std: false）；`add_lvalue_reference/add_pointer<int&&>`
  与 `add_rvalue_reference<int>`（返回 `int&`，std: `int&&`）与 std 不一致。
- 影响：任何以 C++11+ 编译本库头的消费方，只要把 `T&&`（转发引用实参、`decltype` 结果）
  喂给这些 trait 就会得到与 std 不同的判定；本次导致 `concepts::common_type` 产出
  `unsigned long&&`（`range/v3/range/conversion.hpp` 编译失败）。
- 建议：全部 `remove_* / add_* / decay / is_*reference / is_function` 增加
  `#if __cplusplus >= 201103L` 的 `T&&` 偏特化（C++98 构建不可见，零回归）。
- **修复（v8.3.1，`cadd60b`，A8）**：按建议补齐（含引用折叠与 abominable function）；
  r02 现 PASS，8 条 MISMATCH 清零。

**A3（已修复，本移植发现）`cxx14::declval` 未声明 noexcept**
- 主仓 commit **`e2b5b94`**（C++11+ `declval() noexcept`；C++98 `throw()`）。
- 证据：`static_assert(noexcept(cxx14::declval<int&>()))` 修复前失败；直接导致
  range-v3 `zip.cpp` 的两条 `noexcept(iter_move(it))` 断言失败（`iter_move/invoke`
  链路大量 `noexcept(...declval...)`）。复现 r03（现已 PASS）。

**A4（已修复，本移植发现）`is_nothrow_move_constructible/is_nothrow_move_assignable`
对 move-only 类型误判 false**
- 主仓 commit **`5a3d849`**（C++11+ 按 `T&&` 判定）。
- 证据：`cxx14::is_nothrow_move_constructible<std::unique_ptr<int>>` 修复前 = 0（std = 1）。复现 r05（现已 PASS）。

**A5（已修复，来自 cpp-sort 移植）`is_integral/is_signed/is_unsigned` 不覆盖
`char16_t/char32_t`**
- 主仓 commit **`5a3d849`** 一并在 C++11+ 补齐。复现 r04（现已 PASS）。

### B 类：C++98 语言 / 类型身份边界（不是移植 bug，登记备查）

- **B1 `integral_constant` 非 constexpr**：转换运算符/`operator()` 在 C++98 语法下无法
  constexpr → 不能替换依赖常量表达式的集成器（range-v3 `meta`）。复现 r06。
- **B2 tag 类型身份**：cxx14 trait 派生自 `cxx14::integral_constant`，与宿主
  `std::true_type/false_type` 不是同一类型 → 不能用于跨库 tag 分派。复现 r07。
- **B3 move-only 近似**：`is_move_constructible/is_move_assignable` “移动即拷贝”近似。
  复现 r08。
- **B4 智能指针 tag 移动**：`unique_ptr/shared_ptr` 的移动/工厂返回形态与 C++14 不互操作。
  复现 r09。
- **B5 pair/tuple/iterator_traits/tag 类型身份**：两套类型，不支持双向互操作；
  range-v3 在 `namespace std` 内特化/按 std tag 分派。复现 r10、r12。
- **B6 swap/exchange 边界**（沿用 cpp-sort 结论，本移植未替换）：`cxx14::swap` 只覆盖
  class/union/数组；`exchange` 按值要求可拷贝。
- **B7 `declval` 的非引用形式**：`declval<T>()` 返回 `T&`（std 为 `T&&`），会改变
  rvalue-qualified 分派；本移植只替换**引用形式**（精确等价）。

### C 类：缺 API（本库未提供，不作为移植失败）

- **C1 无 alias 模板 / 变量模板**：`enable_if_t/decay_t/is_same_v/...` 不存在；C++14 消费方
  须改写为 `typename cxx14::X<...>::type` / `cxx14::X<...>::value`。复现 r11。
- **C2 无 tuple 互操作**：`std::tuple_size/tuple_element/get` 对 `cxx14::pair/tuple`
  无偏特化，`cxx14::get` 也不接受宿主 std 类型。复现 r14。
- **C3 无 `integer_sequence/index_sequence/make_index_sequence`**（meta 使用的 C++11 辅助类型）。
- **C4 `less<>`/透明比较器**：当前库已具备 `= void` 默认实参（早期报告的缺口已修复），
  非本次缺口（r14 旧样例已改为 C2）。

## 8. 复现命令

```bash
# 目录
WT=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98/_wt/example-range-v3
REPO=/home/wpx/桌面/tmp/main-project/cxx14-on-cxx98

# 1) 从基线重放 transform（内置基线自恢复：用 example/range-v3/.git HEAD=a81477931）
cd $WT/example
python3 port/scripts/range-v3/transform.py --clean
#   可选设施：--facility {traits,functional,declval,allocator,algorithm,iterator,integral,
#                        smartptr}；默认 traits+functional+declval+allocator；
#   --declval-rewrite（默认开）/--no-declval；--alias（自动 alias 重写，实测不可行）

# 2) 构建 + ctest（脚本）
cd $WT
bash example/port/scripts/range-v3/build.sh --clean -a

# 3) 生成 patch + 重放校验（63 文件、+517/−391，patch -p2 逐字节一致）
bash example/port/scripts/range-v3/make-patch.sh
#   手动重放：
#   mkdir -p /tmp/replay && cd /tmp/replay && git -C $WT/example/range-v3 archive HEAD | tar x
#   mv include range-v3_include 2>/dev/null; ...
#   等价：cd <0.12.0 基线>/ && patch -p2 < $WT/example/port/patches/range-v3/0001-*.patch

# 4) 最小复现
cd $WT/example/port/logs/range-v3/repros && bash run.sh
```

## 9. 产物清单

| 产物 | 路径 |
|---|---|
| patch（相对基线，`patch -p2` 可重放） | `example/port/patches/range-v3/0001-functional-modules-to-cxx14.patch` |
| 本报告 | `example/port/reports/range-v3.md` |
| 变换脚本（可重放，含基线自恢复） | `example/port/scripts/range-v3/transform.py` |
| 构建/测试脚本 | `example/port/scripts/range-v3/build.sh` |
| patch 生成 + 重放校验脚本 | `example/port/scripts/range-v3/make-patch.sh` |
| 最终构建日志（0 error / 5 warning，同基线） | `example/port/logs/range-v3/build.log` |
| 最终 ctest 日志（255/255） | `example/port/logs/range-v3/ctest.log` |
| 配置日志 | `example/port/logs/range-v3/configure.log` |
| 基线构建/测试日志 | `example/port/logs/range-v3/rv3-baseline-{cfg,build,ctest}.log` |
| 替换统计（逐文件/逐设施/回退原因） | `example/port/logs/range-v3/replace-stats.json` |
| 最小复现 + 结果 | `example/port/logs/range-v3/repros/`（`README.md`、`run.sh`、`results.txt`） |
| 失败尝试证据摘要 | `example/port/logs/range-v3/trial-*.summary.txt` |

## 10. 结论与建议

1. **可行性**：range-v3 0.12.0 在保持 C++14 消费方编译的前提下，可将库头的
   **type_traits 家族、`declval`（引用形式）、`addressof`、`allocator`、`functional` 比较器**
   共 **414 处**替换为 `cxx14::`，全量 **255/255 测试通过、0 error、0 新增 warning**，
   与基线一致 → 本库这批设施对 C++14 消费方**可用且等价**。
2. **不可无缝替换的边界**（保留宿主 std，逐条复现归因）：`move/forward`（tag 载体）、
   `integral_constant/true_type/false_type`（非 constexpr）、tag 派发 trait（类型身份）、
   `pair/tuple/get`（类型身份/互操作）、`iterator_traits/tag`（两套类型）、
   `unique_ptr/shared_ptr`（tag 移动）、alias 模板（缺 API）。
3. **本库侧最有价值的改进项（按优先级）**：
   ① **A2 右值引用类型形态的 trait 覆盖**（影响所有 C++14 消费方，7–8 个 trait，
   建议加 `#if __cplusplus >= 201103L` 的 `T&&` 偏特化）；
   ② **A1 `is_nothrow_destructible`** 的 noexcept 析构探针；
   ③ 文档化「trait 实例不可当宿主 `std::true_type` tag 使用」的类型身份边界（B2）；
   ④ 若长期面向 C++14 消费方，可考虑 `integral_constant` 的 constexpr 化（C++11+ 守卫），
   这会让第 2 项（209 处）整组可替换。
4. **消费建议**：本库头用 `-isystem` 注入；对上述边界保留宿主 std 或按 §6/§7 逐项评估。
   本次移植**未改本库 `include/`、未改测试逻辑、未 commit**；A3/A4/A5 由 lead 在主仓修复
   （`e2b5b94`、`5a3d849`）。
5. **验证范围声明**：本报告数字为 g++ 15.2 / Release / 64 位 Linux 下取得；clang++/g++-11
   与 6 平台矩阵属 `port/infra` 的 `matrix.sh` 范围，本报告不虚报。

## 9. Lead 独立复核（2026-12-09 11:30，不复用执行者数字）

| 检查项 | 命令/口径 | 结果 |
|---|---|---|
| patch 重放 | 从 0.12.0 基线（`git archive HEAD` 重建）`patch -p2 --dry-run` + 实际应用 | **rc=0**；应用后与移植副本 `diff -r` **逐字节一致（0 行差异）** |
| 独立构建 | `/tmp/rv3-verify-build`，g++ 15.2，`-std=c++14`，Release，`-isystem <repo>/include` | **100% 构建，0 error，5 warning**（与基线同源同文） |
| 独立 ctest | `ctest --test-dir /tmp/rv3-verify-build -j8` | **255/255 PASS，0 failed（0.70 s）** |
| 假绿审计 | patch 是否改测试逻辑；是否 `#if 0`/跳过 | 未改测试逻辑；无跳过；替换只动库头（test 仅 1 处 include 迁移） |

复核结论：patch 可重放、独立构建/测试与执行者报告一致；`example/range-v3` 分支在变基到
最新 main 后合并入主分支。
