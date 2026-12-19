# error —— 1.1.5 第一轮属性验证（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.5 第一轮（属性族：**noexcept / throw / 异常规范**） |
| 模块 | `error`：`include/cxx14/error/**`（3 个公开头共 1202 行：`error.hpp` 40、`exception.hpp` 573、`system_error.hpp` 659，另 `CMakeLists.txt`）+ `include/cxx14/detail/error/**`（2 个内部头：`abi_eh_include.hpp` 18、`throw_helpers.hpp` 92）；测试 `tests/unit/error/**`（11 文件/4778 行）、`tests/negative/error/**`（16 例）、`tests/regression/error/**`（1 文件）、`tests/cxx14/error/**`（1.1.4 无 → 本版新增 1 文件/885 行） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/error` / `ver115/error` |
| 基线 | `84acc17ae`（1.1.4 合并提交；与 `ver115/integration` 同点） |
| C++14 参考 | 标准条款 [except.spec]、[exception.ptr]、[nested]、[syserr]、[functexcept]；GCC 6.4 原文（`third_party/gcc-6.4/include/c++/6/system_error`、`bits/exception_ptr.h`、`bits/nested_exception.h`、`bits/functexcept.h`、`src/cxx11/system_error.cc`、`src/eh_ptr.cc`）；本机 std oracle `g++ 13.3.0 -std=c++14` 与 `clang++ 18.1.3 -std=c++14`（同一 TU 双端同源对拍） |
| 被测侧 | Ubuntu 24.04.5 LTS **aarch64**；g++ 13.3.0 / clang++ 18.1.3：`-std=c++98 -Wall -Wextra -Werror -pedantic` 严格档；`-std=c++14` 对拍档（error 三头均可编译） |
| 审计维度 | ① `error_code`/`error_condition`/`error_category`/`system_error` 的构造/析构/move/copy/swap/赋值/比较/`message`/`operator<<`/安全 bool 异常规范与 C++14 对拍；② `exception.hpp`：`exception_ptr` 族（含 `CXX14_EXCEPTION_TYPE_CXA`、`void*` 比较）、`current_exception`/`rethrow_exception`/`make_exception_ptr`、`nested_exception`/`throw_with_nested`/`rethrow_if_nested`/`rethrow_nested`；③ `detail/error/throw_helpers.hpp` 与 `__throw_system_error`（`CXX14_NORETURN` 无 `throw()`）；④ 条件宏/诊断 pragma/`-fno-exceptions`/无 EH ABI 分支；⑤ 既有 B 边界（safe-bool、`errc` struct、`void*` 比较族）与新增 B；⑥ C++14 `noexcept`/`is_nothrow_*` 159 项对拍、运行期语义、编译期 override 强制 |
| 结论 | **P0 = 0**：全部公开面异常规范与 GCC 6.4 / C++14 一致（159 项 `noexcept`+trait 对拍仅 1 项 DIFF，即已登记跨模块 B `std::swap(exception_ptr)`；`is_nothrow_*` 全同值；4 项运行期语义 PASS；override 探针 4 拒绝 + 1 接受与标准一致；`-fno-exceptions` 可编译）。**P1/B = 6**：新增 2（`_Nested_exception` 显式析构 `throw()` 过宽接受、`error_category::operator<` 裸指针序 vs `std::less`）+ 交叉引用既有 4（`std::swap(exception_ptr)`、safe-bool、`errc` struct、`exception_ptr` move 重载缺失）；**P2 = 4**（新增 C++14 测试 4 TEST；契约 row 8/14/19 措辞建议；`tests/unit/error` 无规范断言已由新 C++14 文件覆盖）；**库源码 0 改动**（仅新增测试 + 报告） |
| 测试 | 新增 `tests/cxx14/error/error_exception_spec_cxx14_test.cpp`（885 行，4 TEST，C++14 模式，仅 include 公开聚合头 `<cxx14/error/error.hpp>`，GLOB 自动注册，无需改 CMake） |
| 结果 | 新增 TU `-std=c++14 -Wall -Wextra -Werror -pedantic` 双编译器严格编译 PASS + **4/4 PASS**；oracle 159 项 1 DIFF（已知 B）；mep 探针 2/2 一致；override 探针 4/4 拒绝 + 1/1 接受；嵌套析构对比探针（std 拒绝 / 本库接受并 terminate）；no-EH 探针 2/2；门禁：`test_purity --gate` PASS（8 项 0 FAIL；扫描 gtest TU 13、负向 16、合计 29 `.cpp`）、`check_contract_refs --module error` PASS（5 项 0 FAIL；45 A/B 行、180 标记、15 文件）、`check_test_includes` PASS（1049 include/21 头）、`check_license_headers` PASS（853 文件 bad=0）、`run_negative_tests --module error` 16/16 PASS。**未在本 worktree 跑全量 ctest**（定向验证；全量由 lead 合并后跑） |
| 探针 | `/home/honor/桌面/tmp/cxx14-115-probes/error/`：`noexcept_oracle_probe.cpp`（159 项，`noexcept_oracle_probe_{g++,clang++}.log`）、`mep_probe.cpp`（`mep_probe_*.log`）、`spec_override_ok.cpp`/`spec_override_looser_name.cpp`/`spec_override_looser_dec.cpp`（`spec_override_probe.log`）、`nested_dtor_test.cpp`/`nested_dtor_ours.cpp`/`nested_dtor_ours_cxx98.cpp`（`nested_dtor_compare.log`/`nested_dtor_ours_cxx98.log`）、`noeh_error_tu.cpp`；测试运行日志 `error_exception_spec_cxx14_test_{g++,clang++}.log`、`negative_error.log` |

## 1. 审计口径

- **P 级定义（`接口属性审查范围.md` §3.3 / `docs/1.1.5计划书.md` §4）**
  - **P0**：错误异常规范导致可观察语义错误或 terminate 风险——`throw()` 函数体可抛；条件 `noexcept` 被无条件 `throw()`；C++14 无条件 `noexcept` 缺失致 `is_nothrow_*` 误判；trait 声称 nothrow 但操作可抛；析构/move/swap/allocator 关键路径规范错；合法用法因规范冲突编译失败/运行 terminate。
  - **P1 / B**：C++98 无法精确表达的条件 `noexcept`、旧编译器近似、宿主/平台边界、C++14 与 C++98 适配的可接受差异；登记限制、影响与风险。
  - **P2**：测试/契约/文档缺口与措辞建议。
- **四类异常规范（§3.1）**：① 无条件 `noexcept` → C++98 `throw()`；② 条件 `noexcept(expr)` → C++98 不写规范并登记 B；③ 可抛 → 不写 `throw()`；④ 动态 `throw(T...)` → 不新增，空 `throw()` 按 ①② 处理。
- **本模块自有面**：`error.hpp` 纯聚合（include `exception.hpp`/`system_error.hpp`/`throw_helpers.hpp`，0 声明、0 规范）；`exception.hpp` 含 `exception_ptr`/`nested_exception` 族与 `CXX14_EXCEPTION_TYPE_CXA` 扩展；`system_error.hpp` 含 `errc`/`error_category`/`error_code`/`error_condition`/`system_error` 及 throw 助手；`detail/error/throw_helpers.hpp` 含 `__throw_*` 族。平台层 `detail/platform/select/exception_ops.hpp` 的 20 处 `throw()` 已由 umbrella-version 1.1.5 审计，本模块只审调用面，不越界。
- **证据轨**：声明级（`grep` 清单 + GCC 6.4 原文逐项）→ 编译/对拍级（C++14 `noexcept(expr)` 与 `is_nothrow_*` 同 TU 双端对拍 159 项、`-std=c++98/c++14` 严格编译、`-fno-exceptions`、override 诊断探针）→ 运行期级（mep 抛出拷贝、`current_exception`/`nested_exception`/`rethrow_if_nested`、4 TEST）→ 门禁级（6 项工具）。
- **C++14 对拍口径**：同一探针/测试以 `-std=c++14` 编译（库头在 C++14 模式下仍保持 C++98 源语法，但 `noexcept(expr)`/`is_nothrow_*`/`std::error_*` 均为真 C++14 语义），逐项比较 `cxx14::` 与宿主 `std::` 的值；差异必解释归属（A/B/P0）。

## 2. 异常规范对照矩阵

### 2.1 `system_error.hpp`（61 处 `throw()`，`noexcept` 关键字 0 处）

| 接口面 | 声明行 | 本库规范 | GCC 6.4 / C++14 | 对拍/证据 | 判定 |
|---|---|---|---|---|---|
| `error_category()` | 248 | `throw()` | `constexpr noexcept`（`<system_error>`） | oracle `cat: dtor/name/...` 族 + trait 项 | A |
| `virtual ~error_category()` | 250 | `throw()` | `virtual ~error_category() noexcept` | `is_nothrow_destructible` 同值 | A |
| `name() const`（纯虚） | 253 | `throw()` | `noexcept`（C++14 `virtual const char* name() const noexcept = 0`） | `cat: name` 一致 | A |
| `message(int) const`（纯虚） | 255-256 | **无规范**（可抛，返回 `std::string`） | 无 `noexcept`（C++14 可抛） | `cat: message`，两库均 `noexcept=false` | A（③ 类） |
| `default_error_condition(int) const` | 259 | `throw()` | `noexcept` | 一致 | A |
| `equivalent(int, const error_condition&) const` / `equivalent(const error_code&, int) const` | 262 / 265 | `throw()` | `noexcept` | 一致 | A |
| `operator<`/`==`/`!=` | 268-270 / 272-274 / 276-278 | `throw()`（裸 `this < &__other`、`this == &__other`） | `noexcept`（GCC 6.4 用 `std::less<const error_category*>` 取序） | `cat: operator</==/!=` 一致；见 B-2 地址序风险 | A（语义 B-2） |
| 拷贝构造/拷贝赋值 | 281-282 | `private` 未定义（`= delete` 的 C++98 近似） | `= delete` | `cat: copy_constructible/move_constructible/copy_assignable/move_assignable` 全 false 一致 | A |
| `system_category()` / `generic_category()` | 610-612 / 614-616 | `throw()` | `noexcept` | `free: system_category()`/`generic_category()` 一致 | A |
| `make_error_code(errc::_enum)` / `make_error_condition(errc::_enum)` | 350 / 425 | `throw()` | `noexcept` | 一致 | A |
| `error_code`：`error_code()`、`error_code(int, const error_category&)`、模板枚举构造 | 294 / 297 / 300-304 | `throw()` | 均 `noexcept`；模板体 `*this = make_error_code(__e)` | `ec: ctor()/ctor(int,cat)/ctor(enum)`、trait 项一致 | A |
| `error_code::assign/clear/value/category/default_error_condition` | 307 / 314 / 325 / 328 / 330-331 | `throw()` | `noexcept` | 逐项一致 | A |
| `error_code::operator=(const error_code&)` 与模板枚举赋值 | 隐式 / 321 | 隐式 `throw()`（C++98 拼写）；模板 `throw()` | `noexcept` | `ec: copy assign/move assign/enum assign` 一致 | A |
| `error_code::message() const` | 333-335 | **无规范**（可抛：`category().message(value())` 分配字符串） | 无 `noexcept` | `ec: message` 两侧 `noexcept=false` | A（③ 类） |
| `error_code` 安全 bool：`_Bool_dummy() const` / `operator _Bool_type() const` | 339 / 340-341 | `throw()` | C++14 `explicit operator bool() const noexcept` | `ec: static_cast<bool>`/`operator!`/trait 一致；safe-bool 表达差异属既有 B（B-4） | A（表达 B） |
| 非成员比较 `==`/`!=`（ec↔ec、ec↔cond、cond↔ec、cond↔cond） | 439/444/451/459/466/470/474/478 | `throw()` | `noexcept` | 逐项一致 | A |
| `operator<<(ostream&, const error_code&)` | 362-364 | **无规范**（流可抛） | 无 `noexcept` | `ec: operator<<` 两侧 `noexcept=false` | A（③ 类） |
| `error_condition`：`error_condition()`、`(int,cat)`、模板枚举构造 | 371 / 374 / 378-381 | `throw()` | 均 `noexcept` | `cond:` 族一致 | A |
| `error_condition::assign/clear/value/category`、拷贝/枚举赋值 | 384 / 398 / 403 / 406 / 隐式、394 | `throw()` | `noexcept` | 一致 | A |
| `error_condition::message() const` | 409-410 | **无规范**（可抛） | 无 `noexcept` | 一致 | A（③ 类） |
| `error_condition` 安全 bool | 413-416 | `throw()` | `explicit operator bool() const noexcept` | 一致（表达 B） | A |
| 非成员比较 `cond < cond`、`==`/`!=` | 430 / 466 等 | `throw()` | `noexcept` | 一致 | A |
| `system_error` 6 个构造（`error_code` 默认/值、`const string&`/`const char*`、`(int,cat)`、`(int,cat,const char*/string)`） | 493 / 496 / 499 / 502 / 506 / 510 | **无规范**（基类 `runtime_error` 构造分配字符串；`what: msg` 拼接；可抛） | 均无 `noexcept`（C++14/GCC 6.4） | `se: ctor*` 7 项全 `noexcept=false` 一致；`se: trait nothrow ctor(ec)` 一致 | A（③ 类） |
| `virtual ~system_error()` | 514 | `throw()` | `virtual ~system_error() noexcept` | `se: dtor`、`is_nothrow_destructible` 一致 | A |
| `code() const` | 516-517 | `throw()` | `const error_code& code() const noexcept` | `se: code()` 一致 | A |
| `what()` | 继承 `::std::runtime_error`（未重写） | 宿主 `noexcept`（`using ::std::runtime_error`） | `what() const noexcept` | `se: what()` 一致 | A |
| `error_code`/`error_condition` 隐式特殊成员 | 未声明（成员 `int` + 指针） | C++14 模式下隐式 move/copy/assign 均 `noexcept(true)` | C++14 同（`= default`，成员不抛） | oracle `ec/cond` 的 8 项 trait（default/copy/move ctor/assign/dtor、`ctor(int,cat)`、`ctor(enum)`）全同值 | A |
| `system_error` 拷贝/移动特殊成员 | 未声明（用户声明构造+虚析构） | 隐式拷贝构造/赋值（可抛，拷贝 `runtime_error` 串）；无 move（虚析构抑制） | C++14 同（`runtime_error` 串拷贝可抛；`is_nothrow_move_*` 经拷贝路径判 false） | oracle `se` 4 项 trait 全同值；`se: std::swap` 两侧同 | A |
| `__throw_system_error(int)` | 635-647 | `CXX14_NORETURN`，**无 `throw()`**；EH 时 `throw system_error(...)`，否则 `CXX14_BUILTIN_ABORT()` | GCC 6.4 `__throw_system_error(int)` `__attribute__((__noreturn__))` 无 `noexcept`；C++14 可抛 | 语义对照；no-EH 探针编译通过 | A（③ 类） |
| throw 助手 `using` 导出 | 652-655 | `using detail::error::__throw_runtime_error` 等 4 个 | GCC 6.4 `bits/functexcept.h` 同名助手无 `noexcept` | 声明对照 | A |

> 说明：`errc` 为 C++98 结构体模拟（非 `enum class`），`is_error_condition_enum<errc>`/`<errc::_enum>` 双特化与 `is_error_code_enum<errc>` false 为既有 1.1.4 契约 row 17 / B 登记；`static_cast<bool>(...)` 在 C++14 模式经 `operator _Bool_type()` 可用（`oracle ec/cond: static_cast<bool>` 均一致），但 safe-bool 与 `explicit operator bool` 的表达差异仍在（B-4，非本版新增）。

### 2.2 `exception.hpp`（50 处 `throw()`，`noexcept` 关键字 0 处；含 `make_exception_ptr`/`nested_exception` 族）

| 接口面 | 声明行 | 本库规范 | GCC 6.4 / C++14 | 对拍/证据 | 判定 |
|---|---|---|---|---|---|
| `current_exception()` | 136 | `throw()` | C++14 `noexcept`；GCC 6.4 `_GLIBCXX_USE_NOEXCEPT` | oracle `free: current_exception` 一致 | A |
| `rethrow_exception(exception_ptr)` | 139 | `CXX14_NORETURN`，**无 `throw()`** | C++14 `[[noreturn]]` 无 `noexcept`；GCC 6.4 `__attribute__((__noreturn__))` 无 `noexcept` | `free: rethrow_exception` 两侧 `noexcept=false` | A（③ 类） |
| `make_exception_ptr(_Ex)` | 406-420 | `throw()`；体 `try { throw __ex; } catch (...) { return current_exception(); }` | C++14 `noexcept`；GCC 6.4 `noexcept` | `free: make_exception_ptr(int)/(runtime_error)` 一致；mep 运行期探针（拷贝抛 → `caught-runtime_error copies=2 what=copy-boom`，不 terminate，双编译器一致）；R22 旧 GCC 4.4.7 边界仍为既有 B（契约 row 13，交叉引用） | A（运行期 B 见 §6） |
| `exception_ptr()` / 拷贝构造 / tag 构造 / `__safe_bool` 构造 | 167 / 169 / 171 / 176 | `throw()` | 均 `noexcept`；GCC 6.4 成员均 `_GLIBCXX_USE_NOEXCEPT` | `ep: ctor()/ctor(nullptr)/copy ctor/move ctor` 一致 | A |
| `exception_ptr` 拷贝赋值 / tag 赋值 | 179 / 182 | `throw()` | `noexcept` | `ep: copy assign/move assign` 一致 | A |
| `exception_ptr` 析构 / 成员 `swap` / `operator!` / `operator __safe_bool` | 184 / 187 / 189 / 190 | `throw()` | 均 `noexcept` | `ep: dtor/member swap/operator!/static_cast<bool>` 一致 | A |
| `exception_ptr` `operator==`/`!=`（ep↔ep） | 192-194 / 200-206 | `throw()` | `noexcept` | `ep: operator==/!=` 一致 | A |
| `CXX14_EXCEPTION_TYPE_CXA() const` | 196-197 | `throw()` + `CXX14_PURE` | GCC 6.4 `__cxa_exception_type() const noexcept`（扩展；C++14 无标准对应） | `ep: dynamic type query` 一致；命名差异/扩展性属既有 B（契约 row 10） | A（扩展 B） |
| 自由 `swap(exception_ptr&, exception_ptr&)`（`cxx14::__exception_ptr`） | 238-240 | **无 `throw()`**（体 `__lhs.swap(__rhs)`） | GCC 6.4 自由 `swap` 无 `noexcept`（`bits/exception_ptr.h` 162-163）；C++14 非成员 swap 无规范 | `ep: free swap (ADL)` 两侧 `noexcept=false` | A |
| `std::swap(exception_ptr&, exception_ptr&)`（经 `std::` 限定，非契约面） | — | 泛型模板（无专属重载）→ `noexcept=true` | libstdc++13 解析到 `__exception_ptr::swap`（非 noexcept）→ `false`；GCC 6.4 同带非 noexcept 自由 swap | oracle 唯一 DIFF：`ep: std::swap ours=1 std=0`（159 项 1 DIFF） | **B-3**（跨模块既有，见 §5） |
| `void*` 比较族 `==`/`!=`（ep↔void*、void*↔ep） | 222-236 | `throw()` + `CXX14_PURE` | 非标准扩展（GCC 6.4 无对应；`p==nullptr` 经 `exception_ptr(nullptr_t)` 转换） | `ep: operator==(ep,nullptr)`/`!=` 等 oracle 项一致；`p==0` 等既有 P1-2/B（契约 row 7 注，交叉引用） | A（扩展 B） |
| 内联定义 | 250-394 | 全部委托 `_M_ops` 的 `throw()` 原语；`rethrow_exception` 实现末尾 `CXX14_BUILTIN_ABORT()` | GCC 6.4 对应定义同 | 运行期 4 TEST 覆盖（拷贝/移动/交换/比较/类型查询/current/rethrow/make） | A |
| `nested_exception()` / 拷贝构造 / 拷贝赋值 | 430 / 432-433 / 435-436 | `throw()` | C++14 均 `noexcept`；GCC 6.4 `noexcept : _M_ptr(current_exception())`、拷贝/赋值 `noexcept = default` | `ne: ctor()/copy ctor/move ctor/copy assign/move assign` 一致 | A |
| `virtual ~nested_exception()` | 438 | `throw()` | C++14 `noexcept`；GCC 6.4 `virtual ~nested_exception() noexcept` | `ne: dtor`、`is_nothrow_destructible` 一致 | A |
| `rethrow_nested() const` | 440-446 | `CXX14_NORETURN`，**无 `throw()`** | 无 `noexcept`（可抛） | `ne: rethrow_nested()` 一致 | A（③ 类） |
| `nested_ptr() const` | 448-450 | `throw()` | `noexcept` | `ne: nested_ptr()` 一致 | A |
| `_Nested_exception<_Ex>` 构造（`const _Ex&`） | 456-458 | **无规范**（拷贝 `_Ex` 可抛） | GCC 6.4 两个显式构造（`const&`/`&&`）无 `noexcept` | `throw_with_nested(const runtime_error&)` 一致 | A（③ 类；rvalue/拷贝边界既有 B 见 §6） |
| `_Nested_exception<_Ex>` 显式析构 `~_Nested_exception() throw()` | 468 | `throw()`（C++98 适配，注释 460-467） | 标准无显式析构；C++11 隐式析构 `noexcept(true)`（`_Nested_exception` 无成员、基类析构 noexcept）；GCC 6.4 无显式析构 | 可抛析构 `_Ex` 时：std 编译失败（`nested_dtor_test.cpp` 双编译器 rc=1），本库接受并运行 terminate（`nested_dtor_ours.cpp` rc=134） | **B-1（新增）** |
| `throw_with_nested(const _Tp&)` | 490-503 | `CXX14_NORETURN`，**无 `throw()`**；分派 `!is_class || is_base_of<nested_exception,_Tp>` 决定原样 `throw __t` 或 `_Nested_exception` | 无 `noexcept`；C++14 有 CopyConstructible/final/base_of 静态检查（GCC 6.4 `nested_exception.h` 95-150） | `ne: throw_with_nested(const runtime_error&)/(int)` 一致；override/嵌套运行期见 TEST 3/4 | A（③ 类；适配边界见 §6） |
| `rethrow_if_nested(const _Ex&)` | 543-550 | **无规范**；`_Ex` 非多态/非类经 `void*` 空实现（无效果） | 无 `noexcept`；C++14 SFINAE 条件 `is_polymorphic && (!is_base_of || is_convertible)` | `ne: rethrow_if_nested(const runtime_error&)/(int)` 一致；运行期 TEST 3/4 | A（③ 类） |
| 无 EH ABI 分支（`#else`） | 552-568 | 仅 `#error` 于 `future.hpp`/无声明；本头不声明 `exception_ptr`/`nested_exception` | GCC 6.4 受 `__EXCEPTIONS`/`_GLIBCXX_EXCEPTION` 控制同样不声明 | 无 EH 探针（`-fno-exceptions`）只测 `error.hpp` 与 throw 助手；EH ABI 归一化由 umbrella-version 审 | A（D/C 边界，B-6） |

### 2.3 `detail/error/throw_helpers.hpp` 与 `error.hpp`

- `throw_helpers.hpp` 36-90：`CXX14_DETAIL_ERROR_THROW(OBJ)` 在 `CXX14_COMPILER_HAS_EXCEPTIONS` 时 `throw OBJ`，否则 `CXX14_BUILTIN_ABORT()`（宏末尾 `#undef`，不泄漏）；7 个 `CXX14_NORETURN inline void __throw_{length_error,out_of_range,logic_error,invalid_argument,overflow_error,runtime_error,bad_alloc}` + `__throw_out_of_range_fmt(const char*, ...)`（`vsnprintf` 256 字节缓冲 + `std::out_of_range(__buf)`），**全部无 `throw()`**（可抛，③ 类）→ 与 GCC 6.4 `bits/functexcept.h` `__throw_*`（`__attribute__((__noreturn__))`、无 `noexcept`）一致；`__throw_system_error` 同型（`system_error.hpp:635-647`）。
- 负向面（既有 16 例）覆盖 `__throw_out_of_range_fmt` 等矩阵；oracle 对 `free: rethrow_exception` 证明可抛面未被错误标注。
- `error.hpp` 40 行：仅 include（`exception.hpp:35`、`system_error.hpp:36`、`throw_helpers.hpp:38`）+ guard，0 声明、0 规范，聚合导出全部 `cxx14::` 面（oracle 直接 include `error.hpp`/`exception.hpp`/`system_error.hpp` 三头同源）。
- 预处理面：`exception.hpp:117` `#if CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH`（`#else` 552）、`system_error.hpp:241/533/538/541/641/643/646`（`errc::_enum` 双特化、`CXX14_COMPILER_HAS_STRERROR_S`、`CXX14_COMPILER_HAS_EXCEPTIONS`）、`throw_helpers.hpp` 宏定义/`#undef`；error 模块**无** `noexcept`/`constexpr` 关键字宏窗口（`#define noexcept`/`#define constexpr` 仅见于 chrono/ratio/thread，归 umbrella-version）；MSVC 诊断 `push`/`ignore` 仅 `exception.hpp:59-63`（4702/4244/4121/4290）与 `pop:572` 成对；`system_error.hpp` 无 4290 窗口（C++98 下 MSVC C4290 属平台层/编译环境边界，本机不可验证）。

## 3. 对拍与探针证据

### 3.1 C++14 `noexcept` / trait oracle（159 项）

`noexcept_oracle_probe.cpp`（同一 TU 同时 include `cxx14::` 与 `std::` 对应面，`CK(name, ours, std)` 计数比较）：

| 类 | 项数 | 内容 |
|---|---|---|
| `ec` | 33 | `error_code` 构造 3、拷贝/移动/枚举赋值、`assign/clear/value/category/default_error_condition/message`、`static_cast<bool>`、`operator!`、`std::swap`、`<`、8 项比较、`operator<<`、8 项 `is_nothrow_*` |
| `cond` | 27 | 同上（无 `operator<<`/混合比较/模板赋值全项） |
| `cat` | 18 | 析构、`name/message/default_error_condition/equivalent×2/operator<,==,!=`、`is_polymorphic/abstract/has_virtual_destructor/is_nothrow_destructible/copy/move constructible/assignable`、`is_nothrow_constructible<error_category>` |
| `free` | 13 | `system_category()/generic_category()`、`make_error_code/condition(errc)`、`system_category().name()/message(0)/default_error_condition(0)/equivalent(ec,0)`、`generic_category().equivalent(0,cond)`、`current_exception`、`rethrow_exception`、`make_exception_ptr(int/runtime_error)` |
| `se` | 23 | 7 构造、拷贝/移动构造/赋值、析构、`code()/what()/std::swap`、`is_base_of<exception>`、8 项 trait |
| `ep` | 24 | 构造 2、拷贝/移动/赋值、析构、成员/自由/`std::swap`、`operator!`、`static_cast<bool>`、`==/!=`、动态类型查询、5 项 trait |
| `ne` | 21 | 构造、拷贝/移动构造/赋值、析构、`nested_ptr/rethrow_nested/std::swap`、`throw_with_nested`×2、`rethrow_if_nested`×2、`is_polymorphic/has_virtual_destructor`、5 项 trait |

- 结果（`noexcept_oracle_probe_g++.log`、`..._clang++.log`）：两编译器均 `SUMMARY checks=159 fails=1`；唯一 DIFF：`ep: std::swap ours=1 std=0`（见 B-3）。
- 对拍设计注意：`std::exception_ptr(0)` 在 libstdc++ 13 上与 `(nullptr_t)`/私有 `void*` 构造二义（探针未比较该点）；本库 `exception_ptr(0)` 与 `nullptr` 均可编译，既有契约 `p(0)` 边界见 §6。

### 3.2 编译期 override 强制（C++98）

| 探针 | 期望 | g++ 13.3.0 | clang++ 18.1.3 |
|---|---|---|---|
| `spec_override_ok.cpp`（派生 `name()` 带 `throw()`、`default_error_condition` 带 `throw()`） | 通过 | rc=0 | rc=0 |
| `spec_override_looser_name.cpp`（派生 `name()` 无 `throw()`） | 拒绝 | rc=1：`looser exception specification on overriding virtual function` | rc=1：`exception specification of overriding function is more lax than base version` |
| `spec_override_looser_dec.cpp`（派生 `default_error_condition(int)` 无 `throw()`） | 拒绝 | rc=1：同诊断 | rc=1：同诊断 |

日志：`spec_override_probe.log`。证明 `error_category` 虚函数的 `throw()` 写入类型系统，派生实现不得放宽（与 GCC 6.4 语义一致）。

### 3.3 嵌套异常析构对比（B-1 证据）

- `nested_dtor_test.cpp`（std C++14 `struct D : E, std::nested_exception {}`，`~E() noexcept(false)`）：g++/clang++ 均 rc=1（`looser exception specification on overriding virtual function ‘virtual D::~D() noexcept (false)’` / `more lax than base version`）。
- `nested_dtor_ours.cpp`（本库 C++14 `cxx14::throw_with_nested(E())`，`~E() noexcept(false)`）：**编译成功**，运行 rc=134：`terminate called after throwing an instance of 'cxx14::_Nested_exception<E>'`（`_Nested_exception` 显式 `throw()` 析构内调用 `E::~E()` 抛异常）。
- `nested_dtor_ours_cxx98.cpp`（本库 C++98，`E` 普通析构）：g++/clang++ 编译 rc=0（C++98 合法 TU；运行到 `throw_with_nested` 时析构若抛同样 terminate）。
- 日志：`nested_dtor_compare.log`、`nested_dtor_ours_cxx98.log`。

### 3.4 运行期语义与其他探针

- `mep_probe.cpp`（ours/std 双端，拷贝第 2 次抛 `runtime_error("copy-boom")`）：两编译器两端均 `RESULT caught-runtime_error copies=2 what=copy-boom`（`make_exception_ptr` 的 `throw __ex; catch(...)` 捕获拷贝异常并包装，不 terminate；现代 GCC 13 与 std 一致）。
- `noeh_error_tu.cpp`：`-std=c++98 -fno-exceptions -I include` 下 include `<cxx14/error/error.hpp>` 并调用 `cxx14::__throw_runtime_error("x")` → g++/clang++ rc=0（无 EH 时助手转 `abort` 路径可编译；仅编译级证据）。
- 新增 C++14 测试 4 TEST 全 PASS（见 §4）。

## 4. 新增测试（P2-1，已完成）

`tests/cxx14/error/error_exception_spec_cxx14_test.cpp`（885 行；仅 include 公开聚合头 `<cxx14/error/error.hpp>` + `<gtest/gtest.h>` + 标准头；无 `#if`/编译器宏/detail 头；GLOB 自动注册，无需改 `CMakeLists.txt`）：

| TEST | 行 | 覆盖 |
|---|---|---|
| `NothrowSurfaceMatchesStd` | 142 | `noexcept` 对拍：`error_code`/`error_condition` 全 `throw()` 面（默认/值/枚举构造、assign/clear/value/category/default_error_condition、`static_cast<bool>`、`operator!`、比较、`std::swap`）、`error_category`（虚析构/name/message 可抛/default_error_condition/equivalent/比较）、工厂 `system/generic_category`/`make_error_code/condition(errc)`、`system_error`（`code()`、继承 `what()`、析构、`std::swap`）、`exception_ptr`（ctor/copy/tag/赋值/析构/成员 swap/`operator!`/类型查询/`==`/`!=`/`void*` 比较族）、`current_exception`/`rethrow_exception`/`make_exception_ptr`、`nested_exception` 全族与 `throw_with_nested`/`rethrow_if_nested`；另含 `__throw_*` 族不可误标 `throw()` 的编译期校验 |
| `MayThrowSurfaceMatchesStd` | 356 | 可抛面两侧 `noexcept=false` 一致：`error_category::message(int)`、`error_code/error_condition::message()`、`operator<<`、`system_error` 5 个标准构造（默认构造为 C++98 兼容扩展，只校验本库侧 `noexcept=false`，不与宿主 std 对拍）、`rethrow_exception`、`rethrow_nested`、`throw_with_nested`、`rethrow_if_nested`、`__throw_system_error`（C++14 模式） |
| `TraitParityWithHostStd` | 417 | 双侧 `is_nothrow_*`/`is_nothrow_constructible`/`is_polymorphic`/`is_abstract`/`has_virtual_destructor`/copy-move constructible/assignable/destructible 同值（`error_code`/`error_condition`/`error_category`/`system_error`/`exception_ptr`/`nested_exception`），并显式断言 `exception_ptr` 拷贝/移动/赋值路径均 `nothrow` 但**无显式 move 重载**（B-4 交叉引用） |
| `RuntimeSemanticsUnderDeclaredSpecs` | 581 | 运行期：`error_code/condition` 赋值/清空/比较/`message()`/`operator<<`；`error_category::equivalent` 与 `operator<`（`EXPECT_NE(g < s, s < g)`）；`system_error` `code()`/`what()`/`runtime_error` 捕获（`what` 含 `"what: "` 前缀）；`exception_ptr` 拷贝/移动/自赋值/交换（身份相等）、`current_exception` catch 内外、`rethrow_exception`、`make_exception_ptr`（普通/可抛拷贝异常）、`nested_exception` catch 内捕获/`nested_ptr`/`rethrow_nested`、`throw_with_nested`/`rethrow_if_nested`（内层 `runtime_error`/`logic_error`/`int`） |

- 严格编译与运行（双编译器）：`-std=c++14 -Wall -Wextra -Werror -pedantic` rc=0；`[  PASSED  ] 4 tests.`（`error_exception_spec_cxx14_test_g++.log` / `..._clang++.log`）。
- 未包含项（按既有 B 不越界）：`std::swap(ep)`（B-3）、safe-bool 表达差异、`errc` struct、`p(0)`/`void*` 边界、R22 旧编译器边界（注释标明）。

## 5. P0 判定

**本模块 P0 = 0。** 逐类核对：

1. **`throw()` 内可抛**：`system_error.hpp` 61 处与 `exception.hpp` 50 处 `throw()` 均只初始化 `int`/指针、调用其它 `throw()` 原语/虚函数（仅 `name()`/`default_error_condition`/`equivalent`，均为契约 A 且进入 `throw()` 链）、读 `type_info*`、`std::exception_ptr` 空值/拷贝/引用计数（宿主 `noexcept` 面）或 `std::swap` 成员；无分配/字符串/用户回调。`throw_helpers` 与 `__throw_system_error` 可抛面均**未**标 `throw()`。
2. **C++14 无条件 noexcept 缺失**：oracle 159 项仅 `std::swap(ep)` 差异（跨模块既有 B，非本模块 `throw()` 声明错误；纯 ADL `swap` 与成员 `swap` 均一致）；`is_nothrow_*` 全同值。
3. **条件 noexcept 误标 `throw()`**：本模块无条件 `noexcept` 接口；`system_error` 构造、`message()`、`operator<<`、`rethrow*`、`throw_with_nested`、`rethrow_if_nested`、`_Nested_exception` 构造均未标 `throw()`；`std::swap`（泛型）条件性来自语言规则而非本库标注。
4. **析构/move/swap 关键路径**：`error_code`/`error_condition` 隐式 move/copy 不抛（oracle trait 同值）；`system_error` 拷贝可抛与 std 同；`exception_ptr` 全操作 `throw()`（含成员 swap）；`nested_exception` 析构 `throw()`；`_Nested_exception` 显式 `throw()` 过宽接受记为 B-1（std 侧合法用法要求 `_Ex` 析构不抛，不存在 std 合法用法在本库 terminate 的路径）。
5. **合法用法编译失败/terminate**：oracle 与 override 探针未发现；`-fno-exceptions` 下 error 公开头可编译；`throw_with_nested` 对非类/派生嵌套/普通类均按 std 语义（运行期 TEST 覆盖）；可抛析构 `_Ex` 在 std 下本就 ill-formed（B-1，非合法用法）。
6. **运行期语义**：4 TEST 覆盖 `error_code/condition`、`error_category`、`system_error`、`exception_ptr`、`nested_exception` 全族及 `make_exception_ptr` 抛出拷贝路径，无 terminate/意外传播。

## 6. P1 / B 登记（本版不修）

| 编号 | 事项 | 证据 | 影响 / 边界 | 处置 |
|---|---|---|---|---|
| **B-1（新增）** | `_Nested_exception<_Ex>` 显式 `~_Nested_exception() throw()`（`exception.hpp:468`，C++98 适配、注释 460-467）对可抛析构 `_Ex` 的**过宽接受** | std C++14：`throw_with_nested(E)`（`~E() noexcept(false)`）与 `struct D : E, std::nested_exception` 双编译器硬错误（`nested_dtor_test.cpp` rc=1）；本库 C++14/C++98 编译通过（`nested_dtor_ours*.cpp`），运行到析构抛 → terminate（rc=134） | C++98 无 `noexcept`/隐式析构条件规范，无法精确表达"`_Ex` 析构可抛 ⇒ `_Nested_exception` 析构可抛"；显式 `throw()` 是使 `_Nested_exception` 可析构/满足 `nested_exception` 虚析构 `throw()` 覆盖的 C++98 适配。std 侧合法用法（`_Ex` 析构不抛）本库同样不抛；**使用约束：`_Nested_exception`/`throw_with_nested` 的 `_Ex` 析构须不抛**（与 std 隐式要求一致） | 登记 B，不修；P2-3 契约/注释建议 |
| **B-2（新增）** | `error_category::operator<`（`system_error.hpp:268-270`）以裸 `this < &__other` 实现；GCC 6.4 用 `std::less<const error_category*>` | 源码对照；本机 aarch64 g++/clang++ 上 `g<s` 与 `s<g` 恰一真（oracle `cat: operator<` 只比 noexcept；TEST `EXPECT_NE(g < s, s < g)` PASS） | 无关联对象指针关系比较在 C++ 标准为 unspecified（非 UB）；`std::less` 保证严格全序；分段/标签指针或特殊宿主上本库对多 category 排序可能与 `std::less` 宿主不同；单进程静态 category 的相等/等价/哈希不受影响 | 登记 B（低风险），不修；P2-4 契约注明"地址序、不可移植全序" |
| **B-3（交叉引用）** | `std::swap(exception_ptr&, exception_ptr&)` 行为差异：本库 `noexcept=true`（泛型 `std::swap`，无专属重载），libstdc++13 `false`（解析到非 noexcept 自由 swap） | oracle `ep: std::swap ours=1 std=0`（唯一 DIFF）；纯 ADL `swap` 两侧 false 一致；成员 swap 两侧 true 一致；`is_nothrow_move_constructible/assignable<exception_ptr>` 两侧 true | 已在 1.1.4 契约 row 8 注与 1.1.5 umbrella-version 报告登记（跨模块既有 B）；本库 `exception_ptr` 为 C++98 复制语义，无 `noexcept` 专属 `std::swap` 声明空间；`std::swap` 非公开契约面 | 不重复登记；P2-2 契约 row 8 异常保证栏澄清 |
| **B-4（交叉引用，1.1.4 既有）** | ① safe-bool `operator _Bool_type` 与 `explicit operator bool` 表达差异（`static_cast<bool>`/上下文转换语义等价）；② `errc` 结构体模拟 + `is_error_condition_enum<errc>`/`<errc::_enum>` 双特化、`is_error_code_enum<errc>` false；③ `exception_ptr` 扩展 `void*` 比较族与 `p(0)`/`==nullptr` 边界；④ `CXX14_EXCEPTION_TYPE_CXA` 为 GCC 扩展重命名（C++14 无标准名）；⑤ `exception_ptr` 无显式 C++14 move 重载/`operator=(exception_ptr&&)`（由拷贝/tag 路径满足，trait 实测等价） | oracle 相关项无 DIFF（`ep: static_cast<bool>/operator!/==/!=/dynamic type query`、`ne: move ctor/move assign`、`ec/cond: static_cast<bool>`）；契约 row 6/7/10/17 与 1.1.4 报告 | 均已在 1.1.4 登记；本版只确认异常规范面无新增 P0 | 不重复登记；oracle 复核一致 |
| **B-5（MSVC/宿主边界，本机不可验证）** | `__errno_message` 的 `CXX14_COMPILER_HAS_STRERROR_S` + `::strerror_s` 分支（`system_error.hpp:530-541`）；`system_category()` errno↔Win32 映射、`generic_category()` 文本表（GCC 6.4 文本表与宿主 strerror 差异属既有 1.1.4 B）；`msvc.hpp`/`CXX14_EP_BACKEND_ID` 平台层归 umbrella-version | 源码静态核对；本机仅 Linux aarch64 g++/clang++ | 仅 MSVC 路径（`_MSC_VER`）与 Windows 语义；Linux 侧 `strerror_r`/`strerror` 文本随宿主 libc；不影响异常规范声明面 | 登记 B（未本机验证），不修 |
| **B-6（D/C 边界）** | 无 EH ABI 时 `exception.hpp:117` 不声明 `exception_ptr`/`nested_exception`；`-fno-exceptions` 下 `error.hpp` 可编译但 `__throw_*`/`__throw_system_error` 走 `CXX14_BUILTIN_ABORT()` | `noeh_error_tu.cpp` 双编译器 rc=0；`#else` 分支 552-568 | C++14 无 EH 对应面（noexcept 仍存在但异常对象不可用）；属契约 D/C 类（负向 16 例覆盖） | 登记 B/D，不修 |

## 7. P2 建议（测试 / 文档；本版已做 P2-1）

- **P2-1（已完成）** 新增 `tests/cxx14/error/error_exception_spec_cxx14_test.cpp`（4 TEST）补足 C++14 异常规范/trait/运行期对拍；建议 lead 合并后在启用 `CXX14_ENABLE_CXX14_TESTS` 的 CMake 构建跑 `ctest -L cxx14_std14`（或全量 ctest）确认自动注册与 label；本 worktree 用 `functional` 预构建 gtest 静态库手工编译验证（见 §8）。
- **P2-2** 契约 `docs/test-contract/error.md` row 8 异常保证栏现写 `throw()`：建议改为"成员 `swap()` `throw()`；自由 `swap(exception_ptr&, exception_ptr&)` 无规范（可抛，同 GCC 6.4）"；`std::swap(ep,ep)` 条件 noexcept 差异属 B-3，不必写入行 8 的 A 面承诺。
- **P2-3** 契约 row 14/15（或 `exception.hpp:454-472` 注释）：注明 `_Nested_exception<_Ex>`/`throw_with_nested` 要求 `_Ex` 析构不抛；可抛析构时 std C++11+ 直接 ill-formed，本库 C++98 适配会接受并在析构抛时 terminate（B-1）。
- **P2-4** 契约 row 19 `operator<`：建议把"指针序（标准 unspecified，与宿主实现一致）"改为"对象地址序（`this < &__other`）；非可移植严格全序；GCC 6.4 用 `std::less`"（B-2）。若未来要求与 `std::less` 逐字一致，需引入 `<functional>` 或自写 `<`——本版不改（无本机可观察差异）。
- **P2-5** `tests/unit/error` 无 `noexcept`/trait 断言（仅 helper override 的 `throw()` 声明）；C++14 模式测试已覆盖规范面，unit 侧不重复添加（避免 C++98 gtest 无法表达 `noexcept` 的伪断言）。

## 8. 验证记录（环境：Ubuntu 24.04.5 LTS aarch64；g++ 13.3.0；clang++ 18.1.3）

工作区：`/home/honor/桌面/tmp/cxx14-115-worktrees/error`，分支 `ver115/error`，基线 `84acc17ae`。探针目录 `P=/home/honor/桌面/tmp/cxx14-115-probes/error`。

```sh
# 1) 新增 C++14 测试：严格编译 + 运行（g++ 与 clang++ 各一次；gtest 库复用 functional 预构建）
g++ -std=c++14 -Wall -Wextra -Werror -pedantic -I include \
  -isystem third_party/googletest/include -isystem third_party/googletest \
  tests/cxx14/error/error_exception_spec_cxx14_test.cpp \
  /home/honor/桌面/tmp/cxx14-115-builds/functional/tests/libcxx14_gtest.a \
  /home/honor/桌面/tmp/cxx14-115-builds/functional/tests/libcxx14_gtest_main.a \
  -pthread -o $P/error_exception_spec_cxx14_test_g++
$P/error_exception_spec_cxx14_test_g++ > $P/error_exception_spec_cxx14_test_g++.log 2>&1   # [  PASSED  ] 4 tests.
# clang++ 同命令（--driver-mode 默认 clang++；输出 ..._clang++.log）→ [  PASSED  ] 4 tests.

# 2) C++14 noexcept/trait oracle（159 项）
g++      -std=c++14 -Wall -Wextra -Werror -pedantic -I include $P/noexcept_oracle_probe.cpp -o $P/noexcept_oracle_probe_g++
clang++  -std=c++14 -Wall -Wextra -Werror -pedantic -I include $P/noexcept_oracle_probe.cpp -o $P/noexcept_oracle_probe_clang++
$P/noexcept_oracle_probe_g++     # SUMMARY checks=159 fails=1；DIFF ep: std::swap ours=1 std=0
$P/noexcept_oracle_probe_clang++ # 同上

# 3) override 强制（C++98）
g++ -std=c++98 -Wall -Wextra -Werror -pedantic -I include $P/spec_override_{ok,looser_name,looser_dec}.cpp
clang++ -std=c++98 -Wall -Wextra -Werror -pedantic -I include $P/spec_override_{ok,looser_name,looser_dec}.cpp
# ok rc=0×2；looser_name/looser_dec rc=1×4（looser exception specification / more lax than base version）

# 4) 嵌套析构对比 + mep 运行期 + no-EH
g++/clang++ -std=c++14 -I include $P/nested_dtor_test.cpp         # rc=1（std 拒绝）
g++/clang++ -std=c++14 -I include $P/nested_dtor_ours.cpp         # rc=134（本库接受，运行 terminate）
g++/clang++ -std=c++98  -I include $P/nested_dtor_ours_cxx98.cpp  # rc=0
g++/clang++ -std=c++14 -I include $P/mep_probe.cpp -o ...; 运行 → RESULT caught-runtime_error copies=2 what=copy-boom
g++/clang++ -std=c++98 -fno-exceptions -Wall -Wextra -Werror -pedantic -I include $P/noeh_error_tu.cpp  # rc=0

# 5) 门禁
python3 tools/test_purity.py --repo . --module error --gate      # 8 项，FAIL 0；gtest TU 13、负向 16、合计 29 .cpp
python3 tools/check_contract_refs.py --repo . --module error      # 5 项，FAIL 0；45 A/B 行、180 标记、15 文件
python3 tools/check_test_includes.py --repo .                     # PASS：1049 include、21 头、0 细粒度
python3 tools/check_license_headers.py --repo .                   # 853 文件，bad=0
python3 tools/run_negative_tests.py --repo . --module error --jobs 2  # 16 项，FAIL 0
```

- **未跑全量 ctest**：本 worktree 未建 CMake build；全量由 lead 合并集成后跑（新测试经 `tests/cxx14/*/*_test.cpp` GLOB 自动注册，C++14 测试由 `CXX14_ENABLE_CXX14_TESTS` 开关控制，归属 `cxx14_std14` label；本版按 worktree 现有流程用预构建 gtest 严格编译 + 运行验证）。
- 文件改动（本版）：新增 `tests/cxx14/error/error_exception_spec_cxx14_test.cpp`（885 行）、新增 `docs/验证/1.1.5/error.md`；**库源码 0 改动**（`include/cxx14/error/**`、`include/cxx14/detail/error/**`、`tests/unit/error/**`、`tests/negative/error/**` 均未动）。

## 9. 跨模块事项与风险

- **umbrella-version（平台层）**：`error` 的 `exception_ptr` 族经 `exception_ops.hpp` 20 处 `throw()` 转发；该层 53 处 `throw()` 已由 umbrella-version 1.1.5 审为 P0=0；本模块 oracle 的 `ep`/`current_exception`/`rethrow_exception`/`nested_ptr` 等一致结果反向验证平台层声明面无可见偏差。`std::swap(exception_ptr)` 差异（B-3）已在 umbrella-version 报告登记，本模块不重复。
- **其他模块共用 `throw_with_nested`/`rethrow_if_nested`/`exception_ptr`**：B-1（`_Ex` 析构须不抛）对全库用户生效；契约 row 14/15 建议见 P2-3。1.1.2 的 `throw_with_nested(const _Tp&)` 窄形参/rvalue move-only 边界（P1-3）与 1.1.4 的 safe-bool/`errc`/`void*` 边界均交叉引用、不重复登记。
- **MSVC/其他标准库路径**（B-5）：本机 clang++ 18 使用 libstdc++ 13 头/库（未安装 libc++ 头），故仅验证了 libstdc++ 下的 `std::swap`/trait 表现与 GCC 6.4 原文；libc++、MSVC STL 的实际 `std::swap`/trait 表现未本机验证（`std::swap(ep)` 差异即 libstdc++ 专属表象，映射为契约 row 8 的 A 面时已排除）；`error_category::operator<` 在非平坦指针架构未验证（B-2）。
- **`__throw_*` 文本/格式**：`__throw_out_of_range_fmt` 256 字节截断、`vsnprintf` 行为属消息文本 B（既有 1.1.4）；异常规范面无影响。
- **契约文档**：`docs/test-contract/error.md` 本版未改（P2 建议交 lead/契约 owner 决定）；`check_contract_refs --module error` 现为 PASS（45 行/180 标记/15 文件）。

> **五机汇总轮补充（2026-12-19）**：macOS AppleClang/libc++ 编译本 C++14 测试时暴露两处 libstdc++ 扩展依赖，已改为只校验本库侧、不与宿主 std 对拍：① `std::exception_ptr` 成员 `swap` 非 C++14 标准 API（libc++ 未提供；cxx14 成员 swap 仍按契约 #8 断言 `noexcept=true`）；② `std::system_error()` 默认构造非 C++14 标准 API（libc++ 未提供；cxx14 默认构造仍断言可抛）。其余 159 项 oracle 对拍与回退断言不变；见 `tests/cxx14/error/error_exception_spec_cxx14_test.cpp` 头部边界说明。五机结果见 `docs/验证/1.1.5-five-machine.md`。

> **五机汇总轮补充 2（2026-12-19，MSVC）**：`ErrorExceptionSpecCxx14.NothrowSurfaceMatchesStd` 中 `std::system_error::what()` 的 noexcept 随宿主 STL（MSVC STL 未标；libstdc++/libc++ 标），而 `cxx14::system_error::what()` 继承宿主 `std::runtime_error` 不覆写；已删除该条 `CXX14_ERROR_SPEC_NOTHROW` 对拍（`code()` 与析构仍保留；构造可抛见 MayThrow 测试）。`MayThrowSurfaceMatchesStd` 中 `std::swap(exception_ptr)` 与 `std::exception_ptr` 成员 swap 对拍已改为仅断言 cxx14 侧（见上一条补充）。

---

## 铁面测试整改（G4，2026-12-19）

依据 `docs/铁面测试规范.md` 与 Lead 补充要求，对 error 测试面（`tests/unit|regression|negative/cxx14/error/**`、`tests/unit/error/support_error_categories.hpp`）执行去闸门、去平台化、std 对拍迁移与标准强制项恢复。基线 `b81b27b5f`，分支 `ver115/iron-g4`。**含 1 处库头修复**（经 Lead 批准）。

### 1. 库修复（标准强制项）
- `include/cxx14/error/system_error.hpp`：`system_error` 显式覆写 `const char* what() const throw() { return ::std::runtime_error::what(); }`。
  - 依据：C++14 [syserr.syserr.members] 要求 `system_error::what()` 为 `const noexcept`，返回的 NTBS 须包含 `what_arg` 与 `code().message()`；原先继承宿主 `std::runtime_error::what()`，在宿主未将 `runtime_error::what()` 标为 noexcept 时本库不满足无条件 nothrow。
  - 合并注意：基线 b81b27b5f 尚无 `CXX14_NOEXCEPT` 宏（Lead 的 noexcept 迁移在 integration 工作树进行中）；合入后该 `throw()` 应随迁移映射为 `CXX14_NOEXCEPT`。

### 2. 删除闸门/宏
- `tests/unit/error/explicit_safe_bool_test.cpp`：删除 trait_exact include 与 1 处闸门（`is_constructible<_Nested_exception<Payload>, const Payload&>`，L286）。
- `tests/unit/error/special_members_test.cpp`：删除 trait_exact include 与 7 处闸门（L183/211/300/368-372：`error_category` 拷贝赋值、`exception_ptr`/`nested_exception` 默认构造、`TraitMatrix` 5 项默认构造）。
- `tests/cxx14/error/error_exception_spec_cxx14_test.cpp`：保留本地断言宏 `CXX14_ERROR_SPEC_NOTHROW/MAY_THROW/TRAIT`（无分档/无跳过，两方向严格断言不变；Lead 补充允许保留）；删平台/五机降级注释。
- 本模块测试目录无 `#if/#ifdef/#elif`（除 include guard）、无 `CXX14_TEST_*`/`CXX14_TT_*`/`CXX14_EXPECT_TRAIT_*`/`CXX14_STD14_*`；`support_error_categories.hpp` guard 更名 `CXX14_TESTS_UNIT_ERROR_SUPPORT_ERROR_CATEGORIES_HPP`。

### 3. C++98 侧 std 断言清理与弱化恢复
- `error_std_exception_hierarchy_test.cpp`：17 个 `std::*` 别名改 `host_*` 别名（`std` 仅作类型/输入），断言行不含 `std::`；弱析取 `integer.before(character) || character.before(integer)` 改为严格前后序断言。
- `const_api_test.cpp`：`const std::exception&`→`const cxx14::exception&`；弱析取 `(code==condition)||(condition==code)` 改严格双向相等断言；`std::string` 仅作输入数据。
- `value_category_test.cpp`：`what.find(...) != std::string::npos` → `EXPECT_LT(what.find(...), what.size())`；基类改 `cxx14::exception`。
- `error_smoke_test.cpp`：`std::exception` 别名→`host_exception` 别名；诊断文字去 `std::`。
- `special_members_test.cpp`：`std::string` 比较改 `EXPECT_STREQ`；`std::exception` 基类指针改 `cxx14::exception`；`std::runtime_error` 抛掷改 `cxx14::runtime_error`；`throw_with_nested` 参数改 `cxx14::runtime_error`。
- `error_system_error_test.cpp`：`std::string`→`host_string` 别名，断言直接对 `what()` 文本/前缀/错误码消息做相等断言；诊断文字去 `std::`。

### 4. C++14 侧标准强制项恢复（error_exception_spec_cxx14_test.cpp）
- **`system_error::what()`**：恢复严格标准断言 `EXPECT_TRUE(noexcept(std::declval<const cxx14::system_error&>().what()))`（原为 1.1.5 五机规避而删除的 std 对拍/注释）；因部分 std 实现未把 `std::system_error::what()` 标 noexcept，故采用直接断言库满足 [syserr.syserr.members]，不做跨全部宿主的 std 对拍；运行期已断言 `"context: " + code.message()` 文本。
- **`exception_ptr` swap 家族**：C++14 [propagation] 仅规定 `exception_ptr` 为 NullablePointer 类，不规定成员 `swap` 与 `std::swap` 的 noexcept；`std::swap(exception_ptr&, exception_ptr&)` 的 noexcept 在 libstdc++（false）与 libc++/MSVC（true，且 libc++ 无成员 swap）间漂移。故：成员 `swap`（本库 `throw()`）与 ADL 自由 `swap`（本库非 noexcept，同 GCC 6.4 参考）仅做本库直接断言；并新增 `EXPECT_TRUE(noexcept(std::swap(std::declval<cxx14::exception_ptr&>(), std::declval<cxx14::exception_ptr&>())))` 直接断言本库经标准 `std::swap` 的无抛性（标准未规定项统一直接断言登记）。
- **`system_error()` 默认构造**：C++14 `system_error` 无默认构造（本库为扩展）；保持 `EXPECT_FALSE(noexcept(cxx14::system_error()))` 直接断言，不与 `std::system_error` 对拍。
- 新增 `TEST(ErrorExceptionSpecCxx14, AliasIdentityMatchesHostStd)`：`exception`/`bad_exception`/`type_info`/`nothrow_t`/`new_handler`/`terminate_handler` 为宿主 std 别名，`system_error` 派生自宿主 `exception`/`runtime_error`（C++14 模式严格对拍）。
- `CXX14_ERROR_SPEC_*` 全面保留：无条件 nothrow 项对拍 `noexcept(ours)==noexcept(std)==true`，可抛项为 `false`，trait 等值断言不放松。

### 5. 跨模块/风险
- `tests/unit/error/error_exception_ptr_test.cpp` 中 C 类旧环境边界改用中性说明（库扩展/实现差异），`CXX14_EXCEPTION_TYPE_CXA` 为库扩展宏保留。
- 旧 1.1.5 报告中 `what()` / `std::swap(exception_ptr)` / `system_error()` 的“五机弱化”说明由本节取代；库头修复需与 Lead 的 `CXX14_NOEXCEPT` 迁移合并（`throw()`→`CXX14_NOEXCEPT`）。

### 验证
- 构建目录：`/home/honor/桌面/tmp/cxx14-iron-builds/g4`（CMake+Ninja，Debug，`-DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_INFRA_TESTS=OFF -DCXX14_ENABLE_API_GUARD=OFF`；基线 b81b27b5f）。
- 本模块相关 52 项测试（functional/utility/error × unit/regression/cxx14）全部通过：`100% tests passed, 0 tests failed out of 52`。
- 新增/改动 C++14 TU 在 g++ 13 与 clang++ 18 的 `-std=c++14 -pedantic-errors -Wall -Wextra -Werror` 下语法干净；改动 C++98 TU 在 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror` 下语法通过。
- 严格档残余告警（基线既有，非本轮断言口径）：`unit/functional/noexcept_runtime_test.cpp`（C++11 `long long` 字面量）、`unit/functional/rvalue_call_test.cpp`、`unit/utility/const_volatile_mutable_test.cpp`、`unit/utility/ref_value_test.cpp`（GCC 13 `-Wdangling-reference` 误报）、`unit/utility/conversion_safety_test.cpp`（clang 字面量窄化）、`unit/utility/special_members_test.cpp`（clang 自赋值）等；未改动其断言语义。
- 负向测试文件仅做注释平台词中性化，未改动 `// expect-error` 指令。
