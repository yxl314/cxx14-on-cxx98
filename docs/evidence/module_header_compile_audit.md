# 全模块公开头独立编译审计（task-107）

> **当前证据记录，非测试/矩阵通过依据**
>
> 基线：`main = b85fbcb`（工作树 `platform/p105`）。本审计只做静态编译
> （`-fsyntax-only`），未链接、未运行、未跑库测试/矩阵；不能据此声称运行时或
> 测试通过。

## 1. 审计范围

19 个头 = **18 个公开头**（17 个模块聚合头 + `version.hpp`）+ **`cxx14.hpp` 伞头**，
每个头独立生成 TU，不先包含伞头：

```text
cxx14/{algorithm/algorithm, atomic/atomic, bitset/bitset, chrono/chrono,
       concurrency/concurrency, container/container, error/error,
       functional/functional, iterator/iterator, memory/memory, move/move,
       smart_ptr/smart_ptr, tuple/tuple, type_traits/type_traits,
       typeindex/typeindex, utility/utility, variadic/variadic, version}.hpp
cxx14/cxx14.hpp   （+1 伞头）
```

公开头数量说明：仓库当前是 **17 个模块聚合头**（`detail/` 与 `cxx14.hpp` 不计），
加上伞头拥有的公开细头 `version.hpp` 共 18 个公开头；再加 `cxx14.hpp` 为 19 个审计
TU。若按“17 模块聚合 + 伞头 = 18”口径，其子集全部包含在本审计中且均通过。

## 2. 工具与严格编译选项

| 项 | 值 |
|---|---|
| 编译器 | `g++ 15.2.0`、`clang++ 22.1.2`（Ubuntu 26.04） |
| 选项 | `-std=c++98 -Wall -Wextra -pedantic -Werror -fsyntax-only` |
| include | `-I src/include` |
| 32 位 | `-m32 -std=c++98 ... -fsyntax-only`（multilib 可用） |

## 3. 结果：190/190 编译通过，0 失败

| 模式 | 编译数 | 失败 |
|---|---:|---:|
| `standalone`（每头独立包含，19×2 编译器） | 38 | 0 |
| `double_include`（每头重复包含两次） | 38 | 0 |
| `umbrella_first`（先伞头、后模块头） | 36 | 0 |
| `umbrella_last`（先模块头、后伞头） | 36 | 0 |
| `all_forward`（18 公开头正序全包含） | 2 | 0 |
| `all_reverse`（18 公开头逆序全包含） | 2 | 0 |
| `standalone_32`（32 位语法检查，19×2） | 38 | 0 |
| **合计** | **190** | **0** |

按编译器：g++ 95/95、clang++ 95/95；按架构：64 位 152/152、32 位 38/38。

32 位环境能力探测：g++/clang++ 的 `-m32 -fsyntax-only` 探针均 rc=0，且 19 个头的
32 位语法检查全部通过——本机 32 位 **语法检查已验证**（仅语法，未链接/运行）。

## 4. 头顺序 / 重复包含 / 宏配对 / standalone 依赖

- **standalone**：每个头单独 TU 均通过，说明模块聚合头不依赖调用方先包含伞头；
- **重复包含**：同一头包含两次全部通过，未发现 include guard / 重复定义问题；
- **头顺序**：伞头先于模块头、模块头先于伞头、18 个公开头正序/逆序全部通过；
- **宏配对**：`smart_ptr`/`functional`/`concurrency` 等使用 ext_shim 配对宏/内部
  词法宏的头，在 standalone、重复包含与正逆序组合下均严格告警零失败；
- **严格告警**：`-Wall -Wextra -pedantic -Werror` 下无诊断。

**未发现库代码缺陷，因此本任务未做任何库代码/测试修改。**

## 5. 未验证项（明确）

- 只做**语法检查**：未链接、未生成可执行文件、未运行；不能证明 ABI/运行期正确；
- 仅 Ubuntu 26.04 的 g++ 15.2.0 / clang++ 22.1.2；GCC 4.4/5.4、MSVC、macOS 等
  未在本机验证；
- 32 位只验证语法，未做 32 位链接/运行/矩阵；
- 未跑库测试、CTest、跨系统矩阵（按任务要求）；
- 未审计所有公开细头（仅 17 模块聚合 + version + 伞头，共 19 个 TU）。

## 6. 复现

```bash
cd /tmp/platform-team/p105
python3 docs/evidence/module_header_compile_audit.py \
    --repo . \
    --json docs/evidence/module_header_compile_audit.json \
    --log docs/evidence/module_header_compile_audit.log
# 期望 rc=0；输出 "190/190 ... all compiles passed"
```

证据文件：

- [`docs/evidence/module_header_compile_audit.py`](module_header_compile_audit.py)：
  可复现审计脚本（只读仓库）；
- [`docs/evidence/module_header_compile_audit.log`](module_header_compile_audit.log)：
  人类可读完整结果；
- [`docs/evidence/module_header_compile_audit.json`](module_header_compile_audit.json)：
  逐 TU 的 compiler/arch/header/mode/rc/command/诊断明细。
