# smart_ptr（M-smart_ptr）狩猎报告 — task-36

- 工作树 / 分支：`_wt/rev-consumer-smart`，`hunt/smart_ptr`（基于 main `d86bb70`）
- 范围：`include/cxx14/smart_ptr/`（5 个公开头 4939 行 + `detail/*`）、契约
  `docs/test-contract/smart_ptr.md`、`tests/unit/smart_ptr/`（23 个 TU）
- 方法：TSan（并发引用计数 ≥1e6 次 RMW）、ASan/UBSan/LSan、-m32、-O3、
  `-fno-rtti`、C++14 双标准差分（libstdc++ 与 libc++）、旧编译器矩阵
  （gcc 4.4.7 / 5.4 / clang 3.4 / 3.8）、MSVC 19.51 x64/Win32、负向编译探针。

## 0. 结论

**P0 = 0，P1 = 0，P2 = 0，P3 = 5（文档 / 可复现性问题，不阻断发布）**。

未发现引用计数、控制块、`weak_ptr` 竞态、`make_shared/allocate_shared`、
`unique_ptr` 数组/删除器/布局语义缺陷；所有已知缺陷回归（SMARTPTR-001/003、
BUG-R2-SP-001、mutation M2 等）经 ASan/32 位/双标准复核全部通过。
`include/**` 无需改动。P3 建议随本轮顺手修契约文案/补 TSan 目标。

## 1. 验证矩阵

### 1.1 本地单机（g++ 15.2.0, clang 22.1.2）

| 项 | 命令/目标 | 结果 |
|---|---|---|
| ASan+LSan+UBSan 全 `smart_ptr` 测试 | `ctest -R smart_ptr`（ASan 构建） | **25/25 PASS**（模块 label 23/23；含 selfsuff + phase2 集成） |
| -m32 全 `smart_ptr` 测试 | `ctest -R smart_ptr`（`-m32` Release） | **25/25 PASS** |
| TSan 仓库并发路径测试 | `ctest -R smart_ptr_concurrent_paths`（TSan 构建） | **1/1 PASS**，0 race |
| 并发压力 harness | `stress_smart`（4 线程） | plain/ASan/m32/O3/-O3/`-fno-rtti` 全 0 失败；TSan scale=1/3 **0 race** |
| 边界语义 harness | `edge_smart` | plain/ASan(+leak)/m32 全 0 失败 |
| 双标准差分 | `diff_smart`（同一 TU 跑 cxx14:: 与 std:: 对比 25 个可观察量） | **0/25 差异** |
| 负向编译 | 3 个 `neg_*.cpp` | 全部按契约 B 边界失败（`binding reference ... discards qualifiers`） |
| 头文件矩阵 | C++98/11/14/17/20 × g++15/clang22 × 2 种 include 顺序 + 双包含宏卫生，`-Wall -Wextra -pedantic -Werror` | 全 PASS；g++4.4 的 C++98 PASS（该编译器不支持 -std=c++11+，环境限制） |

### 1.2 远端 / 跨平台

| 平台 | 配置 | 结果 |
|---|---|---|
| centos6 | g++ 4.4.7 / clang 3.4.2，64-bit & 32-bit，scale=8 | 4/4 `SUMMARY failures=0` |
| ubuntu16 | g++ 5.4.0 / clang 3.8.0，64-bit & 32-bit，scale=8 | 4/4 `SUMMARY failures=0` |
| macOS | Apple clang 17.0.0，C++98 压力 scale=16 | `failures=0` |
| macOS | Apple clang 17.0.0，C++14 双标准差分（libc++ 对照） | `diff_smart failures=0` |
| win11 | MSVC 19.51.36260，x64 & Win32，`/std:c++14 /utf-8 /Zc:__cplusplus` | 两架构均 0 失败（`sizeof(void*)`=8/4） |
| 原子语义 | `atomic_is_lock_free` cxx14 vs std（含/不含 `-pthread`） | 两者恒 0（false），一致 |

## 2. 并发专项（TSan）

`_hunt/smart_ptr-bughunt/stress_smart.cpp`（C++98 + pthread，scale 可调）：

1. **引用计数并发拷贝**：4 线程 × 250k 次 `shared_ptr` 拷贝/赋值/reset（每次 3+ 次
   RMW），共 **≥1e6 次并发引用计数操作**；结束时 `use_count==1`、对象恰好析构 1 次。
2. **weak_ptr::lock 与最后 shared_ptr 释放竞态**：200 轮 × 4 线程 × 2000 次
   `lock()`（共 1.6e6 次），同时丢弃最后一个 shared_ptr；校验 lock 返回空或有效
   对象、`expired()`、控制块无 UAF/泄漏（ASan+LSan 兜底）。
3. **enable_shared_from_this 并发**：4 线程 × 20k 次 `shared_from_this()`，同 owner；
4. **原子自由函数**：`atomic_load/store/exchange/compare_exchange_strong` 4 线程
   混合无死锁（`_Sp_locker` 64 锁池 + 双键定序），CAS 成功/失败回写语义正确；
5. **make_shared/allocate_shared 并发**：4 线程 × 50k 创建销毁，自定义分配器
   allocate/deallocate 严格配平，对象构造/析构配平；
6. `-fno-rtti` 同压测：0 失败（非 RTTI 工厂路径）。

TSan 结果：**scale=1（≥1e6 ops）与 scale=3 均 0 data race 报告、0 失败**；
仓库自带 `smart_ptr_concurrent_paths_test` 在 TSan 下同样 0 race。

## 3. 生命周期 / 语义边界（`edge_smart.cpp`、`nortti_probe.cpp`、`array_sp_probe.cpp`）

- 工厂 v8.1 `ref/cref` 解包：`make_shared/allocate_shared/make_unique` 的 0~8 元、
  混合 `ref/cref`、8 元宏生成档、`tag<T>` 原样透传、构造抛异常回滚（ASan 无泄漏）；
  非 wrapper 实参仍按 `const&`（负向编译探针确认，属契约 B 边界）。
- `shared_ptr(nullptr, deleter)`：`get()==0`、`use_count==1`、析构再调用删除器一次。
- 别名构造、`owner_before`/`owner_less`（shared/weak 混用）、三组 cast（含失败
  dynamic 返回空且不改源）、`get_deleter`（RTTI 档）、`hash`。
- `shared_ptr(unique_ptr<T[]>)` 接管后 `delete[]` 析构计数正确；独立探针
  `shared_ptr<T[]>` 裸数组路径 4/4 元素析构、weak/拷贝计数正确（B3 实现细节）。
- `weak_ptr` 过期后 lock 为空、过期 weak 构造 shared_ptr 抛 `bad_weak_ptr`；
  `bad_weak_ptr` 可被 `std::exception` 捕获；`enable_shared_from_this` 未绑定抛
  `bad_weak_ptr`；`allocate_shared` 分配器抛 `bad_alloc` 传播且无泄漏。
- `unique_ptr`：`T[]`/`make_unique<T[]>` 析构计数、`operator[]`、自定义/引用删除器、
  派生→基转换移动、release/reset/二次 reset/自 swap/自移动、EBO
  （空删除器 `sizeof==pointer`）、`shared_ptr/weak_ptr` 均为 2×指针大小。
- 布局 vs std 差分（C++14，11 组合）：`unique_ptr<int,E>`、`int[],E`、`int,D`、
  `int[],D`、`int,E&`、`int[],E&`、函数指针删除器、`shared_ptr/weak_ptr<void/int>`
  **sizeof 全部相等**（EBO 对数组特化同样生效）。
- `shared_ptr_atomic` C 类不提供项确认：C++14 显式内存序 `*_explicit` /
  `memory_order` / volatile 重载均未定义（头内仅注释）。
- 已知缺陷回归：SMARTPTR-001（数组 delete[]）、SMARTPTR-003（nullptr 删除器）、
  BUG-R2-SP-001（make_shared 隐式转换）、MI 比较、ref/void 删除器等 bug 测试在
  ASan + 32 位下全部通过。

## 4. P3 明细（建议本轮修，均不涉及 `include/**` 代码）

**P3-1 契约 §0 头文件行数漂移**
`docs/test-contract/smart_ptr.md:18-21` 写 `smart_ptr.hpp` 60 / `unique_ptr.hpp` 1363 /
`shared_ptr.hpp` 900；实测 `wc -l` 为 **68 / 1439 / 924**（`shared_ptr_base.hpp` 2244、
`shared_ptr_atomic.hpp` 332 正确）。聚合头因 BUG-CXX14-003 词汇宏窗口、unique_ptr/
shared_ptr 因新增档/注释而增长。

**P3-2 契约测试数量过时**
`docs/test-contract/smart_ptr.md:238,241` 写 "21 个测试可执行文件 / 21/21 全绿"；
实测 `ctest -L cxx14_module_smart_ptr -N` 为 **23** 个（`ctest -R smart_ptr` 25 个，
含 selfsuff + phase2）。ASan/`-m32` 实测均为 25/25。

**P3-3 U18 声称的 unique_ptr 自由函数 `get_deleter` 不存在**
`docs/test-contract/smart_ptr.md:74` 写 `get_deleter<T>(const unique_ptr<...>&)`；
实现只有成员 `unique_ptr::get_deleter()`（`include/cxx14/smart_ptr/unique_ptr.hpp:698,
703,996,1001`），没有同名自由函数；C++14 `std::get_deleter` 也只对 `shared_ptr` 提供。
`UniquePtr.get_deleter` 测试用的是成员形式。建议契约改为成员函数表述。

**P3-4 `atomic_is_lock_free` 注释与契约 A1 不一致**
`include/cxx14/smart_ptr/shared_ptr_atomic.hpp:23-24` 写 "无活动线程时 true，否则
false"；实现按 `CXX14_PLATFORM_THREAD_ACTIVE_P()`（GCC `__gthread_active_p()`）判断，
在 pthread 运行时**恒 false**（本机实测 idle/busy 均 false，cxx14==std），与契约
A1（`smart_ptr.md:106` "恒 false"）一致。建议修注释措辞。

**P3-5 TSan 结论缺可复现入口**
`docs/test-contract/smart_ptr.md:239` 勾选 "TSan：并发路径测试 0 data race（见报告）"，
但仓库内 smart_ptr 没有 TSan CMake 选项/target/脚本（sibling atomic 模块有
`*_contention_test` 先例；全仓 grep 仅 example/README 提到 TSan）。本次已用
`_hunt/smart_ptr-bughunt/stress_smart.cpp`（参数化 scale）+ 仓库
`smart_ptr_concurrent_paths_test` 在本地 TSan 复现 0 race；建议补
`CXX14_ENABLE_TSAN` 选项与 `tsan` label，或沉淀独立脚本。

## 5. 复现与产物

- harness 源码：`_hunt/smart_ptr-bughunt/`
  `stress_smart.cpp`（并发/生命周期/TSan/ASan，`scale` 参数）、
  `edge_smart.cpp`（边界语义）、`nortti_probe.cpp`、`array_sp_probe.cpp`、
  `diff_smart.cpp` + `diff_case_body.inc`（C++14 双标准差分）、
  `atomic_lockfree_probe.cpp` / `atomic_lockfree_std.cpp`、`neg_ref_*.cpp` /
  `neg_unique_ref_plain.cpp`、`run_remote_stress.sh`、`hdr_v1/v2.cpp`、
  `macro_hygiene.cpp`、`win_probe.cpp`（MSVC 探针）。
- 日志：`_hunt/smart_ptr-bughunt/logs/`（`remote_centos6.log`、`remote_ubuntu16.log`、
  `remote_macos*.log`、`remote_win11.log`、`local_san.log`、`local_tsan2.log` 等）。
- 关键命令：
  - `g++ -std=c++98 -O1 -g -fsanitize=thread -pthread -I include stress_smart.cpp && ./a.out 1`
  - `g++ -std=c++98 -O1 -g -fsanitize=address,undefined -I include stress_smart.cpp && ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1 ./a.out`
  - `g++ -m32 -std=c++98 -O2 -pthread -I include stress_smart.cpp`
  - `g++ -std=c++14 -I include diff_smart.cpp`（libstdc++ 对照；macOS 用 libc++）
  - ASan/TSan/m32 全测试：`cmake -S . -B <dir> -DCXX14_ENABLE_INFRA_TESTS=OFF
    -DCMAKE_CXX_FLAGS=... && ctest -R smart_ptr`

## 6. 判定

**不自行放行（按任务要求）**：代码面无 P0/P1/P2 —— smart_ptr 并发/生命周期/
布局语义在 TSan/ASan/LSan/UBSan、32 位、O3、`-fno-rtti`、双标准对照、旧编译器
与 MSVC 矩阵下均未发现缺陷；已知缺陷回归全部通过。剩余 5 条 P3 均为
契约文档漂移 / TSan 可复现入口缺失，建议修 P3-1~P3-5（不改 `include/**`）后
由 lead 复核决定是否放行。

> 说明：本分支仅本地提交，未 push（由 lead 统一推送）。
