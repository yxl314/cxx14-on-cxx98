#!/usr/bin/env python3
"""1.0.8 B 收口（meta/extensions 组）闭合校验（只读）。

校验 b-review/meta-extensions.csv 的 221 行 B 处置与 1.0.3 冻结分类 CSV 的
B 行逐行闭合，并复算 meta 组在 1.0.7 口径（A1468/B1584/C297/D652=4001）下的
B 面计数（221 = 130 functional + 77 type_traits + 12 move + 2 bitset）。

约定（与 1.0.5 `b-actions/closure.md` §2 一致）：
  * meta-extensions.csv 行以 `row_id` 列值定位；
  * bitset.csv 行以 `bitset-<数据行号 N>` 定位（N 为 1-based，不含表头）。

输出 RESULT: PASS/FAIL；失败时列出具体行。
"""
import argparse
import csv
import os
import sys

BASE = os.path.join('docs', 'API分析', 'api-surface')
EXPECTED = {
    'total_b': 221,
    'keep': 205,
    'fix': 16,
    'upgrade': 0,
    'functional': {'B': 130, 'keep': 121, 'fix': 9},
    'type_traits': {'B': 77, 'keep': 70, 'fix': 7},
    'move': {'B': 12, 'keep': 12, 'fix': 0},
    'bitset': {'B': 2, 'keep': 2, 'fix': 0},
}
# 1.0.5 已升级 A、不属 1.0.8 B 面的 bitset hash 4 行。
UPGRADED_1_0_5 = {'bitset-1', 'bitset-16', 'bitset-17', 'bitset-18'}


def rows(path):
    with open(path, newline='', encoding='utf-8') as stream:
        return list(csv.DictReader(stream))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--repo', default='.')
    args = parser.parse_args()
    base = os.path.join(args.repo, BASE) if args.repo != '.' else BASE

    frozen_meta = rows(os.path.join(base, 'classification', 'meta-extensions.csv'))
    frozen_bitset = rows(os.path.join(base, 'classification', 'bitset.csv'))
    actions = rows(os.path.join(base, 'b-actions', 'meta-extensions.csv'))
    review = rows(os.path.join(base, 'b-review', 'meta-extensions.csv'))

    problems = []

    def fail(message):
        problems.append(message)

    # 1. 冻结分类 B 行集合（meta 219 + bitset 6，其中 4 行 1.0.5 升级 A）。
    meta_b = {r['row_id']: r for r in frozen_meta if r['class'] == 'B'}
    bitset_b = {('bitset-%d' % (i + 1)): r
                for i, r in enumerate(frozen_bitset) if r['class'] == 'B'}
    frozen = dict(meta_b)
    frozen.update(bitset_b)
    if len(frozen) != 225:
        fail('冻结 B 行数 %d != 225' % len(frozen))

    # 2. b-actions 225 行 = 221 B 行 + 4 行 1.0.5 upgrade-A。
    action_ids = {r['row_id'] for r in actions}
    if action_ids != set(frozen):
        fail('b-actions row_id 集合与冻结 B 行不闭合')
    upgraded = {r['row_id'] for r in actions
                if (r.get('class_1_0_5') or '').strip() == 'A'}
    if upgraded != UPGRADED_1_0_5:
        fail('1.0.5 upgrade-A 行集合不一致：%s' % sorted(upgraded))

    # 3. b-review 221 行 = 冻结 B 行 - 已升级 A；行级四字段一致。
    review_ids = {r['row_id'] for r in review}
    if review_ids != set(frozen) - UPGRADED_1_0_5:
        fail('b-review 行集合与“冻结 B 行 - 1.0.5 升级 A”不闭合')
    for r in review:
        f = frozen.get(r['row_id'])
        if f is None:
            fail('b-review 行 %s 无对应冻结 B 行' % r['row_id'])
            continue
        for field in ('module', 'diff_type', 'kind', 'qualname'):
            if (r[field] or '').strip() != (f[field] or '').strip():
                fail('b-review 行 %s 字段 %s 不一致' % (r['row_id'], field))
        if (r['class_1_0_7'] or '').strip() != 'B':
            fail('b-review 行 %s class_1_0_7 != B' % r['row_id'])
        if r['disposition'] not in ('keep', 'fix', 'upgrade'):
            fail('b-review 行 %s disposition 未知：%s'
                 % (r['row_id'], r['disposition']))
        for field in ('boundary_group', 'contract_anchor', 'boundary',
                      'evidence', 'action_taken'):
            if not (r[field] or '').strip():
                fail('b-review 行 %s 空列 %s' % (r['row_id'], field))

    # 4. 计数闭合（221 = keep + fix + upgrade，按模块）。
    if len(review) != EXPECTED['total_b']:
        fail('b-review 行数 %d != %d' % (len(review), EXPECTED['total_b']))
    counts = {}
    for r in review:
        key = (r['module'], r['disposition'])
        counts[key] = counts.get(key, 0) + 1
    for module, expected in EXPECTED.items():
        if module in ('total_b', 'keep', 'fix', 'upgrade'):
            continue
        total = expected['B']
        got = sum(counts.get((module, d), 0) for d in ('keep', 'fix', 'upgrade'))
        if got != total:
            fail('模块 %s 行数 %d != %d' % (module, got, total))
        for disposition in ('keep', 'fix'):
            if counts.get((module, disposition), 0) != expected[disposition]:
                fail('模块 %s %s 行数 %d != %d'
                     % (module, disposition, counts.get((module, disposition), 0),
                        expected[disposition]))
    for disposition in ('keep', 'fix', 'upgrade'):
        if counts.get(('__all__', disposition), 0):
            pass
    got_keep = sum(v for (m, d), v in counts.items() if d == 'keep')
    got_fix = sum(v for (m, d), v in counts.items() if d == 'fix')
    got_up = sum(v for (m, d), v in counts.items() if d == 'upgrade')
    if got_keep != EXPECTED['keep']:
        fail('keep 行数 %d != %d' % (got_keep, EXPECTED['keep']))
    if got_fix != EXPECTED['fix']:
        fail('fix 行数 %d != %d' % (got_fix, EXPECTED['fix']))
    if got_up != EXPECTED['upgrade']:
        fail('upgrade 行数 %d != %d' % (got_up, EXPECTED['upgrade']))

    # 5. 1.0.7 全局口径复算（A1468/B1584/C297/D652=4001）：
    #    1.0.3 冻结 B 1580（core 852 + runtime 503 + meta 219 + bitset 6）
    #    - 1.0.5 upgrade-A 10（core 5 + runtime 1 + meta/bitset 4）
    #    + 1.0.7 A→B 降级 14（runtime concurrency 13 + chrono 1）
    #    = core 847 + runtime 516 + meta 219 + bitset 2 = 1584。
    core_b = sum(1 for r in rows(os.path.join(base, 'classification', 'core.csv'))
                 if r['class'] == 'B')
    runtime_b = sum(1 for r in rows(os.path.join(base, 'classification', 'runtime.csv'))
                    if r['class'] == 'B')
    upgraded_1_0_5 = {'core': 5, 'runtime': 1, 'bitset': 4}
    downgraded_1_0_7 = 14
    total_b_1_0_7 = (core_b - upgraded_1_0_5['core']
                     + runtime_b - upgraded_1_0_5['runtime'] + downgraded_1_0_7
                     + len(meta_b)
                     + len(bitset_b) - upgraded_1_0_5['bitset'])
    if total_b_1_0_7 != 1584:
        fail('1.0.7 全局 B 复算 %d != 1584' % total_b_1_0_7)

    print('== 1.0.8 B 收口（meta 组）闭合校验 ==')
    print('  冻结 B 行: meta %d + bitset %d = %d' % (len(meta_b), len(bitset_b), len(frozen)))
    print('  b-actions: %d（含 1.0.5 升级 A %d 行）' % (len(actions), len(upgraded)))
    print('  b-review : %d = keep %d + fix %d + upgrade %d'
          % (len(review), got_keep, got_fix, got_up))
    print('  模块分布: functional 130 / type_traits 77 / move 12 / bitset 2')
    print('  1.0.7 口径全局 B 复算: %d（期望 1584）' % total_b_1_0_7)
    if problems:
        print('  RESULT: FAIL')
        for problem in problems:
            print('  - ' + problem)
        return 1
    print('  RESULT: PASS')
    return 0


if __name__ == '__main__':
    sys.exit(main())
