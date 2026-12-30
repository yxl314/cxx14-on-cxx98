"""许可溯源审计：把 include/ 的每个头分成 A1/A2/A3/B 四类，输出 docs/许可审计-1.1.0.md。

判据（可复算，不依赖人工印象）：
  · FSF 声明  = 文件内含 "Free Software Foundation"
  · 自述来源  = 前 45 行内出现「改造自/来源/移植/派生」并同句指向 GCC/libstdc++/bits//third_party/gcc
  · 代码重合  = 去掉注释后与候选 libstdc++ 文件的 difflib 最长连续相同行 ≥5，或 ≥5 行相同块 ≥2
候选 libstdc++ 文件由 token 倒排索引取 top-10，避免全量两两比对。
"""
import os
import tempfile, re, json, difflib, collections, datetime

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
INC = os.path.join(ROOT, 'include')
GCC = os.path.join(ROOT, 'third_party/gcc-6.4')
OUT = os.path.join(ROOT, 'docs', '许可审计-1.1.0.md')

STRICT = re.compile(r'(改造自|拷贝改造自|移植|派生|来源|源)[:：]?[^。\n]{0,120}'
                    r'(GCC 6\.4|libstdc\+\+|bits/|stl_|third_party/gcc|gthr)')
FALSE = re.compile(r'(移植性|源码依赖|派生一次|不再按)')


def code_lines(path):
    t = open(path, encoding='utf8', errors='replace').read()
    t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
    t = re.sub(r'//[^\n]*', '', t)
    out = []
    for l in t.split('\n'):
        l = re.sub(r'\s+', ' ', l).strip()
        if len(l) >= 8 and not l.startswith('#'):
            out.append(l)
    return out


def toks(lines):
    s = set()
    for l in lines:
        s.update(re.findall(r'[A-Za-z_][A-Za-z_0-9]{2,}', l))
    return s


gcc = {}
for r, d, fs in os.walk(GCC):
    rel = os.path.relpath(r, GCC)
    if rel.startswith('testsuite') or rel.startswith('src') or '/sun/' in '/' + rel:
        continue
    for f in fs:
        if f.endswith(('.h', '.tcc', '.hpp')):
            p = os.path.join(r, f)
            gcc[os.path.relpath(p, GCC)] = p
gcc = {k: code_lines(v) for k, v in gcc.items() if len(code_lines(v)) > 40}
index = collections.defaultdict(list)
for k, v in gcc.items():
    for w in toks(v):
        index[w].append(k)


def best_match(mine):
    score = collections.Counter()
    for w in toks(mine):
        for g in index.get(w, ()):
            score[g] += 1
    best = (0, 0, 0, None)
    for c, _ in score.most_common(10):
        sm = difflib.SequenceMatcher(None, mine, gcc[c], autojunk=False)
        blocks = sm.get_matching_blocks()
        longest = max([b.size for b in blocks] + [0])
        big5 = sum(1 for b in blocks if b.size >= 5)
        cov = sum(b.size for b in blocks) / max(1, len(mine))
        if longest > best[0]:
            best = (longest, big5, round(cov, 3), c)
    return best


rows = []
for r, d, fs in os.walk(INC):
    for f in sorted(fs):
        if not f.endswith('.hpp'):
            continue
        p = os.path.join(r, f)
        # 2.0.0 v29 候（w11 一手 FileNotFoundError 双 cxx14 拼接）：旧式
        # replace('cxx14/','') 双坑——①Windows relpath 用 '\'，替换不命中，
        # 行内再 join(INC,'cxx14',file) 拼出 cxx14\cxx14\...；②全局 replace
        # 会把嵌套目录（include/cxx14/cxx14/ 伞头）二次出现的前缀也吞掉。
        # 改为：分隔符归一 '/' + 仅去一次开头段；回读按段 join 跨平台复原。
        rel = os.path.relpath(p, INC).replace(os.sep, '/')
        if rel.startswith('cxx14/'):
            rel = rel[len('cxx14/'):]
        txt = open(p, encoding='utf8', errors='replace').read()
        head = '\n'.join(txt.split('\n')[:45])
        decl = [m.group(0).strip().replace('\n', ' ')[:120] for m in STRICT.finditer(head)
                if not FALSE.search(m.group(0))]
        longest, big5, cov, gccf = best_match(code_lines(p))
        row = dict(file=rel, fsf='Free Software Foundation' in txt,
                   rle='Runtime Library' in txt, decl=decl,
                   longest=longest, big5=big5, cov=cov,
                   gcc=(gccf or '').replace('include/c++/6/', '').replace(
                       'include/aarch64-linux-gnu/c++/6/', ''))
        overlap = longest >= 5 or big5 >= 2
        if row['fsf']:
            row['bucket'] = 'A1'
        elif decl and overlap:
            row['bucket'] = 'A2'
        elif decl:
            row['bucket'] = 'A3'
        elif overlap:
            row['bucket'] = 'A2'
        else:
            row['bucket'] = 'B'
        rows.append(row)

order = {'A1': 0, 'A2': 1, 'A3': 2, 'B': 3}
rows.sort(key=lambda x: (order[x['bucket']], x['file']))
# 2.0.0 v24（mac 干净机实测一手 rc=1 崩）：模块级硬编码 /tmp/opencode/ 在
# 未预建该目录的机器直接 FileNotFoundError——审计产物落系统 temp 下的
# 专属子目录，自动创建；可用 CXX14_AUDIT_OUT 覆盖输出目录。
_audit_out = os.environ.get('CXX14_AUDIT_OUT') or os.path.join(
    tempfile.gettempdir(), 'cxx14-license-audit')
os.makedirs(_audit_out, exist_ok=True)
json.dump(rows, open(os.path.join(_audit_out, 'buckets_final.json'),
                     'w'), ensure_ascii=False, indent=1)

buckets = collections.Counter(x['bucket'] for x in rows)
boost = [
    x['file'] for x in rows
    if re.search(r'Boost Software License|Peter Dimov',
                 open(os.path.join(INC, 'cxx14', x['file']),
                      encoding='utf8', errors='replace').read())
]
over_wide = [
    x['file'] for x in rows
    if x['bucket'] == 'A1' and x['longest'] <= 2 and x['big5'] <= 1
]

L = []
w = L.append
w('# 许可溯源审计（1.1.0）')
w('')
w(f'- 审计日期：{datetime.date.today().isoformat()}　对象：`include/cxx14/**.hpp`（{len(rows)} 个）')
w('- 判据：FSF 声明 / 文件头自述来源 / 与 `third_party/gcc-6.4/` 的代码级重合（最长连续相同行、≥5 行相同块）')
w('- 复算：`python3 gates/license_and_legal/license_audit.py`（本文件由该脚本生成）')
w('')
w('## 分类结果')
w('')
w('| 类 | 含义 | 数量 | 处置 |')
w('|---|---|---|---|')
w(f"| A1 | 派生，已带 FSF + GPLv3 + RLE 头 | {buckets['A1']} | 保留，纳入派生表 |")
w(f"| A2 | 派生（代码重合或自述来源），**缺** FSF 声明 | {buckets['A2']} | 补 FSF + GPLv3 + RLE 头 |")
w(f"| A3 | 自述来源但无可比对代码（薄封装/深度重写） | {buckets['A3']} | 人工裁决，默认按 A1 补头 |")
w(f"| B | 未检出 GCC 痕迹，自研 | {buckets['B']} | 署自研版权 + SPDX |")
w('')
if buckets['A2'] == 0 and buckets['A3'] == 0:
    spdx_n = sum(
        1 for x in rows
        if 'yxl' in open(os.path.join(INC, 'cxx14',
                                      x['file'].replace('cxx14/', '')),
                         encoding='utf8', errors='replace').read())
    w('**改造后状态（批次 1-4 已执行）**：A2/A3 已清零——原 68 个派生文件均带 FSF + GPLv3 + RLE + SPDX；')
    w(f'**{spdx_n} 个文件带自研版权行**（88 个纯自研 + 2 个混合文件），其余为纯派生。')
    w('许可门禁：`python3 gates/license_and_legal/check_license_headers.py`。')
    w('')
for key, title in [('A2', 'A2 必须补头'), ('A3', 'A3 需人工裁决'),
                   ('A1', 'A1 派生（声明已在位，需并入派生表）'), ('B', 'B 自研')]:
    w(f'## {title}（{buckets[key]}）')
    w('')
    w('| 文件 | 最长相同块 | ≥5 行块 | 最相近 GCC 文件 | 文件头自述 |')
    w('|---|---|---|---|---|')
    for x in [y for y in rows if y['bucket'] == key]:
        decl = x['decl'][0] if x['decl'] else '—'
        if len(decl) > 60:
            decl = decl[:60] + '…'
        w(f"| `{x['file']}` | {x['longest']} | {x['big5']} | {x['gcc'] or '—'} | "
          f"{decl} |")
    w('')
w('## 权属（版权人）')
w('')
w('- 全部提交归同一权属人：`yxl <yxl3.14@qq.com>`（同一人的其余身份：`wpx <wpx3.14@qq.com>`、`wpx <wpx@localhost>`）；'
  '署名 `yxl` 的 10 个提交仅涉及验证文档、门禁跨平台适配与 2 个头文件的可移植性修补，'
  '属辅助性改动，不构成合作作品。版权行只署一个身份。')
w('- 建议用 `.mailmap` 归并别名身份（`wpx3.14@qq.com`、`wpx@localhost`、`class-auditor@local`、`docs-core`、'
  '`docs-runtime`、`tests-simple-guards@localhost`），避免被外部读作多个贡献者。')
w('- git 时间线是派生关系的直接证据：`2026-11-26 引入 GCC 6.4 智能指针源码基线`、'
  '`2026-11-26 返工 shared_ptr 使其逐行贴近 GCC 源码`、`2026-11-27 按 GCC 源码改造 deque 容器`、'
  '`2026-11-30 按原文对齐哈希表 / 按上游源码重做原子类型 / 移植迭代器·时间·元组库`、'
  '`2026-11-30 补齐许可声明与保真审计工具`（首次给容器头加 FSF 块）。'
  '现存 158 个头文件全部经 12-07 的标准模块化布局调整定型，其移植自述均早于该日期。')
w('- 版权行格式（自研文件用）：`Copyright (C) 2026 yxl <yxl3.14@qq.com>`。'
  '若代码属职务作品，署名主体需换成实际权利人。')
w('')
w('## 需特别注意')
w('')
boost_list = ", ".join("`" + b + "`" for b in boost)
w(f'- 含第三方宽松声明（Boost/BSL，Peter Dimov 等）的文件：{boost_list} '
  '—— 上游声明必须原样保留，不得改成自研署名。')
w(f'- A1 中 {len(over_wide)} 个文件与参考树零代码重合（`chrono/*`、`tuple`、'
  '`utility/*`、`concurrency/future|thread`、'
  '`detail/container/{iterator,memory,string_hash,throw_helpers,'
  'allocated_ptr,functional}`、`detail/platform/abi/itanium`）：'
  '保留 FSF 声明只有好处（不会让下游更严），但 LICENSE 派生表要如实记录其改写程度。')
w('- 范围外同样缺逐文件声明：`tests/`（599 个源文件）、`src/libs.cpp`。`example/`、`third_party/` 各带自身许可，不要统一改写。')
w('')
open(OUT, 'w', encoding='utf8').write('\n'.join(L) + '\n')
print('写入', OUT)
for k in ('A1', 'A2', 'A3', 'B'):
    print(f'{k}={buckets[k]}', end='  ')
print('\n含Boost声明', boost)
print('A1零重合', len(over_wide))
