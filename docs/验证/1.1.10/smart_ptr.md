# 1.1.10 smart_ptr 验证报告（task-238）

> 轮次：1.1.10「类型 / 成员 / 模板属性」；任务：task-238（smart_ptr）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`；分支 `ver1110/integration`，HEAD `c64f4bf7`（含暂停快照 `02d60606`，基线 tag `1.1.9` = `cc587924`）；基准：`third_party/gcc-6.4/`（唯一统一基准，`include/c++/6/bits/` 与 `ext/`）；C++14 标准条款为语义准绳，宿主 `std::` 仅作标准强制可观察语义的对照。结论：**1 项 P0 已修**（`default_delete` 默认构造 C++14 trivial/POD/literal 属性），其余标准强制属性与 GCC 6.4 对齐或登记 B；无公开头/公开 API 变更；正向 27/27、负向 38/38（g++/clang++ 严格档）、契约/purity/独立 Ninja `ctest` 全绿。

## 0. 结论摘要

- **P0（1 项，已修）**：`include/cxx14/smart_ptr/detail/default_delete.hpp` 主模板与数组特化的默认构造在 1.1.9 及以前为 `{ }` 用户提供空体，C++11+ 档下 `default_delete<T>` 非 trivially default constructible / 非 POD / 非 literal（`[unique.ptr.dltr.dflt]` 要求 `constexpr default_delete() noexcept = default;`；GCC 6.4 `bits/unique_ptr.h:55-58/85-89` 与宿主 `std::default_delete` 均为 trivial/POD/literal）。修复为 C++11+ 档 `= default`（`CXX14_TT_CXX11` 门控），C++98 档保留 `{ }` 近似并登记 B；与 1.1.9 基线差异仅此 1 个 detail 头 +19 行，5 个公开头行数不变（5211 行）。
- **P1 / 新缺陷**：0 项。**B 类边界新增登记 5 项**（C++98 `{}` 近似；C++98 `_Conv_enable` 类模板默认实参垫片；宿主 std 对照口径；公开类非 final/非多态为 GCC/ABI 对齐；`default_delete` 空类/EBO）。
- **P2（已落盘）**：新增 C++14 正向 TU `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test.cpp`（425 行 / 4 TEST / 4 `CONTRACT:` 标记，覆盖 T1–T4）；新增负向 3 条（NEG-36/37/38，`NEG-STD: c++14`）；契约 `docs/test-contract/smart_ptr.md` 同步（§0/§1 T 组/§3/§6/§7/§15；57 条 A/B 行 A16/B41/C0/D0，292 标记/22 文件）；本报告。
- **验证**：g++ 15.2.0 / clang++ 22.1.2 严格档（`-O2 -Wall -Wextra -Werror -pedantic-errors`）C++14/C++98 全量 `27/27 PASS` ×2；负向 g++/clang++ 各 `38/38 PASS`（FAIL 0）；`check_contract_refs` 5/5 PASS；`test_purity --gate` 16/16 PASS；独立 Ninja 构建 62 步 RC=0、`ctest -R smart_ptr` `27/27`（`100% tests passed`）；`git diff --check` rc=0。
- **未执行**：三机 8 配置（打 tag 前由 lead 安排）、覆盖率/变异/ASan/TSan 重跑、`-m32`/i386 探针（本轮无 32 位特有面）；未 commit/切分支。`docs/验证/1.1.10/README.md` 索引由 lead/T1 维护，本报告不改。

## 1. 范围、口径与基线

### 1.1 写域与文件

| 类别 | 路径 | 本轮状态 |
|---|---|---|
| 库头（修复） | `include/cxx14/smart_ptr/detail/default_delete.hpp` | 已含于 HEAD `c64f4bf7`（相对 1.1.9 +19 行，156 行） |
| 公开头（只读核对） | `include/cxx14/smart_ptr/{smart_ptr.hpp,shared_ptr.hpp,shared_ptr_atomic.hpp,shared_ptr_base.hpp,unique_ptr.hpp}` | 未改；36/1014/329/2413/1419 = **5211 行** |
| 既有 detail 头（只读） | `include/cxx14/detail/smart_ptr/**`、`include/cxx14/detail/platform/**` | 未改（`type_traits_language.hpp` 仅被 `default_delete.hpp` 包含） |
| 新增正向测试 | `tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test.cpp` | 新建，425 行 / 4 TEST / 4 `CONTRACT:` 标记 |
| 新增负向测试 | `tests/negative/smart_ptr/neg_cxx14_{default_delete_const_mismatch,default_delete_array_const_mismatch,unique_ptr_array_derived_to_base}.cpp` | 新建 3 条（NEG-36/37/38，`NEG-STD: c++14`） |
| 契约 | `docs/test-contract/smart_ptr.md` | 更新 §0/§1/§3/§6/§7/新增 §15（582 行） |
| 报告 | `docs/验证/1.1.10/smart_ptr.md` | 本文件 |

未改：`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、`tools/**`、其它模块、既有测试/负向、`docs/验证/1.1.10/README.md`。未新增公开名字/宏/公开 TLS/属性消费点。

### 1.2 基准与口径

- 唯一基准：`third_party/gcc-6.4/`（`include/c++/6/bits/unique_ptr.h`、`shared_ptr.h`、`shared_ptr_base.h`、`shared_ptr_atomic.h`；`include/c++/6/ext/concurrence.h`）。
- C++14 标准条款：`[unique.ptr.dltr.dflt]`、`[unique.ptr.dltr.dflt1]`、`[unique.ptr.runtime.ctor]`、`[util.smartptr.badweak]`、`[meta.unary.prop]` 等。
- 宿主 `std::` 仅作标准强制可观察语义的补充对照；既有 B-1 差异（`is_move_constructible`/`is_convertible<nullptr_t, unique_ptr>` 等宿主 C++17 起语义变化）不纳入断言，保持 1.1.9 登记。
- 属性探针分两组：① `static_assert`/`is_*` 编译期对拍（宿主 `std::` 与 `cxx14::` 逐项）；② 源码 `grep`/行号证据（`= default`、`final`、虚析构、转换约束 helper、默认实参）。负向用编译失败（仅 `-c`）固化拒绝面。

### 1.3 基线（1.1.9，HEAD `c64f4bf7` 前）

- 1.1.9 发布：tag `1.1.9` = `cc587924`；smart_ptr 公开头 5211 行；`tests/cxx14/smart_ptr/` 7 TU/43 TEST；`tests/unit/smart_ptr/` 15 TU/163 TEST（+1 辅助 TU）；`tests/regression/smart_ptr/` 4 TU/4 TEST；负向 35 条；契约 501 行/53 行（A13/B40/C0/D0）。
- 1.1.10 暂停快照 `02d60606`（工作区冻结），复工 HEAD `c64f4bf7`；此前 `default_delete` P0 修复已包含在快照中，复工后完成测试/负向/契约/报告/门禁/独立 ctest。

## 2. 审计

### 2.1 方法与原始证据

- 源码定位：`grep -n "default_delete()" include/cxx14/smart_ptr/detail/default_delete.hpp`（修复前 `CXX14_DETAIL_CONSTEXPR ... { }` 两处）；对照 GCC 6.4 `bits/unique_ptr.h:55-58`（主模板）、`:85-89`（数组特化）、`:62-66/110-114`（转换约束）、`:752-764`（数组转换移动约束）。
- 属性探针（修复后，真实执行）：`/tmp/w118b-2-1110-work/traits_probe.cpp`，g++/clang++ 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests`；输出：

| 对象 | `is_trivial` | `is_pod` | `is_literal_type` | `is_empty` | `is_nothrow_default_constructible` | size/align |
|---|---|---|---|---|---|---|
| 旧模型 `struct { constexpr ...() noexcept { } }`（1.1.9 前形态） | 0 | 0 | 1 | 1 | 1 | 1/1 |
| `std::default_delete<int>` / `const int` / `int[]` / `const int[]` | 1 | 1 | 1 | 1 | 1 | 1/1 |
| `cxx14::default_delete<int>` / `const int` / `int[]` / `const int[]` | 1 | 1 | 1 | 1 | 1 | 1/1 |
| `std::unique_ptr<int>` / `cxx14::unique_ptr<int>` | `is_trivially_destructible=0`，size=8（一致） | — | — | — | — | — |

- 修复前探针（1.1.10 早期 `/tmp/w118b-2-1110` 轮次，已归档于会话压缩记录）：1.1.9 头下 `default_delete<int>` 的 `is_trivial`/`is_pod` 为 false、宿主 std 为 true；`unique_ptr`/`shared_ptr`/`weak_ptr`/`bad_weak_ptr`/`less`/`hash` 的 triviality/空类/sizeof/alignof 与宿主 std 对齐；其余差分均为已知 B-1 宿主 C++17 语义变化或实现定义项。
- 源码证据：公开类声明无 `final`（`grep` 命中均为注释/宏/内部计数块 `CXX14_DETAIL_FINAL`，非公开类）；`bad_weak_ptr : public std::exception` 且具虚析构/多态（`bits` 对齐）；`default_delete`/`less`/`owner_less`/`hash` 空类；`detail/default_delete.hpp` 转换约束 `_Conv_enable<_Up>` 主模板 `is_convertible<_Up*, _Tp*>`、数组 `is_convertible<_Up(*)[], _Tp(*)[]>`；`operator()` 非 `noexcept`（GCC 6.4 `:71-80/117-126` 同）。
- 负向拒绝面宿主对照：`/tmp/w118b-2-1110-work/neg/{p36,p37,p38}.cpp` 与 `s36/s37/s38.cpp`（`std::` 版本）中，NEG-36/37/38 场景在两编译器下均被拒绝（g++：`no matching function for call ...` + `no type named 'type' in 'struct std::enable_if<false, void>'`；clang++：`no matching constructor for initialization of ...`）。

### 2.2 逐项结论（A–D 对照 §6）

| 审计项 | 标准/基准要求 | 修复前 | 修复后 | 结论 |
|---|---|---|---|---|
| `default_delete<T>`/`<T[]>` 默认构造 trivial/POD/literal/nothrow | `[unique.ptr.dltr.dflt]`：`constexpr default_delete() noexcept = default;`；GCC 6.4 `bits/unique_ptr.h:55-58/85-89` | `{ }` 用户提供 → `is_trivial=0`/`is_pod=0`（C++11+ 档） | C++11+ 档 `= default` → 与宿主 std 逐项一致；C++98 档保留 `{ }`（B） | **A（P0-1，已修）** |
| `default_delete` 转换构造约束 | `is_convertible<_Up*, _Tp*>` / 数组 `is_convertible<_Up(*)[], _Tp(*)[]>`（GCC 6.4 `:62-66/110-114`） | C++98 载体 `_Conv_enable` 类模板默认实参垫片，行为正确 | 不改；正/负向（NEG-36/37）验证 | A（载体 B 登记） |
| `unique_ptr<T[]>` 转换移动约束 | 数组不协变；`is_convertible<_Up(*)[], element_type(*)[]>`（GCC 6.4 `:752-764`） | 已约束；行为正确 | 不改；正/负向（NEG-38）验证 | A |
| 公开类 `final`/多态/虚析构 | 标准不要求公开类非 final；GCC 6.4 公开类无 `final`；仅 `bad_weak_ptr` 为多态异常 | 一致 | 不改；T4 对拍 | B（GCC/ABI 对齐） |
| `default_delete`/`less`/`owner_less`/`hash` 空类与 EBO | GCC/ABI 口径（标准只要求对象大小可表示） | 一致 | 不改；T4 对拍 | B |
| 默认实参/默认模板实参 C++98 载体 | GCC 6.4 C++11 语法；本库 C++98 兼容载体 | 一致（1.1.9 已登记） | 不改 | B（既有 §7.9） |
| 宿主 std 对拍面 | 仅标准强制可观察属性 | 既有 B-1 差异存在 | 不新增断言 | B（既有） |

### 2.3 与 GCC 6.4 的差异登记（B 类，不修）

1. **C++98 `default_delete` 默认构造**：纯 C++98 无 `= default`，保留 `{ }` 空体近似，不能表达 trivial/POD/literal；C++11+ 档已修。消费者在 C++98 档不应依赖 `default_delete` 的 triviality 属性。
2. **C++98 转换约束载体**：`_Conv_enable<_Up>` 类模板默认模板实参垫片表达 GCC 6.4 的函数模板默认模板实参约束（`C++11` 语法）；正/负向行为一致。
3. **宿主 std 对照口径**：`is_move_constructible`、`is_convertible<nullptr_t, unique_ptr>` 等属宿主 C++17 起语义变化（1.1.9 B-1），不纳入本轮属性断言。
4. **公开类属性（T4）**：非 `final`/非多态/无虚析构仅与 GCC 6.4/ABI 公开声明对齐，非标准强制承诺；`bad_weak_ptr` 的标准多态异常属性（派生 `std::exception`）由 T4 锁定。
5. **`default_delete` 空类尺寸/EBO**：`is_empty`/`sizeof==1` 属 GCC/ABI 口径，非标准强制；与 GCC 6.4 对拍，不构成可移植性保证。

## 3. P0 判定与修复

### 3.1 P0-1：`default_delete` 默认构造为 `{ }`（C++11+ 档 trivial/POD/literal 属性丢失）

- **判定**：C++14 标准强制可观察属性面（类型属性）；`[unique.ptr.dltr.dflt]`（主模板）与 `[unique.ptr.dltr.dflt1]`（数组特化）规定 `constexpr default_delete() noexcept = default;`。1.1.9 及以前 `detail/default_delete.hpp` 两处均写 `CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }`，使默认构造为「用户提供」，C++14 档 `std::is_trivial<default_delete<T>>`、`is_pod` 为 false，且 `is_trivially_default_constructible`/`is_trivially_copy_constructible` 等同属 false；用户代码若依赖 `default_delete` 作为 trivially default constructible 的字面类型/空基类载体（如 `unique_ptr<T, default_delete<T>>` 的平凡性、模板特化分发）即产生可观察差异。属本轮唯一 P0（A 类对照）。
- **证据**：修复前探针 `triv=0/pod=0` vs 宿主 std `triv=1/pod=1`；GCC 6.4 `bits/unique_ptr.h:55-58/85-89` 为 `= default`；源码两处 `{ }`。
- **修复**：`include/cxx14/smart_ptr/detail/default_delete.hpp`（+19 行）：增 `#include <cxx14/detail/platform/compiler/type_traits_language.hpp>`；主模板与数组特化的默认构造改为：

```cpp
#if CXX14_TT_CXX11
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT = default;
#else
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }
#endif
```

- **验证**：修复后 `traits_probe`（g++/clang++ 严格档）主模板/数组特化 × `int`/`const int`/`int[]`/`const int[]` 的 `is_trivial`/`is_pod`/`is_literal_type`/`is_empty`/`is_nothrow_default_constructible`/size/align 与宿主 std 逐项一致；新 TU T1 以 `static_assert` + `constexpr` 对象 + 运行期删除锁定；`unique_ptr<int>` 仍为非平凡析构（size=8，与 std 一致）；既有 1.1.6–1.1.9 正/负向全部不回退。
- **非 P0 边界**：C++98 档无法表达 `= default`，保留 `{ }`（B，§7.10）；`default_delete` 转换约束/数组协变等标准强制约束在 1.1.9 已满足，本轮仅补回归（NEG-36/37/38）。

## 4. 测试变更

### 4.1 新增正向（C++14 属性 TU）

- 文件：`tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test.cpp`（425 行；4 TEST / 1 suite `SmartPtrCxx14AttrTraits`；4 个 `// CONTRACT: smart_ptr:T*` 标记）。
- 入口：只 `#include <cxx14/smart_ptr/smart_ptr.hpp>` + 标准头 + gtest；无平台/编译器/标准宏、无条件编译、无 detail include、无内部宏。
- T1 `DefaultDeleteDefaultCtorIsTrivialLiteralAndNoexcept`：主模板/数组特化（`int`/`const int`/`int[]`/`const int[]`）`is_trivial`/`is_trivially_default_constructible`/`is_trivially_copyable`/`is_trivially_copy_constructible`/`is_trivially_move_constructible`/`is_trivially_destructible`/`is_pod`/`is_standard_layout`/`is_literal_type`/`is_empty`/`is_nothrow_default_constructible`/`noexcept(D())`/`sizeof==1`/`alignof==1` 与 `std::default_delete<T>` 逐项对拍；`constexpr` 对象（4 个）；运行期单对象/数组删除。
- T2 `DefaultDeleteConversionConstraintsGcc64`：`std::is_convertible`/`is_constructible` 正反（派生→基、`T*`→`const T*`、`int*`→`const int*`、`T[]`→`const T[]` 允许；去 const/降派生/跨类型/数组↔单对象拒绝）；运行期派生/基虚析构计数、`const` 删除器、数组 `delete[]` 计数。
- T3 `UniquePtrArrayConversionConstraintsGcc64`：`cxx14::is_constructible<unique_ptr<...>, const cxx14::tag<unique_ptr<...>>&>`、裸指针构造正反（`base[]` 拒 `derived*`、收 `base*`；`const T[]` 收 `T*`）、数组↔单对象拒绝；运行期 `unique_ptr<arr_elem[]>`→`unique_ptr<const arr_elem[]>` 转移与 `delete[]` 计数。
- T4 `PublicClassesNonFinalAndGcc64Attributes`：13 个公开类 `!std::is_final`（`bad_weak_ptr`/`shared_ptr`/`weak_ptr`/`unique_ptr`/`unique_ptr[]`/`enable_shared_from_this`/`default_delete`/`default_delete[]`/`less`/`owner_less` shared&weak/`hash` shared&unique）；`is_polymorphic`/`has_virtual_destructor` 仅 `bad_weak_ptr` 为真且 `is_base_of<std::exception, bad_weak_ptr>`；`default_delete`/`less`/`owner_less`/`hash` `is_empty`；运行期 `throw bad_weak_ptr()` 经 `catch(const std::exception&)`。

### 4.2 新增负向（C++14，3 条）

| # | 文件 | 拒绝语义 | 修复前/错误风险 |
|---|---|---|---|
| NEG-36 | `tests/negative/smart_ptr/neg_cxx14_default_delete_const_mismatch.cpp` | `default_delete<int>` 不得从 `default_delete<const int>` 构造（`const int*` 不可转 `int*`） | 约束缺失/方向反 → 编译通过（COMPILED → FAIL） |
| NEG-37 | `neg_cxx14_default_delete_array_const_mismatch.cpp` | `default_delete<int[]>` 不得从 `default_delete<const int[]>` 构造（数组去 const 反向） | 同上 |
| NEG-38 | `neg_cxx14_unique_ptr_array_derived_to_base.cpp` | `unique_ptr<Base[]>` 不得接管 `unique_ptr<Derived[]>`（数组不协变，否则 `delete[]` 经基类指针释放派生数组 UB） | 约束缺失 → 编译通过（COMPILED → FAIL） |

三文件均 `NEG-STD: c++14`、`NEG-EXPECT`/`NEG-LINE` 各恰一、仅含公开聚合头；`NEG-EXPECT` 为 `(no matching function|no matching constructor|no viable|cannot convert|no match for|no type named)`；宿主 std 同场景同样拒绝。

### 4.3 测试与契约行映射

| 契约行 | 测试锚点 | 覆盖 |
|---|---|---|
| T1 | `smart_ptr_cxx14_attr_traits_test.cpp:TEST(SmartPtrCxx14AttrTraits, DefaultDeleteDefaultCtorIsTrivialLiteralAndNoexcept)` | 默认构造 trivial/POD/literal/empty/nothrow/size/align + 对拍 + constexpr/运行期删除 |
| T2 | `...:TEST(SmartPtrCxx14AttrTraits, DefaultDeleteConversionConstraintsGcc64)`；NEG-36/37 | `default_delete` 主模板/数组转换约束正反 + 运行期；负向拒绝面 |
| T3 | `...:TEST(SmartPtrCxx14AttrTraits, UniquePtrArrayConversionConstraintsGcc64)`；NEG-38 | `unique_ptr<T[]>` 转换移动/裸指针构造约束正反 + 运行期；数组协变拒绝 |
| T4 | `...:TEST(SmartPtrCxx14AttrTraits, PublicClassesNonFinalAndGcc64Attributes)` | 13 公开类非 final/仅 `bad_weak_ptr` 多态虚析构/空类/异常捕获 |
| §3 NEG-36/37/38 | 上述 3 文件 | `NEG-STD: c++14`；两编译器 38/38 PASS |

### 4.4 计数（实测）

| 项 | 1.1.9 基线 | 1.1.10 实测 | 变化 |
|---|---|---|---|
| 公开头行数 | 36/1014/329/2413/1419 = 5211 | 36/1014/329/2413/1419 = **5211** | 0（detail 头 156 行，+19） |
| `tests/cxx14/smart_ptr/` | 7 TU / 43 TEST | **8 TU / 47 TEST** | +1 TU / +4 TEST |
| `tests/unit/smart_ptr/` | 15 TU / 163 TEST（+1 辅助） | 15 TU / 163 TEST（+1 辅助） | 0 |
| `tests/regression/smart_ptr/` | 4 TU / 4 TEST | 4 TU / 4 TEST | 0 |
| 正向 TU 合计 | 26 | **27** | +1 |
| 负向 | 35 | **38** | +3（NEG-36/37/38） |
| 契约 §1 | 53 行（A13/B40/C0/D0） | **57 行（A16/B41/C0/D0）** | +4（T1–T3 A、T4 B） |
| 契约标记 | — | **292 个 / 22 文件** | +4 标记 / 1 文件（新 TU） |

## 5. P1 / B / C 登记

- **P1**：0 项（无标准强制语义未修项）。
- **C**：0 项（无「本库不提供」的新增拒绝面；本轮负数 NEG-36/37/38 均为「约束拒绝」）。
- **B（新增 5 项，§7.10 / §15.1）**：
  1. C++98 `default_delete` 默认构造保留 `{ }` 近似，无法表达 trivial/POD/literal（纯 C++98 无 `= default`）。
  2. `default_delete` 转换约束 / `unique_ptr<T[]>` 转换约束的 C++98 载体使用 `_Conv_enable` 类模板默认模板实参垫片（GCC 6.4 为函数模板默认模板实参），行为一致。
  3. 宿主 std 仅取标准强制可观察属性对拍；既有 B-1 差异（`is_move_constructible`/`is_convertible<nullptr_t, unique_ptr>` 等）不新增断言。
  4. 公开类非 `final`/非多态/无虚析构属 GCC 6.4/ABI 对齐属性，非标准强制（T4 登记，不承诺）。
  5. `default_delete` 空类/EBO（`is_empty`/`sizeof==1`）属 GCC/ABI 口径，非标准强制。

## 6. P2 与契约同步

- `docs/test-contract/smart_ptr.md`（582 行）：§0（维护注记/完成状态/A-D/行数注记/`unique_ptr.hpp` 覆盖列）；§1 新增 T 组 4 行（T1–T3 A、T4 B）；§3 负向 38 例（NEG-36/37/38 + 1.1.10 运行证据）；§6 计数与 1.1.10 条目；§7 第 10 项边界；新增 §15（15.1 审计结论、15.2 改动清单、15.3 映射、15.4 验证、15.5 残留/交接）。§13（1.1.8）/§14（1.1.9）历史保持不动。
- 行号引用：本报告与契约 §15 使用当前 HEAD `c64f4bf7` 行号；`default_delete.hpp` 现 156 行（原 137 行，+19）。
- `docs/验证/1.1.10/README.md` 模块状态行（smart_ptr `待处理` → 完成/报告链接）由 lead/T1 更新，本 worker 未改。
- 未新增/修改 CMake、tools、其它契约或报告。

## 7. 验证命令与结果

> 环境：`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)`；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`；构建/探针目录 `/tmp/w118b-2-1110-work/`、独立 CMake 构建 `/home/wpx/桌面/tmp/cxx14-1110-build-w118b-2/`。

### 7.1 严格档正向（C++14 新 TU + C++98 既有）

命令（g++ 全量驱动 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-2/run_tests.sh`；clang++ 等价循环 `/tmp/w118b-2-1110-work/run_clang.sh`，严格旗标 `-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest`，C++14 档 `-std=c++14`、C++98 档 `-std=c++98`，链接 gtest 静态库）：

```text
PASS c++14 tests/cxx14/smart_ptr/smart_ptr_cxx14_attr_traits_test [4 tests from 1 test case]
PASS c++14 tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test [5 tests from 1 test case]
... (cxx14 8 TU)
PASS c++98 tests/unit/smart_ptr/shared_ptr_test [19 tests from 1 test case]
... (unit 15 TU)
PASS c++98 tests/regression/smart_ptr/hunt_r1_c4_01_test [1 test from 1 test case]
... (regression 4 TU)
TOTAL pass=27 fail=0 failnames=        # g++ 与 clang++ 均 27/27 PASS
```

新 TU 结果：g++ `4/4 PASS`、clang++ `4/4 PASS`（`SmartPtrCxx14AttrTraits`，0 告警）。

### 7.2 负向（g++ / clang++）

```text
$ python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4 --module smart_ptr
smart_ptr/neg_cxx14_default_delete_array_const_mismatch.cpp         PASS
smart_ptr/neg_cxx14_default_delete_const_mismatch.cpp               PASS
smart_ptr/neg_cxx14_unique_ptr_array_derived_to_base.cpp            PASS
小结：38 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
$ python3 tools/run_negative_tests.py --repo . --cxx clang++ --jobs 4 --module smart_ptr
小结：38 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
```

- 诊断（g++）：`error: no matching function for call to 'cxx14::default_delete<int>::default_delete(cxx14::default_delete<const int>&)'` / `... 'cxx14::unique_ptr<base []>::unique_ptr(...)'`，命中 `NEG-EXPECT`，error 行落在 `NEG-LINE` 窗口；clang++：`no matching constructor for initialization of ...`。
- 宿主 std 对照（`/tmp/w118b-2-1110-work/neg/s36.cpp,s37.cpp,s38.cpp`）：g++/clang++ `-std=c++14` 同样报 `no matching function`/`no matching constructor`（+ `enable_if<false>`），方向一致。

### 7.3 属性探针

```text
$ g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests /tmp/w118b-2-1110-work/traits_probe.cpp -o /tmp/w118b-2-1110-work/traits_g++
$ /tmp/w118b-2-1110-work/traits_g++   # clang++ 同
old_model: { } (pre-1.1.10)   triv=0 pod=0 lit=1 empty=1 nothrow=1 sz=1 al=1
std: default_delete<int> triv=1 pod=1 lit=1 empty=1 nothrow=1 sz=1 al=1
cxx: default_delete<int> triv=1 pod=1 lit=1 empty=1 nothrow=1 sz=1 al=1
std/cxx: default_delete<const int>、int[]、const int[] 均 triv=1 pod=1 lit=1 empty=1 nothrow=1 sz=1 al=1
std/cxx: unique_ptr<int> is_trivially_destructible=0 size=8
```

### 7.4 契约、纯度、格式

```text
$ python3 tools/check_contract_refs.py --repo . --module smart_ptr
   契约文件：1 个；A/B 接口契约行：57 条；B 边界行：0 条；契约标记：292 个（22 个文件）
   smart_ptr A/B 接口契约行覆盖 ... PASS
   ... 契约文档可解析 / 标记指向真实行 / 所在文件含 TEST / 格式合法 PASS
   小结：5 项，FAIL 0 项
$ python3 tools/test_purity.py --repo . --module smart_ptr --gate
   规则计数：R1=0 ... R16=0；小结：16 项，FAIL 0 项
$ git diff --check
   rc=0
```

### 7.5 独立 Ninja 构建 + ctest

```text
$ cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-build-w118b-2 -G Ninja -DCMAKE_BUILD_TYPE=Release
-- Configuring done (1.6s)
-- Generating done (0.4s)
$ ninja <27 个 smart_ptr 测试目标>    # 62 步
[62/62] Linking CXX executable tests/cxx14_test_cxx14_smart_ptr_smart_ptr_cxx14_virtual_override_final_test
BUILD_RC=0
$ ctest -N -R smart_ptr | tail -1
Total Tests: 27
$ ctest -R smart_ptr --output-on-failure -j4
100% tests passed, 0 tests failed out of 27
Total Test time (real) =   0.07 sec
```

### 7.6 未执行声明

- 未 commit/切分支/推送；未执行 `git checkout/restore/stash/clean`；未触碰其它 worker 改动。
- 未做三机 8 配置严格验证（1.1.10 打 tag 前由 lead 安排）；未做覆盖率（`coverage_report`）、变异、ASan/TSan 重跑（非本轮门禁；1.1.9 历史结论保持）——本报告不声称这些项的新结果。
- 未做 `-m32`/i386 探针（本轮属性项无 32 位特有面）。
- 未更新 `docs/验证/1.1.10/README.md` 索引与其它模块报告/契约。

## 8. 跨模块风险、遗留与交接

- **跨模块**：本轮只改 `include/cxx14/smart_ptr/detail/default_delete.hpp`（已含于 HEAD）+ smart_ptr 测试/负向/契约/报告；未改 `include/cxx14/detail/platform/**`、`tools/**`、CMake、其它模块。`type_traits_language.hpp` 的 `CXX14_TT_CXX11` 为既有平台宏，仅新增一个消费点（detail 头内），未新增宏；其值语义「C++11 及以上」与 `= default` 可用性一致。
- **与其它 1.1.10 模块**：其它 worker 同时在改 container/concurrency/type_traits 等（独立写域）；其构建与测试由各自负责，本轮独立构建目录验证 smart_ptr 27/27。
- **遗留**：无未决 P0/P1；B 类 5 项已登记 §7.10/§15.1；P2 全部落盘（新 TU、3 负向、契约、报告、§15）。
- **交接**：lead/T1 可将 `docs/验证/1.1.10/README.md` 的 smart_ptr 行置为「完成」并链接本报告；当前工作树相对 HEAD 的 smart_ptr 未提交改动为：新 TU 1 个、新负向 3 个、`docs/test-contract/smart_ptr.md`、本报告（`detail/default_delete.hpp` 修复已在 HEAD `c64f4bf7`）。

## 9. 结论

- smart_ptr 在 1.1.10「类型 / 成员 / 模板属性」审计中确认 **1 项 P0**（`default_delete` 默认构造 `= default` 缺失导致 C++14 trivial/POD/literal 属性与标准/GCC 6.4 不一致），已修（C++11+ 档 `= default`，C++98 档 `{ }` 近似登记 B）；公开头无变更，无新增公开 API/宏/TLS。
- 负向 NEG-36/37/38 与正向 T1–T4 成对锁定 `default_delete`/`unique_ptr<T[]>` 约束与属性面；两编译器严格档 27/27、负向 38/38、契约 57 行/292 标记、purity 16/16、独立 Ninja `ctest` 27/27 全部真实通过。
- 剩余均为 B 类载体/ABI 边界与未执行项声明；无跨模块阻塞，交 lead 汇总 1.1.10 发布。
