#!/usr/bin/env python3
"""逐文件许可声明门禁（GPLv3 §5a）。

扫描 include/**/*.hpp、src/*.cpp、tests/**/*.cpp、tests/**/*.hpp：
每个文件必须含 SPDX-License-Identifier，且满足以下之一：
  · 派生文件：含 FSF 版权声明 + GCC Runtime Library Exception 段落；
  · 自研文件：含 `Copyright (C) 2026 yxl`。
退出码：0 = 全部合规；1 = 有缺失。
"""
import argparse
import os
import sys


def source_files(repo):
    roots = [os.path.join(repo, 'include'), os.path.join(repo, 'src'),
             os.path.join(repo, 'tests')]
    for root in roots:
        for dirpath, _, names in os.walk(root):
            for name in sorted(names):
                if name.endswith(('.hpp', '.cpp')):
                    yield os.path.join(dirpath, name)


def classify(text):
    spdx = 'SPDX-License-Identifier:' in text
    fsf = 'Free Software Foundation' in text
    rle = 'Runtime Library' in text
    own = 'Copyright (C) 2026 yxl' in text
    if spdx and fsf and rle:
        return 'derived', None
    if spdx and own:
        return 'self', None
    missing = []
    if not spdx:
        missing.append('SPDX')
    if not ((fsf and rle) or own):
        missing.append('FSF+RLE 或自研版权')
    return 'bad', '、'.join(missing)


def main():
    parser = argparse.ArgumentParser(description='逐文件许可声明门禁')
    parser.add_argument('--repo', default='.', help='仓库根目录（默认当前目录）')
    args = parser.parse_args()
    repo = os.path.abspath(args.repo)
    bad = []
    total = 0
    derived = 0
    self_authored = 0
    for path in source_files(repo):
        total += 1
        try:
            text = open(path, encoding='utf-8', errors='replace').read()
        except OSError as exc:
            bad.append((path, '读取失败: %s' % exc))
            continue
        kind, why = classify(text)
        if kind == 'derived':
            derived += 1
        elif kind == 'self':
            self_authored += 1
        else:
            bad.append((path, why))
    print('license headers: total=%d derived=%d self=%d bad=%d' %
          (total, derived, self_authored, len(bad)))
    for path, why in bad[:20]:
        print('  %s: %s' % (os.path.relpath(path, repo), why))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
