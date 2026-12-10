# -*- coding: utf-8 -*-
"""markdown 表格解析：契约/文档类门禁的公共口径。"""
from __future__ import print_function

import re


def split_cells(line):
    """markdown 行按未转义 `|` 切分（`\\|` 属于单元格内容）。"""
    line = line.strip()
    if line.startswith("|"):
        line = line[1:]
    if line.endswith("|"):
        line = line[:-1]
    cells, buf, esc = [], [], False
    for ch in line:
        if esc:
            buf.append(ch)
            esc = False
        elif ch == "\\":
            esc = True
        elif ch == "|":
            cells.append("".join(buf).strip())
            buf = []
        else:
            buf.append(ch)
    cells.append("".join(buf).strip())
    return cells


def iter_tables(lines):
    """把连续 markdown 表格行分组为「行文本列表」的列表。"""
    cur = []
    for ln in list(lines) + [""]:
        if ln.strip().startswith("|"):
            cur.append(ln)
        elif cur:
            yield cur
            cur = []


def strip_md(cell):
    """去粗体/行内代码标记并去首尾空白。"""
    return cell.replace("*", "").replace("`", "").strip()


def find_column(header, pattern):
    """表头里按正则找列下标；找不到返回 None。"""
    for i, h in enumerate(header):
        if re.search(pattern, h):
            return i
    return None


def is_divider_row(cells):
    """表格分隔行（全由 -、:、空格组成）。"""
    return all(re.fullmatch(r"[-: ]*", c) for c in cells)
