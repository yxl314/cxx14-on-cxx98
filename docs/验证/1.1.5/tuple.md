# 1.1.5 tuple 模块审查报告：noexcept / throw / 异常规范

> 版本：1.1.5（属性族：noexcept / throw / 异常规范）
> 模块：`tuple`（`include/cxx14/tuple/tuple.hpp`、`include/cxx14/detail/container/pair.hpp` 的 tuple 互操作面、`tests/unit/tuple`、`tests/cxx14/tuple`、`tests/negative/tuple`）
> 工作分支：`ver115/tuple`，基线 `84acc17ae`，修复提交见 §8
> 对照参考：GCC 6.4 头文件 `third_party/gcc-6.4/include/c++/6/tuple`、`bits/stl_pair.h`、`utility`；C++14 对拍 oracle 为本机绿色 `g++ 13.3 / libstdc++ 13`（`-std=c++14`）
> 审查日期：2026-12-19

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0**（无条件异常规范缺口，必修） | **5 类 / 67 处 / 1 文件** | 已修复（`include/cxx14/tuple/tuple.hpp` 补 `throw()` 67 处）；正向 C++98 单测 51 断言 + C++14 对拍矩阵 + 运行期负向测试覆盖 |
| **P1** | **0** | 无「C++98 可近似但暂缺」的 A 类残留；条件 noexcept 与 C++14 载体（tag / 右值）限制按 B 类登记（§5） |
| **P2** | **3** | 补 noexcept/trait 专项测试 3 TU；契约与报告补齐（契约与实现一致，无需改契约）；跨模块事项登记并已回报 lead（§7） |
| **B 类边界** | **6 组** | 条件 noexcept 21 行矩阵、隐式特殊成员 trait、tag 模型假阴性、tag 移动无强保证、`get<T>(tag<tuple>)` 既有边界、`tag<T>`/`move` 非 noexcept（跨模块观察） |
| **C 类（未验证）** | 0 | 本轮四轨全部实测；跨机严格验证由 1.1.5 收尾三机统一执行，见 §9.3 |

- **P0 判定依据**：`noexcept(expr)` 对拍矩阵（56 行）修复前 **34 DIFF**；其中 13 行为 GCC 6.4 明确无条件 `noexcept` 而本库缺 `throw()` 的公开/工具 API。修复后 **21 DIFF**，全部为 GCC 6.4 条件 noexcept 或 C++14 右值/tag 载体差异（B 类）。
- `noexcept` 对拍矩阵：**56 行，34 → 21 DIFF**；trait 对拍矩阵：**18 行，7 → 7 DIFF（全 B，P0 修复不改变 trait 结论，符合预期）**。
- `throw()` 内可抛操作核对：67 处全部为引用/指针/字段访问或空体（`get`/`tie`/`forward_as_tuple`/`tuple<>::swap`/`_M_head`/`_M_tail`/`__get_helper`），**无一调用用户 T 的拷贝/移动/构造、分配器、比较器或用户 swap**（§4.6）。
- 运行期异常传播/basic guarantee：`tuple_construct_test.cpp`、`tuple_compare_test.cpp` 已有覆盖；新增 C++14 测试 5 例（`ThrowingSwapPropagates`、`ThrowingElementTagMovePropagates`、`UnionNotSwallowingNothrow`、`_M_head/_M_tail` 访问器、`ForwardAsTupleNoexcept`）与 C++98 单测 8 例（异常传播 + `throw()` 成员指针正向检查）。
- 验证：`ctest -R tuple` **21/21 PASS**；negative tuple **21/21 PASS**；purity/contract/include/license/layer/layout 门禁全绿；严格头编译 4 组合 0 告警（§9）。

## 1. 审计口径

沿用 `接口属性审查范围.md` §异常规范（行 31–51）与 `docs/1.1.5计划书.md`：

- **A / P0**：可与 C++14 等价、且在 C++98 档可无误报落地的无条件异常规范缺口（GCC 6.4 / C++14 标准明确无条件 `noexcept`，本库缺失导致 `noexcept(expr)` / `is_nothrow_*` 与标准不一致，或 `throw()` 覆盖抛操作）。**本轮必修**。
- **B**：C++14 条件 `noexcept(expr)` 在 C++98 无法表达（不写无条件 `throw()`，避免比标准更严，保持异常传播）；C++14 载体（`tag<T>` 代替右值引用、无 alias template）导致的 trait 假阴性/假阳性；`move_if_noexcept` 选路；C++14 独有 API 的 C++98 近似。**登记不改**。
- **P1**：C++98 可近似、但本轮以风险/范围为由未做的残留（A 类 P1）。**登记**。
- **P2**：测试/契约/文档补齐与跨模块发现。
- **C**：当前机器无法验证、须由多机严格验证覆盖的项（1.1.5 收尾统一执行）；本轮四轨证据全部实测，C = 0。
- 真实性红线：B 不写 A；不以删断言/弱化断言换绿；不写无条件 `throw()` 到可能抛的用户代码路径。

四轨证据：

1. **GCC 6.4 逐 API 对照**：`third_party/gcc-6.4/include/c++/6/tuple` 中 `_GLIBCXX_NOEXCEPT`（宏展开为无条件 `noexcept`）/裸 `noexcept` 站点逐行核对；条件形态（`noexcept(noexcept(...))`、traits 约束）单独归类。
2. **C++14 对拍矩阵**（`noexcept_matrix.cpp`，56 行）：同一表达式分别以 `noexcept(cxx14::…)` 与 `noexcept(std::…)` 求值；覆盖 `get` 全部形态、`tie`、`forward_as_tuple`、`make_tuple`、`tuple_cat`、比较、`swap`、构造/赋值（含 tag 载体与 pair 互操作）、`tuple<>`、`is_nothrow_*` 观测。基线 34 DIFF → 修复后 21 DIFF。
3. **trait 对拍矩阵**（`trait_matrix.cpp`，18 行）+ C++98 档 trait 实测（`trait_cxx98.cpp`）：`is_nothrow_default_constructible` / `copy_constructible` / `move_constructible` / `copy_assignable` / `move_assignable` / `is_nothrow_constructible<tuple, …>`。
4. **正/负向测试**：C++98 单测（`throw()` 成员指针正向检查 + 运行期异常传播/基础保证）、C++14 测试（`noexcept` 矩阵断言 + 运行期传播/不吞异常）、既有负向测试（`tests/negative/tuple` 21 项）与新增 0 项的原因说明（§6.3）。

探针与中间产物：`/home/honor/桌面/tmp/cxx14-115-probes/tuple/`（不入库；清单 §10.2）。

## 2. 审计矩阵

### 2.1 无条件 noexcept 对照（GCC 6.4 明确无条件 / 公开或工具访问器）

> “修复前” = 基线 `84acc17ae` 的 `noexcept(cxx14::expr)` 结果；“修复后” = 本分支结果。GCC 6.4 行号指 `third_party/gcc-6.4/include/c++/6/tuple`。

| API / 内部件 | GCC 6.4 位置与形态 | 本库修复前 | 本库修复后 | 严重级 / 处理 |
|---|---|---|---|---|
| `_Head_base::_M_head`（3 特化 × 2 cv，6 处） | 95/98、142/145（无条件 `noexcept`） | 非 `throw()` | `throw()` | **P0-5** 已修 |
| `_Tuple_impl::_M_head` / `_M_tail`（1–8 元特化，30 处） | 190/193/196/199、346/349 等（无条件 `noexcept`） | 非 `throw()` | `throw()` | **P0-5** 已修 |
| `__get_helper`（2 处） | 1247/1252（无条件 `noexcept`） | 非 `throw()` | `throw()` | **P0-1** 已修 |
| `get<__i>(tuple…)`（& / const& / tag，3 重载） | 1258/1264/1270（无条件 `noexcept`） | 非 `throw()` | `throw()` | **P0-1** 已修 |
| `get<_Tp>(tuple…)`（& / const&，2 重载） | 1293/1299/1305（无条件 `noexcept`） | 非 `throw()` | `throw()` | **P0-1** 已修 |
| `tie(…)`（0–8 元，9 重载） | 1544（无条件 `noexcept`） | 非 `throw()` | `throw()` | **P0-2** 已修 |
| `forward_as_tuple(…)`（0–8 元，9 重载） | 1403（无条件 `noexcept`） | 非 `throw()` | `throw()` | **P0-3** 已修 |
| `tuple<>::swap`（成员，1 处） | 860（无条件 `noexcept`） | 非 `throw()` | `throw()` | **P0-4** 已修 |
| 隐式拷贝构造 `tuple<int,long>` | 隐式（成员皆 noexcept） | noexcept | noexcept | 已一致（矩阵/单测） |
| `make_tuple` / `tuple_cat` / 比较 / `ignore` | GCC 6.4 均无 `noexcept` | 无 `throw()` | 无 `throw()` | 一致（矩阵 SAME 行） |
| `tuple<>` 隐式默认/拷贝/移动构造与赋值 | 隐式 | noexcept | noexcept | 一致（C++98 trait 实测 `tuple<>` default/copy_ctor/copy_assign = 1） |

### 2.2 条件 noexcept 对照（GCC 6.4 条件形态 → 本库 B 类，不补 `throw()`）

> 矩阵中这 21 行修复后仍为 `cxx14=0 / std=1`，属预期 B 类；本库按策略不写无条件 `throw()`（否则在元素抛异常时误 terminate，比标准更严）。条件形态在 C++98 无法表达（无 `noexcept(expr)`）。

| 矩阵行（修复后剩余 21 DIFF） | GCC 6.4 形态 / 位置 | 本库现状 | 判定 |
|---|---|---|---|
| `tuple<int,long>` 成员 `swap` | `_M_swap` / `swap` 条件 `noexcept(noexcept(...))`（327/453/851）；`tuple<T1,T2>` 851 | 无 `throw()`，按元素 `swap` 异常传播 | **B-1**；契约 #19「元素 swap 异常传播」一致 |
| free `swap(tuple<>)`、free `swap(tuple<int,long>)` | 1218/1551 `noexcept(noexcept(__x.swap(__y)))`（`tuple<>` 成员虽无条件 noexcept，自由版仍条件） | 无 `throw()` | **B-1** |
| `tuple<int,long>` 默认构造 | 默认 ctor user-provided `_Tuple_impl()` 无 spec（`tuple()` 条件） | 无 `throw()` | **B-1** |
| `tuple<int,long>(1,2L)` / `(a,l)` lvalue / tag move 构造 | `_Tuple_impl` 构造与 move ctor 219/367 条件 | 无 `throw()` | **B-1** |
| `tuple<long,long>(const CT&)`、`(tag<CT>)` 转换构造 | 条件 | 无 `throw()` | **B-1** |
| `tuple<int,long>(const pair&)`、`(tag<pair>)`、`tuple<int&,long&> from pair` | 条件（`pair` 互操作构造） | 无 `throw()` | **B-1**；契约 #9 |
| copy assign / tag move assign / conv copy assign / conv tag assign | 296/427/823 条件 | 无 `throw()` | **B-1** |
| pair copy assign / pair tag assign | 条件 | 无 `throw()` | **B-1**；契约 #9 |
| `is_nothrow_default_constructible<tuple<int,long>>`、`is_nothrow_move_assignable`、`is_nothrow_copy_assignable` | 随条件 noexcept 为 true（`std=1`） | 无 `throw()` → `cxx14=0` | **B-1**（随行） |
| `is_nothrow_constructible<tuple<int,long>, int,long>`；`<tuple<long,long>, tag<CT>>`；`<tuple<Both>, tag<tuple<Both>>>` | 条件 → true | 0 | **B-1** |
| `is_nothrow_move_constructible<tuple<TMNC>>` | std=0（`tuple(Tuple&&)` 条件，TMNC 移动可抛） | cxx14=1（tag 模型：`is_nothrow_move_constructible` C++98 分支=拷贝、C++14 分支判定 `X(T&&)`→拷贝构造；TMNC 可拷贝不抛） | **B-3**（载体固有，见 §5.3） |

> 注：`std=1` 对这些行成立是因为对拍类型 `int,long` 等元素本身不抛；换成可抛元素时 GCC 6.4 的条件形态会变 false，本库不写 `throw()` 从而行为与标准一致（异常传播，不 terminate）。

### 2.3 显式 trait 对拍（18 行，7 DIFF，全 B）

| 矩阵行 | cxx14 | std | 判定 |
|---|---|---|---|
| `nt_default<tuple<int,long>>` | 0 | 1 | **B-1**（GCC 6.4 默认 ctor 条件；`is_nothrow_default_constructible` 观测） |
| `nt_copy_assign<tuple<int,long>>`、`nt_move_assign<tuple<int,long>>` | 0 | 1 | **B-1**（赋值条件 noexcept） |
| `nt_ctor<tuple<int,long>, int, long>` | 0 | 1 | **B-1** |
| `nt_ctor<tuple<long,long>, ctag>`（`tag<CT>` 转换构造） | 0 | 1 | **B-1** |
| `nt_ctor<tuple<Both>, tag<tuple<Both>>>`（tag move 构造） | 0 | 1 | **B-1** |
| `nt_move_ctor<tuple<TMNC>>` | 1 | 0 | **B-3**（tag 模型固有；见 §5.3） |

C++98 档 trait 实测（g++ 13 / clang 18 一致；`trait_cxx98.cpp`）：

| 类型 | `nt_default` | `nt_copy_ctor` | `nt_move_ctor` | `nt_copy_assign` | `nt_move_assign` |
|---|---|---|---|---|---|
| `tuple<int,long>` | 0 | 1 | 1 | 0 | 0 |
| `tuple<BothC>`（`const T&` 可拷） | 0 | 1 | 1 | 0 | 0 |
| `tuple<ThrowC>`（拷贝可抛） | 0 | 0 | 0 | 0 | 0 |
| `tuple<>` | 1 | 1 | 1 | 1 | 1 |

> `is_nothrow_move_constructible<T>`：C++98 档按契约实现为 `is_nothrow_copy_constructible<T>`（B12）；C++14 档为 `is_nothrow_constructible<T, T&&>`。tuple 的 tag 移动构造用 `const tag<T>&` 参数，不参与 `T&&` 判定，故 C++14 档判到的是元素拷贝构造是否抛——这是载体模型固有边界（与 container 轮同款 B，见 `docs/验证/1.1.5/container.md` §5）。

## 3. P0 修复详情

统一做法：只对 GCC 6.4 / C++14 标准明确**无条件** `noexcept` 且体为纯引用/指针/字段访问的站点补 `throw()`；条件面一律不补（保持传播语义）；不改函数体、不改可观察行为、不新增重载。改动集中在单文件 `include/cxx14/tuple/tuple.hpp`：**67 处**（`67 insertions / 67 deletions`，全部为同行追加 ` throw()`）。

### 3.1 P0-1 `get` 族 12 处（GCC 6.4 `tuple:1247–1305` 无条件 `noexcept`）

- 前向声明 5 处：`get(tuple&)`、`get(const tuple&)`、`get(const tag<tuple>&)`、`get<_Tp>(tuple&)`、`get<_Tp>(const tuple&)`（`tuple.hpp:1876/1884/1892/1902/1911`）。
- 定义 5 处（`tuple.hpp:3572/3586/3600/3614/3628`）。
- 工具访问器 `__get_helper` 2 处（`tuple.hpp:3352/3359`）。
- 可抛性核对：index `get` 体为 `__get_helper<__i>(__t)` 编译期取 `_M_head` 引用；tag 形态 `get(const tag<tuple>&)` 体为 `return cxx14::get<__i>(__t.get());`（`__t.get()` 是 `cxx14::tag` 的引用 getter，仅引用绑定）；type `get` 体委托 index `get`（`cxx14::index_of` 仅类型计算）。均不调用用户 T 的拷贝/移动/构造。
- 影响：修复前 `noexcept(cxx14::get<0>(t))` 等 6 行对拍为 `0`，修复后为 `1`（矩阵 6 行消除）。

### 3.2 P0-2 `tie` 9 处（GCC 6.4 `tuple:1544` 无条件 `noexcept`）

- 0–8 元共 9 个重载（`tuple.hpp:3447/3451/3458/3465/3472/3479/3486/3493/3500`）。
- 可抛性核对：`tie()` 返回 `tuple<>()`；`tie(a0…)` 构造 `tuple<_T0&…>(__a0…)`，元素类型为引用，仅引用绑定，不构造/拷贝用户对象；`tuple<T&…>` 的构造走引用绑定路径，不抛。C++14 `tie` 异常规范为无条件 `noexcept`，且 `tie(...)= …` 的赋值异常仍传播（契约 #15）。
- 影响：矩阵 4 行（`tie()`、`tie(a)`、`tie(a,b)`、8 元）消除。

### 3.3 P0-3 `forward_as_tuple` 9 处（GCC 6.4 `tuple:1403` 无条件 `noexcept`）

- 0–8 元共 9 个重载（`tuple.hpp:3507/3511/3518/3525/3532/3539/3546/3553/3560`）。
- 可抛性核对：同 `tie`，仅构造 `tuple<_T0&…>` 引用绑定；C++98 返回 `tuple<T&…>`（非右值引用，既有 B，契约 #17），但接受重载的 `throw()` 与 GCC 6.4 无条件 `noexcept` 一致。
- 影响：矩阵 2 行（`forward_as_tuple()`、2 元）消除。

### 3.4 P0-4 `tuple<>::swap` 1 处（GCC 6.4 `tuple:860` 无条件 `noexcept`）

- `tuple.hpp:3269`：`void swap(tuple &) throw() {}`（空体，零操作）。
- 影响：矩阵 1 行（`tuple<> member swap`）消除。`tuple<>` 隐式特殊成员不受影响（仍平凡）。

### 3.5 P0-5 内部访问器 36 处（GCC 6.4 `_Head_base` / `_Tuple_impl` 无条件 `noexcept`）

- `_Head_base` 3 特化（EBO `true` / 值 `false` / 引用特化）的 `_M_head` &/const 共 6 处（`tuple.hpp:1001/1003/1025/1027/1058/1060`）。
- `_Tuple_impl` 各元数特化的 `_M_head` / `_M_tail` 静态访问器共 30 处（`tuple.hpp:1071/1076/1158/1163/1168/1170` 与 1257/1356/1455/1554/1653/1752 各 4 行）。
- 可抛性核对：全部为 `return __b;` / `return __t;` / `return __b._M_head_impl;` / `return _Base::_M_head(__t);` 引用或指针返回，无用户代码；GCC 6.4 同名访问器为无条件 `noexcept`（95/98/142/145、190/193/196/199、346/349）。
- 影响：不改变公开 `noexcept(expr)` 行，但保证 `get`/`__get_helper` 的内层调用同样不引入潜在抛出点，与 GCC 6.4 结构一致；由新增 C++14 测试 `TupleNoexcept.HeadTailAccessorsNoexcept` 直接断言内部访问器。

### 3.6 `throw()` 内可抛操作逐处核对（真实性红线）

| 类别 | 处数 | 体内操作 | 结论 |
|---|---|---|---|
| `get` 定义/声明、`__get_helper` | 12 | 引用返回、`_M_head` 调用、`index_of` 类型计算、`__t.get()` 引用 getter | 无可抛调用 |
| `tie` | 9 | 构造 `tuple<T&…>`（引用绑定） | 无可抛调用 |
| `forward_as_tuple` | 9 | 同上 | 无可抛调用 |
| `tuple<>::swap` | 1 | 空体 | 无可抛调用 |
| `_Head_base` / `_Tuple_impl` 访问器 | 36 | 引用/指针返回、`_Base::_M_head` 转发 | 无可抛调用 |

- 未给任何会调用用户 T 拷贝/移动/构造、分配器、比较器或用户 `swap` 的函数加 `throw()`：成员 `swap`、构造/赋值、tag 移动、`make_tuple`、`tuple_cat`、比较运算等全部保持无规范，与 GCC 6.4 条件形态及契约一致。
- 不涉及分配器（tuple 无 allocator）；`pair`/`utility` 不在本模块 P0 修改范围（见 §7）。
- `GET` 取 `tag` 形态：`__t.get()` 为 `cxx14::tag<tuple>::get()` 内建引用 getter（非用户可抛代码）。若用户对 `cxx14::tag` 做特化属未定义用法，不在审计范围。

## 4. 运行期异常传播与基础保证

- 既有覆盖（未改）：`tests/unit/tuple/tuple_construct_test.cpp:371–397` 构造抛异常→基本保证；`tests/unit/tuple/tuple_compare_test.cpp:162` `ThrowingComparisonPropagates`。
- 新增 C++98 单测 `tests/unit/tuple/tuple_noexcept_test.cpp`（8 TEST / 51 EXPECT）：`throw()` 成员指针正向检查（`get` 各形态、`tie`、`forward_as_tuple`、`tuple<>::swap`、`_M_head`/`_M_tail` 经 `get` 与直接取址）、运行期异常传播（构造/移动/拷贝/比较/swap）、基本保证断言。
- 新增 C++14 测试 `tests/cxx14/tuple/tuple_cxx14_noexcept_test.cpp`（5 TEST / 96 EXPECT）：
  - `NoexceptMatrixStable`：P0 站点 `noexcept(...)` 全为 true；B 条件面（成员/自由 swap、默认/转换构造、赋值、pair 互操作）为 false；`tuple<>` 成员 swap true；`make_tuple`/`tuple_cat`/比较无 `noexcept`。
  - `ThrowingSwapPropagates` / `ThrowingElementTagMovePropagates`：可抛元素 swap / tag 移动赋值抛异常原样传播、不 terminate、不吞异常；后者断言基础保证（抛出于写入前，b 保持原值、a 源不变）。
  - `UnionNotSwallowingNothrow`（组合断言：`noexcept` 与运行期路径不吞异常一致）、`HeadTailAccessorsNoexcept`、`ForwardAsTupleNoexcept`。
- 矩阵与测试一致性：`noexcept` 矩阵由生成探针与手工测试两路覆盖（探针 56 行 + 测试固定断言 P0/B 代表行）。

## 5. P1 / B 类边界登记

### 5.1 B-1 条件 noexcept 不补 `throw()`（21 行矩阵，见 §2.2/§2.3）

GCC 6.4 对 tuple 的默认构造、元素/转换/tag 构造、pair 互操作构造、拷贝/移动/转换赋值、成员与自由 `swap` 均为条件 `noexcept(expr)`（依赖元素/比较器是否 nothrow）。C++98 无 `noexcept(expr)`：若写无条件 `throw()` 会在元素抛异常时 terminate，比 C++14 更严，属禁止；故保持无异常规范，异常原样传播。契约 #7/#8/#9/#19/#20/#26 已如此约定，测试覆盖传播路径。

### 5.2 B-2 隐式特殊成员 / trait 观测（`is_nothrow_default_constructible`、`is_nothrow_move/copy_assignable`）

`tuple<int,long>` 的隐式拷贝构造为 noexcept（矩阵/实测一致）；默认构造、赋值因用户提供且无规范非 noexcept（std 对 `int,long` 为 true、本库为 false），归 B-1 随行；不为此加 `throw()`。

### 5.3 B-3 C++14 装载模型（tag / 右值）导致的 trait 假阴性/假阳性

- `is_nothrow_move_constructible<tuple<TMNC>>`：C++14 档 `is_nothrow_constructible<T, T&&>` 对 tag 类型走拷贝构造判定（tag 移动 ctor 形参是 `const tag<T>&`，不匹配 `T&&`），TMNC 可拷贝不抛 → cxx14=1；std=0（TMNC 移动可抛）。这是 tag 载体固有边界，与 container 轮一致（`docs/验证/1.1.5/container.md` §5）。
- `is_nothrow_constructible<tuple<…>, tag<…>>`：std 无 tag 类型，本库按 tag 构造是否 noexcept 判定（条件面），属载体新增 query 形态，登记即可。
- C++98 档 `is_nothrow_move_constructible<T>` 按契约退化为 `is_nothrow_copy_constructible<T>`（B12），故 `tuple<int,long>` 为 1；与 C++14 档（1）在无 tag/可抛拷贝混合类型上语义不同，已有文档（`docs/API分析/`）与 container 轮同款登记。

### 5.4 B-4 tag 移动/容器搬移与强保证

- `tuple` 构造/赋值内部的“移动”用 `cxx14::move`/`tag<T>` 表达（`tuple.hpp:997/1021/1124` 等 27 处 `move_if_noexcept` 调用点）；`move_if_noexcept` C++98 近似为 `move_traits<T>::nothrow_move`，默认 `has_tag_ctor<T>::value`（`move.hpp:826–875`），对嵌套容器/可 tag 移动类型视为 nothrow，不检查 `noexcept`。因此：
  - `tuple` 不声称强保证（契约 #26 为「异常原样传播」）；tag 移动抛异常时已写/已搬部分不回滚，仅基本保证（`ThrowingElementTagMovePropagates` 实测 b 保持原值）。
  - 可抛 tag 移动的元素不会被 `move_if_noexcept` 自动改走拷贝（选路只看 `has_tag_ctor`）；要达到强保证需用户类型自行处理（与 container 轮 B-4 同款）。
- 属 B 类设计边界，不改 `move.hpp`（move owner）；已在 §7 跨模块观察中登记。

### 5.5 B-5 `get<T>(const tag<tuple>&)` 不提供（既有 B，保留）

- 按类型 tag 右值 `get<T>(tag<tuple>)` 不提供；既有文档（`docs/API分析/api-comparison/tuple.md:86`、`docs/1.1.11/...`）与负向测试 `tests/negative/tuple/neg_get_type_on_tag_tuple_not_provided.cpp` 已登记为 B（C++98 无右值引用/alias 组合载体）；本轮未改、未删测试。

### 5.6 B-6 `tag<T>` 构造与 `cxx14::move` 非 noexcept（跨模块观察，非 tuple 范围）

- 用户写 `noexcept(T(cxx14::move(x)))` 时，因 `tag<T>::tag(T&)` 与 `move(T&)` 返回/构造未标 `throw()`，结果恒为 false，即使 `T` 的 tag 移动 ctor 是 `throw()`（`noexcept(T(tag))`/`is_nothrow_constructible<T, tag<T>>` 才是真值）。影响用户强保证/`static_assert` 判定；归 move owner（`include/cxx14/move/move.hpp`）。本轮 tuple 测试按正确 query 形态断言。已回报 lead；container 轮同款登记。

## 6. P2 与测试/文档

### 6.1 P2-1 专项测试缺口 → 新增 3 TU（含 trait 对拍）

- `tests/unit/tuple/tuple_noexcept_test.cpp`（C++98 档，8 TEST / 51 EXPECT / 443 行）+ `tests/cxx14/tuple/tuple_cxx14_noexcept_test.cpp`（C++14 档，5 TEST / 96 EXPECT / 326 行）。经 CMake GLOB 自动注册（`tests/unit/tuple/*_test.cpp`、`tests/cxx14/*/*_test.cpp`）；`-Werror` 下 g++/clang 均 0 告警（C++14 档已回避 g++ `-Wdeprecated-copy` 对用户提供 `operator=` 的隐式拷贝构造告警，改由 trait 覆盖拷贝构造 noexcept）。
- 另有 `tests/cxx14/tuple/tuple_cxx14_traits_test.cpp`（C++14 档，4 TEST / 121 项断言 / 389 行）：与 `std::tuple`/`std::pair` 逐项对拍 trait 语义（可构造/可转换/可赋值/默认构造/const 形态），tag 载体形态保持直接断言；C++98 三份单测只保留本库契约直接断言。见 §11。
- 探针（不入库）保留于 `/home/honor/桌面/tmp/cxx14-115-probes/tuple/`，可复现矩阵与基线对比（§10.2）。

### 6.2 P2-2 契约/文档

- `docs/test-contract/tuple.md` 全表核对：#10/#11 `get` 已写 `throw()`；#15 `tie`「赋值异常传播」；#17 `forward_as_tuple`「不抛」；#19/#20 `swap`「元素 swap 异常传播」；#7/#8/#9/#25/#26/#27 与实现一致。**契约无需修改**；本报告补全 P0/B 边界与证据。
- 既有 B（`get<T>(tag<tuple>)`、`forward_as_tuple` 返回 `tuple<T&…>`）文档与负向测试保留。

### 6.3 负向测试

- 既有 `tests/negative/tuple` 21 项全部通过（未删/未弱化）。
- 本轮未新增负向编译用例：`throw()` 是加重约束，其违反只能在“把函数地址赋给 `throw()` 成员指针”处暴露；C++98 标准对成员指针 `throw()` 的转换约束在部分编译器上不诊断为错误，无法作为稳定负向判据；负向 runner 又按 C++98 标准档且匹配规则不含编译器名，故以 C++14 对拍矩阵 + 正向成员指针测试 + 运行期传播测试覆盖（与 container 轮同策略，见 `docs/验证/1.1.5/container.md` §6.3）。`get<T>(tag<tuple>)` 缺口由既有负向测试覆盖。

## 7. 跨模块发现与风险

| 项 | 位置 | 证据 | 建议 |
|---|---|---|---|
| **utility owner P0（新发现）**：`get(pair)` 9 个重载全部缺 `throw()` | `include/cxx14/utility/utility.hpp:212/220/228/248/255/262/269/279/288` | GCC 6.4 `<utility>:221–246` 6 个 `get(pair)` 重载均为无条件 `noexcept`；本库对应形态 `noexcept` 应为真；`strip`/引用折叠仅类型计算，`__pair_get` 仅成员访问 | **utility owner 本轮按 P0 修**：index 3 重载（&/const&/tag）+ type 6 重载（first/second × &/const/tag）补 `throw()`；已回报 lead |
| `pair` 本体（utility 归属） | `include/cxx14/detail/container/pair.hpp:701` 成员 `swap`；`include/cxx14/utility/utility.hpp:298` free `swap(pair)` | GCC 6.4 `bits/stl_pair.h`：move assign 380–384 条件、`pair::swap` 415–417 条件、free swap 475–476 条件 | 仅 B 登记，无需补 `throw()`（本报告记录） |
| `tag<T>` / `cxx14::move` 非 noexcept | `include/cxx14/move/move.hpp` | `tag(T&)` ctor 与 `move` 返回未标 `throw()`；`noexcept(T(cxx14::move(x)))` 恒 false；`is_nothrow_constructible<T, tag<T>>` 为真值 | move owner 评估是否可无条件 `throw()`（与用户 `T` 无关的纯引用包装）；本模块不改，仅登记 |
| `move_if_noexcept` 不查 `noexcept` | `include/cxx14/move/move.hpp:826–875`（`move_traits<T>::nothrow_move` 默认 `has_tag_ctor<T>::value`） | 代码核对 + 运行期 `ThrowingElementTagMovePropagates`：可抛 tag 移动仍被选中 | 属 move owner 设计边界（B）；容器/tuple 不声称强保证，已登记 |
| `pair.hpp`/`utility.hpp` 共享归属 | 任务约定 pair 归 utility，tuple 仅审互操作面 | `pair.hpp` 无任何 tuple 相关 `throw()` 缺口（GCC 6.4 pair 仅条件形态） | 无本模块改动；跨模块项见上 |

- 风险：本机 oracle 为 libstdc++ 13（GCC 6.4 行为按头文件逐行核对）；`tuple<T1,T2>` 等特化/条件形态以 C++14 标准文本为准，三机严格验证由 1.1.5 收尾统一执行（§9.3）。
- 既有 `-Wdeprecated-copy` 风险仅出现在用户代码显式写 `noexcept(tuple copy)` 表达式（g++ 13 新告警，非本库回归；本库头文件/测试在 `-Werror` 下干净）。

## 8. 变更文件与提交

- 修改：`include/cxx14/tuple/tuple.hpp`（+67 / −67，仅 `throw()` 追加，无行为改动）。
- 新增：`tests/unit/tuple/tuple_noexcept_test.cpp`、`tests/cxx14/tuple/tuple_cxx14_noexcept_test.cpp`、`tests/cxx14/tuple/tuple_cxx14_traits_test.cpp`（1.1.5 测试侧对拍补齐）、`docs/验证/1.1.5/tuple.md`。
- 未改：`docs/test-contract/tuple.md`（已一致）、`tests/negative/tuple/*`、`move.hpp`、`type_traits.hpp`、`pair.hpp`、`utility.hpp`。
- 分支：`ver115/tuple`（基于 `84acc17ae`）；commit 见 `git log -1`（提交信息：`fix(tuple): 1.1.5 noexcept …`）。

## 9. 验证命令与结果

### 9.1 本机命令（2026-12-19，g++ 13.3 / clang++ 18.1，Ubuntu）

```bash
# 配置与构建（只做本模块相关目标）
cmake -S . -B /home/honor/桌面/tmp/cxx14-115-tuple-build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build /home/honor/桌面/tmp/cxx14-115-tuple-build -j2 \
  --target <21 个 tuple 相关目标：13 unit + 4 regression + 2 集成 + 2 C++14 TU>
# 测试
ctest --test-dir /home/honor/桌面/tmp/cxx14-115-tuple-build -R tuple --output-on-failure

# 负向测试
python3 tools/run_negative_tests.py --repo . --cxx g++ --module tuple --jobs 2

# 门禁
python3 tools/test_purity.py --repo . --module tuple --gate
python3 tools/check_contract_refs.py --repo . --module tuple
python3 tools/check_test_includes.py --repo .
python3 tools/check_license_headers.py --repo .
python3 tools/layer_guard.py --repo . --gate
python3 tools/check_layout.py --repo .

# 严格头编译（C++98 严格档 + C++14 档）
g++     -std=c++98 -pedantic-errors -Wall -Wextra -Werror -fsyntax-only -I include /home/honor/桌面/tmp/cxx14-115-probes/tuple/tuple_header.cpp
clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -fsyntax-only -I include /home/honor/桌面/tmp/cxx14-115-probes/tuple/tuple_header.cpp
g++     -std=c++14 -pedantic-errors -Wall -Wextra -Werror -fsyntax-only -I include /home/honor/桌面/tmp/cxx14-115-probes/tuple/tuple_header.cpp
clang++ -std=c++14 -pedantic-errors -Wall -Wextra -Werror -fsyntax-only -I include /home/honor/桌面/tmp/cxx14-115-probes/tuple/tuple_header.cpp
```

| 检查项 | 结果 |
|---|---|
| 构建（21 个 tuple 目标，含 3 个新 TU） | **RC=0**，0 警告（Release/Ninja，`-j2`） |
| `ctest -R tuple` | **21/21 PASS**（13 unit + 4 regression + 2 集成 + 2 个 C++14 TU：`tuple_cxx14_noexcept_test` 5 TEST / 96 EXPECT、`tuple_cxx14_traits_test` 4 TEST / 121 项断言） |
| negative tuple | **21/21 PASS**（`/home/honor/桌面/tmp/cxx14-115-probes/tuple/negative_tuple.log`） |
| test_purity | 15/15 PASS |
| check_contract_refs | 5/5 PASS |
| check_test_includes | PASS（1167 条 include / 21 个头） |
| check_license_headers | total=904 derived=68 self=836 bad=0 PASS |
| check_layer_guard | PASS（159 头 / 0 违规 / 0 悬空） |
| check_layout | PASS |
| 严格头编译 4 组合 | 全部 RC=0、日志 0 字节（`strict_*.log`） |
| noexcept 对拍矩阵 | TOTAL=56，基线 **DIFF=34** → 修复后 **DIFF=21**（13 行消除，余 21 行全 B） |
| trait 对拍矩阵 | TOTAL=18，DIFF=7（全 B，与基线持平） |

### 9.2 探针对拍可复现命令

```bash
P=/home/honor/桌面/tmp/cxx14-115-probes/tuple
# 修复后（工作区头）
g++ -std=c++14 -I include -o "$P/noexcept_matrix_new" "$P/noexcept_matrix.cpp" && "$P/noexcept_matrix_new"
g++ -std=c++14 -I include -o "$P/trait_matrix_new" "$P/trait_matrix.cpp" && "$P/trait_matrix_new"
# 基线（git archive HEAD 旧头解到 base_tree；当前 HEAD 仍为基线）
mkdir -p "$P/base_tree" && git archive HEAD include/cxx14 | tar -x -C "$P/base_tree"
g++ -std=c++14 -I "$P/base_tree/include" -o "$P/noexcept_matrix_old" "$P/noexcept_matrix.cpp" && "$P/noexcept_matrix_old"
g++ -std=c++14 -I "$P/base_tree/include" -o "$P/trait_matrix_old" "$P/trait_matrix.cpp" && "$P/trait_matrix_old"
```

- 输出存档：`matrix_old.out`（`TOTAL=56 DIFF=34`）、`matrix_new.out`（`TOTAL=56 DIFF=21`）、`trait_old.out`、`trait_new.out`（均 `TOTAL=18 DIFF=7`）。提交后基线须改用 `git archive 84acc17ae` 复现。
- 消除的 13 DIFF 行（`diff matrix_old.out matrix_new.out`）：`get<0>(lvalue)`、`get<0>(const lvalue)`、`get<0>(rvalue/tag)`、`get<int>(lvalue)`、`get<int>(const lvalue)`、`get<0>(ref tuple lvalue)`；`tie()`、`tie(a)`、`tie(a,b)`、`tie(a,b,l,a,b,l,a,b)`；`forward_as_tuple()`、`forward_as_tuple(a,b)`；`tuple<> member swap`。

### 9.3 跨机验证口径

- 本报告四轨在本机 Ubuntu（g++ 13.3 / clang++ 18.1）完成；三机严格验证由 1.1.5 收尾统一执行（`docs/验证/1.1.5-three-machine.md`）。
- C++14 档对拍 oracle 为 C++14 标准文本 + 本机 std 实现；GCC 6.4 参考按头文件行号给定。标准强制项（`get`/`tie`/`forward_as_tuple`/`tuple<>::swap` 等无条件 noexcept）以 `std::` 对拍 + 直接断言双锁定；条件形态按 §2.2/§5 登记。

## 10. 附录

### 10.1 逐文件改动清单

| 文件 | 改动 |
|---|---|
| `include/cxx14/tuple/tuple.hpp` | 67 处追加 ` throw()`：`_Head_base::_M_head` 6、`_Tuple_impl::_M_head/_M_tail` 30、`__get_helper` 2、`get` 前向声明 5 + 定义 5、`tie` 9、`forward_as_tuple` 9、`tuple<>::swap` 1 |
| `tests/unit/tuple/tuple_noexcept_test.cpp` | 新增（8 TEST / 51 EXPECT / 443 行） |
| `tests/cxx14/tuple/tuple_cxx14_noexcept_test.cpp` | 新增（5 TEST / 96 EXPECT / 326 行） |
| `tests/cxx14/tuple/tuple_cxx14_traits_test.cpp` | 新增（4 TEST / 121 项断言 / 389 行） |
| `docs/验证/1.1.5/tuple.md` | 新增（本报告） |

### 10.2 探针目录（`/home/honor/桌面/tmp/cxx14-115-probes/tuple/`，不入库）

`noexcept_matrix.cpp`（56 行 CMake 对拍矩阵）、`trait_matrix.cpp`（18 行 trait 对拍）、`trait_cxx98.cpp`（C++98 档 trait 实测）、`check_copy_ctor.cpp`（g++ `-Wdeprecated-copy` 行为核查）、`tuple_header.cpp`（严格头编译）、`base_tree/`（基线 `git archive` 头树）、`noexcept_matrix_{old,new}`、`trait_matrix_{old,new}`、`trait_cxx98{,_clang}`、`matrix_old.out`、`matrix_new.out`、`trait_old.out`、`trait_new.out`、`strict_{g++,clang++}_{c++98,c++14}.log`、`negative_tuple.log`、`edit_tuple_noexcept.py`（67 处补丁生成脚本）。

### 10.3 结论

- tuple 模块 1.1.5 P0 清零（5 类 / 67 处），无 P1 残留；P2 测试/文档补齐；B 类 6 组登记完整；跨模块发现 `utility` `get(pair)` 缺 `throw()` 已回报 lead。
- 全部验证在本机通过；三机严格验证待 1.1.5 打 tag 前统一执行。

## 11. 测试侧铁面口径与最终验证（2026-12-19）

### 11.1 最终口径

- 测试侧**零平台/编译器宏、零能力分档、零 `#if`（include guard 除外）、零跳过/放宽**：`tests/unit/tuple`、`tests/regression/tuple`、`tests/negative/tuple`、`tests/cxx14/tuple` 四目录不引用 trait 精确性/标准等级/编译器分支宏，不含 `GTEST_SKIP` 或条件早退。
- **C++14 标准对拍统一在 `tests/cxx14/tuple/`**：`tuple_cxx14_traits_test.cpp` 以 `-std=c++14` 对同一镜像类型分别计算 `cx::is_constructible/is_convertible/is_assignable/is_copy_assignable/is_move_assignable/is_default_constructible/is_copy_constructible` 与 `std::tuple`/`std::pair` 对应值并 `EXPECT_EQ`，覆盖 `tuple<>`、`tuple<int&>`、`tuple<const int>`、`tuple<const int&>`、`tuple<no_assign>`、`tuple<const int,int>`、`tuple<no_assign,int>`、`tuple<move_only_int>` 等形态；tag 载体（`tag<tuple>`/`tag<pair>` 的构造/转换/赋值）无 std 同名形态，保留直接断言。
- **C++98 单测只做本库契约直接断言**：`tests/unit/tuple/{conversions,special_members,const}_test.cpp` 的 trait/显式性断言均为 `EXPECT_TRUE/FALSE` 直接断言（不再使用 trait 精确性宏）；成员指针正向断言与运行期异常传播断言保留。
- **标准强制项**（`get`/`tie`/`forward_as_tuple`/`tuple<>::swap`/内部访问器等无条件 noexcept）以 `std::` 对拍 + 直接断言双锁定；**标准未规定/契约选择**项（条件 noexcept 21 行矩阵、`std::ignore` 赋值未列为 noexcept、tag 移动模型 trait 假阴性）以 cxx14 直接断言锁定并登记在 §2.1/§2.2/§5；`get<T>(const tag<tuple>&)` 不提供为既有 B，负向用例保留。
- **负向用例**：既有 `tests/negative/tuple` 21 项全部通过、未删未弱化；负向编译 0 新增（C++98 成员指针 `throw()` 转换在部分编译器不诊断，见 §6.3）。

### 11.2 最终测试清单与计数

| 测试 | 位置 | 规模 |
|---|---|---|
| C++98 专项 | `tests/unit/tuple/tuple_noexcept_test.cpp` | 8 TEST / 51 EXPECT / 443 行 |
| C++98 既有单测（trait 直接断言） | `tests/unit/tuple/{conversions,special_members,const}_test.cpp` | 保留，断言未删未弱化 |
| C++14 noexcept | `tests/cxx14/tuple/tuple_cxx14_noexcept_test.cpp` | 5 TEST / 96 EXPECT / 326 行 |
| C++14 trait 对拍 | `tests/cxx14/tuple/tuple_cxx14_traits_test.cpp` | 4 TEST / 121 EXPECT / 389 行 |
| 负向用例 | `tests/negative/tuple/*.cpp` | 21 项 |

### 11.3 两编译器最终复核结果（2026-12-19）

| 检查 | GCC 13.3 | Clang 18.1 |
|---|---|---|
| 构建（tuple 21 个 ctest 目标） | RC=0 | RC=0 |
| `ctest -R tuple` | 21/21 PASS（含 `tuple_cxx14_traits_test` 4/4） | 21/21 PASS |
| negative tuple | 21/21 PASS | —（负向 runner 按 GCC 口径） |
| `noexcept_matrix` / `trait_matrix` | `TOTAL=56 DIFF=21` / `TOTAL=18 DIFF=7`（全 B） | 同左（`-std=c++14` 实测） |

> 探针、矩阵输出与日志在 `/home/honor/桌面/tmp/cxx14-iron-probes/g5/` 与 `/home/honor/桌面/tmp/cxx14-115-probes/tuple/`，不入库。

### 11.4 整改历史（已废止）

- 1.1.5 早期 C++98 单测中的 trait 精确性闸门（`#include "support/cxx14_trait_exact.hpp"` 与 `CXX14_EXPECT_TRAIT_TRUE/FALSE` 共 31 行）已全部改为 `EXPECT_TRUE/FALSE` 直接断言；trait 标准语义对拍迁至 `tests/cxx14/tuple/tuple_cxx14_traits_test.cpp`。
- 1.1.5 五机适配轮曾删除 `tuple_cxx14_noexcept_test` 中 `noexcept(cx::ignore = 1) == noexcept(std::ignore = 1)` 一行对拍；`std::ignore` 赋值在 C++14 未列为 noexcept，属标准未规定项，最终以 cxx14 侧 `EXPECT_FALSE` 直接断言锁定并登记（§2.1/§5）。
- 全部 tuple 测试（unit/regression/negative/cxx14）注释已统一为条款/契约描述；断言未删未弱化。
- 上述历史处置不改变最终测试语义；最终状态以 §11.1–§11.3 为准。
