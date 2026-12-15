# error API 对照表（1.0.6）

> **口径**：本表按 **1.0.5 API 分类口径**展开（全局 A/B/C/D = **1482 / 1570 / 297 / 652 = 4001**）；本模块
> **A 91 / B 86 / C 3 / D 12 = 192**（runtime 五模块合计 A 439 / B 502 / C 134 / D 127 = 1202）。
> 分类以 1.0.3 冻结 `classification/runtime.csv` 为唯一行集，**1.0.5 唯一 B→A 升级在本模块**：
> `row_id=1126`（数据行 1126，`std::is_error_condition_enum`）由 B 升 A（1.0.5 补 `<errc>` 双特化 12 行）；
> 故本模块 1.0.5 为 **A 91 / B 86 / C 3 / D 12**（1.0.3 为 A 90 / B 87 / C 3 / D 12）。
> **本表不在 1.0.6 重新分类**，只记录 1.0.5 已生效的升级。
> 输入：[classification/runtime.csv](../api-surface/classification/runtime.csv)、[classification-1.0.5.md](../api-surface/classification-1.0.5.md) §2.3(c)、
> [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)、[diff/differences.csv](../api-surface/diff/differences.csv)、
> [reference/error.md](../api-surface/reference/error.md)、[target/error.md](../api-surface/target/error.md)、[error 契约](../../test-contract/error.md)。

## 0. 模块范围与公开头

| 项 | 内容 |
|---|---|
| 模块 | `error` —— 标准异常层级（C++98 inherited/forwarding）+ `exception_ptr`/`nested_exception` + `<system_error>`（`error_category`/`error_code`/`error_condition`/`system_error`/`errc` 模拟） |
| 公开头 | `include/cxx14/error/error.hpp`（14 行）、`exception.hpp`（567）、`system_error.hpp`（**633**，含 1.0.5 新增 12 行）；共 **3** 个公开头、**1214** 行（`wc -l`，不含 `detail/`）；聚合入口 `#include <cxx14/error/error.hpp>` |
| 目标公开面 | `std::exception`/`bad_exception` 的 `using` 宿主实体；`bad_alloc`/`bad_cast`/`bad_typeid`/`logic_error` 与 `runtime_error` 全族/`type_info`/`nothrow_t`/`nothrow`/`new_handler`/`set_new_handler` 的 `using` 别名（1.0.4 A-1）；`exception_ptr`/`make_exception_ptr`/`current_exception`/`rethrow_exception`；`nested_exception`/`throw_with_nested`/`rethrow_if_nested`；`error_category`/`error_code`/`error_condition`/`system_error`/`errc`/`is_error_code_enum`/`is_error_condition_enum` |
| 参考实现 | GCC 6.4 libstdc++ C++14：`third_party/gcc-6.4/include/c++/6/{exception,system_error,new,stdexcept,typeinfo}`、`bits/exception_ptr.h`、`bits/nested_exception.h`（reference.csv 行数 241） |
| 标准条款 | **[exception]** 18.8、**[except.nested]** 18.8.6、**[exception_ptr]** 18.8.5、**[bad.exception]** 18.8.2、**[syserr]** 19.5（`[syserr.errc]` 19.5.2、`[syserr.errcode]`、`[syserr.errcondition]`、`[syserr.errcat]` 19.5.3、`[syserr.syserr]`）、**[new]**/**[stdexcept]**/**[type.info]**（C++98 inherited）、**[depr.exception]**（C++11/17 废弃）、**[unord.hash]**（`hash<error_code>`，D） |
| 差异行 | 本模块 192 行（reference_only 167 / target_only 7 / signature_mismatch 12 / kind_mismatch 6） |
| 实现状态 | 1.0.4：**65 行 A 已实现**（std 异常层级/辅助名 `using` 别名转发，C++98 inherited，不重实现；契约 #34–#50 与 [error 契约](../../test-contract/error.md) §11）；`cxx14::string` 注入删除（prune A2）。1.0.5：**12 行源码改动**（`system_error.hpp` 新增 `is_error_condition_enum<errc>` 特化）+ 1 行 B→A 升级（[b-actions/runtime.md](../api-surface/b-actions/runtime.md) §3.1） |
| 契约 | [docs/test-contract/error.md](../../test-contract/error.md)（契约行 53：A 39 / B 6 / C 4 / D 4；§11 C++98 inherited/forwarding、§12 1.0.5 B 类处置；契约计数与本表差分行数不同口径） |
| 测试 | `tests/unit/error/`（7 TU / 71 TEST）、`tests/negative/error/`（16 条负向）、跨模块 `tests/integration/error_future_test.cpp`、`xintegration_error_future_test*.cpp` |

### 0.1 本模块统计与 1.0.5 口径对齐

| 指标 | 数值 | 说明 |
|---|---:|---|
| A 语义等价 | **91** | 65 行 1.0.4 inherited 转发 + 7 表示差异 + 6 宿主成员 + 5 using 别名 + 2 拷贝封印 + 2 reference 漏采 + 2 形参模拟 + 1 `[[noreturn]]` + 1 1.0.5 trait 升级 |
| B 可复现边界 | **86** | errc 枚举值 78 + 安全 bool 4 + exception_ptr ABI 2 + `throw_with_nested` 1 + errc 类型 1 |
| C 不可诚实模拟 | **3** | `get_new_handler` 1 + `get_terminate` 1 + `type_info::hash_code` 1 |
| D 废弃/政策不提供 | **12** | 废弃 unexpected 族 5 + `bad_array_new_length` 4 + `hash<error_code>` 2 + `cxx14::string` 1 |
| 合计 | **192** | A+B+C+D = 91+86+3+12 = 192（严格闭合） |
| inherited / delta | **80 / 112** | A 76/15、B 0/86、C 0/3、D 4/8；inherited 80 = A 76（含 1.0.4 的 65）+ D 4（unexpected 族中 C++98 已有项） |

## 1. A/B/C/D 分类表

> 列约定：「行数」= 差异行数；「数据行/差异行」= `classification/runtime.csv` 数据行 / `diff/differences.csv` 行号；同族 `reason`/`action` 一致。

### 1.1 A 类（91 行，语义等价）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| A1 标准异常层级/辅助名 `using` 别名（C++98 inherited forwarding） | 65 | 350,352–364,366,368–370,373–391,394,396,398–399,401–409,491,495,497,499,503–507,509–511,513–514,516 / 578,580–592,594,596–598,601–619,622,624,626–627,629–637,719,723,725,727,731–735,737–739,741–742,744 | C++98/C++14 [exception]/[stdexcept]/[new]/[typeinfo]/[support.dynamic]；契约 #1–#3/#19（1.0.4 新增 #34–#50） | **1.0.4 A-1 已实现**（inherited） | 同一宿主实体直接 `using`，不重实现：`bad_alloc`、`logic_error`/`runtime_error` 全族、`bad_cast`/`bad_typeid`/`type_info`、`nothrow_t`/`nothrow`/`new_handler`/`set_new_handler`（14 个类型/对象/自由函数）。证据：`using ::std::bad_alloc;`（`exception.hpp:93`）等 | 契约 §11；`unit/error/error_std_exception_hierarchy_test.cpp` 的 17 个 `TEST(ErrorStdExceptionHierarchy, …AliasIsHostEntity)`；`unit/error/error_smoke_test.cpp:TEST(ErrorSmoke, ExceptionAliasIsHostException)` |
| A2 `noexcept`/`= default`/constexpr/SFINAE 表示差异 | 7 | 1115–1116,1119–1120,1122,1124–1125 / 3684–3685,3688–3689,3691,3693–3694 | C++14 [exception]/[syserr]；契约 #14/#18/#19/#20–#24 | 已等价（无动作） | `constexpr error_category() noexcept = default` → `error_category() throw()` 等；源级语义等价 | 契约 #14/#18/#19；`unit/error/error_category_test.cpp`、`error_system_error_test.cpp` |
| A3 `std::exception`/`bad_exception` 成员经 `using` 宿主实体提供 | 6 | 367,372,397,400,498,501 / 595,600,625,628,726,729 | C++98/C++14 [exception] 18.8；契约 #1–#3 | 已等价（无动作） | reference 给出成员行；本库 `using ::std::exception`/`using ::std::bad_exception` 后成员天然可用，语义等价 | 契约 #1–#3；`unit/error/error_smoke_test.cpp:TEST(ErrorSmoke, BadExceptionAliasIsHostBadException)` |
| A4 类/函数/typedef→`using` 别名的 kind 差异 | 5 | 1196–1197,1199–1201 / 3970–3971,3973–3975 | C++14 [exception] 18.8.1；契约 #1–#3 | 已等价（无动作） | reference 为类/函数/typedef 定义、本库以 `using ::std::…` 别名提供（kind 从 class/function 变 `using_declaration`）：实体同一、语义等价 | 契约 #1–#3；`unit/error/error_smoke_test.cpp:TEST(ErrorSmoke, SetTerminateRoundTrip)` |
| A5 `error_category` 拷贝构造/赋值拷贝封印 | 2 | 371,500 / 599,728 | C++14 [syserr.errcat] 19.5.3（不可拷贝）；契约 #19 | 已等价 | reference `= delete` → 本库 private 未定义声明；两者都使拷贝用法编译期拒绝 | 契约 #19；负向 `neg_error_category_copy.cpp`、`neg_error_category_abstract.cpp` |
| A6 `current_exception`/`rethrow_exception`（reference 漏采） | 2 | 916–917 / 2249–2250 | C++14 [exception_ptr] 18.8.5；契约 #11/#12 | 已等价（reference 漏采） | GCC 6.4 的 error 模块文件映射未采 `bits/exception_ptr.h`；本库 `cxx14::current_exception`/`rethrow_exception` 已等价提供 | 契约 #11/#12；`unit/error/error_exception_ptr_test.cpp:TEST(ErrorExceptionPtr, CurrentExceptionInsideCatch)`、`RethrowPreservesDynamicType` |
| A7 `make_error_code`/`make_error_condition` 形参 `errc`→`errc::_enum` | 2 | 1117–1118 / 3686–3687 | C++14 [syserr.errcode.nonmembers]/[syserr.errcondition.nonmembers]；契约 #21 | 已等价 | 源级调用 `make_error_code(errc::x)` 完全等价；函数指针类型差异属表示层（`errc` 为 struct 模拟，见 B 类） | 契约 #21；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, MakeErrorCodeAndConditionFromErrc)` |
| A8 `rethrow_nested` 的 `CXX14_NORETURN` | 1 | 1123 / 3692 | C++14 [except.nested] 18.8.6；契约 #14 | 已等价 | `[[noreturn]]` 的 C++98 载体 `CXX14_NORETURN`；行为（重抛内层/无内层 terminate）语义等价 | 契约 #14；`unit/error/error_nested_test.cpp:TEST(ErrorNested, RethrowNestedThrowsCapturedException)`、`RethrowNestedWithoutNestedTerminates` |
| A9 `is_error_condition_enum<errc>` 双特化（1.0.5 升级 A） | 1 | 1126 / 3695 | C++14 [syserr.errcat]/[syserr.syserr]；契约 #17/#18 | **1.0.5 已升级 A**（`system_error.hpp` +12） | 1.0.5 在既有 `is_error_condition_enum<errc::_enum>` 之外**新增 `<errc>` 特化**（GCC 6.4 只特化 `errc`）：`is_error_condition_enum<errc>=true`、`is_error_code_enum<errc>=false`，与 libstdc++ 可观察值一致；`errc` 类型层模拟由 B 类保留。证据：`template <> struct is_error_condition_enum<errc> : public true_type` | 契约 #18/§11（[error 契约](../../test-contract/error.md) §12）；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, TraitsAndCustomEnumConversion)` |

> A 类 91 行 = 65 行 1.0.4 已实现（inherited） + 25 行已等价/表示差异 + 1 行 1.0.5 升级；本模块是 runtime 组唯一贡献 inherited A 实现的模块（65/102）。

### 1.2 B 类（86 行，可复现边界；1.0.5 保留 B 86 行 + 升级 A 1 行）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| B1 `enum class errc`→`struct errc { enum _enum }` 的 78 个枚举值 | 78 | 410–487 / 638–715 | C++14 [syserr.errc] 19.5.2；契约 #17 | 保留 B | `errc::xxx` 拼写/`errno` 值与 std 等价，但类型层为模拟（不可作枚举类型用）；`errno` 值随 OS（POSIX/Windows 不同） | 契约 #17；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, ErrcConstantsMatchErrno)`；负向 `neg_error_errc_scoped_type.cpp` |
| B2 `error_code`/`error_condition` 安全 bool | 4 | 392–393,914–915 / 620–621,2247–2248 | C++11 `explicit operator bool` 的 C++98 载体；契约 #22/#23 | 保留 B | reference `explicit operator bool` → 本库成员函数指针 `_Bool_type`（可隐式转 `bool`，std 为 explicit；`bool b = ec` 在 std 不可编译而本库可） | 契约 #22/#23；`unit/error/error_code_condition_test.cpp:TEST(ErrorCode, SafeBoolBoundaries)` |
| B3 `exception_ptr` 平台 ABI 委托 + `make_exception_ptr` 旧编译器边界 | 2 | 918–919 / 2251–2252 | C++14 [exception_ptr] 18.8.5；契约 #4/#13 | 保留 B | 整族经平台 ABI 委托宿主（Itanium `__cxxabiv1::__exception_ptr` / MSVC）；不支持 ABI 的后端整族不提供；`make_exception_ptr` 在 g++4.4.7/libstdc++4.4.7 上「拷贝抛出」路径不承诺 | 契约 #4/#13；`unit/error/error_exception_ptr_test.cpp`（12 TEST） |
| B4 `throw_with_nested` 转发引用→`const&` | 1 | 1121 / 3690 | C++14 [except.nested] 18.8.6/8；契约 #15 | 保留 B | `_Tp&&`→`const _Tp&`（C++98 无转发引用）；数组实参衰变保留元素 cv（`catch (int*)` 捕不到）；非类类型直接 `throw`（不实例化 `_Nested_exception<T>`） | 契约 #15；`unit/error/error_nested_test.cpp:TEST(ErrorNested, ThrowWithNestedWrapsClassType)`、`ThrowWithNestedNonClassThrowsValue` |
| B5 `errc` 类型层模拟（kind_mismatch） | 1 | 1198 / 3972 | C++14 [syserr.errc] 19.5.2；契约 #17 | 保留 B | reference `enum class errc` vs 目标 `struct errc { enum _enum {…} }`：拼写/值等价，但 `errc` 是 struct（A9 升级只消除 trait 可观察差异，不改变类型层） | 契约 #17；负向 `neg_error_errc_scoped_type.cpp` |

> B 闭合（1.0.5）：**B 86 = 保留 B 86 + 升级 A 0**；1.0.3 的 87 行 B 中 1 行（A9）升 A。逐行 disposition 见 [b-actions/runtime.csv](../api-surface/b-actions/runtime.csv)（`family=error-*`）。

### 1.3 C 类（3 行，C++98 不可诚实模拟，显式不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| C1 `get_new_handler` | 1 | 488 / 716 | C++14 [new]/[support.dynamic]（C++11 新增） | 不提供 | C++98 宿主无「查询当前 `new_handler`」接口；与 `get_terminate` 同口径，不伪造 | 契约 §1（C）；负向 `tests/negative/error/neg_error_get_new_handler.cpp`（1.0.4 补，缺口关闭） |
| C2 `get_terminate` | 1 | 489 / 717 | C++14 [exception] 18.8.1（C++11 新增）；契约 #31 | 不提供 | C++98 宿主无查询当前 terminate handler 的接口；伪造成本/跨库一致性不可接受（GCC 6.4 C++14 分支的 C++98 `using` 名单同样没有它） | 契约 #31；负向 `neg_exception_get_terminate.cpp` |
| C3 `type_info::hash_code` | 1 | 508 / 736 | C++11 新增 [type.info] `hash_code`；C++14 [typeinfo] | 不提供 | C++11 新增成员；`using ::std::type_info` 的 C++98 宿主类型无该成员，不能自定义冒充（会破坏 RTTI 实体同一性） | 契约 §1（C）；负向 `neg_error_type_info_hash_code.cpp`（1.0.4 补） |

### 1.4 D 类（12 行，废弃/政策不提供）

| 族 | 行数 | 数据行 / 差异行 | 标准条款 | 目标状态 | 边界 / 证据 | 契约/测试锚点 |
|---|---:|---|---|---|---|---|
| D1 废弃 unexpected 族（`uncaught_exception`/`unexpected`/`set_unexpected`/`get_unexpected`/`unexpected_handler`） | 5 | 490,492–494,515 / 718,720–722,743 | C++11 废弃 / C++17 移除（[depr.exception]）；契约 #28/#29 | 不提供 | 标准已废弃/移除，本库不提供、不转发；其中 4 行是 C++98 inherited（宿主曾有）但按废弃政策不提供 | 契约 #28/#29；负向 `neg_exception_uncaught_exception.cpp`、`neg_exception_unexpected.cpp`、`neg_exception_set_unexpected.cpp` |
| D2 `bad_array_new_length` 类/构造/析构/`what` | 4 | 351,365,395,496 / 579,593,623,724 | C++11 [bad.exception]；C++14 [new] | D 政策不提供（1.0.3 复核 F3 由 C→D） | C++98 宿主 `<new>` 无该 C++11 类型；可写但项目政策不新增异常类型（避免与宿主异常层级不一致） | 契约 §1（D）；负向 `neg_error_bad_array_new_length.cpp`（1.0.4 补） |
| D3 `std::hash<error_code>` 特化 | 2 | 502,512 / 730,740 | C++14 [unord.hash]/[syserr]（C++11 新增）；契约 #32（契约记 C） | D 政策不提供（1.0.3 复核 F3 由 C→D） | 本库可自行实现哈希，但项目政策不提供（error_code 非本库承诺的哈希面）；负向锁定 | 契约 #32（C→D 待统一）；负向 `neg_hash_error_code.cpp` |
| D4 `cxx14::string` std 名注入 | 1 | 920 / 2253 | 政策：不注入 std 名；extra-audit A2 | **1.0.4 已删除 using**（`future.hpp` 签名改 `::std::string`） | 本库无 `<string>` 模块；1.0.4 按 [prune-report.md](../api-surface/prune-report.md) §3.1 A2 删除，语义/ABI 不变 | [prune-report.md](../api-surface/prune-report.md) A2；负向 `neg_string_not_exported.cpp` |

> D 闭合：5 + 4 + 2 + 1 = 12。D2/D3 由 1.0.3 复核 F3 从 C 改判 D（政策不提供而非「不可诚实模拟」）；D4 已由 1.0.4 prune 消除。

### 1.5 闭合校验

- 模块闭合：**91 + 86 + 3 + 12 = 192** = `diff/differences.csv` 中 `module=error` 差异行数（167 + 7 + 12 + 6）。
- 1.0.5 处置闭合：1.0.3 B 87 = 保留 B 86 + 升级 A 1（A9）；A 90+1=91、B 87−1=86、C/D 不变。
- 复算片段（仓库根）：

```bash
python3 - <<'PY'
import csv,collections
rows=[r for r in csv.DictReader(open('docs/API分析/api-surface/classification/runtime.csv',encoding='utf-8')) if r['module']=='error']
cls=collections.Counter(r['class'] for r in rows)
cls['B']-=1; cls['A']+=1   # 1.0.5: row_id 1126 B->A
print(dict(cls), sum(cls.values()))
PY
# 期望：{'A': 91, 'B': 86, 'C': 3, 'D': 12} 192
```

## 2. GCC 6.4 差异摘要

| 指标 | reference（GCC 6.4 C++14） | target（本库 `cxx14`） | matched | reference_only | target_only | signature_mismatch | kind_mismatch |
|---|---:|---:|---:|---:|---:|---:|---:|
| error | 241 | 81 | 56 | 167 | 7 | 12 | 6 |

- **reference_only 167** 是本模块最大项：65 行 std 异常层级（A1，1.0.4 前缺失）+ 78 行 errc 枚举值（B1）+ 24 行其他（A3 宿主成员 6 + A5 `error_category` 拷贝封印 2 + B2 安全 bool 2 + C 3 + D1 5 + D2 4 + D3 2）。本库 target 面 81 行正是因为大量标准名以 `using` 宿主实体提供（target 抽取只看到 `using` 行，不展开宿主成员）。
- **target_only 7** 极少：`current_exception`/`rethrow_exception`（A6，reference 漏采 2）+ 安全 bool 载体（B2 2）+ `make_exception_ptr`/`exception_ptr`（B3 2）+ `cxx14::string`（D4 1，1.0.4 已删）。
- **signature_mismatch 12**：形参 `errc`→`errc::_enum`（A7 2）+ `noexcept`/返回类型（A2 7）+ `[[noreturn]]`（A8 1）+ `throw_with_nested`（B4 1）+ trait 特化（A9 1）。
- **kind_mismatch 6**：`using` 别名 kind 变化（A4 5）+ `enum class`→struct 模拟（B5 1）。
- **GCC 6.4 参考面与提取口径**：(1) `bits/exception_ptr.h`、`bits/nested_exception.h` 未完整映射进 error 模块 → `exception_ptr`/`current_exception`/`rethrow_exception`/`nested_exception` 相关行部分漏采（A6/B3/A1 的部分行）；(2) `<new>`/`<stdexcept>`/`<typeinfo>` 被模块映射计入 error，构成 A1 的 65 行来源；若按「17 模块承诺面」收紧，这 65 行应改判 D 政策项（1.0.3 已由 lead 裁决为 A-1 inherited，见 [classification/runtime.md](../api-surface/classification/runtime.md) §7-8）。

## 3. C++98 inherited vs C++14 delta

| 类 | inherited | delta | 合计 | 说明 |
|---|---:|---:|---:|---|
| A | **76** | 15 | 91 | inherited = 65 行 1.0.4 `using` 转发（A1）+ 6 行宿主成员（A3）+ 5 行 `using` 别名（A4）；delta = 表示差异/拷贝封印/漏采/形参模拟/`[[noreturn]]`/trait（7+2+2+2+1+1） |
| B | 0 | 86 | 86 | errc 模拟/安全 bool/exception_ptr ABI/throw_with_nested 均为本库 C++14 delta |
| C | 0 | 3 | 3 | C++11 新增接口/成员，C++98 宿主无实体 |
| D | 4 | 8 | 12 | inherited 4 = unexpected 族中 C++98 已存在项（`uncaught_exception` 等）；delta 8 = `bad_array_new_length` 4 + `hash<error_code>` 2 + `set_unexpected/get_unexpected` 2 |
| **合计** | **80** | **112** | **192** | 本模块 1.0.4 A 实现 = **65 行（全部 inherited）** |

- **本模块是 runtime 组 C++98 inherited 的主来源**：runtime 96 行 inherited 中 80 行在 error（另 16 行在 smart_ptr 的 auto_ptr 族）。
- 1.0.4 的 A 实现 102 行 = **65 inherited（本模块）** + 37 delta（container 23 + concurrency 12 + functional 2）；即 error 的 A 实现是「`using` 转发」而非重实现——`using ::std::bad_alloc;` 等与宿主实体同一，测试用 `cxx14::is_same` 断言（`error_std_exception_hierarchy_test.cpp` 17 TEST）。
- inherited/delta 不改变 A/B/C/D 类值；`type_info` 的跨 ABI 结论见 [error 契约](../../test-contract/error.md) §11（`using ::std::type_info` 保证 `typeid` 实体同一，无 RTTI 布局风险）。

## 4. 契约/测试锚点与待统一项

- **契约锚点**：[error 契约](../../test-contract/error.md) §1（#1–#33 等，含 #17 errc、#18 trait、#22/#23 安全 bool、#28/#29 废弃）、§11（C++98 inherited/forwarding 65 行 + 测试/门禁证据）、§12（1.0.5 B 类处置：1 行升级 A + 86 行保留 B）。
- **测试锚点**：`tests/unit/error/{error_std_exception_hierarchy,error_code_condition,error_exception_ptr,error_nested,error_smoke,error_category,error_system_error}_test.cpp`；负向 16 条（`tests/negative/error/`，含 1.0.4 新增 `neg_error_bad_array_new_length`/`neg_error_get_new_handler`/`neg_error_type_info_hash_code`）；跨模块 `tests/integration/error_future_test.cpp`、`xintegration_error_future_test*.cpp`、`daily_error_chain_test.cpp`。
- **待统一项（交 task-8/lead，本表不改契约）**：
  1. 契约 #32 把 `hash<error_code>` 记 **C**，1.0.3 复核 F3 改判 **D**（policy 不提供）；#28/#29 的废弃族口径亦有 C/D 的历史措辞，需统一。
  2. 契约 §0 的 C 4 / D 4 与分类 1.0.5 的 C 3 / D 12 不是同一口径（契约行 vs 差分行），文档轮需注明避免误读。
  3. 1.0.5 升级 A 的 `row_id=1126` 依据见 [classification-1.0.5.md](../api-surface/classification-1.0.5.md) §2.3(c)，契约 §11/§12 已同步；覆盖例外锚点 `system_error.hpp:503→:515` 已重映射（`error.coverage-exceptions`）。

## 5. 模块结论

- **A 91 行的主体是「C++98 inherited forwarding」**：65 行标准异常层级/辅助名用 `using` 转发宿主实体（1.0.4 A-1），其余为表示差异/参考漏采/1 行 1.0.5 trait 升级；本模块没有「重实现」的 A 语义。
- **B 86 行集中在 errc 模拟**（78 + 类型 1）：`enum class errc`→`struct errc { enum _enum }` 使拼写/值与 std 等价但类型层可观察；安全 bool、exception_ptr ABI、`throw_with_nested` 为其余 4 项边界。1.0.5 把 trait 1 行升 A，同时保留 errc 类型层 B —— 精确区分「trait 可观察值」与「类型模拟」。
- **C 3 / D 12 边界清晰**：C 为 C++11 新增的查询接口/RTTI 成员（不伪造），D 为废弃族与 policy 项；1.0.4/1.0.5 已补齐 C/D 负向用例（1.0.3 的 6 行缺负向缺口已关闭）。
- **GCC 6.4 校准点**：`<new>/<stdexcept>/<typeinfo>` 被映射进 error 模块（A1 来源）、`bits/exception_ptr.h` 漏采（A6/B3）、GCC 6.4 仍提供 C++20 移除的 unexpected 族（D1）——均在 §2 写明。
- **后续动作**：仅剩契约 #32 的 C→D 与 §0 计数口径统一（task-8 文档轮），不涉及本模块语义修复。
