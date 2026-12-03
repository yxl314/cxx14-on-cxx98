# 32 位公开 API 语义冒烟（task-115）

> **当前证据记录，非完整测试/矩阵通过依据**
>
> 基线：`main = 8d0d270`（工作树 `platform/p105`）。本记录只运行独立小 TU 的
> 公开 API 子集；未跑库测试/CTest/矩阵，不能据此声称 32 位库全量功能通过。

## 1. 范围

5 个独立小 TU（`docs/evidence/fixtures/32bit_api_smoke/`，不进入库/测试/CMake）：

| TU | 覆盖公开 API |
|---|---|
| `atomic_smoke.cpp` | `atomic<int>` load/store/fetch_add/CAS 成功与失败路；`atomic_flag` test_and_set/clear |
| `smart_ptr_smoke.cpp` | `shared_ptr`、`make_shared`、`weak_ptr` lock/expired/reset、use_count、析构计数 |
| `containers_smoke.cpp` | `vector`/`deque`/`map`/`unordered_map` 基本增删查、erase、find |
| `concurrency_smoke.cpp` | `thread` + `mutex` + `condition_variable`：1000 次原子自增、谓词等待、join |
| `chrono_smoke.cpp` | `milliseconds`/`duration_cast`/`steady_clock` 时间差 |

## 2. 环境与工具

| 项 | 值 |
|---|---|
| 宿主 | Ubuntu 26.04.1 LTS，x86_64（`getconf LONG_BIT=64`），内核 7.0.0-31 |
| 编译器 | `g++ 15.2.0`、`clang++ 22.1.2` |
| 32 位工具链 | multilib + i386 glibc + `/lib32/libatomic.so.1` 可用 |
| 编译/链接 | `-m32 -std=c++98 -pthread -latomic -I src/include` |

环境探针：两编译器均生成并运行返回 7 的 **ELF 32-bit i386** 程序，
`run_rc=7`，解释器 `/lib/ld-linux.so.2`；multilib/32 位加载器可用。

## 3. 真实结果

| 项 | 结果 |
|---|---|
| TU 构建数（5 TU × 2 编译器） | **10/10 编译+链接成功** |
| 实际运行 | **10/10 `run_rc=0`** |
| 失败构建 | **0** |
| g++ | 5/5 |
| clang++ | 5/5 |
| 生成物 | 全部 `ELF 32-bit LSB pie executable` |

```text
totals={"builds": 10, "by_compiler": {"clang++": {"builds": 5, "failed": 0},
        "g++": {"builds": 5, "failed": 0}}, "failed": 0,
        "link_ok": 10, "run_ok": 10}
all 32-bit API semantics smoke passed (5 TUs x 2 compilers)
```

未发现 32 位 ABI/运行期错误，因此**未修改任何库代码/测试**。

## 4. 未验证项（明确）

- 只覆盖上述 5 组公开 API 子集，不是完整 API/语义测试；
- 未跑库测试/CTest/跨系统矩阵，不能声称完整测试通过；
- 仅本机 Ubuntu 26.04 的 g++ 15.2 / clang++ 22.1；其他编译器/平台未验证；
- 未验证 32 位共享库/静态库、外部依赖、异常/ABI 边界等场景；
- 无 allowlist/baseline/skip；未改库或测试。

## 5. 复现

```bash
cd /tmp/platform-team/p105
python3 docs/evidence/32bit_api_semantics_smoke.py --repo . \
    --json docs/evidence/32bit_api_semantics_smoke.json \
    --log docs/evidence/32bit_api_semantics_smoke.log
# 期望 rc=0；"all 32-bit API semantics smoke passed (5 TUs x 2 compilers)"
```

证据：

- [`docs/evidence/32bit_api_semantics_smoke.py`](32bit_api_semantics_smoke.py)：可复现脚本；
- [`docs/evidence/32bit_api_semantics_smoke.log`](32bit_api_semantics_smoke.log)：完整机器输出；
- [`docs/evidence/32bit_api_semantics_smoke.json`](32bit_api_semantics_smoke.json)：逐 TU 的
  compiler/link_rc/run_rc/ELF 类型/命令/输出明细；
- [`docs/evidence/fixtures/32bit_api_smoke/`](fixtures/32bit_api_smoke/)：5 个源码 TU。
