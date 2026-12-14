# macarm（macOS arm64）深度测试报告

> 日期：2026-12-14　机器：`macarm`（Apple M2 / T8112，8 核）
> 被测提交：`ae5b2749`（含 type_traits 引用折叠修复 `983bcf4a`）
> 构建方式：远端 `nohup` 后台 + 本地稀疏轮询；每命令 **`-j3`（≤3 核）**，严格串行

## 1. 环境

| 项 | 值 |
|---|---|
| 系统 | macOS 27.2.1（Darwin 27.2.0，`RELEASE_ARM64_T8112`） |
| 架构 | `arm64` |
| 编译器 | Apple clang 21.0.0（`clang-2100.4.1.1`，target `arm64-apple-darwin27.2.0`） |
| CMake | 4.5.1（pip 安装） |
| CPU | 8 核 |
| 工作目录 | `~/cxx14-verify/macarm`（源码 `repo/`） |

## 2. 测试矩阵与结果

| 阶段 | 配置 | 结果 |
|---|---|---|
| Debug 基线 | `-DCMAKE_BUILD_TYPE=Debug` | **237/237 PASS**（0 失败） |
| O2 严格档 | `-O2 -std=c++98 -pedantic-errors -Wall -Wextra -Werror` | **237/237 PASS**（0 告警/错误） |
| ASan+UBSan | `-fsanitize=address,undefined`、`CXX14_SANITIZER_SAFE=ON` | **234/234 PASS**（排除 3 个替换全局 new/delete 的 TU：`algorithm/exception_fallback`、`move/rvalue`、`smart_ptr/shared_ptr`） |
| 时序重复 | `ctest -j1 -L cxx14_timing --repeat until-fail:5` | **4/4 PASS**（5 轮无 flake） |
| 负向用例 | `run_negative_tests.py --gate` | **248/248 PASS**（A 真实违规 0、C 未验证 0、B 收口 0） |
| ARM64 探针 | `arm64_probe.cpp` + 双标准 `type_traits` 对拍 | 见 §3/§4 |
| 双标准行为对拍 | 容器/算法/智能指针/元组/函数/原子 vs `std`（C++14） | **0 mismatch**（`arm64_dual.cpp`） |

## 3. ARM64 探针结果

```
char_signed=1 long_double=8 max_align=8(alignof std) ptr=8
atomic_long_lockfree=1/1 atomic_ptr_lockfree=1/1
size_t=8 ptrdiff=8 int64=8
exception_ptr=1
```

- `char` 在 AppleClang arm64 为**有符号**（与 x86 同向；ARM32 的默认无符号差异未覆盖，见 §6）；
- `long double` = 8 字节；`atomic<long>`/`atomic<void*>` 与 std 同判 lock-free；
- `exception_ptr` 跨 ABI 正常。

### max_align_t 平台边界（B 类，非缺陷）
| 类型 | `sizeof` | `alignof` |
|---|---:|---:|
| `std::max_align_t`（libc++） | 8 | 8 |
| `cxx14::max_align_t` | 32 | **16** |

`cxx14::max_align_t` 在 macOS arm64 上**过对齐**（16 > 8），满足“对齐不小于任何标量”的标准要求（POD 载体安全）；已登记为 B 类平台边界并写入 `docs/test-contract/cxx14.md` 与 `docs/API分析/07-cstddef.md`。

## 4. 挖掘到的新 Bug 与修复

### BUG-ARM64-TT-001：引用类型的 copy traits 引用折叠错误（已修）
- **发现方式**：macarm 双标准 `type_traits` 对拍（C++14 模式下 `std::` vs `cxx14::`）。
- **现象**：
  - `is_copy_constructible<int&&>`：std=0，cxx14 误判 **1（假阳性）**；
  - `is_copy_assignable<int&&>`：std=1，cxx14 误判 **0（假阴性）**。
- **根因**：`detail::copy_arg<T>` / `detail::lref_arg<T>` 对引用类型直接取 `T`/`const T&`，未做 C++11 引用折叠：
  - `T = U&&` 时 `const T&` 应为 `U&`（不是 `U&&`）；
  - `T = U&&` 时 `T&` 应为 `U&`（不是 `U&&`）。
- **修复**：`copy_arg<T,true>` / `lref_arg<T,true>` 统一为 `remove_reference<T>::type&`。
- **回归测试**：`tests/cxx14/type_traits/type_traits_cxx14_a4_move_test.cpp` 新增
  `int&&`/`const int&`/`int&`/`const int&&`/`volatile int&` 的 copy 构造/赋值对拍。
- **验证**：本地默认 237/237、INFRA 249/249、覆盖率 17 模块 100%、API 清单门禁 PASS；macarm 重新跑完整 deep3 矩阵 **O2 237/237、ASan 234/234、负向 248/248、探针 0 失败**。

## 4.1 双标准行为对拍（补充）

`arm64_dual.cpp` 在 macarm 的 C++14 模式下同时使用 `std::` 与 `cxx14::`，对以下行为做等值比较：

- `vector` 插入/删除/排序/去重；`deque`、`list`（sort/unique）、`forward_list`；
- `map`/`set`/`unordered_map` 的插入/删除/查找/计数；
- `<algorithm>` 的 copy/count/find/sort；
- `shared_ptr`/`weak_ptr` 的 use_count/lock/expired、`unique_ptr`；
- `tuple`/`pair`/`function`；`atomic<int>` 的 fetch_add/load。

结果：**build=0、run=0、fails=0（0 mismatch）**。该探针未发现新的行为缺陷。

## 5. 门禁与质量状态
| 项 | 状态 |
|---|---|
| 本地默认 ctest | 237/237 PASS |
| 本地 INFRA ctest | 249/249 PASS（含 API 清单门禁） |
| 覆盖率门禁 | 17 模块 line/branch 100% PASS |
| API 清单门禁（GCC 6.4 严格 C++14） | PASS |
| tools 审计 | PASS |
| macarm O2/ASan/UBSan/负向/时序 | 全部 PASS（见 §2） |

## 6. 未覆盖/剩余风险
1. **Windows ARM64 / 32 位 ARM** 未测（Windows ARM64 需 MSVC ARM64 机器；32 位 ARM 暂列低优先级）。
2. **TSan/MSan** 未跑（本轮 ASan+UBSan；并发数据竞争静态/动态验证留待 1.0.1 计划 WP4）。
3. **API 清单门禁未在 macarm 运行**（libclang 可选依赖；门禁只在本地现代机器跑，符合项目门禁政策）。
4. **示例项目**（cpp-sort/ConcurrentQueue/range-v3）未在 macarm 编译；1.0.1 计划 WP1 列为 Should。
5. CMake 4.5.1 + AppleClang 21 为唯一 ARM64 工具链组合；未覆盖 AppleClang 旧版本/brew GCC ARM64。
6. `max_align_t` 的 16/8 差异为已登记 B 类边界，消费方若要求与 `std::max_align_t` 逐字节同型需自行注意。

## 7. 复现方式
```bash
# 远端源码目录
cd ~/cxx14-verify/macarm/repo
# O2 严格档
cmake -S . -B build-o2 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-O2 -std=c++98 -pedantic-errors -Wall -Wextra -Werror"
cmake --build build-o2 -j3 && ctest --test-dir build-o2 -j3
# ASan+UBSan
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DCXX14_SANITIZER_SAFE=ON \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build-asan -j3 && ctest --test-dir build-asan -j3
```
证据：`~/cxx14-verify/macarm/{run-deep3.log,test3-o2.log,test3-asan.log,test3-negative.log,test3-timing.log,probe3-run.log,traits3-run.log}`。
