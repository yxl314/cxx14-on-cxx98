# type_traits 签名级接口探针记录（task-66）

- 探针文件：`tests/unit/type_traits/api_conformance_test.cpp`（1226 行；89 个 TEST，1 行 1 个 TEST）
- 契约覆盖：`docs/test-contract/type_traits.md` §1 全部 **89 条 A/B 行**（A 53 + B 36）各一个
  `// CONFORMANCE-ROW: type_traits:<行号>` 标记，标记块内均有 `CXX14_CONFORMANCE_*` 宏；
  其余 34 条 C/D 行由负向用例覆盖（43 → **44** 条，新增 C28 `void_t` 负向）。
- 门禁：`python3 tools/conformance_guard.py --repo . --module type_traits --gate`
  → **PASS**（契约行=123、探针标记=89、探针文件=1；0 缺口）。
- 边界对账：void / const / volatile / 引用 / 数组（含未知界 `int[]`）/ 函数 / 成员指针 /
  空类 / 不完整类型 / 枚举 / 32/64 位整型宽度（64 位载体用 `cxx14::detail::uint64_t`，
  不使用 `long long` 词法）；B 类近似档位相关的取值只断言**各档位一致**的形态。

## 接口级缺陷发现

**无新增公开接口缺失/签名错误**：89 条 A/B 行全部可编译实例化，`::type`/`::value`
与契约一致（在 g++15 / g++11 / clang22 / g++4.4.7 / clang3.4.2 / g++5.4 / clang3.8 /
MSVC 19.51 上逐一实编实跑，见 §验证矩阵）。

探针暴露并已按「B 类近似档」处理的形态（非新缺陷，契约已登记近似方向）：

- `is_constructible<T, A1, A2>`（类目标、2 实参，如 `C2(int,int)`）在无 `__is_constructible`
  内建的老编译器档（gcc4.4.7/clang3.4，表达式 SFINAE 近似）返回 `false`（保守假阴性）；
  探针不锁定该「档位相关取值」，B01 行只锁定 0/1 实参与标量多实参等全档一致形态。
  该近似方向已在契约 B01「C++98 表达式 SFINAE 按实参个数生成重载」边界列登记。
- `is_nothrow_constructible<T>` 的类目标形态在 GCC 11 档与 GCC 15 档取值不同（近似档差异），
  探针只锁定标量/平凡 POD 等全档一致形态。
- `underlying_type<T>::type` 在无 `__underlying_type` 内建的老编译器档（GCC 4.4.7）**不提供**
  （契约 B35 已声明「无内建时不提供 type，实例化 ::type 是诚实失败」）；探针只锁
  类模板可实例化（`CXX14_CONFORMANCE_TYPE(underlying_type<E>)`），不跨档读 `::type`。

## 先红后绿证据

| # | 注入 | 结果 |
|---|---|---|
| 1 | `include/cxx14/type_traits/type_traits.hpp:810` `add_lvalue_reference_impl::type`：`typedef T &type;` → `typedef T type;` | **红**：探针 TU 编译失败（A39 `add_lvalue_reference<int>::type` 应为 `int&` 变 `int`；`static_require<false>` 报错，日志 `_review/type_traits-probes-red.log`）；`git checkout` 还原后**绿**（语法检查 0 错误），`git status` 确认头文件无残留改动 |

## 验证矩阵（探针 TU 编译 + 运行）

| 编译器/平台 | 结果 |
|---|---|
| g++ 15.2（C++98，本机） | 编译 0 warning（`-Wall -Wextra -pedantic`）/ **89/89 PASS**（经 `_cov` 构建） |
| g++ 11.5 | 89/89 PASS |
| clang++ 22.1 | 89/89 PASS |
| g++ 5.4（ubuntu16） | 89/89 PASS |
| clang++ 3.8（ubuntu16） | 89/89 PASS |
| g++ 4.4.7（centos6） | 89/89 PASS |
| clang++ 3.4.2（centos6） | 89/89 PASS |
| MSVC 19.51（win11 x64；本机无 VS2015） | 89/89 PASS（`/EHsc /utf-8` 编译链接） |

## 覆盖率

- 命令：`cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF`；
  `cmake --build _cov -j4 --target <type_traits 12 目标>`；`ctest --test-dir _cov -L cxx14_module_type_traits`；`coverage_report.py --build-dir _cov --module type_traits --gate`。
- 结果：`type_traits` **line 4/4 = 100.0%**、**branch 0/0（不适用）**；`覆盖率门禁 PASS`。
- 探针新增 89 行 A/B 契约的模板实例化，但不新增运行期行（纯编译期模块）；gcov 分母仍为
  `integral_constant` 两成员函数 4 行，已被既有 core_test 覆盖。未覆盖行 = 0 →
  `_review/type_traits-coverage-gaps.md` 无缺口条目。
