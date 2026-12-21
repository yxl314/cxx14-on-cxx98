# cxx14 1.1.5 `error` 模块审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 主题 | cxx14 1.1.5 / noexcept、`throw()`、异常规范 |
| 模块 | `error`：`include/cxx14/error/**`（`error.hpp` 40、`exception.hpp` 576、`system_error.hpp` 668 行；`CMakeLists.txt`）+ `include/cxx14/detail/error/**`（`abi_eh_include.hpp` 18、`throw_helpers.hpp` 92 行）；测试 `tests/unit/error/**`（11 TU / 101 TEST）、`tests/regression/error/**`（1/1）、`tests/cxx14/error/**`（1 TU / 925 行 / 5 TEST）、`tests/negative/error/**`（16 例） |
| 集成状态 | 分支 `ver115/integration` @ `a947fd5f5`（1.1.5 审计基线 `84acc17ae`） |
| 参考真值 | C++14 标准 [except.spec]、[exception.ptr]、[propagation]、[nested]、[syserr]、[functexcept]、[support.exception]；GCC 6.4（`third_party/gcc-6.4/include/c++/6/` 的 `system_error`、`bits/exception_ptr.h`、`bits/nested_exception.h`、`bits/functexcept.h`、`bits/stdexcept.h`）；本机 oracle `g++ 13.3.0 -std=c++14` 与 `clang++ 18.1.3 -std=c++14` |
| 被测口径 | C++98 严格档 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror`；C++14 对拍档 `-std=c++14 -pedantic-errors -Wall -Wextra -Werror`；error 三头均可编译 |
| 审计维度 | ① `error_category`/`error_code`/`error_condition`/`system_error` 构造/析构/move/copy/swap/赋值/比较/`message`/`operator<<`/安全 bool 的异常规范；② `exception.hpp`：`exception_ptr` 族（含 `CXX14_EXCEPTION_TYPE_CXA`、`void*` 比较）、`current_exception`/`rethrow_exception`/`make_exception_ptr`、`nested_exception`/`throw_with_nested`/`rethrow_if_nested`/`rethrow_nested`；③ `detail/error/throw_helpers.hpp` 与 `__throw_system_error`；④ 条件宏/诊断 pragma/`-fno-exceptions`/无 EH ABI 分支；⑤ B 边界（safe-bool、`errc` 结构体、`void*` 比较族、`_Nested_exception` 析构、`operator<`）；⑥ C++14 `noexcept`/`is_nothrow_*` 对拍、运行期语义、override 强制 |
| 探针 | `/home/honor/桌面/tmp/cxx14-115-probes/error/`：`noexcept_oracle_probe.cpp`（159 项）、`mep_probe.cpp`、`spec_override_{ok,looser_name,looser_dec}.cpp`、`nested_dtor_{test,ours,ours_cxx98}.cpp`、`noeh_error_tu.cpp` |
| 结果 | **P0 = 0**；P1/B = 6（新增 2 + 既有交叉 4）；P2 = 4 项；库侧：`CXX14_DETAIL_NOEXCEPT` 迁移 + `system_error::what()` 显式覆写（标准强制项）；测试：全量集成 ctest 双编译器 **374/374**，本模块标签 **13/13**，负向 **16/16** |

## 0. 结论摘要

- **P0 = 0**：`system_error.hpp` 61 处、`exception.hpp` 46 处代码声明（另有注释 4 处，共 50 个 `CXX14_DETAIL_NOEXCEPT`）均只落在纯 `int`/指针/引用计数/标准库 `noexcept` 原语上；C++14 无条件 `noexcept` 面已对齐；`throw_with_nested`/`rethrow_if_nested`/`rethrow_exception`/`rethrow_nested`/`__throw_*` 等可抛面均未误标；`is_nothrow_*` 与 std 同值。
- **库侧标准强制项**：`system_error::what()` 按 [syserr.syserr.members] 要求 `const char* what() const noexcept`；当前 `system_error` 显式覆写 `what()`（`system_error.hpp:526`，返回 `::std::runtime_error::what()`），不再依赖标准库实现的 `std::runtime_error::what()` 是否标 `noexcept`；C++98 展开 `throw()`、C++11+ 展开 `noexcept`（`CXX14_DETAIL_NOEXCEPT`）。
- **标准未规定项（契约选择）**：`exception_ptr` 的成员 `swap`、ADL 自由 `swap`、`std::swap(exception_ptr&, exception_ptr&)` 的 noexcept 在 [propagation]/[support.exception] 未规定（实现间存在差异）；`std::system_error()` 默认构造不是 C++14 API（本库为 C++98 兼容扩展）。上述项统一在 `tests/cxx14/error/` 直接断言本库契约值，不与 std 对拍；`std::swap` 按标准泛型语义对本库类型为 `noexcept=true`，成员 `swap` 为 `throw()`，ADL 自由 `swap` 同 GCC 6.4 为非 `noexcept`。
- **测试**：`tests/cxx14/error/error_exception_spec_cxx14_test.cpp` 925 行 / 5 TEST / 122 断言（119 `EXPECT_*` + 3 `ASSERT_*`）/ 11 `static_assert`（`NothrowSurfaceMatchesStd`、`MayThrowSurfaceMatchesStd`、`TraitParityWithHostStd`、`RuntimeSemanticsUnderDeclaredSpecs`、`AliasIdentityMatchesHostStd`）；C++98 单测直接断言本库契约（`operator<` 严格弱序、异常层次、`system_error::code()/what()`、`nested` 族行为等）；负向 16 例全 PASS。
- **最终口径**：error 测试侧无平台/编译器相关宏或 `#if`（除 include guard）、无能力分档/条件断言/跳过；std 对拍统一位于 `tests/cxx14/error/`（`-std=c++14`）；C++98 测试只作本库契约直接断言（断言行不含 `std::`，`std::` 仅作输入数据/类型别名）；标准强制项严格对拍或直接严格断言，标准未规定项直接断言并登记 B。

## 1. 审计口径

- **P0**：错误异常规范导致可观察语义错误或 terminate 风险——`throw()` 函数体可抛；条件 `noexcept` 被无条件 `throw()`；C++14 无条件 `noexcept` 缺失致 `is_nothrow_*` 误判；trait 声称 nothrow 但操作可抛；析构/move/swap/allocator 关键路径规范错；合法用法因规范冲突编译失败/运行 terminate。
- **P1 / B**：C++98 无法精确表达的条件 `noexcept`、载体/表达差、标准未规定或实现差异边界、无法本机验证的平台路径；登记限制、影响与风险。
- **P2**：测试/契约/文档缺口与措辞建议。
- **四类异常规范**：① 无条件 `noexcept` → C++98 `throw()`（经 `CXX14_DETAIL_NOEXCEPT`）；② 条件 `noexcept(expr)` → C++98 不写规范并登记 B；③ 可抛 → 不写 `throw()`；④ 动态 `throw(T...)` → 不新增，空 `throw()` 按 ①② 处理。
- **本模块自有面**：`error.hpp` 纯聚合（0 声明、0 规范）；`exception.hpp` 含 `exception_ptr`/`nested_exception` 族与 `CXX14_EXCEPTION_TYPE_CXA` 扩展；`system_error.hpp` 含 `errc`/`error_category`/`error_code`/`error_condition`/`system_error` 及 throw 助手；`detail/error/throw_helpers.hpp` 含 `__throw_*` 族。平台层 `detail/platform/select/exception_ops.hpp` 的 20 处 `throw()` 归 umbrella-version 审计，本模块只审调用面。
- **证据轨**：声明级（`grep` 清单 + GCC 6.4 原文逐项）→ 编译/对拍级（C++14 `noexcept(expr)` 与 `is_nothrow_*` 159 项同 TU 双端对拍、`-std=c++98/c++14` 严格编译、`-fno-exceptions`、override 诊断探针）→ 运行期级（mep 抛出拷贝、`current_exception`/`nested_exception`/`rethrow_if_nested`、5 TEST）→ 门禁级（测试侧无平台/编译器相关文本或分支）。
- **C++14 对拍口径**：同一探针/测试以 `-std=c++14` 编译（库头在 C++14 模式下保持 C++98 源语法，`noexcept(expr)`/`is_nothrow_*`/`std::error_*` 为真 C++14 语义），逐项比较 `cxx14::` 与 `std::`；标准强制项要求同值，标准未规定项只断言本库侧契约（§5、§6）。

## 2. 异常规范对照矩阵

### 2.1 `system_error.hpp`（代码 61 处 `CXX14_DETAIL_NOEXCEPT`，注释 1 处，共 62）

| 接口面 | 声明行 | 本库规范 | GCC 6.4 / C++14 | 对拍/证据 | 判定 |
|---|---|---|---|---|---|
| `error_category()` | 251 | `CXX14_DETAIL_NOEXCEPT` | `constexpr noexcept` | oracle `cat` 族 + trait | A |
| `virtual ~error_category()` | 253 | `CXX14_DETAIL_NOEXCEPT` | `virtual ~error_category() noexcept` | `is_nothrow_destructible` 同值 | A |
| `name() const`（纯虚） | 256 | 同 | `noexcept` | `cat: name` 一致 | A |
| `message(int) const`（纯虚） | 259-260 | **无规范**（返回 `std::string`，可抛） | 无 `noexcept`（C++14 可抛） | `cat: message` 两侧 false | A（③） |
| `default_error_condition(int) const` | 262 | 同 | `noexcept` | 一致 | A |
| `equivalent(int, const error_condition&) const` / `equivalent(const error_code&, int) const` | 265 / 268 | 同 | `noexcept` | 一致 | A |
| `operator<` / `==` / `!=` | 271 / 275 / 279 | 同（裸 `this < &__other`、`this == &__other`） | `noexcept`（GCC 6.4 以 `std::less<const error_category*>` 取序） | `cat: operator</==/!=` 一致；地址序边界见 B-2 | A（语义 B-2） |
| 拷贝构造 / 拷贝赋值 | 284 / 285（private 未定义） | C++98 等价 `= delete` | `= delete` | `cat` 5 项 trait 全 false 一致 | A |
| `system_category()` / `generic_category()` | 289 / 290（定义 620 / 624） | 同 | `noexcept` | 一致 | A |
| `make_error_code(errc::_enum)` / `make_error_condition(errc::_enum)` | 292 / 369 | 同 | `noexcept` | 一致 | A |
| `error_code`：`error_code()`、`error_code(int, const error_category&)`、模板枚举构造 | 297 / 300 / 306 | 同 | 均 `noexcept`；模板体 `*this = make_error_code(__e)` | `ec: ctor*` 一致 | A |
| `error_code::assign/clear/value/category/default_error_condition` | 310 / 317 / 328 / 331 / 334 | 同 | `noexcept` | 逐项一致 | A |
| `error_code::operator=(const error_code&)` 与模板枚举赋值 | 隐式 / 324 | 隐式 `throw()`；模板同 | `noexcept` | `ec: copy assign/move assign/enum assign` 一致 | A |
| `error_code::message() const` | 337（定义 560） | **无规范**（`category().message(value())` 可抛） | 无 `noexcept` | `ec: message` 两侧 false | A（③） |
| `error_code` 安全 bool：`_Bool_dummy() const` / `operator _Bool_type() const` | 342 / 343 | 同 | `explicit operator bool() const noexcept` | `static_cast<bool>`/`operator!`/trait 一致；表达差异 B-4 | A（表达 B） |
| 非成员比较 `==`/`!=`（ec↔ec、ec↔cond、cond↔ec、cond↔cond） | 442/447/454/461/469/473/477/481 | 同 | `noexcept` | 逐项一致 | A |
| `operator<<(ostream&, const error_code&)` | 366 | **无规范**（流可抛） | 无 `noexcept` | 两侧 false | A（③） |
| `error_condition`：`error_condition()`、`(int,cat)`、模板枚举构造 | 374 / 377 / 383 | 同 | 均 `noexcept` | `cond` 族一致 | A |
| `error_condition::assign/clear/value/category`、模板枚举赋值、拷贝赋值 | 387 / 401 / 406 / 409 / 397 / 隐式 | 同 | `noexcept` | 一致 | A |
| `error_condition::message() const` | 412（定义 576） | **无规范**（可抛） | 无 `noexcept` | 两侧 false | A（③） |
| `error_condition` 安全 bool | 417 / 418 | 同 | `explicit operator bool() const noexcept` | 一致（表达 B-4） | A |
| 非成员比较 `cond < cond`、`==`/`!=` | 433 / 其余同 `error_code` 族 | 同 | `noexcept` | 一致 | A |
| `system_error` 6 个构造（`error_code` 默认/值、`const string&`/`const char*`、`(int,cat)`、`(int,cat,const char*/string)`） | 496 / 499 / 502 / 505 / 509 / 513 | **无规范**（基类 `runtime_error` 构造分配字符串；可抛） | 均无 `noexcept` | `se: ctor*` 7 项全 false 一致 | A（③） |
| `virtual ~system_error()` | 517 | 同 | `virtual ~system_error() noexcept` | `se: dtor`、trait 一致 | A |
| `code() const` | 520 | 同 | `const error_code& code() const noexcept` | `se: code()` 一致 | A |
| `what() const` | 526（显式覆写） | 同；体 `return ::std::runtime_error::what();` | C++14 `const char* what() const noexcept` 强制 | 直接断言 `noexcept(what())=true`（§3.2）；运行期文本断言（§4） | **标准强制项（已显式覆写）** |
| `error_code`/`error_condition` 隐式特殊成员 | 未声明 | C++14 模式隐式 copy/move/assign 全 `noexcept(true)` | C++14 同（成员 `int`+指针） | oracle 8 项 trait 全同值 | A |
| `system_error` 拷贝/移动特殊成员 | 未声明 | 隐式拷贝构造/赋值（可抛，拷贝 `runtime_error` 文本）；无 move（用户声明析构抑制） | C++14 同（`is_nothrow_move_*` 经拷贝路径为 false） | oracle `se` 4 项 trait 同值 | A |
| `__throw_system_error(int)` | 644-651 | `CXX14_NORETURN`，**无规范**；EH 时 `throw system_error(...)`，否则 abort | GCC 6.4 `__throw_system_error(int)` `noreturn` 无 `noexcept`；C++14 可抛 | 语义对照；no-EH 探针编译通过 | A（③） |
| throw 助手 `using` 导出 | 660-663 | 4 个 `__throw_*` | GCC 6.4 `bits/functexcept.h` 无 `noexcept` | 声明对照 | A |

**标准未规定/扩展项**：① `system_error()` 默认构造（`__ec = error_code()`）是 C++98 兼容扩展；C++14 `std::system_error` 无默认构造（libc++ 不提供）→ 仅在 cxx14 测试直接断言 `noexcept(cxx14::system_error()) == false`，不与 std 对拍；② `errc` 为 C++98 结构体模拟（`is_error_condition_enum<errc>`/`<errc::_enum>` 双特化、`is_error_code_enum<errc>` false，契约 row 17 / 1.1.4 既有 B）；③ safe-bool 与 `explicit operator bool` 表达差（B-4）。

### 2.2 `exception.hpp`（代码 46 处 `CXX14_DETAIL_NOEXCEPT`，注释 4 处，共 50）

| 接口面 | 声明行 | 本库规范 | GCC 6.4 / C++14 | 对拍/证据 | 判定 |
|---|---|---|---|---|---|
| `current_exception()` | 139 | 同 | C++14 `noexcept`；GCC 6.4 `_GLIBCXX_USE_NOEXCEPT` | `free: current_exception` 一致 | A |
| `rethrow_exception(exception_ptr)` | 142 | `CXX14_NORETURN`，**无规范** | C++14 `[[noreturn]]` 无 `noexcept`；GCC 6.4 `noreturn` 无 `noexcept` | `free: rethrow_exception` 两侧 false | A（③） |
| `make_exception_ptr(_Ex)` | 411 | 同；体 `try { throw __ex; } catch (...) { return current_exception(); }` | C++14 `noexcept`；GCC 6.4 `noexcept` | `free: make_exception_ptr(int)/(runtime_error)` 一致；mep 运行期探针（拷贝抛 → 不 terminate）；R22 历史编译器边界契约 row 13 既有 B | A |
| `exception_ptr()` / 拷贝构造 / tag 构造 / `__safe_bool` 构造 | 170 / 172 / 174 / 176 | 同 | 均 `noexcept` | `ep: ctor()/copy ctor/move ctor` 一致 | A |
| `exception_ptr` 拷贝赋值 / tag 赋值 | 179 / 185 | 同 | `noexcept` | `ep: copy/move assign` 一致 | A |
| `exception_ptr` 析构 / 成员 `swap` / `operator!` / `operator __safe_bool` | 187 / 190 / 192 / 193 | 同 | 均 `noexcept` | `ep: dtor/member swap/operator!/static_cast<bool>` 一致 | A |
| `exception_ptr` `operator==`/`!=`（ep↔ep） | 196/200/204/208 | 同 | `noexcept` | `ep: ==/!=` 一致 | A |
| `CXX14_EXCEPTION_TYPE_CXA() const` | 200（定义 331） | 同 + `CXX14_PURE` | GCC 6.4 `__cxa_exception_type() const noexcept`（扩展） | `ep: dynamic type query` 一致；扩展命名见既有 B | A（扩展 B） |
| 自由 `swap(exception_ptr&, exception_ptr&)`（`cxx14::__exception_ptr`） | 242-243 | **无规范**（体 `__lhs.swap(__rhs)`） | GCC 6.4 自由 `swap` 无 `noexcept`（`bits/exception_ptr.h:161-163`）；C++14 非成员 swap 无规范 | ADL `swap` 两侧 false；标准未规定 → cxx14 直接断言 `EXPECT_FALSE(noexcept(...))` | A（③；标准未规定） |
| `exception_ptr` 成员 `swap` | 190/308 | `CXX14_DETAIL_NOEXCEPT` | GCC 6.4 成员 `swap` `_GLIBCXX_USE_NOEXCEPT`；C++14 未规定成员 swap | cxx14 直接断言 `EXPECT_TRUE(noexcept(ep.swap(ep)))` | 契约选择（B-3） |
| `std::swap(exception_ptr&, exception_ptr&)` | 经标准泛型 `std::swap` | 泛型模板，对本库类型 `noexcept=true` | C++14 未规定专属重载/noexcept；libstdc++13 解析到非 noexcept 自由 swap 为 false，libc++ 为 true | cxx14 直接断言本库类型 `noexcept(std::swap(ep,ep)) == true`；不作 std 对拍 | 标准未规定（B-3） |
| `void*` 比较族 `==`/`!=`（ep↔void*、void*↔ep） | 226/230/234/238 | 同 + `CXX14_PURE` | 非标准扩展（GCC 6.4 无对应；`p==nullptr` 经 `exception_ptr(nullptr_t)`） | oracle `ep: operator==(ep,nullptr)`/`!=` 一致；既有 B（契约 row 7 注） | A（扩展 B） |
| 内联定义 | 253-394 | 全部委托 `_M_ops` 的 `throw()` 原语；`rethrow_exception` 末尾 `CXX14_BUILTIN_ABORT()` | GCC 6.4 对应定义同 | 运行期 5 TEST 覆盖 | A |
| `nested_exception()` / 拷贝构造 / 拷贝赋值 | 433 / 435 / 438 | 同 | C++14 均 `noexcept`；GCC 6.4 `noexcept`/`= default` | `ne: ctor()/copy/move ctor/copy/move assign` 一致 | A |
| `virtual ~nested_exception()` | 441 | 同 | C++14 `noexcept`；GCC 6.4 `virtual ~nested_exception() noexcept` | `ne: dtor`、trait 一致 | A |
| `rethrow_nested() const` | 444 | `CXX14_NORETURN`，**无规范** | 无 `noexcept`（可抛） | `ne: rethrow_nested()` 一致 | A（③） |
| `nested_ptr() const` | 452 | 同 | `noexcept` | `ne: nested_ptr()` 一致 | A |
| `_Nested_exception<_Ex>` 构造（`const _Ex&`） | 456-458 | **无规范**（拷贝 `_Ex` 可抛） | GCC 6.4 构造无 `noexcept` | `throw_with_nested(const runtime_error&)` 一致 | A（③） |
| `_Nested_exception<_Ex>` 显式析构 `~_Nested_exception() throw()` | 471 | `throw()`（C++98 适配，注释 460-470） | 标准无显式析构；C++11 隐式析构 `noexcept(true)`（GCC 6.4 无显式析构） | 可抛析构 `_Ex` 时 std 编译失败、本库接受并运行 terminate | **B-1** |
| `throw_with_nested(const _Tp&)` | 495 | `CXX14_NORETURN`，**无规范**；分派 `!is_class || is_base_of<nested_exception,_Tp>` | 无 `noexcept`；C++14 有 CopyConstructible/final/base_of 静态检查（GCC 6.4 `nested_exception.h:95-150`） | `ne: throw_with_nested(const runtime_error&)/(int)` 一致；运行期覆盖 | A（③） |
| `rethrow_if_nested(const _Ex&)` | 548 | **无规范**；非多态/非类经 `void*` 空实现 | 无 `noexcept`；C++14 SFINAE 条件 | `ne: rethrow_if_nested(const runtime_error&)/(int)` 一致 | A（③） |
| 无 EH ABI 分支 | 552-568 | 仅 `__EXCEPTIONS`/`_GLIBCXX_EXCEPTION` 不成立时不声明 `exception_ptr`/`nested_exception` | GCC 6.4 同受开关控制 | `-fno-exceptions` 探针（§3.4） | A（D/C 边界，B-6） |

### 2.3 `detail/error/throw_helpers.hpp` 与 `error.hpp`

- `throw_helpers.hpp:36-90`：`CXX14_DETAIL_ERROR_THROW(OBJ)` 在 `CXX14_COMPILER_HAS_EXCEPTIONS` 时 `throw OBJ`，否则 `CXX14_BUILTIN_ABORT()`（宏末尾 `#undef`）；7 个 `CXX14_NORETURN inline void __throw_{length_error,out_of_range,logic_error,invalid_argument,overflow_error,runtime_error,bad_alloc}` + `__throw_out_of_range_fmt(const char*, ...)`，**均无 `throw()`/`noexcept`**（可抛，③ 类），与 GCC 6.4 `bits/functexcept.h` 一致；`__throw_system_error` 同型（`system_error.hpp:644-651`）。
- `error.hpp` 40 行：仅聚合 include（`exception.hpp`、`system_error.hpp`、`throw_helpers.hpp`）+ include guard，0 声明、0 规范；oracle 直接 include `error.hpp`/`exception.hpp`/`system_error.hpp` 三头同源。
- 预处理面：`exception.hpp:117` `#if CXX14_HAS_ITANIUM_EH || CXX14_HAS_MSVC_EH`（`#else` 552）；`system_error.hpp:241/533/538/541/641/643/646`（`errc::_enum` 双特化、`CXX14_COMPILER_HAS_STRERROR_S`、`CXX14_COMPILER_HAS_EXCEPTIONS`）；error 模块**无** `noexcept`/`constexpr` 关键字宏窗口（`#define noexcept`/`#define constexpr` 仅见于 chrono/ratio/thread，归 umbrella-version）；MSVC 诊断 `push`/`ignore` 仅 `exception.hpp:59-63`（4702/4244/4121/4290）与 `pop:572` 成对。

## 3. 对拍与探针证据

### 3.1 C++14 `noexcept` / trait oracle（159 项）

`noexcept_oracle_probe.cpp`（同一 TU 同时 include `cxx14::` 与 `std::`，`CK(name, ours, std)` 计数比较）：

| 类 | 项数 | 内容 |
|---|---|---|
| `ec` | 33 | `error_code` 构造 3、拷贝/移动/枚举赋值、`assign/clear/value/category/default_error_condition/message`、`static_cast<bool>`、`operator!`、`std::swap`、`<`、8 项比较、`operator<<`、8 项 `is_nothrow_*` |
| `cond` | 27 | 同上（无 `operator<<`/混合比较/模板赋值全项） |
| `cat` | 18 | 析构、`name/message/default_error_condition/equivalent×2/operator<,==,!=`、`is_polymorphic/abstract/has_virtual_destructor/is_nothrow_destructible/copy/move constructible/assignable`、`is_nothrow_constructible<error_category>` |
| `free` | 13 | `system_category()/generic_category()`、`make_error_code/condition(errc)`、`system_category().name()/message(0)/default_error_condition(0)/equivalent(ec,0)`、`generic_category().equivalent(0,cond)`、`current_exception`、`rethrow_exception`、`make_exception_ptr(int/runtime_error)` |
| `se` | 23 | 7 构造、拷贝/移动构造/赋值、析构、`code()/what()/std::swap`、`is_base_of<exception>`、8 项 trait |
| `ep` | 24 | 构造 2、拷贝/移动/赋值、析构、成员/自由/`std::swap`、`operator!`、`static_cast<bool>`、`==/!=`、动态类型查询、5 项 trait |
| `ne` | 21 | 构造、拷贝/移动构造/赋值、析构、`nested_ptr/rethrow_nested/std::swap`、`throw_with_nested`×2、`rethrow_if_nested`×2、`is_polymorphic/has_virtual_destructor`、5 项 trait |

- 结果：两编译器均 `checks=159 fails=1`；唯一 DIFF 为 `ep: std::swap ours=1 std=0`。该差异属**标准未规定项**（[propagation] 仅要求 `exception_ptr` 满足 NullablePointer，不规定成员/自由/`std::swap` 的 noexcept；实现间 libstdc++ false、libc++/MSVC true），登记 B-3，cxx14 测试改为对本库直接断言；其余 158 项同值。
- 对拍设计注意：`std::exception_ptr(0)` 在 libstdc++ 13 上与 `(nullptr_t)`/`void*` 构造二义（未比较该点）；本库 `exception_ptr(0)` 与 `nullptr` 均可编译，既有边界见 §6（B-4）。

### 3.2 `system_error::what()` 与 swap 家族断言

- **`what()`**：C++14 [syserr.syserr.members] 要求 `system_error::what()` 为 `const char* what() const noexcept`，返回 NTBS 须包含构造参数文本与 `code().message()`。本库 `system_error` 显式覆写 `what()`（`system_error.hpp:526`）返回 `::std::runtime_error::what()`（构造时已把 `what_arg` 与 `code().message()` 拼成文本，`system_error.hpp:502-513`），满足强制 noexcept。测试直接断言 `EXPECT_TRUE(noexcept(std::declval<const cxx14::system_error&>().what()))`（`error_exception_spec_cxx14_test.cpp:284-285`）并运行期断言文本（§4）。不将 `std::system_error::what()` 作为跨实现 oracle：标准虽强制 std 侧，但各 STL 实现是否已标 `noexcept` 存在差异，故以对本库的直接标准断言为准。
- **`exception_ptr` swap 家族**：成员 `swap`（`exception.hpp:190`）`CXX14_DETAIL_NOEXCEPT`；ADL 自由 `swap`（`exception.hpp:242-243`）无规范、非 noexcept（同 GCC 6.4 参考）；标准泛型 `std::swap` 对本库类型（nothrow move/copy）为 `noexcept=true`。cxx14 测试分别直接断言：成员 `swap` `EXPECT_TRUE(noexcept(...))`（L310）、ADL 自由 `swap` `EXPECT_FALSE(noexcept(...))`（L415）、`std::swap(ep, ep)` `EXPECT_TRUE(noexcept(...))`（L315）。均不与 std 侧比较。
- **`system_error()` 默认构造**：非 C++14 API（C++98 兼容扩展）；cxx14 测试直接断言 `EXPECT_FALSE(noexcept(cxx14::system_error()))`（L386）；`std::system_error()` 不参与对拍。

### 3.3 编译期 override 强制（C++98）

| 探针 | 期望 | g++ 13.3.0 | clang++ 18.1.3 |
|---|---|---|---|
| `spec_override_ok.cpp`（派生 `name()` 带 `CXX14_DETAIL_NOEXCEPT`/`throw()`、`default_error_condition` 同） | 通过 | rc=0 | rc=0 |
| `spec_override_looser_name.cpp`（派生 `name()` 无 `throw()`） | 拒绝 | rc=1：`looser exception specification` | rc=1：`exception specification ... more lax than base version` |
| `spec_override_looser_dec.cpp`（派生 `default_error_condition(int)` 无 `throw()`） | 拒绝 | rc=1 | rc=1 |

证明 `error_category` 虚函数的 `throw()`/`CXX14_DETAIL_NOEXCEPT` 写入类型系统，派生实现必须保持同等或更严格规范。

### 3.4 嵌套析构对比（B-1）与其他探针

- `nested_dtor_test.cpp`（std C++14 `struct D : E, std::nested_exception {}`，`~E() noexcept(false)`）：g++/clang++ 均 rc=1（`looser exception specification on overriding virtual function`）。
- `nested_dtor_ours.cpp`（本库 C++14 `cxx14::throw_with_nested(E())`，`~E() noexcept(false)`）：编译成功，运行 rc=134：`terminate called after throwing an instance of 'cxx14::_Nested_exception<E>'`（`_Nested_exception` 析构内调用抛出的 `E::~E()`）。
- `nested_dtor_ours_cxx98.cpp`（本库 C++98 普通析构）：rc=0（C++98 合法 TU）。
- `mep_probe.cpp`（拷贝第 2 次抛 `runtime_error("copy-boom")`）：两编译器均 `RESULT caught-runtime_error copies=2 what=copy-boom`（`make_exception_ptr` 捕获拷贝异常并包装，不 terminate；与 std 一致）。
- `noeh_error_tu.cpp`：`-std=c++98 -fno-exceptions -I include` 下 include `<cxx14/error/error.hpp>` 并调用 `cxx14::__throw_runtime_error("x")` → g++/clang++ rc=0（无 EH 时助手转 `abort` 路径可编译）。

## 4. 测试面（当前最终状态）

`tests/cxx14/error/error_exception_spec_cxx14_test.cpp`（925 行；仅 include 公开聚合头 `<cxx14/error/error.hpp>`、`<gtest/gtest.h>` 与标准头；无 `#if`/平台/编译器宏/跳过/条件断言；GLOB 自动注册）：

| TEST | 行 | 覆盖 |
|---|---|---|
| `NothrowSurfaceMatchesStd` | 146 | C++14 无条件面 `EXPECT_EQ(noexcept(ours), noexcept(std))` + `EXPECT_TRUE(noexcept(ours))`：`error_category` 析构/name/default_error_condition/equivalent/比较、`error_code`/`error_condition` 构造/赋值/`clear`/`value`/`category`/`default_error_condition`/安全 bool/`!`/比较/`std::swap`、`system_error` `code()`/析构/`std::swap`、`exception_ptr` 构造/拷贝/赋值/析构/`!`/类型查询/`==`/`!=`/`void*` 比较、`current_exception`/`make_exception_ptr`、`nested_exception` 全族与 `throw_with_nested`；`system_error::what()` 直接断言；`exception_ptr` 成员/自由/`std::swap` 直接断言；`__throw_*` 族不误标 `throw()` 的编译期检查 |
| `MayThrowSurfaceMatchesStd` | 370 | 可抛面两侧 `noexcept=false` 一致：`error_category::message`、`error_code/error_condition::message()`、`operator<<`、`system_error` 6 个构造、`rethrow_exception`、`rethrow_nested`、`throw_with_nested`、`rethrow_if_nested`、`__throw_system_error`；`system_error()` 默认构造直接断言可抛；ADL 自由 `swap` 直接断言非 noexcept |
| `TraitParityWithHostStd` | 428 | `is_nothrow_*`/`is_nothrow_constructible`/`is_polymorphic`/`is_abstract`/`has_virtual_destructor`/copy-move constructible/assignable/destructible 与 std 同值（`error_code`/`error_condition`/`error_category`/`system_error`/`exception_ptr`/`nested_exception`）；显式断言 `exception_ptr` 拷贝/移动/赋值路径均 nothrow 而无 `&&` 重载（B-4） |
| `RuntimeSemanticsUnderDeclaredSpecs` | 592 | 运行期：`error_code/condition` 赋值/清空/比较/`message()`/`operator<<`；`error_category::equivalent` 与 `operator<` 严格弱序（`EXPECT_NE(g < s, s < g)`）；`system_error` `code()`/`what()` 文本（含 `"what: "` 前缀与 `code.message()`）及 `runtime_error` 捕获；`exception_ptr` 拷贝/移动/自赋值/交换身份、`current_exception`/`rethrow_exception`、`make_exception_ptr`（含抛拷贝异常）、`nested_exception` 捕获/`nested_ptr`/`rethrow_nested`、`throw_with_nested`/`rethrow_if_nested`（`runtime_error`/`logic_error`/`int`） |
| `AliasIdentityMatchesHostStd` | 905 | `exception`/`bad_exception`/`type_info`/`nothrow_t`/`new_handler`/`terminate_handler` 为 std 标准别名（`std::is_same`），`system_error` 派生自 `std::exception`/`std::runtime_error`（`std::is_base_of` + 运行期捕获） |

- 本地宏 `CXX14_ERROR_SPEC_NOTHROW(ours, std)`（两侧相等且 ours 为 true）、`CXX14_ERROR_SPEC_MAY_THROW`（两侧相等且 ours 为 false）、`CXX14_ERROR_SPEC_TRAIT`（trait 同值）仅做严格双侧/直接断言，无分档、无跳过、无平台分支；文件尾 `#undef` 三个宏。
- 文件头注释（1–40 行）登记契约行与标准强制/未规定分类：`exception_ptr` swap 家族、`system_error()` 默认构造为扩展、`what()` 为 [syserr.syserr.members] 强制项。
- C++98 单测面（11 TU / 101 TEST，`tests/unit/error/**` + `tests/regression/error/**` 1 TU / 1 TEST）只断言本库契约：异常层次 `is_base_of`/`is_same`、`system_error::code()/what()`、`error_category` 比较/等价、`nested`/`exception_ptr` 行为、安全 bool 契约等；**断言行无 `std::`**，`std::` 仅作输入数据/类型别名（`host_*` 别名），无平台/编译器宏、无 `#if`（除 include guard）、无能力分档/跳过。
- 负向 `tests/negative/error/**` 16 例（`// expect-error` 指令类）全 PASS。

## 5. P0 判定

**本模块 P0 = 0。**

1. **`throw()`/`CXX14_DETAIL_NOEXCEPT` 内可抛**：`system_error.hpp` 61 处与 `exception.hpp` 46 处代码声明均只初始化 `int`/指针、调用其它 `throw()` 原语/`error_category` 契约 A 虚函数（`name()`/`default_error_condition`/`equivalent` 声明为 `throw()`）、读 `type_info*`、引用计数/标准库 `noexcept` 成员；`system_error::what()`（526）只返回 `runtime_error::what()` 指针；无字符串分配/用户回调。
2. **C++14 无条件 noexcept 缺失**：`error_code`/`error_condition` 全 `throw()` 面、`error_category` 虚函数、`exception_ptr`/`nested_exception` 全族、`current_exception`/`make_exception_ptr` 均真；oracle 唯一差异 `std::swap(ep)` 属标准未规定项（B-3），非 `throw()` 声明错误；纯 ADL 自由 `swap` 与成员 `swap` 均与 GCC 6.4 一致。
3. **条件 `noexcept` 误标 `throw()`**：本模块无条件面；`system_error` 构造、`message()`、`operator<<`、`rethrow*`、`throw_with_nested`、`rethrow_if_nested`、`_Nested_exception` 构造均未标；`std::swap`（泛型）的条件性来自语言规则而非本库标注。
4. **析构/move/swap 关键路径**：`error_code`/`error_condition` 隐式 move/copy 不抛（oracle 同值）；`system_error` 拷贝可抛与 std 同；`exception_ptr` 全操作 `throw()`（含成员 swap）；`nested_exception` 析构 `throw()`；`_Nested_exception` 显式 `throw()` 对可抛析构 `_Ex` 的过宽接受为 B-1（std 侧合法用法要求 `_Ex` 析构不抛，无 std 合法用法在本库 terminate 的路径）。
5. **合法用法编译失败/terminate**：oracle、override 探针、5 TEST 运行期均未发现；`-fno-exceptions` 下 error 公开头可编译；`throw_with_nested` 对普通类/非类/派生嵌套与 std 语义一致。
6. **标准强制项 `system_error::what()`**：已由库侧显式覆写满足 [syserr.syserr.members]；运行期文本断言与直接 `noexcept(what())` 断言双覆盖。

## 6. B 类登记（本版不修/契约选择）

| 编号 | 事项 | 依据 / 证据 | 影响与边界 | 处置 |
|---|---|---|---|---|
| **B-1（新增）** | `_Nested_exception<_Ex>` 显式析构 `~_Nested_exception() throw()`（`exception.hpp:471`；C++98 适配，注释 460-470）对可抛析构 `_Ex` 的过宽接受 | std C++14：`throw_with_nested(E)`（`~E() noexcept(false)`）及 `struct D : E, std::nested_exception` 双编译器硬错误（`nested_dtor_test.cpp` rc=1）；本库 C++14/C++98 接受（`nested_dtor_ours*.cpp`），运行到析构抛 → terminate（rc=134） | C++98 无 `noexcept`/隐式析构条件规范，无法表达「`_Ex` 析构可抛 ⇒ `_Nested_exception` 析构可抛」；显式 `throw()` 是使 `_Nested_exception` 满足 `nested_exception` 虚析构 `noexcept` 的 C++98 适配。std 合法用法（`_Ex` 析构不抛）本库同样不抛；使用约束：`_Nested_exception`/`throw_with_nested` 的 `_Ex` 析构须不抛 | 登记 B；P2-3 契约/注释建议 |
| **B-2（新增）** | `error_category::operator<`（`system_error.hpp:271`）以裸 `this < &__other` 实现；GCC 6.4 用 `std::less<const error_category*>` | 源码对照；双编译器实测 `g<s` 与 `s<g` 恰一真（oracle 仅比 noexcept；TEST `EXPECT_NE(g < s, s < g)` PASS） | 无关联对象指针比较在 C++ 标准为 unspecified（非 UB）；`std::less` 保证严格全序；分段/标签指针或特殊实现上多 category 排序可能与 `std::less` 不同；单进程静态 category 的相等/等价不受影响 | 登记 B（低风险），不修；P2-4 契约注明「地址序、不可移植全序」 |
| **B-3（契约选择）** | `exception_ptr` swap 家族：成员 `swap`（`exception.hpp:190/308`）`throw()`；ADL 自由 `swap`（`242-243`）无规范/非 noexcept（同 GCC 6.4）；标准泛型 `std::swap` 对本库类型 `noexcept=true` | C++14 [propagation]/[support.exception] 仅规定 `exception_ptr` 为 NullablePointer，未规定成员/自由/`std::swap` 的 noexcept；实现间 `std::swap(ep)` 表现有差异（libstdc++13 false、libc++ true），libc++ 无成员 `swap` | 标准未规定项，不构成缺陷；本库按契约/GCC 6.4 参考固定：成员 `swap` 不抛、自由 `swap` 可抛、泛型 `std::swap` 经 nothrow 移动/拷贝为不抛 | cxx14 测试直接断言（L310/315/415）；契约 row 8 建议写明自由 `swap` 无规范（P2-2） |
| **B-4（既有，1.1.4 交叉引用）** | ① safe-bool `operator _Bool_type` 与 `explicit operator bool` 表达差；② `errc` 结构体模拟 + 双特化 + `is_error_code_enum<errc>` false；③ `exception_ptr` 扩展 `void*` 比较族与 `p(0)`/`==nullptr` 边界；④ `CXX14_EXCEPTION_TYPE_CXA` 为 GCC 扩展重命名；⑤ `exception_ptr` 无显式 `&&` move 重载/`operator=(exception_ptr&&)`（拷贝/tag 路径满足，trait 等价） | oracle 相关项同值；契约 row 6/7/10/17 与 1.1.4 报告 | 既有表达/扩展边界；本版确认异常规范面无新增 P0 | 不重复登记 |
| **B-5（既有，平台路径）** | `__errno_message` 的 `CXX14_COMPILER_HAS_STRERROR_S` + `::strerror_s` 分支（`system_error.hpp:533-541`）；Windows `system_category()` 的 errno↔Win32 映射与 `generic_category()` 文本表 | 源码静态核对；Linux 侧 `strerror_r`/`strerror` 文本随 libc | 仅 Windows/MSVC 路径与 errno 文本差异；不影响异常规范声明面；本机未验证该路径 | 登记 B（不修） |
| **B-6（D/C 边界）** | 无 EH ABI 时 `exception.hpp:552-568` 不声明 `exception_ptr`/`nested_exception`；`-fno-exceptions` 下 `error.hpp` 可编译但 `__throw_*`/`__throw_system_error` 走 `CXX14_BUILTIN_ABORT()` | `noeh_error_tu.cpp` 双编译器 rc=0 | C++14 无 EH 对应面；属契约 D/C 类，负向 16 例覆盖 | 登记 B/D，不修 |

**标准未规定项汇总（契约选择，cxx14 直接断言登记）**：`exception_ptr` 成员/自由/`std::swap` 的 noexcept（B-3）；`system_error()` 默认构造（非 C++14 API，扩展）；`errc` 结构体、`void*` 比较族、safe-bool 表达（B-4）；`error_category::operator<` 地址序（B-2，标准 unspecified）。

## 7. P2（处置与建议）

- **P2-1（已完成）** 新增 `tests/cxx14/error/error_exception_spec_cxx14_test.cpp`（925 行 / 5 TEST / 122 断言（119 `EXPECT_*` + 3 `ASSERT_*`）/ 11 `static_assert`）；C++98 单测与负向保持/严格化；全量集成 ctest 双编译器 374/374，本模块标签 13/13，负向 16/16（§8）。
- **P2-2** 契约 `docs/test-contract/error.md` row 8 异常保证栏现写 `throw()`：建议改为「成员 `swap()` 为 `throw()`；自由 `swap(exception_ptr&, exception_ptr&)` 无规范（可抛，同 GCC 6.4）；`std::swap` 按泛型条件」；标准未规定项已在 B-3 登记。
- **P2-3** 契约 row 14/15（或 `exception.hpp:460-470` 注释）：注明 `_Nested_exception<_Ex>`/`throw_with_nested` 要求 `_Ex` 析构不抛；可抛析构时 std C++11+ 硬错误，本库 C++98 适配会接受并 terminate（B-1）。
- **P2-4** 契约 row 19 `operator<`：建议把「指针序（标准 unspecified，实现相关）」改为「对象地址序（`this < &__other`）；非可移植严格全序；GCC 6.4 用 `std::less`」（B-2）。
- **P2-5** C++98 单测不添加 `noexcept`/trait 伪断言（C++98 无法表达 `noexcept(expr)`；`throw()` 规范已由函数指针类型/override 探针与 cxx14 5 TEST 覆盖）。
- **P2-6** `docs/验证/1.1.4/error.md` 为历史报告，未改动。

## 8. 验证记录

**集成终态**（`/home/honor/桌面/tmp/cxx14-final-builds/`；`build-gcc-O2` / `build-clang-O2`，Ninja）：

| 项 | 命令 | 结果 |
|---|---|---|
| 全量 ctest（g++ 13.3） | `ctest --test-dir build-gcc-O2 -j2 --output-on-failure` | **374/374 passed**（日志 `gcc-O2-ctest2.log`） |
| 全量 ctest（clang++ 18.1） | `ctest --test-dir build-clang-O2 -j2 --output-on-failure` | **374/374 passed**（`clang-O2-ctest2.log`）；error 标签 `cxx14_module_error` = **13**（unit 11 + regression 1 + cxx14 1） |
| 负向 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --filter error --jobs 2`；clang++ 同 | **16/16 PASS** |
| 严格档 C++98 | `g++/clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror -I include -isystem third_party/googletest/include -isystem third_party/googletest -fsyntax-only tests/unit/error/*.cpp`（及 regression TU） | RC=0，0 警告 |
| 严格档 C++14 | `g++/clang++ -std=c++14 -pedantic-errors -Wall -Wextra -Werror ... tests/cxx14/error/error_exception_spec_cxx14_test.cpp` | RC=0，0 警告 |

**审计探针**（`/home/honor/桌面/tmp/cxx14-115-probes/error/`）：

```sh
g++     -std=c++14 -Wall -Wextra -Werror -pedantic -I include noexcept_oracle_probe.cpp -o noexcept_oracle_probe_g++   && ./noexcept_oracle_probe_g++   # checks=159 fails=1（std::swap(ep)）
clang++ -std=c++14 -Wall -Wextra -Werror -pedantic -I include noexcept_oracle_probe.cpp -o noexcept_oracle_probe_clang++ && ./noexcept_oracle_probe_clang++ # 同
g++/clang++ -std=c++98 -Wall -Wextra -Werror -pedantic -I include spec_override_{ok,looser_name,looser_dec}.cpp      # ok rc=0；looser rc=1
g++/clang++ -std=c++14 -I include nested_dtor_test.cpp/ nested_dtor_ours.cpp / mep_probe.cpp                         # B-1 证据；mep copies=2 what=copy-boom
g++/clang++ -std=c++98 -fno-exceptions -I include noeh_error_tu.cpp                                                   # rc=0
```

- 探针日志：`noexcept_oracle_probe_{g++,clang++}.log`、`mep_probe_*.log`、`spec_override_probe.log`、`nested_dtor_compare.log`、`nested_dtor_ours_cxx98.log`、`negative_error.log`。
- 全量 ctest 覆盖：unit 101 TEST（含 error 既有单测）、regression 1 TEST、cxx14 5 TEST、负向 16 例；error 标签 13 项全过。

## 9. 跨模块事项与风险

- **umbrella-version（平台层）**：`error` 的 `exception_ptr` 族经 `detail/platform/select/exception_ops.hpp` 20 处 `throw()` 转发；该层归 umbrella-version 审计，本模块 oracle 的 `ep`/`current_exception`/`rethrow_exception`/`nested_ptr` 结果与其一致。
- **其他模块**：`throw_with_nested`/`rethrow_if_nested`/`exception_ptr` 被全库使用；B-1 的 `_Ex` 析构不抛约束对全库用户生效；1.1.2 `throw_with_nested(const _Tp&)` 窄形参/rvalue move-only 边界与 1.1.4 safe-bool/`errc`/`void*` 边界均既有登记、不重复。
- **库侧同步**：`system_error.hpp:526` 的显式 `what()` 覆写使用 `CXX14_DETAIL_NOEXCEPT`，与集成 `detail/platform/compiler/noexcept_spec.hpp` 宏定义一致；C++98 档展开 `throw()`，C++14 档展开 `noexcept`，两档测试均通过。
- **风险**：① B-1 可抛析构 `_Ex` 在本库 C++98 适配下运行期 terminate（与 C++98 无异常规范表达一致；文档/契约须注明使用约束）；② B-2 多 category `<` 的全序依赖对象地址；③ B-5 Windows/MSVC 路径与 errno 文本未本机验证；④ 标准未规定项（B-3）若未来要求跨实现一致的 `std::swap(ep)` 行为，需在库侧新增专属 `std::swap` 重载或调整自由 `swap` 规范，属契约演进。
- **最终测试面口径**：error 测试目录无平台/编译器相关宏或 `#if`（除 include guard）、无能力分档/条件断言/跳过；std 对拍仅在 `tests/cxx14/error/`（`-std=c++14`），C++98 测试只直接断言本库契约；标准强制项（`what()` 等）严格断言，标准未规定项直接断言并登记 B/契约选择。

## 10. 复现与状态

- 集成：`/home/honor/桌面/code/cxx14-on-cxx98`，分支 `ver115/integration` @ `a947fd5f5`；工作树中 error 报告为当前文件。
- 库侧最终文件：`include/cxx14/error/exception.hpp`（576 行）、`system_error.hpp`（668 行）、`error.hpp`（40 行）；`include/cxx14/detail/error/throw_helpers.hpp`（92 行）、`abi_eh_include.hpp`（18 行）；`detail/platform/compiler/noexcept_spec.hpp`（`CXX14_DETAIL_NOEXCEPT` 宏）。
- 测试：`tests/unit/error/` 11 TU / 101 TEST；`tests/regression/error/` 1 TU / 1 TEST；`tests/cxx14/error/error_exception_spec_cxx14_test.cpp` 925 行 / 5 TEST；`tests/negative/error/` 16 例。
- 探针：`/home/honor/桌面/tmp/cxx14-115-probes/error/`（`noexcept_oracle_probe.cpp` 等，见 §8）；构建目录 `/home/honor/桌面/tmp/cxx14-final-builds/build-{gcc,clang}-O2`。

（报告完）
