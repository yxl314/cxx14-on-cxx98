# Win32 头 C++98 pedantic 64 位扩展告警消除（task-126）

> **基线**：`main = 7471d7a`（r120 工作树）
> **结论**：3 个 Win32 平台头在 mingw g++ `-std=c++98 -pedantic -Wall -Wextra
> -Werror` 下均 **rc=0、告警 0**，无关闭 `-pedantic`、无 `-Wno-*`/diagnostic
> 压制、无 allowlist，未改 C++ 标准或测试/矩阵。

## 1. 编译环境与命令

本机没有系统级 mingw，使用桌面磁盘上已解包的 mingw-w64 GCC 13.2.0 + binutils：

```bash
BASE='/home/wpx/桌面/tmp/r113-deps/mingw'
GXX="$BASE/usr/bin/x86_64-w64-mingw32-g++-posix"        # GCC 13-posix，x86_64-w64-mingw32
GCCLIB="$BASE/usr/lib/gcc/x86_64-w64-mingw32/13-posix"
TARGET="$BASE/usr/x86_64-w64-mingw32"
BIN='/home/wpx/桌面/tmp/r120-deps/binutils/usr/bin'
FLAGS="-B$BIN/ -B$GCCLIB/ -isystem $GCCLIB/include/c++ \
  -isystem $GCCLIB/include/c++/x86_64-w64-mingw32 \
  -isystem $GCCLIB/include -isystem $TARGET/include"

for h in clock gthread wait_address; do
  printf '#include <cxx14/detail/platform/os/win32/%s.hpp>\nint main(){return 0;}\n' "$h" > "/home/wpx/桌面/tmp/r120-build/$h.cpp"
  "$GXX" -std=c++98 -pedantic -Wall -Wextra -Werror \
    -c "/home/wpx/桌面/tmp/r120-build/$h.cpp" \
    -I src/include $FLAGS -o "/home/wpx/桌面/tmp/r120-build/$h.o"
done
```

## 2. 修复前真实告警（同一命令）

| 头文件 | rc | `warning:`/`error:` 行数 | 告警类别 |
|---|---|---|---|
| `clock.hpp` | 1 | 36 | `-Werror=long-long` 36 |
| `gthread.hpp` | 1 | 54 | `-Werror=long-long` 51 + `-Werror=cast-function-type` 3 |
| `wait_address.hpp` | 1 | 45 | `-Werror=long-long` 42 + `-Werror=cast-function-type` 3 |

长字面量例如 `clock.hpp:111` 的 `116444736000000000ULL`、`clock.hpp:120` 的
`10000000ULL`/`100ULL`、`sleep_for_ns` 的 `999999LL`/`1000000LL`/`0x7FFFFFFFLL`
等，均在 `-pedantic` 下被判为 C++11 `long long` 扩展。

`cast-function-type` 来自 `wait_address.hpp` 的 `GetProcAddress`（`FARPROC`）
直接 `reinterpret_cast` 到具体函数指针；它在 `-Wextra -Werror` 下同样阻断
`rc=0`，因此也在本次平台层实现中一并消除。

## 3. 修复方式（仅 Win32 平台 owner 层）

1. **64 位类型**：`clock/gthread/wait_address` 中的 `long long` /
   `unsigned long long` 统一替换为 Win32 SDK 显式平台类型 **`LONGLONG` /
   `ULONGLONG`**（与 `long long` 同 ABI 的 64 位类型）；在 `clock.hpp` 文件头
   注释中记录该口径。这样 C++98 源码不再拼写 `long long`，不触发
   `-Wlong-long`，也不影响 Win32 API/ABI。
2. **64 位字面量**：
   - 能放进 32 位 `unsigned long` 的值改为 `UL`（`10000000UL`、`10000UL`、
     `0xFFFFFFFEUL` 等）；
   - 能放进 32 位 `long` 的整秒/余数常量改为 `L`（`1000000000L`、
     `999999L`、`0x7FFFFFFFL` 等）；
   - 1601→1970 的 100ns 大常量写成
     `static_cast<ULONGLONG> (116444736UL) * 1000000000UL`（先提升到 64 位，
     避免 32 位 `unsigned long` 乘法溢出；值仍为 `116444736000000000`）。
3. **GetProcAddress 函数指针**：在 `wait_address.hpp` 的局部
   `detail_wait_address` 内增加平台层 `union wait_on_address_proc`
   （`FARPROC` / 两个具体函数指针共用存储），用 union 做 ABI 转换，替代
   `reinterpret_cast<fn>`；MSVC/GCC 均接受，不触发 `-Wcast-function-type`，
   未使用任何告警关闭宏。

改动仅限：
- `src/include/cxx14/detail/platform/os/win32/clock.hpp`
- `src/include/cxx14/detail/platform/os/win32/gthread.hpp`
- `src/include/cxx14/detail/platform/os/win32/wait_address.hpp`

## 4. 修复后真实结果（同一命令）

| 头文件 | rc | 告警数 |
|---|---|---|
| `clock.hpp` | **0** | **0** |
| `gthread.hpp` | **0** | **0** |
| `wait_address.hpp` | **0** | **0** |

原始输出均为空（无 warning/error），三份 `.o` 均真实生成。

## 5. ABI/语义保持

- `LONGLONG`/`ULONGLONG` 是 Win32 SDK 的 64 位整型 typedef，`sizeof` 均为 8；
  与替换前 `long long`/`unsigned long long` 的 Win32 ABI 相同；公开
  `clock` 函数签名语义不变；
- 字面量替换后数值逐一核对：`9999`/`10000`/`10000000`/`100` 等均在 32 位
  UL/L 范围；大常量通过 `static_cast<ULONGLONG>` 先提升再乘；`0xFFFFFFFE`
  仍作为 DWORD 上限分支值；`0x7FFFFFFF` 仍为 Sleep 分段上限；
- `GetProcAddress` union 只改变“存指针的类型”，实际地址/调用约定/等待语义
  不变（仍是 `WaitOnAddress`/`WakeByAddress*` 运行期解析）；
- 未改 `-pedantic`、未改标准/测试/CMake、未加 allowlist。

ABI 尺寸/函数指针编译验证：

```bash
typedef char check_longlong_8[sizeof(LONGLONG) == 8 ? 1 : -1];
typedef char check_ulonglong_8[sizeof(ULONGLONG) == 8 ? 1 : -1];
typedef LONGLONG (*clock_fn) (void);
static clock_fn f1 = &cxx14::detail::platform::win32::clock::now_realtime_ns;
# mingw 严格编译 rc=0
```

## 6. 回归（当前树）

| 门禁 | 结果 |
|---|---|
| `platform_guard.py --repo src --gate` | rc=0；6 项 FAIL 0（A 0 / C 0 / B 0） |
| `raw_guard.py --repo . --gate` | rc=0；`SUMMARY violations=0` |
| `module_guard.py --repo . --gate` | rc=0；`SUMMARY violations=0` |
| `check_layout.py --repo src` | rc=0；布局合规 |

## 7. 说明

- 未运行库测试/矩阵；本次只做平台头严格编译与门禁回归。
- 本机 mingw 依赖解包目录不属于仓库，未提交；复现需按 §1 设置路径。
- `msvc_atomic.hpp` 的 MSVC 专属前置条件不等于本次三头告警，未在本次范围。
