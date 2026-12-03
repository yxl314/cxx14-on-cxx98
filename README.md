# cxx14_on_cxx98 —— 在纯 C++98 上提供 C++14 的智能指针与容器

把 **GCC 6.4 libstdc++ 的 C++14 源码逐条改造**成纯 C++98：智能指针、六个容器与四个基础模块
（type_traits / move / variadic / atomic）。目标不是"重写一个玩具"，而是尽量逐字保留 GCC 的实现
结构（类名、私有成员、控制流、注释），只替换 C++98 里根本不存在的设施，换来与原版最大的行为
一致性。

历史状态（2026-12-02 测试布局迁移分支 `feat/test-layout-gtest`；历史证据，非当前基线）：**本轮收尾 main 见 `git log -1`**（不绑定固定 hash；本文档数据为当时 HEAD 的历史实测记录，最终验收已完成），已合入本轮 7 个 feat 分支
（`feat/cxx14-tree`、`feat/cxx14-vector`、`feat/cxx14-deque`、`feat/cxx14-list`、
`feat/cxx14-adaptor`、`feat/platform-modern`、`feat/cxx-tools-config`）与全局排版提交
（`cxx-standardize`，只覆盖手写代码）。

测试布局迁移（2026-12-02）：自测从扁平 `src/tests/*.cpp` 迁到 **gtest 1.8.1 + CTest**
分层布局（`src/tests/unit`、`src/tests/integration`、`src/tests/negative`；gtest 1.8.1
以源码 vendored 在 `src/third_party/googletest`）；cxx_tools 配置与文档同步更新，见
[`config/README.md`](config/README.md) 与「[构建与测试](#构建与测试)」。

**文档与验证口径（最终验收后）**：“白名单 / allowlist / 跳过 / 已知差异 / 基线 / historical PASS”
全部**已废止或仅为历史证据**，不得作为当前“已通过/可放行”依据。最终有效矩阵 **96/96 PASS**
（每组 86/86），Win11 MSVC 独立 2 组 **172/172**；POSIX `run_all.py` 为 **PASS 8 / FAIL 1**，
唯一 FAIL 是 `api_guard` 的 Windows 专属规则在 POSIX 上“未覆盖”（跨平台正确判定），
Windows 真机同一规则集 **PASS、违规 0、未覆盖 0**；无 allowlist/baseline/waiver 文件。
`docs/` 目录只保留差分、兼容分析、模拟分析三类文档；历史报告、证据与门禁记录已清理，可在 git 历史中查阅。

## 文档索引

| 文档 | 内容 |
|---|---|
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 总纲：**写法对照表**（原本写法 ↔ 兼容写法，12 节）、判定口径、平台/特性宏/包含顺序、C/D 不提供总表、验证门禁 |
| [`docs/cxx14差分-01-类型萃取.md`](docs/cxx14差分-01-类型萃取.md) | 类型萃取：C++11/14 差分逐条（新增 90 / 变更 2 / 不可模拟 …） |
| [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) | STL：容器/迭代器/算法/支撑层差分逐条 |
| [`docs/cxx14差分-03-智能指针.md`](docs/cxx14差分-03-智能指针.md) | 智能指针：unique_ptr/shared_ptr/weak_ptr/memory 差分逐条 |
| [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) | 并发：atomic/thread/mutex/condvar/future/shared_mutex 差分逐条 |
| [`docs/cxx14差分-05-时间.md`](docs/cxx14差分-05-时间.md) | 时间：chrono/ratio 差分逐条 |
| [`docs/cxx14模拟-01-类型萃取.md`](docs/cxx14模拟-01-类型萃取.md) | 类型萃取：A/B/C/D 四态判定与边界 |
| [`docs/cxx14模拟-02-STL.md`](docs/cxx14模拟-02-STL.md) | STL：A/B/C/D 四态判定与边界 |
| [`docs/cxx14模拟-03-智能指针.md`](docs/cxx14模拟-03-智能指针.md) | 智能指针：A/B/C/D 四态判定与边界 |
| [`docs/cxx14模拟-04-并发套件.md`](docs/cxx14模拟-04-并发套件.md) | 并发：A/B/C/D 四态判定与边界 |
| [`docs/cxx14模拟-05-时间.md`](docs/cxx14模拟-05-时间.md) | 时间：A/B/C/D 四态判定与边界 |

## 使用示例（`example/`）

`example/` 是官方入门示例工程：`main.cpp` 只做框架（分节标题+调用），5 个 `.cpp`
分别演示五个域；每个文件顶部用中文写清「演示什么 / 为什么 / 边界与坑」，并标注所依据的
差分/模拟文档条目。

| 文件 | 域 | 覆盖要点 |
|---|---|---|
| [`example/stl.cpp`](example/stl.cpp) | STL | 容器/迭代器/算法/支撑层：`emplace` 0~8 元、`cxx14::tag` 移动、C++14 透明比较器查找（**仅有序容器**，unordered 异构查找是 C++20）、`bitset`/`tuple`/`typeindex` |
| [`example/smart_ptr.cpp`](example/smart_ptr.cpp) | 智能指针 | `unique_ptr`（数组/自定义删除器/`make_unique` 0~8）、`shared_ptr`/`weak_ptr`、`enable_shared_from_this`、别名构造、`shared_ptr` 原子自由函数（单一 seq_cst） |
| [`example/concurrency.cpp`](example/concurrency.cpp) | 并发套件 | `thread`/`this_thread`、mutex 四族、`lock_guard`/`unique_lock`、`condition_variable(_any)`、future/promise/packaged_task/async、`atomic`（seq_cst）、`shared_timed_mutex`/`shared_lock` |
| [`example/chrono.cpp`](example/chrono.cpp) | 时间 | `duration`/`time_point`/`duration_cast`/`time_point_cast`、ratio 四则与比较、`system_clock`、`steady_clock`（`CXX14_CHRONO_HAS_STEADY_CLOCK` 守卫）、`common_type` |
| [`example/type_traits.cpp`](example/type_traits.cpp) | 类型萃取 | A 类等价 trait、B 类（构造/trivial/nothrow 族，内建分档的近似边界）、`enable_if`/`declval` 用法与 C/D 类边界说明 |

构建与运行（两种方式等价）：

```bash
# 方式一：CMake 独立示例工程（兼容 CMake 2.8.12 起）
cd example
mkdir -p build-example && cd build-example
cmake ..
cmake --build . -j
./cxx14_example

# 方式二：直接编译（不依赖 CMake）
g++ -std=c++98 -O2 -pthread -I src/include example/*.cpp src/src/libs.cpp -o /tmp/cxx14_example
/tmp/cxx14_example
```

CMake 最低版本为 **2.8.12**；老版本不支持 `cmake -S/-B`，按上面的 `cmake ..` 写法。
示例要求：纯 C++98、`-Wall -Wextra -pedantic` 0 警告、运行 < 2 秒、输出确定性
（无随机/地址/时间戳；同一次编译产物两次运行逐字节一致）。

## 成果

| 项 | 状态 |
|---|---|
| 命名空间 | 全部为 `cxx14::`（源自 GCC 源码的 `std` → `cxx14`） |
| 编译器要求 | 只需支持 **C++98** 的编译器；**三端验证**：本机 Ubuntu g++ 15.2.0 / clang++ 21.1.8、Windows MSYS2 UCRT64 g++ 16.2.0、el6 CentOS 6.10 **GCC 4.4.7 + GCC 9.1.1**，均 **0 警告** |
| 库形态 | header-only + 一个版本标识 TU，无第三方依赖 |
| 公开面契约 | **支持两层**：① 伞头 `<cxx14/cxx14.hpp>`（推荐）；② **17 个模块聚合头**（type_traits / move / variadic / atomic / error / chrono / tuple / utility / functional / iterator / container / smart_ptr / bitset / typeindex / memory / algorithm / concurrency），每个单头自足、任意顺序（含 `memory` 先于 `smart_ptr`）。**不承诺**：细头（如 `container/vector.hpp`）与 `<cxx14/detail/>`（内部实现，仓库内由 `check_layout.py` L6 禁止消费者包含）。机器守卫：ctest `layout_guard` + `module_guard`（17 模块单头可用 + 代表 API 运行） |
| 基础模块 | 类型萃取（**B 类优先编译器内建、无内建回退近似**，对齐 C++14 `<type_traits>`：A 类 88 个公开名等价实现、B 类 22 个有边界近似（详见文档矩阵），4160 行）、移动语义（tag/rvalue 就地存储载体 + move_traits 定制点 + `move()` 多入口分派/异常兜底/over-aligned≤256（1..256 对齐桶；>256/非法对齐实例化期拒绝） + C++14 移动语义能力，1022 行）、可变参数（typelist 算法 + 0~8 元构造 + `CXX14_TYPELIST(...)` 计数入口）、原子（**按 GCC 6.4 C++14 源重做 + 用户政策单序化**：`<atomic>`+`atomic_base.h`+`atomic_lockfree_defines.h` 三头逐段改造；**只提供 seq_cst（含 CAS 失败序）、去除 `memory_order`/`*_explicit`/`volatile` 原子接口/公开 fence**；三后端（内建/`__sync_*`/锁池）统一 seq_cst；35 别名、10 锁宏、全部自由函数 + `atomic_futex`；政策与偏差见 [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md)、[`docs/cxx14模拟-04-并发套件.md`](docs/cxx14模拟-04-并发套件.md)） |
| 容器 | 六个容器全部按 **C++14 编译器选中的分支**落地为 C++98：`vector`/`vector<bool>`/`array`、`list`/`forward_list`、`deque`、`map`/`multimap`/`unordered_map`、`set`/`multiset`/`unordered_set`、`stack`/`queue`/`priority_queue`；底层为按 GCC C++14 分支重做的 `tree.hpp` / `hashtable.hpp` / `hashtable_policy.hpp` + 容器支撑层（allocator/memory/iterator/algorithm/pair/functional/hash） |
| 并发套件 | `thread`/`thread::id`/`this_thread`、`mutex` 四族 + `lock_guard`/`unique_lock` + `once_flag`/`call_once` + `lock`/`try_lock`、`condition_variable`/`_any`、`future`/`shared_future`/`promise`/`packaged_task`/`async`、`atomic`（按 GCC 6.4 C++14 源重做，含 `atomic_futex`）；全部按「GCC 6.4 C++14 分支逐段拷贝 + 本库 move/variadic 落地」口径改造，写法见 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) §8 并发套件 |
| STL 六组件补齐 | **Algorithms**（77 名字/97 签名 + numeric）、**Iterators**（stream/move/insert 迭代器 + begin/end/size/data）、**Function Objects**（函数对象全家 + 透明形态 + invoke/result_of/reference_wrapper/mem_fn/bind/function）、**Adapters**（bind/mem_fn/function/refwrapper + 容器/迭代器适配器）、**Allocators**（allocator/allocator_traits 完整版/uses_allocator/pointer_traits/align；`detail/platform/support/ext_shim.hpp` 仅 GCC 原文内部名 `using`/薄转发，唯一实体在 container/memory 支撑层）、**Containers 余项**（`bitset`、`tuple`、`typeindex`）；另补 `<chrono>`/`<ratio>`/`<system_error>`/`<exception_ptr>` |
| 智能指针 | `unique_ptr`（含数组/引用删除器）、`shared_ptr`、`weak_ptr`、`enable_shared_from_this`、别名构造、转型、`make_shared`/`allocate_shared`、原子自由函数 |
| C++14 分支口径统一（本轮） | tree / vector+array / deque / list+forward_list 四个容器任务 + 适配器复核（stack/queue/priority_queue，删除 C++14 本没有的 6 个 `priority_queue` 比较运算符）；逐条分支矩阵：tree **33**、vector+array **67**、deque **43**、list+forward_list **44**、适配器 **23**——见下方矩阵文档索引 |
| 标准库依赖 | **只依赖 C++98 标准库 + 编译器内建**（不依赖 GNU libstdc++ 专有头/宏/符号；已用 **libc++ 21/libc++abi 21 交叉验证**、本机 clang++-22 全量构建 0 警告）：零 `<bits/>`/`<ext/>`/`<tr1/>`/`<cxxabi.h>`/`<unwind.h>`、零 `_GLIBCXX_*`/`__GTHREAD_*` 宏、零 `__gnu_cxx`/`std::__` 实现符号（`nm -u` 审计）；平台层（pthread/Win32/futex）登记隔离、无平台时单线程退化；`exception_ptr` 族按 Itanium ABI 特性门控（GNU 路径委托宿主 libstdc++ 的 C++11 稳定 ABI 入口，不碰内部布局；libc++abi 路径用其引用计数原语）。门禁：`probe_std_deps.py`（S1–S12；ctest `std_deps_guard`，含逐头自足/退化编译/libc++ 交叉验证），详见 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| 保真度审计 | 智能指针：逐字保留率 **59.7%~84.3%**、结构覆盖 **4/4 OK**（`port_audit.py`）；容器/并发/STL 全部公开模块：**去注释与空行后**的 GCC 原文同源度 **严格 56.7% / 松命中 82.7%**（**51 个模块**、有效代码行 20596，`port_audit_container.py`，口径见 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) 与 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md)） |
| GCC 原生测试（历史实测） | **137 个测试：PASS 71 / FAIL-LIB 0 / SKIP（测试源码 C++11）32 / SKIP（硬边界）34**；本机 g++ 15.2、Windows g++ 16.2、el6 g++-9 9.1.1 **三端复现同一分类**；el6 g++ 4.4.7 适配重放 **73/73 PASS**（SKIP：测试源码 C++11 30 / 硬边界 34）；**历史证据，非当前通过依据**；最终 main 已完成 96/96 + MSVC 172/172 验收 |
| 本项目自测 | 测试范围收敛到 **18 个公开模块**：`ctest` 默认注册公开模块测试 **236 个**（`src/tests/unit/<模块>/*_test.cpp`，`ctest -L cxx14_public`；GLOB 自动注册，加测试不改 CMakeLists），Phase 2 集成测试 **11 个**（`src/tests/integration/phase2/*_test.cpp`，`ctest -L cxx14_integration`）；双标准 oracle 差分参考侧 **36 个**（`oracle/*_stdref.cpp` 自动以 C++14 编译并链接进同名测试目标；老 CMake（<3.8）按编译器能力探测手动加 `-std=c++14`/`/std:c++14` 构建，编译器确无 C++14 时逐资产明确 SKIP、不再产生悬空 extern 链接失败；MSVC 测试体系统一 `/utf-8 /EHsc /std:c++14`）；每个模块至少一个测试目标。`integration/composite`、`composite/cross`、`negative`/`gcc` 与布局/分层/平台/依赖等门禁属于 **infra 单列组**（默认不注册，`-DCXX14_ENABLE_INFRA_TESTS=ON` 后展开为 **37 个** `cxx14_infra` 门禁（含布局/分层/平台/依赖/纯净度/契约文档引用等））；测试只允许 include 伞头或模块聚合头（`check_test_includes.py`，detail 例外已删除）；gtest 1.8.1 以源码 vendored 在 `src/third_party/googletest`。CMake 最低 2.8.12，老 CMake 用 `mkdir build && cd build && cmake ..`（`-S/-B` 与 `cmake --build` 在 2.8.12/3.5 上不可用）。历史基线（旧扁平 `src/tests/*.cpp` 布局）：78 自测 TU、ctest **83/83**、el6 双编译器（GCC 4.4.7 / 9.1.1）78/78、Windows 78/78 编译 0 警告。 |
| 复杂场景 | 多态菱形继承（虚继承）+ POSIX socketpair / Windows CRT 管道 / 池化缓冲区等复杂资源专项：`diamond_resource_test`，63 项检查（POSIX 与 Windows 双实现，覆盖不降级） |
| 负向测试 | `src/tests/negative/` **234** 个「必须编译失败」用例（加固版：`NEG-EXPECT` + `NEG-LINE` 定位 + `-E` 前置检查；`run_negative_tests.py` 兼容 Python 3.5+，ubuntu16 py3.5 实跑 234/234），el6 双编译器复跑结论见 [`reports/fix-old-gcc-tests.md`](reports/fix-old-gcc-tests.md)，语义说明见 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| 深度缺陷排查（第三轮） | 7 个并行对抗性任务（类型萃取/原子/移动/可变参数/unique_ptr/shared_ptr/跨模块探针）共修复 **26 个真实缺陷** + 12 项跨模块缺口/假 SKIP/工具缺陷；新增 26 个回归测试 TU、9 个负向用例、7 份缺陷报告，见 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| 本轮修复（第四轮） | 见下方「本轮 C++14 口径统一与三端修复」 |
| 工具链 | cxx_tools 1.0.0（cxx-ci / cxx-audit / cxx-standardize）配置落在仓库 `config/`（工具源码为仓库外本地 clone，路径由 `CXX_TOOLS` 指定，如 `$HOME/cxx_tools-latest`；对应 honor `63f07f4`，经 `PYTHONPATH` 运行）；用法与测试布局约定见 [`config/README.md`](config/README.md) |

## 本轮 C++14 口径统一与三端修复

本轮把容器头从"此前的 C++98 回退分支"统一到 **C++14 编译器实际编译的分支**：对 GCC 6.4 源文件中
每个 `#if/#elif` 按 `__cplusplus == 201402L` 求值，C++11 主分支 / C++14 子分支保留并用 cxx14
设施（tag move / 定长 emplace / trait）落地，C++98-only 回退与 C++17+ 不覆盖（技术矩阵分类，非豁免）；逐文件产出分支矩阵。

| 任务 | 分支 | 覆盖 | 交付/证据 |
|---|---|---|---|
| tree | `feat/cxx14-tree` | `bits/stl_tree.h` 33 处 | [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md)（改写 12 / 不适用 4 / 等价 17；技术矩阵分类，非豁免） |
| vector + array | `feat/cxx14-vector` | `stl_vector.h` + `vector.tcc` + `stl_bvector.h` + `array` 共 67 处 | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md)；含 `vector<bool>(n)` 未初始化位 UB 修复（-O2 偶发 FAIL 根因） |
| deque | `feat/cxx14-deque` | `stl_deque.h` + `deque.tcc` 共 43 处 | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| list + forward_list | `feat/cxx14-list` | `stl_list.h` + `list.tcc` 共 44 处（forward_list 无 `__cplusplus` 分支） | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| 适配器复核 | `feat/cxx14-adaptor` | stack/queue/priority_queue 共 23 个条件项 | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md)；stack/queue 等价保留，priority_queue 删除 C++14 不提供的 6 个比较运算符 |
| 三端现代编译器 | `feat/platform-modern` | 本机 g++15.2 / Windows g++16.2 / el6 g++4.4.7 三端 0 警告可用 | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| cxx_tools 接入 | `feat/cxx-tools-config` | `config/` 配置 + 三端实测（工具经 `PYTHONPATH` 从源码运行，不 pip install） | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |

**本轮代码修复清单**（根因/修复/回归证据详见五域差分/模拟文档）：

1. `vector<bool>(n)` / `(n, alloc)` 构造未初始化位（真实 UB；`-O2` 下 `container_vector_test` 偶发 FAIL）→ 两处构造整字清零；
2. 本机 g++15.2 的 23 处 `-Wmismatched-new-delete` **GCC 误报**（替换的全局 `new/delete` 被 IPA 只看一半）→ 测试脚手架两侧 `noinline` 包装，不改库头、不加 `-Wno-*`；
3. Windows LLP64：`functional_hash.hpp` 的 FNV-1a-64 素数 64 位字面量触发 17 处 `-Wlong-long` → 用 32 位片段在 `size_t` 内拼装（64/32 位 `size_t` 双路径，三端等价）；
4. Windows 无 POSIX `<sys/socket.h>`：`diamond_resource_test` 的 socketpair 资源组 → `_WIN32` 下用 CRT 匿名管道 `_pipe` 等价覆盖（POSIX 分支不降级）；
5. Windows 两个 python 门禁：`run_negative_tests.py` 诊断行正则不认盘符路径（84 例全 `WRONG-REASON`）→ 盘符前缀兼容；GCC 16 libstdc++ 删除 `std::__throw_runtime_error` → 新增 testsuite compat 垫片 `compat/bits/functexcept.h`（`_GLIBCXX_RELEASE >= 16` 才补定义）；
6. `priority_queue` 多提供的 6 个比较运算符（GCC 6.4 / C++14 标准均不提供、堆内部序列不唯一）→ 删除并补负向/口径探针；
7. clang++ 下 4 处测试侧告警 → 3 处有意自赋值就地 `#pragma clang diagnostic` 抑制；1 处空引用绑定是**真 UB**，改为绑定真实对象；
8. probe 家族收口：`probe_headers` 88 项 FAIL 0、`probe_include_order` 3919 项 FAIL 0、`probe_modes`（clang++）220 项 FAIL 0。

## 深度缺陷排查与修复（第三轮，7 个并行任务）

在 C++14 公开接口对齐之后，又用 7 个并行对抗性任务对公开头 + 智能指针做了一轮"挖 bug"
（差分测试、随机操作序列、并发压力、valgrind、编译矩阵、跨模块探针），共修复 **26 个真实缺陷**、
12 项跨模块缺口/假 SKIP/工具缺陷：

| # | 任务 | 真 bug | 新增测试 | 负向 | 缺陷报告 |
|---|---|---|---|---|---|
| 1 | `type_traits`（std 差分 5236 项） | 6（`is_signed` 浮点、混合省略号/cv 函数类型、`decay` 硬错误、`extent` 无界数组、`wchar_t` 映射） | 差分 TU + 68 断言 | +2 | [`docs/cxx14差分-01-类型萃取.md`](docs/cxx14差分-01-类型萃取.md) |
| 2 | `atomic`（指针算术/签名/锁路 CAS） | 1（函数指针/不完整类型指针算术被 GCC 静默放行） | 7 TU + 压力 | +3 | [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) |
| 3 | `move`（载体生命周期/swap/随机序列） | 7（枚举/成员指针/函数左值 move、空载体 release、二次 destroy、数组/const swap、自交换 exchange） | 4 TU（含 24000 步随机序列） | +3 | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| 4 | `variadic`（typelist/tuple/construct） | 6（`index_of` 惰性、cv 查询、引用折叠、tuple 引用成员 swap、9 元负例假通过） | 6 TU | — | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| 5 | `unique_ptr`（花式指针/异常安全） | 3（类花式指针不可析构、移动构造删除器抛出泄漏、g++9 `nullptr` 告警） | 3 TU + C++14 差分 | — | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| 6 | `shared_ptr`（并发/异常/对齐/引用删除器） | 3+1（over-aligned `make_shared` 错位、引用删除器转发、`binary_function` 弃用告警、`shared_ptr<void>` 负向缺口） | 5 TU（含 6 线程×3 万次压力） | +1 | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |
| 7 | 跨模块探针（头自足/包含顺序/ODR/模式/消毒器/平台/假 SKIP） | 修复 F1/F2 交给 owner、F3–F8 运行器/宏 hygiene、F13 记录为已知边界 | `src/tests/integration/composite/cross/` 探针 + `src/tools/probe/` 8 脚本 | — | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |

**exception_ptr 的 ABI 策略（本轮修复）**：C++98 无 `exception_ptr` API，旧实现按 GCC 6.4 libsupc++ 内部布局自管引用计数，在 GCC 4.x 老运行库（el6 `libstdc++.so.6.0.13`）上布局不匹配 → 跨线程重抛 UAF。现改为 **GNU 路径委托宿主 libstdc++ 的 C++11 稳定 ABI 入口**（`std::current_exception` / `std::rethrow_exception` / `exception_ptr` 拷贝构造/析构/`CXX14_EXCEPTION_TYPE_CXA`，CXXABI_1.3.3 起，不碰内部布局）；el6 GCC 4.4.7 运行库与 g++-9 编译产物已通过最终矩阵/历史实测的 future 异常传播、valgrind 0 错误；自动旧运行库边界**消除**。libc++abi 路径维持其自身原语实现（交叉验证通过）。P17 起公共面收敛为唯一 `cxx14::exception_ptr` 壳：全部 ABI 操作经 `exception_ptr_ops<platform_id>` 分派，`detail/platform/abi/{itanium,msvc}.hpp` 只保留原语（MSVC 旧重复公开类已删除）。旧实现保留为 `-DCXX14_ABI_GNU_HOST_EP=0` 研究回退；测试不再有 `-DCXX14_OLD_CPP_ABI=1` 跳过口径——旧回退下 `future_test` 的 provider 析构后异常传播回归必须真实执行（本地现代运行库**历史实测** 9/9 通过；GCC 4.x 老运行库由最终设备矩阵真实暴露）。

> 旧原语在 GCC 4.x 运行库上的 UAF 仍是 must_fix；删除 SKIP 只是暴露问题，不是修复。

**已知边界（不是移植 bug）**：`atomic<带 padding 类型>`（如 `long double`）在锁路
`compare_exchange` 按对象表示 `memcmp`，会读取未初始化 padding——这与 GCC 6.4 参考实现
行为一致（C++17/GCC 12 才用 `__builtin_clear_padding` 修复），el6 valgrind 可见
uninitialised 提示；已记录在兼容说明（并发/平台层）与差分文档，按"完全对齐参考实现"保留。**over-aligned
`make_shared` 对齐**一项则是对参考实现的增强（GCC 6.4 该场景本身 UB），文档已写明。

## 环境（三端编译/测试 + 单一 git 源）

| 名字 | 环境 | 编译器/工具 | 角色 |
|---|---|---|---|
| **pad** | 192.168.3.20 | git 2.x | **唯一真实 git 源；只做 git，禁止编译/运行任何被测代码**。写入一律走 bundle 协议（`git bundle` → `scp` → pad 端 `git fetch`；`scripts/` 目录已移除，按该流程手工执行），**禁止 `git push pad`** |
| 本机 | Ubuntu x86_64 | g++ 15.2.0、clang++ 21.1.8、cmake 4.2.3、ninja、python 3.11.16、valgrind 3.26.0、clang-format/tidy 21.1.8、pmd | 日常门禁：自测 + 负向 + C++14 差分 + 布局 + probe 家族 + cxx_tools |
| windows | MSYS2 UCRT64（MinGW-w64 x86_64） | g++ 16.2.0、cmake 4.5.1、ninja 1.13.2、python 3.14.10、clang-format/tidy | 历史记录：CMake Release 构建 0 error/0 warning + ctest；**Windows 并发测试已取消跳过并真实接入**（兼容层结果按 `win32-emulation` 单列，不计入 POSIX/公开矩阵通过）；当前结果需按当前基线重跑；在 MSYS2 UCRT64 bash 中直接构建/测试 |
| el6 | CentOS 6.10 x86_64（4 核） | **g++ 4.4.7**（系统，`__sync` 后端）+ **`/usr/local/bin/g++-9` = GCC 9.1.1**（`__atomic` 现代前端）、python3.11 3.11.11、valgrind 3.8.1、cmake3 3.6.1 | 老编译器权威门禁（双编译器 `src/tools/el6_ci.py` 等价 ctest 全门禁） |

0 警告口径统一为 `-std=c++98 -O2 -pthread -Wall -Wextra -pedantic`（Windows 为 CMake Release +
同 warning 口径）。三端数据与复现命令见 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md)（三端验证报告，
文件名保留历史链接）与 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md)。

### 门禁实测（历史基线：旧扁平测试布局，见 `git log -1`）

> 下表为本轮收尾前的实测数据（测试布局迁移前，旧 `src/tests/*.cpp` 扁平布局）。
> 布局迁移后 CTest 用例由 `src/tests/unit`、`src/tests/integration` 下的文件自动决定，
> 用例数以下方「构建与测试」的实际运行为准。

| 门禁 | 环境 | 结果 |
|---|---|---|
| `cxx-ci -c config/ci.toml` | 本机 g++15.2 | **57/57 PASS**（clean/configure/build/test 全 ok，build 0 警告，10.4s） |
| `cxx-audit -c config/audit.toml all` | 本机 | asan/ubsan/debug **BUILT**、asan-test/ubsan-test **PASS**、tidy **OK 0 error**；compat 220 / cpd 142 为全仓基线 |
| `cxx-standardize --check`（仅排版口径） | 本机 | **processed 63 / changed 0 / unchanged 63 / failed 0**（全局排版提交已落地） |
| `ctest` / Windows 构建 | Windows g++16.2 | errors 0 / warnings 0 / **57/57 PASS**（含两个 python gate） |
| `el6_ci.py --cxx g++`（4.4.7）与 `--cxx /usr/local/bin/g++-9`（9.1.1） | el6 双编译器 | 历史口径 **自测 78/78，警告 0**（负向 216 项时）；当前测试重写体系负向 **234** 项，el6 真机复跑结论以 `reports/fix-old-gcc-tests.md` 为准（layout、模块面、port_audit、gcc_tests） |
| `probe_headers` / `probe_include_order` / `probe_modes` | 本机 g++/clang++ | 88 项 FAIL 0 / 3919 项 FAIL 0 / 220 项 FAIL 0 |
| `port_audit.py` / `check_layout.py` | 本机 | 结构覆盖 4/4、保留率 59.7%~84.3%；布局合规 |

## 工具链：cxx_tools（config/）

仓库内 `config/` 是本项目使用 cxx_tools 的唯一权威配置。工具源码为仓库外本地 clone（示例路径 `$HOME/cxx_tools-latest`，由环境变量 `CXX_TOOLS` 指定；
对应 honor 上游 `63f07f4`，版本 1.0.0），经 `PYTHONPATH`
从源码运行，不 pip install（要求 Python 3.11+）：

| 文件 | 作用 |
|---|---|
| `config/ci.toml` | cxx-ci：clean → configure → build → **test（ctest 驱动 gtest 用例 + 门禁）** |
| `config/audit.toml` | cxx-audit 全量：compat / tidy（11 组）/ cpd / asan / ubsan / debug / asan-test / ubsan-test（ctest 驱动 gtest 用例；`target` 为 gtest 可执行目标） |
| `config/ci-el6.toml` | el6 适配器：把 `src/tools/el6_ci.py` 接入统一入口（工程 CMake 最低已降到 2.8.12，el6 的 cmake 2.8.12/cmake3 3.6 可构建；适配器仍保留作为统一入口） |
| `config/standardize.toml` + `config/clang-format` + `config/clang-tidy` | 排版/命名口径 = **C++ 标准库（GCC/libstdc++）风格**；tidy 只报告（`tidy_apply=false`）；最新版 `--rename` 模式未启用 |
| `config/README.md` | 配置速查（含测试布局约定与 target 说明） |

用法（在仓库根执行，工具源码用 `PYTHONPATH` 从源码运行；`config/` 不提供包装脚本）：

```bash
export CXX_TOOLS=$HOME/cxx_tools-latest/src
PYTHONPATH=$CXX_TOOLS python3 -m cxx_tools.ci          -c config/ci.toml             # 完整 CI（clean/configure/build/test）
PYTHONPATH=$CXX_TOOLS python3 -m cxx_tools.standardize -c config/standardize.toml --check  # 只算排版/命名差异（退出码 1 = 有差异，正常）
PYTHONPATH=$CXX_TOOLS python3 -m cxx_tools.audit       -c config/audit.toml all       # 全量审计（见下）
```

**排版范围（重要取舍）**：`cxx-standardize` **只覆盖手写代码**——`src/src/`、`src/tests/`
（`negative/`、`integration/composite/cross/`、`integration/**/*_cxx14_diff*` 除外）、
`example/`；**`src/include/cxx14/**` 移植头保持 GCC 原文镜像、不参与排版重排**。理由：

1. `port_audit.py` 的**逐字保留率/可保留改动**是硬门禁，重排会破坏与 GCC 原文的逐行对照；
2. 移植头需要能与 `src/third_party/gcc-6.4/` 的 vendored 原文**逐行对照**（这也是"逐条改造而非重写"的证据）；
3. `src/tests/negative/**` 的 `NEG-LINE` 依赖行号，重排会漂移；`src/tests/integration/composite/cross/**` 是故意坏/编译门禁用例、`*_cxx14_diff*` 是开发机 C++14 差分用例，不重排。

**cxx-audit 全量口径**（历史实测：旧扁平布局）：asan / ubsan / debug 三种构建成功 +
**asan-test / ubsan-test 全部通过**（ctest 驱动整套 gtest 用例与门禁）；tidy 全 11 组只报告、不判失败
（**0 error / 8146 条警告 / 55 个编译 TU**——C++98 移植代码的历史噪声）；compat
（**220 条候选**）与 cpd（**142 组**）是**全仓历史基线**（规则/阈值对全部历史代码生效），
不是本轮回归（audit 退出码 1 只源于这两条全仓基线）。完整字段说明与三端能力矩阵见
[`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md)。

## 目录

```
.
├── src/                        库主体（唯一需要构建的工程）
│   ├── include/cxx14/          模块化头文件树（两级公开面，44 个 .hpp）
│   │   ├── cxx14.hpp           伞头（唯一推荐入口）
│   │   ├── version.hpp         版本标识声明
│   │   ├── type_traits/type_traits.hpp    类型萃取模块聚合头
│   │   ├── move/move.hpp                  移动语义模块聚合头
│   │   ├── variadic/{typelist.hpp, variadic.hpp}          可变参数模块（细头 + 聚合头）
│   │   ├── atomic/atomic.hpp              原子与锁模块聚合头
│   │   ├── container/{container.hpp, vector.hpp, array.hpp, deque.hpp,
│   │   │              list.hpp, forward_list.hpp, map.hpp, multimap.hpp,
│   │   │              set.hpp, multiset.hpp, unordered_map.hpp,
│   │   │              unordered_set.hpp, stack.hpp, queue.hpp,
│   │   │              priority_queue.hpp}  容器模块（聚合头 + 14 个公共容器细头）
│   │   ├── smart_ptr/{smart_ptr.hpp, unique_ptr.hpp,
│   │   │              shared_ptr_base.hpp, shared_ptr.hpp,
│   │   │              shared_ptr_atomic.hpp}              智能指针模块（聚合头 + 细头）
│   │   └── detail/            libstdc++ 兼容层 / 容器支撑层（内部实现，不承诺兼容）
│   ├── src/libs.cpp            版本标识
│   ├── tests/                  测试（gtest 1.8.1 + CTest 布局，见「构建与测试」）：
│   │   ├── unit/<模块>/        gtest 单元测试（C++98；每个 *_test.cpp 一个 CTest 用例）
│   │   ├── integration/        集成/复合测试（composite/、composite/cross/ 探针、
│   │   │                       *_cxx14_diff_test.cpp 开发机 C++14 差分）
│   │   └── negative/           「必须编译失败」负向用例（NEG-EXPECT/NEG-LINE）
│   ├── tools/                  port_audit.py / run_gcc_tests.py / run_negative_tests.py /
│   │                           replay_adapted_tests.py / check_layout.py / el6_ci.py / probe/
│   └── third_party/            gcc-6.4/（基线头 + C++14 参考源码 + GCC 测试集）、
│                               googletest/（vendored GoogleTest 1.8.1）
├── config/                     cxx_tools 配置（ci/audit/ci-el6/standardize/clang-format/clang-tidy）
├── docs/                       差分、兼容分析、模拟分析文档（索引见下）
└── 参考/                       外部参考项目（gitignore，不入库）
```

## 构建与测试

测试框架为 **GoogleTest 1.8.1 + CTest**（1.8.1 是最后一个支持 C++98 的版本，源码
vendored 在 `src/third_party/googletest`，由 CMake 编译，无外部依赖）：

| 目录 | 约定 |
|---|---|
| `src/tests/unit/<模块>/*_test.cpp` | 单元测试（C++98）；每个文件注册为一个独立 CTest 用例（`cxx14_test_unit_*`） |
| `src/tests/integration/<模块>/*_test.cpp` | 集成测试（C++98）；同上（`cxx14_test_integration_*`） |
| `src/tests/integration/composite/` | 复合场景集成测试（C++98 gtest） |
| `src/tests/integration/composite/cross/` | 跨模块对抗探针（多 TU/ODR、必须编译成功/失败门禁），保留原语义注册为 `cxx14_cross_*` CTest |
| `src/tests/integration/<模块>/*_cxx14_diff_test.cpp` | C++14 差分用例：CMake 按路径 `_cxx14_diff` 自动设 `CXX_STANDARD 14`，**只在开发机 C++14 构建**，不进入 el6 的 C++98 门禁 |
| `src/tests/negative/` | 「必须编译失败」负向用例，由 `negative_tests` 门禁驱动 |

`config/ci.toml`、`config/audit.toml` 的 `[test].framework` 仍为 `ctest`（CMake/CTest
驱动 gtest，cxx-ci/audit 不直接调用 gtest 可执行文件）；audit 的 `target` 取
`cxx14_test_unit_smoke_gtest_smoke_test` 作为「可执行产物」。

```bash
# 本机 / Windows（CMake 用户视角）
mkdir -p build && cd build && cmake ../src && cmake --build . -j
ctest --output-on-failure        # gtest 用例 + gcc/negative/layout/std_deps/module/cross 门禁
python3 src/tools/port_audit.py                   # 智能指针保真审计（结构 4/4，保留率 59.7%~84.3%）
python3 src/tools/port_audit_container.py --repo .  # 容器保真审计（去注释/空行后同源度，51 模块）
python3 src/tools/run_gcc_tests.py --profile cxx98 --jobs 8   # GCC 原生测试集（历史口径快照：137 项，PASS 71 / FAIL-LIB 0 / SKIP 32+34；当前以重跑为准）
python3 src/tools/run_negative_tests.py --repo src --cxx g++  # 负向测试（234 项必须编译失败；Python 3.5+）
python3 src/tools/check_layout.py --repo src                  # 公开面布局守卫（禁止消费者包含细头/detail）
python3 src/tools/probe/probe_modules.py --repo src           # 17 个模块聚合头单头可用 + 代表 API 运行

# el6（CentOS 6.10，无 CMake）上的统一门禁：等价 ctest（自测 + 负向 + 布局 + 模块面 + 审计 + 原生套件；
# 测试发现口径由 src/tools/el6_ci.py 决定，测试布局迁移后需与该脚本同步）
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4                    # GCC 4.4.7
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 4   # GCC 9.1.1
```

编译选项 `-std=c++98 -Wall -Wextra -pedantic` 由库的 INTERFACE 属性带出，
使用者只需 `target_link_libraries(app cxx14::smart_ptr)`。

## C++14 公开接口对齐（type_traits / atomic / move）

三个基础模块按 **GCC 6.4 libstdc++ 的 C++14 公开头**逐项对齐；原则是"能等价
则等价、只能近似则写清差异、C++98 根本不可模拟的名字显式记录不模拟"，不以
假实现充数：

| 模块 | 对齐对象 | 规模与结果 | 文档 |
|---|---|---|---|
| `type_traits` | `include/c++/6/type_traits`（C++14） | 704 → 4160 行；对齐矩阵 **120 项 = A 类 88（等价实现）+ B 类 22（有边界近似，边界逐项写在头注释）+ C 类 4 行（不可诚实模拟：`_t` 别名 / `is_null_pointer` / `is_final` 等，不提供并由负向测试固化）+ D 类 6（C++11/14 后废弃：`is_pod`/`is_literal_type`/`result_of` 等，不提供）**；单元断言 165+ 条、负向 +4；差分测试为**双标准**（cxx14 侧 C++98 + std 参考侧 C++14）| [`docs/cxx14差分-01-类型萃取.md`](docs/cxx14差分-01-类型萃取.md) |
| `atomic` | `include/c++/6/atomic` + `bits/atomic_base.h` + `bits/atomic_lockfree_defines.h` | 1229 → **2641 行**（`atomic/atomic.hpp`）；**按 GCC 6.4 C++14 分支逐段重做**（同源严格率 4.7%→58.4%）；`CXX14_ATOMIC_BASE`/`atomic<T>`/整型指针特化/`atomic_flag`/栅栏/锁宏全部按原文结构，三后端不变；新增 `atomic_futex`（35.3%/51.8%）与 `atomic_std_diff_test` 差分；见 [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) |
| `move` | `<bits/move.h>` / `<utility>` 的移动语义设施 | 565 → **1022 行**（`move/move.hpp`）；新增 const/volatile 左值降级、`move_if_noexcept`、受限 `fwd/forward`、move 感知 `swap`（含数组）、`exchange` 两入口；`move_test` 96 → 104 CHECK，新增 37 checks、负向 +3（2 例语义同步收紧） | [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) |

三模块保持既有严格契约与门禁（以下为历史轮次实测数据，非当前通过依据）：`port_audit` 结构覆盖 4/4 OK（保留率 59.7%~84.3%）、
GCC 原生测试 **72/72 PASS**（FAIL-LIB 0）、负向 **124** 例、布局守卫通过、
三端 0 警告保持。

### type_traits 缺陷修复轮次（task-33，12 条缺陷 + 1 条 ODR）

本轮对 `type_traits` 做定向缺陷修复，并重做差分测试口径（详见
`reports/fix_type_traits.md`）：

- **差分测试双标准（BUG-TT-012）**：旧差分把 cxx14 实现与 `<type_traits>`
  放进同一个 C++14 TU，被测实现被迫按 C++14 语义编译 → 假通过。现在拆成
  `type_traits_cxx14_diff_std_ref.cpp`（**C++14**，只 include `<type_traits>`）
  + `type_traits_cxx14_diff_impl.cpp`（**C++98**，只 include cxx14 头）
  + C++98 gtest 比对 TU，运行期逐项核对 176 条用例；已知跨方言差异必须登记
  并双向核对（清单过期或差异扩散都会失败），不允许静默通过。
- **`is_copy_assignable`/`is_assignable` 的 C++98 语言边界（BUG-TT-003，
  已知差异，登记于差分测试清单）**：C++14 std 对"含 const/引用成员的类"判假
  的依据是 C++11 起隐式拷贝赋值被定义为 deleted；C++98 没有 deleted 函数，
  隐式拷贝赋值是"已声明、定义在 odr-use 时才 ill-formed"，因此未求值赋值
  表达式在 C++98 语义下合法。实测 GCC 4.4.7/5.4/11.4/15 与 Clang 3.4/14/18/22
  的 `-std=c++98` 模式：`__typeof__` 表达式 SFINAE 探针与内建
  `__is_assignable` 均判真；要观测 ill-formed 必须实例化其定义，而那是
  SFINAE 之外的硬错误。故该差异是**语言范围差异**，在 C++98 交付口径下由
  单元断言 + 差分测试"已知差异"清单双向固化；以 C++14 模式编译本头时语义
  精确（内建路径）。
- 其余 10 条已修复并有回归：`is_function`/`is_member_function_pointer`
  /`is_object` 的 >8 形参与 abominable function（BUG-TT-001）、
  `is_same`/`is_const`/`is_volatile` 的 `::type` 类型身份（BUG-TT-002）、
  数组 `is_destructible`/`is_nothrow_destructible`（BUG-TT-004）、
  g++5.4 一元 `is_trivially_constructible` 非类类型错真（BUG-TT-005）、
  枚举 `make_signed`/`make_unsigned`（BUG-TT-006）、16 位 `wchar_t` 映射
  （BUG-TT-007）、抽象类作按值转换目标/构造目标（BUG-TT-008/010）、
  `alignment_of<void>` 诚实失败（BUG-TT-009）、`integral_constant`/
  `minimal::bool_constant` 的 `value` 类外定义（BUG-TT-014，-O0/ASan 链接
  回归，ODR）。

## 包含方式（模块化两级公开面）

```cpp
#include <cxx14/cxx14.hpp>              // 伞头：唯一推荐入口（全部模块）

// 或按模块只包含模块聚合头：
#include <cxx14/container/container.hpp>   // 容器（自动引入依赖的 type_traits/move/variadic/atomic）
#include <cxx14/smart_ptr/smart_ptr.hpp>   // 智能指针（自动引入依赖的 type_traits/move/variadic/atomic）
#include <cxx14/move/move.hpp>             // 移动语义
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>
```

纪律：**不要**直接包含细头（如 `container/vector.hpp`、`variadic/typelist.hpp`）或 `detail/` 下的
实现头——它们不承诺兼容；该纪律由 `src/tools/check_layout.py` 机器校验（ctest `layout_guard`）。

## 老编译器兼容（GCC 4.4.7 / CentOS 6）

源码按 GCC 6.4 libstdc++ 改造，其中用到的 `__atomic_*`、`__is_final` 等
是 GCC 4.7 才引入的；为了在 CentOS 6 这类老环境可用，`src/include/cxx14/detail/platform/support/`
提供 `pre47_compat.hpp`：

- 缺失时补 `__ATOMIC_*` 内存序常量（0..5，与 `cxx14::memory_order` 一致），
  原子语义由 `detail/platform/support/ext_shim.hpp` 的同名 C++98 包装走自研原子模块（`__sync_*` / 自旋锁）；
- 老 GCC 上 `__is_final(T)` 退化为 0；
- `#pragma GCC diagnostic push/pop`（GCC 4.6 才有）用 `CXX14_DIAG_*` 宏退化；
- 变参宏定义告警（GCC 4.4 无 `#pragma GCC diagnostic`）用 `#pragma GCC system_header`
  隔离到独立小头（`detail/platform/support/ext_shim_variadic.hpp` / `variadic_pp.hpp`）消除；
- `make_shared<const T>` 的 `std::allocator<const T>` 陷阱用 `remove_cv` 规避；
- 老 GCC 缺失的 `<ext/alloc_traits.h>` / 现代 libstdc++ 删除的 `std::__throw_runtime_error`
  由 `src/third_party/gcc-6.4/testsuite/compat/` 的**测试设施垫片**补齐（不改 GCC 测试源码原文、
  不改库语义），使 GCC 原生测试集能在 el6 g++4.4.7 与现代 GCC 上重放。

历史兼容实测（el6，`-std=c++98 -O2 -pthread -Wall -Wextra -pedantic`，GCC 4.4.7 与
GCC 9.1.1 双编译器；历史证据，非当前通过依据）：**71 个自测 TU 全部 0 警告通过**，`diamond_resource_test` 在
`-O0/-O1/-O2/-O3` 各 3 轮均通过，valgrind 0 error/0 leak，GCC 原生套件 **72/72 PASS**
（FAIL-LIB 0），负向测试 **124/124**。

## 文档索引

| 文档 | 内容 |
|---|---|
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 移植原则、头文件布局、C++14 接口对齐、三端验证流程、third_party 垫片登记 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | **三端验证报告**（本机 g++15.2 / Windows g++16.2 / el6 g++4.4.7+g++9.1.1；保留 el6 历史数据） |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 本轮 platform 任务：Windows/本机现代编译器适配修复与三端实测 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | cxx-ci / cxx-audit / cxx-standardize 的配置、命令、三端能力矩阵与基线 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 124 个「必须编译失败」用例的规格、加固判定与三端结果 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 第三轮 26 缺陷汇总 + **本轮（第四轮）修复清单**与验证 |
| [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) | tree：stl_tree.h 33 处 `#if/#elif` 逐条矩阵 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | vector/vector\<bool\>/array：67 处逐条矩阵 + `vector<bool>` UB 修复 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | deque：43 处逐条矩阵 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | list/forward_list：44 处逐条矩阵 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 适配器：23 个条件项复核矩阵 + 比较运算符删除 |
| [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) | 容器支撑层（allocator/memory/iterator/algorithm/pair/functional/hash） |
| [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) | 红黑树 / 哈希表底层（C++14 重做矩阵 + 5 缺陷回归） |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 各容器接口对齐、边界与三端验证数据 |
| [`docs/cxx14差分-01-类型萃取.md`](docs/cxx14差分-01-类型萃取.md) / [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 基础模块 C++14 对齐与缺陷排查 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 智能指针缺陷排查 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 跨模块探针（头自足/包含顺序/ODR/模式/消毒器/平台/假 SKIP） |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) / [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 外部参考工程对照分析 |
| [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) | `exception_ptr` 族的 Itanium ABI 自包含实现（去 `<cxxabi.h>`/`<unwind.h>`、`CXX14_HAS_ITANIUM_EH` 门控、布局实测对照、非 Itanium 降级） |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | **深度扫描报告**：只依赖 C++98 标准库/编译器内建；include/token 分类、宏污染治理、ABI 运行时门控、平台层矩阵、验证命令与兼容性矩阵 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | **本轮交付总结**：任务/分支映射、验收数据、已知边界、过程中修复的缺陷 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | **本轮（并发 + STL 补齐）**：§0 硬性口径（GCC C++14 分支逐段拷贝 + 本库 move/variadic 落地）、任务划分、**§6 完成状态与验收总览** |
| [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) | gthread pthread 垫片 / atomicity / system_error / exception_ptr（W1 基础设施） |
| [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) / [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) / [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) / [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) | 并发四组件的 GCC 源→保留/改写/不适用分类矩阵（技术分类，非豁免）、gthread 映射、压力/valgrind 数据与已知边界 |
| [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) | **原子模块政策 v1（用户决策）**：单一内存序 seq_cst（删除 memory_order/order 形参/全部 *_explicit/volatile 原子接口/公开 fence）、公开 API 契约、内部实现要求、测试/负向清单、probe S12 门禁、三端验证矩阵 |
| [`docs/cxx14差分-04-并发套件.md`](docs/cxx14差分-04-并发套件.md) | `atomic` 按 GCC 6.4 C++14 源重做（同源 4.7%→58.4%）、`atomic_futex`、三后端矩阵 |
| [`docs/cxx14差分-05-时间.md`](docs/cxx14差分-05-时间.md) | `<chrono>`/`<ratio>` 改造与 clocks 后端 |
| [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) | `<tuple>`/`<utility>`（含 `index_sequence`）与 `tuple_size`/`pair` 合并方案 |
| [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) | `<functional>`：函数对象全家/透明形态/invoke/result_of/reference_wrapper/mem_fn/bind/`function`（与 ext_shim/less 的合并方案） |
| [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) / [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) / [`docs/cxx14差分-03-智能指针.md`](docs/cxx14差分-03-智能指针.md) / [`docs/cxx14差分-02-STL.md`](docs/cxx14差分-02-STL.md) | STL 六组件补齐的逐模块矩阵与差分/门禁数据 |
| [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md) | 本轮收尾状态与交接清单 |

## 工作流约定（三端 + pad 只做 git）

- **唯一真实 git 源：honor 主机（192.168.5.30，仓库
  `/home/honor/桌面/code/cxx14_on_cxx98`）**，只允许 git 操作；**禁止在 honor 上编译/运行
  任何被测代码**（F2FS 的 `.git/objects/**/.l2s.tmp_*` 是对象存储，**绝不能删/移**，
  见 [`docs/cxx14兼容说明.md`](docs/cxx14兼容说明.md)）。
- 写入 honor 走 **worktree + 分支**：每个任务在 honor 建 `/tmp/wt-*` worktree 与 `feat/*` 分支，
  只提交自己的文件；不 push main、不 `--force`、不动别人的 worktree/分支；由 lead rebase 到
  最新集成分支后 ff 合并，最后 `feat/*` → `main`。
- 编译/测试在**三端**：本机（g++15.2 / clang++21）、Windows（g++16.2）、el6（g++4.4.7 权威老编译器
  + g++9.1.1）；el6 无 CMake，用 `src/tools/el6_ci.py` 等价门禁。0 警告是硬门禁。
- 分支纪律：`feat/*` 分支各自 rebase 到最新 `main` 后由 lead ff 合并；不 push main、不 `--force`、
  不动别人的 worktree/分支。
- 提交前：`cxx-ci` 全绿 + 针对自己改动文件的 `cxx-standardize --check` 自查（不落盘）+ 三端门禁；
  **不要自行全局 `standardize --apply`**（排版由 lead 在合并后统一执行一次）。

## 分支与提交（并发/STL 补齐阶段，合入 main 的 13 个工作分支）

```
feat/cxx14-tree       tree C++14 分支口径统一（stl_tree.h 33 处）
feat/cxx14-vector     vector/vector<bool>/array C++14 口径统一（67 处，含 -O2 UB 修复）
feat/cxx14-deque      deque C++14 口径统一（43 处）
feat/cxx14-list       list/forward_list C++14 口径统一（44 处）
feat/cxx14-adaptor    stack/queue/priority_queue 复核（23 个条件项；删 6 个比较运算符）
feat/platform-modern  本机 g++15 / Windows g++16 / el6 g++4.4.7 三端 0 警告可用性
feat/cxx-tools-config cxx_tools 配置（config/）与三端接入
style                 全局排版（cxx-standardize，只覆盖手写代码）→ main（本轮收尾）
```

测试布局迁移（gtest 1.8.1 + CTest，本轮）：

```
feat/test-layout-gtest          vendor C++98 GoogleTest 1.8.1、建立 unit/integration CTest 骨架
feat/test-layout/unit-*         各模块单元测试迁到 src/tests/unit/<模块>/ 并 gtest 化
feat/test-layout/integration    复合/集成测试 + C++14 差分迁到 src/tests/integration/
feat/test-layout/integration-cross  跨模块 cross 探针迁到 integration/composite/cross 并注册 CTest
feat/test-layout/config         删除 scripts/、按最新 cxx_tools（1.0.0 / honor 63f07f4）更新 config/ 与文档
```

## 许可与来源

本库是 **GCC 6.4 libstdc++ 的 C++98 移植衍生作品**（非独立实现）：派生自
`src/third_party/gcc-6.4/` 的 `bits/*.h`/`*.tcc`（智能指针、`container/**`、
`detail/container/**`、tree/hashtable 支撑结构），随附上游 **GPLv3 + GCC Runtime
Library Exception（RLE）**，见根目录 [`LICENSE`](LICENSE)、[`COPYING3`](COPYING3)、
[`COPYING.RUNTIME`](COPYING.RUNTIME)；`type_traits/`、`move/`、`variadic/`、`atomic/`
及文档/测试/工具链（`src/tools/`、`config/`）为项目自研，按同一许可证发布。

