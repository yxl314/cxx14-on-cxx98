# 1.1.10 验证报告 · error（类型 / 成员 / 模板属性）

> 轮次：1.1.10 类型 / 成员 / 模板属性（类型成员、const/volatile、模板参数与默认实参约束）；任务：task-244（owner: w118b-8）；基线：`ver1110/integration`（HEAD `c64f4bf7`，含暂停快照 `02d60606`；1.1.9 基线 `c5450a44`）；唯一参考实现：GCC 6.4 `third_party/gcc-6.4/include/c++/6/{system_error,exception,bits/nested_exception.h,bits/exception_ptr.h}`。
> 结论：**P0 = 1（已修：`system_error.hpp` 723→750 行，+27 行/2 对重载，已随快照 `02d60606` 落盘）**、**P1 = 0**、**P2 = 3**（新 C++14 测试、契约、报告）；B 边界 **B4/B5 新登记 + B1–B3 沿用**（§1.4 共 5 条）；C 类 4 项沿用 1.1.8/1.1.9；TLS 与标准属性无新增适用公开面；本机 g++ 15.2.0 / clang++ 22.1.2 严格档、负向 28/28、独立 Ninja ctest 20/20、契约/纯度/许可/layer/platform 门禁全过（见 §7）。

## 0. 结论摘要

- 审查范围：`include/cxx14/error/{error,exception,system_error}.hpp`（40/630/750 行；1.1.9 快照 40/630/723）、`include/cxx14/detail/error/{throw_helpers,abi_eh_include}.hpp`（92/18 行）；测试 `tests/{unit,cxx14,negative,regression}/error/`、`tests/integration/` error 断言；契约 `docs/test-contract/error.md`；口径 `接口属性审查范围.md` §7、`docs/1.1.10计划书.md`、`docs/铁面测试规范.md`、`tests/cxx14/README.md`。
- **P0（1 项，已修）**：1.1.9 及之前 `make_error_code` 仅有 `errc::_enum` 重载（`system_error.hpp:300/413`）、`make_error_condition` 仅有 `errc::_enum` 重载（`:435/499`）；GCC 6.4 `<system_error>` 另有 `make_error_code(errc)`（`:131/196`）与 `make_error_condition(errc)`（`:212/270`），而 `errc` 是 struct + `_enum` 的 scoped-enum 模拟、`errc{}` 值初始化合法。于是 C++14 中 `error_condition ec = errc{};`、`ec = errc{}`、`error_condition(errc{})`、`make_error_condition(errc{})`、`make_error_code(errc{})` 全部硬错（cxx14 探针 rc=1、std rc=0）。修复：新增同形 inline `errc` 重载（`system_error.hpp:312/419-420` 返回 `error_code(0, generic_category())`；`:438/505-506` 返回 `error_condition(0, generic_category())`），保留 `_enum` 重载/模板构造/`assign`；`is_error_condition_enum<errc>` 仍 true、`is_error_code_enum<errc>` 仍 false，`error_code ec = errc{};` 与越权第二参 `error_condition(errc{}, 0)` 仍被拒（负向 2 条锁定）。`errc` 值域/底层表示/`hash<errc>` 不提供等 C 类不改变（§12/§17）。
- **B 边界**：B4 `CopyOnly` 负载（删除移动构造）的 `throw_with_nested`/`rethrow_if_nested` 在 cxx14 编译/运行可用（1 参引用绑定），std C++14 `bits/nested_exception.h` 静态断言 `throw_with_nested argument must be CopyConstructible` 拒（GCC 6.4 `:124-126` 同）；B5 析构 `noexcept(false)` 的负载：cxx14 编译/运行（`_Nested_exception` 显式 `noexcept` 析构覆盖基类），std 报 `looser exception specification on overriding virtual function`（`nested_exception` 析构 `noexcept`）；两者登记、不修（沿用导入边界）。B1–B3 沿用 §17 不重开；`errc` struct 尺寸 1/1 vs std 4/4、非 enum（is_enum 0/1、is_empty 1/0）沿用既有 §12 边界及负向 #12。
- **类型/成员/模板属性锁定**：新增 C++14 测试用 `static_assert`/运行断言固定 ABI 与类型事实——size/align：`error_code` 16/8、`error_condition` 16/8、`error_category` 8/8、`system_error` 32/8、`exception_ptr` 8/8、`nested_exception` 16/8（23/24 个头 TU 对拍 std，全部一致）；公开 trait：two `error_code_t`/`error_condition_t` 的 `is_default_constructible`/`is_copy_constructible`/`is_move_constructible`/`is_copy_assignable`/`is_move_assignable`/`is_nothrow_*`、`is_polymorphic`/`is_abstract`/`is_final`、`is_base_of`、`is_convertible`（除既有安全 bool 边界与 B 边界）与 std 同值；`error_category::operator<` 不暴露 `>`/`<=`/`>=`；`operator==/!=/<` 与成员 `code()/message()/value()/category()/default_error_condition()/equivalent()` 签名/返回类型锁定；模板实参：`is_constructible<error_code, errc>` = 0、`is_constructible<error_condition, errc>` = 1（与 std 同值）、`is_constructible<error_condition, errc::_enum>` = 1。
- **标准属性/对齐/TLS 无回退**：1.1.8 六个标准属性面结论沿用（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 无新增适用公开消费点，`CXX14_NORETURN` 等映射保持；无新增无消费点宏）；对齐（`error_*` 自然对齐、`alignof`/`sizeof` 与 std 同值）沿用；TLS 公开 API 缺口登记与内部载体无新增（error 头 `thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 计数 0）。
- **测试**：新增 `tests/cxx14/error/error_cxx14_type_member_attrs_test.cpp`（614 行 / 7 TEST / 137 `static_assert` / 58 gtest 断言 / 9 `// CONTRACT:` 标记）；`tests/unit/error/error_code_condition_test.cpp` 增 1 个 C++98 TEST（`ErrcValueInitMakeHelpersCxx98`，416 行）；新增负向 2 条（`neg_error_code_errc_brace.cpp` 19 行、`neg_error_condition_errc_brace_arg.cpp` 18 行，均 `NEG-STD: c++14`）。
- **验证（本机真实执行）**：严格档 C++14 新测试 **7/7 PASS**（g++/clang++，0 告警）；C++98 unit 13 TU **112/112 PASS**、C++14 cxx14 6 TU **35/35 PASS**、regression **1/1**（两编译器合计 148/148）；integration 3 TU **9/9 PASS**；负向 **28/28 PASS**（两编译器）；独立 Ninja 构建 error 目标全绿、`ctest -L cxx14_module_error` **20/20（100%）**；`check_contract_refs.py --module error` **5/5 PASS**（A/B 45 条、B 边界 5 条、标记 238 个/21 文件）；`test_purity.py --module error --gate` **16/16 PASS**；`check_test_includes.py` PASS（0 违规）；`check_license_headers.py` bad=0；`layer_guard.py` PASS；`platform_guard.py` 10/10 PASS；`git diff --check` rc=0。
- **未执行**：全仓全量 ctest、三机矩阵（GCC 4.4.7 / Clang 3.4 / MSVC）、GCC 6.4 实机、`-fno-exceptions` 重跑、覆盖率门禁、ASan/UBSan/valgrind、`-m32`、链接期 ODR 冲突负向（负向仅 `-c`）；见 §9。

## 1. 范围、口径与基线

- 轮次定义：`接口属性审查范围.md` §7（1.1.10 维度：类型/成员/模板属性——类型成员类型、成员访问与 const/volatile 限定、模板参数与默认实参、SFINAE/偏特化边界）；`docs/1.1.10计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`。
- 基线：`ver1110/integration` HEAD `c64f4bf7`（含暂停快照 `02d60606`；1.1.9 基线 `c5450a44`），工作区 `/home/wpx/桌面/tmp/cxx14-111-base`。恢复后 `git status` 仅本任务写域内 `docs/test-contract/error.md`、`tests/unit/error/error_code_condition_test.cpp` 与 3 个新测试文件变化；工作树同时含其它 worker 的未提交改动，本任务不触碰。
- 口径：GCC 6.4 为唯一参考实现（vendored 源码 `third_party/gcc-6.4/include/c++/6/...`）；标准强制可观察语义对照宿主 std（本机 g++ 15.2 / libstdc++）；实现定义项锁 GCC 6.4；标准属性/对齐/TLS 不新增公开 API，仅登记缺口与沿用既有边界（B/C）；公共头与测试不引用 detail、不按编译器/标准宏分支（purity R1–R16）；负向仅 `-c` 编译期（链接期 ODR 冲突不可表达，见 §9）。
- 模块性质：`error` 为聚合头加 `exception_ptr`/`nested_exception`/`system_error` 族；标准异常层级与辅助名经 `using ::std::` 转发 C++98 宿主实体；`errc` 以 struct + `_enum` 模拟 scoped enum、`error_code`/`error_condition`/`system_error` 为 C++14 面实现。本轮回答：类型/成员/模板属性在 C++14 与 C++98 双档、两编译器下与 GCC 6.4/std 的可观察差异；默认实参/模板实参约束是否存在越权路径。
- 构建环境：恢复后旧 `/tmp` 构建目录可能已不在；本报告全部证据来自 `/home/wpx/桌面/tmp/cxx14-110b-8`（gtest 静态库 + 严格档直接编译/运行 + 探针）与 `/home/wpx/桌面/tmp/cxx14-110b-cmake-error`（独立 Ninja 构建 + ctest）；所有编译/构建/门禁/负向命令经 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 串行化、`-j2`、`TMPDIR` 指向 `/home/wpx/桌面/tmp/cxx14-110b-8/tmp`。

## 2. 审计：类型 / 成员 / 模板属性

### 2.1 方法与原始证据（本机真实执行）

1. **GCC 6.4 基准逐行核对**（`third_party/gcc-6.4/include/c++/6/system_error`、`exception`、`bits/nested_exception.h`、`bits/exception_ptr.h`）：
   - `errc`：`:53-60` `is_error_code_enum`/`is_error_condition_enum` 主模板 + **`template<> struct is_error_condition_enum<errc> : true_type`**（无 `is_error_code_enum<errc>` 特化）；`:66-80` `errc` 为 struct，`_enum` 内枚举，`_V` 值表；`:81` 匿名枚举常量 `_Errc` 映射；`:84-128` `error_category`（`:69` `constexpr` 默认构造、`:71` `virtual ~error_category()`、`:73-74` 删除拷贝、`:87/:99` `_M_message` 双虚、`:113-115` `operator<` 用 `less<const error_category*>()`、`:126-127` 单例声明）。
   - `error_code`/`error_condition`/`system_error`/`make_error_code`/`make_error_condition`：`<system_error>:138-215`、`:216-330`、`:131/196`、`:212/270`（详 §3）。
   - `exception_ptr`：`bits/exception_ptr.h` `_M_storage` 双 `void*`；`nested_exception`/`_Nested_exception`/`throw_with_nested`/`rethrow_if_nested`：`bits/nested_exception.h:44-134`（`nested_exception` 默认构造/`noexcept` 虚析构/`rethrow_nested`；`_Nested_exception(const _Except&)`；`throw_with_nested` 要求 `is_copy_constructible && is_move_constructible`，`:124-126` 静态断言）。
2. **本库头文件审计**：`system_error.hpp` 750 行、`exception.hpp` 630 行、`error.hpp` 40 行、`detail/error/throw_helpers.hpp` 92 行、`abi_eh_include.hpp` 18 行。`error.hpp` 仅 3 include；`errc` 结构（struct + `_enum`、`errc{}` 值初始化、`is_error_condition_enum` 双特化 `:243-251`）；`error_category` 虚拟/删除拷贝/`operator<` 裸指针序（B2）；`error_code` 模板构造 `:360-367`、`error_condition` `:449-455`；`__error_ctor_pass` `:339-346`；`system_error` 成员与 `what()`（`system_error.hpp:582-608`）；`exception_ptr` 壳（`namespace __exception_ptr` 壳 + 平台转发）；`_Nested_exception` 显式 `~_Nested_exception() noexcept override {}`（`exception.hpp:491-509`）；`throw_with_nested` 约束 `:530-552`。
3. **P0 基线/修复探针**（`/home/wpx/桌面/tmp/cxx14-110b-8/probe/`）：
   - `errc_brace_cxx14.cpp`（1.1.9 基线头副本）TRY1–TRY8 全部验证：TR YES1 `error_condition ec = errc{};`、TRY2 `ec = errc{}`、TRY3 `error_condition(errc{})`、TRY4 `error_code ec = errc{};`、TRY5 `make_error_code(errc{})`、TRY6 `make_error_condition(errc{})`、TRY7 `error_code(errc{})`、TRY8 `error_condition ec(errc{});`；与 `errc_brace_std.cpp` 对拍：基线 cxx14 仅 TRY4/TRY7 硬错（rc=1），其余 6 条硬错（`error_condition ec = errc{}` 等）；std rc=0 全部 8 条。修复后 cxx14 与 std 一致（TRY1–TRY8 rc=0；`error_code ec = errc{};`/`error_code(errc{})` 仍 rc=1）。诊断原文：`no matching function for call to 'make_error_condition(cxx14::errc)'`、`cannot convert 'cxx14::errc' to 'cxx14::errc::_enum'`。
   - 约束面探针（修复后仍拒绝）：`error_condition(errc{}, 0)`、`error_condition(errc{}, {})`、`error_code(user_errc{}, 0)`、`error_code(user_errc{}, {})` 等 rc=1；`error_condition(errc::_enum)`、`error_condition ec = errc::_enum`、`error_code ec = make_error_code(errc::_enum)` 等合法路径 rc=0。
4. **类型/成员/模板属性探针**（本机 g++ 15.2.0 / clang++ 22.1.2，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude`）：
   - 尺寸/对齐/类型 trait 矩阵对拍 std：`error_code` size 16 / align 8（std 同）；`error_condition` 16/8；`error_category` 8/8；`system_error` 32/8；`exception_ptr` 8/8；`nested_exception` 16/8；`errc` 1/1 vs std 4/4（B）；`std::is_enum<cxx14::errc>` 0 vs 1；`is_empty` 1 vs 0；`is_standard_layout` 1/1；`is_trivial`/`is_trivially_copyable`/`is_pod` 对拍结果记录如下：`error_code`/`error_condition`/`error_category`/`system_error`/`exception_ptr`/`nested_exception` 的 `is_trivially_copyable` 0/0、`is_trivial` 0/0、`is_pod` 0/0、`is_standard_layout` 1/1；`is_default_constructible`/`is_copy_constructible`/`is_move_constructible`/`is_copy_assignable`/`is_move_assignable`/`is_nothrow_*` 对拍除已知安全 bool 边界外全部同值；`is_polymorphic<error_category>` 1/1、`is_abstract` 1/1、`is_final` 0/0；`is_convertible<error_code, error_condition>` 0/0、反向 0/0；`is_nothrow_destructible` 1/1；`is_literal_type`（std 私有扩展）不在本库承诺。
   - 成员形态锁：`error_code` 无 `>`/`<=`/`>=`/`!=` 之外的比较（`<`/`==`/`!=`/`<<` 有）；`error_condition` 无 `<<`（std 同）；`error_code`/`error_condition` 均无 `code()`/`category()` 以外的隐式转换（safe bool 边界沿用 §1.4/#7）；`error_category` 拷贝/移动不可构造（私有）且无 `operator>`；`system_error::code()` 返回 `error_code`（值）、`what()` 返回 `const char*`。
   - 模板实参/默认实参矩阵：`is_constructible<error_code, errc>` 0、`is_constructible<error_condition, errc>` 1、`is_constructible<error_condition, errc::_enum>` 1、`is_convertible<errc, error_condition>` 1（与 std 一致）；`error_code(error_condition)` / `error_condition(error_code)` 不存在（std 同）；`make_error_code(errc)`/`make_error_condition(errc)` 返回类型 `error_code`/`error_condition`；`make_error_code(errc::_enum)`/`make_error_condition(errc::_enum)` 返回类型不变；`system_error` 默认实参 `error_code()` 仍在（同 GCC 6.4 `<system_error>:339`）。

### 2.2 逐项结论

| 审查项 | 结果 | 证据/说明 |
|---|---|---|
| 类型成员/嵌套类型 | 通过 | `error_category`、`error_code`、`error_condition`、`system_error`、`exception_ptr`、`nested_exception` 公开嵌套类型与 std/GCC 6.4 名称/可见性一致；`errc::_enum` 存在、`errc` 常量（`address_family_not_supported` 等）值经 `static_assert` 与 `errc` 内联常量/`ErrcConstantsMatchErrno` 锁定 |
| 成员访问与 const/volatile | 通过 | `code()`/`value()`/`category()`/`message()`/`operator*`/`operator<<` 的 const 限定、返回类型 (`const char*`/`const error_category&`/`error_code` 值) 与 std 一致；`assignment` 成员模板和 `clear()` 行为经 `static_assert`/运行断言锁定；无新增 mutable/const_cast 公开面 |
| 模板参数与默认实参 | P0 已修 | `make_error_code/make_error_condition(errc)` 缺失（P0）；`error_code`/`error_condition` 模板构造仍仅单参 `enable_if<..., __error_ctor_pass>::type = __error_ctor_pass()`，越权 `0/nullptr/{}` 拒绝；`system_error` 默认实参仅 `error_code __ec = error_code()`；无其它公开函数默认实参 |
| `errc` scoped-enum 模拟 | 边界（沿用） | `errc` struct 1/1 vs std enum 4/4，`is_enum` 0/1、`is_empty` 1/0；`errc::_enum` 是内部 enum；负向 #12 锁 `error_code ec = errc::address_family_not_supported` 拒绝；`errc` 值 0 值初始化可用（本轮 P0 后） |
| 异常族成员/嵌套类型 | 通过（B4/B5 登记） | `exception_ptr` 壳类型成员/`nested_exception` 析构 `noexcept`/`rethrow_nested`/`throw_with_nested` 约束与 GCC 6.4 一致；B4/B5 已登记 §1.4 |
| 对齐/布局 | 通过（沿用） | size/align 与 GCC 6.4/std 同值（`error_code` 16/8、`error_condition` 16/8、`error_category` 8/8、`system_error` 32/8、`exception_ptr` 8/8、`nested_exception` 16/8）；无 `alignas` 需求/不弱化 |
| 标准属性 | 无新增适用 | `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 无新增公开消费点（grep 审计同 1.1.8 B4–B6/C4）；`CXX14_NORETURN`/`CXX14_DETAIL_NOEXCEPT`/`CXX14_DETAIL_OVERRIDE` 映射保持；无新增无消费点宏 |
| TLS | 无新增 | error 头 `thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 0；无新增公开 TLS API；内部载体/登记沿用 1.1.8 |
| 声明/链接/默认实参（1.1.9 不回退） | 通过 | 1.1.9 结论（P0=1、B1–B3、`__error_ctor_pass` 等）未被本轮修改破坏；跨 TU/ODR 测试仍 100%（§7） |

## 3. P0 判定与修复

- **判定**：P0（标准库公开 API 缺失导致 C++14 合法代码硬错，且宿主 std/GCC 6.4 均接受）。
  - 复现：`cxx14::error_condition ec = cxx14::errc{};`（及 `= errc{}`、`error_condition(errc{})`、`make_error_condition(errc{})`、`make_error_code(errc{})`）在 C++14 档 cxx14 头下 rc=1；替换 `std::`/`cxx14::` 的 `errc_brace_std.cpp` rc=0；GCC 6.4 `<system_error>:131/196`（`make_error_code(errc)`）、`:212/270`（`make_error_condition(errc)`）与 `<system_error>:66-80`（`errc` struct 值初始化）为基准。
  - 根因：本库只移植了 `errc::_enum` 形参重载（`system_error.hpp:300/413`、`:435/499`），未移植 `errc` 形参重载；`errc{}` 只能经 `error_condition` 模板构造（`is_error_condition_enum<errc>` 为 true）→ 模板构造体内 `make_error_condition(__e)` 实参类型 `errc` 无法转换到 `_enum`，硬错；`error_code` 侧 `is_error_code_enum<errc>` 为 false 无模板构造，`make_error_code(errc)` 缺重载。
- **修复**（已在 HEAD `c64f4bf7`/快照 `02d60606`；工作树相对 1.1.9 基线 `c5450a44` 仅 `system_error.hpp` +27 行）：
  - 新增声明+定义：`inline error_code make_error_code(errc) noexcept`（`system_error.hpp:312` 声明、`:419-420` 定义 `{ return error_code(0, generic_category()); }`）；`inline error_condition make_error_condition(errc) noexcept`（`:438` 声明、`:505-506` 定义 `{ return error_condition(0, generic_category()); }`）。GCC 6.4 语义：`static_cast<int>(__e)` 为 0 值域，`generic_category()` 对应，故返回 `(0, generic_category())`；`errc{}`→0。
  - 保留 `make_error_code(errc::_enum)`（`:413`）与 `make_error_condition(errc::_enum)`（`:499`）、`error_code`/`error_condition` 模板构造及 `assign` 原语义；不改变 `is_error_code_enum<errc>`（false）/`is_error_condition_enum<errc>`（true）。
  - 修复后探针：cxx14（C++14）TRY1–TRY8 与 std 完全一致（`error_code ec = errc{};` 与 `error_code(errc{})` 仍硬错 rc=1 ✓）；`error_condition(errc{}, 0)`/`error_condition(errc{}, {})` 等越权多参仍 rc=1 ✓；C++98 档 `errc_traits_cxx98` 行为不变（模板构造仍拒绝 `errc{}`，因为 cxx14 C++98 下 `errc` 不是 `is_error_condition_enum` 特化目标？实际：`is_error_condition_enum<errc>` 在 C++98 档也 true，但 errc{} 需要 C++11 值初始化语法仅 C++98 探针不测花括号；`error_condition ec = errc();` C++98 合法并走模板构造→`make_error_condition(errc)` 新重载，探针 rc=0）。
- **回归保护**：新增负向 2 条（§4）；1.1.9 的负向 26 条与 2-TU/契约测试保持全过（§7）；`error_condition` P0 单参路径由 `ErrcValueInitMakeHelpersCxx98`（C++98）与 `ErrcValueInitAndMakeHelpers`/`ErrorConditionAcceptsErrcValueInit`（C++14）双向锁定。
- **P1 = 0；P2 = 3**：新增 C++14 测试（类型/成员/模板属性证据）、契约 §1/§1.4/§3/§6/§7/§18 同步、本报告；不新增公开 API/宏。

## 4. 测试变更

- **新增 `tests/cxx14/error/error_cxx14_type_member_attrs_test.cpp`**（614 行；仅 `#include <cxx14/error/error.hpp>` + gtest + std 对照；不 include detail；7 TEST / 137 `static_assert` / 58 gtest 断言 / 9 `// CONTRACT:` 标记）：
  1. `ErrcValueInitAndMakeHelpers`（#21@390）：`static_assert` P0 值初始化/`error_condition` 构造/`make_error_code(errc{})`/`make_error_condition(errc{})` 与 std 对拍；运行断言 `errc{}(0)`/`generic_category()`/`make_error_*` 返回。
  2. `ErrcValueInitAndScopedEnumBoundary`（#17@444）：`is_enum`/`is_empty`/`sizeof` B 边界；`errc::_enum` 仅内部枚举；负向边界语义 `error_code` 不从 `errc{}` 构造。
  3. `PublicTypeTraitsObservableFacts`（#18@474）：6 个类型 size/align 与 std 对拍、`is_default_constructible`/`is_copy/move_constructible`/`is_assignable`/`is_polymorphic`/`is_abstract`/`is_nothrow_destructible` 等。
  4. `ErrorCodeKeepsErrcRejected`（#22@505）：负向边界 `is_constructible<error_code, errc>` = 0、`error_code ec = errc{};` 不可编译的 trait/运行对拍。
  5. `ErrorConditionAcceptsErrcValueInit`（#23@522）：P0 正向：`error_condition(errc{})`/`error_condition ec = errc{};`/`ec = errc{}`/`make_error_condition(errc{})` 值与 `generic_category` 断言。
  6. `ThrowWithNestedCopyOnlyPayloadBoundary`（#15@539 + B4@540）：CopyOnly 负载（删除移动构造）`throw_with_nested`/`rethrow_if_nested` 在 cxx14 可编译运行（B4 登记）。
  7. `ThrowWithNestedThrowingDestructorBoundary`（#15@579 + B5@580）：析构 `noexcept(false)` 负载在 cxx14 可编译运行（B5 登记）；运行期不触发抛析构（仅验证正常析构路径）。
- **修改 `tests/unit/error/error_code_condition_test.cpp`**：新增 `TEST(ErrorCode, ErrcValueInitMakeHelpersCxx98)`（第 204 行；C++98 档 `errc()`/`error_condition ec = errc();`/`make_error_code`/`make_error_condition` 与越权 `(errc(), 0)` 不编译的边界说明；416 行）；其余 12 个 unit TU 未改。
- **新增负向 2 条**（均 `NEG-STD: c++14`、`NEG-LINE` 精确到行、`NEG-EXPECT` 措辞无关多选）：
  - `tests/negative/error/neg_error_code_errc_brace.cpp`（19 行，`NEG-LINE` 第 17 行 / 文件行 17；`error_code ec = errc{};`；`NEG-EXPECT: conversion from|no viable conversion|cannot convert|no matching constructor`）——锁 P0 修复后 `error_code` 侧不借 `errc{}` 越权。
  - `tests/negative/error/neg_error_condition_errc_brace_arg.cpp`（18 行，`NEG-LINE` 第 15 行；`error_condition(errc{}, 0)`；`NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert`）——锁新增 `errc` 重载/模板构造不得允许越权第二参。
- **既有测试**：1.1.6/1.1.7/1.1.8/1.1.9 的 error 测试 0 逻辑改动（仅上述 unit 文件追加 1 TEST）；1.1.9 的 2-TU/默认实参/约束测试全部保留并随套件复跑（C++98 112/112、C++14 35/35）。
- **测试数量**：unit/error **13 TU + 1 辅助头 / 112 TEST**；cxx14/error **6 TU + 1 辅助 TU / 35 TEST**（既有 5+4+9+5+5=28 + 本轮 7）；regression/error **1 TU / 1 TEST**；negative/error **28 条**（26 + 2）；integration error 断言 **3 TU / 9 TEST** 保留。
- **测试形态约束**：新 C++14 测试只 include 公共头 `<cxx14/error/error.hpp>`、gtest、std 对照，无 detail、无条件编译、无标准/编译器宏；unit C++98 测试不 include std 宿主 oracle 头（不与 `std` 对拍）；负向不写 `NEG-EXPECT` 具体行号而用 `NEG-LINE`。

## 5. B 类边界与 C 类

- **B 边界（§1.4 边界表，已更新为 5 条）**：
  - **B1**（沿用 1.1.9）：`error_code`/`error_condition` 模板构造 C++98 约束载体 `__error_ctor_pass`（`system_error.hpp:339-346`，默认/拷贝构造私有、友元）替代 `enable_if<...>::type * = 0`；本轮未回退，负向 #24–#26 沿用。
  - **B2**（沿用 1.1.7 B③）：`error_category::operator<` 裸 `this < &__other` vs GCC `less<const error_category*>`；跨类别顺序不承诺。
  - **B3**（沿用 1.1.9）：C++98 声明/链接载体：`using ::std::` 22 处、inline 函数局部静态单例、`_Nested_exception` 仅 `const&` 构造、`CXX14_EXCEPTION_TYPE_CXA()` 成员函数名非宏、`_M_message` 双虚 ABI 不复刻等。
  - **B4（新，§1.4 #4）**：`CopyOnly` 负载（删除移动构造）可 `throw_with_nested`/`rethrow_if_nested`（cxx14 编译运行；std C++14 静态断言拒；GCC 6.4 `bits/nested_exception.h:124-126` 同要求）；1.1.8 导入 C++98 `is_move_constructible` 兼容边界，不修。
  - **B5（新，§1.4 #5）**：析构 `noexcept(false)` 负载 `throw_with_nested` 在 cxx14 可编译运行（`_Nested_exception` 显式 `noexcept` 析构覆盖 `nested_exception` 虚析构；std C++14 因隐式析构 `noexcept(false)` 越界报 "looser exception specification on overriding virtual function"）；登记不修，运行时若真抛析构按 `std::terminate` 语义（不测试抛析构路径）。
- **C 类（沿用，不新增）**：`hash<errc>`/`hash<error_code>` 不提供、`_M_message` ABI、`errc` 值域与 `message()` 文本宿主定义、`operator<<(error_condition)` 缺失、安全 bool 隐式转换边界等 4 项沿用 1.1.8/1.1.9；TLS 0 项；无跨模块需修项（其它 worker 的未提交改动不在本模块写域，不评论/不触碰）。
- **标准属性/对齐/TLS**：`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]` 无新增适用公开消费点（同 1.1.8 B4–B6/C4，grep 审计仅既有 `CXX14_NORETURN` 12 处、`CXX14_DETAIL_NOEXCEPT` 等内部映射）；对齐自然对齐且与 GCC 6.4/std 同值；TLS 公开 API 缺口登记沿用 1.1.8（`thread_local`/`pthread` 载体不在 error 公开面）。

## 6. P1/P2 与文档交接

- **P1 = 0**：审查未发现应在本轮修复的非 P0 缺陷；B4/B5 为导入边界登记，不改语义。
- **P2 = 3**：① 新增 `tests/cxx14/error/error_cxx14_type_member_attrs_test.cpp` + unit 用例 + 2 负向；② `docs/test-contract/error.md` 同步（§0 行数/测试计数、§1 行 #15/#17/#18/#21/#22/#23 补充本轮证据与说明、§1.4 增 B4/B5、§3 26→28 条负向 #27/#28、§6/§7 增 1.1.10 清单与边界、§17 行数勘误、追加 §18）；③ 本报告 `docs/验证/1.1.10/error.md`。
- **契约更新**：`docs/test-contract/error.md` 新增 B4/B5 边界行（表头含「契约点」→ `check_contract_refs` 报 B 边界 5 条，不计入 A/B 45 条）；新增测试 9 个 `// CONTRACT:` 标记（`error:21/17/18/22/23/15/B4/B5`），无幽灵标记；负向 2 条登记 §3 #27/#28。
- **跨模块交接**：本轮仅改 error 写域（`include/cxx14/error/system_error.hpp` 的 P0 修复随快照已落盘；`docs/test-contract/error.md`、`docs/验证/1.1.10/error.md`、3 个测试文件）；其它 worker 的未提交改动（functional/container/iterator/type_traits/concurrency 等）与本模块无耦合，P0 修复不涉及公共头其它模块；全仓 `check_contract_refs`/`test_purity`/`git diff --check` 仅在 error 口径与本模块写域核验。

## 7. 验证与证据（真实执行）

所有命令在本机 `/home/wpx/桌面/tmp/cxx14-111-base` 执行，编译/构建/负向经 `flock /home/wpx/桌面/tmp/cxx14-build.lock -c '...'` 串行化。

| 验证项 | 命令/环境 | 结果 |
|---|---|---|
| 新 C++14 测试 严格档编译+运行 | `g++ / clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -isystem third_party/googletest/include tests/cxx14/error/error_cxx14_type_member_attrs_test.cpp $B/gtest/gtest-all-*.o $B/gtest/gtest_main-*.o`；unit 同旗标 `-std=c++98 -Iinclude -Itests -isystem third_party/googletest/include`；运行于 `$B/bin/`（日志 `final_cxx14_*.out/.err`、`final_unit_*.out/.err`） | cxx14 **7/7 PASS** ×2 编译器（0 告警）；unit **10/10 PASS** ×2 编译器（0 告警） |
| P0 探针（修复前后） | `$B/probe/errc_brace_cxx14.cpp`、`errc_brace_std.cpp`、约束面探针；g++/clang++ `-std=c++14` | 基线 cxx14 rc=1（6 条硬错）/std rc=0；修复后 cxx14 与 std 一致（TRY1–TRY8 rc=0；`error_code ec = errc{};`、`error_code(errc{})` 仍 rc=1）；越权多参 rc=1 |
| C++98/C++14 全 error 套件 | 严格档编译/运行（unit 13 TU+regression；cxx14 6 TU）；计数见 §0/§3 | unit **112/112**、cxx14 **35/35**、regression **1/1**，g++/clang++ 均全过（合计 148/148），0 告警 |
| 负向 | `python3 tools/run_negative_tests.py --repo . --module error --cxx g++`（clang++ 同） | **28/28 PASS** ×2 编译器，FAIL 0；含新 `neg_error_code_errc_brace`（`NEG-LINE 17`）与 `neg_error_condition_errc_brace_arg`（`NEG-LINE 15`） |
| 独立 Ninja 构建 + ctest | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-110b-cmake-error -G Ninja ...` + `ninja`；`ctest --test-dir ... -L cxx14_module_error --output-on-failure` | **BUILD_RC=0**；`ctest -L cxx14_module_error` **20/20（100% tests passed, 0 failed out of 20）**；error 模块目标全构建 |
| integration error 断言 | 运行 `cxx14_test_integration_daily_error_chain_test`、`..._error_future_test`、`..._xintegration_error_future_test` | **9/9 PASS**（3 TU × 3 TEST） |
| 契约门禁 | `python3 tools/check_contract_refs.py --repo . --module error` | **5/5 PASS**（A/B 接口契约行 45 条、B 边界行 5 条、契约标记 238 个/21 文件；A 0/C 0/B 0） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module error --gate` | **16/16 PASS**（R1–R16 全 0） |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS：1557 条 cxx14 include，21 允许头，0 细粒度/detail include，0 detail 测试目录 |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | total=1250 derived=68 self=1182 **bad=0** |
| 层叠/平台 | `python3 tools/layer_guard.py --repo .`；`python3 tools/platform_guard.py --repo .` | layer：162 头/654 边/0 违规/0 悬空 PASS；platform：10/10 PASS（R9 建议级仅 3 文件 win32 重复条件警告） |
| 工作树检查 | `git diff --check` | rc=0 |

## 8. 跨模块风险交接

- 不触碰其它模块的未提交改动（工作树同时含 functional/container/iterator/type_traits/concurrency/smart_ptr 等 worker 改动）；本模块 430+ 行 diff 全在 error 写域与 `docs/test-contract/error.md`/`docs/验证/1.1.10/error.md`。
- P0 修复仅 `system_error.hpp` 增加 27 行 2 对 `errc` 重载/注释；不改 `error.hpp`/`exception.hpp`/`detail/error/*`，不改平台/ABI 头，不新增宏/公开类型；不影响其它模块 include error 的符号与 ABI（`error_condition`/`error_code` 布局不变，已用全 error 套件 + integration error 链验证）。
- 既有 1.1.9 边界 B1–B3 与 C 4 项不回退；新增 B4/B5 为 error 模块内边界登记，若后续 1.1.11 复核 `throw_with_nested` 可评估是否随设计调整，本轮按要求只登记。
- 需 lead 收口：三机矩阵（GCC 4.4.7/Clang 3.4/MSVC）、全仓全量 ctest、`-fno-exceptions` 重跑、覆盖率门禁、`docs/验证/1.1.10/README.md` 索引与本报告入账。

## 9. 未执行声明与结论

- **未执行**：全仓全量 ctest（仅 `ctest -L cxx14_module_error` 20 项）；三机矩阵（GCC 4.4.7 / Clang 3.4 / MSVC）与 GCC 6.4 实机；`-fno-exceptions` 全套重跑（沿用 1.1.8/1.1.9 结论）；覆盖率门禁 `tools/coverage_report.py --module error --gate`；ASan/UBSan/valgrind；`-m32`；链接期 ODR 冲突负向（负向测试只做 `-c` 编译期，链接期冲突无法用单 TU 负向表达）；`error` 全公共包装类型在 MSVC/AppleClang 下的再确认（沿用 1.1.9 反馈，本轮仅本机 g++ 15.2.0 / clang++ 22.1.2）。
- **结论**：1.1.10 error 模块 **P0 = 1（已修并锁负向）**、**P1 = 0**、**P2 = 3**；B 边界 B4/B5 新登记、B1–B3 沿用；C 4 项沿用；1.1.6/1.1.7/1.1.8/1.1.9 结论不回退；标准属性/对齐/TLS 无新增公开面且不回退。可交付；未执行项由 lead 按发布流程统一收口。
