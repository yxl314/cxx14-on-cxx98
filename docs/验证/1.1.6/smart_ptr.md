# 1.1.6 smart_ptr 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.6 / `constexpr`、`auto` / 返回类型 |
| 模块 | `smart_ptr`：5 个公开头（`smart_ptr.hpp` 36、`unique_ptr.hpp` 1420、`shared_ptr.hpp` 1017、`shared_ptr_base.hpp` 2310、`shared_ptr_atomic.hpp` 329 行，合计 5112 行）+ 内部 `detail/default_delete.hpp`（137 行，唯一写入的 detail 头）与只读 detail（`include/cxx14/detail/smart_ptr/*.hpp`、`smart_ptr/detail/*.hpp`）。写域内改动：4 头（`git diff --stat`：81 插入 / 17 删除）+ 新增 1 TU（573 行）+ 本报告；`docs/test-contract/smart_ptr.md` 由后续 task-137 按 §5.3 同步（task-145 复核口径） |
| 参考 | N4140 `[unique.ptr]` / `[util.smartptr]` / `[dcl.constexpr]` / `[expr.const]` / `[basic.types]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/{unique_ptr.h, shared_ptr.h, shared_ptr_base.h, shared_ptr_atomic.h}`（逐站行号见 §2.1）；宿主 libstdc++ 15（`/usr/include/c++/15`，仅作对拍观察，不作构建依赖）；g++ 15.2.0 / clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）；分支 `ver116/integration`，HEAD `2874aec4` |
| 结论 | **P0 3 组、16 处 constexpr 站点 + 3 形态 `unique_ptr(nullptr_t)` 构造**：P0-1 `default_delete` 默认构造缺 `constexpr`（2 站，可常量求值型）；P0-2 `unique_ptr(nullptr_t)` 构造族在 C++14 模式缺失/声明不对齐（主模板、数组、数组 2 参；缺口在数组与删除器 `pointer` 不可由 `nullptr` 隐式转换的形态）；P0-3 其余 12 站声明级 `constexpr` 对齐（`unique_ptr()`×2、`shared_ptr()`、`shared_ptr(nullptr_t)`、`weak_ptr()`、`enable_shared_from_this()` + 内部 6 站）。`auto`/`decltype(auto)`/尾置返回公开面 **0 处**（本模块无公开 auto/decltype，本轮 0 改动）；返回类型 **0 改动**；P1/B 登记 5 项（B-1 copy-init/按值返回族、B-2 非字面类型不可常量求值、B-3 `nullptr_t` 跨模式、B-4 C++98 `0/NULL` 放宽、B-5 `default_delete` 转换构造保持非 constexpr）；C++98 零回归 |
| 测试 | 新增 `tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp`（573 行，2 suite / 6 TEST / 91 `EXPECT_*` / 48 `static_assert` / `// CONTRACT:` 13 处）；既有 3 个 `tests/cxx14/smart_ptr/` TU、14 个 unit TU、4 个 regression TU、24 条负向**零改动**且全部通过 |
| 验证 | 独立构建树 `/tmp/cxx14-116-build-worker6`（不触碰共享 `build-1.1.6`）：`ctest -R smart_ptr` **22/22 PASS**；新测试严格档 g++/clang++ 编译+运行 **6/6 PASS**；C++98 独立回归 **19/19 TU PASS**；门禁 purity FAIL 0、includes PASS（1219）、license bad=0、contract refs 5/5 PASS、负向 24/24 PASS（g++/clang++）；baseline↔current 探针 8 组 × 2 编译器编译 rc=1→rc=0（§6）。未执行：Windows/MSVC、全量仓库 ctest、`coverage_report.py`、共享 `build-1.1.6` 全量构建（约束禁止并发使用） |

> 环境说明：本机为 Ubuntu 26.04.1 LTS x86_64、g++ 15.2.0、clang++ 22.1.2；GCC 6.4 参考取自仓库内 `third_party/gcc-6.4/include/c++/6`（只读）。本模块属"纯 C++98 单一口径"（契约 `docs/test-contract/smart_ptr.md:28`：头文件无标准版本宏分档分支），C++14 属性统一经 `CXX14_DETAIL_CONSTEXPR`（`detail/platform/compiler/constexpr_spec.hpp:25`：C++14 下展开 `constexpr`，C++98/11 空）表达；`nullptr` 空指针标记收在 `detail::smart_ptr`（`include/cxx14/detail/smart_ptr/nullptr_marker.hpp`），`cxx14::nullptr_t` 不导出（cstddef 契约 #20）。

## 1. 审计口径与范围边界

### 1.1 审计对象与写域

- 公开头（写域 `include/cxx14/smart_ptr/**`、`include/cxx14/detail/smart_ptr/**`）：
  - `smart_ptr.hpp`（36 行）：聚合头，include type_traits/move/variadic/atomic/functional + 三个实体头；本轮未改。
  - `unique_ptr.hpp`（1420 行）：`unique_ptr<T>` / `unique_ptr<T[]>` / `default_delete` 转发 / `make_unique` / 比较 / hash；改动 4 处 constexpr + `_Is_nullptr_t` 与 `nullptr_t` 构造族 + `_Raw_enable_del`。
  - `shared_ptr.hpp`（1017 行）：`shared_ptr` / `weak_ptr` / `enable_shared_from_this` / cast / `make_shared` / `allocate_shared` / `owner_less` / hash；改动 4 处 constexpr（仅声明行）。
  - `shared_ptr_base.hpp`（2310 行）：`bad_weak_ptr` / `__shared_count` / `__weak_count` / `__shared_ptr` / `__weak_ptr` / `__enable_shared_from_this` / 控制块 / `__make_shared` 族；改动 6 处 constexpr（仅声明行）。
  - `shared_ptr_atomic.hpp`（329 行）：`atomic_load/store/exchange/compare_exchange_*` + `_Sp_locker`；0 处 constexpr，本轮未改。
  - `detail/default_delete.hpp`（137 行）：`default_delete<T>` / `default_delete<T[]>` 唯一实现源；改动 2 处 constexpr（:57、:93）。
- 只读审计：`include/cxx14/detail/smart_ptr/{nullptr_marker.hpp, compare_ops.hpp, unwrap_ref.hpp, hash_include.hpp}`、`include/cxx14/smart_ptr/detail/{allocator_include.hpp, pre47_compat_include.hpp, tuple_include.hpp, variadic_pp_include.hpp}`、`include/cxx14/cstddef.hpp`（不导出 `nullptr_t`）。
- `git diff --stat HEAD -- include/cxx14/smart_ptr/`：`detail/default_delete.hpp` 4±、`shared_ptr.hpp` 8±、`shared_ptr_base.hpp` 12±、`unique_ptr.hpp` 74±（4 files changed, 81 insertions(+), 17 deletions(-)）。未动共享平台头、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG（契约文件由后续 task-137 按 §5.3 同步）。

### 1.2 范围内 / 范围外

- **纳入**：① C++14 标准与 GCC 6.4 要求 `constexpr` 的构造站点（16 站，含内部支撑站）；② `unique_ptr(nullptr_t)` 构造族（主模板、数组、数组 + 删除器）——在 C++14 模式下按标准/GCC 6.4 补齐，并收窄到只识别 `std::nullptr_t`；③ `nullptr` 相关构造/转换 trait 与宿主 std 逐项对拍；④ `auto` / `decltype(auto)` / 尾置返回 / 返回类型的只读审计（结论：0 处公开 auto/decltype、0 处返回类型改动，见 §2.3）。
- **不纳入**：tag/rvalue 移动载体与 copy-init/按值返回（B-1 族，见 §4.1）；`is_convertible<nullptr_t, unique_ptr>`（B-1；GCC/Clang 0、MSVC 1，不锁跨主机值）；C++98 下 `0/NULL` 对整型实参的既有放宽（B-4，1.1.4 A3/C2 已登记、1.1.5 延续）；`weak_from_this`（C++17，契约 C 类不提供）、`atomic<shared_ptr>`（C++20）、`auto_ptr` 等 D 类；`noexcept`（1.1.5 已完成）；`default_delete` 转换构造（B-5，保持非 constexpr）。

### 1.3 判定口径（P0 / P1-B / P2）

- **P0**：C++14 标准可/应 `constexpr` 且当前实现能常量求值却被静默去掉；返回类型可观察错误；C++14 模式无法编译/常量求值失败或 `auto`/`decltype(auto)`/尾置返回错误推导；C++98 模式回归。
- **P1/B**：C++98 无法表达、或语言规则/载体架构边界（登记 B，不强行标注）。
- **P2**：测试、契约、文档补充（不改库行为）。
- 本轮口径要点：
  1. **`unique_ptr(nullptr_t)` 重评估**：1.1.4 C2 / 1.1.5 B-9 以"C++98 无 `nullptr_t`、marker 与 pointer 构造冲突"为由不提供；本轮按 brief P0 第 3 条重评——N4140 与 GCC 6.4 均提供（`unique_ptr.h:204`、`:494`、`__safe_conversion_raw` 的 `is_same<_Up, nullptr_t>` 一格 `:415-425`），C++14 模式下数组与 fancy-pointer 删除器形态确实**无法编译**（§3.2 红探针），故补齐；既有负向用例无 `nullptr_t` 覆盖（§3.2 核对），无冲突；C++98 形态集合不变（`_Is_nullptr_t` 在 C++98 恒 false）。
  2. **非字面类型的声明级 `constexpr`**：`unique_ptr` / `shared_ptr` / `weak_ptr` / `enable_shared_from_this` 含用户提供析构函数，C++14 下非字面类型，不能形成常量对象（宿主 `std` 亦然，§3.3）；但标准与 GCC 6.4 仍要求其默认构造为 `constexpr` 声明，[dcl.constexpr]/6 允许非字面类型的 constexpr 成员特化仅作声明。参照同批 `chrono.md:26,119` 先例，按 **P0-3 声明级对齐**补齐，并如实标注"不产生 C++14 常量求值能力"（B-2），不宣称常量求值；`default_delete` 是唯一可常量求值的公开类型（P0-1，有红/绿证据）。

## 2. 规范清单与 API 矩阵

### 2.1 `constexpr` 站点映射（16 站，与 GCC 6.4 逐项对齐）

基线（HEAD）统计：6 个 smart_ptr 头 `CXX14_DETAIL_CONSTEXPR` 出现 **0 次**（`unique_ptr.hpp:9` 注释 1 处提及 `constexpr`）；`grep -c constexpr` 全模块仅该注释。GCC 6.4 参考 16 处 `constexpr`（`shared_ptr_atomic.h` 0 处），修复后 cxx14 16 处逐项对应：

| # | 构造/成员 | N4140 | GCC 6.4 参考行 | 基线 cxx14 | 修复后 cxx14 | 类别 |
|---|---|---|---|---|---|---|
| 1 | `default_delete<T>::default_delete()` | [unique.ptr.dltr.dflt]/1 | `unique_ptr.h:57` | 无 constexpr | `detail/default_delete.hpp:57` | P0-1 |
| 2 | `default_delete<T[]>::default_delete()` | [unique.ptr.dltr.dflt1]/1 | `unique_ptr.h:88` | 无 constexpr | `detail/default_delete.hpp:93` | P0-1 |
| 3 | `unique_ptr<T>::unique_ptr()` | [unique.ptr.single.ctor]/1 | `unique_ptr.h:158` | 无 constexpr | `unique_ptr.hpp:477` | P0-3 |
| 4 | `unique_ptr<T>(nullptr_t)` | [unique.ptr.single.ctor]/2 | `unique_ptr.h:204` | 不提供（经 `unique_ptr(pointer)` 间接可用） | `unique_ptr.hpp:489-497`（constexpr :490） | P0-2 |
| 5 | `unique_ptr<T[]>::unique_ptr()` | [unique.ptr.special.ctor]/1 | `unique_ptr.h:435` | 无 constexpr | `unique_ptr.hpp:801` | P0-3 |
| 6 | `unique_ptr<T[]>(nullptr_t)` | [unique.ptr.special.ctor]/2 | `unique_ptr.h:494` | 不提供（不可编译） | `unique_ptr.hpp:810-818`（constexpr :811） | P0-2 |
| 7 | `shared_ptr<T>::shared_ptr()` | [util.smartptr.shared.const]/1 | `shared_ptr.h:104` | 无 constexpr | `shared_ptr.hpp:231` | P0-3 |
| 8 | `shared_ptr<T>(nullptr_t)` | [util.smartptr.shared.const]/2 | `shared_ptr.h:269` | 无 constexpr | `shared_ptr.hpp:409` | P0-3 |
| 9 | `weak_ptr<T>::weak_ptr()` | [util.smartptr.weak.const]/1 | `shared_ptr.h:477` | 无 constexpr | `shared_ptr.hpp:668` | P0-3 |
| 10 | `enable_shared_from_this<T>::enable_shared_from_this()` | [util.smartptr.enab]/1 | `shared_ptr.h:560` | 无 constexpr | `shared_ptr.hpp:791` | P0-3 |
| 11 | `__shared_count()`（内部） | 支撑公开默认构造 | `shared_ptr_base.h:563` | 无 constexpr | `shared_ptr_base.hpp:884` | P0-3 |
| 12 | `__weak_count()`（内部） | 支撑 `weak_ptr()` | `shared_ptr_base.h:731` | 无 constexpr | `shared_ptr_base.hpp:1152` | P0-3 |
| 13 | `__shared_ptr()`（内部） | 支撑 `shared_ptr()` | `shared_ptr_base.h:879` | 无 constexpr | `shared_ptr_base.hpp:1312` | P0-3 |
| 14 | `__shared_ptr(nullptr_t)`（内部） | 支撑 `shared_ptr(nullptr_t)` | `shared_ptr_base.h:979` | 无 constexpr | `shared_ptr_base.hpp:1415` | P0-3 |
| 15 | `__weak_ptr()`（内部） | 支撑 `weak_ptr()` | `shared_ptr_base.h:1352` | 无 constexpr | `shared_ptr_base.hpp:1959` | P0-3 |
| 16 | `__enable_shared_from_this()`（内部） | 支撑 `enable_shared_from_this()` | `shared_ptr_base.h:1524` | 无 constexpr | `shared_ptr_base.hpp:2131` | P0-3 |

新增的 `nullptr_t` 构造族入口（均仅 C++14 的 `std::nullptr_t` 命中，C++98 不参与重载）：

- `_Is_nullptr_t<_Up>`：`unique_ptr.hpp:181-188`（`is_fundamental && !is_void && !is_arithmetic`；[basic.fundamental] 下 C++11+ 仅 `std::nullptr_t` 满足，C++98 类型空间无匹配 → 恒 false，无需标准版本宏分档）。
- `_Nullptr_ctor_tag`（`:195`）/ `_Nullptr_ctor_enable<_Up>`（`:198-200`）：默认标签形参 SFINAE（沿用本模块 `__sp_convertible_enable` 惯例），不用 `int* = 0` 之类指针默认形参，避免放大 `is_constructible` 可接受集。
- 主模板 `unique_ptr(nullptr_t)`：`:487-497`（注释 482-488，声明 489-497；非 explicit、constexpr、noexcept；静态断言 tag `uptr_nullptr_ctor` 于 :496）；数组 `unique_ptr<T[]>(nullptr_t)`：`:807-818`（静态断言 tag `uptr_arr_nullptr_ctor` 于 :817）。
- 数组 2 参构造：`_Raw_enable_del`（`:835-844`，在 `:826-833` 的 `_Raw_enable` 上**仅**增加 `_Is_nullptr_t<_Up>` 一格），用于 `unique_ptr(_Up, deleter)`（`:865-867`）与 `unique_ptr(_Up, tag<deleter>)`（`:879-881`）；数组 1 参构造（`:850`）仍用 `_Raw_enable`，`0/NULL` 既有集合不变（B-4）。

### 2.2 保持非 `constexpr` 的 API（与 GCC 6.4 / 宿主 15 一致）

| 项 | 依据 | 判定 |
|---|---|---|
| `default_delete` 转换构造（`default_delete.hpp:72`、`:111`） | GCC 6.4 `unique_ptr.h:66`、`:101` 与宿主 libstdc++ 15 `unique_ptr.h:81`、`:123` 均非 constexpr | 保持不标（B-5） |
| `shared_ptr_atomic.hpp` 全部（6 个 `atomic_*` 自由函数、`_Sp_locker` 两构造） | GCC 6.4 `shared_ptr_atomic.h` 0 处 constexpr；N4140 [util.smartptr.atomic] 非 constexpr | 非 P0 |
| `make_unique` / `make_shared` / `allocate_shared` | GCC 6.4 未标 constexpr；返回载体/分配器依赖运行期 | 非 P0 |
| `operator*`/`operator->`/`operator[]`/`operator bool`/`get`/`release`/`reset`/`swap`/`use_count`/`get_deleter`/`lock`/`shared_from_this`/比较/hash/cast | GCC 6.4 `unique_ptr.h:158-...` 仅 6 站、`shared_ptr.h` 仅 4 站、`shared_ptr_base.h` 仅 6 站 constexpr，其余成员均未标；N4140 同 | 非 P0 |
| 控制块 `_Sp_counted_*` 构造与虚函数 | GCC 6.4 未标 constexpr | 非 P0 |

### 2.3 `auto` / `decltype(auto)` / 尾置返回与返回类型

- **公开面 `auto` / `decltype(auto)` / 尾置返回：0 处**。`grep -nE '\bauto\b|decltype'` 6 个头 + detail 仅命中注释 5 行（`unique_ptr.hpp:8,141-142`、`shared_ptr_base.hpp:1778-1779`）；代码中无 `auto`/`decltype` 使用。GCC 6.4 内部用法（`unique_ptr.h:130,382` 的 `typedef decltype(__test<_Del>(0)) type;`，`:237,505` 的 `auto& __ptr = std::get<0>(_M_t)`，`shared_ptr_base.h:593,613,1128,1129` 的 `auto __guard/__ptr/__raw`，`:1168-1169` 的 `static auto _S_raw_ptr(_Tp1) -> decltype(std::__addressof(*__ptr))`）在 cxx14 以 `_Pointer` 选型与 `element_type` 表达（注释 `unique_ptr.hpp:141-142`、`shared_ptr_base.hpp:1778-1779`），不改变公开签名；本轮 0 改动。
- **返回类型：本轮 0 改动**。关键形态与 GCC 6.4/1.1.5 结论一致：`get()`→`pointer`；`release()`→`pointer`；`get_deleter()`→`deleter_type&`/`const deleter_type&`；`operator bool` 为 `explicit`（C++98 经 safe-bool 模拟，B 类既有）；`use_count()`→`long`；`lock()`→`shared_ptr`；`shared_from_this()`→`shared_ptr`；`make_unique`→`cxx14::rvalue<unique_ptr<T>>`（B-1 载体）；`make_shared`/`allocate_shared`→`shared_ptr`；`atomic_load/store/exchange/compare_exchange_*`→`shared_ptr`；cast 四族→`shared_ptr`；`hash`→`size_t`；比较→`bool`。1.1.5 已登记的标准未规定项与 `operator*` 返回型宿主漂移（B-11）保持 1.1.5 结论，本轮未变。

### 2.4 `nullptr` 构造 / 转换约束矩阵（C++14，cxx14 vs 宿主 `std`，基线 vs 现状）

探针：`/tmp/cxx14-116-build-worker6/probes_smart_ptr/traits_dump.cpp`（g++ 15.2.0 `-std=c++14`；基线用 HEAD 快照 `-I/tmp/cxx14-116-build-worker6/baseline_include`，现状用工作树 `-Iinclude`）：

| trait / 表达式 | cxx14 基线 | cxx14 现状 | 宿主 std | 判定 |
|---|---|---|---|---|
| `is_constructible<unique_ptr<int>, nullptr_t>` | 1（经 `unique_ptr(pointer)` 转换） | 1（经新 `unique_ptr(nullptr_t)` 精确匹配） | 1 | 对齐（P0-2 声明形态补齐） |
| `is_constructible<unique_ptr<int[]>, nullptr_t>` | **0** | **1** | 1 | P0-2 修复，对齐 |
| `is_constructible<unique_ptr<int[]>, nullptr_t, default_delete<int[]>>` | **0** | **1** | 1 | P0-2 修复，对齐 |
| `is_constructible<unique_ptr<int>, nullptr_t, default_delete<int>>` | 1 | 1 | 1 | 既有（`_Deleter_arg` 路径） |
| `is_constructible<unique_ptr<int>, nullptr_t, int*>` | 0 | 0 | 0 | 不过宽（p0_red_d 固化） |
| `is_constructible<unique_ptr<int>, nullptr_t, nullptr_t>` | 0 | 0 | 0 | 不过宽 |
| `is_constructible<unique_ptr<int[]>, nullptr_t, int*>` | 0 | 0 | 0 | 不过宽 |
| `is_constructible<unique_ptr<int[]>, nullptr_t, nullptr_t>` | 0 | 0 | 0 | 不过宽 |
| `is_constructible<unique_ptr<int[]>, unsigned>` | 0 | 0 | 0 | 不过宽 |
| `is_constructible<unique_ptr<int[]>, bool>` | 0 | 0 | 0 | 不过宽 |
| `is_constructible<unique_ptr<int[]>, int*>` | 1 | 1 | 1 | 既有 |
| `is_constructible<unique_ptr<int[]>, int>`（`UA(0)`） | 1 | 1 | 0 | B-4 既有 0/NULL 放宽，不变 |
| `is_convertible<nullptr_t, unique_ptr<int>>` | 0 | 0（GCC/Clang）/ 1（MSVC） | 1 | B-1（copy-init 族）；MSVC 接受 copy-init，故不锁跨主机 |
| `is_convertible<nullptr_t, unique_ptr<int[]>>` | 0 | 0（GCC/Clang）/ 1（MSVC） | 1 | B-1，不锁跨主机 |
| `is_literal_type<default_delete<int>>` / `<int[]>` | **0 / 0** | **1 / 1** | 1 / 1 | P0-1 修复，对齐 |
| `is_literal_type<unique_ptr<int>>` / `<shared_ptr<int>>` | 0 / 0 | 0 / 0 | 0 / 0 | B-2 语言规则一致 |
| 删除器 `pointer` 仅 `explicit Ptr(nullptr_t)` 的 `unique_ptr<int, Del>(nullptr)` | **不可编译**（p0_red_c rc=1） | **可构造**（rc=0） | 可构造 | P0-2 修复 |

## 3. P0 判定与修复

### 3.1 P0-1 `default_delete<T>` / `<T[]>` 默认构造缺 `constexpr`（可常量求值型）

- **根因**：`detail/default_delete.hpp:57`、`:93` 默认构造仅有 `CXX14_DETAIL_NOEXCEPT`，缺 `CXX14_DETAIL_CONSTEXPR`；1.1.6 前模块内无任何 `CXX14_DETAIL_CONSTEXPR` 使用。`default_delete` 为空类、字面类型，标准 [unique.ptr.dltr.dflt]/1 与 [unique.ptr.dltr.dflt1]/1 要求 `constexpr default_delete() noexcept = default;`，GCC 6.4 `unique_ptr.h:57,88` 标注。
- **现象（红）**：`ce_dd.cpp`（`std::is_literal_type<default_delete<int>>` + `constexpr default_delete<int> gd1;`）在基线头下 g++/clang++ 均 rc=1（is_literal_type 断言失败 / 非字面类型不能定义 constexpr 变量）；`baseline.cpp` 同样 rc=1。
- **修复**：`:57`、`:93` 行内加 `CXX14_DETAIL_CONSTEXPR`（`default_delete() CXX14_DETAIL_NOEXCEPT { }` → `CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }`）；转换构造保持非 constexpr（B-5）；`operator()` 保持非 constexpr（GCC 6.4 未标、N4140 未要求）。
- **证据（绿）**：`ce_dd.cpp` g++/clang++ 基线 rc=1 → 现状 rc=0、运行 rc=0；`traits_dump` 中 `is_literal_type` 与宿主 std 对拍由 0/0 变为 1/1；新测试 `DefaultDeleteConstexprAndDeleteBehavior`（9 `static_assert` + 7 `EXPECT_*`）覆盖常量求值默认构造、`get_deleter()` 返回类型、运行期单对象/数组删除行为不变、`constexpr default_delete<int> d;` 可作常量表达式操作数。

### 3.2 P0-2 `unique_ptr(nullptr_t)` 构造族在 C++14 模式缺失 / 声明不对齐

- **背景与重评估**：1.1.4 `docs/验证/1.1.4/smart_ptr.md` C2（B-3）与 1.1.5 `docs/验证/1.1.5/smart_ptr.md` B-9 曾以"C++98 无 `nullptr_t`；marker `_Sp_nullptr_t*` 与 pointer 构造冲突（`unique_ptr<Base>(new Derived)` 二义）"为由不提供该构造。本轮按 brief P0 口径重评：
  - N4140 [unique.ptr.single.ctor]/2 与 [unique.ptr.special.ctor]/2 要求 `constexpr unique_ptr(nullptr_t) noexcept;`；GCC 6.4 在 `unique_ptr.h:204`（主模板）、`:494`（数组）提供非 explicit 的 `constexpr unique_ptr(nullptr_t)`，数组 2 参构造经 `__safe_conversion_raw` 的 `is_same<_Up, nullptr_t>` 一格（`:415-425`）放行 `unique_ptr<T[]>(nullptr, D)`。
  - C++14 模式下 `std::nullptr_t` 是独立类型：数组 `unique_ptr<int[]>(nullptr)`、`unique_ptr<int[]>(nullptr, default_delete<int[]>())`，以及删除器 `pointer` 不可由 `nullptr` 隐式转换的 `unique_ptr<int, Del>(nullptr)` 均**无法编译**——属 brief P0 第 3 条"C++14 模式无法编译"。
  - C++98 下无 `nullptr_t`，原 C2 二义论证仍成立：`_Is_nullptr_t` 在 C++98 恒 false，新模板构造不参与重载；主模板仍不提供 `_Sp_nullptr_t*` 构造，0/NULL 仍走 `_Is_null_pointer_const` 既有路径，不产生 `Base*(nullptr)` 二义。既有负向用例（24 条）无 `nullptr_t` 相关项（`tests/negative/smart_ptr/` 无 nullptr_t 用例；契约 NEG-21 仅 `cxx14::nullptr_t` 不导出），无冲突；`check_contract_refs --module smart_ptr` 5/5 PASS。
- **修复**：
  - `_Is_nullptr_t`（`:181-188`）：C++14 仅 `std::nullptr_t` 为真，C++98 恒 false；`_Nullptr_ctor_tag`（`:195`）+ `_Nullptr_ctor_enable<_Up>`（`:198-200`）默认标签形参 SFINAE。
  - 主模板 `unique_ptr(nullptr_t)`（`:489-497`）：非 explicit、constexpr、noexcept，`_M_t()` 空初始化 + `!is_pointer<deleter_type>` 静态断言（tag `uptr_nullptr_ctor`，:496）。
  - 数组 `unique_ptr<T[]>(nullptr_t)`（`:810-818`）：同形态，静态断言 tag `uptr_arr_nullptr_ctor`（:817）。
  - 数组 2 参 `_Raw_enable_del`（`:835-844`）：在 `_Raw_enable` 上只增加 `_Is_nullptr_t<_Up>`；1 参数组构造（`:850`）仍用 `_Raw_enable`，`0/NULL` 集合不变；`unique_ptr(nullptr_t, deleter)` 经 `_S_to_pointer` 得空 `pointer`（`nullptr_t` → `pointer` 隐式转换）。
  - 主模板 `unique_ptr<T, D>(nullptr)` 对任意删除器 `D` 走 `unique_ptr(nullptr_t)`，不要求 `D::pointer` 可由 `nullptr` 隐式转换（fancy pointer 形态，p0_red_c）。
- **红→绿探针**（`/tmp/cxx14-116-build-worker6/probes_smart_ptr/`，同一个 cpp 分别以基线头/现状头编译）：
  - `p0_red_a.cpp`：`unique_ptr<int[]> a(nullptr);` 基线 g++/clang++ rc=1 → 现状 rc=0、运行 rc=0。
  - `p0_red_b.cpp`：`unique_ptr<int[]>(nullptr, default_delete<int[]>())` 与左值删除器两形态 基线 rc=1 → 现状 rc=0、运行 rc=0。
  - `p0_red_c.cpp`：`Del::pointer = Ptr`（仅 `explicit Ptr(std::nullptr_t)`）的 `unique_ptr<int, Del> p(nullptr);` 基线 rc=1 → 现状 rc=0、运行 rc=0。
  - `p0_red_d.cpp`：trait 断言（`U/UA(nullptr_t)` 可构造 + 4 条不过宽断言）基线 rc=1 → 现状 rc=0；`traits_dump` 输出见 §2.4。
- **边界（B-1 族，保持）**：GCC/Clang 下 `unique_ptr<int> p = nullptr;`（copy-init）、`unique_ptr<int> f() { return nullptr; }`、`= make_unique<int>(...)`、`= cxx14::move(x)` 仍不可编译——C++14 copy-init 经用户定义转换后需要可访问的移动/拷贝构造；本库 C++98 单实现以 `tag<unique_ptr>` + `operator=(const tag<...>&)` 表达移动，拷贝构造私有且无真实 `unique_ptr&&`，无法同时满足 C++98 载体与 C++14 copy-init（实测最小例：g++/clang++ `-std=c++11/14` 拒绝、`-std=c++17` 接受；1.1.4/1.1.5 已登记，本轮不扩面）。MSVC 预验证实测 copy-init 被接受（`is_convertible` 为 1，std 同为 1）；GCC/Clang 为 0（std 1）。该边界不跨主机锁定；新测试只锁直接初始化（`is_constructible`）。模板构造声明为非 explicit 仅与 GCC 6.4/标准声明对齐。

### 3.3 P0-3 其余 12 站声明级 `constexpr` 对齐

- **站点**：`unique_ptr()`（主 `:477`、数组 `:801`）、`shared_ptr()`（`shared_ptr.hpp:231`）、`shared_ptr(nullptr_t)`（`:409`）、`weak_ptr()`（`:668`）、`enable_shared_from_this()`（`:791`），以及内部支撑站 `__shared_count()`（`shared_ptr_base.hpp:884`）、`__weak_count()`（`:1152`）、`__shared_ptr()`（`:1312`）、`__shared_ptr(nullptr_t)`（`:1415`）、`__weak_ptr()`（`:1959`）、`__enable_shared_from_this()`（`:2131`）。与 GCC 6.4 映射见 §2.1 表 3、5、7–16。
- **依据**：N4140 [unique.ptr.single.ctor]/1、[unique.ptr.special.ctor]/1、[util.smartptr.shared.const]/1-2、[util.smartptr.weak.const]/1、[util.smartptr.enab]/1；GCC 6.4 16 站中除 P0-1/P0-2 的 4 站外全部标注；[dcl.constexpr]/6 允许非字面类型的 constexpr 成员特化仅作声明、不要求可常量求值；`chrono.md:26,119` 同批先例。
- **不可常量求值说明（B-2）**：`unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this` 在 C++14 含用户提供析构函数 → 非字面类型；宿主 `constexpr std::unique_ptr<int> p;` 同样编译失败（`the type 'const std::unique_ptr<int>' of 'constexpr' variable 'p' is not literal`），`std::is_literal_type` cxx14 与 std 均 false（§2.4）。因此本组**不产生** C++14 常量求值红/绿对照；证据为"GCC 6.4 16 站 vs 基线 0 站 → 现状 16 站"的声明对齐、C++14 严格档无告警编译（g++/clang++ `-Werror -pedantic-errors`）、以及 C++98/14 全量回归零失败。不宣称本组提供常量求值能力；`default_delete` 是唯一可常量求值公开类型（§3.1 有红→绿证据）。
- **零回归**：`shared_ptr(nullptr_t)` 原参数为 `detail::smart_ptr::nullptr_t`（`_Sp_nullptr_t*`，`{nullptr}` 形式），仅加 `CXX14_DETAIL_CONSTEXPR`，重载集/行为不变；`enable_shared_from_this()` 仍 protected；内部 6 站仅加声明属性。

## 4. P1-B 登记与标准未规定 / 契约选择

### 4.1 B 表

| 编号 | 事项 | 依据 / 现状 | 处置 |
|---|---|---|---|
| B-1 | `unique_ptr` copy-init / 按值返回 / `= make_unique` / `= cxx14::move` 在 GCC/Clang 不成立；`is_convertible<nullptr_t, unique_ptr>` GCC/Clang 为 0、MSVC 为 1（继承 1.1.4 B-3(C2)、1.1.5 B-9/B-10 族） | C++14 copy-init 经用户定义转换后需可访问的 move/copy 构造；C++98 单实现用 `tag<unique_ptr>` 载体 + 私有拷贝构造、无 `unique_ptr&&` 构造；GCC 6.4 要求真实 `unique_ptr(unique_ptr&&)`；宿主 std `is_convertible` 为 1；MSVC 接受 copy-init（实现差异，不锁跨主机） | 登记不变；本轮不扩面；新测试只用直接初始化（`unique_ptr<int> p(nullptr);`）；GCC/Clang copy-init 为预期失败，MSVC 接受；不在测试中断言跨主机 `is_convertible` 值 |
| B-2 | 非字面类型不可作常量表达式（`unique_ptr`/`shared_ptr`/`weak_ptr`/`enable_shared_from_this`） | 用户提供析构函数 → 非字面类型（C++14 [basic.types]）；宿主 std 同样不可；[dcl.constexpr]/6 允许 constexpr 声明仅作声明 | 登记；P0-3 仅补声明，不承诺常量求值；`std::is_literal_type` 对拍固化 |
| B-3 | `std::nullptr_t` 跨模式语义：C++98 无该类型，`_Is_nullptr_t` 恒 false、`unique_ptr(nullptr_t)` 不参与重载；C++14 识别并开放 | C++98 类型空间不存在非算术非 void 的基本类型；C++14 仅 `std::nullptr_t` 满足 `_Is_nullptr_t`；无版本宏分档（按类型是否存在自然分档） | 登记；契约 `docs/test-contract/smart_ptr.md:28` "纯 C++98 单一口径" 已补类型门控说明（task-137 落契约 :28，见 §5.3 落地结果） |
| B-4 | C++98 侧 `0/NULL` 放宽：`unique_ptr<T[]>(0)`、`unique_ptr<T[]>(Del)` 等可接受集合大于 C++14 宿主 std（`UA(0)`：cxx14=1 / std=0） | `_Is_null_pointer_const<int/long>` 既有 C++98 模拟（`unique_ptr.hpp:170-179` 注释）；1.1.4 A3/B-3、1.1.5 延续；本轮 `_Raw_enable_del` 仅加 `_Is_nullptr_t`，未改 0/NULL 集合 | 登记不变；不在新测试断言，既有负向/单元测试保持 |
| B-5 | `default_delete` 转换构造不带 `constexpr` | GCC 6.4 `unique_ptr.h:66,101` 与宿主 libstdc++ 15 `unique_ptr.h:81,123` 均非 constexpr；N4140 未要求 | 保持不标（与参考一致），不属 P0 |
| 既有 | `operator*` 返回型宿主漂移（1.1.5 B-11）、`operator[]`/`default_delete::operator()`/关系比较/`make_unique`/`allocate_shared` 标准未规定项、`unique_ptr<T[N]>` 不提供、9 元变参上限、`weak_from_this` 不提供等 | 1.1.5 报告 §4.2/§8 已登记 | 保持不变，本轮未改 |

### 4.2 标准未规定 / 契约选择

- 契约已由 task-137 同步（见 §5.3 落地结果与契约 §11.4）；`unique_ptr(nullptr_t)` 原为契约外"C 类不提供"决策（1.1.4 C2、1.1.5 B-9），现按 P0-2 提供，属**契约同步项**（原登记见 §5.3）。
- `shared_ptr(nullptr_t)` 的 C++98 形态参数为 `detail::smart_ptr::nullptr_t`（`_Sp_nullptr_t*`），C++14 下 `nullptr` 经空指针转换匹配；未新增重载，语义不变。
- 新模板构造的 SFINAE 垫片延续本模块 `_Deleter_arg`/`__sp_convertible_enable` 的"默认标签形参"惯例，不引入 `void*`/`int*` 默认形参（避免 `is_constructible` 可接受集放大）。

## 5. P2 与测试整改

### 5.1 新增测试：`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp`

- 573 行，`-std=c++14`（`tests/CMakeLists.txt` 的 `STD14` 源级分档，目标 `cxx14_test_cxx14_smart_ptr_smart_ptr_cxx14_constexpr_nullptr_test`，label `cxx14_public;cxx14_std14;cxx14_module_smart_ptr`），include 仅公开聚合头 `<cxx14/smart_ptr/smart_ptr.hpp>` + `<cstddef>/<limits>/<memory>/<type_traits>/<gtest/gtest.h>`；无 `#if`/宏/detail 依赖；`// CONTRACT:` 13 处（U1、U8×2、U14×2、U15、S1、S2、S8、S16×2、S18、S19；行号 :124/:183/:184/:262/:263/:352/:426/:427/:428/:429/:430/:535/:536）：
  - `TEST(SmartPtrCxx14Constexpr, DefaultDeleteConstexprAndDeleteBehavior)`（:127，9 `static_assert` + 7 `EXPECT_*`）：`default_delete<T>/<T[]>` 字面类型、常量求值默认构造、`get_deleter()`、单对象/数组删除与 std 对拍。
  - `TEST(SmartPtrCxx14Nullptr, UniquePtrSingleNullptrTraitsAndReset)`（:186，10 + 11）：`is_constructible/noexcept/is_literal_type` 与 `std` 对拍（`is_convertible` 仅保留 std oracle，不锁 cxx14 跨主机值，见 B-1）、`unique_ptr<int> p(nullptr)` 空态、`reset()`/`reset(nullptr)`/`get()`/`operator bool`。
  - `TEST(SmartPtrCxx14Nullptr, UniquePtrArrayNullptrTraitsAndReset)`（:265，14 + 9）：数组 `nullptr` 1 参/2 参（右值/左值删除器）trait 与 std 对拍、`unique_ptr<int[]>(nullptr, deleter)` 删除器不调用、`reset(nullptr)` 语义。
  - `TEST(SmartPtrCxx14Nullptr, FancyPointerDeleterNullptrConstruction)`（:354，7 + 16）：`Del::pointer = Ptr`（仅 `explicit Ptr(nullptr_t)`）的 `unique_ptr<int, Del> p(nullptr)` 与数组 fancy pointer 删除器、`get()==Ptr()`、空/非空（`==`/`!=` 双向）比较与删除计数。
  - `TEST(SmartPtrCxx14Nullptr, SharedPtrAndWeakPtrNullptrState)`（:433，5 + 37）：`shared_ptr()`/`shared_ptr(nullptr)`/`weak_ptr()` 空态与 `is_constructible`/`noexcept` 对拍、`use_count/expired/lock`、`operator==(nullptr_t)` 双侧、`reset`。
  - `TEST(SmartPtrCxx14Nullptr, EnableSharedFromThisConstexprAndOwnerPaths)`（:539，2 + 11）：`enable_shared_from_this` 默认构造/`is_literal_type` 对拍、raw-new 与 `shared_ptr` 两路径 `shared_from_this()`、`use_count` 3→2（`sp2`+`csp`+`shared_from_this()` 临时；`sp2` 释放后 2）、`weak_ptr` 观测。
- 断言统计：6 TEST、48 `static_assert`、91 `EXPECT_*`；全部直接断言或经无条件 helper，无恒真断言、无 `#if`/`CXX14_*` 宏/`cxx14::detail::`/`using namespace std`。
- 既有测试**零改动**（3 个 `tests/cxx14/smart_ptr/`、14 个 unit TU、4 个 regression TU、24 条负向）；未删/弱化/跳过任何既有断言。
- **MSVC 预验证修正（2026-12-21，lead）**：移除 2 处 `is_convertible<std::nullptr_t, cxx14::unique_ptr<...>>` 的“必为 0”断言（GCC/Clang 0、MSVC 1；B-1 属非标准边界，不锁跨主机值），保留 direct-init `is_constructible` 与 std oracle；`static_assert` 50→48、测试 568→573 行（含注释行），语义未弱化。
- 过程偏差（如实登记，未弱化）：首版测试两处断言期望写错并已纠正——① FancyPtr 段原在 `fp.reset()` 后按非空语义断言 `!=`/`==`，改为空态 `==` 双向，并另构造非空 `live/live_copy` 覆盖 `!=`/`==`；② esft 段原写 `use_count==2`，实际 `sp2`+`csp`+`shared_from_this()` 临时为 3、`sp2` 释放后为 2，按正确语义修正并与 std 对拍（`scsp` 路径）。
- 既有 `tests/cxx14/smart_ptr/` 文件位置：`smart_ptr_compare_order_test.cpp`、`smart_ptr_constructible_test.cpp`、`smart_ptr_noexcept_test.cpp`（1.1.5 资产），本轮未动。

### 5.2 `docs/验证/1.1.6` 同步

- 本报告为 `docs/验证/1.1.6/smart_ptr.md`（第 20 份）；未改 `docs/验证/1.1.5/` 既有报告与 `docs/1.1.6计划书.md`。

### 5.3 契约同步债（P2，交 lead / 契约 owner；已由 task-137 落契约）

`docs/test-contract/smart_ptr.md` 需同步（task-115 当时只登记、不动手；**已由 task-137 同步**，以下 1–5 为当时登记原文）：

1. §0 行数（:10：`smart_ptr.hpp` 30、`shared_ptr.hpp` 944、`shared_ptr_atomic.hpp` 317、`shared_ptr_base.hpp` 2270、`unique_ptr.hpp` 1337，合计 4898）与公开头表（:20-24：41/1363/2223/944/312）均与实测不符；实测：`smart_ptr.hpp` 36、`unique_ptr.hpp` 1420、`shared_ptr.hpp` 1017、`shared_ptr_base.hpp` 2310、`shared_ptr_atomic.hpp` 329，合计 5112。
2. U 组补 `unique_ptr(nullptr_t)`（C++14；主模板/数组/数组+删除器，非 explicit、constexpr、noexcept）行或注记，并回填新 TEST 证据（`tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp:TEST(SmartPtrCxx14Nullptr, UniquePtrSingleNullptrTraitsAndReset)` 等）。
3. :28 "纯 C++98 单一口径" 建议补充：无标准版本宏分档；`std::nullptr_t` 识别按类型本身（`_Is_nullptr_t`）自然分档，C++98 不参与。
4. 既有偏差（非本轮引入）：契约 :12-13 记"负向 22 条 / unit 11 TU"，实际 `tests/negative/smart_ptr/` 24 条、`tests/unit/smart_ptr/` 14 TU + 4 regression TU；1.1.5 报告已记"负向 24 条"，可一并校对。
5. 1.1.5 B-9（`unique_ptr(nullptr_t)` 不提供）与 1.1.4 C2 为历史记录，不修改旧报告；在本报告 §3.2 说明重评估依据即可。

**落地结果（task-137，2026-12-21）**：上述 1–5 已全部落契约——§0 行数改为 36/1017/329/2310/1420（合计 5112）与公开头表；测试计数改为 `tests/unit/smart_ptr/` 14 个测试 TU / 158 TEST + 1 辅助 TU、回归 4 TU / 4 TEST、`tests/cxx14/smart_ptr/` 4 TU / 27 TEST、负向 24 条；U 组补 `unique_ptr(nullptr_t)` 复核注记与 6 个新 TEST 证据；`:28` 补类型门控说明；§3 负向 24 例（NEG-23/24）；新增 §11 复核章。契约对账 `check_contract_refs.py --repo . --module smart_ptr` 5 项 PASS、FAIL 0，全量 `--repo .` 23 项 PASS、FAIL 0；契约 §11.4 遗留 1/2 即本报告陈旧口径，已由 task-145 修正。

## 6. 验证与证据

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（分支 `ver116/integration`，HEAD `2874aec4` + 未提交的 worker 改动）；独立构建树 `/tmp/cxx14-116-build-worker6`；独立 C++98 gtest 构建 `/tmp/cxx14-116-worker6/gtest`；基线头快照 `/tmp/cxx14-116-build-worker6/baseline_include`（HEAD 全量 include 快照）。全程未触碰共享 `build-1.1.6`。

| # | 验证 | 命令（摘要） | 结果 |
|---|---|---|---|
| E1 | 新测试严格档（两编译器） | `g++`/`clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Ithird_party/googletest/include -Ithird_party/googletest tests/cxx14/smart_ptr/smart_ptr_cxx14_constexpr_nullptr_test.cpp libgtest_main.a libgtest.a -lpthread` | 均 `compile_rc=0`、`run_rc=0`，`6 tests from 2 test cases`，`[  PASSED  ] 6 tests`；0 warning |
| E2 | CMake 构建 + ctest | `cmake -S . -B /tmp/cxx14-116-build-worker6`；`cmake --build /tmp/cxx14-116-build-worker6 -j4`（新目标经 GLOB 自动注册）；`ctest --test-dir /tmp/cxx14-116-build-worker6 -R smart_ptr -j4 --output-on-failure` | `configure_rc=0`、`build_rc=0`；**100% tests passed, 0 failed out of 22**（14 unit + 4 regression + 4 cxx14；含 Test #375 新目标）；日志 `/tmp/cxx14-116-build-worker6/ctest_smartptr_final.log` |
| E3 | C++98 回归（同源码口径） | `bash /tmp/cxx14-116-build-worker6/run98_after.sh`（`-std=c++98 -O2 -Wall -Wextra -pedantic`，直连 gtest 1.8.1，14 unit + selfsuff + 4 regression = 19 TU） | **19 PASS / 0 BUILD-FAIL**、全部 `rc=0`；日志 `/tmp/cxx14-116-build-worker6/cpp98_final.log` |
| E4 | 基线↔现状红/绿探针 | 8 组探针（`ce_dd`、`baseline`、`p0_red_a/b/c/d`、`probe_asserts`、`probe_final`）分别 `-Ibaseline_include` / `-Iinclude`，`g++`/`clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` | 基线 **rc=1**、现状 **rc=0**、运行 **rc=0**（8×2=16 组，仅 `ce_dd` 首轮 clang 因探针自身 `-Wunused-const-variable` 误报，给 `gd1/gd2` 加 `(void)` 使用后通过；非库头问题） |
| E5 | trait 矩阵 | `traits_dump.cpp`（`-Ibaseline_include` 与 `-Iinclude` 各编译运行，`-std=c++14`） | 输出见 §2.4；`UA(nullptr_t)` 0→1、`UA(nullptr_t, default_delete<int[]>)` 0→1，其余全集不变；`U(nullptr_t)` 基线即 1（经 `unique_ptr(pointer)`） |
| E6 | 门禁（仓库工具） | `python3 tools/test_purity.py --repo . --module smart_ptr --gate`；`python3 tools/check_test_includes.py --repo .`；`python3 tools/check_license_headers.py --repo .`；`python3 tools/check_contract_refs.py --repo . --module smart_ptr` | purity **16 项 FAIL 0**；includes **PASS**（1219 条 cxx14 include，允许 21 头）；license `total=935 derived=68 self=867 bad=0`；contract refs **5/5 PASS** |
| E7 | 负向用例 | `python3 tools/run_negative_tests.py --repo . --filter smart_ptr --cxx g++ --jobs 4`；clang++ 同（不带 `--module`；带 `--module cxx14 --filter smart_ptr` 会匹配 0 项） | g++ **24 项 FAIL 0**、clang++ **24 项 FAIL 0** |
| E8 | 构建产物/行数核对 | `git diff --stat HEAD -- include/cxx14/smart_ptr/`；`wc -l`；`git status --short` | 4 头改动 81 插入/17 删除；行数见 §1.1；`docs/API分析/` 除 task-145 修正 `api-comparison/smart_ptr.md` 契约锚点（U1–U21→U1–U18）外无 diff（见 §7 过程偏差） |

**未执行 / 无法执行**：Windows/MSVC（本机无）；全量仓库 `ctest` 与共享 `build-1.1.6`（约束：不得与其它 worker 并发共用，仅跑模块相关目标）；`coverage_report.py`/`api_guard.py`/`gate_skip.py` 等全仓门禁；1.1.4/1.1.5 报告逐条复跑；`-m32`/x86 构建。以上不构成本模块结论的前提（本模块改动仅声明属性 + C++14 `nullptr_t` 识别 + 一组新测试）。

## 7. 跨模块、风险与交接

- **风险：低**。4 头改动均为：① 16 处声明行加 `CXX14_DETAIL_CONSTEXPR`（C++14 展开 `constexpr`、C++98/11 空；不改 `noexcept`、布局、可见性、ABI）；② `unique_ptr.hpp` 新增 `_Is_nullptr_t`/`_Nullptr_ctor_tag`/`_Nullptr_ctor_enable` 与 2 个模板构造、`_Raw_enable_del`（仅 C++14 `std::nullptr_t` 命中，C++98/11 无参与）；③ 注释。C++98 模式类型空间无 `nullptr_t`，`_Is_nullptr_t` 恒 false；C++11 模式 `std::nullptr_t` 存在，新构造同样参与重载（与标准一致，C++11 下 `CXX14_DETAIL_CONSTEXPR` 为空，仅非 constexpr）。
- **残余风险**：MSVC 预验证（x64）已跑通本 TU；实测 MSVC 接受 `unique_ptr<T> p = nullptr;`（`is_convertible` 为 1，GCC/Clang 为 0），故 B-1 不跨主机锁定；GCC/Clang 下用户若写 `unique_ptr<T> p = nullptr;` 仍报私有拷贝构造错误（与 1.1.4/1.1.5 相同，非本轮回归）；x86 与 fancy pointer 的 MSVC 形态随最终三机验证覆盖。`_Is_null_pointer_const` C++98 既有放宽（B-4）保持不变。
- **跨模块**：未发现其它模块需要改动；`cstddef` 的 `cxx14::nullptr_t` 不导出（cstddef 契约 #20）保持不变；`move` 的 tag 载体（B-1）保持 1.1.5 结论。
- **交接 lead**：① 契约同步债见 §5.3（已由 task-137 同步）；② `docs/1.1.6计划书.md`、README/CHANGELOG 由 lead/他人维护，本轮未改；③ 过程偏差：曾误运行 `python3 tools/api_diff.py --module smart_ptr --baseline ...`（未带 `--report`，默认输出覆盖 `docs/API分析/api-inventory-report.md`），已立即 `git checkout -- docs/API分析/api-inventory-report.md` 还原，当前该文件相对 HEAD 无 diff；未把该次输出当验证证据；④ 本报告与 `docs/验证/1.1.6/` 其余 19 份格式一致（P0/P1-B/P2、验证命令与真实结果、未执行项明列）。

## 8. 整改历史

| 阶段 | 动作 | 结果 |
|---|---|---|
| 1 | 只读审计：6 头 + detail 的 constexpr/auto/decltype/返回类型基线；GCC 6.4 16 站映射；1.1.4/1.1.5 报告与契约、负向用例核对 | 定 P0-1/P0-2/P0-3 与 B-1…B-5 |
| 2 | 红探针：`ce_dd`、`baseline`、`p0_red_a/b/c/d`、`traits_dump`（`-Ibaseline_include`） | 全部基线 rc=1；矩阵差异确认 |
| 3 | 库修复：`default_delete.hpp` 2 处；`unique_ptr.hpp` 2 处默认构造 + nullptr 构造族（主/数组/2 参）；`shared_ptr.hpp` 4 处；`shared_ptr_base.hpp` 6 处 | 16 站对齐 GCC 6.4；4 头 81 插入/17 删除 |
| 4 | 新测试编写（`smart_ptr_cxx14_constexpr_nullptr_test.cpp`，568 行 / 6 TEST / 50 static_assert / 91 EXPECT_*）；两处错误期望修正（§5.1） | g++/clang++ 严格档 6/6 PASS |
| 5 | 独立验证：直接编译、CMake/ctest 22/22、C++98 19/19、探针基线↔现状 16 组、trait 矩阵、门禁 4 项、负向 24/24 | 全部通过，见 §6 |
| 6 | 报告落盘（本文件）；契约债、过程偏差、未执行项登记 | 契约债已由 task-137 同步；task-115 complete |
| 7 | 文档陈旧口径修正（task-137 契约同步；task-145 报告/对照文档）：契约 §0/§1/§3/§6/§11；报告 `// CONTRACT:` 12→13 处、`:163` 契约已同步表述；API 对照 `U1–U21`→`U1–U18` | 契约对账 5/5 PASS；报告与对照文档口径与 task-137 后契约一致（task-145） |
