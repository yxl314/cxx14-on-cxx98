#!/usr/bin/env python3
"""逐文件许可声明门禁（GPLv3 §5a）。

扫描 include/、src/、tests/ 下的 *.hpp、*.cpp：每个文件必须含
SPDX-License-Identifier，且满足以下之一：
  · 派生文件：含 FSF 版权声明 + GCC Runtime Library Exception 段落；
  · 自研文件：含 `Copyright (C) 2026 yxl`。
退出码：0 = 全部合规；1 = 有缺失；2 = 用法/环境/输入错误。
"""

import argparse
import json
import os
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [_HERE, os.path.join(_HERE, "..", "common")]
from gate.console import configure_stdio
from gate.layout import default_repo
from gate.selftest import SelfChecks
from gate.source import write_text

ROOTS = ("include", "src", "tests")


def source_files(repo):
    for root_name in ROOTS:
        root = os.path.join(repo, root_name)
        for dirpath, _dirnames, names in os.walk(root):
            for name in sorted(names):
                if name.endswith((".hpp", ".cpp")):
                    yield os.path.join(dirpath, name)


def classify(text):
    spdx = "SPDX-License-Identifier:" in text
    fsf = "Free Software Foundation" in text
    rle = "Runtime Library" in text
    own = "Copyright (C) 2026 yxl" in text
    if spdx and fsf and rle:
        return "derived", None
    if spdx and own:
        return "self", None
    missing = []
    if not spdx:
        missing.append("SPDX")
    if not ((fsf and rle) or own):
        missing.append("FSF+RLE 或自研版权")
    return "bad", "、".join(missing)


def scan(repo):
    """扫描仓库返回统计与违规路径列表。"""
    bad = []
    total = 0
    derived = 0
    self_authored = 0
    for path in source_files(repo):
        total += 1
        try:
            with open(path, encoding="utf-8", errors="replace") as fh:
                text = fh.read()
        except OSError as exc:
            bad.append((os.path.relpath(path, repo).replace(os.sep, "/"),
                        "读取失败: %s" % exc))
            continue
        kind, why = classify(text)
        if kind == "derived":
            derived += 1
        elif kind == "self":
            self_authored += 1
        else:
            rel = os.path.relpath(path, repo).replace(os.sep, "/")
            bad.append((rel, why))
    return {"total": total, "derived": derived, "self": self_authored,
            "bad": bad}


def _selftest_fixture(tmp, files):
    for rel, text in files.items():
        write_text(os.path.join(tmp, rel), text)


def selftest():
    """合成树正反例：派生/自研放行；缺 SPDX/版权声明必须 FAIL。"""
    checks = SelfChecks()
    tmp = tempfile.mkdtemp(prefix="license-headers-selftest-")
    try:
        good = {
            "include/cxx14/derived.hpp":
                "// Free Software Foundation\n"
                "// Runtime Library\n"
                "// SPDX-License-Identifier: GPL-3.0-or-later\n",
            "src/self.cpp":
                "// Copyright (C) 2026 yxl\n"
                "// SPDX-License-Identifier: MIT\n",
            "tests/other.hpp":
                "// Copyright (C) 2026 yxl\n"
                "// SPDX-License-Identifier: MIT\n",
        }
        _selftest_fixture(tmp, good)
        res = scan(tmp)
        checks.expect("合规树 PASS（derived=1 self=2 bad=0）",
                      res["total"] == 3 and res["derived"] == 1
                      and res["self"] == 2 and res["bad"] == [],
                      str(res))
        _selftest_fixture(tmp, {
            "include/cxx14/no_spdx.hpp": "// Copyright (C) 2026 yxl\n",
            "tests/no_notice.cpp": "// SPDX-License-Identifier: MIT\n",
        })
        res = scan(tmp)
        rels = sorted(rel for rel, _why in res["bad"])
        checks.expect("缺 SPDX 检出",
                      "include/cxx14/no_spdx.hpp" in rels, str(rels))
        checks.expect("缺版权/RLE 声明检出",
                      "tests/no_notice.cpp" in rels, str(rels))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return checks.report("合规 derived/self 放行；缺 SPDX/版权声明 FAIL")


def _write_json(path, payload):
    parent = os.path.dirname(os.path.abspath(path))
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(payload, fh, ensure_ascii=False, indent=2)


def main():
    configure_stdio()
    parser = argparse.ArgumentParser(description="逐文件许可声明门禁")
    parser.add_argument("--repo", default=None,
                        help="仓库根（默认：本工具上一级仓库根）")
    parser.add_argument("--json", default="", help="结构化结果写出路径")
    parser.add_argument("--selftest", action="store_true",
                        help="合成树正反例自检")
    args = parser.parse_args()
    if args.selftest:
        return selftest()
    repo = os.path.abspath(args.repo or default_repo())
    if not os.path.isdir(repo):
        print("license headers: ERROR: 仓库不存在：%s" % repo)
        return 2
    res = scan(repo)
    total, derived, self_authored, bad = (
        res["total"], res["derived"], res["self"], res["bad"])
    print("license headers: total=%d derived=%d self=%d bad=%d" %
          (total, derived, self_authored, len(bad)))
    for rel, why in bad[:20]:
        print("  %s: %s" % (rel, why))
    if args.json:
        _write_json(args.json, {
            "tool": "check_license_headers",
            "total": total,
            "derived": derived,
            "self": self_authored,
            "bad": [{"path": rel, "reason": why} for rel, why in bad],
            "ok": total > 0 and not bad,
        })
    if total == 0:
        print("license headers: ERROR: 未发现任何 .hpp/.cpp 源文件"
              "（拒绝空扫描 PASS）")
        return 2
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
