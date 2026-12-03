# 64 位公开 API 语义冒烟（task-118）

> **当前证据记录，非完整测试/矩阵通过依据**
>
> 基线：`main = 0910543`（工作树 `platform/r114`）。本记录只运行独立小 TU 的
> 公开 API 子集；未跑库测试/CTest/矩阵，不能据此声称 64 位库全量功能通过。

## 1. 范围

复用 task-115 的 5 个独立小 TU（`docs/evidence/fixtures/32bit_api_smoke/`，
同一批源码不重复维护，不进入库/测试/CMake）：

| TU | 覆盖公开 API |
|---|---|
| `atomic_smoke.cpp` | `atomic<int>` load/store/fetch_add/CAS 成功与失败路；`atomic_flag` test_and_set/clear |
| `smart_ptr_smoke.cpp` | `shared_ptr`、`make_shared`、`weak_ptr` lock/expired/reset、use_count、析构计数 |
| `containers_smoke.cpp` | `vector`/`deque`/`map`/`unordered_map` 基本增删查、erase、find |
| `concurrency_smoke.cpp` | `thread` + `mutex` + `condition_variable`：1000 次原子自增、谓词等待、join |
| `chrono_smoke.cpp` | `milliseconds`/`duration_cast`/`steady_clock` 时间差 |

与 32 位证据（task-115）同源码、同口径，仅目标位数不同：本记录不传 `-m32`，
使用宿主默认 64 位目标。

## 2. 环境与工具

| 项 | 值 |
|---|---|
| 宿主 | Linux x86_64（`uname -a`：`tipray 7.0.0-31-generic ... x86_64 GNU/Linux`），`getconf LONG_BIT=64` |
| 编译器 | `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2 (1ubuntu1)` |
| 编译 | `-std=c++98 -pthread -I src/include` |
| 链接 | `-latomic`（与 32 位证据同口径；真实链接成功） |
| ELF 判定 | `file -b` 必须报告 `ELF 64-bit` |

环境探针：两编译器均生成并运行返回 7 的 **ELF 64-bit LSB pie executable,
x86-64** 程序，`run_rc=7`，解释器 `/lib64/ld-linux-x86-64.so.2`。

## 3. 真实结果

| 项 | 结果 |
|---|---|
| TU 构建数（5 TU × 2 编译器） | **10/10 编译+链接成功** |
| ELF 类型 | **10/10 `ELF 64-bit LSB pie executable, x86-64`** |
| 实际运行 | **10/10 `run_rc=0`** |
| 失败构建/运行 | **0** |
| g++ | 5/5 |
| clang++ | 5/5 |
| 宿主位数探针 | 2/2 ELF64 + `run_rc=7`；`LONG_BIT=64` |

```text
totals={"bitness_probe_ok": true, "builds": 10, "by_compiler":
{"clang++": {"builds": 5, "failed": 0}, "g++": {"builds": 5, "failed": 0}},
"elf64_ok": 10, "failed": 0, "host_64bit": true, "host_long_bit": "64",
"link_ok": 10, "run_ok": 10}
all 64-bit API semantics smoke passed (5 TUs x 2 compilers)
```

逐 TU 明细：5 个 TU × g++/clang++ 全部 `link_rc=0`、`run_rc=0`、
`ELF 64-bit`，无一条失败诊断。

未发现 64 位 ABI/运行期错误，因此**未修改任何库代码/测试**。

## 4. 与 32 位证据的对照

| 项 | 32 位（task-115） | 64 位（本记录） |
|---|---|---|
| 源码 TU | 同一批 5 个 | 复用同一批 5 个 |
| 目标 | `-m32` | 宿主默认 64 位（不传 `-m32`） |
| 结果 | 10/10 构建、10/10 运行、ELF 32-bit i386 | **10/10 构建、10/10 ELF64、10/10 运行** |
| 失败 | 0 | 0 |

两次证据共同表明：同一组公开 API 语义在 32 位与 64 位目标上均可编译、链接、
运行通过（仅限本机 x86_64 宿主与上述 5 组 API 子集）。

## 5. 未验证项（明确）

- 只覆盖上述 5 组公开 API 子集，不是完整 API/语义测试；
- 未跑库测试/CTest/跨系统矩阵，不能声称完整测试通过；
- 仅本机 Linux x86_64 的 g++ 15.2 / clang++ 22.1；其他编译器/平台/非 x86_64
  架构未验证；
- 未验证 64 位共享库/静态库、外部依赖、异常/ABI 边界等场景；
- 无 allowlist/baseline/skip；未改库或测试。

## 6. 复现

```bash
# 注意：本机 /tmp 为 tmpfs，--workdir 请指向非 tmpfs 目录。
python3 docs/evidence/64bit_api_semantics_smoke.py --repo . \
    --workdir "$HOME/tmp/cxx14-64bit-api" \
    --json docs/evidence/64bit_api_semantics_smoke.json \
    --log docs/evidence/64bit_api_semantics_smoke.log
# 期望 rc=0；"all 64-bit API semantics smoke passed (5 TUs x 2 compilers)"
```

证据：

- [`docs/evidence/64bit_api_semantics_smoke.py`](64bit_api_semantics_smoke.py)：可复现脚本（workdir 可配，不在 /tmp 强制写）；
- [`docs/evidence/64bit_api_semantics_smoke.log`](64bit_api_semantics_smoke.log)：完整机器输出；
- [`docs/evidence/64bit_api_semantics_smoke.json`](64bit_api_semantics_smoke.json)：逐 TU 的
  compiler/link_rc/ELF 类型/run_rc/命令/输出明细；
- [`docs/evidence/fixtures/32bit_api_smoke/`](fixtures/32bit_api_smoke/)：复用的 5 个源码 TU。
