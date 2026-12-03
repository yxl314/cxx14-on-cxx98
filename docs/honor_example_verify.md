# honor example 目录编译/运行验证报告（task-134）

- 日期：2026-12-03
- 设备：honor `honor@192.168.5.30`（Ubuntu 24.04.5 LTS PRoot aarch64）
- 目标路径：`/home/honor/桌面/code/cxx14_on_cxx98/example`（**用户指定路径，存在**）
- 编译器：g++ 13.3.0、clang++ 18.1.3、CMake 3.28.3
- 边界：未修改 example 源码/仓库源码；未使用 `/tmp`（`TMPDIR` 设为桌面持久目录）；未跑矩阵

## 1. 结论摘要

用户指定路径的 **example 源码与当前仓库 example 完全一致**（8 个文件 hash 全同），
但该路径所属 clone 的**库源码快照过旧**（`git HEAD = 1e2da92`，早于 B6 `36fe541`）：

| 构建方式（目标路径自身库 `1e2da92`） | 编译 | 运行 |
|---|---|---|
| g++ `-std=c++98 -O2 -pthread` | PASS | **SIGSEGV rc=139** |
| clang++ 同 flags（无 `-latomic`） | FAIL（需 `-latomic`） | — |
| clang++ 同 flags + `-latomic` | PASS | **SIGSEGV rc=139** |
| CMake 3.28.3（CMakeLists 默认 flags，非 `-O2`） | PASS | PASS，输出完整 |

gdb 回栈确认失败在 **B6 同源 AArch64 sret 问题**：

```text
std::current_exception()
cxx14::detail::platform::exception_ptr_abi_current(void*)
cxx14::make_exception_ptr<cxx14::future_error>(...)
cxx14::__future_base::_State_baseV2::_M_break_promise(...)
demo_future()
example_concurrency()
main()
```

=> 目标路径的 `example` 本身没有坏，坏在它 `../src` 指向的旧库快照；把 example 源码
**原样**接到当前库（`04707b3`，含 B6 `36fe541`）后：

| 构建方式（目标 example 源码 + 当前库） | 编译 | 运行 |
|---|---|---|
| g++ `-std=c++98 -O2 -pthread` | PASS | **PASS rc=0**，输出含目标语句 |
| clang++ 同 flags + `-latomic` | PASS | **PASS rc=0**，输出含目标语句 |

目标输出原文（两编译器均命中 1 次）：

```text
全部 5 个域示例运行完毕，退出码 0。
```

## 2. 目标路径与仓库 example 的一致性

- 目标 clone：`/home/honor/桌面/code/cxx14_on_cxx98`，`git HEAD = 1e2da92a32dbb150393b4bf35b3e066beb85e7eb`，
  `git status --porcelain` 为空；
- `example/` 8 个文件（`main.cpp`、`stl.cpp`、`smart_ptr.cpp`、`concurrency.cpp`、
  `chrono.cpp`、`type_traits.cpp`、`examples.hpp`、`CMakeLists.txt`）与当前 m130
  `example/` 的 sha256 **逐文件完全一致**；
- 差异不在 example，目标 clone 的 `src/` 库快照缺少 B6 AArch64 sret 修复。

## 3. 目标路径真实失败证据

### 3.1 g++ 直接编译（目标自身库）

```bash
cd /home/honor/桌面/code/cxx14_on_cxx98
g++ -std=c++98 -O2 -pthread -I src/include example/*.cpp src/src/libs.cpp \
    -o /home/honor/桌面/cxx14_example_verify/cxx14_example_gcc
# build rc=0
./cxx14_example_gcc   # rc=139（SIGSEGV）
```

运行停在并发示例 `demo_future()`；完整回栈见
`/home/honor/桌面/cxx14_example_verify/gcc.gdb.log`。

### 3.2 clang++ 直接编译（目标自身库）

```bash
clang++ -std=c++98 -O2 -pthread -I src/include example/*.cpp src/src/libs.cpp \
    -o .../cxx14_example_clang_natomic
# rc=1（提示需要 -latomic）
clang++ ... -latomic -o .../cxx14_example_clang
# build rc=0
./cxx14_example_clang   # rc=139（SIGSEGV），同一 B6 根因
```

### 3.3 CMake（目标自身库，CMakeLists 原样）

```bash
cmake -S example -B /home/honor/桌面/cxx14_example_verify/cmake-build
cmake --build ... -j2
./cmake-build/cxx14_example
# rc=0，输出“全部 5 个域示例运行完毕，退出码 0。”
```

CMake 默认构建未启用 `-O2`，未触发直接 `-O2` 路径上的异常；该事实仅记录，不能替代
任务要求的 g++/clang++ `-O2` 直接编译结果。

## 4. 当前库（B6）真实通过证据

使用**目标路径的 example 源码原文未改**，把 include/libs 指向 honor 矩阵当前源码
`/home/honor/cxx14-matrix-work-j4b`（来自 m130 `04707b3`，含 B6 `36fe541`）：

```bash
# g++
g++ -std=c++98 -O2 -pthread -I "$CUR/src/include" \
    "$BASE"/example/*.cpp "$CUR/src/src/libs.cpp" -o .../current/cxx14_example_gcc_cur
# build rc=0
./cxx14_example_gcc_cur     # rc=0，输出含“全部 5 个域示例运行完毕，退出码 0。”

# clang++
clang++ -std=c++98 -O2 -pthread -I "$CUR/src/include" \
    "$BASE"/example/*.cpp "$CUR/src/src/libs.cpp" -latomic -o .../current/cxx14_example_clang_cur
# build rc=0
./cxx14_example_clang_cur     # rc=0，同上
```

（实际文件名 `cxx14_example_clang_cur`；两 run log 均 20802 bytes，退出码 0。）

## 5. 与其它设备结果对齐

- g++ 直接：目标旧库失败；当前 B6 库通过；与 x86 上 g++ 直接通过一致（旧库问题仅
  AArch64 sret 触发）。
- clang++：需要 `-latomic`（与其它 Linux 设备口径一致）；当前 B6 库通过。
- CMake：honor 有 CMake 3.28.3，目标 example 原样可配置/构建/运行通过（默认 flags）；
  与“CMake 版本受限”的其它老设备不冲突。
- **目标路径自身的库快照 `1e2da92` 需同步到当前 main 后才能让目标路径的 `-O2`
  直接运行也通过**；本次未修改目标 clone。

## 6. 证据路径（桌面持久磁盘，未用 /tmp）

```text
/home/honor/桌面/cxx14_example_verify/
├── gcc.build.log / gcc.run.log / gcc.gdb.log
├── clang.natomic.build.log / clang.build.log / clang.run.log
├── cmake.configure.log / cmake.build.log / cmake.run.log
├── cmake-build/cxx14_example
└── current/                      # 目标 example 源码 + 当前 B6 库
    ├── gcc.build.log / gcc.run.log
    ├── clang.build.log / clang.run.log
    ├── cxx14_example_gcc_cur
    └── cxx14_example_clang_cur
```

- 目标源码未改；当前库源码 `j4b` 来自 m130 `04707b3`（B6 `36fe541`）；
- CMake/build 临时文件均在 `TMPDIR=/home/honor/桌面/cxx14_example_verify/tmp`。

## 7. 结论

目标路径的 example 工程源码正确且与当前仓库一致；其直接 `g++/clang++ -O2` 运行失败
**不是 example 工程问题，而是目标 clone 的旧库快照缺 B6**。当前库（`04707b3`）用
目标 example 原文可真实通过 g++/clang++ 直接编译运行与 CMake 构建运行。建议把目标
路径的 clone 同步到当前 main 后重跑；本次按实际失败如实记录，不修改源码规避。
