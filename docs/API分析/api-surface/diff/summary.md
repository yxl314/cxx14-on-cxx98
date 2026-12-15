# API 公开面差量摘要（reference vs target）

> 由 `tools/api_surface_diff.py` 生成；勿手工编辑。

- reference：`docs/API分析/api-surface/reference.csv`
- target：`docs/API分析/api-surface/target.csv`
- 输入行数：reference 3973 / target 4376；已分类 8349（matched 每对计 1，mismatch 每对计 2）
- diff 类型：matched（一致）/ reference_only（参考面独有）/target_only（目标面独有，待审计）/ signature_mismatch（同组不同签名等）/kind_mismatch（同限定名不同 kind）/ module_mismatch（模块归属不同）

## 按差异类型

| diff_type | 行数 | 其中宏 |
|---|---:|---:|
| matched | 1705 | 10 |
| reference_only | 1330 | 80 |
| target_only | 1733 | 139 |
| signature_mismatch | 876 | 0 |
| kind_mismatch | 55 | 0 |
| module_mismatch | 7 | 0 |

## 按模块

| module | reference | target | matched | reference_only | target_only | signature_mismatch | kind_mismatch | module_mismatch |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| algorithm | 153 | 106 | 21 | 47 | 0 | 85 | 0 | 0 |
| atomic | 356 | 277 | 105 | 201 | 122 | 50 | 0 | 0 |
| bitset | 58 | 58 | 40 | 0 | 0 | 18 | 0 | 0 |
| chrono | 162 | 159 | 82 | 38 | 34 | 36 | 6 | 0 |
| concurrency | 353 | 431 | 175 | 110 | 188 | 56 | 12 | 0 |
| container | 1303 | 1715 | 829 | 91 | 503 | 374 | 9 | 0 |
| cstddef | 7 | 3 | 1 | 4 | 0 | 0 | 2 | 0 |
| cstdint | 113 | 28 | 28 | 85 | 0 | 0 | 0 | 0 |
| detail | 0 | 68 | 0 | 0 | 68 | 0 | 0 | 0 |
| error | 241 | 81 | 56 | 167 | 7 | 12 | 6 | 0 |
| functional | 279 | 235 | 27 | 223 | 183 | 23 | 2 | 4 |
| iterator | 210 | 247 | 173 | 15 | 52 | 22 | 0 | 0 |
| memory | 115 | 21 | 0 | 107 | 13 | 0 | 8 | 0 |
| move | 0 | 136 | 0 | 0 | 136 | 0 | 0 | 0 |
| smart_ptr | 236 | 239 | 131 | 53 | 52 | 51 | 1 | 0 |
| tuple | 134 | 162 | 6 | 97 | 125 | 29 | 2 | 0 |
| type_traits | 197 | 202 | 22 | 70 | 76 | 102 | 2 | 1 |
| typeindex | 14 | 14 | 5 | 0 | 0 | 9 | 0 | 0 |
| utility | 42 | 26 | 4 | 22 | 8 | 9 | 5 | 2 |
| variadic | 0 | 161 | 0 | 0 | 159 | 0 | 0 | 0 |
| version | 0 | 7 | 0 | 0 | 7 | 0 | 0 | 0 |

## 按 kind

| kind | reference | target | matched | reference_only | target_only | signature_mismatch | kind_mismatch | module_mismatch |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| class | 42 | 22 | 18 | 20 | 2 | 2 | 2 | 0 |
| class_partial_specialization | 85 | 175 | 25 | 30 | 119 | 29 | 1 | 0 |
| class_template | 199 | 203 | 42 | 54 | 50 | 102 | 0 | 1 |
| constructor | 390 | 312 | 109 | 153 | 79 | 120 | 8 | 0 |
| conversion_function | 16 | 25 | 2 | 10 | 19 | 4 | 0 | 0 |
| destructor | 66 | 49 | 21 | 39 | 22 | 6 | 0 | 0 |
| enum | 7 | 0 | 0 | 1 | 0 | 0 | 6 | 0 |
| enumerator | 98 | 0 | 0 | 98 | 0 | 0 | 0 | 0 |
| field | 2 | 0 | 0 | 2 | 0 | 0 | 0 | 0 |
| function | 75 | 57 | 36 | 26 | 15 | 6 | 7 | 0 |
| function_template | 1003 | 1520 | 391 | 305 | 822 | 297 | 10 | 0 |
| macro | 90 | 149 | 10 | 80 | 139 | 0 | 0 | 0 |
| member_function | 1155 | 1080 | 590 | 255 | 183 | 302 | 8 | 0 |
| namespace | 5 | 18 | 3 | 2 | 15 | 0 | 0 | 0 |
| struct | 78 | 66 | 28 | 41 | 27 | 7 | 2 | 0 |
| type_alias | 532 | 540 | 360 | 155 | 173 | 0 | 11 | 6 |
| union | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 0 |
| using_declaration | 58 | 128 | 54 | 4 | 54 | 0 | 0 | 0 |
| variable | 71 | 32 | 16 | 54 | 14 | 1 | 0 | 0 |

## 宏差异

- reference 宏行：90；target 宏行：149

| diff_type | 涉及宏的行数 |
|---|---:|
| matched | 10 |
| reference_only | 80 |
| target_only | 139 |
| signature_mismatch | 0 |
| kind_mismatch | 0 |
| module_mismatch | 0 |

## 口径与复现

- 规范化：`std::`/`cxx14::` 前缀、空白与模板尖括号、`type-parameter-N-M` 占位符归一；`noexcept`/`noexcept(...)`/`throw()` 等价；`qualifiers` 去重排序并忽略 `inline`/`noexcept`。
- 类/结构/联合/类模板/偏特化额外比较声明头（类名+模板实参）；重载按完整比较元组的多重集配对，剩余项按稳定排序顺序配对。
- 复现：`python3 tools/api_surface_diff.py --repo .`；校验已提交产物：`python3 tools/api_surface_diff.py --repo . --check`。
- 明细：`differences.csv`（不含 matched；每行含 diff_type、模块、kind、限定名、参考/目标声明与 source_file:line）；机器可读摘要加 `--json`。
