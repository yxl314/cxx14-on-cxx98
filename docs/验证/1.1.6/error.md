# 1.1.6 error 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | error（`include/cxx14/error/error.hpp` 40 行聚合头、`exception.hpp` 576 行、`system_error.hpp` 675 行；内部 `detail/error/throw_helpers.hpp` 92 行、`detail/error/abi_eh_include.hpp` 18 行）；库侧本轮修改 1 文件：`include/cxx14/error/system_error.hpp` |
| 参考 | C++14 N4140 [syserr.errcat] / [syserr.errcode] / [syserr.errcondition] / [syserr.syserr] / [exception] / [propagation]；GCC 6.4 `third_party/gcc-6.4/include/c++/6/system_error:69`、`exception`、`bits/exception_ptr.h`、`bits/nested_exception.h`；宿主 libstdc++ 15 `/usr/include/c++/15/system_error:111`、`exception`、`bits/exception_ptr.h` |
| 结论 | **P0 = 1（已修）**：`error_category()` 默认构造缺 `constexpr`（`system_error.hpp:258`）；`auto`/`decltype(auto)`/尾置返回/返回类型 **0 偏离**；P1-B 新增 1 项（B-1：C++98/11 档 `constexpr` 展开为空）；P2：新增 C++14 对拍 TU、契约同步、本报告 |
| 测试 | 新增 `tests/cxx14/error/error_cxx14_constexpr_return_test.cpp`（1080 行 / 1 TU / 4 TEST / 118 条可执行 `static_assert`（源文件 120 处含 `:170`/`:715` 注释）/ 24 个契约标记）；`tests/cxx14/error/` 合计 2 TU / 9 TEST；`tests/unit/error/` 11 TU / 101 TEST；负向 16 条 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 4/4 PASS（两编译器 0 告警）；既有 cxx14 spec TU 5/5 PASS；unit error 11 TU 全部编译通过、101/101 PASS；C++98/11 头自足编译并运行 PASS；负向 16/16；contract/purity/include/license 四项门禁全 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic`；g++ 15.2.0 / clang++ 22.1.2）；GCC 6.4 仅作仓库内源码对照（`third_party/gcc-6.4/`），未在本机运行；1.1.5 报告中的五机数据不在本轮复测范围，本轮结论只基于本机真实执行的命令。

## 1. 审计口径与范围

- 审计对象：`include/cxx14/error/{error,exception,system_error}.hpp` 与 `include/cxx14/detail/error/{throw_helpers,abi_eh_include}.hpp`（公开面 3 个聚合/细头；`detail/` 不在公开面）。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准要求 `constexpr`（或实现本可常量求值）却缺失/被静默去掉；标准无 `constexpr` 而实现多标；`auto`/尾置返回类型使公开返回类型与标准/GCC 6.4 不一致；返回类型被简化/改变但不影响 ABI 或语义。
  - **P1-B**：标准无 `constexpr`，但实现依赖宿主扩展或标准档位行为，需登记边界。
  - **P2**：文档（契约/报告）与测试缺口。
- 标准与参考实现事实：
  - C++14 `[syserr.errcat.overview]/1`：`class error_category { public: constexpr error_category() noexcept; ... }`——**默认构造是 `constexpr noexcept`**；其余成员（`name()`/`message(int)`/`default_error_condition`/`equivalent`×2/比较）标准与 GCC 6.4 均无 `constexpr`。
  - GCC 6.4（`third_party/gcc-6.4/include/c++/6/system_error:69`）：`constexpr error_category() noexcept = default;`；宿主 libstdc++ 15（`/usr/include/c++/15/system_error:111`）同。
  - GCC 6.4 `bits/exception_ptr.h`、`bits/nested_exception.h`、`exception` 全文 **0 处 `constexpr`**；C++14 标准中 `error_code`/`error_condition`/`system_error`/`exception_ptr`/`nested_exception`/`current_exception`/`make_exception_ptr`/throw 助手均非 `constexpr`（均非字面类型）。
  - GCC 6.4 `experimental/system_error:55-57` 的 `is_error_code_enum_v`/`is_error_condition_enum_v` 属 experimental C++17 变量，标准 C++14 `<system_error>` 无此变量；本库 C++14 档与标准/GCC 6.4 一致（`true_type`/`false_type` 派生）。
- 属性族基线：`error_category` 有虚析构，故 `is_literal_type` 为 false（与宿主 `std::error_category` 同值）；`error_category` 抽象且拷贝私有（不可拷贝）。标准可观察的 constexpr 面只有「派生类别以 `constexpr` 构造初始化基类」这一点；本库 1.1.5 及之前缺 `constexpr`，导致标准写法编译失败，属 P0。

## 2. 规范清单与 API 矩阵

逐接口对照（行号为当前 `include/cxx14/error/` 下头文件行号；"C++14 档表达" 指 `CXX14_DETAIL_NOEXCEPT` 在 C++14 标准模式展开为 `noexcept`，C++98 档为 `throw()`，见 1.1.5 报告）：

| 接口（契约行） | C++14 标准 / GCC 6.4 形式 | 当前实现 | constexpr 适用性 | 返回类型 / auto 核对 | 结论 |
|---|---|---|---|---|---|
| `error_category()`（#19） | `constexpr error_category() noexcept`（`system_error:69`） | `system_error.hpp:258` `CXX14_DETAIL_CONSTEXPR error_category() CXX14_DETAIL_NOEXCEPT { }` | **是**（1.1.6 恢复；C++98/11 为空，B-1） | 构造；无 `auto`/尾置返回 | **P0 已修**（1.1.5 仅核 noexcept 判 A） |
| `virtual ~error_category()`（#19） | `virtual ~error_category() noexcept` | `:260` | 否 | — | 一致 |
| `name()`（#19） | `virtual const char* name() const noexcept = 0` | `:262-263` | 否 | `const char*` | 一致 |
| `message(int)`（#19） | `virtual std::string message(int) const = 0` | `:265-266` | 否（文本实现定义，B-2） | `::std::string` | 一致 |
| `default_error_condition`/`equivalent`×2（#19） | 虚函数，`noexcept` | `:268-275`；实现 `:635-645` | 否 | `error_condition` / `bool` | 一致（`system_category` 覆盖见 §7 注） |
| `operator<` / `==` / `!=`（#19） | 成员比较，`noexcept` | `:277-287`（裸指针序/地址相等） | 否 | `bool` | 一致（地址序边界沿用 1.1.5 B-2） |
| `generic_category()`/`system_category()`（#20） | `const error_category& ...() noexcept` | `:296-297`；实现 `:619-633` | 否 | `const error_category&` | 一致 |
| `error_code` 构造/成员/比较（#22/#24） | 按值类，`noexcept` | `:302-373`、`:438-492` | 否（非字面类型） | `int`/`const error_category&`/`error_condition`/`bool`；`operator<<` 返回流引用 | 一致 |
| `error_condition` 构造/成员/比较（#23/#24） | 按值类，`noexcept` | `:379-436`、`:438-492` | 否 | 同上 | 一致 |
| `make_error_code`/`make_error_condition`（#21） | `error_code`/`error_condition` 按值，`noexcept` | `:299`/`:360`、`:376`/`:435` | 否 | 按值返回 | 一致 |
| `system_error` 族（#26） | `runtime_error` 派生；`code()` 按值、`what()` `const char*` | `:497-533` | 否 | `const error_code&`/`const char*`；6 构造返回 void | 一致（`what()` 文本 B-2） |
| `exception_ptr` 族（#6/#7/#10/#13） | 按值类；`current_exception`/`make_exception_ptr` 按值、`rethrow_exception` void | `exception.hpp:153-225`、`:379-426` | 否（C++14 标准无） | `exception_ptr` 按值；`bool`/`void*` 比较；`CXX14_EXCEPTION_TYPE_CXA()` 返回 `const type_info*` | 一致（ABI 委托沿用 B-3） |
| `nested_exception` 族（#14/#15/#16） | `nested_ptr()` 按值；`throw_with_nested`/`rethrow_if_nested`/`rethrow_nested` void | `exception.hpp:428-462`、`:479-552` | 否 | `exception_ptr`/`void` | 一致 |
| `__throw_*` 族（#27） | `[[noreturn]] void` | `detail/error/throw_helpers.hpp:46-76`（7 个 + `__throw_out_of_range_fmt`） | 否 | `void` | 一致 |

补充核对：

- 三公开头 + `detail/error/` 全文检索 `auto`/`decltype` **0 处**；无尾置返回类型（`->` 仅出现在平台宏/指针成员访问）。`constexpr` 仅 `system_error.hpp:258` 一处代码（修复点）与头注释。
- 返回类型全部显式声明且与标准/GCC 6.4 一致；新 TU 以 `decltype` 成员指针、`decltype(auto)`/尾置返回类型、`auto` 接收三种调用侧形式对拍，无引用/void/代理返回错位。
- 既有 C++14 noexcept 对拍 TU 继续锁定异常规范面（`error_category` 虚函数、`exception_ptr`/`nested_exception` 全族、`system_error::what()`），本轮未改其断言。
- 负向 16 条（含 `neg_error_category_abstract`、`neg_error_code_from_errc`、`neg_error_code_to_condition`、`neg_error_condition_to_code`、`neg_error_errc_scoped_type` 等）全部保留，未跳过/弱化。

## 3. P0 判定与修复

- **P0 = 1（已修）**：`error_category()` 默认构造缺 `constexpr`。
  - 标准依据：C++14 `[syserr.errcat.overview]/1` 明确 `constexpr error_category() noexcept;`；GCC 6.4 `system_error:69` 与宿主 libstdc++ 15 `system_error:111` 均实现为 `constexpr ... = default;`。
  - 可观察后果：按标准写自定义错误类别 `struct my_cat : cxx14::error_category { constexpr my_cat() : cxx14::error_category() {} ... };` 在 `-std=c++14` 编译失败。修复前探针（`/tmp/cxx14-116-worker2/err_probe1.cpp`，旧头取自 `git show HEAD:include/cxx14/error/system_error.hpp`）：
    - g++：`error: call to non-'constexpr' function 'cxx14::error_category::error_category()' [-Winvalid-constexpr]`（指向旧 `system_error.hpp:251`）；
    - clang++：`error: constexpr constructor never produces a constant expression [-Winvalid-constexpr]`（note：`non-constexpr constructor 'error_category' cannot be used in a constant expression`）。
  - 修复：`include/cxx14/error/system_error.hpp:258` 改为 `CXX14_DETAIL_CONSTEXPR error_category() CXX14_DETAIL_NOEXCEPT { }`；`:60` 新增 `#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>`；头注释 `:37-40` 说明 1.1.6 例外与 C++98/11 边界。`CXX14_DETAIL_CONSTEXPR` 在 C++14+ 展开 `constexpr`、C++98/11 为空（`constexpr_spec.hpp`，lead 1.1.6 平台改动，本模块只消费不修改）。
  - 修复后：同一探针 g++/clang++ 均 exit 0；新 TU 中派生 `constexpr` 类别与宿主 `std::error_category` 同款写法编译通过并运行对拍。
  - 1.1.5 报告 §2.1 行 `error_category()`（旧 `:251`）已记录参考签名 `constexpr noexcept`，但当时属性族只核 noexcept 维度而判 A；1.1.6 按 constexpr 维度复核，此为标准强制缺失 → P0（非 1.1.5 误判，是属性族扩展后的新结论）。
- **`auto`/尾置返回/返回类型：0 偏离**。三头 0 处 `auto`/`decltype`/尾置返回；公开返回类型与标准/GCC 6.4 逐项一致（§2）。
- **constexpr 多标核查**：除 `error_category()` 外无任何 `constexpr` 标注（`grep -nE '\bconstexpr\b'` 仅命中注释与 `CXX14_DETAIL_CONSTEXPR` 一处）；不存在"标准无而实现多标"。

## 4. P1-B 登记

- **B-1（新增，1.1.6）**：`error_category()` 的 `constexpr` 只在 C++14+ 档生效；C++98/C++11 档 `CXX14_DETAIL_CONSTEXPR` 展开为空，保留 `throw()` 构造（`error_category()` 在 C++11 标准中亦为 `noexcept` 而非 `constexpr`）。与既有 C++98 基线边界一致；`-std=c++98`/`-std=c++11` 头自足编译通过（§6）。
- **沿用既有边界（不重复登记）**：
  - B-2：`message()`/`what()` 文本跨 CRT/OS 实现定义；`operator<` 指针序为标准 unspecified；`system_category().default_error_condition` 恒 `generic` 属本库实现定义选择（契约 §7.6）。
  - B-3：`exception_ptr`/`nested_exception` 整族经平台 ABI 委托宿主（Itanium/MSVC）；无 EH ABI 后端不提供；`make_exception_ptr` 拷贝抛出边界。
  - B-4（1.1.4/1.1.5 交叉）：safe-bool 表达、`errc` 结构体模拟 + 双特化、`exception_ptr` 扩展 `void*` 比较族与 `CXX14_EXCEPTION_TYPE_CXA` 扩展名、无显式 `&&` move 重载。
- 说明：`CXX14_DETAIL_CONSTEXPR` 为平台层既有宏（`detail/platform/compiler/constexpr_spec.hpp`），本模块不新增/不修改平台头。

## 5. P2 与测试整改

- 新增 `tests/cxx14/error/error_cxx14_constexpr_return_test.cpp`（1080 行，GLOB 自动注册，标签沿用 `cxx14_public;cxx14_std14;cxx14_module_error`）：
  - 118 条可执行 `static_assert`（源文件 120 处含 `:170`/`:715` 注释）：派生 constexpr 类别可无抛默认构造与 `noexcept` 对拍、`is_literal_type` 对拍（cxx14/std 均非字面类型）、`is_abstract`/不可拷贝对拍、trait 值对拍（`is_error_code_enum<errc>` 均 false、`is_error_condition_enum<errc>` 均 true）、返回类型与 `const` 限定对拍（category/code/condition/system_error/exception_ptr/nested/throw 助手）、`decltype` 成员指针与调用表达式、`decltype(auto)`/尾置返回类型推导、`errc` 常量 constexpr 值。
  - 4 个 TEST（24 个 `// CONTRACT: error:` 标记，覆盖 §1 行 #11–#16、#18–#27）：
    - `ErrorConstexprReturnCxx14.ConstexprCategoryParityWithStd`（#19/#20）：`constexpr` 类别构造合法性、类别默认实现（`default_error_condition`/`equivalent`/比较）与宿主 std 对拍、单例地址恒等与名称文本对拍。
    - `ErrorConstexprReturnCxx14.AutoDecltypeAutoAndTrailingReturnDeduction`（#11/#13/#14/#19/#21/#22/#23/#26）：`auto`/`decltype(auto)`/尾置返回类型接收并逐值对拍，trait 与 std 对拍。
    - `ErrorConstexprReturnCxx14.ReturnTypeRuntimeParityWithStd`（#18/#21/#22/#23/#24/#25/#26）：`error_code`/`error_condition`/`system_error`/`operator<<`/用户枚举特化与 ADL 工厂运行期对拍。
    - `ErrorConstexprReturnCxx14.ThrowHelperAndExceptionReturnBehavior`（#11–#16/#27）：`exception_ptr`/`current_exception`/`make_exception_ptr`/`nested_exception`/`throw_with_nested`/`rethrow_if_nested` 返回行为与 std 对拍、`__throw_*` 抛出类型断言。
  - 对拍口径（不比较项，避免不可移植断言）：`message()`/`what()` 文本只做本库自洽与非空断言（B-2）；`error_category::operator<` 只断言严格弱序（自反/非自反/反对称），不比对具体方向；`system_category().default_error_condition` 恒 `generic` 只断言本库侧；`exception_ptr` 扩展 `void*` 比较与 ABI 表达不跨库比较（B-3/B-4）。
  - 自检：`constexpr decltype(auto) selfcheck_ref(int&)` 与 `constexpr bool selfcheck()` + `static_assert`，证明本 TU 处于 C++14 标准模式；旧标准模式编译即失败。
  - 门禁适配：R5 恒真断言检查曾报 `EXPECT_TRUE(x == x)` 2 处；已改为「引用同一对象比较（`cat_ref == cat`）+ 不同对象比较（`cat == cat_other`）+ 单例地址恒等」，语义更强且通过门禁。
- 契约同步 `docs/test-contract/error.md`（P2 文档）：
  - §0 公开头行数 14/567/621（合计 1202）→ **40/576/675（合计 1291）**（与实际 `wc -l` 对齐，含本轮 P0 修复新增 7 行）；
  - 测试目录：`tests/unit/error/` 7 TU / 71 TEST → **11 TU + 1 共享辅助头 / 101 TEST**；新增 `tests/cxx14/error/` 2 TU / 9 TEST；
  - 完成状态追加 1.1.6 复核摘要；§1 行 #19 更新为 `constexpr` 默认构造并追加新 TEST 锚点；
  - 末尾新增 `## 14. 1.1.6 constexpr / auto / 返回类型复核（worker-2，task-120）`（P0、返回类型/auto、constexpr 维度、新测试、验证、未执行项）。
- 本报告：`docs/验证/1.1.6/error.md`。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS` x86_64；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（clang 默认使用 libstdc++ 15）。独立构建路径 `/tmp/cxx14-116-worker2/`（gtest 静态库为自建 `gtest_build/libgtest116w2.a`），未触碰 `build-1.1.6`，未与其它 worker 并发跑全量构建。
- P0 修复前/后（探针 `err_probe1.cpp`，旧头 = `git show HEAD:include/cxx14/error/system_error.hpp`）：
  - 修复前：`g++ -std=c++14 -I<old_include> -Wall -Wextra -Werror -pedantic-errors -fsyntax-only` → exit 1（`call to non-'constexpr' function`）；`clang++` 同 → exit 1（`constexpr constructor never produces a constant expression`）。
  - 修复后：`g++`/`clang++ -std=c++14 -Iinclude ... -fsyntax-only` → 均 exit 0。
- 新 TU（g++）：`g++ -std=c++14 -Iinclude -Ithird_party/googletest/include -Ithird_party/googletest -Wall -Wextra -Werror -pedantic-errors tests/cxx14/error/error_cxx14_constexpr_return_test.cpp /tmp/cxx14-116-worker2/gtest_build/libgtest116w2.a -lpthread -o /tmp/cxx14-116-worker2/error_cxx14_gcc && /tmp/cxx14-116-worker2/error_cxx14_gcc --gtest_color=no` → **4/4 PASS**（exit 0，0 告警）。
- 新 TU（clang++）：同命令换 `clang++` → **4/4 PASS**（exit 0，0 告警）。
- 既有 `tests/cxx14/error/error_exception_spec_cxx14_test.cpp`：g++ 同严格档 → **5/5 PASS**（exit 0；未跳过、未弱化）。
- `tests/unit/error/` 全量 11 个 TU：`g++ -std=c++14 -Iinclude -Itests -Ithird_party/googletest/include -Ithird_party/googletest -Wall -Wextra <TU> <gtest lib> -lpthread` 全部编译成功并运行通过，合计 **101/101 PASS**（const_api 9、error_category 7、error_code_condition 9、error_exception_ptr 12、error_nested 16、error_smoke 5、error_std_exception_hierarchy 17、error_system_error 5、explicit_safe_bool 7、special_members 7、value_category 7）。
- C++98/C++11 兼容回归：`/tmp/cxx14-116-worker2/err_cxx98_check.cpp`（`make_error_code`/`make_error_condition`/`generic_category`）以 `g++`、`clang++` 的 `-std=c++98` 与 `-std=c++11 -Iinclude -Wall -Wextra -Werror -pedantic-errors` 编译 → 均 exit 0；C++98 g++ 产物运行 exit 0。
- 门禁（仓库工具真实执行）：
  - `python3 tools/check_contract_refs.py --module error` → 5 项 PASS、0 FAIL；A/B 行 45 条、契约标记 **204 个（16 文件）**（新 TU 24 个）。
  - `python3 tools/test_purity.py` → 16 项 PASS、0 FAIL（R1..R16 均 0）。
  - `python3 tools/check_test_includes.py` → PASS（允许 21 个头，0 条细粒度/detail include，0 个 detail 测试目录；include 总条数随其它 worker 并行新增测试变动，不在此固化）。
  - `python3 tools/check_license_headers.py` → `total=933 derived=68 self=865 bad=0`（末次运行；总数含并行新增文件）。
  - `python3 tools/run_negative_tests.py --repo . --module error --cxx g++` → **16/16 PASS**、0 FAIL。
- **未执行**：全量 ctest / 全量构建（留给 lead 统一集成，避免与其它 worker 争用 `build-1.1.6`）；MSVC/五机验证不在本轮 worker 范围；GCC 6.4 源码对照未实机编译运行；`tests/integration/error_*` 未在本轮单独运行（库改动仅加 `constexpr` 与一个平台头 include，既有 unit/cxx14 面已全量回归）。
- 变更文件：修改 `include/cxx14/error/system_error.hpp`、`docs/test-contract/error.md`；新增 `tests/cxx14/error/error_cxx14_constexpr_return_test.cpp`、`docs/验证/1.1.6/error.md`。`error.hpp`/`exception.hpp`/`detail/error/*` 0 改动。

## 7. 跨模块、风险与交接

- 无共享平台头/根文档改动；未触碰 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG。未发现需登记 X-1 的跨模块 P0（`CXX14_DETAIL_CONSTEXPR` 为平台层已有宏，`error` 仅 include `constexpr_spec.hpp`）。
- 合并注意：
  1. 新 TU 依赖 GLOB（`tests/CMakeLists.txt` 自动注册），集成前重新 configure 即可出现对应 `cxx14_test_cxx14_error_error_cxx14_constexpr_return_test` 目标；若 lead 固定目标清单，需在集成时确认。
  2. 新 TU 依赖 C++14 档 `CXX14_DETAIL_CONSTEXPR` 展开为 `constexpr`；若平台层 `constexpr_spec.hpp` 后续调整宏语义，需回归本 TU 与 `err_probe1.cpp` 等价探针。
  3. `tests/unit/error/error_category_test.cpp` 等旧单测在 C++98 档不受影响（已回归）；`error_category()` 的 C++98 签名保持 `throw()` 不变。
- 风险：低。唯一库改动为默认构造加 `constexpr`（C++14+）与一个内部 include；`error_category` 仍非字面类型、仍不可拷贝、仍抽象；异常规范/ABI/布局未变。
- 1.1.7 线索：`error` 模块 constexpr/auto/返回类型面已闭合（P0=1 已修、无多标、返回类型 0 偏离）；遗留仅既有 B 类边界（`errc` 结构体、safe-bool、ABI 委托、文本实现定义），无新增待办。

## 8. 整改历史

- 1.1.5：error 异常规范专项（P0=0、B=6、P2=4）；已记录 `error_category()` 参考签名 `constexpr noexcept` 但仅核 noexcept 维度。
- 本轮（1.1.6）：审计完成；**P0=1**（`error_category()` 缺 `constexpr`）已修（`system_error.hpp:258` + `:60` include + 头注释）；`auto`/尾置返回/返回类型 0 偏离；新增 C++14 对拍 TU（1 TU / 4 TEST / 118 条可执行 `static_assert`，源文件 120 处含注释 / 24 契约标记）；契约同步（§0、行 #19、§14）；本报告；上述命令全部在本机真实执行。
