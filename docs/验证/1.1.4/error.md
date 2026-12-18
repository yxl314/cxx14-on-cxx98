# error —— 1.1.4 explicit / safe-bool / 隐式转换 / move-only 审查与验证

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.4 / 第一轮（属性族：**explicit / safe-bool / 隐式转换 / move-only**） |
| 模块 | `error`（`include/cxx14/error/**`、`tests/unit/error/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-114-worktrees/error`，分支 `ver114/error`，基线 `4a0f6002`（1.1.3 集成，tag `1.1.3`） |
| 审查清单 | `接口属性审查范围.md` §2.4（转换与 explicit、safe-bool 实测口径：`bool b`、`int i`、`static_cast<bool>`、`if`、`!`、`== 0`）/§5；`docs/1.1.4计划书.md` |
| C++14 参照 | `third_party/gcc-6.4/include/c++/6/system_error`、`bits/exception_ptr.h`、`bits/nested_exception.h` + 本机 libstdc++ `-std=c++14` 对拍 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`；C++14 模式探针与 `std` 同源双编译对拍 |
| 结论 | **P0 = 0**：`error_code`/`error_condition`/`error_category`/`system_error`/`exception_ptr`/`nested_exception` 的 explicit/隐式转换/safe-bool/move 面逐项与 C++14 参照一致（**95 case 编译矩阵仅 12 项差异、41 项 trait 值仅 5 项差异、11 项 move 矩阵 0 差异，全部为已登记 B 类**）。无库源码改动；新增 7 条 explicit/safe-bool/隐式转换/move 回归 TEST。P1/B 5 项、P2 3 项登记。 |

---

## 0. C++14 参照事实（explicit / 隐式转换 / safe-bool / move）

- `error_code` / `error_condition`：`(int, const error_category&)` 与模板枚举构造**非 explicit**；`explicit operator bool() const noexcept`；无 `== 0`/`== int` 比较（只有 code/condition 间比较）；`error_code` 不可隐式转 `error_condition`（反之亦然）。
- `system_error`：6 个构造（`(error_code = error_code())`、`(error_code, string)`、`(error_code, const char*)`、`(int, cat)`、`(int, cat, string)`、`(int, cat, const char*)`）均**非 explicit**；用户声明 virtual 析构 → 无隐式 move，move 经拷贝；`error_code` 可隐式转 `system_error`。
- `exception_ptr`：`exception_ptr(nullptr_t) noexcept` 非 explicit；私有 `explicit exception_ptr(void*)`；`explicit operator bool() const`；move 构造/赋值 `noexcept`（源置空）；`operator==/!=(exception_ptr, exception_ptr)`；`false`/`true`/`int`/`void*` 不可隐式构造。
- `nested_exception`：默认构造、拷贝构造/赋值（`= default`，非 explicit）、virtual 析构；无 bool 转换；`_Nested_exception<T>` 构造 **explicit**。
- `errc`：`enum class`（scoped：不可隐式转 int；`errc e = errc::x` 合法；`is_enum<errc>` 真）；`is_error_code_enum<errc>` 假、`is_error_condition_enum<errc>` 真。
- `error_category`：public 默认构造、抽象、拷贝/赋值 `= delete`（1.1.3 已对齐）；无 bool/转换。

## 1. 对拍矩阵（C++14 模式，std vs cxx14）

探针目录 `/home/wpx/桌面/tmp/error-114-probes/`：

| 探针 | 规模 | 修复前/后差异 | 差异内容 |
|---|---|---|---|
| `matrix.py`（explicit/safe-bool/转换/构造/trait 可编译性） | 95 case | 12 项（无源码改动，前后同） | ① safe-bool：`bool b = x` ×3（ec/cond/ep）；`ec == 0`/`0 == ec`/`ec != 0`/`ec == NULL`/`cond == 0` ×5；② `errc` 模拟：`errc::x → int` ×2、`errc` 变量 ×1；③ `exception_ptr p(0)` 直接初始化 ×1。全部 B（见 §2~§5） |
| `extra.py`（指针比较/`_Nested_exception`/trait 可编译性） | 34 case | 6 项 | `p == &x`、`&x == p`、`p == (void*)0`、`(void*)0 == p`、`p == vp`、`p != &x`（`void*` 比较重载副作用，§5） |
| `values.py`（41 项 trait 值） | 41 项 | 5 项 | `is_convertible<ec/cond/ep, bool>` = 1（std 0，safe-bool B）；`is_enum<errc>`/`is_class<errc>`（scoped-enum 模拟 B） |
| `move_probe.py`（`std::move` 构造/赋值/传参） | 11 case | **0 项** | `error_code`/`error_condition`/`system_error`/`exception_ptr`/`nested_exception` 的 move 初始化、赋值、按值传参全部与 std 一致 |

**trait 值全量一致项**（41 项中 36 项）：`error_code/condition` 不可转 int/void*；`exception_ptr`：`is_convertible<nullptr_t, ep>`=1、`<int/bool/void*, ep>`=0、`is_constructible<ep, void*>`=0、`<ep,int>`=0、`<ep,nullptr_t>`=1、move/copy 可构造可赋值=1；`nested_exception` 拷贝可转换、不可转 bool；`_Nested_exception` 不可隐式转换（explicit）、可构造；`system_error`：`ec→se`=1、`int/str→se`=0、`(int,cat)`/`(ec,string)` 可构造；`is_error_code_enum<errc>`=0、`is_error_condition_enum<errc>`=1、`<const errc>`=0、`<int>`=0、自定义枚举特化=1；`errc→condition`=1、`errc→code`=0；`is_trivially_copyable<errc/ec/ep>`=1。

## 2. explicit / 隐式转换审计矩阵（全部与 C++14 一致）

| # | 场景 | C++14 std | cxx14 | 判级/备注 |
|---|---|---|---|---|
| 1 | `error_code ec(1, cat)` / 模板枚举构造 / 自定义枚举构造 | 非 explicit（可转换） | 同 | — |
| 2 | `error_code ec = 0` / `= 1` / `= errc::x` / `= cond` | 拒绝 | 拒绝 | — |
| 3 | `ec = 0` / `= errc::x`；`ec = MyCodeEnum` | 拒绝 / 拒绝 / 接受 | 同 | — |
| 4 | `error_condition c = errc::x` / `c = errc::x` / `= MyCondEnum` | 接受 | 接受 | — |
| 5 | `error_condition c = ec` / `error_code ec = c` | 拒绝 | 拒绝 | — |
| 6 | `system_error se = ec` / 6 个构造 / `se = ec` | 接受（非 explicit） | 接受 | — |
| 7 | `system_error se = 0` / `= errc::x` / `= cond` | 拒绝 | 拒绝 | — |
| 8 | `exception_ptr p = 0` / `= NULL` / `= nullptr`（C++14 模式）/ `p(0)` / `p(nullptr)` | 接受（`p(0)` 拒绝，§5） | 接受 | `p(0)` B（C++98 空值惯用） |
| 9 | `exception_ptr p = false/true/1/(void*)0`；`p = false` | 拒绝 | 拒绝 | — |
| 10 | `_Nested_exception<X> ne = X();`（copy-init） / 直接构造 | 拒绝（explicit）/ 接受 | 拒绝 / 接受 | — |
| 11 | `nested_exception` 拷贝初始化 / `bool b = ne` | 接受 / 拒绝 | 接受 / 拒绝 | — |
| 12 | `is_convertible<ec, int>` / `<ep, void*>` / `<errc, code>` / `<int, ec>` 等 | 0 | 0 | 与 §1 trait 值一致 |
| 13 | `_Nested_exception` 构造 explicit / `exception_ptr` 私有 `explicit void*` 构造 | explicit / 私有 | explicit / 不提供（无泄漏：`is_constructible<ep, void*>`=0） | — |

## 3. safe-bool 实测矩阵（§2.4 口径：`bool b`、`int i`、`static_cast<bool>`、`if`、`!`、`== 0`）

| 表达式 | C++14 std | cxx14 | 判级 |
|---|---|---|---|
| `bool b = ec / cond / ep` | 拒绝（explicit） | **允许** | **B/P1**（C++98 无 explicit 转换函数；1.1.1/1.1.3 已登记） |
| `int i = ec / cond / ep` | 拒绝 | **拒绝** | — |
| `if (x)` / `!x` / `static_cast<bool>(x)` / `x ? 1 : 0` / `x && flag` | 允许 | 允许 | — |
| `ec == 1` / `ec == true` / `ec + 1`；`cond == 1` / `cond == true` / `cond + 1` | 拒绝 | 拒绝 | — |
| `ep == 1` / `ep == true` / `ep + 1` / `ep == false` | 拒绝 | 拒绝 | — |
| `ec == 0` / `0 == ec` / `ec != 0` / `ec == NULL`；`cond == 0` | **拒绝**（std 无此比较） | **允许**（成员指针与空指针常量比较） | **B/P1**（安全 bool 载体副作用；1.1.1 已登记 `const t == 0` 同族，本轮补全方向） |
| `ep == 0` / `0 == ep` / `ep != 0` / `ep == NULL` / `ep == nullptr`（C++14 模式） | 允许 | 允许 | —（`HUNT-R1-C7-01`，std 经 `nullptr_t` + `operator==`） |
| `is_convertible<ec/cond/ep, bool>` | 0 | **1** | B/P1（safe-bool 载体的 trait 可见面） |

结论：安全 bool 的**可表达面**（bool 上下文）与 std 一致；**不可表达面**（`bool b = x`、`x == 0`/`x == NULL` 及 `is_convertible<..., bool>`）为 C++98 安全 bool 载体固有副作用，按 §2.4 登记 B/P1，不写成 A；`int`/算术/`== 1`/`== true` 等危险隐式转换已全部拒绝。

## 4. `errc` scoped-enum 模拟边界（B，契约 #17）

| 场景 | C++14 std（`enum class`） | cxx14（`struct errc { enum _enum {...}; }`） | 判级 |
|---|---|---|---|
| `errc e = errc::x;` | 接受 | 拒绝 | B（#17；负向 `neg_error_errc_scoped_type.cpp` 锁定） |
| `int i = errc::x;` / `errc::x == 9` | 拒绝（scoped） | 允许（`_enum` 未限定枚举） | B（#17；C++98 无 enum class，不可表达） |
| `is_enum<errc>` / `is_class<errc>` | 1 / 0 | 0 / 1 | B（同上） |
| `errc::x → error_condition` / `error_code` | 1 / 0 | 1 / 0 | — |
| `is_error_code_enum<errc>` / `is_error_condition_enum<errc>` | 0 / 1 | 0 / 1 | —（`is_error_condition_enum<errc::_enum>` 为 cxx14 内部扩展，1.0.5 已登记） |
| `switch (errc::x)` | 允许 | 允许 | — |

## 5. `exception_ptr` 的 `void*` 比较重载与 `p(0)`（B/P1、B/P2）

- **`void*` 比较重载副作用（B/P1）**：`HUNT-R1-C7-01` 为让 `p == 0` / `0 == p` / `p != 0` / `p == NULL` 在 C++98 下无歧义（安全 bool 成员指针 vs `0 → exception_ptr` 两路用户定义转换），提供了 `operator==/!=(exception_ptr, void*)` 与 `(void*, exception_ptr)` 四个重载。副作用是**任意指针**均可与 `exception_ptr` 比较（std C++14 拒绝）：

  | 表达式 | std | cxx14 |
  |---|---|---|
  | `p == &x` / `&x == p` / `p == vp` / `p != &x` | 拒绝 | 允许（语义：仅空值相等；非空 p 恒不相等） |
  | `p == (void*)0` / `(void*)0 == p` | 拒绝 | 允许（空值比较） |
  | `p == 0` / `0 == p` / `p != 0` / `p == NULL` / `p == nullptr`（C++14 模式） | 允许 | 允许 |

  判级 **B/P1**：C++98 无法把「空指针常量」与「任意指针」在重载决议中区分（`0`/`NULL` 也是指针/整型值；改 `int` 重载会连带接受 `p == 1`，改 `void*` 为模板则 `0` 无法演绎）；现有设计是 `HUNT-R1-C7-01` 的既定取舍，null 比较语义正确，额外可比较性是近似边界。建议契约 #7 补记该副作用（见 §7）。
- **`exception_ptr p(0)` 直接初始化（B/P2）**：C++14 std 拒绝（私有 `explicit exception_ptr(void*)` 在直接初始化中优于 `nullptr_t` 构造）；cxx14 经 `exception_ptr(__safe_bool)` 接受且语义为空。C++98 无 `nullptr` 关键字，`p(0)` 是自然空值构造写法（既有测试 `error_exception_ptr_test.cpp:ConstructFromZeroIsNull` 锁定 `p(0)` 与 `= 0`）；`= 0`/`= NULL` 两端均接受。登记 B/P2，不收紧。
- **`std::move(exception_ptr)` 与 tag 载体**：C++14 模式 `std::move(p)` 在 cxx14 走拷贝（源非空；1.1.2 P1-1 已登记 B）；C++98 目标档 `cxx14::move(p)` 经 `tag<exception_ptr>` 搬空源（运行探针：源空、目标可重抛 7；移动赋值/自移动安全）。`exception_ptr` 的 move/copy trait 两端均 1（1.1.3 已对拍）。
- **非 tag 类型与 `cxx14::move`（B/P2）**：`error_code`/`error_condition`/`system_error`/`nested_exception` 无 tag 移动构造；C++98 档 `cxx14::move(obj)` 返回 `rvalue<obj>` 载体，不能直接初始化同型对象（C++14 模式 `std::move(obj)` 经拷贝构造可用，11 项 move 矩阵 0 差异）。error 模块无 move-only 类型，C++98 以拷贝承担移动语义（契约 #36/#41 的 tag 载体语义属 tag-aware 类型）。

## 6. P1 登记（B 类边界，本版不修）

1. **safe-bool 不可表达面**：`bool b = x`（ec/cond/ep）与 `x == 0`/`0 == x`/`x != 0`/`x == NULL`（ec/cond）可编译、`is_convertible<..., bool>` = 1；C++98 无 explicit 转换函数，安全 bool 载体的固有近似（§2.4 口径登记 B；1.1.1 已登记 `bool b`/`const t == 0`，本轮补全全部方向与 trait 值）。
2. **`errc` scoped-enum 模拟**（#17 既有 B）：`errc::_enum` 可隐式转 int、`errc` 非枚举类型、`errc e = errc::x` 拒绝；C++98 无 enum class，负向 `neg_error_errc_scoped_type.cpp` 锁定。
3. **`exception_ptr` `void*` 比较重载副作用**：任意指针可与 exception_ptr 比较（std 拒绝）；为 C++98 `p == 0`/`NULL` 无歧义所必需（`HUNT-R1-C7-01`），null 比较语义正确；C++98 无法区分空指针常量与任意指针（§5）。
4. **`exception_ptr p(0)` 直接初始化**：C++14 std 因私有 `explicit void*` 构造拒绝；C++98 无 nullptr，`p(0)` 为既有空值惯用写法（测试锁定）；`= 0`/`= NULL` 两端一致。
5. **`std::move(exception_ptr)` 走拷贝**（1.1.2 P1-1 既有 B）；`cxx14::move` 对非 tag 类型不可直接消费（B/P2）；`throw_with_nested` 右值 move-only 异常（1.1.2 P1-3 既有 B）。

## 7. P2

1. **测试入库**：新增 `tests/unit/error/explicit_safe_bool_test.cpp`（7 TEST）：
   - `ErrorCodeConditionSafeBool`：bool 上下文、trait、`int`/算术拒绝面、`==0`/`NULL` B 副作用、`== 0`/`== NULL` 语义；
   - `ExceptionPtrSafeBoolAndNullComparisons`：空值比较全方向 + `(void*)0`/对象指针 B 副作用语义 + 拷贝/赋值；
   - `ExceptionPtrConversionBoundaries`：`0`/`NULL` 构造与赋值、trait 矩阵（int/bool/void* 拒绝）；
   - `ConversionMatrix`：errc/code/condition/system_error/自定义枚举的隐式转换与构造/赋值；
   - `NestedExceptionConversions`：`_Nested_exception` explicit、`nested_exception` 拷贝/无 bool；
   - `ErrcScopedEnumBoundary`：`is_enum`/`is_class`/trait/`_enum→int` B 面；
   - `ExceptionPtrMoveCarrierAndTraits`：tag 移动构造/赋值/自移动/重抛、copy trait、非 tag 类型拷贝性。
   error 单元测试由 **10 TU / 94 TEST** 增至 **11 TU / 101 TEST**。
2. **契约/文档建议（契约文件不在本轮写作用域）**：
   - #7 补记 `void*` 比较重载的 B 副作用（任意指针可比较、仅空值相等）与 `p(0)` 直接初始化（C++98 空值惯用、C++14 std 拒绝）；
   - #22/#23 补记安全 bool 的完整 B 面（`x == 0`/`0 == x`/`x != 0`/`x == NULL`、`is_convertible<..., bool>` = 1、`bool b = x`）；
   - #5/#6 可注明 move 载体语义与 `std::move` 走拷贝边界（1.1.2 P1-1 交叉引用）；#14 注明 `_Nested_exception` explicit 构造与 `nested_exception` 无 bool 转换；#17 补 `is_enum`/`is_class`/`_enum→int` 观察值。
3. **负向用例建议（tests/negative 不在写作用域）**：`neg_error_bool_int.cpp`（`int i = ec`）、`neg_error_exception_ptr_from_bool.cpp`（`exception_ptr p = false`）、`neg_error_exception_ptr_from_voidp.cpp`（`p = (void*)0` 构造；当前 `void*` 构造拒绝，比较重载见 B）、`neg_error_nested_exception_implicit.cpp`（`_Nested_exception<X> ne = X()`）；`neg_error_errc_scoped_type.cpp` 已覆盖 `errc` 类型面。

## 8. 文件与验证

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/error/explicit_safe_bool_test.cpp` | 新增 | explicit/safe-bool/隐式转换/move 回归（7 TEST） |
| `docs/验证/1.1.4/error.md` | 新增 | 本报告 |
| `include/cxx14/error/**` | **无改动** | P0 = 0 |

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
100% tests passed, 0 tests failed out of 308
（含新增 cxx14_test_unit_error_explicit_safe_bool_test #126）

$ ctest --test-dir build -R error -j3
100% tests passed, 0 tests failed out of 15

$ python3 tools/check_contract_refs.py --repo . --module error
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module error --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/run_negative_tests.py --repo . --module error --jobs 3
小结：16 项，FAIL 0 项

# std 对拍（C++14 模式；探针 /home/wpx/桌面/tmp/error-114-probes/）
matrix.py（95 case）：差异 12 项（safe-bool 8 + errc 3 + p(0) 1，全部 B）
extra.py（34 case）：差异 6 项（exception_ptr void* 比较副作用，B）
values.py（41 trait 值）：差异 5 项（is_convertible<ec/cond/ep,bool>=1；is_enum/is_class<errc>）
move_probe.py（11 case）：差异 0 项
# C++98 运行探针：exception_ptr tag 移动（源搬空 + 重抛 7）PASS；
#   cxx14::move(nested_exception) 拒绝（非 tag 类型，B/P2）
```

error 单元测试面：**11 TU / 101 TEST 全 PASS**（基线 1.1.3 为 10 TU / 94 TEST + 新增 `explicit_safe_bool_test.cpp` 7 TEST）；全库 ctest 308/308 通过；负向 16/16 PASS。
