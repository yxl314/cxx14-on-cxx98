# 1.1.9 验证报告 · error（声明与链接）

> 轮次：1.1.9 声明与链接（静态/ODR/链接/默认实参约束）；任务：task-224（owner: w118b-8）；基线：`ver119/integration`（当前 HEAD `966ce70c`，T0/T1 提交；其父 `1df01f22`）；唯一参考实现：GCC 6.4 `third_party/gcc-6.4/include/c++/6/system_error`、`bits/exception_ptr.h`、`bits/nested_exception.h`、`src/system_error.cc`。
> 结论：**P0 = 1（已修：库头净 +38 行）**、**P1 = 0**、**P2 = 3**；B 边界 3 项（§1.4 B1–B3，含既有 1.1.7 B③ 不重开）；C 类 4 项沿用 1.1.8；TLS 0 项；新增 2-TU 声明/链接/ODR 证据 2 组（C++98 5 TEST + C++14 5 TEST/87 `static_assert`）与负向 3 条（`NEG-STD: c++14`）；本机 g++ 15.2.0/clang++ 22.1.2 严格档与独立 Ninja ctest 全过（09:20 OOM 重启后在新构建目录全部重跑，见 §7）。苹果机 AppleClang/libc++ 差异已按 w118b-5 反馈同步修复（§4）。

## 0. 结论摘要

- 审查范围：`include/cxx14/error/{error,exception,system_error}.hpp`（40/630/719 行；1.1.9 前 40/630/681）与 `include/cxx14/detail/error/{throw_helpers,abi_eh_include}.hpp`（92/18 行）；测试 `tests/{unit,cxx14,negative,regression}/error/`、`tests/integration/` error 断言；口径 `接口属性审查范围.md` §6、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md`。
- 声明/链接审计：`extern "C"` 0、`extern template` 0、显式实例化 0、匿名命名空间 0、`using namespace` 0、命名空间作用域 `static` 0、`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 0；公开非模板函数/成员仅类内定义或 `inline`/`template`；无未定义类外静态数据成员/数据成员；`using ::std::` 22 处转发 C++98 宿主实体；`friend` 仅 `operator==`（命名空间作用域声明 + inline 定义 + 类内 friend 声明）与 `detail::error::__error_ctor_pass` 两友元；无 hidden friend 运算符泄漏；默认实参仅 `system_error(error_code __ec = error_code())`（同 GCC 6.4 `<system_error>:339`，本库 `system_error.hpp:542`）与已修约束载体。
- **P0 1 项（已修）**：`error_code`（`system_error.hpp:311-315`，修后 `:345-350`）与 `error_condition`（`:390-394`，修后 `:424-429`）的枚举模板构造在 C++98 用 `enable_if<...>::type * = 0` 默认实参表达 C++14 的默认模板实参约束；C++14 下该默认实参吸收多参/花括号实参：`error_condition(errc::x, 0)`、`error_condition(errc::x, {})`、`error_code(user_errc::x, 0)` 静默编译通过，而 C++14 标准与 GCC 6.4 仅允许单参模板构造。改为无数据成员空类 `detail::error::__error_ctor_pass` 的类类型默认实参（`:302-335`；默认构造私有、拷贝构造公开——AppleClang 17 严格 C++98 要求按值传递默认实参的临时量具有可访问拷贝构造，公开拷贝构造不开放 `{}` 越权）：合法单参调用保持，越权多参/花括号被拒；C++14 `is_constructible`/`is_convertible`/`is_nothrow_constructible` 与 std 同值。
- 结论：**P0 = 1（已修）、P1 = 0、P2 = 3**（2-TU 声明/链接/ODR 证据补足；3 条约束负向；契约/报告同步）；无跨模块需修项（全仓 `check_test_includes` 2 条 FAIL 属 functional 写域，见 §8）。
- 测试：新增 `tests/unit/error/error_linkage_odr_test.cpp`（439 行 / 5 TEST / 111 gtest 断言 / 2 标记）+ `error_linkage_odr_test_tu2.cpp`（187 行）、`tests/cxx14/error/error_cxx14_link_odr_test.cpp`（877 行 / 5 TEST / 87 `static_assert` / 134 gtest 断言 / 6 标记；AppleClang/libc++ 同步后）+ `error_cxx14_link_odr_test_tu2.cpp`（220 行）；新增负向 `neg_error_condition_extra_arg.cpp`（20 行）、`neg_error_condition_brace_arg.cpp`（18 行）、`neg_error_code_enum_extra_arg.cpp`（43 行）；既有测试 0 改动。
- 验证（重启后新目录实测）：g++/clang++ 严格档 C++98 unit+regression **112/112 PASS**、C++14 cxx14 **28/28 PASS**、integration **9/9 PASS**；负向 **26/26 PASS**（两编译器）；独立 Ninja `ctest -R error` **22/22 PASS**；契约 **5/5 PASS**（A/B 45 条、B 边界 3 条、标记 228 个/20 文件）；纯度 **16/16 PASS**；许可 `total=1149 derived=68 self=1081 bad=0`；`layer_guard`/`platform_guard`/`git diff --check` PASS；`check_test_includes` 仅 functional 跨模块 2 条 FAIL（§8）。

## 1. 范围、口径与基线

- 轮次定义：`接口属性审查范围.md` §6（1.1.9 专章：声明与链接）、§2 维度；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`。
- 基线：`ver119/integration`（HEAD `966ce70c` "feat(1.1.9): placeholders external linkage, less unification and 1.1.9 baseline docs"，T0/T1 由 lead 落盘；其父 `1df01f22`），工作区 `/home/wpx/桌面/tmp/cxx14-111-base`。工作区在 08:40 被外部清空后于 08:52 重建，本轮改动在重建树上重放并重新验证；09:20 机器 OOM 重启后旧 `/tmp` 证据丢失，全部证据在新构建目录重跑（§7）。
- 口径：GCC 6.4 为唯一参考实现（vendored 源码，`third_party/gcc-6.4/src/system_error.cc` 实为 `src/` 根下，非 `src/c++11/`）；标准强制可观察语义可对照宿主 std；实现定义项按 GCC 6.4；只审声明/链接/默认实参/ODR 可观察行为；公共头/测试不引用 detail、不按编译器/标准宏分支（purity R1–R16）；负向只做 `-c` 编译期（链接期 ODR 冲突不可表达，见 §9）；2-TU 测试由 `tests/CMakeLists.txt` 的 `<stem>_test_*.cpp` 自动链接，不改 CMake。
- 模块性质：`error` 为聚合头 + `exception_ptr`/`nested_exception`/`system_error` 族；标准异常层级与辅助名经 `using ::std::` 直接转发 C++98 宿主实体，不重实现；`errc` 数值、`error_category` 等为 C++14 面实现。本轮回答：这些声明/定义跨 TU 是否同实体、ODR 是否安全、C++98 载体是否改变 C++14 可观察约束。
- 并发背景：工作树含其它 worker 未提交改动（concurrency/container/functional/iterator/smart_ptr/tuple/type_traits 等）；本任务只改本模块写域与 `docs/test-contract/error.md`、本报告，不触碰其它模块。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. **公开头关键词/结构扫描**（`include/cxx14/error/{error,exception,system_error}.hpp` + `detail/error/*.hpp`）：`extern "C"` 0、`extern template` 0、显式实例化 0、匿名命名空间 0、`using namespace` 0、命名空间作用域 `static` 0（仅函数局部静态单例 `system_error.hpp:655/662` 区域）、`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 0、`[[noreturn]]`/类标准属性 0（`CXX14_NORETURN` 12 处声明为 1.1.8 B-1 既有映射）；`error.hpp` 为聚合头（3 条 include）。
2. **GCC 6.4 逐行对照**：`<system_error>:53-60`（trait 与 `errc` 特化）、`:66-128`（`error_category`：`:69` `constexpr error_category() noexcept = default`、`:71` `virtual ~error_category()`、`:73-74` 删除拷贝、`:87/:99` ABI 私有 `_M_message`（C++11 双虚）、`:113-115` `operator<` 用 `less<const error_category*>()`、`:126-127` 单例声明）、`:138-215`（`error_code`：`:141` 默认构造、`:145-149` 枚举模板构造以**模板默认实参** `enable_if<...>::type` 约束且仅单参、`:188` `friend class hash<error_code>`、`:197` `make_error_code`、`:200` `operator<`、`:209` `operator<<`）、`:216-330`（`error_condition` 同类 `:223-227` 单参模板构造）、`:333-372`（`system_error`：`:336` `_M_code`、`:339` 默认实参、`:359` `virtual ~system_error() noexcept`、`:362` `code()`；`:379` `hash<error_code>` 特化）、`bits/exception_ptr.h`、`bits/nested_exception.h`、`src/system_error.cc`（库内 TU 内部单例）。
3. **异常族实现核对**：`exception.hpp` 中 `using ::std::...` 行 83-120；`namespace __exception_ptr` 类 `:155-203`（`_M_storage` ABI 存储、`friend current_exception/rethrow_exception`、`operator==` 友元声明、`CXX14_EXCEPTION_TYPE_CXA()` 成员）；命名空间作用域 `operator==`/`!=` 与 `void*` 比较 `:205-241`；inline `swap` `:243-245`；全部定义 `inline` `:254-399`；`make_exception_ptr` `:444-456`；`nested_exception` `:463-489`（默认构造 `current_exception()`、`rethrow_nested` 空指针 `terminate()`）；`_Nested_exception` `:491-509`（仅 `const&` 构造）；`throw_with_nested` `:530-552`；`rethrow_if_nested` `:600-607`；`-fno-exceptions` 分支 `:609-625`（沿用 1.1.8，不回退）。
   `system_error.hpp`：trait `:86-94`、`errc` `:98+`、`is_error_condition_enum` 双特化（`errc` 与 `errc::_enum`）`:243-251`、`error_category` `:253-294`、`error_code` `:337-357`（修后 `__error_ctor_pass` 在 `:302-335`、模板构造 `:345-350`）、`error_condition` `:416-436`（模板构造 `:424-429`）、6 个比较 inline `:488-522`、`system_error` `:536-609`（默认实参 `:542`）、`__detail_system_error`（局部静态单例 `:655/662`，`__throw_system_error` `:696`）；`__throw_system_error` 与 `throw_helpers.hpp` 8 个 `CXX14_NORETURN` inline 辅助（`#if CXX14_COMPILER_HAS_EXCEPTIONS` 抛/否则 `abort`；宏定义后文件尾 `#undef`）。
4. **ODR/链接判定**：所有公开非模板函数/成员/访问器/`operator==`/`operator!=`/`operator<<`/`error_code`/`error_condition` 比较/`swap`/`__throw_*` 均类内定义或 `inline`；无未定义类外成员/静态数据成员；模板/`using` 别名无库内实例化符号；`exception_ptr` 壳通过 `detail/platform/select/exception_ops.hpp` 的 `exception_ptr_ops<platform_id>` 转发到 `detail/platform/abi/eh.hpp`（`itanium.hpp`/`msvc.hpp`）inline/模板原语，不定义宿主符号；`nested_exception`/`_Nested_exception` 全 inline；`generic_category()`/`system_category()` 为 inline 函数（`system_error.hpp:670-676`，函数局部静态 `_Generic_error_category`/`_System_error_category` 实例），C++98 下亦由标准 inline 规则保证跨 TU 同一实体（实测取址/状态跨 TU 一致，见 2.2 与 §4）；负向/正向测试不依赖静态初始化顺序。
5. **默认实参扫描**：全公开头默认实参仅 `system_error(error_code __ec = error_code())`（同 GCC 6.4 `:339`）与修复前的两个 `enable_if<...>::type * = 0`（已改类类型默认实参）；`exception.hpp:571` 为内部模板的默认模板实参（非公开函数默认实参）；无其它默认实参/默认模板实参影响 C++14 公开重载参与。
6. **2-TU 证据**（`tests/CMakeLists.txt` 自动链接，未改 CMake）：C++98 `error_linkage_odr_test.cpp` + `_tu2.cpp`、C++14 `error_cxx14_link_odr_test.cpp` + `_tu2.cpp`；跨 TU 比较内联函数/成员/访问器/`__throw_*` 地址、`generic_category()`/`system_category()` 身份、`is_error_code_enum`/`is_error_condition_enum` 静态成员地址与值、`exception_ptr` 重抛/比较/交换、`nested_exception` 重抛链、`using` 别名与宿主实体同址/同类型；C++14 另对拍 std 的约束矩阵（`is_constructible`/`is_convertible`/`is_nothrow_constructible`）与 `errc` 数值/默认实参。

### 2.2 逐项结论

| 审查项 | 结果 | 证据/说明 |
|---|---|---|
| 显式/隐式 `inline` | 通过 | 公开非模板函数/成员均类内定义或显式 `inline`；2-TU 取址跨 TU 相等（`error_linkage_odr_test_tu2.cpp` 导出地址，主 TU `EXPECT_EQ`）；无未定义类外定义 |
| 静态数据成员/类外定义 | 无 | 无命名空间作用域 `static` 变量/类静态数据成员定义；唯一静态存储为 inline 函数局部静态单例（跨 TU 唯一，实测状态共享）；`is_error_*_enum` 的 `value` 为基类静态成员（宿主/宿主模板，非本库类外定义） |
| `extern template`/显式实例化 | 无 | 头内 0 命中；模板仅类内/函数模板定义，无库内实例化符号 |
| 匿名命名空间 | 无 | 0 命中；`detail::error` 为具名内部命名空间（detail 语义，不给用户直接使用；测试不引用） |
| `extern "C"` | 无 | 0 命中；ABI 符号由宿主链提供（`exception_ptr`/`__cxa_*` 由 Itanium ABI 后端调用，不在本库定义） |
| `using` 引入/别名 | 通过（B3） | `using ::std::` 22 处转发 C++98 宿主实体（`exception` 层级、`new`/`terminate`、`type_info` 等）；2-TU 断言同址/同类型与层级可捕获性；`using detail::error::__throw_*` 为模块内 detail 辅助导出（供其它模块内联调用；不在公开面）；`using __exception_ptr::exception_ptr` 为 C++98 托管壳别名（B3） |
| 默认实参/默认模板实参约束 | **P0 已修** | 见 §3；修后 C++14 合法/非法调用与 GCC 6.4/std 等价；无其它公开默认实参风险（`system_error` 默认实参同 GCC 6.4） |
| 隐藏友元/重载运算符 | 通过 | `operator==` 为命名空间作用域声明 + inline 定义 + 类内 friend 声明（非纯 hidden friend，ADL/普通查找均可用）；`operator!=`/`operator<<`/`operator<` 为命名空间作用域函数；无 `error_code`/`error_condition` 之间不该有的重载（比较集与 GCC 6.4 同形：`<`、`==`、`!=` 及 `<<`；C++14 无 `<=>`/`>`/`<=`/`>=`）；`friend` 仅 `current_exception`/`rethrow_exception` 与 `__error_ctor_pass` 友元（不泄漏可调用名称） |
| 命名空间可见性/污染 | 通过 | 公开实体位于 `cxx14`（异常族子命名空间 `cxx14::__exception_ptr` 与 `cxx14` 别名）；`detail::error`/`detail::minimal` 内部实现不进入公开重载集合；无 `using namespace`；测试不依赖内部名（负向文件注释明确"不引用内部名"） |
| `error_category` 特殊成员/比较 | 通过（B2 既有边界） | 抽象类（纯虚 `name`/`message`、`default_error_condition`/`equivalent` 虚默认）、默认/拷贝构造与析构保留 C++14 面；拷贝赋值/构造私有声明（同 GCC 6.4 删除）；`operator<` 裸指针比较与 GCC 6.4 `less<const error_category*>` 跨类别顺序不承诺（既有 1.1.7 B③，不重开）；同类别 `<`/`==`/`!=` 对拍 std 通过（新测试仅同类别断言） |
| 异常族 ODR | 通过 | `exception_ptr` 壳/`nested_exception`/`_Nested_exception`/`make_exception_ptr`/`throw_with_nested`/`rethrow_if_nested`/`__throw_*` 全 inline 或模板；2-TU 重抛/比较/交换/取址一致；`nested_exception` 复制构造/赋值与 `_Nested_exception` 构造形式为 C++98 兼容载体（GCC 6.4 `bits/nested_exception.h` 用 `= default`/右值构造；语义可观察等价，B3 登记） |
| 命名空间作用域静态/单例 | 通过（B3） | `generic_category()`/`system_category()` 函数局部静态 inline（`:655/662` 定义、`:670-676` 访问器）；2-TU 取址相同、`message`/`value`/`name`/`equivalent` 一致；GCC 6.4 `src/system_error.cc` 为库内 TU 内部实例（消费者只经函数），本库 inline 局部静态为标准保证同实体；不新增静态初始化依赖 |
| ODR/跨 TU 实体 | 通过 | 2-TU 覆盖（C++98/C++14 各 5 TEST）：内联函数/成员/访问器/throw 辅助地址、trait 静态成员、单例身份、`exception_ptr`/嵌套异常重抛、`using` 别名；两组共 10 TEST / 245 gtest 断言 + 87 `static_assert` 全绿 |
| TLS | 无新增 | 公开 TLS API 0、内部 TLS 载体 0（`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 0 命中）；1.1.8 已有 `illegal TLS on abstract error_category` 负向（`neg_error_thread_local_abstract_category.cpp`）延续（`NEG-STD: c++14`）；不得为伪需求新增 TLS API |
| 标准属性/对齐 | 不回退 | 1.1.8 复核（P0=0、B6、C4）见 §16；本轮改动不触碰 `CXX14_NORETURN`/`CXX14_DETAIL_NOEXCEPT` 语义；无新增属性消费点 |

## 3. P0 判定与修复

**P0 = 1 项（已修）：`error_code`/`error_condition` 枚举模板构造的默认实参约束过宽。**

- 判定依据：C++14 `[syserr.errcode.construct]`/`[syserr.errcondition.construct]` 的模板构造为单参 `template<class ErrorCodeEnum> error_code(ErrorCodeEnum e)`（仅当 `is_error_code_enum<ErrorCodeEnum>::value` 参与）；GCC 6.4 `<system_error>:145-149/:223-227` 以模板默认实参 `typename enable_if<...>::type` 表达约束，无函数默认实参。1.1.8 基线 `system_error.hpp:311-315`（`error_code`）与 `:390-394`（`error_condition`）为 C++98 改成 `typename cxx14::enable_if<is_error_*_enum<E>::value>::type * = 0`：`0` 是空指针常量，C++14 下任何可转 `int` 的第二实参都能绑定，导致 `error_condition(errc::invalid_argument, 0)`、`error_condition(errc::invalid_argument, {})`、`error_code(user_errc::fail, 0)` 静默编译通过；合法单参 `error_condition(errc)` 与 `error_code(user_errc)`（经 ADL `make_error_code`）本应合法，但多参/花括号能参与的重载集改变，属 C++14 标准强制可观察语义缺陷（默认实参/重载参与），按 1.1.9 口径定 **P0**。
- 修复（`include/cxx14/error/system_error.hpp`，净 +38 行，文件 681→719 行；`git diff --stat`：42 行变更）：
  1. `:302-335`：`namespace detail { namespace error { struct __error_ctor_pass { __error_ctor_pass(const __error_ctor_pass &) CXX14_DETAIL_NOEXCEPT {} private: __error_ctor_pass() CXX14_DETAIL_NOEXCEPT {} friend struct ::cxx14::error_code; friend struct ::cxx14::error_condition; }; } }`（无数据成员空类，默认构造私有、拷贝构造公开；与 tuple `__tuple_ctor_pass`、pair `__pair_ctor_pass`、chrono `__chrono_ctor_pass` 同因同治，含 1.1.9 原因注释）。
  2. `:345-350`：`template <typename _ErrorCodeEnum> error_code(_ErrorCodeEnum __e, typename cxx14::enable_if<is_error_code_enum<_ErrorCodeEnum>::value, detail::error::__error_ctor_pass>::type = detail::error::__error_ctor_pass()) CXX14_DETAIL_NOEXCEPT { *this = make_error_code(__e); }`。
  3. `:424-429`：`error_condition` 同形（`is_error_condition_enum`）。
- 修复后语义：合法单参 `error_condition(errc)` 经默认实参 `__error_ctor_pass()` 填充并走 `make_error_condition`；`error_code(user_errc)` 经 ADL `make_error_code`；越权多参第二实参 `0`/`{}` 不能转换为空类（候选因第二形参无法绑定被拒）；`enable_if<false,...>::type` 缺失仍 SFINAE 掉（`error_code(errc)` 经 `is_error_code_enum<errc::_enum>` false 不参与，须 `make_error_code`；`error_condition(errc)` 参与，`is_error_condition_enum` 特化到 `errc` 与 `errc::_enum`）；默认构造私有使 `error_condition(errc::x, {})` 也不能借默认构造越权（g++ 报 `__error_ctor_pass()` private；clang++ 报 calling a private constructor）。
- **AppleClang 17 三机复验补充（2026-12-23）**：AppleClang 17 `-std=c++98 -pedantic-errors` 对 `error_condition(errc)` 等合法单参调用报 `-Wbind-to-temporary-copy`（C++98 要求按值传递默认实参的临时量具有可访问拷贝构造）+ 调用私有构造；将 `__error_ctor_pass` 拷贝构造改为公开（默认构造仍私有，`{}` 仍被拒）后，AppleClang 17 严格 C++98/C++14 合法路径 rc=0、3 条 error 负向仍 rc=1；本机 g++/clang++ 负向 26/26、move 21/21 与全量 ctest 491/491 复跑通过；`move` 的 `__tag_ctor_pass` 同步改为默认构造私有、拷贝构造公开（同类 C++98 要求）。
- 实测证据（新构建目录 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-8/probe/`；日志 `logs/probe_*`、`logs/diag_*`；基线头从 `git archive HEAD include` 提取到 `baseline/include`，确为 681 行旧头）：
  - 修复前（681 行基线头，g++/clang++ 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors`）：`probe_before_cond_arg.cpp`（`error_condition ec(errc::invalid_argument, 0)`）、`probe_before_cond_brace.cpp`（`(errc::invalid_argument, {})`）、`probe_before_code_arg.cpp`（`error_code(user_errc::fail, 0)`，含 trait 特化 + ADL）两编译器均 `rc=0` 静默通过；宿主 `std::error_condition ec(std::errc::invalid_argument, 0)` 两编译器 `rc=1`（g++ `no matching function for call to 'std::error_condition::error_condition(...)'`；clang++ `no matching constructor for initialization of 'std::error_condition'`）。
  - 修复后（g++/clang++ 严格档，`-Iinclude`）：`neg_error_condition_extra_arg.cpp` `rc=1`（g++ `no matching function for call to 'cxx14::error_condition::error_condition(cxx14::errc::_enum, int)'`，候选 `system_error.hpp:425`；clang++ `no matching constructor ... 'cxx14::error_condition'`，候选注记 `no known conversion from 'int' to ...`）；`neg_error_condition_brace_arg.cpp` `rc=1`（g++ `'cxx14::detail::error::__error_ctor_pass::__error_ctor_pass()' is private within this context`；clang++ `calling a private constructor of class 'cxx14::detail::error::__error_ctor_pass'`）；`neg_error_code_enum_extra_arg.cpp` `rc=1`（g++ `no matching function for call to 'cxx14::error_code::error_code(neg_error_code_enum_extra_arg::probe_errc, int)'`，候选 `:346`；clang++ `no matching constructor for initialization of 'cxx14::error_code'`）。
  - 合法路径回归：`probe_after_valid.cpp`（C++14，g++/clang++）compile/run 均 `rc=0`：`error_condition(errc::invalid_argument)` 值、`make_error_condition`、`make_error_code`、`error_code(user_errc)`（ADL）全过；`tests/cxx14/error/error_cxx14_link_odr_test.cpp` 87 个 `static_assert` 在严格档两编译器通过（含 `!is_constructible<error_condition, errc::_enum, int>`、`is_constructible<error_condition, errc::_enum>`、`!is_constructible<error_code, errc::_enum>`、`is_convertible<errc::_enum, error_condition>`、`!is_convertible<errc::_enum, error_code>`、`is_nothrow_constructible<...>` 等）。
- 残余边界登记为 B1（§1.4/§5）：C++98 无模板默认实参，约束只能经函数默认实参/类类型载体表达；诊断措辞与 `__error_ctor_pass` 内部类型不同，不改变可观察语义；不新增公开设施，不基于 `__cplusplus` 分支（purity R5/R14）。
- 未修其它项：`error_category::operator<` 裸指针序为既有 1.1.7 B③（GCC 6.4 用 `less<const error_category*>`），跨类别顺序不承诺、同类别语义等价，按"不重开"登记 B2；`throw_with_nested`/`nested_exception` 的 C++98 构造形式沿用 1.1.7 边界，未在本轮改库实现。

## 4. 测试变更

- 新增 `tests/unit/error/error_linkage_odr_test.cpp`（439 行 / 5 TEST / 111 gtest 断言 / 2 `// CONTRACT:` 标记）与辅助 TU `error_linkage_odr_test_tu2.cpp`（187 行）：
  - `InlineFunctionsAndSingletonsAreOneEntityAcrossTUs`：跨 TU 内联函数、成员、`generic_category()`/`system_category()` 单例、`__throw_*` 辅助地址/身份与一致值；
  - `DefaultArgumentsAndMakeHelpersFollowGcc64`：`is_error_code_enum<errc>` false、`is_error_condition_enum<errc>` true、`make_error_code(errc)`/`make_error_condition(errc)`/`error_condition(errc)`、`error_code` 默认值/类别、`system_error` 默认实参与 `what`、同类别 `<`/`==`/`!=`；
  - `ExceptionPtrLinkAndComparisonsAcrossTUs`：`exception_ptr` 拷贝/交换/比较/`current_exception`/`rethrow_exception`/`make_exception_ptr` 跨 TU 链接与语义；
  - `NestedExceptionRethrowAcrossTUs`：`throw_with_nested`（标准 catch 上下文）/`nested_ptr`/`rethrow_if_nested`/`rethrow_nested` 跨 TU；
  - `UsingAliasesShareStdEntitiesAndHierarchy`：`using` 别名与宿主 C++98 实体同址/同类型、异常层级可捕获性。
- 新增 `tests/cxx14/error/error_cxx14_link_odr_test.cpp`（877 行 / 5 TEST / 87 `static_assert` / 134 gtest 断言 / 6 `// CONTRACT:` 标记）与 `error_cxx14_link_odr_test_tu2.cpp`（220 行）：同名 5 TEST 的 C++14 版；额外含 C++14 约束矩阵与 std 对拍、`errc` 值/消息/类别/`error_code`/`error_condition` 默认实参/比较/输出对拍、`selfcheck()` C++14 语言级哨兵；`static_assert` 覆盖默认实参约束（B1）与 `is_constructible`/`is_convertible`/`is_nothrow_constructible` 与 std 同值。
- **AppleClang/libc++ 实机差异与同步修复（w118b-5 反馈）**：宿主 libc++ 的 `std::system_error` **无默认构造**（`std::is_default_constructible<std::system_error>::value == false`，且 libc++ 亦无默认 `std::error_condition` 等参照）。原测试 `tests/cxx14/error/error_cxx14_link_odr_test.cpp:298-299` 的 `static_assert(std::is_default_constructible<std::system_error>::value)` 与 `:508/:512-514` 的 `const std::system_error std_se_default` 对拍在 AppleClang 失败（GCC 6.4/libstdc++ 与宿主 g++ libstdc++ 为 true，属 libc++ 宿主差异而非 cxx14 缺陷）。同步：删除该 std 断言与 `std_se_default` 对拍，保留 `cxx14::system_error` 默认构造的 `code()==0`/`system_category` 断言（并注释“仅锁 GCC 6.4，宿主 libc++ 无默认构造”）；`what()` 改为自洽断言 `EXPECT_EQ(se_default.code().message(), std::string(se_default.what()))`（GCC 6.4 `system_error:339-340` 以 `__ec.message()` 构造 `runtime_error`，不依赖宿主 `std::system_error` 或字面 strerror 文本）；`std_se_int`/`std_se_what` 对拍保留。修改后 g++ 15.2.0 / clang++ 22.1.2 严格档 `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors` 编译运行各 5/5 PASS（`logs/f_t1_*_error_cxx14_link_odr_test.log`）。测试总数不变（error ctest 目标 22、cxx14 28 TEST）。
- 新增负向 3 条（均 `NEG-STD: c++14`，`NEG-EXPECT` 措辞无关）：
  - `tests/negative/error/neg_error_condition_extra_arg.cpp`（20 行，`NEG-LINE` 行 17）：`error_condition(errc::invalid_argument, 0)` 必须编译失败；g++ 报 `no matching function ... (cxx14::errc::_enum, int)`、clang++ 报 `no matching constructor for initialization of 'cxx14::error_condition'`；
  - `tests/negative/error/neg_error_condition_brace_arg.cpp`（18 行，`NEG-LINE` 行 15）：`error_condition(errc::invalid_argument, {})` 必须编译失败；g++ 报 `__error_ctor_pass()` private、clang++ 报 calling a private constructor；
  - `tests/negative/error/neg_error_code_enum_extra_arg.cpp`（43 行，`NEG-LINE` 行 40）：用户枚举特化 `is_error_code_enum` + ADL `make_error_code` 后 `error_code(user_errc::fail, 0)` 仍须失败；g++ 报 `no matching function ... (probe_errc, int)`、clang++ 报 `no matching constructor for initialization of 'cxx14::error_code'`（均带候选 `__error_ctor_pass` 注记）。
- 既有测试 0 改动；`tests/negative/error/` 合计 26 条（含 10 条 `NEG-STD: c++14`）；`tests/unit/error/` 合计 13 gtest TU + 1 辅助 TU + 1 共享辅助头 / **111 TEST**；`tests/cxx14/error/` 5 TU + 1 辅助 TU / **28 TEST**；全部 error ctest 目标 22 个（unit 13 + cxx14 5 + regression 1 + integration 3）。
- 契约标记：新文件 `// CONTRACT: error:B3`、`:B2`（unit 主 TU 2 个）与 `:B1`、`:B3`、`:B2`、`:B3`、`:B3`、`:B3`（cxx14 主 TU 6 个），合计 +8；标记 220→**228** 个、文件 18→**20** 个。负向不挂契约行标记（契约 §3 表登记）。
- 纯度修正：落盘初期 unit 主 TU 用了 `<algorithm>`，触发 R11（非 C++14 测试禁 oracle 头）与 R12（`using std::swap`）；改为不 include `<algorithm>`，自由 `swap` 直接非限定调用 `swap(__a, __b)`（`_tu2.cpp:139`）经 ADL 命中 `cxx14::__exception_ptr::swap`，成员 `r.swap(q)` 为成员 swap，不写 `using std::swap` 后 `test_purity --module error --gate` 16/16 PASS。
- GCC 6.4 对照测试口径：2-TU/单元断言只依赖标准公开语义与 GCC 6.4 文档化行为；不引用 `detail`/内部宏；`NEG-EXPECT` 不锁具体措辞；跨类别 `error_category::operator<` 不断言（B2）。

## 5. B 类边界与 C 类

- **B1（新，1.1.9）**：`error_code`/`error_condition` 枚举模板构造的 C++98 参与约束载体 `detail::error::__error_ctor_pass`（无数据成员、默认构造私有、拷贝构造公开、`friend error_code/error_condition`）。标准条款 `[syserr.errcode.constructors]`/`[syserr.errcondition.constructors]`。可观察拒绝性等价（`(errc, 0)`、`(errc, {})`、用户枚举 `(user_errc, 0)`、`(errc, nullptr)` 均失败；合法单参/ADL 路径与 std 同；`is_constructible`/`is_convertible`/`is_nothrow_constructible` 与 std 同值）；诊断措辞/内部类型名不同，属载体边界；不新增公开设施、不 `__cplusplus` 分支。契约 §1.4 B1；测试 §4 3 负向 + 2-TU C++14 约束矩阵；报告 §3。
- **B2（沿用 1.1.7 B③，不重开）**：`error_category::operator<` 用裸指针 `this < &__other`（GCC 6.4 `<system_error>:113-115` 用 `less<const error_category*>`）；跨类别顺序由地址决定，不承诺与 std/其它实现一致；同类别 `<` 与 `==`/`!=` 语义等价，新测试仅同类别断言（`tests/unit/error/error_code_condition_test.cpp` 既有比较分支 + 1.1.9 2-TU 同类别对拍）。
- **B3（新，1.1.9）**：声明与链接的 C++98 兼容载体——`using ::std::` 转发 C++98 宿主实体（22 处；同址/同类型/层级可捕获性由 2-TU 证实）；`exception_ptr`/`nested_exception` 壳经 inline/模板委托宿主 ABI（`detail/platform/select/exception_ops.hpp`→`abi/eh.hpp`，不定义宿主符号）；`nested_exception` 复制构造/赋值与 `_Nested_exception` 构造形式为 C++98 近似（GCC 6.4 `bits/nested_exception.h:61-95` 用 `= default`/右值构造，语义可观察等价）；`generic_category()`/`system_category()` inline 函数局部静态（C++98 标准保证同实体，实测跨 TU 同址/状态一致；GCC 6.4 为库内 TU 内部实例经函数导出；消费者只经引用/函数）；无 `extern "C"`/`extern template`/显式实例化/匿名命名空间/命名空间 `static` 变量/类外静态数据成员定义/隐藏友元泄漏；`CXX14_EXCEPTION_TYPE_CXA()` 为成员函数名（非宏）；`_M_message` 双虚 ABI 不复刻；无 `noexcept`/`override`/`final`/`=default`/`=delete` 语法，经平台宏与 `throw()`/私有声明近似（既有载体）。
- **C 类 4 项沿用 1.1.8（不新增、不伪造可选设施）**：见契约 §1.5 / 1.1.8 报告与 §16（`get_terminate`、`hash<error_code>`、`type_info::hash_code`、`bad_array_new_length` 类 D；`error` 1.1.8 C 4 项与负向 23 条中既定项）；本轮无变化。
- **D 类**：不提供项沿用 1.1.8/1.1.7；负向 `neg_error_type_info_hash_code.cpp`、`neg_error_bad_array_new_length.cpp` 等不变。
- **TLS**：本模块公开 TLS API 0、内部 TLS 载体 0（1.1.8 已登记 B-5）；既有 `neg_error_thread_local_abstract_category.cpp` 锁定抽象 `error_category` 不可 TLS 定义（`NEG-STD: c++14`，26 条中）；不新增 TLS API。
- **1.1.6/1.1.7/1.1.8 不回退**：1.1.6 P0（`error_category` 默认构造 `constexpr`）仍由 `CXX14_DETAIL_CONSTEXPR`/`CXX14_DETAIL_NOEXCEPT` 提供；1.1.7 P0（`throw_with_nested`/`_Nested_exception` 返回/覆盖、`override`/`final` 与 `system_error` 析构 noexcept override）未改；1.1.8 属性/对齐/TLS 结论（P0=0、B6、C4）与 R5+ 告警窗口修复不回退。

## 6. P1/P2 与文档交接

- **P1 = 0**：未发现需登记为 P1 的声明/链接问题（无未定义符号、无静态数据成员类外定义缺失、无 `extern "C"`/匿名命名空间/`using` 泄漏、无默认实参与 GCC 6.4 不符的其它公开项）。
- **P2 = 3**：
  1. 2-TU 声明/链接/ODR 证据补足：新增 C++98 + C++14 各一对 2-TU 测试（`error_linkage_odr_test`、`error_cxx14_link_odr_test`），覆盖跨 TU 内联地址、单例/trait 静态成员、异常族重抛与 `using` 别名；未改 CMake（依 `tests/CMakeLists.txt` `<stem>_test_*.cpp` 自动链接，需重新 configure 才能发现新增 TU，独立构建已重新 configure）。
  2. 负向 3 条锁定 P0（多参/花括号/用户枚举多参），`NEG-STD: c++14`、NEG-EXPECT 措辞无关；`run_negative_tests.py --module error` 26/26 两编译器。
  3. 契约/报告同步：`docs/test-contract/error.md` 更新 §0 计数与完成状态、§1.4 新增 B 边界表 3 行（B1–B3）、§3 扩至 26 条（#24–#26）、§6 清单、§7 1.1.9 边界、追加 §17；本报告 `docs/验证/1.1.9/error.md` 落盘；`docs/验证/1.1.9/README.md` 索引由 lead 收口回填（不自改）。
- 文档交接：`接口属性审查范围.md` §6 与 `docs/1.1.9计划书.md` 为口径来源，本轮未改；GCC 6.4 源路径勘误（`src/c++11/system_error.cc`→`src/system_error.cc`）已同步契约 §0/§17 与报告；报告末尾"未执行"边界见 §9。

## 7. 验证与证据（真实执行）

环境：g++ 15.2.0（Ubuntu 15.2.0-16ubuntu1）、clang++ 22.1.2、CMake 4.2.3、Ninja 1.13.2。**09:20 机器 OOM 重启后，旧 `/tmp` 证据全部丢失；下列证据均在重建树（HEAD `966ce70c` + 本轮未提交改动）上重跑**。构建/编译/负向/探针全部用 `flock /home/wpx/桌面/tmp/cxx14-build.lock -c '<命令>'` 严格串行（每命令 ≤ `-j2`），`TMPDIR` 指向构建目录内 `tmp/`，不写 `/tmp`。

独立工作目录（均在 `桌面/tmp` 下，唯一）：`/home/wpx/桌面/tmp/cxx14-119-build-w118b-8/`
- `gtest/`：自建 gtest 静态对象（`gtest-all-{gcc,clang}.o`、`gtest_main-{gcc,clang}.o`，`-std=c++98 -O2 -pthread`；`build_gtest.sh`）；
- `logs/`：全部编译/运行/门禁日志（`link_summary.log`、`full_summary.log`、`neg_gcc.log`、`neg_clang.log`、`cmake_*.log`、`probe_*`/`diag_*`）；
- `probe/`：P0 探针与负向诊断；`baseline/include/`：从 `git archive HEAD include` 提取的 681 行基线头（P0 修复前对照）；
- `cmake/`：独立 CMake/Ninja 构建；`bin/`、`objs/`、`tmp/`。

| # | 验证项 | 命令（摘要） | 结果 |
|---|---|---|---|
| 1 | C++98 unit+regression 严格档 | `bash run_strict.sh full`（`flock` 包裹）：`g++/clang++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include`，unit 13 TU（含 link 2-TU）+ regression 1 | g++ **unit 111/111 + regression 1/1 PASS**、clang++ **unit 111/111 + regression 1/1 PASS**，全部 `rc=0`、`warn=0`（`logs/full_summary.log`） |
| 2 | C++14 cxx14 严格档 | 同上 `-std=c++14`，5 TU（含 link 2-TU） | g++ **28/28 PASS**、clang++ **28/28 PASS**，`rc=0`、`warn=0`（`logs/full_summary.log`） |
| 3 | integration error 断言 | 同上 `-std=c++98`，3 integration 主 TU（`daily_error_chain_test`、`error_future_test`、`xintegration_error_future_test`+`_tu1.cpp` 2-TU） | g++ **9/9 PASS**、clang++ **9/9 PASS**，`rc=0`、`warn=0`（`logs/full_summary.log`） |
| 4 | 新 2-TU 专项 | `bash run_strict.sh link`（`flock` 包裹，先于 full 执行） | 4 组各 `compile_rc=0`、`run_rc=0`、**5/5 PASS**、`warn=0`（`logs/link_summary.log`；unit 2 组 + cxx14 2 组） |
| 5 | 负向（error） | `flock ... python3 tools/run_negative_tests.py --repo . --module error --cxx g++`（及 `clang++`） | **26/26 PASS、FAIL 0** 两编译器，`rc=0`（`logs/neg_gcc.log`、`logs/neg_clang.log`；新 3 条 PASS 见 §3/§4 诊断） |
| 6 | 契约对账 | `python3 tools/check_contract_refs.py --repo . --module error` | **5/5 PASS**，FAIL 0；契约 1 文件、A/B **45** 条、B 边界 **3** 条、标记 **228 个/20 文件** |
| 7 | 测试纯度 | `python3 tools/test_purity.py --repo . --module error --gate` | **16/16 PASS**，FAIL 0，规则计数 R1–R16 全 0（含 gtest TU 扫描、负向计数 26、cxx14 5 一致） |
| 8 | 测试包含粒度（全仓） | `python3 tools/check_test_includes.py --repo .` | 检查 1450 条 cxx14 include、允许 21 头；**error 0 违规**；全仓 2 FAIL 均在 functional（§8），非 error 写域 |
| 9 | 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1149 derived=68 self=1081 bad=0` PASS |
| 10 | 分层/平台守卫 | `python3 tools/layer_guard.py --repo .`；`python3 tools/platform_guard.py --repo .` | 分层 PASS（162 头/652 边/0 违规/0 悬空）；平台 **10/10 PASS** |
| 11 | 独立构建 + ctest | `bash run_cmake.sh`（`flock` 包裹）：`cmake -S . -B cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`；`ninja -j2`（仅 22 个 error 目标）；`ctest --test-dir cmake -R error --output-on-failure -j1` | 配置 `rc=0`、构建 `rc=0`、**0 warning**（53 步）；**22/22 PASS**（unit 13 + cxx14 5 + regression 1 + integration 3；`logs/cmake_build.log`、`logs/cmake_ctest.log`） |
| 12 | 工作树卫生 | `git diff --check`；`git status --short`；`git diff --stat` | `git diff --check` rc=0；改动仅本任务写域：`include/cxx14/error/system_error.hpp`（42 行变更，净 +38）、`docs/test-contract/error.md`（+49/-8 行，434→471 行）、`docs/验证/1.1.9/error.md`（新 151 行）与新增 7 个 error 测试文件；未 commit/未切分支/未 push |

关键原始输出摘录：
- `logs/link_summary.log`：4 行 `RESULT link [...] ... OK=5 rc=0 warn=0 [  PASSED  ] 5 tests.`。
- `logs/full_summary.log`：每编译器 22 个 `RESULT ... rc=0 warn=0`（unit 13 + regression 1 + integration 3 + cxx14 5），总 44 行全 `rc=0`；`MODE=full OVERALL_RC=0`。
- `logs/neg_gcc.log`/`logs/neg_clang.log`：`小结：26 项，FAIL 0 项`；新 3 条 `error/neg_error_code_enum_extra_arg.cpp`、`error/neg_error_condition_brace_arg.cpp`、`error/neg_error_condition_extra_arg.cpp` 均 `PASS`。
- `logs/cmake_ctest.log`：`100% tests passed, 0 tests failed out of 22`；labels：`cxx14_module_error = 0.15 sec*proc (19 tests)`、`cxx14_public = 0.15 sec*proc (19 tests)`、`cxx14_std14 = 0.04 sec*proc (5 tests)`、`cxx14_integration = 0.03 sec*proc (3 tests)`、`cxx14_regression = 0.01 sec*proc (1 test)`。
- `check_contract_refs`：`契约文件：1 个；A/B 接口契约行：45 条；B 边界行：3 条；契约标记：228 个（20 个文件）`、`5 项，FAIL 0 项`。
- P0 探针：`baseline` 三探针 g++/clang++ 均 `rc=0`；std 探针两编译器 `rc=1`；3 条负向直编两编译器 `rc=1`（诊断见 §3）；`probe_after_valid` 两编译器 compile/run `rc=0`（`logs/probe_*`、`logs/diag_*`）。
- 构建目录 reconfigure 说明：新增 2-TU 测试由 `tests/CMakeLists.txt` glob 发现，独立构建在落盘后重新 configure，ctest 目标 22 个含新 `error_cxx14_link_odr_test` 等；无需改 CMake。

未执行声明见 §9。

## 8. 跨模块风险交接

- **MSVC 测试可移植性（非库 P0）**：MSVC 宿主 `std::error_category::message(22)` 为小写 `"invalid argument"`，而 cxx14 走 `::std::strerror` 为 `"Invalid argument"`（与 GCC 6.4/glibc 一致）；`error_cxx14_link_odr_test` 的 message/what 断言改为固定 GCC 6.4 文本，不再对拍宿主 message（AppleClang 的 `std::system_error` 默认构造差异此前已移除）；库 `error/**` 不改。

1. **`check_test_includes.py` 全仓 2 条 FAIL（functional 写域，非 error）**：`tests/cxx14/functional/functional_cxx14_decl_link_test_tu4.cpp:15` include `cxx14/functional/result_of.hpp`、`functional_cxx14_decl_link_test_tu5.cpp:15` include `cxx14/functional/reference_wrapper.hpp`（规则只允许伞头或模块聚合头）。属 functional worker 任务写域，error 模块 0 违规；已在本报告与回报 lead，请 functional owner 修正（不改该模块文件以免越界）。
2. **CMake glob 发现时序**：`tests/CMakeLists.txt` 以 GLOB 收集 `<stem>_test_*.cpp`（未用 `CONFIGURE_DEPENDS`）；新增 2-TU 辅助文件后必须重新 configure 才进入构建（本轮独立构建已 reconfigure 验证；共享 build 如未 reconfigure 可能缺测，属构建使用注意，非库缺陷）。其余模块落盘后同理。
3. **并发写域 / 新纪律**：本任务期间工作树含 concurrency/container/functional/iterator/smart_ptr/tuple/type_traits 等其它 worker 未提交改动；`error` 只依赖已提交 T0/T1（`966ce70c`）与自身源文件，`error` 测试不依赖其它模块实现；`error` 新测试与其它模块测试同台 ctest 全过（22/22 本模块，独立构建）。09:20 重启后按 lead 新规矩：本机所有编译/构建/ctest/负向/探针经 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 串行、`≤ -j2`、只写 `桌面/tmp`、不跑全量构建。
4. **GCC 6.4 路径勘误**：vendored 源实际在 `third_party/gcc-6.4/src/system_error.cc`（`src/` 下还有 `eh_ptr.cc`、`condition_variable.cc` 等），非 `src/c++11/`；已同步契约 §0/§17 与本报告；其它模块若引用同一路径请注意。
5. **1.1.9 报告索引**：`docs/验证/1.1.9/README.md` 由 lead 收口回填本模块行与全量/三机数字；本报告不修改索引。
6. **既有跨模块边界不回退**：`error`/`functional` placeholders 等 1.1.9 T0 已由 lead 提交 `966ce70c`；`-fno-exceptions` 延续 1.1.8 边界；三机/老编译器未在本机验证。
7. **MSVC x86 C4702（测试可移植性，最终提交 `85849fd7`）**：`error_linkage_odr_test`（348/368 行）与 `error_cxx14_link_odr_test`（762/782 行）在 `rethrow_exception`（`[[noreturn]]`）后写 `FAIL()`，MSVC x86 `/O2` 报 C4702→C2220；改为 `caught` 标志 + `catch (...)` 分支，语义保留；库不改；本机 g++/clang++ 严格档 2/2 PASS，x86 最终轮以三机报告为准。
8. **AppleClang/libc++（w118b-5 实机）**：`std::system_error` 无默认构造、libc++ 宿主 `std::` 对拍面小于 libstdc++；已按 §4 同步测试（删除 std 默认构造断言/对拍，保留 cxx14 默认构造与 `code().message()` 自洽断言）；本机无法执行 AppleClang，最终以 w118b-5 苹果机复跑为准。

## 9. 未执行声明与结论

- **未执行**：全仓全量 `ctest`（其它模块）、三机严格验证（GCC 4.4.7 / Clang 3.4 / MSVC）、`-fno-exceptions` 重跑（沿用 1.1.8 结论；本轮重启后未重跑）、`coverage_report.py --gate`（本轮未跑覆盖率；沿用 1.1.8 记录）、链接期 ODR 冲突负向（`run_negative_tests.py` 仅 `-c` 编译，不可表达；本轮 2-TU 为正向可观察验证）、ASan/UBSan/valgrind 全量、`-m32` 全量、GCC 6.4 实机（仅 vendored 源码参考）；由 lead 收口/三机矩阵统一执行。
- **结论**：**P0 = 1（已修：枚举模板构造默认实参约束；净 +38 行）**、**P1 = 0**、**P2 = 3**（2-TU 证据、3 负向、契约/报告同步）；B 边界 3 项（B1 新、B2 既有不重开、B3 新），C 4 项沿用 1.1.8，TLS 0 新增；测试（重启后新目录实测）：C++98 unit 111/111 + regression 1/1、C++14 cxx14 28/28、integration 9/9、负向 26/26（g++/clang++ 严格档）；独立 Ninja ctest 22/22 PASS；契约 5/5、纯度 16/16、许可 bad=0、分层/平台 PASS、`git diff --check` rc=0；`error` 模块 1.1.6/1.1.7/1.1.8 结论不回退。AppleClang/libc++ 差异（`std::system_error` 无默认构造）已按 w118b-5 反馈同步修复（877 行 / 87 `static_assert` / 134 gtest 断言；本机 g++/clang++ 5/5 PASS，苹果机待 w118b-5 复跑）。未 commit、未切分支、未 push、未触碰其它模块写域；等待 lead 汇总/三机验证与索引收口。
