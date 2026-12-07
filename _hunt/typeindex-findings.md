# typeindex（M-typeindex）狩猎报告 — task-42

- 工作树 / 分支：`_wt/rev-consumer-typeindex`，`hunt/typeindex`（基于 main `d86bb70`）
- 范围：`include/cxx14/typeindex/typeindex.hpp`（119 行，1 个公开头，无 detail）、
  `docs/test-contract/typeindex.md`、`tests/unit/typeindex/`（3 个 gtest TU + oracle 资产）、
  `tests/negative/typeindex/`（4 条）
- 方法：oracle 双标准差分（libstdc++ + libc++）、ASan/UBSan/LSan、-m32、O3 -Werror、
  全编译器矩阵（含 -fno-rtti / MSVC /GR-）、跨 TU 与**混合标准 ODR** 矩阵、跨 DSO、
  头文件/包含顺序/负向编译探针。

## 0. 结论

**P0 = 0，P1 = 0，P2 = 0，P3 = 3（契约文档精度 / 测试覆盖缺口，不阻断发布）**。

未发现 `type_index` 的相等/序/hash/name/容器键语义缺陷；`BUG-TYPEINDEX-002`
（混合标准 ODR / 两套 hash）修复经 **49 组混合标准+优化档交叉链接**、跨 TU、跨
DSO 实测一致；B1（内部链接类型跨 TU 身份）与 B2（hash_code 数值不承诺）两条
B 类边界均与宿主行为/文档口径一致。`include/**` 无需改动。P3 建议修契约文案并
补 2 个仓库内测试入口（-fno-rtti 跨 TU、混合标准链接）。

## 1. 验证矩阵

### 1.1 本地（g++ 15.2.0 / clang 22.1.2）

| 项 | 结果 |
|---|---|
| 模块测试 ASan+LSan+UBSan（`ctest -R typeindex`，含 selfsuff + phase2 集成） | **5/5 PASS** |
| 模块测试 `-m32` | **5/5 PASS** |
| 负向用例（`run_negative_tests.py --module typeindex`） | **4/4 PASS**（before/`operator<<`/raw_name/默认构造均按预期拒绝） |
| 核心狩猎 `hunt_typeindex`（30 类型 / 10300 断言：相等、序公理、hash 不变量、name、容器键、动态/异常类型、布局） | **0 失败**（plain/ASan/-m32/-O3 -Werror 全部 0） |
| 跨 TU `hunt_cross_tu`（主 TU C++98 与 C++14 两版；外部链接类型相等/name/序/hash/容器键 + 内部链接动态对拍） | **34/34 检查 0 失败** |
| **混合标准 ODR 矩阵**：导出 TU 覆盖 `c++98 -O0/-O3`、`c++11 -O2`、`c++14 -O2/-O3`、`c++17 -O3`、`c++20 -O3`，两两交叉链接（主 TU 在 C++98/C++20 间交替） | **49/49 组 0 失败**（同类型跨标准 hash/相等/序/容器键一致） |
| 跨 DSO：`-fPIC -shared` 默认可见性 + `-fvisibility=hidden`（导出函数显式 default） | 两种均 **10/10 检查 0 失败** |
| C++14 双标准差分 `diff_typeindex`（10 类型；相等/序/rank/排序订单/name/容器/hash 关系/`sizeof`） | **0 字段差异**；hash_code 数值 10/10 与 std 不同（B2 已文档化，不计失败） |
| `-fno-rtti`：GCC/Clang 静态与动态 `typeid` | 全部按预期编译失败（`cannot use 'typeid' with '-fno-rtti'`） |
| `-fno-rtti`：GCC 主 TU（-fno-rtti）+ RTTI TU 链接 | **8/8 检查 0 失败**（构造/相等/hash/容器键跨 TU） |
| 头文件矩阵：C++98/11/14/17/20 × g++/clang × 4 种包含顺序/双包含/`-fno-rtti` 头编译，`-Wall -Wextra -pedantic -Werror` | 全 PASS |
| 边界探针：`typeid(void)`（cxx14 与 std 均可用，name="v"）；不完整类型 `typeid` | 行为一致 / 预期编译失败 |

### 1.2 远端 / 跨平台

| 平台 | 结果 |
|---|---|
| centos6 g++ 4.4.7 / clang 3.4.2（64 & 32 位） | 核心 10300、跨 TU 34、-fno-rtti 8、32 位跨 TU 34：**全部 0 失败** |
| ubuntu16 g++ 5.4.0 / clang 3.8.0（64 & 32 位，含混合标准 C++98+C++14 链接） | 同上 + CROSSMIX 34：**全部 0 失败** |
| macOS Apple clang 17.0.0：C++98 核心 / 混合标准跨 TU / C++14 libc++ 差分 / dylib 跨 DSO | 10300 / 33 / 0 / 10：**全部 0 失败** |
| MSVC 19.51.36260：x64 与 Win32 两 TU 跨 TU（相等/hash/name/序/容器/宿主 std 对照） | **21/21 检查 0 失败**；`sizeof(type_index)`=8/4（=指针） |
| MSVC `/GR-`：主 TU + RTTI TU 链接；静态 `typeid` | 行为检查 **0 失败**；静态 `typeid(int)` 可编译且 `name()="int"` |

## 2. 边界与已知修复复核

- **B1 内部链接类型跨 TU 身份**：动态对拍宿主 `type_info::operator==`。
  Linux GCC（宿主对两个 TU 的匿名命名空间类型判等）与 macOS clang（判不等）
  两平台结论不同，cxx14 `type_index` 行为均与宿主逐位一致 → B 类边界描述成立。
- **B2 hash_code 数值**：cxx14 为 name() FNV-1a；与宿主 std 数值不同（本机 10/10
  类型、MSVC 亦不同），但"相等类型同 hash / 同进程稳定 / `hash<type_index>() ==
  hash_code()`"全部成立；容器键不受影响 → 文档口径成立。
- **BUG-TYPEINDEX-002（混合标准 ODR）**：本狩猎首次在**同一程序内**构造混合标准
  TU（49 组两两组合）验证：同类型跨标准/跨优化档 hash 相等、type_index 相等/序/
  容器键一致；`hash_code()` 单一 name-hash 定义在 -O0/-O2/-O3 下无分叉。
- **C/D 负向面**：`before` 成员、`operator<<`、`raw_name`、默认构造均按契约拒绝。

## 3. P3 明细（建议本轮修，不改 `include/**`）

**P3-1 B3 的 `-fno-rtti` 断言是宿主相关的，MSVC /GR- 下不成立**
`docs/test-contract/typeindex.md:59` 写"`-fno-rtti` TU 内使用会在编译层明确报错
（宿主语言限制，不是静默坏语义）"。实测：GCC/Clang 下任何 `typeid`（静态/动态）
都报 `cannot use 'typeid' with '-fno-rtti'`；但 **MSVC `/GR-` 下静态 `typeid(int)`
可编译且工作**（MSVC 19.51：`typeid(int).name()=="int"`，可正常构造 `type_index`
并比较/hash）。建议改为"GCC/Clang 报错、MSVC /GR- 允许静态 typeid；动态类型
typeid 仍不可用"的宿主分档表述。

**P3-2 "-fno-rtti 覆盖"被高估：std_deps_guard S9 只做头包含探测**
同一条 B3 标注"由 `std_deps_guard` S9 的 `-fno-rtti` 口径覆盖"；实际
`tools/probe_std_deps.py:562` 的 S9 仅用 `-fsyntax-only` 编译
`#include <cxx14/cxx14.hpp>` 的空 `main`，**不构造/比较/hash `type_index`，也不覆盖
"RTTI TU 产生值、-fno-rtti TU 消费"的跨 TU 场景**。建议补 1 个真实 `-fno-rtti`
跨 TU 测试（本报告 harness 可直接复用：GCC 主 TU -fno-rtti + RTTI TU）。

**P3-3 §6 的"黑盒无法构造混合标准 TU"过强，且仓库缺该回归入口**
`docs/test-contract/typeindex.md:147` 称"黑盒无法在同一程序中构造混合标准 TU →
由设计保证 + `fix_typeindex.md` 历史证据"，因此 TYPEINDEX-002 这类 ODR 回归在
仓库内不可复现/不可门禁。实际可用两 TU 不同 `-std` 链接构造（本报告 49 组矩阵、
跨 TU/跨 DSO 全部 PASS）；建议把至少 `C++98 + C++14` 双标准链接测试固化进
`tests/unit/typeindex/`（或 CI 脚本），并把文档"无法"改为"当前框架未建，本仓库
可用两 TU 不同 -std 构造（见 task-42 狩猎矩阵）"。

## 4. 复现与产物

- harness：`_hunt/typeindex-bughunt/`
  - `hunt_typeindex.cpp`（核心 30 类型 / 10300 断言）、`tu_shared_types.hpp`、
    `tu_export.cpp`（`-DTI_TU=` 前缀，可多标准多次编译）、`hunt_cross_tu.cpp`
  - `run_mixed_matrix.sh`（49 组混合标准+优化档交叉链接矩阵）
  - `diff_typeindex.cpp` + `diff_body.inc`（C++14 双标准差分）
  - `dso_main.cpp` + `run_dso.sh`（默认/隐藏可见性 DSO）
  - `fno_rtti_main.cpp`、`rtti_tu.cpp`、`probes/probe_{static,dyn}.cpp`
  - `win_tu.cpp`/`win_main.cpp`/`win_nortti.cpp`/`win_nortti_static.cpp`（MSVC）
  - `run_remote_typeindex.sh`（centos6/ubuntu16）
  - `logs/`（本地 san、混合矩阵、远端 centos6/ubuntu16/macOS/MSVC 日志）
- 命令示例：
  - `g++ -std=c++98 -O2 -I include -I _hunt/typeindex-bughunt hunt_typeindex.cpp`
  - `bash run_mixed_matrix.sh` → `MIXED_MATRIX cases=49 fail=0`
  - `g++ -std=c++14 -O2 -I include -I _hunt/typeindex-bughunt diff_typeindex.cpp`
  - `bash run_dso.sh`（默认/隐藏可见性）
  - `gcc -std=c++98 -fno-rtti main.cpp rtti_tu.o`（GCC 侧）；MSVC：`cl /GR- ...`

## 5. 判定

**不自行放行（按任务要求）**：代码面无 P0/P1/P2 —— `type_index` 语义、hash、
跨 TU/跨标准/跨 DSO 一致性、32 位、MSVC/GCC RTTI 名称差异均未发现缺陷；
B1/B2 边界与 TYPEINDEX-002 修复经实测复核成立。剩余 3 条 P3 均为契约文档精度与
测试覆盖缺口（建议修文案 + 补 -fno-rtti/混合标准两个入口），由 lead 复核决定放行。

> 本分支仅本地提交，未 push（由 lead 统一推送）。
