#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""analyze_errno_matrix.py —— 汇总 hunt_errno_matrix 的跨平台差异。

读取 _hunt/error/logs/errno-*.log（每台机一份 ENV + CODE/ERRC 行），输出：
  1) 逐平台 ENV；
  2) 消息文本差异（GENERIC/SYSTEM 与参考侧 STDGENERIC/STDSYSTEM 不一致的
     code 列表 + 平台间文本差异）；
  3) 域映射/等价差异（DEVCAT vs STDDEVCAT、EQGEN/EQSYS/OP1 vs *_STD）；
  4) 生成可粘贴进报告的表。

用法：python3 _hunt/error/analyze_errno_matrix.py [--logs DIR]
"""
from __future__ import print_function

import argparse
import glob
import os
import re
import sys

CODE_RE = re.compile(r'^CODE (-?\d+) (.*)$')
KV_RE = re.compile(r'([A-Z_]+)=("[^"]*"|\S+)')


def parse_log(path):
    env = ''
    rows = {}
    with open(path, 'r', encoding='utf-8', errors='replace') as fh:
        for line in fh:
            line = line.rstrip('\n')
            if line.startswith('ENV '):
                env = line
            m = CODE_RE.match(line)
            if not m:
                continue
            code = int(m.group(1))
            fields = {}
            for k, v in KV_RE.findall(m.group(2)):
                fields[k] = v
            rows[code] = fields
    return env, rows


def unq(v):
    if v is None:
        return ''
    if v.startswith('"') and v.endswith('"'):
        return v[1:-1]
    return v


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--logs',
                    default=os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                         'logs'))
    args = ap.parse_args(argv)
    files = sorted(glob.glob(os.path.join(args.logs, 'errno-*.log')))
    files = [f for f in files if os.path.getsize(f) > 0]
    if not files:
        print('没有 errno-*.log（先跑 run_hosts_lean.sh / run_local.sh）')
        return 2
    plat = {}
    print('== 平台 / 编译器 / C++ 标准 ==')
    for f in files:
        name = os.path.basename(f)[len('errno-'):-len('.log')]
        env, rows = parse_log(f)
        plat[name] = rows
        print('  %-24s %s' % (name, env))

    codes = sorted(set().union(*[set(r) for r in plat.values()]))
    all_code = [c for c in codes
                if all(c in r for r in plat.values())]
    print('\n== 消息文本差异（cxx14 vs 宿主 std，按平台）==')
    for name in plat:
        diffs = []
        for c in all_code:
            f = plat[name][c]
            if f.get('MESSAGEEQ') != '1':
                diffs.append((c, unq(f.get('SYSTEM')), unq(f.get('STDSYSTEM'))))
        if diffs:
            print('  %s：%d 个 code 的 cxx14 system message != std' %
                  (name, len(diffs)))
            for c, a, b in diffs[:12]:
                print('    code %-6d cxx14="%s" std="%s"' % (c, a, b))
        else:
            print('  %s：0 个（全部相等）' % name)

    print('\n== 跨平台消息文本差异（同一 errno 文本不同）==')
    for c in all_code:
        vals = {}
        for name in plat:
            vals.setdefault(unq(plat[name][c].get('SYSTEM')), []).append(name)
        if len(vals) > 1:
            print('  errno %-6d: ' % c)
            for text, names in vals.items():
                print('     "%s" <- %s' % (text, ','.join(names)))

    print('\n== 域映射 / 等价矩阵差异（cxx14 vs 宿主 std）==')
    for name in plat:
        rows = plat[name]
        dev = [c for c in all_code
               if rows[c].get('DEVCAT') != rows[c].get('STDDEVCAT')]
        eqgen = [c for c in all_code
                 if rows[c].get('EQGEN') != rows[c].get('EQGEN_STD')]
        eqsys = [c for c in all_code
                 if rows[c].get('EQSYS') != rows[c].get('EQSYS_STD')]
        op1 = [c for c in all_code
               if rows[c].get('OP1') != rows[c].get('OP1_STD')]
        val = [c for c in all_code
               if rows[c].get('DEVVAL') != rows[c].get('STDDEVVAL')]
        print('  %-24s system_default_value≠std:%d (%s)' %
              (name, len(val), ','.join(str(x) for x in val[:10])))
        print('  %-24s DEVCAT≠std:%d (%s)' %
              (name, len(dev), ','.join(str(x) for x in dev[:10])))
        print('  %-24s EQGEN≠std:%d (%s)  EQSYS≠std:%d (%s)  OP1≠std:%d (%s)' %
              ('', len(eqgen), ','.join(str(x) for x in eqgen[:10]),
               len(eqsys), ','.join(str(x) for x in eqsys[:10]),
               len(op1), ','.join(str(x) for x in op1[:10])))
    return 0


if __name__ == '__main__':
    sys.exit(main())
