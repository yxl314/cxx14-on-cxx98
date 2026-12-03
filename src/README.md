# cxx14::smart_ptr —— 纯 C++98 的 C++14 智能指针

把 GCC 6.4 libstdc++ 的智能指针实现**逐条改造**成纯 C++98，并配套四个自研基础模块。
构建与运行只需要一个支持 C++98 的编译器，不需要 C++11 及以上标准，也不依赖
libstdc++ 内部头文件。

> **文档口径（零容忍整改期；历史证据，非当前基线）**：本文“GCC 6.4 原生测试集/验证”等节的
> PASS、FAIL-LIB、SKIP、ctest 计数均为**历史实测记录**，不是当前通过依据。仓库当前处于零容忍
> 整改期：白名单/allowlist/跳过/已知差异/FAIL-LIB 放行口径已全部废止或列入 must_fix；当前 main 上
> 测试与门禁尚未按当前基线重跑，**门禁在违规清零前应 FAIL**；92+2 组跨系统矩阵尚未重跑。
> 历史 PASS 一律不得引用为“已通过/可放行”依据。历史快照统一口径见 [`docs/历史文档索引.md`](../docs/历史文档索引.md)（其中 src/config/cross_matrix 文档本次也已按同一口径清理）。

## 结构

```
src/
├── include/cxx14/                      模块化头文件树（两级公开面）
│   ├── cxx14.hpp                       伞头（唯一推荐入口）
│   ├── version.hpp                     版本标识声明
│   ├── type_traits/
│   │   └── type_traits.hpp             类型萃取模块聚合头
│   ├── move/
│   │   └── move.hpp                    移动语义模块聚合头（tag/rvalue/move）
│   ├── variadic/
│   │   ├── typelist.hpp                类型表细头
│   │   └── variadic.hpp                可变参数模块聚合头（construct + 元数宏）
│   ├── atomic/
│   │   └── atomic.hpp                  原子与锁模块聚合头
│   ├── smart_ptr/
│   │   ├── smart_ptr.hpp               智能指针模块聚合头
│   │   ├── unique_ptr.hpp              改造自 GCC bits/unique_ptr.h
│   │   ├── shared_ptr_base.hpp         改造自 GCC bits/shared_ptr_base.h（控制块）
│   │   ├── shared_ptr.hpp              改造自 GCC bits/shared_ptr.h
│   │   └── shared_ptr_atomic.hpp       改造自 GCC bits/shared_ptr_atomic.h
│   └── detail/                         库内部实现（不承诺兼容）
│       ├── ext_shim.hpp / ext_shim_end.hpp     libstdc++ 内部名字的 C++98 兼容层
│       ├── nullptr_obj.hpp             C++98 nullptr 对象（system_header 隔离 g++9 告警）
│       ├── ext_shim_variadic.hpp / variadic_pp.hpp   变参宏隔离小头（system_header）
│       ├── pre47_compat.hpp            GCC < 4.7 兼容垫片
│       └── tuple.hpp                   两元素 tuple（unique_ptr 支撑件）
├── src/libs.cpp               版本标识（库本体 header-only）
├── tests/                     测试（gtest 1.8.1 + CTest，见下）
│   ├── unit/<模块>/           单元测试（C++98；每个 *_test.cpp 一个 CTest 用例）
│   ├── integration/<模块>/    集成测试（composite/ 复合场景；composite/cross/ 多 TU/编译门禁）
│   └── negative/              「必须编译失败」负向用例（216 例）
├── tools/                     测试运行器 / 保真度审计 / 布局与测试包含守卫 / el6_ci.py / probe/
├── third_party/gcc-6.4/       GCC 6.4 基线头 + C++14 参考源码 + GCC 测试集
└── third_party/googletest/    vendored GoogleTest 1.8.1（最后一个支持 C++98 的版本）
```

## 包含方式（两级公开面）

```cpp
#include <cxx14/cxx14.hpp>                // 伞头：推荐入口（全部模块）

// 按模块只包含模块聚合头：
#include <cxx14/smart_ptr/smart_ptr.hpp>  // 智能指针（自动引入 type_traits/move/variadic/atomic）
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>
```

**不要**直接包含细头（`variadic/typelist.hpp`、`smart_ptr/unique_ptr.hpp` 等）或
`detail/` 实现头——它们不承诺兼容；该纪律由 `tools/check_layout.py` 机器校验
（ctest 用例 `layout_guard`）。**测试自身也遵守同一纪律**：测试只能 include 伞头或
模块聚合头，不能更细；由 `tools/check_test_includes.py`（ctest 用例
`test_include_guard`）机器校验。

## 基础模块

| 模块 | 内容 | 关键约束 |
|---|---|---|
| `type_traits/type_traits.hpp` | 常量/逻辑/分类/变换/关系 trait、`declval`、静态断言；**对齐 C++14 `<type_traits>`**：59 个公开名实现、62 项记录不模拟 | **不使用** `__is_class`/`__is_base_of`/`__is_convertible` 等编译器内建；`is_empty` 为 `sizeof==1` 近似；见 [`docs/cxx14差分-01-类型萃取.md`](../docs/cxx14差分-01-类型萃取.md) |
| `move/move.hpp` | `tag<T>`（调用点标记）、`rvalue<T>`（工厂载体）、`move()` 多入口；**C++14 移动语义能力**：const/volatile 降级、`move_if_noexcept`、`fwd/forward`、`swap`、`exchange` | 移动 = `T(const tag<T>&)`；普通左值不允许 move 静默降级为拷贝；const/volatile 左值按 C++14 语义降级、消费端拒绝 move-only；见 [`docs/cxx14兼容说明.md`](../docs/cxx14兼容说明.md) |
| `variadic/` | `typelist` 算法（`typelist.hpp`）、`variadic::construct<T, TL>`（0~8 元，含 `in_place`）与 `CXX14_TYPELIST(...)`（`variadic.hpp`） | 实参按 `const&` 转发；移动实参写 `cxx14::move(x)` |
| `atomic/atomic.hpp` | `atomic<T>`/`atomic<T*>`/`atomic_flag`/`memory_order`/`spinlock`/`lock_guard`/`refcount_ops`；**对齐 C++14 `<atomic>`**：37 个类型别名、10 个锁宏、全部自由函数/栅栏、`atomic_init`/`kill_dependency` | 后端按 `__atomic_*` → `__sync_*` → 自旋锁自动降级；32 位 8 字节原子自动避开；见 [`docs/cxx14差分-04-并发套件.md`](../docs/cxx14差分-04-并发套件.md) |

## 智能指针

```cpp
#include <cxx14/smart_ptr/smart_ptr.hpp>

cxx14::unique_ptr<int> p(new int(1));
cxx14::unique_ptr<int> q(cxx14::move(p));                       // 移动（tag 入口）
cxx14::unique_ptr<int> r(cxx14::make_unique<int>(2));           // 工厂：直接初始化
cxx14::unique_ptr<int[]> a(new int[3]);                         // 数组形制

cxx14::shared_ptr<int> s(cxx14::make_shared<int>(3));
cxx14::weak_ptr<int>   w = s;
cxx14::shared_ptr<int> l = w.lock();
```

由 GCC 6.4 源码改造保留的核心设计：

- `default_delete` 主/数组两形制，`unique_ptr<T,D>` + `unique_ptr<T[],D>` 偏特化、转换移动、六个比较；
- `_Sp_counted_base` 强/弱计数分离、`dispose`/`destroy` 两段式、`_Sp_counted_ptr` /
  `_Sp_counted_deleter` / `_Sp_counted_ptr_inplace`（make_shared 单次分配 + 就地构造）、
  `_Sp_make_shared_tag`、`__shared_count` / `__weak_count` / `__shared_ptr`；
- aliasing 构造、`enable_shared_from_this`、`owner_before`/`owner_less`、
  `static/dynamic/const_pointer_cast`、`get_deleter`、`bad_weak_ptr`；
- `shared_ptr_atomic.hpp` 的 `atomic_load/store/exchange/compare_exchange_*` 自由函数。

## 与 C++14 `std` 的差异（C++98 降级，均已在头文件注释中标注）

| 项 | 说明 |
|---|---|
| 右值引用 | `cxx14::move(x)` 返回 `tag<X>`；移动构造/赋值以 `const tag<X>&` 入口表达 |
| 工厂返回值 | `make_unique` / `make_shared` 返回 `rvalue<...>` 载体，**必须直接初始化** |
| `nullptr_t` | 不提供；空指针用默认构造 / `(T*)0` / `reset()` |
| 可变参数 | make_unique 支持 0~8 元，make_shared/allocate_shared 0~4 元 |
| 哈希/流输出 | 不提供 `std::hash` 特化与 `operator<<`（C++98 无 std::hash 主模板） |
| `atomic_*` 锁策略 | GCC 的三档 `_Lock_policy` 折叠为原子一档（正确性不变，单线程略慢） |
| 分配器 | 不调用 `allocator_traits::construct/destroy`，改用 placement new/显式析构 |
| 删除器移动 | 移动构造/赋值中删除器按拷贝处理（C++98 无删除器移动构造） |

## 构建与测试

```bash
mkdir -p build && cd build
cmake ../src
cmake --build . -j
ctest --output-on-failure
```

CMake 最低版本为 **2.8.12**（CentOS6 的 cmake 2.8.12.2、Ubuntu16 的 3.5.1 与现代 CMake 均已验证）；
老 CMake 不支持 `cmake -S/-B`，请使用上面的 `mkdir build && cd build && cmake ../src` 写法。

```bash
```

编译选项 `-std=c++98 -Wall -Wextra -pedantic` 由库的 INTERFACE 属性带出，
使用者只需 `target_link_libraries(app cxx14::smart_ptr)`。

GCC 6.4 原生测试集（若 `tools/run_gcc_tests.py` 存在）：

```bash
python3 src/tools/run_gcc_tests.py --profile cxx98
```

## 溯源与许可

`include/cxx14/smart_ptr/unique_ptr.hpp`、`shared_ptr*.hpp` 由
`third_party/gcc-6.4/reference/bits/*.h`（GCC 6.4 libstdc++，C++14）逐条改造而来，
保留 GCC 的版权头与 Runtime Library Exception；原始源码与 `vendor.py` 生成脚本
保存在 `third_party/gcc-6.4/reference/` 供对照。

## GCC 6.4 原生测试集

`src/third_party/gcc-6.4/testsuite/` 是 GCC 6.4 libstdc++ 的智能指针测试
（`20_util/{shared_ptr,weak_ptr,unique_ptr,enable_shared_from_this,owner_less,default_delete}`
共 137 个 `.cc`，外加 `testsuite/util/` 辅助头与实现）。运行器
`tools/run_gcc_tests.py` 把它们接到纯 C++98 的 `cxx14::` 实现上。

### 用法

```bash
# 列出 137 个测试及其分类（RUN / SKIP 原因）
python3 src/tools/run_gcc_tests.py --list
# 全量运行（默认 profile=cxx98，jobs=CPU 数）
python3 src/tools/run_gcc_tests.py
# 过滤 / 并行 / 失败早停 / TAP / JSON
python3 src/tools/run_gcc_tests.py --filter shared_ptr/ --jobs 8 --max-fail 3
python3 src/tools/run_gcc_tests.py --tap
python3 src/tools/run_gcc_tests.py --json build/gcc-tests/cxx98/report.json
# 移植期调试：强制执行被静态判为 C++11 的测试，观察适配器漏掉的写法
python3 src/tools/run_gcc_tests.py --no-auto-skip
```

库现在只有纯 C++98 一种构建方式，profile 也只有一个 `cxx98`：
`g++ -std=c++98 -I src/include -I testsuite/util -D_GLIBCXX_ASSERT -pthread`，
不链接任何库支持 TU（`libs.cpp` 只提供版本常量），testsuite/util 的
`testsuite_hooks.cc` / `testsuite_allocator.cc` 照旧预编译后链接。

### 适配器

对每个测试生成"适配副本"到构建目录（`build/gcc-tests/cxx98/tests/<id>/test.cc`），
把 C++11 惯用法机械改写成 C++98：

- `#include <memory>` → `<cxx14/smart_ptr/smart_ptr.hpp>`，`<type_traits>` → `<cxx14/type_traits/type_traits.hpp>`；
- 智能指针/原子自由函数/转型函数：`std::` → `cxx14::`；
- `std::move(x)` → `cxx14::move(x)`，`std::forward<T>(x)` → `x`；
- `nullptr` → `0`（只改代码，跳过字符串/注释），并做 C++98 等价改写：
  空声明 `T p = nullptr` → 默认构造、`p = nullptr` → `p.reset()`、
  `p == nullptr` → `!(p)`、`p != nullptr` → `(bool)(p)`；
- 已有 trait（`is_same/remove_reference/is_convertible/enable_if/declval/true_type` …）
  `std::` → `cxx14::`；
- `std::swap(a,b)` → `cxx14::swap(a,b)`（库为智能指针提供了自由 swap）；
- `using NAME = TYPE;` → `typedef TYPE NAME;`；
- `auto` 的常见形态：`auto x = make_shared/allocate_shared/...` 按工厂返回类型补全；
- `unique_ptr<X> p = make_unique<X>(...)` → 直接初始化（`rvalue<>` 载体契约）；
- 统一补 `<string>/<vector>/<iostream>/<sstream>/<functional>/<algorithm>/...`
  等常见头（原测试依赖 C++14 `<memory>` 的传递 include）；
- 嵌套模板右尖括号 `>>` → `> >`（C++98 语法要求）。

`_GLIBCXX_ASSERT` 让 testsuite 的 `VERIFY` 展开为 `assert`，否则测试的
`main()` 忽略 `test` 变量、断言失败会被静默吞掉。

### 四态结果

| 状态 | 含义 |
| --- | --- |
| `PASS` | 编译 + 运行（或 dg-do compile）成功 |
| `FAIL-LIB` | 测试源码已是 C++98 可表达，失败归因于 **库**（下面有清单） |
| `SKIP-TESTCXX11` | 测试源码依赖 C++11 语法/标准设施，无法机械适配（`&&`、`constexpr`、`decltype`、可变参数模板、`= delete`、`auto`、`std::hash`、`nullptr_t` 比较、`std::ref` 等） |
| `SKIP-HARD` | 与移植无关：DejaGnu 负向测试（22）、`std::auto_ptr`（5）、libstdc++ 私有设施（6）、本移植明确不提供的 `operator<<`（1） |

> 四态是 `run_gcc_tests.py` 的运行分类口径：`FAIL-LIB > 0` 即门禁失败；`SKIP-*` 是测试源码/移植
> 边界分类，**不是通过、不是放行依据**。历史 PASS/FAIL 数字仅作追溯，当前必须按零容忍口径重跑。

**历史基线（旧记录，已过期，不作为当前验收/放行依据）**：下述数字是一次
旧版本运行快照（`g++ 13.3.0 / aarch64-linux-gnu`）。其中的 8 个 FAIL-LIB 最小
复现在历史时点已修复并回归通过（见 `tests/gcc/fail_lib_repros/README.md` 的历史实测
记录与 CTest 注册；**当前状态以重跑为准，历史修复记录不得当当前通过依据**）；
FAIL-LIB 不再有"已知失败清单"口径，门禁只看当次真实运行结果，`FAIL-LIB > 0` 即失败。

```
历史快照：总计 137： PASS 60  FAIL-LIB 8  SKIP-TESTCXX11 35  SKIP-HARD 34
```

| 目录 | 总数 | PASS | FAIL-LIB | SKIP-TESTCXX11 | SKIP-HARD |
| --- | ---: | ---: | ---: | ---: | ---: |
| shared_ptr | 79 | 36 | 7 | 17 | 19 |
| weak_ptr | 7 | 3 | 0 | 2 | 2 |
| unique_ptr | 40 | 17 | 1 | 11 | 11 |
| enable_shared_from_this | 7 | 3 | 0 | 4 | 0 |
| owner_less | 1 | 1 | 0 | 0 | 0 |
| default_delete | 3 | 0 | 0 | 1 | 2 |

**FAIL-LIB = 0 才是"纯 C++98 可表达的测试全部通过"**。下表是上述历史快照中
8 个 FAIL-LIB（7 个根因）的**历史记录（已过期）**，仅用于追溯；当前状态以当前 main 重跑为准，
不得据此豁免任何失败：

| 测试 | 根因 | 最小复现 |
| --- | --- | --- |
| shared_ptr/comparison/less | `__shared_ptr::operator<` 用裸 `<`，未走 `std::less`（GCC 原文用 `std::less<_CT>`，测试依赖 `std::less<A*>` 定制度） | `fail_lib_repros/less_std_less.cpp` |
| shared_ptr/cons/unique_ptr_array | `__shared_ptr(unique_ptr<_Tp1,_Del>&&)` 对数组形制 `_Tp1*` 是 `A(*)[]`，把 `unique_ptr<A[]>::pointer`（`A*`）赋进去失败 | `shared_from_unique_array.cpp` |
| shared_ptr/cons/unique_ptr_deleter_ref_1 | `_Sp_ebo_helper<0, D&>` 派生成员形成"引用的引用"（`D&` 作为删除器类型时） | `shared_from_unique_ref_deleter.cpp` |
| shared_ptr/creation/58594-no-rtti、shared_ptr/misc/42019 | `__shared_ptr(_Sp_make_shared_tag __tag, ...)` 用 `typeid(__tag)`（表达式），`-fno-rtti` 下非法；GCC 原文同样写法但可用 `typeid(_Sp_make_shared_tag)`（类型）替代 | `make_shared_no_rtti.cpp`（加 `-fno-rtti`） |
| shared_ptr/creation/dr402 | `variadic::construct::in_place` 用未限定的 placement new，命中类的 `operator new`；应为 `::new (storage) T()` | `make_shared_class_operator_new.cpp` |
| shared_ptr/creation/private | `allocate_shared` 未调用 allocator 的 `construct/destroy`，私有构造/析构函数不可达（LWG2070 场景） | `allocate_shared_private_dtor.cpp` |
| unique_ptr/cons/ptr_deleter | `unique_ptr<T[]>` 的模板构造函数 SFINAE 不接受空指针常量 `0`（测试原 `nullptr` 被适配成 `0`） | `unique_ptr_array_null_constant.cpp` |

最小复现代码放在 `src/tests/gcc/fail_lib_repros/`（每个文件头部注释写明了现象与
期望修复方向），可以直接 `g++ -std=c++98 -I src/include <file>.cpp` 验收修复。

### CMake / 自定义 target

```bash
cmake -S src -B build
cmake --build build --target gcc_tests          # 跑完整 GCC 6.4 测试集（四态报告）
```

说明：运行器是独立 Python 脚本，不依赖 CMake 的编译参数，推荐直接
`python3 src/tools/run_gcc_tests.py`（方便 `--filter/--jobs/--json/--tap`）。
`gcc_tests` 已注册为 CTest 用例（FAIL-LIB 会使其失败，属有意门禁）；ctest
默认只注册 18 个公开模块用例（`ctest -L cxx14_public`），infra 单列组
（composite/cross 探针、`gcc_tests`/`negative_tests`、布局/分层/平台/依赖等门禁）
需 `-DCXX14_ENABLE_INFRA_TESTS=ON`。**历史计数口径为 91/27/118，当前以 CMake/`ctest -N`
实际注册为准**（测试范围仍在按零容忍口径调整，不得把历史计数当当前结论）。

> `make_unique` 的载体用法矩阵见 [`docs/cxx14兼容说明.md`](../docs/cxx14兼容说明.md)：
> 直接初始化与赋值可用；`=` 拷贝初始化、按值传参/返回不可用（C++98 拷贝初始化需拷贝构造）。

## 历史验证记录（非当前基线，不得作为当前通过依据）

> 以下为旧布局/零容忍整改前轮次的历史实测记录；当前 main 已进入零容忍整改期（白名单/allowlist/
> 跳过/已知差异口径全部拆除），测试与门禁尚未按当前基线重跑，**当前门禁在违规清零前应 FAIL**；
> 92+2 组矩阵尚未重跑。历史数字仅作追溯，不得引用为“已通过/可放行”。

- 历史 ctest：公开模块集历史口径 **91** 个用例（unit 84 + integration 7），infra 单列组历史口径 27 项；
  当前计数以 CMake/`ctest -N` 实际注册为准，历史“公开集全绿”记录仅作历史证据
- 历史 cxx-ci：clean/configure/build/test 曾在旧布局/旧门禁下全部通过（历史记录，非当前）
- 历史 cxx-audit asan/ubsan：曾在旧门禁下通过（历史记录，非当前）
- 历史负向测试：216/216；历史 GCC 6.4 原生套件：137 项，PASS 71 / FAIL-LIB 0（当次运行结果，非当前）

el6（CentOS 6.10，无 CMake）历史上可用 `src/tools/el6_ci.py` 做等价门禁；测试发现
已同步到 `src/tests/unit|integration` 并链接 vendored gtest 1.8.1（C++14 差分
`_cxx14_diff` 在 el6 C++98 口径下跳过），el6 实机历史结果以运行器输出为准；
当前 el6 结论必须按当前基线重跑后才能成立。

