# runtime 模块 A/B/C/D 差异深度分类（1.0.3）

> 范围：`atomic`、`chrono`、`concurrency`、`error`、`smart_ptr`（runtime 五模块）。
> 输入：`docs/API分析/api-surface/diff/differences.csv`（`matched` 不导出，本范围差异行共 **1202**）、
> `diff/summary.md`、`extra-audit.md`、`docs/test-contract/{atomic,chrono,concurrency,error,smart_ptr}.md`，
> 必要时核对 `include/` 与 `third_party/gcc-6.4/` 参考头。
> 明细：同目录 `runtime.csv`（每行一条记录，列：module/diff_type/kind/qualname/
> reference_declaration/target_declaration/standard_ref/class/reason/action/evidence/
> mismatch_fields/ref_source/tgt_source）。

## 0. 口径与判类原则

- **A = 语义等价（差量应实现到等价）**：标准 C++14（含回溯 C++14 的 DR）公开面，目标已等价提供 /
  仅差 C++98 表示法 / 缺失但可诚实实现（1.0.4 输入）。
- **B = 有边界近似**：目标已提供，但因 C++98 语言/平台/单序政策存在**可观察边界**
  （tag 移动、安全 bool、scoped enum 模拟、变参→0~8 元、ratio alias-template、单序 seq_cst、
  异常 ABI、errc 模拟），边界必须写清并测试（1.0.5 输入）。
- **C = C++98 不可诚实模拟且不提供**：显式不提供，负向用例证明"真的没有"。
- **D = 废弃/政策不提供**：标准已废弃/移除，或项目政策不提供（含 C++17+ 口径外设施、
  特性测试宏、target-only 中应删除/移入 `detail` 的内部误暴露）。
- **行级分类，重载组共享理由**：`differences.csv` 每行独立给 class；同 kind+qualname+成因的
  重载组在 `reason/action` 上合并叙述，但 CSV 每行都有记录（1202/1202 行全覆盖，见 §9 校验）。
- **表示差异归 A，近似归 B**：`noexcept`→`throw()`、`= delete`→私有声明、`= default`/隐式成员、
  `constexpr` 缺失（C++98 无该语法，契约明确 constexpr 编译期承诺不在 A 类定义内）、继承/`using`、
  SFINAE 拼写、返回类型 traits 拼写 → **A**；而 C++98 无法复现的**源级可观察差异**
  （右值引用→tag、explicit operator bool→安全 bool、enum class→struct+enum、变参模板→固定元数、
  alias template→类模板、弱序→单序、ABI 委托）→ **B**。不得把近似写成 A。
- **C++17 及更高设施硬约束（lead 1.0.3 复核要求）**：不得把任何 C++17+ 标准设施归为 A/B，
  也不得把超标准 API 当作本库应提供的公开面——只能记 **C（C++98 不可模拟）或 D（政策不提供）**。
  本范围涉及项：`std::atomic::value_type/difference_type`（C++17 成员）→ D；
  `__cpp_lib_*` 特性测试宏（SD-6，C++20 才标准化该机制）→ D；逐条清单见 §10。
  唯一需说明的边界：LWG 2441 是**回溯 C++11/14 的缺陷修正（DR）**、非 C++17 新设施，见 §10。
- 参考面存在**已知漏采**（`bits/exception_ptr.h`、`bits/uses_allocator.h`、`future::swap` 等），
  目标已提供时记为 A 并在 reason 注明"reference 漏采"。

## 1. 总览统计

### 1.1 按模块

| module | 行数 | A | B | C | D | reference_only | signature_mismatch | kind_mismatch | target_only |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| atomic | 373 | 106 | 98 | 97 | 72 | 201 | 50 | 0 | 122 |
| chrono | 114 | 84 | 14 | 14 | 2 | 38 | 36 | 6 | 34 |
| concurrency | 366 | 114 | 234 | 9 | 9 | 110 | 56 | 12 | 188 |
| error | 192 | 90 | 87 | 9 | 6 | 167 | 12 | 6 | 7 |
| smart_ptr | 157 | 44 | 71 | 12 | 30 | 53 | 51 | 1 | 52 |
| **合计** | **1202** | **438** | **504** | **141** | **119** | **569** | **205** | **25** | **403** |

**行数闭合自检：A+B+C+D = 438+504+141+119 = 1202 = 分配差异行数（严格相等）**；
分模块/分差异类型计数与 `differences.csv` 逐项一致（§9）。

### 1.2 按差异类型 × 类

| diff_type \ class | A | B | C | D | 行数 |
|---|---:|---:|---:|---:|---:|
| reference_only | 235 | 125 | 129 | 80 | 569 |
| signature_mismatch | 149 | 36 | 12 | 8 | 205 |
| kind_mismatch | 10 | 15 | 0 | 0 | 25 |
| target_only | 44 | 328 | 0 | 31 | 403 |
| **合计** | **438** | **504** | **141** | **119** | **1202** |

### 1.3 关键读数

- **A 438 行中只有 77 行是"1.0.4 待实现"**（error 65 + concurrency 12），其余 361 行是
  "已等价/表示差异/参考面漏采"（保留，无实现动作）。
- **B 504 行**：主要是 target-only 的固定元数展开/tag 载体重载（concurrency 234、smart_ptr 71），
  属已登记边界的保留面；1.0.5 以"边界测试 + 文档"为主（可升级为 A 的候选见 §3.2）。
- **C 141 行**：原子弱序/显式家族/char16 底座/线程退出钩子/UDL/ABI 查询接口/hash 等，
  全部显式不提供；其中 6 行尚缺负向用例（§4.2）。
- **D 119 行**：废弃族（volatile 原子访问、atomic_init 宏族、auto_ptr、uncaught/unexpected 族）
  + C++17+ 口径外 9 行（atomic `value_type/difference_type` 5 + 特性测试宏 3 + …，见 §10）
  + target-only 内部误暴露/政策删除 31 行。

## 2. A 类清单

### 2.1 A 类构成（按模块/差异类型）

| module | A 合计 | reference_only A | signature_mismatch A | kind_mismatch A | target_only A | 其中 1.0.4 动作 |
|---|---:|---:|---:|---:|---:|---:|
| atomic | 106 | 64 | 34 | 0 | 8 | 0 |
| chrono | 84 | 23 | 36 | 0 | 25 | 0 |
| concurrency | 114 | 66 | 39 | 5 | 4 | 12 |
| error | 90 | 73 | 10 | 5 | 2 | 65 |
| smart_ptr | 44 | 9 | 30 | 0 | 5 | 0 |

### 2.2 已等价（无需 1.0.4 动作，保留）

- **atomic（106）**：标准原子公开面已由 `atomic<T>`/`CXX14_ATOMIC_BASE` 等价提供——
  构造/析构/拷贝封印（`= delete`→私有）45 行、`operator=` 拷贝封印 17 行、
  非 volatile 转换运算符/`is_lock_free`、long long 特化 `struct` 表示 2 行；
  signature_mismatch 34 行为 `noexcept`/形参拼写（`__atomic_base`→`CXX14_ATOMIC_BASE`）表示差异；
  target-only 8 行 = LWG 2441 定宽别名（**DR 回溯 C++11/14，非 C++17 新设施**；GCC 6.4 未实现该 DR
  故 reference 无行，契约 atomic §1.5 按标准 43 别名登记 A）。
  `value_type/difference_type`（C++17 成员）已移入 D（§10）。
- **chrono（84）**：`ratio::num/den` 类外 ODR 定义 18、`is_steady` 2、duration 默认成员 3；
  signature_mismatch 36 行仅差 `constexpr`/SFINAE 哑形参/返回类型拼写（`__duration_common_type`）；
  target-only 25 行 = `common_type` 2 元 + 3~8 元逐级展开（C++14 [meta.trans.other] 递归定义，
  契约 #42–#44 A；参考 GCC 6.4 `common_type` 已含变参偏特化）。
- **concurrency（114，其中 12 行动作项见 §2.3）**：拷贝封印（`= delete`→private）24+5、
  标准成员/漏采（`future/shared_future` 类表示、`get/share`、`packaged_task` 基类继承成员、
  `wait_until`/`try_lock_until` 泛化实现）26、allocator-aware 构造 12（动作项）、
  4 行 target-only 标准成员（`once_flag` 析构、`promise<void>` swap、`future/shared_future::swap`）、
  signature_mismatch 35 行为 `noexcept`/SFINAE/返回类型 traits 表示差异。
- **error（90，其中 65 行动作项见 §2.3）**：`exception`/`bad_exception` 成员（using 宿主实体）6、
  `error_category` 拷贝封印 2、`is_error_condition_enum` 外的 signature_mismatch 8、
  `current_exception`/`rethrow_exception`（reference 漏采）2、`errc::_enum` 形参的
  `make_error_code/make_error_condition` 2、using 别名 kind 差异 5（exception/terminate 族）。
- **smart_ptr（44）**：`default_delete` 族 8（唯一实现源已移至 memory 模块，cxx14 顶层 using，
  语义等价、契约 U15）、`noexcept`/返回类型/形参拼写 26（含 `get_deleter` 引用折叠拼写）、
  拷贝封印 3、`owner_before` 2 + `shared_ptr` 转换构造 1（reference 漏采）、
  `allocator`/`allocator_traits` 顶层 using 2（memory 模块交叉引用）。

### 2.3 1.0.4 待实现 A 项（77 行，2 批）

**A-1 error：std 异常层级/辅助类型 alias 补齐（65 行）**

- 背景：`tools/config/api_surface.json` 的 `reference.module_files_extra.error` 把 GCC 6.4 的
  `new$`/`stdexcept$`/`typeinfo$` 映射进 error 模块；目标 error 模块只镜像
  `<exception>`/`<system_error>`（`using ::std::exception/bad_exception/terminate/set_terminate/terminate_handler`），
  未镜像 `std::bad_alloc`、`bad_cast`、`bad_typeid`、`logic_error` 与 `runtime_error` 全族、
  `type_info`、`nothrow_t/nothrow`、`new_handler/set_new_handler`。
- 处置：在 `include/cxx14/error/exception.hpp`（或新增小头）按现有 `using ::std::...` 口径补齐
  14 个类型/对象/自由函数的 alias；语义零成本（宿主 C++98 已提供同实体）。
  涉及 65 行：class 14 + 构造 26 + 析构 15 + what/operator==/before/name/operator= 8 +
  `set_new_handler`/`new_handler`/`nothrow` 3。
- 注：`std::bad_array_new_length` 不在此批（C++11 新增，C++98 宿主无实体 → C，见 §4）；
  `type_info::hash_code` 同为 C++11 成员 → C。**该批是否纳入 cxx14 错误模块由 lead 裁决**
  （若判"`<new>`/`<stdexcept>`/`<typeinfo>` 不属于 17 模块承诺面"，则改判 D 政策项）。

**A-2 concurrency：allocator-aware 构造 + uses_allocator 偏特化（12 行）**

- `promise<T>/promise<T&>/promise<void>` 的 `promise(allocator_arg_t, const Alloc&[, promise&&])`
  （6 行）、`packaged_task<R(Args...)>` 的 allocator 构造 5 元组（4 行）、
  `uses_allocator<promise<_Res>, _Alloc>` / `uses_allocator<packaged_task<_Res>, _Alloc>`（2 行）。
- 依据：C++14 [futures.promise]/[futures.task]/[allocator.uses]；库已有
  `cxx14::allocator_arg_t/allocator_arg/uses_allocator`（memory 契约 #38/#39 A），
  C++98 可用 `allocator_traits::rebind` 诚实实现共享状态分配，不属语言不可模拟。
- 处置：1.0.4 实现构造分派（`allocator_arg` 形参 + 状态分配器注入）与 `uses_allocator` 偏特化，
  补正向/负向测试；若 lead 认为超出口径可整体降 B 并登记边界（本表按 A 处理）。

## 3. B 类清单（1.0.5 输入，504 行）

### 3.1 按族汇总

| 族 | 行数 | 分布 | 边界（1.0.5 需写清/测试） |
|---|---:|---|---|
| 原子兼容设施/宏 | atomic 98 | CXX14_ATOMIC_BASE 43、CXX14_ATOMIC_* 宏 37、atomic_contract 8、spinlock 6、LOCK_GUARD 3、FLAG_BASE 1 | 非标准公开基类/宏白名单；契约 A2/A21/A27–A31、extra-audit §4.4.2/§4.4.3 登记保留；FLAG_BASE 待 ABI/layout 裁决 |
| chrono ratio alias-template / `%=` | 6 | ratio_add/subtract/multiply/divide 4 + duration::operator%= 2 | alias template 类型身份不可复现（`is_same<ratio_add<A,B>, ratio<...>>`）；`%=(浮点 rep)` 从 SFINAE 软失败变硬错误（契约 #51） |
| chrono 能力宏 | 8 | CXX14_CHRONO_HAS_* / CXX14_CLOCK_SOURCE_* | 平台能力宏，非 std 名；白名单保留 |
| concurrency 变参→0~8 元 | 165 | async 42、call_once 16、packaged_task 全族 58、thread 13、lock/try_lock 12、swap 9 等 | C++98 无变参模板/转发引用；9 元起不提供；async 类函数对象需 result_type（契约 #19） |
| concurrency tag 移动/枚举模拟/安全 bool | 62 | tag 移动 37、enum class→struct+enum 15、enum 值 11、安全 bool 2 | C++98 无右值引用（需 `cxx14::move`、异常规范差异）；enum class 可隐式转 `_enum/int`（契约 #13/#20/#22） |
| concurrency 其他 | 7 | `notify_all_at_thread_exit` 1、`is_error_code_enum<future_errc::_enum>` 1、detail 命名空间 1、target 侧标准成员实现 4 | 契约 #14/#20/§7.1 已登记；detail 不计公开面 |
| error errc 模拟 | 80 | 78 个 errc 常量 + errc kind + `is_error_condition_enum` trait | `struct errc { enum _enum }`：值/拼写等价，类型不可作 enum、trait 挂在 `_enum`（契约 #17；trait 可升级见 §3.2） |
| error 安全 bool / ABI | 6 | error_code/condition 安全 bool 4、exception_ptr 2（using + make_exception_ptr）、throw_with_nested 1 | C++98 无 explicit operator bool；exception_ptr 平台 ABI 委托；throw_with_nested 数组实参 constness（契约 #7/#13/#15） |
| smart_ptr 工厂 arity / tag / 安全 bool | 71 | target 侧 allocate_shared 17 + make_shared 9 + make_unique 8 + tag/转换构造 5 + 安全 bool 2 = 41；ref 侧 tag 移动 9 + 安全 bool 2 = 11；signature 侧 tag 移动 16 + 变参 1 = 17；kind tag 1 | 单次分配/ref-cref 解包/分配器钩子语义保留；2~8 元 const& 转发替代完美转发（契约 S14/S15/U16）；tag 移动需 `cxx14::move` |

> 注：`__cpp_lib_make_unique`/`__cpp_lib_shared_timed_mutex`/`__cpp_lib_chrono_udls` 三个特性测试宏
> 按 lead 1.0.3 硬性口径归 **D**（SD-6/C++20 标准化机制、非 C++14 标准正文设施，见 §10），不计入 B。

### 3.2 B 类 1.0.5 处置建议

- **保留 + 边界测试/文档**（绝大多数）：target-only 的 arity/tag/enum/宏/兼容设施按契约登记；
  1.0.5 只需补"边界可复现证据"与负向用例（9 元上限、void 指针算术等已存在）。
- **可升级为 A 的候选（建议 1.0.5 复核，2 项）**：
  - **B-UP1** `is_error_condition_enum`：当前特化在 `errc::_enum` 上（源级 `error_condition ec = errc::x` 可用），
    但 `is_error_condition_enum<errc>` 与 std 不一致；可同时对 `errc` 与 `errc::_enum` 双特化 → 消除可观差异。
  - **B-UP2** `duration::operator%=(浮点 rep)`：当前为普通成员（硬错误），可改为 `enable_if` 哑形参/
    类内特化使浮点 rep 无重载（软失败），向契约 #51 的"B 边界"收窄。
- **不可升级（C++98 语言边界）**：tag 移动、安全 bool、enum class、变参元数、ratio alias-template、
  单序 seq_cst、异常 ABI。

## 4. C 类清单（141 行，显式不提供）

| 模块 | 行数 | 族与依据 |
|---|---:|---|
| atomic | 97 | `memory_order` 枚举/枚举值/typedef 8 + `*_explicit` 家族 28 + 带 order 形参的非 explicit 成员/自由函数 38（C1/C2）、fence/kill_dependency 3（C3–C5）、char16/32 底座（别名 2 + 转换 using 2 + char16/32 特化拷贝赋值 5）7、signature_mismatch 11（9 行 order 形参 + 2 行 char16/32 struct 配对）；**带 order+volatile 的行按 C2 归类，纯 volatile 行归 D4** |
| chrono | 14 | `chrono_literals`/UDL 12 + `std::literals` 命名空间 2（契约 #53，C++98 无 UDL 语法）；`__cpp_lib_chrono_udls` 宏按 lead 口径归 D（§10） |
| concurrency | 9 | `operator<<(ostream, thread::id)` 1（契约 #4）+ 线程退出钩子族 8（`set_value_at_thread_exit`/`set_exception_at_thread_exit`/`make_ready_at_thread_exit`，契约 #23） |
| error | 9 | `bad_array_new_length` 类/构造/析构/what 4（C++11 类型，宿主 `-std=c++98` 无实体）、`get_terminate`/`get_new_handler` 2（C++98 无查询接口，同 C 口径）、`hash<error_code>` 3（含 `type_info::hash_code` 为 C++11 成员） |
| smart_ptr | 12 | shared_ptr 原子函数 `_explicit`/memory_order 形态 10（契约 §0 C）+ `unique_ptr(nullptr_t)` 构造 2（C++98 无 nullptr 关键字；0/NULL 走 pointer 构造等价） |

### 4.2 C 类缺负向用例（建议 1.0.5 补，6 行）

- `bad_array_new_length`（4 行）、`get_new_handler`（1 行）、`type_info::hash_code`（1 行）
  目前无负向用例锁定"不提供"；其余 C 行均有契约负向用例或 C++98 语言边界说明。
- `unique_ptr(nullptr_t)`（2 行）为语言边界（C++98 无 `nullptr_t`），建议以"0/NULL 构造可用 +
  marker nullptr_t 二义"注释/用例固化。

## 5. D 类清单（119 行）

| 模块 | 行数 | 族与处置 |
|---|---:|---|
| atomic | 72 | volatile 原子访问 52（D4，负向已锁）+ `atomic_init`/`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT` 3（D1–D3）+ `atomic_flag(bool)` 实现细节构造 1（B2/D3）+ **C++17 口径外 `value_type/difference_type` 5**（D，见 §10）+ **target-only 内部误暴露 11**：`atomic_pointer_ops` 10、`CXX14_ATOMIC_FLAG_DATA_TYPE` 1 → 1.0.4 移入 `detail::atomic` |
| chrono | 2 | `cxx14::numeric_limits` std 名注入 1 → 1.0.4 删除 using（extra-audit A1）+ `__cpp_lib_chrono_udls` 特性测试宏 1（D 政策，§10） |
| concurrency | 9 | `native_*` 内部平台原语 using 7、`execute_native_thread_routine` 1 → 1.0.4 删除/移 `detail::concurrency`（extra-audit L3/L4）+ `__cpp_lib_shared_timed_mutex` 特性测试宏 1（D 政策） |
| error | 6 | `uncaught_exception`/`unexpected`/`set_unexpected`/`get_unexpected`/`unexpected_handler` 5（契约 #28/#29，负向已锁）+ `cxx14::string` std 名注入 1 → 1.0.4 删除 using（extra-audit A2，同步 future.hpp 签名/负向用例） |
| smart_ptr | 30 | `auto_ptr` 全族 21 + auto_ptr 互操作构造/赋值 3（契约 §0 D）+ `__cpp_lib_make_unique` 特性测试宏 1（D 政策）+ **target-only 内部误暴露 5**：`nullptr_t` 1（extra-audit L10/H1，最高风险）、`unique_ptr_detail` 命名空间+swap 2（L6）、`cxx14::get(_Ref_tuple)` 2（内部 helper） → 1.0.4 改名/移 detail |

## 6. target-only 处理建议（403 行）

| 处置 | 行数 | 内容 |
|---|---:|---|
| 保留（A：标准等价面） | 44 | LWG 2441 定宽别名 8、`common_type` 3~8 元 25、`once_flag` 析构 1、`promise<void>` swap 1、`future/shared_future::swap` 2、`exception_ptr` 家族（current/rethrow/using）3、`owner_before` 2、shared_ptr 转换构造 1、`allocator/allocator_traits` using 2；均为本库实现的标准公开面或参考面漏采 |
| 保留（B：非标准兼容设施/宏/模拟/arity/tag） | 328 | atomic 兼容设施/宏 98、chrono 能力宏 8、concurrency arity/tag/enum/安全 bool/detail 176、error 安全 bool/exception_ptr 4、smart_ptr 工厂 arity/tag/安全 bool/组织别名 42；extra-audit 判"必要但非标准/扩展/宏白名单"，1.0.5 登记边界 |
| 删除/移入 detail（D：政策） | 31 | 与 extra-audit 可执行面一致：L2 `atomic_pointer_ops` 10、L1 `CXX14_ATOMIC_FLAG_DATA_TYPE` 1、atomic `value_type/difference_type` 5（C++17 口径外）、L3 `native_*` 7、L4 `execute_native_thread_routine` 1、A1 `numeric_limits` 1、A2 `string` 1、L6 `unique_ptr_detail` 2、L10 `nullptr_t` 1、`cxx14::get` 内部 helper 2。**其中 `nullptr_t`（H1）与 `CXX14_ATOMIC_FLAG_BASE`/`CXX14_ATOMIC_BASE`（H3/H4）需 lead 裁决**；`nullptr_t` 与 cstddef/type_traits 契约"nullptr_t C 类不提供"直接矛盾，必须改名/降 detail 或修约，不得维持现状 |

## 7. 与现有契约/审计的冲突与待裁决项

1. **chrono `ratio_add/subtract/multiply/divide`（4 行）**：契约 #4–#7 判 **A**；本表判 **B**
   ——C++14 alias template → C++98 类模板，`::type/num/den` 用法等价但类型身份
   （`is_same`、直接作类型）不可复现，属可观察近似。建议 1.0.5 登记该边界并同步契约措辞。
2. **concurrency tag 移动族（约 37 行：thread/unique_lock/shared_lock/promise/shared_future/swap）**：
   契约 #1/#7/#16/#17/#25/#26 将 `tag<T>` 移动/赋值记为 **A**；本表判 **B**
   （C++98 无右值引用：源级须写 `cxx14::move`、`noexcept`→`throw()`/无 noexcept 规格、
   删除器/可调用拷贝抛出行为与 std 分叉）。与 `move` 模块 B 口径一致。
3. **concurrency `future_status`**：契约 #21 判 **A**；本表判 **B**（enum class → struct+enum 模拟，
   可隐式转 `_enum/int`；与 cv_status/future_errc/launch 同族口径）。
4. **concurrency `lock`/`try_lock` 0~8 元**：契约 #9 判 **A**；本表 target-only 12 行判 **B**
   （变参模板 → 固定元数展开，9 元起不提供，属实现上限而非等价）。
5. **smart_ptr `default_delete`（8 行）**：契约 U15 判 **B**；本表判 **A**
   （唯一实现源在 memory 模块、cxx14 顶层 `using` 同一实体，删除语义等价；B 的"函数指针删除器静态断言"
   约束仍由 type_traits/负向用例承担）。
6. **smart_ptr `unique_ptr::get_deleter`（4 行）**：契约 U10/U18 判 **B**；本表判 **A**
   （仅 C++11 引用折叠的返回类型拼写差异，`_Const_deleter_ref` 与 `const D&` 语义等价）。
7. **error `is_error_condition_enum`（1 行）**：契约 #18 判 **A**；本表判 **B**
   （trait 挂在 `errc::_enum` 而非 `errc`，`is_error_condition_enum<errc>` 与 std 不一致；
   可修，见 B-UP1）。
8. **error std 异常层级 alias（65 行）**：契约未列（error 模块标准头只承诺 `<exception>`/`<system_error>`）；
   本表判 **A（1.0.4 补 alias）**——因参考面模块映射把 `<new>/<stdexcept>/<typeinfo>` 计入 error。
   若 lead 判"非 17 模块承诺面"，应改判 **D 政策项**（§2.3 A-1）。
9. **concurrency allocator-aware 构造（12 行）**：契约未登记（#17/#18 未列 allocator 构造）；
   本表判 **A（1.0.4 实现）**。若口径不纳入，则降 B 并登记边界（§2.3 A-2）。
10. **atomic `value_type/difference_type`（5 行）与契约 A10/A15**：契约 A10 将旧自研
    `value_type/difference_type` 判 **A（兼容成员）**；但该成员是 **C++17 才标准化**的
    `std::atomic` 成员，按 lead 1.0.3 硬性口径（C++17+ 只能 C/D）本表判 **D 政策（不纳入 C++14
    承诺面，旧公开面兼容保留/后续移除）**。契约需同步修订措辞。
11. **`cxx14::nullptr_t`（smart_ptr target-only 1 行，D）**：与 cstddef/type_traits/functional 契约
    "C 类不提供 nullptr_t" 直接矛盾（extra-audit H1）；分类为 D（政策删除/改名），但**需 lead 裁决**
    是"改名 + 契约维持 C"还是"修订契约为 B"。
12. **`CXX14_ATOMIC_FLAG_DATA_TYPE`/`atomic_pointer_ops`（D）**：extra-audit L1/L2 建议移 detail；
    本表 D 与之一致，但涉及公开基类内部引用，1.0.4 改动需同步 `check_layout`/契约 A2。
13. **`CXX14_ATOMIC_BASE`/`CXX14_ATOMIC_FLAG_BASE`（B）**：契约 A2/A21/A28 登记为公开兼容设施，
    extra-audit H3/H4"保留待论证"；本表按 B 保留，是否彻底 detail 化需 lead 裁决（会影响自由函数
    形参拼写与 `is_base_of`/布局观测）。

## 8. 模块结论

- **atomic**：核心语义（bool/整型/指针特化、load/store/exchange/CAS、指针元素算术、`atomic_flag`、
  free functions、43 别名、锁宏）与 GCC 6.4 C++14 等价或已按契约实现；差异集中在
  ①单序政策导致的弱序/显式家族 C 类（97 行）、②volatile 原子访问 D 类（52 行）、
  ③非标准兼容设施/宏 B 类（98 行，含公开基类 CXX14_ATOMIC_BASE）、④DR 定宽别名 A 类 8 行
  + C++17 成员 `value_type/difference_type` D 类 5 行。1.0.4 可执行项仅"内部误暴露降 detail"
  （11 行 + FLAG_BASE 裁决）。
- **chrono**：`ratio`/`duration`/`time_point`/`clock`/`common_type` 语义全面等价（A 84），
  唯一实质差异是 UDL C 类（14，含 literals 命名空间）与 `ratio_*` alias-template、`%=(浮点 rep)`
  的 B 类（6）；`numeric_limits` 注入 1 行应删（D），能力宏 8 行 B 保留，
  `__cpp_lib_chrono_udls` 特性宏 1 行 D。1.0.4 无 A 实现项。
- **concurrency**：语义面最大、边界最多——B 234 行（变参→0~8 元、tag 移动、enum 模拟、安全 bool）
  是模块主特征；C 9 行（流输出/线程退出钩子）与 A 114 行（拷贝封印/标准成员/allocator-aware 12 行）
  清晰可分。1.0.4 动作：allocator-aware 构造 + `uses_allocator` 偏特化（12 行）、`native_*`/
  `execute_native_thread_routine` 降 detail（8 行）、特性测试宏 D（1 行）。**契约把 tag 移动记 A
  的条目需按 B 复核**。
- **error**：`exception_ptr`/`nested_exception`/`system_error` 家族 A/B 分布合理（A 90/B 87），
  D 6 行为标准废弃/注入；C 9 行为 C++11 新增接口/类型（get_terminate、get_new_handler、
  bad_array_new_length、hash、type_info::hash_code）。1.0.4 动作最大项是 std 异常层级 alias（65 行，
  需 lead 确认模块边界），其次 `cxx14::string` 注入删除 1 行。
- **smart_ptr**：`unique_ptr`/`shared_ptr`/`weak_ptr` 语义完整，B 71 行（工厂 0~8 元、tag 移动、
  安全 bool）为已登记边界；D 30 行 = auto_ptr 全族（24）+ 特性测试宏（1）+ 内部误暴露（5，
  其中 `nullptr_t` 为最高风险契约冲突）；A 44 行为 `default_delete`（memory 模块）/转换构造/
  `get_deleter` 拼写/`owner_before` 等已等价面。1.0.4 动作：`nullptr_t` 改名 + `unique_ptr_detail`/
  `get` helper 降 detail（5 行，`nullptr_t` 待裁决）。

## 9. 复现、行数闭合与覆盖校验

- 本分类由 `differences.csv` 逐行生成（一次性脚本，未入库；规则按"模块 × diff_type × kind ×
  qualname × signature/表示特征"有序匹配，人工复核冲突/边界项），CSV 行序与
  `differences.csv` 数据行序一致，`evidence` 列记录源行号与 `ref/tgt source:line`。
- **行数闭合自检（本次交付硬性要求，已通过）**：本范围 `differences.csv` 差异行 = 1202；
  `runtime.csv` 数据行 = 1202；**A+B+C+D = 438+504+141+119 = 1202（严格相等）**；
  模块级计数 `atomic 373 / chrono 114 / concurrency 366 / error 192 / smart_ptr 157` 与
  summary.md 逐模块差异行数一致；module×diff_type 计数与 `differences.csv` 逐项一致。
- 覆盖校验（在本仓库根执行）：

```bash
python3 - <<'PY'
import csv, collections
mods = {'atomic','chrono','concurrency','error','smart_ptr'}
diff = list(csv.DictReader(open('docs/API分析/api-surface/diff/differences.csv', encoding='utf-8')))
run  = list(csv.DictReader(open('docs/API分析/api-surface/classification/runtime.csv', encoding='utf-8')))
sel = [r for r in diff if r['module'] in mods]
cls = collections.Counter(r['class'] for r in run)
print('差异行数:', len(sel), '| 分类行数:', len(run))
print('闭合 A+B+C+D:', sum(cls.values()), '==', len(sel), '->', sum(cls.values()) == len(sel))
print('module×diff_type 一致:', collections.Counter((r['module'], r['diff_type']) for r in sel)
      == collections.Counter((r['module'], r['diff_type']) for r in run))
print('class:', dict(cls))
print('唯一证据行:', len({r['evidence'].split('differences.csv:')[1].split(';')[0] for r in run}))
PY
```

- 上述命令实测输出：`差异行数: 1202 | 分类行数: 1202`、`闭合 A+B+C+D: 1202 == 1202 -> True`、
  `module×diff_type 一致: True`、`class: {'A': 438, 'B': 504, 'C': 141, 'D': 119}`、`唯一证据行: 1202`。
- 限制：本表不改源码/契约/其它分类；`target_only` 行分类为"应该保留/删除"的政策判断，
  其中 `nullptr_t`、`CXX14_ATOMIC_BASE/FLAG_BASE`、error 模块边界、concurrency allocator-aware
  四项需 lead/契约联合裁决（§7）。

## 10. C++17+ 标准设施自检（lead 1.0.3 硬性口径）

**结论：本范围 A/B 行中不存在按 C++17 及更高标准新增的公开设施**。逐项自检：

| 设施 | 标准来源 | 本表分类 | 说明 |
|---|---|---|---|
| `std::atomic<T>::value_type` / `difference_type`（target-only 5 行：`atomic<bool>/<T*>` 3 + `CXX14_ATOMIC_BASE` 2） | C++17 P0558R1 为 `atomic` 补 `value_type`/`difference_type`；GCC 6.4 C++14 参考面无此成员 | **D** | 不纳入 C++14 承诺面；与契约 A10/A15「兼容成员 A」冲突，契约需修订（§7-10）。旧自研公开面如需兼容，仅作政策保留、须登记；不得进入 1.0.4 A 清单 |
| `__cpp_lib_chrono_udls` / `__cpp_lib_shared_timed_mutex` / `__cpp_lib_make_unique` | 特性测试宏（SD-6；该宏机制 2016 起、C++20 才标准化进标准正文）；非 C++14 标准正文公开名 | **D**（3 行） | 政策不定义：对应设施为 C 类（UDL）或 B 近似（shared_timed_mutex/make_unique），定义宏即谎报；不得当成本库应提供的公开面 |
| `LWG 2441` 定宽原子别名（target-only 8 行：`atomic_int8/16/32/64_t`、`atomic_uint8/16/32/64_t`） | **缺陷报告（DR）回溯 C++11/14**（cppreference 记 since C++11；契约 atomic §1.5 按标准 43 别名登记） | **A**（DR 口径） | 非 C++17 新增设施，不宜按 lead 口径降级；若复核方认定 LWG 2441 属 C++17 才可移植，则这 8 行应改 D（政策口径）——**待复核裁决** |
| `atomic_init`/`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT`/volatile 原子访问 | C++20 移除/废弃 | **D**（56 行） | 废弃族，负向已锁 |
| `uncaught_exception`/`unexpected` 族 | C++17 废弃/移除 | **D**（5 行） | 废弃族，负向已锁 |
| 其余 A/B 行 | C++14/C++11 及更早 | A/B | 已逐行核对 `standard_ref`：无 C++17+ 条款；`common_type` 3~8 元为 C++14 变参递归（GCC 6.4 参考头已有偏特化），`allocator_arg/uses_allocator` 为 C++11，`owner_before`/`make_unique`/`shared_timed_mutex` 分别为 C++11/C++14 |

## 复核修正（2026-12-15，独立审核后）

- F2：concurrency `cxx14::detail` B→D（内部命名空间，不属公开面）。
- F3：`std::operator<<`(thread::id) 1、`std::bad_array_new_length` 4、`std::hash<error_code>` 2 由 C→D（政策不提供，非 C++98 不可模拟）。
- 修正后本组分类：**A 438 / B 503 / C 134 / D 127 = 1202**。
