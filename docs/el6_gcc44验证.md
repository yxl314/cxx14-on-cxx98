# el6 双编译器验证报告（GCC 4.4.7 + GCC 9.1.1，CentOS 6.10）

本报告记录在 el6（**CentOS 6.10**）上对本库做的真实实验：以 **GCC 4.4.7**（系统自带，
`__sync` 老后端）与 **GCC 9.1.1**（devtoolset-9，`__atomic` 现代前端）双编译器验证。
2026-11-27 起按用户约定，**honor 与开发机不再编译/运行，全部验证只在 el6 执行**。

## 1. 环境

| 项 | 值 |
|---|---|
| 主机 | `el6`（192.168.253.130），CentOS release 6.10 (Final)，x86_64 |
| 编译器 | g++ (GCC) 4.4.7 20120313 (Red Hat 4.4.7-23)；g++-9 (GCC) 9.1.1 (`/usr/local/bin/g++-9`) |
| 内核 | 2.6.32-754.35.1.el6.x86_64 |
| 其它 | Python 3.4（自带）；另有 /usr/local/bin/python3.11 可运行测试运行器；valgrind 可用 |
| 验证方式 | 源码在 honor（唯一真实源，仅 git 提交）；编译/运行/测试**只在 el6**（el6-only 流程） |

## 2. 验证结果

### 2.1 本库自测（第三轮合并后共 38 个测试 TU；下表为 14 个既有 TU，新增 24 个缺陷排查回归 TU 见 §5）

| 测试 | 结果 |
|---|---|
| type_traits_test | PASS |
| move_test | PASS（96 checks，含 ①平凡/⑤数组/④载体入口） |
| variadic_test | PASS（含 cv 转发、头部匹配、TYPELIST_1..8、统一入口） |
| atomic_test | 262 checks, 0 failures |
| unique_ptr_test | PASS |
| shared_ptr_test | 191 checks, 0 failures（含 make_shared/allocate_shared 5~8 元） |
| move_optim_test | 10 checks, 0 failures（allocs=5 frees=5） |
| **move_align_test** | **25 checks, 0 failures**（A1/A8/A16/A32/A64 对齐与载体尺寸） |
| **move_exception_test** | **8 checks, 0 failures**（allocs=3 frees=3，窃取失败/析构兜底） |
| **diamond_resource_test** | **63 checks, 0 failures** |
| smoke | PASS（模块版本串正确） |
| **atomic_cxx14_compat_test** | **310 checks, 0 failures**（C++14 `<atomic>` 对齐：成员/自由函数/别名/锁宏） |
| **type_traits_cxx14_compat_test** | PASS（C++14 `<type_traits>` 对齐：59 个公开名编译期断言） |
| **move_utility_test** | **37 checks, 0 failures**（move 降级 / move_if_noexcept / swap / exchange / fwd） |

全部在 `-std=c++98 -O2 -pthread -Wall -Wextra -pedantic` 下编译：**0 警告**
（此前 4 条"匿名可变参数宏在 C99 中被引入"告警的消除方式见第 3 节）。

### 2.2 菱形继承 + 复杂资源专项（diamond_resource_test）

覆盖：虚继承菱形（Base←Left/Right←Bottom，虚基类偏移非零）、unique_ptr 转虚基类
指针调整、shared_ptr 多路径转型（dynamic/static/const）、别名构造、菱形 +
enable_shared_from_this、weak_ptr 环打断、FILE*/socketpair/池化缓冲区/数组
自定义删除器"恰好释放一次"、资源嵌在菱形对象内经虚基类销毁、构造抛异常不泄漏、
shared_ptr 原子自由函数、4 线程 × 2 万次共享/转型/释放压力测试。

- 四种优化级别 `-O0/-O1/-O2/-O3` 各 3 轮重复：全部 PASS；
- `valgrind --leak-check=full`：**0 errors，0 leaks**（diamond_resource_test、
  shared_ptr_test、unique_ptr_test 均通过）；
- 开发机对照（g++ 15.2 / clang++ 22.1.2）：同样 63 checks 全过。

### 2.3 GCC 6.4 原生测试集（适配副本重放）

开发机运行器生成 137 个测试的适配副本，其中 68 个是"纯 C++98 可表达"的测试；
在 el6 上用 g++ 4.4.7 重放：

```
总计 68 项： PASS 68, FAIL 0
  含 shared_ptr/cons/alloc、shared_ptr/modifiers/reset_alloc
```

68 项**全部通过**，其中两个 legacy 分配器测试
`shared_ptr/cons/alloc` 与 `shared_ptr/modifiers/reset_alloc` 也已转绿。

这两个测试引用 GCC 6.4 testsuite 的 `testsuite_allocator.h`，该头依赖
`<ext/alloc_traits.h>` / `__gnu_cxx::__alloc_traits`（GCC 4.5 才引入），
GCC 4.4.7 没有对应头，导致 `testsuite_allocator.cc` 与这两个测试编不过
（表现为 util 目标文件缺失 → LINK-FAIL/COMPILE-FAIL）。修复方式是新增
**测试设施兼容头**，不改 GCC 测试源码原文、不改库语义：

- `src/third_party/gcc-6.4/testsuite/compat/ext/alloc_traits.h`：
  - 新编译器（GCC ≥ 4.5，或 clang + 新 libstdc++）走
    `#include_next <ext/alloc_traits.h>`，使用真实头；
  - GCC 4.4.7 走其中与 GCC 6.4 该头 C++98 分支逐项对齐的
    `__gnu_cxx::__alloc_traits` 实现（`pointer/size_type/rebind/
    allocate/deallocate/construct/destroy/max_size/_S_on_swap` 等），
    并补上 `_GLIBCXX_USE_NOEXCEPT`（GCC 4.6+ 的宏）的 C++98 等价定义
    `throw()`；
- `src/tools/replay_adapted_tests.py`：编译测试与 testsuite util 目标文件时
  统一加入 `-I src/third_party/gcc-6.4/testsuite/compat`。

同一脚本在 el6 的 GCC 9.1.1 上重放同样为 72/72 PASS（本轮修复 4 个假 SKIP 后由 68 提升到 72），
说明兼容层对"新编译器 → 真实头"的路径无副作用。

### 2.4 负向测试（「必须编译失败」当成规格）

`src/tests/negative/` 的 **57** 个用例（加固版 runner：NEG-LINE 定位 + 预处理前置检查）在 el6 上全部符合预期（57/57 PASS，两个编译器均一致）：

```
$ cd src && /usr/local/bin/python3.11 tools/run_negative_tests.py --repo . --cxx g++ --jobs 4
总计 57 项：PASS 57
负向测试全部符合预期：该拒绝的都被拒绝，且拒绝原因正确。
```

覆盖 unique_ptr/shared_ptr 的拷贝禁用与 explicit 构造、C++98 8.5/14 的
copy-init 限制、const/volatile 对象移动、载体直接初始化与跨类型转移、
over-aligned(>128) 显式拒绝、变参元数上限（construct/make_unique/make_shared/
统一类型表宏）、C++14 对齐新约束（atomic/atomic_flag 不可拷贝、atomic<bool> 无
fetch、enable_if<false> 无 type、make_signed<bool>、aligned_storage<0>、
不可移动不可拷贝类型 swap 等）见 [`docs/负向测试.md`](负向测试.md)。运行器强制
`LC_ALL=C`，使 GCC 4.4.7 在中文环境下也输出英文诊断，同一份 `NEG-EXPECT`
正则可被 GCC 4.4 / GCC 15 / Clang 22 共用。

公开面布局守卫 `src/tools/check_layout.py`（ctest `layout_guard`）在 el6 上同样通过：
伞头 → 模块聚合头 → 细头/detail 的两级公开面完整，消费者未直接包含细头/detail。

### 2.5 参考对照优化在 GCC 4.4.7 上的验证

本轮按参考工程 `libs` 的移动语义/可变参数模块做的优化，在 el6 真机上同样成立：

| 优化 | el6 验证结果 |
|---|---|
| `move()` 六入口（①平凡 ②资源左值 ③tag ④载体 ⑤数组） | `move_test` 96 checks 全过；`int b=move(a)` / 数组 no-op / 载体转 tag 均可用 |
| 载体异常安全（窃取失败回收堆壳、`~rvalue` 吞 destroy 异常） | `move_exception_test` 8 checks 全过，分配/释放配平 |
| 载体 over-aligned（1/2/4/8/16/32/64/128 桶，>128 编译期拒绝） | `move_align_test` 25 checks 全过（`sizeof(rvalue<A32>)=96`、`sizeof(rvalue<A64>)=192`）；负例 `neg_carrier_over_aligned` 按预期编不过 |
| 变参 `contains/index_of` 命中即止 + cv 转发；`CXX14_TYPELIST_1..8` + `CXX14_TYPELIST(...)` | `variadic_test` 全过（含 8 元表与统一入口） |
| `make_shared`/`allocate_shared` 0~4 → **0~8 元**（对齐 GCC 6.4 变参 API） | `shared_ptr_test` 191 checks 全过（5/6/7/8 元就地构造） |

## 3. 为 GCC 4.4.7 做的兼容修复（5 处）

| 问题 | 现象 | 修复 |
|---|---|---|
| `__atomic_*` / `__ATOMIC_*` 不存在 | GCC 6.4 源码里的 `__atomic_load_n(&_M_use_count, __ATOMIC_RELAXED)` 等行编译失败 | 新增 `src/include/cxx14/detail/pre47_compat.hpp`：缺失时补 `__ATOMIC_*` 常量（0..5，与 `cxx14::memory_order` 一致）；函数语义由 `ext_shim.hpp` 的同名 C++98 包装（走自研原子模块的 `__sync_*`/自旋锁后端） |
| `__is_final` 内建不存在（GCC 4.7 引入） | `_Sp_ebo_helper` 的 EBO 选择失败 | `pre47_compat.hpp` 在老 GCC 上定义 `#define __is_final(T) 0` |
| `std::allocator<const T>` 实例化失败 | `make_shared<const int>` 时 GCC 4.4 的 `new_allocator` 两个 `address()` 重载冲突 | `ext_shim.hpp` 的 `_Sp_alloc_custom_hooks` 先 `remove_cv` 再比较 `std::allocator<...>` |
| `#pragma GCC diagnostic push/pop` 不支持（GCC 4.6 引入） | 大量 "‘#pragma GCC diagnostic’后需要 error、warning 或 ignored" 警告 | `pre47_compat.hpp` 提供 `CXX14_DIAG_PUSH/POP/IGNORE_*` 宏，老编译器上退化为空操作；替换三个头文件中的 pragma |
| 变参宏定义告警 | `-std=c++98 -Wall -Wextra -pedantic` 下，GCC 4.4 对 `# define __glibcxx_function_requires(...)` 的定义报 "匿名可变参数宏在 C99 中被引入"（每个含 smart_ptr.h 的 TU 2 条，共 4 条）；GCC 4.4 没有 `#pragma GCC diagnostic`，无法就地屏蔽 | 新增 `src/include/cxx14/detail/ext_shim_variadic.hpp`：把该变参宏定义隔离到仅有 `#pragma GCC system_header` 的小头（无任何 include，标记不外溢），GCC 4.4 / GCC 15 / Clang 22 实测均不再告警 |

## 4. 复现命令

```bash
# el6 上：本库自测
cd ~/cxx14_on_cxx98
for t in type_traits_test move_test variadic_test atomic_test \
         unique_ptr_test shared_ptr_test diamond_resource_test smoke \
         atomic_cxx14_compat_test type_traits_cxx14_compat_test move_utility_test; do
  g++ -std=c++98 -O2 -pthread -I src/include src/tests/$t.cpp src/src/libs.cpp -o /tmp/$t && /tmp/$t
done

# el6 上：菱形继承 + 复杂资源专项（多种优化级别）
for opt in -O0 -O1 -O2 -O3; do
  g++ -std=c++98 $opt -pthread -I src/include src/tests/diamond_resource_test.cpp \
      src/src/libs.cpp -o /tmp/d && /tmp/d
done

# 开发机生成适配副本后，在 el6 上重放 GCC 原生测试集：
#   （开发机）python3 src/tools/run_gcc_tests.py --profile cxx98
#   （同步 build/gcc-tests 到 el6 后）
python3.11 src/tools/replay_adapted_tests.py --repo ~/cxx14_on_cxx98 \
    --adapted /tmp/gcc-tests-adapted --cxx g++ --jobs 4

# el6 上：负向测试（48 例都必须编译失败且命中 NEG-EXPECT）
cd src && /usr/local/bin/python3.11 tools/run_negative_tests.py \
    --repo . --cxx g++ --jobs 4
```

## 5. 已知边界

- 老编译器默认走 `__sync_*` + 自旋锁后端（无 `__atomic_*`），语义正确但
  比无锁原子稍慢。

## 5. el6-only 统一门禁与双编译器数据（2026-11-27 起）

用户约定：honor 与开发机不再编译/运行代码，全部验证在 el6 完成。el6 无 CMake，
因此新增 `src/tools/el6_ci.py` 作为 **ctest 等价门禁**（逐个编译运行 `src/tests/*.cpp`、
负向测试、布局守卫、移植审计，并强制 0 警告；可选 GCC 原生套件）。

| 项 | g++ 4.4.7 | g++-9.1.1 |
|---|---|---|
| 自测 TU（38 个） | **38/38 PASS，0 警告** | **38/38 PASS，0 警告** |
| 负向测试（57） | **57/57 PASS** | **57/57 PASS** |
| GCC 原生套件（137） | **72 PASS / FAIL-LIB 0** / SKIP-CXX11 32 / SKIP-HARD 33 | 同左（runner 需 GCC6.4+ 编译 testsuite util，故用 g++-9） |
| 原生套件重放 | 72/72 PASS（适配副本） | 72/72 PASS |
| 布局守卫 / 保真度审计 | PASS（19 头）/ 结构 4/4、保留率 59.7%~84.3% | 同左 |
| valgrind 3.8.1 | 并发/异常/对齐关键用例 0 error 0 leak | 同（4.4.7 构建二进制） |

命令（el6 上执行）：

```bash
cd <源码树>
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2                        # 4.4.7
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2        # 9.1.1
python3.11 src/tools/run_gcc_tests.py --profile cxx98 --jobs 2     --cxx /usr/local/bin/g++-9 --build-dir /tmp/run9 --json /tmp/r9.json
```

## 6. 第三轮缺陷排查在 el6 上的验证（2026-11-27）

7 个并行任务（type_traits/atomic/move/variadic/unique_ptr/shared_ptr/跨模块探针）修复
26 个真实缺陷 + 12 项跨模块缺口，新增 26 个回归测试 TU 与 9 个负向用例；全部 el6-only
复验。要点：

- 双编译器 0 警告：修复了 g++-9 在 C++98 模式下对 `nullptr` 标识符
  （`-Wc++11-compat`）与 `pop_macro` 恢复宿主变参宏（`-Wvariadic-macros`）的告警
  （分别用 `detail/nullptr_obj.hpp`、`detail/ext_shim_end.hpp` 的 `system_header` 定点隔离）。
- GCC 原生套件 68 → **72 PASS**（修掉 4 个假 SKIP，FAIL-LIB 保持 0）。
- valgrind 在 `atomic<long double>::compare_exchange` 发现 padding 读取提示（F13），
  与 GCC 6.4 参考实现行为一致，记录为已知边界（见
  [`缺陷排查与修复_汇总.md`](缺陷排查与修复_汇总.md) §5）。
- 详细清单与每模块数据见 [`缺陷排查与修复_汇总.md`](缺陷排查与修复_汇总.md)。

