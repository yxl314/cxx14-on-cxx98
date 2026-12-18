# 1.1.3 属性修复验证 · typeindex

> 版本轮次：**1.1.3 / 特殊成员（=delete / =default / 访问控制 / 显式性 / 析构）**
> worktree：`/home/wpx/桌面/tmp/cxx14-113-worktrees/typeindex`（分支 `ver113/typeindex`，基线 1.1.2 `53e99d18`）
> 模块：`include/cxx14/typeindex/**`、`tests/unit/typeindex/**`
> 审计口径：`/home/wpx/桌面/tmp/cxx14-on-cxx98/接口属性审查范围.md`（P0/P1/P2 判级）+ `ATTRIBUTE-CHECKLIST.md` + `docs/test-contract/typeindex.md`
> 探针目录（不随库提交）：`/home/wpx/桌面/tmp/cxx14-111-probes/`（`typeindex_sm14.cpp`、`typeindex_sm98_cxx.cpp`/`_std.cpp`、`ti_neg/`）
> 构建目录：`/home/wpx/桌面/tmp/cxx14-113-build/typeindex-tt`（`-j3` 串行构建）

## 1. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **0** | 未发现特殊成员/delete-default/访问控制相关 P0。`type_index` 的特殊成员形态与 C++14 std 完全同档：无默认构造（[type.index] 仅允许 `const type_info&` 构造）、隐式公开拷贝/移动（C++98 档移动即拷贝）/赋值/析构、平凡可拷贝、非平凡（缺默认构造）；仅 `const type_info&` → `type_index` 隐式转换（非 explicit），`int`/`const char*`/`type_info*`/`const volatile type_info&` 均不可构造/转换；`hash<type_index>` 为空类、可默认构造/拷贝/赋值/析构、平凡可拷贝、可派生；`type_index` 非 final、可派生、派生类切片/转换/赋值行为与 std 一致；`_M_target` 私有、无 `before()`/`raw_name()`/`operator<<`（既有负向用例）。C++14 标准模式 145 项差分仅剩 13 项已登记 P1（noexcept 族），其余 132 项与 std 逐项一致 |
| P1 | 1（继承 1.1.1/1.1.2 登记，本轮不改） | **noexcept 族**：`type_index(const type_info&)`、六个比较、`hash_code()`、`name()`、`hash<type_index>::operator()` 缺 `noexcept`（C++14 std 均 `noexcept(true)`）。C++14 标准模式差分：10 项直接 `noexcept(expr)` 差异 + 3 项由缺 noexcept 派生的 trait 差异（`is_nothrow_constructible<TI,const type_info&>`、`is_nothrow_constructible<TI,type_info&>`、`is_nothrow_assignable<TI&,const type_info&>`）；C++98 正常档 3 项同源 trait 差异。修复需补 `throw()` 并同步 `docs/test-contract/typeindex.md` 异常保证列（不在本任务写作用域），留待 noexcept/属性专轮统一处理 |
| P2 | 1（观察级，非缺陷） | `hash<type_index>` 的 `result_type`/`argument_type`：与项目参考 GCC 6.4 `<typeindex>` 一致；仅与当前宿主 libstdc++ 15 的 `std::hash` 特化（无这两个 typedef）存在参考版本差异 |
| B 边界（保持） | 4 | ① 老编译器回退档（GCC 5–9 模拟）1 元/2 元 `is_nothrow_constructible`/`is_nothrow_assignable` 保守假阴性（无 `__is_nothrow_*` 内建）；② 回退档 `is_constructible<TI, volatile TI&>` / `<TI, const volatile TI&>` / `is_convertible<volatile TI&,TI>` 假阳性（拷贝探针忽略源 cv，与 1.1.2 登记同族）；③ 回退档 `is_assignable<TI, const TI&>`（右值目标）保守假阴性；④ 跨 TU 身份/hash 数值/`before` 顺序（1.1.2 已登记，未改） |

`include/cxx14/typeindex/**` **无源码改动**（P0=0；P1 需契约同步，P2 为参考版本差异）。

## 2. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `tests/unit/typeindex/special_member_access_test.cpp` | 新增 | 特殊成员 / delete-default / 访问控制专项测试（4 TEST，纯 C++98，GLOB 自动注册，无 CMake 改动） |
| `docs/验证/1.1.3/typeindex.md` | 新增 | 本报告 |

## 3. 特殊成员 / delete-default / 访问控制矩阵

### 3.1 `type_index` 特殊成员形态（C++14 标准模式，cxx14 vs std 同 TU 对拍）

| 项 | cxx14 | std | 依据 |
|---|---|---|---|
| 默认构造 | **无**（`is_default_constructible` = 0；`type_index ti;`、`={}` 编译失败） | 无 | [type.index] 仅 `const type_info&` 构造；C++14 无 `= delete` 默认构造声明，隐式缺省 |
| `type_index(const type_info&)` | 非 explicit、公开；`const type_info&`/`type_info&`/按值 `type_info`（绑定 const&）可构造 | 同 | A1；`type_index ti = typeid(T)`、`ti = typeid(T)`（隐式转换 + 拷贝赋值）均可用 |
| `const volatile type_info&` 源 | 不可构造/不可转换（0） | 同 | 引用绑定语言规则 |
| 拷贝构造/赋值 | 隐式公开、平凡、`noexcept`（`is_nothrow_copy_*` = 1） | 同 | A2/A3；`is_trivially_copyable` = 1 |
| 移动构造/赋值 | C++98 档「移动即拷贝」（`is_move_*` 与 copy 同值，契约 B 边界）；C++11/14 档隐式移动（平凡）| 同 | 无用户声明拷贝/移动/析构 → 隐式移动 |
| 析构 | 隐式公开、平凡、`noexcept` | 同 | `is_trivially_destructible` = 1、`is_nothrow_destructible` = 1 |
| `is_trivial` | 0（非平凡默认构造缺失） | 0 | 与 std 同 |
| `is_standard_layout` | 1 | 1 | C++14 标准模式对拍一致 |
| `sizeof` / 基类/虚函数 | 8（= `const type_info*`）；`is_class`=1、`!is_empty`、`!is_abstract`、`!is_polymorphic`、`!has_virtual_destructor`、非 final（可派生） | 8；同 | 探针 `sizeof cxx14=8 std=8`、110 项全一致 |

### 3.2 转换 / 赋值边界（新增单元测试锁定）

| 表达式 | 结果 | 说明 |
|---|---|---|
| `is_constructible<TI, const type_info&>` / `<TI, type_info&>` / `<TI, type_info>` | 真 | 隐含非 explicit 构造；按值形参绑定右值 `type_info&&` 到 `const&` 不要求拷贝（std 同为真） |
| `is_convertible<const type_info&, TI>` / `<type_info&, TI>` | 真 | 隐式转换（A1） |
| `is_constructible<TI, const volatile type_info&>` | 假 | volatile 源不可绑定（std 同） |
| `is_constructible<TI, int / const char* / const type_info*>`、`is_convertible<int/const char*, TI>` | 假 | 无其他构造/转换入口 |
| `is_convertible<TI, const type_info& / bool / int>` | 假 | 无反向转换/隐式 bool（与 std 同） |
| `is_assignable<TI&, const type_info&>` / `<TI&, type_info&>` | 真 | 隐式转换 → 隐式拷贝赋值（std 同；`ti = typeid(T)` 运行期验证） |
| `is_assignable<TI&, int / const char*>` | 假 | 无 |
| `is_assignable<TI&, const TI&>` | 真 | 拷贝赋值（A3） |
| `is_assignable<TI, const TI&>`（右值目标） | C++14/正常 C++98：真（std 同，隐式赋值无 ref 限定）；回退档：保守假（B） | 见 §5 B-③ |

### 3.3 `hash<type_index>` 特殊成员（A12）

| 项 | cxx14 | std（GCC 6.4 参考 / 宿主 15） |
|---|---|---|
| 默认/拷贝/移动构造、拷贝/移动赋值、析构 | 全部可、`noexcept`、平凡 | 同 |
| `is_empty` / `is_trivially_copyable` / `is_standard_layout` / `is_class` | 1 / 1 / 1 / 1 | 同（`sizeof` = 1 对 1） |
| 虚函数/抽象/虚析构 | 0 / 0 / 0 | 同 |
| 可派生 | `struct D : hash<type_index>` 合法（`is_base_of` 真） | 同 |
| `result_type` / `argument_type` | `size_t` / `type_index` | GCC 6.4 有；宿主 15 无（P2 参考版本差异） |
| `operator()` ref 限定 | 无 ref 限定、`const`、取 `const type_index&` | GCC 6.4 同形；缺 `noexcept`（P1） |

### 3.4 访问控制与派生（A1/A2/A12）

| 项 | 结果 |
|---|---|
| 可派生（非 final）与基类关系 | `is_base_of<TI, derived_index>` = 1；`is_base_of<hash, derived_hash>` = 1 |
| 派生类构造 | `derived_index d(typeid(T))` 经基类构造；派生类无默认构造（`!is_default_constructible<derived_index>`） |
| 派生→基类切片/转换/赋值 | `is_constructible<TI, const derived_index&>` / `<TI, derived_index>` / `is_convertible<derived_index&, TI&>` / `<derived_index&, TI>` / `is_assignable<TI&, const derived_index&>` 均真；运行期切片后相等与 hash 一致、继承的 `name()`/比较可用 |
| 基类→派生 | `is_convertible<TI&, derived_index&>` / `<TI, derived_index>` 假（std 同） |
| 私有成员 `_M_target` | 外部直接访问、派生类访问均编译失败（负向探针拒绝）；与宿主 std `type_index` 同名私有成员（`/usr/include/c++/15/typeindex` 亦为 `_M_target`） |
| 其他不可用接口 | 无默认构造、`before()`、`raw_name()`、`operator<<`（既有 `tests/negative/typeindex/` 4 项全部保持编译失败） |

## 4. 验证证据

### 4.1 C++14/C++11 标准模式差分（`typeindex_sm14.cpp`，同一 TU 内 cxx14 vs std）

- 规模：**145 项 = 130 项 trait/属性差分 + 15 项直接 `noexcept(...)` 表达式**。130 项含：`type_index` 与 `hash<type_index>` 的全部一元特殊成员/类别 trait、35 组构造/转换/赋值/基类二元（含 volatile 源、派生源、按值 `type_info`、右值源 C++11 形态）、hash 派生与行为、`sizeof`、12 组 nothrow 构造/赋值对、7 项不可构造/不可转换形态。
- 修复前/后同（本轮源码零改动）：
  - g++ 15 `-std=c++11` 与 `-std=c++14`、clang 22 `-std=c++11` 与 `-std=c++14`：**四组结果完全相同**；
  - **132 项与 std 逐项一致**，**13 项差异全部为 P1 noexcept 族**（10 项 `noexcept(...)` 直接表达式：ctor、`==/!=/</<=/>/>=`、`hash_code`、`name`、`hash::operator()`；3 项派生 trait：`is_nothrow_constructible<TI,const type_info&>`、`<TI,type_info&>`、`is_nothrow_assignable<TI&,const type_info&>`）；
  - `sizeof(type_index)` 8 = 8；`sizeof(hash<type_index>)` 1 = 1。

### 4.2 C++98 档对拍（`typeindex_sm98_cxx.cpp` vs std 孪生，119 项）

| 配置 | 结果 |
|---|---|
| 正常 C++98（g++ 15） | 116 项与 std 一致；**3 项差异**均为 P1 noexcept 族（`is_nothrow_constructible<TI,const type_info&>`、`<TI,type_info&>`、`is_nothrow_assignable<TI&,const type_info&>`） |
| GCC 5–9 回退档模拟（`-D'__has_builtin(x)=0'` + `CLASSIC/TRIVIAL/STANDARD_LAYOUT/TRIVIALLY_*/TRIVIAL.../DEFAULT_CONSTRUCT_PROBE`） | 119 项中 14 项差异：**3 项 P1 noexcept**（同上）+ **7 项通用 nothrow 构造/赋值保守假阴性**（无 `__is_nothrow_*` 内建；`is_nothrow_constructible<TI,TI&>`、`<TI,Derived>`、`<TI,const Derived&>`、`is_nothrow_assignable<TI&,const TI&>`、`<TI&,TI&>`、`<TI&,Derived>`、`<TI&,const Derived&>`）+ **3 项 volatile 源拷贝假阳性**（`is_constructible<TI,volatile TI&>`、`<TI,const volatile TI&>`、`is_convertible<volatile TI&,TI>`）+ **1 项右值目标赋值保守假阴性**（`is_assignable<TI,const TI&>`）；无硬错误、无「trivial/nothrow 真而可行假」矛盾 |

### 4.3 负向编译探针（`ti_neg/`，15 项全部按预期被拒绝）

`ti._M_target` 外部访问、派生类访问 `_M_target`、`type_index ti;`、值初始化 `type_index()`、`ti = 42`、`type_index ti(42)`、`void*` 构造、`= 0` 构造、双 `type_info` 构造、`&typeid(int)` 构造、`int x = ti`、`ti == 1`、hash→int、派生类无默认构造、基类无默认构造的派生类定义。

### 4.4 新单元测试回归面

`tests/unit/typeindex/special_member_access_test.cpp`（4 TEST，纯 C++98：隐式特殊成员与无默认构造、构造/转换/赋值边界、hash 函子特殊成员、访问控制与可派生性）：

| 配置 | 结果 |
|---|---|
| g++ 15 `-std=c++98` 正常 | PASS（4/4） |
| clang 22 `-std=c++98` 正常 | PASS（4/4） |
| GCC 5–9 回退档模拟 | PASS（4/4） |
| CLASSIC-only 档（去 GCC5 版本宏） | PASS（4/4） |

新测试跨档自检（`-fsyntax-only -Wall -Wextra -Werror`）：g++/clang × `-std=c++98/14` 0 告警。

### 4.5 1.1.2 既有能力回归

1.1.2 新增的 `typeindex_value_category_test.cpp`（左右值/ref/哈希边界，6 TEST）与 1.1.1 `typeindex_const_test.cpp` 在本轮全部继续通过；本轮未改源码、未改 `typeindex_test.cpp`。

## 5. P1/P2/B 登记（本轮不修复）

| # | 项 | 说明 | 级别 |
|---|---|---|---|
| P1-1 | noexcept 族（10 处成员 + 3 项派生 trait） | `type_index(const type_info&)`、`==/!=/</<=/>/>=`、`hash_code()`、`name()`、`hash<type_index>::operator()` 缺 `noexcept`；C++14 std 全部 `noexcept(true)`。本模块契约 §1 注明 C++98 不声明异常规范、行为等价。修复可在 `typeindex.hpp` 补 `throw()`（C++98 等价、C++11+ 即 `noexcept(true)`）并同步契约异常保证列；届时 C++14 标准模式 145 项差分可归零（132→145 全一致）。属 noexcept/属性专轮，本任务写作用域不含契约文档 | P1（继承 1.1.1/1.1.2） |
| P2-1 | `hash` 的 `result_type`/`argument_type` | 与项目参考 GCC 6.4 一致；宿主 libstdc++ 15 已无这两个 typedef | P2（参考版本差异，非缺陷） |
| B-① | 回退档 1 元/2 元 nothrow 构造/赋值保守假阴性 | 老编译器无 `__is_nothrow_constructible`/`__is_nothrow_assignable` 内建，fallback 近似保守判假（7 项）；正常 C++98 与 C++14 档精确 | B（C++98 回退档近似，与 1.1.1/1.1.2 同族） |
| B-② | 回退档 volatile 源拷贝假阳性 | `is_constructible<TI, volatile TI&>`、`<TI, const volatile TI&>`、`is_convertible<volatile TI&,TI>` 判真；std 判假。拷贝探针不区分源 cv（1.1.2 已登记 `is_copy_constructible<volatile Cls>` 假阳性同族）；C++14/正常 C++98 精确 | B（1.1.2 登记同族） |
| B-③ | 回退档右值目标赋值保守假阴性 | `is_assignable<TI, const TI&>`（非引用目标）回退档判假；std 判真（隐式拷贝赋值无 ref 限定）；C++14/正常 C++98 精确 | B（回退档通用近似） |
| B-④ | 跨 TU 身份 / hash 数值 / `before` 顺序 | 1.1.2 已登记并由既有测试锁定，本轮未改 | B（文档化） |

## 6. 构建与测试（串行，`-j3`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/typeindex \
      -B /home/wpx/桌面/tmp/cxx14-113-build/typeindex-tt \
      -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-113-build/typeindex-tt -j3 \
      --target cxx14_test_unit_typeindex_typeindex_test \
               cxx14_test_unit_typeindex_typeindex_const_test \
               cxx14_test_unit_typeindex_typeindex_value_category_test \
               cxx14_test_unit_typeindex_special_member_access_test
ctest -R "typeindex" --output-on-failure
```

结果：**ctest -R typeindex 4 项全通过**（既有主 TU + 1.1.1 const 专项 TU + 1.1.2 左右值 TU + 本轮新增 `special_member_access_test` 1 TU / 4 TEST）。

门禁：`check_layout` / `check_license_headers` / `test_purity` / `layer_guard` / `platform_guard` / `check_contract_refs --module typeindex` / `fake_green_guard`（288/288 源对账）全部 PASS；既有负向用例 **4/4 PASS**。

## 7. 未纳入本轮 / 后续建议

- **noexcept 族修复**（P1-1）：补 `throw()` 并同步 `docs/test-contract/typeindex.md` 异常保证列；完成后 C++14/C++11 差分 145/145 全一致、C++98 差分减少 3 项。本任务写作用域不含契约文档，未改。
- **新增负向用例入库**：`ti_neg/` 的 15 项访问/不可构造形态目前以探针形式验证（15/15 拒绝）；本任务写作用域未含 `tests/negative/typeindex`，如后续允许可将其中「私有 `_M_target` 访问」「`int`/`void*` 构造」「`int` 赋值」等补为负向 TU。
- **基线说明**：本 worktree 按指示基于 1.1.2（`53e99d18`），未含 1.1.3 type_traits 修复 `ad4e1457`（`ver113/meta`）；typeindex 审计在 C++14/正常 C++98/回退档均未受 type_traits 1.1.3 修复影响（无矛盾形态），集成时两分支合并即可。
- B-①~④ 回退档近似与平台边界保持登记，不伪造。
