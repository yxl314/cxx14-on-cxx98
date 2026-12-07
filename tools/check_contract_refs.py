#!/usr/bin/env python3
"""契约文档引用/占位符/条目计数一致性校验（task-128 G2/G4 防复发）。

检查项：
  1. 占位符：文档中不得残留 `{rows_txt}` 或整行 `{snake_case}` 模板占位符；
  2. 测试证据引用：`file_test.cpp:TestName`（可 `/` 分隔多个名）必须能解析到
     `tests/**` 下真实文件，且 TestName 出现在该文件中（含 TEST 宏名/词匹配）；
  3. 条目计数：对声明了 `A n / B m / C k / D j` 的模块，§1 类列（`A/B/C/D` 或
     `类` 列，容忍 `**B**` 加粗与 `A（...）` 后缀）求和后必须与声明一致。
     默认只校验 G4 涉及的模块（--modules 可改；`--all-counts` 校验全部可解析声明）。

用法：python3 tools/check_contract_refs.py --repo . [--modules atomic,bitset,chrono,variadic,type_traits]
退出码：0 = 全部通过；1 = 存在 FAIL。
"""
import argparse
import os
import re
import subprocess
import sys

G4_MODULES = ["atomic", "bitset", "chrono", "variadic", "type_traits"]


def list_tests(repo):
    """repo=源码根（新布局=仓库根，旧布局=src 目录）；返回 {basename: 相对路径}。

    优先 git ls-files（git -C 在子目录同样可用），回退 os.walk。
    """
    files = []
    try:
        out = subprocess.check_output(
            ["git", "-C", repo, "ls-files", "."],
            universal_newlines=True, stderr=subprocess.DEVNULL)
        files = [os.path.join(repo, p)
                 for p in out.splitlines() if p]
    except Exception:
        for root, _dirs, names in os.walk(repo):
            for n in names:
                files.append(os.path.join(root, n))
    mapping = {}
    for f in files:
        if "/tests/" in f.replace("\\", "/"):
            mapping.setdefault(os.path.basename(f), f)
    return mapping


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


def iter_tables(text):
    cur = []
    for ln in text.splitlines() + [""]:
        if ln.strip().startswith("|"):
            cur.append(ln)
        else:
            if cur:
                yield cur
                cur = []


def class_counts(text):
    import collections
    cnt = collections.Counter()
    rows = 0
    for table in iter_tables(text):
        head = split_cells(table[0])
        cidx = None
        for i, h in enumerate(head):
            if re.match(r"^A\s*/\s*B\s*/\s*C\s*/\s*D", h) or h in ("类", "分类"):
                cidx = i
                break
        if cidx is None:
            continue
        for ln in table[1:]:
            cells = split_cells(ln)
            if len(cells) != len(head):
                continue
            if all(re.fullmatch(r"[-: ]*", c) for c in cells):
                continue
            m = re.match(r"^\**\s*(A|B|C|D)", cells[cidx])
            if m:
                cnt[m.group(1)] += 1
                rows += 1
    return cnt, rows


def check_placeholders(name, text, fails):
    for i, ln in enumerate(text.splitlines(), 1):
        if "{rows_txt}" in ln:
            fails.append("%s:%d: 残留占位符 {rows_txt}" % (name, i))
        elif re.fullmatch(r"\s*\{[a-z][a-z0-9_]*\}\s*", ln):
            fails.append("%s:%d: 残留模板占位符 %s" % (name, i, ln.strip()))


def check_refs(name, text, tests, fails):
    for m in re.finditer(r"`?([A-Za-z0-9_/]+_test\.(?:cpp|hpp)):([A-Za-z_][A-Za-z0-9_/]*)`?",
                         text):
        base, names = m.group(1), m.group(2)
        path = tests.get(base) or tests.get(os.path.basename(base))
        if path is None:
            fails.append("%s: 引用文件不存在 %s" % (name, base))
            continue
        content = open(path, encoding="utf-8", errors="replace").read()
        for n in names.split("/"):
            if not n:
                continue
            if not re.search(r"\b" + re.escape(n) + r"\b", content):
                fails.append("%s: %s:%s 测试名不存在" % (name, base, n))


def check_counts(name, text, fails):
    # 优先取「完成状态/契约」行；跳过「兼容性分类来源」（那是外部差分清单口径）
    claim = None
    for line in text.splitlines():
        if "分类来源" in line or "兼容性分类" in line:
            continue
        m = re.search(r"A\s*(\d+)\s*/\s*B\s*(\d+)\s*/\s*C\s*(\d+)\s*/\s*D\s*(\d+)", line)
        if m and "契约" in line:
            claim = tuple(int(x) for x in m.groups())
            break
    if claim is None:
        for line in text.splitlines():
            if "分类来源" in line or "兼容性分类" in line:
                continue
            m = re.search(r"A\s*(\d+)\s*/\s*B\s*(\d+)\s*/\s*C\s*(\d+)\s*/\s*D\s*(\d+)", line)
            if m:
                claim = tuple(int(x) for x in m.groups())
                break
    if claim is None:
        return None
    claim = tuple(int(x) for x in m.groups())
    cnt, rows = class_counts(text)
    actual = (cnt.get("A", 0), cnt.get("B", 0), cnt.get("C", 0), cnt.get("D", 0))
    if rows and actual != claim:
        fails.append("%s: 自述 %s != 表行 %s（共 %s 行）" % (name, claim, actual, rows))
    return claim, actual, rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=".", help="源码根（默认 .；新布局仓库根，含 include/cxx14）")
    ap.add_argument("--modules", default=",".join(G4_MODULES),
                    help="计数校验模块（逗号分隔；空串=不校验，--all-counts=全部）")
    ap.add_argument("--all-counts", action="store_true", help="对全部可解析声明的模块做计数校验")
    args = ap.parse_args()
    repo = args.repo
    # 两种真实布局：新布局 docs/ 与 include/ 同级在仓库根（--repo .）；
    # 旧布局 --repo . 时 docs 在仓库根（src/../docs）。
    docs_candidates = [
        os.path.join(repo, "docs", "test-contract"),
        os.path.join(repo, "..", "docs", "test-contract"),
    ]
    docs = None
    for cand in docs_candidates:
        cand = os.path.normpath(cand)
        if os.path.isdir(cand):
            docs = cand
            break
    if docs is None:
        print("FAIL: docs/test-contract not found: tried %s"
              % " / ".join(os.path.normpath(c) for c in docs_candidates))
        return 1
    tests = list_tests(repo)
    mods = set()
    if args.all_counts:
        all_counts = True
    else:
        all_counts = False
        mods = set(x.strip() for x in args.modules.split(",") if x.strip())
    fails, checked = [], 0
    count_info = []
    for fn in sorted(os.listdir(docs)):
        if not fn.endswith(".md") or fn in ("README.md", "_TEMPLATE.md"):
            continue
        name = fn[:-3]
        text = open(os.path.join(docs, fn), encoding="utf-8").read()
        checked += 1
        check_placeholders(name, text, fails)
        check_refs(name, text, tests, fails)
        if all_counts or name in mods:
            info = check_counts(name, text, fails)
            if info:
                count_info.append((name,) + info)
    print("契约文档校验：%d 份（tests 索引 %d 文件）" % (checked, len(tests)))
    for name, claim, actual, rows in count_info:
        flag = "OK" if claim == actual else "MISMATCH"
        print("  计数 %-16s 自述=%s 表行=%s rows=%s %s" % (name, claim, actual, rows, flag))
    if fails:
        print("\nFAIL（%d 项）：" % len(fails))
        for f in fails:
            print("  -", f)
        return 1
    print("\nPASS：无占位符、测试引用全部可解析、计数与表行一致")
    return 0


if __name__ == "__main__":
    sys.exit(main())
