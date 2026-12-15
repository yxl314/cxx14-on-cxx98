# 1.0.5 B 类处置闭合校验（task-7 独立复算）

> 任务：task-7「1.0.5 B 整合、测试与门禁」；分支 `feat/105-b-integration`（基线 `main@b68beabf`）。
> 用途：把 task-26/27/28 三份组内处置（`core.csv` 852 行、`runtime.csv` 503 行、`meta-extensions.csv` 225 行）与 1.0.3 **冻结**分类 CSV 做**行级闭合复算**，得出全库 1.0.5 口径：**1580 = upgrade-A 10 + keep-B 1570**。
> 产物：本文件 + `classification-1.0.5.md`（1.0.5 总口径）。本任务**未改动** 1.0.3 分类 CSV、也未改三份 b-actions CSV/md 的处置数据（除 `core.md` §8 一句口径笔误修正）。

## 0. 结论速览

| 检查 | 结果 |
|---|---|
| 1.0.3 B 行总数（core 852 + runtime 503 + meta 219 + bitset 6） | **1580** |
| b-actions 行数（core 852 + runtime 503 + meta-extensions 225，含 bitset 6） | **1580** |
| 行级映射（b-actions → 1.0.3 CSV） | **1580 / 1580**，四字段（module/diff_type/kind/qualname）全一致 |
| 重复映射 / 未映射 B 行 | **0 / 0** |
| 每行 disposition | 非空 1580/1580；归一化后未知 0 |
| 归一化处置统计 | **upgrade-A 10 / keep-B 1570** |
| 闭合等式 | 1580 = 10 + 1570 ✔；1.0.5 A/B/C/D = **1482 / 1570 / 297 / 652 = 4001** ✔ |
| 结论 | **PASS** |

## 1. 输入与指纹

### 1.1 1.0.3 冻结分类（只读；sha256[:16]）

| 文件 | 数据行 | `class=B` | sha256[:16] |
|---|---:|---:|---|
| `classification/core.csv` | 1725 | 852 | `e48b51cfe6852df5` |
| `classification/runtime.csv` | 1202 | 503 | `de507e789eba75f5` |
| `classification/meta-extensions.csv` | 1056 | 219 | `2d2bd3e799fc1f69` |
| `classification/bitset.csv` | 18 | 6 | `58b6bbfcb9cde206` |

> 四个指纹与 `classification-summary.md` §1.2 一致（1.0.3 冻结未变）。

### 1.2 三组 b-actions 处置（1.0.5 产物；sha256[:16]）

| 文件 | 数据行 | sha256[:16] | 产出 commit |
|---|---:|---|---|
| `b-actions/core.csv` | 852 | `787d00918a7088bc` | `490d41a5` |
| `b-actions/runtime.csv` | 503 | `816c44fce3d003d2` | `b610841e` |
| `b-actions/meta-extensions.csv` | 225 | `05b6399d107759e0` | `df737b38` |

## 2. 映射约定与标签归一化

### 2.1 行定位约定（三组各不相同，逐组核验后确认）

| 组 | b-actions 定位列 | 含义 | 换算到 1.0.3 CSV |
|---|---|---|---|
| core | `core_csv_row` | `classification/core.csv` 的**文件行号**（1-based，表头为第 1 行；证据文本 `classification/core.csv:7` 同此约定） | 数据行（0-based 下标）= 文件行号 − 2 |
| runtime | `row_id` | `classification/runtime.csv` 的**数据行号**（1-based，不含表头） | 下标 = row_id − 1 |
| meta | `row_id` | 普通行 = `classification/meta-extensions.csv` 的 `row_id` 列值（1..1056）；`bitset-N` = `classification/bitset.csv` 的**数据行号** N（1-based） | 按 row_id 找行；bitset 下标 = N − 1 |

> 说明：core 的 `core_csv_row` 是**文件行号**而非数据序号（例：`std::max` 两值行 `core_csv_row=7` → 数据第 6 行；`cxx14::default_delete` `core_csv_row=1323` → 数据第 1322 行）。该换算经 852 行全字段比对确认。

### 2.2 disposition 标签归一化（三组组内用词不同，语义二分）

| 归一化类 | 原始 disposition | 行数 | 出处 |
|---|---|---:|---|
| **upgrade-A** | `upgrade-A` | 5 | core |
| **upgrade-A** | `升级 A` | 1 | runtime |
| **upgrade-A** | `升级 A（原 B 行：语义等价，仅表示差异）` | 4 | meta（bitset） |
| **keep-B** | `keep-B` | 810 | core |
| **keep-B** | `fix`（**修复边界证据缺口，分类仍 B**） | 37 | core |
| **keep-B** | `保留 B` | 502 | runtime |
| **keep-B** | `保留 B（边界已复现/已登记）` | 192 | meta |
| **keep-B** | `保留 B（已提供；抽取口径 + 内部链接 + 8 元调用上限）` | 29 | meta |

- `fix` 不是升级：37 行 = container-transparent 36（补不可转换异构键证据）+ algorithm-shuffle 1（补临时引擎负向），分类**仍为 B**，故归入 keep-B。
- 归一化后：**upgrade-A = 5 + 1 + 4 = 10；keep-B = 810 + 37 + 502 + 192 + 29 = 1570；合计 1580**。

## 3. 行级闭合复算结果（PASS）

对 1580 条 b-actions 行逐条断言：映射到的 1.0.3 行 `class=B`、四字段一致、行号未被重复使用、B 行全被覆盖。实测输出：

```text
== 1. 行数/类值 ==
  classification/core.csv: rows=1725 class=B 852
  classification/runtime.csv: rows=1202 class=B 503
  classification/meta-extensions.csv: rows=1056 class=B 219
  classification/bitset.csv: rows=18 class=B 6
  B 合计: 1580
  b-actions/core.csv: rows=852
  b-actions/runtime.csv: rows=503
  b-actions/meta-extensions.csv: rows=225
  b-actions 合计: 1580

== 2. 行级映射与处置统计 ==
  disposition 规范化: {'upgrade-A': 10, 'keep-B': 1570}
  upgrade-A 行: 10  keep-B 行: 1570  合计 1580
  UNKNOWN 行: 0

== 3. 覆盖闭合 ==
  B 行总数 1580 ；被 b-actions 映射 1580
  未映射 B: core 0 runtime 0 meta 0 bitset 0

== 4. upgrade-A 10 行清单 ==
  upgrade-A 计数: 10
  [core] algorithm | reference_only | std::max | row=7
  [core] algorithm | reference_only | std::max | row=8
  [core] algorithm | reference_only | std::min | row=9
  [core] algorithm | reference_only | std::min | row=10
  [core] memory | target_only | cxx14::default_delete | row=1323
  [runtime] error | signature_mismatch | std::is_error_condition_enum | row=1126
  [meta] bitset | signature_mismatch | std::hash | row=bitset-1
  [meta] bitset | signature_mismatch | std::hash::operator() | row=bitset-16
  [meta] bitset | signature_mismatch | std::hash::operator() | row=bitset-17
  [meta] bitset | signature_mismatch | std::hash | row=bitset-18

== 5. 结论 ==
  problems: 0
  RESULT: PASS
```

> 行号说明：core `row` 为文件行号；runtime `row` 为数据行号；bitset `row=bitset-N` 为数据行号。逐行完整字段见三份 CSV。

## 4. 处置分布对账

| 组 | B 行 | upgrade-A | keep-B | 组内 `fix`（仍 B） | 组摘要 |
|---|---:|---:|---:|---:|---|
| core | 852 | 5 | 847 | 37 | `b-actions/core.md` §0/§2 |
| runtime | 503 | 1 | 502 | 0 | `b-actions/runtime.md` §0 |
| meta + bitset | 225 | 4 | 221 | 0 | `b-actions/meta-extensions.md` §0/§1 |
| **合计** | **1580** | **10** | **1570** | **37** | — |

- core 组内表：algorithm 9 = upgrade 4 + fix 1 + keep 4；container 631 = fix 36 + keep 595；iterator 3、memory 2（upgrade 1 + keep 1）、tuple 193、utility 14 —— 合计 852 ✔（与 `core.md` §2 一致）。
- runtime 组内 20 族：合计 503 = 保留 502 + 升级 1 ✔（与 `runtime.md` §2 一致）。
- meta 组内：functional 130 + type_traits 77 + move 12 + bitset 6 = 225 = keep 221 + upgrade 4 ✔（与 `meta-extensions.md` §1 一致）。

## 5. 可复现校验脚本

> 在仓库根执行（Python 3；只读，无网络/无写入）。核心逻辑：按 §2 约定映射 + 四字段比对 + 唯一性/覆盖断言 + 归一化统计。

```bash
python3 - <<'PY'
import csv, collections
BASE='docs/API分析/api-surface'
def rows(p): return list(csv.DictReader(open(p,newline='',encoding='utf-8')))
cls={'core':rows(f'{BASE}/classification/core.csv'),
     'runtime':rows(f'{BASE}/classification/runtime.csv'),
     'meta':rows(f'{BASE}/classification/meta-extensions.csv'),
     'bitset':rows(f'{BASE}/classification/bitset.csv')}
ba={'core':rows(f'{BASE}/b-actions/core.csv'),
    'runtime':rows(f'{BASE}/b-actions/runtime.csv'),
    'meta':rows(f'{BASE}/b-actions/meta-extensions.csv')}
UP=('upgrade-A','升级 A','升级 A（原 B 行：语义等价，仅表示差异）')
def norm(d):
    d=d.strip()
    if d in UP: return 'upgrade-A'
    if d=='keep-B' or d.startswith('保留 B') or d=='fix': return 'keep-B'
    raise SystemExit('unknown disposition: '+d)
used={k:set() for k in cls}; disp=collections.Counter(); bad=[]
def check(a,c,grp,i):
    if c['class']!='B': bad.append((grp,i,'not B'))
    for f in ('module','diff_type','kind','qualname'):
        if f in a and (a[f] or '').strip()!=(c[f] or '').strip():
            bad.append((grp,i,'field '+f))
dup=[]
def take(key, idx):
    if idx in used[key]: dup.append((key, idx))
    used[key].add(idx)
for i,a in enumerate(ba['core'],1):
    n=int(a['core_csv_row'])-2; take('core',n); check(a,cls['core'][n],'core',i); disp[norm(a['disposition'])]+=1
for i,a in enumerate(ba['runtime'],1):
    n=int(a['row_id'])-1; take('runtime',n); check(a,cls['runtime'][n],'runtime',i); disp[norm(a['disposition'])]+=1
meta_id={r['row_id']:r for r in cls['meta']}
meta_idx={r['row_id']:i for i,r in enumerate(cls['meta'])}
for i,a in enumerate(ba['meta'],1):
    rid=a['row_id']
    if rid.startswith('bitset-'):
        n=int(rid.split('-')[1])-1; c=cls['bitset'][n]; take('bitset',n); key='bitset'
    else:
        c=meta_id[rid]; take('meta',meta_idx[rid]); key='meta'
    check(a,c,key,i); disp[norm(a['disposition'])]+=1
miss=sum(1 for k in ('core','runtime') for i,r in enumerate(cls[k]) if r['class']=='B' and i not in used[k])
miss+=sum(1 for i,r in enumerate(cls['meta']) if r['class']=='B' and i not in used['meta'])
miss+=sum(1 for i,r in enumerate(cls['bitset']) if r['class']=='B' and i not in used['bitset'])
print('rows',sum(len(v) for v in ba.values()),'disp',dict(disp),'bad',bad[:5],'dup',dup[:5],
      'miss',miss,
      'RESULT','PASS' if not bad and miss==0 and not dup and disp['upgrade-A']==10 and disp['keep-B']==1570 else 'FAIL')
PY
```

> 期望输出：`rows 1580 disp {'upgrade-A': 10, 'keep-B': 1570} bad [] dup [] miss 0 RESULT PASS`。

## 6. 与 10 行升级的对应关系

本文件只证明「1580 行全部有处置、且处置恰好为 10 升级 + 1570 保留」。10 行升级的语义依据（为何可升 A、证据在哪）见 `classification-1.0.5.md` §2.2/§2.3；复核后明确不升级的反例见 `classification-1.0.5.md` §2.5。
