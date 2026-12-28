# std ↔ cxx14 对照测试（conformance）

1.1.12 起，`tests/conformance/` 用**同一份 case 源文件**分别编译 C++14 std oracle 与
C++98 + `include/cxx14` 目标，只做**运行时效果一致性**对拍（ACCEPT/REJECT 与运行输出必须一致，诊断类别仅记录供分析，不做编译期属性对拍）。

## 目录

```text
tests/conformance/
  conformance_shim.hpp          # 只在此处按 CONFORMANCE_STD 选择 std / cxx14 命名空间
  runner/run_conformance.py     # 编译、运行、对拍、生成 Markdown 报告
  cases/<module>/<case>.cpp     # 同一表达式/API 调用的 case（不得写 #if 两套实现）
  CMakeLists.txt                # 由 tests/CMakeLists.txt 在 CXX14_STD14_ENABLED 时注册
```

`conformance_shim.hpp` 是唯一允许按 `CONFORMANCE_STD` 分支的文件：

- `CONFORMANCE_STD=1`：包含 C++14 标准头，`namespace cf = std;`
- `CONFORMANCE_STD=0`：包含 `<cxx14/cxx14.hpp>`，`namespace cf = cxx14;`

case 文件只写 `cf::` 表达式，因此同一段源码不会出现两套实现。

## case 元数据

case 首行（可多行）写：

```cpp
// CONFORMANCE: mode=run; expect=accept
// CONFORMANCE: mode=compile; expect=reject
// CONFORMANCE: mode=run; expect=accept; target=cxx14; output=2
```

- `mode`：`run`（默认，运行并比较输出）或 `compile`；
- `expect`：`accept` / `reject`；
- `target=both`（默认）或 `cxx14`（std 无对应 API，如 `typelist`、版本宏）；
- `output=`：target-only case 的期望 stdout。

reject case 只比较两侧都拒绝；诊断类别（access/deleted、no_match、conversion、
ambiguous、other）写入报告供分析，不作为硬失败条件（GCC/Clang/MSVC 措辞不同）。

## 运行

```bash
python3 tests/conformance/runner/run_conformance.py \
  --repo . --compiler g++ \
  --work-dir /tmp/cxx14-conformance --report /tmp/conformance.md
```

CMake 构建中由 `cxx14_conformance` CTest 驱动：

```bash
cmake -S . -B build -G Ninja -DCXX14_ENABLE_CONFORMANCE=ON
cmake --build build -j3
ctest -R cxx14_conformance --output-on-failure
```

`CXX14_ENABLE_CONFORMANCE` 默认 ON；仅当构建系统探测到 C++14 语言能力
（`CXX14_STD14_ENABLED`）时注册。centos6 的 GCC 4.4.7/Clang 3.4.2 无 C++14
模式，按设计 SKIP 并在三机报告中记录，不伪造 PASS。

## 资格与边界

- C++14 std oracle：本机、win11（MSYS2 GCC/Clang、MSVC x64/x86）、macOS
  （AppleClang、Homebrew GCC）；
- centos6：无 C++14 oracle，不注册 conformance；
- MSVC 无 C++98 模式：两侧都以 `/std:c++14` 编译，但 cxx14 侧仍使用
  `CONFORMANCE_STD=0` 的 cxx14 头/命名空间；这验证 MSVC 上的库行为，不是
  “C++98 语言模式”验证；
- 1.1.11 登记的释放条目（R 类：透明算术/位运算 `<void>`、`thread::id`
  流输出/限定比较、`set_value_at_thread_exit` 族）属 1.1.13+ 实现面，
  不在本目录用“标准有/本库无”的 case 伪装成通过；见 `MIGRATION.md`。
