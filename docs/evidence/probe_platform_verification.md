# probe 平台未验证项真实验证（S10 libc++ / S11b Windows 头）

- 基线：`main = 7f04bd1`（r113 工作树）
- 执行环境：Ubuntu 26.04 容器/主机，`clang++ 22.1.2`；libc++ 21.1.8 运行时 + 21.1.8 开发头；
  mingw-w64 `x86_64-w64-mingw32-g++ 13-posix`（GCC 13.2.0，x86_64 目标）
- 未跑库测试/矩阵；只做 probe 的交叉编译与运行冒烟。
- 依赖解包目录（不提交，桌面磁盘）：`/home/wpx/桌面/tmp/r113-deps/`
  - `libcxx/`：`libc++-dev`、`libc++-21-dev`、`libc++abi-21-dev`、`libc++1`、`libc++abi1` 的 `dpkg-deb -x` 解包
  - `mingw/`：`g++/gcc-mingw-w64-x86-64{,-posix}`、`mingw-w64-{x86-64-dev,common}` 的选择性解包

## 1. 复现命令

```bash
DEPS='/home/wpx/桌面/tmp/r113-deps'
BASE="$DEPS/mingw"
GXX="$BASE/usr/bin/x86_64-w64-mingw32-g++-posix"
GCCLIB="$BASE/usr/lib/gcc/x86_64-w64-mingw32/13-posix"
TARGET="$BASE/usr/x86_64-w64-mingw32"
FLAGS="-B$GCCLIB/ -isystem $GCCLIB/include/c++ \
  -isystem $GCCLIB/include/c++/x86_64-w64-mingw32 \
  -isystem $GCCLIB/include -isystem $TARGET/include"

CXX14_LIBCXX_ROOT="$DEPS/libcxx" \
CXX14_MINGW_GXX="$GXX" \
CXX14_MINGW_FLAGS="$FLAGS" \
python3 src/tools/probe_std_deps.py --repo . --link-check --hostile
```

实测（task-124 修复后）：`probe_rc=1`（S10 PASS、S11 PASS、S11b FAIL：msvc_atomic 未验证 + Win32 头 C++98 `long long` 告警；无 A 类不自足）。
完整输出见同目录 [`probe_platform_verification.log`](probe_platform_verification.log)。

## 2. S10 libc++/libc++abi 交叉验证（真实验证）

```text
S10 libc++/libc++abi 交叉验证（真实结果，未验证=FAIL）   PASS
  S10 命中：clang++ -std=c++98 -stdlib=libc++ -nostdinc++ \
    -I $DEPS/libcxx/usr/include/c++/v1 -I <repo>/src/include ... -lc++abi
  LIBCXX_CROSS_OK 41
```

- 覆盖：`shared_ptr` / `vector` / `bitset` / `mutex` / `exception_ptr` +
  `typeid(std::runtime_error)` 动态类型检查；编译、链接、运行均 rc=0。
- 该检查现在**自动探测**系统 libc++ 头（`/usr/include/c++/v1` 等）；找不到时
  明确输出 **未验证=FAIL（klass=C）**，绝不 PASS。

## 3. S11b Windows 专属头 mingw-w64 实际编译（真实结果）

命令模板：

```bash
"$GXX" -std=c++98 -Wall -Wextra -pedantic -fsyntax-only \
  -I <repo>/src/include $FLAGS tu.cpp
```

| 头 | rc | 告警 | 真实结果 |
|---|---|---|---|
| `detail/platform/compiler/msvc_atomic.hpp` | 1 | 0 | **UNVERIFIED**：`#if !defined(_MSC_VER)` 守卫 `#error`（本头只用于 MSVC/clang-cl；mingw 无 MSVC 前端，不能验证） |
| `detail/platform/os/win32/clock.hpp` | 0 | 36 | **WARN**：编译通过，但 C++98 `-pedantic` 报 `long long` 整型常量告警（`116444736000000000ULL` 等） |
| `detail/platform/os/win32/gthread.hpp` | 0 | 54 | **WARN**：同 `clock.hpp` 告警（包含关系） |
| `detail/platform/os/win32/wait_address.hpp` | 0 | 45 | **WARN**：同 `clock.hpp` 告警（包含关系） |

S11b 门禁结果：**FAIL**（`msvc_atomic` 未验证=FAIL；3 个 Win32 头编译成功但告警
未清零）。这里**没有把未验证当 PASS**，也没有用 `-Wno-long-long` 等开关掩盖告警。

## 4. 与 S11 的关系（task-124 后）

- `atomic_futex.hpp` 独立编译的真实现已修复（`atomic.hpp` 在 include futex 头前前向声明 owner 类型），S11 宿主编译现在 **PASS**，A 类真实 0。
- S11b 取代 S11 中 4 个 Windows 头的“宿主编译 #error 未验证”证据：现在给出
  mingw-w64 真实编译结果；`msvc_atomic` 的 MSVC 专属路径仍需 MSVC job（未验证=FAIL）。

## 5. 未覆盖边界（如实）

- `msvc_atomic.hpp` 的 `_MSC_VER` 分支（含 32 位 `_M_IX86`）需要 MSVC/clang-cl 真机；
  mingw 目标无法覆盖，故保持 **未验证=FAIL**。
- 本轮用 `x86_64-w64-mingw32` 目标验证 4 个头；未安装 i686 mingw（x86_64 目标已能
  证明 Win32 头自足性与 `#error` 守卫行为；i686 专属 `_M_IX86` 分支仍属 MSVC job）。
- 依赖目录只在桌面 `/home/wpx/桌面/tmp/r113-deps/`，不进入仓库；不涉及 /tmp。
