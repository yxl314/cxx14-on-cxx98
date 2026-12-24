# 1.1.10 concurrency 验证报告（task-239）

> 轮次：1.1.10「类型 / 成员 / 模板属性」；任务：task-239（concurrency）；工作区 `/home/wpx/桌面/tmp/cxx14-111-base`；分支 `ver1110/integration`，HEAD `c64f4bf7`（含暂停快照 `02d60606`，基线 tag `1.1.9` = `cc587924`）；审查日期 2026-12-24。基准：`third_party/gcc-6.4/`（唯一统一基准，`include/c++/6/` 与 `include/c++/6/bits/`）；C++14 标准条款为语义准绳；宿主 `std::`（g++ 15.2.0 / libstdc++ 15）仅作标准强制可观察语义的补充对照，实现定义项锁 GCC 6.4。结论：**P0 2 项已修**（锁标签默认构造平凡性、`mutex`/`once_flag` 拷贝封印 `= delete`）；P1 0 项；**B 类新增登记 5 项**（B-1..B-5）；**P2 已落盘**（新 C++14 测试 5 TEST、负向 4 条、契约 §16 与旧文更正、本报告）；只改 `include/cxx14/concurrency/mutex.hpp`（+43/−5，1544→1582 行）与 `docs/test-contract/concurrency.md`（599 行）；未改共享平台头/其它模块。正向：C++14 严格档 g++/clang++ x64 与 `-m32` 7 TU/46 TEST 全 PASS；C++98 严格档 22 TU/235 TEST 全 PASS；负向 34/34 ×2；purity 16/16、contract 5/5、includes PASS、license bad=0、`ctest -R concurrency` 30/30。

## 0. 结论摘要

| 项 | 内容 |
|---|---|
| P0（2 项，已修） | **P0-1** 三锁标签默认构造（`mutex.hpp:439/451/464` C++11+ 档 `= default`；GCC 6.4 `bits/std_mutex.h:132/135/139`）→ 标签恢复 `is_trivial`/`is_trivially_default_constructible`/`is_literal_type`，C++14 与 GCC 6.4 及宿主 `::std` 一致。**P0-2** `mutex`/`once_flag` 拷贝构造/赋值（`mutex.hpp:118-119,172-173,1131-1132` C++11+ 档 `= delete`；GCC 6.4 `bits/std_mutex.h:97-98`、`<mutex>:570-572`）→ 错误形态与 GCC 6.4 一致、`is_trivially_copyable` 与 GCC 对拍一致。 |
| P1 | 0 项。 |
| B 类新增/更新 | B-1 递归/定时/共享互斥量类型属性（literal/triv_d/triv_cc 与 GCC 6.4 静态初始化路径差异）；B-2 `once_flag` 布局（三成员 96/8 vs GCC 单 `__native_type` 4/4）；B-3 四枚举载体 `struct`+`_enum` 模拟（`is_enum`/`is_trivial`/`is_pod` 0 vs GCC `enum class` 1）；B-4 五类 tag 移动与 `future<T>` 移动赋值属性（`is_move_*` 0 vs GCC 1）；B-5 C++11/C++98 档边界（C++11 标签已平凡/字面、互斥量/枚举载体非 constexpr；C++98 标签无 `= default` 靠空体近似）。 |
| P2（已落盘） | 新增 `tests/cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp`（458 行，5 TEST，66 `static_assert`，18 `EXPECT_*`/`ASSERT_*`，10 `CONTRACT:` 标记）；新增负向 4 条（#31–#34，`NEG-STD: c++14`）；契约 `docs/test-contract/concurrency.md` 533→599 行（§0 头/计数、§3 34 条、§6、§7.5/§12/§15 `~` 返回类型口径更正、新增 §16）；本报告。 |
| 测试计数 | cxx14/concurrency：6 TU/41 TEST → **7 TU/46 TEST**；negative/concurrency：30 → **34** 条；unit 19 TU/224 TEST、regression 3 TU/11 TEST 回归不变。 |
| 文件 | 库头：`include/cxx14/concurrency/mutex.hpp`（+43/−5）；测试：新增 1 个 cxx14 TU + 4 个负向；契约：`docs/test-contract/concurrency.md`；报告：本文件。**未改**共享平台头（`detail/platform/**`）及其它模块。 |

## 1. 范围、口径与基线

### 1.1 写域与文件

- 写域：`include/cxx14/concurrency/**`、`include/cxx14/detail/concurrency/**`、`tests/unit/concurrency/**`、`tests/cxx14/concurrency/**`、`tests/negative/concurrency/**`、`docs/test-contract/concurrency.md`、`docs/验证/1.1.10/concurrency.md`。
- 本轮实改：`include/cxx14/concurrency/mutex.hpp`、`tests/cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp`（新增）、`tests/negative/concurrency/neg_mutex_copy_ctor_deleted.cpp`、`neg_mutex_copy_assign_deleted.cpp`、`neg_once_flag_copy_ctor_deleted.cpp`、`neg_once_flag_copy_assign_deleted.cpp`（新增）、`docs/test-contract/concurrency.md`、本报告。未新增/修改其它头；未改 `docs/test-contract/cxx14.md`（lead/task-256 维护）；`docs/验证/1.1.10/README.md` 索引归 lead/T1。未 commit/切分支。

### 1.2 审查范围（1.1.10 scope §7：类型 / 成员 / 模板属性）

- 公开头 6 个：`concurrency.hpp`（874 行，聚合）、`condition_variable.hpp`（528）、`future.hpp`（4918+）、`mutex.hpp`（1544→1582）、`shared_mutex.hpp`（783）、`thread.hpp`（891）。
- 关注面：类/结构类型属性（trivial、trivially copyable、standard-layout、POD、literal、empty、聚合）、`enum`/`enum class` 模拟载体、数据成员布局与对齐、静态/`constexpr` 数据成员与类外定义、类级 `final`/成员 `override`、`constexpr`/`noexcept`/`[[noreturn]]` 函数、默认实参与 SFINAE、模板参数/实例化、`thread_local`/TLS 内部载体（不新增公开 TLS API）、标准属性（`[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`）公开消费点。

### 1.3 口径

- 基线：`third_party/gcc-6.4/`（本地仅有 `aarch64-linux-gnu` 配置，不能直接编译；按 GCC 6.4 源码逐行对拍，宿主 g++ 15/libstdc++ 15 与 clang++ 22 仅作标准可观察语义补充）；「host」/「std」对照只用于标准强制可观察语义。
- P0 判据：公开 API 的类型/成员/模板属性与 C++14 标准 / GCC 6.4 可观察语义偏离且可修；实现定义项/平台设施/既有设计边界登记 B，不升级 P0。
- 验证环境：本机 Linux x86_64/i386；g++ 15.2.0、clang++ 22.1.2；gtest 自建静态库（x64 与 `-m32` 32 位对象）。

## 2. 审计：类型 / 成员 / 模板属性逐项与证据

### 2.1 方法与原始证据

- 源码比对：GCC 6.4 `include/c++/6/bits/std_mutex.h`（tags :132-148、`__mutex_base` :64-85、`mutex` :86-124、`recursive_mutex` :…、`once_flag` <mutex>:558-575）、`<future>`（`future_errc` :65-71、`launch` :127-157、`future_status` :164-169、`~` :151-152、promise/packaged_task/future）、`<condition_variable>`（`cv_status` :62、`condition_variable`/`_Any`）、`<thread>`（`thread`/`id` :75-112、hash、operator<<、`__thread` TLS 辅助）、`<shared_mutex>`（`__shared_mutex_pthread`、`shared_timed_mutex`）与 `<mutex>`（递归/定时/共享互斥量）。
- 我方对照：`grep`/`read` 6 个公开头 + `detail/concurrency/**`；grep 统计：`= default` 8 行（5 代码站点：`mutex.hpp:100,439,451,464,1148`）；`= delete` 63 行（6 代码站点：`mutex.hpp:118,119,172,173,1131,1132`，其余为注释）；`CXX14_DETAIL_FINAL` 11、`CXX14_DETAIL_OVERRIDE` 41、`CXX14_DETAIL_CONSTEXPR` 36、`CXX14_NORETURN` 2 站点（`future.hpp:614,4918`）、`[[deprecated]]` 0、`[[carries_dependency]]` 0、`thread_local` 仅 `thread.hpp:72` 注释，未在 concurrency 头使用 TLS 载体（TLS 载体只在 `detail/platform/os/**` 的 native key 设施，1.1.8 已登记 C）；变量模板 0；`static const CXX14_DETAIL_CONSTEXPR` 标签对象 3（`mutex.hpp:471/474/477`）。
- 探针（scratch `/home/wpx/桌面/tmp/cxx14-1110-w118b-3/` 与 `strict/`，不入库）：`probe_tt.cpp` / `out_new_gcc.txt`（修后 40 余个 `cxx14`/`::std` 类型逐项 20+ 属性对拍，C++14 g++，另 clang++ 结果一致）；`strict/probe_11_14.cpp`（C++11 与 C++14 两档类型属性表，g++/clang++ 输出逐字节一致）；`strict/probe_sizes.cpp`（x64 与 `-m32` 精确 `sizeof/alignof`）；`probe_copy.cpp` / `tc_check.cpp`（平凡性/拷贝封印语义确认）；`p_enum.cpp`（枚举模拟 `is_enum` 等与宿主 `enum class` 对照）。

### 2.2 对照表与逐项结论

**类型属性（C++14，x64；`T`=trivial、`tc`=trivially copyable、`lit`=literal、`s`=sizeof、`a`=alignof）**

| 类型/载体 | 本库（修后） | 宿主 `::std`（C++14 补充） | GCC 6.4 基线 | 结论 |
|---|---|---|---|---|
| `defer_lock_t`/`try_to_lock_t`/`adopt_lock_t` | T=1 tc=1 tdc=1 lit=1 empty=1 pod=1 s=1 a=1（修后，g++/clang++ 一致） | 同（1/1/1/1/1/1/1/1，s=1） | `bits/std_mutex.h:132/135/139` `explicit X() = default;`，对象 `:142-147` | **P0-1**（原 T=0/lit=0 与 GCC 不符）已修；标签对象 `decltype(&defer_lock)=const defer_lock_t*`、三对象地址互异 |
| `mutex` | tdc=0/T=0、tc=1、td=1、sl=1、lit=1、copy=0、s=40 a=8（i386 24/4） | 与 `cxx14` 逐项一致（tc=1/td=1/lit=1/copy=0/s=40 a=8） | `<mutex>:64-124` + `std_mutex.h:97-98`（`= default` 构造、`= delete` 拷贝） | **P0-2**（拷贝封印改 `= delete`；修前 private 未定义声明使 `tc=0` 偏离 GCC）；布局/尺寸属实现定义（锁定 GCC 语义，不另列 B） |
| `once_flag` | tdc=0/T=0、tc=1、td=1、sl=1、lit=1、copy=0、s=96 a=8（i386 76/4） | tc=1/td=1/lit=1/copy=0；s=4 a=4（单 `_M_once`） | `<mutex>:558-575` 单 `__native_type _M_once = __GTHREAD_ONCE_INIT`（4/4） | **P0-2**（修前 private 声明使 `tc=0`）；尺寸/成员数属实现定义 → **B-2** |
| `recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`shared_timed_mutex` | tc=0、T/tdc=0、td=0、lit=0、copy=0、s=40 a=8（x64；i386 24/4）（运行期 `native_*_init`/`destroy`） | 本机 15 补充：`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex` `td=1 tc=1 lit=1`（与 GCC 6.4 同路径） | `<mutex>:64-88,91-100,175-185`、`<shared_mutex>:146-205`（静态初始化宏 + `= default` 构造/析构 → 平凡） | **B-1** 登记；不改共享平台层 |
| `future_errc`/`launch`/`future_status`/`cv_status` | `enum` 模拟 `struct`+`enum _enum`：`is_enum=0`、T/tdc=0、POD=0、lit=1、tc=1、td=1、s=4 a=4 | `enum class`：is_enum=1、T=1、POD=1、tdc=1、lit=1、tc=1；s=4 a=4 | `<future>:65-71/127-131/164-169`、`<condition_variable>:62`（`enum class`） | **B-3** 登记（既有「枚举模拟」边界；1.1.9 已列行 13/20/22，本轮补 `is_enum/is_trivial/is_pod/tdc` 证据） |
| `thread`/`promise`/`packaged_task`/`unique_lock`/`shared_lock`（tag 移动类） | cc=0、mc=0、ma=0、nma=0（`tag` 载体 + `cxx14::move`；tag 赋值提供语义）；`thread` 额外 private 拷贝；`is_move_constructible/assignable=0` | 宿主 `cc=0`、`mc=1`、`ma=1` | `<thread>:75-84`、`std_mutex.h:223-238`、`<shared_mutex>:…` 等各移动构造/赋值 | **B-4** 登记（既有 tag 移动边界口径） |
| `future<T>` | cc=0、mc=1、ma=0、nma=0（`=tag` 赋值提供移动赋值语义；`is_move_assignable=0`） | cc=0、mc=1、ma=1、nma=1 | 同左 GCC 各类型移动赋值 | **B-4** 同登记 |
| `thread::id` | 单成员 `_M_thread`；`id() noexcept`、`id(native_handle_type)`、hidden friend `==`/`<`、非成员 `operator<<`、`hash<thread::id>`；tdc=0、tc=1、td=1、lit=0、s=8 a=8 | 逐项一致（tc=1/td=1/lit=0/s=8） | `<thread>:75-112` | 与 GCC 6.4 对齐（1.1.7 已审 hidden friend；`_M_thread` 布局差异属实现定义，不另列 B） |
| `__mutex_base`/`__recursive_mutex_base` | 聚合/布局内部类；`= default` 析构 C++14 档；拷贝 `= delete`（C++11+） | — | `std_mutex.h:64-85`、`<mutex>:64-88` | 内部类型，随 P0-2 收敛；不单列 B |

**成员/模板与语义项（面审计，逐项结论）**

| 项 | 发现 | 处置 |
|---|---|---|
| `final` | `CXX14_DETAIL_FINAL` 11 处（`future.hpp` 的 `_Task_state` 特化等）；`thread`/`mutex` 等公开类非 final（与 GCC 6.4 类定义一致） | 无 P0；与 GCC 6.4/GCC 15 一致 |
| `override` | `CXX14_DETAIL_OVERRIDE` 41 处（`_Task_state` 派生/`future` 等），无缺失/多余（严格档 `-Werror=overloaded-virtual` 辅助验证） | 无 P0 |
| `constexpr` | 标签对象/C++14 构造 `CXX14_DETAIL_CONSTEXPR` 36 行；C++14 档 `mutex`/`once_flag` 的 constexpr 构造是项目有意实现（对齐 GCC 6.4）；C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空（既有 B#31） | B-5；不重开 B#31 |
| `noexcept` | 公开 API 对齐 GCC 6.4（`mutex::lock` 等 `noexcept` 与 `std` 一致；`thread`/`future` 见 1.1.9）；C++98 档 `CXX14_DETAIL_NOEXCEPT` 为空 | 无 P0 |
| `[[noreturn]]` | 公开消费点：`future.hpp:614` 声明/`:4918` 定义 `__throw_future_error` 经 `CXX14_NORETURN`（C++14→`[[noreturn]]`；C++98/11 平台属性） | 合规；与 1.1.8 属性口径一致 |
| `[[deprecated]]`/`[[carries_dependency]]` | 公开消费点 0（全库 grep）；GCC 6.4 concurrency 头亦无 `[[deprecated]]` 公开接口；无公开 `carries_dependency` 接口 | 无项可审，登记为「零消费」事实（与 1.1.8 C 行一致，不新增 C） |
| 静态数据成员 | `defer_lock`/`try_to_lock`/`adopt_lock` 3 个 `static const CXX14_DETAIL_CONSTEXPR` 对象（`mutex.hpp:471/474/477`），C++11/C++14 有定义，无未定义 ODR 风险（1.1.9 link/ODR 测试覆盖） | 无 P0 |
| 类外定义 | `once_flag` 三态机等无新增类外定义；`future.hpp`/`condition_variable.hpp` 既有定义保持 | 无 P0 |
| 默认实参/SFINAE | `launch` 等枚举模拟、`async`/`promise` 重载；`future<T>`/`shared_future<T>` 模板参数与默认实参 | 无 P0；`~` 返回类型行文更正见 §6 |
| 变量模板 | concurrency 公开头 0 处 | 不适用（C++14 变量模板面无公开 API；登记为不适用） |
| `thread_local`/TLS | concurrency 公开头 0 处 TLS 载体（唯一注释 `thread.hpp:72`「不做 `thread_local`」）；GCC 6.4 在 `<mutex>` `__once_callable`/`__once_call` 用 `__thread`，本库 `once_flag` 用 mutex+cond 三态机、不依赖 TLS；native key TLS 仅在 `detail/platform/os/**`（1.1.8 C 行） | 无公开 API 缺口；不新增公开 TLS API |
| 对齐 | 当前 `mutex`/`once_flag`/条件变量/`thread::id` 尺寸对齐：x64（mutex 40/8、once_flag 96/8、id 8/8 等）与 i386（mutex 32/4、once_flag 76/4 等）实测已锁入 `CONTRACT` 证据与负向/回归；`CXX14_ALIGNOF*` 映射在 1.1.8 cstddef 已审 | 无 P0（见 §8） |
| 标准属性公开消费 | 同 1.1.8（`[[noreturn]]` 经宏；`deprecated`/`carries_dependency` 零消费） | 无 P0 |

## 3. P0 判定与修复

### 3.1 P0-1：锁标签默认构造非平凡/非字面（已修）

- 现象（修前）：`defer_lock_t`/`try_to_lock_t`/`adopt_lock_t` 在 C++14 档为 `explicit CXX14_DETAIL_CONSTEXPR X() { }`（用户提供空体构造）；`static_assert(is_trivial<defer_lock_t>::value)`、`is_trivially_default_constructible`、`is_literal_type` 均为 0；GCC 6.4 `bits/std_mutex.h:132/135/139` 为 `explicit X() = default;`，三类 `is_trivial`/`is_literal_type` 均为 1（标签对象 `:142-147` 为 `constexpr X x { };`）。
- 判定：属公开类型属性（C++14 `[thread.lock]`/`[meta.unary.prop]` 可观察），可修 → P0。
- 修复（`mutex.hpp:434-468`）：在 `#if CXX14_TT_CXX11` 档将三标签默认构造改 `explicit X() = default;`（C++11 与 C++14 均平凡/字面，与 GCC 6.4 C++11、C++14 一致）；C++98 档保留空体构造（无 `= default` 语法，近似 → B-5）。标签对象保持 `static const CXX14_DETAIL_CONSTEXPR X x = X();`（C++14 `constexpr` 对象，C++11 `const` 字面对象；语义等价）。
- 验证：`tests/cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp` `TEST(ConcurrencyTypeMemberAttr, LockTagTraitsAndConstantsMatchGcc64)`：与 `::std` 对拍 `is_trivial`/`is_trivially_default_constructible`/`is_literal_type`/`is_empty`/`sizeof`/`alignof`，`constexpr` 默认构造、`decltype(&cxx14::defer_lock)`、运行期/动态地址稳定与互异。g++/clang++ C++14 x64 与 `-m32` PASS。

### 3.2 P0-2：`mutex`/`once_flag` 拷贝封印形态与 GCC 6.4 不一致（已修）

- 现象（修前）：`mutex`（经 `__mutex_base` 与自身）与 `once_flag` 的拷贝构造/拷贝赋值在 C++11+ 档为 private 未定义声明；`is_copy_constructible`/`is_copy_assignable` 虽为假，但 GCC 6.4 为公开 `= delete`（`bits/std_mutex.h:97-98`、`<mutex>:570-572`）；且私有未定义声明使 `is_trivially_copyable` 为假（GCC 6.4 的 `= delete` 不影响其余平凡性 → 真）。错误形态（`private` vs `deleted`）与可观察类型属性均偏离 `[thread.mutex.class]`/GCC 6.4。
- 判定：公开类型属性/错误形态，可修 → P0。
- 修复（`mutex.hpp:113-121,169-177,1126-1136`）：`#if CXX14_TT_CXX11` 档：`__mutex_base`、`mutex`、`once_flag` 的拷贝构造/拷贝赋值改 `= delete`；`#else`（C++98）保留私有未定义声明不变（C++98 无 `= delete`，与 1.1.9 及负向 #3/#6 私有路径兼容）。
- 验证：`TEST(ConcurrencyTypeMemberAttr, MutexAndOnceFlagTrivialityAndSealMatchGcc64)`（`is_trivially_copyable`/`is_trivially_destructible`/`is_literal_type`/`is_standard_layout` 等按 GCC 6.4 基线固定断言；`is_copy_constructible`/`is_copy_assignable` 以负向锁 `= delete`）；负向 #31–#34 以 `NEG-STD: c++14` 断言拷贝 `= delete` 诊断；旧负向 #3/#6（C++98 默认档）继续 PASS。final 收口后不再以宿主 `::std::mutex`/`::std::once_flag` 作平凡性 oracle（见 §8 第 8 项）。
- 回归：1.1.9 的 `concurrency_cxx14_link_odr_test`/`constexpr_test`/`attributes_align_test`/`noexcept_test`/`override_final_test`/`traits_test` 全 PASS；`mutex_test`/`condition_variable`/`future`/`thread`/`shared_mutex` 的 unit 19 TU/224 TEST 与 regression 3 TU/11 TEST 全 PASS。

## 4. 测试变更

### 4.1 新增 `tests/cxx14/concurrency/concurrency_cxx14_type_member_attr_test.cpp`

- 458 行，5 `TEST`，66 `static_assert`，18 `EXPECT_*`/`ASSERT_*`，10 个 `// CONTRACT: concurrency:<行>` 标记（:8/:31/:5/:10/:37/:24/:36/:22/:38/:39）。
- `TEST`：
  1. `LockTagTraitsAndConstantsMatchGcc64`（P0-1 属性对拍、constexpr 构造、标签对象地址/decltype）；
  2. `MutexAndOnceFlagTrivialityAndSealMatchGcc64`（P0-2 封印与平凡性/字面性、尺寸对齐；平凡/字面值按 GCC 6.4 固定，final 收口见 §8）；
  3. `MutexFamilyStandardBehavior`（`mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`shared_timed_mutex` 的 copy 不可、`noexcept`、standard-layout/可运行行为、`!is_literal_type` 等 B-1 边界；final 收口删除宿主四类互斥量析构平凡参照断言，见 §8）；
  4. `LaunchTildeAndCarrierBoundary`（`~launch` 返回 `launch`、值 `-2/-3/-4`；四枚举载体 `is_enum=0`/trivial/POD 边界、枚举值、`_all_bits`、`&/|/^` 运算与 `==` 返回值）；`CONTRACT` 标记 :22/:38 等；
  5. `TagMoveDerivedTraitsAreBoundary`（五类 tag 移动与 `future<T>` 移动属性、`is_move_*` 边界；tag 移动语义与 `thread` swap/`unique_lock`/`shared_lock` 运行期转移）。
- 严格档编译配置：`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests`（gtest 头/静态库）；`-m32` 同参数 + 32 位 gtest 对象。

### 4.2 新增负向 4 条（`tests/negative/concurrency/`，`// NEG-STD: c++14`）

| # | 文件 | 行数 | 触发 | `NEG-LINE` / `NEG-EXPECT` |
|---|---|---|---|---|
| 31 | `neg_mutex_copy_ctor_deleted.cpp` | 21 | `cxx14::mutex b(a);` | `deleted` 或 `cannot be copied` 或 `private` |
| 32 | `neg_mutex_copy_assign_deleted.cpp` | 21 | `b = a;`（mutex） | 同上 |
| 33 | `neg_once_flag_copy_ctor_deleted.cpp` | 20 | `cxx14::once_flag b(a);` | 同上 |
| 34 | `neg_once_flag_copy_assign_deleted.cpp` | 20 | `b = a;`（once_flag） | 同上 |

- 均只做 `-c` 编译失败检查（不伪造链接时机）。负向总数 30→34；g++/clang++ 均 34/34 PASS。

### 4.3 既有测试重跑（未改动用例）

| 套件 | 结果 |
|---|---|
| `tests/cxx14/concurrency/` 既有 6 TU（41 TEST） | g++/clang++ C++14 x64、`-m32` 全 PASS；C++98/C++11 不适用（cxx14 目录仅 C++14） |
| `tests/unit/concurrency/` 19 TU | C++98 严格档 g++/clang++ 22 TU（含 regression）全 PASS（224+11 TEST） |
| `tests/negative/concurrency/` 旧 30 条 | g++/clang++ 全 PASS（默认 C++98 档，不回归） |
| 回归/其它 | `tests/regression/concurrency/` 3 TU 全 PASS |

### 4.4 探针与原始证据（scratch，不入库）

- `/home/wpx/桌面/tmp/cxx14-1110-w118b-3/`：`probe_tt.cpp`（宿主 std vs cxx14 类型属性，C++14 g++/clang++ 双跑，输出 `out_gcc.txt`/`out_clang.txt`）；`probe_11_14.cpp`（C++11/C++14 两档）；`probe_copy.cpp`（平凡性/封印语义）；`strict/{run_cxx14.sh,run_cxx14_32.sh,run_std.sh}`。
- 探针关键观测（C++11/C++14 两档，g++ 与 clang++ 逐字节一致）：C++14 修后 3 标签 `T/tdc/tc/lit/empty=1`、`mutex` `tc=1/td=1/lit=1/copy=0`、`once_flag` `tc=1/td=1/lit=1/copy=0`；C++11 档标签 `T/tdc/tc/lit=1`、`mutex`/`once_flag` `tc=0, lit=0`（`CXX14_DETAIL_CONSTEXPR` 为空、C++11 标签 `= default` 已生效，既有 B#31/B-5）；四枚举载体 C++14 `T=0, tc=1, lit=1, is_enum=0`、C++11 `lit=0`。
- 尺寸/对齐探针 `probe_sizes.cpp`（g++ 15.2.0，x64 / `-m32`）：`mutex` 40/8、24/4；`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex` 40/8、24/4；`once_flag` 96/8、76/4；`thread` 8/8、4/4；`thread::id` 8/8、4/4；`launch` 4/4、4/4；`condition_variable` 48/8、48/4；`condition_variable_any` 64/8、56/4；`defer_lock_t` 1/1；`future<int>` 16/8、8/4；`promise<int>` 32/8、16/4；`packaged_task<int()>` 16/8、8/4。

## 5. B 类边界与 C 类（登记，不改）

| 编号 | 类别 | 内容 | 证据 | 处置 |
|---|---|---|---|---|
| B-1 | B | 递归/定时/共享互斥量（`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`shared_timed_mutex`）类型属性：GCC 6.4 以静态初始化宏 + `= default` 构造/析构（`<mutex>:64-88,91-100,175-185`、`<shared_mutex>:146-205`）为 trivial/triv_d/literal；本库为运行期 `native_*_init`/`native_rwlock_init`/`destroy` → `T/tc/d/lit=0` | `concurrency_cxx14_type_member_attr_test.cpp` `MutexFamilyStandardBehavior`；GCC 6.4 行号；`mutex.hpp`/`shared_mutex.hpp` 现状 | 不改共享平台头；需平台静态初始化设施（rwlock 无静态值、timed_mutex/recursive 无静态值入口等），跨模块协作事项，与既有平台层 B 类边界同源 |
| B-2 | B | `once_flag` 布局/尺寸（三成员 `mutex`+`cond`+`int`：x64 96/8、i386 76/4；GCC 6.4 单 `__native_type` 4/4） | 契约行 #37；`MutexAndOnceFlagTrivialityAndSealMatchGcc64` | 实现定义/语义需要（三态机）；维持 |
| B-3 | B | 四枚举载体 `struct`+`enum _enum` 模拟：`is_enum/is_trivial/is_pod/tdc=0`（GCC `enum class`=1）；`lit/tc=1` 对齐 | 契约行 #38；`LaunchTildeAndCarrierBoundary`；探针 | 维持既有 enum 模拟边界（#13/#20–#22 同源） |
| B-4 | B | tag 移动：`thread`/`promise`/`packaged_task`/`unique_lock`/`shared_lock` 的 `is_move_constructible`/`is_move_assignable=0`；`future<T>` `is_move_assignable=0`；GCC 6.4 全 1 | 契约行 #39；`TagMoveDerivedTraitsAreBoundary` | 既有 tag 载体协议（1.0.5 口径）；维持 |
| B-5 | B | C++11 档：标签已平凡/字面（同 GCC 6.4 C++11），但 `mutex`/`once_flag`/四枚举载体 `is_literal_type=0`（`CXX14_DETAIL_CONSTEXPR` 空，GCC 6.4 C++11=1）；C++98 档标签无 `= default` 为 `{}` 近似 | 探针 `probe_11_14.cpp`；严格 C++11 42/44（两处告警为预存，见 §8） | 既有 B#31 不重开；补登 C++98 近似 |
| C（既有） | C | 1.1.8 已登记匿名/属性/TLS 平台 C 行不重开；本轮公开头无新增 C | — | 无新增 C |

## 6. P1 / P2 与契约交接

- **P1**：0 项。
- **P2（已落盘）**：
  1. 新测试 `concurrency_cxx14_type_member_attr_test.cpp`（见 §4.1）；负向 #31–#34（见 §4.2）。
  2. 契约 `docs/test-contract/concurrency.md`（本模块契约，533→599 行）：
     - §0 统计：mutex 1544→1582 行、合计 8244→8282 行；A/B 契约行 33→39（A18/B18/C3/D0）、B 边界 15→18；cxx14 6 TU/41 TEST→7 TU/46 TEST；负向 30→34；更新完成状态与 1.1.10 段落；检查基线/标记计数更新。
     - §1 表：行 10（`once_flag`：删「拷贝构造/赋值 public 未定义」旧 B 表述，改为 C++11+ `= delete` 对齐 GCC 6.4；C++98 仍 private）、行 31（`~launch`：改「返回 `launch`，值等价 int 取反 -2/-3/-4；GCC 6.4 `future:151-152`」）、新增行 36–39（B-1..B-4）。
     - §3 负向：30→34 条，新增 #31–#34（表 + 注 + 负向总表），#6/§3 注更新 C++98 private / C++11+ `= delete`。
     - §6 计数；§7.5/§12.2/§12.6/§15.1 位置 `~` 旧文「int 取反」按 GCC 6.4 `future:151-152` 更正为「返回 `launch`、值等价 int 取反 -2/-3/-4」（历史 1.1.9 行文事实错误，1.1.10 报告 §2/§8 说明；不改 1.1.9 报告/三机报告）。
     - 新增 `## 16. 1.1.10 类型 / 成员 / 模板属性审查（task-239，worker w118b-3）`：16.1 P0-1/P0-2、16.2 `~` 更正、16.3 B-1..B-5 表、16.4 改动/测试/计数、16.5 未改动/跨模块、16.6 验证、16.7 未执行/遗留。
  3. 新报告 `docs/验证/1.1.10/concurrency.md`（本文件）。
- **供 lead/umbrella-version 汇总的契约增量**：
  - 本模块契约为 `docs/test-contract/concurrency.md`（已自洽更新至 16 节）；`docs/test-contract/cxx14.md`（251 行，lead/task-256）仅泛化列 concurrency，不含 cxx14 测试计数，本次无必须行；如需在 `cxx14.md` 记录 1.1.10 轮次进展，可加一行「1.1.10 concurrency：P0 2 已修（标签平凡性/拷贝 `= delete`）、B-1..B-5、cxx14 7 TU/46 TEST、负向 34；`~` 返回类型口径更正；报告 docs/验证/1.1.10/concurrency.md」。**未改 `cxx14.md`**。
  - 1.1.10 层的 `docs/验证/1.1.10/README.md` 中 concurrency 行仍为「待处理」，归 lead/T1 更新；无需本任务改。
  - `docs/API分析/concurrency.md` 等（1.1.9 已更新）是否同步 1.1.10 计数（7 TU/46 TEST、34 负向）由 lead 决定；本任务未改（写域外）。
  - 跨模块共享：B-1 若未来要收敛，需 lead 授权共享平台层（`detail/platform/os/**`）及 `detail/concurrency/backend` 静态初始化接入；本轮未动。

## 7. 验证与证据（真实执行，2026-12-24，本机）

> 环境：`g++ (Ubuntu 15.2.0)`、`clang++ 22.1.2`，Linux x86_64；`-m32` 使用 32 位 gtest 对象（`/home/wpx/桌面/tmp/cxx14-119-build-w118b-3/gtest32/`）。命令摘要与结果如下，完整日志在 scratch `/home/wpx/桌面/tmp/cxx14-1110-w118b-3/strict/`。

| 验证项 | 命令（摘要） | 结果 |
|---|---|---|
| C++14 严格档 x64 | `bash strict/run_cxx14.sh`（g++ / clang++，`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest` 链接 `libcxx14_gtest.a`/`gtest_main.a`，7 TU） | `g++`: 7/7 TU PASS，46/46 TEST；`clang++`: 7/7 PASS，46/46 TEST |
| C++14 严格档 `-m32` | `bash strict/run_cxx14_32.sh`（同上 + `-m32` 与 32 位 gtest） | `g++`: 7/7 PASS，46/46；`clang++`: 7/7 PASS，46/46 |
| C++98 严格档（unit+regression） | `bash strict/run_std.sh c++98`（g++ / clang++；`-std=c++98 -O2 … -pthread`，22 TU） | `g++`: 22/22 PASS（224+11 TEST）；`clang++`: 22/22 PASS（224+11 TEST） |
| C++11 严格档（unit+regression） | `bash strict/run_std.sh c++11`（19 unit + 3 regression = 22 TU × g++/clang++，`-std=c++11 -O2 … -pthread`；cxx14 目录需 C++14 不参与） | 42/44 PASS；仅 `unit/shared_future_test` 在 g++/clang++ 各 1 次编译失败，均因预存 `-Werror=deprecated-copy`（`future.hpp:2656` 用户提供拷贝构造致隐式 copy-assign 弃用，见 §8；非本次改动） |
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module concurrency --cxx g++` | 34/34 PASS（FAIL 0） |
| 负向（clang++） | 同上 `--cxx clang++` | 34/34 PASS（FAIL 0） |
| 纯净度 x4 | `python3 tools/test_purity.py --repo . --module cxx14 --gate`；`--module concurrency --gate` | 16/16 PASS ×2（FAIL 0） |
| 契约引用 | `python3 tools/check_contract_refs.py --repo . --module concurrency` | 5/5 PASS（§1 可解析、标记指向真实 A/B 行、标记文件含 `TEST()`、格式合法） |
| 包含粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（1564 条 cxx14 include / 21 头 / 0 细粒度 detail） |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | 本次核对时 total=1250 derived=68 self=1182 bad=0（随后并发 worker 新增文件，复核时 1259/68/1191 bad=0） |
| 空白 | `git diff --check` | rc=0 |
| 独立构建 + ctest | `cmake -S . -B /home/wpx/桌面/tmp/cxx14-1110-w118b-3/build -G Ninja -DCMAKE_BUILD_TYPE=Release` + `ninja` + `ctest -R concurrency --output-on-failure` | `ninja` rc=0；`ctest -R concurrency`: **30/30 PASS**（`100% tests passed, 0 tests failed out of 30`，Total Test time 4.58–4.61s）；全量 ctest 其余模块由 lead 汇总 |
| 改动核对 | `git diff --numstat`、`git status --short` | `include/cxx14/concurrency/mutex.hpp` +43/−5；`docs/test-contract/concurrency.md` +81/−15（599 行）；新增 2 文件 + 4 负向；无其它模块改动 |

- 属性探针结果补充：`strict/probe_11_14.cpp`（C++11/C++14 两档，g++/clang++）见 §4.4；`probe_tt.cpp` 对拍宿主 `::std` 与 `cxx14` 的 18 类/枚举/标签属性。
- 注：`independent build` 目录在 scratch，不在仓库；构建仅本机简单验证，非三机。

## 8. 跨模块、风险与交接

1. **B-1（递归/定时/共享互斥量平凡性/字面性）**：与 GCC 6.4 的差异源于运行期 native init/destroy。现有平台设施：`detail/platform/os/posix/gthread.hpp:74-82` 有 `CXX14_GTHREAD_MUTEX_INIT`/`CXX14_GTHREAD_COND_INIT`/`CXX14_GTHREAD_RECURSIVE_MUTEX_INIT`；`detail/platform/os/concurrency_backend.hpp:198-243` 有 `mutex_init_value()`/`cond_init_value()`，`recursive_mutex_init()` 经 `CXX14_GTHREAD_RECURSIVE_MUTEX_INIT` 运行期拷贝；**无** `recursive_mutex`/`timed_mutex` 的静态初始化值入口，**无** `CXX14_GTHREAD_RWLOCK_INIT` 及 rwlock 静态值（`__shared_mutex_pthread` 仍运行期 `native_rwlock_init`/`destroy`）。若修需在共享平台层（`detail/platform/os/**`、`detail/concurrency/**`）新增静态初始化值并改 `mutex.hpp`/`shared_mutex.hpp` 多处分枝——属共享/跨模块改动，本轮按计划只登记 B、不改共享头，回报 lead 决策。
2. **预存 C++11 严格档告警**：`tests/unit/concurrency/shared_future_test.cpp` 在 `-Werror` 下触发 `-Wdeprecated-copy`（`future.hpp` 用户提供 `shared_future(const shared_future&)` → 隐式 copy-assign 弃用）；与本次改动无关（C++14 档无此告警），非项目默认构建配置，未改；建议后续轮次或专项处理。
3. **`~` 返回类型旧文**：`docs/验证/1.1.9/concurrency.md` 与契约旧行将 `operator~` 写成「int 取反」；本地 GCC 6.4 `future:151-152` 实际返回 `launch`（值等价 int 取反 -2/-3/-4），我方实现/1.1.9 数值断言均与 GCC 一致。已在 1.1.10 契约 §16.2 与旧行更正、本报告 §2/§6 说明；**不回改** 1.1.9 报告/三机报告（历史交付）；lead 可在汇总时引用。
4. **`docs/验证/1.1.9/concurrency.md` 不动；`docs/验证/1.1.10/README.md` 索引与 `docs/API分析/concurrency.md` 计数由 lead 决定是否同步**；`docs/test-contract/cxx14.md` 未改（写域外）。
5. **宿主版本差异**：宿主 libstdc++ 15 的 `recursive_mutex`/`timed_mutex`/`shared_timed_mutex` 为 trivially destructible/literal（与 GCC 6.4 一致），`once_flag` 布局不同仅作补充；本库实现定义项锁 GCC 6.4（`B-2`、`B-1` 已登记）。
6. **未改共享平台头**：`include/cxx14/detail/platform/**` 与 `include/cxx14/concurrency/{future,condition_variable,thread,shared_mutex,concurrency}.hpp` 行数不变（`future.hpp` 等）；仅 `mutex.hpp` 改动。
7. 与其它 1.1.10 模块写域无重叠（`tests/unit/concurrency/**`、`tests/cxx14/concurrency/**`、`tests/negative/concurrency/**`、`docs/test-contract/concurrency.md`、本报告）；`tests/negative/concurrency/` 新增 4 文件不与其它 worker 冲突（`git status` 中其它模块改动为并发 worker 产物，未触碰）。
8. **final 收口修订（宿主 std 实现定义 oracle 去化，`cc508d85`）**：三机预验证发现本测试以宿主 `::std::mutex`/`::std::once_flag` 及四类互斥量的平凡性作 oracle 不跨库成立——libc++ 的 `std::mutex` 平凡复制/析构/字面为 `0/0/0`、`libstdc++-darwin` 的 `timed_mutex`/`recursive_timed_mutex`/`shared_timed_mutex` 非平凡析构（MinGW libstdc++ 亦不同），而 GCC 6.4/Linux libstdc++ 为 `1`。修订：① `MutexAndOnceFlagTrivialityAndSealMatchGcc64` 删除与 `::std::mutex`/`::std::once_flag` 的 `is_trivially_copyable`/`is_trivially_destructible`/`is_literal_type`/拷贝不可用性对拍，改为固定断言 `cxx14::mutex`/`cxx14::once_flag`：trivially copyable、平凡析构、literal、标准布局、不可拷贝、默认构造 noexcept（GCC 6.4 `= delete` + 默认化析构）；② `MutexFamilyStandardBehavior` 删除「宿主四类 std 互斥量析构平凡」参照断言，cxx14 的 B 边界固定值（`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`/`shared_timed_mutex` 析构非平凡）保持不变；③ 标签类型与 `::std` 的标准强制属性对拍保留。库头 0 改动，测试计数不变（5 TEST）；本机 g++/clang++ 严格档复验 5/5 TEST PASS；三机结果见 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告）。

## 9. 结论与未执行声明

### 9.1 结论

- concurrency 模块 1.1.10 审查完成：**P0 2 项已修**（标签默认构造 `= default`；`mutex`/`once_flag` 拷贝 `= delete`），P1 0 项，B 类新增 5 项（B-1..B-5），C 无新增；P2 测试/负向/契约/报告已落盘。
- 公开行为不回退：C++98 严格档 22/22 TU PASS，C++14 严格档（g++/clang++，x64 与 `-m32`）7/7 TU、46/46 TEST PASS，负向 34/34 ×2，purity/contract/includes/license/ctest 全绿；改动仅 `mutex.hpp`（+43/−5）+ 契约 + 新测试/负向。
- 未 commit、未切分支；工作区保留给 lead 汇总（按任务要求）。

### 9.2 未执行声明

- **未实机（本报告范围）**：Win32/MSVC、macOS/AppleClang、CentOS6 老编译器；三机 8 配置由 lead 统一执行并记录于 `docs/验证/1.1.10-three-machine.md`（final8 归档 `89f822584dd4dc1616360a40fd9de040`，源码 `cc508d85`，最终三机报告），本报告不重复记录三机结果；本轮未跑 `-m32` 之外的其它 ABI/平台。
- **未重跑**：TSan/ASan/UBSan、覆盖率/变异门禁、全仓 ctest（仅 `-R concurrency` 30 项）；`coverage_report` 未更新。
- **未验证**：GCC 6.4 实际编译（本地仅有 aarch64 配置）；三机交叉验证；`cxx14.md`/`README` 索引/`API分析` 同步由 lead 处理。
- 本报告所有命令均为本机 2026-12-24 真实执行结果；scratch 路径不入库。
