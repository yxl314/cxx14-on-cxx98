# 32 位公开头链接与运行冒烟（task-112）

> **当前证据记录，非完整测试/矩阵通过依据**
>
> 基线：`main = 07097f6`（工作树 `platform/p105`）。本记录只做 32 位最小 `main`
> 的**编译+链接+启动运行**冒烟；未调用库 API、未跑库测试/CTest/矩阵；不能据此
> 声称 32 位库功能或完整矩阵通过。

## 1. 范围

19 个 TU = **18 个公开头**（17 个模块聚合头 + `version.hpp`）+ **`cxx14.hpp` 伞头**；
每个 TU 只包含对应头并带 `int main() { return 0; }`，不使用伞头预包含：

```text
cxx14/{algorithm/algorithm, atomic/atomic, bitset/bitset, chrono/chrono,
       concurrency/concurrency, container/container, error/error,
       functional/functional, iterator/iterator, memory/memory, move/move,
       smart_ptr/smart_ptr, tuple/tuple, type_traits/type_traits,
       typeindex/typeindex, utility/utility, variadic/variadic, version}.hpp
cxx14/cxx14.hpp   （+1 伞头）
```

说明：仓库当前 17 个模块聚合头 + 伞头拥有的公开细头 `version.hpp` = 18 个公开头；
再加 `cxx14.hpp` 为 19 个审计 TU。

## 2. 环境与工具

| 项 | 值 |
|---|---|
| 宿主 | Ubuntu 26.04.1 LTS，x86_64（`getconf LONG_BIT=64`），内核 7.0.0-31 |
| 编译器 | `g++ 15.2.0`、`clang++ 22.1.2` |
| 32 位工具链 | multilib + i386 glibc + `/lib32/libatomic.so.1` 可用 |
| 编译选项 | `-m32 -std=c++98 -Wall -Wextra -pedantic -Werror` |
| 链接选项 | `-pthread -latomic` |

32 位能力/执行探针：g++/clang++ 均成功生成并运行返回 7 的最小程序；`file` 显示
`ELF 32-bit LSB pie executable, Intel i386, dynamically linked,
interpreter /lib/ld-linux.so.2`，实际 `run_rc=7`。**multilib 与 32 位加载器均可用，
不是未验证。**

## 3. 真实结果

| 项 | 结果 |
|---|---|
| 32 位编译+链接 | **38/38 成功** |
| 32 位实际运行 | **38/38 成功，全部 `run_rc=0`** |
| 失败 TU | **0** |
| g++ | 19/19 链接+运行通过 |
| clang++ | 19/19 链接+运行通过 |

逐 TU 的 compiler/header/link_rc/run_rc/file type/命令/输出见
`32bit_link_run_smoke.json`；汇总见 `32bit_link_run_smoke.log`。

## 4. 检查覆盖

- 每个头独立 TU，不依赖伞头预包含；
- `-m32` 下真实编译、链接、执行（不是 `-fsyntax-only`）；
- 生成物经 `file` 确认是 **ELF 32-bit i386**，并由本机内核真实启动运行；
- 未发现链接错误或启动/退出异常，因此**未修改任何库代码/测试**。

## 5. 未验证项（明确）

- 最小 `main` 只包含头并 `return 0`，**没有调用任何库 API**；本冒烟证明 32 位
  TU 可链接、可启动退出，不证明 32 位 API/ABI/运行期语义正确；
- 未跑库测试/CTest/跨系统矩阵；
- 仅本机 Ubuntu 26.04 的 g++ 15.2 / clang++ 22.1；其他编译器/平台未验证；
- 未验证 32 位共享库/静态库、Qt/外部依赖等场景；
- 未使用 allowlist/baseline/skip。

## 6. 复现

```bash
cd /tmp/platform-team/p105
python3 docs/evidence/32bit_link_run_smoke.py --repo . \
    --json docs/evidence/32bit_link_run_smoke.json \
    --log docs/evidence/32bit_link_run_smoke.log
# 期望 rc=0；输出 "all 32-bit link+run passed (19 TUs x 2 compilers)"
```

证据：

- [`docs/evidence/32bit_link_run_smoke.py`](32bit_link_run_smoke.py)：可复现脚本（只读仓库）；
- [`docs/evidence/32bit_link_run_smoke.log`](32bit_link_run_smoke.log)：完整结果；
- [`docs/evidence/32bit_link_run_smoke.json`](32bit_link_run_smoke.json)：逐 TU 的
  compiler/header/link_rc/run_rc/ELF 类型/命令/输出明细。
