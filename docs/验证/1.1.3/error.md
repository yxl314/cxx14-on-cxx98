# error —— 1.1.3 特殊成员 / delete / default / 访问控制 审查与验证

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.3 / 第一轮（属性族：**特殊成员 / delete / default / 访问控制**） |
| 模块 | `error`（`include/cxx14/error/**`、`tests/unit/error/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-113-worktrees/error`，分支 `ver113/error`，基线 `53e99d18`（1.1.2 集成，tag `1.1.2`） |
| 审查清单 | `接口属性审查范围.md` §2.3（特殊成员）/§2.8（访问控制）/§5；`docs/1.1.3计划书.md` 风险项：“删除接口公开可调用；move-only 可拷贝；default 改变 trivial/aggregate；访问控制失效” |
| C++14 参照 | `third_party/gcc-6.4/include/c++/6/system_error`、`bits/exception_ptr.h`、`bits/nested_exception.h` + 本机 libstdc++ `-std=c++14` |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`；C++14 模式探针用于特殊成员/trivial/访问对拍 |
| 结论 | **P0 = 0**：`error_code`/`error_condition`/`error_category`/`system_error`/`exception_ptr`/`nested_exception` 的特殊成员、平凡性、可构造性、虚析构、`=delete`（私有近似）与访问控制逐项与 C++14 参照一致（C++14 模式 std 对拍 **0 差异**）。P1/B 5 项、P2 3 项登记；**无库源码改动**；新增 7 条特殊成员/访问控制回归 TEST。 |

---

## 0. C++14 参照事实（特殊成员 / 访问面）

GCC 6.4 `<system_error>`、`bits/exception_ptr.h`、`bits/nested_exception.h`：

- `error_category`：`constexpr error_category() noexcept = default;`（**public**）；`virtual ~error_category();`；`error_category(const error_category&) = delete;`、`operator=(const error_category&) = delete;`；纯虚 `name()`/`message(int)`；虚 `default_error_condition`/`equivalent`；成员比较 `operator</==/!=`（`operator<` 用 `std::less<const error_category*>` 严格全序）；私有 `_M_message(int) const`（CXX11 COW/SSO ABI 兼容）；
- `error_code` / `error_condition`：无用户声明拷贝/赋值/析构 → **平凡拷贝 + 平凡析构**（trivially copyable）；默认构造置 `system_category()` / `generic_category()`；非 explicit 的 `(int, const error_category&)` 与模板枚举构造；私有 `_M_value`/`_M_cat`；
- `system_error`：`virtual ~system_error() noexcept;`（用户声明，抑制隐式 move）；隐式拷贝构造/赋值；非 explicit 的 `error_code`（可默认实参）等 6 个构造；私有 `_M_code`；
- `exception_ptr`：默认/拷贝/移动构造、拷贝/移动赋值、析构、`swap` 均**用户提供**（ABI 引用计数 → 非平凡）；私有 `_M_exception_object`、`_M_addref/_M_release/_M_get`、`explicit exception_ptr(void*)`；public `explicit operator bool`、`__cxa_exception_type()`；
- `nested_exception`：`nested_exception() noexcept`；拷贝构造/赋值 `= default`；`virtual ~nested_exception() noexcept`；私有 `exception_ptr _M_ptr`；`rethrow_nested() const`、`nested_ptr() const`；
- 删除/不提供项（本库既有 C/D 政策）：`copy_exception`（D）、`get_terminate`/`uncaught_exception`/`unexpected*`（D）、`hash<error_code>`（C，本库无 `<functional>` 公共面）、`get_new_handler`/`bad_array_new_length`/`type_info::hash_code`（C）。

## 1. 特殊成员 / 平凡性对拍（C++14 模式 std vs cxx14）

探针 `/home/wpx/桌面/tmp/error-113-probes/traits_probe.cpp`、`probe2.cpp`：同一段 C++14 探测代码分别对 `std` 与 `cxx14` 编译运行，**全部输出 0 行差异**。

| 类型 | C++14 参照（std） | cxx14 现状 | 判级 |
|---|---|---|---|
| `error_code` | def=1 copy=1 assign=1 trivCopy=1 trivCopyC=1 trivCopyA=1 trivDtor=1 trivDefCtor=0 stdlayout=1 size=16 | 同（逐项一致） | — |
| `error_condition` | 同上 | 同 | — |
| `error_category`（派生 `MyCat`） | poly=1 abstract=1 copyC=0 copyA=0 trivCopy=0 trivDefCtor=0 | 同 | — |
| `system_error` | def=1 copy=1 assign=1 trivCopy=0 trivDtor=0 poly=1 | 同 | — |
| `exception_ptr` | def=1 copy=1 assign=1 moveC=1 moveA=1 trivCopy=0 trivDtor=0 stdlayout=1 size=8 | 同 | — |
| `nested_exception` | def=1 copy=1 assign=1 poly=1 trivCopy=0 | 同 | — |
| `DerivedNested` | poly=1 copyC=1 copyA=1 moveC=1 moveA=1 trivCopy=0 | 同 | — |
| `errc` | （enum class，见 §4 边界） | struct 模拟 | B |

**C++98 档 trait 交叉验证**（`cxx98_probe.cpp`）：`error_code`/`error_condition` `trivCopy=1/trivDtor=1/trivDefCtor=0/stdlayout=1`；`exception_ptr`/`system_error`/`nested_exception` `trivCopy=0`；`error_category` `poly=1 abstract=1 copyC=0 copyA=0`。注：C++98 档 `is_copy_constructible<MyCat>` 等对**私有**成员判定保守（type_traits BUG-TT-003 类边界，见 §3），访问/删除拒绝以编译探针与负向用例为准。

## 2. 构造 / 转换矩阵（C++14 模式对拍，0 差异）

| 项 | std | cxx14 |
|---|---|---|
| `errc → error_condition` 可隐式转换 | 1 | 1 |
| `errc → error_code` 不可转换 | 0 | 0 |
| `error_code → system_error` 可隐式转换 | 1 | 1 |
| `int → error_code` / `int → error_condition` | 0 / 0 | 0 / 0 |
| `error_code(int, const error_category&)` | 1 | 1 |
| `error_code(errc)` / `error_condition(errc)` | 0 / 1 | 0 / 1 |
| `error_code& = errc` / `error_condition& = errc` | 0 / 1 | 0 / 1 |
| `system_error` 默认 / `(int,cat)` / `(error_code,string)` | 1 / 1 / 1 | 1 / 1 / 1 |
| `exception_ptr` 默认 / `int` / `nullptr_t` 构造 | 1 / 0 / 1 | 1 / 0 / 1 |
| `nested_exception` 默认 / 拷贝构造 | 1 / 1 | 1 / 1 |
| `error_category` / `MyCat` 拷贝构造、拷贝赋值 | 0 / 0 | 0 / 0 |

## 3. `=delete` / private 与访问控制

| # | 项 | C++14 属性 | cxx14 现状 | 证据 | 判级 |
|---|---|---|---|---|---|
| 1 | `error_category` 拷贝构造 | `= delete`（public deleted） | `private:` 未定义声明 | 负向 `neg_error_category_copy.cpp`（PASS）；探针 `MyCat.copyC=0`（C++14 模式） | A/B（错误形态 P2） |
| 2 | `error_category` 拷贝赋值 | `= delete` | `private:` 未定义声明 | 探针 `neg_cat_assign.cpp`：`a = b;` → `error: … operator=(const error_category&) is private within this context`（编译失败） | A/B（缺负向用例，P2） |
| 3 | `error_code::_M_value` / `_M_cat` | private | private | 探针：`ec._M_value` / `ec._M_cat` → `is private` | — |
| 4 | `system_error::_M_code` | private | private | 探针：`p->_M_code` → `is private` | — |
| 5 | `exception_ptr::_M_storage` / `_M_ops` / `_M_safe_bool_dummy` | private（GCC：`_M_exception_object` / `_M_addref` / `_M_release` / `_M_get` / `void*` ctor 私有；`_M_safe_bool_dummy` 在 compat 宏下 public） | private | 探针：`ep._M_storage` → `is private`；无未授权 `void*` 构造（`is_constructible<exception_ptr, void*>` = 0、`is_convertible<void*, exception_ptr>` = 0，≡ std） | —（`_M_safe_bool_dummy` 可见性差异 P2） |
| 6 | `nested_exception::_M_ptr` | private | private | 探针：`ne._M_ptr` → `is private` | — |
| 7 | `error_category` 私有 ABI 虚函数 `_M_message` | private virtual（CXX11 COW/SSO ABI 兼容） | 无（单 `message`） | 声明对照；不影响用户派生类别（只需实现 `name`/`message`） | P1/B（ABI 边界，既有文档） |
| 8 | `exception_ptr` 移动特殊成员 | `exception_ptr(exception_ptr&&) noexcept` / `operator=(exception_ptr&&) noexcept` | 无 move；`tag<exception_ptr>` 载体（`exception_ptr(const tag&)` / `operator=(const tag&)`） | 契约 #6；探针与测试（源搬空） | P1/B（既有） |
| 9 | `copy_exception` / `get_terminate` / `uncaught_exception` / `unexpected*` / `get_new_handler` / `bad_array_new_length` / `hash<error_code>` / `type_info::hash_code` | C++14 存在（部分已废弃） | 不提供（D/C 政策） | 负向 16/16 PASS | C/D（既有） |
| 10 | `errc` 类型 | `enum class errc` | `struct errc { enum _enum {...}; }` | 负向 `neg_error_errc_scoped_type.cpp`（PASS） | B（#17 既有） |
| 11 | `_Nested_exception` 析构 | 隐式（无用户析构） | 显式 `~_Nested_exception() throw() {}`（BUG-error-003 修复点） | 声明对照 | P2（内部扩展类型；抑制隐式 move，C++98 无 move） |

## 4. 虚析构 / 多态删除

- `error_category`：`virtual ~error_category() throw() {}`（C++14 `virtual ~error_category()`）→ 经 `error_category*` delete 派生类别调用派生析构（`error_category_test.cpp:VirtualDestructorRunsForDerived`；新增 `counting_category` 计数断言）。
- `nested_exception`：`virtual ~nested_exception() throw()` → 经 `nested_exception*` delete 派生对象调用派生析构（新增 `counting_nested`）。
- `system_error`：`virtual ~system_error() throw() {}`（C++14 `virtual ~system_error() noexcept`）→ 经 `std::exception*` / `std::runtime_error*` delete 安全（新增测试）。
- `exception_ptr`：非多态（`poly=0` ≡ std）。

## 5. P1 登记（B 类边界，本版不修）

1. **`error_category` `=delete` 的私有未定义近似**：拒绝行为一致，诊断形态不同（`is private within this context` vs `use of deleted function`）；拷贝构造由负向 `neg_error_category_copy.cpp` 锁定，拷贝赋值仅探针覆盖（见 §7）。
2. **`_M_message` ABI 双虚函数**：GCC 6.4 CXX11 ABI 的 `error_category` 有私有 `_M_message(int)`（COW/SSO 兼容）；cxx14 为单一 `message`，vtable 布局与该 ABI 不同（不跨 libstdc++ ABI 承诺）。
3. **`exception_ptr` move 特殊成员**：C++14 有 `exception_ptr(exception_ptr&&) noexcept` / `operator=(exception_ptr&&) noexcept`；C++98 无右值引用，move 语义由 `tag<exception_ptr>` 载体承担（契约 #6 B；1.1.2 P1-1 已登记 `std::move` 走拷贝的静默差异）。
4. **`nested_exception` 拷贝构造/赋值声明形式**：C++14 `= default`；cxx14 用户提供（拷贝 `_M_ptr`）。行为与平凡性一致（均因 `exception_ptr` 成员而**非平凡**），属声明形式差异 → B/P2。
5. **`error_category::operator<` 的序**：C++14 参照用 `std::less<const error_category*>` 严格全序；cxx14 用裸指针 `<`（未指定/实现定义序，1.1.2 已按指针序口径登记）；本版不改（与特殊成员族无关）。
6. **`errc` / `hash<error_code>` / D 族**：既有 B/C/D 边界（#17、负向套件）。

## 6. P2

1. **测试入库**：新增 `tests/unit/error/special_members_test.cpp`（7 TEST：`error_code`/`error_condition` 平凡拷贝与自赋值/枚举赋值、`system_error` 拷贝与三路多态删除、`error_category` 抽象/不可拷贝 trait/虚析构/比较、`exception_ptr` 拷贝/自赋值/tag 移动（源搬空+重抛）/覆盖赋值、`nested_exception` 捕获拷贝/赋值/`throw_with_nested` 包装对象拷贝/虚析构、特殊成员 trait 与转换矩阵）。error 单元测试由 **9 TU / 87 TEST** 增至 **10 TU / 94 TEST**。
2. **负向用例建议（目录不在本轮写作用域）**：现有负向仅覆盖 `error_category` 拷贝构造；建议补 `neg_error_category_assign.cpp`（拷贝赋值必须失败）与私有成员访问负向（`_M_value`/`_M_storage`/`_M_ptr`/`_M_code`），把 §3 的探针固化为门禁用例。
3. **契约/文档建议（契约文件不在写作用域）**：`docs/test-contract/error.md` #19/#22/#23/#26 可补「特殊成员/私有访问」措辞（`error_code`/`error_condition` 平凡拷贝、`error_category` 拷贝赋值不可用、私有数据成员、`_M_message` ABI 边界）；`nested_exception` 拷贝构造/赋值的 `=default` vs 用户提供说明；`_Nested_exception` 显式析构的 move 抑制说明。

## 7. 文件与验证

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/error/special_members_test.cpp` | 新增 | 特殊成员/默认/平凡/访问/虚析构回归（7 TEST） |
| `docs/验证/1.1.3/error.md` | 新增 | 本报告 |
| `include/cxx14/error/**` | **无改动** | P0 = 0，无源码修复 |

验证（Ubuntu26 / GCC 15.2，`-j3` 串行）：

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j3
ctest --test-dir build -j3
python3 tools/check_contract_refs.py --repo . --module error   # 5 项 PASS
python3 tools/test_purity.py --repo . --module error --gate    # 8 项 PASS
python3 tools/run_negative_tests.py --repo . --module error --jobs 3   # 16/16 PASS
```

### 验证记录（2026-12-18，本机实际输出）

```text
$ cmake --build build -j3
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j3
100% tests passed, 0 tests failed out of 288
（含新增 cxx14_test_unit_error_special_members_test #117）

$ python3 tools/check_contract_refs.py --repo . --module error
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module error --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/run_negative_tests.py --repo . --module error --jobs 3
小结：16 项，FAIL 0 项

# C++14 模式 std 对拍（traits_probe.cpp / probe2.cpp / extra.cpp）
diff(std 输出, cxx14 输出) = 0 行差异（特殊成员 trait、访问控制、转换/构造矩阵）

# 负向编译探针（C++98）
neg_cat_assign.cpp（MyCat a, b; a = b;）→ error: operator= … is private within this context
ec._M_value / ec._M_cat / syserr._M_code / ep._M_storage / nested._M_ptr → is private
```

error 单元测试面：**10 TU / 94 TEST 全 PASS**（基线 1.1.2 为 9 TU / 87 TEST + 新增 `special_members_test.cpp` 7 TEST）；全库 ctest 288/288 通过；负向 16/16 PASS。
