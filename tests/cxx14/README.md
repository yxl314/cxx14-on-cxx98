# tests/cxx14/ —— 运行时效果一致性对拍（本库 C++98 面 × 宿主 std C++14）

本目录只承载**运行时效果一致性对拍**：源文件以 `-std=c++14` 编译（测试目标本体
仍是 C++98），同一用例里分别驱动本库与宿主 `std` 的等价调用，只比较**运行时可
观察效果**——返回值、状态变化（计数器、所有权、句柄、容量）、抛出的异常类型、
输出内容、调用顺序与调用次数。它与 C++98 的 `tests/unit|integration|regression`
严格分离：后者的断言不得用 `std::` 当 oracle，本目录是对拍唯一落点。

## 0. 口径（先读这一节）

- **只测运行时效果**。下列编译期属性不在本目录口径内，已随收敛一并移出，新增
  用例也不得再写：
  - `constexpr` 可求值性（`constexpr` 探针变量/函数、常量求值链）；
  - `noexcept(...)` 真值、`is_nothrow_*` 对拍、`= delete` / `= default` 规格；
  - `override` / `final` 与虚函数属性；`alignas` / `alignof` / `sizeof` 布局属性；
  - `thread_local` 存储属性；
  - trait 编译期值与宿主 std 的对照（`cxx14::is_xxx<T>::value == std::is_xxx<T>::value`）。
- **调用形态必须是本库 C++98 面本来就有的**：断言里的每个调用都应在
  「1.1.12 库 + `-std=c++98`」下合法可编译。库的 C++11 便利层已随语言模式宏冻结
  为纯 C++98，因此这些形态不得出现在本目录：变参 `allocator::construct(p, a, b)`、
  异型 `exchange<T, U>(obj, other_type_value)`、`unique_ptr` 的 `nullptr_t` 构造、
  非整型非类型模板实参（`integral_constant<int *, &g>`）、把 range access 的返回值
  绑成 `T*&` 或经其赋值（引用穿透）、经 `allocator_traits` 保持右值类别。
  等价物一律用 C++98 面写法：`construct(p, T(...))`、同型 `exchange(obj, fresh)`、
  空指针常量 `0`（fancy 指针用其默认构造的空值）、`cxx14::move(x)` 的 tag 载体。
- 红只允许两类原因：库侧运行时行为缺陷，或本目录用例自身写法问题。若红因是库侧
  运行时效果与宿主 std 不一致，按第 5 节登记差异，不改库语义、不用条件分支掩盖。

## 1. 统一参考基准

- **本地第三方 GCC 6.4 参考源码是唯一统一基准**：`third_party/gcc-6.4/include/c++/6/`
  与 `third_party/gcc-6.4/libstdc++-v3/include/bits/`（仓库已包含）。实现与
  测试遇到语义/常量/枚举表示/别名/平台差异时，一律以该源码为准。
- 宿主 `::std` 用于**标准强制且各实现必须一致**的运行期可观察语义的对照；不得把
  宿主 std 的实现定义值（如 `future_errc` 数值、`launch` 底层表示、`is_steady`
  别名选择、`std::pointer_safety` 可选类型）当基准。
- 当宿主 std 与本地 GCC 6.4 不一致时，测试锁本地 GCC 6.4 常量/行为，并在报告登记
  差异；不得改写库语义去迁就宿主 std。
- 本地 GCC 6.4 是源码参考，不是“必须用 g++ 4.4 编译所有测试”；测试仍需在
  三机（centos6 GCC 4.4/Clang 3.4、win11 MSVC/GCC/Clang、macOS AppleClang）
  可移植编译，跨平台差异靠锁 GCC 6.4 常量/标准保证语义消除，而不是条件分支。

## 2. 铁面规则（与 `tests/README.md` 相同；`gates/test_cross_platform/test_purity.py` 全量扫描）

- 只 include 公开聚合头（`cxx14/<module>/<module>.hpp` 等）、标准 C++ 头、
  gtest 头、`tests` 内本地 helper（`tests/support` 仅 profile 白名单）。
- 禁止任何条件编译分支（唯一例外：include guard）与 `#pragma`；禁止平台/
  编译器/标准探测标识符（`__cplusplus`、`_MSVC_LANG`、`_MSC_VER`、`__GNUC__`、
  `__clang__`、`_WIN32`、`__has_*` 等）。
- 禁止测试侧注入/能力/配置宏（前缀 `CXX14_` 的非公开测试宏一律不得出现）；
  本目录不依赖任何编译期注入宏或支持头开关。
- 禁止内部实现引用（`CXX14_DETAIL_*` 宏、`cxx14::detail::`）：只用公开 API，
  断言只观察公开接口的运行时表达式。
- 断言直接写在 `TEST` 体内，或经本地无条件断言 helper（函数/宏）传递；不得空
  测试、恒真断言、空操作/条件跳过宏、常量条件包裹、TEST 内提前 `return` 或
  `GTEST_SKIP()`；helper 须在所有机器无条件执行同一断言集（R6 传递分析，
  R9 反弱化）。
- 全矩阵（三机）同源同断言：本目录只由构建层 C++14 语言能力门决定是否注册；注册处
  执行同一源码、同一断言集，不按机器/编译器/标准模式裁剪、跳过或改写断言；
  不支持 C++14 的机器不注册，而不是跳过或弱化。
- 允许 `using std::declval;`/`using std::swap;` 等单个 using 声明；**任何文件
  禁 `using namespace std`**。
- 允许直接 `std::` 对拍标准强制的运行期语义（返回值、异常类型、状态与调用计数）；
  枚举数值/别名/可选类型等实现定义项按第 1 节锁本地 GCC 6.4 常量，禁止用宿主 std
  当基准。禁止用条件分支/宏让某一侧“自动通过”；对拍两侧都必须真实求值。

## 3. 注册与运行（只按语言能力门）

- 目录名与目标：`tests/cxx14/<module>/<topic>_test.cpp` → 目标
  `cxx14_test_cxx14_<module>_<topic>_test`；标签
  `cxx14_public;cxx14_std14;cxx14_module_<module>`；源文件级 C++14 标准旗标
  由构建层 helper 施加。同目录内 `<topic>_test_tu2.cpp` 之类的
  `<stem>_*.cpp` 由构建层自动并入同一目标，用于跨 TU 的 ODR/链接对拍。
- 是否注册本目录只由**构建层 C++14 语言能力探测**决定，不受测试源码/CMake
  宏控制：
  - `-DCXX14_ENABLE_CXX14_TESTS=AUTO`（默认）：探测支持 C++14 语法才注册；
  - `ON`：强制注册（探测失败配置期 `FATAL_ERROR`，不产生必红构建）；
  - `OFF`：不注册（无 C++14 模式环境保持基线数量）。
- 不向测试源码注入标准版本号、能力位或编译器信息；C++14 测试源码不得用
  宏分支适配不同编译器/标准档——要么按标准语义直写，要么把不可观察项放回
  C++98 测试。
- 运行：
  ```sh
  cmake -S . -B build -G Ninja -DCXX14_BUILD_TESTS=ON
  cmake --build build -j2 --target cxx14_test_cxx14_<module>_<topic>_test
  ctest --test-dir build -L cxx14_std14 --output-on-failure
  ```
  标签 `cxx14_std14` 只挑本目录用例（无 C++14 能力时不注册，`ctest -L` 为空
  属预期；注册开关与 `fake_green_guard` 对账键见 profile 的
  `std14_cache_option`）。源文件由 `GLOB` 收集且无 `CONFIGURE_DEPENDS`：
  增删用例文件后必须重新 `cmake` 配置，否则构建图陈旧。

## 4. 如何新增用例

1. 在 `tests/cxx14/<module>/` 新建 `<topic>_cxx14_test.cpp`；只 include 公开
   聚合头 + 标准头 + gtest（+ `tests` 内本地 helper）。
2. 先按第 0 节自证调用形态属于 C++98 面，再写断言：同一 `TEST` 内两侧各调用
   一次，只比运行时结果；每个 `TEST` 至少一条断言，不写恒真断言。
3. 至少一个正向对照 + 一个可空/异常/极端值的运行时语义断言（符合契约，不写实现
   定义/未指定行为）。
4. 重新 `cmake` 后自动注册（GLOB）；本目录的口径就是运行时效果一致性对拍，
   不承载契约行覆盖率之类的编译期静态门禁口径。
5. 运行 `python3 gates/test_cross_platform/test_purity.py --repo . --module <module> --gate` 与本
   目录用例目标，确认 R1–R16 全 PASS。

## 5. 与其它目录的分工

- 本目录只做“C++14 标准模式下可观察的运行时效果”对拍；C++98 单一实现口径的功能、
  负向编译失败、缺陷回归分别放 `tests/unit|integration`、`tests/negative`、
  `tests/regression`。
- 不复制 C++98 测试的断言；对拍是补充证据。
- 对拍中若发现一侧差异，先判断是库缺陷（登记 P0/P1 修复）还是标准允许的
  实现差异（写入契约 B 类并只断言契约保证的性质），不得用条件分支掩盖。
