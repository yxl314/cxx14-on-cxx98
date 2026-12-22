# functional 模块 1.1.7 审查报告（virtual / override / final）

- **任务**：1.1.7 属性族审查 · `functional` 模块（task-169，worker-5）；承接 1.1.6 `functional` 复核（task-110）。
- **工作树**：`/home/wpx/桌面/tmp/cxx14-111-base`，分支 `ver117/integration`（基线 `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`，未 commit、未切分支、未建 worktree）。
- **环境**：Linux x86_64（Ubuntu 26.04.1），`g++ 15.2.0`，`clang++ 22.1.2`；独立构建/探针目录 `/tmp/cxx14-117-worker5`（自建 gtest 静态库，不复用、不并发跑全量 `build-1.1.6`/`build-1.1.7`）。
- **前置依赖**：T0 `CXX14_DETAIL_OVERRIDE`/`CXX14_DETAIL_FINAL`/`CXX14_DETAIL_IS_FINAL`（`include/cxx14/detail/platform/compiler/override_spec.hpp`，task-161，lead 落地）；T1 `NEG-STD: c++14` 负向运行器扩展（task-162，lead 落地）。本模块未改任何共享平台头/根文档/CMake/tools/version。
- **参考基线**：`docs/1.1.7计划书.md` §2.1.1/§2.1.2/§5、`docs/接口属性审查范围.md` §4、`docs/铁面测试规范.md`、`tests/cxx14/README.md`、`docs/验证/1.1.6/functional.md`、GCC 6.4 源码 `third_party/gcc-6.4/include/c++/6/functional`。

## 0. 结论摘要

| 项 | 结果 |
|---|---|
| 公开多态类 | **1**：`cxx14::bad_function_call`（`include/cxx14/functional/function.hpp:100`，派生 `::std::exception`） |
| 内部多态类 / 内部 `final` | 0（`detail/container/functional.hpp`、`functional_hash.hpp` 无 `virtual`/`override`/`final`） |
| 公开接口 `final` | 0（`function`、`reference_wrapper`、`bind`、`mem_fn`、`invoke`、`result_of`、函数对象族均非多态、无虚析构） |
| 虚析构 | 1 处：`bad_function_call::~bad_function_call()`（`function.hpp:103`，`virtual … CXX14_DETAIL_NOEXCEPT`；GCC 6.4 `functional:1432` 同形） |
| override 缺口 | **1 处**（`function.hpp:105-106` `what()`，旧行号 `:104-105`）→ 已补 `CXX14_DETAIL_OVERRIDE`（**A 级属性对齐必做项，非 P0**） |
| P0 | **0 处**（计划书 functional 定级「无 P0」；`bad_function_call` 虚函数签名/覆盖关系本身正确，无未覆盖或签名不匹配） |
| P1 / B | 无新增 B 登记；既有 B 边界不变；C++98/C++11 `CXX14_DETAIL_OVERRIDE` 宏空为 B 类语言载体口径 |
| C 类 | `is_final` 明确不提供（functional 无 API 需要）；不锁 std 实现定义差异（`what()` 文案、尺寸、typeid 名称） |
| P2 | 4 项（`what()` 文案不锁、GCC 6.4 实机未跑、全量 ctest 未跑、`-Wsuggest-override` 仅适用于 C++14+ 档需在文档注明） |
| 新增测试 | cxx14 `functional_cxx14_override_test.cpp`（391 行 / 4 TEST / 27 `static_assert` / 4 CONTRACT 行→8 契约行引用）；负向 `neg_functional_bad_function_call_looser_noexcept.cpp`（`NEG-STD: c++14`）1 条 |
| 测试结果 | functional 全套 **25 TU / 157 TEST** 全 PASS（unit 14/111 + regression 4/13 + cxx14 7/33）；集成 2 TU/4 TEST PASS；负向 functional 21/21 PASS（g++/clang++ 各一遍）；门禁 5 套全 PASS |
| `-Wsuggest-override` | functional 单头与聚合头：修复前 1 条（`function.hpp:105`，g++）→ 修复后 **0**（g++/clang++，C++14 严格档） |
| 多标准严格档 | 聚合头 `-O2 -Wall -Wextra -Werror -pedantic-errors`：g++/clang++ × c++98/11/14/17 **8/8 rc=0** |
| 变更文件 | 修改 `include/cxx14/functional/function.hpp`（+2/−1）、`docs/test-contract/functional.md`（+30/−8，402 行）；新增 2 个测试文件 + 本报告；无其它文件改动 |

## 1. 范围、口径与基线

- **审查范围（写域）**：`include/cxx14/functional/**`、`tests/cxx14/functional/**`、`tests/unit/functional/**`、`tests/negative/functional/**`、`docs/test-contract/functional.md`、`docs/验证/1.1.7/functional.md`。本次实际改动仅 `function.hpp`、契约与本模块测试/报告；未触碰共享平台头、根文档、CMake、`tools/`、`version.hpp`。
- **口径**：按 `docs/接口属性审查范围.md` §4 的 `virtual`/`override`/`final` 适用项与 `docs/铁面测试规范.md`：
  - 公开 8 头：`functional.hpp` 49、`bind.hpp` 8783、`function.hpp` **5675**（原 5674）、`function_objects.hpp` 221、`invoke.hpp` 1425、`mem_fn.hpp` 1825、`reference_wrapper.hpp` 436、`result_of.hpp` 865 行（合计 19279 行）；内部 2 头：`detail/container/functional.hpp` 375、`detail/container/functional_hash.hpp` 258 行。
  - 严格档：`-O2 -Wall -Wextra -Werror -pedantic-errors`（C++98 测试 `-std=c++98`，cxx14 测试 `-std=c++14`，C++14 另加报告探针 `-Wsuggest-override`）；测试不引用内部名（`CXX14_DETAIL_*`/`cxx14::detail::`），不写宿主 std 实现定义差异断言（不锁 `what()` 文案、不锁对象尺寸/`typeid` 名称），不中断/弱化/删除既有测试。
  - 负向：`NEG-STD: c++14` 仅用于新增 C++14 语义用例；其余负向用例保持 C++98 默认，不改变运行器语义。
- **GCC 6.4 参考**（`third_party/gcc-6.4/include/c++/6/functional:1427-1435`）：
  ```cpp
  class bad_function_call : public std::exception
  {
  public:
    virtual ~bad_function_call() noexcept;
    const char* what() const noexcept;
  };
  ```
  无 `override`/`final`；`what()` 与析构均为 `noexcept` 虚函数。`bits/stl_function.h`（函数对象族）与 `functional` 其余部分无 `virtual`/`override`/`final`；GCC 6.4 树中无 `bits/refwrap.h` 文件，`reference_wrapper` 非多态。本仓库 `functional` 与 GCC 6.4 的唯一属性差异即本次补齐的 `override` 关键字（GCC 6.4 本身也未写，属 1.1.7 A 级对齐口径强制项）。

## 2. 审计：公开多态类 / 内部类 / override / final / 虚析构

- **公开多态类 1 个**：`class bad_function_call : public ::std::exception`（`function.hpp:100`）；`virtual ~bad_function_call() CXX14_DETAIL_NOEXCEPT`（`:103`，空体，与 GCC 6.4 相同为 `noexcept` 虚析构，保证经 `std::exception*` 多态删除合法）；`virtual const char* what() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE`（`:105-106`，返回 `"bad_function_call"`，`noexcept` 虚覆盖）。`final`：无。
- **其余公开 API 全部非多态**：`function` 模板、`reference_wrapper`、`bind` 返回类型、`mem_fn` 结果类型、`invoke`、`result_of`、函数对象族/透明比较族、`hash` 特化；逐头 `grep -cE 'virtual|override|final'`：`function.hpp` 3（含 `#include override_spec.hpp` 与两处虚成员），其余 7 个公开头均 0；内部 2 头均 0。新测试对 `function`/`reference_wrapper`/`bind` 结果/`mem_fn` 结果/函数对象以 `!std::is_polymorphic` 与 `!std::has_virtual_destructor` 断言。
- **用户 `final` 类型**：`bad_function_call` 非 `final`（与 GCC 6.4 一致，派生类可继承并覆盖 `what()`）；库内部无 `final` 类；测试以 `final FinalSum`、`final FinalBinder`、`final FinalCall` 作为调用目标/可调用体，覆盖 `function`/`reference_wrapper`/`bind`/`mem_fn`/`invoke`/`result_of` 对 `final` 类型的接受性（不要求库把用户类型标 final）。
- **与 1.1.6 口径一致性**：`bad_function_call` 的 `noexcept` 构造/析构/`what()` 与异常传播语义（空 `function` 抛 `bad_function_call`、`std::exception_ptr` 往返）保持不变；`function_objects.hpp`、`invoke.hpp`、`mem_fn.hpp` 的 1.1.6 constexpr / 返回类型 / `has_is_transparent` 成果未改动，相关 1.1.6 测试全部重跑通过（见 §4/§7）。

## 3. A 级属性对齐项（override 缺口 1 处，已修复，非 P0）

- **位置**：`include/cxx14/functional/function.hpp:105-106`（旧行号 `:104-105`）。
- **现象**：`what()` 覆盖 `std::exception::what()` 但未写 `override`，GCC 15 严格档 `-Wsuggest-override` 报 1 条告警（`bad_function_call::what() const can be marked override`）；不写 `override` 时若签名写错会静默成为新虚函数（`-Wsuggest-override`/`-Winconsistent-missing-override` 齐全时可被发现）。
- **定级**：计划书 §5 functional 行明确「无 P0；B：C++98 无 override 关键字（宏空展开）；C++14 模式 override 仅宏/测试使用」；lead 裁决「override 补标定为 1.1.7 A 级属性对齐必做项，P0 仅限真正未覆盖/签名不匹配」。本处签名/覆盖关系正确，故 **P0=0**，按 A 级对齐必做项补齐。
- **修复**（`function.hpp` +2/−1，纯属性宏，不改语义）：
  ```diff
  +#include <cxx14/detail/platform/compiler/override_spec.hpp>
   ...
  -  what() const CXX14_DETAIL_NOEXCEPT
  +  what() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
  ```
  - `virtual ~bad_function_call()` 保留 `virtual`（与 GCC 6.4 一致，不写 `override`——基类析构非虚函数无覆盖可标；`CXX14_DETAIL_FINAL` 不适用，类非 final）。
  - `CXX14_DETAIL_OVERRIDE`：C++14+ 展开 `override`，C++98/C++11 空（`override_spec.hpp` T0 口径），旧标准零回归。
- **证据**：`/tmp/cxx14-117-worker5/suggest_func_before.txt`（功能单头修复前 1 warning，`/tmp/.../before/cxx14/functional/function.hpp:105:3`）与修复后 `umbrella_g++_c++14.log`/`umbrella_clang++_c++14.log` 均 0 行（rc=0）；`suggest_before.txt` 记录聚合头修复前唯一 1 条即本处（其它模块并行修复后）。修复前 `functional` 单头与聚合头探针均 rc=1，修复后均 rc=0。

## 4. 测试变更

### 4.1 新增正向测试：`tests/cxx14/functional/functional_cxx14_override_test.cpp`

391 行；头注释 + 4 TEST / 27 处 `static_assert` / 4 条 `// CONTRACT:` 行（覆盖 §1 契约行 32、34、33、39、20、6、53 共 8 个行引用，其中 32 出现两次）；仅使用公开头与公开名，无 `CXX14_DETAIL_*`/`cxx14::detail::`，不写实现定义断言：

1. `BadFunctionCallTypeProperties`：与 `std::bad_function_call` 逐项对拍 22 个属性（`is_base_of<std::exception>`、`is_polymorphic`、`has_virtual_destructor`、`!is_final`、`!is_abstract`、`nothrow_default_constructible`/`destructible`/`copy_constructible`/`copy_assignable`、`noexcept(what())`、`what()` 返回 `const char*` 等），两编译器一致。
2. `BadFunctionCallWhatVirtualDispatchAndDeletion`：派生 `TrackedBadCall : cxx14::bad_function_call` 覆盖 `what()`；经 `bad_function_call*` 与 `std::exception*` 虚派发；经 `std::exception*` 多态删除并计数析构；`what()` 非空/稳定（不锁具体文案）。
3. `EmptyFunctionThrowsBadFunctionCallAcrossBoundaries`：空 `function<int(int)>` 调用抛 `bad_function_call`；按 `std::exception&` 捕获、`std::exception_ptr` 跨边界往返重抛；`noexcept` 传播口径与 1.1.6 一致。
4. `NonPolymorphicCallableObjectsAndFinalTargets`：`function`/`reference_wrapper`/`bind` 结果/`mem_fn` 结果/函数对象族的非多态与无虚析构断言；`final FinalSum`/`final FinalBinder`/`final FinalCall` 经 `function`/`reference_wrapper`/`bind`/`mem_fn`/`invoke`/`result_of` 的正常调用。

> 测试编写侧修正（非库缺陷）：本实现 `invoke` 的实参形参为左值引用 `_A2&`/`_A3&`（1.1.6 既有设计，B 边界），以右值整数字面量调用 `cxx14::invoke(add_fn, sum, 3)` 会因无法绑定非 const 左值引用而编译失败；用例改为具名左值 `int three = 3;`/`int eight = 8;`（`mem_fn`/`bind` 可直接接收右值）。已记录为既有 B 边界，不改 1.1.7 语义。

### 4.2 新增负向测试：`tests/negative/functional/neg_functional_bad_function_call_looser_noexcept.cpp`

23 行，`NEG-STD: c++14`；`NEG-EXPECT: (looser exception specification|exception specification of overriding function is more lax)`；`NEG-LINE` 指向派生类 `const char* what() const override { return "looser"; }`（`NEG-STD` 使运行器以 `-std=c++14` 编译，从而能写 `override`）；与正向用例成对，锁定 `bad_function_call::what()` 为 `noexcept` 虚覆盖（若 `what()` 失去 `noexcept` 或不再为虚函数，本用例会编译通过而 FAIL）。不引用内部名。

### 4.3 契约同步：`docs/test-contract/functional.md`

402 行（+30/−8）：§0 公开头行数（`function.hpp` 5674→5675、合计 19278→19279）、测试目录（cxx14 6 TU/29 TEST→7 TU/33 TEST）、负向 20→21、契约维护/完成状态补 1.1.7（task-169）；§3 负向表新增 #21 并更新目录总数/运行器证据；§7 复核基线计数；新增 §11「1.1.7 属性族复核（task-169）」；§1 契约行与 CONTRACT 标记、§10 1.1.6 历史快照保持原样。

### 4.4 既有测试重跑

未跳过、未弱化、未删除任何既有测试：`tests/unit/functional/` 14 TU / 111 TEST（`-std=c++98` 严格档）、`tests/regression/functional/` 4 TU / 13 TEST（`-std=c++98` 严格档）、`tests/cxx14/functional/` 7 TU / 33 TEST（含既有 6 TU / 29 TEST + 新增 1 TU / 4 TEST，`-std=c++14` 严格档并带 `-Wsuggest-override`）、集成 `tests/integration/functional/` 2 TU / 4 TEST（`xintegration_functional_tuple_test`、`tuple_invoke_test`）全部重跑 PASS。

## 5. B 类边界与 C 类

- **B（语言载体）**：
  - `CXX14_DETAIL_OVERRIDE` 在 C++98/C++11 为空（T0 口径：C++14+ 展开），这两档无语言级 `override` 校验；`-Wsuggest-override` 报告探针仅适用于 C++14+ 档（C++11 下宏空会被提议补 `override`，实测 `umbrella_g++_c++11.log` 214 行告警来自各模块的 `CXX14_DETAIL_OVERRIDE` 空展开，非本模块回归；不加该探针时 `-std=c++11 -O2 -Wall -Wextra -Werror -pedantic-errors` 聚合头 0 告警）。已在 §7/§8 注明，建议计划书/README 把该探针限定为 C++14+。
  - `invoke` 实参 `_A2&`/`_A3&` 左值引用形参为 1.1.6 既有实现边界（见 §4.1 测试侧说明），非 1.1.7 变更；本次未改 `invoke.hpp`。
  - `bad_function_call::what()` 文案（libstdc++ `"bad_function_call"`、libc++ 等可能不同）与类型布局/`typeid` 名称属实现定义，测试不锁。
  - C++14 模板/`override`/`final` 语法仅在 `tests/cxx14/**` 与 `NEG-STD: c++14` 负向用例中直接出现；C++98 单元/回归测试保持 `-std=c++98` 可编译。
- **C（明确不提供）**：
  - `is_final` 在 functional 模块不引入、不对外暴露（1.1.7 范围 §4 定级 C 类；T0 `CXX14_DETAIL_IS_FINAL` 仅内部平台宏，本模块无需使用）。
  - 不提供 `bad_function_call` 的可拷贝性/`final` 定制承诺；不提供 `what()` 精确文案断言。
- **内部名**：functional 的 2 个内部头在本轮仅审计（0 多态/0 final/0 override），未改动、未在测试中引用。

## 6. P1 / P2

- **P1**：无。
- **P2（均如实登记，非阻塞）**：
  1. `bad_function_call::what()` 文案不锁（实现定义；仅断言非空/稳定/虚派发一致），负向测试只锁 `noexcept` 覆盖语义。
  2. 未在 GCC 6.4 实机运行验证：以 `third_party/gcc-6.4/include/c++/6/functional` 源码对照 + 本机 `g++ 15.2.0`/`clang++ 22.1.2` 为准；GCC 6.4 是否接受 `CXX14_DETAIL_OVERRIDE` 由 T0 的 `CXX14_TT_CXX11` 档位控制（C++14 下为 `override`，GCC 6.4 支持），但真实 GCC 6.4 编译待 CI/lead 统一环境。
  3. 未跑全量 `build-1.1.6`/`build-1.1.7`/ctest 全集（遵守「不与其他 worker 并发全量构建」；由 lead 统一构建）；本模块 25 个二进制已逐一编译运行，未发现环境差异。
  4. `-Wsuggest-override` 仅 C++14+ 适用（见 §5）；建议在计划书/README 中写明，避免 C++11 档误报；文档属 lead 根文档范围，本 worker 未改。
  5. `-fno-rtti` 非 1.1.7 范围（1.1.6 P2 保留），未重测。

## 7. 验证命令与真实结果

> 所有命令在 `/home/wpx/桌面/tmp/cxx14-111-base` 执行；g++ 15.2.0、clang++ 22.1.2；`/tmp/cxx14-117-worker5` 为独立构建路径。

```bash
# 1) 新增 cxx14 用例（两编译器，严格档 + -Wsuggest-override）与运行
g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override \
  -Iinclude -isystem third_party/googletest/include \
  tests/cxx14/functional/functional_cxx14_override_test.cpp \
  /tmp/cxx14-117-worker5/gtest/libgtest117.a -lpthread -o /tmp/cxx14-117-worker5/func_suite/...override.exe
# -> 编译 rc=0；运行：4 tests from 1 test case ran / PASSED 4 tests（g++ 与 clang++ 各一遍）
#    完整日志：/tmp/cxx14-117-worker5/func_suite/tests_cxx14_functional_functional_cxx14_override_test.{compile,run}.log

# 2) functional 全套（25 TU / 157 TEST）严格档，逐一编译+运行
#    unit: 14 TU / 111 TEST（-std=c++98）；regression: 4 TU / 13 TEST（-std=c++98）；
#    cxx14: 7 TU / 33 TEST（-std=c++14 + -Wsuggest-override）
# -> 25 TU 全部编译 rc=0、运行全部 PASSED；汇总：TUs 25 tests 157 {cxx14:[7,33], regression:[4,13], unit:[14,111]}
#    日志目录：/tmp/cxx14-117-worker5/func_suite/

# 3) 集成用例（既有，重编重跑）
#    xintegration_functional_tuple_test -> 2 tests PASSED
#    tuple_invoke_test                  -> 2 tests PASSED

# 4) 负向（两编译器，严格 flags；含新增 NEG-STD: c++14 #21）
python3 tools/run_negative_tests.py --repo . --cxx g++ --module functional \
  --cxxflags="-O2 -Wall -Wextra -Werror -pedantic-errors"
# -> 小结：21 项，FAIL 0 项；#21 functional/neg_functional_bad_function_call_looser_noexcept.cpp PASS
python3 tools/run_negative_tests.py --repo . --cxx clang++ --module functional \
  --cxxflags="-O2 -Wall -Wextra -Werror -pedantic-errors"
# -> 小结：21 项，FAIL 0 项
#    日志：/tmp/cxx14-117-worker5/evidence/neg_functional_{g++,clang++}.log

# 5) -Wsuggest-override 修复前后（C++14 严格档，聚合头与 functional 单头）
g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override \
  -Iinclude -fsyntax-only -x c++ -include cxx14/cxx14.hpp /dev/null
#    修复前：1 warning（function.hpp:105:3 can be marked override，见 suggest_before.txt / suggest_func_before.txt）
#    修复后：rc=0，0 行告警（g++ 与 clang++ 均 0；umbrella_*_c++14.log / c++17.log 为空）

# 6) 聚合头多标准严格档语法编译（不含 -Wsuggest-override；8 组合）
for cxx in g++ clang++; do for std in c++98 c++11 c++14 c++17; do
  $cxx -std=$std -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude \
    -fsyntax-only -x c++ -include cxx14/cxx14.hpp /dev/null
done; done
# -> 8/8 rc=0（umbrella_plain_* 日志均 0 行）

# 7) 仓库门禁（真实输出摘要）
python3 tools/test_purity.py --repo . --module functional   # 16 项，FAIL 0
python3 tools/check_contract_refs.py --repo . --module functional  # 5 项，FAIL 0
python3 tools/platform_guard.py --repo .                    # 10 项，FAIL 0
python3 tools/check_test_includes.py --repo .               # 1268 条 cxx14 include，PASS（0 细粒度/detail include）
python3 tools/check_license_headers.py --repo .             # total=983 derived=68 self=915 bad=0
python3 tools/check_layout.py --repo .                      # 布局合规（161 个头文件）
git diff --check -- include/cxx14/functional/function.hpp docs/test-contract/functional.md  # rc=0
```

- **修复前复现**（非本模块 1.1.7 P0，仅为 A 级缺口证据）：`probe_func_only.cpp` 对 HEAD 快照 `/tmp/cxx14-117-worker5/before` 以 `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Wsuggest-override -I.../before -Iinclude -fsyntax-only` 编译 → 1 warning `function.hpp:105:3`；修复后同一探针对当前头 0 告警。
- **未执行项（如实声明）**：全量 `build-1.1.6`/`build-1.1.7`/ctest 全集（lead 统一构建）；GCC 6.4 实机编译与运行；MSVC/其它编译器；`-fno-rtti` 专测；覆盖率 gate 未重跑（1.1.6 记录为 100% + 例外登记，本轮未改覆盖接口）。

## 8. 跨模块登记（需 lead 处理/知晓）

- **无共享文件改动需求**：本模块只改 `include/cxx14/functional/function.hpp`、`docs/test-contract/functional.md`、新增本模块测试与报告；T0/T1 已由 lead 落地并直接消费。
- **建议 lead 在根文档注明**：`-Wsuggest-override` 仅作 C++14+ 严格档报告探针；C++11 档 `CXX14_DETAIL_OVERRIDE` 按 T0 为空，对该档启用该探针会产生跨模块提示性告警（实测 `umbrella_g++_c++11.log` 214 行、clang++ 146 行，均来自各模块宏空展开，非回归）。计划书 §2.1.2 已写「仅报告探针」，建议在 README/计划书中补一句「仅 C++14+ 档」。
- **`invoke` 左值引用实参边界**（`_A2&`/`_A3&`）为 1.1.6 既有设计，在 1.1.7 未改变；若后续 plan 要收紧/放宽 `invoke` 转发签名，需另立任务（跨 `invoke.hpp`/测试/契约），本任务未触碰。
- 与 1.1.6 仍然兼容：`function_objects.hpp`/`invoke.hpp`/`mem_fn.hpp`/`reference_wrapper.hpp`/`bind.hpp`/`result_of.hpp` 均未改；`bad_function_call` 的 `noexcept`/异常传播语义不变；1.1.6 报告与契约 §10 历史快照未改。
- `tests/cxx14/README.md` 与 `docs/1.1.7计划书.md` 属 lead/根文档范围：若需登记新测试文件/target 规则或 `-Wsuggest-override` 说明，由 lead 统一更新（CMake 使用 glob，无需为新增 TU 改 `tests/CMakeLists.txt`）。

## 9. 结论与残余风险

1. **结论**：functional 模块 1.1.7 属性族审查完成；公开多态面只有 `bad_function_call` 1 类，唯一缺口为 `what()` 未标 `override`（A 级对齐必做项，已用 `CXX14_DETAIL_OVERRIDE` 补齐，C++98/C++11 空展开无回归）；P0=0、P1=0、新增 C=0；无 `final`/公共虚析构缺口。1.1.6 的 constexpr、返回类型、`noexcept`、`has_is_transparent` 口径全部保持，既有 24 个测试二进制与 2 个集成二进制重跑通过。
2. **残余风险**：GCC 6.4 实机与非 GCC/Clang 编译器（MSVC）未验证；全量 ctest 未执行；`-Wsuggest-override` 在 C++11 档的提示性误报依赖文档口径约定；`what()` 文案/尺寸等实现定义差异已主动排除断言。
3. **交接**：功能测试与负向资产、契约、本报告均已落盘；`check_contract_refs`/`test_purity`/`platform_guard`/`check_test_includes`/`check_license_headers` 全 PASS；无待决共享改动。
