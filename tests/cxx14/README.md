# tests/cxx14/ —— C++14 标准模式对拍测试

本目录只承载 **C++14 标准模式下的标准对照测试**：当某项语义在 C++14 才可
直接观察（`noexcept(...)`、`std::is_nothrow_*`、显式转换/`= delete` 后的
trait、标准版本行为差异等），在 `-std=c++14` 下同时编译被测接口与参考基准
并断言二者一致。它与 C++98 的 `tests/unit|integration|regression`
严格分离：后者的断言不得用 `std::` 当 oracle，本目录是对拍唯一落点。

## 0. 统一参考基准（最高优先级）

- **本地第三方 GCC 6.4 参考源码是唯一统一基准**：`third_party/gcc-6.4/include/c++/6/`
  与 `third_party/gcc-6.4/libstdc++-v3/include/bits/`（仓库已包含）。实现与
  测试遇到语义/常量/枚举表示/别名/平台差异时，一律以该源码为准。
- 宿主 `::std` 只用于**标准强制且各实现必须一致**的可观察语义（返回类型、
  `is_same` 关系、`noexcept` 规格、定义良好的运行期语义）的补充对照；不得把
  宿主 std 的实现定义值（如 `future_errc` 数值、`launch` 底层表示、`is_steady`
  别名选择、`std::pointer_safety` 可选类型）当基准。
- 当宿主 std 与本地 GCC 6.4 不一致时，测试锁本地 GCC 6.4 常量/行为，并在
  报告登记差异；不得改写库语义去迁就宿主 std。
- 本地 GCC 6.4 是源码参考，不是“必须用 g++ 4.4 编译所有测试”；测试仍需在
  三机（centos6 GCC 4.4/Clang 3.4、win11 MSVC/GCC/Clang、macOS AppleClang）
  可移植编译，跨平台差异靠锁 GCC 6.4 常量/标准保证语义消除，而不是条件分支。

## 1. 铁面规则（与 `tests/README.md` 相同；`gates/test_cross_platform/test_purity.py` 全量扫描）

- 只 include 公开聚合头（`cxx14/<module>/<module>.hpp` 等）、标准 C++ 头、
  gtest 头、`tests` 内本地 helper（`tests/support` 仅 profile 白名单）。
- 禁止任何条件编译分支（唯一例外：include guard）与 `#pragma`；禁止平台/
  编译器/标准探测标识符（`__cplusplus`、`_MSVC_LANG`、`_MSC_VER`、`__GNUC__`、
  `__clang__`、`_WIN32`、`__has_*` 等）。
- 禁止测试侧注入/能力/配置宏（前缀 `CXX14_` 的非公开测试宏一律不得出现）；
  本目录不依赖任何编译期注入宏或支持头开关。
- 禁止内部实现引用（`CXX14_DETAIL_*` 宏、`cxx14::detail::`）：只用公开 API；
  `noexcept` 断言只观察公开接口表达式。
- 断言直接写在 `TEST` 体内，或经本地无条件断言 helper（函数/宏）传递；不得空
  测试、恒真断言、空操作/条件跳过宏、常量条件包裹、TEST 内提前 `return` 或
  `GTEST_SKIP()`；helper 须在所有机器无条件执行同一断言集（R6 传递分析，
  R9 反弱化）。
- 全矩阵（三机）同源同断言：本目录只由构建层 C++14 语言能力门决定是否注册；注册处
  执行同一源码、同一断言集，不按机器/编译器/标准模式裁剪、跳过或改写断言；
  不支持 C++14 的机器不注册，而不是跳过或弱化。
- 允许 `using std::declval;`/`using std::swap;` 等单个 using 声明；**任何文件
  禁 `using namespace std`**。
- 允许直接 `std::` 对拍标准强制语义（`std::is_same`、`std::is_nothrow_*`、
  `EXPECT_TRUE(noexcept(...))` 等）；枚举数值/别名/可选类型等实现定义项按
  第 0 节锁本地 GCC 6.4 常量，禁止用宿主 std 当基准。禁止用条件分支/宏让
  某一侧“自动通过”；对拍结果必须两侧都真实求值。

## 2. 注册与运行（只按语言能力门）

- 目录名与目标：`tests/cxx14/<module>/<topic>_test.cpp` → 目标
  `cxx14_test_cxx14_<module>_<topic>_test`；标签
  `cxx14_public;cxx14_std14;cxx14_module_<module>`；源文件级 C++14 标准旗标
  由构建层 helper 施加。
- 是否注册本目录只由**构建层 C++14 语言能力探测**决定，不受测试源码/CMake
  宏控制：
  - `-DCXX14_ENABLE_CXX14_TESTS=AUTO`（默认）：探测支持 C++14 语法才注册；
  - `ON`：强制注册（探测失败配置期 `FATAL_ERROR`，不产生必红构建）；
  - `OFF`：不注册（无 C++14 模式环境保持基线数量）。
- 不向测试源码注入标准版本号、能力位或编译器信息；C++14 测试源码不得用
  宏分支适配不同编译器/标准档——要么按标准语义直写，要么把不可观察项放回
  C++98 测试/契约。
- 运行：
  ```sh
  cmake -S . -B build -G Ninja -DCXX14_BUILD_TESTS=ON
  cmake --build build -j2 --target cxx14_test_cxx14_<module>_<topic>_test
  ctest --test-dir build -L cxx14_std14 --output-on-failure
  ```
  标签 `cxx14_std14` 只挑本目录用例（无 C++14 能力时不注册，`ctest -L` 为空
  属预期；注册开关与 `fake_green_guard` 对账键见 profile 的
  `std14_cache_option`）。

## 3. 如何新增用例

1. 在 `tests/cxx14/<module>/` 新建 `<topic>_cxx14_test.cpp`；只 include 公开
   聚合头 + 标准头 + gtest（+ `tests` 内本地 helper）。
2. 用 `static_assert` 做编译期对拍（两侧表达式直接写，不用宏/条件），用
   `TEST(Suite, Name)` + `EXPECT_TRUE/FALSE` 做运行期对拍；每个 TEST 至少一条
   断言；不要重复无意义断言。
3. 至少一个正向对照 + 一个可空/异常/极端值的语义断言（符合契约，不写实现
   定义/未指定行为）。
4. 重新 `cmake` 后自动注册（GLOB）；`// CONTRACT: <stem>:<row>` 可贴在含
   `TEST()` 的文件上覆盖 A/B 契约行（`check_contract_refs` 已扫描本目录）。
5. 运行 `python3 gates/test_cross_platform/test_purity.py --repo . --module <module> --gate` 与本
   目录用例目标，确认 R1–R16 全 PASS。

## 4. 与其它目录的分工

- 本目录只做“C++14 标准模式可观察语义”的对拍；C++98 单一实现口径的功能、
  负向编译失败、缺陷回归分别放 `tests/unit|integration`、`tests/negative`、
  `tests/regression`。
- 不复制 C++98 测试的断言；对拍是补充证据。
- 对拍中若发现一侧差异，先判断是库缺陷（登记 P0/P1 修复）还是标准允许的
  实现差异（写入契约 B 类并只断言契约保证的性质），不得用条件分支掩盖。
